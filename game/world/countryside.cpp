#include "world/countryside.hpp"

#include "native/road.hpp"
#include "play/settings.hpp"
#include "render/pictures.hpp"

#include <random>

static const float PI = 3.14159265f;
static const float GRID = 2;       // m between two slices of the land
static const float WIDEST = 110;   // m the land reaches from the middle of the road
static const float EDGE = 8;       // m, half of the road
static const double TREE_GAP = 5;  // m along the road from one group of trees to the next
static const double SIGN_GAP = 430, WORKS_GAP = 1270;
static const double POLE_GAP = 46, NAME_GAP = 760;
static const float POLE_AT = 11.6f, WALL_AT = 9.9f, WALL_HIGH = 3.6f;  // m from the middle of the road

// 0..1, always the same for the same numbers.
static float chance(long a, long b, long c = 0) {
  unsigned h = unsigned(a) * 374761393u + unsigned(b) * 668265263u + unsigned(c) * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return float((h ^ (h >> 16)) & 0xFFFFFF) / float(0x1000000);
}
static float ease(float from, float to, float value) {
  const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
  return t * t * (3 - 2 * t);
}
// A smooth line through random heights, 0..1. row: another line.
static float wave(double at, long row) {
  const double cell = std::floor(at);
  return mix(chance(long(cell), row), chance(long(cell) + 1, row), ease(0, 1, float(at - cell)));
}

// Many small leaves in a few round lumps, and something dark inside so you cannot look through it.
struct Lump {
  Vec at;
  float radius;
};
static Shape crown(const std::vector<Lump>& lumps, int leaves, float size, float flat, unsigned seed) {
  std::minstd_rand random(seed);
  const auto part = [&] { return float(random() % 10000) / 10000; };
  Shape s;
  float low = 1e9f, high = -1e9f, all = 0;
  for (const Lump& l : lumps) {
    Shape dark = ball(l.radius * 0.8f, 8, 6).moved(moveTo(l.at) * stretch({1, flat, 1}));
    for (Vertex& p : dark.points) p.u = 0.06f, p.v = 0.5f;
    s.add(dark);
    low = std::min(low, l.at.y - l.radius);
    high = std::max(high, l.at.y + l.radius);
    all += l.radius * l.radius;
  }
  for (const Lump& l : lumps) {
    const int count = int(float(leaves) * l.radius * l.radius / all);
    for (int i = 0; i < count; i++) {
      const float around = 2 * PI * part(), up = 2 * part() - 1, wide = std::sqrt(1 - up * up);
      const Vec out = {wide * std::cos(around), up, wide * std::sin(around)};
      const float far = l.radius * (0.72f + 0.36f * part());
      const Vec at = l.at + Vec{out.x * far, out.y * far * flat, out.z * far};
      const Vec a = normalize(cross(out, {part() - 0.5f, part() - 0.5f, part() - 0.5f}));
      const Vec b = normalize(cross(a, normalize(out + Vec{part() - 0.5f, part(), part() - 0.5f})));
      const float big = size * (0.6f + 0.8f * part());
      const Vec corners[] = {at + a * big, at - a * (0.6f * big) + b * (0.8f * big),
                             at - a * (0.5f * big) - b * (0.8f * big)};
      // Light comes from above, so high and outer leaves are lighter.
      const float tone =
          std::clamp(0.1f + 0.45f * (at.y - low) / (high - low) + 0.25f * up + 0.35f * part(), 0.08f, 0.96f);
      const Vec normal = normalize(out + Vec{0, 0.5f, 0});
      const float hue = 0.1f + 0.8f * part();
      const auto first = unsigned(s.points.size());
      for (const Vec& c : corners) s.points.push_back({c, normal, tone, hue});
      s.corners.insert(s.corners.end(), {first, first + 1, first + 2, first, first + 2, first + 1});
    }
  }
  return s;
}
// A pine: branches in rings that get smaller to the top.
static Shape pine(float height, float wide, int rings, int around, unsigned seed) {
  std::minstd_rand random(seed);
  const auto part = [&] { return float(random() % 10000) / 10000; };
  Shape s = cylinder(0.02f, wide * 0.55f, height * 0.86f, 7).moved(moveTo({0, height * 0.57f, 0}));
  for (Vertex& p : s.points) p.u = 0.05f, p.v = 0.3f;
  for (int r = 0; r < rings; r++) {
    const float up = float(r) / float(rings), y = height * (0.16f + 0.84f * up),
                far = wide * std::pow(1 - up, 0.85f) + 0.12f;
    const int count = std::max(4, int(float(around) * (1 - 0.7f * up)));
    for (int i = 0; i < count; i++) {
      const float a = 2 * PI * (float(i) + part()) / float(count), reach = far * (0.75f + 0.45f * part());
      const Vec out = {std::cos(a), 0, std::sin(a)}, side = {-out.z, 0, out.x};
      const float half = 0.16f * reach + 0.08f, drop = 0.3f * reach;
      const Vec tip = out * reach + Vec{0, y - drop, 0}, root = out * (0.15f * reach) + Vec{0, y + 0.1f, 0};
      const float tone = 0.12f + 0.3f * up + 0.35f * part();
      const Vec normal = normalize(out + Vec{0, 0.7f, 0});
      const auto first = unsigned(s.points.size());
      s.points.push_back({root, normal, tone * 0.5f, 0.2f});
      s.points.push_back({tip + side * half + Vec{0, 0.1f, 0}, normal, tone, 0.2f});
      s.points.push_back({tip - side * half + Vec{0, 0.1f, 0}, normal, tone, 0.2f});
      s.points.push_back({tip + out * (0.18f * reach), normal, tone, 0.2f});
      const unsigned f = first;
      s.corners.insert(s.corners.end(), {f, f + 1, f + 2, f, f + 2, f + 1, f + 1, f + 3, f + 2, f + 1, f + 2, f + 3});
    }
  }
  return s;
}

