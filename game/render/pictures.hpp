// Pictures painted by the game itself, and letters. Uses GDI+, which is part of Windows.
#pragma once

#include <vector>

struct Picture {
  int width = 0, height = 0;
  std::vector<unsigned char> pixels;
};  // 4 bytes each: red, green, blue, 255

void startPictures();
// Signs of the Autobahn.
Picture arrowPicture(int side);     // red and white. side: 1 = right, -1 = left
Picture limitPicture(int kmh);      // 0 = the end of all limits
Picture trianglePicture(int kind);  // 0 = a jam, 1 = deer, 2 = side wind, 3 = a bend to the left, 4 = to the right
Picture boardPicture(int kind, bool right);  // the two blue boards over the road, three kinds
Picture exitPicture();
Picture phonePicture();
// White in the middle, fading to black at the edge. half: how bright it is at "at" (0..1) of the way.
Picture softSpot(int size, float start, float at, float half);
// Rubber, one block of the pattern: TREAD_WIDE m across. slick: a race tyre, without grooves, only the marks of the
// track. smear: how much of it passes while the shutter is open, 0..1.
inline const float TREAD_WIDE = 0.24f;
inline const int TREAD_BLOCKS = 11;  // times the pattern fits around a wheel
Picture treadPicture(bool slick, float smear);
// A place on the curved rev scale of the colour display, and the way out of the curve, in the pixels of its picture.
struct RevPlace {
  float x, y, outX, outY;
};
RevPlace revPlace(float part);
// The face of the dashboard, 1200 x 640. kind: 0 = a round dial and an LCD, 1 = a colour screen, 2 = only a dial, 640 x
// 640.
Picture dashPicture(int kind);
Picture ribbonPicture();
Picture digitPicture(bool dark = false);  // dark: on a bright screen. 0-9, N, L, R and nothing: 14 next to each other
Picture dialNumbers();                    // 0-15 next to each other, for the round dial
Picture concretePicture();
Picture openPicture(const void* file, size_t size);  // a PNG, with its alpha. Nothing in it if the file is broken
bool savePicture(const wchar_t* file, int width, int height, const std::vector<unsigned char>& pixels);

struct Letter {
  float u0 = 0, v0 = 0, u1 = 0, v1 = 0, x = 0, y = 0, width = 0, height = 0, step = 0;
};
struct Font {
  int size = 0, weight = 0;
  float ascent = 0;
  Letter letters[256];
};
// Draws the letters of every font into one picture, and fills in where each letter is.
Picture makeFonts(std::vector<Font>& fonts);
