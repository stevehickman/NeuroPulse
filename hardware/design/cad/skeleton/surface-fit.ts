/**
 * Fit behind surface.ts: reads cad/HelmetScan.3dm, fits both versions, checks the numerics, writes surface.json and the
 * two SVG views. Deterministic: nothing here is random. Run it through surface.ts.
 */
import { readFileSync, writeFileSync } from "fs";
import { join } from "path";
import { HelmetSurface, STATIONS, azElOf, basis, degreeOf, dirOf, nAll, nEven, toBody, fromBody, type FitParams, type Rigid, type V3 } from "./surface";
import { coverageSvg, sectionsSvg } from "./surface-views";

const HERE = import.meta.dir, ROOT = join(HERE, "../../../..");
const RAD = Math.PI / 180;
const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const len = (a: V3) => Math.hypot(a[0], a[1], a[2]);
const unit = (a: V3): V3 => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const pct = (sorted: number[], p: number) => sorted[Math.min(sorted.length - 1, Math.max(0, Math.floor(p * sorted.length)))]!;
const asc = (a: number[]) => [...a].sort((x, y) => x - y);

/** Every choice that shapes the result. surface-report.md §3 gives the reason for each. */
export const CHOICES = {
  /** Harmonic degree: half a wavelength is about one 40 mm tile, so anything smaller than a tile is smoothed away. */
  degree: 8,
  /** Smoothness penalty on (l(l+1))²·c², relative to the total weight. Only steadies the part of the sphere with no helmet. */
  lambda: 1e-6,
  /** Tukey biweight constant (the usual 95 %-efficiency value) and the smallest scale it may use, mm. */
  tukey: 4.685, minScaleMm: 1,
  /** A facet belongs to the inner face while its normal faces the centre by at least this (cosine). */
  facing: 0.3,
  /** An outward jump of the inner skin of more than this over 2° of elevation is the end of the bowl (front ledge), mm. */
  ledgeMm: 8,
  edgeOrder: 8,
  /** Starting centre in the frame of hardware/np_helmet_surface.json, mm: inside the bowl, below mid-height, so every ray meets the wall steeply. */
  startCentre: [0, 0, -55] as V3,
};

// ── scan ─────────────────────────────────────────────────────────────────────
interface Mesh { v: V3[]; f: Int32Array; area: Float64Array; vn: V3[]; va: Float64Array }
async function loadScan(): Promise<Mesh> {
  const rh = await (await import("rhino3dm")).default();
  const doc = rh.File3dm.fromByteArray(new Uint8Array(readFileSync(join(ROOT, "cad/HelmetScan.3dm"))));
  const m: any = doc.objects().get(0).geometry(), vs = m.vertices(), fs = m.faces();
  const v: V3[] = Array.from({ length: vs.count }, (_, i) => { const p = vs.get(i); return [p[0] * 1000, p[1] * 1000, p[2] * 1000]; });
  const f = new Int32Array(fs.count * 3);
  for (let i = 0; i < fs.count; i++) { const q = fs.get(i); f[3 * i] = q[0]; f[3 * i + 1] = q[1]; f[3 * i + 2] = q[2]; }
  return withNormals(v, f);
}
function withNormals(v: V3[], f: Int32Array): Mesh {
  const vn: V3[] = v.map(() => [0, 0, 0]), va = new Float64Array(v.length), area = new Float64Array(f.length / 3);
  for (let t = 0; t < area.length; t++) {
    const [a, b, c] = [f[3 * t]!, f[3 * t + 1]!, f[3 * t + 2]!], n = cross(sub(v[b]!, v[a]!), sub(v[c]!, v[a]!));
    area[t] = len(n) / 2;
    for (const k of [a, b, c]) { const q = vn[k]!; q[0] += n[0]; q[1] += n[1]; q[2] += n[2]; va[k]! += area[t]! / 3; }
  }
  return { v, f, area, vn: vn.map(unit), va };
}
const move = (m: Mesh, T: Rigid): Mesh => withNormals(m.v.map((p) => toBody(T, p)), m.f);
/** T2 after T1, as one transform. */
const compose = (T2: Rigid, T1: Rigid): Rigid => ({
  originMm: fromBody(T1, T2.originMm),
  rows: T2.rows.map((r) => sub(fromBody(T1, r), T1.originMm)) as [V3, V3, V3],
});

// ── direction raster: every facet met by a ray from the centre ───────────────
interface Hit { r: number; facing: number; t: number }
const EL0 = -60, NEL = 150;
function raster(m: Mesh, c: V3): Hit[][] {
  const grid: Hit[][] = Array.from({ length: 360 * NEL }, () => []);
  for (let t = 0; t < m.area.length; t++) {
    const p = [0, 1, 2].map((k) => sub(m.v[m.f[3 * t + k]!]!, c)), R = p.map(len);
    if (Math.min(...R) > 190) continue;
    const el = p.map((q, k) => Math.asin(-q[2] / R[k]!) / RAD), az0 = Math.atan2(p[0]![1], p[0]![0]) / RAD;
    const az = p.map((q) => { const a = Math.atan2(q[1], q[0]) / RAD; return a - az0 > 180 ? a - 360 : a - az0 < -180 ? a + 360 : a; });
    let lo = Math.floor(Math.min(...az) + 180) - 1, hi = Math.ceil(Math.max(...az) + 180) + 1; if (Math.max(...el) > 86) { lo = 0; hi = 359; }
    const u = sub(p[1]!, p[0]!), w = sub(p[2]!, p[0]!), n = cross(u, w), nl = len(n); if (nl < 1e-9) continue;
    const s: V3 = [-p[0]![0], -p[0]![1], -p[0]![2]], q = cross(s, u);
    for (let j = Math.max(0, Math.floor(Math.min(...el) - EL0) - 1); j <= Math.min(NEL - 1, Math.ceil(Math.max(...el) - EL0) + 1); j++)
      for (let ii = lo; ii <= hi; ii++) {
        const i = ((ii % 360) + 360) % 360, d = dirOf(i - 179.5, j + EL0 + 0.5), h = cross(d, w), a = dot(u, h); if (Math.abs(a) < 1e-12) continue;
        const b1 = dot(s, h) / a, b2 = dot(d, q) / a; if (b1 < 0 || b2 < 0 || b1 + b2 > 1) continue;
        const r = dot(w, q) / a; if (r <= 0 || r > 190) continue;
        grid[j * 360 + i]!.push({ r, facing: -dot(n, d) / nl, t });
      }
  }
  return grid;
}
/** First inward-facing facet along each ray. */
const innerSkin = (g: Hit[][]) => g.map((h) => { let b: Hit | undefined; for (const x of h) if (x.facing > 0.1 && (!b || x.r < b.r)) b = x; return b; });

