#include "world/motorcycle.hpp"

#include "render/pictures.hpp"

static const float PI = 3.14159265f;
static const float TYRE_ROUNDNESS = (TYRE_ROUND[0] + TYRE_ROUND[1]) / 2;
static const float TYRE_SQUEEZE =
    0.007f;  // m a tyre is pressed flat under the weight. It touches the road over about 14 cm
static const float WHEELBASE = 2 * HALF_WHEELBASE;

static float limit(double value, float low, float high) { return std::clamp(float(value), low, high); }

void Motorcycle::build(Graphics& g) {
  const auto look = [&](unsigned color, float roughness, float metalness = 0, float coat = 0) {
    Look l;
    l.color = light(color);
    l.roughness = roughness;
    l.metalness = metalness;
    l.mirror = 0.55f;
    l.coat = coat;
    return g.addLook(l);
  };
  looks[PAINT] = look(0xc4161c, 0.28f, 0.35f, 1);
  looks[FRAME] = look(0x202327, 0.4f, 0.2f, 0.5f);
  looks[DARK] = look(0x15171a, 0.55f);
  looks[CARBON] = look(0x1a1c1f, 0.3f, 0, 1);
  looks[METAL] = look(0x85898f, 0.52f, 0.7f);
  looks[STEEL] = look(0xb9bcc0, 0.09f, 1);
  looks[PIPE] = look(0xa8957f, 0.09f, 1);  // titanium, coloured by the heat
  looks[GOLD] = look(0xb08a3c, 0.09f, 0.9f);
  looks[RUBBER] = look(0x17181a, 0.7f);
  looks[TREAD] = look(0xffffff, 0.8f);
  for (int slick = 0; slick < 2; slick++)
    for (int i = 0; i < 4; i++) {
      const Picture p = treadPicture(slick, float(i) / 3);
      treads[slick][i] = g.addPicture(p.width, p.height, p.pixels.data(), true);
    }
  looks[SILVER] = look(0xaeb4bc, 0.56f, 0.25f);
  looks[RED] = look(0xc80f16, 0.5f);
  looks[MIRROR] = look(0xd4d8dc, 0.055f, 1);
  g.looks[size_t(looks[MIRROR])].mirror = 1;
  looks[SPOKES] = look(0x15171a, 0.5f);
  ghost = look(0x15171a, 0.5f);
  dash.build(g);
  looks[GLASS] = look(0x223044, 0.08f);
  g.looks[size_t(looks[GLASS])].opacity = 0.35f;
  looks[TAIL] = look(0x400000, 1);
  Look bright;
  bright.plain = 1;
  bright.color = light(0xeaf2ff) * 8;
  looks[LAMP] = g.addLook(bright);
  // The rider.
  suit = look(0x2b303b, 0.55f);
  red = look(0xa8161b, 0.5f);
  black = look(0x101216, 0.5f);
  white = look(0xe9ecf1, 0.25f, 0, 1);
  torso = limb(g, suit, 0.155f, 0.175f, 0.8f);
  humpShape = g.addShape(ball(0.11f, 16, 12).moved(stretch({0.8f, 1.7f, 0.7f})));
  const Move helmet = stretch({0.92f, 1, 1.12f});
  shell = g.addShape(ball(0.14f, 24, 18).moved(helmet));
  visor = g.addShape(ball(0.142f, 24, 12, PI * 1.12f, PI * 0.76f, 1.15f, 0.65f).moved(helmet));
  bootShape = g.addShape(box({0.09f, 0.09f, 0.27f}));
  for (Half& s : sides) {
    s.upperArm = limb(g, suit, 0.07f, 0.05f);
    s.foreArm = limb(g, red, 0.052f, 0.042f);
    s.glove = limb(g, black, 0.045f, 0.045f);
    s.thigh = limb(g, suit, 0.095f, 0.07f);
    s.shin = limb(g, red, 0.068f, 0.05f);
  }
}

void Motorcycle::addModel(Graphics& g, const Body& body) {
  Model m;
  for (const auto& piece : body.pieces) m.pieces.push_back({piece.part, piece.finish, g.addShape(piece.shape)});
  m.wheels[0] = body.wheels[0];
  m.wheels[1] = body.wheels[1];
  m.dash = body.dash;
  models.push_back(m);
}

