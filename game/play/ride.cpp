#include "play/ride.hpp"

#include <algorithm>
#include <cmath>

// The tyres are only a bit warm at the start. A few corners and brakes bring them to full grip.
static Bike newBike() {
  Bike bike;
  bike.frontHeat = bike.rearHeat = -25;
  return bike;
}

Ride::Ride() : bike(newBike()), traffic(newTraffic(0, 1, 0, 1)), before(bike) {}

static double carefulOn(const Options& options) { return options.wet ? 0.85 : 1; }  // drivers slow down for water

void Ride::fillRoad(const Options& options, double seed) {
  static const int CARS[] = {0, 14, 28};
  traffic = newTraffic(CARS[options.traffic], seed, bike.distance, carefulOn(options));
}

void Ride::changeRoad(const Options& options) { driveCarefully(traffic, carefulOn(options)); }

void Ride::restart(const Options& options, double seed) {
  down = false;
  bike = before = newBike();
  controls.centre();
  fillRoad(options, seed);
  forgetTimes();
}

void Ride::forgetTimes() {
  t100 = t200 = top = 0;
  startRun();
}

void Ride::startRun() {
  timer = lastT100 = lastT200 = 0;
  timed = bike.speed == 0;
}

void Ride::getUp() {
  const double distance = crash.rider.distance, x = std::clamp(crash.rider.x, laneX(0), laneX(LANES - 1));
  const Ground ground = groundUnder(distance, cfg.wheelbase, x);
  bike = newBike();
  bike.distance = distance;
  bike.x = x;
  bike.roadFront = bike.bodyFront = bike.wheelFront = ground.front;
  bike.roadRear = bike.bodyRear = bike.wheelRear = ground.rear;
  before = bike;
  down = false;
  controls.centre();
  startRun();
}

// After a crash: the bike and the rider bounce off the cars instead of going through them.
static void block(const Traffic& traffic, Falling& who) {
  static const double HEIGHTS[] = {1.35, 2.1, 3.8,
                                   1.2};  // car, van, truck, motorcycle: a rider can fly over a car, not over a truck
  for (int i = 0; i < int(traffic.count); i++) {
    const Car& car = traffic.cars[i];
    if (who.up > HEIGHTS[int(car.kind)]) continue;
    const double along = who.distance - car.distance, across = who.x - car.x;
    const double deep = car.length / 2 + 0.6 - std::abs(along), wide = car.width / 2 + 0.4 - std::abs(across);
    if (deep <= 0 || wide <= 0) continue;
    if (deep < wide || std::abs(who.along - car.speed) * 0.02 > deep) {
      const double side = along > 0 ? 1 : -1;
      who.distance = car.distance + side * (car.length / 2 + 0.6);
      const double away = (who.along - car.speed) * side;  // negative: still moving into it
      if (away < 0) who.along = car.speed - 0.2 * away * side;
    } else {
      const double side = across < 0 ? -1 : 1;
      who.x = car.x + side * (car.width / 2 + 0.4);
      if (who.across * side < 0) who.across *= -0.3;
    }
  }
}

void Ride::step() {
  controls.update(STEP);
  if (down) {
    crashBefore = crash;
    stepCrash(crash, cfg, STEP);
    // The dashboard and the sound still belong to the bike.
    bike.speed = std::hypot(crash.bike.along, crash.bike.across);
    bike.lean = 0;
    bike.rpm *= 1 - 2 * STEP;
    const bool stopped = std::hypot(crash.rider.along, crash.rider.across) < 0.3 && crash.rider.up == 0;
    if ((stopped && crash.time > 3) || crash.time > 9) {
      getUp();
      return;
    }
    // The drivers stop for whoever lies on the road.
    block(traffic, crash.bike);
    block(traffic, crash.rider);
    const Obstacle others[] = {{crash.rider.distance, crash.rider.x, std::max(0.0, crash.rider.along), 2, 1.6},
                               {crash.bike.distance, crash.bike.x, std::max(0.0, crash.bike.along), 2.2, 1.6}};
    stepTraffic(traffic, others, 2, STEP);
    return;
  }
  before = bike;
  Ground ground = groundUnder(bike.distance, cfg.wheelbase, bike.x);
  const Air air = airAround(traffic, bike);
  ground.wake = air.wake;
  ground.gust = air.push + gustAt(bike.distance, bike.speed);
  stepBike(bike, controls.input, cfg, STEP, roadCurvature(bike.distance), ground);
  record();
  const Obstacle me = {bike.distance, bike.x, bike.speed, 2, 0.7};
  stepTraffic(traffic, &me, 1, STEP);
  const double left = touchTraffic(traffic, bike, cfg);
  if (bike.fallen != fall::NONE) {
    crash = crashBefore = startCrash(bike, bike.fallen, left < 0 ? bike.speed * 0.6 : left);
    down = true;
  }
}

