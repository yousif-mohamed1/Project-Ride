// Leaning is made by forces: the rider pushes the bars and the front tyre tips the bike over.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';
import { rampSteer } from './bridge/controls.js';

const DT = 1 / 240;
const DEG = 180 / Math.PI;
const FLAT = { front: 0, rear: 0, slope: 0, waterFront: 0, waterRear: 0 };

// Ride straight for a moment, then hold the key. Returns what happened until 20 degrees.
function lean(settings, { kmh = 140, gear = 4, throttle = 0.2, brake = 0, ground } = {}) {
  const cfg = { ...settings, railDistance: 1e9 };
  const bike = { ...createBike(), speed: kmh / 3.6, gear, x: 0 };
  const step = (steer) => { bike.speed = kmh / 3.6; stepBike(bike, { throttle, brake, steer }, cfg, DT, 0, ground ?? FLAT); };
  for (let i = 0; i < 120; i++) step(0);
  bike.x = 0; bike.heading = 0;
  let steer = 0; let time = 0; let wrong = 0; let torque = 0;
  for (; bike.lean * DEG < 20 && time < 2; time += DT) {
    steer = rampSteer(steer, 1, DT); step(steer);
    wrong = Math.min(wrong, bike.x); torque = Math.max(torque, bike.barTorque);
  }
  return { time, wrong: -wrong, torque, bike, step };
}

test('the wheels first step the wrong way, then the bike falls into the corner', () => {
  const fast = lean(bikeConfig); const slow = lean(bikeConfig, { kmh: 35, gear: 2 });
  console.log(`140 km/h: 20 degrees after ${fast.time.toFixed(2)} s, wheels ${(fast.wrong * 100).toFixed(0)} cm the wrong way, ${fast.torque.toFixed(0)} Nm on the bars`);
  assert.ok(fast.wrong > 0.03 && fast.wrong < 0.12);
  assert.ok(slow.wrong < 0.01, 'calm at low speed');
  assert.ok(fast.torque > 40 && fast.torque <= bikeConfig.riderStrength);
});

test('a weak rider, a heavy front wheel or a front tyre without weight all make it lean later', () => {
  const normal = lean(bikeConfig).time;
  assert.ok(lean({ ...bikeConfig, riderStrength: 60 }).time > normal + 0.05);
  assert.ok(lean({ ...bikeConfig, frontWheelInertia: 1.5 }).time > normal + 0.05);
  const gas = lean(bikeConfig, { kmh: 100, gear: 2, throttle: 1 }).time; const coast = lean(bikeConfig, { kmh: 100, gear: 2 }).time;
  console.log(`20 degrees at 100 km/h in 2nd: ${coast.toFixed(2)} s, on full gas ${gas.toFixed(2)} s`);
  assert.ok(gas > coast + 0.02);
});

test('in the air the front tyre cannot lean the bike', () => {
  const push = (up) => {
    const cfg = { ...bikeConfig, railDistance: 1e9 };
    const bike = { ...createBike(), speed: 60, gear: 5 };
    if (up) Object.assign(bike, { bodyFront: 1, bodyRear: 1, wheelFront: 1, wheelRear: 1, load: 0, airborne: 1, frontRoom: 0 });
    for (let i = 0; i < 24; i++) stepBike(bike, { throttle: 0, brake: 0, steer: 1 }, cfg, DT, 0, FLAT);
    return bike.leanRate;
  };
  assert.ok(push(true) < 0.6 * push(false));
});

test('it never shakes: leaning, flipping and standing up all end calm, on every road and speed', () => {
  for (const cfg of [bikeConfig, wetConfig]) for (const kmh of [12, 25, 50, 90, 160, 300]) {
    const { bike, step } = lean(cfg, { kmh, gear: kmh < 40 ? 2 : 5 });
    let steer = 1; let shake = 0;
    for (const key of [1, -1, 0]) for (let t = 0; t < 3.6; t += DT) {
      steer = rampSteer(steer, key, DT); step(steer);
      assert.ok(Math.abs(bike.lean * DEG) < 56);
      if (t > 3.2) shake = Math.max(shake, Math.abs(bike.leanRate * DEG));
    }
    assert.ok(shake < 2, `${kmh} km/h: still rolling ${shake.toFixed(1)} deg/s`);
  }
});
