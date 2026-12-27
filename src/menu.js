// The loading screen and the menu: Play, options, the garage, and pause.
import { measure } from './garage.js';

const $ = (id) => document.getElementById(id);
const SAVED = 'moto-game-options';

// What the player chose last time, or these the first time.
export function loadOptions() {
  const options = { road: 'dry', traffic: 'light', crashes: 'on', camera: 'Chase', shake: 'on', engine: 'own', volume: 80,
    steering: 'keyboard', assist: 'light', sensitivity: 50,
    bike: 'super', suspension: 'normal', gearing: 'normal', power: 'normal' };
  try {
    const saved = JSON.parse(localStorage.getItem(SAVED));
    for (const key in options) if (typeof saved?.[key] === typeof options[key]) options[key] = saved[key];
    if (!['off', 'light', 'strong'].includes(options.assist)) options.assist = 'light';
    if (!['keyboard', 'mouse', 'both'].includes(options.steering)) options.steering = 'keyboard';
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
  let pausedAt = 0;

  const save = () => localStorage.setItem(SAVED, JSON.stringify(options));

  // What the chosen bike and set-up can do. Measured with the real physics, once for each set-up.
  const measured = {};
  function showNumbers() {
    const key = [options.bike, options.gearing, options.power].join();
    const { power, to100, top } = measured[key] ??= measure(options);
    $('bikeNumbers').textContent = `${power} hp    0-100 in ${to100.toFixed(1)} s    ${top} km/h`;
  }
  function showGarage(value) {
    $('garage').hidden = !value;
    $('settings').hidden = value;
    if (value) showNumbers();
    $(value ? 'back' : 'openGarage').focus();
  }

  // Show the current choices in the menu.
  function show() {
    for (const key of ['road', 'traffic', 'crashes', 'camera', 'shake', 'engine', 'steering', 'assist', 'bike', 'suspension', 'gearing', 'power']) {
      const choice = [...form.elements[key]].find((button) => button.value === options[key]);
      if (choice) choice.checked = true;
    }
    form.elements.volume.value = options.volume;
    $('volumeText').textContent = `${options.volume}%`;
    form.elements.sensitivity.value = options.sensitivity;
    $('sensitivityText').textContent = `${options.sensitivity}%`;
    const mouse = options.steering !== 'keyboard';
    $('assistChoice').hidden = $('sensitivityChoice').hidden = !mouse;
    $('leanKeys').innerHTML = { keyboard: '<b>A</b>/<b>D</b> lean', mouse: '<b>Mouse</b> lean', both: '<b>Mouse</b> + <b>A</b>/<b>D</b> lean' }[options.steering];
  }

  function setOpen(value) {
    open = value;
    menu.hidden = !open;
    document.body.classList.toggle('inMenu', open);
    if (!open) { document.activeElement?.blur(); return; }
    show();
    showGarage(false);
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

  function pause() {
    if (open || !started) return;
    pausedAt = performance.now();
    setOpen(true);
    onPause();
  }

  form.addEventListener('input', ({ target }) => {
    options[target.name] = target.type === 'range' ? Number(target.value) : target.value;
    show();
    if (!$('garage').hidden) showNumbers();
    save();
    onChange();
  });
  form.addEventListener('submit', (event) => { event.preventDefault(); play(); });
  $('openGarage').addEventListener('click', () => showGarage(true));
  $('back').addEventListener('click', () => showGarage(false));
  $('restart').addEventListener('click', () => { onRestart(); play(); });
  addEventListener('keydown', (event) => {
    if (event.code !== 'Escape' || event.repeat || !started) return;
    // One press of Esc can also let go of the mouse, which pauses first. Do not undo that.
    if (!open) pause();
    else if (performance.now() - pausedAt > 300) play();
  });

  return {
    get open() { return open; },
    pause,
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
