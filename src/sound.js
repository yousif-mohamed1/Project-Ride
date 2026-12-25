// Connects the bike to its sound: what the engine, wind and tyres are doing right now.

// Turn the state of the bike into sound settings.
export function soundState(bike, input, cfg, helmet) {
  const limiter = bike.rpm >= cfg.redlineRpm * 0.995 && input.throttle > 0.1;
  return {
    rpm: Math.min(bike.rpm, cfg.redlineRpm),
    load: input.throttle,
    speed: bike.speed,
    // The rev limiter cuts the engine many times a second: brap-brap-brap.
    cut: bike.shiftTimer > 0 || (limiter && Math.floor(performance.now() / 32) % 2) ? 1 : 0,
    slip: bike.speed < 3 ? 0 : bike.gripLimited ? 0.8 : bike.stoppieLimited ? 0.3 : 0,
    scrape: bike.touchingRail ? Math.min(1, bike.speed / 20) : 0,
    helmet: helmet ? 1 : 0,
  };
}

export function createSound(cfg, settings) {
  const context = new AudioContext({ latencyHint: 'interactive' });
  const volume = context.createGain();
  volume.gain.value = settings.volume;
  volume.connect(context.destination);
  let node = null;
  let gear = 1;
  let muted = false;

  context.audioWorklet.addModule(new URL('./soundWorklet.js', import.meta.url)).then(() => {
    node = new AudioWorkletNode(context, 'bike-sound', { outputChannelCount: [2], processorOptions: settings });
    node.connect(volume);
  }).catch((error) => console.error('No sound:', error));

  // Browsers only allow sound after the first key press, and it should stop when minimised.
  const wake = () => { if (!document.hidden && context.state !== 'running') context.resume(); };
  addEventListener('keydown', wake);
  addEventListener('pointerdown', wake);
  document.addEventListener('visibilitychange', () => (document.hidden ? context.suspend() : context.resume()));

  return {
    context,
    volume,
    update(bike, input, helmet) {
      if (!node) return;
      const state = soundState(bike, input, cfg, helmet);
      let bang = 0;
      if (bike.gear !== gear && bike.speed > 0) bang = bike.gear > gear ? 1 : 0.6;
      gear = bike.gear;
      node.port.postMessage({ state, bang });
    },
    toggleMute() {
      muted = !muted;
      volume.gain.setTargetAtTime(muted ? 0 : settings.volume, context.currentTime, 0.02);
      return muted;
    },
  };
}
