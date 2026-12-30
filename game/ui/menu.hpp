// The menu with its garage.
#pragma once

#include "play/controls.hpp"
#include "ui/screen.hpp"

#include <functional>
#include <map>

class Menu {
 public:
  Options* options = nullptr;
  std::function<void()> onChange, onPlay, onPause, onRestart, onQuit;
  std::function<bool()> onSave;  // keep the choices. false: it did not work
  bool open = true, started = false, hasRecording = false, canTrace = false;
  bool hasPad = false;  // a controller is connected
  bool saveFailed = false;
  bool free = false;  // the mouse is pulling on nothing
  enum Page { MAIN, GARAGE, SETTINGS, KEYS } page = MAIN;
  bool waitsForKey() const { return waiting >= 0; }
  bool inGarage() const { return !started || page == GARAGE; }

  void pause();
  void play();
  void key(int key, bool shift, bool again = false);  // again: Windows repeats a key that is held
  void draw(Screen& s, bool overRide);                // overRide: the road is behind it, not the garage
  void show(Page next);
  void save();  // after a choice was changed somewhere else
  void warmUp() { numbers(); }
  float width = 1536, height = 864, grow = 1;  // of the last picture, see Screen
  // The mouse, in the sizes of Screen. held: the button is down.
  void mouse(float x, float y, bool held);

 private:
  struct Row {
    const char* name;
    int Options::* value;
    std::vector<const char*> choices;
    int low = 0, high = 0, step = 0;
  };
  std::vector<Row> rows() const;
  // Something you can press. item: a row, or a button (those come after the rows). choice: -1 = a slider or a button.
  struct Place {
    float x, y, w, h;
    int item, choice;
    bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
  };
  static constexpr float LEFT = 72;  // where the words start
  float wide() const { return 560 * grow; }
  float panelEnd() const { return LEFT + wide() + 72; }
  std::vector<Place> places();
  void press(const Place& place);
  int rowCount() const { return page == KEYS ? ACTION_COUNT : int(rows().size()); }
  void changeKey(int key);
  void drawKeyRow(Screen& s, const Place& place) const;
  void drawHelp(Screen& s) const;
  bool numbersInPanel() const { return page == GARAGE && width <= 1200; }  // no room for them beside the menu
  void useNormal();
  void change(const Row& row, int value);
  const Measured& numbers();
  bool byKeys = false;
  int chosen = 0;  // the row or button the keys are on. Buttons come after the rows
  float mouseX = -1, mouseY = -1;
  bool held = false;
  int dragging = -1;
  int waiting = -1;                // the action that gets the next key
  int changed = -1, swapped = -1;  // the last change on the page with keys: these actions have another key now
  std::vector<std::pair<std::string, std::function<void()>>> buttons();
  std::map<std::vector<int>, Measured> measured;  // measured with the real physics, once for each set-up
};
