// Motorcycle physics. Nothing here knows about graphics,
// so it can be tested alone and later moved to another engine.

const GRAVITY = 9.81;
const RAD = Math.PI / 180;   // degrees to radians
const RADS_TO_RPM = 60 / (2 * Math.PI);

export function createBike() {
  return {
    distance: 0,      // m along the road
    travelled: 0,     // m rolled by the wheels
    x: 1.8,           // m right of the middle of the road
    heading: 0,       // radians to the right of the road direction
    lean: 0,          // radians, positive = right
    leanRate: 0,      // radians/s
    riderLean: 0,     // radians the rider is aiming for; the bike follows a moment later
    sideways: 0,      // m/s^2 of cornering, positive = right
    steerAngle: 0,    // radians the front wheel is turned, positive = right
    speed: 0,         // m/s
    acceleration: 0,  // m/s^2
    gear: 1,
    rpm: 0,
    shiftTimer: 0,    // seconds left in the current shift
    clutch: false,    // true while the rider holds the clutch in
    clutchSlip: 0,    // rpm the engine still differs from the wheel after letting the clutch out
    fuelCut: false,   // the rev limiter while the engine spins freely
    // Suspension. All heights are in metres, measured from the start line.
    roadFront: 0, roadRear: 0,     // road under each wheel
    bodyFront: 0, bodyRear: 0,     // the bike above each wheel
    bodyFrontRate: 0, bodyRearRate: 0,
    wheelFront: 0, wheelRear: 0,   // the wheels: on the road, or hanging in the air
    load: 1,          // how hard the tyres press on the road: 1 = normal, 0 = in the air
    airborne: false,
    slide: 0,         // radians the back wheel has stepped out, positive = nose turned right
    slideRate: 0,
    spin: 0,          // 0..1, how much the back wheel is spinning or skidding
    wheelie: 0,       // radians the front wheel is in the air
    wheelieRate: 0,   // radians/s
    wheelieLimited: false,
    stoppieLimited: false,
    gripLimited: false,
    touchingRail: false,
  };
}

// Read a value from a table of [input, output] points, blending between them.
export function lookUp(input, table) {
  if (input <= table[0][0]) return table[0][1];
  for (let i = 1; i < table.length; i++) {
    const [inputB, outputB] = table[i];
    if (input <= inputB) {
      const [inputA, outputA] = table[i - 1];
      return outputA + (outputB - outputA) * (input - inputA) / (inputB - inputA);
    }
  }
  return table[table.length - 1][1];
}

// How many times the engine turns for one turn of the rear wheel.
export function totalRatio(gear, cfg) {
  return cfg.gears[gear - 1] * cfg.primaryRatio * cfg.finalRatio;
}

// Engine rpm if the clutch is fully closed.
export function rpmFromSpeed(speed, gear, cfg) {
  return (speed / cfg.wheelRadius) * totalRatio(gear, cfg) * RADS_TO_RPM;
}

// direction: +1 = up, -1 = down. Returns true if the gear changed.
export function shift(bike, direction, cfg) {
  const next = bike.gear + direction;
  if (bike.shiftTimer > 0 || next < 1 || next > cfg.gears.length) return false;
  // Refuse a downshift that would over-rev the engine.
  if (direction < 0 && rpmFromSpeed(bike.speed, next, cfg) > cfg.redlineRpm) return false;
  bike.gear = next;
  bike.shiftTimer = cfg.shiftTime;
  return true;
}

const clamp = (value, min, max) => Math.min(max, Math.max(min, value));

