// Lesson 2: Push-to-talk button
// Button on pin 2, status LED on pin 13.
// Hold to talk: listening. Release: thinking, then idle.
// INPUT_PULLUP means: not pressed = HIGH, pressed = LOW.

const int BUTTON_PIN = 2;
const int LED_PIN = 13;

const unsigned long THINK_MS = 1500;

enum State { IDLE, LISTENING, THINKING };
const char* const NAMES[] = { "idle", "listening", "thinking" };

int state = IDLE;
unsigned long since = 0;  // when this state started

void setState(int next) {
  state = next;
  since = millis();
  Serial.println(NAMES[state]);
}

bool ledOn(int s, unsigned long t) {
  if (s == LISTENING) return true;         // solid
  if (s == THINKING) return t % 300 < 150;  // fast blink
  return t % 2000 < 80;                     // idle: heartbeat
}

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  setState(IDLE);
}

void loop() {
  bool pressed = digitalRead(BUTTON_PIN) == LOW;

  if (pressed && state != LISTENING) {
    setState(LISTENING);
  } else if (!pressed && state == LISTENING) {
    setState(THINKING);
  } else if (state == THINKING && millis() - since >= THINK_MS) {
    setState(IDLE);
  }

  digitalWrite(LED_PIN, ledOn(state, millis() - since));
  delay(10);  // simple debounce
}
