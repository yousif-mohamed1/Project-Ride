// All the numbers you can play with. Change one and start play.bat again.
// Units: metres, kilograms, seconds, newtons (N), newton-metres (Nm).
#include "play/settings.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>

static Table table(std::initializer_list<std::initializer_list<double>> points) {
  Table t;
  for (const auto& point : points) {
    t.points[int(t.count)][0] = point.begin()[0];
    t.points[int(t.count++)][1] = point.begin()[1];
  }
  return t;
}
static void setGears(Config& c, std::initializer_list<double> gears) {
  std::fill(c.gears, c.gears + 8, 0);
  std::copy(gears.begin(), gears.end(), c.gears);
  c.gearCount = double(gears.size());
}

static Config normalBike() {
  Config c;
  // Body
  c.mass = 275;         // bike + rider
  c.wheelbase = 1.455;  // distance between the two wheel contact points. The real H2
  c.cgHeight = 0.62;    // height of the centre of gravity (higher = wheelies more)
  c.cgToRear = 0.78;    // centre of gravity to rear wheel (smaller = wheelies more)
  c.wheelRadius = 0.325;

  // Air and road
  c.airDensity = 1.2;
  c.dragArea = 0.31;     // drag coefficient x frontal area, rider tucked in. Superbikes: 0.30 to 0.35 (Cossalter)
  c.sitUpDrag = 0.153;   // more when the rider sits up to brake, like a parachute (Warwick 2023, in a wind tunnel)
  c.liftArea = 0.03;     // the air also lifts the front. Most: 0.06 to 0.12 (Cossalter), but the H2 has small wings
  c.windHeight = 0.05;   // m above the weight where the wind pushes: at high speed the front gets light
  c.tyrePressure = 2.7;  // bar. Softer tyres roll harder, most of all at high speed

  // Engine: [rpm, torque at full throttle]. Values in between are interpolated.
  // The peak is about 260 hp. The real Ninja H2 has 231, but this is how hard the H2 in RIDE 5 pulls
  // from 100 to 311 km/h, measured from its dashboard. For the real one, divide everything by 1.14.
  c.torqueCurve = table({{1000, 58},
                         {2000, 77},
                         {4000, 100},
                         {6000, 116},
                         {8000, 130},
                         {10000, 142},
                         {11000, 145},
                         {12000, 142},
                         {13000, 139},
                         {13500, 137},
                         {14500, 121}});
  c.idleRpm = 1300;
  c.redlineRpm = 14500;
  c.launchRpm = 7500;           // rpm held by slipping the clutch when starting in 1st gear
  c.engineBrakeAtRedline = 23;  // Nm with the throttle closed. A CBR600RR measured 21. With the wind it fits RIDE 5
  c.overRevBrake = 60;          // extra Nm when a low gear forces the engine past the redline

  c.ramAir = 0.1;  // extra power at 300 km/h, from the wind pushed into the engine (0.1 = 10%)

  // Clutch and free revving, measured on the Ninja H2 video
  c.revUp = 32000;         // rpm per second on full gas with the clutch in
  c.revDown = 0.95;        // how quickly the revs fall back (bigger = faster)
  c.limiterDrop = 500;     // rpm lost each time the rev limiter cuts the engine
  c.clutchBite = 12000;    // rpm per second the engine and wheel come together
  c.engineInertia = 0.02;  // kg m^2 of spinning engine parts

  // Gearbox: a bigger ratio = more pull, less speed. Shifting at 14,000 rpm gives the
  // speeds read from the RIDE 5 dashboard: 129, 168, 206, 244 and 279 km/h.
  setGears(c, {2.6, 1.996, 1.628, 1.375, 1.202, 1.03});
  c.primaryRatio = 1.634;
  c.finalRatio = 3.128;
  c.drivetrainEfficiency = 0.96;  // chain and gears; the tyre's own loss comes from its slip
  c.shiftTime = 0.08;             // engine cut during a shift

  // Brakes
  c.maxBrakeForce =
      2600;  // N at full squeeze. A real H2 stops from 100 km/h in about 40 m (Motorrad: 9.6 m/s^2 at best)

  // Suspension
  c.springRate = 12.5;     // how quickly the springs push back (bigger = harder)
  c.springDamping = 0.55;  // 0 = bounces forever, 1 = no bounce at all
  c.wheelDrop = 0.04;      // m each wheel can hang down when the bike is in the air
  c.squatRatio = 0.95;     // how the chain works against the squat: 1 = the back stays level
  c.springTravel = 0.075;  // m of squeeze before it gets much harder
  c.wheelWeight = 0.13;    // weight of a wheel compared with the body above it (lighter = calmer over bumps)
  c.endDamping = 2;        // extra damping when a spring is almost fully stretched, so it stops softly
  c.calmUntil = 0.2;       // m/s a wheel may move before the damper lets go, so a sharp bump does not reach the bike
  c.fastDamping = 0.5;     // how much damping is left above that
  c.tyreSpring = 39;       // the tyre is a spring too, but much harder (bigger = harder)

  // The rider's own weight. mass above already counts it
  c.riderMass = 75;
  c.riderHeight = 0.95;   // m, how high it is
  c.bodyPace = 9;         // how quickly the body gets where the rider wants it (bigger = faster)
  c.bodyStrength = 6;     // m/s^2, how hard the arms and legs can move it
  c.bodyLead = 12;        // degrees of lean the body is ahead of the bike when going into a corner
  c.slideBack = 0.12;     // m it moves back under full brakes, or to pull a wheelie
  c.slideForward = 0.07;  // m it moves forward on full gas
  c.tuckDown = 0.06;      // m it goes down when tucked in, and up when sitting up

  // One wheel in the air
  c.pitchControl = 1;  // electronics that keep both wheels down (0 = switched off: full gas or full brake can flip you)
  c.frontLift = 1;     // degrees they let the front rise under hard acceleration
  c.rearLift = 1.5;    // degrees they let the back rise under hard braking
  c.liftSpeed = 18;    // degrees per second a wheel climbs while the rider pulls (Space) with full gas or full brake
  c.pullHelp = 130;    // Nm the rider adds by pulling on the bars, for the first few degrees
  c.pitchSize = 0.45;  // m, how far the mass is spread from front to back (bigger = tips slower)
  c.maxWheelie = 40;   // degrees, only when crashes are off. The balance point is about 48
  c.maxStoppie = 30;   // the same for the back wheel. Its balance point is about 50

  // Front wheel and steering
  c.casterAngle = 24;     // degrees the fork leans back
  c.trail = 0.09;         // m the tyre touches the road behind the steering axis
  c.steerInertia = 0.45;  // kg m^2 of fork and wheel turning with the bars
  c.standUp =
      0.1;  // degrees the bike stands up for each Nm the brake turns the bars (0 = brakes never change your line)
  c.armHold = 100;         // Nm for each radian: the arms keep the bars straight when the front wheel is light
  c.steerDelay = 0.25;     // s until the rider has steered enough for a front tyre that also brakes
  c.steeringDamper = 6.8;  // Nm for each radian per second. 0 = the bars shake for a long time
  c.frontStiffness = 10;   // how hard the front tyre pulls straight, for each radian and newton of weight

  // Leaning
  c.tyreGrip = 1.4;    // total grip, shared between cornering, braking and power
  c.maxLean = 52;      // degrees, up to about 200 km/h
  c.maxLeanFast = 46;  // degrees at 300 km/h
  c.bodyRoll = 5;      // radians/s^2 the rider can roll the bike without the front tyre: body, knees and the back tyre
  c.armDelay = 0.03;   // s until the arms push as hard as the rider wants
  c.hangOff = 0.055;   // m the rider's body moves the total weight to the inside at full lean
  // Low-speed gradient: [km/h, limit]. Values in between are blended, and above the
  // last speed these do nothing. RIDE 5 leans about 50 degrees in a 46 km/h hairpin.
  c.slowLean = table({{0, 0}, {10, 8}, {20, 20}, {30, 34}, {45, 48}, {60, 52}});  // most lean, in degrees
  c.slowRollRate = table({{30, 35}, {45, 42}, {120, 100}});                       // fastest roll, in degrees per second
  c.slowCountersteer = table({{50, 0}, {120, 1}});  // share of countersteering: 0 = none, 1 = all
  // How fast the rider rolls the bike, in degrees per second. Measured from RIDE 5.
  c.rollStart = 100;      // the first few degrees, so the bike answers at once...
  c.rollIn = 42;          // ...then it settles into the corner at this calm speed
  c.rollStartUntil = 12;  // degrees of lean where the calm speed is reached
  c.rollUp = 70;          // standing up again after a corner
  c.rollFlip = 115;       // from one side to the other, holding the opposite key
  c.riderStrength = 270;  // Nm against the spinning front wheel. Fits the turn-in at 300 km/h in RIDE 5
  c.balance = 12;         // how tightly the bike follows the rider (lower = heavier, lazier)
  c.countersteer =
      0.38;  // part of the countersteering you see in the path of the bike (1 = all, the rider's body does nothing)
  c.anticipation = 0.7;    // 0..1, how much of the following delay is removed
  c.tapSoftness = 1.5;     // above 1, a short tap of the key gives only a small lean
  c.tightestTurn = 0.25;   // 1 / smallest turning radius in metres
  c.corneringAssist = 0;   // part of each corner the bike leans for by itself (0 = none)
  c.straightenAssist = 0;  // how strongly it lines up with the road when you let go (0 = none)

  // Tyres (see native/tyre.hpp). tyreGrip above is the most grip they have. The dry numbers follow the
  // curves for sport tyres in Bartolozzi 2021 and Sharp 2004.
  c.leanGripLoss = 0.15;                          // grip lost with lean: 11% at 52 degrees (Pacejka, motorcycle tyres)
  c.tyrePeakSlip = 0.13;                          // slip where the grip is best
  c.tyreShape = 1.6;                              // how quickly it fades after that (1 = never, 1.8 = suddenly)
  c.tyreBend = table({{20, 0.12}, {250, 0.45}});  // [km/h, metres the tyre rolls before a slide is felt] (Cossalter)
  c.rearTyreRound = 0.095;                        // m, the back tyre alone
  c.camberGrip = 1;          // how much of the turn comes from leaning alone, for each radian (Cossalter: 0.7 to 1.5)
  c.rollSize = 0.28;         // m, how far the mass is spread around the centre (bigger = rolls slower)
  c.tractionSlip = 0.12;     // traction control lets the back tyre spin this much (1 = switched off)
  c.leanSlip = 0.5;          // part of that still allowed at full lean (more = bigger slides)
  c.engineBrakeSlip = 0.08;  // the slipper clutch lets it drag this much
  c.wheelInertia = 0.7;      // kg m^2, the back wheel
  c.frontWheelInertia = 0.484;  // kg m^2, measured on a Suzuki GSX-R1000 (Sharp 2004)
  c.tyreRound = 0.08;           // m, how round the tyres are: 0.095 at the back and 0.06 in front (Sharp 2004)
  c.yawDamping = 3;             // how quickly the bike stops swinging left and right...
  c.yawDampingFast = 1.5;       // ...and above 250 km/h, where a real bike weaves
  c.loadSlip = 0.5;             // a tyre with more weight on it slips a little more (0 = no difference)
  c.heatLoss = 0.15;            // grip a tyre loses 55 degrees below or above its best temperature
  c.tyreWarmth = 55;            // degrees the best temperature is above the air
  c.tyreCooling = 1;
  c.tyreHeatSize = 2500;           // J for each degree. Bigger = warms up slower
  c.catchSlide = 8;                // how well the rider catches a slide (0 = not at all)
  c.maxSlide = 16;                 // degrees: a rider never lets it go further
  c.puddleGrip = table({{0, 1}});  // [km/h, grip left in a puddle]
  c.waterCleared = 0.4;            // part of the water the front tyre clears for the back one

  // Falling. Only when crashes are on in the menu.
  c.crashes = 0;
  c.abs = 1;              // 0 = switched off: squeeze too hard and the front wheel locks
  c.absLeanError = 0.35;  // how much too late ABS lets go in a deep lean (0 = never too late)
  c.absLeanBite = 0;      // how much harder than maxBrakeForce the brake then bites, for tyres that would hold it all
  c.fallSlide = 24;       // degrees the back can step out before the bike goes down
  c.highSideKick = 1.2;   // sudden grip (m/s^2) x slide (radians) that throws the rider off, above 10 degrees
  c.hitCrash = 5;         // m/s into a rail or a car that ends in a crash

  // Guard rails
  c.railDistance = 7.9;  // from the middle of the road
  c.railFriction = 8;    // m/s^2 lost while scraping
  return c;
}

