#include "render/shapes.hpp"

#include <array>
#include <map>

static const float PI = 3.14159265f;

Shape& Shape::moved(const Move& move) {
  // Normals turn with the sides they stand on, also when the shape is stretched.
  const Move sides = {cross(move.y, move.z), cross(move.z, move.x), cross(move.x, move.y), {}};
  for (Vertex& p : points) {
    p.at = move(p.at);
    p.normal = normalize(sides.turn(p.normal));
  }
  return *this;
}

Shape& Shape::add(const Shape& other) {
  const unsigned first = unsigned(points.size());
  points.insert(points.end(), other.points.begin(), other.points.end());
  for (unsigned corner : other.corners) corners.push_back(first + corner);
  return *this;
}

// Four points around a flat side, in the order you see them from outside: against the clock.
static void quad(Shape& s, Vec a, Vec b, Vec c, Vec d) {
  const Vec normal = normalize(cross(b - a, c - a));
  const unsigned first = unsigned(s.points.size());
  s.points.insert(s.points.end(), {{a, normal, 0, 1}, {b, normal, 1, 1}, {c, normal, 1, 0}, {d, normal, 0, 0}});
  for (unsigned i : {0, 1, 2, 0, 2, 3}) s.corners.push_back(first + i);
}

Shape box(Vec size, Vec at) {
  Shape s;
  const Vec h = size * 0.5f;
  const auto p = [&](float x, float y, float z) { return Vec{at.x + x * h.x, at.y + y * h.y, at.z + z * h.z}; };
  quad(s, p(-1, -1, 1), p(1, -1, 1), p(1, 1, 1), p(-1, 1, 1));
  quad(s, p(1, -1, -1), p(-1, -1, -1), p(-1, 1, -1), p(1, 1, -1));
  quad(s, p(1, -1, 1), p(1, -1, -1), p(1, 1, -1), p(1, 1, 1));
  quad(s, p(-1, -1, -1), p(-1, -1, 1), p(-1, 1, 1), p(-1, 1, -1));
  quad(s, p(-1, 1, 1), p(1, 1, 1), p(1, 1, -1), p(-1, 1, -1));
  quad(s, p(-1, -1, -1), p(1, -1, -1), p(1, -1, 1), p(-1, -1, 1));
  return s;
}

Shape plane(float width, float height) {
  Shape s;
  const float x = width / 2, y = height / 2;
  quad(s, {-x, -y, 0}, {x, -y, 0}, {x, y, 0}, {-x, y, 0});
  return s;
}
Shape floorPlane(float width, float length) { return plane(width, length).moved(turnX(-PI / 2)); }

// Joins rows of points into triangles. Row 0 is the first one, going around against the clock seen from outside.
static void joinRows(Shape& s, unsigned first, int rows, int across) {
  for (int row = 0; row + 1 < rows; row++) {
    for (int i = 0; i + 1 < across; i++) {
      const unsigned a = first + unsigned(row * across + i), b = a + 1, c = a + unsigned(across), d = c + 1;
      const auto triangle = [&](unsigned p, unsigned q, unsigned r) {
        const Vec flat = cross(s.points[q].at - s.points[p].at, s.points[r].at - s.points[p].at);
        if (dot(flat, flat) < 1e-16f) return;  // the tips of a ball
        // Turn it so that the outside is the side its normals are on.
        if (dot(flat, s.points[p].normal + s.points[q].normal + s.points[r].normal) < 0) std::swap(q, r);
        s.corners.insert(s.corners.end(), {p, q, r});
      };
      triangle(a, c, b);
      triangle(b, c, d);
    }
  }
}

