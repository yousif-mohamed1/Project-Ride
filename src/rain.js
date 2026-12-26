// Rain around the camera. The faster you ride, the longer and flatter the drops look,
// because they fall down while the world rushes past.
import * as THREE from 'three';

const DROPS = 1400;
const BOX = { x: 26, y: 9, z: 34 };     // metres around the camera
const FALL = 9;                         // m/s
const SHUTTER = 1 / 70;                 // how long each drop smears

export function createRain() {
  const drops = Array.from({ length: DROPS }, () => [
    (Math.random() - 0.5) * BOX.x, Math.random() * BOX.y, (Math.random() - 0.5) * BOX.z]);
  const geometry = new THREE.BufferGeometry();
  const position = new THREE.BufferAttribute(new Float32Array(DROPS * 6), 3).setUsage(THREE.DynamicDrawUsage);
  geometry.setAttribute('position', position);
  const lines = new THREE.LineSegments(geometry, new THREE.LineBasicMaterial({
    color: 0xa9bddb, transparent: true, opacity: 0.3, depthWrite: false, fog: false,
  }));
  lines.frustumCulled = false;
  lines.visible = false;

  const wrap = (value, size) => value - size * Math.floor(value / size + 0.5);
  function update(view, camera, dt) {
    if (!lines.visible) return;
    const vx = -Math.sin(view.heading) * view.speed;
    const vz = Math.cos(view.heading) * view.speed;
    lines.position.set(camera.position.x, 0, camera.position.z);
    drops.forEach((drop, i) => {
      drop[0] = wrap(drop[0] + vx * dt, BOX.x);
      drop[1] -= FALL * dt;
      if (drop[1] < 0) drop[1] += BOX.y;
      drop[2] = wrap(drop[2] + vz * dt, BOX.z);
      position.setXYZ(2 * i, drop[0], drop[1], drop[2]);
      position.setXYZ(2 * i + 1, drop[0] - vx * SHUTTER, drop[1] + FALL * SHUTTER, drop[2] - vz * SHUTTER);
    });
    position.needsUpdate = true;
  }
  return { lines, update };
}
