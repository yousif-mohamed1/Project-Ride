#include "render/pictures.hpp"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <string>

using namespace Gdiplus;

void startPictures() {
  static ULONG_PTR token;
  GdiplusStartupInput input;
  GdiplusStartup(&token, &input, nullptr);
}

static Picture pixelsOf(Bitmap& bitmap) {
  const int width = int(bitmap.GetWidth()), height = int(bitmap.GetHeight());
  Picture result = {width, height, std::vector<unsigned char>(size_t(4 * width * height))};
  BitmapData data;
  Rect all(0, 0, width, height);
  if (bitmap.LockBits(&all, ImageLockModeRead, PixelFormat32bppARGB, &data) != Ok) return {};
  for (int y = 0; y < height; y++) {
    const auto* row = static_cast<const unsigned char*>(data.Scan0) + y * data.Stride;
    for (int x = 0; x < width; x++) {
      auto* p = &result.pixels[size_t(4 * (y * width + x))];
      p[0] = row[4 * x + 2];
      p[1] = row[4 * x + 1];
      p[2] = row[4 * x];
      p[3] = row[4 * x + 3];
    }
  }
  bitmap.UnlockBits(&data);
  return result;
}

static Picture paint(int width, int height, const std::function<void(Gdiplus::Graphics&)>& draw) {
  Bitmap bitmap(width, height, PixelFormat32bppARGB);
  {
    Gdiplus::Graphics g(&bitmap);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAlias);
    draw(g);
  }
  Picture result = pixelsOf(bitmap);
  for (size_t i = 3; i < result.pixels.size(); i += 4) result.pixels[i] = 255;
  return result;
}

Picture openPicture(const void* file, size_t size) {
  const HGLOBAL copy = GlobalAlloc(GMEM_MOVEABLE, size);
  void* to = copy ? GlobalLock(copy) : nullptr;
  if (!to) return {};
  memcpy(to, file, size);
  GlobalUnlock(copy);
  IStream* stream = nullptr;
  if (FAILED(CreateStreamOnHGlobal(copy, TRUE, &stream))) return {};
  Picture result;
  {
    Bitmap bitmap(stream);
    if (bitmap.GetLastStatus() == Ok) result = pixelsOf(bitmap);
  }
  stream->Release();  // and the copy with it
  return result;
}

static const Color WHITE(255, 236, 238, 236), BLACK(255, 16, 16, 16), RED(255, 190, 12, 22), BLUE(255, 0, 66, 140);

// Letters in the middle of x, standing on the line y. Bahnschrift is the lettering of German road signs.
static void write(Gdiplus::Graphics& g, const wchar_t* text, float size, float x, float y, const Color& color,
                  StringAlignment align = StringAlignmentCenter) {
  FontFamily road(L"Bahnschrift"), plain(L"Segoe UI");
  const FontFamily& family = road.IsAvailable() ? road : plain;
  StringFormat format(StringFormat::GenericTypographic());
  format.SetAlignment(align);
  const float up = size * float(family.GetCellAscent(FontStyleBold)) / float(family.GetEmHeight(FontStyleBold));
  Gdiplus::Font font(&family, size, FontStyleBold, UnitPixel);
  SolidBrush brush(color);
  g.DrawString(text, -1, &font, PointF(x, y - up), &format, &brush);
}

Picture arrowPicture(int side) {
  return paint(256, 134, [&](Gdiplus::Graphics& g) {
    g.Clear(WHITE);
    if (side < 0) {
      g.TranslateTransform(256, 0);
      g.ScaleTransform(-1, 1);
    }
    SolidBrush red(RED);
    for (int i = 0; i < 3; i++) {
      const float x = 8 + 86 * float(i);
      const PointF points[] = {{x, 0}, {x + 38, 0}, {x + 72, 67}, {x + 38, 134}, {x, 134}, {x + 34, 67}};
      g.FillPolygon(&red, points, 6);
    }
  });
}

