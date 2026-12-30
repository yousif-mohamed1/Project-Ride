// Points, directions and movements in 3D. x = right, y = up, z = backwards.
#pragma once

#include <algorithm>
#include <cmath>

struct Vec {
  float x = 0, y = 0, z = 0;
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator*(float s) const { return {x * s, y * s, z * s}; }
  Vec& operator+=(Vec b) { return *this = *this + b; }
};
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec a) { return std::sqrt(dot(a, a)); }
inline Vec normalize(Vec a) {
  const float l = length(a);
  return l > 0 ? a * (1 / l) : a;
}
inline float mix(float a, float b, float part) { return a + (b - a) * part; }

// Turns, stretches and moves things: where the three axes and the middle end up.
struct Move {
  Vec x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, at;
  Vec turn(Vec p) const { return x * p.x + y * p.y + z * p.z; }  // for directions
  Vec operator()(Vec p) const { return turn(p) + at; }           // for points
  Move operator*(const Move& m) const { return {turn(m.x), turn(m.y), turn(m.z), (*this)(m.at)}; }
};
inline Move moveTo(Vec at) {
  Move m;
  m.at = at;
  return m;
}
inline Move stretch(Vec s) { return {{s.x, 0, 0}, {0, s.y, 0}, {0, 0, s.z}, {}}; }
inline Move turnX(float a) {
  const float s = std::sin(a), c = std::cos(a);
  return {{1, 0, 0}, {0, c, s}, {0, -s, c}, {}};
}
inline Move turnY(float a) {
  const float s = std::sin(a), c = std::cos(a);
  return {{c, 0, -s}, {0, 1, 0}, {s, 0, c}, {}};
}
inline Move turnZ(float a) {
  const float s = std::sin(a), c = std::cos(a);
  return {{c, s, 0}, {-s, c, 0}, {0, 0, 1}, {}};
}
// First around the length (roll), then up and down (pitch), then like a compass (yaw).
inline Move facing(float pitch, float yaw, float roll) { return turnY(yaw) * turnX(pitch) * turnZ(roll); }

struct Color {
  float r = 1, g = 1, b = 1;
  Color operator*(float s) const { return {r * s, g * s, b * s}; }
};
// 0xRRGGBB as on a screen -> amounts of light.
inline Color light(unsigned hex) {
  const auto part = [](unsigned v) {
    const float c = float(v & 255) / 255;
    return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
  };
  return {part(hex >> 16), part(hex >> 8), part(hex)};
}
