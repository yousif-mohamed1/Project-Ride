// Changing the road between dry and wet keeps the traffic: the same cars in the same places, only more careful.
#include "play/ride.hpp"
#include "tests/cpp/check.hpp"

#include <cmath>

int main() {
  Options options;
  options.traffic = 2;
  Ride ride;
  ride.cfg = rideConfig(options);
  ride.restart(options);
  for (int i = 0; i < 240; i++) ride.step();
  const Traffic dry = ride.traffic;

  options.wet = 1;
  ride.changeRoad(options);
  CHECK(ride.traffic.count == dry.count);
  CHECK(ride.traffic.careful < dry.careful);
  for (int i = 0; i < int(dry.count); i++) {
    const Car &now = ride.traffic.cars[i], &old = dry.cars[i];
    CHECK(now.distance == old.distance && now.x == old.x && now.speed == old.speed && now.kind == old.kind);
    CHECK(std::abs(now.wanted / old.wanted - ride.traffic.careful / dry.careful) < 1e-12);
  }

  // Asking again changes nothing, and a dry road brings the old speed back.
  ride.changeRoad(options);
  CHECK(std::abs(ride.traffic.cars[0].wanted / dry.cars[0].wanted - ride.traffic.careful) < 1e-12);
  options.wet = 0;
  ride.changeRoad(options);
  CHECK(std::abs(ride.traffic.cars[0].wanted - dry.cars[0].wanted) < 1e-9);
  return done();
}
