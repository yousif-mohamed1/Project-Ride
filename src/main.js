// The game loop: read input -> physics -> draw.
import { bikeConfig, wetConfig, feelConfig, soundConfig } from './config.js';
import { createBike, stepBike, shift } from './physics.js';
import { roadCurvature, groundUnder } from './road.js';
import { createInput } from './input.js';
import { createScene } from './scene.js';
import { createDashboard } from './dashboard.js';
import { createSound } from './sound.js';
import { createMenu, loadOptions } from './menu.js';

const STEP = 1 / 240;   // physics always runs at 240 steps per second

const options = loadOptions();
const feel = { ...feelConfig };
let cfg = bikeConfig;     // changes when the road gets wet
let bike = createBike();
let previous = { ...bike };
const dashboard = createDashboard();
const scene = createScene(document.getElementById('view'), cfg, feel);
const sound = createSound(cfg, soundConfig);
const label = (id, text) => { document.getElementById(id).textContent = text; };

// Use the choices from the menu.
function applyOptions() {
  const wet = options.road === 'wet';
  cfg = wet ? wetConfig : bikeConfig;
  scene.setWet(wet);
  scene.chooseCamera(options.camera);
  feel.cameraShake = options.shake === 'on' ? feelConfig.cameraShake : 0;
  sound.setVolume(options.volume / 100);
  label('road', options.road);
  label('camera', options.camera);
}

function restart() {
  bike = createBike();
  previous = { ...bike };
  dashboard.reset();
}

const menu = createMenu(options, {
  onChange: applyOptions,
  onPlay: () => { input.enable(true); sound.pause(false); },
  onPause: () => { input.enable(false); sound.pause(true); },
  onRestart: restart,
});
// The keys change the same choices, so the menu always shows the truth.
const choose = (key, value) => { options[key] = value; menu.save(); applyOptions(); };
const input = createInput({
  onShift: (direction) => shift(bike, direction, cfg),
  onCamera: () => choose('camera', scene.nextCamera()),
  onMute: () => label('sound', sound.toggleMute() ? 'off' : 'on'),
  onWeather: () => choose('road', options.road === 'wet' ? 'dry' : 'wet'),
  onReset: restart,
});
applyOptions();

let lastTime = performance.now();
let waiting = 0;        // real time not yet simulated

function frame(now) {
  const dt = Math.min((now - lastTime) / 1000, 0.1);
  lastTime = now;
  if (!menu.open) waiting += dt;      // the menu stops time

  while (waiting >= STEP) {
    input.update(STEP);
    previous = { ...bike };
    stepBike(bike, input, cfg, STEP, roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase, bike.x));
    dashboard.record(bike, STEP);
    waiting -= STEP;
  }

  // Blend between the last two steps so motion looks smooth on any monitor.
  const blend = waiting / STEP;
  const view = { ...bike, throttle: input.throttle, brake: input.brake, braking: input.brake > 0.05 };
  for (const key of ['distance', 'travelled', 'x', 'heading', 'lean', 'riderLean', 'steerAngle', 'wobble', 'wheelie', 'slide',
    'bodyFront', 'bodyRear', 'wheelFront', 'wheelRear']) {
    view[key] = previous[key] + (bike[key] - previous[key]) * blend;
  }
  scene.draw(view, menu.open && bike.speed > 0 ? 0 : dt);     // paused: hold the picture still
  dashboard.draw(bike, cfg);
  sound.update(bike, input, options.camera === 'Helmet', cfg === wetConfig);
  requestAnimationFrame(frame);
}

// Loading: draw the first picture (which prepares the graphics card), then wait for the sound.
menu.loading(0.3, 'Building the road...');
requestAnimationFrame((now) => {
  frame(now);
  menu.loading(0.7, 'Loading the engine sound...');
  sound.ready.finally(() => {
    menu.loading(1, 'Ready');
    menu.ready();
  });
});
