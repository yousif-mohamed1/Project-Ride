// The window and the game loop: keys -> physics -> picture and sound.
#include "arguments.hpp"
#include "game.hpp"
#include "log.hpp"
#include "version.hpp"
#include "pace.hpp"

#include <shellapi.h>
#include <windowsx.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <random>

static const float DRY_FOG = 0.0042f;  // how much of the view the fog takes per metre
static const float WET_FOG = 0.0062f;
static const double LAMP_GAP = 40;       // m between two street lamps
static const float SHUTTER = 1.0f / 60;  // seconds the imaginary shutter stays open

// What there is to do before the menu can open, and the ms it takes on a normal PC.
#define STEP_COSTS                                                                                   \
  {"Building the road", 180}, {"Painting tyres and dials", 60}, {"Building the Ninja H2R", 110},     \
      {"Building the S 1000 RR", 110}, {"Building the garage", 25}, {"Painting the night sky", 115}, \
      {"Handing it all to the graphics card", 100}, {"Tuning the engine sound", 10}, {"Test riding your bike", 55}

static Game* game = nullptr;

// Builds everything. done: called after each piece of work, with the seconds this kind of piece usually takes, so the
// bar on the screen moves as fast as the work really does.
void Game::build() {
  startPictures();
  screen.build(graphics);
  static const struct {
    const char* name;
    float cost;
  } STEPS[] = {STEP_COSTS};
  float all = 0, done = 0;
  for (const auto& s : STEPS) all += s.cost;
  size_t step = 0;
  const auto show = [&] {
    if (hidden) return;
    MSG message;  // Windows must see that we are alive
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
      if (message.message == WM_QUIT) ExitProcess(0);
      DispatchMessageW(&message);
    }
    drawLoading(screen, done / all, step < std::size(STEPS) ? STEPS[step].name : "Ready");
    screen.show(graphics);
    graphics.show({});
  };
  const auto work = [&](const std::function<void()>& piece) {
    show();
    piece();
    done += STEPS[step++].cost;
  };

  work([&] { highway.build(graphics, makeConfig({})); });
  work([&] { bike.build(graphics); });
  work([&] { bike.addModel(graphics, ninjaH2R()); });
  work([&] { bike.addModel(graphics, s1000RR()); });
  work([&] {
    cars.build(graphics);
    drops.build(graphics);
    garage.build(graphics);
  });
  work([&] {
    // The dark patch where the bike keeps the light off the road.
    const Picture soft = softSpot(64, 2, 0.5f, 0.5f);
    Look look;
    look.plain = 1;
    look.fog = 0;
    look.picture = graphics.addPicture(soft.width, soft.height, soft.pixels.data(), false);
    shadowLook = graphics.addLook(look);
    shadowShape = graphics.addShape(floorPlane(0.95f, 2.5f));
    touchShape = graphics.addShape(floorPlane(0.3f, 0.62f));
    night = buildNight(graphics);
  });
  work([&] { graphics.load(); });
  work([&] { menu.hasRecording = !hidden && sound.open(); });
  work([&] {
    menu.options = &options;
    menu.canTrace = graphics.canTrace;
    menu.onChange = [this] { applyOptions(); };
    menu.onPlay = [this] {
      ride.controls.enable(true);
      holdMouse(true);
      sound.pause(false);
    };
    menu.onPause = [this] {
      ride.controls.enable(false);
      holdMouse(false);
      sound.pause(true);
    };
    menu.onRestart = [this] { ride.restart(options, nextSeed()); };
    menu.onQuit = [this] { DestroyWindow(window); };
    loaded = true;
    applyOptions();
    menu.warmUp();
  });
  show();
}

// Picks the traffic of the next ride.
double Game::nextSeed() const {
  const double next = seed > 0 ? seed : 1 + double(std::random_device{}() % 1000000);
  logLine("Traffic: seed %.0f, amount %d, bike %d, wet %d", next, options.traffic, options.bike, options.wet);
  return next;
}

// Use the choices from the menu.
void Game::applyOptions() {
  graphics.rays = graphics.canTrace && options.rays;
  if (traced != graphics.rays) {
    traced = graphics.rays;
    logLine("Ray tracing: %s", !graphics.canTrace ? "not on this card" : graphics.rays ? "on" : "off");
  }
  ride.cfg = rideConfig(options);
  ride.controls.map = options.keys;
  ride.controls.steerWith(options.steering, options.sensitivity);
  // Times belong to one bike and one set-up.
  const int garage = options.bike * 9 + options.gearing * 3 + options.power;
  if (garage != ridden) {
    ridden = garage;
    ride.forgetTimes();
  }
  const BikeChoice& chosen = chosenBike(options);
  bike.choose(graphics, chosen, ride.cfg.redlineRpm);
  if (trafficFor != options.traffic) {
    trafficFor = options.traffic;
    ride.fillRoad(options, nextSeed());
  }
  ride.changeRoad(options);
  if (hidden) return;
  sound.useBike(chosen.voice);
  sound.useRecording(options.recorded);
  sound.setVolume(options.volume / 100.0);
}

