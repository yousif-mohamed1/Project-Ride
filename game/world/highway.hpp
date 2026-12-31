// The curving highway: road, rails, lamps, signs. It is laid out around the bike every frame, so it
// never ends. The origin is the middle of the road next to the bike.
#pragma once

#include "play/corners.hpp"
#include "render/graphics.hpp"

class Highway {
 public:
  static constexpr double LAMP_GAP = 40;       // m between two street lamps
  void build(Graphics& g, const Config& cfg);  // cfg: the bike the speed signs are for
  void layOut(double distance);                // first, every frame
  void draw(Graphics& g, bool wet, bool day, double distance);
  // A place on the road, x metres right of the middle. False if that piece is not drawn now.
  bool place(Move& out, double distance, double x, double up = 0) const;
  void lamps(Scenery& s, int most) const;                         // the nearest ones
  double from() const { return 2.0 * double(slices[0].number); }  // the piece of road that is drawn now
  double to() const { return 2.0 * double(slices[SLICES - 1].number); }
  float floor() const;  // just below the lowest piece of road in sight

 private:
  static const int BEHIND = 70, AHEAD = 300, SLICES = BEHIND + AHEAD + 1;  // slices of 2 m behind and ahead of the bike
  struct Slice {
    long number = 0;
    float x = 0, y = 0, z = 0, angle = 0, tilt = 0, cos = 1, sin = 0;
  };
  Slice slices[SLICES];
  struct Repeated {
    int shape, look, every;
    std::vector<float> xs;
    float y;
    bool lamp = false;  // only there at night
  };
  std::vector<Repeated> objects;
  struct Plate {
    double at;
    int look;
  };
  std::vector<Plate> plates;
  RoadSigns signs;
  int groundLook = 0, tarmac = 0, paint = 0, metal = 0, pool = 0, mirrorPaint = 0, yellow = 0, reflector = 0, sign = 0,
      arrows[2] = {};
  int groundShape = 0, arrowShape = 0, plateShape = 0, post = 0, water = 0, plainAsphalt = 0, fineAsphalt = 0;
};
