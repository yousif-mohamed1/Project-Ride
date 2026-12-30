// What the brakes and the gas do to the line of the bike in a corner.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';

const DT = 1 / 240;
const DEG = 180 / Math.PI;
const open = (cfg) => ({ ...cfg, railDistance: 1e9 });

// Settle in a corner, then brake or give gas for 0.8 s while holding the bars.
function corner(settings, { brake = 0, throttle = 0, steer = 0.8, more = steer, kmh = 140 }) {
  const cfg = open(settings);
  const bike = { ...createBike(), speed: kmh / 3.6, gear: 4 };
  for (let i = 0; i < 480; i++) { bike.speed = kmh / 3.6; stepBike(bike, { throttle: 0.1, brake: 0, steer }, cfg, DT); }
  const before = bike.lean * DEG;
  for (let i = 0; i < 192; i++) {
    const part = Math.min(1, i / 60);
    stepBike(bike, { throttle: throttle * part, brake: brake * part, steer: steer + (more - steer) * part }, cfg, DT);
  }
  return { before, lean: bike.lean * DEG, bend: bike.sideways / bike.speed ** 2, extra: bike.frontSlip, bars: bike.barPush };
}

test('braking in a corner makes the bike stand up and run wide, and pushing more holds the line', () => {
  for (const cfg of [bikeConfig, wetConfig]) {
    const coast = corner(cfg, {}); const soft = corner(cfg, { brake: 0.2 }); const hard = corner(cfg, { brake: 0.4 });
    const held = corner(cfg, { brake: 0.4, more: 0.9 }); const never = corner({ ...cfg, standUp: 0 }, { brake: 0.4 });
    console.log(`lean ${coast.lean.toFixed(1)}, with 20% brake ${soft.lean.toFixed(1)}, 40% ${hard.lean.toFixed(1)} (bars push ${hard.bars.toFixed(0)} Nm), pushing more ${held.lean.toFixed(1)}`);
    assert.ok(soft.lean < coast.lean - 0.7 && hard.lean < soft.lean - 0.7 && hard.lean > coast.lean - 7);
    assert.ok(hard.bend < 0.96 * never.bend, 'a wider corner');
    assert.ok(held.lean > hard.lean + 2, 'the player can hold it');
    assert.ok(hard.extra > 0.001 && coast.extra < 1e-6, 'a front tyre that also brakes needs more slip');
  }
});

test('coasting is as before, and in a straight line the brake never turns the bike', () => {
  const coast = corner(bikeConfig, {}); const never = corner({ ...bikeConfig, standUp: 0 }, {});
  assert.ok(Math.abs(coast.lean - never.lean) < 1e-9 && Math.abs(coast.bend - never.bend) < 1e-12);
  const straight = corner(bikeConfig, { brake: 1, steer: 0 });
  assert.ok(Math.abs(straight.lean) < 0.3 && Math.abs(straight.bars) < 1);
});

test('gas runs wide, because the bike goes faster at the same lean', () => {
  assert.ok(corner(bikeConfig, { throttle: 0.6 }).bend < 0.92 * corner(bikeConfig, {}).bend);
});

test('with the nose down on the brakes the bike turns in quicker than on the gas', () => {
  const turnIn = (input) => {
    const cfg = open(bikeConfig);
    const bike = { ...createBike(), speed: 45, gear: 4 };
    for (let i = 0; i < 72; i++) { bike.speed = 45; stepBike(bike, { throttle: 0, brake: 0, ...input, steer: 0 }, cfg, DT); }
    let t = 0;
    for (; bike.lean * DEG < 25; t += DT) stepBike(bike, { throttle: 0, brake: 0, ...input, steer: 0.9 }, cfg, DT);
    return t;
  };
  const coast = turnIn({}); const brake = turnIn({ brake: 0.3 }); const gas = turnIn({ throttle: 1 });
  console.log(`to 25 degrees: on the brake ${brake.toFixed(2)} s, coasting ${coast.toFixed(2)} s, on the gas ${gas.toFixed(2)} s`);
  assert.ok(brake < coast - 0.01 && gas > coast + 0.01 && gas < 1.4 * brake);
});
