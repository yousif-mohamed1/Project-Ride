#include "traffic.hpp"

#include <algorithm>
#include <cmath>

#include "road.hpp"

// Drivers, from the book's table for a highway (time gap 1 s, smallest gap 2 m), with a little
// more life in the acceleration.
static const double TIME_GAP = 1.1;             // s to the car in front
static const double SMALLEST_GAP = 2;           // m
static const double COMFORT_BRAKE = 2;          // m/s^2
static const double HARDEST_BRAKE = 8;          // m/s^2, everything the car has
static const double AHEAD = 560, BEHIND = 190;  // m around the bike where cars exist

static const double BIKE_LENGTH = 2.0, BIKE_WIDTH = 0.7;

static double random(Traffic& traffic) {  // 0..1
  traffic.random = fmod(traffic.random * 16807, 2147483647);
  return traffic.random / 2147483647;
}

static double quickness(const Car& car) {
  return car.kind == vehicle::TRUCK ? 0.6 : car.kind == vehicle::VAN ? 1.1 : car.kind == vehicle::MOTORCYCLE ? 2 : 1.5;
}

// The Intelligent Driver Model: the acceleration this driver chooses.
// gap: m of free road to the vehicle in front. ahead: its speed.
static double drive(const Car& car, double gap, double ahead) {
  const double a = quickness(car);
  const double wanted = std::max(1.0, std::min(car.wanted, car.corner));
  const double v = car.speed;
  // Faster than it wants to be: ease off gently instead of braking hard (the book's improved version).
  double open =
      v <= wanted ? a * (1 - pow(v / wanted, 4)) : -COMFORT_BRAKE * (1 - pow(wanted / v, 4 * a / COMFORT_BRAKE));
  if (v > car.corner) open = std::min(open, std::max(-5.0, -2 * (v - car.corner)));  // too fast for the bend
  const double safe = SMALLEST_GAP + std::max(0.0, v * TIME_GAP + v * (v - ahead) / (2 * sqrt(a * COMFORT_BRAKE)));
  return open - a * std::pow(safe / std::max(gap, 0.3), 2);
}

struct Seen {
  double gap = 1e9, speed = 0;
  bool found = false;
};

// The nearest vehicle in front of (or behind) this car, if it drove at x.
static Seen nearest(const Traffic& traffic, int self, double x, bool behind, const Obstacle* others, int otherCount) {
  const Car& car = traffic.cars[self];
  Seen seen;
  const auto check = [&](double distance, double otherX, double speed, double length, double width) {
    if (std::abs(otherX - x) > (width + car.width) / 2 + 0.25) return;
    const double away = behind ? car.distance - distance : distance - car.distance;
    if (away < 0) return;
    const double gap = away - (length + car.length) / 2;
    if (gap < seen.gap) seen = {gap, speed, true};
  };
  for (int i = 0; i < int(traffic.count); i++) {
    if (i == self) continue;
    const Car& other = traffic.cars[i];
    check(other.distance, other.x, other.speed, other.length, other.width);
    // A car that is moving over already owns the lane it goes to.
    if (std::abs(laneX(other.lane) - other.x) > 0.6)
      check(other.distance, laneX(other.lane), other.speed, other.length, other.width);
  }
  for (int i = 0; i < otherCount; i++)
    check(others[i].distance, others[i].x, others[i].speed, others[i].length, others[i].width);
  return seen;
}

// Is another lane better? It must be safe for the one behind there, and worth the trouble.
// (The rule is known as MOBIL, by the same authors as the driver model.)
static void considerLanes(Traffic& traffic, int self, double now, const Obstacle* others, int otherCount) {
  Car& car = traffic.cars[self];
  double best = 0.35;
  for (const double step : {signal_to::LEFT, signal_to::RIGHT}) {
    const double lane = car.lane + step;
    if (lane < 0 || lane > LANES - 1 || (car.kind == vehicle::TRUCK && lane < 2)) continue;  // trucks keep right
    const Seen front = nearest(traffic, self, laneX(lane), false, others, otherCount);
    const Seen back = nearest(traffic, self, laneX(lane), true, others, otherCount);
    if (front.gap < 4 || back.gap < 5) continue;
    if (back.found) {
      // What the one behind would have to do.
      Car follower;
      follower.speed = back.speed;
      follower.wanted = std::max(back.speed, 15.0);
      if (drive(follower, back.gap, car.speed) < -2) continue;
    }
    const double gain = drive(car, front.gap, front.speed) - now + (step > 0 ? 0.2 : -0.1);
    if (gain > best) {
      best = gain;
      car.signal = step;
      car.wait = 1.2;  // indicate first
    }
  }
}

