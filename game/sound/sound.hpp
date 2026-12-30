// Connects the bike to its sound, and the sound to the speakers.
#pragma once

#include "play/ride.hpp"
#include "sound/synth.hpp"

SoundState soundState(const Ride& ride, const Options& options, double time);
// The private recording in the sounds folder. Empty when it is not there.
std::unique_ptr<Recording> loadRecording();

class Sound {
 public:
  bool open();                                            // starts silent. True if there is a recording
  void close();
  void useBike(const Voice& voice);
  void setVolume(double value);                           // 0..1
  void useRecording(bool value);
  void pause(bool value);
  bool toggleMute();                                      // true: it is silent now
  void update(const Ride& ride, const Options& options, double time);

 private:
  struct Player;
  Player* player = nullptr;
  double gear = 1, level = 0;
  bool down = false, muted = false, paused = true;
  const Voice* voice = nullptr;
  void setLevel();
};
