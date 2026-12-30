// The other cars. They are driven by C++, in native/traffic.cpp.
import { native, carNames, carValues, otherValues, useConfig, writeBike, readBike, readGround } from './native.js';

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