// The same bike on a wet road. Only what is different is written here.
static void makeWet(Config& c) {
  c.tyreGrip = 0.95;       // about two thirds of a dry road
  c.maxBrakeForce = 2100;  // fits RIDE 5 on its wet road
  // Measured on a real motorcycle (Klinger 2024): a wet tyre bites as fast as a dry one, but
  // runs out of grip at less slip. After that it fades slowly.
  c.tyrePeakSlip = 0.1;
  c.tyreShape = 1.5;
  c.tractionSlip = 0.13;
  c.leanSlip = 1.4;  // more than 1: long slides you ride with the gas
  c.catchSlide = 6;
  c.tyreWarmth = 35;         // rain tyres are made to work cold...
  c.tyreCooling = 1.6;       // ...because the water cools them
  c.engineBrakeSlip = 0.04;  // the clutch opens early, or closing the gas would keep a slide going
  c.maxSlide = 32;
  c.absLeanBite = 0;  // no tyre has grip left over here
  // The shape is from Montini 2024. That was a car tyre, which floated at 97 km/h. 130 for a
  // narrow, round motorcycle tyre is our estimate.
  c.puddleGrip = table({{0, 1}, {58, 1}, {80, 0.95}, {100, 0.9}, {107, 0.76}, {122, 0.5}, {130, 0.25}});
  c.maxLean = 39.5;
  c.maxLeanFast = 36;
  c.rollIn = 36;  // a rider is gentler in the rain
  c.rollFlip = 88;
}

