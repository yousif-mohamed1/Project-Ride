// The speed signs, the arrow boards and where the camera looks.
#include "check.hpp"
#include "native/road.hpp"
#include "play/corners.hpp"
#include "play/settings.hpp"

#include <algorithm>
#include <cmath>

int main() {
  Options wetRoad;
  wetRoad.wet = 1;
  const Config dry = makeConfig({}), wet = makeConfig(wetRoad);
  const std::vector<Bend> corners = findCorners(dry);
  const RoadSigns road = roadSigns(dry);
  const double lap = lapLength();

  // Every speed is safe, also in the rain, and not silly slow.
  for (const Bend& corner : corners) {
    CHECK(corner.safe / 3.6 < cornerSpeed(1 / corner.radius, wet));
    CHECK(corner.safe / 3.6 > 0.5 * cornerSpeed(1 / corner.radius, dry));
  }

  // Signs come early enough to brake, and never inside another corner.
  CHECK(road.signs.size() >= 5);
  for (const auto& sign : road.signs) {
    double gap = lap;
    for (const Bend& corner : corners) {
      if (corner.side == sign.side && corner.safe == sign.safe)
        gap = std::min(gap, std::fmod(corner.start - sign.at + lap, lap));
      CHECK(sign.at <= corner.start || sign.at >= corner.end);
    }
    CHECK(gap > 40 && gap < 300);
  }

  // Arrows stand in the bend and point the right way.
  CHECK(road.boards.size() > 20);
  for (const auto& board : road.boards) CHECK(roadCurvature(board.at) * board.side > 0);

  // The camera looks into a tight bend before it starts, and straight ahead on a straight road.
  for (const Bend& corner : corners)
    if (corner.radius < 100) CHECK(lookAhead(corner.start, 30) * corner.side > 0.01);
  CHECK(std::abs(lookAhead(100, 30)) < 1e-9);
  return done();
}
