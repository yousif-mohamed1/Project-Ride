// How a tyre grips, using the "Magic Formula" that tyre engineers use. A tyre only pushes
// when it slips a little. More slip gives more grip, up to a peak. After the peak the grip
// fades, and that is the moment a tyre lets go.
// slip: 0.1 means the rubber moves 10% faster than the road, or points about 6 degrees away.
#pragma once

#include "physics.hpp"
#include <cmath>

inline double tyreSteepness(const Config& cfg) {
  return tan(3.141592653589793 / 2 / cfg.tyreShape) / cfg.tyrePeakSlip;
}

// Grip compared with the weight on the tyre.
inline double tyreGrip(double slip, const Config& cfg) {
  return cfg.tyreGrip * sin(cfg.tyreShape * atan(tyreSteepness(cfg) * slip));
}

// The other way round: how much slip gives this share (0..1) of the best grip.
inline double slipFor(double share, const Config& cfg) {
  return tan(asin(share < 0.985 ? share : 0.985) / cfg.tyreShape) / tyreSteepness(cfg);
}
