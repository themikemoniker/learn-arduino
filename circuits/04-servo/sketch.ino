// Lesson 4: Sweep a servo
// Servo signal wire on pin 9. Sweeps 0 to 180 degrees and back.

#include <Servo.h>

const int SERVO_PIN = 9;
Servo myServo;

void setup() {
  myServo.attach(SERVO_PIN);
}

void loop() {
  for (int angle = 0; angle <= 180; angle++) {
    myServo.write(angle);
    delay(15);  // give the servo time to move
  }
  for (int angle = 180; angle >= 0; angle--) {
    myServo.write(angle);
    delay(15);
  }
}