// Balance. A bike is an upside-down pendulum: gravity pulls it further over,
// and turning pushes it back up. The rider balances the two by steering.
// Returns the sideways acceleration in m/s^2 (positive = right).
function stepLean(bike, steer, curvature, cfg, dt) {
  const speed = bike.speed;
  // Over a crest the bike gets light, so a lean turns it less. In a dip it turns more.
  const pressed = GRAVITY * bike.load;
  const maxSideways = Math.min(cfg.tyreGrip * GRAVITY, speed ** 2 * cfg.tightestTurn);

  const fast = Math.min(speed / 83, 1);
  const mix = (from, to, share) => from + (to - from) * share;

  // 1. The lean the rider aims for. In a steady corner: tan(lean) = v^2 / (radius x g).
  const kmh = speed * 3.6;
  const topLean = Math.min(
    cfg.maxLean + (cfg.maxLeanFast - cfg.maxLean) * clamp((speed - 55) / 28, 0, 1),
    lookUp(kmh, cfg.slowLean),
  );
  const leanLimit = Math.min(topLean * RAD, Math.atan(maxSideways / GRAVITY));
  const ridden = Math.sign(steer) * Math.abs(steer) ** cfg.tapSoftness * leanLimit;
  const roadLean = cfg.corneringAssist * Math.atan(speed ** 2 * curvature / GRAVITY);
  const straighten = (1 - Math.abs(steer))
    * clamp(Math.atan(-bike.heading * speed * cfg.straightenAssist / GRAVITY), -25 * RAD, 25 * RAD);
  let target = clamp(ridden + roadLean + straighten, -leanLimit, leanLimit);
  if (bike.touchingRail && target * bike.x > 0) target = 0;   // cannot lean into the rail

  // 2. The rider moves towards it at a human speed, and the bike follows the rider.
  //    The bike part is a PD controller, like in your control courses.
  //    Leaning in starts quickly and then settles down; standing up is faster, and
  //    throwing the bike to the other side is the fastest of all.
  const leaningIn = bike.riderLean * target >= 0 && Math.abs(target) > Math.abs(bike.riderLean);
  const settled = clamp(Math.abs(bike.riderLean) / (cfg.rollStartUntil * RAD), 0, 1);
  const pace = leaningIn
    ? mix(cfg.rollStart, cfg.rollIn, settled)
    : mix(cfg.rollUp, cfg.rollFlip, bike.riderLean * steer < 0 ? Math.abs(steer) : 0);
  const inTheAir = clamp(bike.wheelie / (15 * RAD), 0, 1);   // hard to steer on one wheel
  const rollRate = Math.min(pace * mix(1, cfg.rollFast, fast), lookUp(kmh, cfg.slowRollRate))
    * (1 - 0.6 * inTheAir);
  const rollStep = rollRate * RAD * dt;
  const riderMove = clamp(target - bike.riderLean, -rollStep, rollStep);
  bike.riderLean += riderMove;
  // Feedforward: we know how fast the rider is moving, so the bike need not wait for an error.
  const expectedRate = cfg.anticipation * riderMove / dt;
  const wantedRoll = cfg.balance ** 2 * (bike.riderLean - bike.lean)
    + 2 * cfg.balance * (expectedRate - bike.leanRate);

  // 3. The turn that produces it. To lean right, this first steers LEFT: countersteering.
  const wantedSideways = (GRAVITY * Math.sin(bike.lean) - cfg.rollHeight * wantedRoll) / Math.cos(bike.lean);
  // On the path of the bike we soften that wrong-way push. At full strength it delays every
  // turn, and it fights the straightening assist until the bike weaves down the road.
  // Slow bikes get none of it: there it would kick the bike the wrong way before every turn.
  const steadySideways = GRAVITY * Math.tan(bike.lean);
  const countersteer = lookUp(kmh, cfg.slowCountersteer) * (wantedSideways - steadySideways);
  const limited = (value) => clamp(value, -maxSideways, maxSideways);
  const sideways = limited(steadySideways + cfg.countersteer * countersteer) * pressed / GRAVITY
    // A sliding tyre holds less, so the bike drifts wide.
    * (1 - 0.3 * Math.min(1, Math.abs(bike.slide) / (20 * RAD)));
  bike.steerAngle = speed > 0.5
    ? Math.atan(cfg.wheelbase * limited(steadySideways + countersteer) / speed ** 2) : 0;

  // 4. Balance assist: the rider always manages to hold the lean, so the bike never just
  //    falls over. Grip still limits the turn itself, so going in too fast runs you wide.
  bike.leanRate += wantedRoll * dt;
  bike.lean += bike.leanRate * dt;

  bike.sideways = sideways;
  return sideways;
}

