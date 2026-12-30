// Whoever presses Play and waits must not be knocked down by a car from behind.
#include "play/ride.hpp"
#include "tests/cpp/check.hpp"

// How many of 100 starts end with the standing bike on the ground.
static int knockedDown(int traffic, int wet) {
  static const int CARS[] = {0, 14, 28};
  Options options;
  options.traffic = traffic;
  options.wet = wet;
  int hits = 0;
  for (int seed = 1; seed <= 100; seed++) {
    Ride ride;
    ride.cfg = rideConfig(options);
    ride.restart(options);
    ride.traffic = newTraffic(CARS[traffic], seed * 9973, ride.bike.distance, wet ? 0.85 : 1);
    for (int i = 0; i < 6 * 240 && !ride.down; i++) ride.step();
    hits += ride.down;
  }
  std::printf("%s traffic, %s road: %d of 100 hit\n", traffic == 1 ? "light" : "heavy", wet ? "wet" : "dry", hits);
  return hits;
}

int main() {
  for (const int traffic : {1, 2})
    for (const int wet : {0, 1}) CHECK(knockedDown(traffic, wet) == 0);
  return done();
}
