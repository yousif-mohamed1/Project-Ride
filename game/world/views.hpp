// The three views, and everything the camera does to make speed feel fast.
#pragma once

#include "render/graphics.hpp"
#include "world/motorcycle.hpp"

class Views {
 public:
  void update(const View& view, const Motorcycle& bike, int chosen, float shake, float dt);
  Camera camera;

 private:
  float turn = 0, pull = 0, lean = 0, look = 0, time = 0;
  float leanRate = 0, hillRate = 0, sitRate = 0;
  float eye = 0;       // m above the road: the height a calm head would have
  float sit = 0;       // helmet view: 1 = head up under braking, -1 = tucked in
  float sideways = 1;  // 1 = right of the bike, -1 = left
  float hill = 0;      // slope of the road ahead, followed a little late
  float lift = 0;      // how high the bike is above the road
  float bump = 0;      // m/s, how fast the road throws the wheels up and down
  float tip = 0;       // the same, but the front against the back
};
