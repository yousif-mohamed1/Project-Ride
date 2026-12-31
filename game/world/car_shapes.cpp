#include "world/car_shapes.hpp"

#include <array>
#include <functional>
#include <map>
#include <set>
#include <tuple>

static const float PI = 3.14159265f;

// Loose triangles that become a smooth shape. Edges sharper than about 35 degrees stay sharp.
struct Skin {
  std::vector<std::array<Vec, 3>> triangles;

  void quad(Vec a, Vec b, Vec c, Vec d) {  // against the clock, seen from outside
    for (const auto& t : {std::array<Vec, 3>{a, b, c}, std::array<Vec, 3>{a, c, d}}) {
      const Vec n = cross(t[1] - t[0], t[2] - t[0]);
      if (dot(n, n) > 1e-14f) triangles.push_back(t);
    }
  }
  Shape shape() const {
    using Key = std::tuple<int, int, int>;
    const auto key = [](Vec v, float fine) {
      return Key{int(std::lround(v.x * fine)), int(std::lround(v.y * fine)), int(std::lround(v.z * fine))};
    };
    std::map<Key, std::vector<Vec>> around;  // the sides that meet in each point
    for (const auto& t : triangles)
      for (const Vec p : t) around[key(p, 5000)].push_back(cross(t[1] - t[0], t[2] - t[0]));
    Shape s;
    std::map<std::pair<Key, Key>, unsigned> known;
    for (const auto& t : triangles) {
      const Vec flat = normalize(cross(t[1] - t[0], t[2] - t[0]));
      for (const Vec p : t) {
        Vec normal;
        for (const Vec other : around[key(p, 5000)])
          if (dot(normalize(other), flat) > 0.82f) normal += other;
        normal = normalize(normal);
        const auto [at, fresh] = known.insert({{key(p, 5000), key(normal, 200)}, unsigned(s.points.size())});
        if (fresh) s.points.push_back({p, normal});
        s.corners.push_back(at->second);
      }
    }
    return s;
  }
};

// A smooth line through points: {m behind the middle, value}.
struct Line {
  std::vector<std::pair<float, float>> points;
  float operator()(float z) const {
    if (z <= points.front().first) return points.front().second;
    for (size_t i = 1; i < points.size(); i++) {
      if (z > points[i].first) continue;
      const auto slope = [&](size_t k) {
        if (k == 0 || k + 1 == points.size()) return 0.0f;
        const float a = (points[k].second - points[k - 1].second) / (points[k].first - points[k - 1].first),
                    b = (points[k + 1].second - points[k].second) / (points[k + 1].first - points[k].first);
        return a * b <= 0 ? 0.0f : 2 * a * b / (a + b);  // never swings past a point
      };
      const float wide = points[i].first - points[i - 1].first, t = (z - points[i - 1].first) / wide, t2 = t * t,
                  t3 = t2 * t;
      return (2 * t3 - 3 * t2 + 1) * points[i - 1].second + (t3 - 2 * t2 + t) * wide * slope(i - 1) +
             (3 * t2 - 2 * t3) * points[i].second + (t3 - t2) * wide * slope(i);
    }
    return points.back().second;
  }
};

// Everything that makes one car different from another. Lengths in m, z is backwards.
struct Plan {
  float half, wide, wheel, track;
  float axles[2];              // z of the front and the back wheels
  Line bottom, shoulder, top;  // the body under the windows
  float glass[4];              // z: foot of the windscreen, its top, the end of the roof, the foot of the back window
  float roof, foot, head;      // height of the roof, and half the width of the cabin at its foot and its top
  std::vector<float> posts;    // z of the posts between the doors
  float nose = 0.26f, end = 0.16f;  // how much the front and the back get narrower
};

struct BodyMaker {
  const Plan& plan;
  static const int LINES = 13;

  float width(float z) const {
    const float room = 0.8f, u = std::clamp((std::abs(z) - (plan.half - room)) / room, 0.0f, 1.0f);
    return plan.wide * (1 - (z < 0 ? plan.nose : plan.end) * std::pow(u, 2.4f));
  }
  float arch(float z) const {  // the edge of the opening for the wheel, or 0
    const float r = plan.wheel + 0.055f;
    for (const float axle : plan.axles)
      if (std::abs(z - axle) < r) return plan.wheel + std::sqrt(r * r - (z - axle) * (z - axle));
    return 0;
  }
  // Half a slice of the body, from under the sill to the middle of the top: {sideways, up}.
  std::array<Side, LINES> slice(float z) const {
    const float w = width(z), low = plan.bottom(z), s = plan.shoulder(z), t = std::max(plan.top(z), s + 0.02f),
                high = s - low, cut = arch(z);
    std::array<Side, LINES> points = {{{w - 0.24f, low},
                                       {w - 0.035f, low},
                                       {w - 0.012f, low + 0.03f},
                                       {w - 0.004f, low + 0.18f * high},
                                       {w - 0.012f, low + 0.42f * high},
                                       {w - 0.016f, low + 0.62f * high},  // a hollow under the line along the doors
                                       {w, low + 0.76f * high},
                                       {w - 0.012f, low + 0.90f * high},
                                       {w - 0.045f, s},
                                       {w - 0.105f, s + 0.45f * (t - s)},
                                       {w - 0.24f, s + 0.82f * (t - s)},
                                       {w * 0.42f, t - 0.006f},
                                       {0, t}}};
    // The corners of the bumpers are round.
    const float left = plan.half - std::abs(z), round = 0.09f;
    if (left < round) {
      const float in = round - std::sqrt(std::max(0.0f, round * round - (round - left) * (round - left)));
      for (Side& p : points) p = {std::max(0.0f, p.forward - in * 0.7f), mix(p.up, (low + t) / 2, in * 0.9f)};
    }
    if (cut > 0)
      for (Side& p : points) p.up = std::max(p.up, cut);
    return points;
  }
  // How far the body reaches sideways at this height.
  float reach(float z, float up) const {
    const auto points = slice(z);
    if (up < points[1].up || up > points[LINES - 1].up) return 0;
    for (int i = 2; i < LINES; i++)
      if (up <= points[size_t(i)].up) {
        const Side a = points[size_t(i - 1)], b = points[size_t(i)];
        return mix(a.forward, b.forward, (up - a.up) / std::max(1e-5f, b.up - a.up));
      }
    return 0;
  }
  // Where a line straight from the front (way -1) or the back (1) meets the body.
  float meet(float x, float up, float way) const {
    float out = plan.half, in = plan.half - 0.9f;
    if (reach(way * (out - 0.001f), up) >= std::abs(x)) return way * out;
    for (int i = 0; i < 22; i++) {
      const float middle = (out + in) / 2;
      (reach(way * middle, up) >= std::abs(x) ? in : out) = middle;
    }
    return way * in;
  }

