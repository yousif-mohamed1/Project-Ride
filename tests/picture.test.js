// Draws with the real graphics card, without a window. Without DirectX 12 there is nothing to test.
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const game = fileURLToPath(new URL('../build/ProjectRide.exe', import.meta.url));
const folder = mkdtempSync(join(tmpdir(), 'ride-'));
test.after(() => rmSync(folder, { recursive: true, force: true }));

const run = (...options) => spawnSync(game, [join(folder, 'picture.png'), 'width=640', 'height=360', ...options]).status;
const picture = (...options) => {
  assert.equal(run('speed=100', 'distance=500', ...options), 0);
  return readFileSync(join(folder, 'picture.png'));
};
const skip = !existsSync(game) ? 'the game is not built' : run() !== 0 ? 'no graphics card with DirectX 12' : false;

test('the clouds move as time goes by', { skip }, t => {
  const start = picture('time=0');
  if (start.equals(picture('time=0', 'rays=0'))) return t.skip('this card cannot trace rays');
  assert.ok(start.equals(picture('time=0')), 'the same moment gives the same picture');
  assert.ok(!start.equals(picture('time=600')), 'ten minutes later the sky is the same');
});

for (const [lose, when] of [[1, 'riding'], [2, 'the window changes its size'], [3, 'saving a picture']]) {
  test(`a graphics card that stops while ${when} does not crash the game`, { skip }, () => {
    for (const rays of [0, 1]) assert.equal(run(`lose=${lose}`, `rays=${rays}`), 0);
  });
}
