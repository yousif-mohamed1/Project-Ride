#include "world/countryside.hpp"

#include "native/road.hpp"
#include "render/pictures.hpp"

#include <random>

static const float PI = 3.14159265f;
static const float GRID = 2;       // m between two slices of the land
static const float WIDEST = 110;   // m the land reaches from the middle of the road
static const float EDGE = 8;       // m, half of the road
static const double TREE_GAP = 5;  // m along the road from one group of trees to the next
static const double SIGN_GAP = 430, WORKS_GAP = 1270;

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

  // A bridge of concrete, straight across the road. The road signs still fit below it.
  Shape b = box({2 * WIDEST + 30, 0.5f, 10}, {0, 9.4f, 0});
  for (const float z : {-1.0f, 1.0f}) {
    b.add(box({2 * WIDEST + 30, 1.1f, 0.3f}, {0, 9.95f, z * 5}));
    b.add(box({2 * WIDEST + 30, 0.18f, 0.5f}, {0, 10.55f, z * 5}));
  }
  for (int i = 0; i < 5; i++) b.add(box({2 * WIDEST + 30, 1.0f, 0.55f}, {0, 8.7f, float(i - 2) * 2.1f}));
  for (const float x : {-92.0f, -72.0f, -52.0f, -32.0f, -12.0f, 12.0f, 32.0f, 52.0f, 72.0f, 92.0f}) {
    b.add(box({1.3f, 0.9f, 9.6f}, {x, 7.8f, 0}));
    for (const float z : {-3.2f, 0.0f, 3.2f}) b.add(cylinder(0.5f, 0.5f, 14, 20).moved(moveTo({x, 0.6f, z})));
  }
  bridge = g.addShape(b);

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
    if (road.place(m, near, 0))
      g.draw(Layer::World, Blend::Solid, bridge, concrete, Copy(moveTo(m.at) * turnY(std::atan2(m.z.x, m.z.z))));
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

void Countryside::draw(Graphics& g, const Highway& road, double distance) {
  land(g, road);
  woods(g, road, distance);
  things(g, road, distance);
}
