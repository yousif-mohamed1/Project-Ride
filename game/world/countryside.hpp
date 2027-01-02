// What makes every time of day on the Autobahn its own: cones and birds by day, noise walls when it is gloomy, and at
// dusk fields of wheat and power lines. The land itself is in land.cpp, and the buildings and signs are in places.cpp.
// Everything has its fixed place along the lap, so it is there again when you come back.
#pragma once

#include "world/highway.hpp"

class Countryside {
 public:
  void build(Graphics& g);
  // hour: the time of day, see settings.hpp. speed in m/s and time in s are for the birds.
  void draw(Graphics& g, const Highway& road, double distance, int hour, float speed, float time);

 private:
  int orange = 0, white = 0, cone = 0, stripes = 0, ears[2] = {}, wheat = 0, pole = 0, wood = 0, wire = 0, wall = 0,
      wallPost = 0, bird = 0, plumage = 0, wing[2] = {};
  static float open(const Highway& road, double distance);
  static bool stand(Move& out, const Highway& road, int side, double distance, float x);  // side: 0 = left, 1 = right
  void works(Graphics& g, const Highway& road) const;
  void fields(Graphics& g, const Highway& road, double distance) const;  // wheat
  void powerLine(Graphics& g, const Highway& road, double distance) const;
  void noiseWalls(Graphics& g, const Highway& road) const;
  void birds(Graphics& g, float speed, float time) const;
};