void Motorcycle::choose(Graphics& g, const BikeChoice& choice, double redline) {
  shown.redline = float(redline);
  tread = choice.slick;
  model = &models[size_t(choice.body)];
  Look& paint = g.looks[size_t(looks[PAINT])];
  paint.color = light(choice.paint);
  paint.metalness = choice.mirror;
  // Mirror paint is polished metal: it shows the world itself, so it needs no lacquer on top.
  const bool chrome = choice.mirror > 0.8f;
  paint.roughness = chrome ? 0.09f : 0.3f;
  paint.coat = chrome ? 0.0f : 1.0f;
  g.looks[size_t(looks[FRAME])].color = light(choice.frame);
}

Move Motorcycle::contact(int i) const {
  Move at = root * moveTo({0, 0, i ? HALF_WHEELBASE : -HALF_WHEELBASE});
  // A wheel in the air has a weaker shadow, and it stays on the road.
  const float air = (root * frame)({0, 0, i ? HALF_WHEELBASE : -HALF_WHEELBASE}).y - at.at.y;
  const float size = 1 + 3 * std::max(0.0f, air);
  return moveTo(at.at + Vec{0, 0.012f, 0}) * turnY(yaw) * stretch({size, 1, size});
}

Motorcycle::Limb Motorcycle::limb(Graphics& g, int look, float startSize, float endSize, float flat) {
  return {g.addShape(cylinder(endSize, startSize, 1, 16)),
          g.addShape(ball(startSize, 16, 12)),
          g.addShape(ball(endSize, 16, 12)),
          look,
          flat,
          {},
          {0, 1, 0}};
}

void Motorcycle::update(const View& view, float dt) {
  const float lean = float(view.lean), heading = float(view.heading);
  // Roll over the round edge of the tyre instead of spinning around a point on the road.
  const float slide = -TYRE_ROUNDNESS * std::sin(lean);
  // In a slide the bike swings around its front wheel, and the back steps out.
  const auto& wheel = model->wheels;
  const float half = WHEELBASE / 2, nose = heading + float(view.slide);
  // The back tyre is rounder than the front one, so leaning lifts it a little more.
  const float rounder = (TYRE_ROUND[1] - TYRE_ROUND[0]) * (1 - std::cos(lean));
  root = facing(std::atan2(float(view.wheelFront - view.wheelRear) - rounder, WHEELBASE), -nose, -lean);
  root.at = {float(view.x) + slide * std::cos(heading) + half * (std::sin(heading) - std::sin(nose)),
             TYRE_ROUNDNESS * (1 - std::cos(lean)) - TYRE_SQUEEZE +
                 float((view.wheelFront + view.wheelRear) / 2 - roadHeight(view.distance)),
             slide * std::sin(heading) - half * (std::cos(heading) - std::cos(nose))};
  yaw = -nose;

  // Wheelie: turn everything around the middle of the back wheel. Stoppie: around the front one.
  const bool stoppie = view.stoppie > 0;
  const float up = float(stoppie ? view.stoppie : view.wheelie), s = std::sin(up), c = std::cos(up),
              way = stoppie ? -1.0f : 1.0f;
  frame = turnX(way * up);
  const float middle = wheel[stoppie ? 0 : 1];
  frame.at = {0, middle * (1 - c) + half * s, way * (half * (1 - c) - middle * s)};

  // The body moves on its springs, as worked out by the physics. Cornering squeezes them too.
  const float front = limit(view.bodyFront - view.wheelFront, -0.12f, 0.06f),
              back = limit(view.bodyRear - view.wheelRear, -0.12f, 0.06f);
  const float pitch = std::atan2(front - back, WHEELBASE);
  bodyMove = turnX(pitch);
  bodyMove.at.y = (front + back) / 2;
  fork = moveTo({0, -front, front * std::tan(FORK_ANGLE)});
  swingarm = moveTo({0, SWINGARM_UP, SWINGARM_FRONT}) *
             turnX(std::atan2(SWINGARM_UP - wheel[1] + back, WHEELBASE / 2 - SWINGARM_FRONT) - pitch);

  // At speed the real steering angle is under 1 degree, too small to see, so we show it larger.
  // In a slide the front wheel keeps pointing where the bike is going.
  static const Table SHOWN = {2, {{50, 1}, {120, 5}}};  // {km/h, times larger}
  const float turned =
      limit(view.steerAngle * lookUp(view.speed * 3.6, SHOWN) - view.slide + view.wobble, -0.45f, 0.45f);
  steering = moveTo(STEER_AXIS) * turnY(-turned);
  const auto spin = [&](int i) { return -float(std::fmod(view.travelled / wheel[i], 2 * PI)); };
  wheels[0] = moveTo({0, wheel[0], -half}) * facing(spin(0), -turned, 0);
  wheels[1] = moveTo({0, wheel[1], half}) * turnX(spin(1));
  shown.rpm = float(view.rpm);
  shown.speed = float(view.speed * 3.6);
  shown.lean = lean * 57.29578f;
  shown.throttle = float(view.throttle);
  shown.gear = int(view.gear);
  travel = float(view.speed) / 60;
  clock = std::fmod(clock + dt, 60.0f);
  sit(view, std::min(dt, 1.0f / 30));
}

