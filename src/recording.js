// Plays a recorded engine at any rpm. The recording is cut into short pieces, we pick pieces
// that were recorded near the rpm we need, and blend each one into the next. A piece is
// also played a little faster or slower, so its note always matches the engine exactly.
// recording: { rate, samples, step (seconds between rpm readings), clips: [{ kind, start, length, rpm }] }

const CLOSE = 0.035;          // a new piece starts within 3.5% of the rpm we need
const FAR = 0.08;             // and is left behind when it is 8% away

function rpmIn(clip, seconds, step) {
  const at = Math.min(Math.max(seconds / step, 0), clip.rpm.length - 1.001);
  const i = Math.floor(at);
  return clip.rpm[i] + (clip.rpm[i + 1] - clip.rpm[i]) * (at - i);
}

// kinds: which clips this player may use, for example ['on', 'idle'].
export function createPlayer(recording, kinds, rate) {
  const { samples, step } = recording;
  const speedUp = recording.rate / rate;
  const clips = recording.clips.filter((clip) => kinds.includes(clip.kind));

  // Every place a piece can start, sorted by rpm. The end of a clip is left out, so there
  // is always something left to play.
  const starts = [];
  for (const clip of clips) {
    const last = clip.length - Math.min(0.12, clip.length * 0.4);
    for (let t = 0.03; t < last; t += step) starts.push({ clip, t, rpm: rpmIn(clip, t, step) });
  }
  starts.sort((a, b) => a.rpm - b.rpm);

  function choose(rpm) {
    let low = 0; let high = starts.length;
    const first = (value) => {
      low = 0; high = starts.length;
      while (low < high) { const mid = (low + high) >> 1; if (starts[mid].rpm < value) low = mid + 1; else high = mid; }
      return low;
    };
    const from = first(rpm * (1 - CLOSE)); const to = first(rpm * (1 + CLOSE));
    if (to > from) return starts[from + Math.floor(Math.random() * (to - from))];
    return starts[Math.min(from, starts.length - 1)];     // nothing that close: take the nearest
  }

  const read = (position) => {
    const i = Math.floor(position);
    const a = samples[i] || 0;
    return a + ((samples[i + 1] || 0) - a) * (position - i);
  };
  const pace = (piece, rpm) => speedUp * rpm / rpmIn(piece.clip, piece.position / recording.rate - piece.clip.start, step);

  function start(rpm) {
    const { clip, t } = choose(rpm);
    return { clip, position: (clip.start + t) * recording.rate, pace: 1, age: 0, life: (0.16 + 0.2 * Math.random()) * rate };
  }

  // Slide the new piece until its pulses line up with the old one. Without this the two
  // would cancel each other out for a moment, and the engine would seem to flutter.
  function lineUp(piece, old, rpm) {
    const cycle = 120 / rpm * rate;       // samples in one full engine cycle
    const hop = Math.max(1, Math.round(cycle / 160));
    const wanted = [];
    for (let i = 0; i < 128; i++) wanted.push(read(old.position + i * hop * 1.5 * old.pace));
    let best = -Infinity; let bestShift = 0;
    for (let shift = 0; shift < cycle; shift += hop) {
      let match = 0;
      for (let i = 0; i < 128; i++) match += wanted[i] * read(piece.position + (shift + i * hop * 1.5) * piece.pace);
      if (match > best) { best = match; bestShift = shift; }
    }
    piece.position += bestShift * piece.pace;
  }

  let now = null;      // the piece playing
  let old = null;      // the piece fading out
  let fade = 1; let fadeStep = 0;

  return {
    // Call once per block of sound, before next().
    prepare(rpm) {
      now ??= start(rpm);
      const end = (now.clip.start + now.clip.length) * recording.rate;
      const overlap = Math.min(0.06, Math.max(0.012, 0.7 * 120 / rpm)) * rate;
      const left = (end - now.position) / now.pace;
      const recorded = rpmIn(now.clip, now.position / recording.rate - now.clip.start, step);
      const drifted = Math.abs(recorded / rpm - 1) > FAR && now.age > overlap;
      if (!old && (now.age > now.life || drifted || left < overlap + 300)) {
        old = now;
        old.pace = pace(old, rpm);
        now = start(rpm);
        now.pace = pace(now, rpm);
        lineUp(now, old, rpm);
        fade = 0; fadeStep = 1 / overlap;
      }
      now.pace = pace(now, rpm);
      if (old) old.pace = pace(old, rpm);
    },
    // The next sample.
    next() {
      let out = read(now.position);
      now.position += now.pace; now.age++;
      if (old) {
        fade += fadeStep;
        if (fade >= 1) old = null;
        else { out = out * fade + read(old.position) * (1 - fade); old.position += old.pace; }
      }
      return out;
    },
  };
}
