/**
 * Shared geometry for the module-shape study: the fixed inner shape with its ear notch, the module outlines, a packer for any convex
 * rounded outline, and an audit. CALCULATED on the project's own head-survey shape; nothing is measured. No command of its own.
 *
 * FRAME (mm), as checks/packing/pack-core.ts: +x forward, +y right, +z DOWN, origin midway between the ear canals.
 * MODULE: a flat prism standing square to the inner face at its centre. It reaches HIN towards the head (the proud border) and HOUT outwards.
 * An outline is a convex core polygon grown by a corner radius, so one support function covers polygons, rounded polygons and circles exactly.
 * CLEARANCE: the widest slab between two prisms, over a set of slab directions. Trying more directions can only raise it, so the figure is a
 * lower bound of the true clearance: a layout that passes here is really clear.
 */
import { headSurf, rng, type KeepOut, type Surf, type V3 } from "../checks/packing/pack-core";
import { edgeZ, headOf, LARGE, shellOf } from "../cad/large/shape";
import { Head, pooledHead, seat, type Pose } from "../checks/headfit";

export { LARGE, type Surf, type V3 };
export const RAD = Math.PI / 180;
export const rd = (x: number, n = 1) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; };
export const sum = (v: number[]) => v.reduce((a, b) => a + b, 0);
export const add = (a: V3, b: V3, k = 1): V3 => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k];
export const sub = (a: V3, b: V3) => add(a, b, -1), dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len = (a: V3) => Math.sqrt(dot(a, a));
export const unit = (a: V3): V3 => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
export const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
export const flip = (a: V3): V3 => [a[0], a[1], -a[2]];
export const quant = (v: { x: number; w: number }[], q: number) => { const s = [...v].sort((a, b) => a.x - b.x), T = sum(s.map((e) => e.w)); let c = 0; for (const e of s) { c += e.w; if (c >= q * T) return e.x; } return s.at(-1)?.x ?? NaN; };

// ── the fixed inner shape ────────────────────────────────────────────────────────────────────────────────────────────
export const H0 = headOf(LARGE), SH = shellOf(LARGE);
/** The ear notch of checks/weight/weight.ts, "57 high, 40 wide, flared 12". */
const NOTCH = { z: 57, mid: -13, half: 20, ramp: 12 };
export const shellEdge = (x: number) => { const e = edgeZ(H0, x), d = Math.abs(x - NOTCH.mid) - NOTCH.half; return d > NOTCH.ramp ? e : Math.max(e, NOTCH.z - (Math.max(0, d) / NOTCH.ramp) * (NOTCH.z - 30)); };
export const KEEP: KeepOut[] = [{ end: "front", half: 30, up: 20 }, { end: "rear", half: 30, up: 20 }];
const EDGE = Float64Array.from({ length: 5001 }, (_, i) => shellEdge(-125 + i / 20));
export const surface = (keep = true): Surf => {
  const S = headSurf("large, notched", H0.zg, (u) => H0.ray(u) as V3, (p) => H0.grad(...p) as V3, (p) => p[2] - shellEdge(p[0]), keep ? KEEP : []);
  S.margin = (p) => -p[2] - EDGE[Math.max(0, Math.min(5000, Math.round((p[0] + 125) * 20)))]! - (keep && Math.abs(p[1]) < 30 ? 20 : 0); return S; // the same rule, without a table look-up of the radius
};

/** Margins taken from the real stack-up. Sources: module-shape.md section 4. */
export const RULE = {
  border: 2.5,   // module edge to emitting field: pack-core BEZEL_W; 40 across flats gives the 35 mm, 10.61 cm2 field of tile.md
  gap: 1.0,      // least air between two modules at any depth, checks/weight SP
  sharedWall: 1.3, wallTop: 2.5, // one 0.7 wall with 0.3 clearance each side, from 2.5 mm deep (structure.md sections 2 and 3)
  edge: 5,       // whole module above the shell's edge, checks/weight SP
  hIn: 1.0,      // border stands 1.0 proud of the window (structure.md)
  hOut: 17,      // back of the pocket floor, as pack-core
  corner: 2,     // outline corner radius. Judgement: a moulded corner that a 0.5 mm silicone lip can still follow
};