void Motorcycle::fall(Move at, const Falling& bike, float spin, float tip) {
  // The origin is where the tyres touch the road, so a bike that is not upright has to be lifted
  // until nothing is below the road.
  const float roll = float(bike.roll), lift = 0.2f * std::abs(std::sin(roll)) + std::max(0.0f, -1.1f * std::cos(roll));
  yaw = std::atan2(at.z.x, at.z.z) - float(bike.yaw);
  root = facing(0, yaw, -roll);
  root.at = at.at + Vec{0, float(bike.up) + lift, 0};
  frame = turnX(tip);
  frame.at = {0, 0.55f * (1 - std::cos(tip)) + 0.5f * std::abs(std::sin(tip)), -0.55f * std::sin(tip)};
  bodyMove = {};
  steering = moveTo(STEER_AXIS) * turnY(-0.4f);
  for (Move& wheel : wheels) wheel = wheel * turnX(-spin);
  travel = 0;
  shown.speed = shown.throttle = 0;
  shown.rpm = 1300;
}

// Where the elbow or knee goes: two bones of known length, bending towards "pole".
static Vec findJoint(Vec from, Vec to, float upper, float lower, Vec pole) {
  const Vec line = normalize(to - from);
  const float distance = std::clamp(length(to - from), 0.05f, upper + lower - 0.001f);
  const float along = (upper * upper - lower * lower + distance * distance) / (2 * distance);
  const float out = std::sqrt(std::max(0.0f, upper * upper - along * along));
  return from + line * along + normalize(pole - line * dot(pole, line)) * out;
}

void Motorcycle::fallenRider(Move at, const Falling& rider, float time, float loose) {
  thrown = true;
  const float pitch = std::asin(std::clamp(-at.z.y, -1.0f, 1.0f));
  // Lying along the road, turning around the length of the body.
  person = facing(pitch - PI / 2, std::atan2(at.z.x, at.z.z) - float(rider.yaw), 0) * turnY(float(rider.roll));
  person.at = at.at;
  const auto swing = [&](float speed, float shift) { return loose * std::sin(time * speed + shift); };
  // The hips are the centre and the spine points up; "person" lays everything down.
  const Vec chest = {0.05f * swing(5, 0), 0.46f, 0.06f * swing(4, 1)};
  torso.from = {};
  torso.to = chest;
  hump = moveTo(chest + Vec{0, 0.05f, 0.13f});
  head = chest + Vec{0, 0.26f, -0.03f};
  headMove = moveTo(head) * turnX(0.25f * swing(6, 2)) * turnY(0.3f * swing(5, 3));
  for (int i = 0; i < 2; i++) {
    Half& s = sides[i];
    const float side = i ? 1.0f : -1.0f;
    const Vec shoulder = chest + Vec{side * 0.17f, 0, 0};
    const Vec hand = {side * (0.52f + 0.12f * swing(9, side)), chest.y + 0.12f + 0.3f * swing(7, 2 * side),
                      0.05f + 0.2f * swing(8, side)};
    const Vec elbow = findJoint(shoulder, hand, 0.31f, 0.3f, {side * 0.3f, -1, 0.2f});
    const Vec hip = {side * 0.1f, -0.03f, 0},
              foot = {side * (0.24f + 0.1f * swing(6, side)), -0.74f + 0.08f * swing(7, side),
                      0.02f + 0.22f * swing(8, 3 * side)};
    const Vec knee = findJoint(hip, foot, 0.42f, 0.42f, {side * 0.5f, 0.1f, -1});
    s.upperArm.from = shoulder;
    s.upperArm.to = s.foreArm.from = elbow;
    s.foreArm.to = s.glove.from = hand;
    s.glove.to = hand + Vec{side * 0.05f, 0, 0};
    s.thigh.from = hip;
    s.thigh.to = s.shin.from = knee;
    s.shin.to = foot;
    s.boot = moveTo(foot + Vec{0, -0.04f, -0.07f}) * turnX(0.5f);
  }
}

