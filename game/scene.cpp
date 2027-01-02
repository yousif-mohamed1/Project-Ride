// One picture of the game: the ride or the garage, with its lights, the menu and the dashboard.
#include "game.hpp"

#include <algorithm>
#include <cmath>

static const float DRY_FOG = 0.0042f;  // how much of the view the fog takes per metre
static const float WET_FOG = 0.0062f;
static const float DAY_FOG = 0.0030f, WET_DAY_FOG = 0.0038f;
static const float SHUTTER = 1.0f / 60;  // seconds the imaginary shutter stays open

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
  garage.draw(graphics, bike);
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
  const bool day = options.night != AT_NIGHT, dusk = options.night == DUSK;
  highway.draw(g, options.wet, day, dusk, view.distance, airTime);
  if (day) countryside.draw(g, highway, view.distance, options.night, speed, float(std::fmod(airTime, 3600)));
  cars.draw(g, view, highway, day && !dusk, dt);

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
    if (highway.place(at, c.rider.distance, c.rider.x))
      bike.fallenRider(at, c.rider, c.kind, float(ride.cfg.railDistance) + 0.3f, dt);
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
  const bool tunnel = inTunnel(view.distance);
  if (options.wet && !tunnel) drops.drawRain(g, views.camera.place.at, vx, vz, dt);
  drops.drawSparks(g, vx, vz, dt);

  const bool evening = options.night == EVENING;  // the last hour of sun: low, golden light
  const bool sunny = day && !dusk && options.night != GLOOMY && !options.wet;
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
  if (day) {  // all light comes from the clouds
    s.fog = {0.60f, 0.655f, 0.715f};
    s.fogDensity = options.wet ? WET_DAY_FOG : DAY_FOG;
    s.sky = {1.62f, 1.80f, 2.02f};
    s.ground = {0.40f, 0.45f, 0.42f};
    s.day = 1;
    s.mood = options.night == GLOOMY ? 1.0f : dusk ? 2.0f : evening ? 3.0f : 0.0f;
    if (sunny) {
      s.sky = {1.20f, 1.42f, 1.72f};
      s.ground = {0.42f, 0.44f, 0.36f};
    }
  }
  if (evening) {
    s.fog = {1.06f, 0.80f, 0.56f};
    s.fogDensity = options.wet ? 0.0042f : 0.0033f;
    s.sky = {1.72f, 1.56f, 1.50f};
    s.ground = {0.74f, 0.58f, 0.42f};
  }
  if (dusk) {  // the sun is gone, and mist comes out of the fields
    s.fog = {0.13f, 0.215f, 0.31f};
    s.fogDensity = options.wet ? 0.0046f : 0.0036f;
    s.sky = {0.27f, 0.42f, 0.62f};
    s.ground = {0.05f, 0.07f, 0.075f};
  }
  // Little daylight gets into the tunnel, and no fog.
  const double in = std::min(std::fmod(view.distance, lapLength()) - TUNNEL_START,
                             TUNNEL_END - std::fmod(view.distance, lapLength()));
  const float dark = smooth(-5, 30, float(in));
  s.sky = s.sky * (1 - 0.8f * dark);
  s.ground = s.ground * (1 - 0.8f * dark);
  s.fogDensity *= 1 - 0.7f * dark;
  s.rain = options.wet ? 1.0f : 0.0f;
  s.lens = options.camera == HELMET && !view.down && walkAround < 0 ? 1.0f : 0.0f;
  s.time = airTime;
  s.compass = float(std::remainder(roadHeading(view.distance), 6.283185307));
  s.glare = feel::glare;
  s.blur = normalize({std::sin(heading), float(roadSlope(view.distance)), -std::cos(heading)}) *
           (speed * SHUTTER * feel::motionBlur);
  // The mirrored lamps go over us from front to back as we ride, once for every real lamp.
  s.mirrorTurn = day ? 0 : 6.2831853f * float(std::fmod(view.distance / Highway::LAMP_GAP, 1.0));
  s.night = day ? greyDay.sharp : night.sharp;
  s.softNight = day ? greyDay.soft : night.soft;
  // With rays every lamp is a real light. Without them only the three nearest, and the headlight.
  highway.lamps(s, g.rays ? 14 : 3, day);
  if (sunny && dark < 1) {  // it stays where it is in the sky while the road turns
    Lamp sun;
    const Vec way = evening ? Vec{-0.48f, 0.20f, -0.854f} : Vec{0.50f, 0.58f, -0.64f};  // as in sunWay(), shaders.hlsl
    const float c = std::cos(s.compass), n = std::sin(s.compass), away = 4000;
    sun.at = s.camera.place.at + normalize({c * way.x + n * way.z, way.y, c * way.z - n * way.x}) * away;
    sun.range = 1e6f;
    sun.decay = 0;
    sun.color =
        (evening ? Color{6.2f, 3.55f, 1.75f} : Color{4.6f, 3.9f, 3.0f}) * ((g.rays ? 1.0f : 0.55f) * (1 - dark));
    sun.size = 0.011f * away;
    s.add(sun);
  }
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
  if (dusk) {  // softer against the last light of the day
    headlight.color = light(0xfff0d8) * (g.rays ? 230.0f : 150.0f);
    headlight.wide = std::cos(0.62f);
    headlight.narrow = std::cos(0.05f);
  } else if (day) {
    headlight.color = headlight.color * 0.1f;  // hardly seen in daylight
  }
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
  if (!menu.open && walkAround < 0 && options.hud) drawDashboard(screen, ride, options, muted);
  finish(s, real, save);
}
