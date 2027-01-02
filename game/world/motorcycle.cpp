#include "world/motorcycle.hpp"

#include "native/road.hpp"
#include "render/pictures.hpp"
#include "render/surfaces.hpp"

static const float PI = 3.14159265f;
static const float TYRE_ROUNDNESS = (TYRE_ROUND[0] + TYRE_ROUND[1]) / 2;
static const float TYRE_SQUEEZE =
    0.007f;  // m a tyre is pressed flat under the weight. It touches the road over about 14 cm
static const float WHEELBASE = 2 * HALF_WHEELBASE;

static const Vec KEY = {-0.012f, 1.000f, -0.480f};  // where the ribbon is tied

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
  const auto madeOf = [&](Finish finish, const char* surface, float bump) {
    g.looks[size_t(looks[finish])].surface = surfacePicture(g, surface);
    g.looks[size_t(looks[finish])].bump = bump;
  };
  madeOf(DARK, "leather", 0.00018f);
  madeOf(CARBON, "carbon", 0.0002f);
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
  looks[SPOKES] = look(0x15171a, 0.5f);
  ghost = look(0x15171a, 0.5f);
  dash.build(g);
  looks[GLASS] = look(0x223044, 0.08f);
  g.looks[size_t(looks[GLASS])].opacity = 0.16f;
  looks[TAIL] = look(0x400000, 1);
  Look bright;
  bright.plain = 1;
  bright.color = light(0xeaf2ff) * 8;
  looks[LAMP] = g.addLook(bright);
  looks[SILVER] = look(0xa4a9b0, 0.5f, 0.15f);
  looks[RED] = look(0xd8141a, 0.45f);
  looks[MIRROR] = look(0xe2e6ea, 0.03f, 1);
  // The rider.
  static const char* const NAMES[] = {"torso",         "helmet",         "upper arm left", "upper arm right",
                                      "forearm left",  "forearm right",  "hand left",      "hand right",
                                      "thigh left",    "thigh right",    "shin left",      "shin right",
                                      "boot leg left", "boot leg right", "boot left",      "boot right"};
  const ::Model rider = loadModel("rider");
  std::vector<int> cloth;
  std::vector<Cloth> own;
  for (const auto& m : rider.materials) {
    cloth.push_back(addMaterial(g, m));
    if (m.name == "suit red") stripe = cloth.back();
    if (m.name == "suit white") pale = cloth.back();
    own.push_back(m.name == "suit"        ? SUIT
                  : m.name == "suit red"  ? STRIPE
                  : m.name == "shell"     ? SHELL
                  : m.name == "shell red" ? BAND
                                          : AS_IT_IS);
  }
  for (const auto& p : rider.pieces)
    for (int i = 0; i < RIDER_PARTS; i++)
      if (p.thing == NAMES[i])
        worn[i].push_back({g.addShape(p.shape), cloth[size_t(p.material)], own[size_t(p.material)]});
  Look soft;
  soft.roughness = 0.6f;
  soft.mirror = 0.55f;
  colored = g.addLook(soft);
  const Picture words = ribbonPicture();
  Look band;
  band.roughness = 0.75f;
  band.picture = g.addPicture(words.width, words.height, words.pixels.data(), true);
  ribbonLook = g.addLook(band);
  std::vector<Vec> circle;
  for (int i = 0; i <= 16; i++)
    circle.push_back(Vec{std::cos(PI * float(i) / 8), 0, std::sin(PI * float(i) / 8)} * 0.011f);
  ring = g.addShape(tube(circle, std::vector<float>(circle.size(), 0.0014f), 6, 1));
}

