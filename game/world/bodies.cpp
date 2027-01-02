#include "world/bodies.hpp"

#include "render/models.hpp"
#include "render/pictures.hpp"

static const float PI = 3.14159265f;
static const float RIM = 0.2159f;  // m, a 17 inch wheel

// A point as you read it from a side photo: forwards from the middle of the bike, up from the road, and to the right.
static Vec p(float forward, float up, float right = 0) { return {right, up, -forward}; }
// The same for things that turn with the bars.
static Vec q(float forward, float up, float right = 0) { return p(forward, up, right) - STEER_AXIS; }

struct Builder {
  Body body;
  void add(Part part, Finish finish, const Shape& shape) {
    for (auto& piece : body.pieces)
      if (piece.part == part && piece.finish == finish) {
        piece.shape.add(shape);
        return;
      }
    body.pieces.push_back({part, finish, shape});
  }
  void both(Part part, Finish finish, const Shape& shape) {
    add(part, finish, shape);
    add(part, finish, mirrored(shape));
  }

  // A tyre with its real round crown, a rim, a hub and brake discs. spoke: one of the spokes, pointing forwards.
  void wheel(Part part, float radius, const std::vector<Shape>& spoke, int spokes, float disc, bool twoDiscs) {
    // The crown is a part of a circle, as round as the tyre the physics leans on (TYRE_ROUND). Below it the
    // side bends in to the edge of the rim, which is narrower than the tyre.
    const bool back = part == REAR_WHEEL;
    const float round = TYRE_ROUND[back], inner = back ? 0.076f : 0.0445f;  // rims of 6 and 3.5 inches
    std::vector<Side> tread, wall;
    const auto crown = [&](float angle, float in) {
      return Side{radius - round + (round - in) * std::cos(angle), (round - in) * std::sin(angle)};
    };
    static const float EDGE = 1.12f;  // radians, where the tread ends
    for (int i = 0; i <= 20; i++) tread.push_back(crown(EDGE * (float(i) / 10 - 1), 0));
    for (int i = 20; i >= 0; i--) tread.push_back(crown(EDGE * (float(i) / 10 - 1), 0.005f));
    add(part, TREAD, turned(tread, 96, TREAD_WIDE, TREAD_BLOCKS));
    const auto side = [&](float way) {
      std::vector<Side> line = {crown(way * EDGE, 0.0015f), crown(way * 1.3f, 0.002f), crown(way * 1.5f, 0.0f)};
      const Side last = line.back();
      line.push_back({mix(last.forward, RIM + 0.012f, 0.35f), way * mix(std::abs(last.up), inner, 0.1f)});
      line.push_back({mix(last.forward, RIM + 0.012f, 0.42f),
                      way * mix(std::abs(last.up), inner, 0.12f) + way * 0.0012f});  // a raised line
      line.push_back({mix(last.forward, RIM + 0.012f, 0.5f), way * mix(std::abs(last.up), inner, 0.22f)});
      line.push_back({RIM + 0.012f, way * (inner + 0.006f)});
      line.push_back({RIM + 0.002f, way * inner});
      return line;
    };
    wall = side(-1);
    std::reverse(wall.begin(), wall.end());
    for (const Side& p : side(1)) wall.push_back(p);
    add(part, RUBBER, turned(wall, 72));
    const float rim = inner + 0.004f;
    add(part, DARK,
        turned({{RIM + 0.007f, -rim},
                {RIM + 0.007f, -rim + 0.006f},
                {RIM - 0.004f, -rim + 0.012f},
                {RIM - 0.004f, rim - 0.012f},
                {RIM + 0.007f, rim - 0.006f},
                {RIM + 0.007f, rim},
                {RIM - 0.006f, rim - 0.001f},
                {RIM - 0.024f, rim * 0.55f},
                {RIM - 0.024f, -rim * 0.55f},
                {RIM - 0.006f, -rim + 0.001f}},
               72));
    for (const float way : {-1.0f, 1.0f})
      add(part, FRAME,
          turned({{RIM + 0.0065f, way * (rim + 0.0008f)},
                  {RIM + 0.0005f, way * (rim + 0.0012f)},
                  {RIM, way * (rim - 0.002f)}},
                 72));  // stripe
    add(part, DARK, turned({{0.045f, -0.05f}, {0.045f, 0.05f}, {0.012f, 0.055f}, {0.012f, -0.055f}}, 32));
    for (int i = 0; i < spokes; i++)
      for (Shape s : spoke) add(part, SPOKES, s.moved(turnX(2 * PI * float(i) / float(spokes))));
    for (const float side : {-1.0f, 1.0f}) {
      if (side < 0 && !twoDiscs) continue;
      const float x = side * (twoDiscs ? 0.072f : 0.085f);
      add(part, STEEL,
          turned({{disc, x - 0.0025f}, {disc, x + 0.0025f}, {disc - 0.038f, x + 0.0025f}, {disc - 0.038f, x - 0.0025f}},
                 64));
      // The disc hangs on a ring with five arms, so you can look through it.
      const float in = disc - 0.05f;
      add(part, DARK,
          turned({{disc - 0.036f, x - 0.002f}, {disc - 0.036f, x + 0.002f}, {in, x + 0.002f}, {in, x - 0.002f}}, 64));
      add(part, DARK,
          turned({{0.052f, x - side * 0.016f - 0.003f},
                  {0.052f, x - side * 0.016f + 0.003f},
                  {0.02f, x - side * 0.016f + 0.003f},
                  {0.02f, x - side * 0.016f - 0.003f}},
                 40));
      for (int i = 0; i < 5; i++)
        add(part, SPOKES,
            tube({{x - side * 0.016f, 0, -0.045f}, {x, 0, -in - 0.004f}}, {0.008f, 0.0055f}, 8)
                .moved(turnX(2 * PI * (float(i) + 0.5f) / 5)));
    }
  }

