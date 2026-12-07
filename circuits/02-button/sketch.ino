// Lesson 2: Push a button
// Button on pin 2, red LED on pin 13.
// INPUT_PULLUP means: not pressed = HIGH, pressed = LOW.

const int BUTTON_PIN = 2;
const int LED_PIN = 13;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  if (digitalRead(BUTTON_PIN) == LOW) {
    digitalWrite(LED_PIN, HIGH);  // pressed: LED on
  } else {
    digitalWrite(LED_PIN, LOW);   // released: LED off
  }
}
