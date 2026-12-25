import test from 'node:test';
import assert from 'node:assert/strict';
import { bikeConfig as cfg } from '../src/config.js';
import { createBike } from '../src/physics.js';
import { createSynth } from '../src/synth.js';
import { soundState } from '../src/sound.js';

const RATE = 48000;

// Play a few seconds and return the left channel. steps: [seconds, settings]
function play(steps, volumes) {
  const synth = createSynth(RATE, volumes);
  const out = [];
  for (const [seconds, settings] of steps) {
    synth.set(settings);
    if (settings.bang) synth.bang(settings.bang);
    for (let i = 0; i < seconds * RATE; i += 128) {
      const left = new Float32Array(128);
      synth.render(left, new Float32Array(128));
      out.push(...left);
    }
  }
  return out;
}
const loudness = (samples) => Math.sqrt(samples.reduce((sum, s) => sum + s * s, 0) / samples.length);
// How strong one note is.
function note(samples, hz) {
  let a = 0; let b = 0;
  samples.forEach((s, i) => { const t = 2 * Math.PI * hz * i / RATE; a += s * Math.cos(t); b += s * Math.sin(t); });
  return 2 * Math.hypot(a, b) / samples.length;
}

test('the engine note follows the rpm', () => {
  for (const rpm of [1300, 4000, 7000, 11000, 14500]) {
    const sound = play([[1.2, { rpm, load: 1, speed: 0 }]]).slice(RATE * 0.4);
    const firing = rpm / 30;     // four cylinders fire twice per turn
    const between = note(sound, firing * 1.13);
    assert.ok(note(sound, firing) > 5 * between, `${rpm} rpm`);
  }
});

test('gas is louder than no gas, and wind grows with speed', () => {
  const level = (settings, volumes) => loudness(play([[1, settings]], volumes).slice(RATE / 2));
  const gas = level({ rpm: 10000, load: 1, speed: 0 });
  const closed = level({ rpm: 10000, load: 0, speed: 0 });
  const wind = [0, 28, 55, 83].map((speed) => level({ rpm: 1300, load: 0, speed }, { engine: 0 }));
  console.log(`engine: gas ${gas.toFixed(3)}, closed ${closed.toFixed(3)}; wind at 0/100/200/300 km/h: ${wind.map((w) => w.toFixed(3)).join(' ')}`);
  assert.ok(gas > 2 * closed && closed > 0.005);
  assert.ok(wind[0] < 0.001 && wind[1] > 0.005 && wind[2] > wind[1] && wind[3] > wind[2]);
});

test('the sound never breaks, clips or clicks, whatever happens', () => {
  const ride = play([
    [0.3, { rpm: 1300, load: 0, speed: 0 }], [0.4, { rpm: 14500, load: 1, speed: 40 }],
    [0.1, { cut: 1, bang: 1 }], [0.4, { rpm: 11000, cut: 0, speed: 86, slip: 1, scrape: 1, helmet: 1 }],
    [0.4, { rpm: 1300, load: 0, speed: 0, slip: 0, scrape: 0 }],
  ]);
  assert.ok(ride.every((s) => Number.isFinite(s) && Math.abs(s) < 0.98));
  const average = ride.reduce((sum, s) => sum + s, 0) / ride.length;
  assert.ok(Math.abs(average) < 0.02);
  // Changing gear must not make a bigger jump than the engine itself does.
  const step = (samples) => samples.reduce((most, s, i) => (i ? Math.max(most, Math.abs(s - samples[i - 1])) : 0), 0);
  const steady = play([[1, { rpm: 13500, load: 1, speed: 40 }]]);
  const shifted = play([[0.5, { rpm: 13500, load: 1, speed: 40 }], [0.08, { cut: 1, rpm: 10500 }], [0.4, { cut: 0 }]]);
  assert.ok(step(shifted) < 1.5 * step(steady));
});

test('the bike tells the sound what it is doing', () => {
  const input = { throttle: 1, brake: 0 };
  const bike = { ...createBike(), speed: 30, rpm: 9000 };
  assert.deepEqual(soundState(bike, input, cfg, false),
    { rpm: 9000, load: 1, speed: 30, cut: 0, slip: 0, scrape: 0, helmet: 0 });
  assert.equal(soundState({ ...bike, shiftTimer: 0.05 }, input, cfg).cut, 1);
  assert.ok(soundState({ ...bike, gripLimited: true }, input, cfg).slip > 0);
  assert.ok(soundState({ ...bike, touchingRail: true }, input, cfg).scrape > 0);
});
