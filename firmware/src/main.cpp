#include "AS5600.h"
#include "Wire.h"
#include "Geometry.h"
#include <tuple>
#include <Preferences.h>
#include "USB.h"
#include "USBHID.h"
using namespace Geometry;
using namespace BLA;


AS5600 as5600; 
Preferences preferences;
USBHID HID;


struct CalibrationData {
  float x_scale;
  float y_scale;
  Pose plane_pose;
};





// AI-Generated HID stuff
// Standard HID Digitizer (Pen) Report Descriptor
static const uint8_t stylus_report_descriptor[] = {
    0x05, 0x0D,        // Usage Page (Digitizer)
    0x09, 0x02,        // Usage (Pen)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x09, 0x20,        //   Usage (Stylus)
    0xA1, 0x00,        //   Collection (Physical)
    
    // Tip Switch, Barrel Switch, In Range (3 bits + 5 bits padding)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x09, 0x44,        //     Usage (Barrel Switch)
    0x09, 0x32,        //     Usage (In Range)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x03,        //     Report Count (3)
    0x81, 0x02,        //     Input (Data, Var, Abs)
    0x75, 0x05,        //     Report Size (5)
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x03,        //     Input (Const, Var, Abs) - Padding

    // Absolute X and Y Coordinates (0 to 32767)
    0x05, 0x01,        //     Usage Page (Generic Desktop)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x15, 0x00,        //     Logical Minimum (0)
    0x26, 0xFF, 0x7F,  //     Logical Maximum (32767)
    0x75, 0x10,        //     Report Size (16)
    0x95, 0x02,        //     Report Count (2)
    0x81, 0x02,        //     Input (Data, Var, Abs)

    // Tip Pressure (0 to 4095 - matches 12-bit ESP32 ADC)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x30,        //     Usage (Tip Pressure)
    0x15, 0x00,        //     Logical Minimum (0)
    0x26, 0xFF, 0x0F,  //     Logical Maximum (4095)
    0x75, 0x10,        //     Report Size (16)
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x02,        //     Input (Data, Var, Abs)

    0xC0,              //   End Collection (Physical)
    0xC0               // End Collection (Application)
};

// Packed struct matching the descriptor byte layout
struct __attribute__((packed)) StylusReport {
    uint8_t buttons;   // Bit 0: Tip, Bit 1: Barrel, Bit 2: In Range
    uint16_t x;        // 0 - 32767
    uint16_t y;        // 0 - 32767
    uint16_t pressure; // 0 - 4095
};

class USBHIDStylus : public USBHIDDevice {
public:
    USBHIDStylus() {
        static bool initialized = false;
        if (!initialized) {
            initialized = true;
            HID.addDevice(this, sizeof(stylus_report_descriptor));
        }
    }

    uint16_t _onGetDescriptor(uint8_t* buffer) override {
        memcpy(buffer, stylus_report_descriptor, sizeof(stylus_report_descriptor));
        return sizeof(stylus_report_descriptor);
    }

    bool sendReport(bool tip, bool barrel, bool inRange, uint16_t x, uint16_t y, uint16_t pressure) {
        StylusReport report;
        report.buttons = (tip ? 1 : 0) | (barrel ? 2 : 0) | (inRange ? 4 : 0);
        report.x = x;
        report.y = y;
        report.pressure = pressure;
        return HID.SendReport(1, &report, sizeof(report));
    }
};




// wrong way correction matrix 
 Matrix<3,3> correction={
    -1,0,0,
    0,-1,0,
    0,0,1
  };





//TODO: debug edition
// plane calibration system:
// HID interfacing

// x is right and y is down for HID
// units are mm
// can ignore offsets since only relative position is tracked (ignore stem)
// MUST STORE THE OFFSET FROM LAST TIME THO!!


// CHANGE SIGNS AT END, IF NEEDED

// try using the struct or something to store offset 
// store as Geometry Pose? One Piece Reference??


USBHIDStylus stylus;

// variables: miscelaneous
#define aspect_ratio (16.0/10.0)
#define BARREL_LENGTH 80  // length of stick attached to holder, when stick is flush with the finger's base
#define scl 16
const int sda[5] = {15,7,6,5,4};  // by index, bottom-up
float angles[5];  // the angles read by sensor
#define BUTTON_PIN 41
#define POT_PIN 1
#define POT_GRANULARITY 2  // out of 4096 states, minimum change in pot state required before pausing for adjustment
#define MAX_PRESSURE_DIST 12  // maximum max_distance adjustable by pot (in arbitrary units mm)

