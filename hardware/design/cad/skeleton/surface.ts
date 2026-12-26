/**
 * Reference inner surface of the helmet (program plan G1).
 *
 *   bun hardware/design/cad/skeleton/surface.ts           refit from cad/HelmetScan.3dm, write surface.json and the SVG views
 *   bun hardware/design/cad/skeleton/surface.ts --check   refit and compare with surface.json; writes nothing, exit 1 on a difference
 *
 * As a library (reads surface.json only; the scan is not needed):
 *
 *   import { loadSurface, STATIONS } from "./surface";
 *   const s = loadSurface("symmetric");              // or "measured"
 *   const g = s.at([dx, dy, dz], 14);                // point, outward normal, curvatures 14 mm outside the scalp face
 *   s.inBounds([dx, dy, dz]);                        // above the edge of the inner face?
 *   s.locate(p, 14);                                 // direction and height of any point over the 14 mm offset surface
 *
 * Other shell sizes: loadSurface("symmetric", { length: 1.1, breadth: 1.15, height: 1.05 }) stretches the scalp face and its
 * edge about the origin, so the lip still stands on z = 0. Offsets stay in real mm, and every function works the same way.
 * Pass directions from `centre`, which moves with the height factor. Without factors the result is the reference surface.
 *
 * FRAME (mm): +x forward, +y right, +z down. z = 0 is the resting plane: the plane the helmet's lip would stand on,
 * touching the lowest lip points at the two ends. y = 0 is the fitted mirror plane. x = 0 is midway between the two
 * touching points. "Forward" is the principal's direction of 2026-07-31, inherited unchanged (surface-report.md §2.4).
 * A direction is taken from `centre`, NOT from the origin.
 *
 * MODEL: radius from `centre` as a sum of real spherical harmonics up to degree L. The mirror-symmetric version simply
 * has no terms that are odd in y. Every length is in mm, every curvature in 1/mm (positive = bowl curves as a sphere does).
 */
import { readFileSync, writeFileSync } from "fs";
import { join } from "path";

const HERE = import.meta.dir;
const ROOT = join(HERE, "../../../..");

// ── small vector kit ─────────────────────────────────────────────────────────
export type V3 = [number, number, number];
const add = (a: V3, b: V3): V3 => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const mul = (a: V3, k: number): V3 => [a[0] * k, a[1] * k, a[2] * k];
const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const len = (a: V3) => Math.hypot(a[0], a[1], a[2]);
const unit = (a: V3): V3 => mul(a, 1 / (len(a) || 1));
const RAD = Math.PI / 180;
/** Azimuth 0 = forward, +90 = right; elevation 90 = crown. Degrees. */
export const dirOf = (azDeg: number, elDeg: number): V3 => {
  const a = azDeg * RAD, e = elDeg * RAD;
  return [Math.cos(e) * Math.cos(a), Math.cos(e) * Math.sin(a), -Math.sin(e)];
};
export const azElOf = (d: V3): [number, number] => [Math.atan2(d[1], d[0]) / RAD, Math.atan2(-d[2], Math.hypot(d[0], d[1])) / RAD];

// ── the NP-HELMET-GEOM-001 §2 stations that matter to tiles ──────────────────
/** Outward offset from the scalp face, mm: [low, high]. Sums of the §2 rows; `mid` is the midpoint, not a chosen design value. */
export const STATIONS = {
  scalpFace: { lo: 0, mid: 0, hi: 0, what: "scalp-contact datum: emitting and electrode face plane" },
  tileBack: { lo: 12.5, mid: 14.75, hi: 17, what: "back of the tile body = socket plane (window 0.5-1.0 + body 12-16)" },
  socketWallBack: { lo: 14.5, mid: 17, hi: 19.5, what: "gap side of the socket wall (+ 2.0-2.5)" },
  innerBowlBack: { lo: 17.5, mid: 20.5, hi: 23.5, what: "gap side of the clamp and lever features (+ 3.0-4.0)" },
} as const;

