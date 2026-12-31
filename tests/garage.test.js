import test from 'node:test';
import assert from 'node:assert/strict';
import { BIKES, SETUPS, makeConfig, measure } from './bridge/bikes.js';
import { createBike, stepBike } from './bridge/physics.js';
import { groundUnder } from './bridge/road.js';

const DT = 1 / 240;

test('each bike is like its class', () => {
  const [big, litre, light, h2r, bmw, cruiser] = BIKES.map((bike) => measure({ bike }));
  console.log(big, litre, light, h2r, bmw, cruiser);
  assert.ok(litre.power > 195 && litre.power < 220 && light.power > 110 && light.power < 130);
  assert.ok(big.to100 < litre.to100 && litre.to100 < light.to100 && light.to100 < 3.5);
  assert.ok(big.top > litre.top && litre.top > 290 && light.top > 245 && light.top < 280);
  // What the makers of the two real bikes say.
  assert.ok(Math.abs(h2r.power - 306) < 2, 'Kawasaki: 228 kW');
  assert.ok(h2r.top > 330 && h2r.top < 380, 'between the 330 of the record books and the 380 Kawasaki talks about');
  assert.ok(Math.abs(bmw.power - 206.5) < 2, 'BMW: 154 kW');
  assert.ok(Math.abs(bmw.top - 303) < 6, 'BMW: 303 km/h');
  assert.ok(h2r.to100 < 3.3 && bmw.to100 < 3.3);
  assert.ok(cruiser.power > 80 && cruiser.power < 100 && cruiser.to100 > 4 && cruiser.to100 < 6.5);
  assert.ok(cruiser.top > 165 && cruiser.top < 200);
});

test('the lighter the bike, the quicker it flips from side to side', () => {
  const flip = (bike, road) => {
    const cfg = { ...makeConfig({ bike, road }), railDistance: 1e9 };
    const b = { ...createBike(), speed: 35, gear: 4 };
    let t = 0;
    for (let i = 0; i < 360; i++) { b.speed = 35; stepBike(b, { throttle: 0.2, brake: 0, steer: 1 }, cfg, DT); }
    for (; b.lean > -0.5 && t < 5; t += DT) { b.speed = 35; stepBike(b, { throttle: 0.2, brake: 0, steer: -1 }, cfg, DT); }
    return t;
  };
  for (const road of ['dry', 'wet']) assert.ok(flip('light', road) < flip('litre', road) && flip('litre', road) < flip('super', road));
});

test('short gears trade top speed for pull, and more power is quicker', () => {
  for (const bike of BIKES) {
    const [short, normal, long] = ['short', 'normal', 'long'].map((gearing) => measure({ bike, gearing }));
    assert.ok(short.top < normal.top && normal.top < long.top);
    const [rain, tuned] = ['rain', 'tuned'].map((power) => measure({ bike, power }));
    assert.ok(rain.power < normal.power && normal.power < tuned.power && rain.top < normal.top);
  }
});

test('soft springs dive more than hard ones, and every set-up rides the bumps without trouble', () => {
  const dive = (bike, suspension) => {
    const cfg = makeConfig({ bike, suspension, road: 'dry' });
    const b = { ...createBike(), speed: 60, gear: 5 };
    let lowest = 0;
    for (let i = 0; i < 240 * 1.2; i++) {
      stepBike(b, { throttle: 0, brake: 1, steer: 0 }, cfg, DT);
      lowest = Math.min(lowest, b.bodyFront - b.wheelFront);
    }
    return -lowest * 1000;
  };
  for (const bike of BIKES) {
    const mm = SETUPS.suspension.map((s) => dive(bike, s));
    console.log(`${bike}: nose dive soft, normal, hard: ${mm.map((v) => v.toFixed(0)).join(', ')} mm`);
    assert.ok(mm[0] > mm[1] + 2 && mm[1] > mm[2] + 2);
    for (const suspension of SETUPS.suspension) {
      const cfg = { ...makeConfig({ bike, suspension, road: 'dry' }), railDistance: 1e9 };
      const g = groundUnder(0, cfg.wheelbase);
      const b = { ...createBike(), speed: 50, gear: 5, bodyFront: g.front, bodyRear: g.rear, wheelFront: g.front, wheelRear: g.rear, roadFront: g.front, roadRear: g.rear };
      for (let i = 0; i < 240 * 20; i++) {
        b.speed = 50;
        stepBike(b, { throttle: 0.3, brake: 0, steer: 0 }, cfg, DT, 0, groundUnder(b.distance, cfg.wheelbase));
        assert.ok(Math.abs(b.bodyFront - b.wheelFront) < 0.13 && Number.isFinite(b.bodyRear));
      }
    }
  }
});
