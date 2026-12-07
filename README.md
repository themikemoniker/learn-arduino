# Learn Arduino: build a voice-controlled device

One project: an Arduino Uno device that you can talk to. It notices when you are near, listens when you hold a button, shows its state with LEDs, and moves a servo. A person or an AI agent can drive it with JSON over Serial.

**Site:** https://themikemoniker.github.io/learn-arduino/
**Voice demo:** https://themikemoniker.github.io/learn-arduino/voice.html

Speech recognition runs in the browser. The Uno receives short JSON commands.

## How each lesson builds the device

| # | Lesson | Part of the device | Pins | Files |
|---|--------|--------------------|------|-------|
| 1 | Status LED | Heartbeat and idle / listening / thinking / error patterns | LED 13 | [circuits/01-blink](circuits/01-blink) |
| 2 | Push-to-talk button | Wake button: hold to talk | button 2, LED 13 | [circuits/02-button](circuits/02-button) |
| 3 | Presence gate | Act only when someone is within 50 cm | TRIG 3, ECHO 2, LED 13 | [circuits/03-distance](circuits/03-distance) |
| 4 | Physical actuator | Servo: calibrate, open, closed, wave | servo 9 | [circuits/04-servo](circuits/04-servo) |
| 5 | Secret Mission: voice control | Everything, plus the serial protocol | button 2, TRIG 3, **ECHO 4**, servo 9, LEDs 11/12/13 | [circuits/05-traffic-light](circuits/05-traffic-light) |

ECHO moves from pin 2 to pin 4 in lesson 5, because the button needs pin 2.

## Serial protocol (lesson 5)

9600 baud. Send one flat JSON object per line. The device answers with one JSON line.

| Command | Effect |
|---------|--------|
| `{"cmd":"led","color":"red"}` | `red`, `yellow`, `green` or `off` |
| `{"cmd":"servo","angle":90}` | 0 to 180. 0 is open, 90 is closed |
| `{"cmd":"wave"}` | Wave, then close |
| `{"cmd":"stop"}` | Stop waving and clear the colour |
| `{"cmd":"state","value":"thinking"}` | `idle`, `listening`, `thinking` or `error` |
| `{"cmd":"status"}` | Report state, presence, distance, LED and angle |

- Reply: `{"ok":true,"cmd":"status","state":"idle","present":true,"cm":30,"led":"off","angle":90,"waving":false}`
- Errors: `bad_json`, `unknown_cmd`, `bad_color`, `bad_angle`, `bad_state`, `too_long`, `no_presence`.
- When nobody is within 50 cm, only `status` and `stop` work.
- The device also sends events: `ready`, `presence`, `listening`, `released`, `ignored`.

## Run it in Wokwi

You need no Wokwi account.

1. Open a [new Arduino Uno project](https://wokwi.com/projects/new/arduino-uno).
2. Paste the lesson's `sketch.ino` into the `sketch.ino` tab.
3. Paste its `diagram.json` into the `diagram.json` tab.
4. Press the green play button.

For lesson 5, type commands in the Serial Monitor. Click the sensor to change the distance.

## Try the voice demo

1. Open [voice.html](https://themikemoniker.github.io/learn-arduino/voice.html) in Chrome.
2. Hold **Hold to talk** and allow the microphone.
3. Say `red`, `yellow`, `green`, `open`, `close`, `wave` or `stop`. Then release.

- The drawing on the page is **simulated**.
- **Real hardware:** upload the lesson 5 sketch to an Uno, then press **Connect Uno** (Web Serial, desktop Chrome or Edge). The physical button then also starts the microphone.
- Web Serial cannot connect to Wokwi. Copy a command from the page and paste it in the Wokwi Serial Monitor.
- Chrome sends the audio to Google's speech service.

## V2 idea

The Uno is V1, built in simulation. V2 moves to an **ESP32** with a WiFi **HTTP API** that takes the same commands, so an agent can drive the device over the network. V2 needs authentication before it goes on any shared network.

## Work on the site

There is no build step. The pages are plain HTML, CSS and JavaScript.

```sh
python3 -m http.server 8000   # then open http://localhost:8000
scripts/check                 # check parts and pins
```

A push to `main` deploys to GitHub Pages.

## Licence

[MIT](LICENSE)
