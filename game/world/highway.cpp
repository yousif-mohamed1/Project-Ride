#include "world/highway.hpp"

#include "native/road.hpp"
#include "native/traffic.hpp"
#include "render/pictures.hpp"

#include <random>

static const float GRID = 2;  // metres between road slices
static const int DASH_EVERY = 6, LAMP_EVERY = int(Highway::LAMP_GAP / GRID), SIGN_EVERY = 150;  // in slices
static const float BEHIND_RAIL = 9;  // m from the middle of the road, for the signs

static Shape twoSided(const Shape& s) {
  Shape back = s;
  return Shape(s).add(back.moved(turnY(3.14159265f)));
}

void Highway::build(Graphics& g, const Config& cfg) {
  const auto add = [&](const Picture& p, bool screenColors) {
    return g.addPicture(p.width, p.height, p.pixels.data(), screenColors);
  };

  // Asphalt: small stones, light and dark.
  std::minstd_rand random(7);
  Picture asphalt = {256, 256, std::vector<unsigned char>(4 * 256 * 256, 255)};
  for (int i = 0; i < 256 * 256; i++) {
    const auto shade = static_cast<unsigned char>(48 + random() % 38);
    auto* p = &asphalt.pixels[size_t(4 * i)];
    p[0] = p[1] = shade;
    p[2] = static_cast<unsigned char>(shade + 3);
  }
  // The same road for the rays: 2 m of it, with every stone from 8 to 20 mm. The fourth number is
  // how high it stands out of the tar, so light can catch its edges.
  const int FINE = 1024;
  Picture stones = {FINE, FINE, std::vector<unsigned char>(size_t(4 * FINE * FINE))};
  for (size_t i = 0; i < stones.pixels.size(); i += 4) {
    const auto tar = static_cast<unsigned char>(40 + random() % 12);
    stones.pixels[i] = stones.pixels[i + 1] = tar;
    stones.pixels[i + 2] = static_cast<unsigned char>(tar + 2);
    stones.pixels[i + 3] = 0;
  }
  for (int i = 0; i < 26000; i++) {
    const int x = int(random() % FINE), y = int(random() % FINE), reach = 6;
    const float size = 2 + float(random() % 300) / 100, wide = 0.75f + float(random() % 50) / 100,
                angle = float(random() % 628) / 100;
    const int shade = 50 + int(random() % 42), warm = int(random() % 7) - 2;
    for (int b = -reach; b <= reach; b++)
      for (int a = -reach; a <= reach; a++) {
        const float u = (float(a) * std::cos(angle) + float(b) * std::sin(angle)) * wide,
                    v = (float(b) * std::cos(angle) - float(a) * std::sin(angle)) / wide;
        const float inside = 1 - (u * u + v * v) / (size * size);
        auto* p = &stones.pixels[size_t(4 * (((y + b) & (FINE - 1)) * FINE + ((x + a) & (FINE - 1))))];
        const float high = 255 * std::sqrt(std::max(0.0f, inside));
        if (high <= float(p[3])) continue;
        p[0] = static_cast<unsigned char>(shade + warm);
        p[1] = static_cast<unsigned char>(shade);
        p[2] = static_cast<unsigned char>(shade + 2 - warm / 2);
        p[3] = static_cast<unsigned char>(high);
      }
  }
  fineAsphalt = add(stones, true);
  // Where water stands, painted from the puddles in native/road.cpp: 16 m across, WET_REPEAT along.
  Picture puddles = {256, 1024, std::vector<unsigned char>(4 * 256 * 1024, 255)};
  for (int row = 0; row < 1024; row++)
    for (int column = 0; column < 256; column++) {
      const double wet = waterAt((row + 0.5) / 1024 * WET_REPEAT, (column + 0.5) / 256 * 16 - 8);
      for (int i = 0; i < 3; i++)
        puddles.pixels[size_t(4 * (row * 256 + column) + i)] = static_cast<unsigned char>(255 * wet);
    }
  water = add(puddles, false);
  const int glow = add(softSpot(128, 0, 0.5f, 0.5f), false);  // darkness at the ends joins one pool to the next

  Look look;
  look.color = light(0x11151a);
  groundLook = g.addLook(look);
  look = {};
  look.roughness = 0.85f;
  look.picture = plainAsphalt = add(asphalt, true);
  tarmac = g.addLook(look);
  look = {};
  look.roughness = 0.6f;
  look.glow = light(0x555555);
  look.flat = 1;
  paint = g.addLook(look);
  look = {};
  look.color = light(0x8b929c);
  look.roughness = look.metalness = 0.5f;
  metal = g.addLook(look);
  look = {};
  look.color = light(0x0b6b3a);
  look.glow = light(0x04351c);
  look.roughness = 0.6f;
  const int sign = g.addLook(look);
  look = {};
  look.plain = 1;
  look.color = light(0xffc37a) * 14;
  const int lampGlow = g.addLook(look);
  look.color = light(0xff5a30) * 1.6f;
  const int reflector = g.addLook(look);
  look.picture = glow;
  look.color = light(0xffa550);
  look.opacity = 0.22f;
  pool = g.addLook(look);  // light under the lamps, painted on the road
  look.color = light(0xffc070);
  look.opacity = 0.55f;
  mirrorPaint = g.addLook(look);  // on a wet road: long mirror images of the lamps

  groundShape = g.addShape(floorPlane(1400, 1400));
  // Objects repeated along the road.
  objects = {
      {g.addShape(box({0.15f, 0.01f, 4})),
       paint,
       DASH_EVERY,
       {float(laneX(0.5)), float(laneX(1.5)), float(laneX(2.5))},
       0.015f},
      {g.addShape(box({0.12f, 0.8f, 0.12f})), metal, 2, {-8.4f, 8.4f}, 0.4f},
      {g.addShape(cylinder(0.08f, 0.13f, 9, 32)), metal, LAMP_EVERY, {-9}, 4.5f},
      {g.addShape(box({3.6f, 0.1f, 0.1f})), metal, LAMP_EVERY, {-7.3f}, 9},
      {g.addShape(box({1, 0.12f, 0.35f})), lampGlow, LAMP_EVERY, {-5.6f}, 8.92f},
      // Red reflectors on the rails, and big road signs that fly over your head.
      {g.addShape(box({0.06f, 0.12f, 0.08f})), reflector, 4, {-8.26f, 8.26f}, 0.95f},
      {g.addShape(cylinder(0.16f, 0.2f, 7, 32)), metal, SIGN_EVERY, {-9.2f, 9.2f}, 3.5f},
      {g.addShape(box({18.6f, 0.35f, 0.35f})), metal, SIGN_EVERY, {0}, 6.9f},
      {g.addShape(box({5.5f, 2, 0.12f})), sign, SIGN_EVERY, {-3.6f, 3.6f}, 6.6f},
  };

  // Speed signs before tight corners, and arrow boards on the outside of them. They shine back in
  // the headlight like real road signs.
  signs = roadSigns(cfg);
  look = {};
  look.plain = 1;
  for (int i = 0; i < 2; i++) {
    look.picture = add(arrowPicture(i ? 1 : -1), true);
    arrows[i] = g.addLook(look);
  }
  for (const SpeedSign& s : signs.signs) {
    look.picture = add(speedPicture(s.side, int(s.safe)), true);
    plates.push_back({s.at, g.addLook(look)});
  }
  arrowShape = g.addShape(twoSided(plane(1.1f, 1.1f)));
  plateShape = g.addShape(twoSided(plane(1.7f, 2.3f)));
  post = g.addShape(cylinder(0.05f, 0.05f, 2, 32));
}

