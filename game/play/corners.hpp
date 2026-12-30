// Which corners are tight, how fast is safe, and where their signs and arrow boards stand.
#pragma once

#include "native/physics.hpp"

#include <vector>

// start and end in metres, side (1 = right, -1 = left), radius in metres and safe speed in km/h.
struct Bend {
  double start, end;
  int side;
  double radius, safe;
};
struct SpeedSign {
  double at;
  int side;
  double safe;
};
struct ArrowBoard {
  double at;
  int side;
  double turn;
};
struct RoadSigns {
  std::vector<SpeedSign> signs;
  std::vector<ArrowBoard> boards;
};

std::vector<Bend> findCorners(const Config& cfg);
// Signs before the tight corners, and boards with arrows along their outside.
RoadSigns roadSigns(const Config& cfg);
// How far to look into the bend, in radians: the direction of the road a bit more than a second ahead.
double lookAhead(double distance, double speed);
