// Sparks when metal scrapes over the road or the guard rail.
import * as THREE from 'three';

const MOST = 260;
const LIFE = 0.45;                      // seconds
const SHUTTER = 1 / 60;                 // how long each spark smears

export function createSparks() {
  const sparks = Array.from({ length: MOST }, () => ({ left: 0, at: new THREE.Vector3(), speed: new THREE.Vector3() }));
  const geometry = new THREE.BufferGeometry();
  const position = new THREE.BufferAttribute(new Float32Array(MOST * 6), 3).setUsage(THREE.DynamicDrawUsage);
  const color = new THREE.BufferAttribute(new Float32Array(MOST * 6), 3).setUsage(THREE.DynamicDrawUsage);
  geometry.setAttribute('position', position);
  geometry.setAttribute('color', color);
  const lines = new THREE.LineSegments(geometry, new THREE.LineBasicMaterial({
    vertexColors: true, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, fog: false,
  }));
  lines.frustumCulled = false;
  let next = 0;
  let waiting = 0;

  // from: where the metal touches. vx, vz: how fast it moves over the road (m/s).
  function add(from, vx, vz, dt) {
    const speed = Math.hypot(vx, vz);
    if (speed < 4) return;
    waiting += Math.min(speed * 9, 420) * dt;
    for (; waiting >= 1; waiting--) {
      const spark = sparks[next];
      next = (next + 1) % MOST;
      spark.left = LIFE * (0.4 + 0.6 * Math.random());
      spark.at.copy(from);
      const keeps = 0.35 + 0.5 * Math.random();
      spark.speed.set(vx * keeps + 3 * (Math.random() - 0.5), 1 + 2.5 * Math.random(), vz * keeps + 3 * (Math.random() - 0.5));
    }
  }

  // The world is drawn around the bike, so everything lying on the road moves back at (vx, vz).
  function update(vx, vz, dt) {
    sparks.forEach((spark, i) => {
      if (spark.left > 0) {
        spark.left -= dt;
        spark.speed.y -= 9.81 * dt;
        spark.at.addScaledVector(spark.speed, dt);
        spark.at.x -= vx * dt;
        spark.at.z -= vz * dt;
        if (spark.at.y < 0.02) { spark.at.y = 0.02; spark.speed.y *= -0.4; }
      }
      const heat = 4 * Math.max(0, spark.left / LIFE);
      const { at, speed } = spark;
      position.setXYZ(2 * i, at.x, at.y, at.z);
      position.setXYZ(2 * i + 1, at.x - (speed.x - vx) * SHUTTER, at.y - speed.y * SHUTTER, at.z - (speed.z - vz) * SHUTTER);
      color.setXYZ(2 * i, heat, 0.62 * heat, 0.25 * heat);
      color.setXYZ(2 * i + 1, 0.4 * heat, 0.12 * heat, 0);
    });
    position.needsUpdate = color.needsUpdate = true;
  }
  return { lines, add, update };
}