#ifndef RGB_BUILTIN
  #define RGB_BUILTIN 48 // or 38?
#endif
#define BUTTON_BRIGHTNESS 32  // max LED brightness when blinking, out of 255
#define POT_BRIGHTNESS 64  // max LED brightness when dimming, out of 255
int current_pot;
float max_distance;
// angle offset per sensor, not per link:
float angle_offset[5]={1.53298085966835,	2.20144196318218,	3.1322842309125,	6.25933247406899,	1.58766784289751};  // radians; NEED TO CALIBRATE THIS LATER, HARDCODED HERE

// variables: poses  (translations are linked in setup loop)
Matrix<3,3> noRot = {
  1,0,0,
  0,1,0,
  0,0,1
};

// default calibration_data, with flat work surface 16cm by 10cm, off to the left of arm
// if nothing is stored, won't be found in Setup and this will be it
CalibrationData calibration_data = {
  1.0f/160.0f,1.0f/100.0f,Pose(Rotation(noRot),Translation(320,150,30))
};
//TEMPORARY, AS THERE ARE NO UPDATES YET

Pose arm[5] = {
  Pose(Rotation(noRot), Translation(0,0,109.84)),  // base
  Pose(Rotation(noRot), Translation(0,0,203.51)),  // arm
  Pose(Rotation(noRot), Translation(0,0,203.51)),  // forearm
  Pose(Rotation(noRot), Translation(0,0,59.51)),  // wrist
  Pose(Rotation(noRot), Translation(0,0,11.04+BARREL_LENGTH))  //finger
};


// replacement cross-product function from AI
BLA::Matrix<3> crossProduct(const BLA::Matrix<3>& a, const BLA::Matrix<3>& b) {
  BLA::Matrix<3> result;
  result(0) = a(1) * b(2) - a(2) * b(1);
  result(1) = a(2) * b(0) - a(0) * b(2);
  result(2) = a(0) * b(1) - a(1) * b(0);
  return result;
}


///read each sensor iteratively and update Poses
void updateAngles() {

  for (int i=0; i<5; i++) {
    Wire.end();
    Wire.begin(sda[i],scl);
    if (as5600.detectMagnet()!=true) {
      Serial0 << "magnet not connected: " << i << "/n";
    }

    if (i==0) {
      // sensor 0 and 1 at the same time also affects arm (1) so it does arm[i]; around z-axis
      float anglezero = (2*PI*as5600.readAngle()/4096)-angle_offset[i];
      Wire.end();
      Wire.begin(sda[1],scl);
      if (as5600.detectMagnet()!=true) {
      Serial0 << "magnet not connected: " << i << "/n";
      }

      arm[i].R = EulerAngles((2*PI*as5600.readAngle()/4096)-angle_offset[1],0,anglezero).to_rotation_matrix();
      // rotating base actually changes direction of arm, finger rotation shouldn't change
    }
    // for everything else, kinda have to rotate the prev joint (i-1)
    else if (i==1) {}
    else if (i==4) {
      // rotate finger around y-axis, keeping original rotation
      arm[i-1].R = EulerAngles(0,(2*PI*as5600.readAngle()/4096)-angle_offset[i],0).to_rotation_matrix();
    }
    else {
      // rotate anything else around x-axis
      arm[i-1].R = EulerAngles((2*PI*as5600.readAngle()/4096)-angle_offset[i],0,0).to_rotation_matrix();
    }
  }
}

/// return {x,y,pressure}, where each value is 0~1 and pressure is how far from max_distance the stylus tip is
std::array<float,3> positionPlusPressure() {
  //relative_pse is Pose of stylus tip relative to screen; the axes are aligned to the screen, with origin=top_left and +z_direction=screen_normal_to_user
  Pose relative_pse = calibration_data.plane_pose.inverse()*arm[0]*arm[1]*arm[2]*arm[3]*arm[4];
  Translation relative_pos = relative_pse.p;

  // correction matrix (make the x and y axes negative, just because of the sensors' positions)
  relative_pos = correction*relative_pos;

  // debug info
  Serial0 << "Translation: " << relative_pos << "\n"; 
  Serial0 << "\nx scale: " << calibration_data.x_scale << "\n";
  Serial0 << "y scale: " << calibration_data.y_scale << "\n";


  // out of bounds
  if (relative_pos(0)<0 || relative_pos(0)>1/calibration_data.x_scale || relative_pos(1)<0 || relative_pos(1)>1/calibration_data.y_scale) {
    return {-1,-1,0};  // error code where x-scale=-1
  }
  // too high
  else if (relative_pos(2) > max_distance) {
    std::array<float,3> out={relative_pos(0)*calibration_data.x_scale,relative_pos(1)*calibration_data.y_scale,0};
    return out;
  }
  // in range
  else {
    std::array<float,3> out={relative_pos(0)*calibration_data.x_scale,relative_pos(1)*calibration_data.y_scale,(max_distance-relative_pos(2))/max_distance};
    //pressure currently increases linearly, 0~1
    return out;
  }
}


