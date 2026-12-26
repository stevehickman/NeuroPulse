/**
 * Head fit study (program plan G3): does the helmet fit at least 75 % of adult heads, how closely, and what would do better?
 *
 *   bun hardware/design/checks/headfit.ts              run everything, write headfit.json, print the tables of headfit-report.md
 *   bun hardware/design/checks/headfit.ts --check      run everything, write nothing, exit 1 if the result differs from headfit.json
 *   bun hardware/design/checks/headfit.ts --validate   head-model checks only (a second or two)
 * As a library: import { fittedBase, scaledShell, headShell, Head, exponentFor, people, GROUPS, test, summarise } from "./headfit".
 *
 * FRAMES (mm). Shell: +x forward, +y right, +z UP (cad/skeleton/surface.ts has z down; it is flipped on load), z = 0 is the plane the
 * helmet would stand on. Head: +x forward, +y right, +z up, origin midway between the tragions, z = 0 the Frankfurt (eye-ear) plane.
 * POSE: shell point s -> head point: X = x - tx, Z = z - tz, then rotated by `pitch` (positive = front of the shell up).
 *
 * Every input that is not from a cited source is in ASSUME, with its reason. Sources are in headfit-report.md section 7.
 */
import { readFileSync, writeFileSync, existsSync } from "fs";
import { join } from "path";
import { loadSurface, toBody, dirOf } from "../cad/skeleton/surface";
import { isMainThread, parentPort, Worker } from "worker_threads";

