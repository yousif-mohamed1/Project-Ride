// Draws the speed signs before tight corners, and the arrow boards on the outside of them.
// They shine back in the headlight like real road signs.
import * as THREE from 'three';
import { roadSigns } from './corners.js';
import { LAP } from './road.js';

const BEHIND_RAIL = 9;      // m from the middle of the road

// place(object, distance, x, up): puts something on the road, false if that road is not drawn now.
export function createSigns(cfg, place) {
  const group = new THREE.Group();
  const { signs, boards } = roadSigns(cfg);
  const metal = new THREE.MeshStandardMaterial({ color: 0x8b929c, roughness: 0.5, metalness: 0.5 });
  const spot = new THREE.Object3D();

  const many = (geometry, material, count) => {
    const mesh = new THREE.InstancedMesh(geometry, material, count);
    mesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
    mesh.frustumCulled = false;
    group.add(mesh);
    return mesh;
  };
  const face = (picture) => new THREE.MeshBasicMaterial({ map: picture, side: THREE.DoubleSide });
  const arrows = { 1: many(new THREE.PlaneGeometry(1.1, 1.1), face(arrowPicture(1)), boards.length),
    [-1]: many(new THREE.PlaneGeometry(1.1, 1.1), face(arrowPicture(-1)), boards.length) };
  const posts = many(new THREE.CylinderGeometry(0.05, 0.05, 2), metal, boards.length + 2 * signs.length);

  // One on each side of the road, so a truck cannot hide it.
  const plates = signs.flatMap((sign) => {
    const material = face(speedPicture(sign.side, sign.safe));
    return [-1, 1].map((edge) => {
      const mesh = new THREE.Mesh(new THREE.PlaneGeometry(1.7, 2.3), material);
      group.add(mesh);
      return { mesh, at: sign.at, x: edge * BEHIND_RAIL };
    });
  });

  function update(distance) {
    // The road repeats: use the copy of each sign that is closest to the bike.
    const near = (at) => at + LAP * Math.round((distance - at) / LAP);
    let postCount = 0;
    const post = (at, x, up) => {
      if (!place(spot, near(at), x, up)) return;
      spot.updateMatrix();
      posts.setMatrixAt(postCount++, spot.matrix);
    };
    const counts = { 1: 0, [-1]: 0 };
    for (const { at, side, turn } of boards) {
      if (!place(spot, near(at), -side * BEHIND_RAIL, 1.75)) continue;
      spot.rotation.y += side * turn;               // towards the riders who arrive
      spot.updateMatrix();
      arrows[side].setMatrixAt(counts[side]++, spot.matrix);
      post(at, -side * (BEHIND_RAIL + 0.05), 0.7);
    }
    for (const { mesh, at, x } of plates) {
      mesh.visible = place(mesh, near(at), x, 2.9);
      if (mesh.visible) post(at, x, 1);
    }
    for (const side of [1, -1]) {
      arrows[side].count = counts[side];
      arrows[side].instanceMatrix.needsUpdate = true;
    }
    posts.count = postCount;
    posts.instanceMatrix.needsUpdate = true;
  }
  return { group, update };
}

function picture(width, height, draw) {
  const canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  draw(canvas.getContext('2d'));
  const texture = new THREE.CanvasTexture(canvas);
  texture.colorSpace = THREE.SRGBColorSpace;
  texture.anisotropy = 8;
  return texture;
}

function arrowPicture(side) {
  return picture(128, 128, (ctx) => {
    ctx.fillStyle = '#ffc61a';
    ctx.fillRect(0, 0, 128, 128);
    if (side < 0) { ctx.translate(128, 0); ctx.scale(-1, 1); }
    ctx.fillStyle = '#101010';
    ctx.beginPath();
    for (const [x, y] of [[22, 10], [62, 10], [106, 64], [62, 118], [22, 118], [66, 64]]) ctx.lineTo(x, y);
    ctx.fill();
  });
}

function speedPicture(side, safe) {
  return picture(256, 346, (ctx) => {
    ctx.fillStyle = '#ffc61a';
    ctx.fillRect(0, 0, 256, 346);
    ctx.strokeStyle = '#101010';
    ctx.lineWidth = 8;
    ctx.strokeRect(10, 10, 236, 326);
    ctx.fillStyle = '#101010';
    ctx.textAlign = 'center';
    ctx.font = '800 112px "Segoe UI", sans-serif';
    ctx.fillText(safe, 128, 292);
    ctx.font = '700 30px "Segoe UI", sans-serif';
    ctx.fillText('km/h', 128, 325);
    if (side < 0) { ctx.translate(256, 0); ctx.scale(-1, 1); }
    // An arrow that goes up and then bends to the right.
    ctx.lineWidth = 26;
    ctx.beginPath();
    ctx.moveTo(84, 190);
    ctx.quadraticCurveTo(84, 82, 160, 82);
    ctx.stroke();
    ctx.beginPath();
    for (const [x, y] of [[152, 42], [212, 82], [152, 122]]) ctx.lineTo(x, y);
    ctx.fill();
  });
}
