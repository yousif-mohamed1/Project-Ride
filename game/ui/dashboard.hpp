// Speed, gear, lean and the rest on the screen while you ride.
#pragma once

#include "play/ride.hpp"
#include "ui/screen.hpp"

void drawDashboard(Screen& s, const Ride& ride, const Options& options, bool muted);
