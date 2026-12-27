// The other drivers. Each one follows the car in front with the Intelligent Driver Model
// (Treiber and Kesting, "Traffic Flow Dynamics", chapter 11), changes lanes when that helps
// without cutting anyone up, and slows down for corners. They see the bike too.
#pragma once

#include "physics.hpp"

struct Car {
  double distance = 0, x = 0;                 // its middle: m along the road, m right of the road's middle
  double speed = 0, acceleration = 0;
  double kind = 0;                            // 0 = car, 1 = van, 2 = truck
  double length = 4.5, width = 1.8;
  double lane = 0;                            // 0 (left, fast) .. 3 (right, slow), where it is going
  double signal = 0;                          // -1 = left, 1 = right, 2 = both: it was hit
  double wait = 0;                            // s until it moves over, or thinks about lanes again
  double wanted = 30;                         // m/s on an empty road
  double corner = 1e9;                        // m/s the road ahead allows
  double look = 0;                            // picks its paint
};

struct Obstacle { double distance = 0, x = 0, speed = 0, length = 0, width = 0; };

static const int MOST_CARS = 32;
static const int MOST_OBSTACLES = 2;

struct Traffic {
  double count = 0;
  double random = 1;
  double careful = 1;                         // less than 1: slower, for a wet road
  Car cars[MOST_CARS];
};

Traffic newTraffic(int count, double seed, double distance, double careful);
// others: the bike, or after a crash the bike and the rider.
void stepTraffic(Traffic& traffic, const Obstacle* others, int otherCount, double dt);
// Did the bike touch a car? A soft touch pushes it aside; a hard one sets bike.fallen.
// Returns the speed the bike keeps after a hard hit, or -1.
double touchTraffic(Traffic& traffic, Bike& bike, const Config& cfg);

// What the other cars do to the air around the bike: how fast it already moves along behind them
// (m/s), and how hard they push the bike aside while it passes (N, positive = right).
struct Air { double wake = 0, push = 0; };
Air airAround(const Traffic& traffic, const Bike& bike);

#define CAR_VALUES(X) \
  X(distance) X(x) X(speed) X(acceleration) X(kind) X(length) X(width) X(lane) X(signal) X(wait) \
  X(wanted) X(corner) X(look)
