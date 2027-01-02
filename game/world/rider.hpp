// The rider's body as real weight: on the bike it gives way and springs back, in a fall it is loose.
// Nothing here changes how the bike rides. That part of the rider is in native/physics.cpp.
#pragma once

#include "play/ride.hpp"
#include "render/maths.hpp"

// Sitting on the bike. The legs, the back and the neck are springs that hold some weight.
class SeatedBody {
 public:
  void update(const View& view, float dt);
  void settle() { *this = {}; }

  float up = 0;    // m the hips are above where they rest: the legs soak up the bumps
  float nod = 0;   // radians the chest is tipped forwards by braking, and backwards by the gas
  float sway = 0;  // m the chest is to the right: it stays behind when the bike flips over
  float neck = 0;  // radians the head is tipped forwards
  float gaze = 0;  // radians the head is turned to the right, to where the road goes
  float toes = 0;  // 0..1: the left foot is moving the gear lever

 private:
  float upRate = 0, nodRate = 0, swayRate = 0, neckRate = 0, gazeRate = 0;
  int gear = 0;
  float seatRate = 0, leanRate = 0, time = 0;
  bool started = false;
};

// The joints of a loose body. Left first, then right.
enum Joint { HIP, SHOULDER = 2, ELBOW = 4, HAND = 6, KNEE = 8, FOOT = 10, HEAD = 12, JOINTS };

// A body without strength: weights held together by bones, that fall and rub over the road.
// x = right, y = above the road, z = backwards, measured from where the crash says the rider is.
class LooseBody {
 public:
  Vec joints[JOINTS];

  // joints must be filled in. turning: radians/s around the three axes. rise: m/s upwards.
  void start(Vec turning, float rise);
  // speed: m/s over the road. left, right: where the guard rails are. bike: where it lies, which he cannot go through.
  void step(Vec speed, float left, float right, float dt, const Move* bike = nullptr);
  Vec middle() const;  // of all the weight
  float moving(int i) const { return length(rates[i]); }
  static float thickness(int joint);  // m from the joint to the skin

 private:
  Vec rates[JOINTS], drift, before;
  float lengths[JOINTS * JOINTS] = {};
  float since = 0;  // s since he let go of the bike
  void move(Vec speed, float left, float right, float dt, const Move* bike);
};