Picture limitPicture(int kmh) {
  return paint(256, 256, [&](Gdiplus::Graphics& g) {
    g.Clear(WHITE);
    if (kmh) {
      Pen ring(RED, 34);
      g.DrawEllipse(&ring, 20, 20, 216, 216);
      const std::wstring text = std::to_wstring(kmh);
      write(g, text.c_str(), text.size() > 2 ? 104.0f : 128.0f, 128, text.size() > 2 ? 164.0f : 172.0f, BLACK);
    } else {  // the end of all limits
      Pen edge(BLACK, 5), line(BLACK, 9);
      g.DrawEllipse(&edge, 5, 5, 246, 246);
      for (int i = 0; i < 5; i++) {
        const float x = 19 * float(i - 2);
        g.DrawLine(&line, 40 + x, 216 + x, 216 + x, 40 + x);
      }
    }
  });
}

// kind: 0 = a traffic jam, 1 = deer, 2 = side wind, 3 = a bend to the left, 4 = to the right.
Picture trianglePicture(int kind) {
  return paint(256, 256, [&](Gdiplus::Graphics& g) {
    g.Clear(RED);
    g.TranslateTransform(128, 159);  // the middle of the triangle
    SolidBrush white(WHITE), black(BLACK);
    const PointF inside[] = {{0, -87}, {75, 43}, {-75, 43}};
    g.FillPolygon(&white, inside, 3);
    Pen line(BLACK, 13);
    line.SetStartCap(LineCapRound);
    line.SetEndCap(LineCapRound);
    line.SetLineJoin(LineJoinRound);
    if (kind == 0) {
      for (int i = 0; i < 3; i++) {
        const float y = 30 - 27 * float(i), size = 1 - 0.2f * float(i);
        g.FillRectangle(&black, -18 * size, y - 16 * size, 36 * size, 18 * size);
        g.FillRectangle(&black, -12 * size, y - 24 * size, 24 * size, 12 * size);
      }
    } else if (kind == 1) {
      const PointF body[] = {{-34, 2}, {-28, -12}, {10, -14}, {22, -36}, {36, -34}, {30, -22}, {24, 2},
                             {36, 18}, {26, 24},   {10, 4},   {-18, 4},  {-34, 30}, {-42, 26}};
      g.FillPolygon(&black, body, 13);
      Pen horn(BLACK, 4);
      g.DrawLine(&horn, 24, -36, 14, -54);
      g.DrawLine(&horn, 28, -36, 30, -56);
    } else if (kind == 2) {
      Pen pole(BLACK, 6);
      g.DrawLine(&pole, -42, 36, -42, -16);
      const PointF sock[] = {{-38, -18}, {34, -4}, {34, 10}, {-38, 14}};
      g.FillPolygon(&black, sock, 4);
      SolidBrush red(RED);
      g.FillRectangle(&red, -14, -12, 14, 24);
      g.FillRectangle(&red, 14, -6, 12, 17);
    } else {
      if (kind == 3) g.ScaleTransform(-1, 1);
      g.DrawBezier(&line, -22, 32, -24, -4, -8, -14, 16, -20);
      const PointF head[] = {{8, -40}, {42, -26}, {18, 2}};
      g.FillPolygon(&black, head, 3);
    }
  });
}