// Called every physics step so the times are accurate. The last result stays on the screen after
// stopping, until the next run beats the mark.
void Ride::record() {
  const double kmh = bike.speed * 3.6;
  if (bike.speed == 0) return startRun();
  top = std::max(top, kmh);
  if (!timed) return;
  timer += STEP;
  if (kmh >= 100 && lastT100 == 0) t100 = lastT100 = timer;
  if (kmh >= 200 && lastT200 == 0) t200 = lastT200 = timer;
}

View Ride::view(double blend) const {
  View v;
  static_cast<Bike&>(v) = bike;
  v.throttle = controls.input.throttle;
  v.brake = controls.input.brake;
  v.braking = v.brake > 0.05;
  v.traffic = &traffic;
  v.behind = (1 - blend) * STEP;
  for (const auto value :
       {&Bike::distance,      &Bike::travelled,   &Bike::x,         &Bike::heading,        &Bike::lean,
        &Bike::riderLean,     &Bike::bodySide,    &Bike::bodyBack,  &Bike::tuck,           &Bike::steerAngle,
        &Bike::wobble,        &Bike::wheelie,     &Bike::stoppie,   &Bike::slide,          &Bike::bodyFront,
        &Bike::bodyRear,      &Bike::wheelFront,  &Bike::wheelRear, &Bike::wheelFrontRate, &Bike::wheelRearRate,
        &Bike::bodyFrontRate, &Bike::bodyRearRate}) {
    v.*value = before.*value + (bike.*value - before.*value) * blend;
  }
  if (!down) return v;
  // The camera follows the rider.
  v.down = true;
  v.crash = crash;
  const auto part = [&](Falling Crash::* who) {
    Falling& now = v.crash.*who;
    const Falling& old = crashBefore.*who;
    for (const auto value : {&Falling::distance, &Falling::x, &Falling::up, &Falling::along, &Falling::across,
                             &Falling::rise, &Falling::yaw, &Falling::yawRate, &Falling::roll, &Falling::rollRate})
      now.*value = old.*value + (now.*value - old.*value) * blend;
  };
  part(&Crash::bike);
  part(&Crash::rider);
  v.crash.time = crashBefore.time + (crash.time - crashBefore.time) * blend;
  const Falling& rider = v.crash.rider;
  v.distance = rider.distance;
  v.x = rider.x;
  v.speed = std::hypot(rider.along, rider.across);
  v.heading = std::atan2(rider.across, std::max(rider.along, 1.0));
  v.lean = v.riderLean = v.sideways = v.acceleration = v.touchingRail = 0;
  v.braking = false;
  v.bodyFront = v.bodyRear = groundUnder(rider.distance, 0, 0).front;
  return v;
}

// Is there a bend ahead that we cannot reach at a safe speed without braking?
bool Ride::tooFast() const {
  for (double ahead = 0; ahead <= 500; ahead += 10) {
    const double safe = cornerSpeed(roadCurvature(bike.distance + ahead), cfg);
    if (bike.speed * bike.speed > safe * safe + 2 * 7 * ahead) return true;  // braking at 7 m/s^2
  }
  return false;
}

std::string Ride::hint(const std::string& shiftUp, const std::string& restart) const {
  static const char* FALLS[] = {"", "LOW SIDE", "HIGH SIDE", "CRASH", "FLIPPED OVER", "OVER THE BARS"};
  const auto degrees = [](double angle) { return std::to_string(int(std::round(angle * 57.3))) + "\xB0"; };
  if (bike.fallen != fall::NONE) return std::string(FALLS[int(bike.fallen)]) + "   (" + restart + ": get up)";
  if (bike.frontSlide > 0.03) return "FRONT SLIDING! LET GO OF THE BRAKE";
  if (bike.wheelie > 0.75) return "TOO HIGH! LET GO OF THE GAS AND TAP THE BRAKE";
  if (bike.stoppie > 0.5) return "TOO HIGH! LET GO OF THE BRAKE";
  if (bike.touchingRail != 0) return "GUARD RAIL";
  if (bike.clutch != 0) return tooFast() ? "BRAKE! CORNER" : "CLUTCH IN";
  if (bike.rpm > cfg.redlineRpm * 0.93 && bike.gear < cfg.gearCount) return "SHIFT UP (" + shiftUp + ")";
  if (bike.airborne != 0 && bike.speed > 10) return "IN THE AIR";
  if (tooFast()) return "BRAKE! CORNER";
  if (std::abs(bike.slide) > 0.07) return "SLIDING";
  if (bike.stoppie > 0.08) return "BACK WHEEL UP " + degrees(bike.stoppie);
  if (bike.frontHeat < -22 && std::abs(bike.lean) > 0.6) return "COLD TYRES";
  if (bike.gripLimited != 0) return "TYRE GRIP LIMIT";
  if (bike.wheelie > 0.12) return "WHEELIE " + degrees(bike.wheelie);
  if (bike.wheelieLimited != 0) return "FRONT WHEEL LIGHT";
  if (bike.stoppieLimited != 0) return "REAR WHEEL LIGHT";
  return "";
}
