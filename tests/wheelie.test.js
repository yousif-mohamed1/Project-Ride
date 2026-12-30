// One wheel in the air: lifted by gas or brake, pulled back by gravity, over at the balance point.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';

const DT = 1 / 240;
const DEG = 180 / Math.PI;
const FLIPPED = 4; const OVER_THE_BARS = 5;
const crashes = { ...bikeConfig, crashes: 1, railDistance: 1e9 };
const wet = { ...wetConfig, crashes: 1, railDistance: 1e9 };
const bare = { ...crashes, pitchControl: 0, tractionSlip: 1 };

// keys(time, bike) gives [gas, brake, space]. Gas and brake move as fast as the real keys do.
function ride(cfg, kmh, gear, keys, seconds = 5) {
  const bike = { ...createBike(), speed: kmh / 3.6, gear };
  const ease = (now, goal) => now + Math.max(-8 * DT, Math.min(4 * DT, goal - now));
  let throttle = 0; let brake = 0; let front = 0; let back = 0; let sharpest = 0; let time = 0;
  for (; time < seconds && !bike.fallen; time += DT) {
    const [gas, squeeze, pull] = keys(time, bike);
    throttle = ease(throttle, gas); brake = ease(brake, squeeze);
    const before = bike.wheelie - bike.stoppie;
    stepBike(bike, { throttle, brake, steer: 0, pull }, cfg, DT);
    sharpest = Math.max(sharpest, Math.abs(bike.wheelie - bike.stoppie - before) * DEG);
    front = Math.max(front, bike.wheelie * DEG); back = Math.max(back, bike.stoppie * DEG);
    assert.ok(bike.wheelie === 0 || bike.stoppie === 0, 'never both wheels at once');
  }
  return { bike, front, back, sharpest, time, fallen: bike.fallen };
}

test('with electronics, full gas or full brake alone never flips the bike', () => {
  for (const cfg of [crashes, wet]) {
    for (const [kmh, gear] of [[0, 1], [60, 1], [100, 2], [150, 3]]) {
      const gas = ride(cfg, kmh, gear, () => [1, 0, false]);
      assert.equal(gas.fallen, 0);
      assert.ok(gas.front <= cfg.frontLift + 0.5, `${gas.front}`);
    }
    for (const kmh of [60, 150, 280]) {
      const stop = ride(cfg, kmh, 5, () => [0, 1, false], 9);
      assert.equal(stop.fallen, 0);
      assert.ok(stop.back <= cfg.rearLift + 1, `${stop.back}`);
      assert.equal(stop.bike.speed, 0);
    }
  }
});

test('Space with gas: full climbs, half holds, letting go brings it down', () => {
  const start = (time) => time < 1.5;
  const held = ride(crashes, 70, 2, (t) => [start(t) ? 1 : 0.5, 0, true]);
  console.log(`wheelie held at ${(held.bike.wheelie * DEG).toFixed(0)} deg for 3.5 s`);
  assert.equal(held.fallen, 0);
  assert.ok(held.bike.wheelie * DEG > 15 && held.front - held.bike.wheelie * DEG < 3);
  const down = ride(crashes, 70, 2, (t) => [start(t) ? 1 : 0, 0, true]);
  assert.equal(down.fallen, 0);
  assert.equal(down.bike.wheelie, 0);
  assert.ok(ride(crashes, 200, 6, () => [1, 0, true]).front < 2, 'no power for it in 6th');
  assert.equal(ride(crashes, 100, 2, () => [0, 0, true]).front, 0, 'nothing happens without gas');
});

test('past the balance point it flips backwards, unless you tap the brake', () => {
  assert.equal(ride(crashes, 70, 2, () => [1, 0, true]).fallen, FLIPPED);
  const letGo = (brake) => {
    let high = false;
    return ride(crashes, 70, 2, (t, bike) => {
      high ||= bike.wheelie * DEG > 54;
      return [high ? 0 : 1, high && bike.wheelie > 0.3 ? brake : 0, true];
    });
  };
  assert.equal(letGo(0).fallen, FLIPPED, 'closing the gas is too late there');
  assert.equal(letGo(1).fallen, 0, 'the back brake saves it');
});

test('Space with the brake lifts the back wheel: it holds, comes down, or throws the rider over', () => {
  assert.equal(ride(crashes, 150, 5, () => [0, 1, true]).fallen, OVER_THE_BARS);
  const held = ride(crashes, 180, 5, (t) => [0, t < 1.8 ? 1 : 0.5, true], 4);
  assert.equal(held.fallen, 0);
  assert.ok(held.bike.stoppie * DEG > 15);
  const down = ride(crashes, 180, 5, (t) => [0, t < 1.8 ? 1 : 0, true]);
  assert.equal(down.fallen, 0);
  assert.equal(down.bike.stoppie, 0);
  assert.equal(ride(wet, 150, 5, () => [0, 1, true]).back, 0, 'a wet road has no grip for it');
});

test('without electronics full gas and full brake flip it, half does not', () => {
  assert.equal(ride(bare, 100, 2, () => [1, 0, false]).fallen, FLIPPED);
  assert.equal(ride(bare, 150, 5, () => [0, 1, false]).fallen, OVER_THE_BARS);
  assert.equal(ride(bare, 0, 1, () => [0.5, 0, false]).fallen, 0);
  assert.equal(ride(bare, 150, 5, () => [0, 0.5, false]).fallen, 0);
});

test('with crashes off nobody goes over, and it always moves smoothly', () => {
  const off = { ...crashes, crashes: 0 };
  const front = ride(off, 70, 2, () => [1, 0, true]);
  const back = ride(off, 180, 5, () => [0, 1, true], 4);
  assert.equal(front.fallen + back.fallen, 0);
  assert.ok(front.front <= off.maxWheelie + 0.1 && back.back <= off.maxStoppie + 0.1);
  assert.ok(front.sharpest < 0.4 && back.sharpest < 0.4);
});
