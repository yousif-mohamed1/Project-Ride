import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as cfg } from '../src/config.js';
import { createBike, stepBike, shift, rpmFromSpeed, lookUp } from '../src/physics.js';

const DT = 1 / 240;
const KMH = 3.6;

// Full-throttle run, shifting up near the redline. Stops at a speed or a time.
function run({ untilKmh = Infinity, seconds = 120 }) {
  const bike = createBike();
  let time = 0;
  while (time < seconds && bike.speed * KMH < untilKmh) {
    if (bike.rpm > 14000) shift(bike, 1, cfg);
    stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT);
    time += DT;
  }
  return { bike, time };
}

test('peak power is about 228 hp, like the H2', () => {
  let peak = 0;
  for (let rpm = 1000; rpm <= cfg.redlineRpm; rpm += 50) {
    peak = Math.max(peak, lookUp(rpm, cfg.torqueCurve) * rpm * 2 * Math.PI / 60 / 745.7);
  }
  console.log(`peak power: ${peak.toFixed(0)} hp`);
  assert.ok(peak > 223 && peak < 233);
});

test('acceleration matches the RIDE 5 dashboard', () => {
  const { time } = run({ untilKmh: 100 });
  const to200 = run({ untilKmh: 200 }).time - time;
  console.log(`0-100: ${time.toFixed(2)} s, 100-200: ${to200.toFixed(2)} s`);
  assert.ok(time > 2.4 && time < 2.9);
  assert.ok(to200 > 2.8 && to200 < 3.6);   // about 3 s in the video; a tyre that really slips needs longer
});

test('top speed is about 311 km/h', () => {
  const { bike } = run({ seconds: 120 });
  console.log(`top speed: ${(bike.speed * KMH).toFixed(0)} km/h in gear ${bike.gear}`);
  assert.ok(bike.speed * KMH > 303 && bike.speed * KMH < 319);
});

test('2nd gear pulls much harder than 6th at 100 km/h', () => {
  const accelerationIn = (gear) => {
    const bike = { ...createBike(), speed: 100 / KMH, gear };
    // The front rises and settles again in the first moments, so take the average.
    for (let t = 0; t < 0.6; t += DT) stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT);
    return (bike.speed - 100 / KMH) / 0.6;
  };
  console.log(`at 100 km/h: 2nd ${accelerationIn(2).toFixed(1)}, 6th ${accelerationIn(6).toFixed(1)} m/s^2`);
  assert.ok(accelerationIn(2) > 1.8 * accelerationIn(6));
});

test('brakes stop the bike from 100 km/h in a realistic distance, and it stays stopped', () => {
  const bike = { ...createBike(), speed: 100 / KMH, gear: 3 };
  for (let t = 0; t < 6; t += DT) stepBike(bike, { throttle: 0, brake: 1 }, cfg, DT);
  console.log(`100-0: ${bike.distance.toFixed(1)} m`);
  assert.equal(bike.speed, 0);
  assert.ok(bike.distance > 30 && bike.distance < 45);
});

test('releasing the throttle slows more in a low gear', () => {
  const coast = (gear) => {
    const bike = { ...createBike(), speed: 100 / KMH, gear };
    for (let t = 0; t < 2; t += DT) stepBike(bike, { throttle: 0, brake: 0 }, cfg, DT);
    return bike.speed;
  };
  assert.ok(coast(2) < coast(6));
  assert.ok(coast(6) < 100 / KMH);
});

test('the gearbox only refuses gears that do not exist', () => {
  const bike = createBike();
  assert.equal(shift(bike, -1, cfg), false);
  bike.gear = 6;
  assert.equal(shift(bike, 1, cfg), false);
  // Several gears at once, as fast as you can press the key.
  bike.speed = 230 / KMH;
  assert.ok(shift(bike, -1, cfg) && shift(bike, -1, cfg) && shift(bike, -1, cfg));
  assert.equal(bike.gear, 3);
  assert.ok(shift(bike, 1, cfg) && shift(bike, 1, cfg));
  assert.equal(bike.gear, 5);
});

test('dropping from 6th to 4th at 300 km/h drags the bike down to what 4th can do', () => {
  const drop = (gear, throttle) => {
    const bike = { ...createBike(), speed: 300 / KMH, gear: 6 };
    while (bike.gear > gear) shift(bike, -1, cfg);
    let hardest = 0; let highest = 0;
    for (let t = 0; t < 4; t += DT) {
      stepBike(bike, { throttle, brake: 0 }, cfg, DT);
      hardest = Math.min(hardest, bike.acceleration); highest = Math.max(highest, bike.rpm);
      assert.ok(Math.abs(bike.slide) < 0.05);
    }
    return { kmh: bike.speed * KMH, hardest, highest };
  };
  const limit = cfg.redlineRpm / rpmFromSpeed(1 / KMH, 4, cfg);
  const held = drop(4, 1); const closed = drop(4, 0); const sixth = drop(6, 0);
  console.log(`300 km/h, 6th to 4th, after 4 s: ${held.kmh.toFixed(0)} km/h holding the gas, ${closed.kmh.toFixed(0)} without; staying in 6th ${sixth.kmh.toFixed(0)}`);
  assert.ok(Math.abs(held.kmh - limit) < 8);
  assert.ok(closed.kmh < sixth.kmh - 5);
  assert.ok(closed.hardest < -6 && closed.hardest > -11 && closed.highest <= cfg.redlineRpm * 1.05);
});

