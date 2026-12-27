// Which corners are tight, how fast is safe, and where their signs and arrow boards stand.
import { roadCurvature, LAP } from './road.js';
import { turnFor } from './physics.js';

const SAFE_LEAN = 33 / 57.3;     // a calm lean that also holds in the rain
const TIGHT = 130;               // km/h: faster corners need no sign
const COMING = 200 / 3.6;        // m/s: the sign gives you time to brake from this speed...
const BRAKING = 6;               // ...at this calm m/s^2

// Each corner: start and end in metres, side (1 = right, -1 = left), radius and safe speed in km/h.
export function findCorners(cfg) {
  const corners = [];
  let now = null;
  for (let at = 0; at < LAP; at += 2) {
    const bend = roadCurvature(at);
    if (now && (Math.abs(bend) < 5e-4 || Math.sign(bend) !== now.side)) { now.end = at; corners.push(now); now = null; }
    if (!now && Math.abs(bend) >= 5e-4) now = { start: at, side: Math.sign(bend), sharpest: 0 };
    if (now) now.sharpest = Math.max(now.sharpest, Math.abs(bend));
  }
  if (now) corners.push({ ...now, end: LAP });
  return corners.map(({ start, end, side, sharpest }) => {
    const speed = Math.sqrt(9.81 * turnFor(SAFE_LEAN, cfg) / sharpest);
    return { start, end, side, radius: 1 / sharpest, safe: Math.floor(speed * 3.6 / 10) * 10 };
  });
}

// Signs before the tight corners, and boards with arrows along their outside.
export function roadSigns(cfg) {
  const signs = [];
  const boards = [];
  let free = -LAP;       // where the corner before ends. A sign inside it would confuse
  for (const corner of findCorners(cfg)) {
    const before = free;
    free = corner.end;
    if (corner.safe > TIGHT) continue;
    const brake = (COMING ** 2 - (corner.safe / 3.6) ** 2) / (2 * BRAKING);
    signs.push({ at: (Math.max(before, corner.start - brake) + LAP) % LAP, side: corner.side, safe: corner.safe });
    const gap = Math.max(6, Math.min(16, corner.radius / 7));
    for (let at = corner.start + gap; at < corner.end; at += gap) {
      boards.push({ at, side: corner.side, turn: Math.min(0.5, 15 / corner.radius) });
    }
  }
  return { signs, boards };
}

// How far to look into the bend, in radians: the direction of the road a bit more than a second ahead.
export function lookAhead(distance, speed, roadHeading) {
  const ahead = Math.max(10, Math.min(70, 1.2 * speed));
  return roadHeading(distance + ahead / 2) - roadHeading(distance);
}
