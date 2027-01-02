#include "world/rider.hpp"

#include "play/corners.hpp"

static const float GRAVITY = 9.81f;

// A weight on a spring. pace: how quickly it swings, in radians/s. calm: 1 = it comes back without swinging.
static void spring(float& place, float& rate, float target, float pace, float calm, float dt) {
  rate += (pace * pace * (target - place) - 2 * calm * pace * rate) * dt;
  place += rate * dt;
}

static void within(float& place, float& rate, float low, float high) {
  const float inside = std::clamp(place, low, high);
  if (inside != place) rate = 0;
  place = inside;
}

void SeatedBody::update(const View& view, float dt) {
  if (dt <= 0) return;
  const float seat = float(view.bodyFrontRate + view.bodyRearRate) / 2, leaning = float(view.leanRate);
  const float jolt = seat - seatRate, flip = leaning - leanRate;
  seatRate = seat;
  leanRate = leaning;
  if (started && int(view.gear) != gear) toes = 1;
  gear = int(view.gear);
  if (!started || std::abs(jolt) > 4) {  // he just got on
    started = true;
    return;
  }
  // The bike moves away under him: his own weight wants to stay where it was.
  upRate -= jolt;
  neckRate += 1.2f * jolt;
  swayRate -= 0.35f * flip;  // the arms and knees hold the rest

  const float pull = std::clamp(float(view.acceleration), -14.0f, 14.0f);
  const float heavy = 1 / std::cos(std::clamp(float(view.lean), -1.0f, 1.0f)) - 1;  // a corner presses him down
  // The wind shakes a rider who does not hide behind the screen, and most of all one who sits up in it.
  const float fast = std::min(float(view.speed) / 80, 1.2f), tuck = float(view.tuck);
  const float open = tuck > 0 ? 1 - 0.85f * tuck : 1 - 0.9f * tuck;
  // The same wind pushes the chest back as soon as he sits up.
  const float push = 0.09f * fast * fast * std::clamp(1 - tuck, 0.0f, 2.0f);
  // He looks where the road goes, and turns his head further when he leans.
  const float ahead = std::clamp(float(lookAhead(view.distance, view.speed)) + 0.15f * float(view.lean), -0.6f, 0.6f);
  const int steps = std::max(1, int(std::ceil(dt * 240)));
  for (int i = 0; i < steps; i++) {
    const float h = dt / float(steps);
    time = std::fmod(time + h, 1000.0f);
    const float wind = 0.022f * fast * fast * open * (std::sin(time * 23) + 0.7f * std::sin(time * 37.3f + 1));
    const float gust = 0.011f * fast * fast * (1 - tuck) * (std::sin(time * 9.1f) + 0.8f * std::sin(time * 15.7f + 2));
    spring(up, upRate, -0.05f * heavy, 14, 0.35f, h);
    spring(nod, nodRate, -0.011f * pull - push + 1.5f * gust, 10, 0.45f, h);
    spring(sway, swayRate, gust, 9, 0.5f, h);
    spring(neck, neckRate, -0.007f * pull + wind, 15, 0.4f, h);
    spring(gaze, gazeRate, ahead, 7, 0.9f, h);
    toes *= std::exp(-7 * h);
  }
  within(up, upRate, -0.07f, 0.1f);
  within(nod, nodRate, -0.2f, 0.2f);
  within(sway, swayRate, -0.07f, 0.07f);
  within(neck, neckRate, -0.3f, 0.3f);
}

// kg, with the helmet and the leathers. Together about what the physics counts for the rider.
static float weight(int joint) {
  static const float KG[] = {13, 12, 2.5f, 1.5f, 7, 4};
  return joint == HEAD ? 6 : KG[joint / 2];
}

float LooseBody::thickness(int joint) {
  static const float M[] = {0.13f, 0.12f, 0.05f, 0.045f, 0.07f, 0.06f};
  return joint == HEAD ? 0.14f : M[joint / 2];
}

