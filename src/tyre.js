// How a tyre grips, using the "Magic Formula" that tyre engineers use. A tyre only pushes
// when it slips a little. More slip gives more grip, up to a peak. After the peak the grip
// fades, and that is the moment a tyre lets go.
// slip: 0.1 means the rubber moves 10% faster than the road, or points about 6 degrees away.

// Grip compared with the weight on the tyre.
export function tyreGrip(slip, cfg) {
  const steep = Math.tan(Math.PI / 2 / cfg.tyreShape) / cfg.tyrePeakSlip;
  return cfg.tyreGrip * Math.sin(cfg.tyreShape * Math.atan(steep * slip));
}

// The other way round: how much slip gives this share (0..1) of the best grip.
export function slipFor(share, cfg) {
  const steep = Math.tan(Math.PI / 2 / cfg.tyreShape) / cfg.tyrePeakSlip;
  return Math.tan(Math.asin(Math.min(share, 0.985)) / cfg.tyreShape) / steep;
}
