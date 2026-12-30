// Runs recorded rides as a normal Windows program, without the game window, and prints where
// each one ends. tests/native.test.js compares that with what the window's version does.
// File: number of settings, settings, then for each ride: steps, wet (0/1), start speed, gear,
// and for each step: throttle, brake, steer, pull, clutch, gear change.

#include "physics.hpp"
#include "road.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

int main(int count, char** words) {
  if (count < 2) return 1;
  FILE* file = fopen(words[1], "rb");
  if (!file) return 1;
  std::vector<double> data;
  double value;
  while (fread(&value, sizeof value, 1, file) == 1) data.push_back(value);
  fclose(file);

  static Config configs[2];  // dry, wet
  const double* at = data.data();
  const double* end = at + data.size();
  for (Config& config : configs) {
    memcpy(&config, at, sizeof config);
    at += sizeof config / sizeof(double);
  }

  long steps = 0;
  const auto start = std::chrono::steady_clock::now();
  while (at < end) {
    const int length = int(at[0]);
    const Config& config = configs[int(at[1])];
    Bike bike;
    bike.speed = at[2];
    bike.gear = at[3];
    at += 4;
    for (int i = 0; i < length; i++, at += 6) {
      const Input input = {at[0], at[1], at[2], at[3], at[4]};
      if (at[5] != 0) shift(bike, int(at[5]), config);
      stepBike(bike, input, config, 1.0 / 240, roadCurvature(bike.distance),
               groundUnder(bike.distance, config.wheelbase, bike.x));
    }
    steps += length;
    const double* values = reinterpret_cast<const double*>(&bike);
    for (size_t i = 0; i < sizeof bike / sizeof(double); i++) printf("%.17g ", values[i]);
    printf("\n");
  }
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  fprintf(stderr, "%ld steps, %.2f millionths of a second each\n", steps, seconds / steps * 1e6);
}
