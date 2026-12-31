#include "ui/dashboard.hpp"
#include "ui/key_names.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

static const Ink WHITE = {}, YELLOW = {0xffb02e}, GREEN = {0x38d9a9};

void drawDashboard(Screen& s, const Ride& ride, const Options& options, bool muted) {
  const Bike& bike = ride.bike;
  static const char* CAMERAS[] = {"Chase", "Low", "Helmet"};
  // Letters over the picture get a dark edge, so they are readable on bright things.
  const auto text = [&](const std::string& words, float x, float y, int size, int weight, Ink ink = {},
                        float align = 0) {
    s.text(words, x, y + 1.5f, size, weight, {0x000000, 0.7f * ink.opacity}, align);
    return s.text(words, x, y, size, weight, ink, align);
  };
  float x = 20;
  const auto key = [&](Action what) { return keyName(options.keys.of(what)); };
  const auto next = [&](const std::string& key, const std::string& what) {
    x += text(key, x, 30, 14, 700) + 4;
    x += text(what, x, 30, 14, 400) + 14;
  };
  const std::pair<std::string, std::string> keys[] = {
      {"Esc", "menu and keys"},
      {key(DO_CAMERA), std::string("camera: ") + CAMERAS[options.camera]},
      {key(DO_ROAD), std::string("road: ") + (options.wet ? "wet" : "dry")},
      {key(DO_SOUND), std::string("sound: ") + (muted ? "off" : "on")}};
  if (options.night != AT_NIGHT) {  // small white letters cannot be read on a pale sky
    const Ink shade = {0x0b0e13, 0.45f};
    float wide = 0;
    for (const auto& [name, what] : keys) wide += s.widthOf(name, 14, 700) + s.widthOf(what, 14, 400) + 18;
    s.box(8, 10, wide + 10, 30, 8, shade);
    const float side = 55 + s.widthOf("000 km/h", 15, 600) + s.widthOf("0-100", 15, 400);
    s.box(s.width - side, 10, side - 8, 82, 8, shade);
  }
  for (const auto& [name, what] : keys) next(name, what);

  const auto record = [&](const char* name, const std::string& value, float y) {
    text(value, s.width - 20, y, 15, 600, WHITE, 1);
    text(name, s.width - 35 - s.widthOf("000 km/h", 15, 600), y, 15, 400, WHITE, 1);
  };
  record("0-100", ride.t100 > 0 ? number(ride.t100, 2) + " s" : "--", 32);
  record("0-200", ride.t200 > 0 ? number(ride.t200, 2) + " s" : "--", 56);
  record("Top", number(ride.top) + " km/h", 80);

  const float all = 600 * s.grow, middle = s.width / 2, left = middle - all / 2, low = s.height - 20;
  text(ride.hint(key(DO_GEAR_UP), key(DO_RESTART)), middle, low - 102, 16, 700, YELLOW, 0.5f);
  if (options.steering != KEYBOARD) {
    // Where the mouse is. The mark in the middle = no lean.
    s.box(middle - 168, low - 90, 336, 4, 2, {0xffffff, 0.25f});
    s.box(middle - 1.5f, low - 90, 3, 4, 0, WHITE);
    s.box(middle + 168 * float(ride.controls.input.steer) - 7, low - 95, 14, 14, 7, YELLOW);
  }
  s.box(left, low - 72, all, 12, 6, {0xffffff, 0.15f});
  const float revs = float(std::min(bike.rpm / ride.cfg.redlineRpm, 1.0));
  s.box(left, low - 72, all * revs, 12, 6, revs > 0.93f ? Ink{0xff4040} : GREEN);

  // Gear, speed, lean, rpm, tyres.
  static const float WIDE[] = {1, 1.6f, 1.2f, 1.5f, 2.1f};
  float start = left;
  const auto cell = [&](int i, const std::string& value, const std::string& unit, int size, Ink ink = {}) {
    const float wide = all * WIDE[i] / 7.4f;
    const float space = unit.empty() ? 0 : 5;
    // Measure both parts first, so together they stand in the middle.
    const float a = s.widthOf(value, size, size == 48 ? 700 : 400), b = s.widthOf(unit, 14, 400);
    const float at = start + (wide - a - space - b) / 2;
    text(value, at, low - 10, size, size == 48 ? 700 : 400, ink);
    if (!unit.empty()) text(unit, at + a + space, low - 10, 14, 400, {0xf2f4f8, 0.7f});
    start += wide;
  };
  const auto warm = [&](double heat) { return number(20 + ride.cfg.tyreWarmth + heat); };
  const double coldest = std::min(bike.frontHeat, bike.rearHeat), hottest = std::max(bike.frontHeat, bike.rearHeat);
  cell(0, number(bike.gear), "", 48, YELLOW);
  cell(1, number(bike.speed * 3.6), "km/h", 48);
  cell(2, number(std::abs(bike.lean) * 57.29578) + "\xB0", "lean", 26);
  cell(3, number(std::round(bike.rpm / 100) * 100), "rpm", 26);
  // Front and back. They grip best at the temperature in the settings.
  const bool cold = coldest < -22, hot = !cold && hottest > 35;
  cell(4, warm(bike.frontHeat) + " " + warm(bike.rearHeat),
       std::string("\xB0") + (cold  ? "C cold tyres"
                              : hot ? "C hot tyres"
                                    : "C tyres"),
       26,
       cold  ? Ink{0x7fb8ff}
       : hot ? Ink{0xff8a5c}
             : WHITE);
}