void Motorcycle::addModel(Graphics& g, const Body& body) {
  Model m;
  std::vector<int> own;
  for (size_t i = 0; i < body.looks.size(); i++) {
    Look l = body.looks[i];
    if (i < body.surfaces.size()) l.surface = surfacePicture(g, body.surfaces[i]);
    own.push_back(g.addLook(l));
  }
  for (const auto& p : body.pieces) {
    const bool known = p.finish < FINISHES;
    Shape shape = p.shape;
    if (known && g.looks[size_t(looks[p.finish])].surface >= 0) {  // made in code, so nobody has laid the picture yet
      const float size = p.finish == CARBON ? 0.05f : 0.10f;       // m
      for (Vertex& v : shape.points) {
        const float x = std::abs(v.normal.x), y = std::abs(v.normal.y), z = std::abs(v.normal.z);
        v.u = (x > y && x > z ? v.at.z : v.at.x) / size;
        v.v = (y > x && y > z ? v.at.z : v.at.y) / size;
      }
    }
    m.pieces.push_back({p.part, known ? looks[p.finish] : own[size_t(p.finish - FINISHES)], g.addShape(shape),
                        known ? Finish(p.finish) : FINISHES});
  }
  m.wheels[0] = body.wheels[0];
  m.wheels[1] = body.wheels[1];
  m.dash = body.dash;
  m.pose = body.pose;
  models.push_back(m);
}

void Motorcycle::choose(Graphics& g, const BikeChoice& choice, double redline) {
  shown.redline = float(redline);
  tread = choice.slick;
  model = &models[size_t(choice.body)];
  // A red and white leather suit on the fast ones, a dark jacket on the cruiser.
  const bool sport = model->pose.ribbon;
  g.looks[size_t(stripe)].color = sport ? Color{0.40f, 0.012f, 0.014f} : light(0x232c39);
  g.looks[size_t(pale)].color = sport ? Color{0.62f, 0.63f, 0.64f} : light(0x3a4049);
  for (int i = 0; i < KNOTS; i++) ribbon[i] = ribbonBefore[i] = KEY + Vec{0, 0, 0.0185f * float(i)};
  Look& paint = g.looks[size_t(looks[PAINT])];
  paint.color = light(choice.paint);
  paint.metalness = choice.mirror;
  // Mirror paint is polished metal: it shows the world itself, so it needs no lacquer on top.
  const bool chrome = choice.mirror > 0.8f;
  paint.roughness = chrome ? 0.09f : 0.3f;
  paint.coat = chrome ? 0.0f : 1.0f;
  paint.surface = choice.carbon ? surfacePicture(g, "carbon") : -1;
  paint.bump = choice.carbon ? 0.00015f : 0;
  g.looks[size_t(looks[FRAME])].color = light(choice.frame);
}

void Motorcycle::ride(const Motorcycle& like, int shape) {
  *this = like;
  model = &models[size_t(shape)];  // of its own list
}

void Motorcycle::bare(Color paint, const OtherLooks& other, const Put& put, bool glass) const {
  const Move onFrame = root * frame, onBody = onFrame * bodyMove;
  const Move places[] = {
      onBody, onBody * steering, onBody * steering * fork, onBody * swingarm, onFrame * wheels[0], onFrame * wheels[1]};
  for (const Piece& p : model->pieces) {
    if (p.finish == GLASS && !glass) continue;
    const int look = p.finish == PAINT  ? other.paint
                     : p.finish == TAIL ? other.tail
                     : p.finish == LAMP ? other.front
                                        : p.look;
    put(p.shape, look, places[p.part], p.finish == PAINT ? paint : Color{});
  }
}

void Motorcycle::parked(const Move& at, Color paint, const OtherLooks& looks, const Put& put) {
  View v;
  v.wheelFront = v.wheelRear = v.bodyFront = v.bodyRear = roadHeight(0);
  v.steerAngle = -0.25;
  update(v, 0);
  root = at;
  bare(paint, looks, put, true);
}

