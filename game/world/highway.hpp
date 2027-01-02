// The curving highway: road, rails, lamps, signs. It is laid out around the bike every frame, so it
// never ends. The origin is the middle of the road next to the bike.
#pragma once

#include "play/corners.hpp"
#include "world/land.hpp"
#include "world/places.hpp"

class Highway {
 public:
  static constexpr double LAMP_GAP = 40;       // m between two street lamps
  void build(Graphics& g, const Config& cfg);  // cfg: the bike the speed signs are for
  void layOut(double distance);                // first, every frame
  // dusk: by day, but the windows are lit already
  void draw(Graphics& g, bool wet, bool day, bool dusk, double distance, double time);
  // A place on the road, x metres right of the middle. False if that piece is not drawn now.
  bool place(Move& out, double distance, double x, double up = 0) const;
  void lamps(Scenery& s, int most, bool day) const;  // the nearest ones. By day only those in the tunnel

  double from() const { return 2.0 * double(slices.front().number); }  // the piece of road that is drawn now
  double to() const { return 2.0 * double(slices.back().number); }
  const Land& ground() const { return land; }

 private:
  static const int BEHIND = 70, AHEAD = 300, SLICES = BEHIND + AHEAD + 1;  // slices of 2 m behind and ahead of the bike
  using Slice = RoadSlice;
  std::vector<Slice> slices = std::vector<Slice>(SLICES);
  Land land;
  Places places;
  struct Repeated {
    int shape, look, every;
    std::vector<float> xs;
    float y;
    bool lamp = false;  // only there at night
  };
  std::vector<Repeated> objects;
  struct Plate {
    double at;
    int limit, triangle;  // what is painted on the round sign and on the triangle
  };
  std::vector<Plate> plates;
  RoadSigns signs;
  int groundLook = 0, tarmac = 0, paint = 0, metal = 0, pool = 0, mirrorPaint = 0, arrows[2] = {};
  int groundShape = 0, water = 0, plainAsphalt = 0, fineAsphalt = 0;
};
