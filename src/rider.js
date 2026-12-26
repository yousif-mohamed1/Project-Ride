// A rider with joints. Hands stay on the bars and feet on the pegs, while the hips,
// chest and head move. Elbows and knees are worked out from that ("inverse kinematics"),
// which is how games fit an animated body onto a moving vehicle.
// All positions are relative to the upright bike: x = right, y = up, z = backwards.
import * as THREE from 'three';

const UP = new THREE.Vector3(0, 1, 0);
const LEG_OUT = new THREE.Vector3(-0.44, 0.42, 0.36);
const ON_GROUND = new THREE.Vector3(0.36, 0.1, 0.2);
const { clamp, lerp } = THREE.MathUtils;

// A limb that can be stretched between two points.
function limb(parent, material, startRadius, endRadius, flatten = 1) {
  const group = new THREE.Group();
  const tube = new THREE.Mesh(new THREE.CylinderGeometry(endRadius, startRadius, 1, 16), material);
  const start = new THREE.Mesh(new THREE.SphereGeometry(startRadius, 16, 12), material);
  const end = new THREE.Mesh(new THREE.SphereGeometry(endRadius, 16, 12), material);
  group.add(tube, start, end);
  group.scale.z = flatten;
  parent.add(group);
  const direction = new THREE.Vector3();
  group.between = (a, b) => {
    direction.subVectors(b, a);
    const length = direction.length();
    group.position.copy(a);
    group.quaternion.setFromUnitVectors(UP, direction.divideScalar(length));
    tube.scale.y = length;
    tube.position.y = length / 2;
    end.position.y = length;
  };
  return group;
}

// Where the elbow or knee goes: two bones of known length, bending towards "pole".
const line = new THREE.Vector3();
const bend = new THREE.Vector3();
function findJoint(out, from, to, upper, lower, pole) {
  line.subVectors(to, from);
  const distance = clamp(line.length(), 0.05, upper + lower - 0.001);
  line.normalize();
  const along = (upper ** 2 - lower ** 2 + distance ** 2) / (2 * distance);
  const out2 = Math.sqrt(Math.max(0, upper ** 2 - along ** 2));
  bend.copy(pole).addScaledVector(line, -pole.dot(line)).normalize();
  return out.copy(from).addScaledVector(line, along).addScaledVector(bend, out2);
}

