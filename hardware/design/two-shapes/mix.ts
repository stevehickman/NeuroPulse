/**
 * Shapes and packer for layouts that mix two rigid outlines on the fixed inner face. No command of its own. CALCULATED, not measured.
 * The face, margins, single outlines and mirror rule come from ../module-shape/geom.ts. Only what a second outline needs is new here:
 * the clearance test takes a different outline for each body, and the search counts emitting area, not modules.
 * Same method as ../module-shape: overlaps pushed apart, the worst module taken out, then random take-out and refill, three seeds.
 * RULE.hOut = 17 mm is the back of the pocket floor for a 14 mm deep module.
 */
import { rng } from "../checks/packing/pack-core";
import { add, cross, dot, inset, len, outlineDist, place, RAD, rd, rimOf, RULE, settle, shape, sub, sum, surface, unit, type Mod, type Shape, type V3 } from "../module-shape/geom";

export const S = surface(), S3 = Math.sqrt(3), random = rng;
export const USABLE = sum(S.samples.filter((q) => S.margin(q.p) >= RULE.edge).map((q) => q.w));
export type P2 = [number, number];
/**
 * What the packer aims at. The defaults are the old measure: the whole module must stay on the 656 cm2 face, and all of its field counts.
 * For another target set: `room` (mm of allowed ground left at a point, 0 on the line; every rim point must be at or above 0, so it is the allowed rim),
 * `centre` (may a module's middle stand here?), `faces` (does light from this point of the face count?) and `slices` (pie slices a module can light one by one).
 * With `faces` set, a slice counts only if at least `litFrom` of its field faces the target.
 */
export const AIM: { room: (p: V3) => number; centre: (p: V3) => boolean; faces: ((p: V3) => boolean) | null; slices: number; litFrom: number; /** Another figure of merit, cm2, in place of emitting area (goal.ts). */ score: ((Q: Pair, L: Layout) => number) | null } = { room: (p) => S.margin(p) - RULE.edge, centre: () => true, faces: null, slices: 1, litFrom: 0.5, score: null };
const area = (v: P2[]) => Math.abs(sum(v.map((p, i) => { const q = v[(i + 1) % v.length]!; return p[0] * q[1] - p[1] * q[0]; }))) / 2;
const per = (v: P2[]) => sum(v.map((p, i) => { const q = v[(i + 1) % v.length]!; return Math.hypot(q[0] - p[0], q[1] - p[1]); }));
/** A module outline from sharp corners, counter-clockwise, its own mirror image about u. `turns`: ways it drops into its socket. */
export function poly(v: P2[], describe: string, mid = [0], turns = 1): Shape {
  const c = RULE.corner, core = inset(v, c), act = inset(v, RULE.border), sq = area(core) + per(core) * c + Math.PI * c * c;
  const wid = Array.from({ length: 180 }, (_, k) => { const a = Math.cos(k * RAD), b = Math.sin(k * RAD), q = core.map((p) => p[0] * a + p[1] * b); return Math.max(...q) - Math.min(...q) + 2 * c; });
  return { id: "hexagon", core, r: c, cm2: sq / 100, perimeter: per(core) + 2 * Math.PI * c, across: Math.min(...wid), longest: Math.max(...wid), reach: Math.max(...core.map((p) => Math.hypot(...p))) + c, activeCm2: area(act) / 100, describe, mid, turns, steps: [[1, 0], [0, 1]], cell: [] };
}
const regular = (n: number, r: number, what: string) => { const R = r / Math.cos(Math.PI / n); return poly(Array.from({ length: n }, (_, k): P2 => [R * Math.cos((2 * Math.PI * k) / n), R * Math.sin((2 * Math.PI * k) / n)]), what, n % 2 ? [0] : [0, 180 / n], n); };
/** Outlines by name: a word and a size in mm. */
export function outline(name: string): Shape {
  const m = /^([a-z]+)([\d.]+)(?:x([\d.]+))?$/.exec(name)!, k = m[1]!, w = +m[2]!, h = +(m[3] ?? 0);
  if (k === "hex") return { ...shape("hexagon", w), describe: `hexagon, ${w} across flats` };
  if (k === "pent") return regular(5, w / 2 / Math.tan(Math.PI / 5), `pentagon, ${w} a side`);
  if (k === "oct") return regular(8, w / 2, `octagon, ${w} across flats`);
  if (k === "sq") return { ...shape("square", w / Math.sqrt(S3 / 2)), describe: `square, ${w} a side` };
  if (k === "tri") return { ...shape("triangle", w / Math.sqrt(2)), describe: `triangle, ${w} a side` };
  if (k === "half") { const a = w / S3, g = w / 4; return poly([[g, -a / 2], [g, a / 2], [-g, a], [-g, -a]], `half of a ${w} hexagon`); }
  if (k === "rho") return poly([[w * Math.cos(Math.PI / 6), 0], [0, w / 2], [-w * Math.cos(Math.PI / 6), 0], [0, -w / 2]], `rhombus, ${w} a side, 60 degrees`, [0, 90], 2);
  if (k === "rect") return poly([[w / 2, -h / 2], [w / 2, h / 2], [-w / 2, h / 2], [-w / 2, -h / 2]], `rectangle, ${w} by ${h}`, [0, 90], 2);
  throw new Error(name);
}