// The menu and the curtain over it, and then everything goes to the screen.
void Game::finish(const Scenery& s, float dt, std::vector<unsigned char>* save) {
  if (menu.open) menu.draw(screen, !inGarage);
  curtain = std::max(0.0f, curtain - dt / 0.6f);
  if (curtain > 0) screen.box(0, 0, screen.width, screen.height, 0, {0x05070d, curtain * curtain * (3 - 2 * curtain)});
  screen.show(graphics);
  graphics.show(s, save);
}

// The dark under the bike.
void Game::shadows(bool down) {
  Graphics& g = graphics;
  g.looks[size_t(shadowLook)].opacity = down ? 0.5f : 0.8f;
  if (!g.rays)
    g.draw(Layer::Bike, Blend::Glass, shadowShape, shadowLook,
           Copy(moveTo(bike.root.at + Vec{0, 0.02f, 0.05f}) * turnY(bike.yaw)));
  // Right under each tyre no light gets in. This is drawn sharp, because the shadow rides along with us.
  if (!down) g.draw(Layer::Bike, Blend::Glass, touchShape, shadowLook, {Copy(bike.contact(0)), Copy(bike.contact(1))});
}

// The bike in its garage, behind the start menu.
void Game::garagePicture(float dt, std::vector<unsigned char>* save) {
  View still;
  still.x = 0;
  still.bodyFront = still.bodyRear = still.wheelFront = still.wheelRear = roadHeight(0);
  still.steerAngle = -0.3;  // the bars turned a little, as a parked bike stands
  still.rpm = 0;
  still.gear = 0;
  bike.update(still, dt);
  garage.draw(graphics);
  bike.draw(graphics, false, false, true);
  shadows(false);
  Scenery s;
  garage.look(s, float(time), turned);
  s.night = night.sharp;
  s.softNight = night.soft;
  finish(s, dt, save);
}

