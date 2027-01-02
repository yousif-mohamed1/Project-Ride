#include "world/places.hpp"

#include "native/road.hpp"
#include "render/pictures.hpp"
#include "render/surfaces.hpp"

static const float PI = 3.14159265f, GRID = 2;  // m between two slices

float smooth(float from, float to, float value) {
  const float part = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
  return part * part * (3 - 2 * part);
}
float chance(long a, int b, int c) {
  unsigned h = unsigned(a) * 374761393u + unsigned(b) * 668265263u + unsigned(c) * 2147483647u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  return float(h & 0xFFFFFF) / float(0x1000000);
}
float wave(float at, int which) {
  const float cell = std::floor(at);
  return mix(chance(long(cell), which, 77), chance(long(cell) + 1, which, 77), smooth(0, 1, at - cell));
}
float onLap(long number) {
  const double at = std::fmod(double(number) * GRID, lapLength());
  return float(at < 0 ? at + lapLength() : at);
}

static float between(float from, float to, float soft, float at) {
  return smooth(from - soft, from, at) * smooth(to + soft, to, at);
}
float place::city(float at) { return std::max(smooth(1250, 1000, at), smooth(11900, 12200, at)); }
float place::lake(float at) { return between(1700, 2380, 50, at); }
float place::forest(float at) { return between(2750, 5300, 180, at); }
float place::mountain(float at) { return between(5850, 7150, 180, at); }
float place::tunnel(float at) { return between(float(TUNNEL_START) - 25, float(TUNNEL_END) + 25, 90, at); }
float place::fields(float at) { return between(8950, 11700, 150, at); }

// In the order of Thing. They are the names of the collections in Blender.
static const char* const NAMES[] = {
    "rail",         "median",    "marker",     "phone box",       "gantry", "round sign", "triangle sign",
    "chevron sign", "exit sign", "noise wall", "timber house",    "house",  "barn",       "church",
    "office",       "flats",     "tower",      "filling station", "mast",   "blades",     "bale",
    "fence",        "deck",      "pier",       "bridge",          "tube",   "ring",       "tunnel lamps",
    "escape",       "cover",     "portal",
};

void Places::build(Graphics& g, int grass) {
  const auto look = [&](Color color, float roughness = 0.9f) {
    Look l;
    l.color = color;
    l.roughness = roughness;
    return g.addLook(l);
  };
  const auto sign = [&](const Picture& p) {
    Look l;
    l.picture = g.addPicture(p.width, p.height, p.pixels.data(), true);
    l.roughness = 0.6f;
    return g.addLook(l);
  };
  const Model model = loadModel("autobahn");
  std::vector<int> looks;
  for (const auto& m : model.materials) {
    if (m.name == "grass")
      looks.push_back(grass);
    else if (m.name == "exit")
      looks.push_back(sign(exitPicture()));
    else if (m.name == "phone")
      looks.push_back(sign(phonePicture()));
    else
      looks.push_back(addMaterial(g, m));
    if (m.name == "night window") litWindow = looks.back();
  }
  for (const auto& p : model.pieces)
    for (int i = 0; i < int(std::size(NAMES)); i++) {
      if (p.thing != NAMES[i]) continue;
      const std::string& name = model.materials[size_t(p.material)].name;
      const bool painted = name == "sign left" || name == "round" || name == "triangle" || name == "chevron";
      pieces[i].push_back({g.addShape(p.shape), looks[size_t(p.material)], painted || name == "sign right",
                           name == "sign right" ? 1 : 0});
    }
  for (int i = 0; i < 3; i++) {
    boards[i] = sign(boardPicture(i, false));
    sign(boardPicture(i, true));  // the right one always follows the left one
    triangles[i] = sign(trianglePicture(i));
  }
  rounds[0] = sign(limitPicture(120));
  rounds[1] = sign(limitPicture(0));

  Shape rock = ball(1, 9, 6);
  for (Vertex& p : rock.points) {
    const float rough = 0.72f + 0.5f * chance(long(std::lround(p.at.x * 50)), int(std::lround(p.at.y * 50)),
                                              int(std::lround(p.at.z * 50)));
    p.at = {p.at.x * rough * 1.2f, p.at.y * rough * 0.8f, p.at.z * rough};
  }
  pieces[ROCK].push_back({g.addShape(rock), look({0.19f, 0.18f, 0.165f}), false});
  pieces[ISLAND].push_back({g.addShape(ball(1, 24, 12)), look({0.05f, 0.075f, 0.03f}), false});
  lake = g.addShape(floorPlane(1400, 1400));
  water = look({0.018f, 0.032f, 0.036f}, 0.1f);
}

