// What the player can choose, and the numbers of the bike that follow from it.
#pragma once

#include "native/physics.hpp"
#include "play/keys.hpp"

// How speed looks and sounds. 0 turns something off, 1 is normal, 2 is double.
namespace feel {
inline const float cameraShake = 1, glare = 0.5f, motionBlur = 1;
inline const double engine = 1, wind = 1, tyres = 1;
}  // namespace feel

enum { KEYBOARD, MOUSE, BOTH };
enum { CRASHES_OFF, CRASHES_ON, CRASHES_HARD };
enum { CHASE, LOW, HELMET };
enum { GREY_DAY, AT_NIGHT, GLOOMY, DUSK, EVENING };  // the order in which they were made, because the number is saved

// Each choice is a place in the list shown by the menu (menu.cpp).
struct Options {
  int steering = KEYBOARD, assist = 1, sensitivity = 50;
  int wet = 0, traffic = 1, crashes = CRASHES_ON, camera = HELMET, shakeOff = 0, recorded = 0, volume = 80;
  int night = GREY_DAY;  // the time of day
  int hud = 1;           // numbers over the picture. 0 = only what the bike itself shows
  int rays = 1;          // ray traced light, when the graphics card can do it
  int bike = 0, suspension = 1, gearing = 1, power = 1;
  KeyMap keys;
};

// charger 1 = supercharger whine, 0 = none. pipes: their length, longer = deeper.
// open: 1 = a race exhaust without a silencer. camAt: rpm where the valves open further, 0 = never.
// fires: when each cylinder fires, in parts of a cycle. Uneven = a growl.
struct Voice {
  double charger = 1, pipes = 1, fires[4] = {0, 0.25, 0.5, 0.75};
  double open = 0, camAt = 0;
};

struct BikeChoice {
  const char* id;  // the name in the saved options. Never change it
  const char* name;
  void (*change)(Config&);
  unsigned paint;
  Voice voice;
  int body = 0;          // its shape: 0 = Ninja H2R, 1 = S 1000 RR, 2 = a cruiser (bodies.cpp)
  float mirror = 0.35f;  // how much the paint looks like metal
  unsigned frame = 0x202327;
  bool slick = false;   // race tyres without grooves
  bool carbon = false;  // the bodywork shows its carbon fibre under clear lacquer
};
int bikeCount();
const BikeChoice& bikeAt(int place);
const BikeChoice& chosenBike(const Options& options);

Config makeConfig(const Options& options);  // the bike, its set-up and the road
Config rideConfig(const Options& options);  // the same with crashes and steering help

struct Measured {
  double power = 0, to100 = 0, top = 0;
};  // hp, s, km/h
Measured measure(Options options);
