// The land beside the road by day: grassy hills and trees. Nothing of it is saved: the same
// place on the road always gives the same land.
#pragma once

#include "world/places.hpp"

class Land {
 public:
  void build(Graphics& g);
  // here: the slice next to the bike. floor: the height of the flat ground far away.
  void draw(Graphics& g, const std::vector<RoadSlice>& road, int here, float floor);
  bool nearBridge(long number, int slices) const;  // a bridge over the road. 0 slices: it stands here
  float below(long number) const;  // how far the lowest land here lies under the road, a negative number
  // Compared with the road. x: from the middle of the nearest lanes, see place::beside.
  float height(long number, int side, float x) const;
  float room(long number, int side) const;  // m from the middle of the lanes that belong to the land here
  int grass = 0;

 private:
  static const int KINDS = 4, SIZES = 3;  // the last kind is a bush. SIZES: near, further, far
  void hills(Graphics& g, const std::vector<RoadSlice>& road, float floor);
  void plants(Graphics& g, const std::vector<RoadSlice>& road, int here);

  std::vector<float> rooms[2];  // m from the middle of the road that belong to this piece of it, left and right
  std::vector<int> bridges;     // places in the lap, in slices
  std::vector<float> depth;     // m from the road down to the bottom of the lake
  int leaves = 0, bark = 0, blades = 0;
  int crowns[KINDS][SIZES] = {}, trunks[KINDS] = {}, tuft = 0;
  std::vector<Vertex> points;
};
