// Connects the bike to its sound: what the engine, wind and tyres are doing right now.

// Turn the state of the bike into sound settings.
export function soundState(bike, input, cfg, helmet, wet) {
  const limiter = !bike.clutch && bike.rpm >= cfg.redlineRpm * 0.995 && input.throttle > 0.1;
  return {
    rpm: Math.min(bike.rpm, cfg.redlineRpm),
    load: input.throttle,
    speed: bike.speed,
    off: bike.fallen ? 1 : 0,          // the engine dies when the bike lies on its side
    // The rev limiter cuts the engine many times a second: brap-brap-brap.
    cut: bike.shiftTimer > 0 || bike.fuelCut || (limiter && Math.floor(performance.now() / 32) % 2) ? 1 : 0,
    // A wet tyre slides quietly.
    slip: bike.speed < 3 ? 0 : (wet ? 0.25 : 1) * Math.max(Math.min(1, (Math.abs(bike.slide) + bike.frontSlide) * 5), bike.gripLimited ? 0.8 : bike.stoppieLimited ? 0.3 : 0),
    scrape: bike.touchingRail || bike.fallen ? Math.min(1, bike.speed / 20) : 0,
    helmet: helmet ? 1 : 0,
    wet: wet ? 1 : 0,
  };
}

// How loud the traffic is on each side: close cars, and the more the speeds differ, the more they rush.
export function trafficSound(bike, cars) {
  let left = 0; let right = 0;
  for (const car of cars) {
    const across = car.x - bike.x;
    const along = Math.max(0, Math.abs(car.distance - bike.distance) - car.length / 2);
    const loud = Math.min(1, (0.25 * car.speed + Math.abs(car.speed - bike.speed)) / 30) / (1 + (along / 4) ** 2 + (across / 3) ** 2)
      * (car.kind === 2 ? 1.6 : 1);
    const side = Math.max(-1, Math.min(1, across / 2.5));
    left += loud * (1 - 0.7 * side); right += loud * (1 + 0.7 * side);
  }
  return { carsLeft: Math.min(1.5, left), carsRight: Math.min(1.5, right) };
}

// The recorded engine. The files are private and not saved in git, so they may be missing.
async function loadRecording(context) {
  try {
    const info = await (await fetch('/sounds/engine.json')).json();
    const sound = await context.decodeAudioData(await (await fetch('/sounds/engine.wav')).arrayBuffer());
    return { ...info, rate: sound.sampleRate, samples: sound.getChannelData(0).slice() };
  } catch {
    console.info('No engine recording in the sounds folder: using our own engine sound.');
    return null;
  }
}

// workletUrl: where soundWorklet.js is. main.js knows it, also in the finished exe.
export function createSound(cfg, settings, workletUrl) {
  const context = new AudioContext({ latencyHint: 'interactive' });
  const volume = context.createGain();
  volume.gain.value = 0;
  volume.connect(context.destination);
  let node = null;
  let gear = 1;
  let down = false;
  let muted = false;
  let paused = true;     // silent until Play is pressed
  let level = 0;
  let recorded = 0;
  let voice = null;
  const setLevel = () => volume.gain.setTargetAtTime(muted ? 0 : level, context.currentTime, 0.02);

  const ready = Promise.all([
    loadRecording(context),
    context.audioWorklet.addModule(workletUrl),
  ]).then(([recording]) => {
    node = new AudioWorkletNode(context, 'bike-sound', { outputChannelCount: [2], processorOptions: { settings, recording } });
    node.connect(volume);
    if (voice) node.port.postMessage({ voice });
    return Boolean(recording);
  }).catch((error) => console.error('No sound:', error));

  // Browsers only allow sound after the first key press, and it should stop when minimised.
  const wake = () => { if (!paused && !document.hidden && context.state !== 'running') context.resume(); };
  addEventListener('keydown', wake);
  addEventListener('pointerdown', wake);
  document.addEventListener('visibilitychange', () => (document.hidden ? context.suspend() : wake()));
  context.suspend();

  return {
    ready,               // resolves when the sound is loaded: true if there is an engine recording
    // value: 0..1
    setVolume(value) { level = value; setLevel(); },
    // Play the private recording instead of our own engine, if it is there.
    useRecording(value) { recorded = value ? 1 : 0; },
    // Another bike from the garage.
    useBike(numbers, engineVoice) {
      cfg = numbers;
      if (voice === engineVoice) return;
      voice = engineVoice;
      node?.port.postMessage({ voice });
    },
    pause(value) {
      paused = value;
      if (paused) context.suspend(); else wake();
    },
    update(bike, input, helmet, wet, cars = []) {
      if (!node) return;
      const state = { ...soundState(bike, input, cfg, helmet, wet), ...trafficSound(bike, cars), recorded };
      let bang = 0;
      if (bike.gear !== gear && bike.speed > 0) bang = bike.gear > gear ? 1 : 0.6;
      if (bike.fallen && !down) bang = 1;
      down = bike.fallen > 0;
      gear = bike.gear;
      node.port.postMessage({ state, bang });
    },
    toggleMute() {
      muted = !muted;
      setLevel();
      return muted;
    },
  };
}