// ── spherical-harmonic basis ─────────────────────────────────────────────────
/** Number of mirror-even terms (they come first in the coefficient list). */
export const nEven = (L: number) => ((L + 1) * (L + 2)) / 2;
export const nAll = (L: number) => (L + 1) * (L + 1);
const recur = new Map<number, { l: number; m: number; a: number; b: number }[]>();
function recurrence(L: number) {
  let t = recur.get(L);
  if (!t) {
    t = [];
    for (let m = 0; m <= L; m++) for (let l = m; l <= L; l++) {
      const a = l === m ? (m === 0 ? 1 : m === 1 ? Math.sqrt(3) : Math.sqrt((2 * m + 1) / (2 * m))) : Math.sqrt((4 * l * l - 1) / (l * l - m * m));
      const b = l >= m + 2 ? Math.sqrt(((l - 1) ** 2 - m * m) / (4 * (l - 1) ** 2 - 1)) : 0;
      t.push({ l, m, a, b });
    }
    recur.set(L, t);
  }
  return t;
}
/** Basis values at a unit vector. Even terms (cos m·az) first, then the odd ones (sin m·az). No singularity at the crown. */
export function basis(d: V3, L: number, odd: boolean, out: Float64Array): void {
  const w = -d[2];
  const t = recurrence(L);
  let re = 1, im = 0, pmm = 1, p1 = 0, p2 = 0, k = 0, o = nEven(L);
  for (const { l, m, a, b } of t) {
    let p: number;
    if (l === m) {
      if (m > 0) { const r = re * d[0] - im * d[1]; im = re * d[1] + im * d[0]; re = r; }
      pmm *= a; p = pmm; p2 = 0;
    } else { p = a * (w * p1 - b * p2); p2 = p1; }
    p1 = p;
    out[k++] = p * re;
    if (odd && m > 0) out[o++] = p * im;
  }
}
export const degreeOf = (L: number, odd: boolean): number[] => {
  const t = recurrence(L);
  return [...t.map((q) => q.l), ...(odd ? t.filter((q) => q.m > 0).map((q) => q.l) : [])];
};

// ── the surface object ───────────────────────────────────────────────────────
export interface FitParams {
  symmetric: boolean; degree: number; centre: V3; coef: number[];
  /** Edge of the inner face: elevation (deg, seen from `centre`) as a0 + sum a_k cos(k az) + b_k sin(k az). */
  edgeCos: number[]; edgeSin: number[];
}
export interface SurfacePoint { p: V3; n: V3; k1: number; k2: number; dir1: V3; areaPerSr: number }

/** Factors along x (fore-aft), y (side to side) and z (height). Each defaults to 1. */
export interface ShellScale { length?: number; breadth?: number; height?: number }