void Motorcycle::other(const Move& at, float lean, float speed, double travelled, Color paint, Color suit, Color helmet,
                       OtherLooks other, const Put& put) {
  View v;  // on a flat road that starts here
  v.speed = speed;
  v.lean = v.riderLean = std::abs(lean) < 1 ? lean : 0;
  v.travelled = travelled;
  v.tuck = std::min(0.4f, speed / 80);
  v.wheelFront = v.wheelRear = v.bodyFront = v.bodyRear = roadHeight(0);
  update(v, 0);
  sit(v, 10);
  const float down = std::abs(std::sin(lean));
  root = at * moveTo({-TYRE_ROUNDNESS * std::sin(lean), 0.17f * down * down * down * down - TYRE_SQUEEZE, 0}) *
         turnZ(-lean);
  bare(paint, other, put, false);
  const Move onBody = body();
  dress([&](int part, const Move& where) {
    for (const Worn& w : worn[part]) {
      const bool shiny = w.cloth == SHELL || w.cloth == BAND;
      put(w.shape,
          w.cloth == AS_IT_IS ? w.look
          : shiny             ? other.paint
                              : colored,
          onBody * where,
          w.cloth == AS_IT_IS ? Color{}
          : w.cloth == SUIT   ? suit
          : w.cloth == SHELL  ? helmet
                              : paint);
    }
  });
}

Move Motorcycle::contact(int i) const {
  Move at = root * moveTo({0, 0, i ? HALF_WHEELBASE : -HALF_WHEELBASE});
  // A wheel in the air has a weaker shadow, and it stays on the road.
  const float air = (root * frame)({0, 0, i ? HALF_WHEELBASE : -HALF_WHEELBASE}).y - at.at.y;
  const float size = 1 + 3 * std::max(0.0f, air);
  return moveTo(at.at + Vec{0, 0.012f, 0}) * turnY(yaw) * stretch({size, 1, size});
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
  shown.distance = view.distance;
  travel = float(view.speed) / 60;
  clock = std::fmod(clock + dt, 60.0f);
  if (thrown) sitting.settle();
  sitting.update(view, std::min(dt, 1.0f / 30));
  sit(view, std::min(dt, 1.0f / 30));
  if (model->pose.ribbon) flutter(view, std::min(dt, 1.0f / 30));
}

// A row of knots, each held at the same distance from the one before ("Verlet"). It lives in the space of the body.
void Motorcycle::flutter(const View& view, float dt) {
  if (dt <= 0) return;
  static const float TICK = 1.0f / 240, APART = 0.0185f;
  const float speed = float(view.speed), lean = float(view.lean), blow = std::min(speed / 45, 1.3f);
  const double rate = (view.bodyFrontRate + view.bodyRearRate) / 2;
  const float thrown = limit((fallRate - rate) / dt, -30, 30);  // m/s^2 a bump throws it up
  fallRate = rate;
  // In a good corner everything hangs straight down along the bike.
  const float across = 9.81f * std::sin(lean) - float(view.sideways) * std::cos(lean);
  for (late += dt; late >= TICK; late -= TICK) {
    wind += TICK;
    for (int i = 1; i < KNOTS; i++) {
      const float own = 0.55f * float(i), free = float(i) / KNOTS;
      const float gust = std::sin(wind * 31 - own * 2) + 0.7f * std::sin(wind * 47 - own * 2.7f + 1),
                  sway = std::sin(wind * 13 - own) + 0.6f * std::sin(wind * 21 - own * 1.4f + 2);
      const Vec push = {across + 11 * blow * free * sway, -9.81f + thrown + blow * (6 + 26 * gust * free),
                        4 + 26 * blow - float(view.acceleration)};
      const Vec now = ribbon[i];
      ribbon[i] = now + (now - ribbonBefore[i]) * 0.982f + push * (TICK * TICK);
      ribbonBefore[i] = now;
    }
    for (int again = 0; again < 6; again++) {
      ribbon[0] = KEY;
      for (int i = 1; i < KNOTS; i++) {
        const Vec way = ribbon[i] - ribbon[i - 1];
        const float far = std::max(length(way), 1e-5f), wrong = (far - APART) / far;
        ribbon[i] = ribbon[i] - way * (i == 1 ? wrong : wrong * 0.5f);
        if (i > 1) ribbon[i - 1] += way * (wrong * 0.5f);
      }
      for (Vec& knot : ribbon) knot.y = std::max(knot.y, 1.016f);  // it lies on the clamp and on the tank
    }
  }
}