// Move along the road. curvature is the bend of the road itself.
function stepPosition(bike, sideways, curvature, cfg, dt) {
  const alongRoad = bike.speed * Math.cos(bike.heading) / (1 - bike.x * curvature);
  const turnRate = bike.speed > 0.5 ? sideways / bike.speed : 0;
  bike.distance += alongRoad * dt;
  bike.travelled += bike.speed * dt;
  bike.x += bike.speed * Math.sin(bike.heading) * dt;
  bike.heading += (turnRate - alongRoad * curvature) * dt;

  // Guard rail: slide along it and lose speed. Real crashes come in a later idea.
  bike.touchingRail = Math.abs(bike.x) >= cfg.railDistance;
  if (bike.touchingRail) {
    bike.x = Math.sign(bike.x) * cfg.railDistance;
    // Turn along the rail over a few moments. A steeper hit costs more speed.
    if (bike.heading * bike.x > 0) {
      const turned = bike.heading * Math.min(1, 10 * dt);
      bike.heading -= turned;
      bike.speed *= 1 - Math.min(1, Math.abs(turned));
    }
    bike.speed = Math.max(0, bike.speed - cfg.railFriction * dt);
  }
}

// The fastest this bike can take a bend, in m/s, with a small safety margin.
export function cornerSpeed(curvature, cfg) {
  if (curvature === 0) return Infinity;
  const lean = cfg.maxLeanFast * RAD;
  return Math.sqrt(0.95 * GRAVITY * Math.tan(lean) / Math.abs(curvature));
}

// The front wheel. Hard acceleration takes all the weight off it. Pulling back lifts it,
// if the engine is strong enough in this gear, and the rider holds it at that angle.
// push: engine force compared with the force that makes the front wheel weightless.
function stepWheelie(bike, push, pull, brake, cfg, dt) {
  let target = 0;
  if (brake < 0.05) {
    const upright = clamp(1 - Math.abs(bike.lean) / (35 * RAD), 0, 1);
    const moving = clamp((bike.speed * 3.6 - 20) / 30, 0, 1);
    target = pull
      ? cfg.maxWheelie * moving * clamp((push - 0.6) / 0.3, 0, 1)
      // Over a fast crest the front floats higher.
      : cfg.frontLift * clamp((push - 1) / 0.3, 0, 1) * (1 + 2 * clamp(1 - bike.load, 0, 1));
    target *= upright * RAD;
  }
  const k = cfg.wheelieSpeed;
  bike.wheelieRate += (k ** 2 * (target - bike.wheelie) - 2 * k * bike.wheelieRate) * dt;
  bike.wheelie += bike.wheelieRate * dt;
  if (bike.wheelie < 0) { bike.wheelie = 0; bike.wheelieRate = 0; }   // back on the road
}

// Clutch held in: nothing connects the engine to the wheel. It races up with the gas and
// falls back by itself. Both speeds were measured on a real Ninja H2.
function revFreely(bike, throttle, cfg, dt) {
  if (bike.rpm >= cfg.redlineRpm) bike.fuelCut = true;
  else if (bike.rpm < cfg.redlineRpm - cfg.limiterDrop) bike.fuelCut = false;
  const rise = bike.fuelCut ? 0 : throttle * cfg.revUp;
  bike.rpm = clamp(bike.rpm + (rise - cfg.revDown * bike.rpm) * dt, cfg.idleRpm, cfg.redlineRpm);
}

