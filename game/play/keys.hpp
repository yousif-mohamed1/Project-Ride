// The keys, and what each of them does while you ride. The player can choose other keys.
#pragma once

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
  KEY_WINDOWS_LEFT = 0x15B,
  KEY_WINDOWS_RIGHT = 0x15C,
  KEY_COUNT = 0x200
};

enum Action {
  DO_GAS,
  DO_BRAKE,
  DO_LEFT,
  DO_RIGHT,
  DO_GEAR_UP,
  DO_GEAR_DOWN,
  DO_CLUTCH,
  DO_LIFT,
  DO_HALF,
  DO_RESTART,
  DO_CAMERA,
  DO_ROAD,
  DO_SOUND,
  ACTION_COUNT
};

struct ActionInfo {
  const char* id;    // the name in the saved options. Never change it
  const char* name;  // for the player
  int key;           // the normal one
  int second = 0;    // does the same, as long as the player does not give it other work
};
extern const ActionInfo ACTIONS[ACTION_COUNT];

// Every action always has one key of its own, and no key has two actions.
class KeyMap {
 public:
  KeyMap();
  int of(int action) const { return chosen[action]; }
  int actionOf(int key) const;  // -1: this key does nothing
  // The action that had this key gets the old key of the other one. Returns that action, or -1 if the key was free.
  int give(int action, int key);
  bool down(const bool* held, int action) const;
  static bool allowed(int key);  // Esc, F11 and the Windows keys keep their own work

 private:
  int chosen[ACTION_COUNT];
};
