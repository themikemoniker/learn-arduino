// Lesson 5 / Secret Mission: the voice-controlled device
//
// HC-SR04: TRIG on pin 3, ECHO on pin 4 (pin 2 now belongs to the button).
// Push-to-talk button on pin 2. Servo on pin 9.
// LEDs: green on pin 11, yellow on pin 12, red on pin 13.
//
// Serial protocol, 9600 baud, one flat JSON object per line:
//   {"cmd":"led","color":"red"}      red | yellow | green | off
//   {"cmd":"servo","angle":90}       0 to 180
//   {"cmd":"wave"}
//   {"cmd":"stop"}
//   {"cmd":"state","value":"error"}  idle | listening | thinking | error
//   {"cmd":"status"}
// The device answers each command with one JSON line.
// When nobody is within 50 cm, it refuses all commands except status and stop.

#include <Servo.h>

const int BUTTON_PIN = 2;
const int TRIG_PIN = 3;
const int ECHO_PIN = 4;
const int SERVO_PIN = 9;
const int GREEN_PIN = 11;
const int YELLOW_PIN = 12;
const int RED_PIN = 13;

const float PRESENT_CM = 50.0;
const unsigned long MEASURE_MS = 200;
const unsigned long WAVE_STEP_MS = 250;
const int WAVE_STEPS = 6;
const int CLOSED_ANGLE = 90;

enum State { IDLE, LISTENING, THINKING, ERROR_STATE };
const char* const STATE_NAMES[] = { "idle", "listening", "thinking", "error" };
enum Color { OFF, GREEN, YELLOW, RED };
const char* const COLOR_NAMES[] = { "off", "green", "yellow", "red" };

Servo arm;
int state = IDLE;
unsigned long stateSince = 0;
int color = OFF;  // colour set by a command
int angle = CLOSED_ANGLE;

bool present = false;
int distanceCm = -1;  // -1 means no echo
int farReadings = 0;
unsigned long lastMeasure = 0;

int waveStep = -1;  // -1 means not waving
unsigned long lastWave = 0;

bool buttonDown = false;
unsigned long buttonChanged = 0;

char line[80];
int lineLength = 0;
bool lineTooLong = false;

// ---------- replies ----------

void printStatusFields() {
  Serial.print(F("\"state\":\""));
  Serial.print(STATE_NAMES[state]);
  Serial.print(F("\",\"present\":"));
  Serial.print(present ? F("true") : F("false"));
  Serial.print(F(",\"cm\":"));
  Serial.print(distanceCm);
  Serial.print(F(",\"led\":\""));
  Serial.print(COLOR_NAMES[color]);
  Serial.print(F("\",\"angle\":"));
  Serial.print(angle);
  Serial.print(F(",\"waving\":"));
  Serial.print(waveStep >= 0 ? F("true") : F("false"));
}

void replyOk(const char* cmd) {
  Serial.print(F("{\"ok\":true,\"cmd\":\""));
  Serial.print(cmd);
  Serial.print(F("\","));
  printStatusFields();
  Serial.println('}');
}

void replyError(const __FlashStringHelper* error) {
  Serial.print(F("{\"ok\":false,\"error\":\""));
  Serial.print(error);
  Serial.print(F("\","));
  printStatusFields();
  Serial.println('}');
}

void sendEvent(const __FlashStringHelper* name) {
  Serial.print(F("{\"event\":\""));
  Serial.print(name);
  Serial.print(F("\","));
  printStatusFields();
  Serial.println('}');
}

// ---------- actions ----------

void setState(int next) {
  state = next;
  stateSince = millis();
}

void moveArm(int next) {
  angle = next;
  arm.write(angle);
}

void stopAll() {
  waveStep = -1;
  color = OFF;
  setState(IDLE);
}

// ---------- tiny JSON reader (flat objects only) ----------

// Returns a pointer to the value of "key", or NULL
const char* findValue(const char* json, const char* key) {
  size_t keyLength = strlen(key);
  for (const char* p = strchr(json, '"'); p != NULL; p = strchr(p + 1, '"')) {
    if (strncmp(p + 1, key, keyLength) != 0 || p[keyLength + 1] != '"') continue;
    const char* v = p + keyLength + 2;
    while (*v == ' ') v++;
    if (*v != ':') continue;  // it was a value, not a key
    v++;
    while (*v == ' ') v++;
    return v;
  }
  return NULL;
}

bool readString(const char* json, const char* key, char* out, size_t size) {
  const char* v = findValue(json, key);
  if (v == NULL || *v != '"') return false;
  v++;
  const char* end = strchr(v, '"');
  if (end == NULL || (size_t)(end - v) >= size) return false;
  memcpy(out, v, end - v);
  out[end - v] = '\0';
  return true;
}

bool readNumber(const char* json, const char* key, long* out) {
  const char* v = findValue(json, key);
  if (v == NULL) return false;
  char* end;
  *out = strtol(v, &end, 10);
  while (*end == ' ') end++;
  return end != v && (*end == ',' || *end == '}');
}

