import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as cfg } from './bridge/bikes.js';
import { createBike, stepBike, cornerSpeed, leanFor, turnFor } from './bridge/physics.js';
import { roadCurvature, roadHeading, groundUnder, LAP } from './bridge/road.js';
import { rampSteer } from './bridge/controls.js';

const DT = 1 / 240;
const KMH = 3.6;
const DEG = 180 / Math.PI;
const wide = { ...cfg, railDistance: 1e9, corneringAssist: 0, straightenAssist: 0 };  // open field, no help

test('steady corner leans as far as v^2 / (r g) needs, further with wide tyres and less when the rider hangs off', () => {
  const bike = { ...createBike(), speed: 100 / KMH };
  for (let t = 0; t < 3; t += DT) {
    bike.speed = 100 / KMH;
    stepBike(bike, { throttle: 0, brake: 0, steer: 0.8 }, wide, DT);
  }
  const radius = cfg.wheelbase / Math.tan(bike.steerAngle);
  const turn = (100 / KMH) ** 2 / (radius * 9.81);
  const theory = leanFor(turn, cfg);
  assert.ok(Math.abs(turnFor(theory, cfg) - turn) < 1e-9);
  const still = leanFor(turn, { ...cfg, hangOff: 0 });      // a rider who sits still
  assert.ok((still - Math.atan(turn)) * DEG > 3 && (still - Math.atan(turn)) * DEG < 8);
  assert.ok((still - theory) * DEG > 2 && (still - theory) * DEG < 7);
  console.log(`100 km/h, radius ${radius.toFixed(0)} m: lean ${(bike.lean * DEG).toFixed(1)}, theory ${(theory * DEG).toFixed(1)}`);
  assert.ok(Math.abs(bike.lean - theory) * DEG < 0.5);
  assert.ok(bike.lean * DEG > 25);
});

test('leaning right starts by steering left (countersteering)', () => {
  const bike = { ...createBike(), speed: 30 };
  const input = { throttle: 0, brake: 0, steer: 0.7 };
  stepBike(bike, input, wide, DT);
  assert.ok(bike.steerAngle < 0);
  for (let t = 0; t < 1.5; t += DT) stepBike(bike, input, wide, DT);
  assert.ok(bike.steerAngle > 0 && bike.lean > 0);
});

test('full lean flips and stands up again at every speed', () => {
  for (const kmh of [10, 30, 60, 100, 200, 300]) {
    const bike = { ...createBike(), speed: kmh / KMH };
    let steer = 0; let worst = 0; let upright = 0;
    for (let t = 0; t < 9; t += DT) {
      bike.speed = kmh / KMH;
      const key = t < 3 ? 1 : t < 6 ? -1 : 0;
      steer = rampSteer(steer, key, DT);
      stepBike(bike, { throttle: 0, brake: 0, steer }, wide, DT);
      worst = Math.max(worst, Math.abs(bike.lean * DEG));
      if (t > 6 && Math.abs(bike.lean * DEG) > 5) upright = t - 6;
    }
    console.log(`${kmh} km/h: max lean ${worst.toFixed(0)}, upright in ${upright.toFixed(2)} s`);
    assert.ok(worst < cfg.maxLean + 3);
    assert.ok(Math.abs(bike.lean * DEG) < 2 && upright < 2.2);
  }
});

test('braking is weaker while leaned over', () => {
  const braking = (steer) => {
    const bike = { ...createBike(), speed: 40, gear: 3 };
    for (let t = 0; t < 2; t += DT) { bike.speed = 40; stepBike(bike, { throttle: 0, brake: 0, steer }, wide, DT); }
    stepBike(bike, { throttle: 0, brake: 1, steer }, wide, DT);
    return -bike.acceleration;
  };
  console.log(`braking: upright ${braking(0).toFixed(1)}, leaned ${braking(1).toFixed(1)} m/s^2`);
  assert.ok(braking(1) < 0.8 * braking(0));
});

