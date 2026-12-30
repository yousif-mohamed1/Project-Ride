// Prints what the C++ game works out, so tests/game.test.js can compare it with the first version.
#include "play/controls.hpp"
#include "play/corners.hpp"
#include "play/settings.hpp"

#include <cstdio>

int main() {
  // Every bike, set-up, road, steering and crash choice.
  Options o;
  for (o.bike = 0; o.bike < 3; o.bike++)
    for (o.suspension = 0; o.suspension < 3; o.suspension++)
      for (o.gearing = 0; o.gearing < 3; o.gearing++)
        for (o.power = 0; o.power < 3; o.power++)
          for (o.wet = 0; o.wet < 2; o.wet++) {
            const Config c = makeConfig(o);
            const double* values = reinterpret_cast<const double*>(&c);
            printf("config");
            for (size_t i = 0; i < sizeof c / sizeof(double); i++) printf(" %.17g", values[i]);
            printf("\n");
          }
  o = {};
  for (o.steering = 0; o.steering < 3; o.steering++)
    for (o.assist = 0; o.assist < 3; o.assist++)
      for (o.crashes = 0; o.crashes < 3; o.crashes++) {
        const Config c = rideConfig(o);
        printf("ride %g %g %g %g %g %g %g\n", c.tapSoftness, c.corneringAssist, c.straightenAssist, c.crashes,
               c.tractionSlip, c.pitchControl, c.abs);
      }
  o = {};
  for (o.bike = 0; o.bike < 3; o.bike++) {
    const Measured m = measure(o);
    printf("measure %.0f %.17g %.0f\n", m.power, m.to100, m.top);
  }
  // The two real bikes: hp, 0-100, top speed, m to stop from 100 km/h, and how far the back steps out on full gas
  // in a wet corner, with slide control and without it.
  for (o.bike = 3; o.bike < 5; o.bike++) {
    const Measured m = measure(o);
    Config c = makeConfig(o);
    c.railDistance = 1e9;
    Bike b;
    b.speed = 100 / 3.6;
    b.gear = 3;
    for (int i = 0; i < 2400 && b.speed > 0.1; i++) stepBike(b, {0, 1}, c, 1.0 / 240);
    printf("real %.17g %.17g %.17g %.17g", m.power, m.to100, m.top, b.travelled);
    Options wet = o;
    wet.wet = 1;
    for (int help = 1; help >= 0; help--) {
      Config w = makeConfig(wet);
      w.railDistance = 1e9;
      if (!help) w.slideControl = 0;
      Bike r;
      r.gear = 2;
      double most = 0;
      for (int i = 0; i < 720; i++) {
        if (i < 240) r.speed = 22;
        stepBike(r, {i < 240 ? 0.2 : 1, 0, 1}, w, 1.0 / 240);
        most = std::max(most, std::abs(r.slide) * 57.29578);
      }
      printf(" %.17g", most);
    }
    printf("\n");
  }
  const RoadSigns road = roadSigns(makeConfig({}));
  for (const auto& s : road.signs) printf("sign %.17g %d %g\n", s.at, s.side, s.safe);
  for (const auto& b : road.boards) printf("board %.17g %d %.17g\n", b.at, b.side, b.turn);
  for (int i = 0; i < 100; i++) printf("look %.17g\n", lookAhead(i * 63.7, i * 0.9));
  // The keys, pressed and let go.
  for (int steering = 0; steering < 3; steering++) {
    Controls c;
    c.on = true;
    c.steerWith(steering, 70);
    for (int i = 0; i < 480; i++) {
      c.held[KEY_W] = i % 200 < 120;
      c.held[KEY_S] = i % 170 > 130;
      c.held[KEY_A] = i % 90 < 20;
      c.held[KEY_RIGHT] = i % 130 > 70;
      c.held[KEY_SHIFT_LEFT] = i % 300 > 250;
      c.held[KEY_F] = i % 77 < 9;
      c.mouseMoved(i % 60 < 30 ? 9 : -8);
      c.update(1.0 / 240);
      if (i % 16 == 0) printf("keys %.17g %.17g %.17g\n", c.input.throttle, c.input.brake, c.input.steer);
    }
  }
}
