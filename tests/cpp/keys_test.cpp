// Which key does what, and the names of the keys.
#include "check.hpp"
#include "play/ride.hpp"
#include "ui/key_names.hpp"

static double gasWith(const KeyMap& map, int key) {
  Controls c;
  c.map = map;
  c.enable(true);
  c.held[key] = true;
  for (int i = 0; i < 240; i++) c.update(STEP);
  return c.input.throttle;
}

int main() {
  KeyMap map;
  CHECK(gasWith(map, KEY_W) == 1 && gasWith(map, KEY_UP) == 1 && gasWith(map, KEY_S) == 0);
  CHECK(map.actionOf(KEY_SHIFT_RIGHT) == DO_HALF && map.actionOf(KEY_TAB) == -1);
  CHECK(map.give(DO_GAS, KEY_TAB) == -1);
  CHECK(gasWith(map, KEY_TAB) == 1 && gasWith(map, KEY_W) == 0 && gasWith(map, KEY_UP) == 1);
  // The arrow gets other work, so it stops being a second key for the gas.
  CHECK(map.give(DO_CAMERA, KEY_UP) == -1);
  CHECK(gasWith(map, KEY_UP) == 0 && map.actionOf(KEY_UP) == DO_CAMERA);
  CHECK(map.give(DO_BRAKE, KEY_TAB) == DO_GAS && map.of(DO_GAS) == KEY_S);
  for (const int key : {0, int(KEY_ESC), int(KEY_F11), int(KEY_WINDOWS_LEFT), int(KEY_COUNT), -5})
    CHECK(!KeyMap::allowed(key));

  for (int key = 1; key < KEY_COUNT; key++) CHECK(!keyName(key).empty());
  for (const auto& action : ACTIONS) printf("%s: %s\n", action.name, keyName(action.key).c_str());

  Ride ride;
  ride.bike.fallen = 1;
  CHECK(ride.hint("Z", "Tab") == "LOW SIDE   (Tab: get up)");
  return done();
}