test('each gear ends at the speed read from the RIDE 5 dashboard', () => {
  [129, 168, 206, 244, 279].forEach((kmh, i) => {
    assert.ok(Math.abs(rpmFromSpeed(kmh / KMH, i + 1, cfg) - 14000) < 250, `gear ${i + 1}`);
  });
});

test('wheelies: only when pulled, only with enough power, and never over backwards', () => {
  const ride = (kmh, gear, input, seconds = 2) => {
    const bike = { ...createBike(), speed: kmh / KMH, gear };
    let highest = 0; let sharpest = 0;
    for (let t = 0; t < seconds; t += DT) {
      bike.speed = kmh / KMH;
      const before = bike.wheelie;
      stepBike(bike, { throttle: 1, brake: 0, ...input }, cfg, DT);
      highest = Math.max(highest, bike.wheelie * 57.3);
      sharpest = Math.max(sharpest, Math.abs(bike.wheelie - before) * 57.3);
    }
    assert.ok(highest <= cfg.maxWheelie + 1 && sharpest < 0.4);
    return { highest, end: bike.wheelie * 57.3, bike };
  };
  const pulled = ride(100, 2, { pull: true });
  console.log(`wheelie at 100 km/h: by itself ${ride(100, 2, {}).highest.toFixed(1)} deg, pulled ${pulled.highest.toFixed(1)}, in 6th ${ride(200, 6, { pull: true }).highest.toFixed(1)}`);
  assert.ok(pulled.highest > 18);
  assert.ok(ride(100, 2, {}).highest <= cfg.frontLift);
  assert.ok(ride(200, 6, { pull: true }).highest < 2);
  assert.equal(ride(100, 2, { pull: true, throttle: 0 }).highest, 0);
  // Closing the throttle puts the wheel back down.
  for (let t = 0; t < 1.5; t += DT) stepBike(pulled.bike, { throttle: 0, brake: 0, pull: true }, cfg, DT);
  assert.ok(pulled.bike.wheelie * 57.3 < 0.5);
});

test('clutch in: the engine revs freely like the real H2, and the bike does not move', () => {
  const bike = createBike();
  const go = (seconds, throttle) => {
    for (let t = 0; t < seconds; t += DT) stepBike(bike, { throttle, brake: 0, clutch: true }, cfg, DT);
  };
  const until = (done, throttle) => {
    let t = 0;
    while (!done() && t < 5) { go(DT / 2, throttle); t += DT; }
    return t;
  };
  go(0.5, 0);
  assert.equal(bike.rpm, cfg.idleRpm);
  until(() => bike.rpm >= 10200, 1);
  const up = until(() => bike.rpm >= 14200, 1);
  const down = until(() => bike.rpm <= 10400, 0);
  const rest = until(() => bike.rpm <= 3100, 0);
  console.log(`10,200 to 14,200 rpm: ${up.toFixed(2)} s, back to 10,400: ${down.toFixed(2)} s, then to 3,100: ${rest.toFixed(2)} s`);
  assert.ok(up > 0.12 && up < 0.3 && down > 0.25 && down < 0.45 && rest > 0.9 && rest < 1.5);
  // Held open, it bounces off the limiter.
  let low = Infinity; let high = 0;
  go(1, 1);
  for (let i = 0; i < 240; i++) { go(DT / 2, 1); low = Math.min(low, bike.rpm); high = Math.max(high, bike.rpm); }
  assert.ok(high <= cfg.redlineRpm && low > cfg.redlineRpm - 700 && low < cfg.redlineRpm - 300);
  assert.equal(bike.speed, 0);
});

test('letting the clutch out launches the bike, and never spins or jerks it', () => {
  const bike = createBike();
  for (let i = 0; i < 480; i++) stepBike(bike, { throttle: 1, brake: 0, clutch: true }, cfg, DT);
  let previous = bike.rpm; let biggest = 0; let t = 0;
  while (bike.speed * KMH < 100 && t < 5) {
    stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT);
    biggest = Math.max(biggest, Math.abs(bike.rpm - previous)); previous = bike.rpm; t += DT;
  }
  const normal = run({ untilKmh: 100 }).time;
  console.log(`0-100 with a clutch launch: ${t.toFixed(2)} s, without: ${normal.toFixed(2)} s`);
  assert.ok(t < normal + 0.03 && t > 2.2);
  assert.ok(biggest < 120);

  // Pulling the clutch on the move lets the bike roll, and the engine settles back afterwards.
  const coast = { ...createBike(), speed: 40, gear: 4 };
  for (let i = 0; i < 480; i++) stepBike(coast, { throttle: 0, brake: 0, clutch: true }, cfg, DT);
  assert.ok(coast.speed > 36);
  for (let i = 0; i < 480; i++) stepBike(coast, { throttle: 0.3, brake: 0 }, cfg, DT);
  assert.ok(Math.abs(coast.rpm - rpmFromSpeed(coast.speed + coast.slip, coast.gear, cfg)) < 20);
});
