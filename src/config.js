// All the numbers you can play with. Change one, save, and the game reloads.
// Units: metres, kilograms, seconds, newtons (N), newton-metres (Nm).

// How speed looks. 0 turns an effect off, 1 is normal, 2 is double.
export const feelConfig = {
  cameraShake: 1,
  glare: 0.5,              // how much bright lamps glow. 0 = off
  motionBlur: 1,
};

// How it sounds. 0 is silent, 1 is normal. The overall volume is in the menu.
export const soundConfig = {
  engine: 1,
  wind: 1,
  tyres: 1,
};

export const bikeConfig = {
  // Body
  mass: 275,            // bike + rider
  wheelbase: 1.455,     // distance between the two wheel contact points. The real H2
  cgHeight: 0.62,       // height of the centre of gravity (higher = wheelies more)
  cgToRear: 0.78,       // centre of gravity to rear wheel (smaller = wheelies more)
  wheelRadius: 0.325,

  // Air and road
  airDensity: 1.2,
  dragArea: 0.31,       // drag coefficient x frontal area, rider tucked in. Superbikes: 0.30 to 0.35 (Cossalter)
  sitUpDrag: 0.1,      // more when the rider sits up to brake
  liftArea: 0.03,       // the air also lifts the front. Most: 0.06 to 0.12 (Cossalter), but the H2 has small wings
  windHeight: 0.05,     // m above the weight where the wind pushes: at high speed the front gets light
  tyrePressure: 2.7,    // bar. Softer tyres roll harder, most of all at high speed

  // Engine: [rpm, torque at full throttle]. Values in between are interpolated.
  // The peak is about 260 hp. The real Ninja H2 has 231, but this is how hard the H2 in RIDE 5 pulls
  // from 100 to 311 km/h, measured from its dashboard. For the real one, divide everything by 1.14.
  torqueCurve: [
    [1000, 58], [2000, 77], [4000, 100], [6000, 116], [8000, 130],
    [10000, 142], [11000, 145], [12000, 142], [13000, 139], [13500, 137], [14500, 121],
  ],
  idleRpm: 1300,
  redlineRpm: 14500,
  launchRpm: 7500,      // rpm held by slipping the clutch when starting in 1st gear
  engineBrakeAtRedline: 28, // Nm with the throttle closed. A CBR600RR measured 21. Fits RIDE 5
  overRevBrake: 60,     // extra Nm when a low gear forces the engine past the redline

  ramAir: 0.1,            // extra power at 300 km/h, from the wind pushed into the engine (0.1 = 10%)

  // Clutch and free revving, measured on the Ninja H2 video
  revUp: 32000,         // rpm per second on full gas with the clutch in
  revDown: 0.95,        // how quickly the revs fall back (bigger = faster)
  limiterDrop: 500,     // rpm lost each time the rev limiter cuts the engine
  clutchBite: 12000,    // rpm per second the engine and wheel come together
  engineInertia: 0.02,  // kg m^2 of spinning engine parts

  // Gearbox: a bigger ratio = more pull, less speed. Shifting at 14,000 rpm gives the
  // speeds read from the RIDE 5 dashboard: 129, 168, 206, 244 and 279 km/h.
  gears: [2.6, 1.996, 1.628, 1.375, 1.202, 1.03],
  primaryRatio: 1.634,
  finalRatio: 3.128,
  drivetrainEfficiency: 0.96,   // chain and gears; the tyre's own loss comes from its slip
  shiftTime: 0.08,      // engine cut during a shift

  // Brakes
  maxBrakeForce: 2600,  // N at full squeeze. A real H2 stops from 100 km/h in about 40 m (Motorrad: 9.6 m/s^2 at best)

  // Suspension
  springRate: 12.5,     // how quickly the springs push back (bigger = harder)
  springDamping: 0.55,  // 0 = bounces forever, 1 = no bounce at all
  wheelDrop: 0.04,      // m each wheel can hang down when the bike is in the air
  squatRatio: 0.95,     // how the chain works against the squat: 1 = the back stays level
  springTravel: 0.075,  // m of squeeze before it gets much harder
  wheelWeight: 0.13,    // weight of a wheel compared with the body above it (lighter = calmer over bumps)
  endDamping: 2,        // extra damping when a spring is almost fully stretched, so it stops softly
  tyreSpring: 39,       // the tyre is a spring too, but much harder (bigger = harder)

  // The rider's own weight. mass above already counts it
  riderMass: 75,
  riderHeight: 0.95,    // m, how high it is
  bodyPace: 9,          // how quickly the body gets where the rider wants it (bigger = faster)
  bodyStrength: 6,      // m/s^2, how hard the arms and legs can move it
  bodyLead: 12,         // degrees of lean the body is ahead of the bike when going into a corner
  slideBack: 0.12,      // m it moves back under full brakes, or to pull a wheelie
  slideForward: 0.07,   // m it moves forward on full gas
  tuckDown: 0.06,       // m it goes down when tucked in, and up when sitting up

  // One wheel in the air
  pitchControl: 1,      // electronics that keep both wheels down (0 = switched off: full gas or full brake can flip you)
  frontLift: 1,         // degrees they let the front rise under hard acceleration
  rearLift: 1.5,        // degrees they let the back rise under hard braking
  liftSpeed: 18,        // degrees per second a wheel climbs while the rider pulls (Space) with full gas or full brake
  pullHelp: 130,        // Nm the rider adds by pulling on the bars, for the first few degrees
  pitchSize: 0.45,      // m, how far the mass is spread from front to back (bigger = tips slower)
  maxWheelie: 40,       // degrees, only when crashes are off. The balance point is about 48
  maxStoppie: 30,       // the same for the back wheel. Its balance point is about 50

  // Front wheel and steering
  casterAngle: 24,      // degrees the fork leans back
  trail: 0.09,          // m the tyre touches the road behind the steering axis
  steerInertia: 0.45,   // kg m^2 of fork and wheel turning with the bars
  standUp: 0.1,         // degrees the bike stands up for each Nm the brake turns the bars (0 = brakes never change your line)
  armHold: 100,         // Nm for each radian: the arms keep the bars straight when the front wheel is light
  steerDelay: 0.25,     // s until the rider has steered enough for a front tyre that also brakes
  steeringDamper: 6.8,  // Nm for each radian per second. 0 = the bars shake for a long time
  frontStiffness: 10,   // how hard the front tyre pulls straight, for each radian and newton of weight

  // Leaning
  tyreGrip: 1.4,          // total grip, shared between cornering, braking and power
  maxLean: 52,            // degrees, up to about 200 km/h
  maxLeanFast: 46,        // degrees at 300 km/h
  bodyRoll: 5,            // radians/s^2 the rider can roll the bike without the front tyre: body, knees and the back tyre
  armDelay: 0.03,         // s until the arms push as hard as the rider wants
  hangOff: 0.055,         // m the rider's body moves the total weight to the inside at full lean
  // Low-speed gradient: [km/h, limit]. Values in between are blended, and above the
  // last speed these do nothing. RIDE 5 leans about 50 degrees in a 46 km/h hairpin.
  slowLean: [[0, 0], [10, 8], [20, 20], [30, 34], [45, 48], [60, 52]],      // most lean, in degrees
  slowRollRate: [[30, 35], [45, 42], [120, 100]],        // fastest roll, in degrees per second
  slowCountersteer: [[50, 0], [120, 1]],                 // share of countersteering: 0 = none, 1 = all
  shownSteering: [[50, 1], [120, 5]],                    // how much larger the bars turn than in reality
  // How fast the rider rolls the bike, in degrees per second. Measured from RIDE 5.
  rollStart: 100,         // the first few degrees, so the bike answers at once...
  rollIn: 42,             // ...then it settles into the corner at this calm speed
  rollStartUntil: 12,     // degrees of lean where the calm speed is reached
  rollUp: 70,             // standing up again after a corner
  rollFlip: 115,          // from one side to the other, holding the opposite key
  riderStrength: 270,     // Nm against the spinning front wheel. Fits the turn-in at 300 km/h in RIDE 5
  balance: 12,            // how tightly the bike follows the rider (lower = heavier, lazier)
  countersteer: 0.38,     // part of the countersteering you see in the path of the bike (1 = all, the rider's body does nothing)
  anticipation: 0.7,      // 0..1, how much of the following delay is removed
  tapSoftness: 1.5,       // above 1, a short tap of the key gives only a small lean
  tightestTurn: 0.25,     // 1 / smallest turning radius in metres
  corneringAssist: 0,     // part of each corner the bike leans for by itself (0 = none)
  straightenAssist: 0,    // how strongly it lines up with the road when you let go (0 = none)

  // Tyres (see native/tyre.hpp). tyreGrip above is the most grip they have. The dry numbers follow the
  // curves for sport tyres in Bartolozzi 2021 and Sharp 2004.
  leanGripLoss: 0.15,     // grip lost with lean: 11% at 52 degrees (Pacejka, motorcycle tyres)
  tyrePeakSlip: 0.13,     // slip where the grip is best
  tyreShape: 1.6,         // how quickly it fades after that (1 = never, 1.8 = suddenly)
  tyreBend: [[20, 0.12], [250, 0.45]],   // [km/h, metres the tyre rolls before a slide is felt] (Cossalter)
  rearTyreRound: 0.095,   // m, the back tyre alone
  camberGrip: 1,          // how much of the turn comes from leaning alone, for each radian (Cossalter: 0.7 to 1.5)
  rollSize: 0.28,         // m, how far the mass is spread around the centre (bigger = rolls slower)
  tractionSlip: 0.12,     // traction control lets the back tyre spin this much (1 = switched off)
  leanSlip: 0.5,          // part of that still allowed at full lean (more = bigger slides)
  engineBrakeSlip: 0.08,  // the slipper clutch lets it drag this much
  wheelInertia: 0.7,      // kg m^2, the back wheel
  frontWheelInertia: 0.484, // kg m^2, measured on a Suzuki GSX-R1000 (Sharp 2004)
  tyreRound: 0.08,        // m, how round the tyres are: 0.095 at the back and 0.06 in front (Sharp 2004)
  yawDamping: 3,          // how quickly the bike stops swinging left and right...
  yawDampingFast: 1.5,    // ...and above 250 km/h, where a real bike weaves
  loadSlip: 0.5,          // a tyre with more weight on it slips a little more (0 = no difference)
  heatLoss: 0.15,         // grip a tyre loses 55 degrees below or above its best temperature
  tyreWarmth: 55,         // degrees the best temperature is above the air
  tyreCooling: 1,
  tyreHeatSize: 2500,     // J for each degree. Bigger = warms up slower
  catchSlide: 8,          // how well the rider catches a slide (0 = not at all)
  maxSlide: 16,           // degrees: a rider never lets it go further
  puddleGrip: [[0, 1]],   // [km/h, grip left in a puddle]
  waterCleared: 0.4,      // part of the water the front tyre clears for the back one

  // Falling. Only when crashes are on in the menu.
  crashes: 0,
  abs: 1,                 // 0 = switched off: squeeze too hard and the front wheel locks
  absLeanError: 0.35,     // how much too late ABS lets go in a deep lean (0 = never too late)
  fallSlide: 24,          // degrees the back can step out before the bike goes down
  highSideKick: 1.2,      // sudden grip (m/s^2) x slide (radians) that throws the rider off, above 10 degrees
  hitCrash: 5,            // m/s into a rail or a car that ends in a crash

  // Guard rails
  railDistance: 7.9,      // from the middle of the road
  railFriction: 8,        // m/s^2 lost while scraping
};

