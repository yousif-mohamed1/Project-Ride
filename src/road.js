// The shape of the highway, as pure maths.
// curvature = 1 / corner radius. Positive bends right, negative bends left, 0 is straight.
// "distance" is measured along the middle of the road.

const START_STRAIGHT = 400;  // metres of straight road before the first corner

// Each bend is a wave: [tightest curvature, how stretched out it is in metres]
const BENDS = [
  [0.0011, 220],
  [0.0008, 125],
];

export function roadCurvature(distance) {
  const d = distance - START_STRAIGHT;
  if (d <= 0) return 0;
  return BENDS.reduce((sum, [size, stretch]) => sum + size * Math.sin(d / stretch), 0);
}

// Direction of the road in radians (the exact integral of the curvature).
export function roadHeading(distance) {
  const d = distance - START_STRAIGHT;
  if (d <= 0) return 0;
  return BENDS.reduce((sum, [size, stretch]) => sum + size * stretch * (1 - Math.cos(d / stretch)), 0);
}