interface Edge { bowl: number[]; lip: number[] }
/** Per azimuth, going down from +4° (below the yoke): where the bowl ends, and where the last inner skin (front extension included) ends. */
function traceEdge(skin: (Hit | undefined)[]): Edge {
  const bowl: number[] = [], lip: number[] = [];
  for (let i = 0; i < 360; i++) {
    let end = NaN, last = NaN;
    for (let e = 4; e >= EL0 + 2; e--) {
      const at = (x: number) => skin[(x - EL0) * 360 + i], h = at(e), above = at(e + 2);
      if (h && h.facing > CHOICES.facing) last = e;
      if (Number.isNaN(end) && (!h || h.facing < CHOICES.facing || (above && h.r - above.r > CHOICES.ledgeMm))) end = e + 1;
      if (!h) break;
    }
    bowl.push(end); lip.push(last);
  }
  return { bowl, lip };
}
function fourier(y: number[], K: number): { c: number[]; s: number[]; rms: number } {
  // robust: three passes, dropping points more than 3 scaled MAD from the curve
  let keep = y.map((v) => !Number.isNaN(v)), c: number[] = [], s: number[] = [], rms = 0;
  for (let pass = 0; pass < 4; pass++) {
    const n = 2 * K + 1, A = new Float64Array(n * n), b = new Float64Array(n), row = new Float64Array(n);
    y.forEach((v, i) => { if (!keep[i]) return; const a = (i - 179.5) * RAD; row[0] = 1; for (let k = 1; k <= K; k++) { row[k] = Math.cos(k * a); row[K + k] = Math.sin(k * a); } for (let p = 0; p < n; p++) { b[p]! += row[p]! * v; for (let q = 0; q <= p; q++) A[p * n + q]! += row[p]! * row[q]!; } });
    const x = cholesky(A, b, n); c = [...x.slice(0, K + 1)]; s = [0, ...x.slice(K + 1)];
    const res = y.map((v, i) => { const a = (i - 179.5) * RAD; let f = c[0]!; for (let k = 1; k <= K; k++) f += c[k]! * Math.cos(k * a) + s[k]! * Math.sin(k * a); return v - f; });
    const kept = res.filter((_, i) => keep[i]); rms = Math.sqrt(kept.reduce((q, r) => q + r * r, 0) / kept.length);
    const mad = 1.4826 * pct(asc(kept.map(Math.abs)), 0.5); keep = res.map((r) => Math.abs(r) < 3 * Math.max(mad, 0.5));
  }
  return { c, s, rms };
}

// ── least squares ────────────────────────────────────────────────────────────
function cholesky(A: Float64Array, b: Float64Array, n: number): Float64Array {
  const G = A.slice(), x = b.slice();
  for (let j = 0; j < n; j++) for (let i = j; i < n; i++) {
    let s = G[i * n + j]!; for (let k = 0; k < j; k++) s -= G[i * n + k]! * G[j * n + k]!;
    if (i === j) { if (s <= 0) throw new Error("normal equations are not positive definite"); G[j * n + j] = Math.sqrt(s); } else G[i * n + j] = s / G[j * n + j]!;
  }
  for (let i = 0; i < n; i++) { let s = x[i]!; for (let k = 0; k < i; k++) s -= G[i * n + k]! * x[k]!; x[i] = s / G[i * n + i]!; }
  for (let i = n - 1; i >= 0; i--) { let s = x[i]!; for (let k = i + 1; k < n; k++) s -= G[k * n + i]! * x[k]!; x[i] = s / G[i * n + i]!; }
  return x;
}
export interface Sample { d: V3; r: number; w: number }
export interface Fit { coef: number[]; residual: Float64Array; weight: Float64Array; scale: number }
function fitHarmonics(S: Sample[], L: number, lambda: number, symmetric: boolean, robust = true, fixed?: Float64Array): Fit {
  const n = symmetric ? nEven(L) : nAll(L), B = new Float64Array(S.length * n), row = new Float64Array(n), deg = degreeOf(L, !symmetric);
  S.forEach((s, i) => { basis(s.d, L, !symmetric, row); B.set(row, i * n); });
  const N = S.length, sw = Float64Array.from(S, (s) => s.w), sr = Float64Array.from(S, (s) => s.r), W = S.reduce((q, s) => q + s.w, 0), residual = new Float64Array(S.length); let weight = fixed ?? new Float64Array(S.length).fill(1), coef: Float64Array = new Float64Array(n), scale = 0;
  for (let it = 0; it < (robust && !fixed ? 40 : 1); it++) {
    const A = new Float64Array(n * n), b = new Float64Array(n);
    for (let i = 0; i < N; i++) { const w = sw[i]! * weight[i]!; if (w === 0) continue; const o = i * n, r = sr[i]!; for (let p = 0; p < n; p++) { const q = B[o + p]! * w, e = p * n; b[p] = b[p]! + q * r; for (let k = 0; k <= p; k++) A[e + k] = A[e + k]! + q * B[o + k]!; } }
    for (let p = 0; p < n; p++) A[p * n + p]! += lambda * W * (deg[p]! * (deg[p]! + 1)) ** 2;
    const next = cholesky(A, b, n); let step = 0; for (let p = 0; p < n; p++) step = Math.max(step, Math.abs(next[p]! - coef[p]!)); coef = next;
    for (let i = 0; i < S.length; i++) { let f = 0; const o = i * n; for (let p = 0; p < n; p++) f += B[o + p]! * coef[p]!; residual[i] = S[i]!.r - f; }
    if (fixed) break;
    scale = Math.max(CHOICES.minScaleMm, 1.4826 * weightedMedian([...residual].map(Math.abs), sw));
    if (!robust) break;
    // first passes use a soft L1-like weight so the start does not decide which points count
    const before = weight;
    weight = Float64Array.from(residual, (r) => { const u = Math.abs(r) / scale; return it < 5 ? 1 / Math.max(1, u) : u < CHOICES.tukey ? (1 - (u / CHOICES.tukey) ** 2) ** 2 : 0; });
    let change = 0; for (let i = 0; i < N; i++) change += Math.abs(weight[i]! - before[i]!); if (it > 6 && (step < 1e-3 || change / N < 3e-4)) break;
  }
  return { coef: [...coef], residual, weight, scale };
}
function weightedMedian(x: number[], w: ArrayLike<number> & { reduce: any }): number {
  const o = x.map((_, i) => i).sort((a, b) => x[a]! - x[b]!), half = w.reduce((a: number, b: number) => a + b, 0) / 2; let s = 0; for (const i of o) { s += w[i]!; if (s >= half) return x[i]!; } return 0;
}

/** Scan vertices on the inner skin above the bowl edge. A vertex counts for at most 25 mm² (a 5 mm facet), so a large filled-in facet carries no extra weight. */
function samples(m: Mesh, skin: (Hit | undefined)[], c: V3, edgeEl: (az: number) => number): (Sample & { i: number })[] {
  const out: (Sample & { i: number })[] = [];
  m.v.forEach((v, i) => {
    const q = sub(v, c), r = len(q); if (r > 190) return; const d = unit(q), [az, el] = azElOf(d);
    if (el < edgeEl(az) || -dot(m.vn[i]!, d) < CHOICES.facing) return;
    const h = skin[Math.min(NEL - 1, Math.floor(el - EL0)) * 360 + (Math.floor(az + 180) % 360)]; if (!h || Math.abs(r - h.r) > 4) return;
    out.push({ d, r, w: Math.min(25, m.va[i]!), i });
  });
  return out;
}