// ── clearance between two different prisms: the slab method of module-shape/geom.ts, which can only under-state it ───
export interface Body extends Mod { k: 0 | 1 }
export type Pair = [Shape, Shape];
let hu = 0, hv = 0;
function support(s: Shape, m: Mod, dx: number, dy: number, dz: number, hIn: number, hOut: number): number {
  const du = dx * m.e[0] + dy * m.e[1] + dz * m.e[2], dv = dx * m.b[0] + dy * m.b[1] + dz * m.b[2], dn = dx * m.n[0] + dy * m.n[1] + dz * m.n[2]; let best = -Infinity;
  for (const c of s.core) { const q = c[0] * du + c[1] * dv; if (q > best) { best = q; hu = c[0]; hv = c[1]; } }
  const l = Math.sqrt(du * du + dv * dv) || 1e-9; hu += (s.r * du) / l; hv += (s.r * dv) / l; return best + s.r * l + dn * (dn > 0 ? hOut : -hIn);
}
let bx = 0, by = 0, bz = 0;
export function clear(sa: Shape, a: Mod, sb: Shape, b: Mod, enough = Infinity, hIn = RULE.hIn, hOut = RULE.hOut): number {
  const x = b.p[0] - a.p[0], y = b.p[1] - a.p[1], z = b.p[2] - a.p[2]; let best = -Infinity;
  const at = (dx: number, dy: number, dz: number) => { const l = Math.sqrt(dx * dx + dy * dy + dz * dz); if (l < 1e-6) return; dx /= l; dy /= l; dz /= l; const g = dx * x + dy * y + dz * z; if (g < 0) return; const v = g - support(sa, a, dx, dy, dz, hIn, hOut) - support(sb, b, -dx, -dy, -dz, hIn, hOut); if (v > best) { best = v; bx = dx; by = dy; bz = dz; } };
  let mx = a.n[0] + b.n[0], my = a.n[1] + b.n[1], mz = a.n[2] + b.n[2]; const ml = Math.sqrt(mx * mx + my * my + mz * mz) || 1; mx /= ml; my /= ml; mz /= ml;
  const flat = (dx: number, dy: number, dz: number) => { const k = dx * mx + dy * my + dz * mz; at(dx - k * mx, dy - k * my, dz - k * mz); };
  flat(x, y, z); if (best >= enough) return best;
  for (const [m, k, s] of [[a, 1, sa], [b, -1, sb]] as const) { const n = s.core.length; for (let i = 0; i < n; i++) { const p = s.core[i]!, q = s.core[(i + 1) % n]!, u = q[1] - p[1], v = p[0] - q[0], dx = k * (u * m.e[0] + v * m.b[0]), dy = k * (u * m.e[1] + v * m.b[1]), dz = k * (u * m.e[2] + v * m.b[2]); if (dx * x + dy * y + dz * z <= 0) continue; at(dx, dy, dz); flat(dx, dy, dz); if (best >= enough) return best; } }
  if (enough < Infinity && best < enough - 1.5) return best;
  for (const h of [0.12, 0.05, 0.02, 0.008]) for (let g = 0; g < 2; g++) { const v0 = best, dx = bx, dy = by, dz = bz, tx = my * dz - mz * dy, ty = mz * dx - mx * dz, tz = mx * dy - my * dx; for (const k of [h, -h]) { at(dx + k * tx, dy + k * ty, dz + k * tz); at(dx + k * mx, dy + k * my, dz + k * mz); } if (best >= enough) return best; if (best <= v0 + 1e-4) break; }
  return best;
}

