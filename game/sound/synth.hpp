// Makes the sound itself, one sample at a time: engine, wind, tyres and traffic. The engine is
// calculated, or the private recording of a real one when it is there and chosen.
#pragma once

#include "play/settings.hpp"

#include <memory>
#include <string>
#include <vector>

// The recorded engine: pieces of sound, with the rpm at every step.
struct Recording {
  struct Clip {
    std::string kind;
    double start = 0, length = 0;
    std::vector<double> rpm;
  };
  double rate = 0, step = 0;
  std::vector<float> samples;
  std::vector<Clip> clips;
};
// info: the text of engine.json. wave: the bytes of engine.wav. Empty when they cannot be used.
std::unique_ptr<Recording> readRecording(const std::string& info, const std::string& wave);

// What the bike is doing now.
struct SoundState {
  double rpm = 1300, load = 0, speed = 0, slip = 0, scrape = 0, cut = 0, helmet = 0, wet = 0, off = 0, carsLeft = 0,
         carsRight = 0;
};

class Synth {
 public:
  Synth(double rate, const Recording* recording = nullptr);  // the recording must live longer than this
  ~Synth();
  void set(const SoundState& state) { goal = state; }
  void useRecording(bool value) { recorded = value; }
  void setVoice(const Voice& voice);                  // another bike: another engine
  void bang(double strength);                         // a short bang from the exhaust
  void render(float* left, float* right, int count);  // the next bit of sound

  double engineLevel = 1, windLevel = 1, tyreLevel = 1;

 private:
  struct Parts;
  std::unique_ptr<Parts> parts;
  SoundState goal, now;
  bool recorded = false;
};
