#include "world/countryside.hpp"

#include "native/road.hpp"
#include "play/settings.hpp"
#include "render/pictures.hpp"

#include <random>

static const float PI = 3.14159265f;
static const float GRID = 2;  // m between two slices of the land
static const double WORKS_GAP = 1270, POLE_GAP = 46;
static const float POLE_AT = 11.6f, WALL_AT = 9.9f, WALL_HIGH = 3.6f;  // m from the middle of the road

// How much of the open country is here: 1 = nothing but fields and meadows, also no bridge over the road.
float Countryside::open(const Highway& road, double distance) {
  const long number = std::lround(distance / GRID);
  if (road.ground().nearBridge(number, 9)) return 0;
  const float at = onLap(number);
  return 1 - std::max({place::city(at), place::lake(at), place::forest(at), place::mountain(at), place::tunnel(at)});
}

// Where something stands on the land, x metres from the middle of the lanes on that side.
bool Countryside::stand(Move& out, const Highway& road, int side, double distance, float x) {
  const Land& land = road.ground();
  const double slice = distance / GRID;
  const long number = long(std::floor(slice));
  if (x > land.room(number, side) - 1 || !road.place(out, distance, place::beside(side, x))) return false;
  out.at.y += mix(land.height(number, side, x), land.height(number + 1, side, x), float(slice - double(number)));
  return true;
}

void Countryside::build(Graphics& g) {
  std::minstd_rand random(21);
  const auto part = [&] { return float(random() % 10000) / 10000; };
  const auto look = [&](Color color, float roughness) {
    Look l;
    l.color = color;
    l.roughness = roughness;
    return g.addLook(l);
  };
  // The colours of straw: dark to light from left to right.
  Picture tones = {64, 1, std::vector<unsigned char>(size_t(4 * 64), 255)};
  for (int x = 0; x < 64; x++) {
    const float tone = 0.1f + 0.9f * float(x) / 63;
    for (int i = 0; i < 3; i++)
      tones.pixels[size_t(4 * x + i)] = static_cast<unsigned char>(tone * (i == 0 ? 135 : i == 1 ? 146 : 69));
  }
  // Wheat: stalks with a heavy ear that hangs over. The second one is for far away: fewer and thicker stalks.
  wheat = look({14.0f, 7.4f, 1.9f}, 0.9f);
  g.looks[size_t(wheat)].picture = g.addPicture(tones.width, tones.height, tones.pixels.data(), true);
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
  wood = look({0.045f, 0.036f, 0.028f}, 0.9f);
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
  orange = look({0.85f, 0.13f, 0.02f}, 0.6f);
  white = look({0.75f, 0.76f, 0.76f}, 0.55f);
  cone = g.addShape(
      cylinder(0.035f, 0.17f, 0.68f, 20).moved(moveTo({0, 0.38f, 0})).add(box({0.42f, 0.05f, 0.42f}, {0, 0.03f, 0})));
  stripes = g.addShape(cylinder(0.079f, 0.106f, 0.13f, 20)
                           .moved(moveTo({0, 0.50f, 0}))
                           .add(cylinder(0.121f, 0.142f, 0.1f, 20).moved(moveTo({0, 0.31f, 0}))));
}

// Somebody works beside the road: a row of cones behind the rail.
void Countryside::works(Graphics& g, const Highway& road) const {
  std::vector<Copy> cones;
  for (long i = long(std::floor(road.from() / WORKS_GAP)); double(i) * WORKS_GAP < road.to(); i++)
    for (int k = 0; k < 16; k++) {
      const double at = (double(i) + 0.3) * WORKS_GAP + 4.0 * k;
      if (Move m; open(road, at) > 0.9f && stand(m, road, 1, at, 9)) cones.push_back(m);
    }
  g.draw(Layer::World, Blend::Solid, cone, orange, cones);
  g.draw(Layer::World, Blend::Solid, stripes, white, cones);
}

// Close to the road every stalk stands for itself. Further away wide bunches are enough.
void Countryside::fields(Graphics& g, const Highway& road, double distance) const {
  std::vector<Copy> copies[2];
  const auto sow = [&](int far, double from, double to, double gap, float wide, int rows, float size) {
    for (long i = long(std::floor((distance + from) / gap)); double(i) * gap < distance + to; i++)
      for (int side = 0; side < 2; side++)
        for (int k = 0; k < rows; k++) {
          const auto one = [&](int what) { return chance(i, 20 * k + 2 * what + side, 31 + far); };
          const double at = (double(i) + one(0)) * gap;
          // Here and there the field ends, and only grass is left.
          if (wave(float(at / 130), 90 + side) < 0.24f || open(road, at) < 0.9f) continue;
          const float x = 10.1f + (float(k) + one(1)) * wide;
          Move m;
          if (!stand(m, road, side, at, x)) continue;
          const float tall = size * (0.85f + 0.3f * one(2)), shade = 0.75f + 0.45f * one(3);
          copies[far].emplace_back(moveTo(m.at) * turnY(6.28f * one(4)) * stretch({1, tall, 1}),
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
  std::vector<Copy> poles;
  std::vector<Vertex> wires;
  Move last;
  bool before = false;
  for (long i = long(std::ceil(road.from() / POLE_GAP)); double(i) * POLE_GAP < road.to(); i++) {
    const double at = double(i) * POLE_GAP;
    Move m;
    const bool here = open(road, at) > 0.9f && stand(m, road, 1, at, POLE_AT);
    if (here) {
      m = moveTo(m.at) * turnY(std::atan2(m.z.x, m.z.z)) * turnZ(0.05f * (chance(i, 3, 0) - 0.5f));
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
  g.draw(Layer::World, Blend::Solid, pole, wood, poles);
  if (!wires.empty()) g.strip(Layer::World, Blend::Solid, wire, wires);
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
      const float high = WALL_HIGH * smooth(0.62f, 0.66f, wave(float(at / 330), 120 + side)) *
                         smooth(0.6f, 0.9f, open(road, at));  // it begins and ends with a slope
      Move m;
      const bool here = high > 0.05f && road.ground().room(i, side) > WALL_AT + 1 &&
                        road.place(m, at + 1e-6, place::beside(side, WALL_AT));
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
    const float own = float(i), turn = time * 0.16f + 0.35f * own + 0.5f * chance(i, 1, 0),
                far = 34 + 14 * chance(i, 2, 0);
    fly({30 + far * std::cos(turn), 34 + 9 * chance(i, 3, 0) + 2 * std::sin(time * 0.5f + own),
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
  g.looks[size_t(road.ground().grass)].color = hour == DUSK      ? Color{0.20f, 0.17f, 0.045f}
                                               : hour == EVENING ? Color{0.115f, 0.135f, 0.038f}
                                                                 : Color{0.088f, 0.142f, 0.040f};
  works(g, road);
  if (hour == GLOOMY) noiseWalls(g, road);
  if (hour == DUSK || hour == EVENING) {
    fields(g, road, distance);
    powerLine(g, road, distance);
  }
  if (!inTunnel(distance)) birds(g, speed, time);
}
