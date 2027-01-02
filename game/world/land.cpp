#include "world/land.hpp"

#include "native/road.hpp"
#include "render/pictures.hpp"

#include <random>

static const float PI = 3.14159265f, GRID = 2;  // m between two slices
static const float EDGE = 8, FAR_EDGE = 110;    // m from the middle of the road where the land starts and ends
static const float RINGS[] = {EDGE, 9.8f, 13, 19, 28, 40, 56, 80, FAR_EDGE};
static const int RING_COUNT = int(std::size(RINGS));
static const int BRIDGE_GAP = 420;  // slices, at least, from one bridge to the next

// Both sides of every triangle, because a leaf has no inside.
static void leaf(Shape& s, const Vec (&at)[3], Vec normal, float u, float v) {
  const unsigned first = unsigned(s.points.size());
  for (const Vec& p : at) s.points.push_back({p, normal, u, v});
  s.corners.insert(s.corners.end(), {first, first + 1, first + 2, first, first + 2, first + 1});
}

struct Blob {
  Vec at, size;
};
// A crown: dark balls with leaves all around them. u picks the green, v goes from the shade to the light.
static Shape crown(const std::vector<Blob>& blobs, int count, float leafSize, unsigned seed) {
  std::minstd_rand random(seed);
  const auto any = [&] { return float(random() % 100000) / 100000; };
  float low = 1e9f, high = -1e9f;
  for (const Blob& b : blobs) {
    low = std::min(low, b.at.y - b.size.y);
    high = std::max(high, b.at.y + b.size.y);
  }
  Shape all;
  for (const Blob& b : blobs) {
    Shape core = ball(1, 9, 6).moved(moveTo(b.at) * stretch(b.size * 0.84f));
    for (Vertex& p : core.points) {
      p.u = 0.3f;
      p.v = 0.06f + 0.22f * smooth(low, high, p.at.y);
    }
    all.add(core);
  }
  for (int i = 0; i < count; i++) {
    const Blob& b = blobs[size_t(i) % blobs.size()];
    const float around = 2 * PI * any(), up = 2 * any() - 1, flat = std::sqrt(1 - up * up), out = 0.8f + 0.28f * any();
    const Vec way = {flat * std::cos(around), up, flat * std::sin(around)};
    const Vec at = b.at + Vec{way.x * b.size.x, way.y * b.size.y, way.z * b.size.z} * out;
    const Vec side = normalize({any() - 0.5f, any() - 0.5f, any() - 0.5f}),
              other = normalize(cross(side, {any() - 0.5f, any() - 0.5f, any() - 0.5f}));
    const float size = leafSize * (0.6f + 0.8f * any());
    leaf(all, {at + side * size, at + other * (0.6f * size) - side * (0.5f * size), at - other * size},
         normalize(way + Vec{0, 0.5f, 0}), 0.62f * any(),
         std::min(0.97f, 0.16f + 0.5f * smooth(low, high, at.y) + 0.25f * std::max(0.0f, up) + 0.12f * any()));
  }
  return all;
}

// A fir: rings of branches that hang down, wide below and narrow on top.
static Shape fir(int count, float leafSize, unsigned seed) {
  std::minstd_rand random(seed);
  const auto any = [&] { return float(random() % 100000) / 100000; };
  Shape all = cylinder(0.05f, 1.45f, 10.2f, 9).moved(moveTo({0, 6.9f, 0}));
  for (Vertex& p : all.points) {
    p.u = 0.1f;
    p.v = 0.08f;
  }
  for (int i = 0; i < count; i++) {
    const float part = std::sqrt(any()), high = 12.6f - 11.1f * part, around = 2 * PI * any();
    const float steps = high * 1.1f - std::floor(high * 1.1f);  // the rings
    const float out = (0.15f + 2.5f * part) * (1.15f - 0.55f * steps) * (0.72f + 0.34f * any());
    const Vec way = {std::cos(around), 0, std::sin(around)}, side = {-way.z, 0, way.x};
    const Vec at = way * out + Vec{0, high, 0};
    const float size = leafSize * (0.7f + 0.7f * any());
    leaf(all,
         {at + way * size + Vec{0, -0.5f * size, 0}, at - way * size + side * (0.55f * size),
          at - way * size - side * (0.55f * size)},
         normalize(way + Vec{0, 0.7f, 0}), 0.05f + 0.25f * any(), 0.2f + 0.45f * (1 - steps) + 0.2f * any());
  }
  return all;
}