// The garage. Every bike is the numbers above with some of them changed.
static void makeSuper(Config&) {}
// A litre superbike: about 210 hp, lighter, and no supercharger.
static void makeLitre(Config& c) {
  c.mass = 245;
  c.wheelbase = 1.44;
  c.cgToRear = 0.76;
  c.cgHeight = 0.615;
  c.dragArea = 0.3;
  c.ramAir = 0.04;
  c.torqueCurve = table({{1000, 45},
                         {2000, 60},
                         {4000, 80},
                         {6000, 92},
                         {8000, 104},
                         {10000, 112},
                         {11000, 114},
                         {12000, 113},
                         {13000, 111},
                         {13500, 110},
                         {14500, 98}});
  c.engineBrakeAtRedline = 25;
  c.engineInertia = 0.017;
  c.launchRpm = 7500;
  setGears(c, {2.6, 2.05, 1.71, 1.5, 1.36, 1.27});
  c.primaryRatio = 1.65;
  c.finalRatio = 2.55;
  c.maxBrakeForce = 2360;
  c.pullHelp = 115;
  c.rollStart = 105;
  c.rollIn = 46;
  c.rollUp = 74;
  c.rollFlip = 122;
}
// A 600: about 120 hp that you have to rev, and the lightest to throw around.
static void makeLight(Config& c) {
  c.mass = 235;
  c.wheelbase = 1.375;
  c.cgToRear = 0.715;
  c.cgHeight = 0.605;
  c.dragArea = 0.29;
  c.ramAir = 0.03;
  c.torqueCurve = table({{1000, 22},
                         {2000, 32},
                         {4000, 42},
                         {6000, 49},
                         {8000, 56},
                         {10000, 63},
                         {11500, 65.5},
                         {13000, 64},
                         {14000, 61},
                         {15000, 54}});
  c.redlineRpm = 15000;
  c.launchRpm = 9500;
  c.engineBrakeAtRedline = 21;
  c.engineInertia = 0.012;
  setGears(c, {2.615, 2, 1.666, 1.444, 1.304, 1.208});
  c.primaryRatio = 2.111;
  c.finalRatio = 2.625;
  c.maxBrakeForce = 2270;
  c.pullHelp = 105;
  c.rollStart = 112;
  c.rollIn = 50;
  c.rollUp = 79;
  c.rollFlip = 130;
}

