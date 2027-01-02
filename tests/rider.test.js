// The rider weighs 75 kg and moves: to the inside, back, forwards and down. That changes the bike.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig } from './bridge/bikes.js';
import { createBike, stepBike, shift } from './bridge/physics.js';
import { rampSteer } from './bridge/controls.js';

const DT = 1 / 240;
const DEG = 180 / Math.PI;
const open = { ...bikeConfig, railDistance: 1e9 };
const still = { ...open, slideBack: 0, slideForward: 0, tuckDown: 0, sitUpDrag: 0 };   // a rider who sits like a statue
const FULL_HANG = open.hangOff * open.mass / open.riderMass;

test('in a corner the body goes first, needs time, and comes back to the middle', () => {
  const bike = { ...createBike(), speed: 30, gear: 4 };
  let steer = 0; let fastest = 0;
  const go = (key, seconds) => {
    for (let t = 0; t < seconds; t += DT) {
      bike.speed = 30; steer = rampSteer(steer, key, DT);
      stepBike(bike, { throttle: 0.2, brake: 0, steer }, open, DT);
      fastest = Math.max(fastest, Math.abs(bike.bodySideRate));
    }
  };
  go(1, 0.1);
  assert.ok(bike.bodySide < 0.05, 'not at once');
  go(1, 0.4);
  const early = bike.bodySide / FULL_HANG; const leaned = bike.lean / 0.8;
  console.log(`after 0.5 s the body is ${(early * 100).toFixed(0)}% there, the bike ${(leaned * 100).toFixed(0)}%, fastest ${fastest.toFixed(2)} m/s`);
  assert.ok(early > leaned);
  go(1, 2);
  assert.ok(Math.abs(bike.bodySide - FULL_HANG) < 0.005);
  go(-1, 3);
  assert.ok(Math.abs(bike.bodySide + FULL_HANG) < 0.005);
  go(0, 3);
  assert.ok(Math.abs(bike.bodySide) < 0.002 && Math.abs(bike.lean) * DEG < 0.2);
  assert.ok(fastest < 1.5, 'no faster than a person');
});

test('hanging off turns the bike tighter at the same lean', () => {
  const turn = (hangOff) => {
    const bike = { ...createBike(), speed: 30, gear: 4 };
    for (let t = 0; t < 3; t += DT) { bike.speed = 30; stepBike(bike, { throttle: 0.2, brake: 0, steer: 0.8 }, { ...open, hangOff }, DT); }
    return { lean: bike.lean * DEG, radius: 900 / bike.sideways };
  };
  const hanging = turn(open.hangOff); const sitting = turn(0);
  console.log(`at ${hanging.lean.toFixed(0)} deg: ${hanging.radius.toFixed(0)} m corner hanging off, ${sitting.radius.toFixed(0)} m sitting still`);
  assert.ok(Math.abs(hanging.lean - sitting.lean) < 0.5);
  assert.ok(hanging.radius < 0.92 * sitting.radius);
});

test('sliding back under the brakes stops shorter, and he sits normally again when stopped', () => {
  const stop = (cfg) => {
    const bike = { ...createBike(), speed: 100 / 3.6, gear: 3 };
    let distance = 0; let back = 0; let time = 0;
    for (; time < 8; time += DT) {
      distance += bike.speed * DT;
      stepBike(bike, { throttle: 0, brake: Math.min(1, time * 4), steer: 0 }, cfg, DT);
      back = Math.max(back, bike.bodyBack);
    }
    return { distance, back, bike };
  };
  const moving = stop(open); const statue = stop(still);
  console.log(`100-0: ${moving.distance.toFixed(1)} m, with a rider who does not move ${statue.distance.toFixed(1)} m`);
  assert.ok(moving.distance < statue.distance - 0.3);
  assert.ok(moving.back > 0.1 && Math.abs(moving.bike.bodyBack) < 0.002);
});

test('sitting forward on the gas keeps the front down, so the bike pulls away faster', () => {
  const launch = (cfg) => {
    const bike = createBike(); let time = 0;
    while (bike.speed < 100 / 3.6 && time < 9) {
      if (bike.rpm > 14000) shift(bike, 1, cfg);
      stepBike(bike, { throttle: 1, brake: 0 }, cfg, DT); time += DT;
    }
    return time;
  };
  const moving = launch(open); const statue = launch(still);
  console.log(`0-100: ${moving.toFixed(2)} s, with a rider who does not move ${statue.toFixed(2)} s`);
  assert.ok(moving < statue - 0.03);
});

test('sitting up catches the wind', () => {
  const slow = (tuck) => {
    const bike = { ...createBike(), speed: 80, gear: 6, tuck };
    stepBike(bike, { throttle: 0, brake: 0, steer: 0, clutch: true }, open, DT);
    return bike.acceleration;
  };
  assert.ok(slow(-1) < slow(1) - 0.8);
});

test('he lies down at speed, comes up when he closes the gas, and is a parachute under the brakes', () => {
  const ride = (input, kmh, seconds = 1.5) => {
    const bike = { ...createBike(), speed: kmh / 3.6, gear: 6, tuck: 0 };
    for (let t = 0; t < seconds; t += DT) { bike.speed = kmh / 3.6; stepBike(bike, { throttle: 0, brake: 0, steer: 0, ...input }, open, DT); }
    return bike.tuck;
  };
  const flat = ride({ throttle: 1 }, 250); const town = ride({ throttle: 1 }, 50); const coasting = ride({}, 250); const braking = ride({ brake: 1 }, 250);
  console.log(`tuck: ${flat.toFixed(2)} at 250 km/h, ${town.toFixed(2)} at 50, ${coasting.toFixed(2)} with the gas closed, ${braking.toFixed(2)} on the brakes`);
  assert.ok(flat > 0.95 && Math.abs(town) < 0.05 && coasting < -0.5 && braking < -0.95);
  const wind = (tuck) => {  // m/s^2 that only the air takes, at 250 km/h
    const at = (cfg) => { const bike = { ...createBike(), speed: 250 / 3.6, gear: 6, tuck }; stepBike(bike, { throttle: 0, brake: 0, steer: 0, clutch: true }, cfg, DT); return bike.acceleration; };
    return at({ ...open, airDensity: 1e-9 }) - at(open);
  };
  console.log(`the air slows ${wind(1).toFixed(1)} m/s^2 tucked in, ${wind(-1).toFixed(1)} sitting up`);
  assert.ok(wind(-1) / wind(1) > 1.4 && wind(-1) / wind(1) < 1.6);  // 0.500 against 0.347 m2 in the wind tunnel
});