  Skin body() const {
    std::set<float> places;
    for (int i = 0; i <= 56; i++) places.insert(mix(-plan.half, plan.half, float(i) / 56));
    for (int i = 0; i <= 6; i++)
      for (const float way : {-1.0f, 1.0f})
        places.insert(way * (plan.half - 0.09f * (1 - std::cos(PI / 12 * float(i)))));
    for (const float axle : plan.axles)
      for (int i = 0; i <= 28; i++) places.insert(axle + (plan.wheel + 0.0549f) * std::cos(PI * float(i) / 28));
    Skin skin;
    std::array<Side, LINES> last;
    float before = 0;
    bool first = true;
    const auto both = [&](Vec a, Vec b, Vec c, Vec d) {
      skin.quad(a, b, c, d);
      const auto m = [](Vec v) { return Vec{-v.x, v.y, v.z}; };
      skin.quad(m(d), m(c), m(b), m(a));
    };
    const auto cap = [&](const std::array<Side, LINES>& s, float z, bool back) {
      for (size_t i = 1; i + 1 < LINES; i++) {
        const Vec a = {s[i].forward, s[i].up, z}, b = {s[i + 1].forward, s[i + 1].up, z}, c = {0, b.y, z},
                  d = {0, a.y, z};
        back ? both(a, b, c, d) : both(d, c, b, a);
      }
    };
    for (const float z : places) {
      const auto now = slice(z);
      if (first) cap(now, z, false);
      for (size_t i = 0; !first && i + 1 < LINES; i++)
        both({last[i].forward, last[i].up, before}, {last[i + 1].forward, last[i + 1].up, before},
             {now[i + 1].forward, now[i + 1].up, z}, {now[i].forward, now[i].up, z});
      last = now;
      before = z;
      first = false;
    }
    cap(last, before, true);
    return skin;
  }

  // A piece on the front or the back that follows the body, on both sides. low, high: its edges at each place.
  Shape patch(float way, float from, float to, const std::function<float(float)>& low,
              const std::function<float(float)>& high, float above = 0.006f) const {
    static const int ACROSS = 14, UP = 4;
    Skin skin;
    const auto at = [&](int i, int k, float side) {
      const float x = mix(from, to, float(i) / ACROSS), y = mix(low(x), high(x), float(k) / UP);
      return Vec{side * x, y, meet(x, y, way) + way * above};
    };
    for (const float side : {-1.0f, 1.0f})
      for (int i = 0; i < ACROSS; i++)
        for (int k = 0; k < UP; k++) {
          const Vec a = at(i, k, side), b = at(i + 1, k, side), c = at(i + 1, k + 1, side), d = at(i, k + 1, side);
          side* way > 0 ? skin.quad(a, b, c, d) : skin.quad(b, a, d, c);
        }
    return skin.shape();
  }
  // A dark gap between two panels, or a trim.
  Shape seam(float z, float from, float to, float radius = 0.0035f) const {
    std::vector<Vec> path;
    for (int i = 0; i <= 8; i++) {
      const float up = mix(from, to, float(i) / 8);
      path.push_back({reach(z, up) - radius * 0.3f, up, z});
    }
    const Shape one = tube(path, std::vector<float>(path.size(), radius), 6, 1);
    return Shape(one).add(mirrored(one));
  }
};

