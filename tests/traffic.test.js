// The other drivers: they must drive like people, and hitting one must hurt.
import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig } from '../src/config.js';
import { createBike, startCrash, stepCrash } from '../src/physics.js';
import { createTraffic } from '../src/traffic.js';
import { carNames, carValues } from '../src/native.js';
import { roadCurvature } from '../src/road.js';

const DT = 1 / 240;
const crashes = { ...bikeConfig, crashes: 1 };
const watch = (bike) => [{ distance: bike.distance, x: bike.x, speed: bike.speed, length: 2, width: 0.7 }];
// Puts the first car exactly where we want it.
function setCar(traffic, values) {
  for (const name in values) carValues[carNames.indexOf(name)] = values[name];
  Object.assign(traffic.cars[0], values);
}

test('two minutes of traffic: nobody drives into anybody, corners are taken calmly', () => {
  for (const [name, count, pace] of [['light', 14, 40], ['heavy', 28, 28], ['heavy, bike standing', 28, 0]]) {
    const traffic = createTraffic(count, { seed: 77 });
    const bike = { distance: 0, x: 1.8, speed: pace };
    let changes = 0; let hardest = 0; let sideways = 0; let sum = 0; let seen = 0;
    const lanes = traffic.cars.map((car) => car.lane);
    for (let i = 0; i < 240 * 120; i++) {
      const bend = Math.abs(roadCurvature(bike.distance));
      const ahead = traffic.cars.some((car) => Math.abs(car.x - bike.x) < 1.6 && car.distance > bike.distance
        && car.distance - bike.distance - car.length / 2 < 4 + 1.2 * bike.speed);
      const goal = ahead ? 0 : Math.min(pace, bend > 1e-4 ? Math.sqrt(9 / bend) : 1e9);
      bike.speed = Math.max(0, bike.speed + Math.max(-7 * DT, Math.min(3 * DT, goal - bike.speed)));
      bike.distance += bike.speed * DT;
      traffic.step(watch(bike), DT);
      if (i % 24) continue;
      traffic.cars.forEach((car, a) => {
        sum += car.speed; seen += 1;
        hardest = Math.min(hardest, car.acceleration);
        sideways = Math.max(sideways, Math.abs(roadCurvature(car.distance)) * car.speed ** 2);
        if (car.lane !== lanes[a]) { changes += 1; lanes[a] = car.lane; }
        for (const other of traffic.cars.slice(a + 1)) {
          assert.ok(Math.abs(car.distance - other.distance) >= (car.length + other.length) / 2 - 0.1
            || Math.abs(car.x - other.x) >= (car.width + other.width) / 2 - 0.1, `${name}: two cars in the same place after ${i / 240} s`);
        }
      });
    }
    console.log(`${name}: ${(sum / seen * 3.6).toFixed(0)} km/h on average, ${changes} lane changes, hardest braking ${hardest.toFixed(1)} m/s^2, ${sideways.toFixed(1)} m/s^2 in corners`);
    assert.ok(changes > 5 && sideways < 6);
  }
});

test('a car behind a standing bike stops in time, or goes around it', () => {
  for (const speed of [15, 25, 35]) {
    const traffic = createTraffic(1, { seed: 5, distance: 5000 });
    const bike = { ...createBike(), distance: 5000, x: 1.8, speed: 0 };
    setCar(traffic, { distance: 4850, x: 1.8, lane: 2, kind: 0, length: 4.5, width: 1.8, speed, wanted: speed, signal: 0, wait: 1 });
    for (let i = 0; i < 240 * 15; i++) {
      traffic.step(watch(bike), DT);
      traffic.touch(bike, crashes);
      assert.equal(bike.fallen, 0, `a car at ${speed * 3.6} km/h hit the bike`);
    }
  }
});

test('riding into the back of a car is a crash, touching it slowly is not', () => {
  const hit = (cfg, bikeSpeed, carSpeed) => {
    const traffic = createTraffic(1, { seed: 5, distance: 5000 });
    const bike = { ...createBike(), distance: 5000, x: 1.8, speed: bikeSpeed };
    setCar(traffic, { distance: 5003, x: 1.8, lane: 2, kind: 0, length: 4.5, width: 1.8, speed: carSpeed });
    return { left: traffic.touch(bike, cfg), bike };
  };
  const hard = hit(crashes, 60, 28);
  assert.equal(hard.bike.fallen, 3);
  assert.ok(hard.left > 28 && hard.left < 36, 'the bike is stopped by the heavy car');
  assert.equal(hit(crashes, 30, 28).bike.fallen, 0);
  const free = hit(bikeConfig, 60, 28);
  assert.equal(free.bike.fallen, 0);
  assert.ok(free.bike.speed < 33);
});

test('filtering between two lanes is possible without touching anyone', () => {
  const traffic = createTraffic(1, { seed: 5, distance: 5000 });
  const bike = { ...createBike(), distance: 5000, x: 0, speed: 40 };
  setCar(traffic, { distance: 5000, x: 1.8, lane: 2, kind: 0, length: 4.5, width: 1.8, speed: 28 });
  traffic.touch(bike, crashes);
  assert.equal(bike.fallen, 0);
  assert.equal(bike.touchingRail, false);
});

test('after a crash the bike and the rider never go through the truck they hit', () => {
  const traffic = createTraffic(1, { seed: 5, distance: 5000 });
  const bike = { ...createBike(), distance: 4990, x: 1.8, speed: 50, fallen: 3 };
  setCar(traffic, { distance: 5000, x: 1.8, lane: 2, kind: 2, length: 13, width: 2.5, speed: 24, signal: 2, wait: 7 });
  const crash = startCrash(bike, 26);
  for (let i = 0; i < 240 * 10; i++) {
    stepCrash(crash, crashes, DT);
    traffic.block(crash);
    const [truck] = traffic.cars;
    for (const who of ['bike', 'rider']) {
      assert.ok(Math.abs(crash[`${who}Distance`] - truck.distance) > 7 || Math.abs(crash[`${who}X`] - truck.x) > 1.5, `the ${who} is inside the truck`);
    }
    traffic.step([{ distance: crash.riderDistance, x: crash.riderX, speed: Math.max(0, crash.riderAlong), length: 2, width: 1.6 }], DT);
  }
});
