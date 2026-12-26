// Draws the traffic: cars, vans and trucks made of simple shapes, with working lights.
import * as THREE from 'three';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';

const MOST = 32;
const PAINTS = [0xd8dce2, 0x14171c, 0x6d747e, 0x9aa1ab, 0x20365c, 0x7c1518, 0xe9ebee, 0x2c4a3a];

// A slab drawn from the side as [forwards, up] points, then given a width.
function slab(width, points, bevel = 0.08) {
  const shape = new THREE.Shape(points.map(([forward, up]) => new THREE.Vector2(forward, up)));
  const geometry = new THREE.ExtrudeGeometry(shape, {
    depth: width - 2 * bevel, bevelSize: bevel * 0.6, bevelThickness: bevel, bevelSegments: 2,
  });
  return geometry.translate(0, 0, -(width / 2 - bevel)).rotateY(Math.PI / 2);
}
function box([w, h, d], [x, y, z]) {
  return new THREE.BoxGeometry(w, h, d).toNonIndexed().translate(x, y, z);
}
function wheels(track, radius, places) {
  return places.flatMap((z) => [-1, 1].map((side) => new THREE.CylinderGeometry(radius, radius, 0.24, 18).toNonIndexed()
    .rotateZ(Math.PI / 2).translate(side * track, radius, -z)));
}
const pair = (size, x, y, z) => [box(size, [-x, y, z]), box(size, [x, y, z])];

// front, back: half the length. z is backwards, so the front is at -z.
const KINDS = [
  { // car
    paint: [slab(1.8, [[-2.15, 0.32], [2.1, 0.3], [2.2, 0.55], [2.05, 0.74], [0.95, 0.92], [-1.75, 0.97], [-2.18, 0.9]]),
      slab(1.42, [[0.2, 1.38], [-1.05, 1.4], [-1.0, 1.44], [0.1, 1.43]], 0.05)],
    dark: [slab(1.5, [[1.05, 0.88], [0.22, 1.4], [-1.08, 1.41], [-1.85, 0.94]], 0.12), ...wheels(0.82, 0.32, [1.35, -1.32])],
    front: pair([0.34, 0.12, 0.06], 0.66, 0.66, -2.17), tail: pair([0.36, 0.11, 0.05], 0.66, 0.8, 2.22),
    signals: 0.86, tailY: 0.8, tailZ: 2.2, half: 2.25,
  },
  { // van
    paint: [slab(2, [[-2.65, 0.35], [2.6, 0.33], [2.68, 0.75], [2.3, 1.05], [1.5, 2.0], [1.2, 2.12], [-2.6, 2.15], [-2.68, 0.6]])],
    dark: [slab(1.86, [[2.24, 1.12], [1.52, 1.95], [1.3, 1.95], [1.3, 1.12]], 0.02), box([2.03, 0.55, 0.8], [0, 1.6, -0.85]),
      box([1.5, 0.6, 0.04], [0, 1.62, 2.72]), ...wheels(0.92, 0.35, [1.7, -1.6])],
    front: pair([0.3, 0.2, 0.06], 0.74, 0.82, -2.66), tail: pair([0.14, 0.4, 0.05], 0.88, 1.05, 2.71),
    signals: 0.95, tailY: 1.35, tailZ: 2.7, half: 2.7,
  },
  { // truck
    paint: [slab(2.45, [[4.1, 0.6], [6.4, 0.5], [6.5, 1.4], [6.3, 3.0], [4.1, 3.1]])],
    dark: [slab(2.3, [[6.52, 1.6], [6.36, 2.7], [6.2, 2.7], [6.3, 1.6]], 0.02), box([2.2, 0.35, 10], [0, 0.85, 1.4]),
      ...wheels(1.05, 0.5, [5.3, 2.6, -3.4, -4.6, -5.8])],
    pale: [box([2.5, 2.75, 9.9], [0, 2.45, 1.5])],
    front: pair([0.4, 0.2, 0.06], 0.9, 0.85, -6.5), tail: pair([0.4, 0.16, 0.06], 0.95, 0.95, 6.48),
    signals: 1.15, tailY: 0.95, tailZ: 6.48, half: 6.5,
  },
];