// Something with walls all around, ring on ring, with a round roof on top: the cabin of a car or a truck.
// ring(part, angle): a point of the wall. part: 0 = foot, 1 = top. angle: 0 = the middle of the front.
// skinFor: which skin a place belongs to. Its z is the one halfway up, so that edges run straight up the wall.
static void walls(const std::vector<float>& parts, const std::function<Vec(float, float)>& ring, float crown,
                  const std::function<Skin&(Vec, float, float)>& skinFor, Skin& roof) {
  // Points at equal steps along the wall, or the long sides would get only a few.
  static const int AROUND = 144, FINE = 2880;
  std::vector<float> angles, far = {0};
  for (int i = 0; i < FINE; i++)
    far.push_back(far.back() + length(ring(0.5f, 2 * PI * float(i + 1) / FINE) - ring(0.5f, 2 * PI * float(i) / FINE)));
  for (int i = 0, k = 0; i < AROUND; i++) {
    while (far[size_t(k)] < far.back() * float(i) / AROUND) k++;
    angles.push_back(2 * PI * float(k) / FINE);
  }
  angles.push_back(2 * PI);
  const auto angle = [&](int i) { return angles[size_t(i)]; };
  for (size_t r = 0; r + 1 < parts.size(); r++)
    for (int i = 0; i < AROUND; i++) {
      const Vec a = ring(parts[r], angle(i)), b = ring(parts[r], angle(i + 1)), c = ring(parts[r + 1], angle(i + 1)),
                d = ring(parts[r + 1], angle(i));
      const float middle = (angle(i) + angle(i + 1)) / 2, part = (parts[r] + parts[r + 1]) / 2;
      skinFor({ring(part, middle).x, ring(part, middle).y, ring(0.5f, middle).z}, part, middle).quad(b, a, d, c);
    }
  Vec centre;
  for (int i = 0; i < AROUND; i++) centre += ring(1, angle(i)) * (1.0f / AROUND);
  static const int RINGS = 7;
  const auto inside = [&](int k, int i) {
    const float s = 1 - float(k) / RINGS;
    const Vec edge = ring(1, angle(i));
    return Vec{mix(centre.x, edge.x, s), mix(centre.y, edge.y, s) + crown * (1 - s * s), mix(centre.z, edge.z, s)};
  };
  for (int k = 0; k < RINGS; k++)
    for (int i = 0; i < AROUND; i++) roof.quad(inside(k, i + 1), inside(k, i), inside(k + 1, i), inside(k + 1, i + 1));
}
// A rectangle with round corners, as a point at an angle. -1..1 both ways. square: smaller = sharper corners.
static Side corner(float angle, float square) {
  const auto bent = [&](float v) { return std::copysign(std::pow(std::abs(v), square), v); };
  return {-bent(std::cos(angle)), bent(std::sin(angle))};  // {backwards, right}
}

// A tyre with round shoulders. at: the middle of the wheel. half: half its width.
static Shape tyre(Vec at, float radius, float half) {
  const float in = radius * 0.70f;
  return turned({{in, -half * 0.92f},
                 {radius * 0.86f, -half},
                 {radius * 0.965f, -half * 0.93f},
                 {radius, -half * 0.70f},
                 {radius, half * 0.70f},
                 {radius * 0.965f, half * 0.93f},
                 {radius * 0.86f, half},
                 {in, half * 0.92f}},
                40)
      .moved(moveTo(at));
}
static void rims(CarShape& s, float half, bool steel) {
  const float r = s.wheel * 0.715f, face = half * 0.72f;
  const Shape edge =
      turned({{r * 0.90f, -half * 0.6f}, {r, half * 0.93f}, {r * 0.955f, half * 0.95f}, {r * 0.90f, face}}, 40);
  s.rim = edge;
  s.fastRim = edge;
  const Shape hub = turned({{r * 0.24f, face - 0.03f}, {r * 0.22f, face + 0.004f}, {0.001f, face + 0.012f}}, 24);
  s.rim.add(hub);
  s.fastRim.add(hub);
  if (steel) {
    s.rim.add(turned({{r * 0.92f, face - 0.05f}, {r * 0.62f, face - 0.012f}, {r * 0.2f, face - 0.03f}}, 32));
    for (int i = 0; i < 8; i++)
      s.rim.add(ball(0.022f, 8, 6).moved(turnX(PI * float(i) / 4) * moveTo({face - 0.01f, r * 0.42f, 0})));
  } else {
    for (int i = 0; i < 5; i++)
      for (const float side : {-1.0f, 1.0f})
        s.rim.add(tube({{face - 0.004f, r * 0.16f, side * r * 0.07f},
                        {face + 0.004f, r * 0.55f, side * r * 0.12f},
                        {face - 0.006f, r * 0.93f, side * r * 0.23f}},
                       {r * 0.075f, r * 0.055f, r * 0.05f}, 8, 3)
                      .moved(turnX(2 * PI * float(i) / 5)));
  }
  // Turning fast you see through the spokes a little: a flat dish.
  s.fastRim.add(turned({{r * 0.92f, face - 0.012f}, {r * 0.55f, face - 0.004f}, {r * 0.2f, face - 0.006f}}, 32));
}