/// waiting function within calibrate()
void wait(int r,int g,int b) {
  // waiting, check button every 50ms, change blink every 500ms
  while (true) {
    bool pressed=false;
    neopixelWrite(RGB_BUILTIN,r,g,b);

    for (int i=0; i<10; i++) {
      delay(50);
      if (digitalRead(BUTTON_PIN)==HIGH) {
        pressed = true;
        break;
      }
    }

    if (pressed == true) {
      break;
    }
      
    neopixelWrite(RGB_BUILTIN,0,0,0);

    for (int i=0; i<10; i++) {
      delay(50);
      if (digitalRead(BUTTON_PIN)==HIGH) {
        pressed=true;
        break;
      }
    }
    if (pressed == true) {
      break;
    }
  }
}


/// calibration sequence to paper by 3 points; stores the data in preferences: simple_stylus/cal_data, as a CallibrationData struct
void calibrate() {
  // updateAngles() has already been called in loop()
  // button has just been pressed, so collect the current net Pose as top left
  Pose top_left = arm[0]*arm[1]*arm[2]*arm[3]*arm[4];
  
  wait(BUTTON_BRIGHTNESS,0,0);  // red blinking until next press

  updateAngles();  // update to new net Pose
  // collect this Pose
  Pose bottom_right = arm[0]*arm[1]*arm[2]*arm[3]*arm[4];

  wait(0,BUTTON_BRIGHTNESS,0);  // green blinking

  // same thing again
  updateAngles();
  Pose other_point = arm[0]*arm[1]*arm[2]*arm[3]*arm[4];


  neopixelWrite(RGB_BUILTIN,0,0,BUTTON_BRIGHTNESS);  // blue held while calculating
  // calculate the plane_pose and update in preferences
  // get new origin pose, something like the normal intersectng the plane at top_left
  Translation v1 = other_point.p - top_left.p;
  Translation v2 = other_point.p - bottom_right.p;
  Translation normal = crossProduct(v1,v2);
  //up or down? should always point towards the origin, maybe test by moving along normal, if closer then good, else use negative
  Translation toward_centre = -top_left.p;
  //if ((~toward_centre * normal)(0) < (~toward_centre * (-normal))(0)) {
  if ((~toward_centre*normal)(0) < 0) {
    // if -normal is more towards the centre (= if normal points away from centre)
    normal = -normal;
  }

  // to return screen_pose, the position is just top_left. Rotation matrix is found below:
  // am using the fact that first column is unit vector of new x-axis, second is unit vector of new y-axis, and third is unit vector of new z-axis
  // normal is the new z-axis, so the third column is the unit vector of normal
  Translation z_ax = normal/Norm(normal);  // unit vector
  // assuming aspect ratio, can use easy trig on diagonal vector to find direction of the other two edges
  // I have a diagram...
  Translation diagonal = bottom_right.p - top_left.p;

  // finding x-axis unit vector: rotating from diagonal by angle given by trig (in diagram)
  float rotation_angle = PI/2 - atan(aspect_ratio);
  //Rodrigues' rotation formula?? maths from AI
  AngularVelocity axis_angle = z_ax * rotation_angle;  // for some reason we need this vector with direction=rotation_axis=plane_normal and magnitude=angle
  Rotation R = exp(axis_angle);  // idk... and voila, we have the rotation object!
  Translation x_ax = R * diagonal;  // x-axis has direction of the diagonal rotated by this rotation
  x_ax = x_ax/Norm(x_ax);  // we want unit vector

  // finding y-axis unit vector: same thing, but rotating from x-axis by +90 degrees (anticlockwise just cause of maths convention, will flip with correction matrix in positionPlusAngle to HID convention -y-axis)
  rotation_angle = PI/2;
  axis_angle = z_ax * rotation_angle;  // same thing
  R = exp(axis_angle);  // what does this do :,(
  Translation y_ax = R * (x_ax);  // yay!

  //finally, construct the plane_pose:
  Matrix<3,3> rotation = (x_ax)||(y_ax)||(z_ax);  // the three columns from before
  Rotation Rf = rotation;  // maybe don't need this line
  Pose plane_pose(Rf,top_left.p);  // origin is at top left, HID convention

  //also want scaling of plane as well, with units "proportion of screen moved per unit mm"
  float x_scale = 1/(Norm(diagonal) * sin(atan(aspect_ratio)));  // refer to diagram from before...
  float y_scale = x_scale*aspect_ratio;  // using aspect ratio for it's intended purpose lol; I'm assuming this is correct since y dimension is shorter, so moves more per mm and so has higher scale
  
  // put everything in a CallibrationData struct
  CalibrationData out;
  out.x_scale = x_scale;
  out.y_scale = y_scale;
  out.plane_pose = plane_pose;

  // store in preferences!
  preferences.begin("simple_stylus",false);
  preferences.putBytes("cal_data", &out, sizeof(CalibrationData));
  preferences.end();

  // add some delay for effect, then turn off LED once done
  delay(500);
  neopixelWrite(RGB_BUILTIN,0,0,0);

  return;
}

