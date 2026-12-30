#include "road.hpp"

#include <algorithm>
#include <cmath>

static const double PI = 3.141592653589793;

// One lap, repeated forever: {straight before it (m), turn (degrees, + = right), radius (m)}
// Two rules keep the road from crossing itself: the turns add up to 0, and the running
// total always stays between -85 and 85 degrees.
static const double CORNERS[][3] = {
    {400, 25, 700},                                                      // fast highway bends
    {150, -45, 400}, {200, 35, 250},  {120, -70, 160}, {250, 90, 90},    // left-right-left: quick changes of direction
    {50, -85, 90},   {150, 70, 60},   {100, 55, 130},  {250, -150, 22},  // hairpin, about 50 km/h
    {120, 75, 45},   {150, -60, 110}, {30, 55, 110},   {200, 40, 300},  {150, -35, 500},
};
static const double LAST_STRAIGHT = 900;
static const int CORNER_COUNT = std::size(CORNERS);

// Hills: {where it starts (m), how long it is (m), how much it climbs (m, minus = down)}.
// The climbs add up to 0, so the lap joins up. Short hills at high speed are the wild ones:
// the crest near the end of the lap throws the bike into the air.
static const double HILLS[][3] = {
    {430, 360, 9},    {830, 140, -2.5},  {1000, 340, -7},  {1380, 180, 6},  {1800, 110, -3.5},
    {2160, 240, 10},  {2420, 380, -12},  {2830, 130, 4},   {3080, 90, -2},  {3345, 250, 9},
    {3680, 110, -4},  {3880, 150, -5},   {4200, 160, 3},   {4380, 180, 7},  {4580, 400, -12},
    {5560, 110, 3.5}, {5670, 110, -3.5}, {5800, 90, -1.6}, {5890, 90, 1.6},
};

// Single bumps, like the joints of a bridge: {where (m), height (m), length (m)}.
static const double BUMPS[][3] = {
    {600, 0.02, 3.5}, {1120, 0.012, 3},   {1450, 0.025, 4}, {2300, 0.02, 3.5}, {3500, 0.02, 3.5},
    {4100, 0.012, 3}, {4720, 0.015, 3.5}, {5480, 0.025, 4}, {6050, 0.02, 3.5},
};

// No road is perfectly flat: long waves and short ripples. {length (m), height (m)}
static const double WAVES[][2] = {{37, 0.008}, {23, 0.005}, {11, 0.003}, {6.3, 0.0015}, {2.9, 0.001}};

// Puddles, only used when it rains: {distance (m), x (m), length (m), width (m)}. The picture
// of the wet road is painted from this same list, so what looks slippery really is.
const double WET_REPEAT = 96;
static const double PUDDLES[][4] = {
    {6, 4.5, 9, 3},    {15, -5, 12, 3.5}, {24, 0.5, 7, 2.2}, {33, 6, 12, 2.4}, {40, -2.6, 8, 3},  {51, 2.6, 10, 2.6},
    {58, -6, 14, 2.6}, {67, 5.4, 8, 3},   {73, -1, 10, 2},   {82, -4.4, 9, 3}, {87, 2.2, 7, 2.6},
};

struct Corner {
  double start, ramp, middle, curvature, facing, facingAfter;
};

// Work out where each corner starts, and how long the road takes to bend into it.
struct Lap {
  Corner corners[CORNER_COUNT];
  double length;
  Lap() {
    double at = 0;
    double facing = 0;
    for (int i = 0; i < CORNER_COUNT; i++) {
      const auto& [straight, degrees, radius] = CORNERS[i];
      const double angle = std::abs(degrees) * PI / 180;
      const double speed = sqrt(radius * 9.81 * 1.1);                   // about 48 degrees of lean
      const double ramp = std::min(1.3 * speed, 0.7 * angle * radius);  // time to lean in
      const double middle = angle * radius - ramp;                      // part with a constant radius
      const double after = facing + degrees * PI / 180;
      corners[i] = {at + straight, ramp, middle, (degrees > 0 ? 1 : -1) / radius, facing, after};
      at = corners[i].start + 2 * ramp + middle;
      facing = after;
    }
    length = at + LAST_STRAIGHT;
  }
};

