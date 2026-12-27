// What happens after the bike goes down. The bike and the rider come apart: each one flies,
// falls, slides and tumbles by itself until it stops.
#pragma once

#include "physics.hpp"

struct Falling {
  double distance = 0, x = 0, up = 0;         // m along the road, right of its middle, above it
  double along = 0, across = 0, rise = 0;     // m/s in the same directions
  double yaw = 0, yawRate = 0;                // radians, turning like a compass
  double roll = 0, rollRate = 0;              // radians, turning around its own length
};

struct Crash {
  double time = 0;                            // s since it went wrong
  double kind = 0;                            // 1 = low side, 2 = high side, 3 = hit something, 4 = flipped backwards, 5 = over the front
  Falling bike, rider;
};

// speedLeft: how fast the bike itself still goes after hitting something, in m/s.
Crash startCrash(const Bike& bike, double kind, double speedLeft);
void stepCrash(Crash& crash, const Config& cfg, double dt);

#define FALLING_VALUES(EACH, who) \
  EACH(who##Distance) EACH(who##X) EACH(who##Up) EACH(who##Along) EACH(who##Across) EACH(who##Rise) \
  EACH(who##Yaw) EACH(who##YawRate) EACH(who##Roll) EACH(who##RollRate)
#define CRASH_VALUES(EACH) EACH(time) EACH(kind) FALLING_VALUES(EACH, bike) FALLING_VALUES(EACH, rider)
