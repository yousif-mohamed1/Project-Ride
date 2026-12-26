// The loading screen and the menu: Play, options, and pause.
const $ = (id) => document.getElementById(id);
const SAVED = 'moto-game-options';

// What the player chose last time, or these the first time.
export function loadOptions() {
  const options = { road: 'dry', traffic: 'light', crashes: 'on', camera: 'Chase', shake: 'on', engine: 'own', volume: 80 };
  try {
    const saved = JSON.parse(localStorage.getItem(SAVED));
    for (const key in options) if (typeof saved?.[key] === typeof options[key]) options[key] = saved[key];
  } catch { /* nothing saved, or damaged: use the normal ones */ }
  return options;
}

// onChange is called after every change, so you see and hear it at once.
export function createMenu(options, { onChange, onPlay, onPause, onRestart }) {
  const menu = $('menu');
  const form = $('options');
  let open = true;
  let ready = false;
  let started = false;

  const save = () => localStorage.setItem(SAVED, JSON.stringify(options));

  // Show the current choices in the menu.
  function show() {
    for (const key of ['road', 'traffic', 'crashes', 'camera', 'shake', 'engine']) {
      const choice = [...form.elements[key]].find((button) => button.value === options[key]);
      if (choice) choice.checked = true;
    }
    form.elements.volume.value = options.volume;
    $('volumeText').textContent = `${options.volume}%`;
  }

  function setOpen(value) {
    open = value;
    menu.hidden = !open;
    document.body.classList.toggle('inMenu', open);
    if (!open) { document.activeElement?.blur(); return; }
    show();
    $('play').textContent = started ? 'Continue' : 'Play';
    $('restart').hidden = !started;
    $('play').focus();
  }

  function play() {
    if (!ready) return;
    started = true;
    setOpen(false);
    onPlay();
  }

  form.addEventListener('input', ({ target }) => {
    options[target.name] = target.name === 'volume' ? Number(target.value) : target.value;
    show();
    save();
    onChange();
  });
  form.addEventListener('submit', (event) => { event.preventDefault(); play(); });
  $('restart').addEventListener('click', () => { onRestart(); play(); });
  addEventListener('keydown', (event) => {
    if (event.code !== 'Escape' || event.repeat || !started) return;
    if (open) play();
    else { setOpen(true); onPause(); }
  });

  return {
    get open() { return open; },
    // part: 0..1
    loading(part, text) {
      $('loadingFill').style.transform = `scaleX(${part})`;
      $('loadingText').textContent = text;
    },
    // Everything is loaded: swap the loading screen for the menu.
    ready(hasRecording) {
      $('engineChoice').hidden = !hasRecording;
      ready = true;
      $('loading').hidden = true;
      setOpen(true);
    },
    save,
  };
}