void Motorcycle::drawRibbon(Graphics& g, const Move& at) const {
  std::vector<Vertex> faces[2];
  for (int i = 0; i < KNOTS; i++) {
    const Vec along = normalize(ribbon[std::min(i + 1, KNOTS - 1)] - ribbon[std::max(i - 1, 0)]);
    const float twist = 0.35f * float(i) / KNOTS * std::sin(wind * 9 - 0.6f * float(i));
    const Vec flat = normalize(cross({0, 1, 0}, along)), up = cross(along, flat);
    const Vec side = flat * std::cos(twist) + up * std::sin(twist), face = cross(along, side);
    const float u = float(i) / (KNOTS - 1), half = i ? 0.0145f : 0.008f;
    const Vec right = at(ribbon[i] + side * half), left = at(ribbon[i] - side * half), out = at.turn(face);
    faces[0].push_back({right, out, u, 0});
    faces[0].push_back({left, out, u, 1});
    faces[1].push_back({left - out * 0.0008f, out * -1, u, 1});
    faces[1].push_back({right - out * 0.0008f, out * -1, u, 0});
  }
  for (const auto& face : faces) g.strip(Layer::Bike, Blend::Solid, ribbonLook, face);
  g.draw(Layer::Bike, Blend::Solid, ring, looks[STEEL], Copy(at * moveTo(KEY - Vec{0, 0, 0.009f})));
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

// A piece of the rider: it starts at "from", its y points to "to" and its z as much as possible to "back".
static Move along(Vec from, Vec to, Vec back) {
  const Vec y = normalize(to - from), z = normalize(back - y * dot(back, y));
  return {cross(y, z), y, z, from};
}

void Motorcycle::fallenRider(Move at, const Falling& rider, double kind, float rail, float dt) {
  const auto joint = [&](int which, int side) -> Vec& { return loose.joints[which + side]; };
  if (!thrown) {  // he leaves the bike exactly as he sat on it
    thrown = true;
    const auto place = [&](Vec p) { return seated(p) - road; };
    for (int i = 0; i < 2; i++) {
      const Half& s = sides[i];
      const float side = i ? 1.0f : -1.0f;
      joint(HIP, i) = place(s.hip);
      joint(SHOULDER, i) = place(chest + Vec{side * 0.17f, 0, 0});
      joint(ELBOW, i) = place(s.elbow);
      joint(HAND, i) = place(s.wrist);
      joint(KNEE, i) = place(s.knee);
      joint(FOOT, i) = place(s.ankle);
    }
    loose.joints[HEAD] = place(head);
    // Falling sideways, or head first over the front, or onto his back.
    const float roll = float(rider.rollRate);
    Vec turning = {0, 0, -roll};
    if (kind == fall::HIGH_SIDE) turning.x = -2;
    if (kind == fall::BACKWARDS) turning.x = 2;
    if (kind == fall::OVER_THE_FRONT || kind == fall::HIT) turning = {-std::abs(roll), 0, -0.25f * roll};
    loose.start(turning, float(rider.rise));
  }
  const Move lying = root * frame;
  const auto seen = [&](Vec way) { return Vec{dot(at.x, way), dot(at.y, way), dot(at.z, way)}; };
  const Move wreck = {seen(lying.x), seen(lying.y), seen(lying.z), seen(lying.at - at.at)};
  loose.step({float(rider.across), 0, -float(rider.along)}, -rail - float(rider.x), rail - float(rider.x), dt, &wreck);

  person = at;
  hips = (joint(HIP, 0) + joint(HIP, 1)) * 0.5f;
  chest = (joint(SHOULDER, 0) + joint(SHOULDER, 1)) * 0.5f;
  const Vec spine = normalize(chest - hips);
  across = joint(SHOULDER, 1) - joint(SHOULDER, 0);
  across = normalize(across - spine * dot(across, spine));
  head = loose.joints[HEAD];
  const Vec neck = normalize(head - chest);
  const Vec ears = normalize(across - neck * dot(across, neck));
  headMove = Move{ears, neck, cross(ears, neck), head} * turnX(0.5f);
  for (int i = 0; i < 2; i++) {
    Half& s = sides[i];
    const float side = i ? 1.0f : -1.0f;
    s = {joint(SHOULDER, i), joint(ELBOW, i), joint(HAND, i), joint(HIP, i), joint(KNEE, i), joint(FOOT, i), {}, {}};
    // The back of the hand is on the outside of the arm.
    s.glove = along(s.wrist, s.wrist + (s.wrist - s.elbow), across * side + spine * 0.5f);
    // The boot points away from the shin, towards the side the knee bends to.
    const Vec shin = normalize(s.knee - s.ankle);
    const Vec sideways = normalize(across - shin * dot(across, shin));
    s.boot = Move{sideways, shin, cross(sideways, shin), s.ankle} * turnX(-0.5f);
  }
}

// Radians the back of a rider on a superbike leans forward: as usual, flat on the tank, and up in the wind.
static const float SITTING = 0.93f, LYING = 1.46f, RISEN = 0.50f;

Vec Motorcycle::upright() const {
  const Pose& p = model->pose;
  const float angle = SITTING * p.bent;
  return p.hips + Vec{0, std::cos(angle), -std::sin(angle)} * 0.58f + Vec{0, 0.15f, 0};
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

  const Pose& pose = model->pose;
  // Nobody can lie down behind high bars.
  const float tucked = std::max(0.0f, crouch) * std::min(1.0f, pose.bent * pose.bent), risen = std::max(0.0f, -crouch);
  float angle = pose.bent * (crouch > 0 ? mix(SITTING, LYING, crouch) : mix(SITTING, RISEN, risen)) + sitting.nod;
  hips = {0.15f * hang + 0.08f * footDown, pose.hips.y - 0.03f * std::abs(hang) - 0.05f * footDown + sitting.up,
          pose.hips.z + float(view.bodyBack) * (1 - 0.6f * risen) + 0.05f * tucked};
  hips.y += 0.02f * risen - 0.035f * tucked;
  // He sits up until his arms are almost straight. They cannot get any longer.
  const Vec middle = {0, pose.grip.y + STEER_AXIS.y, pose.grip.z + STEER_AXIS.z + 0.07f};
  for (int i = 0; i < 40; i++) {
    const Vec far = hips + Vec{0, std::cos(angle), -std::sin(angle)} * 0.46f - middle;
    if (far.y * far.y + far.z * far.z < 0.585f * 0.585f || angle > 1.3f) break;
    angle += 0.02f;
  }
  const Vec spine = normalize({0.24f * hang, std::cos(angle), -std::sin(angle)});
  chest = hips + spine * 0.46f + Vec{sitting.sway, 0, 0};
  const Move twist = turnY(-0.3f * sitting.gaze);  // the shoulders turn with the head
  across = twist.x;
  // Eyes level with the horizon, looking through the corner.
  // Tucked in, the chin is on the tank: the neck reaches forwards instead of up.
  head = chest + spine * (0.12f - 0.03f * tucked) +
         Vec{0.06f * hang + 0.4f * sitting.sway, 0.15f - 0.085f * tucked + 0.02f * risen,
             -0.15f * sitting.neck - 0.10f * tucked};
  headMove = moveTo(head) * facing(0.08f - sitting.neck, -sitting.gaze - 0.15f * hang, 0.6f * float(view.lean));

  for (int i = 0; i < 2; i++) {
    Half& s = sides[i];
    const float side = i ? 1.0f : -1.0f;
    const float inside = std::max(0.0f, side * hang);  // 1 on the inside of the corner
    s.shoulder = chest + across * (side * 0.17f) - Vec{0, side * 0.05f * hang, 0};
    // The fist holds the grip, and the wrist is behind it, in line with the forearm.
    const Vec grip = steering({side * pose.grip.x, pose.grip.y, pose.grip.z}),
              bar = normalize(steering.turn({pose.along.x, side * pose.along.y, side * pose.along.z}));
    // Lying down he pulls his elbows in, against his knees. Sitting up they point out, into the wind.
    const Vec pole = {side * (0.9f + 0.5f * inside - 0.55f * tucked + 0.5f * risen), -0.7f - 0.3f * tucked, 0.35f};
    s.wrist = grip;
    for (int round = 0; round < 2; round++) {
      s.elbow = findJoint(s.shoulder, s.wrist, 0.31f, 0.3f, pole);
      Vec arm = normalize(grip - s.elbow) + Vec{0, 0, -0.5f};
      arm = normalize(arm - bar * dot(arm, bar));
      s.glove = {bar, arm, cross(bar, arm), {}};
      s.wrist = grip - s.glove.turn({0, 0.075f, -0.010f});
    }
    s.glove.at = s.wrist;

    s.hip = hips + Vec{side * 0.1f, -0.03f, -0.02f};
    // The ball of the foot is on the peg. To change gear the left toes go up.
    const float onPeg = side > 0 ? 1 - footDown : 1 - legOut;
    s.boot = turnY(-side * 0.5f * inside) * turnX(pose.toes * onPeg + (side < 0 ? 0.25f * sitting.toes : 0.0f));
    s.ankle = Vec{side * pose.peg.x, pose.peg.y, pose.peg.z} + s.boot.turn({0, 0.107f, 0.10f});
    s.ankle = side < 0 ? s.ankle + (Vec{-0.44f, 0.42f, 0.36f} - s.ankle) * legOut
                       : s.ankle + (Vec{0.36f, 0.1f, 0.2f} - s.ankle) * footDown;
    s.knee = findJoint(s.hip, s.ankle, 0.42f, 0.42f,
                       {side * (0.2f + 1.5f * inside - 0.2f * tucked + 0.25f * risen), 0.15f,
                        -1});  // the inside knee opens out, and both hold the tank when he lies on it
    s.boot.at = s.ankle;
  }
  seated = body();
  road = {float(view.x), 0, 0};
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
  if (model->pose.phone) dash.drawPhone(g, onBody * steering * model->pose.screen, shown);
  if (model->pose.ribbon && !alone) drawRibbon(g, onBody);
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
    put(p.shape, p.look, places[p.part], p.finish == GLASS ? Blend::Glass : Blend::Solid);
  }

  if (alone) return;
  drawRider(g, fromHelmet);
}

