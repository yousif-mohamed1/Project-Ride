// The rider's body: how it gives way on the bike, and how it falls when it is loose.
#include "check.hpp"
#include "world/rider.hpp"

#include <cmath>

// Rides for a while with this acceleration. Returns how far the chest is tipped.
static float nodAfter(double acceleration, float seconds, float dt) {
  SeatedBody body;
  View view;
  view.speed = 30;
  view.tuck = 1;
  body.update(view, dt);
  view.acceleration = acceleration;
  for (int i = 0; i < int(std::lround(seconds / dt)); i++) body.update(view, dt);
  return body.nod;
}

static void seated() {
  CHECK(nodAfter(-9, 2, 1 / 60.f) > 0.05f);  // the brakes throw him forwards
  CHECK(nodAfter(9, 2, 1 / 60.f) < -0.05f);  // the gas pulls him back
  CHECK(std::abs(nodAfter(0, 2, 1 / 60.f)) < 0.001f);
  CHECK(std::abs(nodAfter(-9, 0.2f, 1 / 30.f) - nodAfter(-9, 0.2f, 1 / 240.f)) < 0.01f);  // the same on a slow PC

  // A bump throws the bike up: he sinks into it, then comes back to rest.
  SeatedBody body;
  View view;
  body.update(view, 1 / 60.f);
  view.bodyFrontRate = view.bodyRearRate = 0.5;
  float low = 0;
  for (int i = 0; i < 12; i++) {
    body.update(view, 1 / 60.f);
    low = std::min(low, body.up);
  }
  CHECK(low < -0.01f && low >= -0.07f);
  for (int i = 0; i < 180; i++) body.update(view, 1 / 60.f);
  CHECK(std::abs(body.up) < 0.001f);

  // The bike flips to the right: the chest stays behind on the left.
  view.leanRate = 1;
  for (int i = 0; i < 6; i++) body.update(view, 1 / 60.f);
  CHECK(body.sway < -0.01f);
}

// Seconds of riding straight on, or along a bend, like this.
static SeatedBody after(const View& view, float seconds) {
  SeatedBody body;
  for (int i = 0; i < int(std::lround(seconds * 60)); i++) body.update(view, 1 / 60.f);
  return body;
}

static void windAndEyes() {
  View view;
  view.speed = 70;
  view.tuck = 1;
  const float hidden = after(view, 2).nod;
  view.tuck = 0;
  const float open = after(view, 2).nod;
  CHECK(std::abs(hidden) < 0.001f);  // behind the screen there is no wind
  CHECK(open < -0.03f);              // above it the wind pushes him back

  // He looks to the side he leans to, and never further than a neck can turn.
  view.speed = 30;
  view.lean = 0.9;
  const float right = after(view, 2).gaze;
  view.lean = -0.9;
  const float left = after(view, 2).gaze;
  CHECK(right > left + 0.2f);
  CHECK(std::abs(right) < 0.7f && std::abs(left) < 0.7f);

  // A gear change moves his foot, and then the foot comes back.
  SeatedBody body = after(view, 1);
  view.gear = view.gear + 1;
  body.update(view, 1 / 60.f);
  CHECK(body.toes > 0.8f);
  for (int i = 0; i < 60; i++) body.update(view, 1 / 60.f);
  CHECK(body.toes < 0.01f);
}

// Sitting on a bike: where the joints are.
static LooseBody rider() {
  LooseBody b;
  for (int i = 0; i < 2; i++) {
    const float side = i ? 1.0f : -1.0f;
    b.joints[HIP + i] = {side * 0.1f, 0.95f, 0.32f};
    b.joints[SHOULDER + i] = {side * 0.17f, 1.25f, -0.03f};
    b.joints[ELBOW + i] = {side * 0.35f, 1.02f, -0.16f};
    b.joints[HAND + i] = {side * 0.3f, 0.92f, -0.43f};
    b.joints[KNEE + i] = {side * 0.2f, 0.8f, -0.05f};
    b.joints[FOOT + i] = {side * 0.2f, 0.48f, 0.3f};
  }
  b.joints[HEAD] = {0, 1.47f, -0.13f};
  return b;
}