static void newDriver(Traffic& traffic, Car& car) {
  const double luck = random(traffic);
  car = Car{};
  // More motorcycles than on a real road, because this game is about them.
  car.kind = luck < 0.52   ? vehicle::CAR
             : luck < 0.68 ? vehicle::MOTORCYCLE
             : luck < 0.84 ? vehicle::VAN
                           : vehicle::TRUCK;
  static const double LENGTH[] = {4.5, 5.4, 13, 2.1}, WIDTH[] = {1.8, 2.0, 2.5, 0.8};  // m, for each kind
  car.length = LENGTH[int(car.kind)];
  car.width = WIDTH[int(car.kind)];
  car.lane = car.kind == vehicle::TRUCK ? LANES - 1 : floor(random(traffic) * LANES);
  // Fast lane on the left, slow lane on the right.
  car.wanted =
      (car.kind == vehicle::TRUCK ? 23 + 2 * random(traffic) : 36 - 3 * car.lane + 5 * (random(traffic) - 0.5)) *
      traffic.careful;
  if (car.kind == vehicle::MOTORCYCLE) car.wanted *= 1.08;
  car.x = laneX(car.lane);
  car.speed = car.wanted;
  car.look = random(traffic);
  car.wait = 1 + 3 * random(traffic);
}

static void cornerAhead(Car& car) {
  const double grip = car.kind == vehicle::TRUCK        ? 2.2
                      : car.kind == vehicle::MOTORCYCLE ? 4
                                                        : 3.4;  // m/s^2 sideways that feels comfortable
  car.corner = 1e9;
  for (double ahead = 0; ahead <= 320; ahead += 10) {
    const double curvature = std::abs(roadCurvature(car.distance + ahead));
    if (curvature < 1e-4) continue;
    car.corner = std::min(car.corner, sqrt(grip / curvature + 2 * 0.65 * COMFORT_BRAKE * ahead));
  }
}

// Put a car at the edge of the world, where nobody sees it appear.
static bool enter(Traffic& traffic, int self, double distance) {
  Car& car = traffic.cars[self];
  newDriver(traffic, car);
  car.distance = distance;
  for (int i = 0; i < int(traffic.count); i++) {
    const Car& other = traffic.cars[i];
    if (i != self && (other.lane == car.lane || std::abs(other.x - car.x) < 2.6) &&
        std::abs(other.distance - distance) < 25 + (car.length + other.length) / 2)
      return false;
  }
  cornerAhead(car);
  // Nobody arrives so fast that the end of a jam comes as a surprise.
  const Seen front = nearest(traffic, self, car.x, false, nullptr, 0);
  const double room = std::max(0.0, front.gap - 10);
  car.speed = std::min({car.speed, car.corner, sqrt(front.speed * front.speed + 2 * 3.5 * room)});
  return true;
}

Traffic newTraffic(int count, double seed, double distance, double careful) {
  Traffic traffic;
  traffic.random = seed;
  traffic.careful = careful;
  for (int i = 0; i < std::min(count, MOST_CARS); i++) {
    traffic.count = i + 1;
    for (int attempt = 0; attempt < 40; attempt++) {
      const double at = distance - BEHIND + 20 + (AHEAD + BEHIND - 40) * random(traffic);
      // Someone who comes from behind needs the room to see a standing bike and stop.
      if ((at > distance + 45 || at < distance - 120) && enter(traffic, i, at)) break;
    }
  }
  return traffic;
}

void driveCarefully(Traffic& traffic, double careful) {
  for (Car& car : traffic.cars) car.wanted *= careful / traffic.careful;
  traffic.careful = careful;
}

void stepTraffic(Traffic& traffic, const Obstacle* others, int otherCount, double dt) {
  const double middle = others[0].distance;
  for (int i = 0; i < int(traffic.count); i++) {
    Car& car = traffic.cars[i];
    // Left behind, or gone too far ahead: it comes back as somebody else.
    if (car.distance < middle - BEHIND || car.distance > middle + AHEAD) {
      const bool passed = car.distance < middle;
      const bool ahead = passed ? others[0].speed > 15 || random(traffic) < 0.5 : false;
      const Car old = car;
      if (!enter(traffic, i, ahead ? middle + AHEAD - 5 : middle - BEHIND + 5)) {
        car = old;  // no room there now, try again in the next step
        car.distance = passed ? middle - BEHIND - 50 : middle + AHEAD + 50;
        car.speed = others[0].speed;
        continue;
      }
    }

    const double looked = fmod(car.distance, 5);
    if (looked < car.speed * dt || car.speed < 2) cornerAhead(car);  // every 5 metres

    Seen front = nearest(traffic, i, car.x, false, others, otherCount);
    double chosen = drive(car, front.gap, front.speed);
    if (std::abs(laneX(car.lane) - car.x) > 0.3) {
      front = nearest(traffic, i, laneX(car.lane), false, others, otherCount);
      chosen = std::min(chosen, drive(car, front.gap, front.speed));
    }

    car.wait -= dt;
    if (car.signal == signal_to::BOTH_SIDES) {  // it was hit: stop, then drive on
      chosen = std::min(chosen, car.speed > 0 ? -5.0 : 0.0);
      if (car.wait < 0) car.signal = signal_to::NOBODY;
    } else if (car.wait < 0) {
      if (car.signal != signal_to::NOBODY) {  // indicated long enough: look once more, then go
        const double lane = car.lane + car.signal;
        const Seen there = nearest(traffic, i, laneX(lane), false, others, otherCount);
        const Seen back = nearest(traffic, i, laneX(lane), true, others, otherCount);
        const bool room = there.gap > 4 + std::max(0.0, 1.5 * (car.speed - there.speed)) &&
                          back.gap > 4 + std::max(0.0, 1.5 * (back.speed - car.speed));
        if (room) {
          car.lane = lane;
          car.wait = 4 + 3 * random(traffic);
        } else
          car.wait = 1.5;
        car.signal = signal_to::NOBODY;
      } else {
        car.wait = 0.4 + 0.4 * random(traffic);
        if (std::abs(roadCurvature(car.distance)) < 0.004) considerLanes(traffic, i, chosen, others, otherCount);
      }
    }

    car.acceleration += (std::clamp(chosen, -HARDEST_BRAKE, 3.0) - car.acceleration) * (1 - exp(-dt / 0.15));
    car.speed = std::max(0.0, car.speed + car.acceleration * dt);
    car.distance += car.speed / (1 - car.x * roadCurvature(car.distance)) * dt;
    // Moving over takes about three seconds, and it cannot slide sideways while standing still.
    const double over = laneX(car.lane) - car.x;
    const double pace = std::min(1.5, 0.25 * car.speed);
    car.x += std::clamp(1.6 * over, -pace, pace) * dt;
  }
}

