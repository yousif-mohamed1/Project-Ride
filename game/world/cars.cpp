#include "world/cars.hpp"

#include "render/pictures.hpp"

#include <map>

static Shape pair(Vec size, float x, float y, float z) { return box(size, {-x, y, z}).add(box(size, {x, y, z})); }
static Shape wheels(float track, float radius, const std::vector<float>& places) {
  Shape all;
  for (const float z : places)
    for (const float side : {-1.0f, 1.0f}) {
      all.add(cylinder(radius, radius, 0.24f, 18).moved(moveTo({side * track, radius, -z}) * turnZ(3.14159265f / 2)));
    }
  return all;
}

// What every car has around its wheels: dark arches, tyres, and light rims with five spokes.
static Shape arches(float half, float radius, const std::vector<float>& places) {
  Shape all;
  for (const float z : places)
    for (const float side : {-1.0f, 1.0f})
      all.add(cylinder(radius + 0.06f, radius + 0.06f, 0.02f, 28)
                  .moved(moveTo({side * half, radius + 0.02f, -z}) * turnZ(3.14159265f / 2)));
  return all;
}
static Shape rims(float half, float radius, const std::vector<float>& places) {
  Shape all;
  for (const float z : places)
    for (const float side : {-1.0f, 1.0f}) {
      const Move at = moveTo({side * half, radius, -z});
      const float r = radius * 0.7f;
      all.add(turned({{r, side * -0.02f}, {r, side * 0.01f}, {r * 0.88f, side * 0.01f}, {r * 0.88f, side * -0.02f}}, 28)
                  .moved(at));
      for (int i = 0; i < 5; i++)
        all.add(box({0.02f, r * 0.95f, 0.05f}, {0, r * 0.45f, 0}).moved(at * turnX(6.2831853f * float(i) / 5)));
    }
  return all;
}