// What holds the body together. The chest is stiff, so its four corners and the head hold each other.
static const int BONES[][2] = {
    {HIP, HIP + 1},      {SHOULDER, SHOULDER + 1},  {HIP, SHOULDER},  {HIP + 1, SHOULDER + 1},
    {HIP, SHOULDER + 1}, {HIP + 1, SHOULDER},       {HEAD, SHOULDER}, {HEAD, SHOULDER + 1},
    {SHOULDER, ELBOW},   {SHOULDER + 1, ELBOW + 1}, {ELBOW, HAND},    {ELBOW + 1, HAND + 1},
    {HIP, KNEE},         {HIP + 1, KNEE + 1},       {KNEE, FOOT},     {KNEE + 1, FOOT + 1},
};

// Joints that may move, but not through each other and not further than a person can.
struct Reach {
  int a, b;
  float least, most;  // m
};
static const Reach REACHES[] = {
    {HEAD, HIP, 0.54f, 9},
    {HEAD, HIP + 1, 0.54f, 9},
    {KNEE, KNEE + 1, 0.16f, 0.75f},
    {FOOT, FOOT + 1, 0.14f, 1.2f},
    {HAND, HAND + 1, 0.12f, 9},
    {SHOULDER, HAND, 0.2f, 9},
    {SHOULDER + 1, HAND + 1, 0.2f, 9},
    {HIP, FOOT, 0.3f, 9},
    {HIP + 1, FOOT + 1, 0.3f, 9},
    {SHOULDER, KNEE, 0.28f, 9},
    {SHOULDER + 1, KNEE + 1, 0.28f, 9},
    {HAND, HIP, 0.2f, 9},
    {HAND + 1, HIP + 1, 0.2f, 9},
    {HAND, SHOULDER + 1, 0.2f, 9},
    {HAND + 1, SHOULDER, 0.2f, 9},
    {HEAD, HAND, 0.2f, 9},
    {HEAD, HAND + 1, 0.2f, 9},
};

Vec LooseBody::middle() const {
  Vec sum;
  float all = 0;
  for (int i = 0; i < JOINTS; i++) {
    sum += joints[i] * weight(i);
    all += weight(i);
  }
  return sum * (1 / all);
}

void LooseBody::start(Vec turning, float rise) {
  for (const auto& b : BONES) lengths[b[0] * JOINTS + b[1]] = length(joints[b[0]] - joints[b[1]]);
  const Vec centre = middle();
  for (int i = 0; i < JOINTS; i++) rates[i] = cross(turning, joints[i] - centre) + Vec{0, rise, 0};
  drift = {centre.x, 0, centre.z};
  before = {1e9f, 0, 0};
  since = 0;
}

void LooseBody::step(Vec speed, float left, float right, float dt, const Move* bike) {
  if (dt <= 0) return;
  // Hitting a car or the rail stops the chest. The arms, the legs and the head fly on.
  const Vec hit = speed - before;
  if (before.x < 1e8f && length(hit) > 1.5f) {
    const Vec on = hit * (-std::min(1.0f, 5 / length(hit)));
    for (int i = ELBOW; i < JOINTS; i++) rates[i] += on;
  }
  before = speed;
  const int steps = std::max(1, int(std::ceil(std::min(dt, 0.1f) * 240)));
  for (int i = 0; i < steps; i++) move(speed, left, right, std::min(dt, 0.1f) / float(steps), bike);
}

