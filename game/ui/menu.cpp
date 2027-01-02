// What the menu does. How it looks is in menu_picture.cpp.
#include "ui/menu.hpp"

#include <algorithm>
#include <cmath>

static const int KEY_LINES = (ACTION_COUNT + 1) / 2;  // on the page with keys

std::vector<Menu::Row> Menu::rows() const {
  if (page == MAIN || page == KEYS) return {};
  if (page == GARAGE) {
    std::vector<const char*> bikes;
    for (int i = 0; i < bikeCount(); i++) bikes.push_back(bikeAt(i).name);
    return {{"Bike", &Options::bike, bikes},
            {"Suspension", &Options::suspension, {"Soft", "Normal", "Hard"}},
            {"Gearing", &Options::gearing, {"Quicker", "Normal", "More top speed"}},
            {"Engine", &Options::power, {"Rain, 70%", "Normal", "Tuned, 110%"}}};
  }
  std::vector<Row> all = {{"Steering", &Options::steering, {"Keyboard", "Mouse", "Both"}}};
  if (options->steering != KEYBOARD) {
    all.push_back({"Steering assist", &Options::assist, {"Off", "Light", "Strong"}});
    all.push_back({"Mouse sensitivity", &Options::sensitivity, {}, 10, 150, 5});
  }
  all.push_back({"Time of day", &Options::night, {"Day", "Night", "Gloomy", "Dusk", "Evening"}});
  all.push_back({"Road", &Options::wet, {"Dry", "Wet, raining"}});
  all.push_back({"Traffic", &Options::traffic, {"None", "Light", "Heavy"}});
  all.push_back({"Crashes", &Options::crashes, {"Off", "On", "No electronics"}});
  all.push_back({"Camera", &Options::camera, {"Chase", "Low", "Helmet"}});
  all.push_back({"Camera shake", &Options::shakeOff, {"On", "Off"}});
  all.push_back({"Numbers on screen", &Options::hud, {"Off", "On"}});
  if (canTrace) all.push_back({"Graphics", &Options::rays, {"Fast", "Ray traced"}});
  if (hasRecording) all.push_back({"Engine sound", &Options::recorded, {"Our own", "Recorded"}});
  all.push_back({"Sound volume", &Options::volume, {}, 0, 100, 5});
  return all;
}

std::vector<std::pair<std::string, std::function<void()>>> Menu::buttons() {
  const std::pair<std::string, std::function<void()>> go = {started ? "Continue" : "Play", [this] { play(); }};
  if (page == GARAGE) return {go, {"Back", [this] { show(MAIN); }}};
  if (page == SETTINGS) return {go, {"Back", [this] { show(MAIN); }}, {"Normal settings", [this] { useNormal(); }}};
  if (page == KEYS)
    return {go, {"Back", [this] { show(MAIN); }}, {"Normal keys", [this] {
                                                     options->keys = {};
                                                     changed = swapped = -1;
                                                     save();
                                                     onChange();
                                                   }}};
  std::vector<std::pair<std::string, std::function<void()>>> all = {go};
  if (started)
    all.push_back({"Restart", [this] {
                     onRestart();
                     play();
                   }});
  all.push_back({"Garage", [this] { show(GARAGE); }});
  all.push_back({"Settings", [this] { show(SETTINGS); }});
  all.push_back({"Keys", [this] { show(KEYS); }});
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
  dragging = waiting = changed = swapped = -1;
}

const Measured& Menu::numbers() {
  const std::vector<int> key = {options->bike, options->gearing, options->power};
  if (!measured.count(key)) measured[key] = measure(*options);
  return measured[key];
}

void Menu::change(const Row& row, int value) {
  if (options->*row.value == value) return;
  options->*row.value = value;
  if (dragging < 0) save();  // a slider is saved when you let go
  onChange();
}

void Menu::save() { saveFailed = onSave && !onSave(); }

// Everything on the settings page. The garage keeps its bike.
void Menu::useNormal() {
  const Options normal;
  for (const Row& row : rows()) options->*row.value = normal.*row.value;
  // With the keyboard these two are not on the page.
  options->assist = normal.assist;
  options->sensitivity = normal.sensitivity;
  options->keys = normal.keys;
  save();
  onChange();
}

