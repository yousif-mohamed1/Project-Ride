// A game controller: triggers and stick -> gas, brake and lean, and buttons that were just pressed.
// Reading the real thing is somebody else's work (ui/xinput.cpp), so this can be tested without one.
#pragma once

#include <functional>
#include <vector>

// The bits XInput uses for the buttons.
enum PadButton {
  PAD_UP = 0x1,
  PAD_DOWN = 0x2,
  PAD_LEFT = 0x4,
  PAD_RIGHT = 0x8,
  PAD_START = 0x10,
  PAD_BACK = 0x20,
  PAD_LB = 0x100,
  PAD_RB = 0x200,
  PAD_A = 0x1000,
  PAD_B = 0x2000,
  PAD_X = 0x4000,
  PAD_Y = 0x8000
};

struct PadState {
  int buttons = 0, leftTrigger = 0, rightTrigger = 0;  // triggers: 0..255
  int stickX = 0, stickY = 0;                          // the left stick: -32768..32767, up and right are positive
};

double triggerAmount(int raw);  // 0..1. The first bit does nothing, so a worn trigger does not brake by itself
double stickAmount(int raw);    // -1..1, with a rest in the middle

class Pad {
 public:
  std::function<bool(int place, PadState& state)> read;  // Windows has 4 places. false: nothing there
  bool connected = false;
  bool lost = false;  // it stopped answering just now, while it was in use
  double gas = 0, brake = 0, lean = 0;

  void update(double time);  // once for every picture. time: s
  bool held(PadButton button) const { return now.buttons & button; }
  bool pressed(PadButton button) const { return now.buttons & ~before.buttons & button; }
  std::vector<int> menuKeys() const { return keys; }  // the same as these keys in the menu. Held arrows repeat

 private:
  PadState now, before;
  int place = 0;                      // the one we use, or where to look next
  double nextLook = 0, usedAt = -99;  // looking at an empty place is slow, so we do it only now and then
  int arrow = 0;
  double repeatAt = 0;
  std::vector<int> keys;
  void findArrow(double time);
};
