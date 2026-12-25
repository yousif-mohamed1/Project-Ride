// All the numbers you can play with. Change one, save, and the game reloads.
// Units: metres, kilograms, seconds, newtons (N), newton-metres (Nm).

// How speed looks. 0 turns an effect off, 1 is normal, 2 is double.
export const feelConfig = {
  cameraShake: 1,
  motionBlur: 1,
};

export const bikeConfig = {
  // Body
  mass: 275,            // bike + rider
  wheelbase: 1.42,      // distance between the two wheel contact points
  cgHeight: 0.68,       // height of the centre of gravity (higher = wheelies more)
  cgToRear: 0.68,       // centre of gravity to rear wheel (smaller = wheelies more)
  wheelRadius: 0.325,

  // Air and road
  airDensity: 1.2,
  dragArea: 0.375,      // drag coefficient x frontal area (smaller = higher top speed)
  rollingResistance: 0.015,

  // Engine: [rpm, torque at full throttle]. Values in between are interpolated.
  torqueCurve: [
    [1000, 45], [2000, 60], [4000, 78], [6000, 90], [8000, 101],
    [10000, 111], [11000, 113], [12000, 111], [13000, 108], [13500, 106], [14500, 94],
  ],
  idleRpm: 1300,
  redlineRpm: 14500,
  launchRpm: 7500,      // rpm held by slipping the clutch when starting in 1st gear
  engineBrakeAtRedline: 22, // Nm of resistance with the throttle closed

  // Gearbox: a bigger ratio = more pull, less speed
  gears: [2.6, 2.176, 1.842, 1.579, 1.381, 1.25],
  primaryRatio: 1.634,
  finalRatio: 2.5625,
  drivetrainEfficiency: 0.92,
  shiftTime: 0.08,      // engine cut during a shift

  // Brakes
  maxBrakeForce: 3200,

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

  // Guard rails
  railDistance: 7.9,      // from the middle of the road
  railFriction: 8,        // m/s^2 lost while scraping
};
