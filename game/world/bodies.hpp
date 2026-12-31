// The shapes of the two real bikes, built from measurements: the makers' own sizes, and side photos with the
// wheelbase as the ruler. No names or logos on them.
#pragma once

#include "render/shapes.hpp"

// What a piece is fixed to.
enum Part { BODY, STEERING, FORK, SWINGARM, FRONT_WHEEL, REAR_WHEEL };
enum Finish {
  PAINT,
  FRAME,
  DARK,
  CARBON,
  METAL,
  STEEL,
  PIPE,
  GOLD,
  RUBBER,
  TREAD,
  SPOKES,
  GLASS,
  TAIL,
  LAMP,
  SILVER,
  RED,
  MIRROR,
  FINISHES
};

// How the rider sits on it. The numbers here are for a superbike.
struct Pose {
  Vec grip = {0.3f, -0.085f, 0.07f},
      along = {0.125f, -0.014f, 0.045f};  // the right hand, and which way its grip points
  Vec hips = {0, 0.98f, 0.34f}, foot = {0.2f, 0.475f, 0.36f};
  float bent = 1;      // how far the back leans forward: 0 = straight up
  float down = 0.34f;  // the camera on the helmet looks this steeply down
  bool ribbon = true;  // hangs from the key
  bool phone = false;  // on the bars, and it shows the way
  Move screen;         // of that phone, compared with the bars
};

struct Body {
  struct Piece {
    Part part;
    Finish finish;
    Shape shape;
  };
  std::vector<Piece> pieces;  // one for each part and finish
  float wheels[2];            // m, radius of the front and the back wheel
  Pose pose;
  Move dash;  // the middle of the dashboard. It looks at the rider
};
Body ninjaH2R();
Body s1000RR();
Body cruiser();  // not a real one: a long, low V-twin with its dial on the tank

inline const Vec STEER_AXIS = {0, 0.98f, -0.5f};
inline const float FORK_ANGLE = 0.36f;      // radians the fork leans back
inline const float SWINGARM_FRONT = 0.13f;  // where the swingarm turns, behind the middle of the bike
inline const float SWINGARM_UP = 0.43f;
inline const float HALF_WHEELBASE = 0.7275f;
inline const float TYRE_ROUND[2] = {
    0.0605f, 0.0955f};  // m, how round the front and the back tyre are (Sharp 2004: 0.06 and 0.095)
inline const float PHONE_WIDE = 0.071f, PHONE_HIGH = 0.146f;
inline const float DASH_WIDE = 0.15f, DASH_HIGH = 0.08f;  // m, about the 6.5 inch screen of the BMW
