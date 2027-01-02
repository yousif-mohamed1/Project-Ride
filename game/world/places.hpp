// A German Autobahn: the city, the lake, the forest, the mountain with its tunnel, and the fields.
// native/road.cpp says where the road goes, this says what stands beside it. Almost everything is in
// models/autobahn.blend.
#pragma once

#include "render/models.hpp"

// A piece of road, 2 m long. number: counted from the start of the ride.
struct RoadSlice {
  long number = 0;
  float x = 0, y = 0, z = 0, angle = 0, tilt = 0, cos = 1, sin = 0;
};

// How much this is a place, from 0 to 1. at: m on the lap.
namespace place {
float city(float at);
float lake(float at);
float forest(float at);
float mountain(float at);
float tunnel(float at);  // the mountain the tunnel goes through, and the cut in front of it
float fields(float at);
inline const float OTHER = -20.5f;  // m, the middle of the lanes that come towards us
inline const float WATER = -6;      // m, how high the lake is. The road starts at 0

// m from the middle of our road to a place beside it. x: from the middle of the lanes on that side (0 = left).
inline float beside(int side, float x) { return side ? x : (OTHER - x); }
}  // namespace place

// Helpers for things that are always the same at the same place.
float smooth(float from, float to, float value);
float chance(long a, int b, int c);  // always the same number 0..1 for the same three numbers
float wave(float at, int which);     // a smooth line through such numbers
float onLap(long number);            // m on the lap of this slice

class Places {
 public:
  enum Thing {
    RAIL,
    MEDIAN,
    MARKER,
    PHONE,
    GANTRY,
    ROUND_SIGN,
    TRIANGLE_SIGN,
    CHEVRON_SIGN,
    EXIT_SIGN,
    NOISE_WALL,
    TIMBER_HOUSE,
    HOUSE,
    BARN,
    CHURCH,
    OFFICE,
    FLATS,
    TOWER,
    STATION,
    MAST,
    BLADES,
    BALE,
    FENCE,
    DECK,
    PIER,
    BRIDGE,
    TUBE,
    RING,
    TUNNEL_LAMPS,
    ESCAPE,
    COVER,
    PORTAL,
    ROCK,
    ISLAND,
    THINGS
  };
  void build(Graphics& g, int grass);
  // ground: how high the land is, compared with the road. time: s, turns the windmills.
  template <class Ground>
  void draw(Graphics& g, const std::vector<RoadSlice>& road, bool day, bool dusk, float time, const Ground& ground) {
    spots.clear();
    for (const RoadSlice& s : road) find(s, day);
    for (Spot& p : spots)
      if (p.onLand) p.at.at.y += ground(*p.slice, p.side, p.x);
    show(g, day, dusk, time, road);
  }
  // One of the things. look: what to paint on a sign.
  void put(Graphics& g, Thing thing, const std::vector<Copy>& copies, int look = -1) const;

 private:
  struct Piece {
    int shape, look;
    bool sign;
    int right = -1;  // for a sign: the right half of two
  };
  struct Spot {
    Thing thing;
    Move at;
    Color color;
    const RoadSlice* slice;
    int side;
    float x;
    bool onLand;
    int look = -1;
  };
  void find(const RoadSlice& s, bool day);
  void show(Graphics& g, bool day, bool dusk, float time, const std::vector<RoadSlice>& road);

  std::vector<Spot> spots;
  std::vector<Piece> pieces[THINGS];
  int lake = 0, water = 0, litWindow = 0;
  int boards[3] = {}, triangles[3] = {}, rounds[2] = {};  // pictures of the signs
};
