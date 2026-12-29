/**
 * Shared geometry of the brain-cover study: the brain and skin of brain.json scaled to three heads, each worn in the fixed inner shape of module-shape/geom.ts.
 * CALCULATED; nothing is measured. No command of its own: cover.ts writes target.json, target.ts reads it for the packing.
 * FRAME (mm), as module-shape/geom.ts: +x forward, +y right, +z DOWN, origin midway between the shell's ear canals. "Height" below always means -z, mm above that origin.
 */
import { readFileSync } from "fs";
import { join } from "path";
import { headSurf } from "../checks/packing/pack-core";
import { dirToShell, H0, RAD, rd, shellEdge, toHead, toShell, unit, wear, type Surf, type V3, type Worn } from "../module-shape/geom";

export const J = JSON.parse(readFileSync(join(import.meta.dir, "brain.json"), "utf8")) as { head: { L: number; B: number; H: number }; marks: Record<string, V3>; brain: { cell: number; lo: V3; n: V3; bits: string }; skin: V3[] };
export const RULES = {
  deepest: 25,      // mm of scalp, skull and fluid a straight ray may cross before it meets brain. See brain-cover.md section 3
  spread: 13,       // mm: half of the 26.2 mm edge width of NP-OPT-PSF-001 section 3
  neck: 10,         // mm below the inion line that still counts as reached: the lowest row with a measured depth (Hardwick 2014)
  cheek: 8,         // mm above the tragion: taken as the top of the cheekbone arch. Judgement, on the average head
  socket: 52,       // mm forward: 20 mm behind the outer rim of the eye socket, which is taken 34 mm behind the brow. Judgement, on the average head
  brow: 33,         // mm above the tragion: under the brow ridge there is no brain in front, only eye and sinus. Average head
  ear: { back: -35, front: 7, top: 30 }, // the outer ear, average head. The top is headfit.ts's own figure
};
const bits = Buffer.from(J.brain.bits, "base64"), { cell: C, lo, n: N } = J.brain;
/** The slit between the two halves of the brain is closed over 4.5 mm each side: light spreads across it. */
export const isBrain = (x: number, y0: number, z: number) => { const y = Math.max(4.5, Math.abs(y0)), i = Math.round((x - lo[0]) / C), j = Math.round((y - lo[1]) / C), k = Math.round((z - lo[2]) / C); if (i < 0 || j < 0 || k < 0 || i >= N[0] || j >= N[1] || k >= N[2]) return false; const q = (k * N[1] + j) * N[0] + i; return ((bits[q >> 3]! >> (q & 7)) & 1) === 1; };

/** A head wearing the shape. sx, sy, sz stretch the average head to this one; `shift` and `tip` move the brain in it, for the error sums. */
export interface Case { w: Worn; sx: number; sy: number; sz: number }
export const caseOf = (name: string, q: number): Case => { const w = wear(name, q); return { w, sx: w.h.L / J.head.L, sy: w.h.B / J.head.B, sz: w.h.H / J.head.H }; };
export const CASES: Case[] = [caseOf("small", 0.05), caseOf("median", 0.5), caseOf("large", 0.95)];
export interface Err { up?: number; fwd?: number; tip?: number; deepest?: number }
/** From a point of the inner face, straight in along the face's normal: mm of tissue before brain, or Infinity. */
export function tissue(c: Case, p: V3, n: V3, e: Err = {}): number {
  const a = toHead(p, c.w.pose), b = toHead([p[0] - n[0], p[1] - n[1], p[2] - n[2]], c.w.pose), d: V3 = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], t0 = (e.tip ?? 0) * RAD, ct = Math.cos(t0), st = Math.sin(t0); let skin = -1;
  for (let t = -4; t < 75; t += 1) { const x = a[0] + d[0] * t, y = a[1] + d[1] * t, z = a[2] + d[2] * t; if (skin < 0) { if (c.w.h.f(x, y, z) >= 1) continue; skin = t; } const u = x - (e.fwd ?? 0), v = z - (e.up ?? 0); if (isBrain((ct * u + st * v) / c.sx, y / c.sy, (-st * u + ct * v) / c.sz)) return t - Math.max(skin, -4); if (t - skin > 60) break; }
  return Infinity;
}
/** Height of the inion of this head, in the head's frame. The head model puts it at 0; the atlas's EEG table at -8 on its own head. */
export const inionZ = (c: Case) => (J.marks.inionOfEegTable![2] / 2) * c.sz;
export type Why = "faces" | "face" | "cheek" | "ear" | "neck" | "deep";
export function faces(c: Case, p: V3, n: V3, e: Err = {}): Why {
  const h = toHead(p, c.w.pose), x = h[0] / c.sx, z = h[2] / c.sz, E = RULES.ear, t = tissue(c, p, n, e); if (t > (e.deepest ?? RULES.deepest)) return "deep";
  if (x > RULES.socket && z < RULES.brow) return "face"; if (x > E.back && x < E.front && z < E.top) return "ear"; if (x >= E.front && z < RULES.cheek) return "cheek"; return x < -40 && h[2] < inionZ(c) - RULES.neck ? "neck" : "faces";
}
/** The fixed inner face with the same formula carried on below today's edge, down to 45 degrees under its middle. */
export const extended = (over: (p: V3) => number): Surf => headSurf("extended", H0.zg, (u) => H0.ray(u) as V3, (p) => H0.grad(...p) as V3, (q) => over([q[0], q[1], -q[2]]), []); // headSurf hands over points with z up
export { dirToShell, H0, RAD, rd, shellEdge, toHead, toShell, unit, type Surf, type V3 };
