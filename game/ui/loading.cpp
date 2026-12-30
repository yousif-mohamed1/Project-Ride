#include "ui/loading.hpp"

static const Ink PALE = {0xf2f4f8, 0.8f}, NIGHT = {0x05070d};

void drawLoading(Screen& s, float part, const std::string& text) {
  const float left = 96, y = s.height - 150, wide = s.width - 2 * left;
  s.box(0, 0, s.width, s.height, 0, NIGHT);
  s.text("PROJECT RIDE", left, y - 70, 64, 700);
  // Like the rev counter of the bikes: blocks that fill up, the last ones red.
  const int blocks = 48;
  const float one = wide / float(blocks);
  for (int i = 0; i < blocks; i++) {
    const bool on = float(i) < part * float(blocks), hot = i >= blocks - 5;
    s.box(left + one * float(i), y - 30, one - 5, 26, 2, on ? Ink{hot ? 0xff4040u : 0xffb02eu} : Ink{0xffffff, 0.1f});
  }
  s.text(text, left, y + 32, 17, 700, PALE);
  s.text(number(100 * part) + "%", left + wide, y + 32, 17, 700, PALE, 1);
}