type V3 = [number, number, number];
const HERE = import.meta.dir, RAD = Math.PI / 180;
const hyp = Math.hypot;
const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const unit = (a: V3): V3 => { const l = hyp(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };

// ── inputs ───────────────────────────────────────────────────────────────────
export const ASSUME = {
  girthHeightFrac: 0.29,     // plane of greatest length and breadth, as a fraction of tragion-vertex height. Korean scans: vertex-glabella 96.2 of vertex-tragion 136.0 (men) -> 0.29; 93.6 of 133.9 (women) -> 0.30
  domeExponent: 2.05,        // vertical profile; 2 = ellipse. Checked against measured ear-to-ear arcs (validate())
  rearInset: 12,             // inion lies this far forward of the rearmost point. Assumed
  frontInset: 6.4,           // sellion behind glabella: Korean men glabella-occiput 194.6, sellion-occiput 188.2
  sellionHeightFrac: 0.13,   // Korean men: vertex-sellion 118.7 of vertex-tragion 136.0
  sideTaper: 0.08,           // half-breadth lost between the girth plane and the tragion. Assumed
  hairCompressed: 1.3,       // Verwulgen 2016, dial gauge on wigs; a pilot on a manikin
  earTop: 30,                // top of the ear attachment above the tragion. Assumed (about half of ANSUR II ear length 64 mm)
  rhoLB: 0.2, rhoH: 0.15,    // correlation of length with breadth, and of height with each. No survey read gives them; tested
};
export const LIMITS = { podTravel: 12, sizeLo: 520, sizeHi: 620, bridgeRange: 20, dialRange: 100 };
const TILE_CM2 = 13.8564;

/** mean/SD in mm. H = tragion to top of head. Where H was not measured it is solved from the ear-to-ear arc (arc) or borrowed (hFrom). */
export interface Group { id: string; pop: string; sex: "M" | "F"; n: number; L: [number, number]; B: [number, number]; C: [number, number]; H?: [number, number]; arc?: number; main: boolean }
export const GROUPS: Group[] = [
  { id: "US Army men", pop: "US Army 2012", sex: "M", n: 4082, L: [199.5, 7.0], B: [154.3, 5.5], C: [574.4, 16.0], H: [131.1, 6.2], main: true },
  { id: "US Army women", pop: "US Army 2012", sex: "F", n: 1986, L: [189.8, 7.4], B: [147.8, 5.2], C: [561.1, 19.4], H: [126.5, 6.5], main: true },
  { id: "US civilian men", pop: "US civilian 2003", sex: "M", n: 2544, L: [197.3, 7.4], B: [153.0, 6.0], C: [575.7, 17.1], arc: 350.7, main: true },
  { id: "US civilian women", pop: "US civilian 2003", sex: "F", n: 1453, L: [187.5, 7.2], B: [146.8, 5.6], C: [554.9, 17.8], arc: 339.3, main: true },
  { id: "Chinese men", pop: "China 2006", sex: "M", n: 2026, L: [185.7, 5.8], B: [157.2, 5.3], C: [567.0, 13.6], arc: 358.7, main: true },
  { id: "Chinese women", pop: "China 2006", sex: "F", n: 974, L: [176.7, 7.5], B: [150.5, 7.1], C: [546.2, 17.2], arc: 344.5, main: true },
  { id: "Korean men (scan)", pop: "Korea 3D scan", sex: "M", n: 1605, L: [194.6, 9.2], B: [165.4, 8.8], C: [586.0, 21.5], H: [136.0, 9.8], main: false },
  { id: "Korean women (scan)", pop: "Korea 3D scan", sex: "F", n: 1463, L: [188.1, 9.4], B: [159.6, 8.9], C: [563.6, 18.9], H: [133.9, 7.9], main: false },
  { id: "US Black men", pop: "US civilian 2003 (subgroup)", sex: "M", n: 634, L: [199.1, 7.18], B: [153.34, 6.07], C: [580.2, 18.93], H: [131.1, 6.2], main: false },
  { id: "US Black women", pop: "US civilian 2003 (subgroup)", sex: "F", n: 589, L: [189.97, 6.93], B: [146.69, 5.68], C: [567.88, 22.15], H: [126.5, 6.5], main: false },
  { id: "US Hispanic men", pop: "US civilian 2003 (subgroup)", sex: "M", n: 412, L: [193.23, 7.52], B: [153.56, 5.98], C: [569.51, 16.4], H: [131.1, 6.2], main: false },
  { id: "US Hispanic women", pop: "US civilian 2003 (subgroup)", sex: "F", n: 126, L: [184.72, 7.01], B: [146.76, 5.49], C: [554.04, 18.81], H: [126.5, 6.5], main: false },
  { id: "SizeChina men", pop: "SizeChina", sex: "M", n: 783, L: [188, 7], B: [158, 7], C: [565, 16], arc: 358.7, main: false },
  { id: "SizeChina women", pop: "SizeChina", sex: "F", n: 780, L: [180, 7], B: [151, 6], C: [546, 14], arc: 344.5, main: false },
];
const SD_H = { M: 6.2, F: 6.5 }; // ANSUR II, used where the height is solved from an arc

// ── head model ───────────────────────────────────────────────────────────────
/** Superellipse in plan (exponent p), dome above the girth plane, gentle taper below it. f < 1 inside, 1 on the scalp; degree-1 homogeneous above the girth plane. */
export class Head {
  a: number; b: number; zg: number; c: number; q: number = ASSUME.domeExponent;
  constructor(readonly L: number, readonly B: number, readonly H: number, readonly p: number, zgFrac = ASSUME.girthHeightFrac) {
    this.a = L / 2; this.b = B / 2; this.zg = zgFrac * H; this.c = H - this.zg;
  }
  /** Same head grown by an even layer (compressed hair). */
  grown(t: number) { const h = new Head(this.L + 2 * t, this.B + 2 * t, this.H + t, this.p); h.zg = this.zg; h.c = this.c + t; return h; }
  f(x: number, y: number, z: number): number {
    const p = this.p;
    if (z >= this.zg) {
      const r = (Math.abs(x) / this.a) ** p + (Math.abs(y) / this.b) ** p, w = (z - this.zg) / this.c;
      return (r ** (this.q / p) + w ** this.q) ** (1 / this.q);
    }
    const d = Math.min(2.5, (this.zg - z) / this.zg), d2 = d * d;
    const a = this.a - (x < 0 ? ASSUME.rearInset : ASSUME.frontInset / (1 - ASSUME.sellionHeightFrac / ASSUME.girthHeightFrac) ** 2) * Math.min(d2, 1.5);
    const b = this.b * (1 - ASSUME.sideTaper * Math.min(d2, 1.5));
    return ((Math.abs(x) / a) ** p + (Math.abs(y) / b) ** p) ** (1 / p);
  }
  grad(x: number, y: number, z: number): V3 {
    const h = 0.02;
    return [(this.f(x + h, y, z) - this.f(x - h, y, z)) / (2 * h), (this.f(x, y + h, z) - this.f(x, y - h, z)) / (2 * h), (this.f(x, y, z + h) - this.f(x, y, z - h)) / (2 * h)];
  }
  /** First-order signed distance (exact for a sphere). Used only while searching for the pose. */
  rough(x: number, y: number, z: number): number {
    const h = 0.05, f = this.f(x, y, z);
    return (f - 1) / (hyp(this.f(x + h, y, z) - f, this.f(x, y + h, z) - f, this.f(x, y, z + h) - f) / h || 1e-9);
  }
  /** Nearest point on the scalp and signed distance (+ outside). */
  nearest(s: V3): { d: number; foot: V3 } {
    let q: V3 = [...s]; let g = this.grad(...q), m = hyp(...g) || 1e-9, e = (this.f(...q) - 1) / m;
    q = [q[0] - g[0] / m * e, q[1] - g[1] / m * e, q[2] - g[2] / m * e];
    const sign = e >= 0 ? 1 : -1;
    for (let i = 0; i < 30; i++) {
      g = this.grad(...q); m = hyp(...g) || 1e-9; const n: V3 = [g[0] / m, g[1] / m, g[2] / m];
      e = (this.f(...q) - 1) / m; const r: V3 = [s[0] - q[0], s[1] - q[1], s[2] - q[2]], rn = dot(r, n), k = 60 / (60 + Math.abs(rn));
      let mv = 0;
      for (let j = 0; j < 3; j++) { const t = k * (r[j]! - rn * n[j]!) - e * n[j]!; q[j]! += t; mv += t * t; }
      if (mv < 1e-6) break;
    }
    return { d: sign * hyp(s[0] - q[0], s[1] - q[1], s[2] - q[2]), foot: q };
  }
  /** Surface point in a direction from (0, 0, zc) (default the girth-plane centre). */
  ray(d: V3, zc = this.zg): V3 { let lo = 0, hi = 260; for (let i = 0; i < 46; i++) { const m = (lo + hi) / 2; if (this.f(d[0] * m, d[1] * m, zc + d[2] * m) < 1) lo = m; else hi = m; } return [d[0] * lo, d[1] * lo, zc + d[2] * lo]; }
  /** Lowest height that is still scalp or forehead at a given x: brow in front, ear top at the side, inion behind. */
  scalpEdge(x: number): number {
    if (x >= 25) return this.zg; if (x >= -35) return ASSUME.earTop;
    return Math.max(0, ASSUME.earTop * (1 - (-35 - x) / Math.max(1, this.a - ASSUME.rearInset - 35)));
  }
  onScalp(foot: V3) { return foot[2] >= this.scalpEdge(foot[0]) - 0.5; }
}

/** Perimeter of |x/a|^p + |y/b|^p = 1. */
export function perimeter(L: number, B: number, p: number): number {
  const a = L / 2, b = B / 2, n = 90; let s = 0, x0 = a, y0 = 0;
  for (let i = 1; i <= n; i++) { const t = (i / n) * Math.PI / 2, x = a * Math.cos(t) ** (2 / p), y = b * Math.sin(t) ** (2 / p); s += hyp(x - x0, y - y0); x0 = x; y0 = y; }
  return 4 * s;
}
export function exponentFor(L: number, B: number, C: number): number {
  const target = C - 2 * Math.PI * ASSUME.hairCompressed; let lo = 1.6, hi = 3.4;
  for (let i = 0; i < 30; i++) { const m = (lo + hi) / 2; if (perimeter(L, B, m) < target) lo = m; else hi = m; }
  return (lo + hi) / 2;
}
/** Curve cut from the scalp by the plane through three points, from the first to the third by way of the second. */
function planeCurve(h: Head, A: V3, M: V3, Z: V3, n = 72): V3[] {
  const c: V3 = [0, (A[1] + Z[1]) / 2, h.zg * 0.8];
  const u: V3 = [Z[0] - A[0], Z[1] - A[1], Z[2] - A[2]], v: V3 = [M[0] - A[0], M[1] - A[1], M[2] - A[2]];
  const nn = unit([u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]);
  // centre pushed into the plane
  const k = dot([c[0] - A[0], c[1] - A[1], c[2] - A[2]], nn), o: V3 = [c[0] - nn[0] * k, c[1] - nn[1] * k, c[2] - nn[2] * k];
  const rel = (p: V3): V3 => [p[0] - o[0], p[1] - o[1], p[2] - o[2]];
  const e1 = unit(rel(A)); let e2: V3 = [nn[1] * e1[2] - nn[2] * e1[1], nn[2] * e1[0] - nn[0] * e1[2], nn[0] * e1[1] - nn[1] * e1[0]];
  if (dot(rel(M), e2) < 0) e2 = [-e2[0], -e2[1], -e2[2]];
  let end = Math.atan2(dot(rel(Z), e2), dot(rel(Z), e1)); if (end < 0) end += 2 * Math.PI;
  const out: V3[] = [];
  for (let i = 0; i <= n; i++) {
    const t = (end * i) / n, d: V3 = [0, 1, 2].map((j) => Math.cos(t) * e1[j]! + Math.sin(t) * e2[j]!) as V3;
    let lo = 0, hi = 260; for (let q = 0; q < 20; q++) { const m = (lo + hi) / 2; if (h.f(o[0] + d[0] * m, o[1] + d[1] * m, o[2] + d[2] * m) < 1) lo = m; else hi = m; }
    out.push([o[0] + d[0] * lo, o[1] + d[1] * lo, o[2] + d[2] * lo]);
  }
  return out;
}
const curveLen = (c: V3[]) => { let s = 0; for (let i = 1; i < c.length; i++) s += hyp(c[i]![0] - c[i - 1]![0], c[i]![1] - c[i - 1]![1], c[i]![2] - c[i - 1]![2]); return s; };
function along(c: V3[], frac: number): V3 {
  const T = curveLen(c) * frac; let s = 0;
  for (let i = 1; i < c.length; i++) { const d = hyp(c[i]![0] - c[i - 1]![0], c[i]![1] - c[i - 1]![1], c[i]![2] - c[i - 1]![2]); if (s + d >= T) { const k = (T - s) / d; return [0, 1, 2].map((j) => c[i - 1]![j]! + k * (c[i]![j]! - c[i - 1]![j]!)) as V3; } s += d; }
  return c[c.length - 1]!;
}
export const SITES = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz", "Cz"] as const; // eight T1 sites, Oz for the interlock, Cz because the brief names it
/** 10-20 sites on a head, by the usual percentages of the measured arcs. */
const siteCache = new WeakMap<Head, ReturnType<typeof sites1020x>>();
export const sites1020 = (h: Head) => { let s = siteCache.get(h); if (!s) siteCache.set(h, (s = sites1020x(h))); return s; };
function sites1020x(h: Head) {
  const front = (z: number): V3 => h.ray([1, 0, 0], z), back = (z: number): V3 => h.ray([-1, 0, 0], z);
  const nasion = front(ASSUME.sellionHeightFrac * h.H), inion = back(0), vertex: V3 = [0, 0, h.H];
  const ear = (s: number): V3 => h.ray([0, s, 0], 0);
  const sag = planeCurve(h, nasion, vertex, inion), Fpz = along(sag, 0.1), Fz = along(sag, 0.3), Cz = along(sag, 0.5), Pz = along(sag, 0.7), Oz = along(sag, 0.9);
  const cor = planeCurve(h, ear(-1), Cz, ear(1)), T7 = along(cor, 0.1), T8 = along(cor, 0.9), C3 = along(cor, 0.3), C4 = along(cor, 0.7);
  const left = planeCurve(h, Fpz, T7, Oz), at = (f: number): V3 => along(left, f), mir = (p: V3): V3 => [p[0], -p[1], p[2]];
  const Fp1 = at(0.1), F7 = at(0.3), P7 = at(0.7);
  const F = planeCurve(h, F7, Fz, mir(F7)), P = planeCurve(h, P7, Pz, mir(P7));
  const F3 = along(F, 0.25), P3 = along(P, 0.25);
  return { pts: { Fp1, Fp2: mir(Fp1), F3, F4: mir(F3), C3, C4, P3, P4: mir(P3), Oz, Cz } as Record<(typeof SITES)[number], V3>, sagittal: curveLen(sag), coronal: curveLen(cor), nasion, inion, Fpz, zFpz: Fpz[2] };
}
/** Ear-to-ear arc over the crown with a tape lying on compressed hair. */
export const coronalArc = (B: number, H: number, L: number, p: number) => { const h = new Head(L, B, H, p); return curveLen(planeCurve(h, h.ray([0, -1, 0], 0), [0, 0, H], h.ray([0, 1, 0], 0))) + Math.PI * ASSUME.hairCompressed; };
function heightFromArc(g: Group): number { const p = exponentFor(g.L[0], g.B[0], g.C[0]); let lo = 100, hi = 170; for (let i = 0; i < 30; i++) { const m = (lo + hi) / 2; if (coronalArc(g.B[0], m, g.L[0], p) < g.arc!) lo = m; else hi = m; } return (lo + hi) / 2; }
export const heightOf = (g: Group): [number, number] => g.H ?? [heightFromArc(g), SD_H[g.sex]];

// ── shells ───────────────────────────────────────────────────────────────────
interface Node { s: V3; w: number } // point on the shell, area weight in cm²
export interface Shell { id: string; label: string; nodes: Node[]; sockets: { id: number; s: V3 }[]; level: (s: V3) => number; /** mm above the shell's edge (negative: below it, nothing there). */ over: (s: V3) => number; front: V3; rear: V3; pitch: [number, number]; areaCm2: number }

export const SURFACE_FILE = join(HERE, "../cad/skeleton/surface.json");
const surfJson = JSON.parse(readFileSync(SURFACE_FILE, "utf8"));
const grid = JSON.parse(readFileSync(join(HERE, "../../np_helmet_surface.json"), "utf8"));
const smap = JSON.parse(readFileSync(join(HERE, "../../np_socket_map_v1.json"), "utf8"));
/** A star-shaped inner face: radius from `centre` by direction (z up), and the elevation of its edge by azimuth (degrees). */
interface Base { centre: V3; radius: (d: V3) => number; edge: (az: number) => number; socketDirs: V3[] }
const azEl = (d: V3): [number, number] => [Math.atan2(d[1], d[0]) / RAD, Math.asin(Math.max(-1, Math.min(1, d[2]))) / RAD];
/** Look-up of a left-right symmetric radius, every 2 degrees from elevation -60. */
function tabulate(r: (az: number, el: number) => number): (d: V3) => number {
  const T = Array.from({ length: 76 }, (_, i) => Array.from({ length: 91 }, (_, j) => r(j * 2, -60 + i * 2)));
  return (d) => { const [az, el] = azEl(d), e = Math.max(0, (el + 60) / 2), a = Math.abs(az) / 2, i = Math.min(74, Math.floor(e)), j = Math.min(89, Math.floor(a)), u = e - i, v = a - j;
    return T[i]![j]! * (1 - u) * (1 - v) + T[i + 1]![j]! * u * (1 - v) + T[i]![j + 1]! * (1 - u) * v + T[i + 1]![j + 1]! * u * v; };
}
let _fit: Base | null = null, _grid: Base | null = null;
/** The inner face fitted to the scan in program plan G1. */
export function fittedBase(): Base {
  if (_fit) return _fit;
  const h = loadSurface("symmetric"), c = h.f.centre;
  return (_fit = {
    centre: [c[0], 0, -c[2]], radius: tabulate((az, el) => h.radius(dirOf(az, el))), edge: (az) => (h.edgeElevation(az) + h.edgeElevation(-az)) / 2,
    socketDirs: smap.sockets.map((k: any) => { const d = h.locate(toBody(surfJson.frame.mapToBody, [k.xMm, k.yMm, k.zMm]) as V3, 0).dir; return [d[0], d[1], -d[2]] as V3; }),
  });
}
/** The 5-degree grid behind the present socket map, smoothed (9 degrees). For comparison only: it mixes the inner and outer skins. */
export function gridBase(): Base {
  if (_grid) return _grid;
  const cells: { d: V3; r: number; w: number }[] = [];
  for (const [k, c] of Object.entries<any>(grid.radiusMm)) { const [az, el] = k.split(",").map(Number) as [number, number], ce = Math.cos(el * RAD); for (const m of [1, -1]) cells.push({ d: [ce * Math.cos(az * RAD), m * ce * Math.sin(az * RAD), Math.sin(el * RAD)], r: c.r, w: (c.measured ? 1 : 0.05) * Math.max(ce, 0.02) }); }
  const K = 1 / (9 * RAD) ** 2;
  return (_grid = { centre: [0, 0, 0], edge: () => 0, socketDirs: smap.sockets.map((k: any) => unit([k.xMm, k.yMm, -k.zMm])),
    radius: tabulate((a, e) => { if (e < -10) e = -10; const ce = Math.cos(e * RAD), d: V3 = [ce * Math.cos(a * RAD), ce * Math.sin(a * RAD), Math.sin(e * RAD)]; let s = 0, W = 0; for (const c of cells) { const g = c.w * Math.exp(-(1 - dot(c.d, d)) * K); s += g * c.r; W += g; } return s / W; }) });
}
/** The fitted surface turned end for end: the scan cannot prove which end is the front (surface-report.md section 2.4). */
export function flippedBase(b: Base = fittedBase()): Base {
  return { centre: [-b.centre[0], 0, b.centre[2]], edge: (az) => b.edge(180 - az), radius: (d) => b.radius([-d[0], d[1], d[2]]), socketDirs: b.socketDirs };
}
/** Area-weighted nodes on the right half (y > 0) of a star-shaped surface r(d) about `o`; weights already doubled for the left half. */
function nodesOf(r: (d: V3) => number, o: V3, keep: (s: V3) => boolean, n = 420): Node[] {
  const out: Node[] = [], P = (d: V3): V3 => { const R = r(d); return [o[0] + d[0] * R, o[1] + d[1] * R, o[2] + d[2] * R]; };
  for (let i = 0; i < n; i++) {
    const z = 1 - ((i + 0.5) / n) * 1.6, ph = i * 2.399963229728653, c = Math.sqrt(1 - z * z), d: V3 = [c * Math.cos(ph), c * Math.sin(ph), z];
    if (d[1] <= 0) continue; const s = P(d); if (!keep(s)) continue;
    const e1 = unit([-d[1], d[0], 0]), e2: V3 = [d[1] * e1[2] - d[2] * e1[1], d[2] * e1[0] - d[0] * e1[2], d[0] * e1[1] - d[1] * e1[0]], h = 0.02;
    const q = (e: V3, k: number): V3 => P(unit([d[0] + e[0] * k, d[1] + e[1] * k, d[2] + e[2] * k]));
    const A = q(e1, h), A0 = q(e1, -h), Bq = q(e2, h), B0 = q(e2, -h), u: V3 = [A[0] - A0[0], A[1] - A0[1], A[2] - A0[2]], v: V3 = [Bq[0] - B0[0], Bq[1] - B0[1], Bq[2] - B0[2]];
    const J = hyp(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]) / (4 * h * h);
    out.push({ s, w: (2 * J * ((2 * Math.PI * 1.6) / n)) / 100 });
  }
  return out;
}
/** A shell scaled in length, breadth and height. The edge scales with it. */
export function scaledShell(id: string, label: string, kx: number, ky: number, kz: number, base: Base = fittedBase()): Shell {
  const o: V3 = [base.centre[0] * kx, 0, base.centre[2] * kz];
  const back = (d: V3): [V3, number] => { const u: V3 = [d[0] / kx, d[1] / ky, d[2] / kz], m = hyp(...u); return [[u[0] / m, u[1] / m, u[2] / m], m]; };
  const r = (d: V3): number => { const [u, m] = back(d); return base.radius(u) / m; };
  const rel = (s: V3): V3 => [s[0] - o[0], s[1], s[2] - o[2]];
  const inside = (s: V3) => { const [az, el] = azEl(back(unit(rel(s)))[0]); return el >= base.edge(az); };
  const from = (u: V3): V3 => { const R = base.radius(u); return [o[0] + u[0] * R * kx, u[1] * R * ky, o[2] + u[2] * R * kz]; };
  const at = (az: number): V3 => { const e = base.edge(az), ce = Math.cos(e * RAD); return from([ce * Math.cos(az * RAD), ce * Math.sin(az * RAD), Math.sin(e * RAD)]); };
  const nodes = nodesOf(r, o, inside), sockets = base.socketDirs.map((d, i) => ({ id: i + 1, s: from(d) })).filter((k) => inside(k.s));
  return { id, label, nodes, sockets, level: (s) => { const q = rel(s), m = hyp(...q) || 1e-9; return m / r([q[0] / m, q[1] / m, q[2] / m]); }, over: (s) => { const q = rel(s), [az, el] = azEl(back(unit(q))[0]); return (el - base.edge(az)) * RAD * hyp(...q); }, front: at(0), rear: at(180), pitch: [-10, 20], areaCm2: nodes.reduce((a, n) => a + n.w, 0) };
}
/** A shell with the shape of one given head plus an even clearance, its edge along that head's brow, ear-top and inion line. */
export function headShell(id: string, label: string, h0: Head, clear: number): Shell {
  const h = h0.grown(clear), o: V3 = [0, 0, h0.zg];
  const r = (d: V3) => { const p = h.ray(d, o[2]); return hyp(p[0], p[1], p[2] - o[2]); };
  const nodes = nodesOf(r, o, (s) => s[2] >= h0.scalpEdge(s[0] * h0.a / h.a));
  return { id, label, nodes, sockets: [], level: (s) => h.f(...s), over: (s) => s[2] - h0.scalpEdge(s[0] * h0.a / h.a), front: h.ray([1, 0, 0], h0.zg), rear: h.ray([-1, 0, 0], 2), pitch: [-10, 12], areaCm2: nodes.reduce((a, n) => a + n.w, 0) };
}

