#include "world/night.hpp"

static const float PI = 3.14159265f;

struct LightBox {
  Vec at, half;
  Color color;
};

// The light that comes from one direction at night.
static Color seenAtNight(Vec way) {
  static const LightBox BOXES[] = {{{-3, 0, -9}, {2.5f, 0.15f, 0.8f}, light(0xffb060) * 30},
                                   {{12, 0, 0}, {0.15f, 3, 3}, light(0x6080b0) * 0.8f}};
  Color found = light(0x10151f);
  float nearest = 1e9f;
  for (const LightBox& b : BOXES) {
    float in = 0, out = 1e9f;
    const float from[] = {b.at.x - b.half.x, b.at.y - b.half.y, b.at.z - b.half.z},
                to[] = {b.at.x + b.half.x, b.at.y + b.half.y, b.at.z + b.half.z}, d[] = {way.x, way.y, way.z};
    for (int i = 0; i < 3; i++) {
      const float safe = std::abs(d[i]) < 1e-6f ? 1e-6f : d[i];
      const float a = from[i] / safe, c = to[i] / safe;
      in = std::max(in, std::min(a, c));
      out = std::min(out, std::max(a, c));
    }
    if (in < out && in < nearest) {
      nearest = in;
      found = b.color;
    }
  }
  return found;
}

// The same on a grey day: bright low over the horizon, wet grass and road below it.
static Color seenByDay(Vec way) {
  const auto between = [](Color a, Color b, float part) {
    return Color{mix(a.r, b.r, part), mix(a.g, b.g, part), mix(a.b, b.b, part)};
  };
  const Color horizon = {0.62f, 0.67f, 0.73f}, overhead = {0.42f, 0.47f, 0.54f}, land = {0.05f, 0.065f, 0.05f};
  if (way.y > 0) return between(horizon, overhead, std::min(1.0f, way.y * 2));
  return between(horizon, land, std::min(1.0f, -way.y * 9));
}

// A picture of every direction. seen: the light from a direction. spread(u, v): a direction around straight ahead, for
// two numbers 0..1.
template <class Spread>
static std::vector<float> paint(Color (*seen)(Vec), int width, int height, int samples, Spread spread) {
  std::vector<float> pixels;
  for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++) {
      const float around = (float(x) + 0.5f) / float(width) * 2 * PI - PI,
                  down = (float(y) + 0.5f) / float(height) * PI;
      const Vec n = {std::sin(around) * std::sin(down), std::cos(down), -std::cos(around) * std::sin(down)};
      const Vec side = normalize(cross(std::abs(n.y) < 0.9f ? Vec{0, 1, 0} : Vec{1, 0, 0}, n)), up = cross(n, side);
      float sum[3] = {}, total = 0;
      for (int i = 0; i < samples; i++) {
        unsigned bits = unsigned(i);  // numbers that fill 0..1 evenly
        bits = (bits << 16) | (bits >> 16);
        bits = ((bits & 0x55555555) << 1) | ((bits & 0xAAAAAAAA) >> 1);
        bits = ((bits & 0x33333333) << 2) | ((bits & 0xCCCCCCCC) >> 2);
        bits = ((bits & 0x0F0F0F0F) << 4) | ((bits & 0xF0F0F0F0) >> 4);
        bits = ((bits & 0x00FF00FF) << 8) | ((bits & 0xFF00FF00) >> 8);
        const Vec d = spread((float(i) + 0.5f) / float(samples), float(bits) / 4294967296.0f);
        const Color c = seen(side * d.x + up * d.y + n * d.z);
        sum[0] += c.r * d.z;
        sum[1] += c.g * d.z;
        sum[2] += c.b * d.z;
        total += d.z;
      }
      for (const float value : sum) pixels.push_back(value / total);
      pixels.push_back(1);
    }
  return pixels;
}

// Each smaller picture is what a rougher surface mirrors ("Real-Time Rendering", 8.5).
Night buildNight(Graphics& g, bool day) {
  const auto seen = day ? seenByDay : seenAtNight;
  std::vector<std::vector<float>> levels;
  for (int i = 0; i < 7; i++) {
    const float roughness = std::max(0.05f, float(i) / 6), a = roughness * roughness;
    levels.push_back(paint(seen, 128 >> i, 64 >> i, day ? 64 : 256, [&](float u, float v) {
      const float c = std::sqrt((1 - u) / (1 + (a * a - 1) * u)), s = std::sqrt(1 - c * c);
      const Vec half = {s * std::cos(2 * PI * v), s * std::sin(2 * PI * v), c};
      const Vec d = half * (2 * half.z) - Vec{0, 0, 1};
      return d.z > 0 ? d : Vec{0, 0, 1e-6f};
    }));
  }
  Night night;
  night.sharp = g.addLight(128, 64, levels);
  // For dull things every direction counts evenly, and paint() already counts the slanted ones less.
  night.soft = g.addLight(32, 16, {paint(seen, 32, 16, day ? 256 : 2048, [](float u, float v) {
                            const float c = 1 - u, s = std::sqrt(1 - c * c);
                            return Vec{s * std::cos(2 * PI * v), s * std::sin(2 * PI * v), c};
                          })});
  return night;
}