// ── frame ────────────────────────────────────────────────────────────────────
const rot = (roll: number, pitch: number, yaw: number): [V3, V3, V3] => {
  const [cr, sr, cp, sp, cy, sy] = [Math.cos(roll), Math.sin(roll), Math.cos(pitch), Math.sin(pitch), Math.cos(yaw), Math.sin(yaw)];
  return [[cp * cy, cp * sy, -sp], [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, sr * cp], [cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp]];
};
function nelderMead(f: (x: number[]) => number, x0: number[], step: number[]): number[] {
  let S = [x0, ...x0.map((_, i) => x0.map((v, k) => (k === i ? v + step[i]! : v)))].map((x) => ({ x, y: f(x) }));
  for (let it = 0; it < 300; it++) {
    S.sort((a, b) => a.y - b.y); const n = x0.length, w = S[n]!; if (Math.abs(w.y - S[0]!.y) < 1e-9 * Math.abs(S[0]!.y)) break;
    const c = x0.map((_, k) => S.slice(0, n).reduce((s, q) => s + q.x[k]!, 0) / n), go = (t: number) => { const x = c.map((v, k) => v + t * (w.x[k]! - v)); return { x, y: f(x) }; };
    const r = go(-1); if (r.y < S[0]!.y) { const e = go(-2); S[n] = e.y < r.y ? e : r; } else if (r.y < S[n - 1]!.y) S[n] = r; else { const k = go(0.5); if (k.y < w.y) S[n] = k; else S = S.map((q, i) => (i ? (() => { const x = q.x.map((v, j) => (v + S[0]!.x[j]!) / 2); return { x, y: f(x) }; })() : q)); }
  }
  return S.sort((a, b) => a.y - b.y)[0]!.x;
}
/** Lowest lip point (largest z) near each end. Vertices of the helmet only: the table lies on the crown side. */
function lipLow(m: Mesh): { front: V3; back: V3 } {
  const low = (sgn: number): V3 => {
    const q = m.v.filter((v) => len(v) < 175 && v[0] * sgn > 60 && Math.abs(v[1]) < 80).sort((a, b) => b[2] - a[2]).slice(0, 25);
    return [0, 1, 2].map((k) => pct(asc(q.map((p) => p[k]!)), 0.5)) as V3; // median of the 25 lowest: one stray vertex cannot set the plane
  };
  return { front: low(1), back: low(-1) };
}
interface Prepared { mesh: Mesh; centre: V3; skin: (Hit | undefined)[]; grid: Hit[][]; edge: Edge; bowl: ReturnType<typeof fourier>; lip: ReturnType<typeof fourier> }
const curve = (e: { c: number[]; s: number[] }) => (az: number) => e.c.reduce((q, c, k) => q + c * Math.cos(k * az * RAD) + e.s[k]! * Math.sin(k * az * RAD), 0);
function prepare(mesh: Mesh, centre: V3): Prepared {
  const grid = raster(mesh, centre), skin = innerSkin(grid), edge = traceEdge(skin);
  return { mesh, centre, skin, grid, edge, bowl: fourier(edge.bowl, CHOICES.edgeOrder), lip: fourier(edge.lip, CHOICES.edgeOrder) };
}
/** Turn the scan until the bowl is as mirror-symmetric about y = 0 as it can be and the lip stands on z = 0 at both ends. */
function align(m0: Mesh, T0: Rigid): { T: Rigid; log: string[] } {
  let T = T0, c = CHOICES.startCentre; const log: string[] = [];
  // turn about the bowl centre, not the origin: otherwise roll and sideways shift trade off against each other
  const about = (roll: number, yaw: number, y0: number): Rigid => { const rows = rot(roll, 0, yaw), R: Rigid = { originMm: [0, 0, 0], rows }, k = fromBody(R, c); return { originMm: [c[0] - k[0], c[1] - k[1] + y0, c[2] - k[2]], rows }; };
  for (let round = 0; round < 3; round++) {
    const mesh = move(m0, T), P = prepare(mesh, c), s = samples(mesh, P.skin, c, curve(P.bowl)).filter((_, i) => i % 5 === 0), full = fitHarmonics(s, CHOICES.degree, CHOICES.lambda, false);
    const pts = s.map((q, i) => ({ p: mesh.v[q.i]!, w: q.w, k: full.weight[i]! })), k = Float64Array.from(pts, (q) => q.k), W = pts.reduce((a, q) => a + q.w * q.k, 0);
    const mirrorRms = (x: number[]) => {
      const U = about(x[0]!, x[1]!, x[2]!);
      const q = pts.map(({ p, w }) => { const v = sub(toBody(U, p), c); return { d: unit(v), r: len(v), w }; }), f = fitHarmonics(q, CHOICES.degree, CHOICES.lambda, true, true, k);
      return Math.sqrt(f.residual.reduce((a, r, i) => a + r * r * q[i]!.w * k[i]!, 0) / W);
    };
    // The bowl is close to round about the fore-aft axis, so it fixes roll poorly. The lip, 35 mm higher at the ears, fixes it well.
    const lipPts = P.edge.lip.map((el, i) => { const h = P.skin[(el - EL0) * 360 + i]; return h ? fromBody({ originMm: c, rows: [[1, 0, 0], [0, 1, 0], [0, 0, 1]] }, dirOf(i - 179.5, el).map((x) => x * h.r) as V3) : undefined; }).filter((p): p is V3 => !!p);
    const lipRms = (x: number[]) => {
      const U = about(x[0]!, x[1]!, x[2]!), sum = new Float64Array(72), n = new Float64Array(72);
      for (const p of lipPts) { const [az, el] = azElOf(unit(sub(toBody(U, p), c))), t = (az + 180) / 5 - 0.5, i = Math.floor(t), u = t - i; for (const [j, w] of [[i, 1 - u], [i + 1, u]] as const) { const k = ((j % 72) + 72) % 72; sum[k]! += w * el; n[k]! += w; } }
      let q = 0; for (let i = 0; i < 36; i++) q += (sum[i]! / n[i]! - sum[71 - i]! / n[71 - i]!) ** 2; return Math.sqrt(q / 36) * RAD * 100; // mm at 100 mm radius
    };
    const both = (x: number[]) => mirrorRms(x) ** 2 + lipRms(x) ** 2;
    const [roll, yaw, y0] = nelderMead(both, [0, 0, 0], [0.02, 0.02, 1]) as [number, number, number];
    T = compose(about(roll, yaw, y0), T);
    let L = lipLow(move(m0, T)); const pitch = Math.atan2(L.back[2] - L.front[2], L.front[0] - L.back[0]);
    T = compose({ originMm: [0, 0, 0], rows: rot(0, pitch, 0) }, T); L = lipLow(move(m0, T));
    const shift: V3 = [(L.front[0] + L.back[0]) / 2, 0, (L.front[2] + L.back[2]) / 2]; T = compose({ originMm: shift, rows: rot(0, 0, 0) }, T);
    log.push(`round ${round}: roll ${(roll / RAD).toFixed(3)}° pitch ${(pitch / RAD).toFixed(3)}° yaw ${(yaw / RAD).toFixed(3)}° y ${y0.toFixed(3)} x ${shift[0].toFixed(2)} z ${shift[2].toFixed(2)} mm, bowl mirror rms ${mirrorRms([roll, yaw, y0]).toFixed(3)} mm, lip mirror rms ${lipRms([roll, yaw, y0]).toFixed(2)} mm`);
  }
  return { T, log };
}