test('road heading is the integral of its curvature', () => {
  for (const d of [100, 700, 1234, 5000]) {
    const slope = (roadHeading(d + 0.01) - roadHeading(d - 0.01)) / 0.02;
    assert.ok(Math.abs(slope - roadCurvature(d)) < 1e-7);
  }
});

test('the guard rail holds the bike and slows it down', () => {
  const bike = { ...createBike(), speed: 40 };
  for (let t = 0; t < 3; t += DT) {
    stepBike(bike, { throttle: 0, brake: 0, steer: 1 }, cfg, DT);
    assert.ok(Math.abs(bike.x) <= cfg.railDistance);
  }
  assert.ok(bike.speed < 35);
});

test('the road joins up into a lap and never doubles back on itself', () => {
  assert.ok(Math.abs(roadHeading(LAP - 1)) < 1e-9);
  for (let d = 0; d < LAP; d += 5) {
    assert.ok(Math.abs(roadHeading(d)) < 86 / DEG);
    assert.ok(Math.abs(roadCurvature(d)) <= 1 / 22 + 1e-9);
    assert.ok(Math.abs(roadCurvature(d + 1) - roadCurvature(d)) < 0.004);   // bends in smoothly
  }
});

test('a simple on/off keyboard rider can ride the whole lap, hairpin included', () => {
  for (const kmh of [80, 150, 200, 240]) {
    const bike = { ...createBike(), speed: kmh / KMH };
    let steer = 0; let key = 0; let furthest = 0; let nextLook = 0; let deepest = 0; let slowest = 1e9;
    for (let t = 0; bike.distance < LAP; t += DT) {
      // Brakes in time for each corner, then speeds up again.
      let safe = kmh / KMH;
      for (let ahead = 0; ahead < 400; ahead += 10) {
        const v = 0.92 * cornerSpeed(roadCurvature(bike.distance + ahead), cfg);
        safe = Math.min(safe, Math.sqrt(v ** 2 + 2 * 6 * Math.max(0, ahead - 10)));
      }
      bike.speed = Math.min(safe, bike.speed + 5 * DT);
      if (t >= nextLook) {              // reacts 10 times a second, like a person
        nextLook = t + 0.1;
        const bend = bike.speed ** 2 * roadCurvature(bike.distance + bike.speed * 0.45);
        const heading = Math.max(-0.12, Math.min(0.12, (1.8 - bike.x) * 0.9 / bike.speed));
        const wanted = leanFor((bend + bike.speed * (heading - bike.heading) * 1.2) / 9.81, cfg);
        const error = wanted - bike.riderLean;
        key = Math.abs(error) < 0.07 ? 0 : Math.sign(error);
      }
      steer = rampSteer(steer, key, DT);
      const speed = bike.speed;
      stepBike(bike, { throttle: 0, brake: 0, steer }, cfg, DT, roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase));
      bike.speed = speed;
      furthest = Math.max(furthest, Math.abs(bike.x - 1.8));
      deepest = Math.max(deepest, Math.abs(bike.lean * DEG));
      slowest = Math.min(slowest, bike.speed * KMH);
      assert.ok(!bike.touchingRail, `hit the rail at ${kmh} km/h after ${bike.distance.toFixed(0)} m`);
    }
    console.log(`keyboard rider, up to ${kmh} km/h: at most ${furthest.toFixed(1)} m off line, ${deepest.toFixed(0)} deg of lean, slowest ${slowest.toFixed(0)} km/h`);
  }
});

// Hold a key for some time, let go, and record what the bike does.
function press(kmh, hold, total, settings = cfg) {
  const bike = { ...createBike(), x: 0, speed: kmh / KMH };
  let steer = 0;
  const log = { maxLean: 0, maxRate: 0, maxJump: 0, bike };
  for (let t = 0; t < total; t += DT) {
    bike.speed = kmh / KMH;
    const oldRate = bike.leanRate;
    steer = rampSteer(steer, t < hold ? 1 : 0, DT);
    stepBike(bike, { throttle: 0, brake: 0, steer }, settings, DT);
    log.maxLean = Math.max(log.maxLean, bike.lean * DEG);
    log.maxRate = Math.max(log.maxRate, Math.abs(bike.leanRate * DEG));
    log.maxJump = Math.max(log.maxJump, Math.abs(bike.leanRate - oldRate) * DEG);
  }
  return log;
}