// ── outlines ─────────────────────────────────────────────────────────────────────────────────────────────────────────
export type ShapeId = "hexagon" | "circle" | "square" | "triangle" | "rhombus" | "rectangle" | "long rectangle" | "long hexagon";
export const SHAPES: ShapeId[] = ["hexagon", "circle", "square", "triangle", "rhombus", "rectangle", "long rectangle", "long hexagon"];
export interface Shape {
  id: ShapeId; /** Core corners in the module's own (u, v), symmetric about u; grown by r. */ core: [number, number][]; r: number;
  cm2: number; perimeter: number; across: number; longest: number; reach: number; /** Emitting field, cm². */ activeCm2: number; describe: string;
  /** Turns, in degrees, at which the outline is its own mirror image about the midline. */ mid: number[]; /** Different ways the outline drops into its socket. */ turns: number;
  /** A flat tiling: two steps and the modules in one cell (offset, turn). */ steps: [[number, number], [number, number]]; cell: { at: [number, number]; turn: number }[];
}
const polyArea = (v: [number, number][]) => Math.abs(sum(v.map((p, i) => { const q = v[(i + 1) % v.length]!; return p[0] * q[1] - p[1] * q[0]; }))) / 2;
const polyPer = (v: [number, number][]) => (v.length < 2 ? 0 : sum(v.map((p, i) => { const q = v[(i + 1) % v.length]!; return Math.hypot(q[0] - p[0], q[1] - p[1]); })));
/** Sharp outline moved inwards by d, by moving each side line. */
export function inset(v: [number, number][], d: number): [number, number][] {
  const n = v.length, L = v.map((p, i) => { const q = v[(i + 1) % n]!, l = Math.hypot(q[0] - p[0], q[1] - p[1]), nx = (q[1] - p[1]) / l, ny = -(q[0] - p[0]) / l; return { nx, ny, c: nx * p[0] + ny * p[1] - d }; });
  return v.map((_, i) => { const a = L[(i + n - 1) % n]!, b = L[i]!, D = a.nx * b.ny - a.ny * b.nx; return [(a.c * b.ny - b.c * a.ny) / D, (a.nx * b.c - b.nx * a.c) / D]; });
}
/** An outline of the given kind whose sharp-cornered area equals that of a hexagon `W` across its flats, so that kinds are compared at one module area. */
export function shape(id: ShapeId, W: number, corner = RULE.corner): Shape {
  const A = (Math.sqrt(3) / 2) * W * W, S3 = Math.sqrt(3); let v: [number, number][] = [], mid = [0, 90], turns = 2, steps: Shape["steps"], cell: Shape["cell"] = [{ at: [0, 0], turn: 0 }], describe = "";
  const g = RULE.gap + 1; // starting layouts only
  if (id === "circle") { const D = 2 * Math.sqrt(A / Math.PI); return { id, core: [[0, 0]], r: D / 2, cm2: A / 100, perimeter: Math.PI * D, across: D, longest: D, reach: D / 2, activeCm2: (Math.PI * (D / 2 - RULE.border) ** 2) / 100, describe: `${rd(D)} across`, mid: [0], turns: Infinity, steps: [[D + g, 0], [(D + g) / 2, ((D + g) * S3) / 2]], cell }; }
  if (id === "hexagon") { const R = W / S3; v = [0, 1, 2, 3, 4, 5].map((k) => [R * Math.cos((30 + 60 * k) * RAD), R * Math.sin((30 + 60 * k) * RAD)]); mid = [0, 30]; turns = 6; steps = [[W + g, 0], [(W + g) / 2, ((W + g) * S3) / 2]]; describe = `${rd(W)} across flats`; }
  else if (id === "long hexagon") { const k = 1.3, w = Math.sqrt(A / ((S3 / 2) * k)), h1 = (w / S3 / 2) * k, h2 = (w / S3) * k; v = [[w / 2, -h1], [w / 2, h1], [0, h2], [-w / 2, h1], [-w / 2, -h1], [0, -h2]]; steps = [[w + g, 0], [(w + g) / 2, h1 + h2 + g]]; describe = `${rd(w)} by ${rd(2 * h2)}`; }
  else if (id === "square" || id === "rectangle" || id === "long rectangle") { const k = id === "square" ? 1 : id === "rectangle" ? 1.4 : 2, b = Math.sqrt(A / k), a = k * b; v = [[a / 2, -b / 2], [a / 2, b / 2], [-a / 2, b / 2], [-a / 2, -b / 2]]; if (k === 1) { mid = [0, 45]; turns = 4; } steps = [[a + g, 0], [0, b + g]]; describe = `${rd(a)} by ${rd(b)}`; }
  else if (id === "rhombus") { const s = Math.sqrt(A / Math.sin(60 * RAD)), x = s * Math.cos(30 * RAD), y = s * Math.sin(30 * RAD); v = [[x, 0], [0, y], [-x, 0], [0, -y]]; const q = (s + g / Math.sin(60 * RAD)) / s; steps = [[x * q, y * q], [x * q, -y * q]]; describe = `${rd(s)} a side, 60 degrees`; }
  else { const s = Math.sqrt((4 * A) / S3), R = s / S3; v = [0, 1, 2].map((k) => [R * Math.cos(120 * k * RAD), R * Math.sin(120 * k * RAD)]); mid = [0, 180]; turns = 3; const p = s + g * S3, h = (p * S3) / 2; steps = [[0, p], [h, p / 2]]; cell = [{ at: [0, 0], turn: 0 }, { at: [h / 3, p / 2], turn: 180 }]; describe = `${rd(s)} a side`; }
  const core = inset(v, corner), act = inset(v, RULE.border), per = polyPer(core) + 2 * Math.PI * corner, sq = polyArea(core) + polyPer(core) * corner + Math.PI * corner ** 2;
  const wid = Array.from({ length: 180 }, (_, k) => { const c = Math.cos(k * RAD), s = Math.sin(k * RAD), q = core.map((p) => p[0] * c + p[1] * s); return Math.max(...q) - Math.min(...q) + 2 * corner; });
  return { id, core, r: corner, cm2: sq / 100, perimeter: per, across: Math.min(...wid), longest: Math.max(...wid), reach: Math.max(...core.map((p) => Math.hypot(...p))) + corner, activeCm2: polyArea(act) / 100, describe, mid, turns, steps, cell };
}
/** Signed distance from (u, v) to the outline, negative inside. */
export function outlineDist(s: Shape, u: number, v: number): number {
  const n = s.core.length; if (n === 1) return Math.hypot(u, v) - s.r; let inside = true, m = Infinity;
  for (let i = 0; i < n; i++) { const p = s.core[i]!, q = s.core[(i + 1) % n]!, ex = q[0] - p[0], ey = q[1] - p[1], t = Math.max(0, Math.min(1, ((u - p[0]) * ex + (v - p[1]) * ey) / (ex * ex + ey * ey))); m = Math.min(m, Math.hypot(u - p[0] - t * ex, v - p[1] - t * ey)); if (ex * (v - p[1]) - ey * (u - p[0]) < 0) inside = false; }
  return (inside ? -m : m) - s.r;
}
/** Points round the outline, `r` mm in from it (negative: outside), about `step` mm apart. */
export function rimOf(s: Shape, step = 4): [number, number][] {
  const o: [number, number][] = [], n = s.core.length, arc = (c: [number, number], a: number, b: number) => { const k = Math.max(1, Math.ceil(((b - a) * s.r) / step)); for (let i = 0; i <= k; i++) { const t = a + ((b - a) * i) / k; o.push([c[0] + s.r * Math.cos(t), c[1] + s.r * Math.sin(t)]); } };
  if (n === 1) { arc(s.core[0]!, 0, 2 * Math.PI); return o; }
  for (let i = 0; i < n; i++) { const a = s.core[(i + n - 1) % n]!, p = s.core[i]!, q = s.core[(i + 1) % n]!, f = Math.atan2(-(p[0] - a[0]), p[1] - a[1]); let g = Math.atan2(-(q[0] - p[0]), q[1] - p[1]); while (g < f) g += 2 * Math.PI; arc(p, f, g); const l = Math.hypot(q[0] - p[0], q[1] - p[1]), k = Math.floor(l / step); for (let j = 1; j < k; j++) o.push([p[0] + ((q[0] - p[0]) * j) / k + s.r * Math.cos(g), p[1] + ((q[1] - p[1]) * j) / k + s.r * Math.sin(g)]); }
  return o;
}