// The blue boards over the road. The left one says where you go straight on, the right one where you can leave.
Picture boardPicture(int kind, bool right) {
  static const wchar_t* const FAR_TOWNS[][3] = {{L"Frankfurt", L"W\u00fcrzburg", L"Kassel"},
                                                {L"Stuttgart", L"M\u00fcnchen", L"Ulm"},
                                                {L"K\u00f6ln", L"Hannover", L"Berlin"}};
  static const wchar_t* const NEAR_TOWNS[][2] = {
      {L"Neustadt", L"Altheim"}, {L"Bergdorf", L"Seefeld"}, {L"Waldau", L"Kirchheim"}};
  static const wchar_t* const ROADS[] = {L"A 3", L"A 8", L"A 7"};
  return paint(1024, 442, [&](Gdiplus::Graphics& g) {
    g.Clear(BLUE);
    SolidBrush white(WHITE);
    Pen border(WHITE, 9), line(WHITE, 24);
    g.DrawRectangle(&border, 14, 14, 995, 413);
    if (right) {
      write(g, NEAR_TOWNS[kind][0], 104, 70, 150, WHITE, StringAlignmentNear);
      write(g, NEAR_TOWNS[kind][1], 104, 70, 275, WHITE, StringAlignmentNear);
      write(g, L"1000 m", 80, 70, 390, WHITE, StringAlignmentNear);
      g.DrawLine(&line, 800, 360, 900, 150);
      const PointF head[] = {{858, 140}, {940, 62}, {950, 178}};
      g.FillPolygon(&white, head, 3);
      return;
    }
    for (int i = 0; i < 3; i++) write(g, FAR_TOWNS[kind][i], 98, 70, 130 + 118 * float(i), WHITE, StringAlignmentNear);
    // The number of the Autobahn, white on blue in a white frame with cut corners.
    const PointF shield[] = {{742, 60}, {918, 60}, {950, 100}, {918, 140}, {742, 140}, {710, 100}};
    Pen thin(WHITE, 8);
    g.DrawPolygon(&thin, shield, 6);
    write(g, ROADS[kind], 66, 830, 123, WHITE);
    for (const float x : {760.0f, 900.0f}) {  // these lanes
      g.DrawLine(&line, x, 200.0f, x, 320.0f);
      const PointF head[] = {{x - 46, 310}, {x + 46, 310}, {x, 392}};
      g.FillPolygon(&white, head, 3);
    }
  });
}

Picture exitPicture() {
  return paint(512, 250, [&](Gdiplus::Graphics& g) {
    g.Clear(BLUE);
    Pen border(WHITE, 6), line(WHITE, 18);
    g.DrawRectangle(&border, 8, 8, 495, 233);
    write(g, L"Ausfahrt", 88, 200, 150, WHITE);
    g.DrawLine(&line, 392, 190, 444, 100);
    SolidBrush white(WHITE);
    const PointF head[] = {{412, 92}, {472, 46}, {474, 124}};
    g.FillPolygon(&white, head, 3);
  });
}

Picture phonePicture() {
  return paint(128, 128, [&](Gdiplus::Graphics& g) {
    g.Clear(BLUE);
    write(g, L"SOS", 52, 64, 82, WHITE);
  });
}

Picture treadPicture(bool slick, float smear) {
  const int SIZE = 256;
  Picture p = paint(SIZE, SIZE, [&](Gdiplus::Graphics& g) {
    g.Clear(Color(255, 37, 37, 39));
    // The middle and the edges wear differently.
    SolidBrush middle(Color(255, 43, 43, 45)), edge(Color(255, 31, 31, 33));
    g.FillRectangle(&middle, 88, 0, 80, SIZE);
    g.FillRectangle(&edge, 0, 0, 26, SIZE);
    g.FillRectangle(&edge, SIZE - 26, 0, 26, SIZE);
    SolidBrush hole(Color(255, 12, 12, 13));
    if (slick) {  // a slick has only small holes that show the wear
      for (const int x : {70, 104, 152, 186}) g.FillEllipse(&hole, x - 3, 100 + (x * 37) % 90, 6, 6);
      return;
    }
    // Slanted grooves, the same on both sides, that move the water outwards.
    Pen wide(Color(255, 9, 9, 10), 9), thin(Color(255, 12, 12, 13), 5);
    wide.SetStartCap(LineCapRound);
    wide.SetEndCap(LineCapRound);
    thin.SetStartCap(LineCapRound);
    thin.SetEndCap(LineCapRound);
    for (const int side : {-1, 1})
      for (const int lap : {-SIZE, 0, SIZE}) {
        const auto at = [&](float x, float y) {
          return PointF(128 + float(side) * x, y + float(lap) + (side > 0 ? 128.0f : 0.0f));
        };
        g.DrawBezier(&wide, at(10, 40), at(36, 62), at(56, 100), at(68, 156));
        g.DrawBezier(&thin, at(52, 28), at(72, 44), at(88, 72), at(97, 112));
      }
  });
  // Fine grain, and then the smear.
  unsigned seed = 7;
  for (size_t i = 0; i < p.pixels.size(); i += 4) {
    seed = seed * 1103515245 + 12345;
    const int grain = int(seed >> 16 & 7) - 3;
    for (size_t k = 0; k < 3; k++)
      p.pixels[i + k] = static_cast<unsigned char>(std::clamp(int(p.pixels[i + k]) + grain, 0, 255));
  }
  const int reach = int(smear * float(SIZE));
  if (reach < 2) return p;
  const Picture sharp = p;
  for (int x = 0; x < SIZE; x++)
    for (int y = 0; y < SIZE; y++) {
      int sum[3] = {};
      for (int r = 0; r < reach; r++)
        for (int k = 0; k < 3; k++) sum[k] += sharp.pixels[size_t(4 * (((y + r) % SIZE) * SIZE + x) + k)];
      for (int k = 0; k < 3; k++) p.pixels[size_t(4 * (y * SIZE + x) + k)] = static_cast<unsigned char>(sum[k] / reach);
    }
  return p;
}