// The greens: from left to right other leaves, from top to bottom more light.
static Picture leafPicture() {
  const int SIZE = 64;
  static const Color GREENS[] = {light(0x2f4a2c), light(0x42602f), light(0x58733a), light(0x77853f), light(0x9a9150)};
  const auto byte = [](float part) {
    return static_cast<unsigned char>(255 * std::pow(std::clamp(part, 0.0f, 1.0f), 1 / 2.2f));
  };
  Picture p = {SIZE, SIZE, {}};
  for (int y = 0; y < SIZE; y++)
    for (int x = 0; x < SIZE; x++) {
      const float across = 3.999f * float(x) / SIZE, bright = 0.12f + 1.1f * float(y) / SIZE;
      const Color &a = GREENS[int(across)], &b = GREENS[int(across) + 1];
      const float part = across - std::floor(across);
      for (const float value : {mix(a.r, b.r, part), mix(a.g, b.g, part), mix(a.b, b.b, part)})
        p.pixels.push_back(byte(value * bright));
      p.pixels.push_back(255);
    }
  return p;
}

void Land::build(Graphics& g) {
  // How far the land of each piece of road may reach before it would cover another piece, for example in a hairpin.
  const int lap = int(lapLength() / GRID) + 1, sight = 300;
  std::vector<Vec> middle(size_t(lap + 2 * sight));
  Vec at;
  for (int i = 0; i < int(middle.size()); i++) {
    middle[size_t(i)] = at;
    const float way = float(roadHeading((i - sight + 0.5) * GRID));
    at += Vec{std::sin(way), 0, -std::cos(way)} * GRID;
  }
  for (auto& r : rooms) r.assign(size_t(lap), FAR_EDGE);
  for (int i = 0; i < lap; i++) {
    const float way = float(roadHeading(double(i) * GRID)), s = std::sin(way), c = std::cos(way);
    for (int j = i; j < i + 2 * sight; j++) {
      if (std::abs(j - i - sight) < 6) continue;
      const Vec to = middle[size_t(j)] - middle[size_t(i + sight)];
      const float along = s * to.x - c * to.z, across = c * to.x + s * to.z;
      if (std::abs(along) > 8) continue;
      float& room = rooms[across > 0][size_t(i)];
      // On the left the lanes that come towards us lie in between.
      room = std::min(room, std::max(EDGE + 1.5f, 0.46f * std::abs(across) + (across > 0 ? 0 : place::OTHER / 2)));
    }
  }
  for (auto& r : rooms) {  // no sudden steps: first the smallest of the neighbours, then the average
    std::vector<float> least = r;
    const auto near = [&](const std::vector<float>& from, int i) { return from[size_t((i + lap) % lap)]; };
    for (int i = 0; i < lap; i++)
      for (int k = -12; k <= 12; k++) least[size_t(i)] = std::min(least[size_t(i)], near(r, i + k));
    for (int i = 0; i < lap; i++) {
      float sum = 0;
      for (int k = -12; k <= 12; k++) sum += near(least, i + k);
      r[size_t(i)] = sum / 25;
    }
  }
  depth.resize(size_t(lap));
  for (int i = 0; i < lap; i++) depth[size_t(i)] = place::WATER - 2 - float(roadHeight(double(i) * GRID));
  for (int i = 90; i < lap - 60; i++) {
    bool good = bridges.empty() || i - bridges.back() > BRIDGE_GAP;
    for (int k = -12; k <= 12 && good; k++)
      good = room(i + k, 0) > 62 && room(i + k, 1) > 62 && std::abs(roadCurvature((i + k) * double(GRID))) < 0.002 &&
             place::city(float(i + k) * GRID) < 0.1f &&
             place::lake(float(i + k) * GRID) + place::mountain(float(i + k) * GRID) +
                     place::tunnel(float(i + k) * GRID) <=
                 0;
    if (good) bridges.push_back(i);
  }

  const auto look = [&](Color color, float roughness = 1) {
    Look l;
    l.color = color;
    l.roughness = roughness;
    return g.addLook(l);
  };
  Look l;
  l.color = {0.088f, 0.142f, 0.040f};
  l.road = 3;
  grass = g.addLook(l);
  const Picture greens = leafPicture();
  l = {};
  l.picture = g.addPicture(greens.width, greens.height, greens.pixels.data(), true, false);
  l.color = Color{} * 1.15f;
  l.road = 4;
  leaves = g.addLook(l);
  l.road = 0;
  l.color = {0.95f, 0.98f, 0.75f};
  blades = g.addLook(l);
  bark = look({0.055f, 0.045f, 0.036f});

  // Trees: how many leaves and how big, near and far.
  static const int COUNT[SIZES] = {2300, 480, 110};
  static const float SIZE[SIZES] = {0.20f, 0.42f, 0.85f};
  const std::vector<Blob> broad = {{{0, 5.4f, 0}, {2.5f, 2.2f, 2.5f}},
                                   {{1.7f, 4.5f, 0.6f}, {1.7f, 1.5f, 1.7f}},
                                   {{-1.6f, 4.7f, 0.9f}, {1.7f, 1.6f, 1.6f}},
                                   {{0.3f, 4.3f, -1.8f}, {1.8f, 1.5f, 1.6f}},
                                   {{0.5f, 7.4f, 0.3f}, {1.7f, 1.5f, 1.7f}},
                                   {{-0.9f, 6.9f, -0.8f}, {1.6f, 1.4f, 1.6f}},
                                   {{0.2f, 3.3f, 1.6f}, {1.5f, 1.1f, 1.3f}}},
                          slim = {{{0, 3.6f, 0}, {1.3f, 1.8f, 1.3f}},
                                  {{0.5f, 5.6f, 0.2f}, {1.5f, 1.9f, 1.4f}},
                                  {{-0.5f, 7.6f, -0.1f}, {1.35f, 1.9f, 1.4f}},
                                  {{0.2f, 9.6f, 0.2f}, {1.05f, 1.8f, 1.05f}},
                                  {{-0.8f, 4.6f, -0.6f}, {1.1f, 1.3f, 1.1f}}},
                          bush = {{{0, 0.7f, 0}, {1.2f, 1.0f, 1.0f}},
                                  {{1.0f, 0.5f, 0.3f}, {0.9f, 0.75f, 0.8f}},
                                  {{-0.9f, 0.55f, -0.2f}, {0.95f, 0.85f, 0.85f}}};
  for (int s = 0; s < SIZES; s++) {
    crowns[0][s] = g.addShape(crown(broad, COUNT[s], SIZE[s], 11));
    crowns[1][s] = g.addShape(crown(slim, COUNT[s] * 3 / 4, SIZE[s], 12));
    crowns[2][s] = g.addShape(fir(COUNT[s] * 3 / 4, SIZE[s] * 1.5f, 13));
    crowns[3][s] = g.addShape(crown(bush, COUNT[s] / 4, SIZE[s] * 0.75f, 14));
  }
  trunks[0] = g.addShape(cylinder(0.14f, 0.24f, 4, 9).moved(moveTo({0, 1.6f, 0})));
  trunks[1] = g.addShape(cylinder(0.08f, 0.16f, 4, 9).moved(moveTo({0, 1.5f, 0})));
  trunks[2] = g.addShape(cylinder(0.14f, 0.2f, 3, 9).moved(moveTo({0, 0.8f, 0})));

  Shape blade;
  std::minstd_rand random(21);
  const auto any = [&] { return float(random() % 100000) / 100000; };
  for (int i = 0; i < 90; i++) {
    const Vec foot = {1.7f * (any() - 0.5f), -0.05f, 2.2f * (any() - 0.5f)};
    const float way = 2 * PI * any(), high = 0.16f + 0.32f * any() * any(), wide = 0.012f + 0.016f * any();
    const Vec side = Vec{std::cos(way), 0, std::sin(way)} * wide;
    leaf(blade, {foot - side, foot + side, foot + Vec{0.25f * (any() - 0.5f), high, 0.25f * (any() - 0.5f)}},
         normalize({0.3f * (any() - 0.5f), 1, 0.3f * (any() - 0.5f)}), 0.25f + 0.72f * any(), 0.45f + 0.45f * any());
  }
  tuft = g.addShape(blade);
}

