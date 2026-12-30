import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as cfg } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';
import { roadHeight, roadSlope, groundUnder, LAP } from './bridge/road.js';

const DT = 1 / 240;
const KMH = 3.6;
const ground = (bike) => groundUnder(bike.distance, cfg.wheelbase);

test('the hills are smooth, join up into a lap, and are never too steep', () => {
  assert.ok(Math.abs(roadHeight(LAP - 1e-6)) < 1e-3 && Math.abs(roadHeight(0)) < 1e-9);
  let highest = -99; let lowest = 99; let steepest = 0;
  for (let d = 0; d < LAP + 50; d += 0.25) {
    highest = Math.max(highest, roadHeight(d)); lowest = Math.min(lowest, roadHeight(d));
    steepest = Math.max(steepest, Math.abs(roadSlope(d)));
    assert.ok(Math.abs(roadHeight(d + 0.25) - roadHeight(d)) < 0.04, `step at ${d} m`);
  }
  console.log(`hills from ${lowest.toFixed(1)} to ${highest.toFixed(1)} m, steepest ${(steepest * 100).toFixed(1)}%`);
  assert.ok(steepest > 0.05 && steepest < 0.1);
});

test('uphill slows the bike and downhill speeds it up, by exactly gravity', () => {
  const pull = (slope) => {
    const bike = { ...createBike(), speed: 30, gear: 4 };
    stepBike(bike, { throttle: 0, brake: 0 }, cfg, DT, 0, { front: 0, rear: 0, slope });
    return bike.acceleration;
  };
  assert.ok(Math.abs(pull(0) - pull(0.06) - 0.06 * 9.81 * cfg.mass / (cfg.mass + cfg.frontWheelInertia / cfg.wheelRadius ** 2)) < 1e-6);
  assert.ok(Math.abs(pull(-0.06) - pull(0) - 0.06 * 9.81 * cfg.mass / (cfg.mass + cfg.frontWheelInertia / cfg.wheelRadius ** 2)) < 1e-6);
});

test('the bike gets light over a crest, heavy in a dip, and flies if it is fast enough', () => {
  const crest = (kmh) => {
    const bike = { ...createBike(), speed: kmh / KMH, gear: 6, distance: 5450 };
    Object.assign(bike, { bodyFront: roadHeight(5450), bodyRear: roadHeight(5450), wheelFront: ground(bike).front, wheelRear: ground(bike).rear, roadFront: ground(bike).front, roadRear: ground(bike).rear });
    let light = 9; let heavy = 0; let air = 0;
    while (bike.distance < 5790) {
      bike.speed = kmh / KMH;
      stepBike(bike, { throttle: 0.3, brake: 0 }, cfg, DT, 0, ground(bike));
      if (bike.distance < 5540) continue;
      light = Math.min(light, bike.load); heavy = Math.max(heavy, bike.load); air += bike.airborne ? DT : 0;
    }
    console.log(`crest at ${kmh} km/h: tyres press ${light.toFixed(2)} to ${heavy.toFixed(2)} of normal, ${air.toFixed(2)} s in the air`);
    return { light, heavy, air };
  };
  const slow = crest(80); const fast = crest(180); const flying = crest(250);
  assert.ok(slow.light > 0.7 && slow.air === 0);
  assert.ok(fast.light < 0.6 && fast.heavy > 1.3);
  assert.ok(flying.air > 0.05 && flying.air < 1);
});

test('the fork dives under braking, and both wheels settle back on the road', () => {
  const bike = { ...createBike(), speed: 50, gear: 4 };
  for (let i = 0; i < 200; i++) stepBike(bike, { throttle: 0, brake: 1 }, cfg, DT);
  console.log(`braking: front ${(bike.bodyFront * 1000).toFixed(0)} mm, rear ${(bike.bodyRear * 1000).toFixed(0)} mm`);
  assert.ok(bike.bodyFront < -0.015 && bike.bodyFront > -0.09 && bike.bodyRear > 0.01 && bike.bodyRear < 0.06);
  for (let i = 0; i < 1500; i++) stepBike(bike, { throttle: 0, brake: 1 }, cfg, DT);
  assert.equal(bike.speed, 0);
  assert.ok(Math.abs(bike.bodyFront) < 0.002 && Math.abs(bike.bodyRear) < 0.002 && Math.abs(bike.load - 1) < 0.01);
});

test('a wheel hops over a sharp bump while the bike above it stays calm', () => {
  const bike = { ...createBike(), speed: 25, gear: 4 };
  const bump = (d) => (d > 5 && d < 5.4 ? 0.02 * Math.sin(Math.PI * (d - 5) / 0.4) ** 2 : 0);
  let wheel = 0; let body = 0; let last = 0;
  for (let i = 0; i < 480; i++) {
    bike.speed = 25;
    stepBike(bike, { throttle: 0.1, brake: 0 }, cfg, DT, 0, { front: bump(bike.distance + 0.71), rear: bump(bike.distance - 0.71), slope: 0 });
    wheel = Math.max(wheel, bike.wheelFront); body = Math.max(body, bike.bodyFront);
    if (i > 440) last = Math.max(last, Math.abs(bike.wheelFront));
  }
  console.log(`2 cm bump: wheel up ${(wheel * 1000).toFixed(0)} mm, bike up ${(body * 1000).toFixed(0)} mm`);
  assert.ok(wheel > 0.008 && wheel < 0.04 && body < 0.4 * wheel && last < 0.003);
});

test('in the air nothing grips: no power, no brakes, no turning', () => {
  const start = { ...createBike(), speed: 60, gear: 3, lean: 0.4, riderLean: 0.4, bodyFront: 1, bodyRear: 1, wheelFront: 1, wheelRear: 1, load: 0 };
  for (const input of [{ throttle: 1, brake: 0 }, { throttle: 0, brake: 1 }]) {
    const bike = { ...start };
    stepBike(bike, { ...input, steer: 0.5 }, cfg, DT);
    assert.ok(bike.airborne && Math.abs(bike.sideways) < 0.01);
    assert.ok(Math.abs(bike.acceleration) < 4);          // only air drag is left
  }
});
