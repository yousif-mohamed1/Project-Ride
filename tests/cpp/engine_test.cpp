// What you hear: the engine follows the bike, and the sound never breaks. Nothing is played.
#include "check.hpp"
#include "sound/sound.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>

static const int RATE = 48000;
static const double PI = 3.141592653589793;
using Samples = std::vector<float>;  // the left channel

// Plays on for a while with this state and returns what came out.
static Samples play(Synth& synth, const SoundState& state, double seconds) {
  synth.set(state);
  Samples all;
  float left[128], right[128];
  while (double(all.size()) < seconds * RATE) {
    synth.render(left, right, 128);
    all.insert(all.end(), left, left + 128);
  }
  return all;
}
static Samples after(const Samples& sound, double seconds) {
  return {sound.begin() + int(seconds * RATE), sound.end()};
}

static double loudness(const Samples& sound) {
  double sum = 0;
  for (const double s : sound) sum += s * s;
  return std::sqrt(sum / double(sound.size()));
}
// How strong one note is.
static double note(const Samples& sound, double hz) {
  double a = 0, b = 0;
  for (size_t i = 0; i < sound.size(); i++) {
    const double turn = 2 * PI * hz * double(i) / RATE;
    a += sound[i] * std::cos(turn);
    b += sound[i] * std::sin(turn);
  }
  return 2 * std::hypot(a, b) / double(sound.size());
}
// The biggest jump from one sample to the next.
static double biggestStep(const Samples& sound) {
  double most = 0;
  for (size_t i = 1; i < sound.size(); i++) most = std::max(most, double(std::abs(sound[i] - sound[i - 1])));
  return most;
}
static bool healthy(const Samples& sound) {
  return std::all_of(sound.begin(), sound.end(), [](float s) { return std::isfinite(s) && std::abs(s) < 0.98f; });
}
static SoundState engineAt(double rpm, double load, double speed = 0) {
  SoundState state;
  state.rpm = rpm;
  state.load = load;
  state.speed = speed;
  return state;
}

static void engineNote() {
  for (const double rpm : {1300.0, 4000.0, 7000.0, 11000.0, 14500.0}) {
    Synth synth(RATE);
    const Samples sound = after(play(synth, engineAt(rpm, 1), 1.2), 0.4);
    CHECK(note(sound, rpm / 30) > 5 * note(sound, rpm / 30 * 1.13));  // four cylinders fire twice per turn
  }
  Synth open(RATE), closed(RATE);
  const double gas = loudness(after(play(open, engineAt(10000, 1), 1), 0.5));
  const double coasting = loudness(after(play(closed, engineAt(10000, 0), 1), 0.5));
  CHECK(gas > 2 * coasting && coasting > 0.005);
}

static void everyBike() {
  Options options;
  for (options.bike = 0; options.bike < 5; options.bike++) {
    Synth synth(RATE);
    synth.setVoice(chosenBike(options).voice);
    const Samples sound = play(synth, engineAt(9000, 1), 1);
    const double loud = loudness(after(sound, 0.5));
    std::printf("engine %d: %.3f\n", options.bike, loud);
    CHECK(loud > 0.1 && loud < 0.35 && healthy(sound));  // about as loud as the others
  }
}

static void windGrows() {
  double before = -1;
  for (const double speed : {0.0, 28.0, 55.0, 83.0}) {
    Synth synth(RATE);
    synth.engineLevel = 0;
    const double wind = loudness(after(play(synth, engineAt(1300, 0, speed), 1), 0.5));
    CHECK(wind > before && (speed == 0) == (wind < 0.001));
    before = wind;
  }
}

// Bangs, slides, scrapes and gear changes: no clicks, no numbers that are not numbers.
static void neverBreaks() {
  Synth synth(RATE);
  Samples ride;
  const auto add = [&](const SoundState& state, double seconds) {
    const Samples part = play(synth, state, seconds);
    ride.insert(ride.end(), part.begin(), part.end());
  };
  add(engineAt(1300, 0), 0.3);
  add(engineAt(14500, 1, 40), 0.4);
  SoundState state = engineAt(14500, 1, 40);
  state.cut = 1;
  synth.bang(1);
  add(state, 0.1);
  state = engineAt(11000, 1, 86);
  state.slip = state.scrape = state.helmet = 1;
  add(state, 0.4);
  add(engineAt(1300, 0), 0.4);
  CHECK(healthy(ride));
  double sum = 0;
  for (const double s : ride) sum += s;
  CHECK(std::abs(sum / double(ride.size())) < 0.02);

  // Changing gear makes no bigger jump than the engine itself does.
  Synth steady(RATE), shifting(RATE);
  const double normal = biggestStep(play(steady, engineAt(13500, 1, 40), 1));
  state = engineAt(10500, 1, 40);
  state.cut = 1;
  double shifted = biggestStep(play(shifting, engineAt(13500, 1, 40), 0.5));
  shifted = std::max(shifted, biggestStep(play(shifting, state, 0.08)));
  shifted = std::max(shifted, biggestStep(play(shifting, engineAt(10500, 1, 40), 0.4)));
  CHECK(shifted < 1.5 * normal);
}

