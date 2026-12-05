#include <vector_type.h>
#include <quaternion_type.h>

#define PEN_EXTRA 50  // set the default pen extra length to 5cm

// x is right and y is down
// units are mm
// can ignore offsets since only relative position is tracked (ignore stem)
// MUST STORE THE OFFSET FROM LAST TIME THO!!

//variables
vec3_t link1(203.51,0,0);  // base to first joint, has 2 axes in one
vec3_t link2(203.51,0,0);  // first joint to second joint, one axis
vec3_t link3(59.51,0,0);  // second to third joint, one axis (orthogonal)
vec3_t link4(97.88+PEN_EXTRA,0,0);  // third joint to end tip

void setup() {
  // Runs once when you press reset or power the board


}

void loop() {
  // Runs over and over again forever
}
