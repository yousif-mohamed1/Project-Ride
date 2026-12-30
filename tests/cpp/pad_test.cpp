// The controller, with a made-up one instead of a real one.
#include "check.hpp"
#include "play/controls.hpp"
#include "play/pad.hpp"
#include "ui/xinput.hpp"

#include <algorithm>

struct Desk {
  PadState state;
  int where = -1, reads = 0;  // where: the place it is plugged into
  double time = 0;
  Pad pad;
  Desk() {
    pad.read = [this](int place, PadState& out) {
      reads++;
      if (place == where) out = state;
      return place == where;
    };
  }
  int wait(double seconds) {  // 60 pictures a second. Returns how many keys the menu got
    int keys = 0;
    for (int i = 0; i < int(seconds * 60 + 0.5); i++) {
      pad.update(time += 1.0 / 60);
      keys += int(pad.menuKeys().size());
    }
    return keys;
  }
};

static void amounts() {
  CHECK(triggerAmount(0) == 0 && triggerAmount(30) == 0 && triggerAmount(255) == 1);
  CHECK(triggerAmount(100) > 0.2 && triggerAmount(100) < triggerAmount(101));
  CHECK(stickAmount(0) == 0 && stickAmount(7849) == 0 && stickAmount(-7849) == 0);
  CHECK(stickAmount(32767) == 1 && stickAmount(-32768) == -1);
  CHECK(stickAmount(8000) > 0 && stickAmount(8000) < 0.01 && stickAmount(-8000) == -stickAmount(8000));
}

static void emptyPlacesAreSeldomRead() {
  Desk t;
  t.wait(10);
  CHECK(t.reads >= 18 && t.reads <= 21);
  for (int place = 0; place < 4; place++) {
    Desk u;
    u.where = place;
    u.wait(2.1);
    CHECK(u.pad.connected);
  }
}

static void buttonsCountOnce() {
  Desk t;
  t.where = 0;
  t.state.buttons = PAD_A;  // already down when we find it
  t.pad.update(t.time);
  CHECK(t.pad.connected && t.pad.held(PAD_A) && !t.pad.pressed(PAD_A));
  t.state.buttons = 0;
  t.wait(0.1);
  t.state.buttons = PAD_X | PAD_RB;
  t.pad.update(t.time += 0.01);
  CHECK(t.pad.pressed(PAD_X) && t.pad.pressed(PAD_RB) && !t.pad.pressed(PAD_A));
  t.pad.update(t.time += 0.01);
  CHECK(!t.pad.pressed(PAD_X) && t.pad.held(PAD_X));
}

static void menuKeysRepeat() {
  Desk t;
  t.where = 0;
  t.wait(0.1);
  t.state.buttons = PAD_DOWN;
  t.pad.update(t.time += 0.01);
  CHECK(t.pad.menuKeys() == std::vector<int>{KEY_DOWN});
  CHECK(t.wait(0.3) == 0);
  const int more = t.wait(1);
  CHECK(more >= 6 && more <= 9);
  t.state = {};
  t.state.stickX = -30000;
  t.state.stickY = 9000;
  t.pad.update(t.time += 0.01);
  CHECK(t.pad.menuKeys() == std::vector<int>{KEY_LEFT});
  t.state = {};
  t.wait(0.1);
  t.state.buttons = PAD_B;
  t.pad.update(t.time += 0.01);
  CHECK(t.pad.menuKeys() == std::vector<int>{KEY_ESC});
}

static void unpluggedLetsGo() {
  Desk t;
  t.where = 2;
  t.state.rightTrigger = 255;
  t.wait(2.1);
  CHECK(t.pad.gas == 1);
  t.where = -1;
  t.pad.update(t.time += 0.01);
  CHECK(t.pad.lost && !t.pad.connected && t.pad.gas == 0);
  t.pad.update(t.time += 0.01);
  CHECK(!t.pad.lost);
  t.state = {};
  t.where = 2;
  t.wait(1);
  CHECK(t.pad.connected);
  t.wait(20);  // nobody touches it, so losing it does not matter
  t.where = -1;
  t.pad.update(t.time += 0.01);
  CHECK(!t.pad.connected && !t.pad.lost);
}

static void padRidesNextToTheKeys() {
  Controls c;
  c.enable(true);
  c.pad = {0.4, 0.25, -0.6, true, true};
  c.update(1.0 / 240);
  CHECK(c.input.throttle == 0.4 && c.input.brake == 0.25 && c.input.steer == -0.6 && c.input.clutch && c.input.pull);
  c.held[KEY_W] = c.held[KEY_A] = true;
  for (int i = 0; i < 240; i++) c.update(1.0 / 240);
  CHECK(c.input.throttle == 1 && c.input.steer == -1);
  c.release();
  for (int i = 0; i < 240; i++) c.update(1.0 / 240);
  CHECK(c.input.throttle == 0 && c.input.brake == 0 && c.input.steer == 0 && !c.input.clutch && !c.input.pull);
}

int main() {
  amounts();
  emptyPlacesAreSeldomRead();
  buttonsCountOnce();
  menuKeysRepeat();
  unpluggedLetsGo();
  padRidesNextToTheKeys();
  PadState state;
  readPad(3, state);  // the real library answers, or is missing, without a crash
  return done();
}
