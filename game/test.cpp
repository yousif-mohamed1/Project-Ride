// Rides by itself without showing a window, and writes pictures, so we can check the game.
// Use: ProjectRide.exe --picture picture.png name=number ...   for example: distance=500 speed=60 camera=1 wet=1
// night=1 seed=7: other traffic. The same seed gives the same picture. away=1: another window comes to the front, which
// pauses the ride. calm=1 logs how many pictures the menu draws in 2 seconds. It also writes picture.png.log, the log
// of this run. frames=600 also measures how long each picture takes.
#include "game.hpp"
#include "log.hpp"

#include <chrono>
#include <cstdio>

int testRide(Game& game, const wchar_t* picture, int count, wchar_t** words) {
  // number("speed", 50): what stands after speed= on the command line, or 50.
  const auto number = [&](const wchar_t* name, double usual) {
    const std::wstring start = std::wstring(name) + L"=";
    for (int i = 3; i < count; i++)
      if (!std::wstring(words[i]).compare(0, start.size(), start)) return _wtof(words[i] + start.size());
    return usual;
  };
  game.seed = number(L"seed", 1);
  Options& o = game.options;
  o.camera = int(number(L"camera", 0));
  o.wet = int(number(L"wet", 0));
  o.night = int(number(L"night", 0));
  o.traffic = int(number(L"traffic", 0));
  o.bike = int(number(L"bike", 0));
  o.steering = int(number(L"steering", BOTH));
  o.assist = 2;
  game.graphics.resize(int(number(L"width", 1280)), int(number(L"height", 720)));
  if (const double around = number(L"around", -1); around >= 0) {
    game.walkAround = float(around / 57.3);
    game.walkFar = float(number(L"far", 3.2));
    game.walkHigh = float(number(L"high", 0.9));
  }
  game.alone = number(L"alone", 0) > 0;
  o.rays = int(number(L"rays", 1));
  game.screen.resize(game.graphics);
  game.ride.restart(o, game.seed);
  Bike& bike = game.ride.bike;
  const double wanted = number(L"speed", 0) / 3.6;
  bike.distance = number(L"distance", 0);
  bike.x = number(L"x", 1.8);
  bike.speed = wanted;
  bike.lean = bike.riderLean = number(L"lean", 0) / 57.3;
  bike.gear = std::min(6.0, 1 + std::floor(wanted / 14));
  const Ground ground = groundUnder(bike.distance, 1.455, bike.x);
  bike.bodyFront = bike.wheelFront = bike.roadFront = ground.front;
  bike.bodyRear = bike.wheelRear = bike.roadRear = ground.rear;
  o.traffic = int(number(L"traffic", 0));
  game.applyOptions();
  game.ride.fillRoad(o, game.seed);
  game.menu.open = number(L"menu", 0) > 0;
  game.menu.started = number(L"menu", 0) > 1;
  if (number(L"away", 0) > 0) {  // the player looks at another window: the ride must pause
    game.menu.started = true;
    SendMessageW(game.window, WM_KILLFOCUS, 0, 0);
  }
  game.menu.show(Menu::Page(int(number(L"page", 0))));  // 1 = garage, 2 = settings
  game.menu.hasPad = number(L"pad", 0) > 0;
  game.turned = float(number(L"turned", 0) / 57.3);

  game.airTime = number(L"time", 0);  // s, for the clouds and the rain

  Controls& c = game.ride.controls;
  c.on = true;
  c.steering = o.steering;
  const auto ride = [&](double seconds) {
    for (double t = 0; t < seconds; t += STEP) {
      c.held[KEY_W] =
          number(L"gas", 0) > 0 || (bike.speed < wanted && number(L"brake", 0) == 0 && number(L"coast", 0) == 0);
      c.held[KEY_S] = number(L"brake", 0) > 0;
      c.held[KEY_A] = number(L"steer", 0) < 0;
      c.held[KEY_D] = number(L"steer", 0) > 0;
      game.ride.step();
    }
  };
  const double seconds = number(L"seconds", 1);
  for (double t = 0; t < seconds; t += 1.0 / 60) {
    ride(1.0 / 60);
    if (t > seconds - 1.5) game.picture(1, 1.0f / 60);
  }
  if (const double kind = number(L"fall", 0); kind > 0) {
    bike.speed = std::max(bike.speed, 1.0);
    bike.fallen = kind;
    for (double t = 0; t < number(L"after", 0.6); t += 1.0 / 60) {
      ride(1.0 / 60);
      game.picture(1, 1.0f / 60);
    }
  }
  // The card stops in the middle of the ride. 1 = the next picture must notice, 2 = a new size of the window, 3 = a
  // picture for a file. After that nothing may crash.
  if (const double lose = number(L"lose", 0); lose > 0) {
    game.graphics.loseCard();
    std::vector<unsigned char> none;
    if (lose == 1) game.picture(1, 1.0f / 60);
    if (lose == 2) game.graphics.resize(900, 600);
    if (lose == 3) game.picture(1, 1.0f / 60, &none);
    const bool noticed = game.graphics.lost();
    game.graphics.resize(910, 610);
    game.screen.resize(game.graphics);
    game.picture(1, 1.0f / 60, &none);
    game.graphics.close();
    return noticed && none.empty() ? 0 : 1;
  }
  std::vector<unsigned char> pixels;
  if (const double part = number(L"loading", 0); part > 0) {
    drawLoading(game.screen, float(part), "Building the bikes");
    game.screen.show(game.graphics);
    game.graphics.show({}, &pixels);
  } else
    game.picture(1, 1.0f / 60, &pixels);
  const bool good = savePicture(picture, game.graphics.width, game.graphics.height, pixels);

  if (const int frames = int(number(L"frames", 0)); frames > 0) {
    float card = 0;
    const auto start = std::chrono::steady_clock::now();
    double steps = 0;
    for (int i = 0; i < frames; i++) {
      const auto before = std::chrono::steady_clock::now();
      ride(1.0 / 60);
      steps += std::chrono::duration<double>(std::chrono::steady_clock::now() - before).count();
      game.picture(1, 1.0f / 60);
      card += game.graphics.graphicsTime;
    }
    const double all = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (FILE* file = _wfopen((std::wstring(picture) + L".txt").c_str(), L"w")) {
      fprintf(file, "%d x %d: %.2f ms a picture, graphics card %.2f ms, physics %.3f ms\n", game.graphics.width,
              game.graphics.height, all / frames * 1000, card / float(frames), steps / frames * 1000);
      fclose(file);
    }
  }
  if (number(L"calm", 0) > 0) {  // the real loop, as in the menu
    int drawn = 0;
    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(2)) {
      MSG message;
      while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
      if (game.resting()) continue;
      game.last = std::chrono::steady_clock::now();
      game.picture(1, 1.0f / 60);
      drawn++;
    }
    logLine("Menu: %d pictures in 2 seconds", drawn);
  }
  game.graphics.close();
  return good ? 0 : 1;
}