Shape cylinder(float top, float bottom, float height, int sides) {
  Shape s;
  const float slope = (bottom - top) / height;
  for (int row = 0; row < 2; row++) {
    for (int i = 0; i <= sides; i++) {
      const float a = 2 * PI * float(i) / float(sides), r = row ? bottom : top;
      s.points.push_back({{r * std::sin(a), row ? -height / 2 : height / 2, r * std::cos(a)},
                          normalize({std::sin(a), slope, std::cos(a)}),
                          float(i) / float(sides),
                          float(row)});
    }
  }
  joinRows(s, 0, 2, sides + 1);
  for (int end = 0; end < 2; end++) {
    const float r = end ? bottom : top, y = end ? -height / 2 : height / 2;
    const Vec normal = {0, end ? -1.0f : 1.0f, 0};
    const unsigned first = unsigned(s.points.size());
    for (int i = 0; i < sides; i++) {
      const float a = 2 * PI * float(i) / float(sides);
      s.points.push_back({{r * std::sin(a), y, r * std::cos(a)}, normal});
    }
    for (unsigned i = 1; i + 1 < unsigned(sides); i++) {
      if (end)
        s.corners.insert(s.corners.end(), {first, first + i + 1, first + i});
      else
        s.corners.insert(s.corners.end(), {first, first + i, first + i + 1});
    }
  }
  return s;
}

Shape ball(float radius, int sides, int rings, float startAround, float around, float startDown, float down) {
  Shape s;
  for (int row = 0; row <= rings; row++) {
    for (int i = 0; i <= sides; i++) {
      const float a = startAround + around * float(i) / float(sides), b = startDown + down * float(row) / float(rings);
      const Vec n = {-std::cos(a) * std::sin(b), std::cos(b), std::sin(a) * std::sin(b)};
      s.points.push_back({n * radius, n, float(i) / float(sides), float(row) / float(rings)});
    }
  }
  joinRows(s, 0, rings + 1, sides + 1);
  return s;
}

Shape ring(float radius, float tube, int tubeSides, int sides) {
  Shape s;
  for (int row = 0; row <= tubeSides; row++) {
    for (int i = 0; i <= sides; i++) {
      const float a = 2 * PI * float(i) / float(sides), b = 2 * PI * float(row) / float(tubeSides);
      const Vec n = {std::cos(b) * std::cos(a), std::cos(b) * std::sin(a), std::sin(b)};
      s.points.push_back({Vec{radius * std::cos(a), radius * std::sin(a), 0} + n * tube, n, float(i) / float(sides),
                          float(row) / float(tubeSides)});
    }
  }
  joinRows(s, 0, tubeSides + 1, sides + 1);
  return s;
}

// Cuts an outline into triangles by taking off one ear at a time. The outline goes against the clock.
static std::vector<unsigned> cutEars(const std::vector<Side>& p) {
  std::vector<unsigned> left, result;
  for (unsigned i = 0; i < p.size(); i++) left.push_back(i);
  const auto turn = [&](unsigned a, unsigned b, unsigned c) {
    return (p[b].forward - p[a].forward) * (p[c].up - p[a].up) - (p[b].up - p[a].up) * (p[c].forward - p[a].forward);
  };
  while (left.size() > 2) {
    const size_t count = left.size();
    bool cut = false;
    for (size_t i = 0; i < count && !cut; i++) {
      const unsigned a = left[(i + count - 1) % count], b = left[i], c = left[(i + 1) % count];
      if (turn(a, b, c) <= 0) continue;
      bool ear = true;
      for (unsigned q : left) {
        if (q != a && q != b && q != c && turn(a, b, q) >= 0 && turn(b, c, q) >= 0 && turn(c, a, q) >= 0) ear = false;
      }
      if (!ear) continue;
      result.insert(result.end(), {a, b, c});
      left.erase(left.begin() + long(i));
      cut = true;
    }
    if (!cut) break;  // a damaged outline
  }
  return result;
}