// ── measures on a finished surface ───────────────────────────────────────────
/** Area-weighted percentiles. */
function spread(rows: { v: number; w: number }[], ps: number[]): number[] {
  const o = [...rows].sort((a, b) => a.v - b.v), T = o.reduce((a, r) => a + r.w, 0);
  return ps.map((p) => { let u = 0; for (const r of o) { u += r.w; if (u >= p * T) return r.v; } return o[o.length - 1]!.v; });
}
const round = (x: number, n = 1) => Number(x.toFixed(n));
function curvatures(h: HelmetSurface, offset: number, keepOffEdge: number) {
  const edge = h.edge(180, offset), k: { k1: number; k2: number; w: number; p: V3 }[] = [];
  for (const q of h.nodes(120)) { const g = h.at(q.d, offset); if (keepOffEdge > 0 && edge.some((e) => len(sub(e, g.p)) < keepOffEdge)) continue; k.push({ k1: g.k1, k2: g.k2, w: g.areaPerSr * q.sr, p: g.p }); }
  const ps = [0.05, 0.25, 0.5, 0.75, 0.95], T = k.reduce((a, q) => a + q.w, 0);
  const f = (get: (q: { k1: number; k2: number }) => number) => spread(k.map((q) => ({ v: get(q), w: q.w })), ps).map((v) => round(v, 5));
  return { percentiles: ps, k1PerMm: f((q) => q.k1), k2PerMm: f((q) => q.k2), meanPerMm: f((q) => (q.k1 + q.k2) / 2), k1Max: round(Math.max(...k.map((q) => q.k1)), 5), k1MaxAt: k.reduce((a, q) => (q.k1 > a.k1 ? q : a)).p.map((v) => round(v, 0)), k2Min: round(Math.min(...k.map((q) => q.k2)), 5), saddleShare: round(k.reduce((a, q) => a + (q.k2 < 0 ? q.w : 0), 0) / T, 3) };
}
/** Length over the crown along the fore-aft (az 0/180) or lateral (±90) section, edge to edge, by `floor`. */
function overCrown(h: HelmetSurface, az: number, floor = (a: number) => h.edgeElevation(a)): number {
  let s = 0; for (const a of [az, az - 180]) { let p = h.at(dirOf(a, 90)).p; const e = floor(a); for (let i = 1; i <= 400; i++) { const q = h.at(dirOf(a, 90 - ((90 - e) * i) / 400)).p; s += len(sub(q, p)); p = q; } } return s;
}
/** Horizontal section of the scalp face `mm` above the resting plane. */
function section(h: HelmetSurface, mm: number) {
  const p = Array.from({ length: 360 }, (_, i) => h.at(dirOf(i - 180, h.elevationAtHeight(i - 180, mm))).p), x = p.map((q) => q[0]), y = p.map((q) => q[1]);
  const widest = p.reduce((a, q) => (q[1] > a[1] ? q : a));
  return { heightMm: mm, foreAftMm: round(Math.max(...x) - Math.min(...x)), lateralMm: round(Math.max(...y) - Math.min(...y)), perimeterMm: round(p.reduce((s, q, i) => s + len(sub(q, p[(i + 359) % 360]!)), 0)), shareAboveEdge: round(p.filter((_, i) => h.elevationAtHeight(i - 180, mm) >= h.edgeElevation(i - 180)).length / 360, 2), widestAtX: round(widest[0], 0) };
}
/** Area by triangulating actual offset points: shares no formula with HelmetSurface.area. */
function triangulatedArea(h: HelmetSurface, offset: number, nAz = 360, nEl = 90): number {
  const P = Array.from({ length: nEl + 1 }, (_, j) => Array.from({ length: nAz }, (_, i) => { const az = (i * 360) / nAz - 180, e = h.edgeElevation(az); return h.at(dirOf(az, e + ((90 - e) * j) / nEl), offset).p; }));
  let s = 0; for (let j = 0; j < nEl; j++) for (let i = 0; i < nAz; i++) { const a = P[j]![i]!, b = P[j]![(i + 1) % nAz]!, c = P[j + 1]![i]!, d = P[j + 1]![(i + 1) % nAz]!; s += len(cross(sub(b, a), sub(c, a))) / 2 + len(cross(sub(b, d), sub(c, d))) / 2; } return s / 100;
}

