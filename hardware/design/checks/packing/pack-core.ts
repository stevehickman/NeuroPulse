/**
 * Packing engine for program plan G2: rigid hexagonal tiles on the inside of a bowl. Used by packing.ts; no command of its own.
 *
 * FRAME (mm): that of cad/skeleton/surface.ts: +x forward, +y right, +z DOWN.
 * TILE: a regular hexagonal prism, W across the flats, standing on the surface normal at its centre. It reaches `hIn` mm towards the
 * scalp from its centre point (domed face plus bezel land) and `hOut` mm outwards (back of the tile body). Two tiles are clear when
 * a plane separates the two whole prisms, so the test covers every depth at the real tilt. The separating planes tried are the 12
 * side-face and side-face/edge directions; leaving the others out can only make the test stricter, never looser.
 * SEARCH: overlaps are pushed apart (position-based dynamics); a tile that still overlaps is removed; then tiles are taken out and
 * put back at random while the count does not fall. Seeded, with fixed iteration budgets, so a run repeats exactly.
 */
import { loadSurface, dirOf, type ShellScale } from "../../cad/skeleton/surface";

export type V3 = [number, number, number];
export const RAD = Math.PI / 180;
export const add = (a: V3, b: V3): V3 => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
export const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
export const mul = (a: V3, k: number): V3 => [a[0] * k, a[1] * k, a[2] * k];
export const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
export const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
export const len = (a: V3) => Math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
export const unit = (a: V3): V3 => mul(a, 1 / (len(a) || 1));
export const mirror = (a: V3): V3 => [a[0], -a[1], a[2]];
/** Small seeded generator (mulberry32). */
export function rng(seed: number) { let s = seed >>> 0; return () => { s = (s + 0x6d2b79f5) >>> 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; }
export type Rand = () => number;

// ── surfaces ─────────────────────────────────────────────────────────────────
export interface Surf {
  name: string;
  /** Nearest usable surface point and outward normal. */
  foot(p: V3): { p: V3; n: V3 };
  /** mm above the edge of the face (negative: outside it). Infinity if the surface has no edge. */
  margin(p: V3): number;
  /** Even sample of the face, with area weights in cm². */
  samples: { p: V3; n: V3; w: number }[];
  areaCm2: number;
  /** Middle of the face, and a map from a flat (u, v) in mm about it to the surface; used only to make starting layouts. */
  chart(u: number, v: number): V3;
}
/** Star-shaped surface tabulated from a radius-and-normal function about `centre` (exact at the nodes, linear between). */
function starSurf(name: string, centre: V3, exact: (d: V3) => { r: number; n: V3 }, margin: (p: V3, d: V3, r: number, az: number, el: number) => number, elLo: number, rMean: number): Surf {
  const dA = 2, dE = 1, nA = 180, nE = Math.round((90 - elLo) / dE), T = new Float64Array((nA + 1) * (nE + 1) * 4);
  for (let j = 0; j <= nE; j++) for (let i = 0; i <= nA; i++) {
    const q = exact(dirOf(-180 + (i % nA) * dA, Math.min(89.9999, elLo + j * dE))); const k = (j * (nA + 1) + i) * 4; T[k] = q.r; T[k + 1] = q.n[0]; T[k + 2] = q.n[1]; T[k + 3] = q.n[2];
  }
  const azel = (d: V3): [number, number] => [Math.atan2(d[1], d[0]) / RAD, Math.atan2(-d[2], Math.sqrt(d[0] * d[0] + d[1] * d[1])) / RAD];
  const look = (az: number, el: number): [number, V3] => {
    const a = (az + 180) / dA, e = Math.max(0, (el - elLo) / dE), i = Math.min(nA - 1, Math.floor(a)), j = Math.min(nE - 1, Math.floor(e)), u = a - i, v = e - j;
    const k = (j * (nA + 1) + i) * 4, m = k + (nA + 1) * 4, w0 = (1 - u) * (1 - v), w1 = u * (1 - v), w2 = (1 - u) * v, w3 = u * v, g = (q: number) => T[k + q]! * w0 + T[k + 4 + q]! * w1 + T[m + q]! * w2 + T[m + 4 + q]! * w3;
    return [g(0), [g(1), g(2), g(3)]];
  };
  const s: Surf = {
    name, areaCm2: 0, samples: [],
    foot(p) { const d = unit(sub(p, centre)), [az, el] = azel(d), [r, n] = look(az, el); return { p: add(centre, mul(d, r)), n: unit(n) }; },
    margin(p) { const q = sub(p, centre), d = unit(q), [az, el] = azel(d); return margin(p, d, look(az, el)[0], az, el); },
    chart(u, v) { const t = Math.hypot(u, v) / rMean, f = Math.atan2(v, u); const el = Math.max(elLo + 1, 90 - t / RAD); return add(centre, mul(dirOf(f / RAD, el), 80)); },
  };
  const N = 9000, zLo = Math.sin(elLo * RAD);
  for (let i = 0; i < N; i++) {
    const z = 1 - ((i + 0.5) / N) * (1 - zLo), c = Math.sqrt(1 - z * z), a = i * 2.399963229728653, d: V3 = [c * Math.cos(a), c * Math.sin(a), -z], f = s.foot(add(centre, d));
    if (s.margin(f.p) < 0) continue; const r = len(sub(f.p, centre)), w = (r * r / Math.max(0.05, dot(f.n, d))) * (2 * Math.PI * (1 - zLo) / N) / 100;
    s.samples.push({ p: f.p, n: f.n, w }); s.areaCm2 += w;
  }
  return s;
}
/** A strip of the edge that tiles must also stay out of: within `half` mm of the midline, `up` mm above the edge. */
export interface KeepOut { end: "front" | "rear"; half: number; up: number }
const keep = (p: V3, ks: KeepOut[]) => { let u = 0; for (const k of ks) if (Math.abs(p[1]) < k.half && (k.end === "front" ? p[0] > 0 : p[0] < 0)) u = Math.max(u, k.up); return u; };

/** The scanned inner face (G1), stretched if asked. */
export function scanSurf(name: string, scale: ShellScale = {}, keepOuts: KeepOut[] = []): Surf {
  const h = loadSurface("symmetric", scale), edge = Float64Array.from({ length: 361 }, (_, i) => h.edgeElevation(i - 180));
  const edgeAt = (az: number) => { const a = az + 180, i = Math.min(359, Math.floor(a)); return edge[i]! + (edge[i + 1]! - edge[i]!) * (a - i); };
  return starSurf(name, h.centre, (d) => { const g = h.at(d); return { r: h.radius(d), n: g.n }; }, (p, _d, r, az, el) => (el - edgeAt(az)) * RAD * r - keep(p, keepOuts), -45, 80);
}
/** A shell with the shape of a head (z up in `f`, centre at height zc). `over` is mm above that shell's edge, for a z-up point. */
export function headSurf(name: string, zc: number, ray: (d: V3) => V3, grad: (p: V3) => V3, over: (p: V3) => number, keepOuts: KeepOut[] = []): Surf {
  const up = (p: V3): V3 => [p[0], p[1], -p[2]];
  return starSurf(name, [0, 0, -zc], (d) => { const q = ray(up(d)); return { r: Math.hypot(q[0], q[1], q[2] - zc), n: up(unit(grad(q))) }; }, (p) => over(up(p)) - keep(p, keepOuts), -45, 80);
}
/** Test shapes with a known answer. */
export function sphereSurf(R: number): Surf {
  const samples = Array.from({ length: 4000 }, (_, i) => { const z = 1 - (i + 0.5) / 2000, c = Math.sqrt(1 - z * z), a = i * 2.399963229728653, n: V3 = [c * Math.cos(a), c * Math.sin(a), z]; return { p: mul(n, R), n, w: (4 * Math.PI * R * R) / 4000 / 100 }; });
  return { name: `sphere R ${R}`, samples, areaCm2: (4 * Math.PI * R * R) / 100, foot: (p) => { const n = unit(p); return { p: mul(n, R), n }; }, margin: () => Infinity,
    chart: (u, v) => { const t = Math.min(Math.PI, Math.hypot(u, v) / R), f = Math.atan2(v, u); return [R * Math.sin(t) * Math.cos(f), R * Math.sin(t) * Math.sin(f), -R * Math.cos(t)]; } };
}
export function rectSurf(X: number, Y: number): Surf {
  const samples: Surf["samples"] = [], s = 2.5; for (let x = -X / 2 + s / 2; x < X / 2; x += s) for (let y = -Y / 2 + s / 2; y < Y / 2; y += s) samples.push({ p: [x, y, 0], n: [0, 0, -1], w: (s * s) / 100 });
  return { name: `flat ${X.toFixed(1)} x ${Y.toFixed(1)}`, samples, areaCm2: (X * Y) / 100, foot: (p) => ({ p: [p[0], p[1], 0], n: [0, 0, -1] }), margin: (p) => Math.min(X / 2 - Math.abs(p[0]), Y / 2 - Math.abs(p[1])), chart: (u, v) => [u, v, 0] };
}

// ── tiles ────────────────────────────────────────────────────────────────────
/** Centre on the scalp face, outward normal, and the direction (in the tile's plane) that one flat faces. */
export interface Tile { p: V3; n: V3; e: V3 }
export interface TileSpec { W: number; hIn: number; hOut: number; /** Required lateral air gap between bodies, mm. */ gap: number; /** Required height of the whole tile above the face edge, mm. */ edge: number; /** Centre rule only: tiles become discs W across, orientation ignored. */ discs?: boolean; /** Places where some tile's active field must hold a whole electrode pod, one tile each. */ pins?: V3[] }
export const RM = 87, BEZEL = 1;
/** Depth of the domed face at distance r from the centre. */
export const sag = (r: number) => RM - Math.sqrt(RM * RM - r * r);
export const spec = (W: number, o: Partial<TileSpec> = {}): TileSpec => ({ W, hIn: sag(W / Math.sqrt(3)) + BEZEL, hOut: 17, gap: 0, edge: 0, ...o });
export const hexCm2 = (W: number) => (Math.sqrt(3) / 2) * W * W / 100;
interface Body { p: V3; n: V3; f: V3[]; v: V3[]; g: V3[] }
const C30 = Math.cos(30 * RAD);
export function body(t: Tile, W: number): Body {
  const b = cross(t.n, t.e), a = W / Math.sqrt(3), dir = (c: number, s: number): V3 => [t.e[0] * c + b[0] * s, t.e[1] * c + b[1] * s, t.e[2] * c + b[2] * s];
  return { p: t.p, n: t.n, f: [t.e, dir(0.5, C30), dir(-0.5, C30)], g: [b, dir(-C30, 0.5), dir(-C30, -0.5)], v: [dir(C30 * a, 0.5 * a), dir(0, a), dir(-C30 * a, 0.5 * a)] };
}
const adot = (a: V3, x: number, y: number, z: number) => Math.abs(a[0] * x + a[1] * y + a[2] * z);
let bestU: V3 = [0, 0, 0], bestFace = 0, BX = 0, BY = 0, BZ = 0;
/** Gap between the two prisms along one direction; notes the direction, pointing from a to b, in BX, BY, BZ. */
function gapAlong(a: Body, b: Body, s: TileSpec, x: number, y: number, z: number, best: number): number {
  let c = (b.p[0] - a.p[0]) * x + (b.p[1] - a.p[1]) * y + (b.p[2] - a.p[2]) * z; if (c < 0) { x = -x; y = -y; z = -z; c = -c; }
  const wa = a.n[0] * x + a.n[1] * y + a.n[2] * z, wb = b.n[0] * x + b.n[1] * y + b.n[2] * z;
  const q = c - Math.max(adot(a.v[0]!, x, y, z), adot(a.v[1]!, x, y, z), adot(a.v[2]!, x, y, z)) - (wa > 0 ? s.hOut * wa : -s.hIn * wa) - Math.max(adot(b.v[0]!, x, y, z), adot(b.v[1]!, x, y, z), adot(b.v[2]!, x, y, z)) + (wb > 0 ? -s.hIn * wb : s.hOut * wb);
  if (q > best) { BX = x; BY = y; BZ = z; return q; } return best;
}
/** Clear distance between two prisms (negative: overlap). Leaves the separating direction, from a to b, in `bestU`. Stops early once `enough` is reached. */
export function clear(a: Body, b: Body, s: TileSpec, enough = Infinity): number {
  let best = -Infinity;
  for (let k = 0; k < 3; k++) { const f = a.f[k]!, g = b.f[k]!; let was = best; best = gapAlong(a, b, s, f[0], f[1], f[2], best); if (best > was) bestFace = 0; if (best > enough) return best; was = best; best = gapAlong(a, b, s, g[0], g[1], g[2], best); if (best > was) bestFace = 1; if (best > enough) return best; }
  for (let k = 0; k < 3; k++) for (let w = 0; w < 2; w++) {
    const n = w ? b.n : a.n, g = (w ? a.g : b.g)[k]!, x = n[1] * g[2] - n[2] * g[1], y = n[2] * g[0] - n[0] * g[2], z = n[0] * g[1] - n[1] * g[0], l = Math.sqrt(x * x + y * y + z * z);
    if (l > 0.3) { const was = best; best = gapAlong(a, b, s, x / l, y / l, z / l, best); if (best > was) bestFace = w ? 0 : 1; if (best > enough) return best; }
  }
  bestU = [BX, BY, BZ]; return best;
}
/** Where body b sticks out furthest against direction u, from its centre: the mean of the corners within 0.3 mm of the extreme, so that flat contact gives no turn. */
function support(b: Body, s: TileSpec, ux: number, uy: number, uz: number, sign: number): V3 {
  let m = 0; const h = [0, 0, 0]; for (let k = 0; k < 3; k++) { const v = b.v[k]!; h[k] = (v[0] * ux + v[1] * uy + v[2] * uz) * sign; m = Math.max(m, Math.abs(h[k]!)); }
  let x = 0, y = 0, z = 0, w = 0; for (let k = 0; k < 3; k++) { const q = Math.max(0, 1 - (m - Math.abs(h[k]!)) / 0.3); if (!q) continue; const g = h[k]! > 0 ? q : -q, v = b.v[k]!; x += v[0] * g; y += v[1] * g; z += v[2] * g; w += q; }
  return [x / w, y / w, z / w];
}
/** Distance between centres along the surface, from the chord and the angle between the normals (exact on a sphere). */
export function along(a: { p: V3; n: V3 }, b: { p: V3; n: V3 }): number { const c = len(sub(a.p, b.p)), t = Math.acos(Math.max(-1, Math.min(1, dot(a.n, b.n)))) / 2; return t < 1e-4 ? c : c * t / Math.sin(t); }
/** 12 rim points of a tile: corners and flat middles, on the domed face. */
const rim = (b: Body): V3[] => { const o: V3[] = []; for (let k = 0; k < 3; k++) for (const s of [1, -1]) { const c = mul(b.v[k]!, s); o.push(add(add(b.p, c), mul(b.n, -sag(len(c))))); } return o; };
const rimF = (b: Body, W: number): V3[] => { const o: V3[] = []; for (let k = 0; k < 3; k++) for (const s of [1, -1]) o.push(add(add(b.p, mul(b.f[k]!, (s * W) / 2)), mul(b.n, -sag(W / 2)))); return o; };
export const rimPoints = (t: Tile, W: number): V3[] => { const b = body(t, W); return [...rim(b), ...rimF(b, W)]; };
/** 48 points round the rim of the scalp face, 8 a side: fine enough that a corner of the shell edge cannot pass between two of them unseen. */
export function rim48(p: V3, r: Body): V3[] {
  const v = [0, 1, 2].flatMap((k) => [r.v[k]!, mul(r.v[k]!, -1)]), order = [0, 2, 4, 1, 3, 5].map((k) => v[k]!), o: V3[] = [];
  for (let k = 0; k < 6; k++) for (let q = 0; q < 8; q++) { const x = add(mul(order[k]!, 1 - q / 8), mul(order[(k + 1) % 6]!, q / 8)); o.push(add(add(p, x), mul(r.n, -sag(len(x))))); }
  return o;
}

/** Distance outside a hexagon W across, measured in the tile's plane (negative inside: distance to the nearest flat). */
export function hexDist(t: Tile, W: number, p: V3): number {
  const b = cross(t.n, t.e), d = sub(p, t.p), x = Math.abs(dot(d, t.e)), y = Math.abs(dot(d, b)); // fold into the first 60 degrees around a flat
  let u = x, v = y; for (let k = 0; k < 2; k++) { const a = Math.atan2(v, u); if (a > 30 * RAD) { const r = Math.hypot(u, v), q = Math.abs(a - 60 * RAD); u = r * Math.cos(q); v = r * Math.sin(q); } }
  const o = u - W / 2, half = W / (2 * Math.sqrt(3)); return v <= half || o <= 0 ? o : Math.hypot(o, v - half);
}
/** Smallest candidate pod radius (NP-HW-EEGNET-001 §1.4) and the documented, assumed bezel width (OI-HEXTILE-01). */
export const POD = 5.7, BEZEL_W = 2.5;

const turn = (t: Tile, a: number): Tile => { const b = cross(t.n, t.e); return { p: t.p, n: t.n, e: unit(add(mul(t.e, Math.cos(a)), mul(b, Math.sin(a)))) }; };
export const settle = (S: Surf, p: V3, e: V3): Tile => { const f = S.foot(p); let q = sub(e, mul(f.n, dot(e, f.n))); if (len(q) < 1e-6) q = cross(f.n, [0, 1, 0]); return { p: f.p, n: f.n, e: unit(q) }; };
/** Rotation of e by the multiple of 60 deg closest to r (a hexagon looks the same). */
const align = (e: V3, n: V3, r: V3): V3 => { const b = cross(n, e); let best = e, m = -2; for (let k = 0; k < 6; k++) { const q = add(mul(e, Math.cos(k * 60 * RAD)), mul(b, Math.sin(k * 60 * RAD))), d = dot(q, r); if (d > m) { m = d; best = q; } } return best; };

/** A layout. `mate[i]` is the mirror partner's index (itself on the midline), or -1 when the layout need not be symmetric. */
export interface Layout { tiles: Tile[]; mate: number[] }
/** A midline tile has either a flat or a corner facing sideways, whichever is nearer. */
function onMidline(S: Surf, L: Layout, i: number) { const t = L.tiles[i]!, f = settle(S, [t.p[0], 0, t.p[2]], t.e), y: V3 = [0, 1, 0], c = Math.abs(dot(align(f.e, f.n, y), y)); L.tiles[i] = { p: f.p, n: f.n, e: c > Math.cos(15 * RAD) ? y : unit(cross(f.n, y)) }; }
export function symmetrise(S: Surf, L: Layout, moved?: boolean[]) {
  for (let i = 0; i < L.tiles.length; i++) {
    const j = L.mate[i]!; if (j < 0 || j < i || (moved && !moved[i] && !moved[j])) continue; const t = L.tiles[i]!; if (moved) moved[i] = moved[j] = true;
    if (j === i) { onMidline(S, L, i); continue; }
    const m = L.tiles[j]!, me = align(mirror(m.e), mirror(m.n), t.e), k = settle(S, mul(add(t.p, mirror(m.p)), 0.5), add(t.e, me));
    L.tiles[i] = k; L.tiles[j] = { p: mirror(k.p), n: mirror(k.n), e: mirror(k.e) };
  }
}

const RHO2 = 1 / (15 * 15);
/** Copy the leading half across, and hold midline tiles on the midline. */
function mirrorOver(S: Surf, L: Layout, moved: boolean[]) {
  for (let i = 0; i < L.tiles.length; i++) { const j = L.mate[i]!; if (j < i || !moved[i]) continue; if (j === i) { onMidline(S, L, i); continue; } const t = L.tiles[i]!; L.tiles[j] = { p: mirror(t.p), n: mirror(t.n), e: mirror(t.e) }; moved[j] = true; }
}
/** Push overlaps apart. Returns the worst violation left (mm) and each tile's share of it. */
export function relax(S: Surf, L: Layout, s: TileSpec, iters: number, tol = 0.02): { worst: number; load: number[] } {
  const reach = s.discs ? s.W + 6 : (2 * s.W) / Math.sqrt(3) + 5, reach2 = reach * reach, T = L.tiles, N = T.length, pad = tol * 1.5, half = s.W / 2;
  const lead = (i: number) => L.mate[i]! < 0 || L.mate[i]! >= i;
  let worst = 0, load: number[] = [], last = Infinity; const B: Body[] = s.discs ? [] : T.map((t) => body(t, s.W));
  for (let it = 0; it < iters; it++) {
    worst = 0; load = Array(N).fill(0); const dp: V3[] = T.map(() => [0, 0, 0]), da = Array(N).fill(0), hits = Array(N).fill(0);
    const shove = (i: number, u: V3, k: number) => { const q = dp[i]!; q[0] += u[0] * k; q[1] += u[1] * k; q[2] += u[2] * k; };
    for (let i = 0; i < N; i++) { if (!lead(i)) continue; for (let j = 0; j < N; j++) {
      if (j === i || (j < i && lead(j))) continue; const both = lead(j); // in a mirror-symmetric layout only the leading half is moved
      const pi = T[i]!.p, pj = T[j]!.p, x = pj[0] - pi[0], y = pj[1] - pi[1], z = pj[2] - pi[2], d2 = x * x + y * y + z * z; if (d2 > reach2) continue;
      const short = s.W + s.gap - along(T[i]!, T[j]!);
      if (short + pad > 0) { const u = unit(d2 > 1e-9 ? [x, y, z] : T[i]!.e), v = short + pad; if (short > 0) { worst = Math.max(worst, short); load[i] += short; load[j] += short; } shove(i, u, -v / 2); hits[i]++; if (both) { shove(j, u, v / 2); hits[j]++; } }
      if (s.discs) continue;
      const a = B[i]!, b = B[j]!, o = s.gap - clear(a, b, s, s.gap + pad); if (o + pad <= 0) continue;
      const u = bestU, v = Math.min(8, o + pad); if (o > 0) { worst = Math.max(worst, o); load[i] += o; load[j] += o; }
      const c = bestFace === 0 ? support(b, s, u[0], u[1], u[2], -1) : support(a, s, u[0], u[1], u[2], 1), ci: V3 = bestFace === 0 ? [c[0] + x, c[1] + y, c[2] + z] : c, cj: V3 = bestFace === 0 ? c : [c[0] - x, c[1] - y, c[2] - z];
      const gi = -dot(cross(a.n, ci), u), gj = dot(cross(b.n, cj), u), k = v / (2 + RHO2 * (gi * gi + gj * gj)); shove(i, u, -k); da[i] += k * RHO2 * gi; hits[i]++; if (both) { shove(j, u, k); da[j] += k * RHO2 * gj; hits[j]++; }
    } }
    for (let i = 0; i < N; i++) {
      if (!lead(i)) continue; const t = T[i]!, c = S.margin(t.p); if (c > (s.discs ? 0.75 : 2) * s.W + s.edge) continue; // beside an ear cut-out the edge climbs steeply, so a centre well above it proves little
      const pts = s.discs ? Array.from({ length: 12 }, (_, k) => add(t.p, turn(t, k * 30 * RAD).e.map((x) => x * half) as V3)) : [...rim(B[i]!), ...rimF(B[i]!, s.W)];
      let w = Infinity, at: V3 = t.p; for (const q of pts) { const m = S.margin(q) - s.edge; if (m < w) { w = m; at = q; } }
      if (!s.discs && w < 20) for (const q of rim48(t.p, B[i]!)) { const m = S.margin(q) - s.edge; if (m < w) { w = m; at = q; } }
      if (w > pad) continue; if (w < 0) { worst = Math.max(worst, -w); load[i] -= w; }
      const b = cross(t.n, t.e), h = 0.5, ga = (S.margin(add(at, mul(t.e, h))) - S.margin(add(at, mul(t.e, -h)))) / (2 * h), gb = (S.margin(add(at, mul(b, h))) - S.margin(add(at, mul(b, -h)))) / (2 * h);
      let g: V3 = add(mul(t.e, Math.max(-3, Math.min(3, ga))), mul(b, Math.max(-3, Math.min(3, gb)))); const l = len(g); if (l < 1e-6) g = mul(unit(sub(S.chart(0, 0), t.p)), 1); else g = mul(g, 1 / l);
      const r = sub(at, t.p), gr = dot(cross(t.n, r), g), k = Math.min(8, (pad - w) / Math.max(0.5, l)) / (1 + RHO2 * gr * gr);
      shove(i, g, k); if (!s.discs) da[i] += k * RHO2 * gr; hits[i]++;
    }
    if (s.pins) { // each pin takes the free tile that needs to move least, and pulls it over
      const c = s.pins.flatMap((q, k) => T.map((t, i) => ({ k, i, x: len(sub(q, t.p)) > 70 ? 99 : hexDist(t, s.W - 2 * BEZEL_W, q) + POD }))).filter((q) => q.x < 60).sort((a, b) => a.x - b.x), pin = new Set<number>(), used = new Set<number>();
      for (const { k, i, x } of c) { if (pin.has(k) || used.has(i)) continue; pin.add(k); used.add(i); if (x + pad <= 0) continue; if (x > 0) worst = Math.max(worst, x); if (lead(i)) { shove(i, unit(sub(s.pins[k]!, T[i]!.p)), Math.min(6, x + pad)); hits[i]++; } }
      if (pin.size < s.pins.length) worst = Math.max(worst, 50);
      for (const i of used) load[i] = 0; // never take out a tile that serves a site
    }
    if (worst <= 0) break;
    if (it % 50 === 49) { if (worst > 0.15 && worst > 0.85 * last) break; last = worst; }
    const moved = hits.map((h) => h > 0);
    for (let i = 0; i < N; i++) if (hits[i]) { const q = 1.5 / Math.max(1.5, hits[i] * 0.6), t = T[i]!; T[i] = settle(S, add(t.p, mul(dp[i]!, q)), turn(t, da[i] * q).e); }
    mirrorOver(S, L, moved); if (!s.discs) for (let i = 0; i < N; i++) if (moved[i]) B[i] = body(T[i]!, s.W);
  }
  return { worst, load };
}
const copy = (L: Layout): Layout => ({ tiles: L.tiles.map((t) => ({ p: [...t.p], n: [...t.n], e: [...t.e] })), mate: [...L.mate] });
function drop(L: Layout, i: number) {
  const out = new Set([i]); if (L.mate[i]! >= 0) out.add(L.mate[i]!); const keepI = L.tiles.map((_, k) => k).filter((k) => !out.has(k)), at = new Map(keepI.map((k, n) => [k, n]));
  L.mate = keepI.map((k) => (L.mate[k]! < 0 ? -1 : at.get(L.mate[k]!)!)); L.tiles = keepI.map((k) => L.tiles[k]!);
}
function put(S: Surf, L: Layout, p: V3, e: V3, sym: boolean, mid: number) {
  const n = L.tiles.length; if (!sym) { L.tiles.push(settle(S, p, e)); L.mate.push(-1); return; }
  if (Math.abs(p[1]) < mid) { L.tiles.push(settle(S, [p[0], 0, p[2]], e)); L.mate.push(n); return; }
  const t = settle(S, p, e); L.tiles.push(t, { p: mirror(t.p), n: mirror(t.n), e: mirror(t.e) }); L.mate.push(n + 1, n);
}
/** Relax; while overlaps stay, take out the worst tile (with its mirror partner). */
function shrink(S: Surf, L: Layout, s: TileSpec, iters: number): Layout {
  for (;;) { const r = relax(S, L, s, iters); if (r.worst <= 0 || !L.tiles.length) return L; let k = 0; r.load.forEach((v, i) => { if (v > r.load[k]!) k = i; }); if (r.load[k] === 0) return { tiles: [], mate: [] }; drop(L, k); }
}
function start(S: Surf, s: TileSpec, sym: boolean, R: Rand): Layout {
  const a = (sym || R() < 0.5 ? Math.floor(R() * 2) * 30 : R() * 60) * RAD, pitch = s.W * (0.97 + 0.08 * R()), ox = (R() - 0.5) * 2 * pitch, oy = sym ? (R() < 0.5 ? 0 : pitch / 2) : (R() - 0.5) * 2 * pitch, L: Layout = { tiles: [], mate: [] };
  for (let i = -12; i <= 12; i++) for (let j = -12; j <= 12; j++) {
    const x = pitch * (i + j / 2), y = pitch * j * C30, u = x * Math.cos(a) - y * Math.sin(a) + ox, v = x * Math.sin(a) + y * Math.cos(a) + oy;
    if (sym && v < -1) continue; const p = S.foot(S.chart(u, v)); if (S.margin(p.p) < s.edge + s.W * 0.3) continue;
    const q = S.foot(S.chart(u + 2 * Math.cos(a), v + 2 * Math.sin(a))).p; put(S, L, p.p, sub(q, p.p), sym, s.W * 0.3);
  }
  const cap = Math.ceil(S.areaCm2 / hexCm2(s.W)) + 2; while (L.tiles.length > cap) drop(L, Math.floor(R() * L.tiles.length)); return L;
}
/** Places on the face furthest from every tile centre. */
function holes(S: Surf, L: Layout, s: TileSpec, R: Rand, n: number): V3[] {
  const c: { p: V3; d: number }[] = []; for (let k = 0; k < 500; k++) { const q = S.samples[Math.floor(R() * S.samples.length)]!; if (S.margin(q.p) < s.edge + s.W * 0.35) continue; let d = Infinity; for (const t of L.tiles) d = Math.min(d, len(sub(t.p, q.p))); c.push({ p: q.p, d: d + R() * 4 }); }
  return c.sort((a, b) => b.d - a.d).slice(0, n).map((x) => x.p);
}
export interface SearchOptions { sym: boolean; seed: number; starts: number; moves: number; /** Higher is better among equal counts. */ score?: (L: Layout) => number; from?: Layout }
/** Free layout: many starts, then random take-out-and-refill moves on the best few. */
export function search(S: Surf, s: TileSpec, o: SearchOptions): Layout {
  const R = rng(o.seed), pool: Layout[] = []; if (o.from) pool.push(shrink(S, copy(o.from), s, 300));
  for (let k = 0; k < o.starts; k++) pool.push(shrink(S, start(S, s, o.sym, R), s, 120));
  pool.sort((a, b) => b.tiles.length - a.tiles.length); const live = pool.filter((L) => L.tiles.length > 0).slice(0, 3); if (!live.length) return { tiles: [], mate: [] }; let best = live[0]!, bestScore = o.score?.(best) ?? 0;
  for (let m = 0; m < o.moves; m++) {
    const w = m % live.length, L = copy(live[w]!), n0 = L.tiles.length, out = Math.floor(R() * 3), h0 = holes(S, L, s, R, 1)[0];
    for (let k = 0; k < out && L.tiles.length > 2; k++) { let i = Math.floor(R() * L.tiles.length); if (h0 && R() < 0.8) { let d = Infinity; L.tiles.forEach((t, q) => { const x = len(sub(t.p, h0)) + R() * s.W; if (x < d) { d = x; i = q; } }); } drop(L, i); }
    for (const t of L.tiles) { const a: V3 = [(R() - 0.5) * 6, (R() - 0.5) * 6, (R() - 0.5) * 6]; t.p = add(t.p, a); } if (o.sym) symmetrise(S, L); else L.tiles = L.tiles.map((t) => settle(S, t.p, t.e));
    const want = n0 + (R() < 0.75 ? 1 : 0); for (let g = 0; L.tiles.length < want && g < 6; g++) { const p = holes(S, L, s, R, 1)[0]; if (!p) break; put(S, L, p, [R() - 0.5, R() - 0.5, R() - 0.5], o.sym, s.W * 0.3); }
    if (relax(S, L, s, 260).worst > 0) continue;
    if (L.tiles.length < n0) continue; live[w] = L; const sc = o.score?.(L) ?? 0;
    if (L.tiles.length > best.tiles.length || (L.tiles.length === best.tiles.length && sc > bestScore)) { best = L; bestScore = sc; }
    if (m % 60 === 59) { live.sort((a, b) => b.tiles.length - a.tiles.length); if (live[live.length - 1]!.tiles.length < best.tiles.length - 1) live[live.length - 1] = copy(best); }
  }
  return best;
}

// ── straight rows ────────────────────────────────────────────────────────────
/**
 * Side-to-side rows, mirror-symmetric, alternately with and without a tile on the midline (the documented lattice). Each row lies in a
 * plane square to the midline; `k` sets how far its tilt follows the bowl (0: all planes upright, 1: all planes fan from the middle).
 * A row is packed from the midline outwards and set as close to the row before it as the bodies allow. Tilts, first row, parity and
 * small extra row gaps are searched.
 */
export function rows(S: Surf, s: TileSpec, seed: number, tries: number, score?: (L: Layout) => number): Layout {
  const R = rng(seed); type G = { k: number; b0: number; odd: number; x: number[]; dk: number[] };
  const c0 = S.foot(S.chart(0, 0)).p, O: V3 = [0, 0, c0[2] + 90];
  const shoot = (o: V3, d: V3): V3 => { let lo = 0, hi = 420; for (let i = 0; i < 24; i++) { const m = (lo + hi) / 2, q = add(o, mul(d, m)), f = S.foot(q); if (dot(sub(q, f.p), f.n) < 0) lo = m; else hi = m; } return add(o, mul(d, lo)); };
  let row = 0; const memo = new Map<number, V3>();
  const cut = (g: G, b: number, t: number): V3 => { // midline point at angle b, then t sideways in that row's plane
    let M = memo.get(b); if (!M) memo.set(b, (M = shoot(O, [Math.cos(b), 0, -Math.sin(b)])));
    const s = Math.PI / 2 + (g.k + (g.dk[row] ?? 0)) * (b - Math.PI / 2), w: V3 = [Math.cos(s), 0, -Math.sin(s)]; return shoot(sub(M, mul(w, 60)), add(mul(w, Math.cos(t)), [0, Math.sin(t), 0]));
  };
  const tile = (g: G, b: number, t: number): Tile => { const p = cut(g, b, t); return settle(S, p, sub(cut(g, b, t + 0.005), cut(g, b, t - 0.005))); }; // centred step: a midline tile is then its own mirror image
  const ok = (a: Tile, b: Tile) => len(sub(a.p, b.p)) > 60 || (along(a, b) >= s.W + s.gap && clear(body(a, s.W), body(b, s.W), s) >= s.gap);
  const fits = (t: Tile) => rimPoints(t, s.W).every((q) => S.margin(q) >= s.edge) && rim48(t.p, body(t, s.W)).every((q) => S.margin(q) >= s.edge);
  const build = (g: G): Layout => {
    const L: Layout = { tiles: [], mate: [] }; let b = g.b0, prev: Tile[] = [];
    memo.clear();
    for (let r = 0; r < 16 && b < Math.PI + 1.2; r++) {
      row = r;
      const odd = (r + g.odd) % 2 === 0, first = (bb: number): { t: Tile; a: number } => { if (odd) return { t: tile(g, bb, 0), a: 0 }; let lo = 0.02, hi = 1.2; for (let i = 0; i < 14; i++) { const m = (lo + hi) / 2, q = tile(g, bb, m); if (ok(q, { p: mirror(q.p), n: mirror(q.n), e: mirror(q.e) })) hi = m; else lo = m; } return { t: tile(g, bb, hi), a: hi }; };
      const free = (t: Tile) => prev.every((q) => ok(t, q));
      if (prev.length) { let lo = b, hi = b + 1.4; if (!free(first(hi).t)) break; for (let i = 0; i < 14; i++) { const m = (lo + hi) / 2; if (free(first(m).t)) hi = m; else lo = m; } b = hi + (g.x[r] ?? 0); }
      const here: Tile[] = []; let { t, a } = first(b), last: Tile | null = null, any = false;
      const clean = (t: Tile, k: number) => fits(t) && free(t) && here.every((q) => ok(t, q)) && ((odd && k === 0) || ok(t, { p: mirror(t.p), n: mirror(t.n), e: mirror(t.e) }));
      for (let k = 0; k < 9 && a < 2.4; k++) {
        const base = a; let good = clean(t, k); for (let q = 1; !good && q <= 10; q++) { a = base + q * 0.03; t = tile(g, b, a); good = clean(t, k); }
        if (good && !(odd && k === 0 && a > 0)) { const n = L.tiles.length, m = { p: mirror(t.p), n: mirror(t.n), e: mirror(t.e) }; if (odd && k === 0) { L.tiles.push(t); L.mate.push(n); here.push(t); } else { L.tiles.push(t, m); L.mate.push(n + 1, n); here.push(t, m); } last = t; any = true; }
        else { a = base; last = tile(g, b, a); }
        let lo = a, hi = a + 1.3; const from = last; for (let i = 0; i < 14; i++) { const m = (lo + hi) / 2; if (ok(from, tile(g, b, m))) hi = m; else lo = m; } a = hi; t = tile(g, b, a); if (S.margin(t.p) < -s.W) break;
      }
      if (any) prev = [...prev, ...here]; else { if (!prev.length) { b += 0.06; r--; if (b > Math.PI) break; continue; } prev = [...prev, { ...first(b).t }]; }
    }
    return L;
  };
  const fresh = (): G => ({ k: R(), b0: -0.35 + R() * 0.9, odd: R() < 0.5 ? 0 : 1, x: Array.from({ length: 16 }, () => (R() < 0.7 ? 0 : R() * 0.05)), dk: Array.from({ length: 16 }, () => (R() < 0.5 ? 0 : (R() - 0.5) * 0.3)) });
  let best = fresh(), L = build(best), v = L.tiles.length + (score?.(L) ?? 0) * 1e-3;
  for (let k = 0; k < tries; k++) {
    const g = k < tries * 0.4 ? fresh() : { k: best.k + (R() - 0.5) * 0.2, dk: best.dk.map((q) => (R() < 0.8 ? q : q + (R() - 0.5) * 0.3)), b0: best.b0 + (R() - 0.5) * 0.12, odd: R() < 0.9 ? best.odd : 1 - best.odd, x: best.x.map((q) => (R() < 0.8 ? q : Math.max(0, q + (R() - 0.5) * 0.06))) };
    const q = build(g), w = q.tiles.length + (score?.(q) ?? 0) * 1e-3; if (w >= v) { v = w; best = g; L = q; }
  }
  return L;
}

// ── independent check of a finished layout ───────────────────────────────────
export interface Audit { tiles: number; /** Smallest clear distance between two tile bodies at any depth, mm. */ minClear: number; /** Smallest distance between neighbouring centres along the surface, mm. */ minAlong: number; /** Lowest rim point above the edge, mm. */ minEdge: number; tiltDeg: number[]; mirrorErr: number }
export function audit(S: Surf, L: Layout, s: TileSpec): Audit {
  const B = L.tiles.map((t) => body(t, s.W)); let c = Infinity, g = Infinity, e = Infinity, m = 0; const tilt: number[] = [];
  for (let i = 0; i < B.length; i++) for (let j = i + 1; j < B.length; j++) { const d = len(sub(B[i]!.p, B[j]!.p)); if (d > 75) continue; if (!s.discs) c = Math.min(c, clear(B[i]!, B[j]!, s)); const a = along(L.tiles[i]!, L.tiles[j]!); g = Math.min(g, a); if (a < 1.25 * s.W) tilt.push(Math.acos(Math.min(1, dot(B[i]!.n, B[j]!.n))) / RAD); }
  L.tiles.forEach((t, i) => { for (const q of rim48(t.p, body(t, s.W))) e = Math.min(e, S.margin(q));
    if (L.mate[i]! >= 0) m = Math.max(m, len(sub(t.p, mirror(L.tiles[L.mate[i]!]!.p)))); });
  tilt.sort((a, b) => a - b); return { tiles: L.tiles.length, minClear: c, minAlong: g, minEdge: e, tiltDeg: [0.5, 0.95, 1].map((q) => tilt[Math.round(q * (tilt.length - 1))] ?? 0), mirrorErr: m };
}
