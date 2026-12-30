#include "ui/menu.hpp"

#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

static const Ink WHITE = {}, PALE = {0xf2f4f8, 0.8f}, YELLOW = {0xffb02e}, GREEN = {0x38d9a9}, NIGHT = {0x05070d};

static const float LEFT = 72, PANEL = 704;  // where the words of the menu start, and where it ends

static std::string number(double value, int digits = 0) {
  char text[32];
  snprintf(text, sizeof text, "%.*f", digits, value);
  return text;
}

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
  const auto next = [&](const char* key, const std::string& what) {
    x += text(key, x, 30, 14, 700) + 4;
    x += text(what, x, 30, 14, 400) + 14;
  };
  next("Esc", "menu and keys");
  next("C", std::string("camera: ") + CAMERAS[options.camera]);
  next("T", std::string("road: ") + (options.wet ? "wet" : "dry"));
  next("M", std::string("sound: ") + (muted ? "off" : "on"));

  const auto record = [&](const char* name, const std::string& value, float y) {
    text(value, s.width - 20, y, 15, 600, WHITE, 1);
    text(name, s.width - 105, y, 15, 400, WHITE, 1);
  };
  record("0-100", ride.t100 > 0 ? number(ride.t100, 2) + " s" : "--", 32);
  record("0-200", ride.t200 > 0 ? number(ride.t200, 2) + " s" : "--", 56);
  record("Top", number(ride.top) + " km/h", 80);

  const float middle = s.width / 2, left = middle - 280, low = s.height - 20;
  text(ride.hint(), middle, low - 102, 16, 700, YELLOW, 0.5f);
  if (options.steering != KEYBOARD) {
    // Where the mouse is. The mark in the middle = no lean.
    s.box(middle - 168, low - 90, 336, 4, 2, {0xffffff, 0.25f});
    s.box(middle - 1.5f, low - 90, 3, 4, 0, WHITE);
    s.box(middle + 168 * float(ride.controls.input.steer) - 7, low - 95, 14, 14, 7, YELLOW);
  }
  s.box(left, low - 72, 560, 12, 6, {0xffffff, 0.15f});
  const float revs = float(std::min(bike.rpm / ride.cfg.redlineRpm, 1.0));
  s.box(left, low - 72, 560 * revs, 12, 6, revs > 0.93f ? Ink{0xff4040} : GREEN);

  // Gear, speed, lean, rpm, tyres.
  static const float WIDE[] = {1, 1.6f, 1.2f, 1.5f, 1.5f};
  float start = left;
  const auto cell = [&](int i, const std::string& value, const std::string& unit, int size, Ink ink = {}) {
    const float wide = 560 * WIDE[i] / 6.8f;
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
  cell(4, warm(bike.frontHeat) + " " + warm(bike.rearHeat),
       "\xB0"
       "C tyres",
       26,
       coldest < -22  ? Ink{0x7fb8ff}
       : hottest > 35 ? Ink{0xff8a5c}
                      : WHITE);
}

// The choices are kept in a small text file: a name and a number on each line.
static const struct {
  const char* name;
  int Options::* value;
  int low, high;
} SAVED[] = {{"steering", &Options::steering, 0, 2},
             {"assist", &Options::assist, 0, 2},
             {"sensitivity", &Options::sensitivity, 10, 150},
             {"wet", &Options::wet, 0, 1},
             {"traffic", &Options::traffic, 0, 2},
             {"crashes", &Options::crashes, 0, 2},
             {"camera", &Options::camera, 0, 2},
             {"shakeOff", &Options::shakeOff, 0, 1},
             {"recorded", &Options::recorded, 0, 1},
             {"volume", &Options::volume, 0, 100},
             {"rays", &Options::rays, 0, 1},
             {"bike", &Options::bike, 0, 4},
             {"suspension", &Options::suspension, 0, 2},
             {"gearing", &Options::gearing, 0, 2},
             {"power", &Options::power, 0, 2}};

static std::wstring optionsFile(bool make) {
  wchar_t folder[MAX_PATH] = {};
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, folder))) return L"";
  const std::wstring mine = std::wstring(folder) + L"\\Project Ride";
  if (make) CreateDirectoryW(mine.c_str(), nullptr);
  return mine + L"\\options.txt";
}

