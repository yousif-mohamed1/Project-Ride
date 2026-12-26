// The road is C++ too, in native/road.cpp: corners, hills, bumps and puddles are listed there.
import { native, readGround } from './native.js';

export const LAP = native.lapLength();
export const WET_REPEAT = native.wetRepeat();
export const { roadCurvature, roadHeading, roadSlope, roadHeight, waterAt } = native;

// What the physics needs to know about the road under the bike.
export function groundUnder(distance, wheelbase, x = 0) {
  native.groundUnder(distance, wheelbase, x);
  return readGround();
}
