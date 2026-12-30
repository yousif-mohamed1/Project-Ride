// The loading screen, the menu with its garage, and the dashboard while you ride.
#pragma once

#include "play/ride.hpp"
#include "ui/screen.hpp"

#include <functional>
#include <map>

void drawLoading(Screen& s, float part, const std::string& text);
void drawDashboard(Screen& s, const Ride& ride, const Options& options, bool muted);

Options loadOptions();
void saveOptions(const Options& options);

class Menu {
 public:
  Options* options = nullptr;
  std::function<void()> onChange, onPlay, onPause, onRestart, onQuit;
  bool open = true, started = false, hasRecording = false, canTrace = false;
  bool free = false;                         // the mouse is pulling on nothing
  enum Page { MAIN, GARAGE, SETTINGS } page = MAIN;
  bool inGarage() const { return !started || page == GARAGE; }

  void pause();
  void play();
  void key(int key, bool shift);
  void draw(Screen& s, bool overRide);       // overRide: the road is behind it, not the garage
  void show(Page next);
  void warmUp() { numbers(); }
  // The mouse, in the sizes of Screen. held: the button is down.
  void mouse(float x, float y, bool held);

 private:
  struct Row { const char* name; int Options::*value; std::vector<const char*> choices; int low = 0, high = 0, step = 0; };
  std::vector<Row> rows() const;
  void change(const Row& row, int value);
  const Measured& numbers();
  bool byKeys = false;
  int chosen = -1;                           // the row or button the keys are on. Buttons come after the rows
  float mouseX = -1, mouseY = -1;
  bool held = false, pressed = false;        // pressed: only on the first picture after a click
  int dragging = -1;
  std::vector<std::pair<std::string, std::function<void()>>> buttons();
  std::map<std::vector<int>, Measured> measured;       // measured with the real physics, once for each set-up
};