static CarShape fromPlan(const Plan& plan, bool van) {
  const BodyMaker maker{plan};
  CarShape s;
  s.half = plan.half;
  s.wheel = plan.wheel;
  s.track = plan.track;
  s.axles = {-plan.axles[0], -plan.axles[1]};
  Skin paint = maker.body(), glass, dark;

  // The cabin.
  const float* g = plan.glass;
  const auto ring = [&](float part, float angle) {
    const Side c = corner(angle, van ? 0.30f : 0.42f);
    const float lift = std::pow(part, 0.92f), front = mix(g[0], g[1], lift),
                back = mix(g[3], g[2], std::pow(part, van ? 1 : 1.25f));
    const float middle = (front + back) / 2, z = middle + c.forward * (back - front) / 2,
                half = mix(plan.foot, plan.head, std::pow(part, 1.35f)) *
                       (1 - 0.10f * std::pow(std::abs(c.forward), 6.0f));
    const float t = (z - middle) / ((back - front) / 2);
    return Vec{c.up * half, mix(plan.top(z) - 0.045f, plan.roof - 0.035f - 0.035f * t * t, part), z};
  };
  const auto skinFor = [&](Vec at, float part, float angle) -> Skin& {
    const float a = angle > PI ? 2 * PI - angle : angle, degrees = a * 180 / PI;
    if (part > 0.93f) return paint;
    if (part < 0.085f) return dark;
    if (van) {
      if (degrees < 40) return part < 0.88f ? glass : paint;
      if (degrees > 150) return part > 0.25f && part < 0.8f && std::abs(at.x) > 0.06f ? glass : paint;
      return at.z > g[1] - 0.35f && at.z < g[1] + 0.75f && part > 0.12f && part < 0.86f ? glass : paint;
    }
    if ((degrees > 38 && degrees < 47) || (degrees > 133 && degrees < 146)) return paint;  // the posts at the corners
    for (const float post : plan.posts)
      if (std::abs(at.z - post) < 0.05f) return dark;
    return glass;
  };
  walls({0, 0.08f, 0.09f, 0.12f, 0.25f, 0.4f, 0.55f, 0.7f, 0.80f, 0.86f, 0.925f, 0.94f, 0.97f, 1}, ring, 0.035f,
        skinFor, paint);
  s.paint = paint.shape();
  s.glass = glass.shape();
  s.dark = dark.shape();

  // Under the body: the floor, and the tyres in their dark arches.
  const float inner = plan.track - 0.17f, floor = plan.bottom(0) + 0.02f;
  const float high = plan.shoulder(0) - 0.08f - floor, from = plan.axles[0] - plan.wheel - 0.055f,
              to = plan.axles[1] + plan.wheel + 0.055f;
  s.dark.add(box({2 * inner, high, to - from}, {0, floor + high / 2, (from + to) / 2}));
  s.dark.add(box({2 * inner, 0.18f, 2 * plan.half - 0.35f}, {0, floor + 0.09f, 0}));  // low, or it pierces the bonnet
  for (const float axle : plan.axles)
    for (const float side : {-1.0f, 1.0f}) s.dark.add(tyre({side * plan.track, plan.wheel, axle}, plan.wheel, 0.108f));
  rims(s, 0.108f, van);

  // Doors, sills, handles and mirrors.
  const float sill = plan.bottom(0), belt = plan.shoulder(0);
  for (const float z : {g[0] + 0.12f, plan.posts.empty() ? 0.2f : plan.posts[0], van ? 1.45f : g[2] + 0.12f})
    if (maker.arch(z) == 0 || van)
      s.dark.add(maker.seam(z, std::max(sill + 0.06f, maker.arch(z) + 0.02f), belt + 0.02f));
  std::vector<Vec> edge;
  for (int i = 0; i <= 12; i++) {
    const float z = mix(plan.axles[0] + plan.wheel + 0.07f, plan.axles[1] - plan.wheel - 0.07f, float(i) / 12);
    edge.push_back({maker.width(z) - 0.045f, sill + 0.012f, z});
  }
  const Shape trim = tube(edge, std::vector<float>(edge.size(), 0.036f), 10, 1);
  s.dark.add(trim).add(mirrored(trim));
  for (const float z : {plan.posts.empty() ? 0.05f : plan.posts[0] - 0.14f, van ? 1.3f : g[2] + 0.0f}) {
    const Shape handle = tube({{maker.reach(z, belt - 0.07f) + 0.002f, belt - 0.07f, z - 0.075f},
                               {maker.reach(z, belt - 0.07f) + 0.022f, belt - 0.068f, z},
                               {maker.reach(z, belt - 0.07f) + 0.002f, belt - 0.066f, z + 0.075f}},
                              {0.010f, 0.012f, 0.010f}, 8);
    s.paint.add(handle).add(mirrored(handle));
  }
  const float mirrorZ = g[0] + (van ? 0.42f : 0.50f), mirrorY = plan.top(mirrorZ) + (van ? 0.18f : 0.075f);
  const Shape shell = ball(1, 18, 12).moved(moveTo({plan.wide + 0.055f, mirrorY, mirrorZ}) * turnY(-0.15f) *
                                            stretch({0.098f, van ? 0.13f : 0.066f, 0.062f}));
  const Shape foot =
      tube({{plan.foot - 0.03f, mirrorY - 0.05f, mirrorZ - 0.02f}, {plan.wide, mirrorY - 0.02f, mirrorZ}},
           {0.022f, 0.018f}, 8);
  const Shape mirror = ball(1, 18, 10).moved(moveTo({plan.wide + 0.057f, mirrorY, mirrorZ + 0.036f}) * turnY(-0.15f) *
                                             stretch({0.082f, van ? 0.112f : 0.052f, 0.030f}));
  (van ? s.dark : s.paint).add(shell).add(mirrored(shell));
  s.dark.add(foot).add(mirrored(foot));
  s.glass.add(mirror).add(mirrored(mirror));
  return s;
}

