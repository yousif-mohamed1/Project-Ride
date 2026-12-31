// The bikes and what the player can choose. All of it comes from the C++ (game/play/settings.cpp).
import { native, readConfig } from './native.js';

export const BIKES = ['super', 'litre', 'light', 'h2r', 's1000rr', 'cruiser-1800'];
export const SETUPS = { suspension: ['soft', 'normal', 'hard'], gearing: ['short', 'normal', 'long'], power: ['rain', 'normal', 'tuned'] };

function place(list, name) {
  const at = list.indexOf(name);
  if (at < 0) throw new Error(`${name} is not one of ${list.join(', ')}`);
  return at;
}
function choose({ bike = 'super', road = 'dry', suspension = 'normal', gearing = 'normal', power = 'normal' }) {
  native.chooseBike(place(BIKES, bike), place(['dry', 'wet'], road), place(SETUPS.suspension, suspension),
    place(SETUPS.gearing, gearing), place(SETUPS.power, power));
}

// The numbers for the physics, as an object: { ...makeConfig({ bike: 'h2r' }), mass: 300 } makes a heavier one.
export function makeConfig(options) {
  choose(options);
  native.makeConfig();
  return readConfig();
}
export const bikeConfig = makeConfig({ road: 'dry' });
export const wetConfig = makeConfig({ road: 'wet' });

// What steering with the mouse changes. level: how much the bike helps.
export function mouseConfig(level) {
  choose({});
  native.rideWithMouse(place(['off', 'light', 'strong'], level));
  const { tapSoftness, corneringAssist, straightenAssist } = readConfig();
  return { tapSoftness, corneringAssist, straightenAssist };
}

// Full gas on a straight dry road: horsepower, 0-100 km/h in seconds and top speed in km/h.
export function measure(options) {
  choose(options);
  native.measure();
  return { power: native.measuredPower(), to100: native.measuredTo100(), top: native.measuredTop() };
}