// Walk along the road in small steps to find where each slice is.
void Highway::layOut(double distance) {
  const double start = roadHeading(distance);
  const long first = long(std::floor(distance / GRID));
  const auto walk = [&](int from, int to, int step) {
    double at = distance, x = 0, z = 0;
    for (int i = from; i != to; i += step) {
      const long number = first + i - BEHIND;
      const double next = double(number) * GRID;
      const double middle = roadHeading((at + next) / 2) - start;
      x += std::sin(middle) * (next - at);
      z -= std::cos(middle) * (next - at);
      at = next;
      const double angle = roadHeading(next) - start;
      Slice& s = slices[i];
      s.number = number;
      s.x = float(x);
      s.z = float(z);
      s.angle = float(angle);
      s.cos = float(std::cos(angle));
      s.sin = float(std::sin(angle));
    }
  };
  walk(BEHIND, -1, -1);
  walk(BEHIND + 1, SLICES, 1);
  const double here = roadHeight(distance);
  for (Slice& s : slices) s.y = float(roadHeight(double(s.number) * GRID) - here);
  for (int i = 0; i < SLICES; i++) {
    const Slice &a = slices[std::max(i - 1, 0)], &b = slices[std::min(i + 1, SLICES - 1)];
    slices[i].tilt = std::atan2(b.y - a.y, float(b.number - a.number) * GRID);
  }
}

