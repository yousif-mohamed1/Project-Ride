// The door between the C++ and the tests that run in node. They share this memory: a test writes the
// settings, the bike and the keys here, calls a function, and reads the bike back.

#include "native/crash.hpp"
#include "native/road.hpp"
#include "native/traffic.hpp"
#include "native/tyre.hpp"
#include "play/controls.hpp"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static Config config;
static Bike bike;
static Input input;
static Ground ground;
static Table table;
static Crash crash;
static Traffic traffic;
static Obstacle others[MOST_OBSTACLES];
static Options options;
static Measured measured;

#define NAME(value) #value " "
EXPORT(configNames) const char* configNames() { return CONFIG_NUMBERS(NAME); }
EXPORT(bikeNames) const char* bikeNames() { return BIKE_VALUES(NAME); }
EXPORT(crashNames) const char* crashNames() { return CRASH_VALUES(NAME); }
EXPORT(carNames) const char* carNames() { return CAR_VALUES(NAME); }

EXPORT(configAt) void* configAt() { return &config; }
EXPORT(tablesAt) void* tablesAt() { return &config.torqueCurve; }
EXPORT(gearsAt) void* gearsAt() { return &config.gearCount; }
EXPORT(bikeAt) void* bikeMemory() { return &bike; }
EXPORT(inputAt) void* inputAt() { return &input; }
EXPORT(groundAt) void* groundAt() { return &ground; }
EXPORT(tableAt) void* tableAt() { return &table; }
EXPORT(crashAt) void* crashAt() { return &crash; }
EXPORT(carsAt) void* carsAt() { return traffic.cars; }
EXPORT(othersAt) void* othersAt() { return others; }

EXPORT(newBike) void newBike() { bike = Bike{}; }
EXPORT(step) void step(double dt, double curvature) { stepBike(bike, input, config, dt, curvature, ground); }
EXPORT(shift) int shiftGear(int direction) { return shift(bike, direction, config); }
EXPORT(startCrash) void fallOff(double kind, double speedLeft) { crash = startCrash(bike, kind, speedLeft); }
EXPORT(stepCrash) void fallOn(double dt) { stepCrash(crash, config, dt); }
EXPORT(newTraffic) void fillRoad(int count, double seed, double distance, double careful) {
  traffic = newTraffic(count, seed, distance, careful);
}
EXPORT(stepTraffic) void moveCars(int otherCount, double dt) { stepTraffic(traffic, others, otherCount, dt); }
EXPORT(touchTraffic) double touchCars() { return touchTraffic(traffic, bike, config); }
EXPORT(airAround) void airAroundBike() {
  const Air air = airAround(traffic, bike);
  ground.wake = air.wake;
  ground.gust = air.push + gustAt(bike.distance, bike.speed);
}
EXPORT(lookUp) double readTable(double value) { return lookUp(value, table); }
EXPORT(rpmFromSpeed) double rpm(double speed, double gear, double lean) {
  return rpmFromSpeed(speed, gear, config, lean);
}
EXPORT(turnFor) double turn(double lean) { return turnFor(lean, config); }
EXPORT(leanFor) double lean(double turn) { return leanFor(turn, config); }
EXPORT(cornerSpeed) double corner(double curvature) { return cornerSpeed(curvature, config); }
EXPORT(rollingResistance) double rolling(double kmh) { return rollingResistance(kmh, config); }
EXPORT(tyreGrip) double grip(double slip) { return tyreGrip(slip, config); }
EXPORT(leanedGrip) double leaned(double lean) { return leanedGrip(lean, config); }
EXPORT(slipFor) double slip(double share) { return slipFor(share, config); }

EXPORT(lapLength) double lap() { return lapLength(); }
EXPORT(wetRepeat) double wetRepeat() { return WET_REPEAT; }
EXPORT(roadCurvature) double curvature(double distance) { return roadCurvature(distance); }
EXPORT(roadHeading) double heading(double distance) { return roadHeading(distance); }
EXPORT(roadSlope) double slope(double distance) { return roadSlope(distance); }
EXPORT(roadHeight) double height(double distance) { return roadHeight(distance); }
EXPORT(waterAt) double water(double distance, double x) { return waterAt(distance, x); }
EXPORT(groundUnder) void under(double distance, double wheelbase, double x) {
  ground = groundUnder(distance, wheelbase, x);
}

EXPORT(chooseBike) void chooseBike(int bike, int wet, int suspension, int gearing, int power) {
  options = {};
  options.bike = bike;
  options.wet = wet;
  options.suspension = suspension;
  options.gearing = gearing;
  options.power = power;
}
EXPORT(makeConfig) void useBike() { config = makeConfig(options); }
EXPORT(rideWithMouse) void rideWithMouse(int assist) {
  options.steering = MOUSE;
  options.assist = assist;
  config = rideConfig(options);
}
EXPORT(measure) void measureBike() { measured = measure(options); }
EXPORT(measuredPower) double measuredPower() { return measured.power; }
EXPORT(measuredTo100) double measuredTo100() { return measured.to100; }
EXPORT(measuredTop) double measuredTop() { return measured.top; }
EXPORT(rampSteer) double ramp(double value, double target, double dt) { return rampSteer(value, target, dt); }
EXPORT(moveMouse) double mouse(double value, double counts, double sensitivity) {
  return moveMouse(value, counts, sensitivity);
}
EXPORT(mixSteer) double mix(int steering, double keys, double mouse) { return mixSteer(steering, keys, mouse); }