// The real Kawasaki Ninja H2R. From Kawasaki (kawasaki.com.au 2024, kawasaki.com 2027): weight, wheelbase, rake,
// trail, every gear, 228 kW at 14,000 rpm, 240 kW with the wind in its intakes, and 165 Nm at 12,500 rpm.
// Not published, so estimated: the rest of the torque curve, the redline, the drag, and the grip of its slicks.
static void makeH2R(Config& c) {
  c.mass = 291;  // 216 kg with fuel, and the rider
  c.wheelbase = 1.45;
  c.cgToRear = 0.777;
  c.casterAngle = 25.1;
  c.trail = 0.108;
  c.wheelRadius = 0.339;  // 190/65-17
  c.torqueCurve = table({{1000, 58},
                         {2000, 78},
                         {4000, 104},
                         {6000, 124},
                         {8000, 142},
                         {10000, 157},
                         {11500, 163},
                         {12500, 165},
                         {13300, 161},
                         {14000, 155.5},
                         {14500, 146}});
  c.ramAir = 0.053;  // 240 instead of 228 kW
  setGears(c, {3.188, 2.526, 2.045, 1.727, 1.524, 1.348});
  c.primaryRatio = 1.551;
  c.finalRatio = 2.333;
  c.tyreGrip = 1.5;
  c.maxLean = 54;
  c.maxLeanFast = 48;
  c.maxBrakeForce = 2850;
  c.absLeanBite = 0.6;  // its slicks hold all of that in any lean, so without this it could never lose the front
  c.pullHelp = 135;
}
// The real BMW S 1000 RR. From BMW (press sheet 2022, bmw-motorrad.com.au 2026): weight, wheelbase, steering angle,
// trail, every gear, 154 kW at 13,750 rpm, 113 Nm at 11,000 rpm, at least 100 Nm from 5,500 to 14,500 rpm, 14,600 rpm
// at most, and winglets that press with 23 kg at 299 km/h. Estimated: the curve between those points and the drag.
static void makeS1000RR(Config& c) {
  c.mass = 273;  // 198 kg with fuel, and the rider
  c.wheelbase = 1.457;
  c.cgToRear = 0.775;
  c.cgHeight = 0.615;
  c.casterAngle = 23.6;
  c.trail = 0.0998;
  c.wheelRadius = 0.326;  // 200/55-17
  c.liftArea = 0.035;     // a bike without wings: about 0.09 (Cossalter). The winglets take 0.055 of it away
  // ShiftCam: small valve lift below 9,000 rpm for pull, full lift above it. Longer intakes until 11,900.
  c.torqueCurve = table({{1000, 52},
                         {2500, 74},
                         {4000, 90},
                         {5500, 101},
                         {7000, 105},
                         {8400, 106},
                         {9000, 107},
                         {10000, 111},
                         {11000, 113},
                         {11900, 111.5},
                         {13000, 109},
                         {13750, 107},
                         {14500, 100.5},
                         {14600, 98}});
  c.redlineRpm = 14600;
  c.engineBrakeAtRedline = 25;
  c.engineInertia = 0.017;
  c.ramAir = 0.04;
  c.dragArea = 0.33;
  setGears(c, {2.647, 2.091, 1.727, 1.5, 1.36, 1.261});
  c.primaryRatio = 1.652;
  c.finalRatio = 2.706;
  c.maxBrakeForce = 2600;
  c.pullHelp = 125;
  c.rollStart = 102;
  c.rollIn = 44;
  c.rollUp = 72;
  c.rollFlip = 118;
  c.slideControl = 6;  // degrees. BMW has two settings but does not say how large: our estimate
}