// ── self-check on shapes of known area ───────────────────────────────────────
function selfCheck(real: (Sample & { i: number })[], fit: Fit, bowl: { c: number[]; s: number[] }) {
  const c: V3 = [0, 0, -55], fib = Array.from({ length: 12000 }, (_, i) => { const w = 1 - (2 * (i + 0.5)) / 12000, a = i * 2.399963229728653, q = Math.sqrt(1 - w * w); return [q * Math.cos(a), q * Math.sin(a), -w] as V3; }).filter((d) => azElOf(d)[1] > -50);
  // distance from c along d to the ellipsoid centred at o
  const ray = (d: V3, ax: V3, o: V3) => { const u = sub(c, o); let A = 0, B = 0, C = -1; for (let k = 0; k < 3; k++) { A += (d[k]! / ax[k]!) ** 2; B += (d[k]! * u[k]!) / ax[k]! ** 2; C += (u[k]! / ax[k]!) ** 2; } return (-B + Math.sqrt(B * B - A * C)) / A; };
  const make = (S: Sample[], sym = false, robust = false) => new HelmetSurface({ symmetric: sym, degree: CHOICES.degree, centre: c, coef: fitHarmonics(S, CHOICES.degree, CHOICES.lambda, sym, robust).coef, edgeCos: bowl.c, edgeSin: bowl.s });
  const above = (h: HelmetSurface, mm: number, off = 0) => { let s = 0; for (const q of h.nodes(180, (az) => h.elevationAtHeight(az, mm))) s += h.at(q.d, off).areaPerSr * q.sr; return s / 100; };
  const out: { test: string; known: number; got: number; errorPct: number }[] = [], put = (test: string, known: number, got: number, n = 2) => out.push({ test, known: round(known, n), got: round(got, n), errorPct: round((100 * (got - known)) / known, 3) });
  // sphere, radius 100, centre 4 mm off in x, 3 in y, 5 in z
  const so: V3 = [4, 3, -60], sph = make(fib.map((d) => ({ d, r: ray(d, [100, 100, 100], so), w: 1 })));
  put("sphere R 100: cap more than 20 mm above z = 0, cm²", (2 * Math.PI * 100 * 140) / 100, above(sph, 20));
  put("same cap, 14.75 mm offset (R 114.75), cm²", (2 * Math.PI * 100 * 140 * 1.1475 ** 2) / 100, above(sph, 20, 14.75));
  let e1 = 0; for (const q of sph.nodes(60)) { const g = sph.at(q.d); e1 = Math.max(e1, Math.abs(g.k1 * 100 - 1), Math.abs(g.k2 * 100 - 1)); }
  out.push({ test: "sphere: worst curvature error inside the edge, %", known: 0, got: round(100 * e1, 3), errorPct: round(100 * e1, 3) });
  // the documented ellipsoid, upper half. Reference by Gauss-Legendre in its own angles; that reference is itself checked on a spheroid with a closed form
  const half = (a: number, b: number, k: number) => { const n = 720; let s = 0; for (let i = 0; i < n; i++) { const f = (2 * Math.PI * (i + 0.5)) / n; for (const [x, w] of GL) { const t = (Math.PI / 4) * (x + 1); s += w * (Math.PI / 4) * ((2 * Math.PI) / n) * Math.sin(t) * Math.sqrt((b * k * Math.sin(t) * Math.cos(f)) ** 2 + (a * k * Math.sin(t) * Math.sin(f)) ** 2 + (a * b * Math.cos(t)) ** 2); } } return s / 100; };
  const ec = Math.sqrt(1 - (100 / 150) ** 2); put("reference quadrature on a prolate spheroid 100/100/150, closed form, cm²", (Math.PI * 100 ** 2 * (1 + (150 / (100 * ec)) * Math.asin(ec))) / 100, half(100, 100, 150));
  const ell = make(fib.map((d) => ({ d, r: ray(d, [133.5, 114.5, 157], [0, 0, 0]), w: 1 }))); put("documented ellipsoid 133.5/114.5/157: half above its rim plane, cm²", half(133.5, 114.5, 157), above(ell, 0));
  // helmet-sized ellipsoid, seen only where the scan saw the helmet, with the scan's own residuals (yoke and all) added as noise
  const ax: V3 = [118, 92, 100], o: V3 = [0, 0, -50], truth = (d: V3) => ray(d, ax, o);
  const noisy = make(real.map((s, i) => ({ d: s.d, r: truth(s.d) + fit.residual[i]!, w: s.w })), false, true), T = { at: (d: V3) => truth(d) };
  let known = 0; for (const q of noisy.nodes(360)) { const r = T.at(q.d), p: V3 = [c[0] + q.d[0] * r - o[0], c[1] + q.d[1] * r - o[1], c[2] + q.d[2] * r - o[2]], n = unit([p[0] / ax[0] ** 2, p[1] / ax[1] ** 2, p[2] / ax[2] ** 2]); known += ((r * r) / dot(n, q.d)) * q.sr; }
  put("ellipsoid 118/92/100 sampled at the scan's own points with the scan's own residuals, above the real edge, cm²", known / 100, noisy.area());
  // curvature under the same noise
  let sq = 0, w = 0; const E: V3 = ax; for (const q of noisy.nodes(60)) { const r = truth(q.d), p: V3 = [q.d[0] * r + c[0] - o[0], q.d[1] * r + c[1] - o[1], q.d[2] * r + c[2] - o[2]], g = Math.hypot(p[0] / E[0] ** 2, p[1] / E[1] ** 2, p[2] / E[2] ** 2), tr = 1 / E[0] ** 2 + 1 / E[1] ** 2 + 1 / E[2] ** 2, qf = p[0] ** 2 / E[0] ** 6 + p[1] ** 2 / E[1] ** 6 + p[2] ** 2 / E[2] ** 6, H = (tr / g - qf / g ** 3) / 2, G = noisy.at(q.d); sq += ((G.k1 + G.k2) / 2 - H) ** 2 * q.sr; w += q.sr; }
  out.push({ test: "same: rms error of mean curvature, 1/mm (about 0.0098 typical)", known: 0, got: round(Math.sqrt(sq / w), 5), errorPct: round((100 * Math.sqrt(sq / w)) / 0.0098, 1) });
  // scale factors: a unit sphere stretched into the documented ellipsoid has a known area and known crown curvatures (h/b², h/l²)
  const ball = new HelmetSurface({ symmetric: true, degree: 0, centre: [0, 0, 0], coef: [1], edgeCos: [0], edgeSin: [0] }, { length: 133.5, breadth: 114.5, height: 157 }), top = ball.at([0, 0, -1]);
  put("scale factors: unit sphere stretched to 133.5/114.5/157, upper half, cm²", half(133.5, 114.5, 157), ball.area());
  put("same: tighter curvature at the crown, 1/mm", 157 / 114.5 ** 2, top.k1, 6); put("same: flatter curvature at the crown, 1/mm", 157 / 133.5 ** 2, top.k2, 6);
  return out;
}
const GL: [number, number][] = (() => { const n = 64; return Array.from({ length: n }, (_, i) => { let x = Math.cos((Math.PI * (i + 0.75)) / (n + 0.5)), dp = 0; for (let it = 0; it < 50; it++) { let a = 1, b = 0; for (let j = 0; j < n; j++) { const t = b; b = a; a = ((2 * j + 1) * x * b - j * t) / (j + 1); } dp = (n * (x * a - b)) / (x * x - 1); x -= a / dp; } return [x, 2 / ((1 - x * x) * dp * dp)] as [number, number]; }); })();

