// How the menu looks. What it does is in menu.cpp.
#include "ui/menu.hpp"

#include <algorithm>

static const Ink WHITE = {}, PALE = {0xf2f4f8, 0.8f}, YELLOW = {0xffb02e}, NIGHT = {0x05070d};

void Menu::draw(Screen& s, bool overRide) {
  width = s.width;
  height = s.height;
  grow = s.grow;
  const std::vector<Row> all = rows();
  const auto actions = buttons();
  const std::vector<Place> spots = places();
  if (overRide) s.box(0, 0, s.width, s.height, 0, {NIGHT.color, 0.35f});
  // A dark panel that fades out to the right.
  s.box(0, 0, panelEnd() - 60, s.height, 0, {NIGHT.color, 0.72f});
  for (int i = 0; i < 30; i++)
    s.box(panelEnd() - 60 + 4 * float(i), 0, 4, s.height, 0, {NIGHT.color, 0.72f * (1 - (float(i) + 0.5f) / 30)});
  const float left = LEFT, right = left + wide();
  static const char* TITLES[] = {"", "Garage", "Settings"};
  if (page == MAIN) {
    const float y = s.height * 0.2f;
    s.text("PROJECT RIDE", left, y + 50, 64, 700);
    s.box(left + 3, y + 72, 90, 5, 2, YELLOW);
  } else
    s.text(TITLES[page], left, 138, 44, 700);
  if (saveFailed) s.text("Your settings could not be saved. They stay until you quit.", left, 60, 17, 700, YELLOW);
  const auto edge = [&](float x, float top, float w, float h) {
    s.box(x - 4, top - 4, w + 8, h + 8, 9, WHITE);
    s.box(x - 1.5f, top - 1.5f, w + 3, h + 3, 7, {0x05070d});
  };
  bool pointing = byKeys;
  for (const Place& p : spots) pointing = pointing || p.has(mouseX, mouseY);

  for (const Place& p : spots) {
    const bool touched = p.has(mouseX, mouseY), here = byKeys && chosen == p.item;
    const size_t button = size_t(p.item) - all.size();
    if (page == MAIN) {
      const bool marked = here || (!byKeys && touched);
      const bool lit = marked || (!pointing && p.item == 0);  // Play, until you choose
      if (lit) s.box(p.x, p.y, p.w, 54, 6, {YELLOW.color, marked ? 1 : 0.85f});
      s.text(actions[button].first, left, p.y + 36, 26, 700, lit ? NIGHT : WHITE);
      continue;
    }
    if (p.item >= int(all.size())) {
      if (here) edge(p.x, p.y, p.w, p.h);
      s.box(p.x, p.y, p.w, p.h, 6,
            button == 0 ? Ink{YELLOW.color, touched ? 1 : 0.92f} : Ink{0xffffff, touched ? 0.28f : 0.18f});
      s.text(actions[button].first, p.x + p.w / 2, p.y + 35, 20, 700, button == 0 ? NIGHT : WHITE, 0.5f);
      continue;
    }
    const Row& row = all[size_t(p.item)];
    const int value = options->*row.value;
    if (p.choice <= 0) s.text(row.name, left, p.y + 26, 17, 400);
    if (p.choice < 0) {  // a slider
      const float from = p.x + 9, line = p.w - 18, part = float(value - row.low) / float(row.high - row.low);
      if (here) edge(from - 8, p.y + 6, line + 16, 28);
      s.box(from, p.y + 17, line, 6, 3, {0xffffff, 0.25f});
      s.box(from, p.y + 17, line * part, 6, 3, YELLOW);
      s.box(from + line * part - 9, p.y + 11, 18, 18, 9, YELLOW);
      s.text(number(value) + "%", right, p.y + 26, 17, 400, WHITE, 1);
      continue;
    }
    const bool on = value == p.choice;
    if (here && on) edge(p.x, p.y, p.w, p.h);
    s.box(p.x, p.y, p.w, p.h, 6, on ? YELLOW : Ink{0xffffff, touched ? 0.2f : 0.12f});
    const std::string word = row.choices[size_t(p.choice)];
    int size = 17;  // long words get smaller letters
    for (const int smaller : {16, 14})
      if (s.widthOf(word, size, 700) > p.w - 8) size = smaller;
    s.text(word, p.x + p.w / 2, p.y + 27, size, 700, on ? NIGHT : WHITE, 0.5f);
  }

  const float low = spots.back().y + spots.back().h;
  if (inGarage() && page != SETTINGS) {  // what the chosen bike does, measured with the real physics
    const Measured& m = numbers();
    const std::string facts =
        number(m.power) + " hp     0-100 in " + number(m.to100, 1) + " s     " + number(m.top) + " km/h";
    if (s.width > 1200) {
      const float x = s.width - 72, y = s.height - 116;
      s.text(chosenBike(*options).name, x, y, 44, 700, WHITE, 1);
      s.text(facts, x, y + 36, 20, 700, YELLOW, 1);
      s.text("Drag to look around", x, y + 66, 14, 400, PALE, 1);
    } else
      s.text(facts, left, page == MAIN ? s.height - 150 : spots.back().y - 46, 20, 700, YELLOW);
  }
  if (page != SETTINGS || low + 24 < s.height - 96) {  // the keys, when there is room
    static const char* LEAN[] = {"A/D", "Mouse", "Mouse + A/D"};
    using Help = std::vector<std::vector<std::pair<const char*, const char*>>>;
    const Help keys = {
        {{"W", "gas"},
         {"S", "brake"},
         {LEAN[options->steering], "lean"},
         {"E/Q", "gears"},
         {"Shift", "half gas/brake"}},
        {{"F", "clutch"}, {"Space", "+ gas or brake: lift a wheel"}, {"R", "restart"}, {"C", "camera"}, {"T", "road"}},
        {{"M", "sound"}, {"F11", "full screen"}, {"Esc", "this menu"}}};
    float y = s.height - 96;
    static const Help BUTTONS = {
        {{"RT", "gas"}, {"LT", "brake"}, {"Left stick", "lean"}, {"A/X", "gears"}, {"LB", "clutch"}},
        {{"RB", "+ gas or brake: lift a wheel"}, {"Y", "camera"}, {"Back", "restart"}},
        {{"Start", "this menu"}, {"B", "back"}, {"The keys", "work too"}}};
    for (const auto& line : hasPad ? BUTTONS : keys) {
      float x = left;
      for (const auto& [key, what] : line) {
        x += s.text(key, x, y + 14, 14, 700, PALE) + 5;
        x += s.text(what, x, y + 14, 14, 400, PALE) + 14;
      }
      y += 25;
    }
  }
}
