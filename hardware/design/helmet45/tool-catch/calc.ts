/**
 * Sums for the tool catch. No command of its own: tool-catch.ts writes and checks the files. CALCULATED, nothing measured. (J) marks a judgement.
 * Frame as ../module/geometry.ts: y from the module's middle toward the catch flat, r depth away from the head, mm, N. The leaf is worked out as catches() there does.
 */
import { CONTACT, G, HALF, RAD, rd, S3 } from "../module/geometry";
/** The slot, leaf and tool. Every size here without a source is a judgement of this study. */
export const T = {
  slotWide: 6, slotTo: 21.75, slotDeepTo: 4.95, shelfFrom: 4.15, wallAtSlotIn: 20.95, pocket: HALF + G.clear, ledge: HALF + G.clearCatch, ledgeNotch: 6.6, hookR: 5.5, tipR: 5.05, rootR: 11.8,
  leafW: 14, hookEach: 4, leafRoot: 0.87, leafTip: 0.62, leafOut: 22.4, hookTip: HALF + G.protrude, boss: 22.65, tongueWide: 5, tongue: 0.65, tongueTip: 0.85, tongueFloat: 0.05, tongueTo: 7.8, toolRampDeg: 20, leadDeg: 25, nib: 0.35, nibWide: 2, keyAF: 0.88, keyCorner: 0.99,
};
const E = 2600, I = (s: number) => { const L = T.rootR - T.tipR, t = T.leafRoot + ((T.leafTip - T.leafRoot) * s) / L; return { t, I: (T.leafW * t ** 3) / 12 }; };
export function leaf(massG: number) {
  const h = T.rootR - T.hookR, n = 4000, unit = (() => { let v = 0; for (let i = 0; i < n; i++) { const s = ((i + 0.5) / n) * h; v += ((h - s) ** 2 / (E * I(s).I)) * (h / n); } return v; })(), strain = (F: number) => { let m = 0; for (let i = 0; i < 200; i++) { const s = (i / 200) * h, q = I(s); m = Math.max(m, (F * (h - s) * q.t) / 2 / (E * q.I)); } return 100 * m; };
  const inner = T.pocket - T.tongueFloat - T.tongueTip, move = T.boss - inner, F = move / unit, engage = T.hookTip - T.ledge, snap = engage / unit, mu = 0.2, push = (deg: number) => { const a = Math.tan(deg * RAD); return (a + mu) / (1 - mu * a); }, k = push(T.leadDeg), hook = T.hookTip - T.boss, clear = T.ledge - (inner + hook), keyClear = T.ledge - (T.pocket - T.keyAF + hook), tol = 0.2, worstHold = engage - G.clearCatch - G.tol;
  const buckle = (Math.PI ** 2 * 1800 * I(h / 2).I) / (4 * h * h), near = CONTACT.nearHookWorst, drop = ((massG / 1000) * 200 * 9.81) / 2;
  return { bossMovesMm: move, forceOnEachLeafN: F, strainPctReleased: strain(F), strainPctPassingTheLedge: strain(snap), pushToolN: 2 * F * push(T.toolRampDeg), pushOneHexKeyN: F * push(T.toolRampDeg), hookClearsLedgeByMm: clear, hookClearsWorstMm: clear - tol, withHexKeyClearsMm: keyClear, withHexKeyClearsWorstMm: keyClear - tol, holdsOnMm: engage, holdsOnWorstMm: worstHold, pressHomeN: 2 * snap * k + CONTACT.forceAll + 3, pressHomeWorstN: 2 * snap * k + CONTACT.forceWorst + 3.7, buckleN: buckle, worstOnHookN: near, withHairPullN: near + 10, marginHair: buckle / (near + 10), marginDrop: buckle / (near + drop), hookBearingMPaInADrop: (near + drop) / (2 * T.hookEach * worstHold), springsLiftReleasedModuleWithN: CONTACT.forceAll + 3, gapReleasedLeafToWallMm: T.leafOut - I(h).t - move - G.wallOutFoot, slotMm: T.pocket - T.slotTo, spareInBothSlotsMm: 2 * (T.pocket - T.slotTo - T.tongueTip) };
}
/** What has to fit in the border, from the light opening outward. */
export const stack = (border: number) => { const f = HALF - border; return { borderMm: border, lightOpeningHalfMm: f, borderLeftAtTheSlotMm: rd(T.slotTo - f), wallAtTheSlotMm: rd(T.slotTo - T.wallAtSlotIn), windowBondAtTheSlotMm: rd(T.slotTo - f), windowBondElsewhereMm: border, lightBoardEdgeAtCatchMm: rd(f - 0.15) }; };
/** cm2 that the plain hexagon counts too much, if the same border is kept along the cut corner. */
export const keyLoss = (border: number) => { const d = (HALF - border) / Math.cos(30 * RAD) - (23.5 - border); return d > 0 ? (d * d * S3) / 100 : 0; };
