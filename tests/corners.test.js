import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from '../src/config.js';
import { findCorners, roadSigns, lookAhead } from '../src/corners.js';
import { cornerSpeed } from '../src/physics.js';
import { LAP, roadCurvature, roadHeading } from '../src/road.js';

test('every sign shows a speed that is safe, also in the rain', () => {
  for (const { start, side, radius, safe } of findCorners(bikeConfig)) {
    console.log(`corner at ${start} m, ${side > 0 ? 'right' : 'left'}, radius ${radius.toFixed(0)} m: ${safe} km/h`);
    assert.ok(safe / 3.6 < cornerSpeed(1 / radius, wetConfig), 'wet');
    assert.ok(safe / 3.6 > 0.5 * cornerSpeed(1 / radius, bikeConfig), 'not silly slow');
  }
});

test('signs come early enough, and arrows stand along the bend and point the right way', () => {
  const { signs, boards } = roadSigns(bikeConfig);
  const corners = findCorners(bikeConfig);
  assert.ok(signs.length >= 5);
  for (const sign of signs) {
    const gap = Math.min(...corners.filter((c) => c.side === sign.side && c.safe === sign.safe).map((c) => (c.start - sign.at + LAP) % LAP));
    assert.ok(gap > 40 && gap < 300, `${gap} m`);
  }
  for (const sign of signs) assert.ok(!corners.some((c) => sign.at > c.start && sign.at < c.end), 'not inside another corner');
  for (const board of boards) assert.equal(Math.sign(roadCurvature(board.at)), board.side);
});

test('the camera looks into the bend before it starts, and straight ahead on a straight road', () => {
  const tight = findCorners(bikeConfig).find((c) => c.radius < 100);
  assert.ok(lookAhead(tight.start, 30, roadHeading) * tight.side > 0.01);
  assert.ok(Math.abs(lookAhead(100, 30, roadHeading)) < 1e-9);
});