Options loadOptions() {
  Options options;
  if (FILE* file = _wfopen(optionsFile(false).c_str(), L"r")) {
    char name[32];
    int value;
    while (fscanf(file, "%31s %d", name, &value) == 2) {
      for (const auto& s : SAVED)
        if (!strcmp(name, s.name) && value >= s.low && value <= s.high) options.*s.value = value;
    }
    fclose(file);
  }
  return options;
}

void saveOptions(const Options& options) {
  if (FILE* file = _wfopen(optionsFile(true).c_str(), L"w")) {
    for (const auto& s : SAVED) fprintf(file, "%s %d\n", s.name, options.*s.value);
    fclose(file);
  }
}

std::vector<Menu::Row> Menu::rows() const {
  if (page == MAIN) return {};
  if (page == GARAGE)
    return {{"Bike", &Options::bike, {"Supercharged 1000", "Superbike 1000", "Sport 600", "Ninja H2R", "S 1000 RR"}},
            {"Suspension", &Options::suspension, {"Soft", "Normal", "Hard"}},
            {"Gearing", &Options::gearing, {"Quicker", "Normal", "More top speed"}},
            {"Engine", &Options::power, {"Rain, 70%", "Normal", "Tuned, 110%"}}};
  std::vector<Row> all = {{"Steering", &Options::steering, {"Keyboard", "Mouse", "Both"}}};
  if (options->steering != KEYBOARD) {
    all.push_back({"Steering assist", &Options::assist, {"Off", "Light", "Strong"}});
    all.push_back({"Mouse sensitivity", &Options::sensitivity, {}, 10, 150, 5});
  }
  all.push_back({"Road", &Options::wet, {"Dry", "Wet, raining"}});
  all.push_back({"Traffic", &Options::traffic, {"None", "Light", "Heavy"}});
  all.push_back({"Crashes", &Options::crashes, {"Off", "On", "On, no electronics"}});
  all.push_back({"Camera", &Options::camera, {"Chase", "Low", "Helmet"}});
  all.push_back({"Camera shake", &Options::shakeOff, {"On", "Off"}});
  if (canTrace) all.push_back({"Graphics", &Options::rays, {"Fast", "Ray traced"}});
  if (hasRecording) all.push_back({"Engine sound", &Options::recorded, {"Our own", "Recorded"}});
  all.push_back({"Sound volume", &Options::volume, {}, 0, 100, 5});
  return all;
}

std::vector<std::pair<std::string, std::function<void()>>> Menu::buttons() {
  const std::pair<std::string, std::function<void()>> go = {started ? "Continue" : "Play", [this] { play(); }};
  if (page != MAIN) return {go, {"Back", [this] { show(MAIN); }}};
  std::vector<std::pair<std::string, std::function<void()>>> all = {go};
  if (started)
    all.push_back({"Restart", [this] {
                     onRestart();
                     play();
                   }});
  all.push_back({"Garage", [this] { show(GARAGE); }});
  all.push_back({"Settings", [this] { show(SETTINGS); }});
  if (started)
    all.push_back({"Start menu", [this] {
                     onRestart();
                     started = false;
                     show(MAIN);
                   }});
  all.push_back({"Quit game", [this] { onQuit(); }});
  return all;
}

// Going back, the keys stay on the button you came from.
void Menu::show(Page next) {
  const Page from = page;
  page = next;
  chosen = next != MAIN || from == MAIN ? 0 : (started ? 1 : 0) + int(from);
  dragging = -1;
}

const Measured& Menu::numbers() {
  const std::vector<int> key = {options->bike, options->gearing, options->power};
  if (!measured.count(key)) measured[key] = measure(*options);
  return measured[key];
}

void Menu::change(const Row& row, int value) {
  if (options->*row.value == value) return;
  options->*row.value = value;
  saveOptions(*options);
  onChange();
}

void Menu::play() {
  open = false;
  started = true;
  page = MAIN;
  held = pressed = free = false;
  chosen = dragging = -1;
  onPlay();
}

void Menu::pause() {
  if (open || !started) return;
  open = true;
  chosen = -1;
  onPause();
}

