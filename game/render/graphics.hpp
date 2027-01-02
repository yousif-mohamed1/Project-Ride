// Draws with DirectX 12. The game hands over shapes once, and then says every frame where copies
// of them are. The world is drawn first and smeared by the speed; the bike is drawn sharp over it.
#pragma once

#include "render/shapes.hpp"

#include <string>
#include <vector>

// What a surface looks like. The same row of numbers as in shaders.hlsl.
struct Look {
  Color color;             // how much of each colour it throws back
  float roughness = 1;     // 0 = a mirror, 1 = chalk
  Color glow = {0, 0, 0};  // light it gives itself
  float metalness = 0;
  float opacity = 1;
  int picture = -1;       // painted over the colour
  int roughPicture = -1;  // where water stands, for the road
  int plain = 0;          // 1 = always this bright, without lamps
  float mirror = 0;       // how much of the night it mirrors
  float fog = 1;
  float coat = 0;    // clear lacquer over the paint: 1 = a car
  float line = 0;    // 1 = the normals of the points are colours
  int road = 0;      // 1 = asphalt with stones and wheel tracks, 2 = another flat floor, 3 = grass, 4 = leaves
  int flat = 0;      // 1 = paint on the road, too thin for a shadow
  int surface = -1;  // a picture of the material itself, such as leather: colours, and the height in its alpha
  float bump = 0;    // m from the deepest to the highest point of it
};

struct Copy {
  Copy(const Move& m = {}, Color color = {}, float drift = 1)
      : x{m.x.x, m.y.x, m.z.x, m.at.x},
        y{m.x.y, m.y.y, m.z.y, m.at.y},
        z{m.x.z, m.y.z, m.z.z, m.at.z},
        color(color),
        drift(drift) {}
  float x[4], y[4], z[4];
  Color color;
  float drift;  // 1 = stands still in the world, 0 = moves along with us: no motion blur
};

enum class Blend { Solid, Glass, Added };  // Added: light on top of what is there
// Unseen: only in shadows and mirror images. Painted: a part of the world that has no shadow and no mirror image.
enum class Layer { World, Bike, Unseen, Painted };

struct Lamp {
  Vec at;
  float range = 0;
  Color color = {0, 0, 0};
  float decay = 2;
  Vec along;
  float wide = -2;  // cosines of the cone, for a spotlight. -2 = shines everywhere
  float size = 0;   // m, the bigger the lamp, the softer its shadows
  float close = 0;  // a wide lamp does not blind what is right in front of it
  float spare = 0;
  float narrow = -2;
};

// A corner of something flat on the screen, in pixels. halfWidth > 0: a box with round corners, and u, v
// are the distance from its middle. halfWidth = 0: a letter.
struct FlatPoint {
  float x, y, u, v, halfWidth, halfHeight, round, color[4];
};

struct Camera {
  Move place;        // z points backwards, away from what it sees
  float angle = 60;  // degrees from the bottom to the top of the picture
};

static const int MOST_LAMPS = 48;

struct Scenery {  // the light and the air of this frame
  Camera camera;
  Color fog, overhead, sky, ground;
  float fogDensity = 0, mirrorTurn = 0, glare = 0;
  float compass = 0;  // which way the road goes, so the sky stays where it is
  float rain = 0;     // 1 = it rains: the clouds have no gaps
  float day = 0;      // 1 = a grey day, 0 = night
  float mood = 0;     // by day: 0 = plain, 1 = gloomy, 2 = dusk
  float lens = 0;     // 1 = seen by a small camera on the helmet
  double time = 0;    // s, moves the clouds and the rings of the rain
  Vec blur;           // m the world moves while the shutter is open
  Lamp lamps[MOST_LAMPS];
  int lampCount = 0;
  void add(const Lamp& lamp) {
    if (lampCount < MOST_LAMPS) lamps[lampCount++] = lamp;
  }
  int night = 0, softNight = 0;  // pictures that shiny things mirror
};

class Graphics {
 public:
  bool open(void* window, int width, int height);  // false: this PC cannot do it
  void resize(int width, int height);
  void close();
  // The card stopped working, for example because its driver crashed. From then on nothing here does anything.
  bool lost() const;
  void loseCard();  // for tests: make that happen

  int addShape(const Shape& shape);
  int addLook(const Look& look) {
    looks.push_back(look);
    return int(looks.size()) - 1;
  }
  // 4 bytes for each pixel. screenColors: true for pictures, false for measurements.
  int addPicture(int width, int height, const unsigned char* pixels, bool screenColors, bool smaller = true);
  void changePicture(int picture, int width, int height, const unsigned char* pixels);  // one without smaller sizes
  // Brightness that goes far above white. levels: each half the size of the one before.
  int addLight(int width, int height, const std::vector<std::vector<float>>& levels);
  void load();  // after the last shape

  bool canTrace = false;  // this card can trace rays of light
  bool rays = false;      // do it. Off = the painted shadows and mirror images

  std::vector<Look> looks;  // may change every frame

  void draw(Layer layer, Blend blend, int shape, int look, const std::vector<Copy>& copies);
  void draw(Layer layer, Blend blend, int shape, int look, const Copy& copy);
  // A long band: two points for each step.
  void strip(Layer layer, Blend blend, int look, const std::vector<Vertex>& points);
  // Two points for each line. Their normal is used as their colour.
  void lines(Layer layer, Blend blend, int look, const std::vector<Vertex>& points);
  void flat(int letters, const std::vector<FlatPoint>& points);  // three for each triangle

  // Shows everything drawn since the last time. save: also put it in here, 4 bytes for each pixel.
  void show(const Scenery& scenery, std::vector<unsigned char>* save = nullptr);
  int width = 0, height = 0;
  float graphicsTime = 0;  // ms the card worked on the last picture

 private:
  struct Part {
    Layer layer;
    Blend blend;
    int kind, shape, look;
    unsigned first, count;
    size_t points;
  };
  void growTrees();
  void paint(const Scenery& scenery, std::vector<unsigned char>* save);
  // The steps of one picture, in this order.
  struct Frame;
  Frame handOver(const Scenery& scenery);
  void handOverForRays(Frame& frame);
  void begin(const Frame& frame);
  void paintWorld(const Frame& frame);
  void paintBike(const Frame& frame);
  void paintGlare();
  void paintScreen(const Frame& frame, int screen);
  void drawLayer(const Frame& frame, Layer layer, bool solid, bool onlyDepth = false);
  std::vector<Part> parts;
  std::vector<Copy> copies;
  std::vector<Vertex> moving;  // points that are new every frame
  std::vector<FlatPoint> flats;
  int letters = 0;
  struct Card;
  Card* card = nullptr;
};
