#include "play/corners.hpp"

#include "native/road.hpp"

#include <algorithm>
#include <cmath>

static const double SAFE_LEAN = 33 / 57.3;  // a calm lean that also holds in the rain
static const double TIGHT = 130;            // km/h: faster corners need no sign
static const double COMING = 200 / 3.6;     // m/s: the sign gives you time to brake from this speed...
static const double BRAKING = 6;            // ...at this calm m/s^2

std::vector<Bend> findCorners(const Config& cfg) {
  std::vector<Bend> corners;
  const double lap = lapLength();
  bool inside = false;
  double start = 0, sharpest = 0;
  int side = 0;
  const auto finish = [&](double end) {
    const double speed = sqrt(9.81 * turnFor(SAFE_LEAN, cfg) / sharpest);
    corners.push_back({start, end, side, 1 / sharpest, floor(speed * 3.6 / 10) * 10});
    inside = false;
  };
  for (double at = 0; at < lap; at += 2) {
    const double bend = roadCurvature(at);
    const int turning = bend > 0 ? 1 : -1;
    if (inside && (std::abs(bend) < 5e-4 || turning != side)) finish(at);
    if (!inside && std::abs(bend) >= 5e-4) {
      inside = true;
      start = at;
      side = turning;
      sharpest = 0;
    }
    if (inside) sharpest = std::max(sharpest, std::abs(bend));
  }
  if (inside) finish(lap);
  return corners;
}

RoadSigns roadSigns(const Config& cfg) {
  RoadSigns result;
  const double lap = lapLength();
  double free = -lap;  // where the corner before ends. A sign inside it would confuse
  for (const Bend& corner : findCorners(cfg)) {
    const double before = free;
    free = corner.end;
    if (corner.safe > TIGHT) continue;
    const double brake = (COMING * COMING - (corner.safe / 3.6) * (corner.safe / 3.6)) / (2 * BRAKING);
    result.signs.push_back({fmod(std::max(before, corner.start - brake) + lap, lap), corner.side, corner.safe});
    const double gap = std::clamp(corner.radius / 7, 6.0, 16.0);
    for (double at = corner.start + gap; at < corner.end; at += gap) {
      result.boards.push_back({at, corner.side, std::min(0.5, 15 / corner.radius)});
    }
  }
  return result;
}

double lookAhead(double distance, double speed) {
  const double ahead = std::clamp(1.2 * speed, 10.0, 70.0);
  return roadHeading(distance + ahead / 2) - roadHeading(distance);
}