bool Highway::place(Move& out, double distance, double x, double up) const {
  const double along = distance / GRID - double(slices[0].number);
  const int i = int(std::floor(along));
  if (along < 0 || i >= SLICES - 1) return false;
  const Slice &a = slices[i], &b = slices[i + 1];
  const float part = float(along - i), angle = mix(a.angle, b.angle, part), side = float(x);
  out = facing(mix(a.tilt, b.tilt, part), -angle, 0);
  out.at = {mix(a.x, b.x, part) + side * std::cos(angle), mix(a.y, b.y, part) + float(up),
            mix(a.z, b.z, part) + side * std::sin(angle)};
  return true;
}

void Highway::lamps(Scenery& scenery, int most) const {
  int found = 0;
  for (const Slice& s : slices) {
    if (s.number % LAMP_EVERY != 0 || found == most) continue;
    found++;
    Lamp lamp;
    lamp.at = {s.x - 5.5f * s.cos, s.y + 8.5f, s.z - 5.5f * s.sin};
    lamp.range = most > 3 ? 250 : 45;
    lamp.size = 0.3f;
    lamp.color = light(0xffb566) * (most > 3 ? 480.0f : 260.0f);
    scenery.add(lamp);
  }
}

void Highway::draw(Graphics& g, bool wet, double distance) {
  // Water makes the road darker and shiny, and it mirrors the lamps.
  Look& road = g.looks[size_t(tarmac)];
  road.roughness = wet ? 0.6f : 0.85f;
  road.color = Color{} * (wet ? 0.3f : 1);
  road.picture = g.rays ? fineAsphalt : plainAsphalt;
  road.road = g.rays;
  road.roughPicture = wet ? water : -1;
  road.glow = wet ? light(0x1e2836) : Color{0, 0, 0};

  g.looks[size_t(paint)].glow = light(g.rays ? 0x2a2a2a : 0x555555);

  // The ground lies below the lowest piece of road in sight.
  float floor = slices[0].y;
  for (const Slice& s : slices) floor = std::min(floor, s.y);
  floor -= 0.3f;
  g.draw(Layer::World, Blend::Solid, groundShape, groundLook, moveTo({0, floor, 0}));

  // Long strips that follow the road: from (x, y) to (x, y), with the way they face.
  // across: the picture from one side to the other. every: slices for one length of it.
  std::vector<Vertex> points;
  const auto strip = [&](Blend blend, int look, Side from, Side to, Vec normal, float left = 0, float right = 8,
                         int every = 0) {
    points.clear();
    // Count on from the first slice, so the picture never jumps between two of them.
    float v = every ? float(slices[0].number % every) / float(every) + 0.5f : float(slices[0].number % 48);
    for (const Slice& s : slices) {
      const Vec n = {normal.x * s.cos, normal.y, normal.x * s.sin};
      points.push_back({{s.x + from.forward * s.cos, s.y + from.up, s.z + from.forward * s.sin}, n, left, v});
      points.push_back({{s.x + to.forward * s.cos, s.y + to.up, s.z + to.forward * s.sin}, n, right, v});
      v += every ? 1 / float(every) : 1;
    }
    g.strip(Layer::World, blend, look, points);
  };
  const Vec up = {0, 1, 0};
  strip(Blend::Solid, tarmac, {-8, 0}, {8, 0}, up);
  strip(Blend::Solid, paint, {-7.4f, 0.02f}, {-7.2f, 0.02f}, up);
  strip(Blend::Solid, paint, {7.2f, 0.02f}, {7.4f, 0.02f}, up);
  strip(Blend::Solid, metal, {-8.3f, 0.85f}, {-8.3f, 0.52f}, {1, 0, 0});
  strip(Blend::Solid, metal, {8.3f, 0.52f}, {8.3f, 0.85f}, {-1, 0, 0});
  // With rays the lamps light the road themselves, and the water really mirrors them.
  if (!g.rays) strip(Blend::Added, pool, {-8, 0.03f}, {7, 0.03f}, up, 0.25f, 1, LAMP_EVERY);
  if (wet && !g.rays) {
    strip(Blend::Added, mirrorPaint, {-6.3f, 0.035f}, {-4.9f, 0.035f}, up, 0, 1, LAMP_EVERY);
    strip(Blend::Added, mirrorPaint, {-5.9f, 0.035f}, {-5.3f, 0.035f}, up, 0, 1, LAMP_EVERY);
  }
  // Earth banks from the road down to the ground, so hills are not floating in the air.
  for (const float side : {-1.0f, 1.0f}) {
    points.clear();
    for (const Slice& s : slices) {
      const float foot = side * (8.5f + std::min(11.0f, 1.3f * (s.y - floor)));
      const Vec low = {s.x + foot * s.cos, floor, s.z + foot * s.sin},
                high = {s.x + side * 8 * s.cos, s.y - 0.02f, s.z + side * 8 * s.sin};
      points.push_back({side < 0 ? low : high, up});
      points.push_back({side < 0 ? high : low, up});
    }
    g.strip(Layer::World, Blend::Solid, groundLook, points);
  }

  std::vector<Copy> copies;
  for (const Repeated& o : objects) {
    copies.clear();
    for (const Slice& s : slices) {
      if (s.number % o.every != 0) continue;
      Move m = facing(s.tilt, -s.angle, 0);
      for (const float x : o.xs) {
        m.at = {s.x + x * s.cos, s.y + o.y, s.z + x * s.sin};
        copies.push_back(m);
      }
    }
    g.draw(Layer::World, Blend::Solid, o.shape, o.look, copies);
  }

  // The road repeats: use the copy of each sign that is closest to the bike.
  const auto near = [&](double at) { return at + lapLength() * std::round((distance - at) / lapLength()); };
  std::vector<Copy> posts, boards[2];
  Move m;
  for (const ArrowBoard& b : signs.boards) {
    if (!place(m, near(b.at), -b.side * BEHIND_RAIL, 1.75)) continue;
    boards[b.side > 0].push_back(m * turnY(float(b.side * b.turn)));  // towards the riders who arrive
    if (place(m, near(b.at), -b.side * (BEHIND_RAIL + 0.05), 0.7)) posts.push_back(m);
  }
  for (int i = 0; i < 2; i++) g.draw(Layer::World, Blend::Solid, arrowShape, arrows[i], boards[i]);
  // One on each side of the road, so a truck cannot hide it.
  for (const Plate& p : plates)
    for (const double side : {-1.0, 1.0}) {
      if (!place(m, near(p.at), side * BEHIND_RAIL, 2.9)) continue;
      g.draw(Layer::World, Blend::Solid, plateShape, p.look, m);
      if (place(m, near(p.at), side * BEHIND_RAIL, 1)) posts.push_back(m);
    }
  g.draw(Layer::World, Blend::Solid, post, metal, posts);
}