// The same lap again and again, also before the start.
static size_t inLap(long number, size_t lap) {
  const double at = std::fmod(double(number) * GRID, lapLength());
  return std::min(lap - 1, size_t((at < 0 ? at + lapLength() : at) / GRID));
}
float Land::room(long number, int side) const { return rooms[side][inLap(number, rooms[side].size())]; }

bool Land::nearBridge(long number, int slices) const {
  const int at = int(inLap(number, rooms[0].size()));
  for (const int b : bridges)
    if (std::abs(at - b) <= slices) return true;
  return false;
}

float Land::height(long number, int side, float x) const {
  const float at = float(number) * GRID, calm = smooth(16, 60, room(number, side));
  const float hill = 10 * wave(at / 190, 10 + side) - 2.2f + 2.5f * wave(at / 47, 20 + side);
  const float rough = 0.7f * (wave(at / 9 + x, 30 + side) - 0.5f) * smooth(13, 30, x);
  float up = -0.35f * smooth(EDGE, 10, x) + calm * hill * smooth(10, 62, x) + calm * rough;
  const int here = int(inLap(number, rooms[0].size()));
  const float spot = onLap(number);
  if (const float city = place::city(spot); city > 0) up = mix(up, -0.3f * smooth(EDGE, 10, x), city);
  if (const float mountain = place::mountain(spot) * smooth(11, 30, room(number, side)); mountain > 0) {
    // A wall of rock on one side, a valley on the other. They change places.
    const float right = smooth(0.42f, 0.58f, wave(spot / 240, 90)), wall = side ? right : 1 - right;
    const float jagged = 1.8f * (wave(spot / 5 + 0.5f * x, 91 + side) - 0.5f) * smooth(9.5f, 13, x);
    const float high = (4 + 11 * wave(spot / 45, 93 + side)) * smooth(9, 14, x) + 20 * smooth(14, 100, x) + jagged;
    up = mix(up, mix(-17 * smooth(10, 62, x) + 0.5f * jagged, high, wall), mountain);
  }
  if (const float tunnel = place::tunnel(spot); tunnel > 0)
    up = mix(up, 9.5f * smooth(9, 17, x) + 16 * smooth(17, 90, x) * (0.6f + 0.8f * wave(spot / 50, 97 + side)), tunnel);
  if (const float lake = place::lake(spot); lake > 0) up = mix(up, depth[size_t(here)], lake);
  for (const int b : bridges) {
    const float away = std::abs(float(here - b)) * GRID;
    if (away < 30) up = mix(up, 7.3f, smooth(15, 33, x) * smooth(26, 7, away));
  }
  return up;
}

