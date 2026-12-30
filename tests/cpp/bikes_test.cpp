// Every bike of the garage, ridden the same way: what it can do, and when it falls.
#include "check.hpp"
#include "play/controls.hpp"

#include <algorithm>

static const double DT = 1.0 / 240, DEGREES = 57.29578;
static const char* NAMES[] = {"first bike", "litre", "600", "H2R", "S 1000 RR"};
static const int BIKES = 5;
static const double UPRIGHT = 0, LOW_SIDE = 1;  // Bike::fallen

static Config bikeOn(int bike, bool wet) {
  Options options;
  options.bike = bike;
  options.wet = wet;
  Config cfg = rideConfig(options);
  cfg.railDistance = 1e9;  // an open field
  return cfg;
}

// Settle in at this speed for 1.5 s, then squeeze the brake as fast as the real key does.
static Bike brakeAt(const Config& cfg, double kmh, double steer, double brake) {
  Bike bike;
  bike.speed = kmh / 3.6;
  bike.gear = 3;
  Input input;
  for (int i = 0; i < 6 * 240 && bike.fallen == 0 && (i == 0 || bike.speed > 0); i++) {
    input.steer = rampSteer(input.steer, steer, DT);
    if (i < 360)
      bike.speed = kmh / 3.6;
    else
      input.brake = std::min(brake, input.brake + 4 * DT);
    stepBike(bike, input, cfg, DT);
  }
  return bike;
}

// Braking too hard in a deep lean washes out the front, whatever the tyres.
static void frontTyre() {
  for (int b = 0; b < BIKES; b++) {
    std::printf("front tyre: %s\n", NAMES[b]);
    const Config dry = bikeOn(b, false), wet = bikeOn(b, true);
    for (const double kmh : {100.0, 130.0, 200.0})
      for (const Config* cfg : {&dry, &wet}) {
        CHECK(brakeAt(*cfg, kmh, 1, 1).fallen == LOW_SIDE);
        CHECK(brakeAt(*cfg, kmh, 1, 0.5).fallen == UPRIGHT);
        CHECK(brakeAt(*cfg, kmh, 0, 1).fallen == UPRIGHT);
      }
    CHECK(brakeAt(dry, 60, 1, 1).fallen == UPRIGHT);
    CHECK(brakeAt(dry, 60, 0, 1).fallen == UPRIGHT);
  }
}

int main() {
  frontTyre();
  return done();
}
