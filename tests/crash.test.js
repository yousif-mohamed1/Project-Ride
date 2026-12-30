// Falling off: it must happen when you ask too much, and never when you ride well.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig, wetConfig } from './bridge/bikes.js';
import { createBike, stepBike, shift, cornerSpeed, leanFor, leanedGrip, startCrash, stepCrash } from './bridge/physics.js';
import { roadCurvature, groundUnder, LAP } from './bridge/road.js';
import { rampSteer } from './bridge/controls.js';

const DT = 1 / 240;
const LOW = 1; const HIGH = 2; const HIT = 3;
const dry = { ...bikeConfig, crashes: 1 };
const wet = { ...wetConfig, crashes: 1 };
const noTraction = (cfg) => ({ ...cfg, tractionSlip: 1 });
const open = (cfg) => ({ ...cfg, railDistance: 1e9 });
const ramp = (value, target) => value + Math.max(-8 * DT, Math.min(4 * DT, target - value));

// Leans in with the key held. gas, brake and steer are functions of time.
function ride(cfg, kmh, gear, { gas = () => 0, brake = () => 0, steer = () => 1 }, seconds = 4) {
  const bike = { ...createBike(), speed: kmh / 3.6, gear };
  let throttle = 0; let squeeze = 0; let keys = 0;
  for (let t = 0; t < seconds && !bike.fallen; t += DT) {
    throttle = ramp(throttle, gas(t)); squeeze = ramp(squeeze, brake(t)); keys = rampSteer(keys, steer(t), DT);
    stepBike(bike, { throttle, brake: squeeze, steer: keys }, open(cfg), DT);
  }
  return bike;
}

test('a leaned tyre holds less, as Pacejka measured', () => {
  assert.equal(leanedGrip(0, bikeConfig), 1);
  assert.ok(Math.abs(leanedGrip(52 / 57.3, bikeConfig) - 0.89) < 0.01);
});

test('grabbing the whole brake in a deep lean washes the front out: a low side', () => {
  for (const cfg of [dry, wet]) {
    for (const kmh of [100, 130, 200]) {
      assert.equal(ride(cfg, kmh, 3, { brake: (t) => (t > 1.5 ? 1 : 0) }).fallen, LOW);
      assert.equal(ride(cfg, kmh, 3, { brake: (t) => (t > 1.5 ? 0.5 : 0) }).fallen, 0, 'half a squeeze is safe');
      const scare = ride(cfg, kmh, 3, { brake: (t) => (t > 1.5 && t < 1.75 ? 1 : 0) });
      assert.equal(scare.fallen, 0, 'letting go in time saves it');
      assert.ok(scare.frontSlide < 0.02);
      assert.equal(ride(cfg, kmh, 3, { brake: () => 1, steer: () => 0 }).fallen, 0, 'upright it is safe');
    }
  }
});

test('traction control saves the back; without it full gas in a corner is a low side', () => {
  const gas = (t) => (t > 1.3 ? 1 : 0);
  for (const cfg of [dry, wet]) {
    for (const kmh of [70, 110]) {
      assert.equal(ride(cfg, kmh, 2, { gas }).fallen, 0);
      assert.equal(ride(noTraction(cfg), kmh, 2, { gas }).fallen, LOW);
    }
  }
});

test('standing up in a slide and shutting the gas is a high side', () => {
  const exit = { gas: (t) => (t > 1.3 && t < 2.1 ? 1 : 0), steer: (t) => (t < 1.8 ? 1 : 0) };
  for (const cfg of [dry, wet]) {
    assert.equal(ride(noTraction(cfg), 160, 3, exit).fallen, HIGH);
    assert.equal(ride(cfg, 160, 3, exit).fallen, 0, 'traction control prevents it');
  }
});

test('the rail: a gentle touch scrapes, a steep hit is a crash. With crashes off nobody falls', () => {
  const into = (cfg, degrees) => {
    const bike = { ...createBike(), speed: 50, gear: 4, x: 7, heading: degrees / 57.3 };
    for (let i = 0; i < 240 && !bike.fallen; i++) stepBike(bike, { throttle: 0, brake: 0, steer: 0 }, cfg, DT);
    return bike.fallen;
  };
  assert.equal(into(dry, 3), 0);
  assert.equal(into(dry, 15), HIT);
  assert.equal(into(bikeConfig, 15), 0);
  assert.equal(ride(bikeConfig, 130, 3, { brake: (t) => (t > 1.5 ? 1 : 0) }).fallen, 0);
});

