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
#define BUTTON_PIN 2
#define POT_PIN 39
#define sensitivity 4  // maximum max_distance (in arbitrary units mm)
#ifndef RGB_BUILTIN
  #define RGB_BUILTIN 48 //38
#endif
#define BRIGHTNESS 64  // out of 255
int current_pot;
float max_distance;
// angle offset per sensor, not per link:


  // 266.84 deg | Magnet: OK
  // Sensor 2 (SDA 7): Angle = 177.36 deg | Magnet: OK
  // Sensor 3 (SDA 6): Angle = 203.55 deg | Magnet: OK
  // Sensor 4 (SDA 5): Angle = 0.79 deg | Magnet: OK
  // Sensor 5 (SDA 4): Angle = 85.52 deg | Magnet: OK



float angle_offset[5]={266.84/180*PI,	177.36/180*PI,	203.55/180*PI,	0.79/180*PI, 85.52/180*PI};  // radians; NEED TO CALIBRATE THIS LATER, HARDCODED HERE

// variables: poses  (translations are linked in setup loop)
Matrix<3,3> noRot = {
  1,0,0,
  0,1,0,
  0,0,1
};

//default calibration_data; will get stored one in Setup
CalibrationData calibration_data = {
  1.0f/160.0f,1.0f/100.0f,Pose(Rotation(noRot),Translation(-50,250,180))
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

/// return {x,y,pressure}, where x and y are 0~1 and pressure is z scaled by max_distance
std::array<float,3> positionPlusPressure() {
  //relative_pse is Pose relative to screen
  Pose relative_pse = calibration_data.plane_pose.inverse()*arm[0]*arm[1]*arm[2]*arm[3]*arm[4];
  Translation screen_pos = relative_pse.p;

  // correction matrix
  screen_pos = correction*screen_pos;

  Serial0 << "Translation: " << screen_pos << "\n"; 


  Serial0 << "\n" << calibration_data.x_scale << "x scale\n";
  Serial0 << calibration_data.y_scale << "y scale\n";




  // out of bounds
  if (screen_pos(0)<0 || screen_pos(0)>1/calibration_data.x_scale || screen_pos(1)<0 || screen_pos(1)>1/calibration_data.y_scale) {
    return {-1,-1,0};
  }
  // too high
  else if (screen_pos(2) > max_distance) {
    std::array<float,3> out={screen_pos(0)*calibration_data.x_scale,screen_pos(1)*calibration_data.y_scale,0};
    return out;
  }
  // in range
  else {
    std::array<float,3> out={screen_pos(0)*calibration_data.x_scale,screen_pos(1)*calibration_data.y_scale,(max_distance-screen_pos(2))/max_distance};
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
      if (digitalRead(BUTTON_PIN)==LOW) {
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
      if (digitalRead(BUTTON_PIN)==LOW) {
        pressed=true;
        break;
      }
    }
    if (pressed == true) {
      break;
    }
  }
}


/// calibration sequence to paper by 3 points
void calibrate() {
  Pose top_left = arm[0]*arm[1]*arm[2]*arm[3]*arm[4];
  
  wait(32,0,0);  // red blinking

  updateAngles();
  Pose extremity = arm[0]*arm[1]*arm[2]*arm[3]*arm[4];

  wait(0,32,0);  // green blinking

  updateAngles();
  Pose other_point = arm[0]*arm[1]*arm[2]*arm[3]*arm[4];


  neopixelWrite(RGB_BUILTIN,0,0,32);  // blue held while calculating
  // calculate the plane_pose and update in preferences
  // get new origin pose, something like the normal intersectng the plane at top_left
  Translation v1 = other_point.p - top_left.p;
  Translation v2 = other_point.p - extremity.p;
  Translation normal = crossProduct(v1,v2);
  //up or down? should always point towards the origin, maybe test by moving along normal, if closer then good, else use negative
  Translation toward_centre = -top_left.p;
  //if ((~toward_centre * normal)(0) < (~toward_centre * (-normal))(0)) {
  if ((~toward_centre*normal)(0) < 0) {
    // if -normal is more towards the centre (= if normal points away from centre)
    normal = -normal;
  }

  // just need the rotation matrix! the position is just top_left
  // normal is the new z axis, so the third column is the unit vector of normal
  Translation z_ax = normal/Norm(normal);  // unit vector
  // assuming aspect ratio, can use easy trig on diagonal vectorto find length and direction of the other two edges
  //Rodrigues' rotation formula?? maths from AI
  float angle = PI/2 - atan(aspect_ratio);
  AngularVelocity axis_angle = z_ax * angle;  // for some reason it's plane's normal with magnitude=angle
  Rotation R = exp(axis_angle);
  Translation diagonal = extremity.p - top_left.p;
  Translation x_ax = R * diagonal;
  x_ax = x_ax/Norm(x_ax);

  // same thing but from x_ax to y_ax by 90 degrees
  angle = PI/2;
  axis_angle = z_ax * angle;
  R = exp(axis_angle);  // what does this do :,(
  Translation y_ax = R * (x_ax);
  y_ax=-y_ax/Norm(y_ax);  // going down, not up

  //finally:
  Matrix<3,3> rotation = (x_ax)||(y_ax)||(z_ax); 
  Rotation Rf = rotation;
  
  //get ready to return the plane_pose: plane origin relative to origin
  Pose plane_pose(Rf,top_left.p);  // origin is at top left, HID convention
  //return scaling of plane as well, proportion of screen moved per unit mm
  float x_scale = 1/(Norm(diagonal) * sin(atan(aspect_ratio)));
  float y_scale = x_scale*aspect_ratio;  // y is shorter, so moves more per mm
  
  // store and return all in a struct
  CalibrationData out;
  out.x_scale = x_scale;
  out.y_scale = y_scale;
  out.plane_pose = plane_pose;

  preferences.begin("simple_stylus",false);
  preferences.putBytes("cal_data", &out, sizeof(CalibrationData));
  preferences.end();

  delay(500);
  neopixelWrite(RGB_BUILTIN,0,0,0);

  return;
}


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
  max_distance = current_pot/4095.0*sensitivity;


  // WORKS BUT IS BAD FOR TESTING
  // preferences.begin("simple_stylus",false);
  // if (preferences.getBytesLength("cal_data")==sizeof(CalibrationData)) {
  //   preferences.getBytes("cal_data",&calibration_data,sizeof(CalibrationData));
  // }
  // preferences.end();
}

