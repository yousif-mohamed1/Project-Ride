// Motorcycle physics. Nothing here knows about graphics,
// so it can be tested alone and later moved to another engine.

import { tyreGrip, slipFor } from './tyre.js';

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
    wobble: 0,        // radians the front wheel shakes to the side
    wobbleRate: 0,
    slip: 0,          // m/s the back tyre turns faster than the road (minus = it drags)
    bend: 0,          // how far the back tyre's rubber is bent sideways, as slip
    traction: 1,      // 0..1, engine power that traction control lets through
    push: 0,          // m/s^2, smoothed acceleration that moves the weight between the wheels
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

// direction: +1 = up, -1 = down. Any gear, any time, as many as you like. Too low a gear
// does not break anything: the engine is dragged round and slows the bike (see stepBike).
// Returns true if the gear changed.
export function shift(bike, direction, cfg) {
  const next = bike.gear + direction;
  if (next < 1 || next > cfg.gears.length) return false;
  bike.gear = next;
  bike.shiftTimer = cfg.shiftTime;
  return true;
}

const clamp = (value, min, max) => Math.min(max, Math.max(min, value));

// How hard a lean turns the bike, compared with gravity. For a bike on thin wheels this is
// tan(lean). Real tyres are round and wide: leaning moves the point that touches the road to
// the inside, so the weight has less leverage and the bike must lean further for a corner.
// The spinning wheels also try to stand the bike up in a corner, which adds a little more.
export function turnFor(lean, cfg) {
  const above = cfg.cgHeight - cfg.tyreRound;
  return above * Math.sin(lean) / (cfg.tyreRound + above * Math.cos(lean)) / wheelsStandUp(cfg);
}

const wheelsStandUp = (cfg) =>
  1 + (cfg.frontWheelInertia + cfg.wheelInertia) / (cfg.wheelRadius * cfg.mass * cfg.cgHeight);

// The other way round: the lean this turn needs.
export function leanFor(turn, cfg) {
  const thin = Math.atan(turn * wheelsStandUp(cfg));
  return thin + Math.asin(cfg.tyreRound * Math.sin(thin) / (cfg.cgHeight - cfg.tyreRound));
}