// ── modules on the surface ───────────────────────────────────────────────────────────────────────────────────────────
export interface Mod { p: V3; n: V3; e: V3; b: V3 }
/** With `turn` set, every module takes the same turn from the ear-to-ear direction (which meets the shape square only inside the ear notches); otherwise each socket turns freely. */
export const FIXED: { turn: number | null } = { turn: null };
export const settle = (S: Surf, p: V3, e: V3): Mod => { const f = S.foot(p); if (FIXED.turn !== null) { const u = unit(add([0, 1, 0], f.n, -f.n[1])), w = cross(f.n, u), a = FIXED.turn * RAD, z = add(add([0, 0, 0], u, Math.cos(a)), w, Math.sin(a)); e = dot(z, e) < 0 ? add([0, 0, 0], z, -1) : z; } let q = add(e, f.n, -dot(e, f.n)); if (len(q) < 1e-6) q = cross(f.n, [0, 1, 0]); q = unit(q); return { p: f.p, n: f.n, e: q, b: cross(f.n, q) }; };
export const place = (m: Mod, u: number, v: number, r = 0): V3 => add(add(add(m.p, m.e, u), m.b, v), m.n, r);
const spin = (m: Mod, a: number): V3 => add(add([0, 0, 0], m.e, Math.cos(a)), m.b, Math.sin(a));
const mirrored = (m: Mod): Mod => { const f = (a: V3): V3 => [a[0], -a[1], a[2]], n = f(m.n), e = f(m.e); return { p: f(m.p), n, e, b: cross(n, e) }; };
/** Farthest point of the prism along d, from its centre. `inOut` false: the outline at one depth only. */
let hu = 0, hv = 0, hr = 0;
function support(s: Shape, m: Mod, dx: number, dy: number, dz: number, hIn: number, hOut: number): number {
  const du = dx * m.e[0] + dy * m.e[1] + dz * m.e[2], dv = dx * m.b[0] + dy * m.b[1] + dz * m.b[2], dn = dx * m.n[0] + dy * m.n[1] + dz * m.n[2]; let best = -Infinity;
  for (const c of s.core) { const q = c[0] * du + c[1] * dv; if (q > best) { best = q; hu = c[0]; hv = c[1]; } }
  const l = Math.sqrt(du * du + dv * dv) || 1e-9; hu += (s.r * du) / l; hv += (s.r * dv) / l; hr = dn > 0 ? hOut : -hIn; return best + s.r * l + dn * hr;
}
let bx = 0, by = 0, bz = 0;
/** Clearance between two modules, and its direction in (bx, by, bz). `enough`: stop as soon as this much is shown. */
export function clearance(s: Shape, a: Mod, b: Mod, enough = Infinity, hIn = RULE.hIn, hOut = RULE.hOut): number {
  const x = b.p[0] - a.p[0], y = b.p[1] - a.p[1], z = b.p[2] - a.p[2]; let best = -Infinity;
  const at = (dx: number, dy: number, dz: number) => { const l = Math.sqrt(dx * dx + dy * dy + dz * dz); if (l < 1e-6) return; dx /= l; dy /= l; dz /= l; const g = dx * x + dy * y + dz * z; if (g < 0) return; const v = g - support(s, a, dx, dy, dz, hIn, hOut) - support(s, b, -dx, -dy, -dz, hIn, hOut); if (v > best) { best = v; bx = dx; by = dy; bz = dz; } };
  let mx = a.n[0] + b.n[0], my = a.n[1] + b.n[1], mz = a.n[2] + b.n[2]; const ml = Math.sqrt(mx * mx + my * my + mz * mz) || 1; mx /= ml; my /= ml; mz /= ml;
  const flat = (dx: number, dy: number, dz: number) => { const k = dx * mx + dy * my + dz * mz; at(dx - k * mx, dy - k * my, dz - k * mz); };
  flat(x, y, z); if (best >= enough) return best;
  const n = s.core.length; if (n > 1) for (let i = 0; i < n; i++) { const p = s.core[i]!, q = s.core[(i + 1) % n]!, u = q[1] - p[1], v = p[0] - q[0]; for (const [m, k] of [[a, 1], [b, -1]] as const) { const dx = k * (u * m.e[0] + v * m.b[0]), dy = k * (u * m.e[1] + v * m.b[1]), dz = k * (u * m.e[2] + v * m.b[2]); if (dx * x + dy * y + dz * z <= 0) continue; at(dx, dy, dz); flat(dx, dy, dz); if (best >= enough) return best; } }
  if (enough < Infinity && best < enough - 1.5) return best; // clearly overlapping: the direction is good enough to push along
  // turn the best slab a little, about the mean normal and about itself
  for (const h of [0.12, 0.05, 0.02, 0.008]) for (let g = 0; g < 2; g++) { const v0 = best, dx = bx, dy = by, dz = bz, tx = my * dz - mz * dy, ty = mz * dx - mx * dz, tz = mx * dy - my * dx; for (const k of [h, -h]) { at(dx + k * tx, dy + k * ty, dz + k * tz); at(dx + k * mx, dy + k * my, dz + k * mz); } if (best >= enough) return best; if (best <= v0 + 1e-4) break; }
  return best;
}