float Land::below(long number) const {
  const float at = onLap(number), down = mix(-0.3f, -14, place::mountain(at));
  return std::min(down, mix(-0.3f, depth[inLap(number, rooms[0].size())] - 0.5f, place::lake(at)));
}

void Land::hills(Graphics& g, const std::vector<RoadSlice>& road, float floor) {
  const int count = int(road.size()), wide = RING_COUNT + 1;
  std::vector<Vec> at(size_t(count * wide));
  std::vector<float> far(size_t(count * wide));
  for (int side = 0; side < 2; side++) {
    for (int i = 0; i < count; i++) {
      const RoadSlice& s = road[size_t(i)];
      const float most = room(s.number, side);
      for (int k = 0; k < wide; k++) {
        const bool last = k == RING_COUNT;  // down to the flat ground, so nothing floats
        const float x = last ? most + 4 : std::min(RINGS[k], most);
        const size_t n = size_t(i * wide + k);
        const float from = place::beside(side, x);
        at[n] = {s.x + from * s.cos, last ? floor : std::max(floor, s.y + height(s.number, side, x) - 0.02f),
                 s.z + from * s.sin};
        far[n] = from;
      }
    }
    const auto corner = [&](int i, int k) {
      const auto p = [&](int a, int b) {
        return at[size_t(std::clamp(a, 0, count - 1) * wide + std::clamp(b, 0, RING_COUNT - 1))];
      };
      Vec n = cross(p(i, k + 1) - p(i, k - 1), p(i + 1, k) - p(i - 1, k));  // the slope between the neighbours
      if (n.y < 0) n = n * -1;
      const size_t here = size_t(i * wide + k);
      n = length(n) > 1e-4f ? normalize(n) : Vec{0, 1, 0};
      points.push_back({at[here], n, far[here], float(road[size_t(i)].number % 4096) * GRID});
    };
    points.clear();
    for (int k = 0; k + 1 < wide; k++) {
      const int left = side ? k : k + 1, right = side ? k + 1 : k;
      if (k) {  // two flat triangles lead to the next ring, so that one band is enough
        points.push_back(points.back());
        corner(0, left);
      }
      for (int i = 0; i < count; i++) {
        corner(i, left);
        corner(i, right);
      }
    }
    g.strip(Layer::World, Blend::Solid, grass, points);
  }
}