static void words(Gdiplus::Graphics& g, const wchar_t* text, float x, float y, float size, Color color) {
  FontFamily family(L"Segoe UI");
  Gdiplus::Font font(&family, size, FontStyleBold, UnitPixel);
  StringFormat middle(StringFormat::GenericTypographic());
  middle.SetAlignment(StringAlignmentCenter);
  middle.SetLineAlignment(StringAlignmentCenter);
  SolidBrush brush(color);
  g.DrawString(text, -1, &font, PointF(x, y), &middle, &brush);
}

// The middle of the curved scale on the colour display. part: 0 = no revs, 1 = 16,000.
RevPlace revPlace(float part) {
  static const float X[] = {78, 120, 190, 285, 395, 520, 660, 800, 935},
                     Y[] = {478, 400, 320, 250, 205, 182, 176, 182, 200};
  const auto at = [](const float* p, float t) {  // a smooth line through the points
    const float f = std::clamp(t, 0.0f, 1.0f) * 8;
    const int i = std::min(int(f), 7);
    const float u = f - float(i), a = p[i], b = p[i + 1], before = i ? p[i - 1] : 2 * a - b,
                after = i < 7 ? p[i + 2] : 2 * b - a;
    return 0.5f * (2 * a + (b - before) * u + (2 * before - 5 * a + 4 * b - after) * u * u +
                   (3 * a - before - 3 * b + after) * u * u * u);
  };
  const float dx = at(X, part + 0.01f) - at(X, part - 0.01f), dy = at(Y, part + 0.01f) - at(Y, part - 0.01f),
              size = std::sqrt(dx * dx + dy * dy);
  return {at(X, part), at(Y, part), dy / size, -dx / size};
}

