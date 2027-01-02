// The showroom behind the start menu (models/showroom.blend), with your bike in the middle and others on a stage.
#pragma once

#include "render/graphics.hpp"

class Motorcycle;

class Garage {
 public:
  void build(Graphics& g);
  void draw(Graphics& g, const Motorcycle& like);  // like: the bike whose shapes the others share
  // The lamps, and a camera that slowly walks around. turned: how far the player dragged it, in radians.
  void look(Scenery& s, float time, float turned) const;

 private:
  struct Thing {
    int shape, look;
    std::vector<Copy> copies;
    bool glass = false;
  };
  std::vector<Thing> things, bikes;
  int paint = 0, front = 0, tail = 0;
  void park(const Motorcycle& like);
};