void Motorcycle::sit(const View& view, float dt) {
  if (thrown) {
    thrown = false;
    legOut = footDown = 0;
  }  // back on the bike
  // Where the body is comes from the physics, because its weight changes how the bike rides.
  const auto ease = [&](float speed) { return 1 - std::exp(-speed * dt); };
  const float hang = limit(view.bodySide / 0.2, -1, 1);  // how far the body hangs off to the inside
  const float crouch = float(view.tuck);                 // -1 sitting up to brake, 0 normal, 1 tucked behind the screen

  // Hard braking in a straight line: the leg swings out, then returns to lean in.
  const bool swinging = view.brake > 0.6 && view.speed > 14 && std::abs(view.riderLean) < 0.3;
  legOut += ((swinging ? 1.0f : 0.0f) - legOut) * ease(swinging ? 4 : 8);
  const bool stopped = view.speed < 1.5 && view.throttle < 0.05;
  footDown += ((stopped ? 1.0f : 0.0f) - footDown) * ease(6);

  const float angle = crouch > 0 ? mix(0.93f, 1.2f, crouch) : mix(0.93f, 0.78f, -crouch);
  const Vec hips = {0.15f * hang + 0.08f * footDown, 0.98f - 0.03f * std::abs(hang) - 0.05f * footDown,
                    0.34f + float(view.bodyBack)};
  const Vec spine = normalize({0.24f * hang, std::cos(angle), -std::sin(angle)});
  const Vec chest = hips + spine * 0.46f;
  torso.from = hips;
  torso.to = chest;
  hump = moveTo(chest + spine * -0.06f + Vec{0, 0.12f, 0}) * turnX(-angle);
  // Eyes level with the horizon, looking through the corner.
  head = chest + spine * 0.12f + Vec{0.06f * hang, 0.15f, 0};
  headMove = moveTo(head) * facing(0.08f, -0.45f * hang, 0.6f * float(view.lean));

  for (int i = 0; i < 2; i++) {
    Half& s = sides[i];
    const float side = i ? 1.0f : -1.0f;
    const float inside = std::max(0.0f, side * hang);  // 1 on the inside of the corner
    const Vec hand = steering({side * 0.3f, -0.085f, 0.07f});
    const Vec shoulder = {chest.x + side * 0.17f, chest.y - side * 0.05f * hang, chest.z};
    const Vec elbow = findJoint(shoulder, hand, 0.31f, 0.3f, {side * (0.9f + 0.5f * inside), -0.7f, 0.35f});
    const Vec hip = hips + Vec{side * 0.1f, -0.03f, -0.02f};
    Vec foot = {side * 0.2f, 0.475f, 0.36f};
    foot = side < 0 ? foot + (Vec{-0.44f, 0.42f, 0.36f} - foot) * legOut
                    : foot + (Vec{0.36f, 0.1f, 0.2f} - foot) * footDown;
    const Vec knee =
        findJoint(hip, foot, 0.42f, 0.42f, {side * (0.2f + 1.5f * inside), 0.15f, -1});  // the inside knee opens out
    s.upperArm.from = shoulder;
    s.upperArm.to = s.foreArm.from = elbow;
    s.foreArm.to = s.glove.from = hand;
    s.glove.to = hand - Vec{side * 0.07f, 0, 0};
    s.thigh.from = hip;
    s.thigh.to = s.shin.from = knee;
    s.shin.to = foot;
    s.boot = moveTo(foot + Vec{0, -0.05f, -0.07f}) * turnX(-0.35f * (side > 0 ? 1 - footDown : 1)) *
             turnY(-side * 0.5f * inside);
  }
}

