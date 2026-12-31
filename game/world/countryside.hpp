// What stands beside the road by day: grassy hills, trees, bridges over the road, warning signs and cones.
// Everything has its fixed place along the lap, so it is there again when you come back.
#pragma once

#include "world/highway.hpp"

class Countryside {
 public:
  void build(Graphics& g);
  void draw(Graphics& g, const Highway& road, double distance);

 private:
  struct Plant {
    int crown[2], trunk[2];  // seen from close by, and from far away
  };
  std::vector<Plant> plants;
  std::vector<double> bridges;  // where, in metres from the start of the lap
  std::vector<float> room[2];   // how far the land reaches to the left and the right, every 2 m
  int grass = 0, leaves = 0, bark = 0, concrete = 0, orange = 0, white = 0, metal = 0, warnings[3] = {};
  int tuft = 0, bridge = 0, cone = 0, stripes = 0, plate = 0, post = 0;
  void measureRoom();
  float roomAt(int side, double distance) const;             // side: 0 = left, 1 = right
  float heightAt(int side, double distance, float x) const;  // of the land, above the road next to it
  void land(Graphics& g, const Highway& road) const;
  void woods(Graphics& g, const Highway& road, double distance) const;
  void things(Graphics& g, const Highway& road, double distance) const;
};
