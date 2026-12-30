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
static const float KEYBOARD_X = 260, MOUSE_X = 430, FIRST_ROW = 200;
static float mainButton(int i) { return 864 * 0.2f + 130 + 60 * float(i) + 20; }

static void fewerRowsKeepTheKeysInside() {
  Player p;
  p.options.steering = MOUSE;
  p.menu.show(Menu::SETTINGS);
  p.press(KEY_UP);                 // from the first row to the last button
  p.click(KEYBOARD_X, FIRST_ROW);  // takes away two rows
  CHECK(p.options.steering == KEYBOARD);
  p.press(KEY_ENTER);
}

static void enterChangesARow() {
  Player p;
  p.press(KEY_DOWN, 2);
  p.press(KEY_ENTER);
  CHECK(p.menu.page == Menu::SETTINGS);
  for (const int next : {MOUSE, BOTH, KEYBOARD}) {
    p.press(KEY_ENTER);
    CHECK(p.options.steering == next);
  }
  p.press(KEY_UP, 4);  // over the three buttons to the volume: a slider has no next choice
  p.press(KEY_ENTER);
  CHECK(p.options.volume == 80);
  p.press(KEY_LEFT);
  CHECK(p.options.volume == 75);
  CHECK(p.plays == 0 && p.menu.open);
}

static void enterPressesWhatTheMousePointsAt() {
  Player p;
  p.press(KEY_ENTER);
  CHECK(p.plays == 1);
  p.menu.pause();
  p.point(100, mainButton(5));
  p.press(KEY_ENTER);
  CHECK(p.quits == 1 && p.plays == 1);
  p.point(100, mainButton(3));
  p.press(KEY_SPACE);
  CHECK(p.menu.page == Menu::SETTINGS && p.plays == 1);
  // Nothing marked: the first key only shows the mark.
  p.point(1400, 800);
  p.press(KEY_ENTER);
  CHECK(p.options.steering == KEYBOARD && p.plays == 1);
  p.press(KEY_ENTER);
  CHECK(p.options.steering == MOUSE);
  // The arrows go on from the button under the mouse.
  p.press(KEY_ESC);
  p.point(100, mainButton(4));
  p.press(KEY_DOWN);
  p.press(KEY_ENTER);
  CHECK(p.quits == 2);
}

static void normalSettingsComeBack() {
  Player p;
  p.options.bike = 2;
  p.options.steering = MOUSE;
  p.options.sensitivity = 120;
  p.options.volume = 0;
  p.options.camera = HELMET;
  p.options.rays = 0;
  p.menu.show(Menu::SETTINGS);
  p.press(KEY_UP, 2);
  p.press(KEY_ENTER);
  const Options normal;
  CHECK(p.options.steering == normal.steering && p.options.sensitivity == normal.sensitivity);
  CHECK(p.options.volume == normal.volume && p.options.camera == normal.camera && p.options.rays == normal.rays);
  CHECK(p.options.bike == 2);  // the garage is another page
}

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
  fewerRowsKeepTheKeysInside();
  enterChangesARow();
  enterPressesWhatTheMousePointsAt();
  mouseChoosesAndDrags();
  normalSettingsComeBack();
  return done();
}
