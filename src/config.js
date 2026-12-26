// All the numbers you can play with. Change one, save, and the game reloads.
// Units: metres, kilograms, seconds, newtons (N), newton-metres (Nm).

// How speed looks. 0 turns an effect off, 1 is normal, 2 is double.
export const feelConfig = {
  cameraShake: 1,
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
  wheelbase: 1.42,      // distance between the two wheel contact points
  cgHeight: 0.62,       // height of the centre of gravity (higher = wheelies more)
  cgToRear: 0.68,       // centre of gravity to rear wheel (smaller = wheelies more)
  wheelRadius: 0.325,

  // Air and road
  airDensity: 1.2,
  dragArea: 0.375,      // drag coefficient x frontal area (smaller = higher top speed)
  rollingResistance: 0.015,

  // Engine: [rpm, torque at full throttle]. Values in between are interpolated.
  torqueCurve: [
    [1000, 50], [2000, 66], [4000, 86], [6000, 99], [8000, 111],
    [10000, 122], [11000, 124], [12000, 122], [13000, 119], [13500, 117], [14500, 103],
  ],
  idleRpm: 1300,
  redlineRpm: 14500,
  launchRpm: 7500,      // rpm held by slipping the clutch when starting in 1st gear
  engineBrakeAtRedline: 22, // Nm of resistance with the throttle closed
  overRevBrake: 60,     // extra Nm when a low gear forces the engine past the redline

  // Clutch and free revving, measured on the Ninja H2 video
  revUp: 32000,         // rpm per second on full gas with the clutch in
  revDown: 0.95,        // how quickly the revs fall back (bigger = faster)
  limiterDrop: 500,     // rpm lost each time the rev limiter cuts the engine
  clutchBite: 12000,    // rpm per second the engine and wheel come together
  engineInertia: 0.02,  // kg m^2 of spinning engine parts

  // Gearbox: a bigger ratio = more pull, less speed. Shifting at 14,000 rpm gives the
  // speeds read from the RIDE 5 dashboard: 129, 168, 206, 244 and 279 km/h.
  gears: [2.6, 1.996, 1.628, 1.375, 1.202, 1.06],
  primaryRatio: 1.634,
  finalRatio: 3.128,
  drivetrainEfficiency: 0.92,
  shiftTime: 0.08,      // engine cut during a shift

  // Brakes
  maxBrakeForce: 3200,

  // Suspension
  springRate: 17,       // how quickly the springs push back (bigger = harder)
  springDamping: 0.5,   // 0 = bounces forever, 1 = no bounce at all
  wheelDrop: 0.04,      // m each wheel can hang down when the bike is in the air
  springTravel: 0.06,   // m of squeeze before it gets much harder

  // Wheelies
  frontLift: 3,         // degrees the front rises by itself under hard acceleration
  maxWheelie: 24,       // degrees when the rider pulls back
  wheelieSpeed: 5,      // how quickly the front wheel rises and drops

  // Leaning
  tyreGrip: 1.45,         // total grip, shared between cornering, braking and power
  maxLean: 52,            // degrees, up to about 200 km/h
  maxLeanFast: 46,        // degrees at 300 km/h
  rollHeight: 0.9,        // how hard the bike is to tip over (bigger = lazier)
  // Low-speed gradient: [km/h, limit]. Values in between are blended, and above the
  // last speed these do nothing. RIDE 5 leans about 50 degrees in a 46 km/h hairpin.
  slowLean: [[0, 0], [10, 8], [20, 20], [30, 33], [45, 48], [60, 52]],      // most lean, in degrees
  slowRollRate: [[30, 35], [45, 42], [120, 100]],        // fastest roll, in degrees per second
  slowCountersteer: [[50, 0], [120, 1]],                 // share of countersteering: 0 = none, 1 = all
  shownSteering: [[50, 1], [120, 5]],                    // how much larger the bars turn than in reality
  // How fast the rider rolls the bike, in degrees per second. Measured from RIDE 5.
  rollStart: 100,         // the first few degrees, so the bike answers at once...
  rollIn: 42,             // ...then it settles into the corner at this calm speed
  rollStartUntil: 12,     // degrees of lean where the calm speed is reached
  rollUp: 70,             // standing up again after a corner
  rollFlip: 95,           // from one side to the other, holding the opposite key
  rollFast: 0.75,         // all of these at 300 km/h, where the spinning wheels resist
  balance: 12,            // how tightly the bike follows the rider (lower = heavier, lazier)
  countersteer: 0.25,     // how much countersteering first pushes the bike the wrong way (1 = real)
  anticipation: 0.7,      // 0..1, how much of the following delay is removed
  tapSoftness: 1.5,       // above 1, a short tap of the key gives only a small lean
  tightestTurn: 0.25,     // 1 / smallest turning radius in metres
  corneringAssist: 0,     // part of each corner the bike leans for by itself (0 = none)
  straightenAssist: 0,    // how strongly it lines up with the road when you let go (0 = none)

  // Tyres (see tyre.js). tyreGrip above is the most grip they have.
  tyrePeakSlip: 0.08,     // slip where the grip is best
  tyreShape: 1.35,        // how quickly it fades after that (1 = never, 1.6 = suddenly)
  tractionSlip: 0.1,      // traction control lets the back tyre spin this much (1 = switched off)
  leanSlip: 0.5,          // part of that still allowed at full lean (more = bigger slides)
  engineBrakeSlip: 0.08,  // the slipper clutch lets it drag this much
  wheelInertia: 0.7,      // kg m^2, the back wheel
  catchSlide: 8,          // how well the rider catches a slide (0 = not at all)
  maxSlide: 16,           // degrees: a rider never lets it go further
  puddleGrip: 1,          // grip left in a puddle

  // Guard rails
  railDistance: 7.9,      // from the middle of the road
  railFriction: 8,        // m/s^2 lost while scraping
};

// The same bike on a wet road. Only what is different is written here.
export const wetConfig = {
  ...bikeConfig,
  tyreGrip: 0.95,         // about two thirds of a dry road
  tyrePeakSlip: 0.14,     // wet tyres slip more before they grip best...
  tyreShape: 1.6,         // ...and let go more suddenly
  tractionSlip: 0.13,
  leanSlip: 1.4,          // more than 1: long slides you ride with the gas
  catchSlide: 5,
  engineBrakeSlip: 0.12,
  maxSlide: 32,
  puddleGrip: 0.72,
  maxLean: 40,
  maxLeanFast: 36,
  rollIn: 36,             // a rider is gentler in the rain
  rollFlip: 75,
};
