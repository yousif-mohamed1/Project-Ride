#include "world/views.hpp"

#include "play/corners.hpp"

static const float FAST = 83;         // m/s (300 km/h): effects are at full strength here
static const float ROAD_EDGE = 7.8f;  // keep the camera inside the guard rails

// back / side / height: position from the bike in metres. look: height it aims at. angle: how wide
// it sees when stopped, and at 300 km/h. roll: how much it tips with the bike.
struct Seat {
  float back, side, height, look, angle[2], roll, shake;
};
static const Seat SEATS[] = {
    {4.3f, 0, 1.75f, 1.05f, {58, 92}, 0.05f, 1},         // chase
    {2.9f, 0.75f, 0.42f, 0.75f, {62, 100}, 0.2f, 1.3f},  // low
    {0, 0, 0, 0, {88, 104}, 0.56f, 0.6f},  // helmet: it tips with the bike, but he holds his head up a little
};

void Views::update(const View& view, const Motorcycle& bike, int chosen, float shake, float dt) {
  // After a fall every camera watches the rider from behind.
  const bool helmet = chosen == HELMET && !view.down;
  const Seat& seat = SEATS[view.down ? int(CHASE) : chosen];
  const float speed = float(view.speed), fast = std::min(speed / FAST, 1.0f), heading = float(view.heading);
  time += dt;
  const auto follow = [&](float& value, double target, float pace) {
    value += (float(target) - value) * (1 - std::exp(-pace * dt));
  };

  // The same for a head: it has weight, so it starts and stops softly.
  const auto carry = [&](float& value, float& rate, double target, float pace) {
    const float h = std::min(dt, 0.05f);
    rate += (pace * pace * (float(target) - value) - 2 * pace * rate) * h;
    value += rate * h;
  };

  // Follow the bike's direction a little late, and fall back under hard acceleration.
  follow(turn, heading, 11);
  follow(pull, std::clamp(view.acceleration * 0.05, -0.5, 0.5), 4);
  // He follows the lean a little late, and looks into the bend before the bike gets there.
  carry(lean, leanRate, view.lean, 22);
  follow(look, std::clamp(lookAhead(view.distance, view.speed), -0.35, 0.35), 5);
  // Look along the road, uphill and downhill.
  carry(hill, hillRate, roadSlope(view.distance + 6 + 0.25 * view.speed), 12);
  const double here = roadHeight(view.distance);
  follow(lift, (view.bodyFront + view.bodyRear) / 2 - here, 12);

  // The suspension throws the bike up and down, and the rider's body passes that on to the head.
  const double up = (view.bodyFrontRate + view.bodyRearRate) / 2 - view.speed * roadSlope(view.distance);
  if (view.down)
    head = {};
  else
    head.step(up - bodyRate, dt);
  bodyRate = up;
  const float bounce = shake * float(head.above);

  Vec at, target;
  if (helmet) {
    // It goes where his head goes: down behind the screen when he lies on the tank, far up into the wind to brake, and
    // off to the inside of a bend. But only a part of the way, so the bike stays in view. A head is heavy: it starts
    // softly, and goes a little too far before it comes to rest.
    const float low = std::min(1.0f, bike.pose().bent * bike.pose().bent);  // nobody lies down behind high bars
    const float lively = std::min(dt, 0.05f);
    sitRate += (49 * (float(view.tuck) - sit) - 2 * 0.72f * 7 * sitRate) * lively;
    sit += sitRate * lively;
    const float down = low * std::max(0.0f, sit), rise = std::max(0.0f, -sit);
    const float sense = std::min(shake, 1.0f);  // the setting: how much the camera moves
    // Everything that pushes his head: the brakes, the gas and the wind. Between two gears it nods.
    carry(push, pushRate, std::clamp(view.acceleration / 10, -1.2, 1.2), 11);
    const Vec moved = bike.head - bike.upright();
    at = bike.body()(
        bike.pose().eye +
        Vec{0.3f * moved.x, -0.135f * down + 0.085f * rise, -0.055f * down + 0.045f * rise + sense * 0.022f * push} +
        bike.shaken() * (0.6f * sense));
    at.y += bounce;
    // The engine tingles in the bars and in the tank he lies on. Too fast to see, but you feel it.
    const float tingle = sense * (0.00025f + 0.00045f * down) * float(std::min(view.rpm / 14000, 1.0));
    at.y += tingle * std::sin(time * 251);
    at.x += 0.7f * tingle * std::sin(time * 173);
    const float way = heading + 0.08f * lean + 0.6f * bike.gaze() + 0.65f * float(view.slide);  // look into the corner
    // The faster, the further away he looks. His back turns around the hips, so a head that goes up also looks up.
    // Lying down he looks up from under his brows, along the road. The brakes press his chin down, and the gas lifts
    // it.
    const float nose = -bike.pose().down * (1 - 0.62f * down - 0.30f * rise) + 0.02f * fast + sense * 0.030f * push;
    target = at + Vec{std::sin(way) * 10, 10 * (nose + hill + bounce), -std::cos(way) * 10};
  } else {
    const float s = std::sin(turn), c = std::cos(turn), back = seat.back * (1 - 0.2f * fast) + pull;
    // Glide to the other side of the bike when the right-hand rail gets close.
    follow(sideways, view.x > 4 ? -1 : 1, 2.5f);
    // Follow the middle of the bike, not the tyres, or it swings like a pendulum.
    const float shift = 0.55f * std::sin(lean), side = seat.side * sideways + shift, x = float(view.x);
    at = {std::clamp(x - s * back + c * side, -ROAD_EDGE, ROAD_EDGE), seat.height * (1 - 0.15f * fast),
          c * back + s * side};
    at.y += float(roadHeight(view.distance - back) - here) + 0.6f * lift;
    target = {x + c * shift + std::sin(turn + look) * 8, seat.look + 8 * hill + 0.6f * lift,
              s * shift - std::cos(turn + look) * 8};
  }

  // The other cameras ride along on the same bumps.
  const float strong = shake * seat.shake;
  if (!helmet) at.y += seat.shake * bounce;
  // Scraping the rail: several quick waves mixed together so it never looks regular.
  const float rail = view.touchingRail != 0 ? 1.5f * strong : 0;
  const auto wave = [&](float a, float b) { return std::sin(time * a) + 0.6f * std::sin(time * b + 1); };
  at.y += 0.006f * rail * wave(71, 113);

  const Vec back = normalize(at - target), right = normalize(cross({0, 1, 0}, back));
  camera.place = Move{right, cross(back, right), back, at} *
                 turnX(0.0016f * rail * wave(83, 47) - (helmet ? 0.25f * std::min(shake, 1.0f) * bike.nodding() : 0)) *
                 turnY(0.0012f * rail * wave(59, 97)) *
                 turnZ(-seat.roll * lean + 0.002f * rail * wave(37, 67) +
                       (helmet ? 0.9f * std::min(shake, 1.0f) * bike.shaken().x : 0));
  camera.angle = mix(seat.angle[0], seat.angle[1], fast) - (helmet ? 5 * std::max(0.0f, sit) : 0);
}