// ── layouts ──────────────────────────────────────────────────────────────────────────────────────────────────────────
/** `side`: "pair" has a mirror twin, "mid" sits on the midline. */
export interface Item extends Body { side: "pair" | "mid" }
export type Layout = Item[];
const mirrored = <T extends Mod>(m: T): T => { const f = (a: V3): V3 => [a[0], -a[1], a[2]], n = f(m.n), e = f(m.e); return { ...m, p: f(m.p), n, e, b: cross(n, e) }; };
export const all = (L: Layout): Body[] => L.flatMap((m) => (m.side === "pair" ? [m, mirrored(m)] : [m]));
const times = (m: Item) => (m.side === "pair" ? 2 : 1);
const FIELD = new Map<Shape, P2[]>();
const field = (s: Shape) => { let f = FIELD.get(s); if (!f) { f = []; const R = Math.ceil(s.reach); for (let u = -R + 0.5; u <= R; u += 2.5) for (let v = -R + 0.5; v <= R; v += 2.5) if (outlineDist(s, u, v) <= -RULE.border) f.push([u, v]); FIELD.set(s, f); } return f; };
/** Which pie slices of a module are lit: straight cuts from the middle to the edge, the first cut along the module's own u direction. */
export function litSlices(s: Shape, m: Mod): { lit: boolean; cm2: number }[] { const n = AIM.slices, c = Array.from({ length: n }, () => [0, 0]), F = field(s); for (const [u, v] of F) { const i = Math.floor((((Math.atan2(v, u) / (2 * Math.PI)) % 1) + 1) * n) % n; c[i]![0]!++; if (!AIM.faces || AIM.faces(S.foot(place(m, u, v)).p)) c[i]![1]!++; } return c.map(([a, b]) => ({ lit: a! > 0 && b! >= AIM.litFrom * a!, cm2: (s.activeCm2 * a!) / F.length })); }
/** Emitting area that counts, cm2. */
export const gain = (s: Shape, m: Mod) => (AIM.faces ? sum(litSlices(s, m).map((q) => (q.lit ? q.cm2 : 0))) : s.activeCm2);
export const value = (Q: Pair, L: Layout) => AIM.score ? AIM.score(Q, L) : sum(L.map((m) => times(m) * gain(Q[m.k], m)));
export const counts = (L: Layout) => [0, 1].map((k) => sum(L.filter((m) => m.k === k).map(times))) as [number, number];
const spin = (m: Mod, a: number): V3 => add(add([0, 0, 0], m.e, Math.cos(a)), m.b, Math.sin(a));
/** A midline module, turned to the nearest turn at which it is its own mirror image. */
function snap(s: Shape, m: Mod): Mod {
  const base = settle(S, [m.p[0], 0, m.p[2]], [1, 0, 0]), f = base.p[2] > -90 ? settle(S, base.p, [0, 0, -1]) : base; let e = f.e, v = -9;
  const step = s.turns >= 3 ? 360 / s.turns : 180; for (const a of s.mid) for (let k = 0; k < 360; k += step) for (const h of [0, 180]) { const q = spin(f, (a + k + h) * RAD), d = dot(q, m.e); if (d > v) { v = d; e = q; } }
  return { ...f, e, b: cross(f.n, e) };
}
export interface Kit { Q: Pair; rim: [P2[], P2[]]; rough: [P2[], P2[]] }
export const kit = (Q: Pair, step = 1.8): Kit => ({ Q, rim: [rimOf(Q[0], step), rimOf(Q[1], step)], rough: [rimOf(Q[0], 5), rimOf(Q[1], 5)] });
export function relax(K: Kit, L: Layout, iters: number): { worst: number; load: number[] } {
  const N = L.length, Q = K.Q, pad = 0.03, gap = RULE.gap, rho = Q.map((s) => 1.5 / ((s.cm2 * 100) / 6 + 1)), wt = Q.map((s) => Math.sqrt(Q[0].cm2 / s.cm2)); let worst = 0, load: number[] = [], last = Infinity;
  for (let it = 0; it < iters; it++) {
    worst = 0; load = Array(N).fill(0); const dp = Array.from({ length: N }, () => [0, 0, 0] as V3), da = Array(N).fill(0), hits = Array(N).fill(0), twin = L.map((m) => (m.side === "pair" ? mirrored(m) : null));
    const push = (i: number, k: number, dx: number, dy: number, dz: number) => { const q = dp[i]!; q[0] += dx * k; q[1] += dy * k; q[2] += dz * k; hits[i]++; };
    for (let i = 0; i < N; i++) for (let j = i; j < N; j++) for (const tw of [false, true]) {
      if (tw ? !twin[j] : j === i) continue; const a = L[i]!, b = tw ? twin[j]! : L[j]!, sa = Q[a.k], sb = Q[b.k], x = b.p[0] - a.p[0], y = b.p[1] - a.p[1], z = b.p[2] - a.p[2], far = sa.reach + sb.reach + 3; if (x * x + y * y + z * z > far * far) continue;
      const o = gap - clear(sa, a, sb, b, gap + pad); if (o + pad <= 0) continue; if (o > 0) { worst = Math.max(worst, o); load[i]! += o * wt[a.k]!; load[j]! += o * wt[b.k]!; }
      const dx = bx, dy = by, dz = bz, v = Math.min(6, o + pad), turn = (s: Shape, m: Mod, k: number) => { support(s, m, k * dx, k * dy, k * dz, RULE.hIn, RULE.hOut); const du = dx * m.e[0] + dy * m.e[1] + dz * m.e[2], dv = dx * m.b[0] + dy * m.b[1] + dz * m.b[2]; return hu * dv - hv * du; };
      const ga = -turn(sa, a, 1), gb = turn(sb, b, -1), ra = rho[a.k]!, rb = rho[b.k]!, k = v / (2 + ra * ga * ga + rb * gb * gb); push(i, -k, dx, dy, dz); da[i] += k * ra * ga; if (tw) { push(j, k, dx, -dy, dz); da[j] -= k * rb * gb; } else { push(j, k, dx, dy, dz); da[j] += k * rb * gb; }
    }
    for (let i = 0; i < N; i++) {
      const m = L[i]!, s = Q[m.k], mp = AIM.room(m.p) + RULE.edge, strip = Math.abs(m.p[1]) < 31 + s.reach && mp < s.reach + 34; if (!strip && (mp > 2.2 * s.reach + 20 || (mp > s.reach + 12 && Math.abs(m.p[0] + 13) > 36 + s.reach))) continue; let w = Infinity, at: P2 = [0, 0]; for (const q of K.rough[m.k]) w = Math.min(w, AIM.room(place(m, q[0], q[1]))); if (w > 12 && !strip) continue; w = Infinity; for (const q of K.rim[m.k]) { const g = AIM.room(place(m, q[0], q[1])); if (g < w) { w = g; at = q; } }
      if (w > pad) continue; if (w < 0) { worst = Math.max(worst, -w); load[i]! -= w * wt[m.k]!; } const c = place(m, at[0], at[1]), h = 0.5, cl = (x: number) => Math.max(-3, Math.min(3, x)), gu = cl((AIM.room(add(c, m.e, h)) - AIM.room(add(c, m.e, -h))) / (2 * h)), gv = cl((AIM.room(add(c, m.b, h)) - AIM.room(add(c, m.b, -h))) / (2 * h)), l = Math.hypot(gu, gv); let u = gu / (l || 1), v = gv / (l || 1);
      if (l < 1e-6) { const d = unit(sub(S.chart(0, 0), m.p)); u = dot(d, m.e); v = dot(d, m.b); } const g = at[0] * v - at[1] * u, r = rho[m.k]!, k = Math.min(6, (pad - w) / Math.max(0.5, l)) / (1 + r * g * g), d = add(add([0, 0, 0], m.e, u), m.b, v); push(i, k, d[0], d[1], d[2]); da[i] += k * r * g;
    }
    if (worst <= 0) break; if (it % 40 === 39) { if (worst > 0.15 && worst > 0.85 * last) break; last = worst; }
    for (let i = 0; i < N; i++) if (hits[i]) { const q = 1.5 / Math.max(1.5, hits[i] * 0.6), m = L[i]!, p = add(m.p, dp[i]!, q); L[i] = { ...(m.side === "mid" ? snap(Q[m.k], { ...m, p: [p[0], 0, p[2]] }) : settle(S, p, spin(m, Math.max(-0.3, Math.min(0.3, da[i] * q))))), k: m.k, side: m.side }; }
  }
  return { worst, load };
}
export const put = (Q: Pair, L: Layout, k: 0 | 1, p: V3, e: V3) => { const s = Q[k]; if (Math.abs(p[1]) < s.across * 0.3) L.push({ ...snap(s, settle(S, [p[0], 0, p[2]], e)), k, side: "mid" }); else L.push({ ...settle(S, p[1] < 0 ? p : [p[0], -p[1], p[2]], p[1] < 0 ? e : [e[0], -e[1], e[2]]), k, side: "pair" }); };
export function shrink(K: Kit, L: Layout, iters: number): Layout { for (;;) { if (!L.length) return L; const r = relax(K, L, iters); if (r.worst <= 0) return L; let k = 0; r.load.forEach((v, i) => { if (v > r.load[k]!) k = i; }); L.splice(k, 1); } }
function hole(K: Kit, L: Layout, k: 0 | 1, R: () => number): V3 | null { const Q = K.Q, M = all(L); let best: V3 | null = null, v = -9; for (let t = 0; t < 260; t++) { const q = S.samples[Math.floor(R() * S.samples.length)]!, e = AIM.room(q.p); if (e < Q[k].across * 0.3 || !AIM.centre(q.p)) continue; let d = 40; for (const m of M) { const s = Q[m.k], x = sub(q.p, m.p); if (dot(x, x) < 4 * s.reach * s.reach) d = Math.min(d, outlineDist(s, dot(x, m.e), dot(x, m.b))); } d += R() * 3; if (d > v) { v = d; best = q.p; } } return best; }
/** Most emitting area found from the given starts. A small loss is accepted early on (falling to none), so that a large module can give way to small ones and back. */
export function improve(K: Kit, pool: Layout[], R: () => number, moves: number, smallShare = 0.5): Layout {
  const Q = K.Q, val = (L: Layout) => value(Q, L); pool = pool.filter((l) => l.length).sort((a, b) => val(b) - val(a)); const live = pool.slice(0, 3); let best = live[0]!; const small = Math.min(Q[0].activeCm2, Q[1].activeCm2), A = Q[0].across, two = Q[0] !== Q[1];
  for (let m = 0; m < moves; m++) {
    const w = m % live.length, L = live[w]!.slice(), v0 = val(L), slack = two ? small * 1.05 * Math.max(0, 1 - (1.6 * m) / moves) : 0, pick = (): 0 | 1 => (two && R() < smallShare ? 1 : 0), lead = pick(), h0 = hole(K, L, lead, R), out = Math.floor(R() * 3);
    for (let k = 0; k < out && L.length > 2; k++) { let i = Math.floor(R() * L.length), d = Infinity; if (h0 && R() < 0.85) L.forEach((t, q) => { const x = Math.min(len(sub(t.p, h0)), len(sub(t.p, [h0[0], -h0[1], h0[2]]))) + R() * A; if (x < d) { d = x; i = q; } }); L.splice(i, 1); }
    if (two && R() < 0.12) { const i = Math.floor(R() * L.length), t = L[i]!, k = (1 - t.k) as 0 | 1; L[i] = { ...(t.side === "mid" ? snap(Q[k], t) : t), k, side: t.side }; }
    const jig = 0.12 * A; for (let i = 0; i < L.length; i++) { const t = L[i]!, q = add(t.p, [(R() - 0.5) * jig, t.side === "mid" ? 0 : (R() - 0.5) * jig, (R() - 0.5) * jig]), s = settle(S, q, t.e); L[i] = { ...(t.side === "mid" ? snap(Q[t.k], s) : s), k: t.k, side: t.side }; }
    for (let g = 0; g < 6; g++) { if (g && val(L) > v0 + 0.01 && R() < 0.8) break; if (g && val(L) >= v0 - slack && R() < 0.3) break; const k = g ? pick() : lead, p = !g && !out && h0 ? h0 : hole(K, L, k, R); if (p) put(Q, L, k, p, [R() - 0.5, R() - 0.5, R() - 0.5]); }
    if (val(L) < v0 - slack || relax(K, L, 160).worst > 0) continue; live[w] = L; if (val(L) > val(best) + 1e-6) best = L.slice(); if (m % 45 === 44) { live.sort((a, b) => val(b) - val(a)); if (val(live.at(-1)!) < val(best) - 1.5 * Q[0].activeCm2) live[live.length - 1] = best.slice(); }
  }
  const fine = best.slice(); return relax(kit(Q, 0.6), fine, 600).worst <= 0 ? fine : best;
}
/** Loose random start: both outlines scattered, then the overlaps thrown out. */
export function scatter(K: Kit, R: () => number): Layout { const L: Layout = [], Q = K.Q, f = Q[0] === Q[1] ? 1 : 0.4 + 0.6 * R(); let a = 0; for (let g = 0; g < 500 && a < USABLE; g++) { const k: 0 | 1 = R() < f ? 0 : 1, q = S.samples[Math.floor(R() * S.samples.length)]!.p; if (AIM.room(q) < Q[k].across * 0.3 || !AIM.centre(q) || all(L).some((m) => len(sub(m.p, q)) < 0.4 * (Q[k].across + Q[m.k].across))) continue; put(Q, L, k, q, [R() - 0.5, R() - 0.5, R() - 0.5]); a = sum(L.map((m) => times(m) * Q[m.k].cm2)); } return shrink(K, L, 90); }

