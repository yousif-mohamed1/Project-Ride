#include "ui/screen.hpp"

#include <cmath>
#include <cstdio>

static const struct {
  int size, weight;
} FONTS[] = {{14, 400}, {14, 700}, {15, 400}, {15, 600}, {16, 700}, {17, 400}, {17, 700},
             {20, 700}, {26, 400}, {26, 700}, {44, 700}, {48, 700}, {64, 700}};

std::string number(double value, int digits) {
  char text[32];
  snprintf(text, sizeof text, "%.*f", digits, value);
  return text;
}

static const int SMALLEST = 12;  // pixels. Smaller letters are hard to read

void Screen::build(Graphics& g) {
  const unsigned char nothing[4] = {};
  sheet = g.addPicture(1, 1, nothing, false, false);
  resize(g);
}

void Screen::resize(Graphics& g) {
  scale = std::max(0.4f, float(g.height) / height);
  width = float(g.width) / scale;
  grow = std::max(1.0f, float(SMALLEST) / (17 * scale));
  if (madeFor == g.height) return;
  madeFor = g.height;
  fonts.clear();
  for (const auto& f : FONTS) {
    Font font;
    font.size = std::max(SMALLEST, int(std::lround(float(f.size) * scale)));
    font.weight = f.weight;
    fonts.push_back(font);
  }
  const Picture picture = makeFonts(fonts);
  g.changePicture(sheet, picture.width, picture.height, picture.pixels.data());
}

const Font& Screen::font(int size, int weight) const {
  for (size_t i = 0; i < std::size(FONTS); i++)
    if (FONTS[i].size == size && FONTS[i].weight == weight) return fonts[i];
  return fonts[0];
}

static void add(std::vector<FlatPoint>& points, FlatPoint p, float x1, float y1, float u1, float v1) {
  const float x0 = p.x, y0 = p.y, u0 = p.u, v0 = p.v;
  const auto corner = [&](bool right, bool low) {
    p.x = right ? x1 : x0;
    p.y = low ? y1 : y0;
    p.u = right ? u1 : u0;
    p.v = low ? v1 : v0;
    points.push_back(p);
  };
  corner(0, 0);
  corner(1, 0);
  corner(1, 1);
  corner(0, 0);
  corner(1, 1);
  corner(0, 1);
}

static void setColor(FlatPoint& p, Ink ink) {
  for (int i = 0; i < 3; i++) p.color[i] = float(ink.color >> (16 - 8 * i) & 255) / 255;
  p.color[3] = ink.opacity;
}

void Screen::box(float x, float y, float w, float h, float round, Ink ink) {
  const float halfW = w * scale / 2, halfH = h * scale / 2;
  if (halfW < 0.01f || halfH < 0.01f) return;
  FlatPoint p = {
      x * scale - 1, y * scale - 1, -halfW - 1, -halfH - 1, halfW, halfH, std::min({round * scale, halfW, halfH}), {}};
  setColor(p, ink);
  add(points, p, (x + w) * scale + 1, (y + h) * scale + 1, halfW + 1, halfH + 1);
}

float Screen::widthOf(const std::string& words, int size, int weight) const {
  const Font& f = font(size, weight);
  float wide = 0;
  for (const char c : words) wide += f.letters[static_cast<unsigned char>(c)].step;
  return wide / scale;
}

float Screen::text(const std::string& words, float x, float y, int size, int weight, Ink ink, float align) {
  const Font& f = font(size, weight);
  const float wide = widthOf(words, size, weight) * scale;
  float at = std::round(x * scale - align * wide);
  const float line = std::round(y * scale);
  FlatPoint p = {};
  setColor(p, ink);
  for (const char c : words) {
    const Letter& l = f.letters[static_cast<unsigned char>(c)];
    if (l.width > 0) {
      p.x = at + l.x;
      p.y = line + l.y;
      p.u = l.u0;
      p.v = l.v0;
      add(points, p, p.x + l.width, p.y + l.height, l.u1, l.v1);
    }
    at += l.step;
  }
  return wide / scale;
}
