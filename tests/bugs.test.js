// Problems that were found and fixed once. They must never come back.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';

const DT = 1 / 240;
const open = { ...bikeConfig, railDistance: 1e9 };

test('a bike that stopped against the rail can ride away in any gear', () => {
  for (const cfg of [bikeConfig, wetConfig]) for (const gear of [1, 2, 3, 4]) {
    const bike = { ...createBike(), x: cfg.railDistance, speed: 0, gear };
    for (let t = 0; t < 6 && bike.x > 6; t += DT) stepBike(bike, { throttle: 1, brake: 0, steer: t > 1.5 ? -0.6 : 0 }, cfg, DT);
    assert.ok(bike.x <= 6 && bike.speed > 4, `gear ${gear}: x ${bike.x}, ${bike.speed} m/s`);
  }
});

test('gas and brake together always slow down', () => {
  for (const cfg of [open, { ...wetConfig, railDistance: 1e9 }]) for (const gear of [1, 3]) for (const kmh of [0, 60, 150]) {
    const bike = { ...createBike(), speed: kmh / 3.6, gear };
    for (let t = 0; t < 3; t += DT) stepBike(bike, { throttle: 1, brake: 1 }, cfg, DT);
    assert.ok(bike.speed * 3.6 <= Math.max(1, kmh - 40), `${kmh} -> ${bike.speed * 3.6}`);
  }
});

test('the bars stay almost straight while the front wheel is light', () => {
  const bike = createBike(); let most = 0;
  for (let t = 0; t < 5; t += DT) { stepBike(bike, { throttle: 1, brake: 0 }, open, DT); most = Math.max(most, Math.abs(bike.wobble) * 57.3); }
  assert.ok(most < 3, `${most}`);
});

test('riding the wrong way: the rail does not spin the bike, and downhill is downhill', () => {
  for (const degrees of [174, 364, -356, 186]) {
    const bike = { ...createBike(), x: Math.sin(degrees / 57.3) > 0 ? 7.9 : -7.9, speed: 14, heading: degrees / 57.3, gear: 2 };
    for (let t = 0; t < 1; t += DT) stepBike(bike, { throttle: 0.5, brake: 0 }, bikeConfig, DT);
    assert.ok(Math.abs(bike.heading * 57.3 - Math.round(degrees / 180) * 180) < 2 && bike.speed > 5, `${degrees}: ${bike.heading * 57.3}`);
  }
  const bike = { ...createBike(), speed: 14, heading: Math.PI };
  for (let t = 0; t < 3; t += DT) stepBike(bike, { throttle: 0, brake: 0, clutch: true }, open, DT, 0, { front: 0, rear: 0, slope: 0.08, waterFront: 0, waterRear: 0 });
  assert.ok(bike.speed > 14);
});

test('without ABS a full squeeze locks the front on a wet road, half does not', () => {
  const stop = (abs, brake) => {
    const bike = { ...createBike(), speed: 36, gear: 4 };
    const cfg = { ...wetConfig, railDistance: 1e9, crashes: 1, pitchControl: abs, abs };
    for (let t = 0; t < 3 && !bike.fallen; t += DT) stepBike(bike, { throttle: 0, brake: Math.min(brake, t * 4) }, cfg, DT);
    return bike.fallen;
  };
  assert.equal(stop(0, 1), 1);
  assert.equal(stop(0, 0.5), 0);
  assert.equal(stop(1, 1), 0);
});
