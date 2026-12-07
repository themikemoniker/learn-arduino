// Lesson 4: Physical actuator
// Servo signal wire on pin 9.
// First it calibrates (0 to 180 and back). Then it shows the named moves.

#include <Servo.h>

const int SERVO_PIN = 9;

const int OPEN_ANGLE = 0;
const int CLOSED_ANGLE = 90;

Servo arm;

void sweep(int from, int to) {
  int step = from < to ? 1 : -1;
  for (int angle = from; angle != to + step; angle += step) {
    arm.write(angle);
    delay(15);  // give the servo time to move
  }
}

void wave() {
  for (int i = 0; i < 3; i++) {
    arm.write(60);
    delay(250);
    arm.write(120);
    delay(250);
  }
  arm.write(CLOSED_ANGLE);
}

void setup() {
  Serial.begin(9600);
  arm.attach(SERVO_PIN);
  Serial.println("calibrate: 0 to 180 and back");
  sweep(0, 180);
  sweep(180, 0);
}

void loop() {
  Serial.println("open");
  arm.write(OPEN_ANGLE);
  delay(1500);

  Serial.println("closed");
  arm.write(CLOSED_ANGLE);
  delay(1500);

  Serial.println("wave");
  wave();
  delay(1500);
}
