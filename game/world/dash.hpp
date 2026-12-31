// The dashboard on the bike itself, working. The Ninja H2R has a needle, numbers that light up as it passes, and a
// white on black LCD (Kawasaki). The S 1000 RR has a 6.5 inch colour screen with a bar for the revs (BMW).
// There the revs are a white hill. The cruiser has one dial for the speed on its tank, and a phone that shows the way.
#pragma once

#include "render/graphics.hpp"

struct DashValues {
  float rpm = 0, redline = 14500, speed = 0, lean = 0, throttle = 0;
  int gear = 1;
  double distance = 0;  // m along the road, for the map
};  // km/h, degrees

class Dash {
 public:
  void build(Graphics& g);
  void draw(Graphics& g, int kind, const Move& at, const DashValues& v, float time) const;
  void drawPhone(Graphics& g, const Move& at, const DashValues& v) const;

 private:
  int faces[3] = {}, round = 0, darkDigits = 0, turnSigns[2] = {}, digitLook = 0, dialLook = 0, plain = 0, square = 0,
      needle = 0, digits[14] = {}, numbers[16] = {};
};
