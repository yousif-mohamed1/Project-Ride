// The motorcycle and its rider: the rider is models/rider.blend, moving like the real thing.
#pragma once

#include "world/bodies.hpp"
#include "world/dash.hpp"
#include "world/rider.hpp"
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
  // Loose, as a body without strength. at: the road under him. kind: how he fell. rail: m from the middle of the road.
  void fallenRider(Move at, const Falling& rider, double kind, float rail, float dt);
  void draw(Graphics& g, bool braking, bool fromHelmet, bool alone = false) const;

  // For the traffic: become a copy of this bike with another shape. It shares everything on the graphics card.
  void ride(const Motorcycle& like, int shape);
  struct OtherLooks {
    int paint, front, tail;
  };
  using Put = std::function<void(int shape, int look, const Move& at, Color color)>;
  // Gives every piece of one other rider to put. at: where it is on the road.
  void other(const Move& at, float lean, float speed, double travelled, Color paint, Color suit, Color helmet,
             OtherLooks looks, const Put& put);
  // The same for a bike without a rider that stands still, with its screen.
  void parked(const Move& at, Color paint, const OtherLooks& looks, const Put& put);
  bool seeThrough(int look) const { return look == looks[GLASS]; }

  Move root;  // on the road, between the wheels
  float yaw = 0;
  Move contact(int wheel) const;  // where a tyre touches the road
  Vec head;                       // the rider's, compared with the body
  // How far the brakes and quick turns moved his head, compared with the bike.
  Vec shaken() const { return {1.4f * sitting.sway, -0.3f * sitting.nod, -0.4f * sitting.nod}; }
  float nodding() const { return sitting.neck; }
  float gaze() const { return sitting.gaze; }  // radians he looks to the right
  const Pose& pose() const { return model->pose; }
  Vec upright() const;  // where his head is when nothing moves it
  Move body() const { return root * frame * bodyMove; }

 private:
  struct Piece {
    Part part;
    int look;
    int shape;
    Finish finish;  // FINISHES: nothing special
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
  enum RiderPart {
    TORSO,
    HELMET,
    UPPER_ARM,
    FOREARM = 4,
    GLOVE = 6,
    THIGH = 8,
    SHIN = 10,
    BOOT_LEG = 12,
    BOOT = 14,
    RIDER_PARTS = 16
  };  // where there are two: first the left one, then the right one
  // What other riders have in their own colour.
  enum Cloth { AS_IT_IS, SUIT, STRIPE, SHELL, BAND };
  struct Worn {
    int shape, look;
    Cloth cloth;
  };
  int colored = 0, stripe = 0, pale = 0;  // colored: the cloth of other riders. stripe, pale: on our own suit
  std::vector<Worn> worn[RIDER_PARTS];
  struct Half {
    Vec shoulder, elbow, wrist, hip, knee, ankle;
    Move glove, boot;
  } sides[2];
  Vec hips, chest, across;         // across: to his right
  Move headMove, person;           // person: the whole rider
  float legOut = 0, footDown = 0;  // 0..1: left leg off the peg under braking, right foot on the ground
  bool thrown = false;
  SeatedBody sitting;
  LooseBody loose;
  Move seated;  // the bike he last sat on, in the picture
  Vec road;     // the road under it
  void sit(const View& view, float dt);
  void bare(Color paint, const OtherLooks& looks, const Put& put, bool glass) const;
  void drawRider(Graphics& g, bool fromHelmet) const;
  void dress(const std::function<void(int part, const Move& at)>& put) const;  // where every part of him is

  // A ribbon on the key. The wind pulls at it, and every bump throws it up.
  static const int KNOTS = 10;
  Vec ribbon[KNOTS], ribbonBefore[KNOTS];
  int ribbonLook = 0, ring = 0;
  float wind = 0, late = 0;  // s of its own time, and what is left of the last frame
  double fallRate = 0;       // m/s the body went up in the last frame
  void flutter(const View& view, float dt);
  void drawRibbon(Graphics& g, const Move& at) const;
};
