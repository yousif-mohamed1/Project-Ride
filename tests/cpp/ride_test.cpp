// The rules of a ride: waiting, falling, getting up, starting again, hints and cameras.
#include "check.hpp"
#include "play/ride.hpp"

// Nobody touches the keys: the bike stands still and no time runs.
static void waiting() {
  Ride ride;
  ride.cfg = rideConfig({});
  ride.restart({});
  for (int i = 0; i < 2 * 240; i++) ride.step();
  CHECK(ride.bike.speed == 0);
  CHECK(!ride.down);
  CHECK(ride.timer == 0);
}

int main() {
  waiting();
  return done();
}
