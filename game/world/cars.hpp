// Draws the traffic: cars, vans and trucks from models/cars.blend, with working lights. And the traffic on the other
// side of the Autobahn, which is only there to look at.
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
  enum { SALOON, ESTATE, FAMILY, VAN, TRUCK, KINDS };
  struct Kind {
    struct Piece {
      int shape, look;
    };
    std::vector<Piece> pieces;
    float signals, tailY, half;  // m: to the side of the indicators, how high the tail lamps are, half the length
  } kinds[KINDS] = {};
  int paint = 0, curtain = 0, front = 0, tail = 0, brake = 0, signal = 0, shadow = 0, beam = 0, signalShape = 0,
      spot = 0;
  std::vector<Lamp> lights;
  float time = 0;
};
