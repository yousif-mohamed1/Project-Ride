// The game loop: read input -> physics -> draw.
import { bikeConfig, mouseConfig, feelConfig, soundConfig } from './config.js';
import { createBike, stepBike, shift, startCrash, stepCrash } from './physics.js';
import { roadCurvature, groundUnder } from './road.js';
import { createTraffic, CARS } from './traffic.js';
import { createInput } from './input.js';
import { createScene } from './scene.js';
import { createDashboard } from './dashboard.js';
import { createSound } from './sound.js';
import workletUrl from './soundWorklet.js?worker&url';
import { makeConfig, chosenBike } from './garage.js';
import { createMenu, loadOptions } from './menu.js';

const STEP = 1 / 240;   // physics always runs at 240 steps per second

const options = loadOptions();
const feel = { ...feelConfig };
let cfg = bikeConfig;     // changes when the road gets wet
// The tyres are only a bit warm at the start. A few corners and brakes bring them to full grip.
const newBike = () => Object.assign(createBike(), { frontHeat: -25, rearHeat: -25 });
let bike = newBike();
let previous = { ...bike };
let crash = null;         // where the bike and the rider are after a fall
let crashBefore = null;
let traffic = createTraffic(0);
let ridden = '';          // the bike and set-up the times on screen are for
let trafficFor = '';      // the choices this traffic was made for
const dashboard = createDashboard();
const scene = createScene(document.getElementById('view'), cfg, feel);
const sound = createSound(cfg, soundConfig, workletUrl);
const label = (id, text) => { document.getElementById(id).textContent = text; };

// Use the choices from the menu.
function applyOptions() {
  const wet = options.road === 'wet';
  cfg = { ...makeConfig(options), crashes: options.crashes === 'off' ? 0 : 1 };
  if (options.crashes === 'hard') Object.assign(cfg, { tractionSlip: 1, pitchControl: 0, abs: 0 });       // all electronics switched off
  const mouse = options.steering !== 'keyboard';
  if (mouse) Object.assign(cfg, mouseConfig[options.assist]);
  input.steerWith(options.steering, options.sensitivity);
  document.getElementById('leanBar').hidden = !mouse;
  // Times belong to one bike and one set-up.
  const garage = [options.bike, options.gearing, options.power].join();
  if (garage !== ridden) { ridden = garage; dashboard.reset(); }
  const { paint, voice } = chosenBike(options);
  scene.setPaint(paint);
  sound.useBike(cfg, voice);
  if (trafficFor !== options.traffic + options.road) {
    trafficFor = options.traffic + options.road;
    fillRoad();
  }
  scene.setWet(wet);
  scene.chooseCamera(options.camera);
  feel.cameraShake = options.shake === 'on' ? feelConfig.cameraShake : 0;
  sound.useRecording(options.engine === 'recorded');
  sound.setVolume(options.volume / 100);
  label('road', options.road);
  label('camera', options.camera);
}

function fillRoad() {
  traffic = createTraffic(CARS[options.traffic], { distance: bike.distance, careful: options.road === 'wet' ? 0.85 : 1 });
}

// Back on the bike where the rider stopped, or right away with R.
function getUp() {
  const { riderDistance: distance, riderX } = crash;
  bike = newBike();
  const x = Math.max(-5.4, Math.min(5.4, riderX));
  const { front, rear } = groundUnder(distance, cfg.wheelbase, x);
  Object.assign(bike, { distance, x, roadFront: front, roadRear: rear, bodyFront: front, bodyRear: rear, wheelFront: front, wheelRear: rear,
    bodyFrontRate: 0, bodyRearRate: 0, wheelFrontRate: 0, wheelRearRate: 0 });
  previous = { ...bike };
  crash = null;
  input.centre();
}

function fallStep() {
  crashBefore = { ...crash };
  stepCrash(crash, cfg, STEP);
  // The dashboard and the sound still belong to the bike.
  bike.speed = Math.hypot(crash.bikeAlong, crash.bikeAcross);
  bike.lean = 0;
  bike.rpm *= 1 - 2 * STEP;
  const stopped = Math.hypot(crash.riderAlong, crash.riderAcross) < 0.3 && crash.riderUp === 0;
  if ((stopped && crash.time > 3) || crash.time > 9) getUp();
}

function restart() {
  crash = null;
  bike = newBike();
  previous = { ...bike };
  input.centre();
  fillRoad();
  dashboard.reset();
}

