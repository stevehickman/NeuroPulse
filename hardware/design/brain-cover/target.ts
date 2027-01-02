/**
 * What the packing needs, read from target.json: where the brain is behind the inner face, and where a module may sit. No command of its own.
 *
 *   import { facesBrain, insideTarget, whyOut, bodyMargin, centreAllowed, coverSurface, litSlices } from "../brain-cover/target";
 *
 * FRAME (mm), as module-shape/geom.ts: +x forward, +y right, +z DOWN. A point need not lie exactly on the face: only its direction from the middle of the
 * face, (0, 0, -42.34), is used. The table steps by 2 degrees, 3 mm on the face, and is the same left and right.
 */
import { readFileSync } from "fs";
import { join } from "path";
import { extended, H0, RAD, type Surf, type V3 } from "./core";

export type Who = "small" | "median" | "large" | "any" | "all";
const T = JSON.parse(readFileSync(join(import.meta.dir, "target.json"), "utf8")) as { table: { el0: number; step: number; rows: string[]; reach: string[] }; rim: { outline: V3[] }; keepOuts: { name: string; halfY: number; end: "front" | "rear"; up: number }[] };
const { el0, step, rows, reach } = T.table, BIT = { small: 1, median: 2, large: 4 } as const;
export const RIM: V3[] = T.rim.outline;
const azEl = (p: V3): [number, number] => [Math.abs(Math.atan2(p[1], p[0])) / RAD, Math.atan2(-(p[2] + H0.zg), Math.hypot(p[0], p[1])) / RAD];
const cell = (t: string[], p: V3, none: string) => { const [a, e] = azEl(p), j = Math.round((e - el0) / step), i = Math.round(a / step); return j < 0 || j >= t.length ? none : t[j]![i]!; };
/** Does light sent straight in from here meet useful brain? "any": on at least one of the three heads (the default); "all": on every one. */
export const facesBrain = (p: V3, who: Who = "any"): boolean => { const c = +cell(rows, p, "0"); return who === "any" ? c > 0 : who === "all" ? c === 7 : (c & BIT[who]) > 0; };
/** In the target: it faces the brain of at least one head, whether or not a module can be put there. */
export const insideTarget = (p: V3): boolean => facesBrain(p, "any");
export type Reach = "main rim" | "ear" | "back section" | "blocked" | "no brain";
const WORD: Record<string, Reach> = { m: "main rim", e: "ear", b: "back section", x: "blocked", ".": "no brain" };
/** Who can cover this point: a module inside the main rim, only something at the ear, only a removable back section, or nothing. */
export const whyOut = (p: V3): Reach => WORD[cell(reach, p, ".")]!;

// the rim as a height all the way round, and the true distance to it along the face
const N = RIM.length, AZ = RIM.map((q) => Math.atan2(q[1], q[0]) / RAD), inside = (p: V3) => { const a = azEl(p)[0]; let lo = 0, hi = N - 1; while (hi - lo > 1) { const m = (lo + hi) >> 1; if (AZ[m]! < a) lo = m; else hi = m; } const t = AZ[hi]! > AZ[lo]! ? Math.max(0, Math.min(1, (a - AZ[lo]!) / (AZ[hi]! - AZ[lo]!))) : 0; return p[2] <= RIM[lo]![2] + (RIM[hi]![2] - RIM[lo]![2]) * t; };
const toRim = (p: V3) => { const y = Math.abs(p[1]); let d = Infinity; for (let i = 1; i < N; i++) { const a = RIM[i - 1]!, b = RIM[i]!, ex = b[0] - a[0], ey = b[1] - a[1], ez = b[2] - a[2], t = Math.max(0, Math.min(1, ((p[0] - a[0]) * ex + (y - a[1]) * ey + (p[2] - a[2]) * ez) / (ex * ex + ey * ey + ez * ez || 1))), X = p[0] - a[0] - t * ex, Y = y - a[1] - t * ey, Z = p[2] - a[2] - t * ez; d = Math.min(d, X * X + Y * Y + Z * Z); } return Math.sqrt(d); };
let grid: Float64Array | null = null; const GA = 180, GE = 135;
const table = () => { if (grid) return grid; const S = extended(() => 1), g = new Float64Array((GA + 1) * (GE + 1)); for (let j = 0; j <= GE; j++) for (let i = 0; i <= GA; i++) { const e = (j - 45) * RAD, a = i * RAD, f = S.foot([Math.cos(e) * Math.cos(a), Math.cos(e) * Math.sin(a), -H0.zg - Math.sin(e)]).p, d = toRim(f); g[j * (GA + 1) + i] = inside(f) ? d : -d; } return (grid = g); };
/** mm along the face from the new rim (negative: below it). `fit`: also keep out of the front and rear fit strips. A module body needs 5 or more all round (RULE.edge). */
export function bodyMargin(p: V3, fit = false): number {
  const g = table(), [a, e] = azEl(p), x = Math.min(GA - 1e-9, a), y = Math.max(0, Math.min(GE - 1e-9, e + 45)), i = Math.floor(x), j = Math.floor(y), u = x - i, v = y - j, k = j * (GA + 1) + i, m = g[k]! * (1 - u) * (1 - v) + g[k + 1]! * u * (1 - v) + g[k + GA + 1]! * (1 - u) * v + g[k + GA + 2]! * u * v; if (!fit) return m;
  let w = m; for (const q of T.keepOuts) if (q.end === "front" ? p[0] > 0 : p[0] < 0) w = Math.min(w, Math.max(Math.abs(p[1]) - q.halfY, -p[2] - q.up) + 5); return w; // the strip itself is the limit there, with no further 5 mm
}
/** The fixed inner face, carried on down to the new rim, ready for pack(), auditLayout() and overhang() of module-shape/geom.ts. `target`: keep only the samples that face the brain. */
export const coverSurface = (fit = false, target = false): Surf => { const S = extended((p) => bodyMargin(p, fit)); S.margin = (p) => bodyMargin(p, fit); if (target) { S.samples = S.samples.filter((s) => facesBrain(s.p)); S.areaCm2 = S.samples.reduce((a, s) => a + s.w, 0); } return S; };
/** Could a module `across` mm wide have its middle here? Tested with the circle that touches its flats, so a turned hexagon may still need up to 3 mm more at a corner. */
export const centreAllowed = (p: V3, across = 40, fit = false): boolean => bodyMargin(p, fit) >= 5 + (across / 2) * 0.98;
/** Which of the `n` pie slices of a flat module should light: those with at least half of their emitting area facing the brain. `at(u, v)` gives the point of the face; slice 0 is centred on the module's own +u direction, towards a flat. */
export function litSlices(at: (u: number, v: number) => V3, isField: (u: number, v: number) => boolean, reachMm: number, who: Who = "any", n = 6): { share: number; lit: boolean }[] {
  const tot = Array(n).fill(0), hit = Array(n).fill(0), R = Math.ceil(reachMm); for (let u = -R + 0.5; u < R; u++) for (let v = -R + 0.5; v < R; v++) { if (!isField(u, v)) continue; const k = Math.floor((Math.atan2(v, u) / (2 * Math.PI) + 1) * n + 0.5) % n; tot[k]++; if (facesBrain(at(u, v), who)) hit[k]++; } return tot.map((t, k) => ({ share: hit[k] / (t || 1), lit: hit[k] >= t / 2 }));
}
