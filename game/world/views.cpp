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
    {0, 0, 0, 0, {84, 104}, 0.52f, 0.6f},                // helmet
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

  // Follow the bike's direction a little late, and fall back under hard acceleration.
  follow(turn, heading, 11);
  follow(pull, std::clamp(view.acceleration * 0.05, -0.5, 0.5), 4);
  // He follows the lean a little late, and looks into the bend before the bike gets there.
  follow(lean, view.lean, 14);
  const double most = helmet ? 0.5 : 0.35;
  follow(look, std::clamp(lookAhead(view.distance, view.speed), -most, most), 5);
  // Look along the road, uphill and downhill.
  follow(hill, roadSlope(view.distance + 6 + 0.25 * view.speed), 7);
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
    // Braking lifts the head, so the bike sinks out of view and you see more road.
    follow(sit, view.braking ? view.brake : -0.5 * view.throttle, 5);
    // A small camera on the chin of the helmet, close over the bars. It moves only half as far sideways, so the bike
    // stays in view.
    // His back turns around the hips, so a head that goes up also looks up a little.
    // In a deep lean it does come out beside the bike, and gets lower.
    const float deep = std::clamp(lean / 0.8f, -1.0f, 1.0f), out = deep * std::abs(deep);
    at = bike.body()({bike.head.x * 0.4f + 0.12f * out, bike.head.y - 0.135f + 0.06f * sit - 0.05f * std::abs(out),
                      bike.head.z + 0.04f * sit});
    at.y += bounce;
    const float way = heading + 0.12f * lean + look + 0.65f * float(view.slide);  // look into the corner
    target =
        at + Vec{std::sin(way) * 10, -10 * bike.lookDown() + 1.3f * sit + 10 * hill + 10 * bounce, -std::cos(way) * 10};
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
  camera.place = Move{right, cross(back, right), back, at} * turnX(0.0016f * rail * wave(83, 47)) *
                 turnY(0.0012f * rail * wave(59, 97)) * turnZ(-seat.roll * lean + 0.002f * rail * wave(37, 67));
  camera.angle = mix(seat.angle[0], seat.angle[1], fast);
}
