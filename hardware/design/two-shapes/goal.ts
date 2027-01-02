/**
 * The brain target for the packer: which ground a module may use, which slices light on which head, and how well a layout covers the brain.
 * No command of its own. CALCULATED from ../brain-cover/target.ts; nothing is measured. Frame as ../module-shape/geom.ts, z down.
 *
 * GROUND. The new rim of ../brain-cover (temples at 18 mm) or today's edge; 5 mm true distance along the face; the rear strip kept, the front strip free.
 * SLICES. One slice for each side of the outline, cut from the middle to the corners. A slice lights on a head if at least half its light area faces that
 * head's brain. A module that reaches below 42.3 mm in front of the ear follows the small head's list on every head (brain-cover.md section 10, item 3).
 * SCORE, for the search only (judgement): for each head, each cm2 of target counts 1 if it lies under a lit slice; if not, half of what is left of it at its
 * distance from the nearest lit slice, falling in a straight line to nothing at 13 mm, half the 26.2 mm blur of NP-OPT-PSF-001. So a wide dark gap costs more
 * than the same area in narrow strips. Mean of the three heads.
 */
import { extended } from "../brain-cover/core";
import { bodyMargin, facesBrain, RIM } from "../brain-cover/target";
import { dot, H0, inset, place, RAD, rimOf, RULE, shellEdge, sub, sum, type Mod, type Shape, type V3 } from "../module-shape/geom";
import { AIM, all, S, type Body, type Layout, type P2, type Pair } from "./mix";

export const WHO = ["small", "median", "large"] as const, SPREAD = 13;
export type Rim = "new" | "today";
const G = extended(() => 1), foot = (az: number, el: number) => G.foot([Math.cos(el * RAD) * Math.cos(az * RAD), Math.cos(el * RAD) * Math.sin(az * RAD), -H0.zg - Math.sin(el * RAD)]).p;
/** Today's edge as a line on the face, right side, every degree. */
export const OLD: V3[] = Array.from({ length: 181 }, (_, i) => { let lo = -44, hi = 85; const a = Math.min(i, 180); for (let k = 0; k < 40; k++) { const m = (lo + hi) / 2, p = foot(a, m); if (-p[2] > shellEdge(p[0])) hi = m; else lo = m; } return foot(a, (lo + hi) / 2); });
const toLine = (L: V3[], p: V3) => { const y = Math.abs(p[1]); let d = Infinity; for (let i = 1; i < L.length; i++) { const a = L[i - 1]!, b = L[i]!, ex = b[0] - a[0], ey = b[1] - a[1], ez = b[2] - a[2], t = Math.max(0, Math.min(1, ((p[0] - a[0]) * ex + (y - a[1]) * ey + (p[2] - a[2]) * ez) / (ex * ex + ey * ey + ez * ez || 1))); d = Math.min(d, Math.hypot(p[0] - a[0] - t * ex, y - a[1] - t * ey, p[2] - a[2] - t * ez)); } return d; };
let table: Float64Array | null = null; const GA = 180, GE = 135;
/** mm along the face from today's edge, negative below it; a table by degrees, as bodyMargin() is. */
const oldMargin = (p: V3) => { if (!table) { table = new Float64Array((GA + 1) * (GE + 1)); for (let j = 0; j <= GE; j++) for (let i = 0; i <= GA; i++) { const f = foot(i, Math.min(89.99, j - 45)), d = toLine(OLD, f); table[j * (GA + 1) + i] = -f[2] >= shellEdge(f[0]) ? d : -d; } } const a = Math.min(GA - 1e-9, Math.abs(Math.atan2(p[1], p[0])) / RAD), e = Math.max(0, Math.min(GE - 1e-9, Math.atan2(-(p[2] + H0.zg), Math.hypot(p[0], p[1])) / RAD + 45)), i = Math.floor(a), j = Math.floor(e), u = a - i, v = e - j, k = j * (GA + 1) + i, g = table; return g[k]! * (1 - u) * (1 - v) + g[k + 1]! * u * (1 - v) + g[k + GA + 1]! * (1 - u) * v + g[k + GA + 2]! * u * v; };
/** mm of ground left before the 5 mm rim band or the rear strip (dial, net plug, cable) begins. */
const rear = (p: V3) => (p[0] < 0 ? Math.max(Math.abs(p[1]) - 30, -p[2] - 20) : 99);
export const roomOf = (rim: Rim) => (p: V3) => Math.min((rim === "new" ? bodyMargin(p) : oldMargin(p)) - RULE.edge, rear(p));
export interface Spot { p: V3; w: number; /** 1 small, 2 median, 4 large */ on: number }
const mask = (p: V3) => WHO.reduce((c, w, i) => c + (facesBrain(p, w) ? 1 << i : 0), 0);
export const SPOTS: Spot[] = G.samples.map((s) => ({ p: s.p, w: s.w, on: mask(s.p) })).filter((s) => s.on > 0), HALF = SPOTS.filter((s) => s.p[1] <= 0);
/** Target in cm2 on each head. */
export const TARGET = WHO.map((_, i) => sum(SPOTS.filter((s) => (s.on >> i) & 1).map((s) => s.w))), HALF_CM2 = WHO.map((_, i) => sum(HALF.filter((s) => (s.on >> i) & 1).map((s) => s.w)));

