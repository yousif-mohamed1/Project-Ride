// Every bike of the garage, ridden the same way: what it can do, and when it falls.
#include "check.hpp"
#include "native/road.hpp"
#include "play/controls.hpp"

#include <algorithm>
#include <cmath>

static const double DT = 1.0 / 240, DEGREES = 57.29578;
static const char* NAMES[] = {"first bike", "litre", "600", "H2R", "S 1000 RR", "cruiser"};
static const int BIKES = 6, CRUISER = 5;
static const double UPRIGHT = 0, LOW_SIDE = 1, FLIPPED = 4;  // Bike::fallen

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
        if (b != CRUISER) CHECK(brakeAt(*cfg, kmh, 1, 1).fallen == LOW_SIDE);
        CHECK(brakeAt(*cfg, kmh, 1, 0.5).fallen == UPRIGHT);
        CHECK(brakeAt(*cfg, kmh, 0, 1).fallen == UPRIGHT);
      }
    CHECK(brakeAt(dry, 60, 1, 1).fallen == UPRIGHT);
    CHECK(brakeAt(dry, 60, 0, 1).fallen == UPRIGHT);
  }
}

// Rubber that is too cold or too hot holds less, so the same rider gets round a corner slower.
static void warmTyres() {
  const auto cornering = [](const Config& cfg, double heat) {
    Bike bike;
    bike.gear = 4;
    for (int i = 0; i < 3 * 240; i++) {
      bike.speed = 35;
      bike.frontHeat = bike.rearHeat = heat;
      stepBike(bike, {0.2, 0, 1}, cfg, DT);
    }
    return bike.sideways;
  };
  for (int b = 0; b < CRUISER; b++)
    for (const bool wet : {false, true}) {
      const Config cfg = bikeOn(b, wet);
      const double best = cornering(cfg, 0);
      CHECK(cornering(cfg, -55) < 0.95 * best);
      CHECK(cornering(cfg, 55) < 0.95 * best);
    }
}

// "On, no electronics" in the menu switches every one of them off.
static void noElectronics() {
  Options options;
  options.bike = 4;  // the only one with slide control
  const Config with = rideConfig(options);
  CHECK(with.slideControl > 0 && with.pitchControl == 1 && with.abs == 1 && with.tractionSlip < 1);
  options.crashes = CRASHES_HARD;
  const Config without = rideConfig(options);
  CHECK(without.slideControl == 0 && without.pitchControl == 0 && without.abs == 0 && without.tractionSlip == 1);
}

static void stopping() {
  for (int b = 0; b < BIKES; b++) {
    const auto metres = [&](bool wet) {
      const Config cfg = bikeOn(b, wet);
      Bike bike;
      bike.speed = 100 / 3.6;
      bike.gear = 3;
      for (int i = 0; i < 10 * 240 && bike.speed > 0; i++) stepBike(bike, {0, 1}, cfg, DT);
      CHECK(bike.speed == 0 && bike.fallen == UPRIGHT);
      return bike.travelled;
    };
    const double dry = metres(false), wet = metres(true);
    std::printf("100-0, %s: %.1f m dry, %.1f m wet\n", NAMES[b], dry, wet);
    CHECK(dry > 34 && dry < 42);  // what road tests of such bikes measure
    CHECK(wet > 1.12 * dry && wet < 55);
  }
}

// Full gas in the middle of a corner.
static void sliding() {
  for (int b = 0; b < CRUISER; b++)
    for (const bool wet : {false, true})
      for (const double kmh : {70.0, 110.0}) {
        const auto gas = [&](const Config& cfg, double& furthest) {
          Bike bike;
          bike.speed = kmh / 3.6;
          bike.gear = 2;
          Input input;
          for (int i = 0; i < 4 * 240 && bike.fallen == 0; i++) {
            input.steer = rampSteer(input.steer, 1, DT);
            if (i > 312) input.throttle = std::min(1.0, input.throttle + 4 * DT);
            stepBike(bike, input, cfg, DT);
            furthest = std::max(furthest, std::abs(bike.slide) * DEGREES);
          }
          return bike.fallen;
        };
        Config cfg = bikeOn(b, wet);
        double degrees = 0, ignored = 0;
        CHECK(gas(cfg, degrees) == UPRIGHT);  // traction control saves it
        CHECK(degrees > 3 && degrees < 20);   // but it does slide
        cfg.tractionSlip = 1;
        cfg.slideControl = 0;
        CHECK(gas(cfg, ignored) == LOW_SIDE);
        // Slide control lets the back of the S 1000 RR step out less than traction control alone.
        if (b == 4 && wet) {
          Config alone = bikeOn(b, wet);
          alone.slideControl = 0;
          double further = 0;
          gas(alone, further);
          CHECK(degrees < 0.7 * further);
        }
      }
}

// Full gas from this speed, with or without Space.
static double wheelie(const Config& cfg, double kmh, int gear, bool space, double& highest) {
  Bike bike;
  bike.speed = kmh / 3.6;
  bike.gear = gear;
  Input input;
  input.pull = space;
  highest = 0;
  for (int i = 0; i < 5 * 240 && bike.fallen == 0; i++) {
    input.throttle = std::min(1.0, input.throttle + 4 * DT);
    stepBike(bike, input, cfg, DT);
    highest = std::max(highest, bike.wheelie * DEGREES);
  }
  return bike.fallen;
}

