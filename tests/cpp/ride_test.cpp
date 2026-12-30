// The rules of a ride: waiting, falling, getting up, starting again, hints and cameras.
#include "check.hpp"
#include "play/ride.hpp"

#include <algorithm>
#include <cmath>

static Options quiet() {  // nobody else on the road
  Options options;
  options.traffic = 0;
  return options;
}

static Ride newRide() {
  const Options options = quiet();
  Ride ride;
  ride.cfg = rideConfig(options);
  ride.restart(options);
  ride.controls.enable(true);
  return ride;
}

// Nobody touches the keys: the bike stands still and no time runs.
static void waiting() {
  Ride ride = newRide();
  for (int i = 0; i < 20 * 240; i++) ride.step();
  CHECK(ride.bike.speed == 0);
  CHECK(!ride.down);
  CHECK(ride.timer == 0);
  CHECK(ride.hint() == "");
}

// Full gas from the start, up through the gears.
static void times() {
  Ride ride = newRide();
  ride.cfg.railDistance = 1e9;
  ride.controls.held[KEY_W] = true;
  for (int i = 0; i < 12 * 240; i++) {
    if (ride.bike.rpm > 14000 && ride.bike.shiftTimer == 0) shift(ride.bike, 1, ride.cfg);
    ride.step();
  }
  CHECK(ride.t100 > 2 && ride.t100 < 3.5);
  CHECK(ride.t200 > ride.t100 + 2 && ride.t200 < 8);
  CHECK(ride.top > 200 && std::abs(ride.top - ride.bike.speed * 3.6) < 30);

  // Stop and wait: the times stay on the screen. The next run, on half gas, is timed from its own start.
  const double first = ride.t100;
  ride.controls.release();
  ride.bike.speed = 0;
  ride.bike.gear = 1;
  for (int i = 0; i < 5 * 240; i++) ride.step();
  CHECK(ride.t100 == first);
  ride.controls.held[KEY_W] = ride.controls.held[KEY_SHIFT_LEFT] = true;
  for (int i = 0; i < 9 * 240; i++) ride.step();
  CHECK(ride.t100 > first + 0.5 && ride.t100 < 9);

  // Restart: back at the start, standing, with cold tyres and no times.
  ride.controls.held[KEY_D] = true;
  for (int i = 0; i < 24; i++) ride.step();
  CHECK(ride.controls.input.steer > 0.3);
  ride.controls.release();
  ride.restart(quiet());
  CHECK(ride.timer == 0 && ride.t100 == 0 && ride.t200 == 0 && ride.top == 0);
  CHECK(ride.bike.distance == 0 && ride.bike.speed == 0 && ride.bike.gear == 1);
  CHECK(ride.bike.frontHeat < -20 && ride.bike.rearHeat < -20);
  ride.step();
  CHECK(ride.controls.input.steer == 0);
}

// Into the rail at speed: the rider falls, slides, and gets up where he stopped.
static void falling() {
  Ride ride = newRide();
  ride.bike.speed = 40;
  ride.bike.gear = 4;
  ride.bike.x = 7;
  ride.bike.heading = 0.3;
  for (int i = 0; i < 240 && !ride.down; i++) ride.step();
  CHECK(ride.down);
  CHECK(ride.bike.fallen == 3);
  CHECK(ride.hint() == "CRASH   (R: get up)");

  const double fell = ride.bike.distance;
  double seconds = 0;
  View last;
  for (; ride.down && seconds < 12; seconds += STEP) {
    last = ride.view(1);
    CHECK(last.down && std::abs(last.x) <= ride.cfg.railDistance + 0.01);
    ride.step();
  }
  CHECK(seconds > 3 && seconds <= 9.1);  // long enough to see it, and never stuck
  CHECK(ride.bike.fallen == 0 && ride.bike.speed == 0 && ride.bike.gear == 1);
  CHECK(ride.bike.distance > fell && std::abs(ride.bike.distance - last.crash.rider.distance) < 0.1);
  CHECK(std::abs(ride.bike.x) <= 5.4);  // on the road, not in the rail
  CHECK(ride.hint() == "");
  for (int i = 0; i < 240; i++) ride.step();
  CHECK(!ride.down && ride.bike.speed == 0);

  // R after a fall: the same, at once.
  ride.bike.fallen = 1;
  ride.step();
  CHECK(ride.down);
  ride.getUp();
  CHECK(!ride.down && ride.bike.fallen == 0);

  // Lying against the rail: he gets up on the road.
  ride.bike.x = 7.5;
  ride.bike.fallen = 1;
  ride.step();
  ride.getUp();
  CHECK(ride.bike.x == 5.4);
}