export function createRider(bikeBody, handPosition) {
  const parent = new THREE.Group();      // the whole person: part of the bike, until a crash
  bikeBody.add(parent);
  const suit = new THREE.MeshStandardMaterial({ color: 0x2b303b, roughness: 0.55 });
  const panel = new THREE.MeshStandardMaterial({ color: 0xa8161b, roughness: 0.5 });
  const black = new THREE.MeshStandardMaterial({ color: 0x101216, roughness: 0.5 });
  const white = new THREE.MeshStandardMaterial({ color: 0xe9ecf1, roughness: 0.25 });

  const torso = limb(parent, suit, 0.155, 0.175, 0.8);
  const hump = new THREE.Mesh(new THREE.SphereGeometry(0.11, 16, 12), panel);
  hump.scale.set(0.8, 1.7, 0.7);
  parent.add(hump);

  const head = new THREE.Group();
  const shell = new THREE.Mesh(new THREE.SphereGeometry(0.14, 24, 18), white);
  shell.scale.set(0.92, 1, 1.12);
  const visor = new THREE.Mesh(new THREE.SphereGeometry(0.142, 24, 12, Math.PI * 1.12, Math.PI * 0.76, 1.15, 0.65), black);
  visor.scale.copy(shell.scale);
  head.add(shell, visor);
  parent.add(head);

  const sides = [-1, 1].map((side) => {
    const boot = new THREE.Mesh(new THREE.BoxGeometry(0.09, 0.09, 0.27), black);
    parent.add(boot);
    return {
      side, boot,
      upperArm: limb(parent, suit, 0.07, 0.05), foreArm: limb(parent, panel, 0.05, 0.042),
      glove: limb(parent, black, 0.045, 0.045),
      thigh: limb(parent, suit, 0.095, 0.07), shin: limb(parent, panel, 0.068, 0.05),
      shoulder: new THREE.Vector3(), elbow: new THREE.Vector3(), hand: new THREE.Vector3(),
      hip: new THREE.Vector3(), knee: new THREE.Vector3(), foot: new THREE.Vector3(),
    };
  });

  const hips = new THREE.Vector3();
  const chest = new THREE.Vector3();
  const spine = new THREE.Vector3();
  const pole = new THREE.Vector3();
  const knuckle = new THREE.Vector3();
  let hang = 0;      // -1..1: how far the body hangs off to the inside
  let crouch = 0;    // -1 sitting up to brake, 0 normal, 1 tucked behind the screen
  let legOut = 0;    // 0..1: left leg off the peg under hard braking
  let footDown = 0;  // 0..1: right foot on the ground when stopped

  // After a crash: limp, arms and legs loose. The hips are the centre and the spine points up;
  // the scene lays the whole person down. loose: 0 = lying still, 1 = tumbling.
  function fall(time, loose) {
    if (parent.parent !== null) parent.removeFromParent();
    const swing = (speed, shift) => loose * Math.sin(time * speed + shift);
    hips.set(0, 0, 0);
    chest.set(0.05 * swing(5, 0), 0.46, 0.06 * swing(4, 1));
    torso.between(hips, chest);
    hump.position.set(chest.x, chest.y + 0.05, chest.z + 0.13);
    hump.rotation.set(0, 0, 0);
    head.position.set(chest.x, chest.y + 0.26, chest.z - 0.03);
    head.rotation.set(0.25 * swing(6, 2), 0.3 * swing(5, 3), 0);
    for (const s of sides) {
      const { side } = s;
      s.shoulder.set(chest.x + side * 0.17, chest.y, chest.z);
      s.hand.set(side * (0.52 + 0.12 * swing(9, side)), chest.y + 0.12 + 0.3 * swing(7, 2 * side), 0.05 + 0.2 * swing(8, side));
      findJoint(s.elbow, s.shoulder, s.hand, 0.31, 0.3, pole.set(side * 0.3, -1, 0.2));
      s.upperArm.between(s.shoulder, s.elbow);
      s.foreArm.between(s.elbow, s.hand);
      s.glove.between(s.hand, knuckle.copy(s.hand).setX(s.hand.x + side * 0.05));
      s.hip.set(side * 0.1, -0.03, 0);
      s.foot.set(side * (0.24 + 0.1 * swing(6, side)), -0.74 + 0.08 * swing(7, side), 0.02 + 0.22 * swing(8, 3 * side));
      findJoint(s.knee, s.hip, s.foot, 0.42, 0.42, pole.set(side * 0.5, 0.1, -1));
      s.thigh.between(s.hip, s.knee);
      s.shin.between(s.knee, s.foot);
      s.boot.position.set(s.foot.x, s.foot.y - 0.04, s.foot.z - 0.07);
      s.boot.rotation.set(0.5, 0, 0);
    }
    return parent;
  }

  function update(view, dt) {
    if (parent.parent !== bikeBody) {                 // back on the bike
      bikeBody.add(parent);
      parent.position.set(0, 0, 0);
      parent.rotation.set(0, 0, 0);
      hang = crouch = legOut = footDown = 0;
    }
    // The rider moves first and the bike follows, so we use riderLean here, not lean.
    const ease = (speed) => 1 - Math.exp(-speed * dt);
    hang += (clamp(view.riderLean / 0.8, -1, 1) - hang) * ease(14);
    const tuck = view.braking ? -Math.min(1, 1.5 * view.brake) : clamp((view.speed - 15) / 30, 0, 1) * view.throttle;
    crouch += (tuck - crouch) * ease(view.braking ? 7 : 3);

    // Hard braking in a straight line: the leg swings out, then returns to lean in.
    const swinging = view.brake > 0.6 && view.speed > 14 && Math.abs(view.riderLean) < 0.3;
    legOut += ((swinging ? 1 : 0) - legOut) * ease(swinging ? 4 : 8);
    const stopped = view.speed < 1.5 && view.throttle < 0.05;
    footDown += ((stopped ? 1 : 0) - footDown) * ease(6);

    const angle = crouch > 0 ? lerp(0.87, 1.17, crouch) : lerp(0.87, 0.74, -crouch);
    hips.set(0.15 * hang + 0.08 * footDown, 1.03 - 0.03 * Math.abs(hang) - 0.07 * footDown, 0.36 + 0.05 * Math.max(0, crouch));
    spine.set(0.24 * hang, Math.cos(angle), -Math.sin(angle)).normalize();
    chest.copy(hips).addScaledVector(spine, 0.46);
    torso.between(hips, chest);
    hump.position.copy(chest).addScaledVector(spine, -0.06);
    hump.position.y += 0.12;
    hump.rotation.set(-angle, 0, 0);

    // Eyes level with the horizon, looking through the corner.
    head.position.copy(chest).addScaledVector(spine, 0.12);
    head.position.y += 0.15;
    head.position.x += 0.06 * hang;
    head.rotation.set(0.08, -0.45 * hang, 0.6 * view.lean, 'YXZ');

    for (const s of sides) {
      const { side } = s;
      const inside = Math.max(0, side * hang);       // 1 on the inside of the corner
      handPosition(side, s.hand);

      s.shoulder.set(chest.x + side * 0.17, chest.y - side * 0.05 * hang, chest.z);
      pole.set(side * (0.9 + 0.5 * inside), -0.7, 0.35);
      findJoint(s.elbow, s.shoulder, s.hand, 0.31, 0.3, pole);
      s.upperArm.between(s.shoulder, s.elbow);
      s.foreArm.between(s.elbow, s.hand);
      s.glove.between(s.hand, knuckle.copy(s.hand).setX(s.hand.x - side * 0.07));

      s.hip.set(hips.x + side * 0.1, hips.y - 0.03, hips.z - 0.02);
      s.foot.set(side * 0.19, 0.53, 0.44);
      if (side < 0) s.foot.lerp(LEG_OUT, legOut);
      else s.foot.lerp(ON_GROUND, footDown);
      pole.set(side * (0.2 + 1.5 * inside), 0.15, -1);   // the inside knee opens out
      findJoint(s.knee, s.hip, s.foot, 0.42, 0.42, pole);
      s.thigh.between(s.hip, s.knee);
      s.shin.between(s.knee, s.foot);
      s.boot.position.set(s.foot.x, s.foot.y - 0.05, s.foot.z - 0.07);
      s.boot.rotation.set(-0.35 * (side > 0 ? 1 - footDown : 1), -side * 0.5 * inside, 0);
    }
  }
  return { update, fall, head, hiddenInHelmet: [torso, hump, head] };
}