const menu = createMenu(options, {
  onChange: applyOptions,
  onPlay: () => { input.enable(true); holdMouse(); sound.pause(false); },
  onPause: () => { input.enable(false); document.exitPointerLock(); sound.pause(true); },
  onRestart: restart,
});
// The keys change the same choices, so the menu always shows the truth.
const choose = (key, value) => { options[key] = value; menu.save(); applyOptions(); };
const input = createInput({
  onShift: (direction) => { if (!crash) shift(bike, direction, cfg); },
  onCamera: () => choose('camera', scene.nextCamera()),
  onMute: () => label('sound', sound.toggleMute() ? 'off' : 'on'),
  onWeather: () => choose('road', options.road === 'wet' ? 'dry' : 'wet'),
  onReset: () => (crash ? getUp() : restart()),
});
applyOptions();

// While you steer with the mouse the game keeps the pointer, so it cannot leave the window.
// After Esc the system refuses this for about a second, so we ask again.
function holdMouse() {
  if (menu.open || options.steering === 'keyboard' || document.pointerLockElement) return;
  const again = () => setTimeout(holdMouse, 300);
  document.getElementById('view').requestPointerLock({ unadjustedMovement: true })?.catch(again);
}
// The pointer is free again (Esc, or another window): pause.
document.addEventListener('pointerlockchange', () => { if (!document.pointerLockElement) menu.pause(); });

let lastTime = performance.now();
let waiting = 0;        // real time not yet simulated

function frame(now) {
  const dt = Math.min((now - lastTime) / 1000, 0.1);
  lastTime = now;
  if (!menu.open) waiting += dt;      // the menu stops time

  while (waiting >= STEP) {
    input.update(STEP);
    waiting -= STEP;
    if (crash) {
      fallStep();
      // The drivers stop for whoever lies on the road.
      if (crash) {
        traffic.block(crash);
        traffic.step([
          { distance: crash.riderDistance, x: crash.riderX, speed: Math.max(0, crash.riderAlong), length: 2, width: 1.6 },
          { distance: crash.bikeDistance, x: crash.bikeX, speed: Math.max(0, crash.bikeAlong), length: 2.2, width: 1.6 }], STEP);
      }
      continue;
    }
    previous = { ...bike };
    stepBike(bike, input, cfg, STEP, roadCurvature(bike.distance), { ...groundUnder(bike.distance, cfg.wheelbase, bike.x), ...traffic.air(bike) });
    dashboard.record(bike, STEP);
    traffic.step([{ distance: bike.distance, x: bike.x, speed: bike.speed, length: 2, width: 0.7 }], STEP);
    const left = traffic.touch(bike, cfg);
    if (bike.fallen) { crash = startCrash(bike, left < 0 ? bike.speed * 0.6 : left); crashBefore = { ...crash }; }
  }

  // Blend between the last two steps so motion looks smooth on any monitor.
  const blend = waiting / STEP;
  const view = { ...bike, throttle: input.throttle, brake: input.brake, braking: input.brake > 0.05, cars: traffic.cars, behind: (1 - blend) * STEP };
  for (const key of ['distance', 'travelled', 'x', 'heading', 'lean', 'riderLean', 'bodySide', 'bodyBack', 'tuck', 'steerAngle', 'wobble', 'wheelie', 'stoppie', 'slide',
    'bodyFront', 'bodyRear', 'wheelFront', 'wheelRear', 'wheelFrontRate', 'wheelRearRate']) {
    view[key] = previous[key] + (bike[key] - previous[key]) * blend;
  }
  if (crash) {
    // The camera follows the rider.
    const now = {};
    for (const key in crash) now[key] = crashBefore[key] + (crash[key] - crashBefore[key]) * blend;
    Object.assign(view, {
      crash: now, distance: now.riderDistance, x: now.riderX, speed: Math.hypot(now.riderAlong, now.riderAcross),
      heading: Math.atan2(now.riderAcross, Math.max(now.riderAlong, 1)), lean: 0, riderLean: 0, sideways: 0, acceleration: 0,
      braking: false, touchingRail: false,
    });
    view.bodyFront = view.bodyRear = groundUnder(now.riderDistance, 0, 0).front;
  }
  scene.draw(view, menu.open && bike.speed > 0 ? 0 : dt);     // paused: hold the picture still
  dashboard.draw(bike, cfg, input.steer);
  sound.update(bike, input, options.camera === 'Helmet', options.road === 'wet', traffic.cars);
  requestAnimationFrame(frame);
}

// Loading: draw the first picture (which prepares the graphics card), then wait for the sound.
menu.loading(0.3, 'Building the road...');
requestAnimationFrame((now) => {
  frame(now);
  menu.loading(0.7, 'Loading the engine sound...');
  sound.ready.then((hasRecording) => {
    menu.loading(1, 'Ready');
    menu.ready(hasRecording);
  });
});
