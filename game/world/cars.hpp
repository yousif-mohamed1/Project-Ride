// Draws the traffic: cars, vans, trucks and other riders, with working lights.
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
    int paint, dark, glass, pale, front, tail, brake;
    int rims[2][2];  // left and right, slow and fast
    std::vector<float> axles;
    float track, wheel, signals, tailY, tailZ, frontY, half;
  } cars[4], van, truck;
  struct {
    int paint, dark, rider, front, tail;
  } far = {};
  Motorcycle riders[3];  // one for each shape of bike
  struct Tilt {
    double distance = 0;
    float lean = 0, over = 0;  // over: m/s sideways
  } tilts[MOST_CARS];
  void drawRider(int i, const Car& car, const Move& at, float drift, bool day, bool blink, float dt, const View& view,
                 std::map<std::pair<int, int>, std::vector<Copy>>& all);
  bool rays = false;
  int paint = 0, dark = 0, glass = 0, pale = 0, spinning = 0, front = 0, tail = 0, brake = 0, signal = 0, shadow = 0,
      beam = 0, signalShape = 0, spot = 0;
  std::vector<Lamp> lights;
  float time = 0;
};
