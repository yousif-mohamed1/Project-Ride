// The keys and the mouse. A key is on or off, a wrist is not.
#include "check.hpp"
#include "play/controls.hpp"

#include <cmath>

static const double DT = 1.0 / 240;

static void hold(Controls& controls, double seconds) {
  for (int i = 0; i < std::lround(seconds / DT); i++) controls.update(DT);
}
static bool near(double value, double wanted) { return std::abs(value - wanted) < 1e-9; }

static void gasAndBrake() {
  Controls c;
  c.enable(true);
  c.held[KEY_W] = true;
  hold(c, 0.125);
  CHECK(near(c.input.throttle, 0.5));  // a quarter of a second to open it
  hold(c, 1);
  CHECK(c.input.throttle == 1);
  c.held[KEY_SHIFT_LEFT] = true;
  hold(c, 1);
  CHECK(c.input.throttle == 0.5);  // Shift: half gas
  c.held[KEY_W] = false;
  c.held[KEY_DOWN] = true;
  hold(c, 1);
  CHECK(c.input.throttle == 0 && c.input.brake == 0.5);
  c.held[KEY_SHIFT_LEFT] = false;
  hold(c, 1);
  CHECK(c.input.brake == 1);
  hold(c, 1);
  c.held[KEY_DOWN] = false;
  hold(c, 0.0625);
  CHECK(near(c.input.brake, 0.5));  // letting go is twice as quick

  // With the clutch in a tap of the gas is a quick blip.
  c.held[KEY_F] = c.held[KEY_UP] = true;
  hold(c, 0.05);
  CHECK(c.input.clutch == 1 && near(c.input.throttle, 0.5));
  c.held[KEY_SPACE] = true;
  hold(c, DT);
  CHECK(c.input.pull == 1);
  c.enable(false);  // the menu opens: every key is let go
  hold(c, 1);
  CHECK(c.input.throttle == 0 && c.input.brake == 0 && c.input.clutch == 0 && c.input.pull == 0);
}

static void steering() {
  Controls c;
  c.enable(true);
  c.held[KEY_D] = true;
  hold(c, 0.1);
  CHECK(near(c.input.steer, 0.6));
  hold(c, 1);
  CHECK(c.input.steer == 1);
  c.held[KEY_LEFT] = true;  // both sides at once: straight on
  hold(c, 1);
  CHECK(c.input.steer == 0);
  c.held[KEY_D] = false;
  hold(c, 1);
  CHECK(c.input.steer == -1);

  c.mouseMoved(600);  // no mouse while the keyboard steers
  hold(c, DT);
  CHECK(c.input.steer == -1);
  c.steerWith(MOUSE, 50);  // another way of steering starts in the middle
  CHECK(c.input.steer == 0);
  c.mouseMoved(600);
  hold(c, 1);
  CHECK(near(c.input.steer, 0.5));  // and stays there, whatever the keys do
  c.steerWith(BOTH, 50);
  c.release();
  c.mouseMoved(-300);
  hold(c, 1);
  CHECK(near(c.input.steer, -0.25));
  c.held[KEY_D] = true;
  hold(c, 1);
  CHECK(near(c.input.steer, 0.75));  // a key pushes from where the mouse is
  c.on = false;
  c.mouseMoved(-600);
  hold(c, 1);
  CHECK(near(c.input.steer, 0.75));  // the menu is open
}

int main() {
  gasAndBrake();
  steering();
  return done();
}
