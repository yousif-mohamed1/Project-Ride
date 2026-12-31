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

struct Body {
  struct Piece {
    Part part;
    Finish finish;
    Shape shape;
  };
  std::vector<Piece> pieces;  // one for each part and finish
  float wheels[2];            // m, radius of the front and the back wheel
  Move dash;                  // the middle of the dashboard. It looks at the rider
};
Body ninjaH2R();
Body s1000RR();

inline const Vec STEER_AXIS = {0, 0.98f, -0.5f};
inline const float FORK_ANGLE = 0.36f;      // radians the fork leans back
inline const float SWINGARM_FRONT = 0.13f;  // where the swingarm turns, behind the middle of the bike
inline const float SWINGARM_UP = 0.43f;
inline const float HALF_WHEELBASE = 0.7275f;
inline const float TYRE_ROUND[2] = {
    0.0605f, 0.0955f};  // m, how round the front and the back tyre are (Sharp 2004: 0.06 and 0.095)
inline const float DASH_WIDE = 0.15f, DASH_HIGH = 0.08f;  // m, about the 6.5 inch screen of the BMW
