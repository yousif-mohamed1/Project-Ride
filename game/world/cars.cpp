#include "world/cars.hpp"

#include "native/road.hpp"
#include "render/models.hpp"
#include "render/pictures.hpp"
#include "world/car_shapes.hpp"

void Cars::build(Graphics& g, const Motorcycle& bike) {
  const auto bright = [&](unsigned color, float strength) {
    Look l;
    l.plain = 1;
    l.color = light(color) * strength;
    return g.addLook(l);
  };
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

  static const char* const NAMES[] = {"saloon", "estate", "family", "van", "truck"};
  static const float SIZES[][3] = {
      {0.72f, 0.86f, 2.25f}, {0.74f, 0.88f, 2.25f}, {0.76f, 0.98f, 2.2f}, {0.9f, 1.3f, 2.72f}, {1.1f, 0.98f, 6.5f}};
  const Model model = loadModel("cars");
  std::vector<int> looks;
  for (const auto& m : model.materials) {
    looks.push_back(g.addLook(lookOf(m)));
    for (const auto& [name, place] :
         {std::pair<const char*, int*>{"paint", &paint}, {"curtain", &curtain}, {"front", &front}, {"tail", &tail}})
      if (m.name == name) *place = looks.back();
  }
  for (int i = 0; i < int(std::size(NAMES)); i++) {
    Kind k = {{}, SIZES[i][0], SIZES[i][1], SIZES[i][2]};
    for (const auto& p : model.pieces)
      if (p.thing == NAMES[i]) k.pieces.push_back({g.addShape(p.shape), looks[size_t(p.material)]});
    (i < 3 ? cars : i == 3 ? vans : trucks).push_back(k);
  }

  // More of them, built in code.
  const auto look = [&](unsigned color, float roughness, float metalness) {
    Look l;
    l.color = light(color);
    l.roughness = roughness;
    l.metalness = metalness;
    l.mirror = 0.55f;
    return g.addLook(l);
  };
  dark = look(0x0b0d10, 0.25f, 0.2f);
  const int glass = look(0x0c1116, 0.07f, 0.1f), pale = look(0xaab0b8, 0.45f, 0.3f),
            spinning = look(0x4a4e54, 0.4f, 0.5f);
  const auto add = [&](const CarShape& c) {
    Kind k = {{}, c.signals, c.tailY, c.half};
    Shape rims;  // always the ones of a fast car
    for (const float axle : c.axles) {
      rims.add(Shape(c.fastRim).moved(moveTo({c.track, c.wheel, -axle})));
      rims.add(mirrored(c.fastRim).moved(moveTo({-c.track, c.wheel, -axle})));
    }
    const std::pair<const Shape*, int> parts[] = {{&c.paint, paint}, {&c.dark, dark},   {&c.glass, glass},
                                                  {&c.pale, pale},   {&rims, spinning}, {&c.front, front},
                                                  {&c.tail, tail}};
    for (const auto& [shape, its] : parts) k.pieces.push_back({g.addShape(*shape), its});
    return k;
  };
  for (int i = 0; i < CAR_STYLES; i++) cars.push_back(add(carShape(CarStyle(i))));
  vans.push_back(add(vanShape()));
  trucks.push_back(add(truckShape()));

  const FarBike f = farBike();
  far = {g.addShape(f.paint), g.addShape(f.dark), g.addShape(f.rider), g.addShape(f.front), g.addShape(f.tail)};
  for (int i = 0; i < 3; i++) riders[i].ride(bike, i);
}

