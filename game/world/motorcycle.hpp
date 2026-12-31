// The motorcycle and its rider: simple shapes, but moving like the real thing.
#pragma once

#include "world/bodies.hpp"
#include "world/dash.hpp"
#include "render/graphics.hpp"
#include "play/ride.hpp"

#include <functional>

class Motorcycle {
 public:
  void build(Graphics& g);                       // the paint and the rider
  void addModel(Graphics& g, const Body& body);  // in the order of BikeChoice.body
  void choose(Graphics& g, const BikeChoice& choice, double redline);
  void update(const View& view, float dt);
  // Lying on its side, or tumbling. at: where it is on the road. tip: how far it is still turned over a wheel.
  void fall(Move at, const Falling& bike, float spin, float tip);
  // Limp, arms and legs loose. at: the middle of the body. loose: 0 = lying still, 1 = tumbling.
  void fallenRider(Move at, const Falling& rider, float time, float loose);
  void draw(Graphics& g, bool braking, bool fromHelmet, bool alone = false) const;

  // For the traffic: become a copy of this bike with another shape. It shares everything on the graphics card.
  void ride(Graphics& g, const Motorcycle& like, int shape);
  struct OtherLooks {
    int paint, front, tail;
  };
  using Put = std::function<void(int shape, int look, const Move& at, Color color)>;
  // Gives every piece of one other rider to put. at: where it is on the road.
  void other(const Move& at, float lean, float speed, double travelled, Color paint, Color cloth, Color helmet,
             OtherLooks looks, const Put& put);

  Move root;  // on the road, between the wheels
  float yaw = 0;
  Move contact(int wheel) const;  // where a tyre touches the road
  Vec head;                       // the rider's, compared with the body
  float lookDown() const { return model->pose.down; }
  Move body() const { return root * frame * bodyMove; }

 private:
  struct Piece {
    Part part;
    Finish finish;
    int shape;
  };
  struct Model {
    std::vector<Piece> pieces;
    float wheels[2];
    Move dash;
    Pose pose;
  };
  std::vector<Model> models;
  const Model* model = nullptr;  // the bike we ride
  int looks[FINISHES] = {};
  int treads[2][4] = {}, tread = 0, ghost = 0;  // pictures of the rubber: road and slick, each from still to fast
  Dash dash;
  DashValues shown;
  float travel = 0, clock = 0;  // m the tyres roll while the shutter is open
  Move frame, bodyMove, steering, fork, swingarm, wheels[2];

  // The rider has joints. Hands stay on the bars and feet on the pegs, while the hips, chest and
  // head move. Elbows and knees are worked out from that ("inverse kinematics").
  struct Limb {
    int tube = 0, start = 0, end = 0, look = 0;
    float flat = 1;
    Vec from, to;
  };
  Limb limb(Graphics& g, int look, float startSize, float endSize, float flat = 1);
  struct Half {
    Limb upperArm, foreArm, thigh, shin;
    Move boot, hand;
    int glove = 0;
  } sides[2];
  Limb torso;
  Move hump, headMove, person;  // person: the whole rider
  int humpShape = 0, shell = 0, visor = 0, bootShape = 0, suit = 0, red = 0, black = 0, white = 0, sleeve = 0,
      leather = 0;
  float legOut = 0, footDown = 0;  // 0..1: left leg off the peg under braking, right foot on the ground
  bool thrown = false;
  void sit(const View& view, float dt);
  int cloth = 0;  // of other riders. Each has its own colour

  // A ribbon on the key. The wind pulls at it, and every bump throws it up.
  static const int KNOTS = 10;
  Vec ribbon[KNOTS], ribbonBefore[KNOTS];
  int ribbonLook = 0, ring = 0;
  float wind = 0, late = 0;  // s of its own time, and what is left of the last frame
  double fallRate = 0;       // m/s the body went up in the last frame
  void flutter(const View& view, float dt);
  void drawRibbon(Graphics& g, const Move& at) const;
};
