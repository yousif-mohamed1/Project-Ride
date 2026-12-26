// Makes the sound itself, one sample at a time. Wind and tyres are calculated. The engine is a
// recording of a real one (recording.js); without the recording it is calculated too.
// Nothing here knows about graphics or the browser, so it can be tested alone.

import { createPlayer } from './recording.js';

const clamp = (value, min, max) => Math.min(max, Math.max(min, value));

// Four cylinders fire one after another. No two are exactly alike, and that small
// unevenness is what gives a real engine its growl. [strength, timing error]
const CYLINDERS = [[1, 0], [0.8, 0.012], [1.12, -0.006], [0.88, 0.009]];

// The exhaust rings at certain notes, like a bottle when you blow over it.
// [frequency in Hz, sharpness, loudness]. Read from the sound of the RIDE 5 video.
const PIPES = [[330, 1.2, 0.25], [1020, 3.5, 1.65], [2150, 3.5, 5], [3000, 2.5, 3]];

// A filter that lets one band of notes through.
function bandPass(rate, frequency, sharpness) {
  let low = 0; let band = 0;
  let f = 0;
  const damping = 1 / sharpness;
  const tune = (hz) => { f = 2 * Math.sin(Math.PI * Math.min(hz, rate / 7) / rate); };
  tune(frequency);
  const run = (input) => {
    low += f * band;
    band += f * (input - low - damping * band);
    return band * damping;
  };
  run.tune = tune;
  return run;
}

// A filter that removes everything above a certain note.
function lowPass() {
  let value = 0;
  return (input, amount) => { value += amount * (input - value); return value; };
}

