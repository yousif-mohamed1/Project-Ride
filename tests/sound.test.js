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
    { rpm: 9000, load: 1, speed: 30, cut: 0, slip: 0, scrape: 0, helmet: 0, wet: 0, off: 0 });
  assert.equal(soundState({ ...bike, shiftTimer: 0.05 }, input, cfg).cut, 1);
  assert.ok(soundState({ ...bike, gripLimited: true }, input, cfg).slip > 0);
  assert.ok(soundState({ ...bike, touchingRail: true }, input, cfg).scrape > 0);
});

// A made-up recording: a buzz that climbs from 2,000 to 13,000 rpm, and an idle.
function fakeRecording() {
  const rate = 44100; const step = 0.01; const samples = []; let turn = 0;
  const clips = [['idle', 2, 1250, 1250], ['on', 6, 2000, 13000], ['off', 3, 13000, 2000]].map(([kind, length, from, to]) => {
    const start = samples.length / rate; const rpm = [];
    for (let i = 0; i < length * rate; i++) {
      const now = from + (to - from) * i / (length * rate);
      if (i % (rate * step) === 0) rpm.push(now);
      turn += now / 30 / rate;                    // the firing note
      samples.push(0.25 * Math.sin(2 * Math.PI * turn));
    }
    return { kind, start, length, rpm };
  });
  return { rate, step, clips, samples: Float32Array.from(samples) };
}

test('the recorded engine plays the right note at any rpm, without gaps or clicks', () => {
  const recording = fakeRecording();
  for (const load of [1, 0]) {
    for (const rpm of [1300, 3000, 7000, 11000, 14000]) {
      const synth = createSynth(RATE, {}, recording);
      synth.set({ rpm, load, speed: 0 });
      const sound = [];
      for (let i = 0; i < 1.5 * RATE; i += 128) {
        const left = new Float32Array(128);
        synth.render(left, new Float32Array(128));
        sound.push(...left);
      }
      const steady = sound.slice(RATE / 2);
      assert.ok(note(steady, rpm / 30) > 5 * note(steady, rpm / 30 * 1.13), `${rpm} rpm, gas ${load}`);
      // Pieces must join smoothly: no short moment is much quieter than the rest.
      const parts = [];
      for (let i = 0; i + 2400 <= steady.length; i += 2400) parts.push(loudness(steady.slice(i, i + 2400)));
      assert.ok(Math.min(...parts) > 0.5 * Math.max(...parts), `${rpm} rpm, gas ${load}: gap`);
      assert.ok(steady.every((s) => Number.isFinite(s) && Math.abs(s) < 0.98));
    }
  }
});

test('the rev limiter is heard with the clutch in', () => {
  const bike = { ...createBike(), clutch: true, rpm: 14400 };
  assert.equal(soundState({ ...bike, fuelCut: true }, { throttle: 1 }, cfg).cut, 1);
  assert.equal(soundState(bike, { throttle: 1 }, cfg).cut, 0);
});

test('our own engine pulls evenly from idle to the limiter, and never sounds like hiss', () => {
  const synth = createSynth(RATE, { wind: 0, tyres: 0 });
  const levels = []; let roughest = 0;
  for (let rpm = 1300; rpm <= 14500; rpm += 100) {
    synth.set({ rpm, load: 1, speed: 0 });
    const piece = [];
    for (let i = 0; i < 0.06 * RATE; i += 128) {
      const left = new Float32Array(128);
      synth.render(left, new Float32Array(128));
      piece.push(...left);
    }
    levels.push(loudness(piece));
    // Hiss changes much more from one sample to the next than an engine does (pure hiss: 1.4).
    const change = loudness(piece.slice(1).map((value, i) => value - piece[i]));
    roughest = Math.max(roughest, change / loudness(piece));
  }
  const running = levels.slice(4);
  assert.ok(roughest < 0.3, `roughest ${roughest.toFixed(2)}`);
  console.log(`own engine: loudness ${Math.min(...running).toFixed(3)} to ${Math.max(...running).toFixed(3)}, roughest ${roughest.toFixed(2)} of 1.4`);
  assert.ok(Math.min(...running) > 0.04 && Math.max(...running) < 0.4);
  for (let i = 1; i < running.length; i++) assert.ok(running[i] / running[i - 1] < 1.6 && running[i - 1] / running[i] < 1.6, 'no sudden jump in loudness');
});

test('closing the gas at high revs lets the supercharger chirp', () => {
  // The chirp lives between 1,500 and 4,000 Hz: compare with an engine that never had boost.
  const high = (steps) => {
    const sound = play(steps, { wind: 0, tyres: 0 }).slice(-Math.round(0.15 * RATE));
    let sum = 0;
    for (let hz = 1700; hz < 3600; hz += 37) sum += note(sound, hz) ** 2;
    return Math.sqrt(sum);
  };
  const boosted = high([[1, { rpm: 12000, load: 1, speed: 0 }], [0.18, { load: 0 }]]);
  const never = high([[1, { rpm: 12000, load: 0, speed: 0 }], [0.18, { load: 0 }]]);
  console.log(`chirp: ${(boosted / never).toFixed(1)} times louder than without boost`);
  assert.ok(boosted > 1.5 * never);
});