// Draws one picture. blend: how far we are between the last two steps of the physics.
void Game::picture(double blend, float dt, std::vector<unsigned char>* save) {
  // Until the first ride, and whenever you choose another bike, we are in the garage.
  const bool garageNow = menu.open && menu.inGarage();
  if (garageNow != inGarage) {
    inGarage = garageNow;
    if (!hidden) curtain = 1;
  }
  if (inGarage) {
    garagePicture(dt, save);
    return;
  }
  Graphics& g = graphics;
  const View view = ride.view(blend);
  const float real = dt;
  if (menu.open && ride.bike.speed > 0) dt = 0;  // paused: hold the picture still
  airTime += dt;
  const float speed = float(view.speed), heading = float(view.heading);
  const float vx = std::sin(heading) * speed, vz = -std::cos(heading) * speed;
  highway.layOut(view.distance);
  highway.draw(g, options.wet, view.distance);
  cars.draw(g, view, highway, dt);

  if (view.down) {
    const Crash& c = view.crash;
    const float after = float(c.time), calm = std::exp(-3 * after);
    Move at;
    if (highway.place(at, c.bike.distance, c.bike.x)) {
      // Flipped backwards it comes down again. Over the front it turns a whole somersault.
      const float tip = c.kind == fall::BACKWARDS        ? float(view.wheelie) * calm
                        : c.kind == fall::OVER_THE_FRONT ? (6.2831853f - float(view.stoppie)) * calm
                                                         : 0;
      bike.fall(at, c.bike, 9 * dt * std::exp(-after), tip);
      if (c.bike.up < 0.05 && dt > 0)
        drops.spark(bike.root.at + Vec{0, -0.1f, 0}, float(c.bike.across), -float(c.bike.along), dt);
    }
    if (highway.place(at, c.rider.distance, c.rider.x, c.rider.up + 0.17)) {
      bike.fallenRider(at, c.rider, after,
                       std::min(1.0f, float(std::hypot(c.rider.along, c.rider.across) / 12 + c.rider.up)));
    }
  } else {
    bike.update(view, dt);
    if (view.touchingRail != 0 && dt > 0)
      drops.spark({float(view.x) + (view.x > 0 ? 0.35f : -0.35f), 0.7f, 0}, vx, vz, dt);
  }
  views.update(view, bike, options.camera, options.shakeOff ? 0 : feel::cameraShake, dt);
  if (walkAround >= 0) {  // stand next to the bike and look at it
    const Move level = moveTo(bike.root.at) * turnY(bike.yaw);
    const Vec at = level({std::sin(walkAround) * walkFar, walkHigh, std::cos(walkAround) * walkFar}),
              back = normalize(at - level({0, std::min(0.6f, walkHigh), 0}));
    const Vec right = normalize(cross({0, 1, 0}, back));
    views.camera.place = {right, cross(back, right), back, at};
    views.camera.angle = 34;
  }
  bike.draw(g, view.braking, options.camera == HELMET && !view.down, alone);
  shadows(view.down);
  if (options.wet) drops.drawRain(g, views.camera.place.at, vx, vz, dt);
  drops.drawSparks(g, vx, vz, dt);

  Scenery s;
  s.camera = views.camera;
  s.fog = light(0x1a2030);  // city glow at the horizon
  s.overhead = light(0x010208);
  s.fogDensity = options.wet ? WET_FOG : DRY_FOG;
  s.sky = light(0x8fa8d8) * 0.9f;
  s.ground = light(0x20242c) * 0.9f;
  if (g.rays) {  // the glow of the city under the clouds is what lights the shadows
    s.fog = light(0x2b2f3d);
    s.overhead = light(0x070b16);
  }
  s.rain = options.wet ? 1.0f : 0.0f;
  s.time = airTime;
  s.compass = float(std::remainder(roadHeading(view.distance), 6.283185307));
  s.glare = feel::glare;
  s.blur = normalize({std::sin(heading), float(roadSlope(view.distance)), -std::cos(heading)}) *
           (speed * SHUTTER * feel::motionBlur);
  // The mirrored lamps go over us from front to back as we ride, once for every real lamp.
  s.mirrorTurn = 6.2831853f * float(std::fmod(view.distance / LAMP_GAP, 1.0));
  s.night = night.sharp;
  s.softNight = night.soft;
  // With rays every lamp is a real light. Without them only the three nearest, and the headlight.
  highway.lamps(s, g.rays ? 14 : 3);
  Lamp headlight;
  headlight.at = bike.root({0, 1, -0.9f});
  headlight.along = normalize(bike.root.turn({0, -1, -29.1f}));
  headlight.color = light(0xe8f0ff) * (g.rays ? 1100.0f : 550.0f);
  headlight.close = g.rays ? 4 : 0;
  headlight.range = 130;
  headlight.decay = 1.7f;
  headlight.wide = std::cos(0.42f);
  headlight.narrow = std::cos(0.42f * (1 - 0.7f));
  headlight.size = 0.06f;
  s.add(headlight);
  if (g.rays) cars.lamps(s);

  if (walkAround >= 0) {  // two soft studio lamps, one on each side of the camera
    for (const float side : {-1.0f, 1.0f}) {
      Lamp studio;
      const Vec from = s.camera.place({side * 2.6f, 2.4f, 0.3f});
      studio.at = {from.x, std::max(from.y, 2.4f), from.z};
      studio.color = light(side < 0 ? 0xfff2e0 : 0xe4edff) * (side < 0 ? 95.0f : 60.0f);
      studio.range = 14;
      studio.size = 0.5f;
      s.add(studio);
    }
  }
  if (!menu.open && walkAround < 0) drawDashboard(screen, ride, options, muted);
  finish(s, real, save);
}

using Clock = std::chrono::steady_clock;

