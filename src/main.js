// The game loop: read input -> physics -> draw.
import { bikeConfig as cfg, feelConfig, soundConfig } from './config.js';
import { createBike, stepBike, shift } from './physics.js';
import { roadCurvature, groundUnder } from './road.js';
import { createInput } from './input.js';
import { createScene } from './scene.js';
import { createDashboard } from './dashboard.js';
import { createSound } from './sound.js';

const STEP = 1 / 240;   // physics always runs at 240 steps per second

let bike = createBike();
let previous = { ...bike };
const dashboard = createDashboard(cfg);
const scene = createScene(document.getElementById('view'), cfg, feelConfig);
const sound = createSound(cfg, soundConfig);
const cameraName = document.getElementById('camera');
const input = createInput({
  onShift: (direction) => shift(bike, direction, cfg),
  onCamera: () => { cameraName.textContent = scene.nextCamera(); },
  onMute: () => { document.getElementById('sound').textContent = sound.toggleMute() ? 'off' : 'on'; },
  onReset: () => { bike = createBike(); previous = { ...bike }; dashboard.reset(); },
});

let lastTime = performance.now();
let waiting = 0;        // real time not yet simulated

function frame(now) {
  const dt = Math.min((now - lastTime) / 1000, 0.1);
  lastTime = now;
  waiting += dt;

  while (waiting >= STEP) {
    input.update(STEP);
    previous = { ...bike };
    stepBike(bike, input, cfg, STEP, roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase));
    dashboard.record(bike, STEP);
    waiting -= STEP;
  }

  // Blend between the last two steps so motion looks smooth on any monitor.
  const blend = waiting / STEP;
  const view = { ...bike, throttle: input.throttle, brake: input.brake, braking: input.brake > 0.05 };
  for (const key of ['distance', 'travelled', 'x', 'heading', 'lean', 'riderLean', 'steerAngle', 'wheelie',
    'bodyFront', 'bodyRear', 'wheelFront', 'wheelRear']) {
    view[key] = previous[key] + (bike[key] - previous[key]) * blend;
  }
  scene.draw(view, dt);
  dashboard.draw(bike);
  sound.update(bike, input, cameraName.textContent === 'Helmet');
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);