int indexOf(const char* word, const char* const* names, int count) {
  for (int i = 0; i < count; i++) {
    if (strcmp(word, names[i]) == 0) return i;
  }
  return -1;
}

// ---------- commands ----------

void handleCommand(const char* json) {
  char cmd[12];
  char word[12];

  if (json[0] != '{' || !readString(json, "cmd", cmd, sizeof(cmd))) {
    replyError(F("bad_json"));
    return;
  }
  if (strcmp(cmd, "status") == 0) {
    replyOk(cmd);
    return;
  }
  if (strcmp(cmd, "stop") == 0) {
    stopAll();
    replyOk(cmd);
    return;
  }
  if (!present) {  // the presence gate
    replyError(F("no_presence"));
    return;
  }

  if (strcmp(cmd, "led") == 0) {
    int next = readString(json, "color", word, sizeof(word))
                 ? indexOf(word, COLOR_NAMES, 4) : -1;
    if (next < 0) {
      replyError(F("bad_color"));
      return;
    }
    color = next;
    setState(IDLE);
  } else if (strcmp(cmd, "servo") == 0) {
    long next;
    if (!readNumber(json, "angle", &next) || next < 0 || next > 180) {
      replyError(F("bad_angle"));
      return;
    }
    waveStep = -1;
    moveArm(next);
    setState(IDLE);
  } else if (strcmp(cmd, "wave") == 0) {
    waveStep = 0;
    lastWave = millis() - WAVE_STEP_MS;  // start at once
    setState(IDLE);
  } else if (strcmp(cmd, "state") == 0) {
    int next = readString(json, "value", word, sizeof(word))
                 ? indexOf(word, STATE_NAMES, 4) : -1;
    if (next < 0) {
      replyError(F("bad_state"));
      return;
    }
    if (next == LISTENING) color = OFF;  // show the listening light
    setState(next);
  } else {
    replyError(F("unknown_cmd"));
    return;
  }
  replyOk(cmd);
}

void readSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    bool end = c == '}' || c == '\n' || c == '\r';
    if (c != '\n' && c != '\r') {
      if (lineLength < (int)sizeof(line) - 1) line[lineLength++] = c;
      else lineTooLong = true;
    }
    if (end && lineLength > 0) {
      line[lineLength] = '\0';
      if (lineTooLong) replyError(F("too_long"));
      else handleCommand(line);
      lineLength = 0;
      lineTooLong = false;
    }
  }
}

// ---------- parts ----------

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return duration / 58.0;
}

void updatePresence() {
  float cm = readDistanceCm();
  distanceCm = cm < 0 ? -1 : (int)(cm + 0.5);

  if (cm >= 0 && cm <= PRESENT_CM) {
    farReadings = 0;
    if (!present) {
      present = true;
      sendEvent(F("presence"));
    }
  } else if (present && ++farReadings >= 3) {  // ignore one odd reading
    present = false;
    stopAll();
    sendEvent(F("presence"));
  }
}

void updateButton() {
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down == buttonDown || millis() - buttonChanged < 30) return;  // debounce
  buttonDown = down;
  buttonChanged = millis();

  if (down) {
    if (!present) {
      sendEvent(F("ignored"));
      return;
    }
    color = OFF;
    setState(LISTENING);
    sendEvent(F("listening"));
  } else if (state == LISTENING) {
    setState(THINKING);
    sendEvent(F("released"));
  }
}

void updateTimers() {
  unsigned long age = millis() - stateSince;
  if (state == ERROR_STATE && age >= 2400) setState(IDLE);
  if (state == THINKING && age >= 5000) setState(IDLE);
  if (state == LISTENING && !buttonDown && age >= 10000) setState(IDLE);

  if (waveStep >= 0 && millis() - lastWave >= WAVE_STEP_MS) {
    lastWave = millis();
    if (waveStep < WAVE_STEPS) {
      moveArm(waveStep % 2 == 0 ? 60 : 120);
      waveStep++;
    } else {
      moveArm(CLOSED_ANGLE);
      waveStep = -1;
    }
  }
}

// Pin 13 shows the same patterns as lesson 1. A colour command takes over when idle.
void updateLights() {
  unsigned long t = millis() - stateSince;
  bool green = false, yellow = false, red = false;

  if (state == LISTENING) {
    red = true;
  } else if (state == THINKING) {
    red = t % 300 < 150;
  } else if (state == ERROR_STATE) {
    red = t % 1200 < 600 && t % 200 < 100;
  } else if (color != OFF) {
    green = color == GREEN;
    yellow = color == YELLOW;
    red = color == RED;
  } else {
    red = t % 2000 < 80;  // heartbeat
  }

  digitalWrite(GREEN_PIN, green);
  digitalWrite(YELLOW_PIN, yellow);
  digitalWrite(RED_PIN, red);
}

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  arm.attach(SERVO_PIN);
  moveArm(CLOSED_ANGLE);
  sendEvent(F("ready"));
}

void loop() {
  if (millis() - lastMeasure >= MEASURE_MS) {
    lastMeasure = millis();
    updatePresence();
  }
  updateButton();
  readSerial();
  updateTimers();
  updateLights();
}