// The shortest turn that makes "up" point along this direction.
static Move pointing(Vec to) {
  const Vec axis = {to.z, 0, -to.x};  // up x to
  const float c = to.y;
  if (c < -0.9999f) return stretch({1, -1, -1});
  const float k = 1 / (1 + c);
  return {{axis.x * axis.x * k + c, axis.z, axis.x * axis.z * k},
          to,
          {axis.x * axis.z * k, -axis.x, axis.z * axis.z * k + c},
          {}};
}

void Motorcycle::draw(Graphics& g, bool braking, bool fromHelmet, bool alone) const {
  g.looks[size_t(looks[TAIL])].glow = light(0xff1010) * (braking ? 6.0f : 1.5f);
  const Move onFrame = root * frame, onBody = onFrame * bodyMove;
  const Move places[] = {
      onBody, onBody * steering, onBody * steering * fork, onBody * swingarm, onFrame * wheels[0], onFrame * wheels[1]};
  Layer layer = Layer::Bike;
  const auto put = [&](int shape, int look, const Move& at, Blend blend = Blend::Solid) {
    g.draw(layer, blend, shape, look, Copy(at));
  };
  // Rubber that passes faster than the shutter closes is smeared.
  const float block = 2 * PI * model->wheels[1] / float(TREAD_BLOCKS);
  g.looks[size_t(looks[TREAD])].picture = treads[tread][std::min(3, int(3 * travel / block + 0.5f))];
  dash.draw(g, int(model - models.data()), onBody * model->dash, shown, clock);
  for (const Piece& p : model->pieces) {
    const float turned = travel / model->wheels[p.part == REAR_WHEEL];
    if (p.finish == SPOKES && turned > 0.06f) {
      // Fast spokes are a blur: see-through copies along the way they turn while the shutter is open.
      static const int GHOSTS = 8;
      static const float WIDE = 0.2f, APART = 2 * PI / 5;  // radians: a spoke, and from one to the next
      const float smear = std::min(turned, APART), covered = 0.97f * std::min(1.0f, WIDE / smear),
                  layers = 1 + (GHOSTS - 1) * std::min(1.0f, WIDE / smear);
      g.looks[size_t(ghost)].opacity = 1 - std::pow(1 - covered, 1 / layers);
      std::vector<Copy> copies;
      for (int i = 0; i < GHOSTS; i++) copies.push_back(places[p.part] * turnX(smear * float(i) / float(GHOSTS)));
      g.draw(layer, Blend::Glass, p.shape, ghost, copies);
      continue;
    }
    put(p.shape, looks[p.finish], places[p.part], p.finish == GLASS ? Blend::Glass : Blend::Solid);
  }

  if (alone) return;
  const Move me = thrown ? person : onBody;
  const auto between = [&](const Limb& l) {
    const Vec way = l.to - l.from;
    const float far = length(way);
    const Move at = me * moveTo(l.from) * pointing(way * (1 / far)) * stretch({1, 1, l.flat});
    put(l.tube, l.look, at * moveTo({0, far / 2, 0}) * stretch({1, far, 1}));
    put(l.start, l.look, at);
    put(l.end, l.look, at * moveTo({0, far, 0}));
  };
  if (fromHelmet) layer = Layer::Unseen;  // we look out of it, but it has a shadow
  between(torso);
  put(humpShape, red, me * hump);
  put(shell, white, me * headMove);
  put(visor, black, me * headMove);
  layer = Layer::Bike;
  for (const Half& s : sides) {
    layer = fromHelmet ? Layer::Unseen : Layer::Bike;  // so close to the camera that it would be cut open
    between(s.upperArm);
    layer = Layer::Bike;
    for (const Limb* l : {&s.foreArm, &s.glove, &s.thigh, &s.shin}) between(*l);
    put(bootShape, black, me * s.boot);
  }
}