  // What the rider looks down on: the top clamp that holds the fork, its nuts, and the switches on the bars.
  void cockpit() {
    const Move up = moveTo({0, 0.024f, 0});  // clear of the fairing
    // Drawn from left to right, so "forward" is sideways here. half: how deep it is there.
    add(STEERING, SILVER,
        loft({{-0.146f, -0.055f, -0.034f, 0.018f, 0.5f},
              {-0.132f, -0.058f, -0.027f, 0.036f, 0.5f},
              {-0.105f, -0.060f, -0.025f, 0.042f, 0.5f},
              {-0.075f, -0.058f, -0.029f, 0.029f, 0.6f},
              {-0.04f, -0.058f, -0.029f, 0.034f, 0.6f},
              {0, -0.060f, -0.026f, 0.042f, 0.6f},
              {0.04f, -0.058f, -0.029f, 0.034f, 0.6f},
              {0.075f, -0.058f, -0.029f, 0.029f, 0.6f},
              {0.105f, -0.060f, -0.025f, 0.042f, 0.5f},
              {0.132f, -0.058f, -0.027f, 0.036f, 0.5f},
              {0.146f, -0.055f, -0.034f, 0.018f, 0.5f}})
            .moved(up * turnY(PI / 2)));
    // The middle reaches back to the rider, around the big nut of the steering.
    add(STEERING, SILVER, cylinder(0.041f, 0.045f, 0.036f, 40).moved(up * moveTo({0, -0.043f, 0.034f})));
    const auto nut = [&](float x, float z, float size, float top) {
      add(STEERING, DARK, cylinder(size, size * 1.06f, 0.014f, 32).moved(up * moveTo({x, top, z})));
      add(STEERING, STEEL, cylinder(size * 0.66f, size * 0.7f, 0.005f, 6).moved(up * moveTo({x, top + 0.008f, z})));
      add(STEERING, DARK, cylinder(size * 0.34f, size * 0.34f, 0.004f, 24).moved(up * moveTo({x, top + 0.011f, z})));
    };
    nut(0, 0.034f, 0.029f, -0.019f);
    nut(-0.105f, 0, 0.029f, -0.018f);
    nut(0.105f, 0, 0.029f, -0.018f);
    for (const float side : {-1.0f, 1.0f})
      add(STEERING, STEEL, cylinder(0.005f, 0.005f, 0.006f, 6).moved(up * moveTo({side * 0.072f, -0.027f, 0.012f})));
    // Switches beside both grips. The red one stops the engine.
    const auto block = [&](float side) {
      add(STEERING, DARK,
          loft({{-0.024f, -0.022f, 0.016f, 0.02f, 0.5f},
                {0.0f, -0.026f, 0.024f, 0.022f, 0.5f},
                {0.024f, -0.022f, 0.016f, 0.02f, 0.5f}})
              .moved(moveTo({side * 0.196f, -0.097f, 0.028f})));
    };
    block(-1);
    block(1);
    add(STEERING, RED, box({0.02f, 0.012f, 0.026f}, {0.194f, -0.07f, 0.034f}));
    add(STEERING, SILVER, box({0.012f, 0.008f, 0.01f}, {-0.19f, -0.071f, 0.04f}));
    add(STEERING, RED, box({0.01f, 0.008f, 0.008f}, {-0.205f, -0.072f, 0.024f}));
    // Cables from the bars to the front.
    add(STEERING, RUBBER,
        tube({{-0.16f, -0.09f, 0.01f}, {-0.1f, -0.03f, -0.06f}, {0.02f, -0.045f, -0.1f}}, {0.005f, 0.005f, 0.005f}, 8));
    add(STEERING, RUBBER,
        tube({{0.16f, -0.05f, 0.0f}, {0.1f, -0.015f, -0.07f}, {0.0f, -0.05f, -0.11f}}, {0.005f, 0.005f, 0.005f}, 8));
  }

