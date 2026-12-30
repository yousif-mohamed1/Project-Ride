// Loads the C++ of the game, compiled into build/physics.wasm, and talks to it.
// C++ and JavaScript share one block of memory, where every value is a double.
import { readFile } from 'node:fs/promises';

const file = await readFile(new URL('../../build/physics.wasm', import.meta.url)).catch(() => {
  throw new Error('build/physics.wasm is missing, so there is nothing to test. Run "npm test", which builds it first.');
});
// The C++ library asks for a few things of the system. The physics never uses them.
const system = new Proxy({}, { get: (_, name) => () => { throw new Error(`the physics called ${String(name)}`); } });
const { instance } = await WebAssembly.instantiate(file, { wasi_snapshot_preview1: system });
export const native = instance.exports;
native._initialize();

const memory = native.memory.buffer;
const numbersAt = (address, count) => new Float64Array(memory, address, count);
function namesAt(address) {
  const bytes = new Uint8Array(memory, address);
  return new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0))).trim().split(' ');
}

const TABLE = 33;                                       // a count, then 16 pairs
const TABLES = ['torqueCurve', 'slowLean', 'slowRollRate', 'slowCountersteer', 'tyreBend', 'puddleGrip'];
const configNames = namesAt(native.configNames());
const config = numbersAt(native.configAt(), configNames.length);
const tables = numbersAt(native.tablesAt(), TABLES.length * TABLE);
const gears = numbersAt(native.gearsAt(), 9);
const oneTable = numbersAt(native.tableAt(), TABLE);
const input = numbersAt(native.inputAt(), 5);
const ground = numbersAt(native.groundAt(), 7);
const bikeNames = namesAt(native.bikeNames());
const bikeValues = numbersAt(native.bikeAt(), bikeNames.length);
const crashNames = namesAt(native.crashNames());
const crashValues = numbersAt(native.crashAt(), crashNames.length);
export const carNames = namesAt(native.carNames());
const MOST_CARS = 32;
export const carValues = numbersAt(native.carsAt(), MOST_CARS * carNames.length);
export const otherValues = numbersAt(native.othersAt(), 10);
const YES_NO = new Set(['clutch', 'fuelCut', 'airborne', 'wheelieLimited', 'stoppieLimited', 'gripLimited', 'touchingRail']);
const yesNo = bikeNames.map((name) => YES_NO.has(name));

function writeTable(place, at, points = []) {
  if (points.length > 16) throw new Error('A table can have at most 16 points.');
  place[at] = points.length;
  points.forEach(([from, to], i) => { place[at + 1 + 2 * i] = from; place[at + 2 + 2 * i] = to; });
}

// Settings are only copied when they are different ones, so make a new object to change them.
let current = null;
export function useConfig(cfg) {
  if (cfg === current) return;
  current = cfg;
  configNames.forEach((name, i) => { config[i] = cfg[name] ?? 0; });
  TABLES.forEach((name, i) => writeTable(tables, i * TABLE, cfg[name]));
  gears.fill(0);
  gears.set([cfg.gears?.length ?? 0, ...cfg.gears ?? []]);
}

// The settings the C++ has just made, as an object.
export function readConfig() {
  current = null;
  const cfg = {};
  configNames.forEach((name, i) => { cfg[name] = config[i]; });
  TABLES.forEach((name, i) => {
    const table = tables.slice(i * TABLE, (i + 1) * TABLE);
    cfg[name] = Array.from({ length: table[0] }, (_, at) => [table[1 + 2 * at], table[2 + 2 * at]]);
  });
  cfg.gears = [...gears.slice(1, 1 + gears[0])];
  return cfg;
}

// The settings as the C++ sees them.
export function configNumbers(cfg) {
  useConfig(cfg);
  return [...config, ...tables, ...gears];
}

export function useTable(points) { writeTable(oneTable, 0, points); }

export function writeBike(bike) {
  for (let i = 0; i < bikeNames.length; i++) bikeValues[i] = bike[bikeNames[i]];
}

export function readBike(bike) {
  for (let i = 0; i < bikeNames.length; i++) bike[bikeNames[i]] = yesNo[i] ? bikeValues[i] !== 0 : bikeValues[i];
  return bike;
}

export function writeCrash(crash) { crashNames.forEach((name, i) => { crashValues[i] = crash[name]; }); }
export function readCrash(crash) {
  crashNames.forEach((name, i) => { crash[name] = crashValues[i]; });
  return crash;
}

export function writeInput({ throttle, brake, steer = 0, pull = false, clutch = false }) {
  input[0] = throttle; input[1] = brake; input[2] = steer; input[3] = pull ? 1 : 0; input[4] = clutch ? 1 : 0;
}

export function writeGround({ front, rear, slope, waterFront = 0, waterRear = 0, wake = 0, gust = 0 }) {
  ground[0] = front; ground[1] = rear; ground[2] = slope; ground[3] = waterFront; ground[4] = waterRear; ground[5] = wake; ground[6] = gust;
}

export function readGround() {
  const [front, rear, slope, waterFront, waterRear, wake, gust] = ground;
  return { front, rear, slope, waterFront, waterRear, wake, gust };
}
