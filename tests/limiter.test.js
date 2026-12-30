// At high speed on full gas the back tyre spins and the engine reaches its rev limit. The
// limiter must hold it there calmly, not switch the power on and off every step.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';

test('a fast slide at the rev limit does not shake the bike', () => {
  for (const [road, settings] of [['dry', bikeConfig], ['wet', wetConfig]]) {
    const cfg = { ...settings, railDistance: 1e9 };
    for (const [kmh, gear] of [[200, 4], [250, 5], [290, 5]]) {
      const bike = { ...createBike(), speed: kmh / 3.6, gear };
      let shakes = 0;
      let last = 0;
      for (let i = 0; i < 960; i++) {
        const before = bike.rpm;
        stepBike(bike, { throttle: 1, brake: 0, steer: i < 480 ? 1 : -1 }, cfg, 1 / 240);
        const change = bike.rpm - before;
        if (change * last < 0 && Math.abs(change) > 2) shakes++;
        last = change;
      }
      assert.ok(shakes < 10, `${road} ${kmh} km/h: the revs changed direction ${shakes} times`);
    }
  }
});