// ── seating ──────────────────────────────────────────────────────────────────
export interface Pose { pitch: number; tx: number; tz: number }
const toHead = (s: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD), X = s[0] - q.tx, Z = s[2] - q.tz; return [c * X - n * Z, s[1], n * X + c * Z]; };
const toShell = (h: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD); return [c * h[0] + n * h[2] + q.tx, h[1], -n * h[0] + c * h[2] + q.tz]; };
/** Highest tz (head furthest into the shell) with no contact. The node that last touched is tried first. */
function touch(sh: Shell, hair: Head, pitch: number, tx: number): number {
  const c = Math.cos(pitch * RAD), n = Math.sin(pitch * RAD), N = sh.nodes; let hot = 0;
  const hit = (s: V3, tz: number) => { const X = s[0] - tx, Z = s[2] - tz; return hair.f(c * X - n * Z, s[1], n * X + c * Z) < 1; };
  const clear = (tz: number) => { if (hit(N[hot]!.s, tz)) return false; for (let i = 0; i < N.length; i++) if (hit(N[i]!.s, tz)) { hot = i; return false; } return true; };
  let lo = -70, hi = 60; for (let i = 0; i < 11; i++) { const m = (lo + hi) / 2; if (clear(m)) lo = m; else hi = m; } return lo;
}
/** tz at which the shell's front edge is level with the brow (glabella). */
const browLimit = (sh: Shell, h: Head, pitch: number, tx: number) => { const c = Math.cos(pitch * RAD), n = Math.sin(pitch * RAD); return sh.front[2] - (h.zg - n * (sh.front[0] - tx)) / c; };
const EEG9 = SITES.slice(0, 9);
export interface SeatOptions { hair?: number; pitch?: [number, number]; tzOffset?: number; txOffset?: number; noBrow?: boolean }
/**
 * Two best cases, both with the shell's front edge no lower than the brow: `tiles` has the smallest mean gap among poses that cover Fpz to Oz; `eeg` puts the most of the
 * nine sites within pod travel, then has the smallest shortfall. `reach` is the most the shell comes down past Fpz and Oz in any pose.
 */
