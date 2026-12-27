// Runs the sound on its own thread, so a slow picture can never make it stutter.
import { createSynth } from './synth.js';

registerProcessor('bike-sound', class extends AudioWorkletProcessor {
  constructor({ processorOptions }) {
    super();
    const synth = createSynth(sampleRate, processorOptions.settings, processorOptions.recording);
    this.port.onmessage = ({ data }) => {
      if (data.voice) synth.setVoice(data.voice);
      if (data.bang) synth.bang(data.bang);
      if (data.state) synth.set(data.state);
    };
    this.synth = synth;
  }

  process(inputs, [[left, right = left]]) {
    this.synth.render(left, right);
    return true;
  }
});