// The earth bank that carries the other road from the end of the bridge down to the plain, on the right side.
static const float BANK_FROM = 36, BANK_TO = 190, BANK_HIGH = 9.6f;  // m from the middle of our road
static float bankTop(float x) { return mix(BANK_HIGH, 0.5f, ease(BANK_FROM, BANK_TO, x)); }
static Shape earthBank() {
  static const float HALF = 5.6f, FLAT = 1.7f, FOOT = -30;  // it is 1.7 times as wide as it is high
  struct Edge {
    Vec top, out;
  };
  std::vector<Edge> edges;  // once around the top, against the clock seen from above
  const auto corner = [&](float x, float z, float from) {
    for (int i = 0; i <= 8; i++) {
      const float a = from + PI / 2 * float(i) / 8;
      edges.push_back({{x, bankTop(x), z}, {std::cos(a), 0, -std::sin(a)}});
    }
  };
  static const int STEPS = 22;
  const auto side = [&](float from, float to, float z) {
    for (int i = 1; i < STEPS; i++) {
      const float x = mix(from, to, float(i) / STEPS);
      edges.push_back({{x, bankTop(x), z}, {0, 0, z > 0 ? 1.0f : -1.0f}});
    }
  };
  corner(BANK_TO, -HALF, 0);
  side(BANK_TO, BANK_FROM, -HALF);
  corner(BANK_FROM, -HALF, PI / 2);
  corner(BANK_FROM, HALF, PI);
  side(BANK_FROM, BANK_TO, HALF);
  corner(BANK_TO, HALF, 3 * PI / 2);
  Shape s;
  const auto point = [&](Vec p, Vec normal) { s.points.push_back({p, normal, p.x, p.z}); };
  const unsigned count = unsigned(edges.size());
  for (const Edge& e : edges) {
    const Vec normal = normalize(e.out + Vec{0, FLAT, 0});
    point(e.top, normal);
    point({e.top.x + e.out.x * FLAT * (e.top.y - FOOT), FOOT, e.top.z + e.out.z * FLAT * (e.top.y - FOOT)}, normal);
  }
  for (unsigned i = 0; i < count; i++) {
    const unsigned a = 2 * i, b = 2 * ((i + 1) % count);
    s.corners.insert(s.corners.end(), {a, a + 1, b + 1, a, b + 1, b});
  }
  const unsigned first = unsigned(s.points.size());
  for (int i = 0; i <= STEPS; i++)
    for (const float z : {-HALF, HALF}) {
      const float x = mix(BANK_FROM, BANK_TO, float(i) / STEPS);
      point({x, bankTop(x), z}, {0, 1, 0});
    }
  for (unsigned i = first; i < first + 2 * unsigned(STEPS); i += 2)
    s.corners.insert(s.corners.end(), {i, i + 1, i + 3, i, i + 3, i + 2});
  return s;
}

