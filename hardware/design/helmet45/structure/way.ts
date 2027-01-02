/**
 * The way out of a module: can it be drawn straight toward the head past its seated neighbours? No command of its own. CALCULATED.
 * What moves is taken as one long prism along the module's own axis: border and body, with the tool's two blades beside the catch flats. Post and cap (18 round), the
 * leaves when open and the tool's handle (45 x 16) lie inside that outline, which `inside` checks. The neighbour stays seated, border face to back.
 */
import { cross, dot, len, sub, type Mod, type V3 } from "../../module-shape/geom";
import { BLADE, IF } from "./plan";

export type P2 = [number, number];
/** The module's outline: cut corner toward +x, contacts toward +y, the five other corners rounded by 1. */
export const OUTLINE: P2[] = (() => { const r = IF.outline.otherCornersRoundedAtMost as number, c = (IF.outline.acrossFlats / 2 - r) / Math.cos(Math.PI / 6), o: P2[] = IF.outline.points.slice(0, 2); for (const a of [60, 120, 180, 240, 300]) for (let k = -3; k <= 3; k++) { const q = ((a + 10 * k) * Math.PI) / 180, A = (a * Math.PI) / 180; o.push([c * Math.cos(A) + r * Math.cos(q), c * Math.sin(A) + r * Math.sin(q)]); } return o; })();
const FRONT = IF.depth.faceOfBorderAtR as number, BACK = IF.depth.back as number, H = BLADE.wide / 2, BLADES: P2[][] = [1, -1].map((q) => { const v: P2[] = [[H, q * BLADE.at], [-H, q * BLADE.at], [-H, q * 20], [H, q * 20]]; return q > 0 ? v : v.reverse(); });
export const inside = Math.max(IF.heatPost.cap / 2, Math.hypot(IF.tool.handle.wide / 2, 0)) < IF.outline.acrossFlats / 2 && IF.tool.handle.long <= IF.outline.acrossFlats && IF.tool.handle.wide / 2 < IF.outline.points[2][0];
const hull = (P: P2[]): P2[] => { const L = P.slice().sort((a, b) => a[0] - b[0] || a[1] - b[1]), H: P2[] = []; for (const q of [L, L.slice().reverse()]) { const h: P2[] = []; for (const p of q) { while (h.length > 1 && (h.at(-1)![0] - h.at(-2)![0]) * (p[1] - h.at(-2)![1]) - (h.at(-1)![1] - h.at(-2)![1]) * (p[0] - h.at(-2)![0]) <= 1e-9) h.pop(); h.push(p); } h.pop(); H.push(...h); } return H; };
/** Distance between two convex outlines; if they overlap, minus the shortest move that parts them. */
export function apart(A: P2[], B: P2[]) {
  const over = (A: P2[], B: P2[]) => { let m = -1e9; for (let i = 0; i < A.length; i++) { const p = A[i]!, q = A[(i + 1) % A.length]!, l = Math.hypot(q[0] - p[0], q[1] - p[1]); if (l < 1e-7) continue; const x = (q[1] - p[1]) / l, y = -(q[0] - p[0]) / l; let d = 1e9; for (const b of B) d = Math.min(d, (b[0] - p[0]) * x + (b[1] - p[1]) * y); m = Math.max(m, d); } return m; }, s = Math.max(over(A, B), over(B, A)); if (s <= 0 || s > 6) return s;
  const near = (P: P2[], Q: P2[]) => { let m = 1e9; for (let i = 0; i < Q.length; i++) { const a = Q[i]!, b = Q[(i + 1) % Q.length]!, ex = b[0] - a[0], ey = b[1] - a[1], l = ex * ex + ey * ey || 1; for (const p of P) { const t = Math.max(0, Math.min(1, ((p[0] - a[0]) * ex + (p[1] - a[1]) * ey) / l)); m = Math.min(m, Math.hypot(p[0] - a[0] - t * ex, p[1] - a[1] - t * ey)); } } return m; }; return Math.min(near(A, B), near(B, A));
}
export interface Seat { p: V3; n: V3; /** to the cut corner */ k: V3; /** to the contacts */ c: V3 }
export const seat = (m: Mod, side: number): Seat => { const a = (side * Math.PI) / 3, c = [0, 1, 2].map((i) => m.e[i]! * Math.cos(a) + m.b[i]! * Math.sin(a)) as V3; return { p: m.p, n: m.n, c, k: cross(m.n, c) }; };
/** Room between what moves and one seated neighbour, over the whole way: at the module and at the blades. */
export function wayOut(m: Seat, o: Seat): { module: number; blades: number } {
  const to = (q: V3): V3 => { const d = sub(q, m.p); return [dot(d, m.k), dot(d, m.c), dot(d, m.n)]; }, at = (r: number) => OUTLINE.map(([x, y]) => to([0, 1, 2].map((i) => o.p[i]! + o.k[i]! * x + o.c[i]! * y + o.n[i]! * r) as V3)), a = at(FRONT), b = at(BACK), P: P2[] = [], n = a.length, line = (s: V3, e: V3) => { if (s[2] <= BACK) P.push([s[0], s[1]]); if (e[2] <= BACK) P.push([e[0], e[1]]); if ((s[2] - BACK) * (e[2] - BACK) < 0) { const t = (BACK - s[2]) / (e[2] - s[2]); P.push([s[0] + (e[0] - s[0]) * t, s[1] + (e[1] - s[1]) * t]); } };
  for (let i = 0; i < n; i++) { line(a[i]!, b[i]!); line(a[i]!, a[(i + 1) % n]!); line(b[i]!, b[(i + 1) % n]!); } if (P.length < 3) return { module: 99, blades: 99 }; const N = hull(P); return { module: apart(OUTLINE, N), blades: Math.min(...BLADES.map((v) => apart(v, N))) };
}
export const ways = (S: Seat[]) => S.flatMap((m, i) => S.flatMap((o, j) => (i !== j && len(sub(m.p, o.p)) < 75 ? [{ out: i + 1, past: j + 1, ...wayOut(m, o) }] : [])));