// Balance. A bike is an upside-down pendulum: gravity pulls it further over,
// and turning pushes it back up. The rider balances the two by steering.
// Returns the sideways acceleration in m/s^2 (positive = right).
function stepLean(bike, steer, curvature, cfg, dt) {
  const speed = bike.speed;
  // Over a crest the bike gets light, so a lean turns it less. In a dip it turns more.
  const pressed = GRAVITY * bike.load;
  const maxSideways = Math.min(cfg.tyreGrip * GRAVITY, speed ** 2 * cfg.tightestTurn);

  const mix = (from, to, share) => from + (to - from) * share;

  // 1. The lean the rider aims for. In a steady corner: turnFor(lean) = v^2 / (radius x g).
  const kmh = speed * 3.6;
  const topLean = Math.min(
    cfg.maxLean + (cfg.maxLeanFast - cfg.maxLean) * clamp((speed - 55) / 28, 0, 1),
    lookUp(kmh, cfg.slowLean),
  );
  const leanLimit = Math.min(topLean * RAD, leanFor(maxSideways / GRAVITY, cfg));
  const ridden = Math.sign(steer) * Math.abs(steer) ** cfg.tapSoftness * leanLimit;
  const roadLean = cfg.corneringAssist * leanFor(speed ** 2 * curvature / GRAVITY, cfg);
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
  // A spinning wheel is a gyroscope: tipping it takes a torque of inertia x spin x roll rate.
  // The rider's strength is limited, so the faster the wheels spin, the slower the bike rolls,
  // and a quick flip suffers more than a calm turn-in.
  const gyroscope = cfg.frontWheelInertia * speed / cfg.wheelRadius * pace * RAD;
  const rollRate = Math.min(pace / (1 + gyroscope / cfg.riderStrength), lookUp(kmh, cfg.slowRollRate))
    * (1 - 0.6 * inTheAir);
  const rollStep = rollRate * RAD * dt;
  const riderMove = clamp(target - bike.riderLean, -rollStep, rollStep);
  bike.riderLean += riderMove;
  // Feedforward: we know how fast the rider is moving, so the bike need not wait for an error.
  const expectedRate = cfg.anticipation * riderMove / dt;
  const wantedRoll = cfg.balance ** 2 * (bike.riderLean - bike.lean)
    + 2 * cfg.balance * (expectedRate - bike.leanRate);

  // 3. The turn that produces it. To lean right, this first steers LEFT: countersteering.
  const steadySideways = GRAVITY * turnFor(bike.lean, cfg);
  const wantedSideways = steadySideways - cfg.rollHeight * wantedRoll / Math.cos(bike.lean);
  // On the path of the bike we soften that wrong-way push. At full strength it delays every
  // turn, and it fights the straightening assist until the bike weaves down the road.
  // Slow bikes get none of it: there it would kick the bike the wrong way before every turn.
  const countersteer = lookUp(kmh, cfg.slowCountersteer) * (wantedSideways - steadySideways);
  const limited = (value) => clamp(value, -maxSideways, maxSideways);
  const sideways = limited(steadySideways + cfg.countersteer * countersteer) * pressed / GRAVITY;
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
  return Math.sqrt(0.95 * GRAVITY * turnFor(lean, cfg) / Math.abs(curvature));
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
      ? cfg.maxWheelie * moving * clamp((push - 0.7) / 0.2, 0, 1)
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
// ground: road height under each wheel. push: acceleration and wind, which lift the front end.
// drive: the push of the back tyre. lift: the air under the front. All three as accelerations.
function stepSuspension(bike, ground, push, drive, lift, cfg, dt) {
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
  // On the gas the chain pulls the back wheel down and holds the back up, against the weight that
  // moves there. squat above 1: the back sinks. Below 1: it rises. It changes as the spring moves.
  const squat = cfg.squatRatio + 3.2 * clamp(rear - bike.bodyRear, -0.05, 0.05);
  const toRear = shift / (1 - frontShare);
  const chain = Math.max(drive, 0) * cfg.cgHeight / cfg.wheelbase / (1 - frontShare) / squat;
  // In a corner the springs carry more than the weight, so the whole bike sits lower.
  const heavier = 1 / Math.cos(Math.min(Math.abs(bike.lean), 60 * RAD));
  const down = GRAVITY * (1 + (heavier - 1) * Math.min(bike.load, 1));
  const lifted = lift / frontShare;
  bike.bodyFrontRate += (pushFront - down + shift / frontShare + lifted) * dt;
  bike.bodyRearRate += (pushRear - down - toRear + chain) * dt;
  bike.bodyFront += bike.bodyFrontRate * dt;
  bike.bodyRear += bike.bodyRearRate * dt;
  bike.wheelFront = Math.max(front, bike.bodyFront - cfg.wheelDrop);
  bike.wheelRear = Math.max(rear, bike.bodyRear - cfg.wheelDrop);
  bike.roadFront = front;
  bike.roadRear = rear;

  // Rubber needs a moment to grip again, so tiny ripples do not shake the tyres loose.
  const pressing = (frontShare * (pushFront + (pushFront > 0 ? lifted : 0))
    + (1 - frontShare) * (pushRear + (pushRear > 0 ? chain : 0))) / down;
  bike.load += (Math.min(pressing, 2) - bike.load) * (1 - Math.exp(-dt / 0.03));
  bike.airborne = pushFront === 0 && pushRear === 0;
}

// The back tyre. It drives the bike and holds the back in the corner, both with the same
// rubber. engineForce: what the engine asks for (minus = engine braking). brakeForce: the
// rear brake. load: weight on this tyre, in newtons. wet: grip here compared with the rest.
// Returns the drive and the sideways force it really gives.
function stepBackTyre(bike, throttle, engineForce, brakeForce, load, wet, spinning, cfg, dt) {
  const speed = Math.max(bike.speed, 3);
  const turning = turnFor(bike.lean, cfg);            // sideways force needed, compared with the load
  const share = Math.min(Math.abs(turning) / cfg.tyreGrip, 0.985);

  // 1. Traction control and slipper clutch: electronics that ease off when it slips too much.
  //    Leaning changes how much is allowed. Half gas allows less than full gas.
  const room = 1 + (cfg.leanSlip - 1) * share ** 2;
  const allowed = room * (engineForce > 0 ? cfg.tractionSlip * (0.3 + 0.7 * throttle) : cfg.engineBrakeSlip);
  const slipping = Math.sign(engineForce) * bike.slip / speed;
  const cut = clamp(1 - (slipping - allowed) / (0.5 * allowed), 0, 1);
  bike.traction += (cut - bike.traction) * (1 - Math.exp(-dt / 0.02));
  const asked = engineForce * bike.traction - brakeForce;

  // 2. How far the rubber is slipping, forwards and sideways together.
  const forwards = bike.slip / speed;
  const leaning = Math.sign(turning) * slipFor(share, cfg);         // the slip a steady corner needs
  // Leaning grips at once. A slide first has to bend the rubber, which takes a short distance.
  const stepped = bike.slide + cfg.wheelbase * bike.slideRate / Math.max(speed, 6);
  bike.bend += (stepped - bike.bend) * (1 - Math.exp(-speed * dt / lookUp(speed * 3.6, cfg.tyreBend)));
  const across = leaning + bike.bend;
  const total = Math.hypot(forwards, across, 1e-4);
  const force = load * wet * tyreGrip(total, cfg) / total;          // newtons for each unit of slip

  // 3. The wheel speeds up when the engine asks for more than the tyre can give.
  bike.slip = (bike.slip + asked * dt / spinning) / (1 + force / speed * dt / spinning);
  bike.slip = Math.max(bike.slip, -bike.speed);                     // locked, not turning backwards
  const drive = force * bike.slip / speed;
  const sideways = force * across;

  // 4. If it cannot hold the back in the corner, the back moves out until it can.
  const missing = turning + 0.012 * Math.sin(bike.travelled * 0.35) - sideways / load;
  bike.slideRate += (GRAVITY * missing / cfg.wheelbase - cfg.catchSlide * bike.slide - 3 * bike.slideRate) * dt;
  // Rolling a bike with spinning wheels also twists it a little towards that side.
  const twist = (cfg.frontWheelInertia + cfg.wheelInertia) * bike.speed / cfg.wheelRadius * bike.leanRate;
  bike.slideRate += twist * GRAVITY / (load * cfg.wheelbase ** 2) * dt;
  // The tyre pushes at the road, far below the weight. If it grips again in the middle of a
  // slide it pushes too hard and throws the bike upright: the start of a "high side".
  // Only a real slide does this. The tiny ripples of the road never lean the bike.
  const sliding = clamp((Math.abs(bike.slide) - 0.5 * RAD) / (1.5 * RAD), 0, 1);
  const lever = cfg.cgHeight / (cfg.cgHeight ** 2 + cfg.rollSize ** 2);
  bike.leanRate += sliding * GRAVITY * missing * (1 - cfg.cgToRear / cfg.wheelbase) * lever * dt;
  const beyond = Math.abs(bike.slide) - cfg.maxSlide * RAD;
  if (beyond > 0) bike.slideRate -= (Math.sign(bike.slide) * beyond * 300 + 12 * bike.slideRate) * dt;
  bike.slide += bike.slideRate * dt;
  return { drive, sideways };
}

// Rolling resistance of the tyres, compared with the weight. It grows with speed, because the
// rubber is squeezed more often. Measured by K. Cooper, printed in Cossalter's book.
export function rollingResistance(kmh, cfg) {
  const p = cfg.tyrePressure;
  return kmh < 165
    ? 0.0085 + 0.018 / p + 1.59e-6 / p * kmh ** 2
    : 0.018 / p + 2.91e-6 / p * kmh ** 2;
}

// The front wheel can shake around the steering axis, about 8 times a second: a wobble. The tyre
// pulls it straight like a spring and the steering damper calms it. A wheel in the air has no
// spring, so it drifts to one side, and when it lands the bars shake: a "kick back".
function stepWobble(bike, frontLoad, cfg, dt) {
  const speed = Math.max(bike.speed, 3);
  const caster = Math.cos(cfg.casterAngle * RAD);
  const stiff = cfg.frontStiffness * frontLoad * cfg.trail;                // Nm for each radian
  const damping = cfg.steeringDamper + stiff * cfg.trail / speed;
  const rough = 3 * Math.min(bike.speed / 30, 1) * Math.sin(bike.travelled * 0.11);   // uneven road, in Nm
  bike.wobbleRate = (bike.wobbleRate + (rough - stiff * caster * bike.wobble) / cfg.steerInertia * dt)
    / (1 + damping / cfg.steerInertia * dt);
  bike.wobble = clamp(bike.wobble + bike.wobbleRate * dt, -0.15, 0.15);
}

const FLAT = { front: 0, rear: 0, slope: 0, waterFront: 0, waterRear: 0 };

// input: { throttle: 0..1, brake: 0..1, steer: -1 (left) .. 1 (right), pull, clutch: true/false }
// pull = the rider pulls back on the bars. dt: seconds
// ground: { front, rear: road height under each wheel, slope: how steep it is,
//           waterFront, waterRear: 0..1, puddles }
export function stepBike(bike, input, cfg, dt, curvature = 0, ground = FLAT) {
  const { throttle, brake, steer = 0, pull = false, clutch = false } = input;
  const weight = cfg.mass * GRAVITY;
  const wantedSideways = stepLean(bike, steer, curvature, cfg, dt);

  // Weight on each tyre. Gas moves it to the back, braking to the front.
  const lift = 0.5 * cfg.airDensity * cfg.liftArea * bike.speed ** 2;   // air under the bike takes weight off
  const pressing = Math.max(weight * bike.load - lift, 1);
  const frontShare = cfg.cgToRear / cfg.wheelbase;
  bike.push += (bike.acceleration - bike.push) * (1 - Math.exp(-dt / 0.03));
  const wind = 0.5 * cfg.airDensity * cfg.dragArea * bike.speed ** 2;   // pushes on the rider, high up
  const moved = (cfg.mass * bike.push + wind) * cfg.cgHeight / cfg.wheelbase;
  const rearLoad = clamp(pressing * (1 - frontShare) + moved, 0.03 * pressing, pressing);
  const frontLoad = pressing - rearLoad;
  // Water: the faster you hit a puddle, the less time it has to get out of the way, until the
  // tyre floats on it. The front tyre clears part of the water for the back one.
  const puddle = (water = 0) => 1 - (1 - lookUp(bike.speed * 3.6, cfg.puddleGrip)) * water;
  const frontGrip = cfg.tyreGrip * puddle(ground.waterFront);

  // 1. Engine speed. In 1st gear the clutch slips so we can pull away.
  const wheelRpm = rpmFromSpeed(bike.speed, bike.gear, cfg);
  const clutchRpm = bike.gear === 1
    ? cfg.idleRpm + throttle * (cfg.launchRpm - cfg.idleRpm)
    : cfg.idleRpm;
  const joined = Math.max(rpmFromSpeed(bike.speed + bike.slip, bike.gear, cfg), clutchRpm);      // engine rpm with the clutch out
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
    bike.rpm = Math.min(joined + bike.clutchSlip, cfg.redlineRpm * 1.04);
  }
  bike.clutch = clutch;

  // 2. Engine torque: pull from the throttle, minus engine braking.
  // A gear that is too low spins the engine past its redline: no power, and a lot of drag.
  const overRev = clamp((joined / cfg.redlineRpm - 1) / 0.03, 0, 1);
  let torque = 0;
  if (bike.shiftTimer > 0) {
    bike.shiftTimer = Math.max(0, bike.shiftTimer - dt);
  } else if (!clutch) {
    const pull = bike.rpm < cfg.redlineRpm ? throttle * lookUp(bike.rpm, cfg.torqueCurve) : 0;
    const clutchClosed = wheelRpm > cfg.idleRpm;
    const resistance = clutchClosed
      ? Math.max(1 - throttle, overRev) * cfg.engineBrakeAtRedline * (bike.rpm / cfg.redlineRpm)
        + overRev * cfg.overRevBrake
      : 0;
    torque = pull - resistance + slipTorque;
  }

  // 3. Brakes. The best split follows the weight: hard braking on a dry road leaves almost
  //    nothing for the back wheel, but in the rain it does a real part of the work.
  //    The rider stops squeezing when the back wheel lifts, and ABS when the front would slide.
  const stoppieForce = pressing * (1 - frontShare) * cfg.wheelbase / cfg.cgHeight;
  const turning = Math.abs(turnFor(bike.lean, cfg));
  const wantedBrake = Math.min(brake * cfg.maxBrakeForce, stoppieForce);
  const rearBrake = bike.speed > 0.5 ? Math.min(0.8 * wantedBrake * rearLoad / pressing,
    0.8 * rearLoad * Math.sqrt(Math.max(0, cfg.tyreGrip ** 2 - turning ** 2))) : 0;
  const frontLimit = frontLoad * Math.sqrt(Math.max(0, frontGrip ** 2 - turning ** 2));
  const frontBrake = Math.min(wantedBrake - rearBrake, frontLimit);

  // 4. The engine turns the back wheel, and only the back wheel pushes the bike. More push than
  //    the weight can hold down lifts the front, and the rider does not let it go over.
  const wheelieForce = pressing * cfg.cgToRear / cfg.cgHeight;
  // Part of the torque goes into spinning up the wheel and the engine itself. In a low gear the
  // engine turns many times for each turn of the wheel, so there it costs the most.
  const linked = !clutch && bike.shiftTimer === 0 && joined > clutchRpm;
  const spinning = (cfg.wheelInertia + (linked ? cfg.engineInertia * totalRatio(bike.gear, cfg) ** 2 : 0))
    / cfg.wheelRadius ** 2;
  const engineForce = torque * totalRatio(bike.gear, cfg) * cfg.drivetrainEfficiency / cfg.wheelRadius
    - spinning * bike.push;
  const back = stepBackTyre(bike, throttle, Math.min(engineForce, wheelieForce), rearBrake, rearLoad,
    puddle((1 - cfg.waterCleared) * (ground.waterRear ?? 0)), spinning, cfg, dt);
  stepWheelie(bike, engineForce * bike.traction / wheelieForce, pull, brake, cfg, dt);

  bike.wheelieLimited = engineForce > wheelieForce && bike.traction > 0.9;
  bike.stoppieLimited = bike.speed > 0 && brake > 0 && wantedBrake === stoppieForce;
  bike.gripLimited = bike.speed > 0
    && (bike.traction < 0.7 || (brake > 0 && frontBrake === frontLimit && frontLimit < stoppieForce));

  // The path of the bike: each end turns as much as its own tyre holds. A front that slides
  // runs wide, and so does a back that has stepped out.
  let held = 1;
  if (turning > 0.05) {
    const front = Math.sqrt(Math.max(0, frontGrip ** 2 - (frontBrake / Math.max(frontLoad, 1)) ** 2)) / turning;
    const rear = Math.abs(back.sideways) / (rearLoad * turning);
    held = frontShare * Math.min(front, 1) + (1 - frontShare) * Math.min(rear, 1);
  }
  const sideways = wantedSideways * held;
  bike.sideways = sideways;

  // 5. Air drag grows with speed squared.
  const drag = wind;
  const rolling = pressing * rollingResistance(bike.speed * 3.6, cfg);
  const hill = weight * ground.slope;            // gravity pulls back uphill, and helps downhill

  // 6. acceleration = total force / mass, and never roll backwards.
  const oldSpeed = bike.speed;
  const scrub = back.sideways * Math.sin(bike.slide);            // going sideways costs speed
  const force = back.drive * Math.cos(bike.slide) - frontBrake - scrub - drag - rolling - hill;
  bike.speed = Math.max(0, oldSpeed + force / (cfg.mass + cfg.frontWheelInertia / cfg.wheelRadius ** 2) * dt);
  bike.acceleration = (bike.speed - oldSpeed) / dt;

  // 7. Move.
  stepPosition(bike, sideways, curvature, cfg, dt);
  stepWobble(bike, bike.wheelie > 0.01 ? 0 : frontLoad * Math.min(bike.load, 1), cfg, dt);
  stepSuspension(bike, ground, bike.acceleration + wind / cfg.mass, back.drive / cfg.mass, lift / cfg.mass, cfg, dt);
}