  // Mirrors that show the road behind to a camera at the helmet. from: where the arm starts. at: the middle of the
  // glass.
  void mirrors(Vec from, Vec at) {
    both(BODY, DARK,
         tube({from, from + (at - from) * 0.5f + Vec{0, 0.018f, 0}, at + Vec{-0.04f, -0.012f, -0.02f}},
              {0.013f, 0.009f, 0.010f}, 12));
    const Vec toEye = normalize(EYE - at), facing = normalize(toEye + Vec{0.24f, -0.06f, 1});
    const Vec side = normalize(cross({0, 1, 0}, facing));
    const Move place = {side, cross(facing, side), facing, at};
    static const Side EDGE[] = {{-0.082f, -0.014f}, {-0.066f, -0.038f}, {0.050f, -0.040f}, {0.079f, -0.020f},
                                {0.084f, 0.014f},   {0.062f, 0.038f},   {-0.046f, 0.040f}, {-0.078f, 0.020f}};
    const int count = int(std::size(EDGE));
    // A flat fan, and a shell behind it that comes to a round back.
    const auto fan = [&](float size, float z) {
      Shape s;
      s.points.push_back({{0, 0, z}, {0, 0, 1}});
      for (const Side& e : EDGE) s.points.push_back({{e.forward * size, e.up * size, z}, {0, 0, 1}});
      for (int i = 0; i < count; i++)
        s.corners.insert(s.corners.end(), {0u, unsigned(1 + i), unsigned(1 + (i + 1) % count)});
      return s;
    };
    both(BODY, MIRROR, fan(1, 0.002f).moved(place));
    Shape shell = fan(1.1f, 0);
    static const Side BACK[] = {{1.1f, 0}, {1.08f, -0.014f}, {0.8f, -0.032f}, {0.3f, -0.042f}, {0.01f, -0.043f}};
    for (int r = 0; r + 1 < int(std::size(BACK)); r++)
      for (int i = 0; i < count; i++) {
        const auto corner = [&](int ring, int k) {
          const Side& e = EDGE[k % count];
          const Vec p = {e.forward * BACK[ring].forward, e.up * BACK[ring].forward, BACK[ring].up};
          return Vertex{p, normalize({e.forward * 9, e.up * 22, ring < 2 ? -0.1f : -1.0f})};
        };
        const unsigned first = unsigned(shell.points.size());
        for (const Vertex& v : {corner(r, i), corner(r + 1, i), corner(r + 1, i + 1), corner(r, i + 1)})
          shell.points.push_back(v);
        shell.corners.insert(shell.corners.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
      }
    both(BODY, DARK, shell.moved(place));
  }

  // Upside-down fork, clip-on bars, levers, and the brakes in front.
  void front(Finish outer, float axle, float disc) {
    cockpit();
    add(STEERING, DARK,
        loft({{0.05f, -0.235f, -0.195f, 0.12f, 0.8f}, {0.12f, -0.235f, -0.195f, 0.13f, 0.8f}}));  // lower clamp
    const float lean = std::tan(FORK_ANGLE);
    const auto down = [&](float y, float x) { return Vec{x, y, y * lean + 0.005f}; };
    both(STEERING, outer, tube({down(-0.015f, 0.105f), down(-0.42f, 0.105f)}, {0.028f, 0.028f}, 20));
    both(FORK, STEEL, tube({down(-0.3f, 0.105f), down(axle - STEER_AXIS.y + 0.03f, 0.105f)}, {0.0215f, 0.0215f}, 20));
    both(FORK, DARK,
         loft({{0.2f, axle - STEER_AXIS.y - 0.03f, axle - STEER_AXIS.y + 0.07f, 0.02f, 0.5f},
               {0.25f, axle - STEER_AXIS.y - 0.035f, axle - STEER_AXIS.y + 0.05f, 0.02f, 0.5f}})
             .moved(moveTo({0.105f, 0, 0})));
    both(STEERING, DARK,
         tube({{0.1f, -0.095f, 0.0f}, {0.2f, -0.1f, 0.03f}, {0.355f, -0.115f, 0.085f}}, {0.012f, 0.012f, 0.012f}));
    both(STEERING, RUBBER, tube({{0.225f, -0.1f, 0.038f}, {0.35f, -0.114f, 0.083f}}, {0.0175f, 0.0175f}));
    both(STEERING, STEEL,
         tube({{0.2f, -0.1f, 0.0f}, {0.27f, -0.115f, -0.035f}, {0.345f, -0.12f, 0.025f}}, {0.006f, 0.007f, 0.006f}, 8));
    add(STEERING, DARK,
        loft({{-0.03f, 0.01f, 0.05f, 0.022f, 0.4f}, {0.02f, 0.01f, 0.055f, 0.022f, 0.4f}})
            .moved(moveTo({0.15f, -0.05f, 0})));  // brake fluid
    // Calipers hold the discs behind the fork legs.
    both(FORK, METAL,
         loft({{-0.028f, -0.055f, 0.05f, 0.026f, 0.7f},
               {0.0f, -0.065f, 0.06f, 0.034f, 0.7f},
               {0.025f, -0.055f, 0.05f, 0.026f, 0.7f}})
             .moved(moveTo(q(HALF_WHEELBASE - disc * 0.86f, axle + 0.075f, 0.082f)) * turnX(-0.5f)));
  }

  // A mudguard: part of a ring over the tyre. From and to are angles, 0 = straight ahead.
  Shape guard(Vec middle, float radius, float half, float from, float to) {
    std::vector<Vec> a, b;
    for (int i = 0; i <= 14; i++) {
      const float turn = from + (to - from) * float(i) / 14,
                  ease = std::sin(PI * std::clamp(float(i) / 14 * 0.85f + 0.12f, 0.0f, 1.0f));
      const Vec at = middle + Vec{0, std::sin(turn) * radius, -std::cos(turn) * radius};
      a.push_back(at + Vec{half * (0.45f + 0.55f * ease), 0, 0});
      b.push_back(at - Vec{half * (0.45f + 0.55f * ease), 0, 0});
    }
    return skin(a, b, 0.03f, 0.004f);
  }

  // A ring of small bolts, and a block with cooling fins across it.
  void bolts(float forward, float up, float right, float ring, int count) {
    for (int i = 0; i < count; i++) {
      const float a = 2 * PI * (float(i) + 0.3f) / float(count);
      add(BODY, STEEL,
          turned({{0.0055f, -0.004f}, {0.0055f, 0.004f}, {0.001f, 0.004f}, {0.001f, -0.004f}}, 6)
              .moved(moveTo(p(forward + ring * std::cos(a), up + ring * std::sin(a), right))));
    }
  }
  // The gap between two points of a radiator, filled with thin plates.
  void fins(Vec low, Vec high, float width, int count) {
    for (int i = 0; i < count; i++)
      add(BODY, METAL, box({width, 0.003f, 0.012f}, low + (high - low) * (float(i) / float(count - 1))));
  }

  // The dashboard, on the fairing behind the screen. lean: how far it is tipped back.
  void dash(float forward, float up, float lean) {
    body.dash = moveTo(p(forward, up)) * turnX(-lean);
    const auto put = [&](Vec size, Vec at) { add(BODY, DARK, box(size, at).moved(body.dash)); };
    put({DASH_WIDE + 0.012f, DASH_HIGH + 0.012f, 0.016f}, {0, 0, -0.0095f});
    // A raised frame around it keeps the lamps off the glass.
    put({DASH_WIDE + 0.016f, 0.005f, 0.012f}, {0, DASH_HIGH / 2 + 0.004f, 0.001f});
    put({DASH_WIDE + 0.016f, 0.005f, 0.008f}, {0, -DASH_HIGH / 2 - 0.004f, -0.001f});
    for (const float side : {-1.0f, 1.0f})
      put({0.005f, DASH_HIGH + 0.012f, 0.008f}, {side * (DASH_WIDE / 2 + 0.005f), 0, -0.001f});
    both(BODY, DARK,
         tube({p(forward + 0.01f, up - 0.02f, 0.05f), p(forward + 0.05f, up - 0.1f, 0.06f)}, {0.007f, 0.007f}, 8));
  }
  // The dark rubber edge of the screen, so you can see where the glass ends.
  void edge(const std::vector<Vec>& line) { add(BODY, DARK, tube(line, std::vector<float>(line.size(), 0.0032f), 8)); }

  // Chain and both sprockets, on the left.
  void chain() {
    const float x = -0.1f, back = HALF_WHEELBASE - SWINGARM_FRONT + 0.008f;
    add(SWINGARM, STEEL, tube({{x, 0.045f, -0.09f}, {x, 0.085f, back}}, {0.009f, 0.009f}, 8));
    add(SWINGARM, STEEL, tube({{x, -0.035f, -0.09f}, {x, -0.085f, back}}, {0.009f, 0.009f}, 8));
    add(REAR_WHEEL, METAL,
        turned({{0.09f, x - 0.004f}, {0.09f, x + 0.004f}, {0.03f, x + 0.004f}, {0.03f, x - 0.004f}}, 46));
  }
};

// Kawasaki Ninja H2R: wheelbase 1.45 m, 1.16 m high, 330 and 250 mm discs. Read from three side photos and one from the
// front.
Body ninjaH2R() {
  Builder b;
  b.body.wheels[0] = 0.29f;
  b.body.wheels[1] = 0.335f;
  // Tank, seat and the sharp tail.
  b.add(BODY, PAINT,
        loft({{-0.20f, 0.75f, 0.80f, 0.07f},
              {-0.165f, 0.755f, 0.87f, 0.115f},
              {-0.09f, 0.78f, 0.94f, 0.14f},
              {0.0f, 0.79f, 0.995f, 0.155f, 0.35f},
              {0.12f, 0.79f, 1.0f, 0.165f, 0.35f},
              {0.24f, 0.79f, 0.95f, 0.15f},
              {0.32f, 0.79f, 0.88f, 0.10f}}));
  b.add(BODY, DARK,
        loft({{0.08f, 0.985f, 1.008f, 0.045f, 0},
              {0.12f, 0.985f, 1.012f, 0.05f, 0},
              {0.17f, 0.97f, 1.0f, 0.045f, 0}}));  // filler cap
  b.add(BODY, DARK,
        loft({{-0.47f, 0.80f, 0.85f, 0.09f},
              {-0.38f, 0.76f, 0.83f, 0.125f},
              {-0.28f, 0.74f, 0.815f, 0.135f},
              {-0.20f, 0.735f, 0.812f, 0.115f},
              {-0.15f, 0.75f, 0.81f, 0.075f}}));
  b.add(BODY, PAINT,
        loft({{-0.87f, 0.995f, 1.008f, 0.02f, 0.5f},
              {-0.78f, 0.94f, 1.01f, 0.07f, 0.5f},
              {-0.66f, 0.85f, 1.005f, 0.105f, 0.5f},
              {-0.55f, 0.76f, 0.985f, 0.12f, 0.5f},
              {-0.46f, 0.71f, 0.88f, 0.12f, 0.5f},
              {-0.37f, 0.69f, 0.78f, 0.10f, 0.5f}}));
  b.both(BODY, DARK,
         loft({{-0.60f, 0.93f, 1.03f, 0.018f}, {-0.52f, 0.90f, 1.035f, 0.024f}, {-0.44f, 0.86f, 0.97f, 0.02f}})
             .moved(moveTo({0.075f, 0, 0})));  // hip supports
  b.both(BODY, TAIL,
         skin({p(-0.865f, 1.0f, 0.02f), p(-0.80f, 0.985f, 0.062f)},
              {p(-0.84f, 0.965f, 0.03f), p(-0.785f, 0.945f, 0.066f)}, 0.004f));
  b.add(BODY, DARK,
        loft({{-0.50f, 0.64f, 0.76f, 0.09f},
              {-0.36f, 0.58f, 0.75f, 0.12f},
              {-0.22f, 0.60f, 0.75f, 0.12f},
              {-0.14f, 0.68f, 0.76f, 0.10f}}));

  // The green steel trellis.
  const auto pipe = [&](std::vector<Vec> path, float r) {
    b.both(BODY, FRAME, tube(path, std::vector<float>(path.size(), r)));
  };
  pipe({p(-0.16f, 0.666f, 0.135f), p(-0.02f, 0.725f, 0.15f), p(0.178f, 0.81f, 0.15f)}, 0.0155f);
  pipe({p(-0.03f, 0.707f, 0.15f), p(0.151f, 0.668f, 0.175f)}, 0.0145f);
  pipe({p(0.151f, 0.668f, 0.175f), p(0.38f, 0.735f, 0.11f), p(0.47f, 0.80f, 0.045f)}, 0.0155f);
  pipe({p(0.178f, 0.81f, 0.15f), p(0.151f, 0.668f, 0.175f)}, 0.0145f);
  pipe({p(-0.16f, 0.666f, 0.135f), p(-0.157f, 0.41f, 0.135f)}, 0.018f);
  pipe({p(-0.157f, 0.41f, 0.135f), p(-0.195f, 0.325f, 0.12f)}, 0.018f);
  for (const Vec& joint :
       {p(-0.16f, 0.666f, 0.138f), p(-0.158f, 0.534f, 0.138f), p(-0.157f, 0.41f, 0.138f), p(0.151f, 0.668f, 0.178f)}) {
    b.both(BODY, FRAME,
           turned({{0.025f, -0.018f}, {0.025f, 0.018f}, {0.012f, 0.02f}, {0.012f, -0.018f}}, 24).moved(moveTo(joint)));
  }

  // The supercharged engine: cases, cylinders leaning forwards, the clutch cover and the compressor.
  b.add(BODY, DARK,
        slab(0.33f,
             {{-0.13f, 0.27f},
              {0.02f, 0.19f},
              {0.20f, 0.20f},
              {0.28f, 0.36f},
              {0.24f, 0.52f},
              {-0.02f, 0.58f},
              {-0.14f, 0.50f}},
             0.03f, 4));
  b.add(BODY, METAL, slab(0.36f, {{0.06f, 0.53f}, {0.25f, 0.48f}, {0.32f, 0.63f}, {0.14f, 0.70f}}, 0.02f, 3));
  b.add(BODY, METAL, slab(0.24f, {{-0.13f, 0.55f}, {0.06f, 0.56f}, {0.08f, 0.68f}, {-0.09f, 0.69f}}, 0.02f, 3));
  const auto cover = [&](Finish f, float forward, float up, float right, float r, float deep) {
    const float way = right > 0 ? 1.0f : -1.0f;
    b.add(
        BODY, f,
        turned({{r, 0}, {r, way * deep * 0.6f}, {r * 0.9f, way * deep}, {0.001f, way * deep * 1.08f}, {0.001f, 0}}, 40)
            .moved(moveTo(p(forward, up, right))));
  };
  cover(DARK, 0.055f, 0.44f, 0.15f, 0.122f, 0.055f);
  cover(DARK, 0.17f, 0.37f, 0.15f, 0.07f, 0.045f);
  cover(DARK, -0.02f, 0.32f, 0.15f, 0.045f, 0.03f);
  cover(DARK, 0.10f, 0.40f, -0.15f, 0.085f, 0.06f);
  cover(DARK, -0.03f, 0.42f, -0.15f, 0.06f, 0.04f);
  b.bolts(0.055f, 0.44f, 0.181f, 0.127f, 9);
  b.bolts(0.17f, 0.37f, 0.176f, 0.075f, 6);
  b.bolts(0.10f, 0.40f, -0.182f, 0.09f, 8);
  b.bolts(-0.03f, 0.42f, -0.172f, 0.064f, 6);
  b.fins(p(0.38f, 0.32f), p(0.433f, 0.59f), 0.29f, 26);
  cover(STEEL, -0.06f, 0.63f, 0.115f, 0.05f, 0.04f);
  cover(DARK, -0.06f, 0.63f, 0.152f, 0.032f, 0.01f);
  b.add(BODY, DARK,
        slab(0.31f, {{0.335f, 0.30f}, {0.375f, 0.30f}, {0.43f, 0.60f}, {0.39f, 0.60f}}, 0.008f, 2));  // radiator
  b.both(BODY, CARBON,
         tube({p(0.52f, 0.72f, 0.18f), p(0.36f, 0.64f, 0.205f), p(0.14f, 0.625f, 0.19f), p(0.0f, 0.65f, 0.15f)},
              {0.03f, 0.034f, 0.032f, 0.026f}));  // air to the compressor

  // Four pipes into one straight race exhaust, on the right.
  for (int i = 0; i < 4; i++) {
    const float x = -0.12f + 0.08f * float(i);
    b.add(BODY, PIPE,
          tube({p(0.30f, 0.54f, x), p(0.375f, 0.47f, x), p(0.375f, 0.30f, x), p(0.31f, 0.20f, x * 0.9f),
                p(0.17f, 0.155f, x * 0.5f), p(0.04f, 0.155f, 0.03f)},
               std::vector<float>(6, 0.021f), 12));
  }
  b.add(BODY, PIPE,
        tube({p(0.06f, 0.155f, 0.03f), p(-0.08f, 0.165f, 0.075f), p(-0.21f, 0.205f, 0.135f), p(-0.29f, 0.255f, 0.16f)},
             {0.034f, 0.03f, 0.03f, 0.032f}, 18));
  b.add(BODY, STEEL,
        tube({p(-0.27f, 0.245f, 0.157f), p(-0.40f, 0.325f, 0.175f), p(-0.545f, 0.415f, 0.185f)},
             {0.036f, 0.05f, 0.064f}, 28));
  b.add(BODY, DARK, tube({p(-0.54f, 0.412f, 0.185f), p(-0.549f, 0.4175f, 0.1855f)}, {0.056f, 0.056f}, 28));
  b.both(BODY, METAL,
         slab(0.012f, {{-0.16f, 0.42f}, {-0.36f, 0.56f}, {-0.40f, 0.53f}, {-0.29f, 0.36f}, {-0.2f, 0.33f}}, 0.003f, 2)
             .moved(moveTo({0.155f, 0, 0})));  // foot plate
  b.both(BODY, DARK, tube({p(-0.29f, 0.41f, 0.16f), p(-0.30f, 0.41f, 0.245f)}, {0.011f, 0.011f}, 10));

  // The fairing: an upper blade, a lower one that runs down to a point, and the carbon nose.
  b.both(BODY, PAINT,
         skin({p(0.27f, 0.725f, 0.165f), p(0.40f, 0.765f, 0.205f), p(0.52f, 0.79f, 0.21f), p(0.66f, 0.815f, 0.18f),
               p(0.80f, 0.80f, 0.115f)},
              {p(0.28f, 0.68f, 0.175f), p(0.41f, 0.60f, 0.235f), p(0.52f, 0.565f, 0.24f), p(0.62f, 0.60f, 0.215f),
               p(0.77f, 0.70f, 0.14f)},
              0.02f));
  b.both(BODY, PAINT,
         skin({p(0.31f, 0.655f, 0.18f), p(0.38f, 0.615f, 0.222f), p(0.46f, 0.58f, 0.236f), p(0.53f, 0.56f, 0.236f),
               p(0.60f, 0.585f, 0.215f)},
              {p(0.325f, 0.46f, 0.18f), p(0.335f, 0.33f, 0.155f), p(0.385f, 0.285f, 0.15f), p(0.47f, 0.37f, 0.175f),
               p(0.575f, 0.53f, 0.205f)},
              0.016f));
  b.add(BODY, CARBON,
        loft({{0.40f, 0.80f, 0.86f, 0.165f},
              {0.52f, 0.785f, 0.905f, 0.175f},
              {0.64f, 0.77f, 0.92f, 0.16f},
              {0.75f, 0.755f, 0.89f, 0.13f},
              {0.84f, 0.75f, 0.83f, 0.08f},
              {0.89f, 0.76f, 0.785f, 0.03f}}));
  b.both(BODY, DARK,
         loft({{0.70f, 0.70f, 0.755f, 0.05f, 0.6f},
               {0.80f, 0.705f, 0.76f, 0.045f, 0.6f},
               {0.835f, 0.715f, 0.755f, 0.03f, 0.6f}})
             .moved(moveTo({0.075f, 0, 0})));  // ram-air intakes
  b.both(BODY, LAMP,
         slab(0.045f, {{0.826f, 0.728f}, {0.842f, 0.728f}, {0.842f, 0.738f}, {0.826f, 0.738f}}, 0.002f, 2)
             .moved(moveTo({0.075f, 0, 0})));  // not on the real one, but we ride at night
  b.both(BODY, PAINT,
         skin({p(0.73f, 0.705f, 0.12f), p(0.85f, 0.70f, 0.055f)}, {p(0.69f, 0.655f, 0.19f), p(0.82f, 0.655f, 0.075f)},
              0.004f));  // chin wings
  b.add(BODY, GLASS,
        skin({p(0.37f, 1.02f, -0.135f), p(0.43f, 1.095f, -0.095f), p(0.465f, 1.135f, -0.045f), p(0.475f, 1.145f, 0),
              p(0.465f, 1.135f, 0.045f), p(0.43f, 1.095f, 0.095f), p(0.37f, 1.02f, 0.135f)},
             {p(0.52f, 0.885f, -0.17f), p(0.62f, 0.915f, -0.125f), p(0.70f, 0.915f, -0.06f), p(0.725f, 0.905f, 0),
              p(0.70f, 0.915f, 0.06f), p(0.62f, 0.915f, 0.125f), p(0.52f, 0.885f, 0.17f)},
             0.02f, 0.004f));
  // The big wings, tilted up to their tips, and the two small ones low on each side.
  b.both(BODY, CARBON,
         skin({p(0.775f, 0.865f, 0.13f), p(0.74f, 0.915f, 0.28f), p(0.71f, 0.965f, 0.415f)},
              {p(0.60f, 0.915f, 0.15f), p(0.605f, 0.965f, 0.28f), p(0.60f, 1.005f, 0.415f)}, 0.006f, 0.007f));
  b.both(BODY, CARBON,
         skin({p(0.72f, 0.95f, 0.415f), p(0.65f, 0.985f, 0.417f), p(0.59f, 1.015f, 0.418f)},
              {p(0.71f, 0.93f, 0.415f), p(0.65f, 0.945f, 0.417f), p(0.60f, 0.965f, 0.418f)}, 0.001f, 0.006f));
  for (const float up : {0.565f, 0.49f}) {
    b.both(BODY, CARBON,
           skin({p(0.56f, up, 0.20f), p(0.545f, up + 0.004f, 0.34f)},
                {p(0.40f, up + 0.012f, 0.20f), p(0.42f, up + 0.014f, 0.34f)}, 0.003f, 0.006f));
  }
  b.both(BODY, CARBON,
         skin({p(0.56f, 0.585f, 0.34f), p(0.41f, 0.59f, 0.34f)}, {p(0.545f, 0.48f, 0.34f), p(0.42f, 0.49f, 0.34f)},
              0.001f, 0.006f));
  b.mirrors(p(0.55f, 1.0f, 0.13f), p(0.49f, 1.105f, 0.345f));
  b.dash(0.562f, 0.99f, 0.62f);
  b.edge({p(0.37f, 1.02f, -0.135f), p(0.43f, 1.095f, -0.095f), p(0.465f, 1.135f, -0.045f), p(0.475f, 1.145f, 0),
          p(0.465f, 1.135f, 0.045f), p(0.43f, 1.095f, 0.095f), p(0.37f, 1.02f, 0.135f)});

  b.front(DARK, 0.29f, 0.165f);
  const Vec axle = q(HALF_WHEELBASE, 0.29f);
  b.add(FORK, PAINT, b.guard(axle, 0.315f, 0.075f, 0.62f, 2.45f));
  b.both(FORK, PAINT,
         skin({q(0.80f, 0.575f, 0.075f), q(0.68f, 0.60f, 0.085f)}, {q(0.755f, 0.35f, 0.10f), q(0.69f, 0.36f, 0.11f)},
              0.012f));
  // One arm on the left holds the back wheel. A star of five wide spokes.
  b.add(SWINGARM, DARK,
        loft({{-0.68f, -0.06f, 0.06f, 0.026f, 0.5f},
              {-0.60f, -0.075f, 0.075f, 0.03f, 0.5f},
              {-0.42f, -0.06f, 0.085f, 0.034f, 0.5f},
              {-0.2f, -0.05f, 0.095f, 0.04f, 0.5f},
              {-0.02f, -0.055f, 0.07f, 0.05f, 0.5f},
              {0.05f, -0.04f, 0.045f, 0.05f, 0.5f}})
            .moved(moveTo({-0.145f, 0, 0})));
  b.add(SWINGARM, DARK, loft({{-0.16f, -0.045f, 0.075f, 0.13f, 0.6f}, {-0.02f, -0.05f, 0.06f, 0.13f, 0.6f}}));
  b.add(SWINGARM, DARK, b.guard({0, -0.005f, 0.607f}, 0.351f, 0.09f, 0.35f, 1.75f));
  b.add(BODY, GOLD, tube({p(-0.26f, 0.66f, 0.04f), p(-0.30f, 0.45f, 0.04f)}, {0.028f, 0.028f}, 18));  // shock absorber
  b.chain();
  const std::vector<Shape> star = {loft({{0.03f, -0.045f, 0.045f, 0.024f, 0.4f},
                                         {0.09f, -0.032f, 0.032f, 0.02f, 0.4f},
                                         {0.17f, -0.013f, 0.013f, 0.015f, 0.4f},
                                         {0.21f, -0.011f, 0.011f, 0.018f, 0.4f}},
                                        16)};
  b.wheel(FRONT_WHEEL, 0.29f, star, 5, 0.165f, true);
  b.wheel(REAR_WHEEL, 0.335f, star, 5, 0.125f, false);
  return b.body;
}

// BMW S 1000 RR: wheelbase 1.457 m, 1.205 m high, 320 and 220 mm discs. Modelled in Blender.
Body s1000RR() {
  // The materials the game changes while you ride. All others look as they do in Blender.
  static const std::pair<const char*, Finish> KNOWN[] = {
      {"paint", PAINT}, {"frame", FRAME},   {"tread", TREAD}, {"spokes", SPOKES},
      {"glass", GLASS}, {"mirror", MIRROR}, {"tail", TAIL},   {"lamp", LAMP},
  };
  static const char* const PARTS[] = {"body", "steering", "fork", "swingarm", "front wheel", "rear wheel"};
  Body body;
  body.wheels[0] = 0.30f;
  body.wheels[1] = 0.326f;
  body.dash = moveTo(p(0.57f, 1.0f)) * turnX(-0.62f);
  const Model model = loadModel("s1000rr");
  std::vector<int> finishes;
  for (const auto& m : model.materials) {
    int finish = FINISHES + int(body.looks.size());
    for (const auto& [name, known] : KNOWN)
      if (m.name == name) finish = known;
    if (finish >= FINISHES) body.looks.push_back(lookOf(m));
    finishes.push_back(finish);
  }
  for (const auto& piece : model.pieces)
    for (int i = 0; i < int(std::size(PARTS)); i++)
      if (piece.thing == PARTS[i]) body.pieces.push_back({Part(i), finishes[size_t(piece.material)], piece.shape});
  return body;
}