// ── slices ───────────────────────────────────────────────────────────────────────────────────────────────────────────
const convex = (v: P2[], x: number, y: number) => { let inside = true, m = Infinity; for (let i = 0; i < v.length; i++) { const p = v[i]!, q = v[(i + 1) % v.length]!, ex = q[0] - p[0], ey = q[1] - p[1], t = Math.max(0, Math.min(1, ((x - p[0]) * ex + (y - p[1]) * ey) / (ex * ex + ey * ey))), dx = x - p[0] - t * ex, dy = y - p[1] - t * ey, d = dx * dx + dy * dy; if (d < m) m = d; if (ex * (y - p[1]) - ey * (x - p[0]) < 0) inside = false; } return inside ? -Math.sqrt(m) : Math.sqrt(m); };
export interface Pie { field: P2[]; slices: { tri: P2[]; pts: P2[]; cm2: number; angle: number }[]; rim: P2[] }
const PIES = new Map<string, Pie>();
/** Slices in order of angle from the module's own +u (its `e`); slice 1 of a hexagon is centred on +u, towards a flat. */
export function pie(s: Shape): Pie {
  const key = `${s.describe}|${RULE.border}`; let q = PIES.get(key); if (q) return q; const field = inset(inset(s.core, -s.r), RULE.border) as P2[], n = field.length;
  const slices = field.map((a, i) => { const b = field[(i + 1) % n]!, pts: P2[] = [], N = 7; for (let j = 0; j < N; j++) for (let k = 0; k < N - j; k++) { const u = (j + 1 / 3) / N, v = (k + 1 / 3) / N; pts.push([a[0] * u + b[0] * v, a[1] * u + b[1] * v]); } let t = Math.atan2(a[1] + b[1], a[0] + b[0]) / RAD; if (t < -0.01) t += 360; return { tri: [[0, 0], a, b] as P2[], pts, cm2: Math.abs(a[0] * b[1] - a[1] * b[0]) / 200, angle: t }; }).sort((x, y) => x.angle - y.angle);
  q = { field, slices, rim: rimOf(s, 6) }; PIES.set(key, q); return q;
}
export const lowTemple = (s: Shape, m: Mod) => m.p[0] > 13 && pie(s).rim.some(([u, v]) => { const q = place(m, u, v); return q[0] > 13 && -q[2] < 42.3; });
/** For each head, a bit for each slice that lights. */
export function litOn(s: Shape, m: Mod): [number, number, number] {
  const P = pie(s), hit = P.slices.map((k) => { const c = [0, 0, 0]; for (const [u, v] of k.pts) { const b = mask(place(m, u, v)); for (let i = 0; i < 3; i++) if ((b >> i) & 1) c[i]!++; } return c.map((x) => x >= k.pts.length / 2); }), r = [0, 1, 2].map((i) => hit.reduce((a, h, k) => a + (h[i] ? 1 << k : 0), 0)) as [number, number, number]; return lowTemple(s, m) ? [r[0], r[0], r[0]] : r;
}
const bits = (x: number) => { let n = 0; for (; x; x &= x - 1) n++; return n; };
/** Distance in the module's plane from (u, v) to its lit slices, 0 or less inside. */
export function toLit(s: Shape, lit: number, u: number, v: number): number { const P = pie(s), n = P.slices.length; if (!lit) return Infinity; if (bits(lit) === n) return convex(P.field, u, v); let d = Infinity; for (let k = 0; k < n; k++) if ((lit >> k) & 1) d = Math.min(d, convex(P.slices[k]!.tri, u, v)); return d; }
/** Distance from each spot to the nearest lit slice, on each head; Infinity beyond `far`. */
export function reach(Q: Pair, M: Body[], pts: { p: V3 }[], far: number): Float64Array[] {
  const o = [0, 1, 2].map(() => new Float64Array(pts.length).fill(Infinity)), L = M.map((m) => ({ m, s: Q[m.k], lit: litOn(Q[m.k], m), r2: (Q[m.k].reach + far) ** 2 }));
  pts.forEach((q, i) => { for (const { m, s, lit, r2 } of L) { const x = sub(q.p, m.p); if (dot(x, x) > r2) continue; const u = dot(x, m.e), v = dot(x, m.b), a = toLit(s, lit[0], u, v), b = lit[1] === lit[0] ? a : toLit(s, lit[1], u, v), c = lit[2] === lit[1] ? b : lit[2] === lit[0] ? a : toLit(s, lit[2], u, v); if (a < o[0]![i]!) o[0]![i] = a; if (b < o[1]![i]!) o[1]![i] = b; if (c < o[2]![i]!) o[2]![i] = c; } }); return o;
}
const EVERY2 = HALF.filter((_, i) => i % 2 === 0).map((s) => ({ ...s, w: 2 * s.w }));
export function score(Q: Pair, L: Layout, pts = EVERY2): number { const d = reach(Q, all(L), pts, SPREAD); let t = 0; pts.forEach((q, i) => { for (let h = 0; h < 3; h++) if ((q.on >> h) & 1) { const x = d[h]![i]!; t += q.w * (x <= 0 ? 1 : x < SPREAD ? 0.5 * (1 - x / SPREAD) : 0); } }); return (2 * t) / 3; }
/** Point the packer at the brain target. The surface object of mix.ts is changed in place, so call it before the first search. */
export function aim(rim: Rim) { const room = roomOf(rim); Object.assign(S, G, { margin: (p: V3) => room(p) + RULE.edge, samples: G.samples.filter((s) => room(s.p) > 0) }); AIM.room = room; AIM.score = score; }
export { RIM };