void Land::plants(Graphics& g, const std::vector<RoadSlice>& road, int here) {
  std::vector<Copy> trees[KINDS][SIZES], stems[KINDS], tufts;
  for (int i = 0; i < int(road.size()); i++) {
    const RoadSlice& s = road[size_t(i)];
    const int away = std::abs(i - here);
    const auto spot = [&](int side, float x, float turn, float size) {
      const float way = place::beside(side, x);
      Move m = turnY(turn) * stretch({size, size, size});
      m.at = {s.x + way * s.cos, s.y + height(s.number, side, x), s.z + way * s.sin};
      return m;
    };
    for (int side = 0; side < 2; side++) {
      const float most = room(s.number, side);
      if (away < 42 && place::lake(onLap(s.number)) <= 0 && !inTunnel(double(s.number) * GRID))
        for (int k = 0; k < 3; k++) {
          const float x = 8.9f + 1.5f * float(k) + 0.8f * chance(s.number, side, 40 + k);
          if (x > most) continue;
          const float size = 0.75f + 0.6f * chance(s.number, side, 50 + k);
          tufts.emplace_back(spot(side, x, 6 * chance(s.number, side, 60 + k), size));
        }
      const float spotAt = onLap(s.number);
      if (s.number % 2 || nearBridge(s.number, 7) || place::lake(spotAt) > 0 || place::tunnel(spotAt) > 0.3f) continue;
      const float wild = std::max(0.8f * place::forest(spotAt), 0.55f * place::mountain(spotAt)),
                  tame = std::max(place::city(spotAt), 0.9f * place::fields(spotAt));
      // Woods and open hills take turns.
      const float woods =
          mix(std::max(smooth(0.34f, 0.56f, wave(float(s.number) * GRID / 210, 50 + side)), wild), 0.08f, tame);
      for (int k = 0; k < 5; k++) {
        const float luck = chance(s.number, side, k), depth = chance(s.number, side, 10 + k),
                    other = chance(s.number, side, 20 + k);
        const bool low = k > 2;  // bushes stand in front of the trees
        if (luck > (low ? 0.10f + 0.5f * woods : 0.012f + 0.62f * woods)) continue;
        const float x = low ? 11.5f + 5 * depth : 14.5f + 30 * depth * depth;
        if (x > most - 3) continue;
        const int kind = low ? 3 : other < 0.5f - 0.3f * wild ? 0 : other < 0.74f - 0.44f * wild ? 1 : 2;
        const float size = low ? 0.7f + 0.8f * other : 0.85f + 0.5f * chance(s.number, side, 30 + k);
        const Move m = spot(side, x, 6.28f * other, size);
        const float shade = 0.72f + 0.5f * chance(s.number, side, 35 + k);
        trees[kind][away < 32    ? 0
                    : away < 110 ? 1
                                 : 2]
            .emplace_back(m, Color{shade * (0.92f + 0.2f * depth), shade, shade * 0.95f});
        if (!low && away < 110) stems[kind].emplace_back(m);
      }
    }
  }
  for (int kind = 0; kind < KINDS; kind++) {
    for (int size = 0; size < SIZES; size++)
      g.draw(Layer::World, Blend::Solid, crowns[kind][size], leaves, trees[kind][size]);
    if (kind < 3) g.draw(Layer::World, Blend::Solid, trunks[kind], bark, stems[kind]);
  }
  g.draw(Layer::World, Blend::Solid, tuft, blades, tufts);
}

void Land::draw(Graphics& g, const std::vector<RoadSlice>& road, int here, float floor) {
  hills(g, road, floor);
  plants(g, road, here);
}