void Countryside::build(Graphics& g) {
  measureRoom();
  // The colours of leaves: dark to light from left to right, and from fresh green to yellowish.
  Picture tones = {64, 16, std::vector<unsigned char>(size_t(4 * 64 * 16), 255)};
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 64; x++) {
      const float tone = 0.1f + 0.9f * float(x) / 63, hue = float(y) / 15;
      auto* p = &tones.pixels[size_t(4 * (y * 64 + x))];
      p[0] = static_cast<unsigned char>(tone * mix(88, 142, hue));
      p[1] = static_cast<unsigned char>(tone * mix(128, 148, hue));
      p[2] = static_cast<unsigned char>(tone * mix(66, 70, hue));
    }
  const auto look = [&](Color color, float roughness, int picture = -1) {
    Look l;
    l.color = color;
    l.roughness = roughness;
    l.picture = picture;
    return g.addLook(l);
  };
  const int greens = g.addPicture(tones.width, tones.height, tones.pixels.data(), true);
  leaves = look({1.35f, 1.35f, 1.3f}, 0.8f, greens);
  g.looks[size_t(leaves)].road = 4;
  bark = look({0.045f, 0.036f, 0.028f}, 0.9f);
  grass = look({0.082f, 0.135f, 0.032f}, 0.95f);
  g.looks[size_t(grass)].road = 3;
  concrete = look({0.25f, 0.255f, 0.25f}, 0.9f);
  orange = look({0.85f, 0.13f, 0.02f}, 0.6f);
  white = look({0.75f, 0.76f, 0.76f}, 0.55f);
  metal = look({0.45f, 0.47f, 0.49f}, 0.6f);
  for (int i = 0; i < 3; i++) {
    const Picture p = warningPicture(i);
    warnings[i] = look({0.85f, 0.85f, 0.85f}, 0.6f, g.addPicture(p.width, p.height, p.pixels.data(), true));
  }

  const auto plant = [&](const Shape& near, const Shape& far, float trunk, float thick) {
    const Shape stem = cylinder(thick * 0.55f, thick, trunk, 9).moved(moveTo({0, trunk / 2 - 0.4f, 0})),
                thin = cylinder(thick * 0.55f, thick, trunk, 4).moved(moveTo({0, trunk / 2 - 0.4f, 0}));
    plants.push_back({{g.addShape(near), g.addShape(far)}, {g.addShape(stem), g.addShape(thin)}});
  };
  const std::vector<Lump> oak = {{{0, 6.4f, 0}, 2.5f},       {{1.7f, 5.1f, 0.6f}, 1.9f},   {{-1.6f, 5.3f, -0.7f}, 2.0f},
                                 {{0.3f, 4.6f, 1.8f}, 1.8f}, {{-0.4f, 4.5f, -1.8f}, 1.8f}, {{0.6f, 8.0f, -0.4f}, 1.6f}},
                          tall = {{{0, 4.2f, 0}, 1.7f},
                                  {{0.5f, 6.3f, 0.3f}, 1.8f},
                                  {{-0.4f, 8.2f, -0.3f}, 1.6f},
                                  {{0.2f, 9.9f, 0}, 1.1f},
                                  {{-0.7f, 5.2f, 0.8f}, 1.3f}},
                          young = {{{0, 3.4f, 0}, 1.5f}, {{0.7f, 4.6f, 0.2f}, 1.2f}, {{-0.6f, 4.3f, -0.4f}, 1.1f}},
                          bush = {{{0, 0.7f, 0}, 1.0f}, {{1.0f, 0.5f, 0.3f}, 0.8f}, {{-0.9f, 0.5f, -0.3f}, 0.8f}};
  plant(crown(oak, 1700, 0.36f, 0.9f, 3), crown(oak, 170, 1.0f, 0.9f, 4), 5, 0.3f);
  plant(crown(tall, 1500, 0.32f, 1.15f, 5), crown(tall, 150, 0.9f, 1.15f, 6), 5, 0.22f);
  plant(crown(young, 900, 0.28f, 1, 7), crown(young, 110, 0.7f, 1, 8), 3, 0.12f);
  plant(pine(11, 2.6f, 26, 22, 9), pine(11, 2.6f, 9, 9, 10), 3, 0.2f);
  plant(crown(bush, 500, 0.17f, 0.8f, 11), crown(bush, 80, 0.42f, 0.8f, 12), 0.5f, 0.05f);

  // A bunch of long grass, 1.6 m wide.
  std::minstd_rand random(21);
  const auto part = [&] { return float(random() % 10000) / 10000; };
  Shape blades;
  for (int i = 0; i < 70; i++) {
    const float around = 2 * PI * part(), far = 0.8f * std::sqrt(part()), high = 0.16f + 0.36f * part();
    const Vec foot = {far * std::cos(around), -0.05f, far * std::sin(around)};
    const float way = 2 * PI * part(), bend = 0.5f * high * part();
    const Vec side = {0.014f * std::cos(way), 0, 0.014f * std::sin(way)};
    const auto first = unsigned(blades.points.size());
    const float tone = 0.45f + 0.5f * part(), hue = 0.35f + 0.6f * part();
    const Vec up = {0, 1, 0};
    blades.points.push_back({foot - side, up, tone * 0.45f, hue});
    blades.points.push_back({foot + side, up, tone * 0.45f, hue});
    blades.points.push_back({foot + Vec{bend * std::sin(way), high, bend * std::cos(way)}, up, tone, hue});
    blades.corners.insert(blades.corners.end(), {first, first + 1, first + 2, first, first + 2, first + 1});
  }
  tuft = g.addShape(blades);

  // Wheat: stalks with a heavy ear that hangs over. The second one is for far away: fewer and thicker stalks.
  wheat = look({14.0f, 7.4f, 1.9f}, 0.9f, greens);
  g.looks[size_t(wheat)].road = 4;
  for (int far = 0; far < 2; far++) {
    Shape stalks;
    const float reach = far ? 2.6f : 0.95f, thick = far ? 0.05f : 0.009f;
    for (int i = 0; i < (far ? 46 : 60); i++) {
      const float around = 2 * PI * part(), away = reach * std::sqrt(part()), high = 0.72f + 0.4f * part();
      const Vec foot = {away * std::cos(around), -0.1f, away * std::sin(around)};
      const float way = 2 * PI * part(), bend = 0.10f + 0.16f * part(), tone = 0.55f + 0.4f * part();
      const Vec side = Vec{std::cos(way), 0, std::sin(way)} * thick, over = {-std::sin(way), 0, std::cos(way)};
      const Vec neck = foot + Vec{0, high, 0} + over * bend, tip = neck + over * 0.10f + Vec{0, 0.07f, 0};
      const auto first = unsigned(stalks.points.size());
      const Vec up = {0, 1, 0};
      stalks.points.push_back({foot - side * 0.7f, up, 0.12f, 0.7f});
      stalks.points.push_back({foot + side * 0.7f, up, 0.12f, 0.7f});
      stalks.points.push_back({neck, up, tone * 0.8f, 0.9f});
      stalks.points.push_back({neck - side * 1.9f, up, tone, 0.95f});
      stalks.points.push_back({neck + side * 1.9f, up, tone, 0.95f});
      stalks.points.push_back({tip, up, tone, 0.95f});
      const unsigned f = first;
      stalks.corners.insert(stalks.corners.end(),
                            {f, f + 1, f + 2, f, f + 2, f + 1, f + 3, f + 4, f + 5, f + 3, f + 5, f + 4});
    }
    ears[far] = g.addShape(stalks);
  }

  // A wooden pole with an arm across and glass knobs that hold the wires.
  Shape p = cylinder(0.10f, 0.15f, 9.2f, 10).moved(moveTo({0, 4.3f, 0}));
  p.add(box({2.3f, 0.13f, 0.11f}, {0, 8.35f, 0.12f}));
  for (const float x : {-1.0f, -0.35f, 0.35f, 1.0f})
    p.add(cylinder(0.035f, 0.05f, 0.16f, 8).moved(moveTo({x, 8.5f, 0.12f})));
  for (const float x : {-1.0f, 1.0f}) p.add(tube({{x * 0.75f, 8.3f, 0.12f}, {0, 7.6f, 0.12f}}, {0.025f, 0.025f}, 6));
  pole = g.addShape(p);
  Look black;
  black.color = {0.012f, 0.013f, 0.015f};
  wire = g.addLook(black);
  wall = look({0.085f, 0.135f, 0.105f}, 0.85f);
  wallPost = g.addShape(box({0.18f, WALL_HIGH + 0.2f, 0.2f}, {0, WALL_HIGH / 2, 0}));

  // A bird: a round body, a tail, and two wings that beat.
  plumage = look({0.30f, 0.32f, 0.35f}, 0.8f);
  Shape body = ball(1, 14, 10).moved(stretch({0.055f, 0.055f, 0.15f}));
  body.add(ball(0.04f, 10, 8).moved(moveTo({0, 0.03f, -0.15f})));
  body.add(slab(0.09f, {{-0.13f, -0.005f}, {-0.13f, 0.012f}, {-0.29f, 0.006f}, {-0.29f, 0.0f}}, 0.001f, 1));
  bird = g.addShape(body);
  for (int i = 0; i < 2; i++) {
    const float s = i ? 1.0f : -1.0f;
    wing[i] =
        g.addShape(skin({{0, 0.01f, -0.08f}, {s * 0.18f, 0.03f, -0.12f}, {s * 0.40f, 0.01f, -0.02f}},
                        {{0, 0.01f, 0.07f}, {s * 0.18f, 0.03f, 0.07f}, {s * 0.38f, 0.01f, 0.05f}}, 0.004f, 0.006f));
  }
  const Picture name = roadNamePicture();
  placeSign = look({0.8f, 0.8f, 0.8f}, 0.6f, g.addPicture(name.width, name.height, name.pixels.data(), true));
  placePlate = g.addShape(plane(2.1f, 1.15f).add(plane(2.1f, 1.15f).moved(turnY(PI))));

  // A bridge of concrete, straight across the road, from one earth bank to the other. The road signs still fit below
  // it.
  const float wide = 2 * BANK_FROM + 2;
  Shape b = box({wide, 0.5f, 10}, {0, 9.4f, 0});
  for (const float z : {-1.0f, 1.0f}) {
    b.add(box({wide, 1.1f, 0.3f}, {0, 9.95f, z * 5}));
    b.add(box({wide, 0.18f, 0.5f}, {0, 10.55f, z * 5}));
  }
  for (int i = 0; i < 5; i++) b.add(box({wide, 1.0f, 0.55f}, {0, 8.7f, float(i - 2) * 2.1f}));
  for (const float x : {-12.0f, 12.0f}) {
    b.add(box({1.3f, 0.9f, 9.6f}, {x, 7.8f, 0}));
    for (const float z : {-3.2f, 0.0f, 3.2f}) b.add(cylinder(0.5f, 0.5f, 14, 20).moved(moveTo({x, 0.6f, z})));
  }
  for (const float side : {-1.0f, 1.0f}) {
    b.add(box({1.4f, 2.6f, 10.6f}, {side * 33.6f, 7.2f, 0}));  // the wall it rests on
    // A rail on the bank, where the road goes down.
    for (const float z : {-4.9f, 4.9f}) {
      std::vector<Vec> rail;
      for (int i = 0; i <= 38; i++) {
        const float x = mix(BANK_FROM, BANK_TO, float(i) / 38);
        rail.push_back({side * x, bankTop(x) + 0.72f, z});
        b.add(box({0.12f, 0.9f, 0.12f}, {side * x, bankTop(x) + 0.35f, z}));
      }
      b.add(tube(rail, std::vector<float>(rail.size(), 0.15f), 8, 1));
    }
  }
  bridge = g.addShape(b);
  bank = g.addShape(earthBank());

  cone = g.addShape(
      cylinder(0.035f, 0.17f, 0.68f, 20).moved(moveTo({0, 0.38f, 0})).add(box({0.42f, 0.05f, 0.42f}, {0, 0.03f, 0})));
  stripes = g.addShape(cylinder(0.079f, 0.106f, 0.13f, 20)
                           .moved(moveTo({0, 0.50f, 0}))
                           .add(cylinder(0.121f, 0.142f, 0.1f, 20).moved(moveTo({0, 0.31f, 0}))));
  plate =
      g.addShape(plane(0.95f, 0.95f).moved(turnZ(PI / 4)).add(plane(0.95f, 0.95f).moved(turnY(PI) * turnZ(PI / 4))));
  post = g.addShape(cylinder(0.035f, 0.035f, 3.2f, 12));
}

