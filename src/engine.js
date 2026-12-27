// Our own engine: a supercharged four cylinder, calculated one sample at a time. No recording.
// Each cylinder fires a pulse of gas into its own pipe, the pipes meet and ring, the air box
// breathes in, and the gears and the supercharger sing. The way of building it (pulses made from
// a phased cosine, changes that travel from cylinder to cylinder, pipes as delays) follows
// Farnell, "Designing Sound", the chapter about cars.

const clamp = (value, min, max) => Math.min(max, Math.max(min, value));

const SOUND_SPEED = 540;                                  // m/s, in hot exhaust gas
const PIPES = [0.62, 0.66, 0.64, 0.67];                   // m, one per cylinder. Not equal: that is the growl
const COLLECTOR = 0.78;                                   // m, from where they meet to the open end
// No two cylinders are exactly alike. [strength, timing error in parts of a cycle]
const CYLINDERS = [[1, 0], [0.9, 0.004], [1.05, -0.003], [0.95, 0.003]];
// The silencer and the body let some notes through better. [Hz, sharpness, loudness]
const BODY = [[200, 0.9, 0.35], [440, 1.6, 1.0], [980, 1.5, 3.4], [1900, 1.5, 2.2], [3300, 1.5, 0.9]];
const GEAR_TEETH = 21;                                    // the gears that turn the supercharger

function bandPass(rate, hz, sharpness) {
  const f = 2 * Math.sin(Math.PI * Math.min(hz, rate / 7) / rate);
  let low = 0; let band = 0;
  return (input) => {
    low += f * band;
    band += f * (input - low - band / sharpness);
    return band / sharpness;
  };
}

// A pipe: what goes in comes out later.
function delay(rate, seconds) {
  const samples = new Float32Array(Math.ceil(seconds * rate) + 2);
  const whole = Math.floor(seconds * rate); const part = seconds * rate - whole;
  let at = 0;
  return {
    read() {
      const a = (at - whole + samples.length) % samples.length;
      const b = (a - 1 + samples.length) % samples.length;
      return samples[a] * (1 - part) + samples[b] * part;
    },
    write(value) { samples[at] = value; at = (at + 1) % samples.length; },
  };
}

// voice: charger 1 = supercharger whine, 0 = none. pipes: their length, longer = deeper.
// fires: when each cylinder fires, in parts of a cycle. Uneven = a growl.
const NORMAL = { charger: 1, pipes: 1, fires: [0, 0.25, 0.5, 0.75] };

