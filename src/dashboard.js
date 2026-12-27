// Speed, gear, rpm, and the 0-100 / 0-200 / top speed records.
import { cornerSpeed } from './physics.js';
import { roadCurvature } from './road.js';

const $ = (id) => document.getElementById(id);

export function createDashboard() {
  const el = Object.fromEntries(
    ['speed', 'gear', 'rpm', 'rpmFill', 'hint', 'lean', 't100', 't200', 'top'].map((id) => [id, $(id)]),
  );
  let timer = 0;
  let times = {};
  let top = 0;

  // Called every physics step so the times are accurate.
  function record(bike, dt) {
    const kmh = bike.speed * 3.6;
    if (bike.speed === 0) { timer = 0; times = {}; return; }
    timer += dt;
    if (kmh >= 100) times.t100 ??= timer;
    if (kmh >= 200) times.t200 ??= timer;
    top = Math.max(top, kmh);
  }

  // Is there a bend ahead that we cannot reach at a safe speed without braking?
  function tooFast(bike, cfg) {
    for (let ahead = 0; ahead <= 500; ahead += 10) {
      const safe = cornerSpeed(roadCurvature(bike.distance + ahead), cfg);
      if (bike.speed ** 2 > safe ** 2 + 2 * 7 * ahead) return true;   // braking at 7 m/s^2
    }
    return false;
  }

  const FALLS = ['', 'LOW SIDE', 'HIGH SIDE', 'CRASH', 'FLIPPED OVER', 'OVER THE BARS'];

  function hintFor(bike, cfg) {
    if (bike.fallen) return `${FALLS[bike.fallen]}   (R: get up)`;
    if (bike.frontSlide > 0.03) return 'FRONT SLIDING! LET GO OF THE BRAKE';
    if (bike.wheelie > 0.75) return 'TOO HIGH! LET GO OF THE GAS AND TAP THE BRAKE';
    if (bike.stoppie > 0.5) return 'TOO HIGH! LET GO OF THE BRAKE';
    if (bike.touchingRail) return 'GUARD RAIL';
    if (bike.clutch) return tooFast(bike, cfg) ? 'BRAKE! CORNER' : 'CLUTCH IN';
    if (bike.rpm > cfg.redlineRpm * 0.93 && bike.gear < cfg.gears.length) return 'SHIFT UP (E)';
    if (bike.airborne && bike.speed > 10) return 'IN THE AIR';
    if (tooFast(bike, cfg)) return 'BRAKE! CORNER';
    if (Math.abs(bike.slide) > 0.07) return 'SLIDING';
    if (bike.stoppie > 0.08) return `BACK WHEEL UP ${Math.round(bike.stoppie * 57.3)}°`;
    if (bike.gripLimited) return 'TYRE GRIP LIMIT';
    if (bike.wheelie > 0.12) return `WHEELIE ${Math.round(bike.wheelie * 57.3)}°`;
    if (bike.wheelieLimited) return 'FRONT WHEEL LIGHT';
    if (bike.stoppieLimited) return 'REAR WHEEL LIGHT';
    return '';
  }

  function draw(bike, cfg) {
    el.speed.textContent = Math.round(bike.speed * 3.6);
    el.gear.textContent = bike.gear;
    el.lean.textContent = Math.round(Math.abs(bike.lean) * 180 / Math.PI);
    el.rpm.textContent = Math.round(bike.rpm / 100) * 100;
    el.rpmFill.style.transform = `scaleX(${Math.min(bike.rpm / cfg.redlineRpm, 1)})`;
    el.rpmFill.classList.toggle('shift', bike.rpm > cfg.redlineRpm * 0.93);
    el.hint.textContent = hintFor(bike, cfg);
    // Keep the last result on screen after stopping, until the next run beats the mark.
    for (const id of ['t100', 't200']) if (times[id]) el[id].textContent = `${times[id].toFixed(2)} s`;
    el.top.textContent = `${Math.round(top)} km/h`;
  }

  function reset() {
    timer = 0; times = {}; top = 0;
    el.t100.textContent = el.t200.textContent = '--';
  }
  return { record, draw, reset };
}