export class HelmetSurface {
  private buf: Float64Array;
  /** Where directions are taken from. */
  readonly centre: V3;
  /** [length, breadth, height] factors, or undefined for the reference surface. */
  readonly scale?: V3;
  constructor(readonly f: FitParams, scale: ShellScale = {}) {
    const k: V3 = [scale.length ?? 1, scale.breadth ?? 1, scale.height ?? 1];
    if (!k.every((v) => Number.isFinite(v) && v > 0)) throw new Error(`scale factors must be positive numbers, got ${k.join(", ")}`);
    if (k.some((v) => v !== 1)) this.scale = k;
    this.centre = [f.centre[0] * k[0], f.centre[1] * k[1], f.centre[2] * k[2]]; this.buf = new Float64Array(f.symmetric ? nEven(f.degree) : nAll(f.degree)); }
  /** Radius of the scalp face from `centre` in a unit direction. */
  radius(d: V3): number {
    if (this.scale) { // undo the stretch, read the reference radius there, and stretch it back
      const q: V3 = [d[0] / this.scale[0], d[1] / this.scale[1], d[2] / this.scale[2]], l = len(q);
      return this.referenceRadius(mul(q, 1 / l)) / l;
    }
    return this.referenceRadius(d);
  }
  private referenceRadius(d: V3): number {
    basis(d, this.f.degree, !this.f.symmetric, this.buf);
    let s = 0; for (let i = 0; i < this.buf.length; i++) s += this.buf[i]! * this.f.coef[i]!;
    return s;
  }
  /** Point, outward normal, principal curvatures (k1 >= k2) and first principal direction, `offset` mm outside the scalp face. */
  at(dir: V3, offset = 0): SurfacePoint {
    const d = unit(dir), h = 2e-3;
    const e1 = unit(Math.abs(d[2]) < 0.9 ? cross(d, [0, 0, 1]) : cross(d, [1, 0, 0])), e2 = cross(d, e1);
    const P = (a: number, b: number): V3 => { const q = unit(add(d, add(mul(e1, a), mul(e2, b)))); return mul(q, this.radius(q)); };
    const p0 = P(0, 0), a1 = P(h, 0), a0 = P(-h, 0), b1 = P(0, h), b0 = P(0, -h);
    const pa = mul(sub(a1, a0), 0.5 / h), pb = mul(sub(b1, b0), 0.5 / h);
    const paa = mul(add(sub(a1, mul(p0, 2)), a0), 1 / (h * h)), pbb = mul(add(sub(b1, mul(p0, 2)), b0), 1 / (h * h));
    const pab = mul(sub(add(P(h, h), P(-h, -h)), add(P(h, -h), P(-h, h))), 0.25 / (h * h));
    let c = cross(pa, pb); if (dot(c, d) < 0) c = mul(c, -1);
    const J = len(c), n = mul(c, 1 / J);
    const E = dot(pa, pa), F = dot(pa, pb), G = dot(pb, pb), l = -dot(paa, n), m = -dot(pab, n), q = -dot(pbb, n);
    const W = E * G - F * F, K = (l * q - m * m) / W, H = (E * q - 2 * F * m + G * l) / (2 * W);
    const s = Math.sqrt(Math.max(0, H * H - K)); let k1 = H + s, k2 = H - s;
    // first principal direction from (II - k1 I) v = 0
    const A = l - k1 * E, B = m - k1 * F, D = q - k1 * G;
    let v: [number, number] = Math.hypot(A, B) > Math.hypot(B, D) ? [-B, A] : [-D, B];
    if (Math.hypot(...v) < 1e-12) v = [1, 0];
    const dir1 = unit(add(mul(pa, v[0]), mul(pb, v[1])));
    const areaPerSr = J * (1 + k1 * offset) * (1 + k2 * offset);
    k1 = k1 / (1 + k1 * offset); k2 = k2 / (1 + k2 * offset);
    return { p: add(add(this.centre, p0), mul(n, offset)), n, k1, k2, dir1, areaPerSr };
  }
  /** Elevation (deg, from `centre`) of the edge of the inner face at an azimuth. */
  edgeElevation(azDeg: number): number {
    if (!this.scale) return this.referenceEdge(azDeg);
    const [l, b, h] = this.scale, az = Math.atan2(Math.sin(azDeg * RAD) / b, Math.cos(azDeg * RAD) / l) / RAD, d = dirOf(az, this.referenceEdge(az));
    return azElOf([d[0] * l, d[1] * b, d[2] * h])[1];
  }
  private referenceEdge(azDeg: number): number {
    let s = this.f.edgeCos[0]!;
    for (let k = 1; k < this.f.edgeCos.length; k++) s += this.f.edgeCos[k]! * Math.cos(k * azDeg * RAD) + this.f.edgeSin[k]! * Math.sin(k * azDeg * RAD);
    return s;
  }
  /** Is this direction above the edge? With `aboveRestingPlaneMm`, the scalp-face point must also be at least that high over z = 0. */
  inBounds(dir: V3, aboveRestingPlaneMm = -Infinity): boolean {
    const d = unit(dir), [az, el] = azElOf(d);
    return el >= this.edgeElevation(az) && (aboveRestingPlaneMm === -Infinity || -(this.centre[2] + d[2] * this.radius(d)) >= aboveRestingPlaneMm);
  }
  /** Closed polyline of the edge at an offset. */
  edge(n = 360, offset = 0): V3[] {
    return Array.from({ length: n }, (_, i) => { const az = (i * 360) / n - 180; return this.at(dirOf(az, this.edgeElevation(az)), offset).p; });
  }
  private edgeCache = new Map<number, V3[]>();
  /** Straight-line distance to the edge at the same offset, positive inside, negative outside. */
  edgeMargin(dir: V3, offset = 0): number {
    let e = this.edgeCache.get(offset); if (!e) this.edgeCache.set(offset, (e = this.edge(720, offset)));
    const p = this.at(dir, offset).p; let m = Infinity;
    for (const q of e) m = Math.min(m, len(sub(p, q)));
    return this.inBounds(dir) ? m : -m;
  }
  /** Foot of a point on the offset surface: the direction to pass to `at`, and the signed height (+ = outward). */
  locate(p: V3, offset = 0): { dir: V3; height: number } {
    let dir = unit(sub(p, this.centre)), height = 0;
    for (let i = 0; i < 40; i++) {
      const g = this.at(dir, offset); height = dot(sub(p, g.p), g.n);
      const next = unit(sub(sub(p, mul(g.n, height + offset)), this.centre));
      const step = len(sub(next, dir)); dir = next; if (step < 1e-10) break;
    }
    return { dir, height };
  }
  /** Quadrature nodes over the inner face: direction and solid angle. `floor(az)` replaces the edge. */
  *nodes(nAz = 360, floor: (az: number) => number = (a) => this.edgeElevation(a)): Generator<{ d: V3; sr: number; az: number; el: number }> {
    for (let i = 0; i < nAz; i++) {
      const az = ((i + 0.5) * 360) / nAz - 180, e0 = floor(az);
      for (const [x, w] of GL32) { const el = e0 + (90 - e0) * (x + 1) / 2; yield { d: dirOf(az, el), sr: ((2 * Math.PI) / nAz) * w * ((90 - e0) / 2) * RAD * Math.cos(el * RAD), az, el }; }
    }
  }
  /** Area in cm² above the edge, `offset` mm outside the scalp face. */
  area(offset = 0, floor?: (az: number) => number): number { let s = 0; for (const q of this.nodes(360, floor)) s += this.at(q.d, offset).areaPerSr * q.sr; return s / 100; }
  /** Elevation at which the scalp face crosses `mm` above the resting plane. */
  elevationAtHeight(az: number, mm: number): number {
    let lo = -60, hi = 89; for (let i = 0; i < 50; i++) { const m = (lo + hi) / 2, d = dirOf(az, m); if (-(this.centre[2] + d[2] * this.radius(d)) < mm) lo = m; else hi = m; }
    return (lo + hi) / 2;
  }
}