// Where another piece of the road comes close, or the road bends around a point, the land has to end before it.
void Countryside::measureRoom() {
  static const int FAR = 300;  // slices to look back and ahead
  const int count = int(std::ceil(lapLength() / GRID));
  struct Spot {
    double x, z, c, s;
  };
  std::vector<Spot> spots;
  double x = 0, z = 0;
  for (int i = -FAR; i < count + FAR; i++) {
    const double way = roadHeading(i * GRID), next = roadHeading((i + 0.5) * GRID);
    spots.push_back({x, z, std::cos(way), std::sin(way)});
    x += std::sin(next) * GRID;
    z -= std::cos(next) * GRID;
  }
  std::vector<float> raw[2];
  for (int i = 0; i < count; i++) {
    const Spot& here = spots[size_t(i + FAR)];
    double most[2] = {WIDEST, WIDEST};
    const double bend = roadCurvature(i * GRID);
    if (bend != 0) most[bend > 0] = std::min(most[bend > 0], 0.8 / std::abs(bend));
    for (int j = i - FAR; j < i + FAR; j++) {
      if (std::abs(i - j) < 8) continue;
      const Spot& there = spots[size_t(j + FAR)];
      const double dx = there.x - here.x, dz = there.z - here.z;
      if (std::abs(dx * here.s - dz * here.c) > 6) continue;  // not beside us, but in front or behind
      const double side = dx * here.c + dz * here.s;
      most[side > 0] = std::min(most[side > 0], 0.45 * std::abs(side));
    }
    for (int s = 0; s < 2; s++) raw[s].push_back(float(std::max(most[s], double(EDGE) + 1)));
  }
  // It gets narrower and wider slowly.
  static const int SOFT = 14;
  const auto at = [&](const std::vector<float>& all, int i) { return all[size_t((i % count + count) % count)]; };
  for (int s = 0; s < 2; s++) {
    std::vector<float> least;
    for (int i = 0; i < count; i++) {
      float low = WIDEST;
      for (int j = -SOFT; j <= SOFT; j++) low = std::min(low, at(raw[s], i + j));
      least.push_back(low);
    }
    room[s].clear();
    for (int i = 0; i < count; i++) {
      float sum = 0;
      for (int j = -SOFT; j <= SOFT; j++) sum += at(least, i + j);
      room[s].push_back(sum / float(2 * SOFT + 1));
    }
  }
  // Bridges where the road is straight and nothing else is near.
  double last = -1000;
  for (int i = 60; i < count - 60; i++) {
    bool good = i * GRID - last > 620;
    for (int j = -12; good && j <= 12; j += 4)
      good = room[0][size_t(i + j)] > WIDEST - 1 && room[1][size_t(i + j)] > WIDEST - 1 &&
             std::abs(roadCurvature((i + j) * GRID)) < 0.0015;
    if (good) bridges.push_back(last = i * GRID);
  }
}