void Menu::key(int key, bool shift) {
  if (key == KEY_ESC) {
    if (page != MAIN)
      show(MAIN);
    else if (started)
      play();
    return;
  }
  const auto all = rows();
  const auto actions = buttons();
  const int count = int(all.size() + actions.size());
  if (chosen < 0) chosen = page == MAIN ? 0 : int(all.size());  // Play
  if (key == KEY_ENTER || key == KEY_SPACE) {
    const int button = chosen - int(all.size());
    actions[size_t(std::max(0, button))].second();
    return;
  }
  const bool button = chosen >= int(all.size());
  const bool back = key == KEY_UP || (key == KEY_TAB && shift) || (button && key == KEY_LEFT);
  if (back || key == KEY_DOWN || key == KEY_TAB || (button && key == KEY_RIGHT)) {
    byKeys = true;
    chosen = (chosen + (back ? -1 : 1) + count) % count;
  } else if (key == KEY_LEFT || key == KEY_RIGHT) {
    byKeys = true;
    const Row& row = all[size_t(chosen)];
    const int way = key == KEY_RIGHT ? 1 : -1, value = options->*row.value;
    if (row.choices.empty())
      change(row, std::clamp(value + way * row.step, row.low, row.high));
    else
      change(row, std::clamp(value + way, 0, int(row.choices.size()) - 1));
  }
}

void Menu::mouse(float x, float y, bool down) {
  if (std::hypot(x - mouseX, y - mouseY) > 1) byKeys = false;
  mouseX = x;
  mouseY = y;
  if (down && !held) {
    pressed = true;
    free = x > PANEL;
  }
  held = down;
  if (!down) {
    dragging = -1;
    free = false;
  }
}