// Hitting a truck from behind: neither the bike nor the rider goes through it.
static void behindATruck() {
  Ride ride = newRide();
  ride.traffic.count = 1;
  Car& truck = ride.traffic.cars[0] = Car{};
  truck.kind = 2;
  truck.length = 13;
  truck.width = 2.5;
  truck.lane = 2;
  truck.x = 1.8;
  truck.distance = 60;
  truck.speed = truck.wanted = 20;
  ride.bike.distance = 30;
  ride.bike.speed = 55;
  ride.bike.gear = 4;
  for (int i = 0; i < 2 * 240 && !ride.down; i++) ride.step();
  CHECK(ride.down && ride.bike.fallen == 3);
  for (int i = 0; i < 10 * 240 && ride.down; i++) {
    const View view = ride.view(1);
    for (const Falling* who : {&view.crash.bike, &view.crash.rider}) {
      const bool beside = std::abs(who->x - truck.x) > truck.width / 2 + 0.2;
      const bool away = std::abs(who->distance - truck.distance) > truck.length / 2 + 0.2;
      CHECK(beside || away || who->up > 3.8);
    }
    ride.step();
  }
}

// One thing at a time, the most urgent first.
static void hints() {
  const auto hint = [](void (*change)(Bike&)) {
    Ride ride = newRide();
    ride.bike.speed = 20;
    ride.bike.gear = 3;
    ride.bike.rpm = 5000;
    change(ride.bike);
    return ride.hint();
  };
  CHECK(hint([](Bike&) {}) == "");
  CHECK(hint([](Bike& b) { b.fallen = 1; }) == "LOW SIDE   (R: get up)");
  CHECK(hint([](Bike& b) { b.fallen = 2; }) == "HIGH SIDE   (R: get up)");
  CHECK(hint([](Bike& b) { b.fallen = 4; }) == "FLIPPED OVER   (R: get up)");
  CHECK(hint([](Bike& b) { b.fallen = 5; }) == "OVER THE BARS   (R: get up)");
  CHECK(hint([](Bike& b) { b.frontSlide = 0.1; }) == "FRONT SLIDING! LET GO OF THE BRAKE");
  CHECK(hint([](Bike& b) { b.wheelie = 0.8; }) == "TOO HIGH! LET GO OF THE GAS AND TAP THE BRAKE");
  CHECK(hint([](Bike& b) { b.wheelie = 0.5; }) == "WHEELIE 29\xB0");
  CHECK(hint([](Bike& b) { b.stoppie = 0.6; }) == "TOO HIGH! LET GO OF THE BRAKE");
  CHECK(hint([](Bike& b) { b.stoppie = 0.2; }) == "BACK WHEEL UP 11\xB0");
  CHECK(hint([](Bike& b) { b.touchingRail = 1; }) == "GUARD RAIL");
  CHECK(hint([](Bike& b) { b.clutch = 1; }) == "CLUTCH IN");
  CHECK(hint([](Bike& b) { b.rpm = 14000; }) == "SHIFT UP (E)");
  CHECK(hint([](Bike& b) { b.rpm = 14000, b.gear = 6; }) == "");  // there is no 7th
  CHECK(hint([](Bike& b) { b.airborne = 1; }) == "IN THE AIR");
  CHECK(hint([](Bike& b) { b.slide = -0.1; }) == "SLIDING");
  CHECK(hint([](Bike& b) { b.frontHeat = -25, b.lean = 0.7; }) == "COLD TYRES");
  CHECK(hint([](Bike& b) { b.gripLimited = 1; }) == "TYRE GRIP LIMIT");
  // Too fast for the first tight corner, but not when the bike is slow there.
  static double corner;
  corner = 0;
  while (std::abs(roadCurvature(corner)) < 0.01) corner += 10;
  corner -= 60;
  CHECK(hint([](Bike& b) { b.distance = corner, b.speed = 70; }) == "BRAKE! CORNER");
  CHECK(hint([](Bike& b) { b.distance = corner, b.speed = 8; }) == "");
}

// Between two steps the picture is a blend of both.
static void views() {
  Ride ride = newRide();
  ride.bike.speed = 40;
  ride.bike.gear = 4;
  ride.controls.held[KEY_S] = true;
  for (int i = 0; i < 100; i++) ride.step();
  const View from = ride.view(0), middle = ride.view(0.5), to = ride.view(1);
  CHECK(to.distance == ride.bike.distance);
  CHECK(from.distance < middle.distance && middle.distance < to.distance);
  CHECK(std::abs(middle.distance - (from.distance + to.distance) / 2) < 1e-9);
  CHECK(from.behind == STEP && to.behind == 0);
  CHECK(to.braking && to.brake == ride.controls.input.brake);
  CHECK(!to.down && to.traffic == &ride.traffic);

  // After a fall the camera follows the rider, not the bike.
  ride.bike.fallen = 2;
  ride.step();
  for (int i = 0; i < 120; i++) ride.step();
  const View fallen = ride.view(1);
  CHECK(fallen.down && !fallen.braking && fallen.lean == 0);
  CHECK(fallen.distance == fallen.crash.rider.distance && fallen.x == fallen.crash.rider.x);
  const double half = ride.view(0.5).distance;
  CHECK(ride.view(0).distance < half && half < fallen.distance);
}

int main() {
  waiting();
  times();
  falling();
  behindATruck();
  hints();
  views();
  return done();
}
