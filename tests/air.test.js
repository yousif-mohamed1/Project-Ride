// Wind, the cars' air, and warm tyres.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike, leanFor } from './bridge/physics.js';
import { createTraffic } from './bridge/traffic.js';

const DT = 1 / 240;
const open = { ...bikeConfig, railDistance: 1e9 };
const FLAT = { front: 0, rear: 0, slope: 0 };

test('behind a truck there is less wind, so the bike pulls harder', () => {
  const speeds = (wake) => {
    const bike = { ...createBike(), speed: 200 / 3.6, gear: 5 };
    for (let t = 0; t < 4; t += DT) stepBike(bike, { throttle: 1, brake: 0 }, open, DT, 0, { ...FLAT, wake });
    return bike.speed * 3.6;
  };
  const alone = speeds(0); const behind = speeds(12);
  console.log(`4 s of full gas from 200 km/h: ${alone.toFixed(0)} km/h alone, ${behind.toFixed(0)} km/h behind a truck`);
  assert.ok(behind > alone + 3 && behind < alone + 30);
});

test('the air behind a car fades with distance and to the side, without jumps', () => {
  const traffic = createTraffic(1, { seed: 3, distance: 0 });
  const [car] = traffic.cars;
  const at = (back, side, speed = 60) => traffic.air({ ...createBike(), distance: car.distance - car.length / 2 - 1 - back, x: car.x + side, speed });
  assert.ok(at(1, 0).wake > at(10, 0).wake && at(10, 0).wake > at(40, 0).wake);
  assert.ok(at(200, 0).wake < 0.01);
  assert.equal(at(3, 4).wake, 0);
  let before = at(3, 0).wake;
  for (let side = 0.02; side < 4; side += 0.02) { const now = at(3, side).wake; assert.ok(Math.abs(now - before) < 0.5); before = now; }
});

test('a side gust moves the bike a little and never throws it down', () => {
  const bike = { ...createBike(), speed: 70, gear: 6 };
  let most = 0;
  for (let t = 0; t < 6; t += DT) {
    bike.speed = 70;
    stepBike(bike, { throttle: 0.4, brake: 0, steer: 0 }, open, DT, 0, { ...FLAT, gust: t > 1 && t < 1.5 ? 100 : 0 });
    most = Math.max(most, Math.abs(bike.lean) * 57.3);
  }
  // Cossalter: angle = force x time / (mass x speed)
  const angle = Math.atan(100 * 0.5 / (open.mass * 70)); 
  assert.ok(Math.abs(bike.heading - angle) < 0.5 * angle, `${bike.heading} ${angle}`);
  assert.ok(most > 0.005 && most < 2 && Math.abs(bike.lean) * 57.3 < 0.05);
});

test('tyres warm up by riding hard, cool down on the straight, and cold or hot ones hold less', () => {
  const lean = (heat) => {
    const bike = { ...createBike(), speed: 35, gear: 4, frontHeat: heat, rearHeat: heat };
    for (let t = 0; t < 3; t += DT) { bike.speed = 35; stepBike(bike, { throttle: 0.2, brake: 0, steer: 1 }, open, DT); }
    return bike.lean * 57.3;
  };
  assert.ok(lean(-55) < lean(0) - 1 && lean(55) < lean(0) - 1);
  const bike = { ...createBike(), speed: 40, gear: 3, frontHeat: -30, rearHeat: -30 };
  let time = 0;
  for (; time < 60; time += DT) {
    const part = time % 12;                       // gas, brake, lean one way, lean the other way
    if (bike.speed < 15) bike.speed = 40;
    stepBike(bike, { throttle: part < 4 ? 1 : 0.4, brake: part > 4 && part < 6 ? 0.8 : 0, steer: part > 8 ? 0.8 : part > 6 ? -0.8 : 0 }, open, DT);
  }
  console.log(`after a minute of hard riding from 50 C: front ${(75 + bike.frontHeat).toFixed(0)} C, back ${(75 + bike.rearHeat).toFixed(0)} C`);
  assert.ok(bike.frontHeat > -15 && bike.frontHeat < 35 && bike.rearHeat > -15 && bike.rearHeat < 45);
  const hot = bike.rearHeat;
  for (let t = 0; t < 60; t += DT) { bike.speed = 30; stepBike(bike, { throttle: 0, brake: 0, clutch: true }, open, DT); }
  assert.ok(bike.rearHeat < hot);
  // In the rain nothing overheats and nothing freezes.
  const rain = { ...createBike(), speed: 30, gear: 4 };
  for (let t = 0; t < 120; t += DT) { rain.speed = 30; stepBike(rain, { throttle: 0.4, brake: 0, steer: t % 8 < 4 ? 0.6 : -0.6 }, { ...wetConfig, railDistance: 1e9 }, DT); }
  assert.ok(Math.abs(rain.rearHeat) < 35 && Math.abs(rain.frontHeat) < 35, `${rain.frontHeat} ${rain.rearHeat}`);
});

test('at high speed the wind makes the front light', () => {
  const lean = leanFor(0.6, open);
  const room = (speed) => { const bike = { ...createBike(), speed, gear: 6 }; for (let t = 0; t < 1; t += DT) { bike.speed = speed; stepBike(bike, { throttle: 0.8, brake: 0 }, open, DT); } return bike.frontRoom; };
  assert.ok(lean > 0.5 && room(83) < 0.75 * room(20));
});