void loop()
{
  updateAngles();
  send(positionPlusPressure());

  // if (digitalRead(BUTTON_PIN)==LOW) {
  //   calibrate();
  // }

  // adjusting sensitivity
  // if (abs(analogRead(POT_PIN)-current_pot)>2) {
  //   while (true) {
  //     bool cont=false;
  //     neopixelWrite(RGB_BUILTIN,current_pot/4095.0*BRIGHTNESS,0,0);
  //     for(int i=0;i<10;i++) {
  //       if (abs(analogRead(POT_PIN)-current_pot)>2) {
  //         cont=true;
  //         break;  // immediately reset the waiting and updating
  //       }
  //       delay(100);  // check every 1/10s, timeout 1s
  //     }

  //     if (cont==true) {
  //       continue;  // updates led and resets the waiting, will keep listening for another 1s
  //     }
  //     else {
  //       break;  //stops waiting
  //     }
  //   }
  //   max_distance = sensitivity*current_pot/4095.0;
  // }

  delay(10);

}





// // TESTING CODE


// #include <Wire.h>
// #include <AS5600.h> // Rob Tillaart's AS5600 library

// // Pin configuration
// const int SHARED_SCL_PIN = 16; 
// const int SDA_PINS[] = {15,7,6,5,4}; // Add or remove SDA pins as needed
// const int NUM_SENSORS = sizeof(SDA_PINS) / sizeof(SDA_PINS[0]);

// AS5600 sensor; // Uses default &Wire

// void setup() {
//   Serial.begin(115200);
//   while (!Serial);
//   Serial.println("Starting Multi-AS5600 Test...");
// }

// void loop() {
//   Serial.println("------------------------------------");
  
//   for (int i = 0; i < NUM_SENSORS; i++) {
//     // Re-initialize Wire with the current sensor's SDA and the shared SCL
//     Wire.end(); 
//     Wire.begin(SDA_PINS[i], SHARED_SCL_PIN);
//     sensor.begin();

//     Serial.print("Sensor ");
//     Serial.print(i + 1);
//     Serial.print(" (SDA ");
//     Serial.print(SDA_PINS[i]);
//     Serial.print("): ");

//     if (!sensor.isConnected()) {
//       Serial.println("NOT CONNECTED");
//       continue;
//     }

//     // Read angle in degrees
//     float angle = sensor.readAngle() * AS5600_RAW_TO_DEGREES;

//     // Check magnet status
//     String magnetStatus;
//     if (!sensor.magnetDetected()) {
//       magnetStatus = "NO MAGNET";
//     } else if (sensor.magnetTooWeak()) {
//       magnetStatus = "TOO WEAK (Move closer)";
//     } else if (sensor.magnetTooStrong()) {
//       magnetStatus = "TOO STRONG (Move further)";
//     } else {
//       magnetStatus = "OK";
//     }

//     Serial.print("Angle = ");
//     Serial.print(angle, 2);
//     Serial.print(" deg | Magnet: ");
//     Serial.println(magnetStatus);
//   }

//   delay(2000); // Wait 2 seconds before next scan
// }