float Countryside::roomAt(int side, double distance) const {
  const double lap = lapLength(), at = distance - lap * std::floor(distance / lap);
  return room[side][std::min(size_t(at / GRID), room[side].size() - 1)];
}

double Countryside::toBridge(double distance) const {
  double least = 1e9;
  for (const double at : bridges)
    least = std::min(least, std::abs(distance - at - lapLength() * std::round((distance - at) / lapLength())));
  return least;
}

float Countryside::heightAt(int side, double distance, float x) const {
  const float hill = -1.6f + 9.5f * wave(distance / 190, 50 + side) * wave(distance / 71 + 0.5, 60 + side) +
                     3.0f * wave(distance / 105, 70 + side);
  const float ditch = -0.45f * ease(8.6f, 10.2f, x) * (1 - ease(10.2f, 13, x));
  const float lumps = 0.7f * (wave(distance / 17 + x * 0.13, 80 + side) - 0.5f);
  return -0.05f + ditch + (hill + lumps) * ease(10, 42, x);
}

// One long band for each side, with its corners in the order of a triangle strip.
void Countryside::land(Graphics& g, const Highway& road) const {
  static const float LINES[] = {EDGE, 8.6f, 10.2f, 13, 18, 26, 38, 60, WIDEST, WIDEST + 6};
  static const int COUNT = int(std::size(LINES));
  const float floor = road.floor() - 3;
  const long from = std::lround(road.from() / GRID), to = std::lround(road.to() / GRID);
  std::vector<Vertex> net, points;
  for (int side = 0; side < 2; side++) {
    const float way = side ? 1.0f : -1.0f;
    net.clear();
    for (long i = from; i < to; i++) {
      const double at = double(i) * GRID;
      Move here;
      road.place(here, at + 1e-6, 0);
      const float most = roomAt(side, at), picture = float(std::fmod(at, 4096.0));
      for (int k = 0; k < COUNT; k++) {
        const bool skirt = k == COUNT - 1;  // down to the plain behind the hills
        const float x = skirt ? most + 1.5f : std::min(LINES[k], most);
        const float up = heightAt(side, at, x), step = 1.5f;
        const float across = (heightAt(side, at, x + step) - up) / step * way,
                    along = (heightAt(side, at + step, x) - up) / step;
        Vec p = here.at + Vec{way * x * here.x.x, 0, way * x * here.x.z};
        p.y = skirt ? floor : here.at.y + up;
        const Vec flat = normalize({here.x.x, 0, here.x.z}), ahead = {flat.z, 0, -flat.x};
        net.push_back({p, normalize(Vec{0, 1, 0} - flat * across - ahead * along), way * x, picture});
      }
    }
    points.clear();
    const int rows = int(net.size()) / COUNT;
    for (int k = 0; k + 1 < COUNT; k++) {
      const int left = side ? k : k + 1, right = side ? k + 1 : k;
      const Vertex& first = net[size_t(left)];
      if (!points.empty()) {  // triangles without a size, to get from one strip to the next
        points.push_back(points.back());
        points.push_back(first);
      }
      for (int r = 0; r < rows; r++) {
        points.push_back(net[size_t(r * COUNT + left)]);
        points.push_back(net[size_t(r * COUNT + right)]);
      }
    }
    g.strip(Layer::World, Blend::Solid, grass, points);
  }
}