export function createCars() {
  const group = new THREE.Group();
  const glow = new THREE.CanvasTexture(softSpot());

  // The blur needs to know what moves along with us, so every car writes how much slower or faster
  // it goes than the bike into the picture's fourth channel. See motionBlur.js.
  const telling = (material) => {
    material.onBeforeCompile = (shader) => {
      shader.vertexShader = `attribute float drifting;\nvarying float vDrifting;\n${shader.vertexShader}`
        .replace('#include <begin_vertex>', '#include <begin_vertex>\nvDrifting = drifting;');
      shader.fragmentShader = `varying float vDrifting;\n${shader.fragmentShader}`
        .replace('#include <dithering_fragment>', '#include <dithering_fragment>\ngl_FragColor.a = vDrifting;');
    };
    return material;
  };
  const bright = (color, strength) => new THREE.Color(color).multiplyScalar(strength);
  const materials = {
    paint: telling(new THREE.MeshStandardMaterial({ roughness: 0.32, metalness: 0.35 })),
    dark: telling(new THREE.MeshStandardMaterial({ color: 0x0b0d10, roughness: 0.25, metalness: 0.2 })),
    pale: telling(new THREE.MeshStandardMaterial({ color: 0xaab0b8, roughness: 0.6 })),
    front: telling(new THREE.MeshBasicMaterial({ color: bright(0xeaf1ff, 5) })),
    tail: telling(new THREE.MeshBasicMaterial({ color: bright(0xff1208, 1.3) })),
    brake: telling(new THREE.MeshBasicMaterial({ color: bright(0xff1408, 7) })),
    signal: telling(new THREE.MeshBasicMaterial({ color: bright(0xff8a10, 5) })),
  };

  function instanced(geometries, material, most = MOST) {
    const geometry = mergeGeometries(geometries.map((g) => {
      const plain = g.index ? g.toNonIndexed() : g;
      plain.deleteAttribute('uv');
      return plain;
    }));
    const drifting = new THREE.InstancedBufferAttribute(new Float32Array(most), 1).setUsage(THREE.DynamicDrawUsage);
    geometry.setAttribute('drifting', drifting);
    const mesh = new THREE.InstancedMesh(geometry, material, most);
    mesh.frustumCulled = false;
    mesh.count = 0;
    group.add(mesh);
    return { mesh, drifting };
  }
  const kinds = KINDS.map((kind) => ({
    ...kind,
    parts: ['paint', 'dark', 'pale', 'front', 'tail'].filter((name) => kind[name])
      .map((name) => ({ name, ...instanced(kind[name], materials[name]) })),
    brakes: instanced(kind.tail.map((g) => g.clone().translate(0, 0, 0.02)), materials.brake),
  }));
  const signals = instanced([box([0.14, 0.12, 0.08], [0, 0, 0])], materials.signal, MOST * 4);

  // A dark patch under each car, and its headlights on the road.
  const flat = (material) => {
    const mesh = new THREE.InstancedMesh(new THREE.PlaneGeometry(1, 1).rotateX(-Math.PI / 2), material, MOST);
    mesh.frustumCulled = false;
    mesh.count = 0;
    group.add(mesh);
    return mesh;
  };
  const shadows = flat(new THREE.MeshBasicMaterial({ color: 0x000000, alphaMap: glow, transparent: true, opacity: 0.85, depthWrite: false }));
  const beams = flat(new THREE.MeshBasicMaterial({
    map: glow, color: 0xfff0dc, transparent: true, opacity: 0.12, blending: THREE.AdditiveBlending, depthWrite: false,
  }));

  const spot = new THREE.Object3D();
  const local = new THREE.Matrix4();
  const matrix = new THREE.Matrix4();
  const colors = PAINTS.map((hex) => new THREE.Color(hex));
  const size = new THREE.Vector3();
  const at = new THREE.Vector3();
  const straight = new THREE.Quaternion();
  let time = 0;

  // place: puts an object on the road (highway.js). behind: seconds since the last physics step.
  function update(cars, place, bikeSpeed, behind, dt) {
    time += dt;
    const blink = time % 0.7 < 0.38;
    for (const kind of kinds) { for (const part of kind.parts) part.mesh.count = 0; kind.brakes.mesh.count = 0; }
    signals.mesh.count = shadows.count = beams.count = 0;
    const put = ({ mesh, drifting }, where, value) => {
      mesh.setMatrixAt(mesh.count, where);
      drifting.setX(mesh.count, value);
      mesh.count += 1;
    };
    const lay = (mesh, x, y, z, width, length) => {
      mesh.setMatrixAt(mesh.count++, matrix.multiplyMatrices(spot.matrix, local.compose(at.set(x, y, z), straight, size.set(width, 1, length))));
    };
    for (const car of cars) {
      if (!place(spot, car.distance - car.speed * behind, car.x)) continue;
      // Moving over, it points a little that way.
      const over = [-5.4, -1.8, 1.8, 5.4][car.lane] - car.x;
      spot.rotation.y -= Math.max(-0.05, Math.min(0.05, over * 0.05));
      spot.updateMatrix();
      const kind = kinds[car.kind];
      const drift = Math.min(1, Math.abs(1 - car.speed / Math.max(bikeSpeed, 1)));
      for (const part of kind.parts) {
        if (part.name === 'paint') part.mesh.setColorAt(part.mesh.count, colors[Math.floor(car.look * colors.length)]);
        put(part, spot.matrix, drift);
      }
      if (car.acceleration < -0.6 || car.speed < 0.3) put(kind.brakes, spot.matrix, drift);
      if (car.signal !== 0 && blink) {
        for (const side of car.signal === 2 ? [-1, 1] : [car.signal]) {
          for (const z of [-kind.half + 0.12, kind.tailZ]) {
            put(signals, matrix.multiplyMatrices(spot.matrix, local.makeTranslation(side * kind.signals, kind.tailY, z)), drift);
          }
        }
      }
      lay(shadows, 0, 0.04, 0, car.width * 1.5, car.length * 1.25);
      lay(beams, 0, 0.05, -kind.half - 8, 6, 18);
    }
    for (const kind of kinds) {
      for (const { mesh, drifting } of [...kind.parts, kind.brakes]) {
        mesh.instanceMatrix.needsUpdate = drifting.needsUpdate = true;
        if (mesh.instanceColor) mesh.instanceColor.needsUpdate = true;
      }
    }
    signals.mesh.instanceMatrix.needsUpdate = signals.drifting.needsUpdate = true;
    shadows.instanceMatrix.needsUpdate = beams.instanceMatrix.needsUpdate = true;
  }
  return { group, update };
}

// White in the middle, fading to black at the edge.
function softSpot() {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 64;
  const ctx = canvas.getContext('2d');
  const gradient = ctx.createRadialGradient(32, 32, 2, 32, 32, 32);
  gradient.addColorStop(0, '#fff');
  gradient.addColorStop(0.55, '#777');
  gradient.addColorStop(1, '#000');
  ctx.fillStyle = gradient;
  ctx.fillRect(0, 0, 64, 64);
  return canvas;
}
