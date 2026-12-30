// Steering with the mouse, and how much the bike helps.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig, mouseConfig } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';
import { moveMouse, mixSteer } from './bridge/controls.js';

const DT = 1 / 240;
const DEG = 180 / Math.PI;
const flat = { front: 0, rear: 0, slope: 0 };

// Rides at a steady speed through a bend, with the mouse held still. radius 0 = a straight road.
function ride(level, { base = bikeConfig, steer = 0, radius = 0, seconds = 4, kmh = 120, heading = 0 }) {
  const cfg = { ...base, ...mouseConfig(level) };
  const bike = { ...createBike(), speed: kmh / 3.6, gear: 4, heading };
  let low = Infinity; let high = -Infinity;
  for (let i = 0; i < seconds * 240; i++) {
    bike.speed = kmh / 3.6;
    stepBike(bike, { throttle: 0.2, brake: 0, steer }, cfg, DT, radius && i > 120 ? 1 / radius : 0, flat);
    if (i > (seconds - 1) * 240) { low = Math.min(low, bike.lean * DEG); high = Math.max(high, bike.lean * DEG); }
  }
  return { bike, low, high };
}

test('the mouse moves the lean evenly, both ways, and stops at full lean', () => {
  assert.equal(moveMouse(0, 1200, 50), 1);
  assert.equal(moveMouse(0, -600, 50), -0.5);
  assert.equal(moveMouse(0.9, 5000, 50), 1);
  assert.ok(Math.abs(moveMouse(moveMouse(0.2, 300, 80), -300, 80) - 0.2) < 1e-12);
  assert.ok(moveMouse(0, 100, 100) > moveMouse(0, 100, 50));
});

test('keyboard, mouse, or both together', () => {
  assert.equal(mixSteer('keyboard', 0.5, 0.9), 0.5);
  assert.equal(mixSteer('mouse', 0.5, 0.9), 0.9);
  assert.equal(mixSteer('both', 0, 0.4), 0.4, 'no key: the lean of the mouse');
  assert.ok(mixSteer('both', 0.5, 0.4) > 0.7 && mixSteer('both', -0.5, 0.4) < 0.1, 'a key pushes from there');
  assert.equal(mixSteer('both', 1, 0.4), 1);
  assert.ok(Math.abs(mixSteer('both', -1, 0.4) + 0.6) < 1e-12);
});

test('a mouse that is held still holds the lean still', () => {
  for (const base of [bikeConfig, wetConfig]) {
    const { low, high } = ride('off', { base: { ...base, railDistance: 1e9 }, steer: 0.5 });
    console.log(`half way with the mouse: ${low.toFixed(1)} to ${high.toFixed(1)} degrees`);
    assert.ok(high - low < 0.5 && Math.abs(high - base.maxLean / 2) < 2);
  }
});

test('hands off in a bend: off and light run wide to the rail, strong gets round', () => {
  for (const base of [bikeConfig, wetConfig]) {
    const x = Object.fromEntries(['off', 'light', 'strong'].map((level) => [level, Math.abs(ride(level, { base, radius: 250, seconds: 5 }).bike.x)]));
    console.log(`metres to the outside: off ${x.off.toFixed(1)}, light ${x.light.toFixed(1)}, strong ${x.strong.toFixed(1)}`);
    assert.ok(x.off > 6 && x.light > 6 && x.strong < 4);
  }
});

test('on a straight road the help only lines the bike up, and off does nothing', () => {
  assert.ok(Math.abs(ride('off', { heading: 0.03, seconds: 2 }).bike.heading - 0.03) < 1e-3);
  for (const level of ['light', 'strong']) {
    assert.ok(Math.abs(ride(level, { heading: 0.03, seconds: 6 }).bike.heading) < 0.003);
    assert.equal(ride(level, {}).bike.lean, 0);
  }
});

test('the keyboard gets no help', () => {
  for (const cfg of [bikeConfig, wetConfig]) assert.ok(cfg.corneringAssist === 0 && cfg.straightenAssist === 0);
});
