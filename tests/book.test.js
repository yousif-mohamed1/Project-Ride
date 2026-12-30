// Checks against numbers printed in V. Cossalter, "Motorcycle Dynamics", 2nd edition.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as cfg, wetConfig as wet } from './bridge/bikes.js';
import { createBike, stepBike, rollingResistance, rpmFromSpeed } from './bridge/physics.js';

const DT = 1 / 240;
const DEG = 180 / Math.PI;
const wide = { ...cfg, railDistance: 1e9 };

// Lets a swing die out. Returns how often it swings per second, and its damping ratio.
function swing(kmh, kick, read, setup = wide) {
  const bike = { ...createBike(), speed: kmh / 3.6, gear: 6 };
  for (let i = 0; i < 240; i++) { bike.speed = kmh / 3.6; stepBike(bike, { throttle: 0.3, brake: 0 }, setup, DT); }
  kick(bike);
  const crossings = []; const peaks = []; let most = 0; let before = read(bike);
  for (let i = 0; i < 480; i++) {
    bike.speed = kmh / 3.6;
    stepBike(bike, { throttle: 0.3, brake: 0 }, setup, DT);
    const now = read(bike);
    if (now * before < 0 && most > 0.001) { crossings.push(i * DT); peaks.push(most); most = 0; }
    most = Math.max(most, Math.abs(now)); before = now;
  }
  const fade = Math.log(peaks[0] / peaks[1]);      // from one side to the other
  return { hertz: 0.5 / (crossings[1] - crossings[0]), damping: fade / Math.hypot(fade, Math.PI) };
}

test('weave: the back swings about twice a second, and calms down more slowly at speed', () => {
  const at = (kmh) => swing(kmh, (bike) => { bike.slideRate = 0.5; }, (bike) => bike.slide);
  const slow = at(110); const fast = at(216); const top = at(300);
  console.log(`weave at 110/216/300 km/h: ${[slow, fast, top].map((s) => `${s.hertz.toFixed(1)} Hz, damping ${s.damping.toFixed(2)}`).join(' | ')}`);
  for (const one of [slow, fast, top]) assert.ok(one.hertz > 1.5 && one.hertz < 3);
  assert.ok(slow.damping > fast.damping && fast.damping > top.damping && top.damping > 0.1);
  assert.ok(fast.damping > 0.15 && fast.damping < 0.32);     // the book: 0.17 to 0.28 at 60 m/s
});

test('wobble: the bars shake about 8 times a second, and the steering damper calms them', () => {
  const at = (kmh, steeringDamper) =>
    swing(kmh, (bike) => { bike.wobble = 0.1; }, (bike) => bike.wobble, { ...wide, steeringDamper });
  const damped = at(110, cfg.steeringDamper); const free = at(110, 0);
  console.log(`wobble at 110 km/h: ${damped.hertz.toFixed(1)} Hz, damping ${damped.damping.toFixed(2)}, without steering damper ${free.damping.toFixed(2)}`);
  assert.ok(damped.hertz > 6 && damped.hertz < 9);
  assert.ok(damped.damping > 1.8 * free.damping);
});

test('kick back: a front wheel that lands crooked shakes the bars, and then they calm down', () => {
  let landed = 0; let end = 0;
  for (let start = 0; start < 60; start += 10) {               // the road pushes differently at each place
    const bike = { ...createBike(), speed: 50, gear: 5, travelled: start };
    for (let i = 0; i < 720; i++) {
      bike.speed = 50;
      if (i >= 240 && i < 324) bike.wheelie = 0.1;                // held up for a third of a second
      if (i === 324) bike.wheelie = 0;
      stepBike(bike, { throttle: 0, brake: 0 }, wide, DT);
      if (i >= 324) landed = Math.max(landed, Math.abs(bike.wobble) * DEG);
      if (i > 600) end = Math.max(end, Math.abs(bike.wobble) * DEG);
    }
  }
  console.log(`landing: the bars shake ${landed.toFixed(1)} deg, one second later ${end.toFixed(1)}`);
  assert.ok(landed > 1 && landed < 8.6 && end < 0.5);
});

test('rolling resistance is about 1.1 kW at 100 km/h and 12 kW at 250 km/h for 200 kg', () => {
  const power = (kmh) => rollingResistance(kmh, { tyrePressure: 2.25 }) * 200 * 9.81 * kmh / 3.6 / 1000;
  console.log(`rolling resistance: ${power(100).toFixed(1)} and ${power(250).toFixed(1)} kW`);
  assert.ok(Math.abs(power(100) - 1.2) < 0.2 && Math.abs(power(250) - 12) < 1);
});

test('the bike sits lower in a corner, and on the gas the chain keeps the back from sinking', () => {
  const ride = (input, setup = wide) => {
    const bike = { ...createBike(), speed: 25, gear: 3 };
    for (let i = 0; i < 360; i++) { bike.speed = 25; stepBike(bike, { throttle: 0, brake: 0, ...input }, setup, DT); }
    return { front: bike.bodyFront * 1000, rear: bike.bodyRear * 1000, load: bike.load };
  };
  const straight = ride({}); const corner = ride({ steer: 1 });
  const gas = ride({ throttle: 1 }); const noChain = ride({ throttle: 1 }, { ...wide, squatRatio: 1e9 });
  console.log(`corner: ${(straight.front - corner.front).toFixed(0)} mm lower in front, ${(straight.rear - corner.rear).toFixed(0)} behind; full gas: front ${gas.front.toFixed(0)}, rear ${gas.rear.toFixed(0)} mm, without the chain ${noChain.rear.toFixed(0)}`);
  assert.ok(straight.rear - corner.rear > 10 && straight.rear - corner.rear < 50);
  assert.ok(Math.abs(corner.load - 1) < 0.05 && Math.abs(gas.load - 1) < 0.05);     // the tyres still carry the same weight
  assert.ok(gas.front > 10 && Math.abs(gas.rear) < 12 && noChain.rear < gas.rear - 10);
});

test('the back brake does more in the rain than on a dry road', () => {
  const stop = (setup) => {
    const bike = { ...createBike(), speed: 100 / 3.6, gear: 3 };
    while (bike.speed > 0) stepBike(bike, { throttle: 0, brake: 1 }, setup, DT);
    return bike.travelled;
  };
  console.log(`100-0: dry ${stop(wide).toFixed(1)} m, wet ${stop({ ...wet, railDistance: 1e9 }).toFixed(1)} m`);
  assert.ok(stop(wide) < 41 && stop(wide) > 36 && stop(wet) < 50);        // Motorrad measured about 40 m on a real H2
});

test('a leaned tyre rolls on its smaller edge, so the revs rise in a corner', () => {
  const rise = rpmFromSpeed(30, 3, cfg, 50 / DEG) / rpmFromSpeed(30, 3, cfg) - 1;
  console.log(`revs at 50 degrees of lean: ${(rise * 100).toFixed(0)}% higher`);
  assert.ok(rise > 0.06 && rise < 0.16);
});

test('a deep corner costs speed, a gentle one does not', () => {
  const lost = (lean) => {
    const roll = { ...wide, maxLean: lean };
    const bike = { ...createBike(), speed: 30, gear: 6 };
    for (let i = 0; i < 480; i++) { bike.speed = 30; stepBike(bike, { throttle: 0, brake: 0, steer: 1, clutch: true }, roll, DT); }
    return -bike.acceleration;
  };
  assert.ok(lost(50) > lost(15) + 0.05);
});
