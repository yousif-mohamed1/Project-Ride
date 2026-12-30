// What the menu does. How it looks is in menu_picture.cpp.
#include "ui/menu.hpp"

#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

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
  held = free = byKeys = false;
  chosen = 0;
  dragging = -1;
  onPlay();
}

void Menu::pause() {
  if (open || !started) return;
  open = true;
  chosen = 0;
  byKeys = false;
  mouseX = mouseY = -1;  // the mouse may have moved since
  onPause();
}

// The wide words of a page stand on the left, and what you can press on the right of them.
std::vector<Menu::Place> Menu::places() {
  const std::vector<Row> all = rows();
  const int buttonCount = int(buttons().size());
  std::vector<Place> made;
  if (page == MAIN) {
    for (int i = 0; i < buttonCount; i++)
      made.push_back({LEFT - 18, height * 0.2f + 130 + 60 * float(i), 420, 60, i, -1});
    return made;
  }
  const float from = LEFT + 158, wide = LEFT + WIDE - from;
  float y = 180;
  for (int i = 0; i < int(all.size()); i++, y += 52) {
    const int count = int(all[size_t(i)].choices.size());
    if (count == 0) {  // a slider: 9 more on both sides, for its round handle
      made.push_back({from - 9, y, wide - 60 + 18, 40, i, -1});
      continue;
    }
    const int line = std::min(count, 3);  // three choices on a line
    const float gap = 8, one = (wide - gap * float(line - 1)) / float(line);
    for (int c = 0; c < count; c++) {
      if (c > 0 && c % line == 0) y += 52;
      made.push_back({from + (one + gap) * float(c % line), y, one, 42, i, c});
    }
  }
  y += numbersInPanel() ? 68 : 24;
  float x = LEFT;
  const float unit = (WIDE - 12 * float(buttonCount - 1)) / float(buttonCount + 1);
  for (int i = 0; i < buttonCount; i++) {
    const float w = i == 0 ? 2 * unit : unit;
    made.push_back({x, y, w, 56, int(all.size()) + i, -1});
    x += w + 12;
  }
  return made;
}

void Menu::press(const Place& place) {
  const auto all = rows();
  if (place.item >= int(all.size()))
    buttons()[size_t(place.item) - all.size()].second();
  else if (place.choice >= 0)
    change(all[size_t(place.item)], place.choice);
}

void Menu::key(int key, bool shift) {
  if (key == KEY_ESC) {
    if (page != MAIN)
      show(MAIN);
    else if (started)
      play();
    return;
  }
  const bool enter = key == KEY_ENTER || key == KEY_SPACE;
  if (!enter && key != KEY_TAB && key != KEY_UP && key != KEY_DOWN && key != KEY_LEFT && key != KEY_RIGHT) return;
  const auto all = rows();
  const int count = int(all.size() + buttons().size());
  chosen = std::min(chosen, count - 1);  // the mouse may have taken rows away
  if (!byKeys) {                         // the keys go on from what the mouse points at
    byKeys = true;
    chosen = 0;
    bool pointing = false;
    for (const Place& place : places()) {
      if (!place.has(mouseX, mouseY)) continue;
      if (enter) {
        press(place);
        return;
      }
      chosen = place.item;
      pointing = true;
    }
    if (!pointing && page != MAIN) return;  // nothing was marked: only show the mark
  }
  const bool button = chosen >= int(all.size());
  if (enter && button) {
    buttons()[size_t(chosen) - all.size()].second();
    return;
  }
  const bool back = key == KEY_UP || (key == KEY_TAB && shift) || (button && key == KEY_LEFT);
  if (back || key == KEY_DOWN || key == KEY_TAB || (button && key == KEY_RIGHT)) {
    chosen = (chosen + (back ? -1 : 1) + count) % count;
    return;
  }
  const Row& row = all[size_t(chosen)];
  const int way = key == KEY_LEFT ? -1 : 1, value = options->*row.value, last = int(row.choices.size()) - 1;
  if (enter && !row.choices.empty())
    change(row, value == last ? 0 : value + 1);  // Enter goes round all the choices
  else if (!enter && row.choices.empty())
    change(row, std::clamp(value + way * row.step, row.low, row.high));
  else if (!enter)
    change(row, std::clamp(value + way, 0, last));
}

void Menu::mouse(float x, float y, bool down) {
  if (std::hypot(x - mouseX, y - mouseY) > 1) byKeys = false;
  mouseX = x;
  mouseY = y;
  const bool click = down && !held;
  held = down;
  if (!down) {
    dragging = -1;
    free = false;
  }
  if (click) free = x > PANEL;
  const auto all = rows();
  for (const Place& place : places()) {
    const bool slider = place.item < int(all.size()) && place.choice < 0;
    if (click && place.has(x, y)) {
      if (!slider) {
        press(place);
        return;
      }
      dragging = place.item;
    }
    if (slider && dragging == place.item) {
      const Row& row = all[size_t(place.item)];
      const float part = std::clamp((x - place.x - 9) / (place.w - 18), 0.0f, 1.0f);
      const float want = part * float(row.high - row.low);
      change(row, row.low + int(std::lround(want / float(row.step))) * row.step);
    }
  }
}