// Rests while nothing moves fast, and wakes up for the mouse and the keys. False: it is time for the next picture.
bool Game::resting() {
  const bool calm = menu.open || GetForegroundWindow() != window;
  const double rest = restBefore(calm, std::chrono::duration<double>(Clock::now() - last).count());
  if (rest <= 0) return false;
  // The normal clock of Windows is up to 16 ms late, which would make the menu jerky.
  static const HANDLE timer =
      CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER due;
  due.QuadPart = -LONGLONG(rest * 1e7) - 1;
  if (timer) SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
  MsgWaitForMultipleObjectsEx(timer ? 1 : 0, &timer, DWORD(rest * 1000) + 1, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
  return true;
}

void Game::frame() {
  static double waiting = 0;  // real time not yet simulated
  const auto now = Clock::now();
  const double dt = std::min(std::chrono::duration<double>(now - last).count(), 0.1);
  last = now;
  time += dt;
  usePad();
  if (!menu.open)
    for (waiting += dt; waiting >= STEP; waiting -= STEP) ride.step();
  picture(waiting / STEP, float(dt));
  sound.update(ride, options, time);
}

void Game::key(int key, bool down, bool again) {
  if (down && !again && key == KEY_F11) {
    fullScreen();
    return;
  }
  if (menu.open) {
    if (down) menu.key(key, GetKeyState(VK_SHIFT) < 0, again);
    return;
  }
  ride.controls.held[key] = down;
  if (!down || again) return;
  if (key == KEY_ESC) menu.pause();
  if (const int what = options.keys.actionOf(key); what >= 0) act(Action(what));
}

void Game::act(Action what) {
  switch (what) {
    case DO_GEAR_UP:
    case DO_GEAR_DOWN:
      if (!ride.down) shift(ride.bike, what == DO_GEAR_UP ? 1 : -1, ride.cfg);
      break;
    case DO_RESTART:
      if (ride.down)
        ride.getUp();
      else
        ride.restart(options, nextSeed());
      break;
    case DO_SOUND: muted = sound.toggleMute(); break;
    // These change the same choices, so the menu always shows the truth.
    case DO_CAMERA:
      options.camera = (options.camera + 1) % 3;
      menu.save();
      break;
    case DO_ROAD:
      options.wet = !options.wet;
      menu.save();
      applyOptions();
      break;
    default: break;  // only while the key is held: Controls does it
  }
}

// The controller, once for every picture.
void Game::usePad() {
  pad.update(time);
  menu.hasPad = pad.connected;
  ride.controls.pad = {};
  if (pad.lost) menu.pause();  // the battery is empty, or the cable came out
  if (GetForegroundWindow() != window) return;
  if (menu.open) {
    for (const int key : pad.menuKeys())
      if (menu.open && (key == KEY_ESC || !menu.waitsForKey())) menu.key(key, false);
    return;
  }
  ride.controls.pad = {pad.gas, pad.brake, pad.lean, pad.held(PAD_LB), pad.held(PAD_RB)};
  if (pad.pressed(PAD_A)) act(DO_GEAR_UP);
  if (pad.pressed(PAD_X)) act(DO_GEAR_DOWN);
  if (pad.pressed(PAD_Y)) act(DO_CAMERA);
  if (pad.pressed(PAD_BACK)) act(DO_RESTART);
  if (pad.pressed(PAD_START)) menu.pause();
}

// While you steer with the mouse the game keeps the pointer, so it cannot leave the window.
void Game::holdMouse(bool value) {
  value = value && options.steering != KEYBOARD;
  if (value) {
    RECT r;
    GetClientRect(window, &r);
    MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&r), 2);
    ClipCursor(&r);
  } else if (mouseHeld)
    ClipCursor(nullptr);
  if (value != mouseHeld) ShowCursor(!value);
  mouseHeld = value;
}

