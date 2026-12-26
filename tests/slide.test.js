import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as dry, wetConfig as wet } from '../src/config.js';
import { createBike, stepBike, cornerSpeed, turnFor, leanFor } from '../src/physics.js';
import { tyreGrip, slipFor } from '../src/tyre.js';
import { roadCurvature, groundUnder, waterAt, WET_REPEAT, LAP } from '../src/road.js';
import { rampSteer } from '../src/input.js';

const DT = 1 / 240;
const KMH = 3.6;
const DEG = 180 / Math.PI;

// Lean fully at a steady speed, then give gas for one second, then let go of it.
function gasInCorner(settings, throttle, kmh = 90, gear = 2) {
  const cfg = { ...settings, railDistance: 1e9 };
  const bike = { ...createBike(), speed: kmh / KMH, gear };
  for (let i = 0; i < 360; i++) { bike.speed = kmh / KMH; stepBike(bike, { throttle: 0, brake: 0, steer: 1 }, cfg, DT); }
  const before = Math.abs(bike.slide * DEG);
  let most = 0; let jump = 0; let old = bike.slide;
  for (let i = 0; i < 240; i++) {
    stepBike(bike, { throttle, brake: 0, steer: 1 }, cfg, DT);
    most = Math.max(most, bike.slide * DEG); jump = Math.max(jump, Math.abs(bike.slide - old) * DEG); old = bike.slide;
  }
  let caught = 0;
  for (let i = 0; i < 480; i++) {
    stepBike(bike, { throttle: 0, brake: 0, steer: 1 }, cfg, DT);
    if (Math.abs(bike.slide * DEG) > 1) caught = i * DT;
  }
  return { before, most, caught, jump };
}

test('gas in a corner slides the back out, more in the wet, and easing off brings it back', () => {
  const show = (name, r) => console.log(`${name}: slides ${r.most.toFixed(1)} deg, back in line after ${r.caught.toFixed(2)} s`);
  const wetHalf = gasInCorner(wet, 0.5); const wetFull = gasInCorner(wet, 1); const dryFull = gasInCorner(dry, 1);
  show('wet, half gas', wetHalf); show('wet, full gas', wetFull); show('dry, full gas', dryFull);
  assert.ok(wetFull.most > 12 && wetFull.most < 28);
  assert.ok(wetHalf.most > 3 && wetHalf.most < 0.6 * wetFull.most && dryFull.most < 0.5 * wetFull.most);
  for (const r of [wetHalf, wetFull, dryFull]) {
    assert.ok(r.before < 1);                    // no gas, no slide
    assert.ok(r.caught < 1.9 && r.jump < 0.6);    // always recovers, never snaps
  }
});

test('a wet road means longer braking, slower starts and less lean', () => {
  const stop = (cfg) => {
    const bike = { ...createBike(), speed: 100 / KMH, gear: 3 };
    while (bike.speed > 0) stepBike(bike, { throttle: 0, brake: 1 }, cfg, DT);
    return bike.travelled;
  };
  const start = (cfg) => {
    const bike = createBike(); let t = 0;
    while (bike.speed * KMH < 80) { stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT); t += DT; }
    return t;
  };
  console.log(`100-0: dry ${stop(dry).toFixed(0)} m, wet ${stop(wet).toFixed(0)} m; 0-80: dry ${start(dry).toFixed(2)} s, wet ${start(wet).toFixed(2)} s`);
  assert.ok(stop(wet) > 1.12 * stop(dry) && start(wet) > 1.1 * start(dry));
  assert.ok(turnFor(wet.maxLean / DEG, wet) < wet.tyreGrip);     // full lean is still inside the grip
});

test('a careful keyboard rider can ride the whole wet lap', () => {
  const cfg = wet;
  for (const kmh of [80, 140, 200]) {
    const bike = { ...createBike(), speed: 20 };
    let steer = 0; let key = 0; let nextLook = 0; let furthest = 0; let slid = 0;
    for (let t = 0; bike.distance < LAP; t += DT) {
      assert.ok(t < 600);
      let safe = kmh / KMH;
      for (let ahead = 0; ahead < 400; ahead += 10) {
        const v = 0.92 * cornerSpeed(roadCurvature(bike.distance + ahead), cfg);
        safe = Math.min(safe, Math.sqrt(v ** 2 + 2 * 5 * Math.max(0, ahead - 10)));
      }
      bike.speed = Math.min(safe, bike.speed + 4 * DT);
      if (t >= nextLook) {
        nextLook = t + 0.1;
        const bend = bike.speed ** 2 * roadCurvature(bike.distance + bike.speed * 0.45);
        const heading = Math.max(-0.12, Math.min(0.12, (1.8 - bike.x) * 0.9 / bike.speed));
        const error = leanFor((bend + bike.speed * (heading - bike.heading) * 1.2) / 9.81, cfg) - bike.riderLean;
        key = Math.abs(error) < 0.07 ? 0 : Math.sign(error);
      }
      steer = rampSteer(steer, key, DT);
      const speed = bike.speed;
      bike.gear = bike.speed < 25 ? 3 : 5;
      stepBike(bike, { throttle: 0.3, brake: 0, steer }, cfg, DT, roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase, bike.x));
      bike.speed = speed;
      furthest = Math.max(furthest, Math.abs(bike.x - 1.8)); slid = Math.max(slid, Math.abs(bike.slide * DEG));
      assert.ok(!bike.touchingRail, `hit the rail at ${kmh} km/h after ${bike.distance.toFixed(0)} m`);
    }
    console.log(`wet lap, up to ${kmh} km/h: at most ${furthest.toFixed(1)} m off line, slides up to ${slid.toFixed(0)} deg`);
  }
});