function gaussLegendre(n: number): [number, number][] {
  return Array.from({ length: n }, (_, i) => {
    let x = Math.cos(Math.PI * (i + 0.75) / (n + 0.5)), dp = 0;
    for (let it = 0; it < 100; it++) { let a = 1, b = 0; for (let j = 0; j < n; j++) { const c = b; b = a; a = ((2 * j + 1) * x * b - j * c) / (j + 1); } dp = (n * (x * a - b)) / (x * x - 1); const s = a / dp; x -= s; if (Math.abs(s) < 1e-15) break; }
    return [x, 2 / ((1 - x * x) * dp * dp)] as [number, number];
  });
}
const GL32 = gaussLegendre(32);

/** Rigid transforms stored in surface.json: `rows` are the body axes written in the other frame. */
export interface Rigid { originMm: V3; rows: [V3, V3, V3] }
export const toBody = (T: Rigid, p: V3): V3 => { const q = sub(p, T.originMm); return [dot(q, T.rows[0]), dot(q, T.rows[1]), dot(q, T.rows[2])]; };
export const fromBody = (T: Rigid, p: V3): V3 => add(T.originMm, add(add(mul(T.rows[0], p[0]), mul(T.rows[1], p[1])), mul(T.rows[2], p[2])));

export function loadSurface(which: "measured" | "symmetric" = "symmetric", scale: ShellScale = {}): HelmetSurface {
  return new HelmetSurface(JSON.parse(readFileSync(join(HERE, "surface.json"), "utf8")).fits[which], scale);
}

if (import.meta.main) await (await import("./surface-fit")).run();
