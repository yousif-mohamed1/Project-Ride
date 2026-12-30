#include "world/garage.hpp"

#include "world/bodies.hpp"
#include "render/pictures.hpp"

static const float PI = 3.14159265f;
static const float WIDE = 5.2f, LONG = 5.6f, HIGH = 3.3f;  // m from the middle to the walls, and the ceiling
static const Vec LAMPS[] = {{-2.1f, HIGH - 0.12f, -1.6f},
                            {2.1f, HIGH - 0.12f, -1.6f},
                            {0, HIGH - 0.12f, 0.2f},
                            {-2.1f, HIGH - 0.12f, 2},
                            {2.1f, HIGH - 0.12f, 2}};

void Garage::build(Graphics& g) {
  const auto look = [&](unsigned color, float roughness, float metalness = 0, float coat = 0) {
    Look l;
    l.color = light(color);
    l.roughness = roughness;
    l.metalness = metalness;
    l.coat = coat;
    l.mirror = 0.2f;
    l.fog = 0;
    return g.addLook(l);
  };
  const auto shining = [&](unsigned color, float strength) {
    Look l;
    l.plain = 1;
    l.color = light(color) * strength;
    l.fog = 0;
    return g.addLook(l);
  };
  const auto add = [&](const Shape& shape, int look, std::vector<Copy> copies = {Copy{}}) {
    things.push_back({g.addShape(shape), look, std::move(copies)});
  };

  // The floor: polished concrete under clear lacquer, so it mirrors the bike.
  Shape floor = floorPlane(2 * WIDE, 2 * LONG);
  for (Vertex& p : floor.points) {
    p.u = p.at.x / 2.6f + 0.5f;
    p.v = p.at.z / 2.6f;
  }
  const Picture concrete = concretePicture();
  Look ground;
  ground.picture = g.addPicture(concrete.width, concrete.height, concrete.pixels.data(), true);
  ground.roughness = 0.6f;
  ground.coat = 1;
  ground.road = 2;
  ground.fog = 0;
  ground.mirror = 0.2f;
  add(floor, g.addLook(ground));

  const int wall = look(0x5a5e66, 0.8f), dark = look(0x2a2d33, 0.6f), cabinet = look(0x8c1218, 0.35f, 0.2f, 1),
            steel = look(0x9a9da2, 0.45f, 0.8f), black = look(0x0c0d0f, 0.5f);
  add(box({2 * WIDE, HIGH, 0.2f}), wall, {moveTo({0, HIGH / 2, -LONG - 0.1f}), moveTo({0, HIGH / 2, LONG + 0.1f})});
  add(box({0.2f, HIGH, 2 * LONG}), wall, {moveTo({-WIDE - 0.1f, HIGH / 2, 0}), moveTo({WIDE + 0.1f, HIGH / 2, 0})});
  add(box({2 * WIDE, 0.2f, 2 * LONG}), dark, {moveTo({0, HIGH + 0.1f, 0})});
  // Dark panels with gaps between them on three walls, and a line of light above them.
  std::vector<Copy> panels, lines;
  for (int i = 0; i < 7; i++) {
    const float at = -4.5f + 1.5f * float(i);
    panels.push_back(moveTo({at, 1.15f, LONG - 0.02f}));
    for (const float side : {-1.0f, 1.0f}) panels.push_back(moveTo({side * (WIDE - 0.02f), 1.15f, at}) * turnY(PI / 2));
  }
  add(box({1.46f, 2.1f, 0.05f}), dark, panels);
  const int amber = shining(0xffa030, 3.5f);
  add(box({2 * WIDE, 0.025f, 0.03f}), amber, {moveTo({0, 2.26f, LONG - 0.03f})});
  add(box({0.03f, 0.025f, 2 * LONG}), amber, {moveTo({-WIDE + 0.03f, 2.26f, 0}), moveTo({WIDE - 0.03f, 2.26f, 0})});
  // The roller door in front of the bike.
  std::vector<Copy> ribs;
  for (int i = 0; i < 26; i++) ribs.push_back(moveTo({0, 0.055f + 0.107f * float(i), -LONG + 0.02f}));
  add(box({4.4f, 0.096f, 0.05f}), steel, ribs);
  add(box({0.14f, 2.9f, 0.14f}), black,
      {moveTo({-2.27f, 1.45f, -LONG + 0.05f}), moveTo({2.27f, 1.45f, -LONG + 0.05f})});
  add(box({4.68f, 0.2f, 0.2f}), black, {moveTo({0, 2.9f, -LONG + 0.08f})});

  // Six tubes make a ring of light on the ceiling, and the paint mirrors all five rings.
  std::vector<Copy> tubes;
  for (const Vec& lamp : LAMPS)
    for (int i = 0; i < 6; i++)
      tubes.push_back(moveTo(lamp + Vec{0, 0.06f, 0}) * turnY(PI / 3 * float(i)) * moveTo({0, 0, 0.72f}));
  add(box({0.8f, 0.03f, 0.035f}), shining(0xf2f6ff, 9), tubes);

  // A tool cabinet with drawers, a workbench, and a rack of tyres.
  const Vec tools = {-3.1f, 0, LONG - 0.36f};
  add(box({1.5f, 0.92f, 0.55f}), cabinet, {moveTo(tools + Vec{0, 0.56f, 0})});
  add(box({1.56f, 0.04f, 0.6f}), black, {moveTo(tools + Vec{0, 1.04f, 0})});
  std::vector<Copy> handles, gaps, wheels;
  for (int row = 0; row < 5; row++)
    for (const float x : {-0.37f, 0.37f}) {
      handles.push_back(moveTo(tools + Vec{x, 0.24f + 0.17f * float(row), -0.285f}));
      gaps.push_back(moveTo(tools + Vec{x, 0.155f + 0.17f * float(row), -0.274f}));
    }
  add(box({0.5f, 0.018f, 0.025f}), steel, handles);
  add(box({0.72f, 0.008f, 0.006f}), black, gaps);
  for (const float x : {-0.62f, 0.62f})
    for (const float z : {-0.2f, 0.2f}) wheels.push_back(moveTo(tools + Vec{x, 0.05f, z}));
  add(turned({{0.05f, -0.02f}, {0.05f, 0.02f}, {0.01f, 0.02f}, {0.01f, -0.02f}}, 20), black, wheels);
  const Vec bench = {2.6f, 0, LONG - 0.42f};
  add(box({2.6f, 0.06f, 0.7f}), look(0x7a5a38, 0.5f), {moveTo(bench + Vec{0, 0.9f, 0})});
  std::vector<Copy> legs;
  for (const float x : {-1.22f, 1.22f})
    for (const float z : {-0.28f, 0.28f}) legs.push_back(moveTo(bench + Vec{x, 0.435f, z}));
  add(box({0.07f, 0.87f, 0.07f}), steel, legs);
  add(box({0.42f, 0.24f, 0.26f}), cabinet, {moveTo(bench + Vec{-0.8f, 1.05f, 0})});
  add(cylinder(0.05f, 0.05f, 0.2f, 24), steel,
      {moveTo(bench + Vec{0.35f, 1.03f, 0.1f}), moveTo(bench + Vec{0.5f, 1.03f, 0.05f}),
       moveTo(bench + Vec{0.65f, 1.03f, 0.12f})});
  const Picture tread = treadPicture(false, 0);
  Look rubber;
  rubber.picture = g.addPicture(tread.width, tread.height, tread.pixels.data(), true);
  rubber.roughness = 0.8f;
  rubber.fog = 0;
  std::vector<Side> tyre;
  for (int i = 0; i <= 16; i++)
    tyre.push_back(
        {0.24f + 0.095f * std::cos(1.4f * (float(i) / 8 - 1)), 0.095f * std::sin(1.4f * (float(i) / 8 - 1))});
  tyre.push_back({0.22f, 0.078f});
  tyre.push_back({0.22f, -0.078f});
  std::vector<Copy> stack;
  for (int i = 0; i < 4; i++)
    stack.push_back(moveTo({WIDE - 0.55f, 0.1f + 0.193f * float(i), -3.4f + 0.02f * float(i % 2)}) * turnZ(PI / 2));
  for (int i = 0; i < 3; i++) stack.push_back(moveTo({WIDE - 0.55f, 0.1f + 0.193f * float(i), -2.6f}) * turnZ(PI / 2));
  add(turned(tyre, 72, TREAD_WIDE, TREAD_BLOCKS), g.addLook(rubber), stack);

  // A ring of light in the floor around the bike, and the stand that holds up its back wheel.
  add(turned({{1.56f, 0.001f}, {1.56f, 0.006f}, {1.53f, 0.006f}, {1.53f, 0.001f}}, 96).moved(turnZ(PI / 2)),
      shining(0xffb02e, 2.2f));
  Shape stand;
  for (const float side : {-1.0f, 1.0f}) {
    const float x = side * 0.19f;
    stand.add(tube({{x, 0.30f, HALF_WHEELBASE},
                    {x * 1.05f, 0.06f, HALF_WHEELBASE + 0.05f},
                    {x * 1.05f, 0.05f, HALF_WHEELBASE + 0.18f}},
                   {0.015f, 0.015f, 0.015f}, 12));
    stand.add(tube({{x * 1.05f, 0.05f, HALF_WHEELBASE + 0.14f},
                    {x * 1.0f, 0.10f, HALF_WHEELBASE + 0.42f},
                    {x * 0.6f, 0.13f, HALF_WHEELBASE + 0.5f},
                    {0, 0.135f, HALF_WHEELBASE + 0.52f}},
                   {0.015f, 0.015f, 0.015f, 0.015f}, 12));
    stand.add(tube({{x - side * 0.04f, 0.305f, HALF_WHEELBASE}, {x + side * 0.02f, 0.305f, HALF_WHEELBASE}},
                   {0.02f, 0.02f}, 14));
  }
  add(stand, cabinet);
  add(turned({{0.045f, -0.015f}, {0.045f, 0.015f}, {0.01f, 0.015f}, {0.01f, -0.015f}}, 20), black,
      {moveTo({-0.225f, 0.045f, HALF_WHEELBASE + 0.06f}), moveTo({0.225f, 0.045f, HALF_WHEELBASE + 0.06f})});
}