Picture dashPicture(int kind) {
  const Color pale(255, 170, 176, 186), line(255, 70, 76, 86), red(255, 220, 34, 30);
  if (kind == 2)  // km/h from 0 to 220: 270 degrees, from the lower left over the top
    return paint(640, 640, [&](Gdiplus::Graphics& g) {
      g.Clear(Color(255, 16, 26, 36));
      Pen big(pale, 9), small(pale, 5), rim(line, 12);
      g.DrawEllipse(&rim, 8, 8, 624, 624);
      for (int i = 0; i <= 44; i++) {
        const float a = (135 + 270.0f * float(i) / 44) * 3.14159265f / 180, c = std::cos(a), s = std::sin(a),
                    in = i % 4 ? 268.0f : 250.0f;
        g.DrawLine(i % 4 ? &small : &big, PointF(320 + in * c, 320 + in * s), PointF(320 + 296 * c, 320 + 296 * s));
        if (i % 8 == 0) words(g, std::to_wstring(i * 5).c_str(), 320 + 200 * c, 320 + 200 * s, 54, pale);
      }
      words(g, L"km/h", 320, 214, 38, pale);
    });
  return paint(1200, 640, [&](Gdiplus::Graphics& g) {
    g.Clear(Color(255, 0, 0, 0));
    if (kind == 0) {
      // A round dial from 0 to 15,000: 270 degrees, from the lower left over the top.
      SolidBrush disc(Color(255, 13, 14, 16));
      g.FillEllipse(&disc, 330 - 300, 320 - 300, 600, 600);
      Pen rim(line, 6), hot(red, 26), big(pale, 7), small(line, 4);
      g.DrawEllipse(&rim, 330 - 300, 320 - 300, 600, 600);
      g.DrawArc(&hot, 330 - 274.0f, 320 - 274.0f, 548.0f, 548.0f, 135 + 14 * 18.0f, 18.0f);
      for (int i = 0; i <= 75; i++) {
        const float a = (135 + 3.6f * float(i)) * 3.14159265f / 180, c = std::cos(a), s = std::sin(a),
                    in = i % 5 ? 268.0f : 250.0f;
        g.DrawLine(i % 5 ? &small : &big, PointF(330 + in * c, 320 + in * s), PointF(330 + 288 * c, 320 + 288 * s));
      }
      words(g, L"x1000 r/min", 330, 440, 34, pale);
      g.DrawRectangle(&rim, 670, 60, 490, 520);
      words(g, L"km/h", 1080, 350, 40, pale);
      words(g, L"GEAR", 760, 420, 34, pale);
      words(g, L"BOOST", 1010, 440, 34, pale);
      return;
    }
    // A curved scale for the revs. Dash::draw fills it.
    Pen thin(line, 3), rim(pale, 6), hot(red, 7);
    const Color white(255, 226, 230, 236);
    std::vector<PointF> edge, warning;
    for (int i = 0; i <= 64; i++) {
      const RevPlace at = revPlace(float(i) / 64);
      (i < 54 ? edge : warning).push_back(PointF(at.x + 34 * at.outX, at.y + 34 * at.outY));
      if (i == 53) warning.push_back(edge.back());
    }
    g.DrawLines(&rim, edge.data(), int(edge.size()));
    g.DrawLines(&hot, warning.data(), int(warning.size()));
    for (int i = 0; i <= 16; i += 2) {
      const RevPlace at = revPlace(float(i) / 16);
      g.DrawLine(i >= 14 ? &hot : &rim, PointF(at.x + 30 * at.outX, at.y + 30 * at.outY),
                 PointF(at.x + 46 * at.outX, at.y + 46 * at.outY));
      if (i) words(g, std::to_wstring(i).c_str(), at.x + 74 * at.outX, at.y + 74 * at.outY, 44, i >= 14 ? red : white);
    }
    words(g, L"x1000 r/min", 205, 520, 26, pale);
    words(g, L"km/h", 800, 462, 42, white);
    // Which set-up it is in, and three colours beside it.
    SolidBrush badge(Color(255, 20, 74, 140)), box(Color(255, 14, 17, 21));
    const PointF plate[] = {PointF(24, 92), PointF(206, 92), PointF(182, 150), PointF(24, 150)};
    g.FillPolygon(&badge, plate, 4);
    words(g, L"RACE", 104, 122, 44, white);
    const Color colors[] = {Color(255, 40, 130, 220), Color(255, 18, 42, 130), Color(255, 214, 28, 32)};
    for (int i = 0; i < 3; i++) {
      SolidBrush b(colors[i]);
      const float x = 1052 + 32 * float(i);
      const PointF bar[] = {PointF(x + 22, 92), PointF(x + 50, 92), PointF(x + 28, 150), PointF(x, 150)};
      g.FillPolygon(&b, bar, 4);
    }
    g.FillRectangle(&box, 960, 330, 190, 190);
    g.DrawRectangle(&thin, 960, 330, 190, 190);
    g.DrawLine(&thin, 24, 74, 1176, 74);
    g.DrawLine(&thin, 24, 556, 1176, 556);
    words(g, L"TRIP", 76, 40, 36, pale);
    words(g, L"km", 330, 42, 36, pale);
    words(g, L"LEAN", 930, 40, 36, pale);
    words(g, L"ABS", 80, 598, 34, pale);
    words(g, L"DTC", 210, 598, 34, pale);
    words(g, L"SHIFT", 1100, 598, 34, pale);
  });
}

