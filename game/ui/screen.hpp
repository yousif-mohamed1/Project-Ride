// Flat things over the picture: boxes and text. Sizes are for a window 864 high and grow with it.
#pragma once

#include "render/graphics.hpp"
#include "render/pictures.hpp"

#include <string>

struct Ink {
  unsigned color = 0xf2f4f8;
  float opacity = 1;
};

std::string number(double value, int digits = 0);  // digits: after the point

class Screen {
 public:
  void build(Graphics& g);
  void resize(Graphics& g);  // after the window changed
  void show(Graphics& g) {
    g.flat(sheet, points);
    points.clear();
  }

  void box(float x, float y, float width, float height, float round, Ink ink);
  // y: the line the letters stand on. align: 0 = starts at x, 0.5 = in the middle of it, 1 = ends there.
  float text(const std::string& words, float x, float y, int size, int weight, Ink ink = {}, float align = 0);
  float widthOf(const std::string& words, int size, int weight) const;
  float width = 0, height = 864;
  float grow = 1;  // in a small window letters stop shrinking, so what holds them has to be this much wider

 private:
  std::vector<FlatPoint> points;
  std::vector<Font> fonts;
  int sheet = -1, madeFor = 0;
  float scale = 1;
  const Font& font(int size, int weight) const;
};