Shape slab(float width, const std::vector<Side>& drawn, float bevel, int steps) {
  std::vector<Side> outline = drawn;
  const size_t count = outline.size();
  float area = 0;
  for (size_t i = 0; i < count; i++) {
    const Side a = outline[i], b = outline[(i + 1) % count];
    area += a.forward * b.up - b.forward * a.up;
  }
  if (area < 0) std::reverse(outline.begin(), outline.end());

  // Which way each point moves when the outline grows by one.
  std::vector<Side> grow(count);
  for (size_t i = 0; i < count; i++) {
    const Side before = outline[(i + count - 1) % count], now = outline[i], after = outline[(i + 1) % count];
    const auto out = [](Side a, Side b) {
      const float x = b.forward - a.forward, y = b.up - a.up, l = std::hypot(x, y);
      return Side{y / l, -x / l};
    };
    const Side a = out(before, now), b = out(now, after);
    const float open = std::max(0.3f, 1 + a.forward * b.forward + a.up * b.up);
    grow[i] = {(a.forward + b.forward) / open, (a.up + b.up) / open};
  }

  // Layers from the left side to the right side: small, growing, full, full, shrinking, small.
  struct Layer {
    float x, size;
  };
  std::vector<Layer> layers;
  const float half = width / 2;
  for (int i = 0; i <= steps; i++) {
    const float a = PI / 2 * float(i) / float(steps);
    layers.push_back({-half + bevel * (1 - std::cos(a)), 0.6f * bevel * std::sin(a)});
  }
  for (int i = steps; i >= 0; i--) layers.push_back({-layers[size_t(i)].x, layers[size_t(i)].size});
  const auto point = [&](size_t i, Layer layer) {
    i %= count;
    return Vec{layer.x, outline[i].up + grow[i].up * layer.size, -(outline[i].forward + grow[i].forward * layer.size)};
  };

  Shape s;
  for (size_t l = 0; l + 1 < layers.size(); l++) {
    for (size_t i = 0; i < count; i++)
      quad(s, point(i, layers[l]), point(i + 1, layers[l]), point(i + 1, layers[l + 1]), point(i, layers[l + 1]));
  }
  const std::vector<unsigned> ears = cutEars(outline);
  for (int end = 0; end < 2; end++) {
    const unsigned first = unsigned(s.points.size());
    for (size_t i = 0; i < count; i++)
      s.points.push_back({point(i, end ? layers.back() : layers.front()), {end ? 1.0f : -1.0f, 0, 0}});
    for (size_t i = 0; i < ears.size(); i += 3) {
      if (end)
        s.corners.insert(s.corners.end(), {first + ears[i], first + ears[i + 1], first + ears[i + 2]});
      else
        s.corners.insert(s.corners.end(), {first + ears[i], first + ears[i + 2], first + ears[i + 1]});
    }
  }
  return s;
}

// Closes a rough shape: turns it the right way out, and gives it normals that are smooth over gentle
// bends and sharp over edges of more than about 40 degrees.
static Shape finished(const std::vector<Vec>& points, const std::vector<unsigned>& corners,
                      const std::vector<Side>* onPicture = nullptr) {
  double inside = 0;
  for (size_t i = 0; i < corners.size(); i += 3)
    inside += dot(points[corners[i]], cross(points[corners[i + 1]], points[corners[i + 2]]));
  // Points at the same place belong together, also where a shape closes in a ring.
  std::map<std::array<int, 3>, std::vector<Vec>> around;
  const auto place = [](Vec p) {
    return std::array<int, 3>{int(std::lround(p.x * 2e4f)), int(std::lround(p.y * 2e4f)), int(std::lround(p.z * 2e4f))};
  };
  std::vector<std::array<Vec, 3>> sides;
  std::vector<std::array<unsigned, 3>> numbers;
  for (size_t i = 0; i < corners.size(); i += 3) {
    std::array<Vec, 3> t = {points[corners[i]], points[corners[i + 1]], points[corners[i + 2]]};
    std::array<unsigned, 3> number = {corners[i], corners[i + 1], corners[i + 2]};
    if (inside < 0) {
      std::swap(t[1], t[2]);
      std::swap(number[1], number[2]);
    }
    const Vec flat = cross(t[1] - t[0], t[2] - t[0]);  // as long as the triangle is large
    if (length(flat) < 1e-9f) continue;
    sides.push_back(t);
    numbers.push_back(number);
    for (const Vec& p : t) around[place(p)].push_back(flat);
  }
  Shape s;
  for (size_t i = 0; i < sides.size(); i++) {
    const auto& t = sides[i];
    const Vec mine = normalize(cross(t[1] - t[0], t[2] - t[0]));
    for (size_t k = 0; k < 3; k++) {
      const Vec& p = t[k];
      Vec normal;
      for (const Vec& other : around[place(p)])
        if (dot(mine, normalize(other)) > 0.76f) normal += other;
      s.corners.push_back(unsigned(s.points.size()));
      const Side place = onPicture ? (*onPicture)[numbers[i][k]] : Side{};
      s.points.push_back({p, normalize(normal), place.forward, place.up});
    }
  }
  return s;
}