void Garage::draw(Graphics& g) const {
  for (const Thing& t : things) g.draw(Layer::World, Blend::Solid, t.shape, t.look, t.copies);
}

void Garage::look(Scenery& s, float time, float turned) const {
  // The bike stands on the right, because the menu is on the left.
  const float around = 2.2f + 0.3f * std::sin(0.13f * time) + turned, far = 3.7f;
  const Vec bike = {0, 0.56f, 0.02f},
            from = {std::sin(around) * far, 1.15f + 0.12f * std::sin(0.09f * time), std::cos(around) * far};
  const Vec right = normalize(cross({0, 1, 0}, from - bike));
  const Vec aim = bike - right * 0.66f, at = from - right * 0.3f, back = normalize(at - aim),
            across = normalize(cross({0, 1, 0}, back));
  s.camera.place = {across, cross(back, across), back, at};
  s.camera.angle = 36;
  s.fog = {0, 0, 0};
  s.overhead = {0, 0, 0};
  s.fogDensity = 0;
  s.sky = light(0x8f97a8) * 0.8f;
  s.ground = light(0x6a6864) * 0.6f;
  s.glare = 0.35f;
  // Three lamps do the work of the five rings, because every lamp costs rays.
  for (const Vec& place : {Vec{-2.2f, 0, -0.9f}, Vec{2.2f, 0, -0.9f}, Vec{0, 0, 2.2f}}) {
    Lamp lamp;
    lamp.at = place + Vec{0, HIGH - 0.15f, 0};
    lamp.range = 14;
    lamp.size = 0.22f;
    lamp.color = light(0xf2f6ff) * 27;
    s.add(lamp);
  }
}