// A big cruiser: a slow V-twin with a lot of pull, long and heavy. Not a real one. Its numbers are typical for a bike
// with 1.8 litres: about 90 hp, 150 Nm at 3,000 rpm, 300 kg with fuel.
static void makeCruiser(Config& c) {
  c.mass = 375;
  c.wheelbase = 1.6;
  c.cgToRear = 0.8;
  c.cgHeight = 0.56;
  c.casterAngle = 28;
  c.trail = 0.13;
  c.wheelRadius = 0.33;
  c.dragArea = 0.58;  // nothing keeps the wind off its rider
  c.sitUpDrag = 0.04;
  c.liftArea = 0.05;
  c.ramAir = 0;
  c.torqueCurve =
      table({{800, 100}, {1500, 128}, {2200, 144}, {3000, 150}, {3800, 146}, {4500, 136}, {5000, 125}, {5500, 108}});
  c.idleRpm = 850;
  c.redlineRpm = 5500;
  c.launchRpm = 3000;
  c.engineBrakeAtRedline = 38;
  c.engineInertia = 0.09;
  c.revUp = 9000;
  c.limiterDrop = 250;
  c.clutchBite = 5000;
  setGears(c, {3.3, 2.3, 1.71, 1.41, 1.19, 1.06});
  c.primaryRatio = 1.35;
  c.finalRatio = 2.6;
  c.shiftTime = 0.18;
  c.maxBrakeForce = 3300;
  c.springRate = 11;  // softer than a superbike: made for comfort
  c.pullHelp = 190;
  c.maxLean = 40;
  c.maxLeanFast = 36;
  c.rollStart = 80;
  c.rollIn = 34;
  c.rollUp = 56;
  c.rollFlip = 84;
}

