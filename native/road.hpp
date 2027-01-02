// The shape of the road, as pure maths.
// curvature = 1 / corner radius. Positive bends right, negative bends left, 0 is straight.
// "distance" is measured along the middle of the road.
#pragma once

#include "physics.hpp"

extern const double WET_REPEAT;                // the puddles repeat after this many metres
extern const double TUNNEL_START, TUNNEL_END;  // m on the lap
double lapLength();
bool inTunnel(double distance);
double roadCurvature(double distance);
double roadHeading(double distance);  // direction of the road in radians
double roadSlope(double distance);    // 0.05 climbs 5 m every 100 m
double roadHeight(double distance);   // with every hill, wave and bump
// Side wind on the bike, in newtons, positive = to the right. It is the same at the same place every time.
double gustAt(double distance, double speed);
double waterAt(double distance, double x);  // 0 = damp road, 1 = the middle of a puddle
Ground groundUnder(double distance, double wheelbase, double x = 0);