void Places::find(const RoadSlice& s, bool day) {
  const float at = onLap(s.number);
  const long number = long(at / GRID);  // the same on every lap
  // x: from the middle of the nearest lanes. turn: 0 = its front looks at the riders who arrive.
  const auto add = [&](Thing thing, int side, float x, float up, float turn, Vec size = {1, 1, 1}, Color color = {},
                       bool onLand = true, int look = -1) {
    const float way = place::beside(side, x);
    Move m = turnY(-s.angle + turn) * stretch(size);
    m.at = {s.x + way * s.cos, s.y + up, s.z + way * s.sin};
    spots.push_back({thing, m, color, &s, side, x, onLand && day, look});
  };
  // On the road itself, x metres right of its middle.
  const auto onRoad = [&](Thing thing, float x = 0, bool around = false, int look = -1) {
    Move m = facing(s.tilt, -s.angle, 0) * moveTo({x, 0, 0});
    if (around) m = m * turnY(PI);
    m.at += {s.x, s.y, s.z};
    spots.push_back({thing, m, {}, &s, 0, 0, false, look});
  };
  const auto luck = [&](int side, int which) { return chance(number, 300 + side, which); };
  const bool tunnel = at > TUNNEL_START && at < TUNNEL_END, lakeside = place::lake(at) > 0.02f;
  const bool quiet = !tunnel && !lakeside && place::tunnel(at) < 0.02f;
  static const float RAIL_AT = 8.28f, O = place::OTHER;

  if (tunnel) {
    onRoad(TUBE);
    onRoad(COVER);
    if (number % 4 == 0) onRoad(RING);
    if (number % 5 == 0) onRoad(TUNNEL_LAMPS);
    if (number % 75 == 30) onRoad(ESCAPE);
    if (at - GRID <= TUNNEL_START || at + GRID >= TUNNEL_END) onRoad(PORTAL, 0, at + GRID >= TUNNEL_END);
  } else if (s.number % 2 == 0) {
    onRoad(RAIL, RAIL_AT);
    onRoad(MEDIAN, -8.62f);
    onRoad(RAIL, O + RAIL_AT);
    onRoad(RAIL, O - RAIL_AT, true);
  }
  if (quiet && number % 25 == 0) {
    onRoad(MARKER, 8.95f);
    onRoad(MARKER, O - 8.95f, true);
  }
  if (quiet && number % 500 == 210) add(PHONE, 1, 9.7f, 0.1f, 0);
  if (quiet && number % 250 == 60) onRoad(GANTRY, 0, false, boards[number / 250 % 3]);
  if (quiet && number % 700 == 330) {  // now and then a limit, and its end 600 m later
    onRoad(ROUND_SIGN, 9.5f, false, rounds[0]);
    onRoad(ROUND_SIGN, -10.4f, false, rounds[0]);
  }
  if (quiet && number % 700 == 630) {
    onRoad(ROUND_SIGN, 9.5f, false, rounds[1]);
    onRoad(ROUND_SIGN, -10.4f, false, rounds[1]);
  }
  if (quiet && number % 430 == 140) {
    const int kind = place::city(at) > 0 ? 0 : place::forest(at) > 0 ? 1 : 2;  // a jam, deer, wind
    onRoad(TRIANGLE_SIGN, 9.5f, false, triangles[kind]);
  }
  if (at > 8500 && at <= 8500 + GRID) add(EXIT_SIGN, 1, 11, 0.2f, 0);

  for (int side = 0; side < 2; side++) {
    if (const float city = place::city(at); city > 0.6f) {
      // Two rows of houses, higher further back.
      const float shade = 0.8f + 0.35f * luck(side, 1);
      const Color color = {shade * (0.95f + 0.1f * luck(side, 2)), shade, shade * (0.93f + 0.12f * luck(side, 3))};
      if (number % 17 == 8 * side) {
        if (luck(side, 4) < 0.85f)
          add(luck(side, 5) < 0.5f ? OFFICE : FLATS, side, 35 + 9 * luck(side, 6), 0, PI / 2 * float(side),
              {1, 0.75f + 0.4f * luck(side, 7), 1}, color);
        if (luck(side, 8) < 0.75f)
          add(luck(side, 9) < 0.5f ? TOWER : FLATS, side, 74 + 16 * luck(side, 10), 0, PI / 2 * float(side),
              {1, 0.8f + 0.6f * luck(side, 11), 1}, color);
      }
      if (number % 2 == 0 && wave(at / 170, 88 + side) > 0.52f) add(NOISE_WALL, side, 12, -0.2f, side ? 0 : PI);
    }
    if (!day) continue;

    if (const float fields = place::fields(at); fields > 0.7f) {
      // A village around a church, then a farm, then a village again.
      const long block = number % 330 - 120 * side;
      if (block >= 30 && block < 100) {
        const float turn = PI / 2 * std::floor(4 * luck(side, 14)) + 0.3f * (luck(side, 12) - 0.5f);
        const float pale = 0.85f + 0.25f * luck(side, 16);
        const Color color = {pale, pale * (0.95f + 0.07f * luck(side, 24)), pale * (0.86f + 0.16f * luck(side, 25))};
        const Thing kind = luck(side, 26) < 0.6f ? TIMBER_HOUSE : HOUSE;
        if (block == 65)
          add(CHURCH, side, 66, -0.3f, 0.2f);
        else if (block % 9 == 3)
          add(kind, side, 27 + 7 * luck(side, 15), -0.3f, turn, {1, 1, 1}, color);
        else if (block % 9 == 7)
          add(kind, side, 49 + 7 * luck(side, 15), -0.3f, turn, {1, 1, 1}, color);
      } else if (number % 2 == 0) {
        add(FENCE, side, 13, 0, 0);
      }
      if (block == 160) add(BARN, side, 42 + 8 * luck(side, 13), -0.3f, 0.5f * luck(side, 12) - 0.25f);
      if (block == 173) add(HOUSE, side, 34 + 6 * luck(side, 13), -0.3f, 0.3f);
      if ((block < 25 || block > 180) && number % 9 == 4 && wave(at / 120, 95 + side) > 0.5f)
        add(BALE, side, 18 + 26 * luck(side, 17), 0, 6 * luck(side, 18));
      if (number % 150 == 15 + 75 * side) add(MAST, side, 108 + 14 * luck(side, 19), 0, 0.3f);
    }
    if (place::mountain(at) > 0.5f && luck(side, 20) < 0.22f) {
      const float size = 0.3f + 1.2f * luck(side, 21) * luck(side, 21);
      add(ROCK, side, 10.3f + size + 7 * luck(side, 22), 0.1f, 6 * luck(side, 23), {size, size, size});
    }
    if (number % 130 == 20 + 60 * side && place::lake(at) > 0.9f) {
      const float size = 0.7f + 0.6f * luck(side, 24);
      add(ISLAND, side, 190 + 60 * luck(side, 25), place::WATER - float(roadHeight(at)) - 1, 0.4f,
          {45 * size, 13 * size, 80 * size}, {}, false);
    }
  }
  if (day && at > 8240 && at <= 8240 + GRID) add(STATION, 1, 42, 0, -PI / 2);
  if (day && lakeside) {
    onRoad(DECK);
    if (number % 24 == 0 && place::lake(at) > 0.9f) onRoad(PIER);
  }
}

