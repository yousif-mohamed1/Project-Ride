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

  Vec at, target;
  if (helmet) {
    // Braking lifts the head, so the bike sinks out of view and you see more road.
    carry(sit, sitRate, view.braking ? view.brake : -0.5 * view.throttle, 9);
    // On the chin of the helmet, low behind the screen. It goes where his head goes: down behind the screen, up to
    // brake, and off to the inside of a bend. But only a part of the way, so the bike stays in view.
    static const Vec UPRIGHT = {0, 1.477f, -0.125f};
    const Vec moved = bike.head - UPRIGHT;
    at = bike.body()(EYE + Vec{0.3f * moved.x, 0.25f * moved.y + 0.02f * sit, 0.25f * moved.z + 0.02f * sit} +
                     bike.shaken() * (0.6f * std::min(shake, 1.0f)));
    // The neck keeps the head calm: the bike shakes under it more than it shakes itself.
    if (std::abs(eye - at.y) > 0.3f) eye = at.y;
    follow(eye, at.y, 10);
    at.y += std::clamp(0.6f * (eye - at.y), -0.03f, 0.03f);
    const float way = heading + 0.08f * lean + 0.6f * bike.gaze() + 0.65f * float(view.slide);  // look into the corner
    // The faster, the further away he looks.
    target = at + Vec{std::sin(way) * 10, -1.9f + 0.4f * fast + 0.9f * sit + 10 * hill, -std::cos(way) * 10};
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

  // The camera shakes with the bike above the springs, not with the wheels: the springs keep most of a bump away.
  // A slope moves the bike too, but it is not a bump.
  const float strong = shake * seat.shake, riding = view.down ? 0 : strong;
  const double climb = view.speed * roadSlope(view.distance);
  follow(bump, riding * ((view.bodyFrontRate + view.bodyRearRate) / 2 - climb), 1 / 0.03f);
  follow(tip, riding * (view.bodyFrontRate - view.bodyRearRate), 1 / 0.03f);
  at.y += std::clamp(0.02f * bump, -0.03f, 0.03f);
  // Scraping the rail: several quick waves mixed together so it never looks regular.
  const float rail = view.touchingRail != 0 ? 1.5f * strong : 0;
  const auto wave = [&](float a, float b) { return std::sin(time * a) + 0.6f * std::sin(time * b + 1); };
  at.y += 0.006f * rail * wave(71, 113);

  const Vec back = normalize(at - target), right = normalize(cross({0, 1, 0}, back));
  camera.place = Move{right, cross(back, right), back, at} *
                 turnX(std::clamp(0.004f * tip, -0.012f, 0.012f) -
                       (helmet ? 0.25f * std::min(shake, 1.0f) * bike.nodding() : 0) + 0.0016f * rail * wave(83, 47)) *
                 turnY(0.0012f * rail * wave(59, 97)) * turnZ(-seat.roll * lean + 0.002f * rail * wave(37, 67));
  camera.angle = mix(seat.angle[0], seat.angle[1], fast);
}
