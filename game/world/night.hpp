// What shiny things mirror: a dim sky, and one row of warm lamps.
#pragma once

#include "render/graphics.hpp"

struct Night { int sharp = 0, soft = 0; };      // soft: all light that falls on a side, for dull things
Night buildNight(Graphics& g);