test('bike and rider slide on, apart from each other, and stop on the road', () => {
  for (const cfg of [dry, wet]) {
    for (const fallen of [LOW, HIGH, HIT]) {
      const bike = { ...createBike(), speed: 150 / 3.6, lean: 0.8, fallen, distance: 100 };
      const crash = startCrash(bike, 20);
      let highest = 0;
      for (let t = 0; t < 20; t += DT) {
        stepCrash(crash, cfg, DT);
        highest = Math.max(highest, crash.riderUp);
        for (const who of ['bike', 'rider']) assert.ok(Math.abs(crash[`${who}X`]) <= cfg.railDistance);
      }
      const slid = { bike: crash.bikeDistance - 100, rider: crash.riderDistance - 100 };
      console.log(`${cfg === wet ? 'wet' : 'dry'} fall ${fallen} at 150 km/h: bike ${slid.bike.toFixed(0)} m, rider ${slid.rider.toFixed(0)} m, flew ${highest.toFixed(1)} m high`);
      assert.ok(Math.hypot(crash.bikeAlong, crash.riderAlong) < 0.1, 'both stopped');
      if (fallen !== HIT) assert.ok(slid.bike > slid.rider + 10, 'the heavy bike goes further');
      assert.ok(slid.rider > 80 && slid.rider < 260);
      if (fallen === HIGH) assert.ok(highest > 1.3);
    }
  }
});

test('a good keyboard rider with real gas and brakes gets around the lap without falling', () => {
  for (const [name, cfg, kmh, hard] of [['dry', dry, 160, 8], ['dry', dry, 240, 8], ['wet', wet, 100, 5], ['wet', wet, 160, 5]]) {
    const bike = { ...createBike(), speed: 20 };
    let steer = 0; let key = 0; let nextLook = 0; let throttle = 0; let brake = 0; let gas = 0; let squeeze = 0; let t = 0;
    let furthest = 0; let front = 0; let slid = 0;
    for (; bike.distance < LAP; t += DT) {
      assert.ok(t < 600);
      if (t >= nextLook) {              // reacts 10 times a second, like a person
        nextLook = t + 0.1;
        let safe = kmh / 3.6;
        for (let ahead = 0; ahead < 500; ahead += 10) {
          const v = 0.88 * cornerSpeed(roadCurvature(bike.distance + ahead), cfg);
          safe = Math.min(safe, Math.sqrt(v ** 2 + 2 * hard * Math.max(0, ahead - 0.5 * bike.speed)));
        }
        const leaned = Math.abs(bike.lean) > 0.35;
        gas = bike.speed < safe - 1 ? (leaned ? 0.5 : 1) : 0;
        squeeze = bike.speed > safe + 0.5 ? (leaned ? 0.5 : 1) : 0;
        if (bike.rpm > 12500) shift(bike, 1, cfg);
        if (bike.rpm < 6000 && bike.gear > 1) shift(bike, -1, cfg);
        const bend = bike.speed ** 2 * roadCurvature(bike.distance + bike.speed * 0.45);
        const heading = Math.max(-0.12, Math.min(0.12, (1.8 - bike.x) * 0.9 / bike.speed));
        const error = leanFor((bend + bike.speed * (heading - bike.heading) * 1.2) / 9.81, cfg) - bike.riderLean;
        key = Math.abs(error) < 0.07 ? 0 : Math.sign(error);
      }
      throttle = ramp(throttle, gas); brake = ramp(brake, squeeze); steer = rampSteer(steer, key, DT);
      stepBike(bike, { throttle, brake, steer }, cfg, DT, roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase, bike.x));
      furthest = Math.max(furthest, Math.abs(bike.x - 1.8)); front = Math.max(front, bike.frontSlide); slid = Math.max(slid, Math.abs(bike.slide));
      assert.equal(bike.fallen, 0, `${name}, up to ${kmh} km/h: fell at ${bike.distance.toFixed(0)} m, ${(bike.speed * 3.6).toFixed(0)} km/h, lean ${(bike.lean * 57.3).toFixed(0)}, front ${bike.frontSlide.toFixed(2)}, slide ${(bike.slide * 57.3).toFixed(0)}`);
    }
    console.log(`${name} lap, up to ${kmh} km/h: ${t.toFixed(0)} s, at most ${furthest.toFixed(1)} m off line, back slid ${(slid * 57.3).toFixed(0)} deg, front ${front.toFixed(2)} of 0.30`);
  }
});