// Throws him off and lets him slide to a stop, as the crash does.
static void falls(Vec turning, float rise, float speed, int pictures) {
  static const int BONES[][2] = {
      {HIP, KNEE},         {KNEE, FOOT},         {SHOULDER, ELBOW},         {ELBOW, HAND},        {HIP, SHOULDER},
      {HIP + 1, KNEE + 1}, {KNEE + 1, FOOT + 1}, {SHOULDER + 1, ELBOW + 1}, {ELBOW + 1, HAND + 1}};
  LooseBody b = rider();
  const LooseBody first = b;
  b.start(turning, rise);
  const float dt = 1 / float(pictures);
  float stretched = 0, low = 1, last = 0;
  for (int i = 0; i < 7 * pictures; i++) {
    speed = std::max(0.0f, speed - 6.4f * dt);
    b.step({0, 0, -speed}, -8, 8, dt);
    for (const auto& bone : BONES) {
      const float was = length(first.joints[bone[0]] - first.joints[bone[1]]);
      stretched = std::max(stretched, std::abs(length(b.joints[bone[0]] - b.joints[bone[1]]) / was - 1));
    }
    for (int j = 0; j < JOINTS; j++) low = std::min(low, b.joints[j].y - LooseBody::thickness(j));
  }
  for (int j = 0; j < JOINTS; j++) last = std::max(last, b.moving(j));
  const Vec middle = b.middle();
  std::printf("%d a second: stretched %.1f %%, %.3f m under the road, %.2f m high, still moving %.2f m/s\n", pictures,
              double(stretched * 100), double(-low), double(middle.y), double(last));
  CHECK(stretched < 0.08f);
  CHECK(low > -0.01f);
  CHECK(middle.y > 0.05f && middle.y < 0.4f);  // he lies down
  CHECK(last < 0.15f);                         // and lies still
  CHECK(std::hypot(middle.x, middle.z) < 0.02f);
}

// The chest hits something: the arms and legs go on.
static void hit() {
  LooseBody b = rider();
  b.start({}, 0);
  b.step({0, 0, -20}, -8, 8, 1 / 60.f);
  const float before = b.joints[HAND].z - b.joints[SHOULDER].z;
  b.step({0, 0, -5}, -8, 8, 1 / 60.f);
  for (int i = 0; i < 4; i++) b.step({0, 0, -5}, -8, 8, 1 / 60.f);
  CHECK(b.joints[HAND].z - b.joints[SHOULDER].z < before - 0.02f);
}

// He lands where the bike lies: he must end up on it or beside it, not inside.
static void onTheBike() {
  LooseBody b = rider();
  b.start({0, 0, -1.5f}, 0);
  const Move bike = moveTo({-0.4f, 0.2f, 0}) * turnZ(-1.5f);  // on its right side
  float high = 0;
  for (int i = 0; i < 5 * 60; i++) {
    b.step({}, -8, 8, 1 / 60.f, &bike);
    high = std::max(high, b.middle().y);
  }
  CHECK(high < 1.1f);  // it holds him up, but never throws him
  float inside = 0;
  for (int i = 0; i < JOINTS; i++) {
    const Vec off = b.joints[i] - bike.at;
    const float deep = std::min({0.2f - std::abs(dot(off, bike.x)), 0.95f - dot(off, bike.y), dot(off, bike.y),
                                 0.85f - std::abs(dot(off, bike.z))});
    inside = std::max(inside, deep);
  }
  std::printf("on the bike: %.3f m inside\n", double(inside));
  CHECK(inside < 0.05f);
}

int main() {
  seated();
  windAndEyes();
  for (const int pictures : {30, 60, 144}) {
    falls({0, 0, -1.5f}, 0, 30, pictures);     // low side
    falls({-2, 0, 6}, 3.6f, 30, pictures);     // high side
    falls({-5, 0, -1}, 2.8f, 35, pictures);    // over the bars
    falls({2, 0, -0.8f}, 0.8f, 20, pictures);  // backwards
    falls({-7, 0, 1}, 4, 15, pictures);        // into a car
  }
  hit();
  onTheBike();
  return done();
}
