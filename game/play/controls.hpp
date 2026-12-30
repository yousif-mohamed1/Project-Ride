// Keyboard, mouse and controller -> smooth throttle, brake and lean. A key is on/off, but a real wrist is not,
// so the values ramp up and down quickly instead of jumping.
#pragma once

#include "play/settings.hpp"

double rampSteer(double value, double target, double dt);
// The mouse sets the lean directly: hold it still and the lean stays. counts: how far it moved.
// At sensitivity 50, about 1200 counts from the middle is full lean (4 cm with a usual mouse).
double moveMouse(double value, double counts, double sensitivity);
// The lean the player asks for, -1..1. With both, the keys push from where the mouse is, and a
// short tap gives only a small lean, as on the keyboard.
double mixSteer(int steering, double keys, double mouse);

// The controller. It is not on/off, so it is used as it is, next to the keys.
struct PadHands {
  double gas = 0, brake = 0, lean = 0;
  bool clutch = false, lift = false;
};

struct Controls {
  KeyMap map;  // what each key does
  bool held[KEY_COUNT] = {};
  bool on = false;  // keys do nothing while the menu is open
  int steering = KEYBOARD;
  double sensitivity = 50;
  Input input;
  PadHands pad;

  void enable(bool value);
  void release();  // let go of everything
  void centre();   // after a fall or a restart
  void steerWith(int value, double speed);
  void mouseMoved(double counts);
  void update(double dt);

 private:
  double keys = 0, mouse = 0;       // -1..1
  double keyGas = 0, keyBrake = 0;  // 0..1
};