test('a tyre grips best at a small slip and then lets go; a wet one bites as fast but runs out sooner', () => {
  for (const cfg of [dry, wet]) {
    const best = tyreGrip(cfg.tyrePeakSlip, cfg);
    assert.ok(Math.abs(best - cfg.tyreGrip) < 1e-9);
    assert.ok(tyreGrip(cfg.tyrePeakSlip * 0.7, cfg) < best && tyreGrip(cfg.tyrePeakSlip * 1.4, cfg) < best);
    for (const share of [0.1, 0.5, 0.9]) assert.ok(Math.abs(tyreGrip(slipFor(share, cfg), cfg) / cfg.tyreGrip - share) < 1e-9);
  }
  const bite = (cfg) => tyreGrip(0.005, cfg) / 0.005;
  assert.ok(Math.abs(bite(wet) / bite(dry) - 1) < 0.1 && wet.tyrePeakSlip < dry.tyrePeakSlip);
  // Points read from figure 4 of Bartolozzi 2021, a sport tyre on a dry road.
  for (const [slip, grip] of [[0.025, 0.6], [0.05, 1.0], [0.075, 1.25], [0.1, 1.37], [0.12, 1.4], [0.17, 1.37]]) {
    assert.ok(Math.abs(tyreGrip(slip, dry) - grip) < 0.04, `slip ${slip}`);
  }
});

test('only the back tyre drives: with no weight on it there is no push', () => {
  const push = (weightMove) => {
    const bike = { ...createBike(), speed: 30, gear: 2, push: weightMove };
    for (let i = 0; i < 24; i++) { bike.push = weightMove; bike.speed = 30; stepBike(bike, { throttle: 1, brake: 0 }, wet, DT); }
    return bike.acceleration;
  };
  console.log(`full gas in the wet: ${push(8).toFixed(1)} m/s^2 with the weight at the back, ${push(-11).toFixed(1)} with it at the front`);
  assert.ok(push(8) > 5 && push(-11) < 0.35 * push(8));
});

test('a puddle takes grip away where it is painted, and much more at speed', () => {
  let wettest = 0; let under = 0; let count = 0;
  for (let d = 0; d < WET_REPEAT; d += 0.5) for (let x = -7; x <= 7; x += 0.5) {
    const water = waterAt(d, x); wettest = Math.max(wettest, water); under += water > 0.3; count++;
    assert.ok(water >= 0 && Math.abs(water - waterAt(d + WET_REPEAT, x)) < 1e-9);
  }
  assert.ok(wettest === 1 && under / count > 0.1 && under / count < 0.4);
  // The same corner and the same gas, with and without water under the wheels.
  const slide = (water, kmh) => {
    const cfg = { ...wet, railDistance: 1e9 };
    const bike = { ...createBike(), speed: kmh / 3.6, gear: 4 };
    let most = 0;
    for (let i = 0; i < 480; i++) {
      bike.speed = kmh / 3.6;
      const under = i > 400 && i < 440 ? water : 0;
      stepBike(bike, { throttle: 0.2, brake: 0, steer: 1 }, cfg, DT, 0, { front: 0, rear: 0, slope: 0, waterFront: under, waterRear: under });
      if (i > 400) most = Math.max(most, bike.slide * DEG);
    }
    return most;
  };
  console.log(`crossing a puddle while leaned over: slides ${slide(1, 60).toFixed(1)} deg at 60 km/h, ${slide(1, 130).toFixed(1)} at 130, without it ${slide(0, 130).toFixed(1)}`);
  assert.ok(slide(1, 60) < 1 && slide(0, 130) < 1);
  assert.ok(slide(1, 130) > 3 && slide(1, 130) < 25);
});

test('the wind moves weight from the front tyre to the back one', () => {
  // Same acceleration (none), different wind: more weight at the back lets it brake harder.
  const drag = (dragArea) => {
    const bike = { ...createBike(), speed: 80, gear: 2 };
    for (let i = 0; i < 120; i++) { bike.speed = 80; bike.push = 0; stepBike(bike, { throttle: 0, brake: 0 }, { ...wet, dragArea, engineBrakeSlip: 1 }, DT); }
    return -bike.acceleration * wet.mass - 0.5 * wet.airDensity * dragArea * 80 ** 2;
  };
  assert.ok(drag(0.375) > drag(0) + 100);
});