// The suspension. Each wheel follows the road and pushes its end of the bike up through a
// spring and a damper. Over a crest the road falls away, the springs relax and the tyres
// press less; when they stop pressing, the bike flies.
// ground: road height under each wheel. push: acceleration, which lifts the front end.
function stepSuspension(bike, ground, push, cfg, dt) {
  const { front, rear } = ground;
  const frontShare = cfg.cgToRear / cfg.wheelbase;       // part of the weight on the front wheel
  // Weight moving to the back, or to the front under braking. It can never take all of it.
  const most = 0.85 * GRAVITY * Math.min(bike.load, 1);
  const shift = clamp(push * cfg.cgHeight / cfg.wheelbase, -most * (1 - frontShare), most * frontShare);
  const end = (height, rate, road, oldRoad) => {
    const squeeze = road - height;
    const stop = Math.max(0, squeeze - cfg.springTravel) * 6;            // almost out of travel
    const closing = (road - oldRoad) / dt - rate;                        // the damper is softer when squeezed
    const damper = 2 * cfg.springDamping * (closing > 0 ? 0.6 : 1) * cfg.springRate * closing;
    // A tyre can push on the road but never pull.
    return Math.max(0, GRAVITY + cfg.springRate ** 2 * (squeeze + stop) + damper);
  };
  const pushFront = end(bike.bodyFront, bike.bodyFrontRate, front, bike.roadFront);
  const pushRear = end(bike.bodyRear, bike.bodyRearRate, rear, bike.roadRear);
  bike.bodyFrontRate += (pushFront - GRAVITY + shift / frontShare) * dt;
  bike.bodyRearRate += (pushRear - GRAVITY - shift / (1 - frontShare)) * dt;
  bike.bodyFront += bike.bodyFrontRate * dt;
  bike.bodyRear += bike.bodyRearRate * dt;
  bike.wheelFront = Math.max(front, bike.bodyFront - cfg.wheelDrop);
  bike.wheelRear = Math.max(rear, bike.bodyRear - cfg.wheelDrop);
  bike.roadFront = front;
  bike.roadRear = rear;

  // Rubber needs a moment to grip again, so tiny ripples do not shake the tyres loose.
  const pressing = (frontShare * pushFront + (1 - frontShare) * pushRear) / GRAVITY;
  bike.load += (Math.min(pressing, 2) - bike.load) * (1 - Math.exp(-dt / 0.03));
  bike.airborne = pressing === 0;
}

// Slides. The tyres share one amount of grip between turning, power and brakes. Asking for
// more makes the back wheel step out, and it keeps going as long as you keep asking. Ease
// off and it swings back. asked: 1 = all the grip there is. The rider always catches it:
// falling off comes later, together with crashes.
function stepSlide(bike, asked, cfg, dt) {
  const over = bike.airborne || bike.speed < 2 ? 0 : clamp((asked - 1) / 0.5, 0, 1);
  bike.spin += (over - bike.spin) * (1 - Math.exp(-dt / 0.06));
  // Leaned over it swings to the outside. Upright it only snakes a little from side to side.
  const lean = clamp(bike.lean / (18 * RAD), -1, 1);
  const way = lean + (1 - Math.abs(lean)) * 0.25 * Math.sin(bike.travelled * 0.35);
  const k = cfg.slideReturn;
  bike.slideRate += (bike.spin * way * cfg.slidePush - k ** 2 * bike.slide
    - 2 * cfg.slideDamping * k * bike.slideRate) * dt;
  bike.slide += bike.slideRate * dt;
  const most = cfg.maxSlide * RAD;
  if (Math.abs(bike.slide) > most) { bike.slide = clamp(bike.slide, -most, most); bike.slideRate = 0; }
}

const FLAT = { front: 0, rear: 0, slope: 0 };

