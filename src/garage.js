// The garage: which bike you ride and how it is set up. Every bike is the numbers in config.js with
// some of them changed.
import { bikeConfig, wetRoad } from './config.js';
import { createBike, stepBike, shift, lookUp } from './physics.js';

// paint: colour of the bike. voice: how the engine sounds, see engine.js.
export const BIKES = {
  super: {
    numbers: {},                      // config.js is this bike
    paint: 0xc4161c,
    voice: { charger: 1, pipes: 1, fires: [0, 0.25, 0.5, 0.75] },
  },
  // A litre superbike: about 210 hp, lighter, and no supercharger.
  litre: {
    numbers: {
      mass: 245, wheelbase: 1.44, cgToRear: 0.76, cgHeight: 0.615, dragArea: 0.3, ramAir: 0.04,
      torqueCurve: [[1000, 45], [2000, 60], [4000, 80], [6000, 92], [8000, 104], [10000, 112], [11000, 114],
        [12000, 113], [13000, 111], [13500, 110], [14500, 98]],
      engineBrakeAtRedline: 25, engineInertia: 0.017, launchRpm: 7500,
      gears: [2.6, 2.05, 1.71, 1.5, 1.36, 1.27], primaryRatio: 1.65, finalRatio: 2.55,
      maxBrakeForce: 2360, pullHelp: 115, rollStart: 105, rollIn: 46, rollUp: 74, rollFlip: 122,
    },
    paint: 0x1450c8,
    voice: { charger: 0, pipes: 1.12, fires: [0, 0.375, 0.625, 0.75] },    // uneven firing: a deep growl
  },
  // A 600: about 120 hp that you have to rev, and the lightest to throw around.
  light: {
    numbers: {
      mass: 235, wheelbase: 1.375, cgToRear: 0.715, cgHeight: 0.605, dragArea: 0.29, ramAir: 0.03,
      torqueCurve: [[1000, 22], [2000, 32], [4000, 42], [6000, 49], [8000, 56], [10000, 63], [11500, 65.5],
        [13000, 64], [14000, 61], [15000, 54]],
      redlineRpm: 15000, launchRpm: 9500, engineBrakeAtRedline: 21, engineInertia: 0.012,
      gears: [2.615, 2, 1.666, 1.444, 1.304, 1.208], primaryRatio: 2.111, finalRatio: 2.625,
      maxBrakeForce: 2270, pullHelp: 105, rollStart: 112, rollIn: 50, rollUp: 79, rollFlip: 130,
    },
    paint: 0xe8b80c,
    voice: { charger: 0, pipes: 0.8, fires: [0, 0.25, 0.5, 0.75] },
  },
};

// Set-up: each choice multiplies some of the numbers.
export const SETUPS = {
  suspension: {
    soft: { springRate: 0.85, springDamping: 0.9 },
    normal: {},
    hard: { springRate: 1.2, springDamping: 1.15 },
  },
  gearing: { short: { finalRatio: 1.08 }, normal: {}, long: { finalRatio: 0.93 } },
  power: { rain: 0.7, normal: 1, tuned: 1.1 },
};

const pick = (choices, name, normal) => (Object.hasOwn(choices, name) ? choices[name] : choices[normal]);
export const chosenBike = (options) => pick(BIKES, options.bike, 'super');

// The numbers for the physics. options: { bike, suspension, gearing, power, road }
export function makeConfig(options) {
  const { numbers } = chosenBike(options);
  const cfg = { ...bikeConfig, ...numbers };
  if (options.road === 'wet') {
    Object.assign(cfg, wetRoad);
    // These belong to the bike as much as to the road, so a light bike keeps its difference.
    for (const key of ['maxBrakeForce', 'rollIn', 'rollFlip']) {
      if (numbers[key]) cfg[key] = wetRoad[key] * numbers[key] / bikeConfig[key];
    }
  }
  for (const setup of ['suspension', 'gearing']) {
    const change = pick(SETUPS[setup], options[setup], 'normal');
    for (const key in change) cfg[key] *= change[key];
  }
  const power = pick(SETUPS.power, options.power, 'normal');
  if (power !== 1) cfg.torqueCurve = cfg.torqueCurve.map(([rpm, torque]) => [rpm, torque * power]);
  return cfg;
}

// Ride it on a straight dry road, full gas: horsepower, 0-100 km/h in seconds and top speed in km/h.
export function measure(options) {
  const cfg = { ...makeConfig({ ...options, road: 'dry' }), railDistance: 1e9 };
  const DT = 1 / 240;
  let power = 0;
  for (let rpm = 1000; rpm <= cfg.redlineRpm; rpm += 100) {
    power = Math.max(power, lookUp(rpm, cfg.torqueCurve) * rpm * 2 * Math.PI / 60 / 745.7);
  }
  const bike = createBike();
  let to100 = 0; let top = 0;
  for (let t = 0; t < 70; t += DT) {
    if (bike.rpm > cfg.redlineRpm * 0.965 && bike.shiftTimer === 0 && bike.gear < 6) shift(bike, 1, cfg);
    stepBike(bike, { throttle: Math.min(1, t * 4), brake: 0, steer: 0 }, cfg, DT);
    if (!to100 && bike.speed * 3.6 >= 100) to100 = t;
    top = Math.max(top, bike.speed * 3.6);
  }
  return { power: Math.round(power), to100, top: Math.round(top) };
}
