// The last step of every picture. Very bright things (lamps, headlights, brake lights) spill
// light over what is around them, like in a real eye or camera, and then the wide range of
// brightness is squeezed into what a screen can show.
// The bright parts are blurred at smaller and smaller sizes and added up again, which gives a
// small strong glow and a wide soft one for very little work ("Real-Time Rendering", 3rd edition).
import * as THREE from 'three';

const SIZES = 6;

const vertexShader = `
  varying vec2 place;
  void main() { place = uv; gl_Position = vec4(position.xy, 0.0, 1.0); }`;

export function createGlare(renderer, strength) {
  const half = { type: THREE.HalfFloatType, depthBuffer: false };
  // The finished picture before the glare. 4 samples per pixel keep the edges of the bike smooth.
  const picture = new THREE.WebGLRenderTarget(1, 1, { type: THREE.HalfFloatType, samples: 4 });
  const small = Array.from({ length: SIZES }, () => new THREE.WebGLRenderTarget(1, 1, half));

  const material = (fragmentShader, uniforms, more = {}) => new THREE.ShaderMaterial({
    vertexShader, fragmentShader, uniforms, depthTest: false, depthWrite: false, ...more,
  });
  // Half the size each time. Only the first step throws away what is not bright.
  const shrink = material(`
    uniform sampler2D from; uniform vec2 pixel; uniform bool first;
    varying vec2 place;
    vec3 look(vec2 shift) {
      vec3 c = texture2D(from, place + shift * pixel).rgb;
      if (!first) return c;
      c = min(c, vec3(12.0));
      float most = max(c.r, max(c.g, c.b));
      return c * max(most - 0.9, 0.0) / max(most, 1e-4) / (1.0 + 0.15 * most);     // calm single bright dots
    }
    void main() {
      vec3 sum = 0.5 * look(vec2(0.0));
      sum += 0.125 * (look(vec2(-1.0, -1.0)) + look(vec2(1.0, -1.0)) + look(vec2(-1.0, 1.0)) + look(vec2(1.0, 1.0)));
      gl_FragColor = vec4(sum, 1.0);
    }`, { from: { value: null }, pixel: { value: new THREE.Vector2() }, first: { value: true } });
  const grow = material(`
    uniform sampler2D from; uniform vec2 pixel; uniform float share;
    varying vec2 place;
    vec3 look(float x, float y) { return texture2D(from, place + vec2(x, y) * pixel).rgb; }
    void main() {
      vec3 sum = 4.0 * look(0.0, 0.0) + 2.0 * (look(-1.0, 0.0) + look(1.0, 0.0) + look(0.0, -1.0) + look(0.0, 1.0))
        + look(-1.0, -1.0) + look(1.0, -1.0) + look(-1.0, 1.0) + look(1.0, 1.0);
      gl_FragColor = vec4(sum / 16.0 * share, 1.0);
    }`, { from: { value: null }, pixel: { value: new THREE.Vector2() }, share: { value: 0.9 } }, { blending: THREE.AdditiveBlending, transparent: true });
  const finish = material(`
    #include <common>
    uniform sampler2D picture, glare; uniform float strength;
    varying vec2 place;
    void main() {
      vec3 color = texture2D(picture, place).rgb + strength * texture2D(glare, place).rgb;
      vec2 off = place - 0.5;
      color *= 1.0 - 0.45 * dot(off, off);                         // a lens is a little darker in the corners
      gl_FragColor = vec4(color, 1.0);
      #include <tonemapping_fragment>
      #include <colorspace_fragment>
      gl_FragColor.rgb += (rand(gl_FragCoord.xy) - 0.5) / 255.0;   // hides stripes in the dark sky
    }`, { picture: { value: picture.texture }, glare: { value: small[0].texture }, strength: { value: strength } });

  const screen = new THREE.Mesh(new THREE.PlaneGeometry(2, 2), finish);
  screen.frustumCulled = false;
  const screenScene = new THREE.Scene().add(screen);
  const screenCamera = new THREE.Camera();
  const run = (what, target) => {
    screen.material = what;
    renderer.setRenderTarget(target);
    renderer.render(screenScene, screenCamera);
  };

  const size = new THREE.Vector2();
  function resize() {
    renderer.getDrawingBufferSize(size);
    picture.setSize(size.x, size.y);
    small.forEach((target, i) => target.setSize(Math.max(1, size.x >> (i + 1)), Math.max(1, size.y >> (i + 1))));
  }

  // Shows the finished picture on the screen.
  function show() {
    let from = picture;
    small.forEach((target, i) => {
      shrink.uniforms.from.value = from.texture;
      shrink.uniforms.pixel.value.set(1 / from.width, 1 / from.height);
      shrink.uniforms.first.value = i === 0;
      run(shrink, target);
      from = target;
    });
    renderer.autoClear = false;                    // add each size to the next bigger one
    for (let i = SIZES - 1; i > 0; i--) {
      grow.uniforms.from.value = small[i].texture;
      grow.uniforms.pixel.value.set(1 / small[i].width, 1 / small[i].height);
      run(grow, small[i - 1]);
    }
    renderer.autoClear = true;
    run(finish, null);
  }
  return { picture, resize, show };
}