void Motorcycle::drawRider(Graphics& g, bool fromHelmet) const {
  const Move me = thrown ? person : body();
  dress([&](int part, const Move& at) {
    // We look out of the helmet from between the shoulders. What is there cannot be seen, but it has a shadow.
    const Layer layer = fromHelmet && part < FOREARM ? Layer::Unseen : Layer::Bike;
    for (const Worn& w : worn[part]) g.draw(layer, Blend::Solid, w.shape, w.look, Copy(me * at));
  });
}

void Motorcycle::dress(const std::function<void(int part, const Move& at)>& put) const {
  const Vec spine = normalize(chest - hips), back = cross(across, spine);
  put(TORSO, along(hips, chest, back));
  put(HELMET, headMove);
  for (int i = 0; i < 2; i++) {
    const Half& s = sides[i];
    const float side = i ? 1.0f : -1.0f;
    // Limbs turn so that the elbow and the knee bend the right way.
    const Vec arm = s.elbow - (s.shoulder + s.wrist) * 0.5f + back * 0.03f,
              leg = (s.hip + s.ankle) * 0.5f - s.knee + back * 0.03f;
    const Vec outside = across + spine * (0.6f * side);
    put(UPPER_ARM + i, along(s.shoulder, s.elbow, cross(outside, s.elbow - s.shoulder)));
    // These hang down, so their left is the other way round.
    put(FOREARM + 1 - i, along(s.elbow, s.wrist, arm));
    put(THIGH + 1 - i, along(s.hip, s.knee, leg));
    put(SHIN + 1 - i, along(s.knee, s.ankle, leg));
    put(GLOVE + i, s.glove);
    put(BOOT_LEG + i, along(s.ankle, s.knee, s.boot.z));
    put(BOOT + i, s.boot);
  }
}
