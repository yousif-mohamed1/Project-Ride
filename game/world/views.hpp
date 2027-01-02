// The three views, and everything the camera does to make speed feel fast.
#pragma once

#include "play/head.hpp"
#include "render/graphics.hpp"
#include "world/motorcycle.hpp"

class Views {
 public:
  void update(const View& view, const Motorcycle& bike, int chosen, float shake, float dt);
  Camera camera;

 private:
  float turn = 0, pull = 0, lean = 0, look = 0, time = 0;
  float leanRate = 0, hillRate = 0, sitRate = 0, pushRate = 0;
  float sit = 0;        // helmet view: 1 = lying on the tank, -1 = up in the wind, as Bike.tuck but softer
  float push = 0;       // helmet view: how hard the bike pulls at his head. Above 0 = the gas
  float sideways = 1;   // 1 = right of the bike, -1 = left
  float hill = 0;       // slope of the road ahead, followed a little late
  float lift = 0;       // how high the bike is above the road
  Head head;            // how the bumps move the rider
  double bodyRate = 0;  // m/s the bike went up in the last picture
};
