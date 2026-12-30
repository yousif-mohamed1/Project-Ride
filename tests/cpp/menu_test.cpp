// The menu, used with keys and mouse as a player does, without drawing it.
#include "check.hpp"
#include "ui/menu.hpp"

struct Player {
  Options options;
  Menu menu;
  int plays = 0, quits = 0;

  Player() {
    menu.options = &options;
    menu.canTrace = true;
    menu.onChange = menu.onPause = menu.onRestart = [] {};
    menu.onPlay = [this] { plays++; };
    menu.onQuit = [this] { quits++; };
  }
  void press(int key, int times = 1) {
    for (int i = 0; i < times; i++) menu.key(key, false);
  }
  void point(float x, float y) { menu.mouse(x, y, false); }
  void click(float x, float y) {
    menu.mouse(x, y, true);
    menu.mouse(x, y, false);
  }
};

// The places in the window: rows and buttons of the menu, in the sizes of Screen.
static const float MOUSE_X = 430, FIRST_ROW = 200;
static float mainButton(int i) { return 864 * 0.2f + 130 + 60 * float(i) + 20; }

static void mouseChoosesAndDrags() {
  Player p;
  p.click(100, mainButton(2));
  CHECK(p.menu.page == Menu::SETTINGS);
  p.click(MOUSE_X, FIRST_ROW);
  CHECK(p.options.steering == MOUSE);
  const float sensitivity = FIRST_ROW + 2 * 52;
  p.menu.mouse(400, sensitivity, true);
  p.menu.mouse(2000, sensitivity, true);
  p.menu.mouse(2000, sensitivity, false);
  CHECK(p.options.sensitivity == 150);
  p.point(300, sensitivity);
  CHECK(p.options.sensitivity == 150);  // let go
}

int main() {
  mouseChoosesAndDrags();
  return done();
}