// It hangs from the key. Its letters run along it, away from the key.
Picture ribbonPicture() {
  return paint(512, 72, [&](Gdiplus::Graphics& g) {
    g.Clear(Color(255, 150, 14, 20));
    Pen seam(Color(255, 96, 8, 12), 4);
    g.DrawLine(&seam, 0, 6, 512, 6);
    g.DrawLine(&seam, 0, 66, 512, 66);
    words(g, L"DON\u2019T DIE", 290, 35, 66, Color(255, 236, 232, 226));
  });
}

Picture digitPicture(bool dark) {
  return paint(14 * 80, 128, [&](Gdiplus::Graphics& g) {
    g.Clear(dark ? Color(255, 255, 255, 255) : Color(255, 0, 0, 0));
    static const wchar_t* ALL[] = {L"0", L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8", L"9", L"N", L"L", L"R"};
    for (int i = 0; i < 13; i++)
      words(g, ALL[i], 40 + 80 * float(i), 62, 122, dark ? BLACK : Color(255, 255, 255, 255));
  });
}

Picture dialNumbers() {
  return paint(16 * 96, 64, [&](Gdiplus::Graphics& g) {
    g.Clear(Color(255, 13, 14, 16));
    for (int i = 0; i < 16; i++)
      words(g, std::to_wstring(i).c_str(), 48 + 96 * float(i), 32, 56, Color(255, 255, 255, 255));
  });
}

// A polished concrete floor: clouds of light and dark, and the joints between the slabs.
Picture concretePicture() {
  const int SIZE = 1024;
  Picture p = {SIZE, SIZE, std::vector<unsigned char>(size_t(4 * SIZE * SIZE), 255)};
  const auto cloud = [&](float x, float y, int cells) {
    const auto dice = [&](int a, int b) {
      unsigned h = unsigned((a % cells + cells) % cells) * 374761393u +
                   unsigned((b % cells + cells) % cells) * 668265263u + unsigned(cells) * 97u;
      h = (h ^ (h >> 13)) * 1274126177u;
      return float((h ^ (h >> 16)) & 1023) / 1023;
    };
    const float u = x * float(cells), v = y * float(cells), a = std::floor(u), b = std::floor(v), s = u - a, t = v - b;
    const float i = s * s * (3 - 2 * s), j = t * t * (3 - 2 * t);
    const int n = int(a), m = int(b);
    return (dice(n, m) * (1 - i) + dice(n + 1, m) * i) * (1 - j) +
           (dice(n, m + 1) * (1 - i) + dice(n + 1, m + 1) * i) * j;
  };
  for (int y = 0; y < SIZE; y++)
    for (int x = 0; x < SIZE; x++) {
      const float u = float(x) / SIZE, v = float(y) / SIZE;
      float shade = 66 + 22 * cloud(u, v, 5) + 12 * cloud(u, v, 17) + 8 * cloud(u, v, 90) + 6 * cloud(u, v, 400);
      if (x < 3 || y < 3) shade *= 0.45f;
      auto* at = &p.pixels[size_t(4 * (y * SIZE + x))];
      at[0] = at[1] = static_cast<unsigned char>(shade);
      at[2] = static_cast<unsigned char>(shade + 3);
    }
  return p;
}

Picture softSpot(int size, float start, float at, float half) {
  Picture p = {size, size, std::vector<unsigned char>(size_t(4 * size * size), 255)};
  const float middle = float(size) / 2;
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++) {
      const float way = std::clamp(
          (std::hypot(float(x) + 0.5f - middle, float(y) + 0.5f - middle) - start) / (middle - start), 0.0f, 1.0f);
      const float shade = way < at ? 1 + (half - 1) * way / at : half * (1 - way) / (1 - at);
      for (int i = 0; i < 3; i++)
        p.pixels[size_t(4 * (y * size + x) + i)] = static_cast<unsigned char>(255 * shade + 0.5f);
    }
  return p;
}

