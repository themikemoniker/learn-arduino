(function () {
  var KEY = 'learn-arduino:done:v2'; // v2: the voice device lessons
  var memory = {}; // used when localStorage is blocked

  function load() {
    try { return JSON.parse(localStorage.getItem(KEY)) || {}; }
    catch (e) { return memory; }
  }
  function save(done) {
    memory = done;
    try { localStorage.setItem(KEY, JSON.stringify(done)); } catch (e) {}
    render();
  }
  function all(sel, root) { return Array.from((root || document).querySelectorAll(sel)); }

  var lesson = document.body.dataset.lesson;
  var doneButton = document.querySelector('.done');
  var reset = document.querySelector('.reset');

  function render() {
    var done = load();
    var ticks = all('[data-tick]');
    ticks.forEach(function (t) { t.hidden = !done[t.dataset.tick]; });
    var progress = document.querySelector('.progress');
    if (progress) {
      var n = ticks.filter(function (t) { return !t.hidden; }).length;
      progress.textContent = n + ' of ' + ticks.length + ' lessons complete';
      reset.hidden = n === 0;
    }
    if (doneButton) doneButton.textContent = done[lesson] ? 'Completed ✓ (tap to undo)' : 'Mark lesson complete';
  }

  if (reset) reset.addEventListener('click', function () {
    if (confirm('Clear all completion ticks?')) save({});
  });
  if (doneButton) doneButton.addEventListener('click', function () {
    var done = load();
    if (done[lesson]) delete done[lesson]; else done[lesson] = true;
    save(done);
  });

  // Reveal one step at a time
  var steps = all('.step');
  steps.forEach(function (step, i) {
    if (i === 0) return;
    step.hidden = true;
  });
  steps.slice(0, -1).forEach(function (step, i) {
    var next = document.createElement('button');
    next.type = 'button';
    next.className = 'next';
    next.textContent = 'Next →';
    next.addEventListener('click', function () {
      next.hidden = true;
      var target = steps[i + 1];
      target.hidden = false;
      var heading = target.querySelector('h2');
      heading.tabIndex = -1;
      heading.focus({ preventScroll: true });
      target.scrollIntoView({ behavior: 'smooth' });
    });
    step.appendChild(next);
  });

  // Show the real files from circuits/, so the page never drifts from the repo
  all('code[data-src]').forEach(function (code) {
    fetch(code.dataset.src).then(function (r) {
      if (!r.ok) throw new Error(r.status);
      return r.text();
    }).then(function (text) {
      code.textContent = text;
      var button = code.closest('.file').querySelector('.copy');
      button.hidden = !navigator.clipboard;
      button.addEventListener('click', function () {
        navigator.clipboard.writeText(text).then(
          function () { button.textContent = 'Copied ✓'; },
          function () { button.textContent = 'Copy failed'; });
        setTimeout(function () { button.textContent = 'Copy'; }, 2000);
      });
    }).catch(function () {});
  });

  var quiz = document.querySelector('.quiz');
  if (quiz) quiz.addEventListener('submit', function (event) {
    event.preventDefault();
    var questions = all('fieldset', quiz);
    var score = 0;
    questions.forEach(function (q) {
      var picked = q.querySelector('input:checked');
      var ok = !!picked && picked.value === q.dataset.answer;
      if (ok) score++;
      var mark = q.querySelector('.mark');
      mark.textContent = ok ? '✓ Correct' : picked ? '✗ Try again' : 'Pick an answer';
      mark.className = 'mark ' + (ok ? 'good' : 'wrong');
    });
    var passed = score === questions.length;
    quiz.querySelector('.result').textContent =
      score + ' of ' + questions.length + (passed ? ' correct. Lesson complete!' : ' correct.');
    if (passed) { var done = load(); done[lesson] = true; save(done); }
  });

  window.addEventListener('pageshow', render);
  render();
})();
