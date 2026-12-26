// Draws the curving highway. The road is rebuilt around the bike every frame,
// so it never ends. x = right, z = backwards, and the origin is the middle of the
// road next to the bike.
import * as THREE from 'three';
import { roadHeading, roadHeight } from './road.js';

const GRID = 2;           // metres between road slices
const BEHIND = 24;        // slices behind and ahead of the bike
const AHEAD = 250;
const SLICES = BEHIND + AHEAD + 1;
const DASH_EVERY = 6;     // in slices
const LAMP_EVERY = 20;
const SIGN_EVERY = 150;

export function createHighway(maxAnisotropy) {
  const group = new THREE.Group();
  const paint = new THREE.MeshStandardMaterial({ color: 0xffffff, emissive: 0x555555, roughness: 0.6 });
  const metal = new THREE.MeshStandardMaterial({ color: 0x8b929c, roughness: 0.5, metalness: 0.5 });
  const lampGlow = new THREE.MeshBasicMaterial({ color: 0xffd9a0 });

  const asphalt = asphaltTexture();
  asphalt.anisotropy = maxAnisotropy;
  const ground = new THREE.Mesh(
    new THREE.PlaneGeometry(1400, 1400).rotateX(-Math.PI / 2),
    new THREE.MeshStandardMaterial({ color: 0x11151a, roughness: 1 }),
  );
  group.add(ground);

  // Long strips that follow the road: from (x, y) to (x, y), with the way they face.
  const up = [0, 1, 0];
  const tarmac = new THREE.MeshStandardMaterial({ map: asphalt, roughness: 0.85 });
  const strips = [
    strip([-8, 0], [8, 0], up, tarmac),
    strip([-7.4, 0.02], [-7.2, 0.02], up, paint),
    strip([7.2, 0.02], [7.4, 0.02], up, paint),
    strip([-8.3, 0.85], [-8.3, 0.52], [1, 0, 0], metal),
    strip([8.3, 0.52], [8.3, 0.85], [-1, 0, 0], metal),
  ];
  // Earth banks from the road down to the ground, so hills are not floating in the air.
  const banks = [-1, 1].map((side) => {
    const bank = strip([side * 8, -0.02], [side * 9, 0], up, ground.material);
    bank.side = side;
    return bank;
  });
  // Pools of light under the lamps, painted on the road (real lights are expensive).
  const pools = glowTexture();
  pools.wrapT = THREE.RepeatWrapping;
  strips.push(strip([-8, 0.03], [7, 0.03], up, new THREE.MeshBasicMaterial({
    map: pools, color: 0xffa550, transparent: true, opacity: 0.22,
    blending: THREE.AdditiveBlending, depthWrite: false,
  }), [0.25, 1], LAMP_EVERY));
  // On a wet road: long mirror images of the lamps.
  const puddles = puddleTexture();
  const mirrorPaint = new THREE.MeshBasicMaterial({
    map: pools, color: 0xffc070, transparent: true, opacity: 0.55,
    blending: THREE.AdditiveBlending, depthWrite: false,
  });
  const mirrors = [[-6.3, -4.9], [-5.9, -5.3]].map(([a, b]) => strip([a, 0.035], [b, 0.035], up, mirrorPaint, [0, 1], LAMP_EVERY));
  for (const mirror of mirrors) mirror.mesh.visible = false;
  strips.push(...mirrors);

  // Objects repeated along the road.
  const objects = [
    repeated(new THREE.BoxGeometry(0.15, 0.01, 4), paint, DASH_EVERY, [-3.6, 0, 3.6], 0.015),
    repeated(new THREE.BoxGeometry(0.12, 0.8, 0.12), metal, 2, [-8.4, 8.4], 0.4),
    repeated(new THREE.CylinderGeometry(0.08, 0.13, 9), metal, LAMP_EVERY, [-9], 4.5),
    repeated(new THREE.BoxGeometry(3.6, 0.1, 0.1), metal, LAMP_EVERY, [-7.3], 9),
    repeated(new THREE.BoxGeometry(1, 0.12, 0.35), lampGlow, LAMP_EVERY, [-5.6], 8.92),
  ];

  // Red reflectors on the rails, and big road signs that fly over your head.
  const reflector = new THREE.MeshBasicMaterial({ color: 0xff5a30 });
  const sign = new THREE.MeshStandardMaterial({ color: 0x0b6b3a, emissive: 0x04351c, roughness: 0.6 });
  objects.push(
    repeated(new THREE.BoxGeometry(0.06, 0.12, 0.08), reflector, 4, [-8.26, 8.26], 0.95),
    repeated(new THREE.CylinderGeometry(0.16, 0.2, 7), metal, SIGN_EVERY, [-9.2, 9.2], 3.5),
    repeated(new THREE.BoxGeometry(18.6, 0.35, 0.35), metal, SIGN_EVERY, [0], 6.9),
    repeated(new THREE.BoxGeometry(5.5, 2, 0.12), sign, SIGN_EVERY, [-3.6, 3.6], 6.6),
  );

  // Real lights only on the three nearest lamps.
  const lights = [0, 1, 2].map(() => {
    const light = new THREE.PointLight(0xffb566, 260, 45);
    group.add(light);
    return light;
  });

  function strip(from, to, normal, material, across = [0, 8], every = 1) {
    const geometry = new THREE.BufferGeometry();
    const uv = []; const normals = []; const index = [];
    for (let i = 0; i < SLICES; i++) {
      uv.push(across[0], i / every, across[1], i / every);
      normals.push(...normal, ...normal);
      if (i > 0) { const a = 2 * i - 2; index.push(a, a + 1, a + 2, a + 1, a + 3, a + 2); }
    }
    geometry.setAttribute('position', new THREE.BufferAttribute(new Float32Array(SLICES * 6), 3).setUsage(THREE.DynamicDrawUsage));
    geometry.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
    geometry.setAttribute('normal', new THREE.Float32BufferAttribute(normals, 3));
    geometry.setIndex(index);
    const mesh = new THREE.Mesh(geometry, material);
    mesh.frustumCulled = false;
    group.add(mesh);
    return { from, to, mesh, position: geometry.attributes.position };
  }

  function repeated(geometry, material, every, xs, y) {
    const max = (Math.floor(SLICES / every) + 1) * xs.length;
    const mesh = new THREE.InstancedMesh(geometry, material, max);
    mesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
    mesh.frustumCulled = false;
    group.add(mesh);
    return { mesh, every, xs, y };
  }

  const slices = Array.from({ length: SLICES }, () => ({ number: 0, x: 0, y: 0, z: 0, angle: 0, tilt: 0, cos: 1, sin: 0 }));

  // Walk along the road in small steps to find where each slice is.
  function layOut(distance) {
    const facing = roadHeading(distance);
    const first = Math.floor(distance / GRID);
    const walk = (start, end, step) => {
      let at = distance; let x = 0; let z = 0;
      for (let i = start; i !== end; i += step) {
        const number = first + i - BEHIND;
        const next = number * GRID;
        const middle = roadHeading((at + next) / 2) - facing;
        x += Math.sin(middle) * (next - at);
        z -= Math.cos(middle) * (next - at);
        at = next;
        const angle = roadHeading(next) - facing;
        Object.assign(slices[i], { number, x, z, angle, cos: Math.cos(angle), sin: Math.sin(angle) });
      }
    };
    walk(BEHIND, -1, -1);
    walk(BEHIND + 1, SLICES, 1);

    const here = roadHeight(distance);
    for (const s of slices) s.y = roadHeight(s.number * GRID) - here;
    slices.forEach((s, i) => {
      const a = slices[Math.max(i - 1, 0)]; const b = slices[Math.min(i + 1, SLICES - 1)];
      s.tilt = Math.atan2(b.y - a.y, (b.number - a.number) * GRID);
    });
  }

  const matrix = new THREE.Matrix4();
  const turned = new THREE.Euler();
  function update(distance) {
    layOut(distance);
    // The puddles are bigger than one slice, so they need the real distance too.
    puddles.offset.y = (slices[0].number % 4) / 4;
    pools.offset.y = (slices[0].number % LAMP_EVERY) / LAMP_EVERY + 0.5;

    // The ground lies below the lowest piece of road in sight.
    ground.position.y = Math.min(...slices.map((s) => s.y)) - 0.3;
    for (const { side, position } of banks) {
      slices.forEach((s, i) => {
        const edge = side * 8; const foot = side * (8.5 + Math.min(11, 1.3 * (s.y - ground.position.y)));
        const [left, right] = side < 0 ? [foot, edge] : [edge, foot];
        const leftY = side < 0 ? ground.position.y : s.y - 0.02; const rightY = side < 0 ? s.y - 0.02 : ground.position.y;
        position.setXYZ(2 * i, s.x + left * s.cos, leftY, s.z + left * s.sin);
        position.setXYZ(2 * i + 1, s.x + right * s.cos, rightY, s.z + right * s.sin);
      });
      position.needsUpdate = true;
    }

    for (const { from, to, position } of strips) {
      slices.forEach((s, i) => {
        position.setXYZ(2 * i, s.x + from[0] * s.cos, s.y + from[1], s.z + from[0] * s.sin);
        position.setXYZ(2 * i + 1, s.x + to[0] * s.cos, s.y + to[1], s.z + to[0] * s.sin);
      });
      position.needsUpdate = true;
    }

    for (const { mesh, every, xs, y } of objects) {
      let count = 0;
      for (const s of slices) {
        if (s.number % every !== 0) continue;
        for (const x of xs) {
          matrix.makeRotationFromEuler(turned.set(s.tilt, -s.angle, 0, 'YXZ')).setPosition(s.x + x * s.cos, s.y + y, s.z + x * s.sin);
          mesh.setMatrixAt(count++, matrix);
        }
      }
      mesh.count = count;
      mesh.instanceMatrix.needsUpdate = true;
    }

    const lamps = slices.filter((s) => s.number % LAMP_EVERY === 0);
    lights.forEach((light, i) => {
      const s = lamps[i];
      light.position.set(s.x - 5.5 * s.cos, s.y + 8.5, s.z - 5.5 * s.sin);
    });
  }
  // Water makes the road darker and shiny, and it mirrors the lamps.
  function setWet(wet) {
    tarmac.roughness = wet ? 0.6 : 0.85;
    tarmac.color.setScalar(wet ? 0.3 : 1);
    tarmac.roughnessMap = wet ? puddles : null;
    tarmac.needsUpdate = true;
    for (const mirror of mirrors) mirror.mesh.visible = wet;
  }
  return { group, update, setWet };
}

