// Bumps must come from the suspension: how the bike swings on its springs, and how that reaches the rider's head.
#include "check.hpp"
#include "play/head.hpp"
#include "play/ride.hpp"

#include <cmath>

static const double PI = 3.141592653589793;

// How far the head moves when the seat moves 1 up and down.
static double carried(double hertz, double dt) {
  Head head;
  const double w = 2 * PI * hertz;
  double most = 0;
  for (double t = 0; t < 6; t += dt) {
    head.step(0.005 * w * (std::cos(w * (t + dt)) - std::cos(w * t)), dt);
    if (t > 3) most = std::max(most, std::abs(0.005 * std::sin(w * (t + dt)) + head.above));
  }
  return most / 0.005;
}

static void theBodyOfTheRider() {
  double best = 0, at = 0;
  for (double hertz = 1; hertz < 15; hertz += 0.25)
    if (const double now = carried(hertz, 1.0 / 240); now > best) best = now, at = hertz;
  std::printf("the head swings most at %.2f Hz, %.2f times the seat. At 1 Hz %.2f, at 15 Hz %.2f\n", at, best,
              carried(1, 1.0 / 240), carried(15, 1.0 / 240));
  CHECK(at >= 4 && at <= 6);
  CHECK(best > 1.35 && best < 1.65);
  CHECK(std::abs(carried(1, 1.0 / 240) - 1) < 0.1);  // slow waves carry the rider along
  CHECK(carried(15, 1.0 / 240) < 0.5);               // a hopping wheel does not
  for (const double hertz : {2.0, 5.0}) CHECK(std::abs(carried(hertz, 1.0 / 60) - carried(hertz, 1.0 / 240)) < 0.08);
}

// Between two physics steps the picture gets speeds in between too, or the bumps would jitter.
static void smoothSpeeds() {
  Ride ride;
  ride.cfg = rideConfig(Options());
  ride.restart(Options());
  ride.bike.speed = 40;
  ride.bike.gear = 4;
  for (int i = 0; i < 200; i++) ride.step();
  const Bike old = ride.bike;
  ride.step();
  const View half = ride.view(0.5);
  CHECK(old.bodyFrontRate != ride.bike.bodyFrontRate);
  CHECK(std::abs(half.bodyFrontRate - (old.bodyFrontRate + ride.bike.bodyFrontRate) / 2) < 1e-9);
  CHECK(std::abs(half.bodyRearRate - (old.bodyRearRate + ride.bike.bodyRearRate) / 2) < 1e-9);
}

// Pushed down and let go, slowly in first gear so that the engine does not push on the springs. A published model of a
// motorcycle has its bounce at 1.96 Hz. The cruiser is softer.
static void springs() {
  for (int b = 0; b < bikeCount(); b++) {
    Options options;
    options.bike = b;
    Config cfg = rideConfig(options);
    cfg.springDamping = 0.05;
    Bike bike;
    bike.speed = 8;
    for (double* v : {&bike.bodyFront, &bike.bodyRear}) *v = -0.02;
    int turns = 0;
    double first = 0, last = 0, before = 0;
    for (int i = 0; i < 4 * 240; i++) {
      bike.speed = 8;
      stepBike(bike, {}, cfg, 1.0 / 240);
      const double high = bike.bodyFront + bike.bodyRear;  // the speed would also count the hopping wheels
      if (before > 0 && high <= 0) {
        (turns++ ? last : first) = i / 240.0;
      }
      before = high;
    }
    const double hertz = (turns - 1) / (last - first);
    std::printf("%s bounces at %.2f Hz\n", bikeAt(b).id, hertz);
    CHECK(b == 5 ? hertz > 1.5 && hertz < 1.8 : hertz > 1.8 && hertz < 2.1);
  }
}

int main() {
  theBodyOfTheRider();
  smoothSpeeds();
  springs();
  return done();
}
