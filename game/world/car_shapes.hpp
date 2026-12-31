// The shapes of the traffic, built in code: four cars, a van and a truck. None of them is a real model.
#pragma once

#include "render/shapes.hpp"

struct CarShape {
  Shape paint, dark, glass, pale, front, tail;  // front, tail: their lights
  Shape rim, fastRim;                           // of a wheel on the right. fast: its spokes are only a blur
  std::vector<float> axles;                     // m in front of the middle
  float track = 0.8f, wheel = 0.33f;            // m from the middle to the wheels, and their radius
  float signals = 0.8f, tailY = 0.8f, tailZ = 2.2f, frontY = 0.6f, half = 2.25f;
};
enum CarStyle { SALOON, HATCHBACK, OFF_ROADER, COUPE, CAR_STYLES };
CarShape carShape(CarStyle style);
CarShape vanShape();
CarShape truckShape();

// A motorcycle and its rider from far away, where nobody can count the bolts.
struct FarBike {
  Shape paint, dark, rider, front, tail;
};
FarBike farBike();
