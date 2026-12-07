// Lesson 3: Presence gate
// HC-SR04: TRIG on pin 3, ECHO on pin 2. Status LED on pin 13.
// The device pays attention only when someone is within 50 cm.

const int TRIG_PIN = 3;
const int ECHO_PIN = 2;
const int LED_PIN = 13;

const float PRESENT_CM = 50.0;

// Returns centimetres, or -1 when there is no echo
float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return duration / 58.0;  // 58 microseconds per cm, there and back
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  float cm = readDistanceCm();
  bool present = cm >= 0 && cm <= PRESENT_CM;

  digitalWrite(LED_PIN, present);  // LED on: the gate is open

  if (cm < 0) {
    Serial.println("No echo (ignored)");
  } else {
    Serial.print("Distance: ");
    Serial.print(cm, 1);
    Serial.println(present ? " cm - someone is here" : " cm - too far (ignored)");
  }

  delay(500);
}
