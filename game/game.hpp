// Everything the game is made of.
#pragma once

#include "cars.hpp"
#include "drops.hpp"
#include "garage.hpp"
#include "highway.hpp"
#include "menu.hpp"
#include "motorcycle.hpp"
#include "night.hpp"
#include "sound.hpp"
#include "views.hpp"

#include <windows.h>

struct Game {
  HWND window = nullptr;
  Graphics graphics;
  Screen screen;
  Options options;
  Ride ride;
  Menu menu;
  Sound sound;
  Highway highway;
  Garage garage;
  Motorcycle bike;
  Cars cars;
  Drops drops;
  Views views;
  Night night;
  int shadowShape = 0, touchShape = 0, shadowLook = 0, ridden = -1, trafficFor = -1;
  bool muted = false, loaded = false, mouseHeld = false;
  bool hidden = false;                                // for tests: no window on the screen
  double time = 0;
  float curtain = 0, turned = 0;                      // black over the picture, 0..1. How far the garage was turned with the mouse
  bool inGarage = false;
  bool alone = false;                                 // the bike without its rider
  float walkAround = -1, walkFar = 3.2f, walkHigh = 0.9f;     // look at the bike from this side: radians from behind, m

  void build();
  void applyOptions();
  void garagePicture(float dt, std::vector<unsigned char>* save);
  void shadows(bool down);
  void finish(const Scenery& s, float dt, std::vector<unsigned char>* save);
  void picture(double blend, float dt, std::vector<unsigned char>* save = nullptr);
  void frame();
  void key(int key, bool down, bool again);
  void holdMouse(bool value);
  void fullScreen();
};
int testRide(Game& game, int count, wchar_t** words);     // test.cpp