void Game::fullScreen() {
  static WINDOWPLACEMENT before = {sizeof(WINDOWPLACEMENT), 0, 0, {}, {}, {}};
  const LONG style = GetWindowLongW(window, GWL_STYLE);
  if (style & WS_OVERLAPPEDWINDOW) {
    MONITORINFO monitor = {sizeof(MONITORINFO), {}, {}, 0};
    GetWindowPlacement(window, &before);
    GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor);
    const RECT& r = monitor.rcMonitor;
    SetWindowLongW(window, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
    SetWindowPos(window, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top,
                 SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  } else {
    SetWindowLongW(window, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(window, &before);
    SetWindowPos(window, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  }
  if (mouseHeld) holdMouse(true);
}

static LRESULT CALLBACK onMessage(HWND window, UINT message, WPARAM w, LPARAM l) {
  if (!game) return DefWindowProcW(window, message, w, l);
  switch (message) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SIZE:
      if (w != SIZE_MINIMIZED && game->loaded) {
        game->graphics.resize(LOWORD(l), HIWORD(l));
        game->screen.resize(game->graphics);
        if (game->mouseHeld) game->holdMouse(true);
      }
      return 0;
    case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {800, 500}; return 0;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
      if (w != VK_MENU && w != VK_F10) break;  // Alt+F4 still works; Alt alone does not freeze the game
      return 0;
    case WM_KEYDOWN:
    case WM_KEYUP:
      if (game->loaded) game->key(int(l >> 16 & 0x1FF), message == WM_KEYDOWN, message == WM_KEYDOWN && (l >> 30 & 1));
      return 0;
    case WM_INPUT: {
      RAWINPUT raw;
      UINT size = sizeof raw;
      if (GetRawInputData(HRAWINPUT(l), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != UINT(-1) &&
          raw.header.dwType == RIM_TYPEMOUSE && !(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
        game->ride.controls.mouseMoved(raw.data.mouse.lLastX);
      break;
    }
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
      if (message == WM_LBUTTONDOWN) SetCapture(window);
      if (message == WM_LBUTTONUP) ReleaseCapture();
      if (game->loaded && game->menu.open) {
        const float scale = float(game->graphics.height) / game->screen.height;
        // Beside the menu you can turn the garage by dragging it.
        static int lastX = 0;
        const int x = GET_X_LPARAM(l);
        if (message == WM_MOUSEMOVE && w & MK_LBUTTON && game->menu.free && game->inGarage)
          game->turned -= float(x - lastX) / scale * 0.006f;
        lastX = x;
        game->menu.mouse(float(x) / scale, float(GET_Y_LPARAM(l)) / scale, w & MK_LBUTTON);
      }
      return 0;
    case WM_KILLFOCUS:
      game->ride.controls.release();
      game->menu.pause();
      return 0;
    default: break;
  }
  return DefWindowProcW(window, message, w, l);
}

int main() {
  int count = 0;
  wchar_t** words = CommandLineToArgvW(GetCommandLineW(), &count);
  const wchar_t* picture = pictureFile(count, words);
  const bool test = picture != nullptr;
  if (test)  // next to the picture, never in the log of the player
    openLog(std::wstring(picture) + L".log", L"");
  else
    openLog(logFolder() + L"\\log.txt", logFolder() + L"\\log.old.txt");
  logCrashes();
  logLine("Project Ride %s", GAME_VERSION);
  logWindows();
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  static Game it;
  it.hidden = test;
  if (!test) {
    it.options = loadOptions(optionsFile());
    it.pad.read = readPad;
    it.menu.onSave = [] { return saveOptions(it.options, optionsFile()); };
  }

  WNDCLASSEXW kind = {};
  kind.cbSize = sizeof kind;
  kind.lpfnWndProc = onMessage;
  kind.hInstance = GetModuleHandleW(nullptr);
  kind.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
  kind.hbrBackground = CreateSolidBrush(RGB(5, 7, 13));
  kind.hIcon = LoadIconW(kind.hInstance, MAKEINTRESOURCEW(1));
  kind.lpszClassName = L"ProjectRide";
  RegisterClassExW(&kind);
  RECT size = {0, 0, 1280, 720};
  AdjustWindowRect(&size, test ? WS_POPUP : WS_OVERLAPPEDWINDOW, FALSE);
  it.window = CreateWindowExW(0, kind.lpszClassName, L"Project Ride", test ? WS_POPUP : WS_OVERLAPPEDWINDOW,
                              CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left, size.bottom - size.top, nullptr,
                              nullptr, kind.hInstance, nullptr);
  if (!test) ShowWindow(it.window, SW_SHOWMAXIMIZED);
  RECT inside;
  GetClientRect(it.window, &inside);
  if (!it.graphics.open(it.window, inside.right, inside.bottom)) {
    logLine("Error: DirectX 12 does not work on this PC");
    if (!test)
      MessageBoxW(it.window, L"This game needs Windows 10 or newer and a graphics card with DirectX 12.",
                  L"Project Ride", MB_ICONERROR);
    return 1;
  }
  game = &it;
  it.build();
  if (test) return testRide(it, picture, count, words);

  RAWINPUTDEVICE mouse = {1, 2, 0, it.window};  // the mouse itself, without the speed set in Windows
  RegisterRawInputDevices(&mouse, 1, sizeof mouse);
  // The window may have changed its size while loading.
  GetClientRect(it.window, &inside);
  it.graphics.resize(inside.right, inside.bottom);
  it.screen.resize(it.graphics);
  it.last = Clock::now();
  for (;;) {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
      if (message.message == WM_QUIT) {
        it.holdMouse(false);
        it.sound.close();
        it.graphics.close();
        logLine("Closed by the player");
        return 0;
      }
      DispatchMessageW(&message);
    }
    if (IsIconic(it.window)) {
      it.menu.pause();
      Sleep(50);
      continue;
    }
    if (it.resting()) continue;
    it.frame();
    if (it.graphics.lost()) {
      logLine("Error: the graphics card stopped answering");
      it.holdMouse(false);
      it.sound.close();
      MessageBoxW(it.window,
                  L"The graphics card stopped answering, so the game has to close. Please start it again.\n\n"
                  L"If this keeps happening, install the newest driver for your graphics card.",
                  L"Project Ride", MB_ICONERROR);
      return 1;
    }
  }
}
