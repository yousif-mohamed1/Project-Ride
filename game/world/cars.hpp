// Draws the traffic: cars, vans and trucks made of simple shapes, with working lights.
#pragma once

#include "world/highway.hpp"
#include "play/ride.hpp"

class Cars {
 public:
  void build(Graphics& g);
  void draw(Graphics& g, const View& view, const Highway& road, bool day, float dt);
  void lamps(Scenery& s) const {
    for (const Lamp& l : lights) s.add(l);
  }  // after draw

 private:
  struct Kind {
    int paint, dark, pale, front, tail, brake;
    float signals, tailY, tailZ, half;
  } kinds[4] = {};  // car, van, truck, and a higher car
  int paint = 0, dark = 0, pale = 0, front = 0, tail = 0, brake = 0, signal = 0, shadow = 0, beam = 0, signalShape = 0,
      spot = 0;
  std::vector<Lamp> lights;
  float time = 0;
};