export function seat(sh: Shell, h: Head, opt: SeatOptions = {}): { tiles: Pose; eeg: Pose; reach: number } {
  const hair = h.grown(opt.hair ?? ASSUME.hairCompressed), pr = opt.pitch ?? sh.pitch, { pts, zFpz } = sites1020(h), x0 = (sh.front[0] + sh.rear[0]) / 2;
  type B = Pose & { v: number }; let T: B = { pitch: 0, tx: x0, tz: -70, v: 1e9 }, E: B = { ...T }, R: B = { ...T }; const seen = new Set<string>();
  const tryPose = (pitch: number, tx: number) => {
    if (pitch < pr[0] - 1e-9 || pitch > pr[1] + 1e-9) return; const key = pitch.toFixed(2) + "," + tx.toFixed(2); if (seen.has(key)) return; seen.add(key);
    const top: Pose = { pitch, tx, tz: touch(sh, hair, pitch, tx) }, reach = Math.min(zFpz - toHead(sh.front, top)[2], pts.Oz[2] - toHead(sh.rear, top)[2]);
    if (-reach < R.v) R = { ...top, v: -reach };
    const q: Pose = { pitch, tx, tz: opt.noBrow ? top.tz : Math.min(top.tz, browLimit(sh, h, pitch, tx)) };
    let s = 0, W = 0; for (const n of sh.nodes) { s += n.w * h.rough(...toHead(n.s, q)); W += n.w; }
    const cover = Math.min(zFpz - toHead(sh.front, q)[2], pts.Oz[2] - toHead(sh.rear, q)[2]), v = s / W + (cover < POD_R ? 1000 + POD_R - cover : 0); if (v < T.v) T = { ...q, v };
    if (reach < -5) return;
    for (const drop of [0, 5, 10]) { const k = { ...q, tz: q.tz - drop }; let v = 0; for (const n of EEG9) { const o = outward(sh, h, pts[n], k), d = o.over < 0 ? 40 : o.d; v += (d > LIMITS.podTravel ? 100 + d - LIMITS.podTravel : 0) + d / 100; } if (v < E.v) E = { ...k, v }; }
  };
  for (let p = pr[0]; p <= pr[1] + 1e-9; p += 5) for (const x of [-14, -7, 0, 7, 14]) tryPose(p, x0 + x);
  for (const k of [0.5, 0.25, 0.125]) for (const get of [() => R, () => T, () => E]) { const o = get(); if (o.v >= 1e9) continue; for (const [dp, dx] of [[1, 0], [-1, 0], [0, 1], [0, -1]] as const) tryPose(o.pitch + dp * k * 5, o.tx + dx * k * 7); }
  if (E.v === 1e9) E = T;
  const mv = (b: B): Pose => ({ pitch: b.pitch, tx: b.tx + (opt.txOffset ?? 0), tz: b.tz + (opt.tzOffset ?? 0) });
  return { tiles: mv(T), eeg: mv(E), reach: -R.v };
}

