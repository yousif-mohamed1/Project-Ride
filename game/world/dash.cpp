#include "world/dash.hpp"

#include "native/road.hpp"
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
  for (int i = 0; i < 3; i++) faces[i] = add(dashPicture(i));
  darkDigits = add(digitPicture(true));
  for (int i = 0; i < 2; i++) turnSigns[i] = add(arrowPicture(i ? 1 : -1));
  digitLook = add(digitPicture());
  dialLook = add(dialNumbers());
  Look look;
  look.plain = 1;
  look.fog = 0;
  plain = g.addLook(look);
  square = g.addShape(plane(1, 1));
  Shape disc;  // 1 m across
  static const int AROUND = 48;
  disc.points.push_back({{0, 0, 0}, {0, 0, 1}, 0.5f, 0.5f});
  for (int i = 0; i <= AROUND; i++) {
    const float a = 6.2831853f * float(i) / AROUND, c = 0.5f * std::cos(a), s = 0.5f * std::sin(a);
    disc.points.push_back({{c, s, 0}, {0, 0, 1}, 0.5f + c, 0.5f - s});
    if (i) disc.corners.insert(disc.corners.end(), {0, unsigned(i), unsigned(i + 1)});
  }
  round = g.addShape(disc);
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
  if (kind == 2)
    put(round, faces[2], 600, 320, 640, 640, 0, white * 0.8f);
  else
    put(square, faces[kind], 600, 320, 1200, 640, 0, white);
  int letters = digitLook;
  const auto number = [&](int value, float right, float y, float high, Color color, int first = -1) {
    const float wide = high * 80 / 128;
    float x = right - wide / 2;
    do {
      put(digits[value % 10], letters, x, y, wide, high, 0.0006f, color);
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
  if (kind == 2) {
    const float turn = (135 - 270 * std::min(v.speed, 226.0f) / 220) / 57.29578f;
    g.draw(Layer::Bike, Blend::Solid, needle, plain, Copy(at * moveTo({0, 0, 0.0022f}) * turnZ(turn), red));
    put(round, plain, 600, 320, 60, 60, 0.0026f, {0.05f, 0.05f, 0.06f});
    const Color amber = {1.25f, 0.58f, 0.20f};
    put(square, plain, 600, 470, 250, 96, 0.0004f, amber);
    letters = darkDigits;
    number(v.gear, 535, 470, 78, amber);
    number(speed, 712, 470, 78, amber);
    return;
  }
  // 45 blocks for 15,000 rpm. Close to the limit the whole bar flashes, together with the shift light.
  const bool flash = v.rpm > 0.95f * v.redline && std::fmod(time, 0.12f) < 0.06f;
  for (int i = 0; i < 45; i++) {
    const float from = float(i) * 1000 / 3;
    const bool lit = v.rpm > from + 160, hot = from >= v.redline - 700;
    const Color on = hot || v.rpm > 0.95f * v.redline ? red : white;
    // Flat, then steep, then flat again. Its end stops above the gear.
    const float part = std::min(1.0f, float(i) / 38), high = 34 + 270 * part * part * (3 - 2 * part),
                foot = i >= 39 ? 340.0f : 508.0f, top = 508 - high;
    put(square, plain, 72 + 24 * float(i), (foot + top) / 2, 23.5f, foot - top, 0.0006f,
        lit   ? (flash ? white : on)
        : hot ? Color{0.16f, 0.012f, 0.012f}
              : Color{0.035f, 0.038f, 0.043f});
  }
  number(speed, 450, 125, 175, white);
  number(v.gear, 1132, 452, 165, white);
  number(lean, 1120, 90, 95, white, lean ? (v.lean > 0 ? 12 : 11) : -1);
}

// The road ahead, seen from above with us at the bottom, and how far it is to the next bend.
void Dash::drawPhone(Graphics& g, const Move& at, const DashValues& v) const {
  const auto put = [&](int shape, int look, float x, float y, float wide, float high, float above, Color color,
                       float turn = 0) {
    g.draw(Layer::Bike, Blend::Solid, shape, look,
           Copy(at * moveTo({x, y, above}) * turnZ(turn) * stretch({wide, high, 1}), color));
  };
  const Color pale = {0.62f, 0.95f, 1.05f}, grey = {0.035f, 0.055f, 0.08f};
  put(square, plain, 0, 0, PHONE_WIDE, PHONE_HIGH, 0, {0.008f, 0.014f, 0.024f});
  static const float STEP = 14, SCALE = 0.092f / 330;  // m on the road, and m on the screen for each of them
  const float low = -0.040f, side = PHONE_WIDE / 2 - 0.004f, high = 0.042f;
  // Fields along the road, so you can see that the map moves.
  for (int i = 0; i < 5; i++) {
    const float y = low + float(std::fmod(double(i) * 90 + 450 - std::fmod(v.distance, 450.0), 450.0)) * SCALE;
    if (y < high - 0.006f) put(square, plain, i % 2 ? 0.021f : -0.020f, y, 0.018f, 0.013f, 0.0003f, grey);
  }
  float x = 0, y = low;
  const double start = roadHeading(v.distance);
  for (int i = 0; i < 26; i++) {
    const float way = float(roadHeading(v.distance + (i + 0.5) * STEP) - start);
    const float dx = STEP * SCALE * std::sin(way), dy = STEP * SCALE * std::cos(way);
    if (std::abs(x + dx) > side || y + dy > high || y + dy < low - 0.012f) break;
    put(square, plain, x + dx / 2, y + dy / 2, 0.0022f, STEP * SCALE * 1.25f, 0.0006f, pale, -way);
    x += dx;
    y += dy;
  }
  put(round, plain, 0, low, 0.006f, 0.006f, 0.0010f, {1.2f, 1.25f, 1.3f});
  double away = 0;
  while (away < 2000 && std::abs(roadCurvature(v.distance + away)) < 1.0 / 450) away += 10;
  const bool right = roadCurvature(v.distance + away) > 0;
  put(square, turnSigns[right], -0.022f, 0.058f, 0.013f, 0.013f, 0.0004f, {0.9f, 0.9f, 0.9f});
  int metres = int(away);
  float end = 0.026f;
  do {
    put(digits[metres % 10], digitLook, end, 0.058f, 0.0075f, 0.012f, 0.0004f, {1, 1.03f, 1.08f});
    metres /= 10;
    end -= 0.0066f;
  } while (metres > 0);
  put(square, plain, 0, 0.0475f, PHONE_WIDE, 0.0006f, 0.0004f, grey);
  put(square, plain, 0, -0.066f, 0.022f, 0.0012f, 0.0004f, {0.5f, 0.52f, 0.55f});
}
