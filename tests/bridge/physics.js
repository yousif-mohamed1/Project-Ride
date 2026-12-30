// The physics itself is C++, in native/physics.cpp. These functions only pass the numbers on.
import { native, useConfig, useTable, writeBike, readBike, writeInput, writeGround, writeCrash, readCrash } from './native.js';

const FLAT = { front: 0, rear: 0, slope: 0 };

// What each value of the bike means is written in native/physics.hpp.
export function createBike() {
  native.newBike();
  return readBike({});
}

// input: { throttle: 0..1, brake: 0..1, steer: -1 (left) .. 1 (right), pull, clutch: true/false }
// pull = the rider pulls back on the bars. dt: seconds
// ground: { front, rear: road height under each wheel, slope: how steep it is,
//           waterFront, waterRear: 0..1, puddles }
export function stepBike(bike, input, cfg, dt, curvature = 0, ground = FLAT) {
  useConfig(cfg);
  writeInput(input);
  writeGround(ground);
  writeBike(bike);
  native.step(dt, curvature);
  readBike(bike);
}

// direction: +1 = up, -1 = down. Returns true if the gear changed.
export function shift(bike, direction, cfg) {
  useConfig(cfg);
  writeBike(bike);
  const changed = native.shift(direction) === 1;
  readBike(bike);
  return changed;
}

// After a fall the bike and the rider move apart. See native/crash.hpp for the values.
// speedLeft: how fast the bike still goes after hitting something (m/s).
export function startCrash(bike, speedLeft = 0) {
  writeBike(bike);
  native.startCrash(bike.fallen, speedLeft);
  return readCrash({});
}

export function stepCrash(crash, cfg, dt) {
  useConfig(cfg);
  writeCrash(crash);
  native.stepCrash(dt);
  readCrash(crash);
}

// Read a value from a table of [input, output] points, blending between them.
export function lookUp(value, points) { useTable(points); return native.lookUp(value); }

export function rpmFromSpeed(speed, gear, cfg, lean = 0) { useConfig(cfg); return native.rpmFromSpeed(speed, gear, lean); }
export function turnFor(lean, cfg) { useConfig(cfg); return native.turnFor(lean); }
export function leanFor(turn, cfg) { useConfig(cfg); return native.leanFor(turn); }
export function cornerSpeed(curvature, cfg) { useConfig(cfg); return native.cornerSpeed(curvature); }
export function rollingResistance(kmh, cfg) { useConfig(cfg); return native.rollingResistance(kmh); }
export function tyreGrip(slip, cfg) { useConfig(cfg); return native.tyreGrip(slip); }
export function leanedGrip(lean, cfg) { useConfig(cfg); return native.leanedGrip(lean); }
export function slipFor(share, cfg) { useConfig(cfg); return native.slipFor(share); }
