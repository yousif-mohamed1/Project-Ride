// The three views, and everything the camera does to make speed feel fast.
import * as THREE from 'three';
import { roadHeading, roadHeight, roadSlope } from './road.js';
import { lookAhead } from './corners.js';

const FAST = 83;            // m/s (300 km/h): effects are at full strength here
const ROAD_EDGE = 7.8;      // keep the camera inside the guard rails

// back / side / height: position from the bike in metres. look: height it aims at.
// fov: view angle when [stopped, at 300 km/h]. roll: how much it tips with the bike.
const CAMERAS = [
  { name: 'Chase', back: 4.3, side: 0, height: 1.75, look: 1.05, fov: [58, 92], roll: 0.05, shake: 1 },
  { name: 'Low', back: 2.9, side: 0.75, height: 0.42, look: 0.75, fov: [62, 100], roll: 0.2, shake: 1.3 },
  { name: 'Helmet', helmet: true, fov: [74, 104], roll: 0.12, shake: 0.6 },
];

export function createCameras(bike, feel) {
  const camera = new THREE.PerspectiveCamera(60, 1, 0.1, 700);
  const target = new THREE.Vector3();
  let current = 0;
  let turn = 0;
  let pull = 0;
  let lean = 0;
  let look = 0;
  let sit = 0;           // helmet view: 1 = head up under braking, -1 = tucked in
  let sideways = 1;      // 1 = right of the bike, -1 = left
  let time = 0;
  let hill = 0;          // slope of the road ahead, followed a little late
  let lift = 0;          // how high the bike is above the road
  let bump = 0;          // m/s, how fast the road throws the wheels up and down
  let tip = 0;           // the same, but the front against the back

  const hide = (hidden) => { for (const part of bike.hiddenInHelmet) part.visible = !hidden; };
  let fallen = false;

  function select(index) {
    current = index;
    hide(CAMERAS[current].helmet);
  }

  function update(view, dt) {
    // After a fall every camera watches the rider from behind.
    const cam = view.crash ? CAMERAS[0] : CAMERAS[current];
    if (fallen !== Boolean(view.crash)) { fallen = !fallen; hide(!fallen && cam.helmet); }
    const fast = Math.min(view.speed / FAST, 1);
    time += dt;

    // Follow the bike's direction a little late, and fall back under hard acceleration.
    turn += (view.heading - turn) * (1 - Math.exp(-11 * dt));
    pull += (THREE.MathUtils.clamp(view.acceleration * 0.05, -0.5, 0.5) - pull) * (1 - Math.exp(-4 * dt));

    // He follows the lean a little late, and looks into the bend before the bike gets there.
    lean += (view.lean - lean) * (1 - Math.exp(-14 * dt));
    const most = cam.helmet ? 0.5 : 0.35;
    look += (THREE.MathUtils.clamp(lookAhead(view.distance, view.speed, roadHeading), -most, most) - look) * (1 - Math.exp(-5 * dt));

    // Look along the road, uphill and downhill.
    hill += (roadSlope(view.distance + 6 + 0.25 * view.speed) - hill) * (1 - Math.exp(-7 * dt));
    const here = roadHeight(view.distance);
    lift += ((view.bodyFront + view.bodyRear) / 2 - here - lift) * (1 - Math.exp(-12 * dt));

    if (cam.helmet) {
      bike.root.updateMatrixWorld();
      // Just behind the visor. It moves only half as far sideways, so the bike stays in view.
      camera.position.copy(bike.head.position);
      camera.position.x *= 0.4;
      camera.position.z += 0.17;
      // Braking lifts the head, so the bike sinks out of view and you see more road.
      sit += ((view.braking ? view.brake : -0.5 * view.throttle) - sit) * (1 - Math.exp(-5 * dt));
      camera.position.y += 0.09 * sit;
      camera.position.z += 0.05 * sit;
      bike.body.localToWorld(camera.position);
      const facing = view.heading + 0.12 * lean + look + 0.65 * view.slide;   // look into the corner
      target.set(Math.sin(facing) * 10, -3.4 + 1.3 * sit + 10 * hill, -Math.cos(facing) * 10).add(camera.position);
    } else {
      const sin = Math.sin(turn);
      const cos = Math.cos(turn);
      const back = cam.back * (1 - 0.2 * fast) + pull;
      // Glide to the other side of the bike when the right-hand rail gets close.
      sideways += ((view.x > 4 ? -1 : 1) - sideways) * (1 - Math.exp(-2.5 * dt));
      const side = cam.side * sideways;
      // Follow the middle of the bike, not the tyres, or it swings like a pendulum.
      const shift = 0.55 * Math.sin(lean);
      camera.position.set(view.x - sin * back + cos * (side + shift), cam.height * (1 - 0.15 * fast), cos * back + sin * (side + shift));
      camera.position.x = THREE.MathUtils.clamp(camera.position.x, -ROAD_EDGE, ROAD_EDGE);
      camera.position.y += roadHeight(view.distance - back) - here + 0.6 * lift;
      target.set(view.x + cos * shift + Math.sin(turn + look) * 8, cam.look + 8 * hill + 0.6 * lift, sin * shift - Math.cos(turn + look) * 8);
    }

    // The camera shakes because the road shakes the wheels: every bump and ripple, harder when
    // you go faster. A slope moves the wheels too, but it is not a bump.
    const climb = view.speed * roadSlope(view.distance);
    const riding = view.crash ? 0 : feel.cameraShake * cam.shake;
    const soft = 1 - Math.exp(-dt / 0.012);
    bump += (riding * ((view.wheelFrontRate + view.wheelRearRate) / 2 - climb) - bump) * soft;
    tip += (riding * (view.wheelFrontRate - view.wheelRearRate) - tip) * soft;
    const limit = THREE.MathUtils.clamp;
    camera.position.y += limit(0.02 * bump, -0.03, 0.03);
    // Scraping the rail: several quick waves mixed together so it never looks regular.
    const strength = feel.cameraShake * cam.shake * (view.touchingRail ? 1.5 : 0);
    const wave = (a, b) => Math.sin(time * a) + 0.6 * Math.sin(time * b + 1);
    camera.position.y += 0.006 * strength * wave(71, 113);
    camera.lookAt(target);
    camera.rotateX(limit(0.004 * tip, -0.012, 0.012) + 0.0016 * strength * wave(83, 47));
    camera.rotateY(0.0012 * strength * wave(59, 97));
    camera.rotateZ(-cam.roll * lean + 0.002 * strength * wave(37, 67));

    camera.fov = cam.fov[0] + (cam.fov[1] - cam.fov[0]) * fast;
    camera.updateProjectionMatrix();
  }

  // Go to the next view and return its name.
  function next() {
    select((current + 1) % CAMERAS.length);
    return CAMERAS[current].name;
  }
  function choose(name) { select(Math.max(0, CAMERAS.findIndex((cam) => cam.name === name))); }
  return { camera, update, next, choose };
}