export const THRESH = [5, 8, 10, 12, 15, 20, 25, 30];
export interface Fit {
  /** How far past Fpz (front edge) and Oz (rear edge), whichever is worse, the shell comes down before it touches. Negative: it stops short. */
  reach: number; pitch: number; tx: number; tz: number; frontHang: number;
  /** In the `eeg` seating; everything else is in the `tiles` seating. */
  siteGap: number[]; siteOver: number[]; /** Sites in pod travel with the shell where the tiles sit closest. */ sitesAtTiles: number; gapFront: number; gapRear: number; gapSide: number; gapCrown: number; region: number[];
  scalpArea: number; meanGap: number; within: number[]; sock: number[]; sockOn: number;
}
/** Distance from a head point outward along the scalp normal to the shell, and how far above the shell's edge it lands. */
function outward(sh: Shell, h: Head, p: V3, q: Pose): { d: number; over: number } {
  const n = unit(h.grad(...p)); let lo = -15, hi = 95; const at = (t: number) => toShell([p[0] + n[0] * t, p[1] + n[1] * t, p[2] + n[2] * t], q);
  for (let i = 0; i < 14; i++) { const m = (lo + hi) / 2; if (sh.level(at(m)) < 1) lo = m; else hi = m; }
  return { d: lo, over: sh.over(at(lo)) };
}
export function evaluate(sh: Shell, h: Head, opt: SeatOptions = {}): Fit {
  const { tiles: q, eeg, reach } = seat(sh, h, opt), st = sites1020(h);
  const sg = SITES.map((s) => outward(sh, h, st.pts[s], eeg)), sitesAtTiles = EEG9.filter((s) => { const g = outward(sh, h, st.pts[s], q); return g.over >= 0 && g.d <= LIMITS.podTravel; }).length;
  let A = 0, G = 0; const w = THRESH.map(() => 0), rg = [0, 0, 0, 0], ra = [0, 0, 0, 0];
  for (const n of sh.nodes) { const r = h.nearest(toHead(n.s, q)); if (!h.onScalp(r.foot)) continue; A += n.w; G += n.w * r.d; const k = r.foot[2] > h.zg + 0.75 * h.c ? 1 : r.foot[0] > 0.45 * h.a ? 0 : r.foot[0] < -0.45 * h.a ? 3 : 2; rg[k]! += n.w * r.d; ra[k]! += n.w; THRESH.forEach((t, i) => { if (r.d <= t) w[i]! += n.w; }); }
  const so = THRESH.map(() => 0); let on = 0;
  for (const { s } of sh.sockets) { const r = h.nearest(toHead(s, q)); if (!h.onScalp(r.foot)) continue; on++; THRESH.forEach((t, i) => { if (r.d <= t) so[i]!++; }); }
  const o = (p: V3) => outward(sh, h, p, q).d, eps = 0.5;
  return {
    reach, ...q, frontHang: h.zg - toHead(sh.front, q)[2], siteGap: sg.map((x) => x.d), siteOver: sg.map((x) => x.over), sitesAtTiles, region: rg.map((g, i) => (ra[i] ? g / ra[i]! : NaN)),
    gapFront: o(st.Fpz), gapRear: o([-h.a, 0, h.zg + eps]), gapSide: o([0, h.b, h.zg + eps]), gapCrown: o([0, 0, h.H]),
    scalpArea: A, meanGap: G / Math.max(A, 1e-9), within: w, sock: so, sockOn: on,
  };
}

// ── checks of the model against known answers ────────────────────────────────
export function validate() {
  const out: { check: string; expected: number; got: number; note: string }[] = [];
  // 1. Sphere of 80 mm touching the top of a 100 mm sphere: gap at polar angle t is sqrt(R² + d² - 2Rd cos t) - r, d = 20.
  const sph = new Head(160, 160, 80 / (1 - ASSUME.girthHeightFrac), 2); sph.q = 2;
  for (const t of [0, 30, 60]) { const s: V3 = [100 * Math.sin(t * RAD), 0, 100 * Math.cos(t * RAD)], g = sph.nearest([s[0], 0, s[2] - 20 + sph.zg]).d; out.push({ check: `sphere in sphere, ${t} deg from the contact`, expected: Math.sqrt(100 ** 2 + 400 - 4000 * Math.cos(t * RAD)) - 80, got: g, note: "exact formula" }); }
  // 2. Nearest-point routine against brute force on a typical head.
  const h = new Head(199.5, 154.3, 131.1, 2.2), s: V3 = [90, 60, 110]; let m = 1e9;
  for (let i = 0; i < 700; i++) for (let j = 0; j < 350; j++) { const a = (i / 700) * 2 * Math.PI, e = (j / 350) * Math.PI / 2, p = h.ray0(a, e); m = Math.min(m, hyp(p[0] - s[0], p[1] - s[1], p[2] - s[2])); }
  out.push({ check: "nearest-point routine on a head", expected: m, got: h.nearest(s).d, note: "brute force" });
  // 3. Ear-to-ear arc: US civilian survey arc, with length, breadth and circumference from the same survey and the height from ANSUR II.
  for (const [g, H] of [[GROUPS[2]!, 131.1], [GROUPS[3]!, 126.5]] as const) out.push({ check: `ear-to-ear arc, ${g.id}`, expected: g.arc!, got: coronalArc(g.B[0], H, g.L[0], exponentFor(g.L[0], g.B[0], g.C[0])), note: "measured with a tape, NIOSH survey" });
  // 4. Korean men 2004: glabella-inion arc 305.7 and ear-vertex-ear arc 395.0 from L 192.0, B 161.0, C 575.4, H 139.6.
  const kp = exponentFor(192, 161, 575.4), k = new Head(192, 161, 139.6, kp), gl = k.ray([1, 0, 0], k.zg), inn = k.ray([-1, 0, 0], 0);
  out.push({ check: "glabella-inion arc, Korean men 2004", expected: 305.7, got: curveLen(planeCurve(k, gl, [0, 0, k.H], inn)) + (Math.PI / 2) * 2 * ASSUME.hairCompressed, note: "published mean" });
  out.push({ check: "the same, but to the rearmost point of the head", expected: 305.7, got: curveLen(Array.from({ length: 401 }, (_, i) => k.ray([Math.cos((Math.PI * i) / 400), 0, Math.sin((Math.PI * i) / 400)], k.zg))) + Math.PI * ASSUME.hairCompressed, note: "if the survey ended there" });
  // 5. Korean scans: ear-to-ear arc from the same survey's own height.
  for (const [g, arc] of [[GROUPS[6]!, 376.9], [GROUPS[7]!, 367.4]] as const) out.push({ check: `ear-to-ear arc, ${g.id}`, expected: arc, got: coronalArc(g.B[0], g.H![0], g.L[0], exponentFor(g.L[0], g.B[0], g.C[0])), note: "published mean" });
  return out;
}
declare module "./headfit" { interface Head { ray0(a: number, e: number): V3 } }
(Head.prototype as any).ray0 = function (a: number, e: number): V3 { // closed form above the girth plane, for brute force
  const cx = Math.cos(a), cy = Math.sin(a), k = (Math.abs(cx) ** this.p + Math.abs(cy) ** this.p) ** (-1 / this.p), ce = Math.cos(e), se = Math.sin(e), m = (ce ** this.q + se ** this.q) ** (-1 / this.q);
  return [this.a * cx * k * ce * m, this.b * cy * k * ce * m, this.zg + this.c * se * m];
};