using Edge = std::function<float(float)>;
static Edge flat(float y) {
  return [y](float) { return y; };
}
static Edge slope(float from, float to, float a, float b) {
  return [=](float x) { return mix(a, b, (x - from) / (to - from)); };
}

CarShape carShape(CarStyle style) {
  Plan p;
  p.half = 2.24f;
  p.wide = 0.90f;
  p.wheel = 0.33f;
  p.track = 0.785f;
  p.axles[0] = -1.38f, p.axles[1] = 1.36f;
  p.bottom.points = {{-2.24f, 0.27f}, {-1.95f, 0.21f}, {1.9f, 0.21f}, {2.24f, 0.31f}};
  if (style == SALOON) {
    p.shoulder.points = {{-2.24f, 0.60f}, {-1.7f, 0.735f}, {-0.6f, 0.84f},
                         {0.9f, 0.885f},  {1.8f, 0.92f},   {2.24f, 0.90f}};
    p.top.points = {{-2.24f, 0.66f}, {-1.95f, 0.78f}, {-1.0f, 0.93f}, {0.8f, 0.945f},
                    {1.6f, 1.02f},   {2.1f, 1.02f},   {2.24f, 0.985f}};
    p.glass[0] = -1.08f, p.glass[1] = -0.28f, p.glass[2] = 0.90f, p.glass[3] = 1.72f;
    p.roof = 1.45f, p.foot = 0.765f, p.head = 0.575f;
    p.posts = {0.20f, 1.08f};
  } else if (style == HATCHBACK) {
    p.shoulder.points = {{-2.24f, 0.62f}, {-1.7f, 0.76f}, {-0.7f, 0.87f}, {0.9f, 0.93f}, {1.9f, 0.97f}, {2.24f, 0.93f}};
    p.top.points = {{-2.24f, 0.69f}, {-1.95f, 0.82f}, {-1.1f, 0.965f}, {0.8f, 0.98f}, {1.8f, 1.03f}, {2.24f, 1.0f}};
    p.glass[0] = -1.18f, p.glass[1] = -0.42f, p.glass[2] = 1.72f, p.glass[3] = 2.16f;
    p.roof = 1.50f, p.foot = 0.775f, p.head = 0.60f;
    p.posts = {0.12f, 1.10f};
    p.end = 0.10f;
  } else if (style == OFF_ROADER) {
    p.wheel = 0.38f;
    p.wide = 0.915f;
    p.track = 0.795f;
    p.bottom.points = {{-2.24f, 0.40f}, {-1.95f, 0.31f}, {1.9f, 0.31f}, {2.24f, 0.42f}};
    p.shoulder.points = {{-2.24f, 0.83f}, {-1.8f, 0.94f}, {-0.7f, 1.01f}, {0.9f, 1.05f}, {1.9f, 1.08f}, {2.24f, 1.04f}};
    p.top.points = {{-2.24f, 0.92f}, {-1.98f, 1.03f}, {-1.05f, 1.12f}, {0.8f, 1.12f}, {1.8f, 1.15f}, {2.24f, 1.11f}};
    p.glass[0] = -1.10f, p.glass[1] = -0.46f, p.glass[2] = 1.80f, p.glass[3] = 2.17f;
    p.roof = 1.72f, p.foot = 0.80f, p.head = 0.655f;
    p.posts = {0.16f, 1.16f};
    p.nose = 0.19f, p.end = 0.09f;
  } else {
    p.wheel = 0.345f;
    p.bottom.points = {{-2.24f, 0.21f}, {-1.95f, 0.16f}, {1.9f, 0.17f}, {2.24f, 0.30f}};
    p.shoulder.points = {{-2.24f, 0.53f}, {-1.65f, 0.72f}, {-1.3f, 0.755f},
                         {-0.3f, 0.76f},  {1.2f, 0.86f},   {2.24f, 0.86f}};
    p.top.points = {{-2.24f, 0.585f}, {-1.95f, 0.70f}, {-0.9f, 0.835f}, {0.7f, 0.87f}, {1.8f, 0.95f}, {2.24f, 0.945f}};
    p.glass[0] = -0.92f, p.glass[1] = 0.02f, p.glass[2] = 0.62f, p.glass[3] = 1.86f;
    p.roof = 1.27f, p.foot = 0.755f, p.head = 0.535f;
    p.posts = {0.62f};
    p.nose = 0.30f;
  }
  CarShape s = fromPlan(p, false);
  const BodyMaker maker{p};
  const float low = p.bottom(-2.24f), nose = p.shoulder(-2.24f), back = p.shoulder(2.24f), under = p.bottom(2.24f);
  // The face: a grille with bars, an air intake, and slim lamps that wrap around the corners.
  s.dark.add(maker.patch(-1, 0, 0.40f, slope(0, 0.40f, nose - 0.17f, nose - 0.13f), flat(nose - 0.02f)));
  s.dark.add(maker.patch(-1, 0, 0.62f, flat(low + 0.035f), slope(0, 0.62f, low + 0.115f, low + 0.15f)));
  for (int i = 0; i < 3; i++) {
    const float y = nose - 0.045f - 0.034f * float(i);
    s.pale.add(maker.patch(-1, 0, 0.375f, flat(y - 0.003f), flat(y + 0.003f), 0.011f));
  }
  s.glass.add(maker.patch(-1, 0.44f, 0.80f, slope(0.44f, 0.80f, nose - 0.085f, nose - 0.035f),
                          slope(0.44f, 0.80f, nose - 0.005f, nose + 0.075f)));
  s.front = maker.patch(-1, 0.46f, 0.76f, slope(0.46f, 0.76f, nose - 0.078f, nose - 0.032f),
                        slope(0.46f, 0.76f, nose - 0.055f, nose - 0.008f), 0.012f);
  s.front.add(maker.patch(-1, 0.52f, 0.62f, flat(nose - 0.036f), flat(nose + 0.012f), 0.012f));
  // The back: lamps with a thin bar between them, a number plate and a dark lower bumper.
  const float lamps = back - 0.055f;
  s.tail = maker.patch(1, 0.42f, 0.86f, slope(0.42f, 0.86f, lamps - 0.035f, lamps - 0.075f),
                       slope(0.42f, 0.86f, lamps + 0.035f, lamps + 0.05f), 0.010f);
  s.tail.add(maker.patch(1, 0, 0.42f, flat(lamps - 0.008f), flat(lamps + 0.012f), 0.010f));
  s.dark.add(maker.patch(1, 0, 0.74f, flat(under + 0.045f), slope(0, 0.74f, under + 0.16f, under + 0.12f), 0.016f));
  s.pale.add(box({0.50f, 0.11f, 0.012f}, {0, mix(under, back, 0.52f), p.half + 0.006f}));
  s.pale.add(box({0.50f, 0.11f, 0.012f}, {0, low + 0.13f, -p.half - 0.012f}));
  for (const float x : {-0.52f, 0.52f})
    s.pale.add(turned({{0.040f, -0.03f}, {0.040f, 0.03f}, {0.033f, 0.03f}, {0.033f, -0.03f}}, 20)
                   .moved(moveTo({x, under + 0.06f, p.half - 0.01f}) * turnY(PI / 2) * stretch({1, 0.8f, 1.35f})));
  if (style == OFF_ROADER)
    for (const float side : {-1.0f, 1.0f})
      s.pale.add(tube({{side * 0.60f, 1.665f, -0.30f},
                       {side * 0.61f, 1.715f, -0.18f},
                       {side * 0.61f, 1.715f, 1.45f},
                       {side * 0.60f, 1.655f, 1.58f}},
                      std::vector<float>(4, 0.014f), 8));
  if (style == COUPE)
    s.dark.add(loft({{-2.22f, 0.985f, 1.005f, 0.70f, 0.8f},
                     {-2.10f, 0.955f, 0.985f, 0.74f, 0.8f},
                     {-2.0f, 0.945f, 0.955f, 0.74f, 0.8f}},
                    20));
  s.signals = 0.70f, s.tailY = lamps, s.tailZ = p.half - 0.06f, s.frontY = nose + 0.01f;
  s.half = 2.25f;
  return s;
}

