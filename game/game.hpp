// Everything the game is made of.
#pragma once

#include "world/cars.hpp"
#include "world/countryside.hpp"
#include "world/drops.hpp"
#include "world/garage.hpp"
#include "world/highway.hpp"
#include "ui/dashboard.hpp"
#include "ui/loading.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"
#include "ui/xinput.hpp"
#include "world/motorcycle.hpp"
#include "world/night.hpp"
#include "sound/sound.hpp"
#include "world/views.hpp"

#include <windows.h>

#include <chrono>

struct Game {
  HWND window = nullptr;
  Graphics graphics;
  Screen screen;
  Options options;
  Ride ride;
  Menu menu;
  Pad pad;
  Sound sound;
  Highway highway;
  Countryside countryside;
  Garage garage;
  Motorcycle bike;
  Cars cars;
  Drops drops;
  Views views;
  Night night, greyDay;  // what shiny things mirror
  int shadowShape = 0, touchShape = 0, shadowLook = 0, ridden = -1, trafficFor = -1, traced = -1;
  bool muted = false, loaded = false, mouseHeld = false;
  bool hidden = false;  // for tests: no window on the screen
  double seed = 0;      // for tests: always this traffic. 0 = another one each time
  double time = 0;
  double airTime = 0;                               // the same, but it stands still while the game is paused
  std::chrono::steady_clock::time_point last = {};  // when the last picture began
  float curtain = 0, turned = 0;  // black over the picture, 0..1. How far the garage was turned with the mouse
  bool inGarage = false;
  bool alone = false;                                      // the bike without its rider
  float walkAround = -1, walkFar = 3.2f, walkHigh = 0.9f;  // look at the bike from this side: radians from behind, m

  void build();
  void applyOptions();
  double nextSeed() const;
  bool resting();
  void frame();
  void key(int key, bool down, bool again);
  void usePad();
  void act(Action what);
  void holdMouse(bool value);
  void fullScreen();

  // scene.cpp
  void picture(double blend, float dt, std::vector<unsigned char>* save = nullptr);
  void garagePicture(float dt, std::vector<unsigned char>* save);
  void shadows(bool down);
  void finish(const Scenery& s, float dt, std::vector<unsigned char>* save);
};
int testRide(Game& game, const wchar_t* picture, int count, wchar_t** words);  // test.cpp