void Menu::draw(Screen& s, bool overRide) {
  const std::vector<Row> all = rows();
  auto actions = buttons();
  if (overRide) s.box(0, 0, s.width, s.height, 0, {NIGHT.color, 0.35f});
  // A dark panel that fades out to the right.
  s.box(0, 0, PANEL - 60, s.height, 0, {NIGHT.color, 0.72f});
  for (int i = 0; i < 30; i++)
    s.box(PANEL - 60 + 4 * float(i), 0, 4, s.height, 0, {NIGHT.color, 0.72f * (1 - (float(i) + 0.5f) / 30)});
  const float left = LEFT, right = left + 560;
  const auto lines = [](const Row& row) {
    return row.choices.size() > 3 ? (row.choices.size() + 2) / 3 : 1;
  };  // three choices on a line
  static const char* TITLES[] = {"", "Garage", "Settings"};
  float y = 96;
  const auto over = [&](float x, float top, float w, float h) {
    return mouseX >= x && mouseX < x + w && mouseY >= top && mouseY < top + h;
  };
  const auto edge = [&](float x, float top, float w, float h) {
    s.box(x - 4, top - 4, w + 8, h + 8, 9, WHITE);
    s.box(x - 1.5f, top - 1.5f, w + 3, h + 3, 7, {0x05070d});
  };
  const bool click = pressed;
  pressed = false;
  std::function<void()> then;  // after the drawing, because it can change the rows

  if (page == MAIN) {
    y = s.height * 0.2f;
    s.text("PROJECT RIDE", left, y + 50, 64, 700);
    s.box(left + 3, y + 72, 90, 5, 2, YELLOW);
    y += 130;
    for (size_t i = 0; i < actions.size(); i++, y += 60) {
      const bool touched = over(left - 18, y, 420, 54), here = byKeys ? chosen == int(i) : touched;
      const bool lit =
          here || (!byKeys && i == 0 &&
                   !over(left - 18, s.height * 0.2f + 130, 420, 60 * float(actions.size())));  // Play, until you choose
      if (lit) {
        s.box(left - 18, y, 420, 54, 6, {YELLOW.color, here ? 1 : 0.85f});
      }
      s.text(actions[i].first, left, y + 36, 26, 700, lit ? NIGHT : WHITE);
      if (click && touched) then = actions[i].second;
    }
  } else {
    s.text(TITLES[page], left, y + 42, 44, 700);
    y += 84;
  }
  for (size_t i = 0; i < all.size(); y += 52 * float(lines(all[i])), i++) {
    const Row& row = all[i];
    const int value = options->*row.value;
    s.text(row.name, left, y + 26, 17, 400);
    const float from = left + 158, wide = right - from;
    const bool here = byKeys && chosen == int(i);
    if (row.choices.empty()) {  // a slider
      const float line = wide - 60, part = float(value - row.low) / float(row.high - row.low);
      if (here) edge(from - 8, y + 6, line + 16, 28);
      s.box(from, y + 17, line, 6, 3, {0xffffff, 0.25f});
      s.box(from, y + 17, line * part, 6, 3, YELLOW);
      s.box(from + line * part - 9, y + 11, 18, 18, 9, YELLOW);
      s.text(number(value) + "%", right, y + 26, 17, 400, WHITE, 1);
      if (click && over(from - 9, y, line + 18, 40)) dragging = int(i);
      if (held && dragging == int(i)) {
        const float want = std::clamp((mouseX - from) / line, 0.0f, 1.0f) * float(row.high - row.low);
        const int next = row.low + int(std::lround(want / float(row.step))) * row.step;
        then = [this, row, next] { change(row, next); };
      }
      continue;
    }
    const float gap = 8, many = float(std::min(row.choices.size(), size_t(3))), one = (wide - gap * (many - 1)) / many;
    for (size_t c = 0; c < row.choices.size(); c++) {
      const float x = from + (one + gap) * float(c % 3), top = y + 52 * float(c / 3);
      const bool on = value == int(c), touched = over(x, top, one, 42);
      if (here && on) edge(x, top, one, 42);
      s.box(x, top, one, 42, 6, on ? YELLOW : Ink{0xffffff, touched ? 0.2f : 0.12f});
      int size = 17;  // long words get smaller letters
      for (const int smaller : {16, 14})
        if (s.widthOf(row.choices[c], size, 700) > one - 8) size = smaller;
      s.text(row.choices[c], x + one / 2, top + 27, size, 700, on ? NIGHT : WHITE, 0.5f);
      if (click && touched) then = [this, row, c] { change(row, int(c)); };
    }
  }
  if (inGarage() && page != SETTINGS) {  // what the chosen bike does, measured with the real physics
    const Measured& m = numbers();
    static const char* BIKES[] = {"Supercharged 1000", "Superbike 1000", "Sport 600", "Ninja H2R", "S 1000 RR"};
    const float x = s.width - 72, low = s.height - 116;
    if (s.width > 1200) {
      s.text(BIKES[options->bike], x, low, 44, 700, WHITE, 1);
      s.text(number(m.power) + " hp     0-100 in " + number(m.to100, 1) + " s     " + number(m.top) + " km/h", x,
             low + 36, 20, 700, YELLOW, 1);
      s.text("Drag to look around", x, low + 66, 14, 400, PALE, 1);
    } else
      s.text(number(m.power) + " hp     0-100 in " + number(m.to100, 1) + " s     " + number(m.top) + " km/h", left,
             (page == MAIN ? s.height - 150 : y + 22), 20, 700, YELLOW);
    if (page != MAIN && s.width <= 1200) y += 44;
  }
  if (page != MAIN) {
    y += 24;
    float x = left;
    const float unit = (560 - 12 * float(actions.size() - 1)) / float(actions.size() + 1);
    for (size_t i = 0; i < actions.size(); i++) {
      const float wide = i == 0 ? 2 * unit : unit;
      const bool touched = over(x, y, wide, 56);
      if (byKeys && chosen == int(all.size() + i)) edge(x, y, wide, 56);
      s.box(x, y, wide, 56, 6,
            i == 0 ? Ink{YELLOW.color, touched ? 1 : 0.92f} : Ink{0xffffff, touched ? 0.28f : 0.18f});
      s.text(actions[i].first, x + wide / 2, y + 35, 20, 700, i == 0 ? NIGHT : WHITE, 0.5f);
      if (click && touched) then = actions[i].second;
      x += wide + 12;
    }
  }
  if (page != SETTINGS || y + 56 + 24 < s.height - 96) {  // the keys, when there is room
    static const char* LEAN[] = {"A/D", "Mouse", "Mouse + A/D"};
    const std::vector<std::vector<std::pair<const char*, const char*>>> keys = {
        {{"W", "gas"},
         {"S", "brake"},
         {LEAN[options->steering], "lean"},
         {"E/Q", "gears"},
         {"Shift", "half gas/brake"}},
        {{"F", "clutch"}, {"Space", "+ gas or brake: lift a wheel"}, {"R", "restart"}, {"C", "camera"}, {"T", "road"}},
        {{"M", "sound"}, {"F11", "full screen"}, {"Esc", "this menu"}}};
    y = s.height - 96;
    for (const auto& line : keys) {
      float x = left;
      for (const auto& [key, what] : line) {
        x += s.text(key, x, y + 14, 14, 700, PALE) + 5;
        x += s.text(what, x, y + 14, 14, 400, PALE) + 14;
      }
      y += 25;
    }
  }
  if (then) then();
}