export function createEngine(rate, { charger, pipes: size, fires } = NORMAL) {
  const pipes = PIPES.map((length) => delay(rate, size * length / SOUND_SPEED));
  const collector = delay(rate, size * 2 * COLLECTOR / SOUND_SPEED);        // there and back
  const body = BODY.map(([hz, sharpness, gain]) => ({ filter: bandPass(rate, hz / size, sharpness), gain }));
  const intake = bandPass(rate, 520, 1.4); const intakeAir = bandPass(rate, 1500, 0.8);
  const chirpLow = bandPass(rate, 1900, 4); const chirpHigh = bandPass(rate, 3300, 5);
  const amount = (hz) => 1 - Math.exp(-2 * Math.PI * hz / rate);
  const wall = amount(3800);                              // the pipe swallows the high notes first
  const slow = amount(18);

  const strength = CYLINDERS.map(([loud]) => loud);
  const late = CYLINDERS.map(([, error]) => error);
  const ready = [false, false, false, false];
  let turn = 0;                 // the engine's cycle, 0..1 (two turns of the crankshaft)
  let gears = 0;
  let back = 0; let before = 0; let dull = 0; let dull2 = 0;
  let boost = 0;                // the supercharger follows the revs and the gas a little later
  let chirp = 0; let flutter = 0; let wander = 0;
  let sharp = 60; let average = 0; let cut = 1; let gasNow = 0; let revsNow = 0;

  return {
    // Once per block of sound: the things that change slowly.
    prepare(rpm, load) {
      revsNow = clamp(rpm / 14000, 0, 1.1);
      const gas = clamp(load, 0, 1);
      sharp = 14 + 60 * (1 - revsNow) ** 2 + 26 * gas;    // short, hard pulses when slow or on the gas
      average = 1 / Math.sqrt(1 + sharp);
      cut = amount(850 + 1500 * revsNow + 2400 * gas * revsNow);
      // Gas closed at high boost: the air has nowhere to go and chirps back out.
      if (gasNow - gas > 0.35 && boost > 0.35) chirp = boost;
      gasNow += 0.12 * (gas - gasNow);
    },

    // burning: 0 = gas closed or ignition cut, 1 = full gas. noise: -1..1
    next(rpm, burning, noise) {
      turn += rpm / 120 / rate;
      if (turn >= 1) turn -= 1;
      const idle = clamp((3200 - rpm) / 1900, 0, 1);
      const power = 0.42 + 0.25 * revsNow * (1 - burning) + 0.58 * burning + 1.6 * idle;
      wander += slow * (noise - wander);

      let gas = 0; let breath = 0;
      for (let c = 0; c < 4; c++) {
        let since = turn - fires[c] - late[c];
        since -= Math.floor(since);
        // Between two bangs of this cylinder: choose how strong the next one is.
        if (since > 0.5 && ready[c]) {
          ready[c] = false;
          const [loud, error] = CYLINDERS[c];
          const uneven = 0.07 + 0.16 * idle + 0.1 * (1 - burning);
          strength[c] = loud * (1 + uneven * (2 * Math.random() - 1));
          late[c] = error + (0.0012 + 0.004 * idle) * (2 * Math.random() - 1);
        } else if (since < 0.5) ready[c] = true;
        const wave = Math.sin(Math.PI * since);
        const pulse = 1 / (1 + sharp * wave * wave);
        // Burning gas is rough: noise that is only there during the bang.
        const push = strength[c] * (pulse - average + 0.17 * pulse * noise * (0.35 + 0.65 * burning));
        gas += pipes[c].read();
        pipes[c].write(push);
        breath += pulse * pulse;
      }

      // The pulses run to the open end; there a part turns around and comes back upside down.
      const echo = collector.read();
      back += wall * (echo - back);
      const inside = gas - 0.52 * back;
      collector.write(inside);
      // An open end sends out changes of pressure, more than the pressure itself.
      const out = 0.35 * inside + 2.2 * (inside - before) * (rate / 48000);
      before = inside;

      let exhaust = 0.1 * inside;
      for (const { filter, gain } of body) exhaust += gain * filter(out);
      dull += cut * (exhaust - dull);
      dull2 += cut * (dull - dull2);

      // Intake: the air box roars in time with the cylinders, only with the gas open.
      const roar = burning * (0.35 + 0.65 * revsNow) * (0.5 * intake(gas) + 0.16 * intakeAir(noise * breath));

      // Supercharger: a whine from its gears, and a chirp when the gas closes.
      boost += (charger * revsNow * revsNow * (0.25 + 0.75 * burning) - boost) * 6 / rate;
      gears += rpm / 60 * GEAR_TEETH / rate;
      if (gears >= 1) gears -= Math.floor(gears);
      const whine = boost * 0.045 * (Math.sin(2 * Math.PI * gears + 2 * wander) + 0.4 * Math.sin(4 * Math.PI * gears));
      flutter += 34 / rate;
      if (flutter >= 1) flutter -= 1;
      chirp *= 1 - 7 / rate;
      const pulsing = Math.sin(Math.PI * flutter) ** 4;
      const blowOff = chirp * pulsing * (1.6 * chirpLow(noise) + 1.2 * chirpHigh(noise));

      return Math.tanh(2.6 * power * dull2 + 0.6 * roar) + whine + 1.2 * blowOff;
    },
  };
}
