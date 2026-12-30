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

// Keys by their place on the keyboard, so it also works on an Arabic layout.
enum Key {
  KEY_ESC = 0x01,
  KEY_TAB = 0x0F,
  KEY_Q = 0x10,
  KEY_W = 0x11,
  KEY_E = 0x12,
  KEY_R = 0x13,
  KEY_T = 0x14,
  KEY_ENTER = 0x1C,
  KEY_A = 0x1E,
  KEY_S = 0x1F,
  KEY_D = 0x20,
  KEY_F = 0x21,
  KEY_SHIFT_LEFT = 0x2A,
  KEY_C = 0x2E,
  KEY_M = 0x32,
  KEY_SHIFT_RIGHT = 0x36,
  KEY_SPACE = 0x39,
  KEY_F11 = 0x57,
  KEY_UP = 0x148,
  KEY_LEFT = 0x14B,
  KEY_RIGHT = 0x14D,
  KEY_DOWN = 0x150,
  KEY_COUNT = 0x200
};

// What a key or a button of the controller can do once, when you press it.
enum Action { DO_GEAR_UP, DO_GEAR_DOWN, DO_RESTART, DO_CAMERA, DO_ROAD, DO_SOUND };

// The controller. It is not on/off, so it is used as it is, next to the keys.
struct PadHands {
  double gas = 0, brake = 0, lean = 0;
  bool clutch = false, lift = false;
};

struct Controls {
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
