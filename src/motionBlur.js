// Real motion blur. For every pixel we work out where that piece of road was a moment
// ago, and smear the picture between the two places. Near things smear a lot, far things
// barely move, just like a real camera. The bike moves with us, so it is drawn on top, sharp.
import * as THREE from 'three';

const SHUTTER = 1 / 60;     // seconds the imaginary shutter stays open

export function createMotionBlur(renderer, strength) {
  const target = new THREE.WebGLRenderTarget(1, 1, { type: THREE.HalfFloatType, samples: 4 });
  target.depthTexture = new THREE.DepthTexture(1, 1);

  const material = new THREE.ShaderMaterial({
    depthTest: false,
    depthWrite: false,
    uniforms: {
      picture: { value: target.texture },
      depth: { value: target.depthTexture },
      projection: { value: new THREE.Matrix4() },
      inverseProjection: { value: new THREE.Matrix4() },
      movement: { value: new THREE.Vector3() },
    },
    vertexShader: `
      varying vec2 place;
      void main() { place = uv; gl_Position = vec4(position.xy, 0.0, 1.0); }`,
    fragmentShader: `
      #include <common>
      uniform sampler2D picture, depth;
      uniform mat4 projection, inverseProjection;
      uniform vec3 movement;
      varying vec2 place;
      const int SAMPLES = 14;
      void main() {
        float d = texture2D(depth, place).x;
        vec2 smear = vec2(0.0);
        if (d < 1.0) {                                    // the sky does not smear
          vec4 now = inverseProjection * vec4(vec3(place, d) * 2.0 - 1.0, 1.0);
          vec4 before = projection * vec4(now.xyz / now.w + movement, 1.0);
          smear = before.xy / before.w * 0.5 + 0.5 - place;
          smear *= min(1.0, texture2D(picture, place).a);      // cars that move along with us stay sharp
          smear *= min(1.0, 0.12 / max(length(smear), 1e-5));
        }
        float jitter = rand(gl_FragCoord.xy);             // hides the separate samples
        vec3 total = vec3(0.0);
        for (int i = 0; i < SAMPLES; i++) {
          total += texture2D(picture, place + smear * (float(i) + jitter) / float(SAMPLES)).rgb;
        }
        gl_FragColor = vec4(total / float(SAMPLES), 1.0);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }`,
  });
  const screen = new THREE.Mesh(new THREE.PlaneGeometry(2, 2), material);
  screen.frustumCulled = false;
  const screenScene = new THREE.Scene().add(screen);
  const screenCamera = new THREE.Camera();
  const size = new THREE.Vector2();

  function resize() {
    renderer.getDrawingBufferSize(size);
    target.setSize(size.x, size.y);
  }

  // Draws the world into a picture, then smears it onto the screen.
  function render(scene, camera, speed, heading, slope) {
    renderer.setRenderTarget(target);
    renderer.render(scene, camera);
    renderer.setRenderTarget(null);

    const { uniforms } = material;
    uniforms.projection.value.copy(camera.projectionMatrix);
    uniforms.inverseProjection.value.copy(camera.projectionMatrixInverse);
    uniforms.movement.value
      .set(Math.sin(heading), slope, -Math.cos(heading))
      .transformDirection(camera.matrixWorldInverse)
      .multiplyScalar(speed * SHUTTER * strength);
    renderer.render(screenScene, screenCamera);
  }
  return { render, resize };
}
