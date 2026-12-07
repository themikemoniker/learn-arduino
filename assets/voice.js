(function () {
  function $(id) { return document.getElementById(id); }

  var WORDS = {
    red: { cmd: 'led', color: 'red' },
    read: { cmd: 'led', color: 'red' }, // Chrome often hears "red" as "read"
    yellow: { cmd: 'led', color: 'yellow' },
    green: { cmd: 'led', color: 'green' },
    open: { cmd: 'servo', angle: 0 },
    close: { cmd: 'servo', angle: 90 },
    closed: { cmd: 'servo', angle: 90 },
    wave: { cmd: 'wave' },
    stop: { cmd: 'stop' }
  };

  // "stop" wins. Otherwise the last command word wins.
  function parse(text) {
    var words = text.toLowerCase().match(/[a-z]+/g) || [];
    if (words.indexOf('stop') >= 0) return WORDS.stop;
    for (var i = words.length - 1; i >= 0; i--) {
      if (Object.prototype.hasOwnProperty.call(WORDS, words[i])) return WORDS[words[i]];
    }
    return null;
  }

  // ---------- simulated device (same rules as the lesson 5 sketch) ----------

  var sim = { state: 'idle', since: Date.now(), color: 'off', angle: 90, present: true, cm: 30, wave: [] };

  function setState(next) { sim.state = next; sim.since = Date.now(); }
  function stopWave() { sim.wave.forEach(clearTimeout); sim.wave = []; }
  function status() {
    return { state: sim.state, present: sim.present, cm: sim.cm, led: sim.color, angle: sim.angle, waving: sim.wave.length > 0 };
  }
  function reply(ok, key, value) {
    var out = { ok: ok };
    out[key] = value;
    return Object.assign(out, status());
  }

  function simHandle(c) {
    if (c.cmd === 'status') return reply(true, 'cmd', c.cmd);
    if (c.cmd === 'stop') {
      stopWave(); sim.color = 'off'; setState('idle');
      return reply(true, 'cmd', c.cmd);
    }
    if (!sim.present) return reply(false, 'error', 'no_presence');
    if (c.cmd === 'led') {
      sim.color = c.color; setState('idle');
    } else if (c.cmd === 'servo') {
      stopWave(); sim.angle = c.angle; setState('idle');
    } else if (c.cmd === 'wave') {
      stopWave(); setState('idle');
      [60, 120, 60, 120, 60, 120, 90].forEach(function (angle, i) {
        sim.wave.push(setTimeout(function () {
          sim.angle = angle;
          if (i === 6) sim.wave = [];
          draw();
        }, i * 250));
      });
    } else if (c.cmd === 'state') {
      if (c.value === 'listening') sim.color = 'off';
      setState(c.value);
    }
    return reply(true, 'cmd', c.cmd);
  }

  // Same light logic as updateLights() in the sketch
  function draw() {
    var age = Date.now() - sim.since;
    if ((sim.state === 'error' && age >= 2400) || (sim.state === 'thinking' && age >= 5000)) setState('idle');
    var t = Date.now() - sim.since;
    var on = { red: false, yellow: false, green: false };
    if (sim.state === 'listening') on.red = true;
    else if (sim.state === 'thinking') on.red = t % 300 < 150;
    else if (sim.state === 'error') on.red = t % 1200 < 600 && t % 200 < 100;
    else if (sim.color !== 'off') on[sim.color] = true;
    else on.red = t % 2000 < 80;
    Object.keys(on).forEach(function (c) { $('lamp-' + c).classList.toggle('on', on[c]); });
    var rad = sim.angle * Math.PI / 180; // 0 degrees points left
    $('arm').setAttribute('x2', (70 - 56 * Math.cos(rad)).toFixed(1));
    $('arm').setAttribute('y2', (70 - 56 * Math.sin(rad)).toFixed(1));
    $('angle').textContent = 'servo ' + sim.angle + '°';
    $('state').textContent = sim.state;
    $('presence').textContent = sim.present ? 'someone is here' : 'nobody near';
  }
  setInterval(draw, 50);

  $('cm').addEventListener('input', function () {
    sim.cm = Number(this.value);
    $('cm-out').textContent = sim.cm + ' cm';
    var present = sim.cm <= 50;
    if (!present && sim.present) { stopWave(); sim.color = 'off'; setState('idle'); }
    sim.present = present;
    draw();
  });

  // ---------- log and send ----------

  var lastCommand = '';

  function log(line) {
    var el = $('log');
    el.textContent += line + '\n';
    el.textContent = el.textContent.split('\n').slice(-60).join('\n');
    el.scrollTop = el.scrollHeight;
  }

  // One command goes to the drawing and, if connected, to the Uno
  function send(command) {
    var json = JSON.stringify(command);
    if (command.cmd !== 'state') {
      lastCommand = json;
      $('copy-last').disabled = !navigator.clipboard;
    }
    log('sim  > ' + json);
    log('sim  < ' + JSON.stringify(simHandle(command)));
    draw();
    writeSerial(json);
  }

  $('copy-last').addEventListener('click', function () {
    var button = this;
    navigator.clipboard.writeText(lastCommand).then(
      function () { button.textContent = 'Copied ✓'; },
      function () { button.textContent = 'Copy failed'; });
    setTimeout(function () { button.textContent = 'Copy last command'; }, 2000);
  });

  function say(text) {
    var command = parse(text);
    if (command) {
      $('heard').textContent = 'Heard: “' + text.trim() + '” → ' + JSON.stringify(command);
      send(command);
    } else {
      $('heard').textContent = 'Heard: “' + text.trim() + '”. That is not a command.';
      send({ cmd: 'state', value: 'error' });
    }
  }

  Array.from(document.querySelectorAll('[data-say]')).forEach(function (b) {
    b.addEventListener('click', function () { say(b.dataset.say); });
  });

  // ---------- speech ----------

  var Recognition = window.SpeechRecognition || window.webkitSpeechRecognition;
  var talk = $('talk');
  var recognition = null; // the session in progress
  var handled = false;
  var failed = false;

  function startListening() {
    if (!Recognition || recognition) return;
    handled = failed = false;
    var r = new Recognition();
    r.lang = 'en-US';
    r.continuous = true;
    r.onresult = function (event) {
      for (var i = event.resultIndex; i < event.results.length; i++) {
        if (event.results[i].isFinal) { handled = true; say(event.results[i][0].transcript); }
      }
    };
    r.onerror = function (event) {
      failed = true;
      var messages = {
        'not-allowed': 'The microphone is blocked. Allow it in the address bar.',
        'service-not-allowed': 'This browser does not allow speech recognition. Use Chrome.',
        'audio-capture': 'No microphone found.',
        'network': 'The speech service is not reachable.',
        'no-speech': 'I heard nothing. Hold the button while you speak.'
      };
      $('heard').textContent = messages[event.error] || 'Speech error: ' + event.error;
    };
    r.onend = function () {
      recognition = null;
      talk.classList.remove('active');
      if (!handled) send({ cmd: 'state', value: failed ? 'error' : 'idle' });
    };
    try { r.start(); } catch (e) { $('heard').textContent = 'Could not start the microphone.'; return; }
    recognition = r;
    talk.classList.add('active');
    $('heard').textContent = 'Listening…';
    send({ cmd: 'state', value: 'listening' });
  }

  function stopListening() {
    if (!recognition || !talk.classList.contains('active')) return;
    talk.classList.remove('active');
    if (!handled) send({ cmd: 'state', value: 'thinking' });
    recognition.stop();
  }

  if (Recognition) {
    talk.addEventListener('pointerdown', function (e) {
      if (e.button !== 0) return;
      talk.setPointerCapture(e.pointerId);
      startListening();
    });
    talk.addEventListener('pointerup', stopListening);
    talk.addEventListener('pointercancel', stopListening);
    talk.addEventListener('keydown', function (e) {
      if ((e.key === ' ' || e.key === 'Enter') && !e.repeat) { e.preventDefault(); startListening(); }
    });
    talk.addEventListener('keyup', function (e) {
      if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); stopListening(); }
    });
    talk.addEventListener('blur', stopListening);
    talk.addEventListener('contextmenu', function (e) { e.preventDefault(); }); // long press on phones
  } else {
    talk.disabled = true;
    $('heard').textContent = 'This browser has no speech recognition. Use Chrome, or the command buttons.';
  }

  // ---------- real Uno over Web Serial ----------

  var port = null, reader = null, writer = null, ready = false;
  var connect = $('connect');

  function showHardware(connected, message) {
    $('hw-badge').textContent = connected ? 'CONNECTED' : 'NOT CONNECTED';
    $('hw-badge').classList.toggle('live', connected);
    connect.textContent = connected ? 'Disconnect' : 'Connect Uno';
    $('hw-status').textContent = message;
  }

  function writeSerial(json) {
    if (!writer || !ready) return;
    log('uno  > ' + json);
    writer.write(new TextEncoder().encode(json + '\n')).catch(function () {});
  }

  function fromUno(line) {
    log('uno  < ' + line);
    var message;
    try { message = JSON.parse(line); } catch (e) { return; }
    if (message.event === 'ready') ready = true;
    // The physical button works as push-to-talk for this page
    if (message.event === 'listening') startListening();
    if (message.event === 'released') stopListening();
    if (message.ok === false) $('hw-status').textContent = 'The Uno refused the command: ' + message.error;
    else if (message.ok) $('hw-status').textContent = 'The Uno accepted the command.';
  }

  async function readLoop() {
    var decoder = new TextDecoder();
    var buffer = '';
    try {
      while (true) {
        var chunk = await reader.read();
        if (chunk.done) break;
        buffer += decoder.decode(chunk.value, { stream: true });
        var lines = buffer.split('\n');
        buffer = lines.pop();
        lines.forEach(function (l) { if (l.trim()) fromUno(l.trim()); });
      }
    } catch (e) {
      log('uno  ! ' + e.message);
    }
    await disconnect('The Uno disconnected.');
  }

  async function disconnect(message) {
    if (!port) return;
    var old = port;
    port = null;
    ready = false;
    try { await reader.cancel(); } catch (e) {}
    try { reader.releaseLock(); } catch (e) {}
    try { writer.releaseLock(); } catch (e) {}
    reader = writer = null;
    try { await old.close(); } catch (e) {}
    showHardware(false, message);
  }

  if (!('serial' in navigator)) {
    connect.disabled = true;
    $('hw-status').textContent = 'This browser has no Web Serial. Use desktop Chrome or Edge.';
  } else {
    connect.addEventListener('click', async function () {
      if (port) return disconnect('Disconnected.');
      try {
        var chosen = await navigator.serial.requestPort();
        await chosen.open({ baudRate: 9600 });
        port = chosen;
        reader = port.readable.getReader();
        writer = port.writable.getWriter();
      } catch (e) {
        showHardware(false, 'Not connected: ' + e.message);
        return;
      }
      showHardware(true, 'Connected. Waiting for the Uno to restart…');
      readLoop();
      // Opening the port restarts most Unos. Boards that do not restart send no "ready".
      var opened = port;
      setTimeout(function () {
        if (port !== opened) return;
        ready = true;
        writeSerial('{"cmd":"status"}');
      }, 2500);
    });
  }

  draw();
})();
