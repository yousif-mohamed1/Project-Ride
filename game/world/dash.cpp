#include "world/dash.hpp"

#include "world/bodies.hpp"
#include "render/pictures.hpp"

static const float PIXEL = DASH_WIDE / 1200;  // m. Places below are in the pixels of dashPicture()

void Dash::build(Graphics& g) {
  const auto add = [&](const Picture& p) {
    Look look;
    look.plain = 1;
    look.fog = 0;
    look.picture = g.addPicture(p.width, p.height, p.pixels.data(), true);
    return g.addLook(look);
  };
  for (int i = 0; i < 2; i++) faces[i] = add(dashPicture(i));
  digitLook = add(digitPicture());
  dialLook = add(dialNumbers());
  Look look;
  look.plain = 1;
  look.fog = 0;
  plain = g.addLook(look);
  square = g.addShape(plane(1, 1));
  // One number out of a row of them.
  const auto cut = [&](int i, int count) {
    Shape s = plane(1, 1);
    for (Vertex& p : s.points) p.u = (float(i) + p.u) / float(count);
    return g.addShape(s);
  };
  for (int i = 0; i < 14; i++) digits[i] = cut(i, 14);
  for (int i = 0; i < 16; i++) numbers[i] = cut(i, 16);
  // It points up, from the middle of the dial.
  needle = g.addShape(plane(0.0016f, 0.036f).moved(moveTo({0, 0.0125f, 0})));
}

void Dash::draw(Graphics& g, int kind, const Move& at, const DashValues& v, float time) const {
  // x, y: the middle, in pixels from the upper left. Everything lies a hair above what is behind it.
  const auto put = [&](int shape, int look, float x, float y, float wide, float high, float above, Color color) {
    g.draw(Layer::Bike, Blend::Solid, shape, look,
           Copy(at * moveTo({(x - 600) * PIXEL, (320 - y) * PIXEL, above}) * stretch({wide * PIXEL, high * PIXEL, 1}),
                color));
  };
  const Color white = {1.15f, 1.18f, 1.25f};
  put(square, faces[kind], 600, 320, 1200, 640, 0, white);
  const auto number = [&](int value, float right, float y, float high, Color color, int first = -1) {
    const float wide = high * 80 / 128;
    float x = right - wide / 2;
    do {
      put(digits[value % 10], digitLook, x, y, wide, high, 0.0006f, color);
      value /= 10;
      x -= wide * 0.86f;
    } while (value > 0);
    if (first >= 0) put(digits[first], digitLook, x - wide * 0.15f, y, wide, high, 0.0006f, color);
  };
  const int speed = int(std::lround(v.speed)), lean = int(std::lround(std::abs(v.lean)));
  const Color red = {1.6f, 0.08f, 0.05f};

  if (kind == 0) {
    for (int i = 0; i < 16; i++) {
      const float a = (135 + 18 * float(i)) / 57.29578f;
      const bool lit = v.rpm >= float(i) * 1000;
      put(numbers[i], dialLook, 330 + 205 * std::cos(a), 320 + 205 * std::sin(a), 84, 56, 0.0005f,
          lit ? (i >= 14 ? red : white) : Color{0.12f, 0.13f, 0.15f});
    }
    const float turn = (135 - 270 * std::min(v.rpm, 15300.0f) / 15000) / 57.29578f;
    g.draw(Layer::Bike, Blend::Solid, needle, plain,
           Copy(at * moveTo({(330 - 600) * PIXEL, 0, 0.0022f}) * turnZ(turn), red));
    put(square, plain, 330, 320, 40, 40, 0.0026f, {0.05f, 0.05f, 0.06f});
    number(speed, 1140, 210, 230, white);
    number(v.gear, 830, 510, 150, white);
    // The charger pushes harder the faster it turns, and only when it may breathe.
    const float boost = v.throttle * std::min(1.0f, v.rpm * v.rpm / (14000.0f * 14000));
    for (int i = 0; i < 10; i++)
      put(square, plain, 885 + 27 * float(i), 520, 20, 60, 0.0006f,
          boost * 10 > float(i) + 0.5f ? white : Color{0.05f, 0.05f, 0.06f});
    return;
  }
  // 45 blocks for 15,000 rpm. Close to the limit the whole bar flashes, together with the shift light.
  const bool flash = v.rpm > 0.95f * v.redline && std::fmod(time, 0.12f) < 0.06f;
  for (int i = 0; i < 45; i++) {
    const float from = float(i) * 1000 / 3;
    const bool lit = v.rpm > from + 160, hot = from >= v.redline - 700;
    const Color on = hot || v.rpm > 0.95f * v.redline ? red : Color{0.25f, 0.75f, 1.5f};
    put(square, plain, 72 + 24 * float(i), 95, 19, 90, 0.0006f,
        lit   ? (flash ? white : on)
        : hot ? Color{0.12f, 0.01f, 0.01f}
              : Color{0.02f, 0.03f, 0.05f});
  }
  number(speed, 770, 425, 260, white);
  number(v.gear, 1080, 440, 210, {1.4f, 0.75f, 0.12f});
  number(lean, 270, 450, 140, white, lean ? (v.lean > 0 ? 12 : 11) : -1);
}