test('a tap is a small lean, holding is a big one, and high speed feels heavier', () => {
  const tap = press(120, 0.12, 2);
  const hold = press(120, 1.5, 1.5);
  const fast = press(280, 1.5, 1.5);
  console.log(`120 km/h: tap ${tap.maxLean.toFixed(1)} deg, hold ${hold.maxLean.toFixed(0)} deg at ${hold.maxRate.toFixed(0)} deg/s; 280 km/h: ${fast.maxRate.toFixed(0)} deg/s`);
  assert.ok(tap.maxLean > 1 && tap.maxLean < 14);
  assert.ok(hold.maxLean > 30);
  assert.ok(fast.maxRate < 0.95 * hold.maxRate);
  assert.ok(hold.maxJump < 16);   // no sudden jerks from one step to the next
});

test('letting go stands the bike up, and it keeps going where it points', () => {
  for (const kmh of [80, 150, 250]) {
    const { bike } = press(kmh, 0.35, 2.5, wide);
    const heading = bike.heading;
    for (let t = 0; t < 1; t += DT) stepBike(bike, { throttle: 0, brake: 0 }, wide, DT);
    console.log(`${kmh} km/h: points ${(heading * DEG).toFixed(1)} deg to the right after a 0.35 s press`);
    assert.ok(Math.abs(bike.lean * DEG) < 0.5 && heading > 0.01);
    assert.ok(Math.abs(bike.heading - heading) * DEG < 0.2);
  }
});

test('the bike answers the key quickly', () => {
  for (const kmh of [60, 100, 200, 280]) {
    const bike = { ...createBike(), speed: kmh / KMH };
    let steer = 0; const at = {};
    for (let t = 0; t < 1; t += DT) {
      bike.speed = kmh / KMH;
      steer = rampSteer(steer, 1, DT);
      stepBike(bike, { throttle: 0, brake: 0, steer }, cfg, DT);
      for (const d of [5, 20]) if (bike.lean * DEG >= d) at[d] ??= Math.round((t + DT) * 1000);
    }
    console.log(`${kmh} km/h: ms to lean 5/20 deg: ${at[5]} / ${at[20]}`);
    assert.ok(at[5] < 170);
  }
});

test('hitting the rail turns the bike smoothly instead of snapping it', () => {
  const bike = { ...createBike(), speed: 45, x: 7.5, heading: 0.15 };
  let biggest = 0;
  for (let t = 0; t < 1; t += DT) {
    const before = bike.heading;
    stepBike(bike, { throttle: 0, brake: 0 }, cfg, DT);
    biggest = Math.max(biggest, Math.abs(bike.heading - before) * DEG);
  }
  assert.ok(biggest < 0.6 && bike.speed > 25);
});

test('hands off, the bike never steers by itself, even in a bend', () => {
  for (const kmh of [80, 150, 250]) {
    const bike = { ...createBike(), speed: kmh / KMH };
    for (let t = 0; t < 1; t += DT) {
      stepBike(bike, { throttle: 0, brake: 0 }, cfg, DT, 1 / 527);
      assert.equal(bike.lean, 0);
    }
  }
});

test('slow corners can be as tight as in RIDE 5, with no jumps between speeds', () => {
  let last = null;
  for (let kmh = 20; kmh <= 120; kmh += 2) {
    const { bike, maxLean } = press(kmh, 3, 3, wide);
    const turning = bike.sideways / bike.speed * DEG;
    if (kmh % 20 === 0 || kmh === 46) console.log(`${kmh} km/h: lean ${maxLean.toFixed(0)} deg, turning ${turning.toFixed(0)} deg/s, radius ${(bike.speed ** 2 / bike.sideways).toFixed(0)} m`);
    assert.ok(turning > 17 && turning < 56);
    if (last) assert.ok(Math.abs(turning - last) < 4);
    last = turning;
    if (kmh === 46) assert.ok(maxLean > 45 && bike.speed ** 2 / bike.sideways < 18);   // the hairpin at 3:17
  }
});