double touchTraffic(Traffic& traffic, Bike& bike, const Config& cfg) {
  for (int i = 0; i < int(traffic.count); i++) {
    Car& car = traffic.cars[i];
    const double along = bike.distance - car.distance;
    const double across = bike.x - car.x;
    const double deep = (car.length + BIKE_LENGTH) / 2 - std::abs(along);  // how far they overlap
    const double wide = (car.width + BIKE_WIDTH) / 2 - std::abs(across);
    if (deep <= 0 || wide <= 0) continue;

    const double closing = bike.speed * cos(bike.heading) - car.speed;
    const double sliding = bike.speed * sin(bike.heading);
    // Nose to tail when that overlap is the smaller one, otherwise side by side.
    if (deep < wide || std::abs(closing) * 0.02 > deep) {
      const double side = along < 0 ? 1 : -1;  // 1: the bike ran into the back of the car
      if (closing * side <= 0) continue;
      static const double MASS[] = {1500, 2200, 15000, 290};  // kg, with whoever is in or on it
      const double carMass = MASS[int(car.kind)];
      const double together = (cfg.mass * bike.speed + carMass * car.speed) / (cfg.mass + carMass);
      const double hit = std::abs(closing);
      car.speed = together;
      bike.distance = car.distance - side * (car.length + BIKE_LENGTH) / 2;
      if (hit > cfg.hitCrash) {
        car.signal = signal_to::BOTH_SIDES;
        car.wait = 7;
      }
      if (hit > cfg.hitCrash && cfg.crashes != 0) {
        bike.fallen = fall::HIT;
        return together;
      }
      bike.speed = std::max(0.0, together - side * 0.2 * hit);
    } else {
      const double side = across > 0 ? 1 : -1;
      const double into = -sliding * side;  // how fast the bike moves into its side
      bike.x = car.x + side * (car.width + BIKE_WIDTH) / 2;
      if (cfg.crashes != 0 && into > 0.6 * cfg.hitCrash) {
        bike.fallen = fall::HIT;
        return bike.speed * 0.8;
      }
      if (into > 0) bike.heading *= -0.3;
      bike.touchingRail = 1;  // it scrapes, like the rail
    }
  }
  return -1;
}

Air airAround(const Traffic& traffic, const Bike& bike) {
  static const double DRAGS[] = {0.3, 0.4, 0.55, 0.15};       // part of its own speed the air behind it gets
  static const double REACH[] = {9, 13, 22, 5};               // m until that has faded to a third
  static const double PUSH[] = {0.012, 0.022, 0.045, 0.004};  // m^2, how much its nose pushes the air aside
  Air air;
  for (int i = 0; i < int(traffic.count); i++) {
    const Car& car = traffic.cars[i];
    const int kind = int(car.kind);
    const double across = bike.x - car.x;
    const double beside = std::max(0.0, std::abs(across) - car.width / 2);
    const double gap = car.distance - car.length / 2 - (bike.distance + BIKE_LENGTH / 2);
    if (gap > -1) {
      const double inside = std::clamp(1 - (beside - 0.2) / 1.0, 0.0, 1.0);
      air.wake = std::max(air.wake, car.speed * DRAGS[kind] * inside * exp(-std::max(gap, 0.0) / REACH[kind]));
    }
    // Its nose pushes the air, and the bike, away. Behind it the air streams back in.
    const auto near = [&](double place) { return exp(-(place / 2.5) * (place / 2.5)); };
    const double along = bike.distance - car.distance;
    const double shape = near(along - car.length / 2) - 0.7 * near(along + car.length / 2);
    air.push += (across > 0 ? 1 : -1) * shape * 0.6 * PUSH[kind] * bike.speed * bike.speed * exp(-beside / 1.0);
  }
  return air;
}