void Cars::build(Graphics& g) {
  const auto look = [&](unsigned color, float roughness, float metalness) {
    Look l;
    l.color = light(color);
    l.roughness = roughness;
    l.metalness = metalness;
    l.mirror = 0.55f;
    l.coat = roughness < 0.33f;
    return g.addLook(l);
  };
  const auto bright = [&](unsigned color, float strength) {
    Look l;
    l.plain = 1;
    l.color = light(color) * strength;
    return g.addLook(l);
  };
  paint = look(0xffffff, 0.32f, 0.35f);
  dark = look(0x0b0d10, 0.25f, 0.2f);
  pale = look(0xaab0b8, 0.6f, 0);
  front = bright(0xeaf1ff, 5);
  tail = bright(0xff1208, 1.3f);
  brake = bright(0xff1408, 7);
  signal = bright(0xff8a10, 5);
  const Picture soft = softSpot(64, 2, 0.55f, 0.467f);
  Look flat;
  flat.plain = 1;
  flat.picture = g.addPicture(soft.width, soft.height, soft.pixels.data(), false);
  flat.opacity = 0.85f;
  shadow = g.addLook(flat);  // a dark patch under each car
  flat.opacity = 0.12f;
  flat.color = light(0xfff0dc);
  beam = g.addLook(flat);  // its headlights on the road
  spot = g.addShape(floorPlane(1, 1));
  signalShape = g.addShape(box({0.14f, 0.12f, 0.08f}));

  // front, back: half the length. z is backwards, so the front is at -z.
  const auto kind = [&](Shape painted, Shape darkPart, Shape palePart, Shape frontLights, Shape tailLights,
                        float signals, float tailY, float tailZ, float half) {
    const int f = g.addShape(frontLights), t = g.addShape(tailLights);
    const int b = g.addShape(tailLights.moved(moveTo({0, 0, 0.02f})));
    return Kind{g.addShape(painted),
                g.addShape(darkPart),
                palePart.points.empty() ? -1 : g.addShape(palePart),
                f,
                t,
                b,
                signals,
                tailY,
                tailZ,
                half};
  };
  // tall: how much higher the body and the roof of the second one are.
  const auto car = [&](float tall, float tail) {
    const std::vector<float> axles = {1.36f, -1.34f};
    const float roof = 1.42f + tall, belt = 0.92f + 0.45f * tall, wheel = 0.33f + 0.12f * tall;
    Shape body = loft({{-2.2f, 0.42f, belt - 0.12f, 0.74f, 0.7f},
                       {-2.12f, 0.33f, belt + 0.01f, 0.83f, 0.75f},
                       {-1.7f, 0.27f, belt + 0.03f, 0.89f, 0.75f},
                       {-0.6f, 0.24f, belt, 0.905f, 0.75f},
                       {0.7f, 0.24f, belt - 0.02f, 0.905f, 0.75f},
                       {1.5f, 0.26f, belt - 0.10f, 0.88f, 0.75f},
                       {2.05f, 0.31f, belt - 0.24f, 0.80f, 0.7f},
                       {2.2f, 0.4f, belt - 0.36f, 0.68f, 0.7f}},
                      36);
    body.add(loft({{-1.0f - tail, roof - 0.075f, roof - 0.03f, 0.54f, 0.6f},
                   {-0.5f, roof - 0.05f, roof + 0.015f, 0.585f, 0.6f},
                   {0.05f, roof - 0.075f, roof - 0.015f, 0.565f, 0.6f},
                   {0.22f, roof - 0.12f, roof - 0.075f, 0.545f, 0.6f}},
                  24));
    for (const float side : {-1.0f, 1.0f}) {  // the posts of the windows, and the mirrors
      body.add(tube({{side * 0.70f, belt - 0.03f, -1.12f}, {side * 0.56f, roof - 0.07f, -0.16f}}, {0.032f, 0.028f}, 8));
      body.add(tube({{side * 0.725f, belt, 0.42f}, {side * 0.60f, roof - 0.05f, 0.36f}}, {0.024f, 0.022f}, 8));
      body.add(
          tube({{side * 0.69f, belt, 1.42f + tail}, {side * 0.55f, roof - 0.06f, 0.96f + tail}}, {0.055f, 0.04f}, 8));
      body.add(ball(1, 14, 10).moved(moveTo({side * 0.95f, belt + 0.07f, -0.78f}) * stretch({0.11f, 0.065f, 0.06f})));
    }
    Shape glass = loft({{-1.62f - 0.6f * tail, belt - 0.04f, belt + 0.03f, 0.66f, 0.7f},
                        {-1.0f - tail, belt - 0.05f, roof - 0.05f, 0.66f, 0.55f},
                        {-0.5f, belt - 0.05f, roof - 0.012f, 0.70f, 0.55f},
                        {0.05f, belt - 0.05f, roof - 0.04f, 0.70f, 0.55f},
                        {0.3f, belt - 0.05f, roof - 0.13f, 0.69f, 0.55f},
                        {1.2f, belt - 0.12f, belt - 0.03f, 0.66f, 0.7f}},
                       28);
    glass.add(wheels(0.80f, wheel, axles)).add(arches(0.902f, wheel, axles));
    glass.add(box({1.36f, 0.17f, 0.05f}, {0, 0.42f, 2.17f})).add(box({1.2f, 0.16f, 0.05f}, {0, 0.46f, -2.17f}));
    Shape light = rims(0.918f, wheel, axles);
    light.add(box({0.5f, 0.11f, 0.02f}, {0, 0.60f, 2.215f}));  // number plate
    const float high = belt - 0.10f;
    Shape back = pair({0.40f, 0.085f, 0.05f}, 0.555f, high, 2.185f);
    back.add(pair({0.05f, 0.12f, 0.16f}, 0.765f, high, 2.10f)).add(box({0.8f, 0.022f, 0.04f}, {0, high, 2.195f}));
    return kind(body, glass, light, pair({0.32f, 0.085f, 0.06f}, 0.56f, belt - 0.33f, -2.14f), back, 0.80f, high, 2.17f,
                2.25f);
  };
  kinds[0] = car(0, 0);
  kinds[3] = car(0.27f, 0.75f);
  kinds[1] = kind(  // van
      slab(2,
           {{-2.65f, 0.35f},
            {2.6f, 0.33f},
            {2.68f, 0.75f},
            {2.3f, 1.05f},
            {1.5f, 2.0f},
            {1.2f, 2.12f},
            {-2.6f, 2.15f},
            {-2.68f, 0.6f}},
           0.08f, 2),
      slab(1.86f, {{2.24f, 1.12f}, {1.52f, 1.95f}, {1.3f, 1.95f}, {1.3f, 1.12f}}, 0.02f, 2)
          .add(box({2.03f, 0.55f, 0.8f}, {0, 1.6f, -0.85f}))
          .add(box({1.5f, 0.6f, 0.04f}, {0, 1.62f, 2.72f}))
          .add(wheels(0.92f, 0.35f, {1.7f, -1.6f})),
      {}, pair({0.3f, 0.2f, 0.06f}, 0.74f, 0.82f, -2.66f), pair({0.14f, 0.4f, 0.05f}, 0.88f, 1.05f, 2.71f), 0.95f,
      1.35f, 2.7f, 2.7f);
  kinds[2] = kind(  // truck
      slab(2.45f, {{4.1f, 0.6f}, {6.4f, 0.5f}, {6.5f, 1.4f}, {6.3f, 3.0f}, {4.1f, 3.1f}}, 0.08f, 2),
      slab(2.3f, {{6.52f, 1.6f}, {6.36f, 2.7f}, {6.2f, 2.7f}, {6.3f, 1.6f}}, 0.02f, 2)
          .add(box({2.2f, 0.35f, 10}, {0, 0.85f, 1.4f}))
          .add(wheels(1.05f, 0.5f, {5.3f, 2.6f, -3.4f, -4.6f, -5.8f})),
      box({2.5f, 2.75f, 9.9f}, {0, 2.45f, 1.5f}), pair({0.4f, 0.2f, 0.06f}, 0.9f, 0.85f, -6.5f),
      pair({0.4f, 0.16f, 0.06f}, 0.95f, 0.95f, 6.48f), 1.15f, 0.95f, 6.48f, 6.5f);
}

