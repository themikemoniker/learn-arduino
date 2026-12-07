// Lesson 5 / Secret Mission: distance-controlled traffic light
// HC-SR04: TRIG on pin 3, ECHO on pin 2.
// LEDs: green on pin 11, yellow on pin 12, red on pin 13.
//   below 20 cm      -> red
//   20 cm to 50 cm   -> yellow
//   50 cm and beyond -> green

const int TRIG_PIN = 3;
const int ECHO_PIN = 2;
const int GREEN_PIN = 11;
const int YELLOW_PIN = 12;
const int RED_PIN = 13;

const float RED_BELOW_CM = 20.0;
const float YELLOW_BELOW_CM = 50.0;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
}

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) {
    return 400.0;  // no echo: treat as far away
  }
  return duration / 58.0;
}

// Turn on exactly one of the three lights
void showLight(int pin) {
  digitalWrite(GREEN_PIN, pin == GREEN_PIN);
  digitalWrite(YELLOW_PIN, pin == YELLOW_PIN);
  digitalWrite(RED_PIN, pin == RED_PIN);
}

void loop() {
  float cm = readDistanceCm();

  if (cm < RED_BELOW_CM) {
    showLight(RED_PIN);
  } else if (cm < YELLOW_BELOW_CM) {
    showLight(YELLOW_PIN);
  } else {
    showLight(GREEN_PIN);
  }

  Serial.print(cm, 1);
  Serial.println(" cm");
  delay(200);
}
