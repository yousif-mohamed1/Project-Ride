// The room behind the start menu, with your bike in it.
#pragma once

#include "render/graphics.hpp"

class Garage {
 public:
  void build(Graphics& g);
  void draw(Graphics& g) const;
  // The lamps, and a camera that slowly walks around. turned: how far the player dragged it, in radians.
  void look(Scenery& s, float time, float turned) const;

 private:
  struct Thing {
    int shape, look;
    std::vector<Copy> copies;
  };
  std::vector<Thing> things;
};
