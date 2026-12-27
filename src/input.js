// Keyboard and mouse -> smooth throttle, brake and lean. A key is on/off, but a real wrist is not,
// so the values ramp up and down quickly instead of jumping.
// We use physical key positions (event.code), so it also works on an Arabic layout.

const RAMP_UP = 4;     // per second
const RAMP_DOWN = 8;
const BLIP_UP = 10;    // a quick twist of the wrist while the clutch is in
const STEER_IN = 6;
const STEER_OUT = 7;

export function rampSteer(value, target, dt) {
  const leaningIn = target !== 0 && value * target >= 0;
  const step = (leaningIn ? STEER_IN : STEER_OUT) * dt;
  return value + Math.max(-step, Math.min(step, target - value));
}

// The mouse sets the lean directly: hold it still and the lean stays. counts: how far it moved.
// At sensitivity 50, about 1200 counts from the middle is full lean (4 cm with a usual mouse).
export function moveMouse(value, counts, sensitivity) {
  return Math.max(-1, Math.min(1, value + counts * sensitivity / 60000));
}

// The lean the player asks for, -1..1. steering: 'keyboard', 'mouse' or 'both'. With both, the
// keys push from where the mouse is, and a short tap gives only a small lean, as on the keyboard.
export function mixSteer(steering, keys, mouse) {
  if (steering === 'keyboard') return keys;
  if (steering === 'mouse') return mouse;
  return Math.max(-1, Math.min(1, mouse + Math.sign(keys) * Math.abs(keys) ** 1.5));
}

export function createInput({ onShift, onReset, onCamera, onMute, onWeather }) {
  const held = new Set();
  const input = { throttle: 0, brake: 0, steer: 0, pull: false, clutch: false };

  let on = false;      // keys do nothing while the menu is open
  let steering = 'keyboard';
  let keys = 0;        // -1..1, from A and D
  let mouse = 0;       // -1..1, where the mouse is
  let sensitivity = 50;

  addEventListener('keydown', (event) => {
    if (!on) return;
    if (event.ctrlKey || event.metaKey || event.altKey) return;
    if (event.code.startsWith('Arrow') || event.code === 'Space') event.preventDefault();
    if (event.repeat) return;
    held.add(event.code);
    if (event.code === 'KeyE') onShift(1);
    if (event.code === 'KeyQ') onShift(-1);
    if (event.code === 'KeyR') onReset();
    if (event.code === 'KeyC') onCamera();
    if (event.code === 'KeyM') onMute();
    if (event.code === 'KeyT') onWeather();
  });
  addEventListener('keyup', (event) => held.delete(event.code));
  addEventListener('blur', () => held.clear());
  addEventListener('mousemove', (event) => {
    if (on && steering !== 'keyboard') mouse = moveMouse(mouse, event.movementX, sensitivity);
  });

  const approach = (value, target, dt, up = RAMP_UP) => target > value
    ? Math.min(target, value + up * dt)
    : Math.max(target, value - RAMP_DOWN * dt);

  input.enable = (value) => { on = value; held.clear(); };
  input.centre = () => { keys = mouse = input.steer = 0; };     // after a fall or a restart
  input.steerWith = (value, speed) => {
    if (steering !== value) input.centre();
    steering = value;
    sensitivity = speed;
  };

  input.update = (dt) => {
    // Holding Shift gives half throttle or half brake, for the middle of a corner.
    const full = held.has('ShiftLeft') || held.has('ShiftRight') ? 0.5 : 1;
    const throttle = held.has('KeyW') || held.has('ArrowUp') ? full : 0;
    const brake = held.has('KeyS') || held.has('ArrowDown') ? full : 0;
    input.pull = held.has('Space');
    input.clutch = held.has('KeyF');
    input.throttle = approach(input.throttle, throttle, dt, input.clutch ? BLIP_UP : RAMP_UP);
    const right = held.has('KeyD') || held.has('ArrowRight') ? 1 : 0;
    const left = held.has('KeyA') || held.has('ArrowLeft') ? 1 : 0;
    keys = rampSteer(keys, right - left, dt);
    input.steer = mixSteer(steering, keys, mouse);
    input.brake = approach(input.brake, brake, dt);
  };
  return input;
}
