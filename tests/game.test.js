// The C++ game (game/) must have the same bikes, set-ups, signs and controls as the first version.
import test from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { existsSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { mouseConfig } from '../src/config.js';
import { makeConfig, measure } from '../src/garage.js';
import { roadSigns, lookAhead } from '../src/corners.js';
import { roadHeading } from '../src/road.js';
import { configNumbers } from '../src/native.js';
import { moveMouse, mixSteer, rampSteer } from '../src/input.js';

const program = fileURLToPath(new URL('../build/game_check.exe', import.meta.url));
const skip = !existsSync(program) && 'build the game first';
const lines = skip ? [] : execFileSync(program).toString().trim().split('\n').map((line) => line.trim().split(' '));
const all = (name) => lines.filter((line) => line[0] === name).map((line) => line.slice(1).map(Number));

function same(mine, theirs, what) {
  assert.equal(mine.length, theirs.length, `${what}: how many`);
  mine.forEach((row, i) => row.forEach((value, j) => {
    assert.ok(Math.abs(value - theirs[i][j]) <= 1e-9 * Math.max(1, Math.abs(value)), `${what} ${i}, value ${j}: ${value} and ${theirs[i][j]}`);
  }));
}
// A table is a count and room for 16 points. What is written after the last point is never used.
function clean(row) {
  const tables = row.length - 9 - 6 * 33;
  return row.map((value, i) => {
    const at = i - tables;
    return at >= 0 && at < 6 * 33 && at % 33 > 2 * row[tables + 33 * Math.floor(at / 33)] ? 0 : value;
  });
}
const bikes = ['super', 'litre', 'light'];

test('every bike and set-up has the same numbers', { skip }, () => {
  const mine = [];
  for (const bike of bikes) for (const suspension of ['soft', 'normal', 'hard']) for (const gearing of ['short', 'normal', 'long']) {
    for (const power of ['rain', 'normal', 'tuned']) for (const road of ['dry', 'wet']) {
      mine.push(configNumbers(makeConfig({ bike, suspension, gearing, power, road })));
    }
  }
  same(mine.map(clean), all('config').map(clean), 'config');
});

test('steering help and crashes are the same', { skip }, () => {
  const mine = [];
  for (const steering of ['keyboard', 'mouse', 'both']) for (const assist of ['off', 'light', 'strong']) for (const crashes of [0, 1, 2]) {
    const cfg = { ...makeConfig({}), crashes: crashes ? 1 : 0, ...(crashes === 2 && { tractionSlip: 1, pitchControl: 0, abs: 0 }),
      ...(steering !== 'keyboard' && mouseConfig[assist]) };
    mine.push([cfg.tapSoftness, cfg.corneringAssist, cfg.straightenAssist, cfg.crashes, cfg.tractionSlip, cfg.pitchControl, cfg.abs]);
  }
  same(mine, all('ride'), 'ride');
});

test('the garage measures the same', { skip }, () => {
  same(bikes.map((bike) => { const { power, to100, top } = measure({ bike }); return [power, to100, top]; }), all('measure'), 'measure');
});

test('the two real bikes do what their makers say', { skip }, () => {
  const [h2r, rr] = all('real');
  console.log('H2R and S 1000 RR: hp, 0-100, top, 100-0, wet slide with and without slide control:', h2r, rr);
  assert.ok(Math.abs(h2r[0] - 306) < 2, 'Kawasaki: 228 kW');
  assert.ok(Math.abs(rr[0] - 206.5) < 2, 'BMW: 154 kW');
  assert.ok(h2r[2] > 330 && h2r[2] < 380, 'between the 330 of the record books and the 380 Kawasaki talks about');
  assert.ok(Math.abs(rr[2] - 303) < 6, 'BMW: 303 km/h');
  for (const bike of [h2r, rr]) assert.ok(bike[1] < 3.3 && bike[3] > 34 && bike[3] < 42);
  assert.ok(rr[4] < 0.7 * rr[5], 'slide control holds the back wheel');
  assert.equal(h2r[4], h2r[5], 'the H2R has none');
});

test('the signs stand at the same places, and the camera looks as far', { skip }, () => {
  const { signs, boards } = roadSigns(makeConfig({}));
  same(signs.map(({ at, side, safe }) => [at, side, safe]), all('sign'), 'sign');
  same(boards.map(({ at, side, turn }) => [at, side, turn]), all('board'), 'board');
  same(Array.from({ length: 100 }, (_, i) => [lookAhead(i * 63.7, i * 0.9, roadHeading)]), all('look'), 'look');
});

test('the keys and the mouse feel the same', { skip }, () => {
  const mine = [];
  const dt = 1 / 240;
  const approach = (value, target, up) => (target > value ? Math.min(target, value + up * dt) : Math.max(target, value - 8 * dt));
  for (const steering of ['keyboard', 'mouse', 'both']) {
    let throttle = 0; let brake = 0; let keys = 0; let mouse = 0;
    for (let i = 0; i < 480; i++) {
      const full = i % 300 > 250 ? 0.5 : 1;
      if (steering !== 'keyboard') mouse = moveMouse(mouse, i % 60 < 30 ? 9 : -8, 70);
      throttle = approach(throttle, i % 200 < 120 ? full : 0, i % 77 < 9 ? 10 : 4);
      brake = approach(brake, i % 170 > 130 ? full : 0, 4);
      keys = rampSteer(keys, (i % 130 > 70 ? 1 : 0) - (i % 90 < 20 ? 1 : 0), dt);
      if (i % 16 === 0) mine.push([throttle, brake, mixSteer(steering, keys, mouse)]);
    }
  }
  same(mine, all('keys'), 'keys');
});