// input: { throttle: 0..1, brake: 0..1, steer: -1 (left) .. 1 (right), pull, clutch: true/false }
// pull = the rider pulls back on the bars. dt: seconds
// ground: { front, rear: road height under each wheel, slope: how steep it is }
export function stepBike(bike, input, cfg, dt, curvature = 0, ground = FLAT) {
  const { throttle, brake, steer = 0, pull = false, clutch = false } = input;
  const weight = cfg.mass * GRAVITY;
  const sideways = stepLean(bike, steer, curvature, cfg, dt);

  // Grip is shared: whatever cornering uses is not available for power or brakes.
  // Everything the tyres can do scales with how hard they press on the road.
  const pressing = weight * bike.load;
  const cornering = pressing * Math.tan(Math.abs(bike.lean));
  const gripLeft = Math.sqrt(Math.max(0, (cfg.tyreGrip * pressing) ** 2 - cornering ** 2));

  // 1. Engine speed. In 1st gear the clutch slips so we can pull away.
  const wheelRpm = rpmFromSpeed(bike.speed, bike.gear, cfg);
  const clutchRpm = bike.gear === 1
    ? cfg.idleRpm + throttle * (cfg.launchRpm - cfg.idleRpm)
    : cfg.idleRpm;
  const joined = Math.max(wheelRpm * (1 + cfg.spinRevs * bike.spin), clutchRpm);      // engine rpm with the clutch out
  let slipTorque = 0;
  if (clutch) {
    revFreely(bike, throttle, cfg, dt);
  } else {
    bike.fuelCut = false;
    if (bike.clutch) bike.clutchSlip = bike.rpm - joined;
    // Letting the clutch out pulls the two speeds together. A fast engine pushes the bike,
    // a slow one holds it back, because the engine is a heavy spinning wheel.
    if (bike.clutchSlip !== 0) {
      const change = Math.min(Math.abs(bike.clutchSlip), cfg.clutchBite * dt);
      slipTorque = Math.sign(bike.clutchSlip) * cfg.engineInertia * (change / dt) / RADS_TO_RPM;
      bike.clutchSlip -= Math.sign(bike.clutchSlip) * change;
    }
    bike.rpm = joined + bike.clutchSlip;
  }
  bike.clutch = clutch;

  // 2. Engine torque: pull from the throttle, minus engine braking.
  let torque = 0;
  if (bike.shiftTimer > 0) {
    bike.shiftTimer = Math.max(0, bike.shiftTimer - dt);
  } else if (!clutch) {
    const pull = bike.rpm < cfg.redlineRpm ? throttle * lookUp(bike.rpm, cfg.torqueCurve) : 0;
    const clutchClosed = wheelRpm > cfg.idleRpm;
    const resistance = clutchClosed
      ? (1 - throttle) * cfg.engineBrakeAtRedline * (bike.rpm / cfg.redlineRpm)
      : 0;
    torque = pull - resistance + slipTorque;
  }

  // 3. Torque becomes a push at the rear tyre, up to the point where the front wheel lifts.
  const wheelieForce = pressing * cfg.cgToRear / cfg.cgHeight;
  const engineForce = torque * totalRatio(bike.gear, cfg) * cfg.drivetrainEfficiency / cfg.wheelRadius;
  const driveForce = Math.max(Math.min(engineForce, wheelieForce, gripLeft), -gripLeft);
  bike.wheelieLimited = driveForce === wheelieForce;
  stepWheelie(bike, engineForce / Math.max(wheelieForce, 1), pull, brake, cfg, dt);

  // 4. Brakes, up to the point where the rear wheel lifts.
  const stoppieForce = pressing * (cfg.wheelbase - cfg.cgToRear) / cfg.cgHeight;
  const wantedBrake = brake * cfg.maxBrakeForce;
  const brakeForce = Math.min(wantedBrake, stoppieForce, gripLeft);
  bike.stoppieLimited = bike.speed > 0 && brakeForce === stoppieForce;
  bike.gripLimited = bike.speed > 0 && Math.max(engineForce, wantedBrake) > gripLeft
    && gripLeft < Math.min(wheelieForce, stoppieForce);

  // How much of the grip we are asking for, by turning and by power or brakes together.
  // The front brake alone does not push the back out, so brakes count less.
  const wheelPush = clamp(engineForce, 0, wheelieForce);   // more than this lifts the front instead
  const brakePush = 0.75 * Math.min(wantedBrake, stoppieForce);
  const asked = Math.hypot(cornering, Math.max(wheelPush, brakePush)) / Math.max(cfg.tyreGrip * pressing, 1);
  stepSlide(bike, asked, cfg, dt);

  // 5. Air drag grows with speed squared.
  const drag = 0.5 * cfg.airDensity * cfg.dragArea * bike.speed ** 2;
  const rolling = pressing * cfg.rollingResistance;
  const hill = weight * ground.slope;            // gravity pulls back uphill, and helps downhill

  // 6. acceleration = total force / mass, and never roll backwards.
  const oldSpeed = bike.speed;
  const scrub = pressing * 0.5 * Math.abs(Math.sin(bike.slide));   // going sideways costs speed
  const force = driveForce - brakeForce - scrub - drag - rolling - hill;
  bike.speed = Math.max(0, oldSpeed + (force / cfg.mass) * dt);
  bike.acceleration = (bike.speed - oldSpeed) / dt;

  // 7. Move.
  stepPosition(bike, sideways, curvature, cfg, dt);
  stepSuspension(bike, ground, bike.acceleration, cfg, dt);
}
