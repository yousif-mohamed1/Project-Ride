// Puts everything together and draws each frame.
// See bike.js, rider.js, highway.js and cameras.js for the parts.
import * as THREE from 'three';
import { createBike3D } from './bike.js';
import { createHighway } from './highway.js';
import { createSigns } from './signs.js';
import { createCameras } from './cameras.js';
import { createMotionBlur } from './motionBlur.js';
import { createGlare } from './glare.js';
import { createRain } from './rain.js';
import { createCars } from './cars.js';
import { createSparks } from './sparks.js';
import { roadSlope } from './road.js';

const SKY = 0x1a2030;       // city glow at the horizon, also the fog colour

const DRY_FOG = 0.0042;     // how much of the view the fog takes per metre
const WET_FOG = 0.0062;
const LAMP_GAP = 40;        // m between two street lamps

export function createScene(canvas, cfg, feel) {
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: false, powerPreference: 'high-performance' });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.toneMapping = THREE.ACESFilmicToneMapping;

  const scene = new THREE.Scene();
  const sky = buildSky();
  scene.add(sky);
  // Real fog swallows the same part of the light every metre, so it has no beginning and no end.
  scene.fog = new THREE.FogExp2(SKY, DRY_FOG);
  scene.add(new THREE.HemisphereLight(0x8fa8d8, 0x20242c, 0.9));

  const highway = createHighway(renderer.capabilities.getMaxAnisotropy());
  scene.add(highway.group);
  const signs = createSigns(cfg, highway.place);
  scene.add(signs.group);

  const cars = createCars();
  scene.add(cars.group);

  const bike = createBike3D(cfg);
  scene.add(bike.root);

  const headlight = new THREE.SpotLight(0xe8f0ff, 550, 130, 0.42, 0.7, 1.7);
  headlight.position.set(0, 1, -0.9);
  headlight.target.position.set(0, 0, -30);
  bike.root.add(headlight, headlight.target);

  // Paint, glass and metal mirror the night around them. The mirrored lamps go over us from front
  // to back as we ride, once for every real lamp.
  const night = nightAround(renderer);
  const mirroring = [];
  for (const part of [bike.root, cars.group]) {
    part.traverse(({ material }) => {
      if (!material?.isMeshStandardMaterial || mirroring.includes(material)) return;
      material.envMap = night;
      material.envMapIntensity = 0.55;
      mirroring.push(material);
    });
  }
  const shadow = softShadow();
  scene.add(shadow);

  // The world and the bike are drawn separately, so only the world gets motion blur.
  const BIKE_LAYER = 1;
  bike.root.traverse((part) => part.layers.set(BIKE_LAYER));
  scene.traverse((part) => { if (part.isLight) part.layers.enableAll(); });

  shadow.layers.set(BIKE_LAYER);

  // Rain is drawn with the bike, so it falls in front of it and stays sharp.
  const rain = createRain();
  rain.lines.layers.set(BIKE_LAYER);
  scene.add(rain.lines);

  const sparks = createSparks();
  sparks.lines.layers.set(BIKE_LAYER);
  scene.add(sparks.lines);
  const touch = new THREE.Vector3();

  const cameras = createCameras(bike, feel);
  const { camera } = cameras;
  const blur = createMotionBlur(renderer, feel.motionBlur);
  const glare = createGlare(renderer, feel.glare);
  const resize = () => {
    renderer.setSize(innerWidth, innerHeight, false);
    blur.resize();
    glare.resize();
    camera.aspect = innerWidth / innerHeight;
    camera.updateProjectionMatrix();
  };
  addEventListener('resize', resize);
  resize();

  // Where the bike and the rider are after a fall.
  function drawCrash(view, dt) {
    const { crash } = view;
    highway.place(bike.root, crash.bikeDistance, crash.bikeX);
    bike.fall(crash.bikeYaw, crash.bikeRoll, crash.bikeUp, 9 * dt * Math.exp(-crash.time),
      // Flipped backwards it comes down again. Over the front it turns a whole somersault.
      crash.kind === 4 ? view.wheelie * Math.exp(-3 * crash.time)
        : crash.kind === 5 ? (2 * Math.PI - view.stoppie) * Math.exp(-3 * crash.time) : 0);
    const moving = Math.hypot(crash.riderAlong, crash.riderAcross);
    const rider = bike.fallenRider(crash.time, Math.min(1, moving / 12 + crash.riderUp));
    if (rider.parent !== scene) scene.add(rider);
    highway.place(rider, crash.riderDistance, crash.riderX, crash.riderUp + 0.17);
    // Lying along the road, turning around the length of the body.
    rider.rotation.set(rider.rotation.x - Math.PI / 2, rider.rotation.y - crash.riderYaw, 0, 'YXZ');
    rider.rotateY(crash.riderRoll);
    if (crash.bikeUp < 0.05 && dt > 0) {
      touch.copy(bike.root.position).setY(bike.root.position.y - 0.1);
      sparks.add(touch, crash.bikeAcross, -crash.bikeAlong, dt);
    }
  }

  // view: the bike's physics state, plus { throttle, braking }, and { crash } after a fall
  function draw(view, dt) {
    highway.update(view.distance);
    signs.update(view.distance);
    cars.update(view.cars, highway.place, view.speed, view.behind, dt);
    if (view.crash) drawCrash(view, dt);
    else bike.update(view, dt);
    const vx = Math.sin(view.heading) * view.speed; const vz = -Math.cos(view.heading) * view.speed;
    if (view.touchingRail && dt > 0) sparks.add(touch.set(view.x + 0.35 * Math.sign(view.x), 0.7, 0), vx, vz, dt);
    sparks.update(vx, vz, dt);
    cameras.update(view, dt);
    rain.update(view, camera, dt);
    sky.position.copy(camera.position);
    const passed = 2 * Math.PI * (view.distance / LAMP_GAP % 1);
    for (const material of mirroring) material.envMapRotation.x = passed;
    shadow.position.set(bike.root.position.x, bike.root.position.y + 0.02, bike.root.position.z + 0.05);
    shadow.rotation.set(0, bike.root.rotation.y, 0);
    shadow.material.opacity = view.crash ? 0.5 : 0.8;

    // The world, smeared by the speed; then the bike, sharp, over it; then the glow of the lamps.
    camera.layers.set(0);
    blur.render(scene, camera, view.speed, view.heading, roadSlope(view.distance), glare.picture);

    camera.layers.set(BIKE_LAYER);
    renderer.autoClear = false;
    renderer.clearDepth();
    renderer.render(scene, camera);
    renderer.autoClear = true;
    glare.show();
  }
  function setWet(wet) {
    highway.setWet(wet);
    rain.lines.visible = wet;
    scene.fog.density = wet ? WET_FOG : DRY_FOG;
  }
  return { draw, nextCamera: cameras.next, chooseCamera: cameras.choose, setWet, setPaint: bike.setPaint };
}

