// The shape of the road, as pure maths.
// curvature = 1 / corner radius. Positive bends right, negative bends left, 0 is straight.
// "distance" is measured along the middle of the road.

// One lap, repeated forever: [straight before it (m), turn (degrees, + = right), radius (m)]
// Two rules keep the road from crossing itself: the turns add up to 0, and the running
// total always stays between -85 and 85 degrees.
export const CORNERS = [
  [400, 25, 700],     // fast highway bends
  [150, -45, 400],
  [200, 35, 250],
  [120, -70, 160],
  [250, 90, 90],      // left-right-left: quick changes of direction
  [50, -85, 90],
  [150, 70, 60],
  [100, 55, 130],
  [250, -150, 22],    // hairpin, about 50 km/h
  [120, 75, 45],
  [150, -60, 110],
  [30, 55, 110],
  [200, 40, 300],
  [150, -35, 500],
];
const LAST_STRAIGHT = 900;

// Work out where each corner starts, and how long the road takes to bend into it.
let at = 0;
let facing = 0;
const laps = CORNERS.map(([straight, degrees, radius]) => {
  const angle = Math.abs(degrees) * Math.PI / 180;
  const speed = Math.sqrt(radius * 9.81 * 1.1);                  // about 48 degrees of lean
  const ramp = Math.min(1.3 * speed, 0.7 * angle * radius);      // time to lean in
  const middle = angle * radius - ramp;                          // part with a constant radius
  const corner = { start: at + straight, ramp, middle, curvature: Math.sign(degrees) / radius, facing };
  at = corner.start + 2 * ramp + middle;
  facing += degrees * Math.PI / 180;
  corner.end = at;
  corner.facingAfter = facing;
  return corner;
});
export const LAP = at + LAST_STRAIGHT;

// The corner at this distance, or the last one before it.
function find(distance) {
  const d = ((distance % LAP) + LAP) % LAP;
  let found = null;
  for (const corner of laps) {
    if (corner.start > d) break;
    found = corner;
  }
  return { corner: found, into: found ? d - found.start : 0 };
}

export function roadCurvature(distance) {
  const { corner, into } = find(distance);
  if (!corner || distance < 0) return 0;
  const { ramp, middle, curvature } = corner;
  const fromEnd = 2 * ramp + middle - into;
  if (fromEnd <= 0) return 0;
  const edge = Math.min(into, fromEnd, ramp);
  return curvature * 0.5 * (1 - Math.cos(Math.PI * edge / ramp));
}

// Direction of the road in radians (the exact integral of the curvature).
export function roadHeading(distance) {
  const { corner, into } = find(distance);
  if (!corner || distance < 0) return 0;
  const { ramp, middle, curvature } = corner;
  const fromEnd = 2 * ramp + middle - into;
  if (fromEnd <= 0) return corner.facingAfter;
  const bent = (s) => 0.5 * (s - ramp / Math.PI * Math.sin(Math.PI * s / ramp));   // integral of one ramp
  if (into <= ramp) return corner.facing + curvature * bent(into);
  if (fromEnd <= ramp) return corner.facingAfter - curvature * bent(fromEnd);
  return corner.facing + curvature * (ramp / 2 + into - ramp);
}

// Hills: [where it starts (m), how long it is (m), how much it climbs (m, minus = down)].
// The climbs add up to 0, so the lap joins up. Short hills at high speed are the wild ones:
// the crest near the end of the lap throws the bike into the air above about 260 km/h.
export const HILLS = [
  [430, 360, 9], [830, 140, -2.5], [1000, 340, -7], [1380, 180, 6], [1800, 110, -3.5],
  [2160, 240, 10], [2420, 380, -12], [2830, 130, 4], [3080, 90, -2], [3345, 250, 9],
  [3680, 110, -4], [3880, 150, -5], [4200, 160, 3], [4380, 180, 7], [4580, 400, -12],
  [5560, 110, 3.5], [5670, 110, -3.5], [5800, 90, -1.6], [5890, 90, 1.6],
];

// Single bumps, like the joints of a bridge: [where (m), height (m), length (m)].
export const BUMPS = [
  [600, 0.02, 3.5], [1120, 0.012, 3], [1450, 0.025, 4], [2300, 0.02, 3.5], [3500, 0.02, 3.5],
  [4100, 0.012, 3], [4720, 0.015, 3.5], [5480, 0.025, 4], [6050, 0.02, 3.5],
];

// No road is perfectly flat: long waves and short ripples. [length (m), height (m)]
const WAVES = [[37, 0.008], [23, 0.005], [11, 0.003], [6.3, 0.0015], [2.9, 0.001]]
  .map(([length, height]) => [2 * Math.PI * Math.round(LAP / length) / LAP, height]);

const onLap = (distance) => ((distance % LAP) + LAP) % LAP;

// Height of the hills alone.
function hillHeight(distance) {
  const d = onLap(distance);
  let height = 0;
  for (const [start, length, climb] of HILLS) {
    if (start > d) break;
    const part = Math.min((d - start) / length, 1);
    height += climb * (part - Math.sin(2 * Math.PI * part) / (2 * Math.PI));   // starts and ends gently
  }
  return height;
}

// How steep the road is: 0.05 climbs 5 m every 100 m.
export function roadSlope(distance) {
  return (hillHeight(distance + 0.5) - hillHeight(distance - 0.5));
}

// Height of the road surface in metres, with every hill, wave and bump.
export function roadHeight(distance) {
  const d = onLap(distance);
  let height = hillHeight(d);
  for (const [rate, size] of WAVES) height += size * Math.sin(rate * d);
  for (const [start, size, length] of BUMPS) {
    if (d > start && d < start + length) height += size * 0.5 * (1 - Math.cos(2 * Math.PI * (d - start) / length));
  }
  return height;
}

// Puddles, only used when it rains: [distance (m), x (m), length (m), width (m)]. The pattern
// repeats every 96 m. The picture of the wet road is painted from this same list, so what
// looks slippery really is.
export const WET_REPEAT = 96;
export const PUDDLES = [
  [6, 4.5, 9, 3], [15, -5, 12, 3.5], [24, 0.5, 7, 2.2], [33, 6, 12, 2.4], [40, -2.6, 8, 3],
  [51, 2.6, 10, 2.6], [58, -6, 14, 2.6], [67, 5.4, 8, 3], [73, -1, 10, 2], [82, -4.4, 9, 3], [87, 2.2, 7, 2.6],
];

// 0 = damp road, 1 = the middle of a puddle.
export function waterAt(distance, x) {
  const d = ((distance % WET_REPEAT) + WET_REPEAT) % WET_REPEAT;
  let water = 0;
  for (const [at, side, length, width] of PUDDLES) {
    const away = Math.hypot((d - at) / (length / 2), (x - side) / (width / 2));
    water = Math.max(water, Math.min(1, 2.5 * (1 - away)));
  }
  return water;
}

// What the physics needs to know about the road under the bike.
export function groundUnder(distance, wheelbase, x = 0) {
  return {
    front: roadHeight(distance + wheelbase / 2),
    rear: roadHeight(distance - wheelbase / 2),
    slope: roadSlope(distance),
    waterFront: waterAt(distance + wheelbase / 2, x),
    waterRear: waterAt(distance - wheelbase / 2, x),
  };
}