void Cars::draw(Graphics& g, const View& view, const Highway& road, bool day, float dt) {
  static const Color PAINTS[] = {light(0xd8dce2), light(0x14171c), light(0x6d747e), light(0x9aa1ab),
                                 light(0x20365c), light(0x7c1518), light(0xe9ebee), light(0x2c4a3a)};
  time += dt;
  const bool blink = std::fmod(time, 0.7f) < 0.38f;
  std::map<std::pair<int, int>, std::vector<Copy>> all;  // copies of each shape and look
  std::vector<Copy> shadows, beams;
  lights.clear();
  g.looks[size_t(tail)].color = light(0xff1208) * (day ? 2.6f : 1.3f);
  for (int i = 0; i < int(view.traffic->count); i++) {
    const Car& car = view.traffic->cars[i];
    Move at;
    if (!road.place(at, car.distance - car.speed * view.behind, car.x)) continue;
    // Moving over, it points a little that way.
    at = at * turnY(-std::clamp(float((laneX(car.lane) - car.x) * 0.05), -0.05f, 0.05f));
    const bool high = int(car.kind) == 0 && (int(car.look * 24) & 1);  // half of the cars
    const Kind& kind = kinds[high ? 3 : int(car.kind)];
    // The blur needs to know what moves along with us: how much slower or faster it goes than the bike.
    const float drift = std::min(1.0f, float(std::abs(1 - car.speed / std::max(view.speed, 1.0))));
    const auto put = [&](int shape, int look, const Move& where, Color color = {}) {
      if (shape >= 0) all[{shape, look}].emplace_back(where, color, drift);
    };
    put(kind.paint, paint, at, PAINTS[int(car.look * 8) & 7]);
    put(kind.dark, dark, at);
    put(kind.pale, pale, at);
    put(kind.front, front, at);
    put(kind.tail, tail, at);
    if (car.acceleration < -0.6 || car.speed < 0.3) put(kind.brake, brake, at);
    if (car.signal != signal_to::NOBODY && blink) {
      for (const float side : {-1.0f, 1.0f}) {
        if (car.signal != signal_to::BOTH_SIDES && float(car.signal) != side) continue;
        for (const float z : {-kind.half + 0.12f, kind.tailZ})
          put(signalShape, signal, at * moveTo({side * kind.signals, kind.tailY, z}));
      }
    }
    if (g.rays) {  // real headlights, and a red glow behind
      Lamp l;
      l.at = at({0, 0.68f, -kind.half - 0.1f});
      l.along = normalize(at.turn({0, -0.09f, -1}));
      l.color = light(0xfff0dc) * 90;
      l.range = 90;
      l.decay = 1.7f;
      l.size = 0.3f;
      l.close = 8;
      l.wide = std::cos(0.5f);
      l.narrow = std::cos(0.12f);
      if (!day) lights.push_back(l);
      const bool braking = car.acceleration < -0.6 || car.speed < 0.3;
      l = {};
      l.at = at({0, kind.tailY, kind.half + 0.15f});
      l.along = normalize(at.turn({0, -0.2f, 1}));
      l.color = light(0xff1208) * (braking ? 9.0f : 2.0f);
      l.range = 14;
      l.size = 0.5f;
      l.wide = 0;
      l.narrow = 0.7f;
      lights.push_back(l);
      continue;
    }
    shadows.emplace_back(at * moveTo({0, 0.04f, 0}) * stretch({float(car.width) * 1.5f, 1, float(car.length) * 1.25f}));
    if (!day) beams.emplace_back(at * moveTo({0, 0.05f, -kind.half - 8}) * stretch({6, 1, 18}));
  }
  for (const auto& [what, copies] : all) g.draw(Layer::World, Blend::Solid, what.first, what.second, copies);
  g.draw(Layer::World, Blend::Glass, spot, shadow, shadows);
  g.draw(Layer::World, Blend::Added, spot, beam, beams);
}