// The same bike on a wet road. Only what is different is written here.
export const wetRoad = {
  tyreGrip: 0.95,         // about two thirds of a dry road
  maxBrakeForce: 2100,    // fits RIDE 5 on its wet road
  // Measured on a real motorcycle (Klinger 2024): a wet tyre bites as fast as a dry one, but
  // runs out of grip at less slip. After that it fades slowly.
  tyrePeakSlip: 0.1,
  tyreShape: 1.5,
  tractionSlip: 0.13,
  leanSlip: 1.4,          // more than 1: long slides you ride with the gas
  catchSlide: 6,
  tyreWarmth: 35,         // rain tyres are made to work cold...
  tyreCooling: 1.6,       // ...because the water cools them
  engineBrakeSlip: 0.04,  // the clutch opens early, or closing the gas would keep a slide going
  maxSlide: 32,
  // The shape is from Montini 2024. That was a car tyre, which floated at 97 km/h. 130 for a
  // narrow, round motorcycle tyre is our estimate.
  puddleGrip: [[0, 1], [58, 1], [80, 0.95], [100, 0.9], [107, 0.76], [122, 0.5], [130, 0.25]],
  maxLean: 39.5,
  maxLeanFast: 36,
  rollIn: 36,             // a rider is gentler in the rain
  rollFlip: 88,
};
export const wetConfig = { ...bikeConfig, ...wetRoad };

// Steering with the mouse. The lean follows the mouse evenly, and the player chooses how much the
// bike helps in the menu. Steering with only the keyboard gets no help.
const mouseHelp = (corneringAssist, straightenAssist) => ({ tapSoftness: 1, corneringAssist, straightenAssist });
export const mouseConfig = {
  off: mouseHelp(0, 0),
  light: mouseHelp(0.33, 0.8),     // hands off the mouse, it still runs wide
  strong: mouseHelp(0.9, 1.5),     // hands off the mouse, it still gets round the bend
};
