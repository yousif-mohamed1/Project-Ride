#include "play/keys.hpp"

const ActionInfo ACTIONS[ACTION_COUNT] = {{"key.gas", "Gas", KEY_W, KEY_UP},
                                          {"key.brake", "Brake", KEY_S, KEY_DOWN},
                                          {"key.left", "Lean left", KEY_A, KEY_LEFT},
                                          {"key.right", "Lean right", KEY_D, KEY_RIGHT},
                                          {"key.gearUp", "Gear up", KEY_E},
                                          {"key.gearDown", "Gear down", KEY_Q},
                                          {"key.clutch", "Clutch", KEY_F},
                                          {"key.lift", "Lift a wheel", KEY_SPACE},
                                          {"key.half", "Half gas/brake", KEY_SHIFT_LEFT, KEY_SHIFT_RIGHT},
                                          {"key.restart", "Restart", KEY_R},
                                          {"key.camera", "Camera", KEY_C},
                                          {"key.road", "Dry or wet", KEY_T},
                                          {"key.sound", "Sound", KEY_M}};

KeyMap::KeyMap() {
  for (int i = 0; i < ACTION_COUNT; i++) chosen[i] = ACTIONS[i].key;
}

int KeyMap::actionOf(int key) const {
  for (int i = 0; i < ACTION_COUNT; i++)
    if (chosen[i] == key) return i;
  for (int i = 0; i < ACTION_COUNT; i++)
    if (ACTIONS[i].second && ACTIONS[i].second == key) return i;
  return -1;
}

int KeyMap::give(int action, int key) {
  int other = -1;
  for (int i = 0; i < ACTION_COUNT; i++)
    if (i != action && chosen[i] == key) other = i;
  if (other >= 0) chosen[other] = chosen[action];
  chosen[action] = key;
  return other;
}

bool KeyMap::down(const bool* held, int action) const {
  const int second = ACTIONS[action].second;
  return held[chosen[action]] || (second && held[second] && actionOf(second) == action);
}

bool KeyMap::allowed(int key) {
  return key > 0 && key < KEY_COUNT && key != KEY_ESC && key != KEY_F11 && key != KEY_WINDOWS_LEFT &&
         key != KEY_WINDOWS_RIGHT;
}