// ── people ───────────────────────────────────────────────────────────────────
const PRIMES = [2, 3, 5, 7];
const halton = (i: number, b: number) => { let f = 1, r = 0; for (; i > 0; i = Math.floor(i / b)) { f /= b; r += f * (i % b); } return r; };
/** Inverse normal (Acklam's rational approximation, |error| < 1.2e-9 relative). */
function probit(p: number): number {
  const a = [-39.69683028665376, 220.9460984245205, -275.9285104469687, 138.357751867269, -30.66479806614716, 2.506628277459239], b = [-54.47609879822406, 161.5858368580409, -155.6989798598866, 66.80131188771972, -13.28068155288572], c = [-0.007784894002430293, -0.3223964580411365, -2.400758277161838, -2.549732539343734, 4.374664141464968, 2.938163982698783], d = [0.007784695709041462, 0.3224671290700398, 2.445134137142996, 3.754408661907416];
  if (p > 0.97575) return -probit(1 - p);
  if (p < 0.02425) { const q = Math.sqrt(-2 * Math.log(p)); return (((((c[0]! * q + c[1]!) * q + c[2]!) * q + c[3]!) * q + c[4]!) * q + c[5]!) / ((((d[0]! * q + d[1]!) * q + d[2]!) * q + d[3]!) * q + 1); }
  const q = p - 0.5, r = q * q; return ((((((a[0]! * r + a[1]!) * r + a[2]!) * r + a[3]!) * r + a[4]!) * r + a[5]!) * q) / (((((b[0]! * r + b[1]!) * r + b[2]!) * r + b[3]!) * r + b[4]!) * r + 1);
}
export interface Person { L: number; B: number; H: number; C: number; p: number }
/** n people from a group: normal length, breadth, height and circumference. Circumference follows length and breadth; what is left of its SD is free. */
export function people(g: Group, n: number): Person[] {
  const H = heightOf(g), r = ASSUME.rhoLB, rh = ASSUME.rhoH, p0 = exponentFor(g.L[0], g.B[0], g.C[0]);
  const kL = (perimeter(g.L[0] + 1, g.B[0], p0) - perimeter(g.L[0] - 1, g.B[0], p0)) / 2, kB = (perimeter(g.L[0], g.B[0] + 1, p0) - perimeter(g.L[0], g.B[0] - 1, p0)) / 2;
  const vLB = (kL * g.L[1]) ** 2 + (kB * g.B[1]) ** 2 + 2 * r * kL * kB * g.L[1] * g.B[1], res = Math.sqrt(Math.max(4, g.C[1] ** 2 - vLB));
  // Cholesky of the correlation matrix (L, B, H)
  const b2 = Math.sqrt(1 - r * r), h2 = (rh - rh * r) / b2, h3 = Math.sqrt(1 - rh * rh - h2 * h2);
  return Array.from({ length: n }, (_, i) => {
    const z = PRIMES.map((b) => probit(halton(i + 21, b))) as [number, number, number, number];
    const zB = r * z[0] + b2 * z[1], zH = rh * z[0] + h2 * z[1] + h3 * z[2], L = g.L[0] + g.L[1] * z[0], B = g.B[0] + g.B[1] * zB;
    const C = g.C[0] + kL * (L - g.L[0]) + kB * (B - g.B[0]) + res * z[3];
    return { L, B, H: H[0] + H[1] * zH + dH, C, p: exponentFor(L, B, C) };
  });
}
let dH = 0; // sensitivity only: shift of every head height

// ── the four tests ───────────────────────────────────────────────────────────
export const TESTS = ["T1 goes in", "T2a T1, in the stated 52-62 cm, front-back slack taken up", "T2b T2a and side slack taken up", "T3 all nine EEG sites in pod travel", "T4 three quarters of the tile face within 12 mm"] as const;
interface Row { t: boolean[]; sites: number; sitesT: number; area: number; within: number[]; mean: number; region: number[]; gaps: number[]; siteGap: number[]; sockOn: number; sock: number[] }
const POD_R = 5.7; // smallest candidate pod, 11.4 mm across (NP-HW-EEGNET-001 section 1.4)
export function test(sh: Shell, q: Person, opt: SeatOptions = {}): Row {
  const h = new Head(q.L, q.B, q.H, q.p), f = evaluate(sh, h, opt);
  const t1 = f.reach >= POD_R, dialR = LIMITS.dialRange / (2 * Math.PI);
  const size = q.C >= LIMITS.sizeLo && q.C <= LIMITS.sizeHi, slack = f.gapFront + f.gapRear <= LIMITS.bridgeRange + dialR, side = f.gapSide <= dialR;
  const ok = EEG9.map((_, i) => f.siteOver[i]! >= 0 && f.siteGap[i]! <= LIMITS.podTravel), sites = ok.filter(Boolean).length;
  const share12 = f.within[3]! / Math.max(1e-9, f.scalpArea);
  return { t: [t1, t1 && size && slack, t1 && size && slack && side, t1 && sites === 9, t1 && share12 >= 0.75], sites, sitesT: f.sitesAtTiles, area: f.scalpArea, within: f.within, mean: f.meanGap, region: f.region, gaps: [f.gapFront, f.gapRear, f.gapSide, f.gapCrown], siteGap: EEG9.map((_, i) => (f.siteOver[i]! < 0 ? 99 : f.siteGap[i]!)), sockOn: f.sockOn, sock: f.sock };
}
const q50 = (v: number[], p = 0.5) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.round(p * (s.length - 1))]! : NaN; };
const avg = (v: number[]) => { const s = v.filter(Number.isFinite); return s.reduce((a, b) => a + b, 0) / Math.max(1, s.length); };
const r1 = (x: number) => Math.round(x * 10) / 10;
export interface Summary { n: number; pass: number[]; sitesMean: number; sitesMeanAtTiles: number; siteReach: number[]; /** % who go in and reach the eight T1 sites, Oz left out. */ eightWithoutOz: number; siteGapMedian: number[]; meanGap: number; region: number[]; slackFrontRear: number; /** % of those who go in with front plus rear gap within the stated range, then 5, 10 and 15 mm more. */ slackShare: number[]; gapSide: number; scalpAreaCm2: number; withinCm2: number[]; socketsOnScalp: number; socketsWithin12: number }
export function summarise(rows: Row[]): Summary {
  const inn = rows.filter((r) => r.t[0]);
  return {
    n: rows.length, pass: TESTS.map((_, k) => r1((100 * rows.filter((r) => r.t[k]).length) / rows.length)), sitesMean: r1(avg(inn.map((r) => r.sites))), sitesMeanAtTiles: r1(avg(inn.map((r) => r.sitesT))),
    siteReach: EEG9.map((_, i) => r1((100 * rows.filter((r) => r.t[0] && r.siteGap[i]! <= LIMITS.podTravel).length) / rows.length)), eightWithoutOz: r1((100 * rows.filter((r) => r.t[0] && r.siteGap.slice(0, 8).every((d) => d <= LIMITS.podTravel)).length) / rows.length), siteGapMedian: EEG9.map((_, i) => r1(q50(inn.map((r) => r.siteGap[i]!)))),
    meanGap: r1(avg(inn.map((r) => r.mean))), region: [0, 1, 2, 3].map((k) => r1(avg(inn.map((r) => r.region[k]!)))), slackShare: [0, 5, 10, 15].map((x) => r1((100 * inn.filter((r) => r.gaps[0]! + r.gaps[1]! <= LIMITS.bridgeRange + LIMITS.dialRange / (2 * Math.PI) + x).length) / Math.max(1, inn.length))), slackFrontRear: r1(avg(inn.map((r) => r.gaps[0]! + r.gaps[1]!))), gapSide: r1(avg(inn.map((r) => r.gaps[2]!))),
    scalpAreaCm2: Math.round(avg(inn.map((r) => r.area))), withinCm2: THRESH.map((_, i) => Math.round(avg(inn.map((r) => r.within[i]!)))), socketsOnScalp: r1(avg(inn.map((r) => r.sockOn))), socketsWithin12: r1(avg(inn.map((r) => r.sock[3]!))),
  };
}

