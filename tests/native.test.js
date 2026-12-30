// The tests here ride in a wasm build of the physics, the game is a Windows program. Both must give the
// same ride, or these tests would say nothing about the game.
import test from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { existsSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike, shift } from './bridge/physics.js';
import { configNumbers } from './bridge/native.js';
import { roadCurvature, groundUnder } from './bridge/road.js';

const program = fileURLToPath(new URL('../build/native_check.exe', import.meta.url));

test('the Windows program and the wasm of the tests ride exactly the same', () => {
  assert.ok(existsSync(program), 'build/native_check.exe is missing. Run "npm test", which builds it first.');
  let seed = 7;
  const random = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  const numbers = [...configNumbers(bikeConfig), ...configNumbers(wetConfig)];
  const ends = [];
  for (let ride = 0; ride < 60; ride++) {
    const wet = ride % 2; const cfg = wet ? wetConfig : bikeConfig;
    const bike = { ...createBike(), speed: 5 + random() * 75, gear: 1 + Math.floor(random() * 6) };
    numbers.push(1200, wet, bike.speed, bike.gear);
    let keys = [];
    for (let i = 0; i < 1200; i++) {
      if (i % 90 === 0) {
        keys = [random() < 0.6 ? random() : 0, random() < 0.25 ? random() : 0, random() < 0.5 ? random() * 2 - 1 : 0,
          random() < 0.15 ? 1 : 0, random() < 0.1 ? 1 : 0];
      }
      const change = random() < 0.006 ? (random() < 0.5 ? 1 : -1) : 0;
      numbers.push(...keys, change);
      const [throttle, brake, steer, pull, clutch] = keys;
      if (change) shift(bike, change, cfg);
      stepBike(bike, { throttle, brake, steer, pull, clutch }, cfg, 1 / 240,
        roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase, bike.x));
    }
    ends.push(Object.values(bike).map(Number));
  }

  const folder = mkdtempSync(join(tmpdir(), 'moto-'));
  const file = join(folder, 'rides.bin');
  writeFileSync(file, Buffer.from(new Float64Array(numbers).buffer));
  const lines = execFileSync(program, [file], { stdio: ['ignore', 'pipe', 'ignore'] }).toString().trim().split('\n');
  rmSync(folder, { recursive: true });
  assert.equal(lines.length, ends.length);
  let worst = 0;
  lines.forEach((line, ride) => line.trim().split(' ').forEach((value, i) => {
    worst = Math.max(worst, Math.abs(value - ends[ride][i]) / Math.max(1, Math.abs(ends[ride][i])));
  }));
  console.log(`60 rides in both programs: biggest difference ${worst.toExponential(1)}`);
  // The two programs round a little differently, and a sliding bike makes that difference grow.
  assert.ok(worst < 2e-4);
});