void Countryside::woods(Graphics& g, const Highway& road, double distance) const {
  static const double CLOSE[] = {32, 75};  // m, up to here every leaf is drawn. The first is for slower cards
  const double close = CLOSE[g.rays];
  std::vector<std::vector<Copy>> crowns(plants.size() * 2), trunks(plants.size() * 2);
  const auto put = [&](size_t kind, int side, double at, float x, float size, float shade, float turn) {
    if (x > roomAt(side, at) - 1.5f) return;
    if (toBridge(at) < (kind == 4 ? 7 : 24)) return;  // no trees on its banks, no bushes below it
    Move m;
    if (!road.place(m, at, side ? x : -x)) return;
    m = moveTo(m.at + Vec{0, heightAt(side, at, x) - 0.1f, 0}) * turnY(turn) * stretch({size, size, size});
    const size_t place = kind * 2 + (std::abs(at - distance) > close);
    crowns[place].emplace_back(m, Color{shade, shade, shade});
    trunks[place].emplace_back(m);
  };
  const long from = long(std::ceil(road.from() / TREE_GAP)), to = long(std::floor(road.to() / TREE_GAP));
  for (long i = from; i < to; i++)
    for (int side = 0; side < 2; side++) {
      const double cell = double(i) * TREE_GAP;
      // Woods and open land take turns.
      const float wood = ease(0.40f, 0.62f, 0.65f * wave(cell / 150, 10 + side) + 0.35f * wave(cell / 48, 20 + side));
      for (long k = 0; k < 4; k++) {
        const auto one = [&](long what) { return chance(i, 100 * k + 10 * side + what, 7); };
        const float x = 13.5f + 25 * std::pow(one(0), 1.5f);
        const bool lonely = k == 0 && one(1) < 0.035f;
        if (one(1) > 0.82f * wood && !lonely) continue;
        const float pick = one(2), pines = wave(cell / 90, 30 + side);
        const size_t kind = pines > 0.62f && pick < 0.7f ? 3 : pick < 0.4f ? 0 : pick < 0.75f ? 1 : 2;
        put(kind, side, cell + TREE_GAP * one(3), x, 0.75f + 0.55f * one(4), 0.65f + 0.5f * one(5), 6.28f * one(6));
      }
      for (long k = 0; k < 3; k++) {
        const auto one = [&](long what) { return chance(i, 1000 + 100 * k + 10 * side + what, 9); };
        if (one(1) > 0.06f + 0.75f * wood) continue;
        put(4, side, cell + TREE_GAP * one(3), 11.3f + 5 * one(0), 0.6f + 0.8f * one(4), 0.8f + 0.6f * one(5),
            6.28f * one(6));
      }
    }
  for (size_t i = 0; i < crowns.size(); i++) {
    g.draw(Layer::World, Blend::Solid, plants[i / 2].crown[i % 2], leaves, crowns[i]);
    if (i / 2 != 4) g.draw(Layer::World, Blend::Solid, plants[i / 2].trunk[i % 2], bark, trunks[i]);
  }
  // Long grass close to the road.
  std::vector<Copy> tufts;
  for (long i = long(std::floor((distance - 12) / 1.1)); i < long((distance + (g.rays ? 60 : 35)) / 1.1); i++)
    for (int side = 0; side < 2; side++)
      for (long k = 0; k < 3; k++) {
        const float x = 8.75f + 4.5f * chance(i, 50 * k + side, 3) * chance(i, 50 * k + side, 5) + 0.9f * float(k);
        const double at = (double(i) + chance(i, 50 * k + side, 4)) * 1.1;
        Move m;
        if (x > roomAt(side, at) - 0.5f || !road.place(m, at, side ? x : -x)) continue;
        const float size = 0.7f + 0.6f * chance(i, 50 * k + side, 6), shade = 0.8f + 0.5f * chance(i, k, 8);
        tufts.emplace_back(
            moveTo(m.at + Vec{0, heightAt(side, at, x), 0}) * turnY(float(i * 7 + k)) * stretch({size, size, size}),
            Color{shade, shade, shade});
      }
  g.draw(Layer::World, Blend::Solid, tuft, leaves, tufts);
}