// ── packer: mirror-symmetric, overlaps pushed apart, worst module taken out, then random take-out and refill ─────────
export interface Layout { /** Left-hand modules and midline ones. */ lead: Mod[]; onMid: boolean[] }
export const all = (L: Layout): Mod[] => L.lead.flatMap((m, i) => (L.onMid[i] ? [m] : [m, mirrored(m)]));
export const count = (L: Layout) => L.lead.length + L.onMid.filter((x) => !x).length;
const copy = (L: Layout): Layout => ({ lead: L.lead.slice(), onMid: L.onMid.slice() });
/** A midline module turned to the nearest of the turns that mirror onto themselves. */
function snap(S: Surf, s: Shape, m: Mod): Mod {
  const base = settle(S, [m.p[0], 0, m.p[2]], [0, 0, 0].map((_, i) => (i === 0 ? 1 : 0)) as V3), front = base.p[2] > -H0.zg - 20 ? settle(S, base.p, [0, 0, -1]) : base; // forward or, on the steep faces, up
  if (FIXED.turn !== null) return settle(S, front.p, m.e);
  let e = front.e, v = -9; for (const a of s.mid) for (const k of [0, 180]) { const q = spin(front, (a + k) * RAD), d = dot(q, m.e); if (d > v) { v = d; e = q; } }
  if (s.id === "square" || s.id === "hexagon") { const step = s.id === "square" ? 90 : 60; for (const a of s.mid) for (let k = 0; k < 360; k += step) { const q = spin(front, (a + k) * RAD), d = dot(q, m.e); if (d > v) { v = d; e = q; } } }
  return { ...front, e, b: cross(front.n, e) };
}
function relax(S: Surf, s: Shape, L: Layout, iters: number, step = 1.8): { worst: number; load: number[] } {
  const N = L.lead.length, reach2 = (2 * s.reach + 3) ** 2, pad = 0.03, rho2 = 1.5 / (s.cm2 * 100 / 6 + 1), rim = rimOf(s, step), rough = rimOf(s, 5), gap = RULE.gap; let worst = 0, load: number[] = [], last = Infinity;
  for (let it = 0; it < iters; it++) {
    worst = 0; load = Array(N).fill(0); const dp = Array.from({ length: N }, () => [0, 0, 0] as V3), da = Array(N).fill(0), hits = Array(N).fill(0), twin = L.lead.map((m, i) => (L.onMid[i] ? null : mirrored(m)));
    const push = (i: number, k: number, dx: number, dy: number, dz: number) => { const q = dp[i]!; q[0] += dx * k; q[1] += dy * k; q[2] += dz * k; hits[i]++; };
    for (let i = 0; i < N; i++) for (let j = i; j < N; j++) for (const tw of [false, true]) {
      if (tw ? !twin[j] : j === i) continue; const a = L.lead[i]!, b = tw ? twin[j]! : L.lead[j]!, x = b.p[0] - a.p[0], y = b.p[1] - a.p[1], z = b.p[2] - a.p[2]; if (x * x + y * y + z * z > reach2) continue;
      const o = gap - clearance(s, a, b, gap + pad); if (o + pad <= 0) continue; if (o > 0) { worst = Math.max(worst, o); load[i] += o; load[j] += o; }
      const dx = bx, dy = by, dz = bz, v = Math.min(6, o + pad), turn = (m: Mod, k: number) => { support(s, m, k * dx, k * dy, k * dz, RULE.hIn, RULE.hOut); const du = dx * m.e[0] + dy * m.e[1] + dz * m.e[2], dv = dx * m.b[0] + dy * m.b[1] + dz * m.b[2]; return hu * dv - hv * du; };
      const ga = -turn(a, 1), gb = turn(b, -1), k = v / (2 + rho2 * (ga * ga + gb * gb)); push(i, -k, dx, dy, dz); da[i] += k * rho2 * ga; if (tw) { push(j, k, dx, -dy, dz); da[j] -= k * rho2 * gb; } else { push(j, k, dx, dy, dz); da[j] += k * rho2 * gb; }
    }
    for (let i = 0; i < N; i++) {
      const m = L.lead[i]!; const mp = S.margin(m.p); const strip = Math.abs(m.p[1]) < 31 + s.reach && mp < s.reach + 34; if (!strip && (mp > 2.2 * s.reach + 20 || (mp > s.reach + 12 && Math.abs(m.p[0] + 13) > 36 + s.reach))) continue; let w = Infinity, at: [number, number] = [0, 0]; for (const q of rough) w = Math.min(w, S.margin(place(m, q[0], q[1])) - RULE.edge); if (w > 12 && !strip) continue; w = Infinity; for (const q of rim) { const g = S.margin(place(m, q[0], q[1])) - RULE.edge; if (g < w) { w = g; at = q; } }
      if (w > pad) continue; if (w < 0) { worst = Math.max(worst, -w); load[i] -= w; } const c = place(m, at[0], at[1]), h = 0.5, cl = (x: number) => Math.max(-3, Math.min(3, x)), gu = cl((S.margin(add(c, m.e, h)) - S.margin(add(c, m.e, -h))) / (2 * h)), gv = cl((S.margin(add(c, m.b, h)) - S.margin(add(c, m.b, -h))) / (2 * h)), l = Math.hypot(gu, gv); let u = gu / (l || 1), v = gv / (l || 1);
      if (l < 1e-6) { const d = unit(sub(S.chart(0, 0), m.p)); u = dot(d, m.e); v = dot(d, m.b); } const g = at[0] * v - at[1] * u, k = Math.min(6, (pad - w) / Math.max(0.5, l)) / (1 + rho2 * g * g), d = add(add([0, 0, 0], m.e, u), m.b, v); push(i, k, d[0], d[1], d[2]); da[i] += k * rho2 * g;
    }
    if (worst <= 0) break; if (it % 40 === 39) { if (worst > 0.15 && worst > 0.85 * last) break; last = worst; }
    for (let i = 0; i < N; i++) if (hits[i]) { const q = 1.5 / Math.max(1.5, hits[i] * 0.6), m = L.lead[i]!; if (L.onMid[i]) { const p = add(m.p, dp[i]!, q); L.lead[i] = snap(S, s, { ...m, p: [p[0], 0, p[2]] }); } else L.lead[i] = settle(S, add(m.p, dp[i]!, q), spin(m, Math.max(-0.3, Math.min(0.3, da[i] * q)))); }
  }
  return { worst, load };
}
const drop = (L: Layout, i: number) => { L.lead.splice(i, 1); L.onMid.splice(i, 1); };
const put = (S: Surf, s: Shape, L: Layout, p: V3, e: V3) => { if (Math.abs(p[1]) < s.across * 0.3) { L.lead.push(snap(S, s, settle(S, [p[0], 0, p[2]], e))); L.onMid.push(true); } else { L.lead.push(settle(S, p[1] < 0 ? p : [p[0], -p[1], p[2]], p[1] < 0 ? e : [e[0], -e[1], e[2]])); L.onMid.push(false); } };
function shrink(S: Surf, s: Shape, L: Layout, iters: number): Layout { for (;;) { if (!L.lead.length) return L; const r = relax(S, s, L, iters); if (r.worst <= 0) return L; let k = 0; r.load.forEach((v, i) => { if (v > r.load[k]!) k = i; }); drop(L, k); } }
function start(S: Surf, s: Shape, R: () => number): Layout {
  const L: Layout = { lead: [], onMid: [] }, a = (s.mid[Math.floor(R() * s.mid.length)]! + (R() < 0.35 ? R() * 90 : 0)) * RAD, k = 0.96 + 0.1 * R(), [A, B] = s.steps, sh = s.core.length === 4 && s.id !== "rhombus" ? R() : 0, ox = (R() - 0.5) * 2 * s.across, oy = R() < 0.4 ? 0 : (R() - 0.5) * s.across, c = Math.cos(a), q = Math.sin(a), M = Math.ceil(170 / s.across) + 1, seen: V3[] = [];
  for (let i = -M; i <= M; i++) for (let j = -M; j <= M; j++) for (const w of s.cell) {
    const x = k * (i * A[0] + j * B[0] + (sh * (j & 1) * A[0]) + w.at[0]), y = k * (i * A[1] + j * B[1] + w.at[1]), u = x * c - y * q + ox, v = x * q + y * c + oy; if (Math.hypot(u, v) > 175 || v > s.across * 0.29) continue;
    const p = S.foot(S.chart(u, v)).p; if (S.margin(p) < RULE.edge + s.across * 0.25) continue; const t = a + w.turn * RAD, e = sub(S.foot(S.chart(u + 2 * Math.cos(t), v + 2 * Math.sin(t))).p, p); if (Math.abs(p[1]) < s.across * 0.3 && seen.some((z) => len(sub(z, p)) < s.across * 0.6)) continue; if (Math.abs(p[1]) < s.across * 0.3) seen.push(p); put(S, s, L, p, e);
  }
  const cap = Math.ceil((S.areaCm2 / s.cm2) * 1.02); while (count(L) > cap) drop(L, Math.floor(R() * L.lead.length)); return L;
}
function hole(S: Surf, s: Shape, L: Layout, R: () => number): V3 | null { const M = all(L); let best: V3 | null = null, v = -9; for (let k = 0; k < 260; k++) { const q = S.samples[Math.floor(R() * S.samples.length)]!; if (S.margin(q.p) < RULE.edge + s.across * 0.3) continue; let d = Infinity; for (const m of M) { const x = sub(q.p, m.p); if (dot(x, x) < 4 * s.reach * s.reach) d = Math.min(d, outlineDist(s, dot(x, m.e), dot(x, m.b))); } d = Math.min(d, 40) + R() * 3; if (d > v) { v = d; best = q.p; } } return best; }
/** Most modules that fit, found by `starts` lattice starts and `moves` take-out-and-refill moves on the best three. Seeded: a run repeats exactly. */
export function pack(S: Surf, s: Shape, o: { seed: number; starts: number; moves: number }): Layout {
  const R = rng(o.seed), pool: Layout[] = []; for (let k = 0; k < o.starts; k++) pool.push(shrink(S, s, start(S, s, R), 90)); pool.sort((a, b) => count(b) - count(a)); const live = pool.slice(0, 3); let best = live[0]!;
  for (let m = 0; m < o.moves; m++) {
    const w = m % live.length, L = copy(live[w]!), n0 = count(L), out = Math.floor(R() * 3), h0 = hole(S, s, L, R);
    for (let k = 0; k < out && L.lead.length > 2; k++) { let i = Math.floor(R() * L.lead.length), d = Infinity; if (h0 && R() < 0.8) L.lead.forEach((t, q) => { const x = Math.min(len(sub(t.p, h0)), len(sub(t.p, [h0[0], -h0[1], h0[2]]))) + R() * s.across; if (x < d) { d = x; i = q; } }); drop(L, i); }
    const jig = 0.12 * s.across; for (let i = 0; i < L.lead.length; i++) { const t = L.lead[i]!, q = add(t.p, [(R() - 0.5) * jig, L.onMid[i] ? 0 : (R() - 0.5) * jig, (R() - 0.5) * jig]); L.lead[i] = L.onMid[i] ? snap(S, s, settle(S, q, t.e)) : settle(S, q, t.e); }
    const want = n0 + (R() < 0.75 ? 1 : 0); for (let g = 0; count(L) < want && g < 5; g++) { const p = hole(S, s, L, R); if (!p) break; put(S, s, L, p, [R() - 0.5, R() - 0.5, R() - 0.5]); }
    if (relax(S, s, L, 160).worst > 0 || count(L) < n0) continue; live[w] = L; if (count(L) > count(best)) best = copy(L); if (m % 45 === 44) { live.sort((a, b) => count(b) - count(a)); if (count(live.at(-1)!) < count(best) - 1) live[live.length - 1] = copy(best); }
  }
  const fine = copy(best); return relax(S, s, fine, 600, 0.6).worst <= 0 ? fine : best; // settle the edge once more, with points 0.6 mm apart
}
/** Every pair and every rim, again, with the finest settings. */
export function auditLayout(S: Surf, s: Shape, L: Layout) {
  const M = all(L); let c = Infinity, wall = Infinity, back = Infinity, e = Infinity; const near: number[] = [], tilt: number[] = []; for (let i = 0; i < M.length; i++) for (let j = 0; j < i; j++) { const d = len(sub(M[i]!.p, M[j]!.p)); if (d > 2 * s.reach + 14) continue; const q = clearance(s, M[i]!, M[j]!); c = Math.min(c, q); wall = Math.min(wall, clearance(s, M[i]!, M[j]!, Infinity, -RULE.wallTop, RULE.hOut)); back = Math.min(back, clearance(s, M[i]!, M[j]!, Infinity, -16, 16)); if (q < 4) { near.push(clearance(s, M[i]!, M[j]!, Infinity, -16, 16)); tilt.push(Math.acos(Math.min(1, dot(M[i]!.n, M[j]!.n))) / RAD); } }
  for (const m of M) for (const q of rimOf(s, 1.5)) e = Math.min(e, S.margin(place(m, q[0], q[1]))); near.sort((a, b) => a - b); tilt.sort((a, b) => a - b);
  return { modules: M.length, leastGap: c, leastAtWalls: wall, leastAtBacks: back, medianAtBacks: near[near.length >> 1] ?? NaN, tiltMedian: tilt[tilt.length >> 1] ?? NaN, tiltMost: tilt.at(-1) ?? NaN, leastToEdge: e };
}