void Menu::play() {
  open = false;
  started = true;
  page = MAIN;
  held = free = byKeys = false;
  chosen = 0;
  dragging = waiting = -1;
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
  const float from = LEFT + 158 * grow, wide = LEFT + this->wide() - from;
  // A long page has its lines closer together, or its buttons would not fit.
  const float next = page == SETTINGS ? std::min(52.0f, (height - 292) / float(all.size())) : 52;
  float y = 180;
  for (int i = 0; i < int(all.size()); i++, y += next) {
    const int count = int(all[size_t(i)].choices.size());
    if (count == 0) {  // a slider: 9 more on both sides, for its round handle
      made.push_back({from - 9, y, wide - 60 + 18, 40, i, -1});
      continue;
    }
    const int line = count > 4 ? 2 : count;  // choices on a line
    const float gap = 8, one = (wide - gap * float(line - 1)) / float(line);
    for (int c = 0; c < count; c++) {
      if (c > 0 && c % line == 0) y += 52;
      made.push_back({from + (one + gap) * float(c % line), y, one, 42, i, c});
    }
  }
  if (page == KEYS) {  // two columns
    const float column = (this->wide() - 16) / 2;
    for (int i = 0; i < ACTION_COUNT; i++) {
      const float x = LEFT + (i < KEY_LINES ? 0 : column + 16) + 0.5f * column;
      made.push_back({x, 180 + 52 * float(i % KEY_LINES), 0.5f * column, 42, i, 0});
    }
    y += 52 * float(KEY_LINES) + 40;  // and room for a line of text
  }
  y += numbersInPanel() ? 68 : 24;
  float x = LEFT;
  const int first = buttonCount == 2 ? 2 : 1;  // how much wider Play is
  const float unit = (this->wide() - 12 * float(buttonCount - 1)) / float(buttonCount - 1 + first);
  for (int i = 0; i < buttonCount; i++) {
    const float w = i == 0 ? float(first) * unit : unit;
    made.push_back({x, y, w, 56, rowCount() + i, -1});
    x += w + 12;
  }
  return made;
}

void Menu::press(const Place& place) {
  const auto all = rows();
  if (place.item >= rowCount())
    buttons()[size_t(place.item - rowCount())].second();
  else if (page == KEYS)
    waiting = place.item;
  else if (place.choice >= 0)
    change(all[size_t(place.item)], place.choice);
}

void Menu::changeKey(int key) {
  if (key != KEY_ESC && !KeyMap::allowed(key)) return;
  const int action = waiting;
  waiting = -1;
  if (key == KEY_ESC) return;
  swapped = options->keys.give(action, key);
  changed = action;
  save();
  onChange();
}

void Menu::key(int key, bool shift, bool again) {
  if (again && (waitsForKey() || key == KEY_ESC || key == KEY_ENTER || key == KEY_SPACE)) return;
  if (waitsForKey()) {
    changeKey(key);
    return;
  }
  if (key == KEY_ESC) {
    if (page != MAIN)
      show(MAIN);
    else if (started)
      play();
    return;
  }
  const bool enter = key == KEY_ENTER || key == KEY_SPACE;
  if (!enter && key != KEY_TAB && key != KEY_UP && key != KEY_DOWN && key != KEY_LEFT && key != KEY_RIGHT) return;
  const int rowsHere = rowCount(), count = rowsHere + int(buttons().size());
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
  const bool button = chosen >= rowsHere;
  if (enter && button) {
    buttons()[size_t(chosen - rowsHere)].second();
    return;
  }
  const bool back = key == KEY_UP || (key == KEY_TAB && shift) || (button && key == KEY_LEFT);
  if (back || key == KEY_DOWN || key == KEY_TAB || (button && key == KEY_RIGHT)) {
    chosen = (chosen + (back ? -1 : 1) + count) % count;
    return;
  }
  if (page == KEYS) {
    if (enter)
      waiting = chosen;
    else if (key == KEY_LEFT && chosen >= KEY_LINES)
      chosen -= KEY_LINES;
    else if (key == KEY_RIGHT && chosen < KEY_LINES)
      chosen = std::min(chosen + KEY_LINES, rowsHere - 1);
    return;
  }
  const Row row = rows()[size_t(chosen)];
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
    if (dragging >= 0) save();
    dragging = -1;
    free = false;
  }
  if (click) {
    free = x > panelEnd();
    waiting = -1;
  }
  const auto all = rows();
  for (const Place& place : places()) {
    const bool slider = place.item < rowCount() && place.choice < 0;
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