void Cars::draw(Graphics& g, const View& view, const Highway& road, bool day, float dt) {
  static const Color PAINTS[] = {light(0xd8dce2), light(0x14171c), light(0x6d747e), light(0x9aa1ab),
                                 light(0x20365c), light(0x7c1518), light(0xe9ebee), light(0x2c4a3a)};
  time += dt;
  // In daylight the lamps need more strength to stand out.
  g.looks[size_t(tail)].color = light(0xff1208) * (day ? 1.7f : 1.3f);
  g.looks[size_t(brake)].color = light(0xff1408) * (day ? 5.0f : 7.0f);
  const bool blink = std::fmod(time, 0.7f) < 0.38f;
  All all;
  rays = g.rays;
  std::vector<Copy> shadows, beams;
  lights.clear();
  // look: 0..1, picks one of the shapes and its paint.
  const auto show = [&](double kind, float look, const Move& at, bool braking, float drift, float length,
                        float width) -> const Kind& {
    const auto& some = kind == vehicle::VAN ? vans : kind == vehicle::TRUCK ? trucks : cars;
    const Kind& car = some[size_t(look * 64) % some.size()];
    const Color color = PAINTS[int(look * 8) & 7];
    for (const auto& p : car.pieces) {
      const bool colored = p.look == paint || (p.look == curtain && int(look * 16) % 2);
      all[{p.shape, p.look == tail && braking ? brake : p.look}].emplace_back(at, colored ? color : Color{}, drift);
    }
    if (!g.rays) shadows.emplace_back(at * moveTo({0, 0.04f, 0}) * stretch({width * 1.5f, 1, length * 1.25f}));
    return car;
  };
  const auto headlight = [&](const Move& at, float half) {
    if (!g.rays) {
      beams.emplace_back(at * moveTo({0, 0.05f, -half - 8}) * stretch({6, 1, 18}));
      return;
    }
    Lamp l;
    l.at = at({0, 0.68f, -half - 0.1f});
    l.along = normalize(at.turn({0, -0.09f, -1}));
    l.color = light(0xfff0dc) * 90;
    l.range = 90;
    l.decay = 1.7f;
    l.size = 0.3f;
    l.close = 8;
    l.wide = std::cos(0.5f);
    l.narrow = std::cos(0.12f);
    lights.push_back(l);
  };
  for (int i = 0; i < int(view.traffic->count); i++) {
    const Car& car = view.traffic->cars[i];
    Move at;
    if (!road.place(at, car.distance - car.speed * view.behind, car.x)) continue;
    // Moving over, it points a little that way.
    at = at * turnY(-std::clamp(float((laneX(car.lane) - car.x) * 0.05), -0.05f, 0.05f));
    // The blur needs to know what moves along with us: how much slower or faster it goes than the bike.
    const float drift = std::min(1.0f, float(std::abs(1 - car.speed / std::max(view.speed, 1.0))));
    const bool braking = car.acceleration < -0.6 || car.speed < 0.3;
    if (car.kind == vehicle::MOTORCYCLE) {
      drawRider(i, car, at, drift, day, blink, dt, view, all);
      continue;
    }
    const Kind& kind = show(car.kind, float(car.look), at, braking, drift, float(car.length), float(car.width));
    if (car.signal != signal_to::NOBODY && blink) {
      for (const float side : {-1.0f, 1.0f}) {
        if (car.signal != signal_to::BOTH_SIDES && float(car.signal) != side) continue;
        for (const float z : {-kind.half + 0.12f, kind.half - 0.02f})
          all[{signalShape, signal}].emplace_back(at * moveTo({side * kind.signals, kind.tailY, z}), Color{}, drift);
      }
    }
    if (!day) headlight(at, kind.half);
    if (!g.rays) continue;
    Lamp l;  // a red glow behind
    l.at = at({0, kind.tailY, kind.half + 0.15f});
    l.along = normalize(at.turn({0, -0.2f, 1}));
    l.color = light(0xff1208) * (braking ? 9.0f : 2.0f);
    l.range = 14;
    l.size = 0.5f;
    l.wide = 0;
    l.narrow = 0.7f;
    lights.push_back(l);
  }

  // The other side: every lane is an endless row of cars that drives against us.
  static const struct {
    double speed, gap;  // m/s, m
  } ROWS[] = {{47, 210}, {39, 140}, {32, 120}, {24, 95}};
  int lit = 0;
  for (int lane = 0; lane < LANES && view.traffic->count > 0; lane++) {
    const auto& row = ROWS[lane];
    const double gap = row.gap * 20 / std::max(view.traffic->count, 8.0), moved = row.speed * time;
    for (long n = long(std::floor((view.distance - 130 + moved) / gap)); double(n) * gap - moved < view.distance + 590;
         n++) {
      const float look = chance(n, 500 + lane, 1);
      if (chance(n, 500 + lane, 2) < 0.25f) continue;  // a hole in the row
      const double kind = lane == 3 && chance(n, 500 + lane, 3) < 0.55f ? vehicle::TRUCK
                          : chance(n, 500 + lane, 3) > 0.88f            ? vehicle::VAN
                                                                        : vehicle::CAR;
      Move at;
      // Their fast lane is beside the middle too, so it is the one nearest to us.
      const double along = (double(n) + 0.35 * chance(n, 500 + lane, 4)) * gap - moved;
      if (!road.place(at, along, place::OTHER - laneX(lane))) continue;
      at = at * turnY(3.14159265f);
      const float drift = std::min(2.0f, float(1 + row.speed / std::max(view.speed, 10.0)));
      const float half = kind == vehicle::TRUCK ? 6.5f : 2.3f;
      show(kind, look, at, false, drift, 2 * half, 1.9f);
      if (!day && along > view.distance && lit++ < 6) headlight(at, half);
    }
  }
  for (const auto& [what, copies] : all) g.draw(Layer::World, Blend::Solid, what.first, what.second, copies);
  g.draw(Layer::World, Blend::Glass, spot, shadow, shadows);
  g.draw(Layer::World, Blend::Added, spot, beam, beams);
}

// Another rider: the same bikes as in the garage, but without a dashboard. Far away a simple shape is enough.
void Cars::drawRider(int i, const Car& car, const Move& at, float drift, bool day, bool blink, float dt,
                     const View& view, All& all) {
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