CarShape vanShape() {
  Plan p;
  p.half = 2.68f;
  p.wide = 0.985f;
  p.wheel = 0.345f;
  p.track = 0.855f;
  p.axles[0] = -1.78f, p.axles[1] = 1.62f;
  p.bottom.points = {{-2.68f, 0.32f}, {-2.4f, 0.26f}, {2.4f, 0.28f}, {2.68f, 0.38f}};
  p.shoulder.points = {{-2.68f, 0.78f}, {-2.3f, 0.95f}, {-1.6f, 1.05f}, {2.68f, 1.06f}};
  p.top.points = {{-2.68f, 0.88f}, {-2.35f, 1.10f}, {-1.75f, 1.21f}, {2.68f, 1.21f}};
  p.glass[0] = -2.12f, p.glass[1] = -1.16f, p.glass[2] = 2.60f, p.glass[3] = 2.665f;
  p.roof = 2.16f, p.foot = 0.93f, p.head = 0.845f;
  p.nose = 0.17f, p.end = 0.05f;
  CarShape s = fromPlan(p, true);
  const BodyMaker maker{p};
  s.dark.add(maker.patch(-1, 0, 0.50f, flat(0.60f), flat(0.77f)));
  s.dark.add(maker.patch(-1, 0, 0.80f, flat(0.33f), flat(0.50f)));
  s.glass.add(maker.patch(-1, 0.55f, 0.88f, slope(0.55f, 0.88f, 0.66f, 0.72f), slope(0.55f, 0.88f, 0.80f, 0.94f)));
  s.front = maker.patch(-1, 0.58f, 0.80f, slope(0.58f, 0.80f, 0.69f, 0.73f), slope(0.58f, 0.80f, 0.75f, 0.81f), 0.012f);
  s.dark.add(maker.patch(1, 0, 0.90f, flat(0.39f), flat(0.52f), 0.02f));  // the bumper
  s.dark.add(tube({{0, 0.56f, 2.688f}, {0, 1.20f, 2.672f}, {0, 2.02f, 2.612f}}, std::vector<float>(3, 0.007f),
                  6));  // between the back doors
  s.dark.add(box({0.05f, 0.14f, 0.03f}, {0.07f, 1.12f, 2.69f}));
  for (const float side : {-1.0f, 1.0f}) {
    s.tail.add(box({0.10f, 0.40f, 0.035f}, {side * 0.845f, 1.10f, 2.655f}));
    s.dark.add(box({0.016f, 0.018f, 1.75f}, {side * 0.918f, 1.31f, 1.45f}));  // the rail of the sliding door
  }
  s.pale.add(box({0.50f, 0.11f, 0.012f}, {-0.36f, 0.68f, 2.69f}));
  s.signals = 0.875f, s.tailY = 1.38f, s.tailZ = 2.685f, s.frontY = 0.84f;
  s.half = 2.7f;
  return s;
}