/// @brief send position and pressure over HID
/// @param pos_and_pres x_ratio, y_ratio, and pressure, wrapped in a float array
void send(std::array<float,3> pos_and_pres) {
  float x_ratio = pos_and_pres[0];
  float y_ratio = pos_and_pres[1];
  float pressure = pos_and_pres[2];  // also 0~1

  if (x_ratio ==-1) {
    Serial0 << "out of range";
    stylus.sendReport(pressure>0,false,false,0,0,0);
    //out of range
    return;
  }
  Serial0 << int(x_ratio*32767.0) << "," << int(y_ratio*32767.0) << "," << int(pressure*4095.0);
  stylus.sendReport(pressure>0,false,true,int(x_ratio*32767.0),int(y_ratio*32767.0),int(pressure*4095.0));
}


void setup() {
  HID.begin();
  USB.begin();
  Wire.begin(sda[0],scl);  // initialise to sensor 0
  Serial0.begin(115200);
  as5600.begin();
  as5600.setDirection(AS5600_CLOCK_WISE);

  pinMode(BUTTON_PIN,INPUT);
  pinMode(POT_PIN,INPUT);

  current_pot = analogRead(POT_PIN);
  max_distance = current_pot/4095.0*MAX_PRESSURE_DIST;


  // NEW CODE HEREEEE
  // grabs calibration_data from preferences; if not there, will be default defined above
  preferences.begin("simple_stylus",false);
  if (preferences.getBytesLength("cal_data")==sizeof(CalibrationData)) {
    preferences.getBytes("cal_data",&calibration_data,sizeof(CalibrationData));
  }
  preferences.end();
}

void loop()
{
  updateAngles();  // get current sensor data every tick
  send(positionPlusPressure());  // send the current position over HID

  // check for button press every tick; initiate surface calibration sequence if detected
  if (digitalRead(BUTTON_PIN)==HIGH) {
    calibrate();
  }

  // check for pot adjustment every tick; pause operations for MAX_PRESSURE_DIST adjustment if detected
  int new_pot = analogRead(POT_PIN);
  if (abs(new_pot-current_pot)>POT_GRANULARITY) {
    while (true) {
      bool cont=false;
      current_pot=new_pot;  // update the official pot value, (out of 4095?)
      neopixelWrite(RGB_BUILTIN,current_pot/4095.0*POT_BRIGHTNESS,0,0);
      for(int i=0;i<10;i++) {
        if (abs(analogRead(POT_PIN)-current_pot)>POT_GRANULARITY) {
          cont=true;
          break;  // immediately reset the waiting and updating
        }
        delay(100);  // check every 1/10s, timeout 1s
      }

      if (cont==true) {
        continue;  // updates led and resets the waiting, will keep listening for another 1s
      }
      else {
        break;  //stops waiting sequence after 1s (10 100ms checks)
      }
    }
    max_distance = MAX_PRESSURE_DIST*current_pot/4095.0;
  }

  delay(10);

}