void Countryside::things(Graphics& g, const Highway& road, double distance) const {
  Move m;
  for (const double at : bridges) {
    const double near = at + lapLength() * std::round((distance - at) / lapLength());
    if (!road.place(m, near, 0)) continue;
    m = moveTo(m.at) * turnY(std::atan2(m.z.x, m.z.z));
    g.draw(Layer::World, Blend::Solid, bridge, concrete, Copy(m));
    g.draw(Layer::World, Blend::Solid, bank, grass, {Copy(m), Copy(m * turnY(PI))});
  }
  std::vector<Copy> posts, cones;
  for (long i = long(std::ceil(road.from() / SIGN_GAP)); double(i) * SIGN_GAP < road.to(); i++) {
    const double at = double(i) * SIGN_GAP;
    if (roomAt(1, at) < 12 || !road.place(m, at, 10)) continue;
    m.at.y += heightAt(1, at, 10);
    posts.push_back(m * moveTo({0, 1.5f, -0.05f}));
    g.draw(Layer::World, Blend::Solid, plate, warnings[((i % 3) + 3) % 3], Copy(m * moveTo({0, 2.75f, 0})));
  }
  // Somebody works beside the road: a row of cones behind the rail.
  for (long i = long(std::floor(road.from() / WORKS_GAP)); double(i) * WORKS_GAP < road.to(); i++)
    for (int k = 0; k < 16; k++) {
      const double at = (double(i) + 0.3) * WORKS_GAP + 4.0 * k;
      if (roomAt(1, at) < 11 || !road.place(m, at, 9.0)) continue;
      m.at.y += heightAt(1, at, 9.0f);
      cones.push_back(m);
    }
  g.draw(Layer::World, Blend::Solid, post, metal, posts);
  g.draw(Layer::World, Blend::Solid, cone, orange, cones);
  g.draw(Layer::World, Blend::Solid, stripes, white, cones);
}

// Close to the road every stalk stands for itself. Further away wide bunches are enough.
void Countryside::fields(Graphics& g, const Highway& road, double distance) const {
  std::vector<Copy> copies[2];
  const auto sow = [&](int far, double from, double to, double gap, float wide, int rows, float size) {
    for (long i = long(std::floor((distance + from) / gap)); double(i) * gap < distance + to; i++)
      for (int side = 0; side < 2; side++)
        for (long k = 0; k < rows; k++) {
          const auto one = [&](long what) { return chance(i, 20 * k + 2 * what + side, 31 + far); };
          const double at = (double(i) + one(0)) * gap;
          // Here and there the field ends, and only grass is left.
          if (wave(at / 130, 90 + side) < 0.24f) continue;
          const float x = 10.1f + (float(k) + one(1)) * wide;
          Move m;
          if (x > roomAt(side, at) - 1 || !road.place(m, at, side ? x : -x)) continue;
          const float tall = size * (0.85f + 0.3f * one(2)), shade = 0.75f + 0.45f * one(3);
          copies[far].emplace_back(
              moveTo(m.at + Vec{0, heightAt(side, at, x), 0}) * turnY(6.28f * one(4)) * stretch({1, tall, 1}),
              Color{shade, shade, shade});
        }
  };
  const double close = g.rays ? 42 : 26;
  sow(0, -5, close, 1.25, 1.3f, 6, 1.5f);
  sow(1, close - 4, 230, 3.6, 3.4f, 5, 1.5f);
  sow(1, -30, close - 4, 3.6, 3.4f, 5, 1.25f);  // under and behind the near ones, so there are no holes
  for (int i = 0; i < 2; i++) g.draw(Layer::World, Blend::Solid, ears[i], wheat, copies[i]);
}

