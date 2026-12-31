#include "world/cars.hpp"

#include "native/road.hpp"
#include "render/pictures.hpp"
#include "world/car_shapes.hpp"

void Cars::build(Graphics& g, const Motorcycle& bike) {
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
  glass = look(0x0c1116, 0.07f, 0.1f);
  pale = look(0xaab0b8, 0.45f, 0.3f);
  spinning = look(0x4a4e54, 0.4f, 0.5f);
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

  const auto add = [&](const CarShape& c) {
    Kind k;
    k.paint = g.addShape(c.paint);
    k.dark = g.addShape(c.dark);
    k.glass = g.addShape(c.glass);
    k.pale = g.addShape(c.pale);
    k.front = g.addShape(c.front);
    k.tail = g.addShape(c.tail);
    k.brake = g.addShape(Shape(c.tail).moved(moveTo({0, 0, 0.012f})));
    k.rims[0][0] = g.addShape(mirrored(c.rim));
    k.rims[0][1] = g.addShape(mirrored(c.fastRim));
    k.rims[1][0] = g.addShape(c.rim);
    k.rims[1][1] = g.addShape(c.fastRim);
    k.axles = c.axles;
    k.track = c.track, k.wheel = c.wheel;
    k.signals = c.signals, k.tailY = c.tailY, k.tailZ = c.tailZ, k.frontY = c.frontY, k.half = c.half;
    return k;
  };
  for (int i = 0; i < CAR_STYLES; i++) cars[i] = add(carShape(CarStyle(i)));
  van = add(vanShape());
  truck = add(truckShape());

  const FarBike f = farBike();
  far = {g.addShape(f.paint), g.addShape(f.dark), g.addShape(f.rider), g.addShape(f.front), g.addShape(f.tail)};
  for (int i = 0; i < 3; i++) riders[i].ride(g, bike, i);
}