static void wheelies() {
  for (int b = 0; b < CRUISER; b++) {
    const Config cfg = bikeOn(b, false);
    double highest = 0;
    for (const double kmh : {30.0, 50.0, 70.0}) {
      CHECK(wheelie(cfg, kmh, 1, true, highest) == FLIPPED);  // pulled up and never let go
      CHECK(wheelie(cfg, kmh, 1, false, highest) == UPRIGHT);
      CHECK(highest <= cfg.frontLift + 0.5);  // the electronics hold it down
    }
    CHECK(wheelie(cfg, 200, 6, true, highest) == UPRIGHT);  // no power for it in 6th
    CHECK(highest < 2);
  }
}

// Its foot boards touch the road long before its tyres let go, and it is too long and heavy to flip.
static void cruiser() {
  for (const bool wet : {false, true}) {
    const Config cfg = bikeOn(CRUISER, wet);
    CHECK(cfg.maxLean <= 40);
    for (const double kmh : {50.0, 80.0, 120.0}) {
      Bike bike;
      bike.speed = kmh / 3.6;
      bike.gear = 2;
      Input input;
      double furthest = 0, deepest = 0;
      for (int i = 0; i < 5 * 240 && bike.fallen == 0; i++) {
        input.steer = rampSteer(input.steer, 1, DT);
        if (i > 312) input.throttle = std::min(1.0, input.throttle + 4 * DT);
        stepBike(bike, input, cfg, DT);
        furthest = std::max(furthest, std::abs(bike.slide) * DEGREES);
        deepest = std::max(deepest, std::abs(bike.lean) * DEGREES);
      }
      std::printf("cruiser, %s, full gas in a corner at %.0f: slides %.1f, leans %.1f, fallen %.0f\n",
                  wet ? "wet" : "dry", kmh, furthest, deepest, bike.fallen);
      CHECK(bike.fallen == UPRIGHT && furthest < 20 && deepest > 25 && deepest < 43);
      double highest = 0;
      const double end = wheelie(cfg, kmh, 1, true, highest);
      std::printf("  pulled up at %.0f: %.1f degrees, fallen %.0f\n", kmh, highest, end);
      CHECK(end == UPRIGHT && highest < 25);
    }
    std::printf("cruiser, hard braking in a corner: %.0f\n", brakeAt(cfg, 130, 1, 1).fallen);
  }
}

// A careful rider with keys that are on or off goes round the whole lap, and looks ten times a second.
static void lap(int b, bool wet) {
  Options options;
  options.bike = b;
  options.wet = wet;
  const Config cfg = rideConfig(options);
  const double braking = wet ? 5 : 8;
  Bike bike;
  bike.speed = 20;
  Input input;
  double gas = 0, squeeze = 0, key = 0, furthest = 0;
  const auto ramp = [](double value, double target) { return value + std::clamp(target - value, -8 * DT, 4 * DT); };
  int i = 0;
  for (; bike.distance < lapLength() && bike.fallen == 0 && i < 600 * 240; i++) {
    if (i % 24 == 0) {
      double safe = (wet ? 160 : 240) / 3.6;
      for (double ahead = 0; ahead < 500; ahead += 10) {
        const double corner = 0.88 * cornerSpeed(roadCurvature(bike.distance + ahead), cfg);
        safe = std::min(safe, std::sqrt(corner * corner + 2 * braking * std::max(0.0, ahead - 0.5 * bike.speed)));
      }
      const double hand = std::abs(bike.lean) > 0.35 ? 0.5 : 1;
      gas = bike.speed < safe - 1 ? hand : 0;
      squeeze = bike.speed > safe + 0.5 ? hand : 0;
      if (bike.rpm > 0.86 * cfg.redlineRpm) shift(bike, 1, cfg);
      if (bike.rpm < std::min(6000.0, 0.45 * cfg.redlineRpm) && bike.gear > 1) shift(bike, -1, cfg);
      const double bend = bike.speed * bike.speed * roadCurvature(bike.distance + bike.speed * 0.45);
      const double heading = std::clamp((1.8 - bike.x) * 0.9 / bike.speed, -0.12, 0.12);
      const double error = leanFor((bend + bike.speed * (heading - bike.heading) * 1.2) / 9.81, cfg) - bike.riderLean;
      key = std::abs(error) < 0.07 ? 0 : error > 0 ? 1 : -1;
    }
    input.throttle = ramp(input.throttle, gas);
    input.brake = ramp(input.brake, squeeze);
    input.steer = rampSteer(input.steer, key, DT);
    stepBike(bike, input, cfg, DT, roadCurvature(bike.distance), groundUnder(bike.distance, cfg.wheelbase, bike.x));
    furthest = std::max(furthest, std::abs(bike.x - 1.8));
  }
  std::printf("%s lap, %s: %.0f s, at most %.1f m off line, fallen %.0f at %.0f m\n", wet ? "wet" : "dry", NAMES[b],
              i * DT, furthest, bike.fallen, bike.distance);
  CHECK(bike.fallen == UPRIGHT);
  CHECK(bike.distance >= lapLength());
}

int main() {
  frontTyre();
  warmTyres();
  noElectronics();
  stopping();
  sliding();
  wheelies();
  cruiser();
  for (int b = 0; b < BIKES; b++)
    for (const bool wet : {false, true}) lap(b, wet);
  return done();
}
