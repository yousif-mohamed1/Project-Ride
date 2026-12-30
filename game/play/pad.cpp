#include "play/pad.hpp"

#include "play/controls.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

// The rests that Microsoft advises for its own controllers.
static const int TRIGGER_REST = 30, STICK_REST = 7849;
static const double LOOK_EVERY = 0.5;                        // s between two looks for a controller
static const double REPEAT_FIRST = 0.4, REPEAT_NEXT = 0.12;  // s that an arrow is held in the menu
static const double IN_USE = 10;                             // s after the last touch

double triggerAmount(int raw) { return std::clamp(double(raw - TRIGGER_REST) / (255 - TRIGGER_REST), 0.0, 1.0); }

double stickAmount(int raw) {
  const double far = std::clamp(double(std::abs(raw) - STICK_REST) / (32767 - STICK_REST), 0.0, 1.0);
  return raw < 0 ? -far : far;
}

void Pad::update(double time) {
  const bool had = connected;
  lost = false;
  keys.clear();
  if (!had) {
    if (!read || time < nextLook) return;
    nextLook = time + LOOK_EVERY;
  }
  PadState fresh;
  connected = read(place, fresh);
  if (!connected) {
    lost = had && time - usedAt < IN_USE;
    nextLook = time + LOOK_EVERY;
    place = had ? place : (place + 1) % 4;
    now = before = {};
    gas = brake = lean = 0;
    arrow = 0;
    return;
  }
  before = had ? now : fresh;  // a button that was down before we saw it does not count
  now = fresh;
  gas = triggerAmount(now.rightTrigger);
  brake = triggerAmount(now.leftTrigger);
  lean = stickAmount(now.stickX);
  if (now.buttons || gas > 0 || brake > 0 || lean != 0) usedAt = time;
  findArrow(time);
  if (pressed(PAD_A)) keys.push_back(KEY_ENTER);
  if (pressed(PAD_B) || pressed(PAD_START)) keys.push_back(KEY_ESC);
}

// The cross or the stick, as an arrow key.
void Pad::findArrow(double time) {
  const double x = stickAmount(now.stickX), y = stickAmount(now.stickY);
  const bool upright = std::abs(y) >= std::abs(x);
  int next = 0;
  if (held(PAD_UP) || (upright && y > 0.5))
    next = KEY_UP;
  else if (held(PAD_DOWN) || (upright && y < -0.5))
    next = KEY_DOWN;
  else if (held(PAD_LEFT) || (!upright && x < -0.5))
    next = KEY_LEFT;
  else if (held(PAD_RIGHT) || (!upright && x > 0.5))
    next = KEY_RIGHT;
  if (next != arrow)
    repeatAt = time + REPEAT_FIRST;
  else if (time >= repeatAt)
    repeatAt = time + REPEAT_NEXT;
  else
    return;
  arrow = next;
  if (next) keys.push_back(next);
}
