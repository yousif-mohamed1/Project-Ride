// Rain around the camera, and sparks when metal scrapes over the road or the guard rail.
#pragma once

#include "render/graphics.hpp"

#include <random>

class Drops {
 public:
  void build(Graphics& g);
  // vx, vz: how fast we ride (m/s).
  void drawRain(Graphics& g, Vec eye, float vx, float vz, float dt);
  // from: where the metal touches. vx, vz: how fast it moves over the road.
  void spark(Vec from, float vx, float vz, float dt);
  void drawSparks(Graphics& g, float vx, float vz, float dt);

 private:
  struct Spark {
    float left = 0;
    Vec at, speed;
  };
  std::vector<Vec> rain;
  std::vector<Spark> sparks;
  size_t next = 0;
  float waiting = 0;
  int rainLook = 0, sparkLook = 0;
  std::minstd_rand random{3};
  float chance() { return float(random() % 100000) / 100000; }
};
