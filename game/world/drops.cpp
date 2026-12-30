#include "world/drops.hpp"

static const Vec BOX = {26, 9, 34};  // metres around the camera
static const float FALL = 9;         // m/s
static const float LIFE = 0.45f;     // seconds a spark glows

void Drops::build(Graphics& g) {
  for (int i = 0; i < 1400; i++)
    rain.push_back({(chance() - 0.5f) * BOX.x, chance() * BOX.y, (chance() - 0.5f) * BOX.z});
  sparks.resize(260);
  Look look;
  look.plain = look.line = 1;
  look.fog = 0;
  sparkLook = g.addLook(look);
  look.opacity = 0.3f;
  rainLook = g.addLook(look);
  g.looks[size_t(rainLook)].color = light(0xa9bddb);
}

// The faster you ride, the longer and flatter the drops look, because they fall down while the
// world rushes past.
void Drops::drawRain(Graphics& g, Vec eye, float vx, float vz, float dt) {
  const float shutter = 1.0f / 70;  // how long each drop smears
  const auto wrap = [](float value, float size) { return value - size * std::floor(value / size + 0.5f); };
  std::vector<Vertex> lines;
  for (Vec& drop : rain) {
    drop = {wrap(drop.x - vx * dt, BOX.x), drop.y - FALL * dt, wrap(drop.z - vz * dt, BOX.z)};
    if (drop.y < 0) drop.y += BOX.y;
    const Vec at = {eye.x + drop.x, drop.y, eye.z + drop.z};
    lines.push_back({at, {1, 1, 1}});
    lines.push_back({at + Vec{vx, FALL, vz} * shutter, {1, 1, 1}});
  }
  g.lines(Layer::Bike, Blend::Glass, rainLook, lines);
}

void Drops::spark(Vec from, float vx, float vz, float dt) {
  const float speed = std::hypot(vx, vz);
  if (speed < 4) return;
  for (waiting += std::min(speed * 9, 420.0f) * dt; waiting >= 1; waiting--) {
    Spark& s = sparks[next];
    next = (next + 1) % sparks.size();
    const float keeps = 0.35f + 0.5f * chance();
    s = {LIFE * (0.4f + 0.6f * chance()),
         from,
         {vx * keeps + 3 * (chance() - 0.5f), 1 + 2.5f * chance(), vz * keeps + 3 * (chance() - 0.5f)}};
  }
}

// The world is drawn around the bike, so everything lying on the road moves back at (vx, vz).
void Drops::drawSparks(Graphics& g, float vx, float vz, float dt) {
  std::vector<Vertex> lines;
  const Vec ride = {vx, 0, vz};
  for (Spark& s : sparks) {
    if (s.left <= 0) continue;
    s.left -= dt;
    s.speed.y -= 9.81f * dt;
    s.at += (s.speed - ride) * dt;
    if (s.at.y < 0.02f) {
      s.at.y = 0.02f;
      s.speed.y *= -0.4f;
    }
    const float heat = 4 * std::max(0.0f, s.left / LIFE);
    lines.push_back({s.at, {heat, 0.62f * heat, 0.25f * heat}});
    lines.push_back({s.at - (s.speed - ride) * (1.0f / 60), {0.4f * heat, 0.12f * heat, 0}});
  }
  if (!lines.empty()) g.lines(Layer::Bike, Blend::Added, sparkLook, lines);
}