void Cars::draw(Graphics& g, const View& view, const Highway& road, bool day, float dt) {
  static const Color PAINTS[] = {light(0xd8dce2), light(0x14171c), light(0x6d747e), light(0x9aa1ab),
                                 light(0x20365c), light(0x7c1518), light(0xe9ebee), light(0x2c4a3a)};
  time += dt;
  const bool blink = std::fmod(time, 0.7f) < 0.38f;
  std::map<std::pair<int, int>, std::vector<Copy>> all;  // copies of each shape and look
  std::vector<Copy> shadows, beams;
  lights.clear();
  rays = g.rays;
  g.looks[size_t(tail)].color = light(0xff1208) * (day ? 2.6f : 1.3f);
  for (int i = 0; i < int(view.traffic->count); i++) {
    const Car& car = view.traffic->cars[i];
    Move at;
    if (!road.place(at, car.distance - car.speed * view.behind, car.x)) continue;
    // Moving over, it points a little that way.
    at = at * turnY(-std::clamp(float((laneX(car.lane) - car.x) * 0.05), -0.05f, 0.05f));
    // The blur needs to know what moves along with us: how much slower or faster it goes than the bike.
    const float drift = std::min(1.0f, float(std::abs(1 - car.speed / std::max(view.speed, 1.0))));
    const auto put = [&](int shape, int look, const Move& where, Color color = {}) {
      if (shape >= 0) all[{shape, look}].emplace_back(where, color, drift);
    };
    const bool braking = car.acceleration < -0.6 || car.speed < 0.3;
    if (car.kind == vehicle::MOTORCYCLE) {
      drawRider(i, car, at, drift, day, blink, dt, view, all);
      continue;
    }
    const Kind& kind = car.kind == vehicle::TRUCK ? truck
                       : car.kind == vehicle::VAN ? van
                                                  : cars[int(car.look * 64) % CAR_STYLES];
    put(kind.paint, paint, at, PAINTS[int(car.look * 8) & 7]);
    put(kind.dark, dark, at);
    put(kind.glass, glass, at);
    put(kind.pale, pale, at);
    const bool fast = car.speed > 7;
    const float turned = -float(std::fmod((car.distance - car.speed * view.behind) / kind.wheel, 6.283185307));
    for (const float axle : kind.axles)
      for (int side = 0; side < 2; side++)
        put(kind.rims[side][fast], fast ? spinning : pale,
            at * moveTo({side ? kind.track : -kind.track, kind.wheel, -axle}) * turnX(turned));
    put(kind.front, front, at);
    put(kind.tail, tail, at);
    if (braking) put(kind.brake, brake, at);
    if (car.signal != signal_to::NOBODY && blink) {
      for (const float side : {-1.0f, 1.0f}) {
        if (car.signal != signal_to::BOTH_SIDES && float(car.signal) != side) continue;
        put(signalShape, signal, at * moveTo({side * kind.signals, kind.frontY, -kind.half + 0.20f}));
        put(signalShape, signal, at * moveTo({side * kind.signals, kind.tailY, kind.tailZ}));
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

// Another rider: the same bikes as in the garage, but without a dashboard. Far away a simple shape is enough.
void Cars::drawRider(int i, const Car& car, const Move& at, float drift, bool day, bool blink, float dt,
                     const View& view, std::map<std::pair<int, int>, std::vector<Copy>>& all) {
  static const Color PAINTS[] = {light(0xb3161c), light(0x1b3f8f), light(0x1c1f24), light(0xe4e7ea),
                                 light(0x1f6b34), light(0xd05a10), light(0x7d838b), light(0xd2b012)};
  static const Color CLOTHES[] = {light(0x24272d), light(0x3b3f47), light(0x2a3346), light(0x4a3a2c)};
  static const Color HELMETS[] = {light(0xe9ecf1), light(0x15171a), light(0xa8161b), light(0x2f5fae), light(0xc9b21c)};
  const int look = int(car.look * 4096);
  const Color color = PAINTS[look % 8], cloth = CLOTHES[look / 8 % 4], helmet = HELMETS[look / 32 % 5];
  // It leans into bends and to move over. Hit from behind it falls on its side.
  Tilt& t = tilts[i];
  if (std::abs(car.distance - t.distance) > 30) t = {};
  t.distance = car.distance;
  const float over = float(std::clamp(1.6 * (laneX(car.lane) - car.x), -1.5, 1.5)),
              pushed = car.speed > 3 ? (over - t.over) / 0.35f : 0;
  t.over += (over - t.over) * (1 - std::exp(-dt / 0.35f));
  const bool hit = car.signal == signal_to::BOTH_SIDES;
  const float lean = hit ? (i & 1 ? 1.45f : -1.45f)
                         : std::atan(float(car.speed * car.speed * roadCurvature(car.distance) + pushed) / 9.81f);
  t.lean += (lean - t.lean) * (1 - std::exp(-dt * (hit ? 5.0f : 6.0f)));

  const bool braking = car.acceleration < -0.6 || car.speed < 0.3;
  const auto put = [&](int shape, int look, const Move& where, Color c = {}) {
    all[{shape, look}].emplace_back(where, c, drift);
  };
  const int red = braking ? brake : tail;
  if (length(at.at) > 75) {
    const Move leaned = at * turnZ(-t.lean);
    put(far.paint, paint, leaned, color);
    put(far.dark, dark, leaned);
    put(far.rider, paint, leaned, cloth);
    put(far.front, front, leaned);
    put(far.tail, red, leaned);
  } else {
    riders[look / 160 % 3].other(at, t.lean, float(car.speed), car.distance - car.speed * view.behind, color, cloth,
                                 helmet, {paint, front, red}, put);
  }
  if (car.signal != signal_to::NOBODY && blink)
    for (const float side : {-1.0f, 1.0f})
      if (hit || float(car.signal) == side)
        for (const float z : {-0.62f, 0.86f})
          put(signalShape, signal,
              at * turnZ(-t.lean) * moveTo({side * 0.22f, 0.84f, z}) * stretch({0.5f, 0.35f, 0.5f}));
  if (!rays || hit) return;
  Lamp l;
  l.at = at({0, 0.9f, -1});
  l.along = normalize(at.turn({0, -0.09f, -1}));
  l.color = light(0xfff0dc) * 60;
  l.range = 70;
  l.decay = 1.7f;
  l.size = 0.1f;
  l.close = 8;
  l.wide = std::cos(0.45f);
  l.narrow = std::cos(0.1f);
  if (!day) lights.push_back(l);
}