// ── the run ──────────────────────────────────────────────────────────────────
export async function run(): Promise<void> {
  const args = process.argv.slice(2); if (args.some((a) => a !== "--check")) { console.error("unknown argument; this script takes --check or nothing"); process.exit(2); }
  const old = JSON.parse(readFileSync(join(ROOT, "hardware/np_helmet_surface.json"), "utf8")), F = old.frameInScanCoords;
  const orth = (): Rigid => { const x = unit(F.forward), z = unit(sub(F.down, [0, 1, 2].map((k) => x[k]! * dot(F.down, x)) as V3)); return { originMm: F.originMm, rows: [x, cross(z, x), z] }; }; // the stored axes are rounded to 4 places
  const T0 = orth(), scan = await loadScan(), { T, log } = align(scan, T0), mesh = move(scan, T), c = CHOICES.startCentre, P = prepare(mesh, c);
  const S = samples(mesh, P.skin, c, curve(P.bowl)), W = S.reduce((a, s) => a + s.w, 0);
  const evenEdge = { c: P.bowl.c, s: P.bowl.s.map(() => 0) };
  const build = (sym: boolean, X: Sample[] = S, L = CHOICES.degree, lam = CHOICES.lambda, robust = true) => { const fit = fitHarmonics(X, L, lam, sym, robust), e = sym ? evenEdge : P.bowl; return { fit, h: new HelmetSurface({ symmetric: sym, degree: L, centre: c, coef: fit.coef.map((v) => round(v, 6)), edgeCos: e.c.map((v) => round(v, 5)), edgeSin: e.s.map((v) => round(v, 5)) }) }; };
  const all = build(false), sym = build(true);
  const stats = (f: Fit) => { const a = S.map((s, i) => ({ v: Math.abs(f.residual[i]!), w: s.w })), w = S.reduce((q, s, i) => q + s.w * f.weight[i]!, 0), p = spread(a, [0.5, 0.9, 0.95]);
    return { rmsAllMm: round(Math.sqrt(S.reduce((q, s, i) => q + s.w * f.residual[i]! ** 2, 0) / W), 2), rmsWeightedMm: round(Math.sqrt(S.reduce((q, s, i) => q + s.w * f.weight[i]! * f.residual[i]! ** 2, 0) / w), 2), medianAbsMm: round(p[0]!, 2), p90AbsMm: round(p[1]!, 2), p95AbsMm: round(p[2]!, 2), rejectedShare: round(S.reduce((q, s, i) => q + (f.weight[i] === 0 ? s.w : 0), 0) / W, 3) }; };

  // coverage: how many accepted scan vertices lie within 10 mm of the fitted point
  const cell = new Map<string, number[]>(), key = (p: V3) => p.map((v) => Math.floor(v / 10)).join();
  S.forEach((s, i) => { const k = key(mesh.v[s.i]!); (cell.get(k) ?? cell.set(k, []).get(k)!).push(i); });
  const near = (p: V3) => { let used = 0, any = 0; const b = p.map((v) => Math.floor(v / 10)); for (let x = -1; x <= 1; x++) for (let y = -1; y <= 1; y++) for (let z = -1; z <= 1; z++) for (const i of cell.get([b[0]! + x, b[1]! + y, b[2]! + z].join()) ?? []) if (len(sub(mesh.v[S[i]!.i]!, p)) < 10) { any++; if (all.fit.weight[i]! > 0.1) used++; } return { used, any }; };
  // hidden: the inner skin met here stands off the fit by more than the fit's own rejection limit
  const rejectedAt = (az: number, el: number) => { const h = P.skin[Math.floor(el - EL0) * 360 + Math.floor(az + 180)]; return !!h && Math.abs(h.r - all.h.radius(dirOf(az, el))) > CHOICES.tukey * all.fit.scale; };
  const cover = { measured: 0, thin: 0, hidden: 0, extrapolated: 0 }, map: { az: number; el: number; cls: number; res: number | null }[] = [];
  for (let el = -34; el < 90; el += 2) for (let az = -180; az < 180; az += 2) { const e = el + 1, a = az + 1; if (e < all.h.edgeElevation(a)) continue; const d = dirOf(a, e), g = all.h.at(d), ray = rejectedAt(a, e), n = near(g.p), cls = ray ? 2 : n.used >= 10 ? 0 : n.used >= 1 ? 1 : 3; const da = g.areaPerSr * (2 * RAD) ** 2 * Math.cos(e * RAD); cover[(["measured", "thin", "hidden", "extrapolated"] as const)[cls]!] += da / 100; const h = P.skin[Math.floor(e - EL0) * 360 + Math.floor(a + 180)]; map.push({ az, el, cls, res: h ? h.r - all.h.radius(d) : null }); }
  const coverTotal = cover.measured + cover.thin + cover.hidden + cover.extrapolated;

  // front extension: inner skin between the bowl's edge and the lip, straight from the facets
  let ext = 0, rawBowl = 0; for (let j = 0; j < NEL; j++) for (let i = 0; i < 360; i++) { const h = P.skin[j * 360 + i], el = j + EL0 + 0.5, az = i - 179.5; if (!h || h.facing < CHOICES.facing) continue; const da = ((h.r * h.r) / h.facing) * RAD * RAD * Math.cos(el * RAD) / 100; if (el >= curve(P.bowl)(az)) rawBowl += da; else if (el >= curve(P.lip)(az)) ext += da; }

  const areas = (h: HelmetSurface) => Object.fromEntries(Object.entries(STATIONS).map(([k, s]) => [k, { offsetMm: [s.lo, s.mid, s.hi], areaCm2: [s.lo, s.mid, s.hi].map((d) => round(h.area(d))) }]));
  const A0 = sym.h.area(), A1 = sym.h.area(STATIONS.tileBack.mid);
  // sensitivity: each row is one choice changed. Every third vertex, against the same thinning at the chosen settings
  const X = S.filter((_, i) => i % 3 === 0), hw = (s: Sample) => { const [az, el] = azElOf(s.d); return az > -40 && az < 38 && el > -12 && el < 55; };
  const edgeShift = (mm: number) => { const e = (az: number) => sym.h.edgeElevation(az) + mm / (sym.h.radius(dirOf(az, sym.h.edgeElevation(az))) * RAD); return [sym.h.area(0, e), sym.h.area(STATIONS.tileBack.mid, e)]; };
  const ref = build(true, X), pair = (h: HelmetSurface) => [h.area(), h.area(STATIONS.tileBack.mid)], r0 = pair(ref.h);
  const sens: { change: string; scalpPct: number; socketPct: number; shapeRmsMm?: number; r1MedianMm?: number }[] = [];
  const tryFit = (change: string, h: HelmetSurface) => { const p = pair(h); let q = 0, w = 0; const rows: { v: number; w: number }[] = []; for (const n of ref.h.nodes(60)) { q += (h.radius(n.d) - ref.h.radius(n.d)) ** 2 * n.sr; w += n.sr; const g = h.at(n.d); rows.push({ v: g.k1, w: n.sr }); } sens.push({ change, scalpPct: round(100 * (p[0]! / r0[0]! - 1), 2), socketPct: round(100 * (p[1]! / r0[1]! - 1), 2), shapeRmsMm: round(Math.sqrt(q / w), 2), r1MedianMm: round(1 / spread(rows, [0.5])[0]!, 0) }); };
  tryFit("none (chosen settings)", ref.h);
  for (const L of [4, 6, 10, 12]) tryFit(`degree ${L}`, build(true, X, L).h);
  tryFit("smoothing ÷ 10", build(true, X, 8, 1e-7).h); tryFit("smoothing × 10", build(true, X, 8, 1e-5).h);
  tryFit("front hardware region cut out by hand", build(true, X.filter((s) => !hw(s))).h);
  const cut = build(true, X.filter((s) => !hw(s))).h; let hq = 0, hn = 0, hm = 0, hA = 0; for (const n of ref.h.nodes(120)) if (hw({ d: n.d, r: 0, w: 0 })) { const q = cut.radius(n.d) - ref.h.radius(n.d); hq += q * q * n.sr; hn += n.sr; hA += (ref.h.at(n.d).areaPerSr * n.sr) / 100; hm = Math.max(hm, Math.abs(q)); }
  tryFit("no outlier rejection (hardware kept in)", build(true, X, 8, 1e-6, false).h);
  for (const mm of [5, -5]) { const e = edgeShift(mm); sens.push({ change: `edge moved ${mm > 0 ? "up" : "down"} 5 mm`, scalpPct: round(100 * (e[0]! / A0 - 1), 2), socketPct: round(100 * (e[1]! / A1 - 1), 2) }); }
  // one-sigma-style budget, combined as a root sum of squares
  const big = (f: (s: (typeof sens)[number]) => boolean, k: "scalpPct" | "socketPct") => Math.max(...sens.filter(f).map((s) => Math.abs(s[k])));
  const isFit = (s: { change: string }) => /^degree (6|10|12)|smoothing|by hand/.test(s.change), isEdge = (s: { change: string }) => /^edge/.test(s.change);
  const budget = (["scalpPct", "socketPct"] as const).map((k) => { const rows = { scalePct: 4, edgePct: big(isEdge, k), fitPct: big(isFit, k), leftRightPct: round(Math.abs(100 * (all.h.area(k === "scalpPct" ? 0 : STATIONS.tileBack.mid) / (k === "scalpPct" ? A0 : A1) - 1)), 2) }; return { ...rows, totalPct: round(Math.hypot(...Object.values(rows)), 1) }; });

  // the ear cut-out from the lip itself, both sides; and the wall that would fill everything between the bowl edge and the resting plane
  const lipAt = (az: number) => { const i = Math.round(az + 179.5), el = P.edge.lip[i]!, h = P.skin[(el - EL0) * 360 + i]!; return dirOf(i - 179.5, el).map((v, k) => v * h.r + c[k]!) as V3; };
  const ear = ([1, -1] as const).map((s) => { let b = lipAt(90 * s); for (let a = 35; a <= 145; a++) { const p = lipAt(a * s); if (p[2] < b[2]) b = p; } return { heightMm: round(-b[2]), xMm: round(b[0], 0) }; });
  const E = sym.h.edge(720); let wall = 0; E.forEach((p, i) => { const q = E[(i + 1) % 720]!; wall += (Math.hypot(q[0] - p[0], q[1] - p[1]) * -(p[2] + q[2])) / 200; });
  const sock = JSON.parse(readFileSync(join(ROOT, "hardware/np_socket_map_v1.json"), "utf8")).sockets as { id: number; xMm: number; yMm: number; zMm: number }[], M1 = { originMm: toBody(T0, T.originMm), rows: T.rows.map((r) => [0, 1, 2].map((k) => dot(r, T0.rows[k]!))) } as Rigid;
  const off = sock.map((q) => { const p = toBody(M1, [q.xMm, q.yMm, q.zMm]), d = unit(sub(p, c)); return { id: q.id, inside: all.h.inBounds(d), gap: Math.abs(len(sub(p, c)) - all.h.radius(d)) }; });

  // left against right, on the as-measured version
  let lr = 0, lw = 0, lm = 0; for (const n of sym.h.nodes(90)) { const q = all.h.radius(n.d) - all.h.radius([n.d[0], -n.d[1], n.d[2]]); lr += q * q * n.sr; lw += n.sr; lm = Math.max(lm, Math.abs(q)); }

  // the documented ellipsoid against the fit, both from the origin of this frame
  const ax: V3 = [133.5, 114.5, 157], de: { v: number; w: number }[] = []; for (const n of sym.h.nodes(90)) { const g = sym.h.at(n.d), r = len(g.p), u = unit(g.p); if (u[2] > 0) continue; de.push({ v: r - 1 / Math.hypot(u[0] / ax[0], u[1] / ax[1], u[2] / ax[2]), w: g.areaPerSr * n.sr }); }
  const dq = spread(de, [0, 0.05, 0.5, 0.95, 1]).map((v) => round(v)), dW = de.reduce((a, q) => a + q.w, 0);

  // the 5° grid in np_helmet_surface.json against the raw facets, from its own origin
  const m0 = move(scan, T0), g0 = innerSkin(raster(m0, [0, 0, 0])), rAt = (a: number, e: number) => old.radiusMm[`${((a + 180) % 360) - 180},${e}`]?.r ?? old.radiusMm[`${((a + 180) % 360) - 180},${e - 5}`].r;
  const grid = { areaCm2: 0, noInnerSkinCm2: 0, offBy5mmCm2: 0, cellsMarkedInterpolated: 0, ofWhichFacetPresent: 0 };
  for (let a = -180; a < 180; a += 5) for (let e = 0; e < 90; e += 5) { const q = ([[a, e], [a + 5, e], [a + 5, e + 5], [a, e + 5]] as const).map(([x, y]) => { const r = rAt(x, Math.min(y, 90)); return dirOf(x, y).map((v) => v * r) as V3; }), ar = (len(cross(sub(q[1]!, q[0]!), sub(q[2]!, q[0]!))) + len(cross(sub(q[2]!, q[0]!), sub(q[3]!, q[0]!)))) / 200; grid.areaCm2 += ar; const h = g0[Math.floor(e + 2.5 - EL0) * 360 + Math.floor(a + 2.5 + 180)], r = (rAt(a, e) + rAt(a + 5, e) + rAt(a, e + 5) + rAt(a + 5, e + 5)) / 4; if (!h || h.facing < CHOICES.facing) grid.noInnerSkinCm2 += ar; else if (Math.abs(h.r - r) > 5) grid.offBy5mmCm2 += ar; }
  for (const k in old.radiusMm) if (!old.radiusMm[k].measured) { grid.cellsMarkedInterpolated++; const [a, e] = k.split(",").map(Number) as [number, number], h = g0[Math.min(NEL - 1, e - EL0) * 360 + ((a + 180) % 360)]; if (h && h.facing > CHOICES.facing) grid.ofWhichFacetPresent++; }
  for (const k of ["areaCm2", "noInnerSkinCm2", "offBy5mmCm2"] as const) grid[k] = round(grid[k]);

  // every helmet facet, inside and out: how large can a "full mesh" total be? The table is the plane under the crown
  const far = mesh.v.filter((v) => Math.hypot(v[0], v[1]) > 175 && Math.hypot(v[0], v[1]) < 260 && v[2] < -100); let pl = [0, 0, 0], keep = far;
  for (let it = 0; it < 6; it++) { const M = new Float64Array(9), b = new Float64Array(3); for (const v of keep) { const r = [1, v[0], v[1]]; for (let p = 0; p < 3; p++) { b[p]! += r[p]! * v[2]; for (let q = 0; q <= p; q++) M[p * 3 + q]! += r[p]! * r[q]!; } } pl = [...cholesky(M, b, 3)]; keep = far.filter((v) => Math.abs(v[2] - pl[0]! - pl[1]! * v[0] - pl[2]! * v[1]) < 6); }
  let full = 0; for (let t = 0; t < mesh.area.length; t++) { const p = mesh.v[mesh.f[3 * t]!]!; if (len(sub(p, c)) < 175 && p[2] - pl[0]! - pl[1]! * p[0] - pl[2]! * p[1] > 8) full += mesh.area[t]! / 100; }

  // lip and planes
  const lip3 = P.edge.lip.map((el, i) => { const h = P.skin[(el - EL0) * 360 + i]!; return dirOf(i - 179.5, el).map((v, k) => v * h.r + c[k]!) as V3; }), M = new Float64Array(9), b = new Float64Array(3); for (const v of lip3) { const r = [1, v[0], v[1]]; for (let p = 0; p < 3; p++) { b[p]! += r[p]! * v[2]; for (let q = 0; q <= p; q++) M[p * 3 + q]! += r[p]! * r[q]!; } }
  const lsq = cholesky(M, b, 3), eH = (h: HelmetSurface, az: number) => -h.at(dirOf(az, h.edgeElevation(az))).p[2], outX = mesh.v.filter((v) => len(sub(v, c)) < 175 && v[2] - pl[0]! - pl[1]! * v[0] - pl[2]! * v[1] > 8);
  const oldOrigin = toBody(T, F.originMm), crown = Math.max(...Array.from(sym.h.nodes(36), (n) => -sym.h.at(n.d).p[2]), -sym.h.at([0, 0, -1]).p[2]), lipFloor = (az: number) => curve(P.lip)(az);
  const lipHalf = Math.max(...outX.map((v) => v[1])) - Math.min(...outX.map((v) => v[1])), lipLong = Math.max(...outX.map((v) => v[0])) - Math.min(...outX.map((v) => v[0]));

  const result = {
    _generator: "hardware/design/cad/skeleton/surface.ts", _status: "PROVISIONAL: a consumer-LiDAR scan of a reference helmet, not NeurOne CAD. See surface-report.md", _units: "mm, deg, cm²; frame in the header of surface.ts",
    frame: { scanToBody: T, mapToBody: { originMm: toBody(T0, T.originMm).map((v) => round(v, 4)), rows: T.rows.map((r) => [0, 1, 2].map((k) => round(dot(r, T0.rows[k]!), 7))) }, alignment: log, oldOriginInThisFrame: oldOrigin.map((v) => round(v)), lipLeastSquaresPlane: { tiltForwardDeg: round(Math.atan(lsq[1]!) / RAD, 2), tiltRightDeg: round(Math.atan(lsq[2]!) / RAD, 2), heightAtOriginMm: round(-lsq[0]!) } },
    fits: { measured: all.h.f, symmetric: sym.h.f }, choices: CHOICES,
    residuals: { samples: S.length, measured: stats(all.fit), symmetric: stats(sym.fit), edgeRmsDeg: { bowl: round(P.bowl.rms, 2), lip: round(P.lip.rms, 2) }, leftRight: { rmsMm: round(Math.sqrt(lr / lw), 2), maxMm: round(lm) } },
    coverage: { measuredCm2: round(cover.measured), thinCm2: round(cover.thin), hiddenByHardwareCm2: round(cover.hidden), extrapolatedCm2: round(cover.extrapolated), measuredShare: round(cover.measured / coverTotal, 3) },
    areas: { measured: areas(all.h), symmetric: areas(sym.h), aboveHeightSymmetric: [40, 60, 80].map((mm) => ({ heightMm: mm, areaCm2: [0, STATIONS.tileBack.mid].map((d) => round(sym.h.area(d, (az) => Math.max(sym.h.edgeElevation(az), sym.h.elevationAtHeight(az, mm))))) })), rawFacetsBowlCm2: round(rawBowl), frontExtensionCm2: round(ext), triangulatedCheckCm2: [0, STATIONS.tileBack.mid].map((d) => round(triangulatedArea(sym.h, d))), tiles80Cm2: 1108.5, allHelmetFacetsCm2: round(full), wallFromEdgeToRestingPlaneCm2: round(wall) },
    uncertainty: { scalpFace: budget[0], socketPlane: budget[1], sensitivity: sens, frontHardwareRegionMm: { rms: round(Math.sqrt(hq / hn)), max: round(hm), areaCm2: round(hA) } },
    curvature: { scalpFace: curvatures(sym.h, 0, 0), scalpFace20mmInsideEdge: curvatures(sym.h, 0, 20), socketPlane: curvatures(sym.h, STATIONS.tileBack.mid, 0) },
    size: { crownHeightMm: round(crown), edgeHeightMm: { front: round(eH(sym.h, 0)), back: round(eH(sym.h, 180)), side: round(eH(sym.h, 90)) }, earCutOutTop: { right: ear[0], left: ear[1] }, sections: [45, 60, 75, 90].map((q) => section(sym.h, q)), overCrownForeAftMm: round(overCrown(sym.h, 0)), overCrownForeAftToLipMm: round(overCrown(sym.h, 0, lipFloor)), overCrownLateralMm: round(overCrown(sym.h, 90)), helmetOutsideMm: [round(lipLong), round(lipHalf)], tableHeightAtOriginMm: round(-pl[0]!), tablePitchDeg: round(Math.atan(pl[1]!) / RAD, 1) },
    againstEllipsoid: { fitMinusEllipsoidMm: { min: dq[0], p5: dq[1], median: dq[2], p95: dq[3], max: dq[4], rms: round(Math.sqrt(de.reduce((a, q) => a + q.v * q.v * q.w, 0) / dW)) } }, oldGrid: grid, oldSocketMap: { belowBowlEdge: off.filter((q) => !q.inside).map((q) => q.id), insideButOver5mmOffTheFace: off.filter((q) => q.inside && q.gap > 5).map((q) => q.id) },
    selfCheck: selfCheck(S, all.fit, P.bowl),
  };
  const text = JSON.stringify(result, null, 1).replace(/\[\s+([-\d.,\s]+?)\s+\]/g, (_, q: string) => "[" + q.replace(/\s+/g, " ") + "]") + "\n", path = join(HERE, "surface.json");
  const { fits: _f, choices: _c, ...show } = result; console.log(JSON.stringify(show, null, 1).replace(/\[\s+([-\d.,\s]+?)\s+\]/g, (_, q: string) => "[" + q.replace(/\s+/g, " ") + "]"));
  const views: [string, string][] = [["coverage.svg", coverageSvg(map, all.h, curve(P.lip))], ["sections.svg", sectionsSvg(sym.h, mesh, ax)]];
  if (args.includes("--check")) {
    const stale = [["surface.json", text] as [string, string], ...views].filter(([n, t]) => readFileSync(join(HERE, n), "utf8") !== t).map(([n]) => n);
    if (stale.length) { console.error("DIFFERS from the stored file: " + stale.join(", ")); process.exit(1); } console.log("OK: surface.json and both views reproduce exactly");
  } else { writeFileSync(path, text); for (const [n, t] of views) writeFileSync(join(HERE, n), t); }
}
export { loadScan, move, compose, raster, innerSkin, traceEdge, fourier, fitHarmonics, samples, align, prepare, curve, lipLow, EL0, NEL };