static const BikeChoice BIKES[] = {
    {"supercharged-1000", "Supercharged 1000", makeSuper, 0xc4161c, {1, 1, {0, 0.25, 0.5, 0.75}}},
    {"superbike-1000", "Superbike 1000", makeLitre, 0x1450c8, {0, 1.12, {0, 0.375, 0.625, 0.75}}, 1},  // uneven firing:
                                                                                                       // a deep growl
    {"sport-600", "Sport 600", makeLight, 0xe8b80c, {0, 0.8, {0, 0.25, 0.5, 0.75}}, 1},
    {"ninja-h2r", "Ninja H2R", makeH2R, 0x7d8187, {1.35, 1.1, {0, 0.25, 0.5, 0.75}, 1}, 0, 0.95f, 0x1c9a2c, true},
    {"s-1000-rr",
     "S 1000 RR",
     makeS1000RR,
     0x3a3c41,
     {0, 0.95, {0, 0.25, 0.5, 0.75}, 0, 9000},
     1,
     0,
     0x202327,
     false,
     true},
    {"cruiser-1800", "Cruiser 1800", makeCruiser, 0x1d2622, {0, 1.5, {0, 0.02, 0.4375, 0.4575}}, 2, 0.3f, 0x101214},
};
int bikeCount() { return int(std::size(BIKES)); }
const BikeChoice& bikeAt(int place) { return BIKES[place]; }
const BikeChoice& chosenBike(const Options& options) { return bikeAt(options.bike); }

Config makeConfig(const Options& options) {
  const Config normal = normalBike();
  Config c = normal;
  BIKES[options.bike].change(c);
  if (options.wet) {
    const Config dry = c;
    makeWet(c);
    // These belong to the bike as much as to the road, so a light bike keeps its difference.
    for (const auto value : {&Config::maxBrakeForce, &Config::rollIn, &Config::rollFlip}) {
      if (dry.*value != normal.*value) c.*value = c.*value * dry.*value / normal.*value;
    }
  }
  // Set-up: each choice multiplies some of the numbers.
  static const double SPRING[] = {0.85, 1, 1.15}, DAMPING[] = {0.9, 1, 1.1}, FINAL[] = {1.08, 1, 0.93},
                      POWER[] = {0.7, 1, 1.1};
  c.springRate *= SPRING[options.suspension];
  c.springDamping *= DAMPING[options.suspension];
  c.finalRatio *= FINAL[options.gearing];
  for (int i = 0; i < int(c.torqueCurve.count); i++) c.torqueCurve.points[i][1] *= POWER[options.power];
  return c;
}

Config rideConfig(const Options& options) {
  Config c = makeConfig(options);
  c.crashes = options.crashes == CRASHES_OFF ? 0 : 1;
  if (options.crashes == CRASHES_HARD) {
    c.tractionSlip = 1;
    c.pitchControl = 0;
    c.abs = 0;
    c.slideControl = 0;
  }  // all electronics switched off
  // Steering with the mouse. The lean follows the mouse evenly, and the player chooses how much the
  // bike helps. Steering with only the keyboard gets no help.
  if (options.steering != KEYBOARD) {
    static const double CORNER[] = {0, 0.33, 0.9}, STRAIGHTEN[] = {0, 0.8, 1.5};
    c.tapSoftness = 1;
    c.corneringAssist = CORNER[options.assist];
    c.straightenAssist = STRAIGHTEN[options.assist];
  }
  return c;
}

// Ride it on a straight dry road, full gas.
Measured measure(Options options) {
  options.wet = 0;
  Config cfg = makeConfig(options);
  cfg.railDistance = 1e9;
  const double dt = STEP;
  Measured result;
  for (double rpm = 1000; rpm <= cfg.redlineRpm; rpm += 100) {
    result.power = std::max(result.power, lookUp(rpm, cfg.torqueCurve) * rpm * 2 * 3.141592653589793 / 60 / 745.7);
  }
  Bike bike;
  for (double t = 0; t < 70; t += dt) {
    if (bike.rpm > cfg.redlineRpm * 0.965 && bike.shiftTimer == 0 && bike.gear < 6) shift(bike, 1, cfg);
    stepBike(bike, {std::min(1.0, t * 4)}, cfg, dt);
    if (result.to100 == 0 && bike.speed * 3.6 >= 100) result.to100 = t;
    result.top = std::max(result.top, bike.speed * 3.6);
  }
  return result;
}
