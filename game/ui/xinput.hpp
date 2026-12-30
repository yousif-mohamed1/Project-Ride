// Reads a game controller with XInput, which is part of Windows.
#pragma once

#include "play/pad.hpp"

bool readPad(int place, PadState& state);  // false: nothing there, or this Windows has no XInput
