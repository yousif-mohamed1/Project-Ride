// Draws the traffic: cars, vans and trucks from models/cars.blend and from car_shapes.cpp, and other riders, with
// working lights. And the traffic on the other side of the Autobahn, which is only there to look at.
#pragma once

#include "world/highway.hpp"
#include "play/ride.hpp"
#include "world/motorcycle.hpp"

#include <map>

class Cars {
 public:
  void build(Graphics& g, const Motorcycle& bike);  // after the bike has all its shapes
  void draw(Graphics& g, const View& view, const Highway& road, bool day, float dt);
  void lamps(Scenery& s) const {
    for (const Lamp& l : lights) s.add(l);
  }  // after draw

 private:
  struct Kind {
    struct Piece {
      int shape, look;
    };
    std::vector<Piece> pieces;
    float signals, tailY, half;  // m: to the side of the indicators, how high the tail lamps are, half the length
  };
  std::vector<Kind> cars, vans, trucks;
  struct {
    int paint, dark, rider, front, tail;
  } far = {};
  Motorcycle riders[3];  // one for each shape of bike
  struct Tilt {
    double distance = 0;
    float lean = 0, over = 0;  // over: m/s sideways
  } tilts[MOST_CARS];
  using All = std::map<std::pair<int, int>, std::vector<Copy>>;  // copies of each shape and look
  void drawRider(int i, const Car& car, const Move& at, float drift, bool day, bool blink, float dt, const View& view,
                 All& all);
  bool rays = false;
  int paint = 0, curtain = 0, dark = 0, front = 0, tail = 0, brake = 0, signal = 0, shadow = 0, beam = 0,
      signalShape = 0, spot = 0;
  std::vector<Lamp> lights;
  float time = 0;
};