// ── the study ────────────────────────────────────────────────────────────────
const MAIN = GROUPS.filter((g) => g.main), N_SHELL = 120, N_SENS = 40;
/** Quantile of each dimension over the six main groups, each group counted equally. */
export function pooledHead(Q: number, n = 400): Person { const all = MAIN.flatMap((g) => people(g, n)); const at = (k: keyof Person) => q50(all.map((x) => x[k]), Q); return { L: at("L"), B: at("B"), H: at("H"), C: at("C"), p: at("p") }; }
/** One-size and two-size shells built around a head: length, breadth and height at quantile Q, plan squareness at its 80th percentile, room for compressed hair. */
const around = (id: string, label: string, Q: number, QL = Q) => { const q = pooledHead(Q), p = pooledHead(0.8).p; return headShell(id, label, new Head(pooledHead(QL).L, q.B, q.H, p), ASSUME.hairCompressed); };
export const SHELLS: { id: string; label: string; make: () => Shell }[] = [
  { id: "present", label: "Present inner face", make: () => scaledShell("present", "", 1, 1, 1) },
  { id: "u96", label: "4 % smaller all round", make: () => scaledShell("u96", "", 0.96, 0.96, 0.96) },
  { id: "u104", label: "4 % larger all round", make: () => scaledShell("u104", "", 1.04, 1.04, 1.04) },
  { id: "u108", label: "8 % larger all round", make: () => scaledShell("u108", "", 1.08, 1.08, 1.08) },
  { id: "L104", label: "4 % longer only", make: () => scaledShell("L104", "", 1.04, 1, 1) },
  { id: "B92", label: "8 % narrower only", make: () => scaledShell("B92", "", 1, 0.92, 1) },
  { id: "H94", label: "6 % lower only", make: () => scaledShell("H94", "", 1, 1, 0.94) },
  { id: "L104B94", label: "4 % longer, 6 % narrower", make: () => scaledShell("L104B94", "", 1.04, 0.94, 1) },
  { id: "L104B94old", label: "The same, if the earlier scan has the true size", make: () => scaledShell("L104B94old", "", (1.04 * 272) / 285, (0.94 * 234) / 229, 1) },
  { id: "L104B94pub", label: "The same, if the published size is true", make: () => scaledShell("L104B94pub", "", (1.04 * 273) / 285, (0.94 * 226) / 229, 1) },
  { id: "one97", label: "Head-shaped, one size, around the 97th percentile", make: () => around("one97", "", 0.97) },
  { id: "one99", label: "Head-shaped, one size, 99th percentile length, 97th breadth and height", make: () => around("one99", "", 0.97, 0.99) },
  { id: "one90", label: "Head-shaped, one size, around the 90th percentile", make: () => around("one90", "", 0.9) },
  { id: "small60", label: "Head-shaped small, around the 60th percentile", make: () => around("small60", "", 0.6) },
  { id: "flip", label: "Present inner face, front and back swapped", make: () => ({ ...scaledShell("flip", "", 1, 1, 1, flippedBase()), pitch: [5, 35] }) },
  { id: "grid", label: "Old 5-degree grid (first look), comparison only", make: () => scaledShell("grid", "", 1, 1, 1, gridBase()) },
];
const makeShell = (id: string) => SHELLS.find((s) => s.id === id)!.make();
interface Sens { id: string; label: string; set?: () => void; opt?: SeatOptions; k?: [number, number, number] }
export const SENS: Sens[] = [
  { id: "base", label: "Base case" },
  { id: "k98", label: "Scan 2 % too large (shell really smaller)", k: [0.98, 0.98, 0.98] }, { id: "k102", label: "Scan 2 % too small (shell really larger)", k: [1.02, 1.02, 1.02] },
  { id: "old", label: "Shell as the earlier scan measured it (272 x 234 outside)", k: [272 / 285, 234 / 229, 1] }, { id: "pub", label: "Shell at the published size (273 x 226 outside)", k: [273 / 285, 226 / 229, 1] },
  { id: "k96", label: "Scan 4 % too large (shell really smaller)", k: [0.96, 0.96, 0.96] }, { id: "k104", label: "Scan 4 % too small (shell really larger)", k: [1.04, 1.04, 1.04] },
  { id: "hair3", label: "3 mm of hair or liner instead of 1.3", opt: { hair: 3 } }, { id: "hair5", label: "5 mm", opt: { hair: 5 } }, { id: "hair10", label: "10 mm (thick hair, braids or a pad)", opt: { hair: 10 } },
  { id: "H-", label: "Every head 6 mm lower", set: () => { dH = -6; } }, { id: "H+", label: "Every head 6 mm taller", set: () => { dH = 6; } },
  { id: "zg-", label: "Widest plane lower on the head (0.24)", set: () => { ASSUME.girthHeightFrac = 0.24; } }, { id: "zg+", label: "Widest plane higher (0.34)", set: () => { ASSUME.girthHeightFrac = 0.34; } },
  { id: "dome", label: "Squarer crown (exponent 2.3)", set: () => { ASSUME.domeExponent = 2.3; } },
  { id: "rho0", label: "No correlation between dimensions", set: () => { ASSUME.rhoLB = 0; ASSUME.rhoH = 0; } }, { id: "rho5", label: "Correlation 0.5 between dimensions", set: () => { ASSUME.rhoLB = 0.5; ASSUME.rhoH = 0.5; } },
  { id: "low10", label: "Head seated 10 mm lower", opt: { tzOffset: -10 } }, { id: "fwd5", label: "Head seated 5 mm forward of best", opt: { txOffset: 5, tzOffset: -3 } },
  { id: "noBrow", label: "Front edge allowed below the brow", opt: { noBrow: true } },
  { id: "tilt0", label: "No tilt allowed", opt: { pitch: [0, 0] } }, { id: "tilt10", label: "Tilt fixed at 10 degrees, front up", opt: { pitch: [10, 10] } },
];
type Job = { kind: "pop"; shell: string; group: string; n: number } | { kind: "sens"; id: string; group: string; n: number } | { kind: "head"; shell: string; head: string };
export const NAMED: Record<string, () => Person> = Object.fromEntries(([["small: US Army women, 5th percentile", "US Army women", -1.645], ["small: Chinese women, 5th percentile", "Chinese women", -1.645], ["median: US Army women", "US Army women", 0], ["median: US Army men", "US Army men", 0], ["median: Chinese men", "Chinese men", 0], ["large: US Army men, 90th percentile", "US Army men", 1.282], ["large: US Army men, 95th percentile", "US Army men", 1.645]] as [string, string, number][]).map(([k, g, z]) => [k, () => { const G = GROUPS.find((x) => x.id === g)!, v = (m: [number, number]) => m[0] + z * m[1], L = v(G.L), B = v(G.B), C = v(G.C); return { L, B, H: v(heightOf(G)), C, p: exponentFor(L, B, C) }; }]));
const cache = new Map<string, Shell>();
function runJob(j: Job): any {
  const keep = { ...ASSUME }; const shell = (id: string) => { if (!cache.has(id)) cache.set(id, makeShell(id)); return cache.get(id)!; };
  if (j.kind === "pop") return people(GROUPS.find((g) => g.id === j.group)!, j.n).map((q) => test(shell(j.shell), q));
  if (j.kind === "sens") {
    const s = SENS.find((x) => x.id === j.id)!; s.set?.();
    const k = s.k ?? [1, 1, 1], key = "s" + k.join(); if (!cache.has(key)) cache.set(key, scaledShell(key, "", ...k));
    const out = people(GROUPS.find((g) => g.id === j.group)!, j.n).map((q) => test(cache.get(key)!, q, s.opt)); Object.assign(ASSUME, keep); dH = 0; return out;
  }
  const sh = shell(j.shell), q = NAMED[j.head]!(), h = new Head(q.L, q.B, q.H, q.p), f = evaluate(sh, h), pose: Pose = { pitch: f.pitch, tx: f.tx, tz: f.tz }, r = test(sh, q);
  return { shell: j.shell, head: j.head, dims: Object.fromEntries(Object.entries(q).map(([a, b]) => [a, r1(b)])), goesIn: r.t[0], pitchDeg: r1(f.pitch), eegSitesInReach: r.sites, eegSitesInReachTileSeating: r.sitesT, siteGapMm: Object.fromEntries(EEG9.map((s, i) => [s, r1(r.siteGap[i]!)])), czGapMm: r1(f.siteGap[9]!), regionGapMm: { front: r1(f.region[0]!), crown: r1(f.region[1]!), side: r1(f.region[2]!), rear: r1(f.region[3]!) },
    sockets: sh.sockets.map(({ id, s }) => { const m = h.nearest(toHead(s, pose)); return { id, gapMm: r1(m.d), onScalp: h.onScalp(m.foot) }; }) };
}
if (!isMainThread) { parentPort!.on("message", (m: { i: number; j: Job }) => parentPort!.postMessage({ i: m.i, r: runJob(m.j) })); }

