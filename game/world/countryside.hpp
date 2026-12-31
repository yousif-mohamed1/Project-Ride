// What stands beside the road by day: grassy hills, trees, bridges over the road, warning signs and cones. On a gloomy
// day there are noise walls too, and at dusk fields of wheat, power lines and birds.
// Everything has its fixed place along the lap, so it is there again when you come back.
#pragma once

#include "world/highway.hpp"

class Countryside {
 public:
  void build(Graphics& g);
  // hour: the time of day, see settings.hpp. speed in m/s and time in s are for the birds.
  void draw(Graphics& g, const Highway& road, double distance, int hour, float speed, float time);

 private:
  struct Plant {
    int crown[2], trunk[2];  // seen from close by, and from far away
  };
  std::vector<Plant> plants;
  std::vector<double> bridges;  // where, in metres from the start of the lap
  std::vector<float> room[2];   // how far the land reaches to the left and the right, every 2 m
  int grass = 0, leaves = 0, bark = 0, concrete = 0, orange = 0, white = 0, metal = 0, warnings[3] = {};
  int ears[2] = {}, wheat = 0, pole = 0, wire = 0, wall = 0, wallPost = 0, bird = 0, plumage = 0, wing[2] = {},
      placeSign = 0, placePlate = 0;
  int tuft = 0, bridge = 0, bank = 0, cone = 0, stripes = 0, plate = 0, post = 0;
  void measureRoom();
  float roomAt(int side, double distance) const;             // side: 0 = left, 1 = right
  double toBridge(double distance) const;                    // m along the road to the nearest one
  float heightAt(int side, double distance, float x) const;  // of the land, above the road next to it
  void land(Graphics& g, const Highway& road) const;
  void woods(Graphics& g, const Highway& road, double distance) const;
  void things(Graphics& g, const Highway& road, double distance) const;
  void fields(Graphics& g, const Highway& road, double distance) const;     // wheat
  void powerLine(Graphics& g, const Highway& road, double distance) const;  // and the signs with the name of the road
  void noiseWalls(Graphics& g, const Highway& road) const;
  void birds(Graphics& g, float speed, float time) const;
};