void LooseBody::move(Vec speed, float left, float right, float dt, const Move* bike) {
  static const float RUBS = 0.65f;  // leather on the road, as in native/crash.cpp
  Vec old[JOINTS];
  float falling[JOINTS];
  for (int i = 0; i < JOINTS; i++) {
    old[i] = joints[i];
    rates[i].y -= GRAVITY * dt;
    falling[i] = rates[i].y;
    joints[i] += rates[i] * dt;
  }

  // The bike is a solid block. He sat on it, so he first gets a moment to come off.
  since += dt;
  Vec pushed;
  for (int i = 0; bike && since > 0.25f && i < JOINTS; i++) {
    static const float SIDE = 0.2f, TOP = 0.95f, END = 0.85f;  // m from the middle of its tyres
    const Vec off = joints[i] - bike->at;
    const float x = dot(off, bike->x), y = dot(off, bike->y), z = dot(off, bike->z), skin = thickness(i);
    const float side = SIDE + skin - std::abs(x), top = TOP + skin - y, end = END + skin - std::abs(z);
    if (side <= 0 || top <= 0 || end <= 0 || y < -skin) continue;
    // Out by the shortest way, but never down into the road.
    Vec way = bike->x * (x < 0 ? -1.0f : 1.0f);
    float deep = side;
    if (way.y < -0.3f) {
      way = way * -1.0f;
      deep = SIDE + skin + std::abs(x);
    }
    if (top < deep && bike->y.y > -0.3f) way = bike->y, deep = top;
    if (end < deep) way = bike->z * (z < 0 ? -1.0f : 1.0f), deep = end;
    // Gently: it stops him and eases him out, but never throws him.
    const Vec push = way * std::max(0.0f, std::min(deep, 0.8f * dt) - dot(rates[i], way) * dt);
    joints[i] += push;
    pushed += push * weight(i);
  }

  // Moves two joints to this distance from each other. The heavier one moves less.
  const auto hold = [&](int a, int b, float wanted) {
    const Vec way = joints[b] - joints[a];
    const float far = std::max(length(way), 1e-4f), ma = weight(a), mb = weight(b);
    const Vec push = way * ((far - wanted) / far / (ma + mb));
    joints[a] += push * mb;
    joints[b] = joints[b] - push * ma;
  };
  for (int round = 0; round < 12; round++) {
    for (const Reach& r : REACHES) {
      const float far = length(joints[r.b] - joints[r.a]);
      if (far < r.least || far > r.most) hold(r.a, r.b, std::clamp(far, r.least, r.most));
    }
    // Knees bend one way only, and legs hardly go backwards.
    const Vec across = joints[HIP + 1] - joints[HIP],
              spine = joints[SHOULDER] + joints[SHOULDER + 1] - joints[HIP] - joints[HIP + 1];
    const Vec front = normalize(cross(spine, across));
    for (int side = 0; side < 2; side++) {
      const int hip = HIP + side, knee = KNEE + side, foot = FOOT + side;
      if (const float bent = dot(joints[knee] - (joints[hip] + joints[foot]) * 0.5f, front); bent < 0.01f) {
        joints[knee] += front * (0.4f * (0.01f - bent));
        joints[foot] = joints[foot] - front * (0.7f * (0.01f - bent));
      }
      if (const float back = dot(joints[knee] - joints[hip], front); back < -0.12f)
        joints[knee] += front * (0.5f * (-0.12f - back));
    }
    for (const auto& b : BONES) hold(b[0], b[1], lengths[b[0] * JOINTS + b[1]]);
    for (int i = 0; i < JOINTS; i++) {
      joints[i].y = std::max(joints[i].y, thickness(i));
      if (joints[i].y < 0.85f)
        joints[i].x =
            std::clamp(joints[i].x, std::max(left, joints[i].x - 0.05f), std::min(right, joints[i].x + 0.05f));
    }
  }

  const float calm = std::exp(-(length(speed) > 3 ? 0.5f : 2.5f) * dt);
  Vec sum;
  float all = 0;
  for (int i = 0; i < JOINTS; i++) {
    Vec& rate = rates[i];
    rate = (joints[i] - old[i]) * (1 / dt);
    if (joints[i].y < thickness(i) + 0.002f) {  // it rubs over the road, as hard as it is pressed down
      const Vec over = {rate.x + speed.x, 0, rate.z + speed.z};
      const float fast = length(over), lost = RUBS * std::max(0.0f, rate.y - falling[i]);
      const Vec slower = over * (fast > 0 ? -std::min(1.0f, lost / fast) : 0);
      rate += slower;
      rate.y = std::min(rate.y, 0.5f);
    }
    rate = rate * (calm * std::min(1.0f, 14 / std::max(length(rate), 1e-4f)));
    sum += rate * weight(i);
    all += weight(i);
  }
  // Where he goes along the road is up to the crash, which also knows the cars and the rails.
  drift = drift * std::exp(-(bike ? 1.5f : 3.0f) * dt) + Vec{pushed.x / all, 0, pushed.z / all};
  const Vec centre = middle(), shift = {drift.x - centre.x, 0, drift.z - centre.z};
  for (int i = 0; i < JOINTS; i++) {
    joints[i] += shift;
    rates[i] = rates[i] - Vec{sum.x / all, 0, sum.z / all};
  }
}