function asphaltTexture() {
  const size = 256;
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = size;
  const ctx = canvas.getContext('2d');
  const image = ctx.createImageData(size, size);
  for (let i = 0; i < image.data.length; i += 4) {
    const shade = 48 + Math.random() * 38;
    image.data.set([shade, shade, shade + 3, 255], i);
  }
  ctx.putImageData(image, 0, 0);
  const texture = new THREE.CanvasTexture(canvas);
  texture.wrapS = texture.wrapT = THREE.RepeatWrapping;
  texture.colorSpace = THREE.SRGBColorSpace;
  return texture;
}

// Where water stands (dark = smooth and shiny) and where the road shows through.
function puddleTexture() {
  const size = 256;
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = size;
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = '#b0b0b0';
  ctx.fillRect(0, 0, size, size);
  for (let i = 0; i < 26; i++) {
    const x = Math.random() * size; const y = Math.random() * size; const r = 14 + Math.random() * 36;
    // Drawn again on every side, so the edges of the picture join up.
    for (const dx of [-size, 0, size]) for (const dy of [-size, 0, size]) {
      const spot = ctx.createRadialGradient(x + dx, y + dy, 0, x + dx, y + dy, r);
      spot.addColorStop(0, '#202020');
      spot.addColorStop(0.6, '#303030');
      spot.addColorStop(1, '#30303000');
      ctx.fillStyle = spot;
      ctx.fillRect(x + dx - r, y + dy - r, 2 * r, 2 * r);
    }
  }
  const texture = new THREE.CanvasTexture(canvas);
  texture.wrapS = texture.wrapT = THREE.RepeatWrapping;
  texture.repeat.set(0.25, 0.25);
  return texture;
}

function glowTexture() {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 128;
  const ctx = canvas.getContext('2d');
  const gradient = ctx.createRadialGradient(64, 64, 0, 64, 64, 64);     // darkness at the ends joins one pool to the next
  gradient.addColorStop(0, '#fff');
  gradient.addColorStop(1, '#000');
  ctx.fillStyle = gradient;
  ctx.fillRect(0, 0, 128, 128);
  return new THREE.CanvasTexture(canvas);
}