/** How far, along the face, the farthest rim point lies outside the allowed area (5 mm above the edge, outside the two fit strips). Straight up is misleading beside the steep notch, where 3.7 mm up is 1 mm along the face, and beside a strip, where it jumps by 20 mm. */
export function overhang(S: Surf, s: Shape, M: Mod[]): number {
  let w = 0; for (const m of M) for (const q of rimOf(s, 1.5)) { if (S.margin(place(m, q[0], q[1])) >= RULE.edge) continue; let r = 0.2; for (; r < 12; r += 0.2) { let ok = false; for (let k = 0; k < 24 && !ok; k++) ok = S.margin(place(m, q[0] + r * Math.cos(k * 15 * RAD), q[1] + r * Math.sin(k * 15 * RAD))) >= RULE.edge; if (ok) break; } w = Math.max(w, r); } return w;
}

// ── heads wearing the fixed shape ────────────────────────────────────────────────────────────────────────────────────
export interface Worn { name: string; h: Head; pose: Pose }
/** Length, breadth and height at one percentile together, with the median outline squareness: at the 95th percentile of all four at once the head would not go in. */
export const wear = (name: string, q: number): Worn => { const p = pooledHead(q), h = new Head(p.L, p.B, p.H, pooledHead(0.5).p); return { name, h, pose: seat(SH, h).tiles }; };
/** A point of this folder's frame, on the head. */
export const toHead = (p: V3, q: Pose): V3 => { const s = flip(p), c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD), X = s[0] - q.tx, Z = s[2] - q.tz; return [c * X - n * Z, s[1], n * X + c * Z]; };
export const toShell = (h: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD); return flip([c * h[0] + n * h[2] + q.tx, h[1], -n * h[0] + c * h[2] + q.tz]); };
export const dirToShell = (h: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD); return flip([c * h[0] + n * h[2], h[1], -n * h[0] + c * h[2]]); };
