// Builds the simple shapes everything is made of.
#pragma once

#include "render/maths.hpp"

#include <vector>

struct Vertex { Vec at, normal; float u = 0, v = 0; };

struct Shape {
  std::vector<Vertex> points;
  std::vector<unsigned> corners;                    // three for each triangle

  Shape& moved(const Move& move);
  Shape& add(const Shape& other);
};

Shape box(Vec size, Vec at = {});
Shape plane(float width, float height);             // stands up, facing backwards (+z)
Shape floorPlane(float width, float length);        // lies down, facing up
Shape cylinder(float top, float bottom, float height, int sides);
// startAround, around, startDown, down: which part of the ball, in radians.
Shape ball(float radius, int sides, int rings, float startAround = 0, float around = 6.2831853f, float startDown = 0, float down = 3.1415927f);
Shape ring(float radius, float tube, int tubeSides, int sides);
// A slab drawn from the side as {forwards, up} points, then given a width and rounded edges.
struct Side { float forward, up; };
Shape slab(float width, const std::vector<Side>& outline, float bevel, int steps);

// Smooth, curved shapes, for the bikes. They are drawn as {forwards, up} too.
// A body seen from the side, slice by slice from back to front. square: 0 = round, 1 = almost a box.
struct Slice { float forward, bottom, top, half, square = 0.3f; };
Shape loft(const std::vector<Slice>& slices, int sides = 28, int steps = 4);
// A thin curved panel between two edges with the same number of points. bulge: how far its middle stands out.
Shape skin(const std::vector<Vec>& top, const std::vector<Vec>& bottom, float bulge, float thick = 0.006f);
// A pipe through these points. radius: one for each point.
Shape tube(const std::vector<Vec>& path, const std::vector<float>& radius, int sides = 14, int steps = 5);
// Something round that turns around the x axis: a tyre, a rim, a disc. The outline is {distance from the middle, sideways}.
// A picture on it goes across once in this many metres, and around this many times.
Shape turned(const std::vector<Side>& outline, int sides = 64, float across = 1, float around = 1);
Shape mirrored(Shape shape);                       // the same for the other side of the bike
