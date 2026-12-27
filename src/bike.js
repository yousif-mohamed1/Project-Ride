// The motorcycle you see: simple shapes, but moving like a real machine.
import * as THREE from 'three';
import { lookUp } from './physics.js';
import { createRider } from './rider.js';
import { roadHeight } from './road.js';

const { clamp } = THREE.MathUtils;
const STEER_AXIS = [0, 0.98, -0.5];
const FORK_ANGLE = 0.36;        // radians the fork leans back
const SWINGARM_FRONT = 0.13;    // where the swingarm turns, behind the middle of the bike
const TYRE_ROUNDNESS = 0.075;   // radius of the tyre's round profile

export function createBike3D(cfg) {
  const root = new THREE.Group();
  const body = new THREE.Group();       // rides on the suspension; the wheels stay on the road
  const steering = new THREE.Group();   // bars and fork
  steering.position.set(...STEER_AXIS);
  const frame = new THREE.Group();      // everything that tips up in a wheelie
  root.add(frame);
  frame.add(body);
  body.add(steering);
  const lowerFork = new THREE.Group();  // slides with the front wheel
  steering.add(lowerFork);
  const swingarm = new THREE.Group();   // holds the back wheel
  swingarm.position.set(0, 0.43, SWINGARM_FRONT);
  body.add(swingarm);

  const paint = new THREE.MeshStandardMaterial({ color: 0xc4161c, roughness: 0.28, metalness: 0.35 });
  const dark = new THREE.MeshStandardMaterial({ color: 0x16181c, roughness: 0.6 });
  const gold = new THREE.MeshStandardMaterial({ color: 0xb08a3c, roughness: 0.35, metalness: 0.7 });
  const metal = new THREE.MeshStandardMaterial({ color: 0x777e88, roughness: 0.35, metalness: 0.7 });
  const glass = new THREE.MeshStandardMaterial({ color: 0x223044, roughness: 0.1, transparent: true, opacity: 0.4 });
  const lamp = new THREE.MeshBasicMaterial({ color: new THREE.Color(0xeaf2ff).multiplyScalar(8) });
  const tailMaterial = new THREE.MeshStandardMaterial({ color: 0x400000, emissive: 0xff1010 });

  const box = (parent, material, [w, h, d], [x, y, z], tilt = 0) => {
    const mesh = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), material);
    mesh.position.set(x, y, z);
    mesh.rotation.x = tilt;
    parent.add(mesh);
  };
  // A panel drawn from the side as [forwards, up] points, then given a width.
  const panel = (material, width, points) => {
    const bevel = 0.03;
    const shape = new THREE.Shape(points.map(([forward, up]) => new THREE.Vector2(forward, up)));
    const geometry = new THREE.ExtrudeGeometry(shape, {
      depth: width - 2 * bevel, bevelSize: bevel * 0.6, bevelThickness: bevel, bevelSegments: 3,
    });
    geometry.translate(0, 0, -(width / 2 - bevel)).rotateY(Math.PI / 2);
    body.add(new THREE.Mesh(geometry, material));
  };

  panel(paint, 0.32, [[-0.2, 0.44], [0.28, 0.36], [0.38, 0.56], [0.54, 0.76], [0.8, 0.86],
    [0.76, 0.96], [0.52, 1.04], [0.3, 0.9], [-0.05, 0.8], [-0.24, 0.62]]);                         // fairing
  panel(paint, 0.25, [[-0.12, 0.84], [0.3, 0.86], [0.34, 1.0], [0.15, 1.05], [-0.05, 0.99], [-0.17, 0.9]]); // tank
  panel(paint, 0.18, [[-0.12, 0.84], [-0.15, 0.9], [-0.52, 0.92], [-0.9, 1.08], [-0.93, 1.03], [-0.6, 0.84]]); // tail
  panel(glass, 0.24, [[0.72, 1.0], [0.5, 1.06], [0.4, 1.2], [0.45, 1.2], [0.6, 1.11]]);           // screen
  box(body, dark, [0.2, 0.05, 0.36], [0, 0.94, 0.33], 0.03);           // seat
  box(body, dark, [0.27, 0.3, 0.45], [0, 0.5, 0.05]);                  // engine
  box(body, metal, [0.1, 0.11, 0.42], [0.19, 0.5, 0.6], -0.25);        // exhaust
  for (const side of [-1, 1]) {
    box(swingarm, metal, [0.03, 0.07, 0.6], [side * 0.12, -0.03, 0.3], 0);  // turns up and down with the back wheel
    box(body, dark, [0.12, 0.02, 0.05], [side * 0.19, 0.49, 0.42]);        // foot peg
    box(body, lamp, [0.09, 0.03, 0.02], [side * 0.08, 0.9, -0.8], 0.4);    // headlights
    box(steering, dark, [0.2, 0.035, 0.035], [side * 0.24, 0, 0.03]);      // bars
    box(steering, gold, [0.05, 0.46, 0.055], [side * 0.1, -0.21, -0.075], FORK_ANGLE); // outer tubes of the fork
    box(lowerFork, metal, [0.036, 0.46, 0.04], [side * 0.1, -0.44, -0.16], FORK_ANGLE); // inner tubes, which slide into them
  }
  box(body, tailMaterial, [0.15, 0.04, 0.03], [0, 1.05, 0.94]);

  const wheels = [];
  for (const [z, width] of [[-cfg.wheelbase / 2, 0.06], [cfg.wheelbase / 2, 0.09]]) {
    const wheel = new THREE.Group();
    const tyre = new THREE.Mesh(new THREE.TorusGeometry(cfg.wheelRadius - width, width, 16, 48), dark);
    tyre.rotation.y = Math.PI / 2;
    wheel.add(tyre);
    for (let i = 0; i < 3; i++) {
      box(wheel, metal, [0.03, (cfg.wheelRadius - width) * 2, 0.035], [0, 0, 0], i * Math.PI / 3);
    }
    wheel.position.set(0, cfg.wheelRadius, z);
    frame.add(wheel);
    wheels.push(wheel);
  }

  const rider = createRider(body, (side, out) => out
    .set(side * 0.31, 0.02, 0.03).applyEuler(steering.rotation).add(steering.position));

  function update(view, dt) {
    const step = Math.min(dt, 1 / 30);
    const { lean, heading } = view;

    // Roll over the round edge of the tyre instead of spinning around a point on the road.
    const slide = -TYRE_ROUNDNESS * Math.sin(lean);
    // In a slide the bike swings around its front wheel, and the back steps out.
    const half = cfg.wheelbase / 2;
    const nose = heading + view.slide;
    root.position.set(
      view.x + slide * Math.cos(heading) + half * (Math.sin(heading) - Math.sin(nose)),
      TYRE_ROUNDNESS * (1 - Math.cos(lean)) + (view.wheelFront + view.wheelRear) / 2 - roadHeight(view.distance),
      slide * Math.sin(heading) - half * (Math.cos(heading) - Math.cos(nose)),
    );
    root.rotation.set(Math.atan2(view.wheelFront - view.wheelRear, cfg.wheelbase), -nose, -lean, 'YXZ');

    // Wheelie: turn everything around the middle of the back wheel.
    const rear = cfg.wheelbase / 2;
    const sin = Math.sin(view.wheelie);
    const cos = Math.cos(view.wheelie);
    frame.rotation.x = view.wheelie;
    frame.position.set(0, cfg.wheelRadius * (1 - cos) + rear * sin, rear * (1 - cos) - cfg.wheelRadius * sin);
    if (view.stoppie > 0) {                 // the same around the front wheel
      const s = Math.sin(view.stoppie);
      const c = Math.cos(view.stoppie);
      frame.rotation.x = -view.stoppie;
      frame.position.set(0, cfg.wheelRadius * (1 - c) + rear * s, -rear * (1 - c) + cfg.wheelRadius * s);
    }

    // The body moves on its springs, as worked out in physics.js. Cornering squeezes them too.
    const front = clamp(view.bodyFront - view.wheelFront, -0.12, 0.06);
    const back = clamp(view.bodyRear - view.wheelRear, -0.12, 0.06);
    body.position.y = (front + back) / 2;
    body.rotation.x = Math.atan2(front - back, cfg.wheelbase);
    lowerFork.position.set(0, -front, front * Math.tan(FORK_ANGLE));
    swingarm.rotation.x = Math.atan2(0.105 + back, cfg.wheelbase / 2 - SWINGARM_FRONT) - body.rotation.x;

    // At speed the real steering angle is under 1 degree, too small to see, so we show it larger.
    // In a slide the front wheel keeps pointing where the bike is going.
    const turned = clamp(view.steerAngle * lookUp(view.speed * 3.6, cfg.shownSteering) - view.slide + view.wobble, -0.45, 0.45);
    steering.rotation.y = -turned;
    const spin = -(view.travelled / cfg.wheelRadius) % (2 * Math.PI);
    wheels[0].rotation.set(spin, -turned, 0, 'YXZ');
    wheels[1].rotation.x = spin;

    tailMaterial.emissiveIntensity = view.braking ? 6 : 1.5;
    rider.update(view, step);
  }
  // Lying on its side, or tumbling. The origin is where the tyres touch the road, so a bike that is
  // not upright has to be lifted until nothing is below the road.
  // tip: how far it is still turned over its front or back wheel.
  function fall(yaw, roll, up, spin, tip) {
    const lift = 0.2 * Math.abs(Math.sin(roll)) + Math.max(0, -1.1 * Math.cos(roll));
    root.position.y += up + lift;
    root.rotation.set(0, root.rotation.y - yaw, -roll, 'YXZ');
    frame.rotation.x = tip;
    frame.position.set(0, 0.55 * (1 - Math.cos(tip)) + 0.5 * Math.abs(Math.sin(tip)), -0.55 * Math.sin(tip));
    body.position.y = body.rotation.x = 0;
    steering.rotation.y = -0.4;
    for (const wheel of wheels) wheel.rotation.x -= spin;
    tailMaterial.emissiveIntensity = 1.5;
  }
  const setPaint = (colour) => paint.color.setHex(colour);
  return { root, body, update, setPaint, fall, fallenRider: rider.fall, head: rider.head, hiddenInHelmet: rider.hiddenInHelmet };
}
