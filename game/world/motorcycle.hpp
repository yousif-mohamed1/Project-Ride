// The motorcycle and its rider: the rider is models/rider.blend, moving like the real thing.
#pragma once

#include "world/bodies.hpp"
#include "world/dash.hpp"
#include "world/rider.hpp"
#include "render/graphics.hpp"
#include "play/ride.hpp"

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

  Move root;  // on the road, between the wheels
  float yaw = 0;
  Move contact(int wheel) const;  // where a tyre touches the road
  Vec head;                       // the rider's, compared with the body
  // How far bumps, the brakes and quick turns moved his head, compared with the bike.
  Vec shaken() const { return {1.4f * sitting.sway, sitting.up - 0.3f * sitting.nod, -0.4f * sitting.nod}; }
  float nodding() const { return sitting.neck; }
  float gaze() const { return sitting.gaze; }  // radians he looks to the right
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
  struct Worn {
    int shape, look;
  };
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
  void drawRider(Graphics& g, bool fromHelmet) const;
};
