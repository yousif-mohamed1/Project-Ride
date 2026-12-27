// The other cars. They are driven by C++, in native/traffic.cpp.
import { native, carNames, carValues, otherValues, useConfig, writeBike, readBike, readGround } from './native.js';

const HEIGHTS = [1.35, 2.1, 3.8];        // car, van, truck: a rider can fly over a car, not over a truck

export const CARS = { none: 0, light: 14, heavy: 28 };

// careful: below 1 the drivers go slower, for a wet road.
export function createTraffic(count, { seed = 1 + Math.floor(Math.random() * 1e6), distance = 0, careful = 1 } = {}) {
  native.newTraffic(count, seed, distance, careful);
  const cars = Array.from({ length: count }, () => ({}));
  const read = () => cars.forEach((car, i) => {
    carNames.forEach((name, j) => { car[name] = carValues[i * carNames.length + j]; });
  });
  read();
  return {
    cars,
    // others: what the drivers have to watch out for, the bike first. [{ distance, x, speed, length, width }]
    step(others, dt) {
      others.forEach(({ distance: at, x, speed, length, width }, i) => otherValues.set([at, x, speed, length, width], 5 * i));
      native.stepTraffic(others.length, dt);
      read();
    },
    // After a crash: the bike and the rider bounce off the cars instead of going through them.
    block(crash) {
      for (const who of ['bike', 'rider']) {
        for (const car of cars) {
          if (crash[`${who}Up`] > HEIGHTS[car.kind]) continue;
          const along = crash[`${who}Distance`] - car.distance;
          const across = crash[`${who}X`] - car.x;
          const deep = car.length / 2 + 0.6 - Math.abs(along);
          const wide = car.width / 2 + 0.4 - Math.abs(across);
          if (deep <= 0 || wide <= 0) continue;
          if (deep < wide || Math.abs(crash[`${who}Along`] - car.speed) * 0.02 > deep) {
            const side = Math.sign(along) || -1;
            crash[`${who}Distance`] = car.distance + side * (car.length / 2 + 0.6);
            const away = (crash[`${who}Along`] - car.speed) * side;       // negative: still moving into it
            if (away < 0) crash[`${who}Along`] = car.speed - 0.2 * away * side;
          } else {
            const side = Math.sign(across) || 1;
            crash[`${who}X`] = car.x + side * (car.width / 2 + 0.4);
            if (crash[`${who}Across`] * side < 0) crash[`${who}Across`] *= -0.3;
          }
        }
      }
    },
    // The air around the bike: { wake, gust }, see native/physics.hpp.
    air(bike) {
      writeBike(bike);
      native.airAround();
      const { wake, gust } = readGround();
      return { wake, gust };
    },
    // Did the bike touch a car? Returns the speed it keeps after a crash, or -1.
    touch(bike, cfg) {
      useConfig(cfg);
      writeBike(bike);
      const left = native.touchTraffic();
      readBike(bike);
      return left;
    },
  };
}