// ── the soccer-ball family: 12 pentagons and 10(T-1) hexagons, spread as on a sphere ─────────────────────────────────
/** Unit directions of the face centres of the pattern with steps (m, n); T = m2 + mn + n2. T = 3 is the soccer ball. */
export function ball(m: number, n: number): { d: V3; pent: boolean }[] {
  const t = (1 + Math.sqrt(5)) / 2, V: V3[] = ([[0, 1, t], [0, 1, -t], [0, -1, t], [0, -1, -t], [1, t, 0], [1, -t, 0], [-1, t, 0], [-1, -t, 0], [t, 0, 1], [t, 0, -1], [-t, 0, 1], [-t, 0, -1]] as V3[]).map(unit), o: { d: V3; pent: boolean }[] = V.map((d) => ({ d, pent: true })), near = (a: V3, b: V3) => len(sub(a, b)) < 1.0615;
  const ax = (i: number, j: number): P2 => [i + j / 2, (j * S3) / 2], B = ax(m, n), C = ax(-n, m + n), D = B[0] * C[1] - B[1] * C[0];
  for (let i = 0; i < 12; i++) for (let j = 0; j < 12; j++) for (let k = 0; k < 12; k++) { if (i >= j || i >= k || j === k || !near(V[i]!, V[j]!) || !near(V[j]!, V[k]!) || !near(V[i]!, V[k]!) || dot(cross(V[i]!, V[j]!), V[k]!) < 0) continue;
    for (let p = -12; p <= 12; p++) for (let q = -12; q <= 12; q++) { const x = ax(p, q), u = (x[0] * C[1] - x[1] * C[0]) / D, v = (B[0] * x[1] - B[1] * x[0]) / D; if (u < -1e-9 || v < -1e-9 || u + v > 1 + 1e-9) continue; const d = unit(add(add(add([0, 0, 0], V[i]!, 1 - u - v), V[j]!, u), V[k]!, v)); if (!o.some((w) => len(sub(w.d, d)) < 1e-4)) o.push({ d, pent: false }); } }
  return o;
}
export { rd };
