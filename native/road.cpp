#include "road.hpp"

#include <algorithm>
#include <cmath>

static const double PI = 3.141592653589793;

// One lap, repeated forever: {straight before it (m), turn (degrees, + = right), radius (m)}
// Two rules keep the road from crossing itself: the turns add up to 0, and the running
// total always stays between -85 and 85 degrees.
static const double CORNERS[][3] = {
    {500, 25, 900},  {250, -40, 700},                                    // out of the city
    {150, 30, 1100},                                                     // the viaduct over the lake
    {250, -50, 420}, {200, 60, 330},  {180, -65, 280}, {200, 70, 240},   // fast bends through the forest
    {740, -65, 190}, {130, 80, 140},  {130, -85, 115}, {130, 60, 180},   // up the mountain
    {700, -40, 600},                                                     // through the tunnel
    {250, 75, 85},   {90, -85, 75},                                      // the ramps of the interchange
    {200, 60, 420},  {200, -35, 700}, {200, 40, 650},  {200, -35, 700},  // down through the fields, into the city
};
static const double LAST_STRAIGHT = 800;
static const int CORNER_COUNT = std::size(CORNERS);

// Hills: {where it starts (m), how long it is (m), how much it climbs (m, minus = down)}.
// The climbs add up to 0, so the lap joins up. An Autobahn climbs 7 m in 100 m at most. The short crest before the
// mountain is the wild one: at high speed it throws the bike into the air.
static const double HILLS[][3] = {
    {500, 400, 2},   {1200, 300, -5},   {1600, 350, 3},   {2100, 350, -3},   {2500, 450, 10},  {3050, 400, -7},
    {3550, 450, 12}, {4100, 350, -6},   {4500, 600, 16},  {5200, 300, 8},    {5560, 110, 3.5}, {5670, 110, -3.5},
    {5900, 750, 26}, {6750, 400, 8},    {7300, 700, -14}, {8050, 400, -8},   {8500, 300, 3},   {8900, 500, -16},
    {9500, 450, 6},  {10000, 500, -15}, {10600, 400, 5},  {11050, 750, -25},
};

const double TUNNEL_START = 7360, TUNNEL_END = 7860;

// Single bumps, like the joints of a bridge: {where (m), height (m), length (m)}.
static const double BUMPS[][3] = {
    {1640, 0.01, 4}, {2380, 0.01, 4}, {3120, 0.008, 4}, {4560, 0.01, 4.5}, {7600, 0.01, 4.5}, {8700, 0.008, 4},
};

// No road is perfectly flat: long waves and short ripples. {length (m), height (m)}
static const double WAVES[][2] = {{37, 0.006}, {23, 0.0035}, {11, 0.0015}, {6.3, 0.0008}, {2.9, 0.0005}};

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

bool inTunnel(double distance) {
  const double d = onLap(distance, lapLength());
  return d > TUNNEL_START && d < TUNNEL_END;
}

double gustAt(double distance, double speed) {
  if (inTunnel(distance)) return 0;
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