CarShape truckShape() {
  CarShape s;
  s.half = 6.5f;
  s.wheel = 0.5f;
  s.track = 1.135f;
  s.axles = {5.15f, 2.35f, -3.5f, -4.7f, -5.9f};
  Skin paint, glass, dark;
  // The cabin, from the bumper to the roof.
  const Line front{
      {{0.42f, -6.34f}, {0.75f, -6.47f}, {1.5f, -6.48f}, {2.55f, -6.34f}, {3.1f, -6.05f}, {3.45f, -5.55f}}},
      wide{{{0.42f, 1.18f}, {1.2f, 1.20f}, {1.5f, 1.235f}, {2.6f, 1.20f}, {3.45f, 1.08f}}};
  static const float LOW = 0.42f, HIGH = 3.45f;
  const auto ring = [&](float part, float angle) {
    const float y = mix(LOW, HIGH, part), a = front(y), b = -4.25f;
    const Side c = corner(angle, 0.27f);
    return Vec{c.up * wide(y), y, (a + b) / 2 + c.forward * (b - a) / 2};
  };
  std::vector<float> levels;
  for (const float y : {0.42f, 0.55f, 0.70f, 0.86f, 0.98f, 1.06f, 1.25f, 1.44f, 1.52f, 1.72f,
                        1.9f,  2.1f,  2.3f,  2.44f, 2.56f, 2.7f,  2.9f,  3.1f,  3.25f, 3.45f})
    levels.push_back((y - LOW) / (HIGH - LOW));
  walls(
      levels, ring, 0.05f,
      [&](Vec at, float, float angle) -> Skin& {
        const float a = (angle > PI ? 2 * PI - angle : angle) * 180 / PI;
        const bool ahead = a < 42;
        if (at.y < 0.70f) return dark;
        if (ahead && at.y > 1.72f && at.y < 2.56f) return glass;
        if (ahead && at.y > 1.52f && at.y < 1.72f) return dark;
        if (ahead && at.y > 0.98f && at.y < 1.44f && std::abs(at.x) < 0.88f) return dark;
        if (!ahead && a < 150 && at.z > -5.95f && at.z < -5.12f && at.y > 1.72f && at.y < 2.44f) return glass;
        return paint;
      },
      paint);
  s.paint = paint.shape();
  s.glass = glass.shape();
  s.dark = dark.shape();
  for (int i = 0; i < 4; i++) s.pale.add(box({1.68f, 0.022f, 0.03f}, {0, 1.05f + 0.10f * float(i), -6.49f}));
  s.dark.add(
      loft({{6.62f, 2.60f, 2.64f, 1.05f, 0.7f}, {6.28f, 2.66f, 2.74f, 1.12f, 0.7f}}, 20));  // a visor against the sun
  for (const float side : {-1.0f, 1.0f}) {
    s.front.add(box({0.34f, 0.13f, 0.05f}, {side * 0.90f, 0.83f, -6.455f}));
    s.front.add(box({0.10f, 0.05f, 0.05f}, {side * 0.75f, 3.20f, -5.93f}));
    s.dark.add(box({0.10f, 0.52f, 0.20f}, {side * 1.42f, 2.12f, -6.12f}));  // mirrors on their arms
    s.glass.add(box({0.085f, 0.46f, 0.02f}, {side * 1.42f, 2.12f, -6.015f}));
    s.dark.add(tube({{side * 1.20f, 2.45f, -6.05f}, {side * 1.42f, 2.42f, -6.12f}}, {0.02f, 0.02f}, 8));
    s.dark.add(tube({{side * 1.20f, 1.82f, -6.05f}, {side * 1.42f, 1.86f, -6.12f}}, {0.02f, 0.02f}, 8));
    s.dark.add(box({0.012f, 1.75f, 0.014f}, {side * 1.238f, 1.55f, -5.08f}));  // the door
    s.pale.add(box({0.03f, 0.03f, 0.18f}, {side * 1.245f, 1.52f, -5.22f}));
    for (const float y : {0.50f, 0.78f}) s.pale.add(box({0.05f, 0.03f, 0.42f}, {side * 1.22f, y, -5.62f}));  // steps
    s.pale.add(
        cylinder(0.29f, 0.29f, 1.15f, 28).moved(moveTo({side * 0.93f, 0.72f, -3.45f}) * turnX(PI / 2)));  // tanks
    // Mudguards over the wheels, and long panels along the trailer.
    for (const float z : {-2.35f, -5.15f}) {
      std::vector<Vec> in, out;
      for (int i = 0; i <= 14; i++) {
        const float a = PI * (0.06f + 0.88f * float(i) / 14);
        const Vec at = {0, 0.5f + 0.585f * std::sin(a), z + 0.585f * std::cos(a)};
        out.push_back(at + Vec{side * 1.235f, 0, 0});
        in.push_back(at + Vec{side * 0.88f, 0, 0});
      }
      s.dark.add(side > 0 ? skin(in, out, 0, 0.02f) : skin(out, in, 0, 0.02f));
    }
    s.dark.add(box({0.03f, 0.52f, 3.9f}, {side * 1.19f, 0.78f, 0.62f}));
    s.dark.add(box({0.38f, 0.45f, 0.02f}, {side * 1.02f, 0.60f, 6.42f}));  // flaps behind the last wheels
    s.pale.add(box({0.06f, 2.72f, 0.06f}, {side * 1.225f, 2.44f, 6.44f}));
    for (int i = 0; i < 5; i++)  // small lamps along the side
      s.tail.add(box({0.02f, 0.035f, 0.08f}, {side * 1.255f, 1.06f, -2.6f + 2.2f * float(i)}));
    s.tail.add(box({0.42f, 0.13f, 0.05f}, {side * 0.93f, 0.90f, 6.47f}));
    s.tail.add(box({0.10f, 0.045f, 0.04f}, {side * 1.12f, 3.72f, 6.47f}));
    for (const float z : {5.15f, 2.35f, -3.5f, -4.7f, -5.9f}) s.dark.add(tyre({side * s.track, 0.5f, -z}, 0.5f, 0.15f));
    s.dark.add(turned({{0.60f, 0.012f}, {0.001f, 0.012f}}, 40)
                   .moved(moveTo({side * 1.193f, 0.52f, -5.15f}) * turnY(side > 0 ? 0 : PI)));
  }
  // The trailer: ribs along its sides, a frame, two doors with their bars, and a coloured band.
  s.pale.add(box({2.44f, 2.70f, 9.92f}, {0, 2.44f, 1.48f}));
  for (int i = 0; i < 17; i++) s.pale.add(box({2.468f, 2.60f, 0.045f}, {0, 2.44f, -3.3f + 0.6f * float(i)}));
  for (const float y : {1.10f, 3.78f}) s.pale.add(box({2.50f, 0.09f, 9.98f}, {0, y, 1.48f}));
  s.paint.add(box({2.476f, 0.62f, 9.2f}, {0, 2.55f, 1.4f}));
  s.dark.add(box({0.012f, 2.6f, 0.02f}, {0, 2.44f, 6.445f}));
  for (const float x : {-0.85f, -0.35f, 0.35f, 0.85f}) {
    s.pale.add(tube({{x, 1.14f, 6.47f}, {x, 3.74f, 6.47f}}, {0.018f, 0.018f}, 8));
    s.dark.add(box({0.16f, 0.035f, 0.05f}, {x, 1.55f, 6.475f}));
  }
  s.dark.add(box({2.36f, 0.12f, 0.08f}, {0, 0.52f, 6.42f}));  // keeps cars from going under it
  s.dark.add(box({0.95f, 0.26f, 10.2f}, {0, 0.90f, 1.2f}));
  s.dark.add(box({1.4f, 0.30f, 6}, {0, 0.72f, -2.6f}));
  s.pale.add(box({0.50f, 0.11f, 0.012f}, {0, 0.88f, 6.47f}));
  s.dark.add(box({1.9f, 1.5f, 0.5f}, {0, 1.75f, -3.95f}));  // hoses and boxes behind the cabin
  rims(s, 0.15f, true);
  s.signals = 1.12f, s.tailY = 0.90f, s.tailZ = 6.47f, s.frontY = 0.98f;
  return s;
}

