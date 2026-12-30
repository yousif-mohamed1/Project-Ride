// The 0-100 time belongs to a run that began from a standstill, and to nothing else.
#include "play/ride.hpp"
#include "tests/cpp/check.hpp"

// Full gas for this long, shifting up in time.
static void gas(Ride& ride, double seconds) {
  ride.controls.held[KEY_W] = true;
  for (double t = 0; t < seconds; t += STEP) {
    if (ride.bike.rpm > ride.cfg.redlineRpm * 0.95) shift(ride.bike, 1, ride.cfg);
    ride.step();
  }
}

int main() {
  Options options;
  options.traffic = 0;
  Ride ride;
  ride.cfg = rideConfig(options);
  ride.restart(options);
  ride.controls.enable(true);
  gas(ride, 6);
  CHECK(ride.bike.speed * 3.6 > 100);
  CHECK(ride.t100 > 2 && ride.t100 < 6);

  // Another bike or set-up while it is moving: this is no run from 0.
  ride.forgetTimes();
  gas(ride, 1);
  CHECK(ride.t100 == 0 && ride.t200 == 0 && ride.timer == 0);
  CHECK(ride.top > 100);

  // From a standstill it counts again, also with the gas already open.
  ride.restart(options);
  ride.controls.enable(true);
  gas(ride, 6);
  CHECK(ride.t100 > 2 && ride.t100 < 6);

  // Getting up after a fall is a standstill too.
  ride.bike.fallen = fall::LOW_SIDE;
  while (!ride.down) ride.step();
  ride.getUp();
  CHECK(ride.timer == 0);
  gas(ride, 1);
  CHECK(ride.timer > 0.9 && ride.timer < 1.1);
  return done();
}
