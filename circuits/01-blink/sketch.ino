// Lesson 1: Status LED (the device heartbeat and listening indicator)
// Red LED with a 220 ohm resistor on pin 13.
// The sketch shows each of the four device states for 4 seconds.

const int LED_PIN = 13;

enum State { IDLE, LISTENING, THINKING, ERROR_STATE };
const char* const NAMES[] = { "idle", "listening", "thinking", "error" };

// Is the LED on, t milliseconds into this state's pattern?
bool ledOn(int state, unsigned long t) {
  switch (state) {
    case LISTENING: return true;                  // solid
    case THINKING:  return t % 300 < 150;         // fast blink
    case ERROR_STATE:                             // three flashes, pause
      return t % 1200 < 600 && t % 200 < 100;
    default:        return t % 2000 < 80;         // idle: heartbeat
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  static int state = -1;
  int now = (millis() / 4000) % 4;  // next state every 4 seconds
  if (now != state) {
    state = now;
    Serial.println(NAMES[state]);
  }
  digitalWrite(LED_PIN, ledOn(state, millis() % 4000));
}
