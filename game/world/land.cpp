#include "world/land.hpp"

#include "native/road.hpp"
#include "render/pictures.hpp"
#include "render/surfaces.hpp"

static const float GRID = 2;                  // m between two slices
static const float EDGE = 8, FAR_EDGE = 110;  // m from the middle of the road where the land starts and ends
static const float RINGS[] = {EDGE, 9.8f, 13, 19, 28, 40, 56, 80, FAR_EDGE};
static const int RING_COUNT = int(std::size(RINGS));
static const int BRIDGE_GAP = 420;  // slices, at least, from one bridge to the next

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

  Look l;
  l.color = {0.088f, 0.142f, 0.040f};
  l.road = 3;
  l.surface = surfacePicture(g, "meadow");
  l.bump = 0.05f;
  grass = g.addLook(l);
  const Picture greens = leafPicture();
  const Model model = loadModel("trees");
  const int picture = g.addPicture(greens.width, greens.height, greens.pixels.data(), true, false);
  std::vector<int> looks;
  for (Model::Material m : model.materials) {
    if (m.name == "leaves") m.color = Color{} * 1.15f;
    if (m.name == "stalks") m.color = {0.95f, 0.98f, 0.75f};
    looks.push_back(addMaterial(g, m));
    Look& green = g.looks.back();
    if (m.name == "leaves" || m.name == "stalks") green.picture = picture;
    if (m.surface.empty()) green.road = 4;
  }
  // The names of the collections in Blender, in the order of Plant.
  static const char* const NAMES[] = {"oak", "beech", "birch", "pine", "spruce", "young spruce", "hazel", "bush"};
  static const char* const FAR[] = {" near", " mid", " far"};
  static const char* const GRASS[] = {"grass", "tall grass", "poppies", "daisies", "cornflowers"};
  for (const auto& p : model.pieces) {
    const Piece piece = {g.addShape(p.shape), looks[size_t(p.material)]};
    for (int kind = 0; kind < PLANTS; kind++)
      for (int size = 0; size < SIZES; size++)
        if (p.thing == std::string(NAMES[kind]) + FAR[size]) trees[kind][size].push_back(piece);
    for (int kind = 0; kind < TUFTS; kind++)
      if (p.thing == GRASS[kind]) tufts[kind].push_back(piece);
  }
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
  std::vector<float> far(size_t(count * wide)), farms(road.size());
  for (int i = 0; i < count; i++) {  // a normal longer than 1 says: here are fields
    const float spot = onLap(road[size_t(i)].number);
    farms[size_t(i)] = 1 - std::max({place::city(spot), place::lake(spot), place::forest(spot), place::mountain(spot),
                                     place::tunnel(spot)});
  }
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
      points.push_back({at[here], n * (1 + farms[size_t(i)]), far[here], float(road[size_t(i)].number % 4096) * GRID});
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
  std::vector<Copy> copies[PLANTS][SIZES], low[TUFTS];
  for (int i = 0; i < int(road.size()); i++) {
    const RoadSlice& s = road[size_t(i)];
    const int away = std::abs(i - here);
    const auto spot = [&](int side, float x, float turn, Vec size) {
      const float way = place::beside(side, x);
      Move m = turnY(turn) * stretch(size);
      m.at = {s.x + way * s.cos, s.y + height(s.number, side, x), s.z + way * s.sin};
      return m;
    };
    const float at = onLap(s.number);
    for (int side = 0; side < 2; side++) {
      const float most = room(s.number, side);
      if (away < 48 && place::lake(at) <= 0 && !inTunnel(double(s.number) * GRID))
        for (int k = 0; k < (away < 24 ? 4 : 3); k++) {
          const float x = 8.9f + 1.5f * float(k) + 0.8f * chance(s.number, side, 40 + k);
          if (x > most) continue;
          const float size = 0.75f + 0.6f * chance(s.number, side, 50 + k), other = chance(s.number, side, 55 + k);
          // Flowers stand together, and not everywhere.
          const float bloom = wave(float(s.number) * GRID / 37, 70 + side) * (1 - place::mountain(at));
          const int kind = bloom > 0.55f && other < 0.6f ? 2 + int(s.number / 90 % 3 + 3) % 3 : other < 0.72f ? 0 : 1;
          low[kind].emplace_back(spot(side, x, 6 * chance(s.number, side, 60 + k), {size, size, size}));
        }
      if (s.number % 2 || nearBridge(s.number, 7) || place::lake(at) > 0 || place::tunnel(at) > 0.3f) continue;
      const float wild = std::max(0.8f * place::forest(at), 0.55f * place::mountain(at)),
                  tame = std::max(place::city(at), 0.9f * place::fields(at));
      // Woods and open hills take turns.
      const float woods =
          mix(std::max(smooth(0.34f, 0.56f, wave(float(s.number) * GRID / 210, 50 + side)), wild), 0.08f, tame);
      const auto plant = [&](Plant kind, float x, int which, float from, float more) {
        const float size = from + more * chance(s.number, side, 30 + which),
                    shade = 0.74f + 0.46f * chance(s.number, side, 35 + which),
                    warm = chance(s.number, side, 45 + which);
        const Move m = spot(side, x, 6.28f * chance(s.number, side, 20 + which),
                            {size, size * (0.9f + 0.25f * chance(s.number, side, 65 + which)), size});
        const float far = std::hypot(float(away) * GRID, x);
        copies[kind][far < 48    ? 0
                     : far < 170 ? 1
                                 : 2]
            .emplace_back(m, Color{shade * (0.88f + 0.3f * warm), shade, shade * (1.02f - 0.2f * warm)});
      };
      for (int k = 0; k < 6; k++) {
        const float luck = chance(s.number, side, k), depth = chance(s.number, side, 10 + k),
                    other = chance(s.number, side, 80 + k);
        const bool bushes = k > 3;  // they stand in front of the trees
        if (luck > (bushes ? 0.10f + 0.5f * woods : 0.012f + 0.62f * woods)) continue;
        const float x = bushes ? 11.5f + 5 * depth : 15.5f + 32 * depth * depth;
        if (x > most - 3) continue;
        // Spruces and pines in the forest, leaves everywhere else. The same kinds stand together.
        const float needles = 0.16f + 0.66f * wild, group = wave(float(s.number) * GRID / 70, 75 + side);
        const Plant kind = bushes            ? other < 0.35f ? HAZEL : BUSH
                           : other < needles ? group > 0.62f              ? PINE
                                               : (other * 97) < 20 * wild ? YOUNG_SPRUCE
                                                                          : SPRUCE
                           : group < 0.42f   ? OAK
                           : group < 0.68f   ? BEECH
                                             : BIRCH;
        plant(kind, x, k, bushes ? 0.75f : 0.85f, bushes ? 0.6f : 0.45f);
      }
      // Further out: the edge of a wood, and hedges with single oaks between the fields.
      if (most < 90 || place::city(at) > 0.1f) continue;
      const float edge = 62 + 26 * wave(float(s.number) * GRID / 160, 85 + side);
      const bool wood = wave(float(s.number) * GRID / 260, 87 + side) > 0.42f;
      for (int k = 0; k < 2; k++)
        if (chance(s.number, side, 90 + k) < (wood ? 0.85f : 0.06f)) {
          const float other = chance(s.number, side, 92 + k);
          plant(other < 0.3f + 0.4f * wild ? SPRUCE
                : other < 0.8f             ? OAK
                                           : BEECH,
                edge + (wood ? 16 : 0) * chance(s.number, side, 94 + k), 6 + k, 0.9f, 0.5f);
        }
    }
  }
  // Rays take much longer to find their way through many leaves. Their shadow is the same with fewer and bigger ones.
  for (int kind = 0; kind < PLANTS; kind++)
    for (int size = 0; size < SIZES; size++) {
      const bool rough = size < SIZES - 1;
      for (const Piece& p : trees[kind][size])
        g.draw(rough ? Layer::Painted : Layer::World, Blend::Solid, p.shape, p.look, copies[kind][size]);
      if (rough && g.rays)
        for (const Piece& p : trees[kind][size + 1])
          g.draw(Layer::Unseen, Blend::Solid, p.shape, p.look, copies[kind][size]);
    }
  for (int kind = 0; kind < TUFTS; kind++)
    for (const Piece& p : tufts[kind]) g.draw(Layer::Painted, Blend::Solid, p.shape, p.look, low[kind]);
}

void Land::draw(Graphics& g, const std::vector<RoadSlice>& road, int here, float floor) {
  hills(g, road, floor);
  plants(g, road, here);
}