void Places::put(Graphics& g, Thing thing, const std::vector<Copy>& copies, int look) const {
  for (const Piece& p : pieces[thing])
    g.draw(Layer::World, Blend::Solid, p.shape, p.sign && look >= 0 ? look + p.right : p.look, copies);
}

void Places::show(Graphics& g, bool day, bool dusk, float time, const std::vector<RoadSlice>& road) {
  Look& lit = g.looks[size_t(litWindow)];
  const bool dark = day && !dusk;  // by day every window is dark glass
  lit.plain = !dark;
  lit.color = dark ? Color{0.035f, 0.05f, 0.062f} : light(0xffc27a) * 0.75f;
  lit.roughness = 0.12f;
  std::vector<Copy> copies[THINGS];
  for (const Spot& p : spots) {
    if (p.look >= 0)
      put(g, p.thing, {Copy(p.at)}, p.look);
    else
      copies[p.thing].emplace_back(p.at, p.color);
    if (p.thing == MAST)  // its hub is 95.6 m high
      copies[BLADES].emplace_back(p.at * moveTo({0, 95.6f, 5.4f}) *
                                  turnZ(0.9f * time + chance(p.slice->number, 1, 9) * 6));
  }
  for (int i = 0; i < THINGS; i++)
    if (!copies[i].empty()) put(g, Thing(i), copies[i]);
  if (!day) return;
  for (const RoadSlice& s : road) {
    if (place::lake(onLap(s.number)) < 0.02f) continue;
    g.draw(Layer::World, Blend::Solid, lake, water,
           moveTo({0, s.y + place::WATER - float(roadHeight(onLap(s.number))), 0}));
    break;
  }
}