async function runAll(jobs: Job[], workers = 7): Promise<any[]> {
  const out: any[] = Array(jobs.length); let next = 0, done = 0;
  await new Promise<void>((ok, bad) => { for (let w = 0; w < Math.min(workers, jobs.length); w++) { const k = new Worker(import.meta.path); const give = () => { if (next < jobs.length) { k.postMessage({ i: next, j: jobs[next] }); next++; } else k.terminate(); }; k.on("message", (m: any) => { out[m.i] = m.r; done++; if (done === jobs.length) ok(); give(); }); k.on("error", bad); give(); } });
  return out;
}
const TWO = { id: "two", label: "Head-shaped, two sizes (60th percentile, and 99th length with 97th breadth)" };
async function study() {
  const jobs: Job[] = [];
  for (const s of SHELLS) for (const g of MAIN) jobs.push({ kind: "pop", shell: s.id, group: g.id, n: N_SHELL });
  for (const g of GROUPS) if (!g.main) jobs.push({ kind: "pop", shell: "present", group: g.id, n: N_SHELL });
  for (const s of SENS) for (const g of MAIN) jobs.push({ kind: "sens", id: s.id, group: g.id, n: N_SENS });
  for (const s of ["present", "u104", "L104B94", "one99", "small60"]) for (const h of Object.keys(NAMED)) jobs.push({ kind: "head", shell: s, head: h });
  const res = await runAll(jobs), rowsOf = (shell: string, g: string): Row[] => res[jobs.findIndex((j) => j.kind === "pop" && j.shell === shell && j.group === g)];
  const shells: any = {};
  for (const s of [...SHELLS, TWO]) {
    const two = s.id === "two", sh = two ? null : makeShell(s.id), rows: Record<string, Row[]> = {};
    for (const g of MAIN) rows[g.id] = two ? rowsOf("small60", g.id).map((r, i) => (r.t[0] ? r : rowsOf("one99", g.id)[i]!)) : rowsOf(s.id, g.id);
    const groups: any = Object.fromEntries(Object.entries(rows).map(([k, v]) => [k, summarise(v)]));
    if (s.id === "present") for (const g of GROUPS) if (!g.main) groups[g.id] = summarise(rowsOf("present", g.id));
    const area = two ? [makeShell("small60").areaCm2, makeShell("one99").areaCm2] : [sh!.areaCm2];
    shells[s.id] = { label: s.label, faceAreaCm2: area.map(Math.round), tilesAtFullCover: area.map((a) => Math.floor(a / TILE_CM2)), tilesAt80pct: area.map((a) => Math.floor((0.8 * a) / TILE_CM2)), pooled: summarise(Object.values(rows).flat()), shareInSmall: two ? r1((100 * MAIN.flatMap((g) => rowsOf("small60", g.id)).filter((r) => r.t[0]).length) / (MAIN.length * N_SHELL)) : undefined, groups };
  }
  const sens: any = {};
  for (const s of SENS) { const by = Object.fromEntries(MAIN.map((g) => [g.id, res[jobs.findIndex((j) => j.kind === "sens" && j.id === s.id && j.group === g.id)] as Row[]])); const S = summarise(Object.values(by).flat()), men = summarise(by["US Army men"]!); sens[s.id] = { label: s.label, pooledPass: S.pass, usArmyMenT1: men.pass[0], sitesMean: S.sitesMean, meanGap: S.meanGap, share12: r1((100 * S.withinCm2[3]!) / S.scalpAreaCm2) }; }
  return {
    _generator: "hardware/design/checks/headfit.ts", _status: "PROVISIONAL. Head model, assumptions, sources and limits: headfit-report.md", _units: "mm, cm², % of people",
    surfaceSha256: new Bun.CryptoHasher("sha256").update(readFileSync(SURFACE_FILE)).digest("hex"), assume: { ...ASSUME }, limits: LIMITS, tests: TESTS, thresholdsMm: THRESH, eegSites: EEG9, regions: ["front", "crown", "side", "rear"],
    peoplePerGroup: { shells: N_SHELL, sensitivity: N_SENS }, groups: GROUPS.map((g) => ({ ...g, H: heightOf(g).map(r1), heightSource: g.pop.includes("subgroup") ? "borrowed from the US Army survey" : g.H ? "measured" : g.pop === "SizeChina" ? "solved from the arc of the China 2006 survey" : "solved from the ear-to-ear arc" })),
    validation: validate().map((v) => ({ ...v, expected: r1(v.expected), got: r1(v.got) })), pooledQuantiles: Object.fromEntries([0.05, 0.25, 0.5, 0.75, 0.9, 0.95, 0.97].map((q) => [q, Object.fromEntries(Object.entries(pooledHead(q)).map(([k, v]) => [k, Math.round(v * 100) / 100]))])),
    shells, sensitivity: sens, heads: res.filter((_, i) => jobs[i]!.kind === "head"),
  };
}
if (import.meta.main && isMainThread) {
  if (process.argv.includes("--validate")) { console.table(validate()); process.exit(0); }
  const t0 = performance.now(), S: any = await study(), file = join(HERE, "headfit.json"), text = JSON.stringify(S, null, 1) + "\n";
  const p = (v: number[]) => v.map((x) => x.toFixed(0)).join(" | ");
  console.log("\nPresent shell, % passing | T1 | T2a | T2b | T3 | T4 | mean sites of 9 | mean gap | front/crown/side/rear");
  for (const [g, s] of Object.entries<any>(S.shells.present.groups).concat([["POOLED", S.shells.present.pooled]])) console.log(`| ${g} | ${p(s.pass)} | ${s.sitesMean} (${s.sitesMeanAtTiles}) | ${s.meanGap} | ${s.region.join(" / ")} |`);
  console.log("\nShells | worst group T1 | pooled T1 T2a T2b T3 T4 | sites | mean gap | face cm² | tiles 100 % / 80 % | scalp-facing cm² | within 12 mm cm²");
  for (const s of Object.values<any>(S.shells)) { const w = MAIN.map((g) => [g.id, s.groups[g.id].pass[0]] as [string, number]).sort((a, b) => a[1] - b[1])[0]!; console.log(`| ${s.label} | ${w[1].toFixed(0)} (${w[0]}) | ${p(s.pooled.pass)} | ${s.pooled.sitesMean} (${s.pooled.sitesMeanAtTiles}) | ${s.pooled.meanGap} | ${s.faceAreaCm2.join(" / ")} | ${s.tilesAtFullCover.join(" / ")} · ${s.tilesAt80pct.join(" / ")} | ${s.pooled.scalpAreaCm2} | ${s.pooled.withinCm2[3]} |`); }
  console.log("\nSensitivity | US Army men T1 | pooled T1 T2a T2b T3 T4 | sites | mean gap | % within 12");
  for (const s of Object.values<any>(S.sensitivity)) console.log(`| ${s.label} | ${s.usArmyMenT1.toFixed(0)} | ${p(s.pooledPass)} | ${s.sitesMean} | ${s.meanGap} | ${s.share12.toFixed(0)} |`);
  console.log("\nHeads"); for (const h of S.heads) console.log(`| ${h.shell} | ${h.head} | ${h.goesIn ? "in" : "NO"} | ${h.eegSitesInReach} (${h.eegSitesInReachTileSeating}) | ${Object.values(h.siteGapMm).join(" ")} | cz ${h.czGapMm} | ${Object.values(h.regionGapMm).join(" / ")} |`);
  console.log(`\n${((performance.now() - t0) / 1000).toFixed(0)} s`);
  if (process.argv.includes("--check")) { const same = existsSync(file) && readFileSync(file, "utf8") === text; console.log(same ? "headfit.json reproduced exactly" : JSON.parse(readFileSync(file, "utf8")).surfaceSha256 !== S.surfaceSha256 ? "DIFFERENT: cad/skeleton/surface.json has changed since headfit.json was written" : "DIFFERENT from headfit.json"); process.exit(same ? 0 : 1); }
  writeFileSync(file, text); console.log("wrote headfit.json");
}
