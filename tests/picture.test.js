// Draws with the real graphics card, without a window. Without DirectX 12 there is nothing to test.
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const game = fileURLToPath(new URL('../build/ProjectRide.exe', import.meta.url));
const folder = mkdtempSync(join(tmpdir(), 'ride-'));
test.after(() => rmSync(folder, { recursive: true, force: true }));

let made = 0;
// Gives the exit code of the game and the picture it wrote.
const run = (...options) => new Promise((done, stop) => {
  const file = join(folder, `${++made}.png`);
  spawn(game, ['--picture', file, 'width=640', 'height=360', ...options])
    .on('error', stop)
    .on('close', (code) => done({ code, picture: () => readFileSync(file) }));
});
const picture = async (...options) => {
  const { code, picture: read } = await run('speed=100', 'distance=500', ...options);
  assert.equal(code, 0);
  return read();
};
const skip = (await run()).code === 3 && 'no graphics card with DirectX 12';

// The game spends most of its time loading, so a few run side by side.
test('drawing', { skip, concurrency: 3 }, async (t) => {
  const tests = [t.test('the clouds move as time goes by', async (t) => {
    const [start, fast, again, later] = await Promise.all([picture('time=0'), picture('time=0', 'rays=0'), picture('time=0'), picture('time=600')]);
    if (start.equals(fast)) return t.skip('this card cannot trace rays');
    assert.ok(start.equals(again), 'the same moment gives the same picture');
    assert.ok(!start.equals(later), 'ten minutes later the sky is the same');
  })];
  for (const [lose, when] of [[1, 'riding'], [2, 'the window changes its size'], [3, 'saving a picture']]) {
    tests.push(t.test(`a graphics card that stops while ${when} does not crash the game`, async () => {
      for (const rays of [0, 1]) assert.equal((await run(`lose=${lose}`, `rays=${rays}`)).code, 0);
    }));
  }
  await Promise.all(tests);
});
