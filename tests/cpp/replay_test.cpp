// The same seed and the same keys give the same ride, so a crash in traffic can be looked at again.
#include "play/ride.hpp"
#include "tests/cpp/check.hpp"

#include <cstring>

static Ride rideOff(double seed) {
  Options options;
  options.traffic = 2;
  Ride ride;
  ride.cfg = rideConfig(options);
  ride.restart(options, seed);
  ride.controls.enable(true);
  ride.controls.held[KEY_W] = true;
  for (int i = 0; i < 10 * 240; i++) ride.step();
  return ride;
}

int main() {
  const Ride first = rideOff(4711), again = rideOff(4711), other = rideOff(4712);
  CHECK(!std::memcmp(&first.traffic, &again.traffic, sizeof first.traffic));
  CHECK(!std::memcmp(&first.bike, &again.bike, sizeof first.bike));
  CHECK(std::memcmp(&first.traffic, &other.traffic, sizeof first.traffic));
  return done();
}
