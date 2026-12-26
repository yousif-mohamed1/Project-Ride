// Puts everything together and draws each frame.
// See bike.js, rider.js, highway.js and cameras.js for the parts.
import * as THREE from 'three';
import { createBike3D } from './bike.js';
import { createHighway } from './highway.js';
import { createCameras } from './cameras.js';
import { createMotionBlur } from './motionBlur.js';
import { createRain } from './rain.js';
import { roadSlope } from './road.js';

const SKY = 0x1a2030;       // city glow at the horizon, also the fog colour

export function createScene(canvas, cfg, feel) {
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.toneMapping = THREE.ACESFilmicToneMapping;

  const scene = new THREE.Scene();
  const sky = buildSky();
  scene.add(sky);
  scene.fog = new THREE.Fog(SKY, 80, 480);
  scene.add(new THREE.HemisphereLight(0x8fa8d8, 0x20242c, 1.1));

  const highway = createHighway(renderer.capabilities.getMaxAnisotropy());
  scene.add(highway.group);

  const bike = createBike3D(cfg);
  scene.add(bike.root);

  const headlight = new THREE.SpotLight(0xe8f0ff, 550, 130, 0.42, 0.7, 1.7);
  headlight.position.set(0, 1, -0.9);
  headlight.target.position.set(0, 0, -30);
  bike.root.add(headlight, headlight.target);

  // The world and the bike are drawn separately, so only the world gets motion blur.
  const BIKE_LAYER = 1;
  bike.root.traverse((part) => part.layers.set(BIKE_LAYER));
  scene.traverse((part) => { if (part.isLight) part.layers.enableAll(); });

  // Rain is drawn with the bike, so it falls in front of it and stays sharp.
  const rain = createRain();
  rain.lines.layers.set(BIKE_LAYER);
  scene.add(rain.lines);

  const cameras = createCameras(bike, feel);
  const { camera } = cameras;
  const blur = createMotionBlur(renderer, feel.motionBlur);
  const resize = () => {
    renderer.setSize(innerWidth, innerHeight, false);
    blur.resize();
    camera.aspect = innerWidth / innerHeight;
    camera.updateProjectionMatrix();
  };
  addEventListener('resize', resize);
  resize();

  // view: the bike's physics state, plus { throttle, braking }
  function draw(view, dt) {
    highway.update(view.distance);
    bike.update(view, dt);
    cameras.update(view, dt);
    rain.update(view, camera, dt);
    sky.position.copy(camera.position);
    camera.layers.set(0);
    blur.render(scene, camera, view.speed, view.heading, roadSlope(view.distance));

    camera.layers.set(BIKE_LAYER);
    renderer.autoClear = false;
    renderer.clearDepth();
    renderer.render(scene, camera);
    renderer.autoClear = true;
  }
  function setWet(wet) {
    highway.setWet(wet);
    rain.lines.visible = wet;
  }
  return { draw, nextCamera: cameras.next, chooseCamera: cameras.choose, setWet };
}

// A dome around the camera: the fog colour at the horizon, darker overhead.
function buildSky() {
  const geometry = new THREE.SphereGeometry(600, 24, 24);
  const horizon = new THREE.Color(SKY);
  const overhead = new THREE.Color(0x010208);
  const color = new THREE.Color();
  const colors = [];
  const { position } = geometry.attributes;
  for (let i = 0; i < position.count; i++) {
    color.lerpColors(horizon, overhead, Math.min(1, Math.max(0, position.getY(i) / 260)));
    colors.push(color.r, color.g, color.b);
  }
  geometry.setAttribute('color', new THREE.Float32BufferAttribute(colors, 3));
  const dome = new THREE.Mesh(geometry, new THREE.MeshBasicMaterial({
    vertexColors: true, side: THREE.BackSide, fog: false, depthWrite: false,
  }));
  dome.renderOrder = -1;
  dome.frustumCulled = false;
  return dome;
}
