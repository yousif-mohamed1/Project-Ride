// The ride itself, without any picture or sound: the bike, the traffic, falls, times and hints.
#pragma once

#include "native/crash.hpp"
#include "native/road.hpp"
#include "native/traffic.hpp"
#include "play/controls.hpp"

#include <string>

static const double STEP = 1.0 / 240;  // physics always runs at 240 steps per second

// Everything the picture needs, blended between the last two steps so motion looks smooth.
struct View : Bike {
  double throttle = 0, brake = 0;
  bool braking = false, down = false;  // down: after a fall. Then crash says where everything is
  Crash crash;
  const Traffic* traffic = nullptr;
  double behind = 0;  // seconds since the last physics step
};

struct Ride {
  Config cfg;
  Bike bike;
  Traffic traffic;
  Controls controls;
  bool down = false;
  double timer = 0, t100 = 0, t200 = 0, top = 0;  // t100, t200: 0 = not yet

  Ride();
  // seed: picks the traffic. The same seed and the same keys give the same ride again.
  void restart(const Options& options, double seed = 1);
  void fillRoad(const Options& options, double seed = 1);
  void changeRoad(const Options& options);  // wet or dry: the drivers who are there adapt
  void forgetTimes();
  void step();                    // one physics step
  void getUp();                   // back on the bike where the rider stopped
  View view(double blend) const;  // blend: 0..1 of a step
  // The names of the keys to shift up and to get up.
  std::string hint(const std::string& shiftUp = "E", const std::string& restart = "R") const;

 private:
  Bike before;
  Crash crash, crashBefore;
  double lastT100 = 0, lastT200 = 0;
  bool timed = true;  // this run began from a standstill
  void startRun();
  void record();
  bool tooFast() const;
};