// Joins rows of points into a net. around: the last point of a row meets the first. ends: closes both ends.
static void net(std::vector<unsigned>& corners, int rows, int across, bool around, bool ends) {
  const auto at = [&](int row, int i) { return unsigned(row * across + i % across); };
  for (int row = 0; row + 1 < rows; row++) {
    for (int i = 0; i < (around ? across : across - 1); i++) {
      for (const unsigned c :
           {at(row, i), at(row + 1, i), at(row, i + 1), at(row, i + 1), at(row + 1, i), at(row + 1, i + 1)})
        corners.push_back(c);
    }
  }
  if (!ends) return;
  for (int i = 1; i + 1 < across; i++) {
    for (const unsigned c : {at(0, 0), at(0, i), at(0, i + 1), at(rows - 1, 0), at(rows - 1, i + 1), at(rows - 1, i)})
      corners.push_back(c);
  }
}

// A smooth line through four numbers, between the second and the third (Catmull-Rom).
static float through(float a, float b, float c, float d, float t) {
  return 0.5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
}
template <class Read>
static float along(int count, float where, Read read) {
  const int i = std::min(int(where), count - 2);
  const auto at = [&](int n) { return read(size_t(std::clamp(n, 0, count - 1))); };
  return through(at(i - 1), at(i), at(i + 1), at(i + 2), where - float(i));
}

Shape loft(const std::vector<Slice>& slices, int sides, int steps) {
  const int count = int(slices.size()), rows = (count - 1) * steps + 1;
  std::vector<Vec> points;
  std::vector<unsigned> corners;
  for (int row = 0; row < rows; row++) {
    const auto read = [&](float Slice::* what) {
      return along(count, float(row) / float(steps), [&](size_t i) { return slices[i].*what; });
    };
    const float bottom = read(&Slice::bottom), top = std::max(read(&Slice::top), bottom + 0.001f),
                half = std::max(read(&Slice::half), 0.001f);
    const float power = 2 / (2 + 4 * std::clamp(read(&Slice::square), 0.0f, 1.0f));  // 1 = an ellipse, smaller = boxier
    for (int i = 0; i < sides; i++) {
      const float a = 2 * PI * float(i) / float(sides), c = std::cos(a), s = std::sin(a);
      const auto bent = [&](float v) { return std::copysign(std::pow(std::abs(v), power), v); };
      points.push_back({half * bent(c), (bottom + top) / 2 + (top - bottom) / 2 * bent(s), -read(&Slice::forward)});
    }
  }
  net(corners, rows, sides, true, true);
  return finished(points, corners);
}

// More points on the same line, so that it bends smoothly.
static std::vector<Vec> smoother(const std::vector<Vec>& line) {
  if (line.size() < 3) return line;
  std::vector<Vec> result;
  const int count = int(line.size()), steps = 4;
  for (int i = 0; i <= (count - 1) * steps; i++) {
    const auto read = [&](float Vec::* what) {
      return along(count, float(i) / float(steps), [&](size_t n) { return line[n].*what; });
    };
    result.push_back({read(&Vec::x), read(&Vec::y), read(&Vec::z)});
  }
  return result;
}

