#include "play/controls.hpp"

#include <algorithm>
#include <cmath>

static const double RAMP_UP = 4;  // per second
static const double RAMP_DOWN = 8;
static const double BLIP_UP = 10;  // a quick twist of the wrist while the clutch is in
static const double STEER_IN = 6;
static const double STEER_OUT = 7;

double rampSteer(double value, double target, double dt) {
  const bool leaningIn = target != 0 && value * target >= 0;
  const double step = (leaningIn ? STEER_IN : STEER_OUT) * dt;
  return value + std::clamp(target - value, -step, step);
}

double moveMouse(double value, double counts, double sensitivity) {
  return std::clamp(value + counts * sensitivity / 60000, -1.0, 1.0);
}

double mixSteer(int steering, double keys, double mouse) {
  if (steering == KEYBOARD) return keys;
  if (steering == MOUSE) return mouse;
  return std::clamp(mouse + std::copysign(std::pow(std::abs(keys), 1.5), keys), -1.0, 1.0);
}

static double approach(double value, double target, double dt, double up = RAMP_UP) {
  return target > value ? std::min(target, value + up * dt) : std::max(target, value - RAMP_DOWN * dt);
}

void Controls::release() {
  std::fill(held, held + KEY_COUNT, false);
  pad = {};
}
void Controls::enable(bool value) {
  on = value;
  release();
}
void Controls::centre() { keys = mouse = input.steer = 0; }
void Controls::steerWith(int value, double speed) {
  if (steering != value) centre();
  steering = value;
  sensitivity = speed;
}
void Controls::mouseMoved(double counts) {
  if (on && steering != KEYBOARD) mouse = moveMouse(mouse, counts, sensitivity);
}

void Controls::update(double dt) {
  // Holding Shift gives half throttle or half brake, for the middle of a corner.
  const double full = held[KEY_SHIFT_LEFT] || held[KEY_SHIFT_RIGHT] ? 0.5 : 1;
  const double throttle = held[KEY_W] || held[KEY_UP] ? full : 0;
  const double brake = held[KEY_S] || held[KEY_DOWN] ? full : 0;
  input.pull = held[KEY_SPACE] || pad.lift;
  input.clutch = held[KEY_F] || pad.clutch;
  keyGas = approach(keyGas, throttle, dt, input.clutch ? BLIP_UP : RAMP_UP);
  keyBrake = approach(keyBrake, brake, dt);
  input.throttle = std::max(keyGas, pad.gas);
  input.brake = std::max(keyBrake, pad.brake);
  const int right = held[KEY_D] || held[KEY_RIGHT];
  const int left = held[KEY_A] || held[KEY_LEFT];
  keys = rampSteer(keys, right - left, dt);
  input.steer = std::clamp(mixSteer(steering, keys, mouse) + pad.lean, -1.0, 1.0);
}
