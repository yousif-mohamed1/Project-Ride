// The Kawasaki Ninja H2 in RIDE 5, read from its dashboard in a gameplay video. Our bike has to ride
// like it: same gear, same speed, same keys.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig } from './bridge/bikes.js';
import { createBike, stepBike, shift } from './bridge/physics.js';

const DT = 1 / 240;
const cfg = { ...bikeConfig, railDistance: 1e9 };

// Mean acceleration (m/s^2) between two speeds in km/h, after a short run-up.
function pull(gear, from, to, keys) {
  const way = Math.sign(to - from);
  const bike = { ...createBike(), speed: (from - 7 * way) / 3.6, gear };
  const until = (kmh) => { let t = 0; while ((kmh / 3.6 - bike.speed) * way > 0 && t < 20) { stepBike(bike, { throttle: 0, brake: 0, ...keys }, cfg, DT); t += DT; } return t; };
  until(from);
  return (to - from) / 3.6 / until(to);
}

const compare = (name, rows, keys) => test(name, () => {
  for (const [gear, from, to, low, high] of rows) {
    const ours = Math.abs(pull(gear, from, to, keys));
    console.log(`${from}-${to} km/h in ${gear}: ${ours.toFixed(1)} m/s^2, RIDE 5 ${low}${high > low ? `-${high}` : ''}`);
    assert.ok(ours > low - 0.6 && ours < high + 0.6);
  }
});

compare('full gas pulls like RIDE 5 in every gear', [
  [1, 100, 122, 10.8, 11.7], [2, 125, 160, 9.5, 10.8], [3, 163, 200, 8.1, 9.2], [4, 200, 240, 6, 6.7],
  [5, 243, 264, 4.7, 4.7], [6, 285, 298, 2.9, 2.9], [6, 298, 308, 2.4, 2.4]], { throttle: 1 });

compare('it slows down like RIDE 5 with the gas closed', [
  [6, 275, 250, 6.3, 6.3], [5, 250, 225, 5.4, 5.4], [4, 225, 175, 4.5, 4.5], [3, 175, 150, 3.6, 3.6],
  [3, 150, 125, 2.7, 2.7], [2, 125, 75, 1.8, 1.8]], {});

test('0-100, 100-200 and 200-277 take as long as in RIDE 5', () => {
  const bike = createBike(); const at = {}; let t = 0;
  while (bike.speed * 3.6 < 277 && t < 30) {
    if (bike.rpm > 13900 && bike.shiftTimer === 0) shift(bike, 1, cfg);
    stepBike(bike, { throttle: Math.min(1, t * 4), brake: 0 }, cfg, DT); t += DT;
    for (const mark of [100, 200]) if (bike.speed * 3.6 > mark) at[mark] ??= t;
  }
  console.log(`0-100 ${at[100].toFixed(2)} s (2.5), 100-200 ${(at[200] - at[100]).toFixed(2)} s (3.0), 200-277 ${(t - at[200]).toFixed(2)} s (4.3)`);
  assert.ok(Math.abs(at[100] - 2.5) < 0.2 && Math.abs(at[200] - at[100] - 3) < 0.3 && Math.abs(t - at[200] - 4.3) < 0.3);
});
