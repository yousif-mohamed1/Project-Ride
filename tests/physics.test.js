import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as cfg } from '../src/config.js';
import { createBike, stepBike, shift, rpmFromSpeed, torqueAt } from '../src/physics.js';

const DT = 1 / 240;
const KMH = 3.6;

// Full-throttle run, shifting up near the redline. Stops at a speed or a time.
function run({ untilKmh = Infinity, seconds = 120 }) {
  const bike = createBike();
  let time = 0;
  while (time < seconds && bike.speed * KMH < untilKmh) {
    if (bike.rpm > 14000) shift(bike, 1, cfg);
    stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT);
    time += DT;
  }
  return { bike, time };
}

test('peak power is about 200 hp', () => {
  let peak = 0;
  for (let rpm = 1000; rpm <= cfg.redlineRpm; rpm += 50) {
    peak = Math.max(peak, torqueAt(rpm, cfg.torqueCurve) * rpm * 2 * Math.PI / 60 / 745.7);
  }
  console.log(`peak power: ${peak.toFixed(0)} hp`);
  assert.ok(peak > 190 && peak < 210);
});

test('0-100 km/h takes about 3 seconds', () => {
  const { time } = run({ untilKmh: 100 });
  console.log(`0-100: ${time.toFixed(2)} s, 0-200: ${run({ untilKmh: 200 }).time.toFixed(2)} s`);
  assert.ok(time > 2.7 && time < 3.3);
});

test('top speed is about 300 km/h', () => {
  const { bike } = run({ seconds: 120 });
  console.log(`top speed: ${(bike.speed * KMH).toFixed(0)} km/h in gear ${bike.gear}`);
  assert.ok(bike.speed * KMH > 290 && bike.speed * KMH < 310);
});

test('2nd gear pulls much harder than 6th at 100 km/h', () => {
  const accelerationIn = (gear) => {
    const bike = { ...createBike(), speed: 100 / KMH, gear };
    stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT);
    return bike.acceleration;
  };
  console.log(`at 100 km/h: 2nd ${accelerationIn(2).toFixed(1)}, 6th ${accelerationIn(6).toFixed(1)} m/s^2`);
  assert.ok(accelerationIn(2) > 1.8 * accelerationIn(6));
});

test('brakes stop the bike from 100 km/h in a realistic distance, and it stays stopped', () => {
  const bike = { ...createBike(), speed: 100 / KMH, gear: 3 };
  for (let t = 0; t < 6; t += DT) stepBike(bike, { throttle: 0, brake: 1 }, cfg, DT);
  console.log(`100-0: ${bike.distance.toFixed(1)} m`);
  assert.equal(bike.speed, 0);
  assert.ok(bike.distance > 33 && bike.distance < 45);
});

test('releasing the throttle slows more in a low gear', () => {
  const coast = (gear) => {
    const bike = { ...createBike(), speed: 100 / KMH, gear };
    for (let t = 0; t < 2; t += DT) stepBike(bike, { throttle: 0, brake: 0 }, cfg, DT);
    return bike.speed;
  };
  assert.ok(coast(2) < coast(6));
  assert.ok(coast(6) < 100 / KMH);
});

test('gearbox refuses gears that do not exist or would over-rev', () => {
  const bike = createBike();
  assert.equal(shift(bike, -1, cfg), false);
  bike.gear = 6;
  assert.equal(shift(bike, 1, cfg), false);
  bike.gear = 2;
  bike.speed = 200 / KMH;
  assert.ok(rpmFromSpeed(bike.speed, 1, cfg) > cfg.redlineRpm);
  assert.equal(shift(bike, -1, cfg), false);
  assert.equal(bike.gear, 2);
});

test('gearbox shifts up and down when the speed allows it', () => {
  const bike = { ...createBike(), speed: 100 / KMH, gear: 3 };
  assert.equal(shift(bike, -1, cfg), true);
  assert.equal(bike.gear, 2);
  assert.equal(shift(bike, 1, cfg), false); // still busy with the last shift
  for (let t = 0; t < 0.1; t += DT) stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT);
  assert.equal(shift(bike, 1, cfg), true);
  assert.equal(bike.gear, 3);
});
