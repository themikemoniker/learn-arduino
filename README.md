# Learn Arduino

Five short, phone-friendly Arduino Uno lessons. Every circuit runs in the [Wokwi](https://wokwi.com) simulator, so you need no hardware.

**Site:** https://themikemoniker.github.io/learn-arduino/

| # | Lesson | Pins | Files |
|---|--------|------|-------|
| 1 | Blink an LED | LED 13 | [circuits/01-blink](circuits/01-blink) |
| 2 | Push a button | button 2, LED 13 | [circuits/02-button](circuits/02-button) |
| 3 | Read a distance sensor | TRIG 3, ECHO 2 | [circuits/03-distance](circuits/03-distance) |
| 4 | Sweep a servo | servo 9 | [circuits/04-servo](circuits/04-servo) |
| 5 | Build a project (Secret Mission) | TRIG 3, ECHO 2, LEDs 11/12/13 | [circuits/05-traffic-light](circuits/05-traffic-light) |

## Run a circuit in Wokwi

1. Open a [new Arduino Uno project](https://wokwi.com/projects/new/arduino-uno).
2. Paste the lesson's `sketch.ino` into the `sketch.ino` tab.
3. Paste its `diagram.json` into the `diagram.json` tab.
4. Press the green play button.

## Work on the site

There is no build step. The pages are plain HTML, CSS and JavaScript.

```sh
python3 -m http.server 8000   # then open http://localhost:8000
scripts/check                 # check parts and pins
```

A push to `main` deploys to GitHub Pages.

## Licence

[MIT](LICENSE)