export function createSynth(rate, volumes = {}, recording = null) {
  const loud = { engine: 1, wind: 1, tyres: 1, ...volumes };
  // What the bike is doing now, and a smoothed copy that glides towards it (no clicks).
  const goal = { rpm: 1300, load: 0, speed: 0, slip: 0, scrape: 0, cut: 0, helmet: 0, wet: 0, off: 0, carsLeft: 0, carsRight: 0 };
  const now = { ...goal };
  const glide = { rpm: 0.018, load: 0.025, speed: 0.1, slip: 0.04, scrape: 0.03, cut: 0.006, helmet: 0.1, wet: 0.2, off: 0.15, carsLeft: 0.03, carsRight: 0.03 };
  for (const key in glide) glide[key] = 1 - Math.exp(-1 / (glide[key] * rate));

  const pipes = PIPES.map(([hz, sharpness, gain]) => ({ filter: bandPass(rate, hz, sharpness), gain }));
  const bright = lowPass(); const bright2 = lowPass(); const rumble = lowPass(); const bottom = lowPass();
  const air = [0, 1].map(() => ({ a: lowPass(), b: lowPass(), low: lowPass(), hiss: bandPass(rate, 1300, 0.6) }));
  const splash = [0, 1].map(() => bandPass(rate, 3200, 0.7));
  const rush = [0, 1].map(() => ({ a: lowPass(), b: lowPass(), low: lowPass() }));
  const road = lowPass(); const road2 = lowPass();
  const squeal = bandPass(rate, 850, 9); const squeal2 = bandPass(rate, 1270, 9);
  const metal = bandPass(rate, 2600, 5); const metal2 = bandPass(rate, 4100, 6);
  const crack = bandPass(rate, 700, 1.2);
  // Two real engines run side by side, one on full gas and one with the gas closed.
  const gasOn = recording && createPlayer(recording, ['on', 'light', 'idle'], rate);
  const gasOff = recording && createPlayer(recording, ['off', 'light', 'idle'], rate);

  let turn = 0;          // position in the engine cycle, 0..1 (two crankshaft turns)
  let pop = 0;           // a bang in the exhaust, dying away
  let time = 0;
  let gust = 0;
  const amount = (hz) => 1 - Math.exp(-2 * Math.PI * hz / rate);

  // The engine without a recording.
  function calculated(burning, noise, gasFlow, width, brightness) {
    const idling = clamp((3000 - now.rpm) / 1700, 0, 1);   // stands out when nothing else is loud
    const power = 0.24 + 0.8 * burning + 0.4 * idling;
    const source = gasFlow - 1.9 * width;        // about zero on average
    let exhaust = 0;
    for (const { filter, gain } of pipes) exhaust += gain * filter(source);
    const deep = rumble(source, amount(420));
    return Math.tanh(1.6 * power * (deep * 0.62 + bright2(bright(exhaust, brightness), brightness) * (0.55 + 1.25 * burning)));
  }

  // Fill the left and right channels with the next bit of sound.
  function render(left, right) {
    // These change slowly, so once per block is enough.
    const gas = clamp(now.load, 0, 1);
    const revs = clamp(now.rpm / 10000, 0, 1);
    const brightness = amount(900 + 4200 * gas * revs ** 1.5);
    // Each push of gas is shorter, compared with the cycle, when the engine turns slowly.
    const width = clamp(0.13 * now.rpm / 4000, 0.045, 0.13);
    const speed = clamp(now.speed / 83, 0, 1.2);
    const windCut = amount(250 + 420 * speed);
    const roadCut = amount(90 + 120 * speed);
    const bottomCut = amount(70);
    const windLow = amount(110);
    const rushCut = amount(750);
    const rushLow = amount(140);
    // Loudness of the recording: more gas and more revs are louder. Closed is also duller.
    const onLevel = 1.5 + 1.1 * revs;
    const offLevel = 0.75 + 0.75 * revs;
    const offBright = amount(1500 + 2500 * revs);
    if (recording) { gasOn.prepare(Math.max(now.rpm, 1000)); gasOff.prepare(Math.max(now.rpm, 1000)); }

    for (let i = 0; i < left.length; i++) {
      for (const key in glide) now[key] += glide[key] * (goal[key] - now[key]);
      time += 1 / rate;
      const burning = now.load * (1 - now.cut);

      // 1. Engine: one push of gas per cylinder, twice per crankshaft turn.
      const before = turn;
      turn += now.rpm / 120 / rate;
      if (turn >= 1) turn -= 1;
      const noise = Math.random() * 2 - 1;
      let gasFlow = 0;
      for (let c = 0; c < 4; c++) {
        const [strength, late] = CYLINDERS[c];
        let since = turn - c / 4 - late;
        since -= Math.floor(since);
        if (since < width) {
          const push = Math.sin(Math.PI * since / width);
          gasFlow += strength * push * push * (1 + 0.35 * noise * (0.3 + burning));
        }
      }
      // With the gas closed the exhaust sometimes crackles at high revs, once per cylinder.
      if (Math.floor(before * 4) !== Math.floor(turn * 4)
        && burning < 0.08 && now.rpm > 6000 && Math.random() < 0.018) pop = Math.max(pop, 0.55);
      pop *= 1 - 45 / rate;

      let engine;
      if (recording) {
        const open = Math.sin(Math.PI / 2 * clamp(burning, 0, 1) ** 0.6);
        const closed = Math.sqrt(1 - open * open);
        const quiet = 1 - 0.45 * now.cut;              // the short gap while changing gear
        engine = Math.tanh(1.25 * quiet * (onLevel * open * gasOn.next()
          + offLevel * closed * bright(gasOff.next(), offBright)));
      } else engine = calculated(burning, noise, gasFlow, width, brightness);
      engine -= bottom(engine, bottomCut);           // small speakers cannot play what is below this
      engine += (recording ? 0.45 : 0.7) * crack(noise * pop);

      // 2. Wind: noise that gets louder and higher with speed, with slow gusts.
      gust += (Math.random() - 0.5) * 0.02 - gust * 0.00004;
      const blow = speed ** 1.25 * (1 + clamp(gust * 0.12, -0.25, 0.25)) * (0.75 + 0.5 * now.helmet);
      // 3. Tyres: a low hum, a squeal at the limit of grip, and metal on the guard rail.
      const hum = 0.8 * road2(road(noise, roadCut), roadCut) * Math.min(1, speed * 2.5);
      const buzz = Math.sin(2 * Math.PI * (840 + 25 * Math.sin(time * 31)) * time);
      const tyre = now.slip * (0.5 * squeal(noise) + 0.35 * squeal2(noise) + 0.03 * buzz);
      const scrape = now.scrape * (1.1 * metal(noise) + 0.8 * metal2(noise)) * (0.75 + 0.25 * Math.sin(time * 95));

      const shared = loud.engine * 0.42 * engine * (1 - now.off) * (1 - 0.15 * now.helmet) + loud.tyres * (hum + tyre + scrape);
      for (let side = 0; side < 2; side++) {
        const { a, b, low, hiss } = air[side];
        const raw = Math.random() * 2 - 1;
        const air1 = b(a(raw, windCut), windCut);
        // Cars going by: tyres and air, a deeper rush than our own wind.
        const passing = rush[side].b(rush[side].a(raw, rushCut), rushCut);
        const others = 1.5 * (side ? now.carsRight : now.carsLeft) * (passing - 0.6 * rush[side].low(passing, rushLow));
        const wind = loud.tyres * others + loud.wind * blow * (2.1 * (air1 - low(air1, windLow)) + 0.03 * hiss(raw))
          + loud.tyres * 0.09 * now.wet * (0.12 + Math.min(1, speed * 2)) * splash[side](raw);   // rain, and water off the tyres
        (side ? right : left)[i] = Math.tanh(shared + wind);
      }
    }
  }

  return {
    render,
    set(values) { Object.assign(goal, values); },
    // A shift: a short bang from the exhaust.
    bang(strength) { pop = Math.max(pop, strength); },
  };
}
