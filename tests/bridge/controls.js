// The keys and the mouse, from game/play/controls.cpp.
import { native } from './native.js';

export const { rampSteer, moveMouse } = native;
export const mixSteer = (steering, keys, mouse) => native.mixSteer(['keyboard', 'mouse', 'both'].indexOf(steering), keys, mouse);