bool savePicture(const wchar_t* file, int width, int height, const std::vector<unsigned char>& pixels) {
  Bitmap bitmap(width, height, PixelFormat32bppRGB);
  BitmapData data;
  Rect all(0, 0, width, height);
  bitmap.LockBits(&all, ImageLockModeWrite, PixelFormat32bppRGB, &data);
  for (int y = 0; y < height; y++) {
    auto* row = static_cast<unsigned char*>(data.Scan0) + y * data.Stride;
    for (int x = 0; x < width; x++)
      for (int i = 0; i < 3; i++) row[4 * x + i] = pixels[size_t(4 * (y * width + x) + 2 - i)];
  }
  bitmap.UnlockBits(&data);
  static const CLSID PNG = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
  return bitmap.Save(file, &PNG, nullptr) == Ok;
}

Picture makeFonts(std::vector<::Font>& fonts) {
  Picture sheet = {2048, 256, {}};
  sheet.pixels.assign(size_t(4 * sheet.width * sheet.height), 0);
  int x = 1, y = 1, tallest = 0;
  const HDC screen = CreateCompatibleDC(nullptr);
  for (::Font& font : fonts) {
    const HFONT made = CreateFontW(-font.size, 0, 0, 0, font.weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS,
                                   CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    const HGDIOBJ old = SelectObject(screen, made);
    TEXTMETRICW about;
    GetTextMetricsW(screen, &about);
    font.ascent = float(about.tmAscent);
    for (int code = 32; code < 256; code++) {
      if (code > 126 && code < 0xA1) continue;  // no letters there
      const MAT2 straight = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
      GLYPHMETRICS m;
      const DWORD size = GetGlyphOutlineW(screen, UINT(code), GGO_GRAY8_BITMAP, &m, 0, nullptr, &straight);
      Letter& letter = font.letters[code];
      if (size == GDI_ERROR) continue;
      letter.step = float(m.gmCellIncX);
      if (size == 0) continue;
      std::vector<unsigned char> shape(size);
      GetGlyphOutlineW(screen, UINT(code), GGO_GRAY8_BITMAP, &m, size, shape.data(), &straight);
      const int w = int(m.gmBlackBoxX), h = int(m.gmBlackBoxY), row = (w + 3) & ~3;
      if (x + w + 1 > sheet.width) {
        x = 1;
        y += tallest + 1;
        tallest = 0;
      }
      while (y + h + 1 > sheet.height) {
        sheet.height *= 2;
        sheet.pixels.resize(size_t(4 * sheet.width * sheet.height), 0);
      }
      for (int py = 0; py < h; py++)
        for (int px = 0; px < w; px++) {
          const int shade = shape[size_t(py * row + px)] * 255 / 64;  // 65 steps
          for (int i = 0; i < 4; i++)
            sheet.pixels[size_t(4 * ((y + py) * sheet.width + x + px) + i)] = static_cast<unsigned char>(shade);
        }
      letter.x = float(m.gmptGlyphOrigin.x);
      letter.y = float(-m.gmptGlyphOrigin.y);
      letter.width = float(w);
      letter.height = float(h);
      letter.u0 = float(x);
      letter.v0 = float(y);
      letter.u1 = float(x + w);
      letter.v1 = float(y + h);
      x += w + 1;
      tallest = std::max(tallest, h);
    }
    SelectObject(screen, old);
    DeleteObject(made);
  }
  DeleteDC(screen);
  for (::Font& font : fonts)
    for (Letter& l : font.letters) {
      l.u0 /= float(sheet.width);
      l.u1 /= float(sheet.width);
      l.v0 /= float(sheet.height);
      l.v1 /= float(sheet.height);
    }
  return sheet;
}