// What shiny things mirror: a dim sky, and one row of warm lamps.
function nightAround(renderer) {
  const scene = new THREE.Scene();
  scene.background = new THREE.Color(0x10151f);
  const lamp = new THREE.Mesh(new THREE.BoxGeometry(5, 0.3, 1.6), new THREE.MeshBasicMaterial({ color: new THREE.Color(0xffb060).multiplyScalar(30) }));
  lamp.position.set(-3, 0, -9);
  const cool = new THREE.Mesh(new THREE.BoxGeometry(0.3, 6, 6), new THREE.MeshBasicMaterial({ color: new THREE.Color(0x6080b0).multiplyScalar(0.8) }));
  cool.position.set(12, 0, 0);
  scene.add(lamp, cool);
  const maker = new THREE.PMREMGenerator(renderer);
  const { texture } = maker.fromScene(scene, 0.02);
  maker.dispose();
  return texture;
}

// The dark patch where the bike keeps the light off the road.
function softShadow() {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 64;
  const ctx = canvas.getContext('2d');
  const gradient = ctx.createRadialGradient(32, 32, 2, 32, 32, 32);
  gradient.addColorStop(0, 'rgba(0,0,0,1)');
  gradient.addColorStop(0.5, 'rgba(0,0,0,0.5)');
  gradient.addColorStop(1, 'rgba(0,0,0,0)');
  ctx.fillStyle = gradient;
  ctx.fillRect(0, 0, 64, 64);
  const mesh = new THREE.Mesh(new THREE.PlaneGeometry(0.95, 2.5).rotateX(-Math.PI / 2), new THREE.MeshBasicMaterial({
    map: new THREE.CanvasTexture(canvas), transparent: true, depthWrite: false,
  }));
  mesh.renderOrder = -1;
  return mesh;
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
