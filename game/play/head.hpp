// How a bump reaches the head of the rider. The suspension moves the bike, and the rider's body is a soft spring
// between the seat and the head. A sitting person swings most at 4 to 6 times a second, and then the head moves about
// 1.5 times as far as the seat. Faster shaking hardly reaches the head.
#pragma once

#include <algorithm>
#include <cmath>

struct Head {
  double above = 0, rate = 0;  // m above its place on the bike, and m/s

  // faster: how much the speed of the bike upwards changed in this time, in m/s
  void step(double faster, double dt) {
    if (dt <= 0) return;
    static const double PACE = 2 * 3.141592653589793 * 5, DAMPING = 0.45;  // 5 Hz. 0.45 gives the 1.5 times
    const int parts = int(std::ceil(dt / 0.002));
    const double tick = dt / parts;
    for (int i = 0; i < parts; i++) {
      rate += (-faster / dt - PACE * PACE * above - 2 * DAMPING * PACE * rate) * tick;
      above = std::clamp(above + rate * tick, -0.05, 0.05);
    }
  }
};
