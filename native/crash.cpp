#include "crash.hpp"

#include <algorithm>
#include <cmath>

#include "road.hpp"

static const double GRAVITY = 9.81;
static const double PI = 3.141592653589793;

// Leather slides worse than metal and plastic, so the bike always goes further than the rider.
static const double BIKE_FRICTION = 0.42;
static const double RIDER_FRICTION = 0.65;

Crash startCrash(const Bike& bike, double kind, double speedLeft) {
  Crash crash;
  crash.kind = kind;
  const double side = bike.lean != 0 ? (bike.lean > 0 ? 1 : -1) : (bike.x > 0 ? 1 : -1);
  Falling both;
  both.distance = bike.distance;
  both.x = bike.x;
  both.along = bike.speed * cos(bike.heading);
  both.across = bike.speed * sin(bike.heading);
  both.yaw = bike.heading + bike.slide;
  both.roll = bike.lean;
  crash.bike = crash.rider = both;
  crash.rider.up = 0.45;
  if (kind == fall::LOW_SIDE) {
    // The tyres are gone and the bike drops onto its side. The rider slides behind it, feet first.
    crash.bike.rollRate = side * 2.5;
    crash.bike.yawRate = bike.frontSlide > 0.2 ? -side * 1.2 : side * 2.2;
    crash.rider.yaw = bike.heading + PI;
    crash.rider.along *= 0.98;
    crash.rider.rollRate = side * 1.5;
  } else if (kind == fall::HIGH_SIDE) {
    // The bike snaps upright and over, and throws the rider up and to the outside.
    crash.bike.rollRate = -side * 7;
    crash.bike.rise = 1.6;
    crash.bike.across -= side * 1.5;
    crash.rider.up = 0.9;
    crash.rider.rise = 3.6;
    crash.rider.across -= side * 2.5;
    crash.rider.rollRate = -side * 6;
  } else if (kind == fall::BACKWARDS) {
    // The bike comes over backwards. The rider slides off behind it and lands on his back.
    crash.bike.rise = 1.2;
    crash.bike.rollRate = side * 3;
    crash.rider.along *= 0.88;
    crash.rider.rise = 0.8;
    crash.rider.up = 0.7;
    crash.rider.rollRate = side * 0.8;
  } else if (kind == fall::OVER_THE_FRONT) {
    // The back comes over the front and throws the rider ahead of the bike.
    crash.bike.rise = 2.2;
    crash.bike.along *= 0.8;
    crash.bike.rollRate = side * 2.5;
    crash.rider.up = 1.2;
    crash.rider.rise = 2.8;
    crash.rider.along = both.along * 1.05 + 1;
    crash.rider.rollRate = side * 5;
  } else {
    // The bike stops or bounces, the rider keeps going.
    const double lost = std::max(0.0, both.along - speedLeft);
    crash.bike.along = std::min(both.along, speedLeft);
    crash.bike.across *= -0.3;
    crash.bike.rise = std::min(2.0, 0.08 * lost);
    crash.bike.rollRate = -side * 3;
    crash.bike.yawRate = -side * std::min(6.0, 1 + 0.15 * lost);
    crash.rider.up = 0.9;
    crash.rider.along *= 0.92;
    crash.rider.across *= -0.15;
    crash.rider.rise = 1.5 + std::min(3.5, 0.13 * lost);
    crash.rider.rollRate = side * (2 + std::min(6.0, 0.2 * lost));
  }
  return crash;
}

// rest: roll angles where this body can lie still, measured from its flat side.
static void tumble(Falling& body, double friction, double flat, double half, const Config& cfg, double dt) {
  body.rise -= GRAVITY * dt;
  body.up += body.rise * dt;
  if (body.up <= 0) {
    body.up = 0;
    const double landing = -body.rise;
    body.rise = landing > 1.2 ? 0.3 * landing : 0;  // a hard landing bounces
    // Friction works against the way it moves. Landing hard scrubs off more at once.
    const double speed = std::hypot(body.along, body.across);
    const double lost = friction * (GRAVITY * dt + (landing > 1.2 ? landing : 0));
    const double left = speed > 0 ? std::max(0.0, speed - lost) / speed : 0;
    body.along *= left;
    body.across *= left;
    body.yawRate *= exp(-(speed > 3 ? 0.5 : 4) * dt);
    // Fast and turning: it keeps tumbling. Slower: it settles on its nearest flat side.
    const double nearest = flat + half * std::round((body.roll - flat) / half);
    const double settle = std::clamp(1.4 - speed / 25, 0.25, 1.0) * 60;
    body.rollRate += (settle * (nearest - body.roll) - 9 * body.rollRate) * dt;
  }
  body.roll += body.rollRate * dt;
  body.yaw += body.yawRate * dt;

  // It goes straight on while the road bends away under it.
  const double curvature = roadCurvature(body.distance);
  const double forward = body.along / (1 - body.x * curvature);
  body.distance += forward * dt;
  body.x += body.across * dt;
  const double turned = -forward * curvature * dt;
  const double along = body.along;
  body.along -= body.across * turned;
  body.across += along * turned;
  body.yaw += turned;

  const double edge = cfg.railDistance;
  if (std::abs(body.x) > edge) {  // the rail throws it back
    body.x = std::copysign(edge, body.x);
    if (body.across * body.x > 0) {
      body.yawRate += 0.4 * body.across;
      body.across *= -0.35;
      body.along *= 0.9;
    }
  }
}

void stepCrash(Crash& crash, const Config& cfg, double dt) {
  crash.time += dt;
  const double wet = std::min(1.0, 0.45 + 0.55 * cfg.tyreGrip / 1.4);    // everything slides further on water
  tumble(crash.bike, BIKE_FRICTION * wet, 0.5 * PI - 0.1, PI, cfg, dt);  // on its left or right side
  tumble(crash.rider, RIDER_FRICTION * wet, 0, PI, cfg, dt);             // on the back or the belly
}
