#include "world/garage.hpp"

#include "render/models.hpp"
#include "render/surfaces.hpp"
#include "world/motorcycle.hpp"

static const float HIGH = 3.4f, STAGE = 0.34f;  // m: the ceiling, and the stage for the other bikes. As in showroom.py

void Garage::build(Graphics& g) {
  const Model room = loadModel("showroom");
  std::vector<int> looks;
  for (const auto& m : room.materials) {
    looks.push_back(addMaterial(g, m));
    Look& l = g.looks[size_t(looks.back())];
    l.fog = 0;
    l.mirror = std::min(l.mirror, 0.2f);
  }
  for (const auto& p : room.pieces) things.push_back({g.addShape(p.shape), looks[size_t(p.material)], {Copy{}}});
  const auto shining = [&](unsigned color, float strength) {
    Look l;
    l.plain = 1;
    l.color = light(color) * strength;
    l.fog = 0;
    return g.addLook(l);
  };
  Look lacquer;
  lacquer.roughness = 0.3f;
  lacquer.metalness = 0.3f;
  lacquer.coat = 1;
  lacquer.mirror = 0.3f;
  lacquer.fog = 0;
  paint = g.addLook(lacquer);
  front = shining(0xeaf2ff, 5);
  tail = shining(0x400000, 1);
}

// The other bikes on the stage. They never move, so this is worked out once.
void Garage::park(const Motorcycle& like) {
  struct Place {
    float x, z, turn;
    int body;
    Color paint;
  };
  static const Place PLACES[] = {{-5.75f, 0.1f, -2.0f, 1, light(0xa80d12)},
                                 {-5.75f, 2.9f, -2.1f, 0, light(0x1f9a2c)},
                                 {-2.55f, 5.85f, -2.7f, 1, light(0xd8dce2)},
                                 {0.75f, 5.85f, -3.0f, 1, light(0x0f2fb4)},
                                 {5.55f, 5.80f, 2.75f, 2, light(0x7a1c10)}};
  for (const Place& p : PLACES) {
    Motorcycle bike;
    bike.ride(like, p.body);
    bike.parked(moveTo({p.x, STAGE, p.z}) * turnY(p.turn), p.paint, {paint, front, tail},
                [&](int shape, int look, const Move& at, Color color) {
                  bikes.push_back({shape, look, {Copy(at, color)}, like.seeThrough(look)});
                });
  }
}

void Garage::draw(Graphics& g, const Motorcycle& like) {
  if (bikes.empty()) park(like);
  for (const auto* all : {&things, &bikes})
    for (const Thing& t : *all) g.draw(Layer::World, t.glass ? Blend::Glass : Blend::Solid, t.shape, t.look, t.copies);
}

void Garage::look(Scenery& s, float time, float turned) const {
  // The bike stands on the right, because the menu is on the left.
  const float around = 2.2f + 0.3f * std::sin(0.13f * time) + turned, far = 3.7f;
  const Vec bike = {0, 0.56f, 0.02f},
            from = {std::sin(around) * far, 1.15f + 0.12f * std::sin(0.09f * time), std::cos(around) * far};
  const Vec right = normalize(cross({0, 1, 0}, from - bike));
  const Vec aim = bike - right * 0.66f, at = from - right * 0.3f, back = normalize(at - aim),
            across = normalize(cross({0, 1, 0}, back));
  s.camera.place = {across, cross(back, across), back, at};
  s.camera.angle = 36;
  s.fog = {0, 0, 0};
  s.overhead = {0, 0, 0};
  s.fogDensity = 0;
  s.sky = light(0x8f97a8) * 0.42f;
  s.ground = light(0x6a6864) * 0.22f;
  s.glare = 0.35f;
  // A few big lamps do the work of all the lines of light, because every lamp costs rays.
  struct Light {
    Vec at;
    Color color;
    float size;
  };
  static const Light LIGHTS[] = {{{2.3f, HIGH - 0.3f, -2.2f}, light(0xeef4ff) * 34, 0.45f},
                                 {{-2.4f, HIGH - 0.3f, 0.6f}, light(0xffdcb4) * 26, 0.45f},
                                 {{0.6f, HIGH - 0.3f, 3.6f}, light(0xfff0dc) * 26, 0.40f},
                                 {{-4.2f, HIGH - 0.3f, 3.4f}, light(0xeef4ff) * 18, 0.40f}};
  for (const Light& l : LIGHTS) {
    Lamp lamp;
    lamp.at = l.at;
    lamp.range = 14;
    lamp.size = l.size;
    lamp.color = l.color;
    s.add(lamp);
  }
}