void Countryside::powerLine(Graphics& g, const Highway& road, double distance) const {
  std::vector<Copy> poles, posts;
  std::vector<Vertex> wires;
  Move last;
  bool before = false;
  for (long i = long(std::ceil(road.from() / POLE_GAP)); double(i) * POLE_GAP < road.to(); i++) {
    const double at = double(i) * POLE_GAP;
    Move m;
    const bool here = roomAt(1, at) > POLE_AT + 1.5f && road.place(m, at, POLE_AT);
    if (here) {
      m = moveTo(m.at + Vec{0, heightAt(1, at, POLE_AT), 0}) * turnY(std::atan2(m.z.x, m.z.z)) *
          turnZ(0.05f * (chance(i, 3) - 0.5f));
      poles.push_back(m);
    }
    if (here && before)
      for (const float x : {-1.0f, 1.0f}) {
        const Vec a = last({x, 8.58f, 0.12f}), b = m({x, 8.58f, 0.12f});
        static const int STEPS = 12;
        const float half = at < distance + 60 ? 0.012f : 0.02f;  // a little thicker far away, or it would flicker
        for (int s = 0; s <= STEPS; s++) {
          const float part = float(s) / STEPS, sag = 1.1f * 4 * part * (1 - part);
          const Vec p = a + (b - a) * part - Vec{0, sag, 0}, side = m.x * half;
          if (s == 0 && !wires.empty()) {  // from one wire to the next without a line between them
            wires.push_back(wires.back());
            wires.push_back({p + side, {0, -1, 0}});
          }
          wires.push_back({p + side, {0, -1, 0}});  // it looks down, because we only see it from below
          wires.push_back({p - side, {0, -1, 0}});
        }
      }
    before = here;
    last = m;
  }
  g.draw(Layer::World, Blend::Solid, pole, bark, poles);
  if (!wires.empty()) g.strip(Layer::World, Blend::Solid, wire, wires);
  for (long i = long(std::floor(road.from() / NAME_GAP)); double(i) * NAME_GAP < road.to(); i++) {
    const double at = (double(i) + 0.55) * NAME_GAP;
    Move m;
    if (roomAt(1, at) < 12 || !road.place(m, at, 10)) continue;
    m.at.y += heightAt(1, at, 10);
    g.draw(Layer::World, Blend::Solid, placePlate, placeSign, Copy(m * moveTo({0, 2.6f, 0})));
    for (const float x : {-0.8f, 0.8f}) posts.push_back(m * moveTo({x, 1.4f, -0.05f}));
  }
  g.draw(Layer::World, Blend::Solid, post, metal, posts);
}

// High green walls that keep the noise of the road away from the houses.
void Countryside::noiseWalls(Graphics& g, const Highway& road) const {
  std::vector<Copy> posts;
  std::vector<Vertex> panels;
  const long from = std::lround(road.from() / GRID), to = std::lround(road.to() / GRID);
  for (int side = 0; side < 2; side++) {
    const float way = side ? 1.0f : -1.0f;
    bool before = false;
    for (long i = from; i < to; i++) {
      const double at = double(i) * GRID;
      const float high = WALL_HIGH * ease(0.70f, 0.74f, wave(at / 330, 120 + side));  // it begins and ends with a slope
      Move m;
      const bool here = high > 0.05f && roomAt(side, at) > WALL_AT + 1 && road.place(m, at + 1e-6, way * WALL_AT);
      if (here) {
        const Vec low = m.at - Vec{0, 0.6f, 0}, top = m.at + Vec{0, high, 0}, face = m.x * -way;
        if (!before && !panels.empty()) {
          panels.push_back(panels.back());
          panels.push_back({side ? low : top, face});
        }
        panels.push_back({side ? low : top, face, 0, float(i)});
        panels.push_back({side ? top : low, face, 1, float(i)});
        if (i % 2 == 0) posts.push_back(m * moveTo({0, high - WALL_HIGH, 0}));
      }
      before = here;
    }
  }
  if (!panels.empty()) g.strip(Layer::World, Blend::Solid, wall, panels);
  g.draw(Layer::World, Blend::Solid, wallPost, wall, posts);
}

// A few circle far away. Now and then one crosses the road right in front of you.
void Countryside::birds(Graphics& g, float speed, float time) const {
  std::vector<Copy> bodies, wings[2];
  const auto fly = [&](Vec at, float way, float beat, float size) {
    const Move m = moveTo(at) * turnY(-way) * stretch({size, size, size});
    bodies.push_back(m);
    for (int i = 0; i < 2; i++) wings[i].push_back(m * turnZ((i ? 1.0f : -1.0f) * (0.15f + 0.75f * std::sin(beat))));
  };
  for (int i = 0; i < 7; i++) {
    const float own = float(i), turn = time * 0.16f + 0.35f * own + 0.5f * chance(i, 1), far = 34 + 14 * chance(i, 2);
    fly({30 + far * std::cos(turn), 34 + 9 * chance(i, 3) + 2 * std::sin(time * 0.5f + own),
         -120 + far * std::sin(turn)},
        turn + PI, time * 9 + 2 * own, 2.2f);
  }
  static const float EVERY = 23, TAKES = 1.5f;  // s
  const float at = std::fmod(time + 9, EVERY) / TAKES;
  if (at < 1 && speed > 8) {
    const float side = std::fmod(time + 9, 2 * EVERY) < EVERY ? 1.0f : -1.0f;
    // It moves a little slower than we do, so we catch up with it.
    fly({side * mix(-5.5f, 7, at), 0.75f + 1.5f * at * at, mix(-26, -1.5f, at)}, side * 1.0f, time * 26, 1.25f);
  }
  g.draw(Layer::World, Blend::Solid, bird, plumage, bodies);
  for (int i = 0; i < 2; i++) g.draw(Layer::World, Blend::Solid, wing[i], plumage, wings[i]);
}

void Countryside::draw(Graphics& g, const Highway& road, double distance, int hour, float speed, float time) {
  g.looks[size_t(grass)].color = hour == DUSK ? Color{0.42f, 0.29f, 0.06f} : Color{0.082f, 0.135f, 0.032f};
  land(g, road);
  woods(g, road, distance);
  things(g, road, distance);
  if (hour == GLOOMY) noiseWalls(g, road);
  if (hour == DUSK) {
    fields(g, road, distance);
    powerLine(g, road, distance);
  }
  birds(g, speed, time);
}
