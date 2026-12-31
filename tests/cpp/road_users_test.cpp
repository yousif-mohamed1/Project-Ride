// The rules between the bike and the other drivers.
#include "check.hpp"
#include "native/traffic.hpp"
#include "play/settings.hpp"

#include <initializer_list>

static const double DT = 1.0 / 240;
static const int CAR = 0, VAN = 1, TRUCK = 2, MOTORCYCLE = 3;  // Car::kind

static Car carAt(double distance, int lane, int kind, double speed) {
  Car car;
  car.distance = distance;
  car.lane = lane;
  car.x = -5.4 + 3.6 * lane;
  car.kind = kind;
  if (kind == TRUCK) car.length = 13, car.width = 2.5;
  if (kind == MOTORCYCLE) car.length = 2.1, car.width = 0.8;
  car.speed = car.wanted = speed;
  return car;
}

// Two slow vans block the right half of the road. Whoever comes from behind wants to go round them on
// the left. Returns the lane furthest to the left it used.
static double furthestLeft(int kind) {
  Traffic traffic;
  traffic.random = 7;
  traffic.count = 3;
  traffic.cars[0] = carAt(100, 2, kind, 25);
  traffic.cars[1] = carAt(170, 2, VAN, 10);
  traffic.cars[2] = carAt(170, 3, VAN, 10);
  for (Car& car : traffic.cars) car.wait = 1;
  double lane = 3;
  for (int i = 0; i < 20 * 240; i++) {
    const Obstacle bike = {traffic.cars[0].distance - 60, 0, 0, 2, 0.7};
    stepTraffic(traffic, &bike, 1, DT);
    if (traffic.cars[0].lane < lane) lane = traffic.cars[0].lane;
  }
  return lane;
}

static void trucksKeepRight() {
  CHECK(furthestLeft(CAR) < 2);  // it was worth it
  CHECK(furthestLeft(TRUCK) == 2);
  for (int seed = 1; seed < 40; seed++) {
    const Traffic traffic = newTraffic(28, seed, 0, 1);
    for (int i = 0; i < int(traffic.count); i++) CHECK(traffic.cars[i].kind != TRUCK || traffic.cars[i].lane >= 2);
  }
}

// Ride next to a car, turned towards it by this much. side: -1 = on its left, 1 = on its right.
static Bike into(double side, double angle, int crashes) {
  Traffic traffic;
  traffic.count = 1;
  traffic.cars[0] = carAt(5000, 2, CAR, 28);
  Options options;
  options.crashes = crashes;
  Bike bike;
  bike.distance = 5000;
  bike.x = traffic.cars[0].x + side * 1.2;
  bike.speed = 30;
  bike.heading = -side * angle;
  touchTraffic(traffic, bike, rideConfig(options));
  return bike;
}

static void sideOfACar() {
  for (const double side : {-1.0, 1.0}) {
    CHECK(into(side, 0.15, CRASHES_ON).fallen == 3);
    CHECK(into(side, 0.15, CRASHES_OFF).fallen == 0);
    const Bike scrape = into(side, 0.03, CRASHES_ON);
    CHECK(scrape.fallen == 0 && scrape.touchingRail == 1);
    CHECK(side * scrape.heading > 0);  // turned away from it
  }
}

// The nose of every vehicle pushes the air, and the bike, away from it. Positive = to the right.
static void passingPushes() {
  double before = 0;
  for (const int kind : {MOTORCYCLE, CAR, VAN, TRUCK}) {
    Traffic traffic;
    traffic.count = 1;
    const Car& car = traffic.cars[0] = carAt(5000, 2, kind, 28);
    Bike bike;
    bike.speed = 60;
    bike.distance = car.distance + car.length / 2;
    bike.x = car.x + 2.5;
    const double right = airAround(traffic, bike).push;
    bike.x = car.x - 2.5;
    const double left = airAround(traffic, bike).push;
    CHECK(right > before);  // and a bigger one pushes harder
    CHECK(left == -right);
    before = right;
  }
}

// Other riders are part of the traffic, and they are light: hitting one does not stop you like a car does.
static void otherRiders() {
  int riders = 0, all = 0;
  for (int seed = 1; seed < 60; seed++) {
    const Traffic traffic = newTraffic(28, seed, 0, 1);
    for (int i = 0; i < int(traffic.count); i++) {
      const Car& car = traffic.cars[i];
      all++;
      if (car.kind != MOTORCYCLE) continue;
      riders++;
      CHECK(car.width < 1 && car.length < 2.5);
    }
  }
  std::printf("%d of %d road users ride a motorcycle\n", riders, all);
  CHECK(riders > 0.08 * all && riders < 0.25 * all);
  CHECK(furthestLeft(MOTORCYCLE) < 2);  // they overtake too

  const auto keeps = [](int kind) {
    Traffic traffic;
    traffic.count = 1;
    const Car& car = traffic.cars[0] = carAt(5000, 2, kind, 28);
    Bike bike;
    bike.distance = car.distance - (car.length + 2) / 2 + 0.1;
    bike.x = car.x;
    bike.speed = 60;
    const double left = touchTraffic(traffic, bike, rideConfig(Options()));
    CHECK(bike.fallen == 3);
    CHECK(traffic.cars[0].signal == signal_to::BOTH_SIDES);
    return left;
  };
  CHECK(keeps(MOTORCYCLE) > keeps(CAR) + 5);

  // There is room to ride beside one in the same lane.
  Traffic traffic;
  traffic.count = 1;
  traffic.cars[0] = carAt(5000, 2, MOTORCYCLE, 28);
  Bike bike;
  bike.distance = 5000;
  bike.x = traffic.cars[0].x + 1;
  bike.speed = 30;
  touchTraffic(traffic, bike, rideConfig(Options()));
  CHECK(bike.fallen == 0 && bike.touchingRail == 0);
}

int main() {
  otherRiders();
  trucksKeepRight();
  sideOfACar();
  passingPushes();
  return done();
}
