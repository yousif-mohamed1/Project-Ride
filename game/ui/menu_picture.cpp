// How the menu looks. What it does is in menu.cpp.
#include "ui/key_names.hpp"
#include "version.hpp"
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
  static const char* TITLES[] = {"", "Garage", "Settings", "Keys"};
  if (page == MAIN) {
    const float y = s.height * 0.2f;
    s.text("PROJECT RIDE", left, y + 50, 64, 700);
    s.box(left + 3, y + 72, 90, 5, 2, YELLOW);
    if (!started) s.text(std::string("Version ") + GAME_VERSION, s.width - 72, 48, 14, 400, PALE, 1);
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
    const int button = p.item - rowCount();
    if (page == MAIN) {
      const bool marked = here || (!byKeys && touched);
      const bool lit = marked || (!pointing && p.item == 0);  // Play, until you choose
      if (lit) s.box(p.x, p.y, p.w, 54, 6, {YELLOW.color, marked ? 1 : 0.85f});
      s.text(actions[size_t(button)].first, left, p.y + 36, 26, 700, lit ? NIGHT : WHITE);
      continue;
    }
    if (button >= 0) {
      if (here) edge(p.x, p.y, p.w, p.h);
      s.box(p.x, p.y, p.w, p.h, 6,
            button == 0 ? Ink{YELLOW.color, touched ? 1 : 0.92f} : Ink{0xffffff, touched ? 0.28f : 0.18f});
      s.text(actions[size_t(button)].first, p.x + p.w / 2, p.y + 35, 20, 700, button == 0 ? NIGHT : WHITE, 0.5f);
      continue;
    }
    if (page == KEYS) {
      if (here) edge(p.x, p.y, p.w, p.h);
      drawKeyRow(s, p);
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
  if (inGarage() && page != SETTINGS && page != KEYS) {  // what the chosen bike does, measured with the real physics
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
  if (page == KEYS) {
    const auto now = [&](int action) {
      return std::string(ACTIONS[action].name) + " is now " + keyName(options->keys.of(action)) + ".";
    };
    std::string line = "The arrow keys work too, while they are free. Esc is fixed.";
    if (waitsForKey())
      line = std::string("Press the new key for: ") + ACTIONS[waiting].name + ". Esc keeps the old one.";
    else if (changed >= 0)
      line = now(changed) + (swapped >= 0 ? " " + now(swapped) : "");
    s.text(line, left, spots.back().y - 34, 14, 700, waitsForKey() || changed >= 0 ? YELLOW : PALE);
  }
  if (page != SETTINGS || low + 24 < s.height - 96) drawHelp(s);  // when there is room
}

void Menu::drawKeyRow(Screen& s, const Place& p) const {
  const bool now = waiting == p.item, touched = p.has(mouseX, mouseY);
  s.text(ACTIONS[p.item].name, p.x - p.w, p.y + 26, 17, 400);
  s.box(p.x, p.y, p.w, p.h, 6, now ? YELLOW : Ink{0xffffff, touched ? 0.2f : 0.12f});
  const std::string word = now ? "Press a key" : keyName(options->keys.of(p.item));
  s.text(word, p.x + p.w / 2, p.y + 27, s.widthOf(word, 17, 700) > p.w - 8 ? 14 : 17, 700, now ? NIGHT : WHITE, 0.5f);
}

// The keys or the buttons of the controller, on as many lines as they need.
void Menu::drawHelp(Screen& s) const {
  const auto key = [&](Action what) { return keyName(options->keys.of(what)); };
  const std::string lean = key(DO_LEFT) + "/" + key(DO_RIGHT);
  using Help = std::vector<std::pair<std::string, const char*>>;
  const Help keys = {{key(DO_GAS), "gas"},
                     {key(DO_BRAKE), "brake"},
                     {options->steering == KEYBOARD ? lean
                      : options->steering == MOUSE  ? "Mouse"
                                                    : "Mouse + " + lean,
                      "lean"},
                     {key(DO_GEAR_UP) + "/" + key(DO_GEAR_DOWN), "gears"},
                     {key(DO_HALF), "half gas/brake"},
                     {key(DO_CLUTCH), "clutch"},
                     {key(DO_LIFT), "+ gas or brake: lift a wheel"},
                     {key(DO_RESTART), "restart"},
                     {key(DO_CAMERA), "camera"},
                     {key(DO_ROAD), "road"},
                     {key(DO_SOUND), "sound"},
                     {"F11", "full screen"},
                     {"Esc", "this menu"}};
  static const Help BUTTONS = {{"RT", "gas"},    {"LT", "brake"},         {"Left stick", "lean"},
                               {"A/X", "gears"}, {"LB", "clutch"},        {"RB", "+ gas or brake: lift a wheel"},
                               {"Y", "camera"},  {"Back", "restart"},     {"Start", "this menu"},
                               {"B", "back"},    {"The keys", "work too"}};
  const Help& help = hasPad ? BUTTONS : keys;
  std::vector<std::pair<float, int>> spots;  // where each one starts, and on which line
  float x = 0;
  int line = 0;
  for (const auto& [name, what] : help) {
    const float w = s.widthOf(name, 14, 700) + 5 + s.widthOf(what, 14, 400);
    if (x > 0 && x + w > wide()) {
      x = 0;
      line++;
    }
    spots.push_back({LEFT + x, line});
    x += w + 14;
  }
  for (size_t i = 0; i < help.size(); i++) {
    const float at = spots[i].first, y = s.height - 32 - 25 * float(line - spots[i].second);
    s.text(help[i].second, at + s.text(help[i].first, at, y, 14, 700, PALE) + 5, y, 14, 400, PALE);
  }
}