test('the lean builds up at the pace measured in RIDE 5', () => {
  for (const kmh of [46, 100, 160, 250]) {
    const bike = { ...createBike(), x: 0, speed: kmh / KMH };
    let steer = 0; const at = {};
    const ride = (key, seconds, each) => {
      for (let t = 0; t < seconds; t += DT) {
        bike.speed = kmh / KMH;
        steer = rampSteer(steer, key, DT);
        stepBike(bike, { throttle: 0, brake: 0, steer }, wide, DT);
        each(t, bike.lean * DEG);
      }
    };
    ride(1, 2.5, (t, lean) => { for (const d of [15, 40]) if (lean > d) at[d] ??= t; });
    let flip = 0;
    ride(-1, 2.5, () => { flip = Math.max(flip, -bike.leanRate * DEG); });
    const settling = 25 / (at[40] - at[15]);
    console.log(`${kmh} km/h: 40 deg after ${at[40].toFixed(2)} s, settling in at ${settling.toFixed(0)} deg/s, flip ${flip.toFixed(0)} deg/s`);
    assert.ok(settling > 25 && settling < 50);
    assert.ok(flip > 35 && flip < 110 && (kmh < 100 || flip > 55));
  }
});

test('at every low speed the first moment of a turn is calm', () => {
  const rows = [];
  for (let kmh = 2; kmh <= 120; kmh += 2) {
    const bike = { ...createBike(), x: 0, speed: kmh / KMH };
    let steer = 0; let wrong = 0; let peak = 0; let settled = 0;
    for (let t = 0; t < 2; t += DT) {
      bike.speed = kmh / KMH;
      steer = rampSteer(steer, 1, DT);
      const before = bike.heading;
      stepBike(bike, { throttle: 0, brake: 0, steer }, wide, DT);
      settled = (bike.heading - before) / DT * DEG;
      wrong = Math.min(wrong, settled);
      peak = Math.max(peak, settled);
    }
    if ([2, 4, 10, 20, 30, 40, 50, 80, 120].includes(kmh)) {
      rows.push(`${kmh}: ${wrong.toFixed(1)} / ${peak.toFixed(1)} / ${settled.toFixed(1)}`);
    }
    if (kmh <= 50) assert.ok(wrong > -0.5, `${kmh} km/h kicks the wrong way: ${wrong.toFixed(1)}`);
    // From 80 to 120 km/h it blends back into the sharper high-speed feel.
    if (kmh <= 80) assert.ok(peak < settled * 1.35 && peak < 60, `${kmh} km/h turns too hard: ${peak.toFixed(1)}`);
  }
  console.log(`km/h: wrong way / peak / settled turn in deg/s\n${rows.join('\n')}`);
});

test('spinning wheels make the bike slower to flip, and thin wheels would lean like tan(lean)', () => {
  const flip = (kmh, inertia) => {
    const free = { ...wide, frontWheelInertia: inertia };
    const bike = { ...createBike(), speed: kmh / KMH, gear: 6 };
    let fastest = 0;
    for (let t = 0; t < 4; t += DT) {
      bike.speed = kmh / KMH;
      stepBike(bike, { throttle: 0, brake: 0, steer: t < 2 ? 1 : -1 }, free, DT);
      if (t > 2) fastest = Math.max(fastest, -bike.leanRate * DEG);
    }
    return fastest;
  };
  assert.ok(flip(120, 0.484) > flip(250, 0.484) + 8);
  assert.ok(Math.abs(flip(120, 0) - flip(250, 0)) < 5);       // without spin the speed does not matter
  assert.ok(Math.abs(turnFor(0.7, { ...cfg, tyreRound: 0, hangOff: 0, frontWheelInertia: 0, wheelInertia: 0 }) - Math.tan(0.7)) < 1e-9);
});