FarBike farBike() {
  FarBike f;
  f.paint = loft({{-0.80f, 0.86f, 0.95f, 0.06f},
                  {-0.2f, 0.68f, 0.88f, 0.11f},
                  {0.2f, 0.55f, 1.02f, 0.15f},
                  {0.55f, 0.50f, 1.05f, 0.17f},
                  {0.80f, 0.72f, 0.86f, 0.07f}},
                 10, 1);
  for (const float z : {-0.7275f, 0.7275f})
    f.dark.add(
        turned({{0.30f, -0.07f}, {0.325f, 0}, {0.30f, 0.07f}, {0.20f, 0.05f}, {0.20f, -0.05f}, {0.30f, -0.07f}}, 14)
            .moved(moveTo({0, 0.325f, z})));
  f.dark.add(box({0.24f, 0.34f, 0.5f}, {0, 0.45f, -0.02f}));
  f.rider = tube({{0, 0.98f, 0.34f}, {0, 1.25f, 0.05f}, {0, 1.36f, -0.12f}}, {0.17f, 0.21f, 0.15f}, 8, 2);
  f.rider.add(ball(0.145f, 10, 8).moved(moveTo({0, 1.50f, -0.17f})));
  for (const float side : {-1.0f, 1.0f}) {
    f.rider.add(tube({{side * 0.19f, 1.32f, -0.06f}, {side * 0.36f, 1.08f, -0.18f}, {side * 0.30f, 0.93f, -0.42f}},
                     {0.07f, 0.055f, 0.045f}, 6, 1));
    f.rider.add(tube({{side * 0.12f, 0.95f, 0.32f}, {side * 0.24f, 0.86f, -0.08f}, {side * 0.21f, 0.47f, 0.32f}},
                     {0.095f, 0.075f, 0.055f}, 6, 1));
  }
  f.front = box({0.20f, 0.07f, 0.05f}, {0, 0.90f, -0.80f});
  f.tail = box({0.14f, 0.05f, 0.05f}, {0, 0.90f, 0.82f});
  return f;
}
