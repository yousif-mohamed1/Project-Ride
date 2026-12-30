// How often the picture is drawn.
#pragma once

#include <algorithm>

inline const double CALM_PICTURES = 30;  // a second: in the menu, or behind another window

// Seconds to rest before the next picture. sinceLast: how long ago the last one began.
inline double restBefore(bool calm, double sinceLast) {
  return calm ? std::max(0.0, 1 / CALM_PICTURES - sinceLast) : 0;
}