static const Lap& lap() {
  static const Lap built;
  return built;
}

double lapLength() { return lap().length; }

static double onLap(double distance, double length) {
  const double rest = fmod(distance, length);
  return fmod(rest + length, length);
}

// The corner at this distance, or the last one before it. Null before the first corner.
static const Corner* find(double distance, double& into) {
  const double d = onLap(distance, lapLength());
  const Corner* found = nullptr;
  for (const Corner& corner : lap().corners) {
    if (corner.start > d) break;
    found = &corner;
  }
  into = found ? d - found->start : 0;
  return found;
}

double roadCurvature(double distance) {
  double into;
  const Corner* corner = find(distance, into);
  if (!corner || distance < 0) return 0;
  const double fromEnd = 2 * corner->ramp + corner->middle - into;
  if (fromEnd <= 0) return 0;
  const double edge = std::min({into, fromEnd, corner->ramp});
  return corner->curvature * 0.5 * (1 - cos(PI * edge / corner->ramp));
}

// The exact integral of the curvature.
double roadHeading(double distance) {
  double into;
  const Corner* corner = find(distance, into);
  if (!corner || distance < 0) return 0;
  const double ramp = corner->ramp;
  const double fromEnd = 2 * ramp + corner->middle - into;
  if (fromEnd <= 0) return corner->facingAfter;
  const auto bent = [&](double s) { return 0.5 * (s - ramp / PI * sin(PI * s / ramp)); };  // integral of one ramp
  if (into <= ramp) return corner->facing + corner->curvature * bent(into);
  if (fromEnd <= ramp) return corner->facingAfter - corner->curvature * bent(fromEnd);
  return corner->facing + corner->curvature * (ramp / 2 + into - ramp);
}

// Height of the hills alone.
static double hillHeight(double distance) {
  const double d = onLap(distance, lapLength());
  double height = 0;
  for (const auto& [start, length, climb] : HILLS) {
    if (start > d) break;
    const double part = std::min((d - start) / length, 1.0);
    height += climb * (part - sin(2 * PI * part) / (2 * PI));  // starts and ends gently
  }
  return height;
}

double roadSlope(double distance) { return hillHeight(distance + 0.5) - hillHeight(distance - 0.5); }

double roadHeight(double distance) {
  const double d = onLap(distance, lapLength());
  double height = hillHeight(d);
  for (const auto& [length, size] : WAVES) {
    height += size * sin(2 * PI * round(lapLength() / length) / lapLength() * d);  // fits the lap exactly
  }
  for (const auto& [start, size, length] : BUMPS) {
    if (d > start && d < start + length) height += size * 0.5 * (1 - cos(2 * PI * (d - start) / length));
  }
  return height;
}

double gustAt(double distance, double speed) {
  const double d = onLap(distance, lapLength());
  const auto wave = [&](double length, double size, double shift) {
    return size * sin(2 * PI * round(lapLength() / length) / lapLength() * d + shift);
  };
  const double wind = wave(410, 1.3, 0) + wave(173, 1.1, 1) + wave(61, 0.8, 2);  // m/s across the road
  return 0.5 * 1.2 * 0.25 * speed * wind;
}

double waterAt(double distance, double x) {
  const double d = onLap(distance, WET_REPEAT);
  double water = 0;
  for (const auto& [at, side, length, width] : PUDDLES) {
    const double away = std::hypot((d - at) / (length / 2), (x - side) / (width / 2));
    water = std::max(water, std::min(1.0, 2.5 * (1 - away)));
  }
  return water;
}

// What the physics needs to know about the road under the bike.
Ground groundUnder(double distance, double wheelbase, double x) {
  const double front = distance + wheelbase / 2;
  const double rear = distance - wheelbase / 2;
  return {roadHeight(front), roadHeight(rear), roadSlope(distance), waterAt(front, x), waterAt(rear, x)};
}
