// The door between the C++ and the game window. The window shares this memory: it writes the
// settings, the bike and the keys here, calls a function, and reads the bike back.

#include "crash.hpp"
#include "physics.hpp"
#include "road.hpp"
#include "tyre.hpp"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static Config config;
static Bike bike;
static Input input;
static Ground ground;
static Table table;
static Crash crash;

#define NAME(value) #value " "
EXPORT(configNames) const char* configNames() { return CONFIG_NUMBERS(NAME); }
EXPORT(bikeNames) const char* bikeNames() { return BIKE_VALUES(NAME); }
EXPORT(crashNames) const char* crashNames() { return CRASH_VALUES(NAME); }

EXPORT(configAt) void* configAt() { return &config; }
EXPORT(tablesAt) void* tablesAt() { return &config.torqueCurve; }
EXPORT(gearsAt) void* gearsAt() { return &config.gearCount; }
EXPORT(bikeAt) void* bikeAt() { return &bike; }
EXPORT(inputAt) void* inputAt() { return &input; }
EXPORT(groundAt) void* groundAt() { return &ground; }
EXPORT(tableAt) void* tableAt() { return &table; }
EXPORT(crashAt) void* crashAt() { return &crash; }

EXPORT(newBike) void newBike() { bike = Bike{}; }
EXPORT(step) void step(double dt, double curvature) { stepBike(bike, input, config, dt, curvature, ground); }
EXPORT(shift) int shiftGear(int direction) { return shift(bike, direction, config); }
EXPORT(startCrash) void fallOff(double kind, double speedLeft) { crash = startCrash(bike, kind, speedLeft); }
EXPORT(stepCrash) void fallOn(double dt) { stepCrash(crash, config, dt); }
EXPORT(lookUp) double readTable(double value) { return lookUp(value, table); }
EXPORT(rpmFromSpeed) double rpm(double speed, double gear, double lean) { return rpmFromSpeed(speed, gear, config, lean); }
EXPORT(turnFor) double turn(double lean) { return turnFor(lean, config); }
EXPORT(leanFor) double lean(double turn) { return leanFor(turn, config); }
EXPORT(cornerSpeed) double corner(double curvature) { return cornerSpeed(curvature, config); }
EXPORT(rollingResistance) double rolling(double kmh) { return rollingResistance(kmh, config); }
EXPORT(tyreGrip) double grip(double slip) { return tyreGrip(slip, config); }
EXPORT(slipFor) double slip(double share) { return slipFor(share, config); }

EXPORT(lapLength) double lap() { return lapLength(); }
EXPORT(wetRepeat) double wetRepeat() { return WET_REPEAT; }
EXPORT(roadCurvature) double curvature(double distance) { return roadCurvature(distance); }
EXPORT(roadHeading) double heading(double distance) { return roadHeading(distance); }
EXPORT(roadSlope) double slope(double distance) { return roadSlope(distance); }
EXPORT(roadHeight) double height(double distance) { return roadHeight(distance); }
EXPORT(waterAt) double water(double distance, double x) { return waterAt(distance, x); }
EXPORT(groundUnder) void under(double distance, double wheelbase, double x) { ground = groundUnder(distance, wheelbase, x); }
