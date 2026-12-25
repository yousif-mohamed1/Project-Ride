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