// It pulls evenly from idle to the limiter, and never sounds like hiss.
static void evenPull() {
  Synth synth(RATE);
  synth.windLevel = synth.tyreLevel = 0;
  double before = 0;
  for (int rpm = 1300; rpm <= 14500; rpm += 100) {
    const Samples piece = play(synth, engineAt(rpm, 1), 0.06);
    Samples change;
    for (size_t i = 1; i < piece.size(); i++) change.push_back(piece[i] - piece[i - 1]);
    const double loud = loudness(piece);
    CHECK(loudness(change) < 0.3 * loud);  // pure hiss: 1.4
    if (rpm >= 1700) CHECK(loud > 0.04 && loud < 0.4);
    if (rpm >= 1800) CHECK(loud < 1.6 * before && before < 1.6 * loud);
    before = loud;
  }
}

// Closing the gas at high revs lets the supercharger chirp, between 1,500 and 4,000 Hz.
static void chirp() {
  const auto high = [](double load) {
    Synth synth(RATE);
    synth.windLevel = synth.tyreLevel = 0;
    play(synth, engineAt(12000, load), 1);
    const Samples sound = after(play(synth, engineAt(12000, 0), 0.18), 0.03);
    double sum = 0;
    for (int hz = 1700; hz < 3600; hz += 37) sum += note(sound, hz) * note(sound, hz);
    return std::sqrt(sum);
  };
  CHECK(high(1) > 1.5 * high(0));
}

// A made-up recording: a buzz that climbs from 2,000 to 13,000 rpm, one that falls again, and an idle.
static void recordedEngine() {
  Recording recording;
  recording.rate = 44100;
  recording.step = 0.01;
  double turn = 0;
  const struct {
    const char* kind;
    double length, from, to;
  } CLIPS[] = {{"idle", 2, 1250, 1250}, {"on", 6, 2000, 13000}, {"off", 3, 13000, 2000}};
  for (const auto& [kind, length, from, to] : CLIPS) {
    Recording::Clip clip;
    clip.kind = kind;
    clip.start = double(recording.samples.size()) / recording.rate;
    clip.length = length;
    const int count = int(length * recording.rate);
    for (int i = 0; i < count; i++) {
      const double rpm = from + (to - from) * i / count;
      if (i % 441 == 0) clip.rpm.push_back(rpm);
      turn += rpm / 30 / recording.rate;  // the firing note
      recording.samples.push_back(float(0.25 * std::sin(2 * PI * turn)));
    }
    recording.clips.push_back(clip);
  }
  for (const double load : {1.0, 0.0})
    for (const double rpm : {1300.0, 3000.0, 7000.0, 11000.0, 14000.0}) {
      Synth synth(RATE, &recording);
      synth.useRecording(true);
      const Samples sound = after(play(synth, engineAt(rpm, load), 1.5), 0.5);
      CHECK(healthy(sound));
      CHECK(note(sound, rpm / 30) > 5 * note(sound, rpm / 30 * 1.13));
      // Its pieces join smoothly: no short moment is much quieter than the rest.
      double quietest = 1, loudest = 0;
      for (size_t i = 0; i + 2400 <= sound.size(); i += 2400) {
        const double part = loudness(Samples{sound.begin() + long(i), sound.begin() + long(i) + 2400});
        quietest = std::min(quietest, part);
        loudest = std::max(loudest, part);
      }
      CHECK(quietest > 0.5 * loudest);
    }
}

// What the bike does becomes what you hear.
static void bikeToSound() {
  Options options;
  options.traffic = 0;
  Ride ride;
  ride.cfg = rideConfig(options);
  ride.controls.input.throttle = 1;
  ride.bike.speed = 30;
  ride.bike.rpm = 9000;
  const auto now = [&](double time = 0) { return soundState(ride, options, time); };
  const SoundState normal = now();
  CHECK(normal.rpm == 9000 && normal.load == 1 && normal.speed == 30);
  CHECK(normal.cut == 0 && normal.slip == 0 && normal.scrape == 0 && normal.off == 0 && normal.wet == 0);
  CHECK(normal.carsLeft == 0 && normal.carsRight == 0);

  const auto with = [&](double Bike::* value, double number) {
    const Bike before = ride.bike;
    ride.bike.*value = number;
    const SoundState state = now();
    ride.bike = before;
    return state;
  };
  CHECK(with(&Bike::shiftTimer, 0.05).cut == 1);
  CHECK(with(&Bike::fuelCut, 1).cut == 1);
  CHECK(with(&Bike::gripLimited, 1).slip > 0.5);
  CHECK(with(&Bike::touchingRail, 1).scrape == 1);
  CHECK(with(&Bike::fallen, 1).off == 1);
  // The rev limiter cuts the engine many times a second, but not with the clutch in.
  ride.bike.rpm = ride.cfg.redlineRpm;
  CHECK(now(0.01).cut == 0 && now(0.04).cut == 1);
  ride.bike.clutch = 1;
  CHECK(now(0.04).cut == 0);

  // A car is louder on its own side.
  ride.traffic.count = 1;
  ride.traffic.cars[0].x = ride.bike.x + 3;
  CHECK(now().carsRight > 2 * now().carsLeft && now().carsLeft > 0);
  options.wet = 1;
  options.camera = HELMET;
  CHECK(now().wet == 1 && now().helmet == 1);
}

int main() {
  engineNote();
  everyBike();
  windGrows();
  neverBreaks();
  evenPull();
  chirp();
  recordedEngine();
  bikeToSound();
  return done();
}