Shape skin(const std::vector<Vec>& above, const std::vector<Vec>& below, float bulge, float thick) {
  const std::vector<Vec> top = smoother(above), bottom = smoother(below);
  const int count = int(top.size()), rows = 9;
  std::vector<Vec> points;
  std::vector<unsigned> corners;
  // Around the edge of a thin plate: down the outside, and up again on the inside.
  for (int i = 0; i < count; i++) {
    const Vec a = top[size_t(i)], b = bottom[size_t(i)];
    const Vec next = top[size_t(std::min(i + 1, count - 1))] + bottom[size_t(std::min(i + 1, count - 1))],
              last = top[size_t(std::max(i - 1, 0))] + bottom[size_t(std::max(i - 1, 0))];
    Vec out = normalize(cross(next - last, b - a));
    const Vec middle = (a + b) * 0.5f;
    if (dot(out, {middle.x, middle.y - 0.6f, 0}) < 0) out = out * -1;  // away from the middle of the bike
    for (int side = 0; side < 2; side++)
      for (int r = 0; r < rows; r++) {
        const float t = float(side ? rows - 1 - r : r) / float(rows - 1);
        points.push_back(a + (b - a) * t + out * (4 * bulge * t * (1 - t) - (side ? thick : 0)));
      }
  }
  net(corners, count, 2 * rows, true, true);
  return finished(points, corners);
}

Shape tube(const std::vector<Vec>& path, const std::vector<float>& radius, int sides, int steps) {
  const int count = int(path.size());
  if (count == 2) steps = 1;
  const int rows = (count - 1) * steps + 1;
  std::vector<Vec> points, line;
  std::vector<unsigned> corners;
  for (int row = 0; row < rows; row++) {
    const auto read = [&](float Vec::* what) {
      return along(count, float(row) / float(steps), [&](size_t i) { return path[i].*what; });
    };
    line.push_back({read(&Vec::x), read(&Vec::y), read(&Vec::z)});
  }
  Vec side = {1, 0, 0};
  for (int row = 0; row < rows; row++) {
    const Vec way = normalize(line[size_t(std::min(row + 1, rows - 1))] - line[size_t(std::max(row - 1, 0))]);
    if (std::abs(dot(way, side)) > 0.95f) side = {0, 0, 1};
    side = normalize(side - way * dot(side, way));  // carried along, so the pipe does not twist
    const Vec up = cross(way, side);
    const float r = along(count, float(row) / float(steps), [&](size_t i) { return radius[i]; });
    for (int i = 0; i < sides; i++) {
      const float a = 2 * PI * float(i) / float(sides);
      points.push_back(line[size_t(row)] + (side * std::cos(a) + up * std::sin(a)) * r);
    }
  }
  net(corners, rows, sides, true, true);
  return finished(points, corners);
}

Shape turned(const std::vector<Side>& outline, int sides, float across, float around) {
  const int count = int(outline.size());
  std::vector<Vec> points;
  std::vector<unsigned> corners;
  std::vector<Side> onPicture;
  for (int row = 0; row <= sides; row++) {
    const float a = 2 * PI * float(row) / float(sides);
    for (const Side& p : outline) {
      points.push_back({p.up, p.forward * std::cos(a), p.forward * std::sin(a)});
      onPicture.push_back({p.up / across + 0.5f, float(row) / float(sides) * around});
    }
  }
  net(corners, sides + 1, count, true, false);
  return finished(points, corners, &onPicture);
}

Shape mirrored(Shape s) {
  for (Vertex& p : s.points) {
    p.at.x = -p.at.x;
    p.normal.x = -p.normal.x;
  }
  for (size_t i = 0; i < s.corners.size(); i += 3) std::swap(s.corners[i + 1], s.corners[i + 2]);
  return s;
}
