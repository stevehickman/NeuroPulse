#!/usr/bin/env bun
/**
 * What has to touch the scalp, what a gap costs, and which construction copes (program plan decision 7).
 *
 *   bun hardware/design/checks/coupling.ts            run everything, write the drawings and the generated tables of coupling-report.md
 *   bun hardware/design/checks/coupling.ts --check    run everything, write nothing, fail if the stored tables or drawings differ
 *
 * Head model, shells and seating come from headfit.ts, unchanged. Everything here is a calculation: nothing was measured.
 * Values with no source are in ASSUMED and are swept where they matter.
 */
import { readFileSync, writeFileSync, existsSync } from "node:fs";
import { join } from "node:path";
import { GROUPS, Head, LIMITS, NAMED, SHELLS, SITES, people, perimeter, pooledHead, seat, sites1020, type Person, type Pose, type Shell } from "./headfit";

type V3 = [number, number, number];
const HERE = import.meta.dir, RAD = Math.PI / 180, hyp = Math.hypot;
const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const unit = (a: V3): V3 => { const m = hyp(...a) || 1e-9; return [a[0] / m, a[1] / m, a[2] / m]; };
const f1 = (x: number) => (Number.isFinite(x) ? (Math.round(x * 10) / 10).toFixed(1) : "–"), f0 = (x: number) => (Number.isFinite(x) ? String(Math.round(x)) : "–"), f2 = (x: number) => (Number.isFinite(x) ? x.toFixed(2) : "–");

/** From the documents. */
const DOC = {
  tile: 40, field: 35, pitch: 3.8, rings: 5,        // NP-HW-HEXTILE-001 §3, §4.1 (note B §4)
  fieldCm2: 10.61, tileCm2: 13.86,                  // the same
  scalpR: 0.488 + 0.028,                            // NP-OPT-PSF-001 §4.2: 48.8 % diffuse and 2.8 % specular, model, 1064 nm
  psfEdge: 26.2,                                    // NP-OPT-PSF-001 §2.2: resolution floor at the cortex, mm
  podLo: 80, podHi: 120, podTravel: 12,             // hardware-detail.md §4.4
  kAir: 0.026, rScalpCore: 0.035, core: 37,         // NP-THERM-BEZEL-001 §4.2
  budget: 14,                                       // the same: total heat into the scalp, mW/cm²
  scalpDeposit: 0.05,                               // the same: 5 of 100 mW/cm² is left in the scalp
  puckClear: 7,                                     // NET-CAD-01
  netLo: 520, netHi: 620,                           // NP-HW-EEGNET-001 §3.3
};
/** No source. Each is swept, or the report says what it changes. */
const ASSUMED = {
  faceR: 0.4,              // how much light the tile face sends back
  exitMm: 2,               // scale of the sideways travel of light inside the scalp before it comes out (mean 2 x this)
  hairLoss: 0.35,          // middle of the 20 to 50 % quoted by Kwasa et al. 2023
  pd2HalfAngle: 15,        // from the 15° funnel of F-TH-05; the field of view itself is not specified
  calGap: 1,               // the meter is taken as exactly right at the 1 mm bezel on a bald scalp, zone lit
  tipMm: 10,               // pod contact diameter; the documents give none
  lowPuck: 4,              // a thinner electrode than the document's puck
};
const GAPS = [1, 2, 3, 5, 8, 10, 12, 15, 20, 25, 30];

// ── 1. light on a flat scalp ─────────────────────────────────────────────────
const N = 512, DX = 0.5; // 256 mm square
/** In-place radix-2 FFT along one line. */
function fft1(re: Float64Array, im: Float64Array, inv: boolean) {
  const n = re.length;
  for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { let t = re[i]!; re[i] = re[j]!; re[j] = t; t = im[i]!; im[i] = im[j]!; im[j] = t; } }
  for (let len = 2; len <= n; len <<= 1) {
    const a = ((inv ? 2 : -2) * Math.PI) / len, h = len >> 1;
    for (let k = 0; k < h; k++) { const c = Math.cos(a * k), s = Math.sin(a * k); for (let i = k; i < n; i += len) { const j = i + h, x = re[j]! * c - im[j]! * s, y = re[j]! * s + im[j]! * c; re[j] = re[i]! - x; im[j] = im[i]! - y; re[i]! += x; im[i]! += y; } }
  }
  if (inv) for (let i = 0; i < n; i++) { re[i]! /= n; im[i]! /= n; }
}
type Field = { re: Float64Array; im: Float64Array };
function fft2(f: Field, inv = false): Field {
  const re = f.re.slice(), im = f.im.slice(), a = new Float64Array(N), b = new Float64Array(N);
  for (let y = 0; y < N; y++) fft1(re.subarray(y * N, y * N + N), im.subarray(y * N, y * N + N), inv);
  for (let x = 0; x < N; x++) { for (let y = 0; y < N; y++) { a[y] = re[y * N + x]!; b[y] = im[y * N + x]!; } fft1(a, b, inv); for (let y = 0; y < N; y++) { re[y * N + x] = a[y]!; im[y * N + x] = b[y]!; } }
  return { re, im };
}
const kOf = (i: number) => (2 * Math.PI * (i < N / 2 ? i : i - N)) / (N * DX);
/** x K1(x): the exact transform of light crossing a gap from a face that shines evenly in all directions. Abramowitz & Stegun 9.8.7 and 9.8.8. */
function xK1(x: number): number {
  if (x < 1e-6) return 1;
  if (x <= 2) { const t = (x / 3.75) ** 2, I1 = x * (0.5 + t * (0.87890594 + t * (0.51498869 + t * (0.15084934 + t * (0.02658733 + t * (0.00301532 + t * 0.00032411)))))), u = (x / 2) ** 2; return x * Math.log(x / 2) * I1 + (1 + u * (0.15443144 + u * (-0.67278579 + u * (-0.18156897 + u * (-0.01919402 + u * (-0.00110404 - u * 0.00004686)))))); }
  const v = 2 / x; return Math.sqrt(x) * Math.exp(-x) * (1.25331414 + v * (0.23498619 + v * (-0.0365562 + v * (0.01504268 + v * (-0.00780353 + v * (0.00325614 - v * 0.00068245))))));
}
/** Transform of the first crossing for an emitter whose brightness falls as cos^m: m = 1 wide, 4 narrow (half brightness at 33°). */
const cross = (m: 1 | 4, x: number) => (m === 1 ? xK1(x) : (1 + x + (x * x) / 3) * Math.exp(-x));
const HEXC = (n: number): [number, number][] => { const o: [number, number][] = []; for (let q = -n; q <= n; q++) for (let r = Math.max(-n, -q - n); r <= Math.min(n, -q + n); r++) o.push([q, r]); return o; };
const ax = (q: number, r: number, p: number): [number, number] => [p * (q + r / 2), p * (Math.sqrt(3) / 2) * r]; // flat sides face +x and -x
const inHex = (x: number, y: number, flat: number) => { const h = flat / 2, a = Math.abs(x), b = Math.abs(y); return a <= h && a / 2 + (b * Math.sqrt(3)) / 2 <= h; };
const PATCH: Record<string, [number, number][]> = { one: [[0, 0]], two: [[0, 0], ax(1, 0, DOC.tile)], seven: HEXC(1).map(([q, r]) => ax(q, r, DOC.tile)) };
/** Emitters of a patch as a map of face output, 1.0 = average over the lit field. Site 0 is empty on every tile. */
function sourceMap(centres: [number, number][]): Field {
  const re = new Float64Array(N * N), each = (DOC.fieldCm2 * 100) / 90 / (DX * DX);
  for (const [cx, cy] of centres) for (const [q, r] of HEXC(DOC.rings)) {
    if (!q && !r) continue; const [y0, x0] = ax(q, r, DOC.pitch), x = (cx + x0) / DX + N / 2, y = (cy + y0) / DX + N / 2, i = Math.floor(x), j = Math.floor(y), u = x - i, v = y - j;
    for (const [a, b, w] of [[0, 0, (1 - u) * (1 - v)], [1, 0, u * (1 - v)], [0, 1, (1 - u) * v], [1, 1, u * v]] as const) re[(j + b) * N + i + a]! += each * w;
  }
  return { re, im: new Float64Array(N * N) };
}
const SPEC: Record<string, Field> = {};
interface Flat { target: number; peak: number; stay: number; edge: number; pd2Wide: number; pd2Narrow: number; }
/** Irradiance on the scalp from a lit patch, with bounces between scalp and tile faces summed exactly (both taken as wide and flat). */
const DONE = new Map<string, Flat>();
function flat(...a: Parameters<typeof flatRun>): Flat { const k = a.join(); let v = DONE.get(k); if (!v) DONE.set(k, (v = flatRun(...a))); return v; }
function flatRun(patch: string, gap: number, m: 1 | 4, scalpR: number, faceR: number, hairT = 1): Flat {
  const S = (SPEC[patch] ??= fft2(sourceMap(PATCH[patch]!))), B: Field = { re: new Float64Array(N * N), im: new Float64Array(N * N) }; let wide = 0;
  for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) {
    const n = j * N + i, k = hyp(kOf(i), kOf(j)), c1 = cross(m, gap * k), c = xK1(gap * k), blur = (1 + (ASSUMED.exitMm * k) ** 2) ** -1.5, up = scalpR * blur * hairT; // hair crossed on the way down (hairT) and again on the way up
    const e = (c1 * hairT) / (1 - up * hairT * faceR * c * c); B.re[n] = e * (S.re[n]! - up * S.im[n]!); B.im[n] = e * (S.im[n]! + up * S.re[n]!); wide += (i + j) % 2 ? -S.re[n]! * e * up * c : S.re[n]! * e * up * c; // scalp light as the real part, light sent back as the imaginary part
  }
  const both = fft2(B, true), e = both.re, jf = both.im, C = PATCH[patch]!, mid = (N / 2) * N + N / 2;
  let t = 0, nt = 0, inTile = 0, pk = 0;
  for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const x = (i - N / 2) * DX, y = (j - N / 2) * DX, v = e[j * N + i]!; if (v > pk) pk = v; for (const [cx, cy] of C) { if (inHex(x - cx, y - cy, DOC.field)) { t += v; nt++; } if (inHex(x - cx, y - cy, DOC.tile)) inTile += v; } }
  let all = 0; for (const v of e) all += v;
  // edge: 90 to 10 % of the level at the patch centre, along +x, after smoothing over one emitter pitch
  const line: number[] = []; for (let i = N / 2; i < N - 8; i++) { let s = 0; for (let k = -4; k <= 4; k++) for (let y = -8; y <= 8; y++) s += e[(N / 2 + y) * N + i + k]!; line.push(s / 153); }
  let top = 0; const reach = PATCH[patch]!.length > 2 ? 40 : 8; for (let i = 0; i < reach / DX; i++) top += line[i]! / (reach / DX);
  const at = (q: number) => { for (let i = line.length - 2; i >= 0; i--) if (line[i]! >= q * top) return (i + (line[i]! - q * top) / Math.max(1e-9, line[i]! - line[i + 1]!)) * DX; return NaN; };
  const R = Math.max(DX, gap * Math.tan(ASSUMED.pd2HalfAngle * RAD)); let s = 0, ns = 0; const r = Math.ceil(R / DX);
  for (let y = -r; y <= r; y++) for (let x = -r; x <= r; x++) if (hyp(x, y) * DX <= R) { s += jf[mid + y * N + x]!; ns++; }
  return { target: t / nt, peak: pk, stay: inTile / all, edge: at(0.1) - at(0.9), pd2Wide: wide / (N * N), pd2Narrow: s / ns };
}

// ── 2. light in the real gap: shell and head in three dimensions ──────────────
const rng = (seed: number) => () => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const toHead = (s: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD), X = s[0] - q.tx, Z = s[2] - q.tz; return [c * X - n * Z, s[1], n * X + c * Z]; };
const toShell = (h: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD); return [c * h[0] + n * h[2] + q.tx, h[1], -n * h[0] + c * h[2] + q.tz]; };
const step = (p: V3, d: V3, t: number): V3 => [p[0] + d[0] * t, p[1] + d[1] * t, p[2] + d[2] * t];
const shellNormalIn = (sh: Shell, s: V3): V3 => { const h = 0.5, g = (a: V3, b: V3) => sh.level(a) - sh.level(b); return unit([-g([s[0] + h, s[1], s[2]], [s[0] - h, s[1], s[2]]), -g([s[0], s[1] + h, s[2]], [s[0], s[1] - h, s[2]]), -g([s[0], s[1], s[2] + h], [s[0], s[1], s[2] - h])]); };
/** Every tile lit evenly: where the light goes. Output is relative to what leaves the faces. */
function wholeHead(sh: Shell, h: Head, q: Pose, faceR: number, rays = 24000) {
  const rand = rng(7), W = sh.nodes.reduce((a, n) => a + n.w, 0), normals = sh.nodes.map((n) => shellNormalIn(sh, n.s)); let first = 0, total = 0, rim = 0, offScalp = 0;
  const lambert = (n: V3): V3 => { const u = rand(), ph = 2 * Math.PI * rand(), r = Math.sqrt(u), e1 = unit(Math.abs(n[2]) < 0.9 ? [n[1], -n[0], 0] : [0, n[2], -n[1]]), e2: V3 = [n[1] * e1[2] - n[2] * e1[1], n[2] * e1[0] - n[0] * e1[2], n[0] * e1[1] - n[1] * e1[0]], z = Math.sqrt(1 - u); return [0, 1, 2].map((i) => r * Math.cos(ph) * e1[i]! + r * Math.sin(ph) * e2[i]! + z * n[i]!) as V3; };
  const region = [0, 0, 0, 0], emitted = [0, 0, 0, 0], reg = (f: V3) => (f[2] > h.zg + 0.62 * h.c ? 1 : Math.abs(f[1]) / h.b > Math.abs(f[0]) / h.a ? 2 : f[0] > 0 ? 0 : 3);
  let scalp = 0; const rArea = [0, 0, 0, 0];
  for (const n of sh.nodes) { const r = h.nearest(toHead(n.s, q)); if (h.onScalp(r.foot)) { scalp += n.w; rArea[reg(r.foot)]! += n.w; } }
  for (let i = 0; i < rays; i++) {
    let x = rand() * W, j = 0; while (x > sh.nodes[j]!.w && j < sh.nodes.length - 1) x -= sh.nodes[j++]!.w;
    const m = rand() < 0.5 ? -1 : 1; let p: V3 = [sh.nodes[j]!.s[0], m * sh.nodes[j]!.s[1], sh.nodes[j]!.s[2]], nr: V3 = [normals[j]![0], m * normals[j]![1], normals[j]![2]], w = 1; emitted[reg(h.nearest(toHead(p, q)).foot)]! += 1;
    for (let b = 0; b < 6 && w > 0.02; b++) {
      const d = lambert(nr), at = (t: number) => toHead(step(p, d, t), q), F = (t: number) => { const v = at(t); return h.f(...v); };
      let far = 1; while (far < 500 && sh.level(step(p, d, far)) < 1) far *= 1.25; let lo0 = far / 1.25, hi0 = far; for (let k = 0; k < 14; k++) { const c = (lo0 + hi0) / 2; if (sh.level(step(p, d, c)) < 1) lo0 = c; else hi0 = c; } far = lo0;
      let a = 0, c = far; for (let k = 0; k < 24; k++) { const u = a + (c - a) / 3, v = c - (c - a) / 3; if (F(u) < F(v)) c = v; else a = u; }
      if (F((a + c) / 2) < 1) {
        let lo = 0, hi = (a + c) / 2; for (let k = 0; k < 18; k++) { const u = (lo + hi) / 2; if (F(u) < 1) hi = u; else lo = u; }
        const foot = at(lo), on = h.onScalp(foot); if (b === 0 && on) first += w; if (on) { total += w; region[reg(foot)]! += w; } else { offScalp += w; }
        w *= DOC.scalpR; p = toShell(foot, q); const g = unit(h.grad(...foot)), o = toShell([foot[0] + g[0], foot[1] + g[1], foot[2] + g[2]], q); nr = unit([o[0] - p[0], o[1] - p[1], o[2] - p[2]]); p = step(p, nr, 0.05);
      } else { const s = step(p, d, far); if (sh.over(s) < 0) { rim += w; break; } w *= faceR; p = step(p, d, far - 0.05); nr = shellNormalIn(sh, s); }
    }
  }
  return { first: first / rays, total: total / rays, rim: rim / rays, off: offScalp / rays, region: region.map((v, i) => v / Math.max(1, emitted[i]!)), scalpShare: scalp / W };
}

// ── 3. people in shells ──────────────────────────────────────────────────────
const MAIN = GROUPS.filter((g) => g.main), PER = 120, TRAVELS = [12, 16, 20, 25, 30], NINE = SITES.slice(0, 9), HALF = ["Fp2", "F4", "C4", "P4", "Oz"] as const;
const mk = (id: string): Shell => SHELLS.find((s) => s.id === id)!.make();
/** Out along the scalp normal to the shell, as headfit.ts does it. A site above which there is no shell gives over < 0. */
function siteGap(sh: Shell, h: Head, p: V3, q: Pose) { const n = unit(h.grad(...p)); let lo = -15, hi = 95; const at = (t: number) => toShell(step(p, n, t), q); for (let i = 0; i < 14; i++) { const m = (lo + hi) / 2; if (sh.level(at(m)) < 1) lo = m; else hi = m; } return { d: lo, over: sh.over(at(lo)) }; }
const MARKS = new WeakMap<Head, ReturnType<typeof sites1020>>(), marks = (h: Head) => { let m = MARKS.get(h); if (!m) MARKS.set(h, (m = sites1020(h))); return m; };
const gapsAt = (sh: Shell, h: Head, q: Pose) => HALF.map((s) => { const g = siteGap(sh, h, marks(h).pts[s], q); return g.over < 0 ? 99 : g.d; });
/** Area (cm²) of the scalp-facing face by gap, 1 mm bins, last bin 50 and over. */
function hist(sh: Shell, h: Head, q: Pose) { const H = new Array(51).fill(0); for (const n of sh.nodes) { const r = h.nearest(toHead(n.s, q)); if (h.onScalp(r.foot)) H[Math.min(50, Math.max(0, Math.floor(r.d)))] += n.w; } return H as number[]; }
/** Closest seating (by average gap) that leaves at least `need` mm under every electrode the shell covers. The shell is lifted off the head to get it. */
function lift(sh: Shell, h: Head, q0: Pose, need: number): { q: Pose; mean: number; up: number } | null {
  const hair = h.grown(1.3); let best: { q: Pose; mean: number; up: number } | null = null;
  for (const dp of [-6, -3, 0, 3, 6]) for (const dx of [-8, -4, 0, 4, 8]) {
    const pitch = q0.pitch + dp, tx = q0.tx + dx; if (pitch < sh.pitch[0] || pitch > sh.pitch[1]) continue;
    for (let up = -4; up <= 30; up++) {
      const q = { pitch, tx, tz: q0.tz - up }; if (up < 0 && !dp && !dx) continue;
      const low = Math.min(...gapsAt(sh, h, q)); if (low < need) { up += Math.max(0, Math.floor((need - low) / 2) - 1); continue; } // no gap can open faster than about 1 mm per mm of lift, so half the shortfall is safe to skip
      if (sh.nodes.some((n) => hair.f(...toHead(n.s, q)) < 1)) continue;
      let s = 0, W = 0; for (const n of sh.nodes) { const r = h.rough(...toHead(n.s, q)); s += r * n.w; W += n.w; } const mean = s / W; if (!best || mean < best.mean) best = { q, mean, up }; break;
    }
  }
  return best;
}
/** How far from the true site an electrode fixed in the shell lands. Each fixed point is where the site falls for the pooled median head, tile-closest seating. */
const FIXED = new Map<Shell, V3[]>();
function miss(sh: Shell, h: Head, q: Pose): number[] {
  let F = FIXED.get(sh); if (!F) { const m = headOf(pooledHead(0.5)), qm = seat(sh, m).tiles; F = HALF.map((s) => { const p = marks(m).pts[s], g = siteGap(sh, m, p, qm), n = unit(m.grad(...p)); return toShell(step(p, n, g.d), qm); }); FIXED.set(sh, F); }
  return F.map((s, i) => { const a = h.nearest(toHead(s, q)).foot, b = marks(h).pts[HALF[i]!]; return hyp(a[0] - b[0], a[1] - b[1], a[2] - b[2]); });
}
const raised = (q: Pose, up: number): Pose => ({ ...q, tz: q.tz - up });
interface Rec { off: number[][]; miss: number[]; missUp: number[]; g: string; C: number; in: boolean; tiles: number[]; eeg: number[][]; H: number[]; lift: ({ H: number[]; up: number } | null)[] }
const headOf = (q: Person) => new Head(q.L, q.B, q.H, q.p);
const POP_SHELLS: { id: string; T: number[]; lift: number[] }[] = [{ id: "present", T: TRAVELS, lift: [DOC.puckClear, ASSUMED.lowPuck] }, { id: "L104B94", T: TRAVELS, lift: [DOC.puckClear, ASSUMED.lowPuck] }, { id: "small60", T: [12, 16], lift: [DOC.puckClear, ASSUMED.lowPuck] }, { id: "one99", T: [12, 16], lift: [DOC.puckClear, ASSUMED.lowPuck] }];
function person(sh: Shell, spec: (typeof POP_SHELLS)[number], g: string, q: Person): Rec {
  const h = headOf(q), eeg: number[][] = [], off: number[][] = []; let t: Pose | null = null, reach = -99;
  for (const T of spec.T) { LIMITS.podTravel = T; const s = seat(sh, h); t = s.tiles; reach = s.reach; eeg.push(gapsAt(sh, h, s.eeg)); off.push(gapsAt(sh, h, raised(s.eeg, 5))); } LIMITS.podTravel = 12;
  const inn = reach >= 5.7; return { off, miss: miss(sh, h, t!), missUp: miss(sh, h, raised(t!, 5)), g, C: q.C, in: inn, tiles: gapsAt(sh, h, t!), eeg, H: hist(sh, h, t!), lift: spec.lift.map((c) => { if (!inn) return null; const l = lift(sh, h, t!, c); return l && { H: hist(sh, h, l.q), up: l.up }; }) };
}
if (process.argv.includes("--worker")) {
  const [i, n] = process.argv[process.argv.indexOf("--worker") + 1]!.split("/").map(Number) as [number, number], out: Record<string, [number, Rec][]> = {}; let k = 0;
  for (const s of POP_SHELLS) { const sh = mk(s.id); out[s.id] = []; for (const g of MAIN) people(g, PER).forEach((q) => { if (k++ % n === i) out[s.id]!.push([k, person(sh, s, g.id, q)]); }); }
  await Bun.write(Bun.stdout, JSON.stringify(out)); process.exit(0);
}
async function population(): Promise<Record<string, Rec[]>> {
  const n = Math.max(2, Math.min(10, navigator.hardwareConcurrency)); const parts = await Promise.all(Array.from({ length: n }, async (_, i) => { const p = Bun.spawn([process.execPath, import.meta.path, "--worker", `${i}/${n}`], { stdout: "pipe", stderr: "inherit" }); const t = await new Response(p.stdout).text(); if (await p.exited) throw new Error("worker failed"); return JSON.parse(t) as Record<string, [number, Rec][]>; }));
  return Object.fromEntries(POP_SHELLS.map((s) => [s.id, parts.flatMap((p) => p[s.id]!).sort((a, b) => a[0] - b[0]).map((x) => x[1])]));
}
const pct = (r: Rec[], ok: (x: Rec) => boolean) => (100 * r.filter(ok).length) / r.length;
const quant = (v: number[], p: number) => { const s = [...v].sort((a, b) => a - b); return s[Math.round(p * (s.length - 1))]!; };
const meanH = (H: number[], shift = 0) => { let a = 0, s = 0; H.forEach((w, i) => { a += w; s += w * Math.max(1, i + 0.5 - shift); }); return s / Math.max(1e-9, a); };
const shareH = (H: number[], lim: number, shift = 0) => { let a = 0, s = 0; H.forEach((w, i) => { a += w; if (i + 0.5 - shift <= lim) s += w; }); return (100 * s) / Math.max(1e-9, a); };
const avg = (v: number[]) => v.reduce((a, b) => a + b, 0) / Math.max(1, v.length);

// ── 4. tables ────────────────────────────────────────────────────────────────
const out: string[] = []; const say = (...l: string[]) => out.push(...l, "");
const table = (head: string[], rows: (string | number)[][]) => say(["| " + head.join(" | ") + " |", "|" + head.map((_, i) => (i ? "---:" : "---")).join("|") + "|", ...rows.map((r) => "| " + r.join(" | ") + " |")].join("\n"));

function light() {
  const R = DOC.scalpR, F = ASSUMED.faceR; const run = (p: string, g: number, m: 1 | 4 = 1, r = R, f = F, h = 1) => flat(p, g, m, r, f, h);
  say("### T1. Light reaching the lit area of scalp, against gap", "Average over the lit fields, as a percentage of what leaves the tile face (per unit area). Bald scalp. Bounces included unless the column says so.");
  table(["Gap (mm)", "One tile", "Two tiles", "Seven tiles", "Seven, no bounces", "Seven, narrow emitters", "One tile, narrow emitters", "Edge of a seven-tile zone, 10–90 % (mm)", "Light landing outside one tile (%)"],
    GAPS.map((g) => { const a = run("one", g), b = run("two", g), c = run("seven", g), n = run("seven", g, 1, 0, 0), d = run("seven", g, 4), e = run("one", g, 4); return [g, f0(100 * a.target), f0(100 * b.target), f0(100 * c.target), f0(100 * n.target), f0(100 * d.target), f0(100 * e.target), f0(c.edge), f0(100 * (1 - a.stay))]; }));
  const fill = DOC.fieldCm2 / DOC.tileCm2;
  say("### T2. Every tile lit: average over the scalp by bounce strength", "Wide flat array. The average does not depend on the gap. Percentage of face output; 77 is what arrives with no bounces, because the dark seams are averaged in.");
  table(["Scalp sends back", "Face sends back 20 %", "Face sends back 40 %", "Face sends back 80 %"], [0.3, R, 0.65].map((s) => [f0(100 * s) + " %", ...[0.2, 0.4, 0.8].map((q) => f0((100 * fill) / (1 - s * q)))]));
  say("### T3. The same in the real gap, with curved shell and head", "Ray trace, 24,000 rays, every tile lit, tile-closest seating, face sends back 40 %.");
  const rows: (string | number)[][] = [];
  for (const [id, lab] of [["present", "Present"], ["L104B94", "4 % longer, 6 % narrower"], ["one99", "Head-shaped, one size"]] as const) { const sh = mk(id); for (const k of ["small: Chinese women, 5th percentile", "median: US Army men", "large: US Army men, 90th percentile"]) { const h = headOf(NAMED[k]!()), s = seat(sh, h), w = wholeHead(sh, h, s.tiles, F); rows.push([lab, k, f1(meanH(hist(sh, h, s.tiles))), f0(100 * w.first), f0(100 * w.total), f0(100 * w.rim), f0(100 * w.off), w.region.map((v) => f0(100 * v)).join(" / ")]); } }
  table(["Shell", "Head", "Mean gap (mm)", "Lands on scalp first time (%)", "With bounces (%)", "Leaves at the rim (%)", "Lands below the scalp edge (%)", "By region: front / crown / sides / rear (%)"], rows);
  say("### T4. Hair", "Seven tiles lit at 10 mm. Loss is per pass; light returning from the scalp crosses the hair again.");
  table(["Hair takes per pass", "Reaches scalp (% of face output)", "Return to PD2, against bald"], [0, 0.2, ASSUMED.hairLoss, 0.5, 0.976].map((l) => { const a = run("seven", 10, 1, R, F, 1 - l), b = run("seven", 10); return [f0(100 * l) + " %", f0(100 * a.target), f2(a.pd2Wide / b.pd2Wide)]; }));
  const cal = run("seven", ASSUMED.calGap);
  say("### T5. What the dose meter would report", `The shipped formula works out to reported ∝ PD1² ÷ PD2. PD1 is held constant. The meter is taken as exactly right for a seven-tile zone at ${ASSUMED.calGap} mm on a bald scalp. "Reported ÷ true" above 1 means the person gets less than the record says.`);
  const meter = (lab: string, p: string, g: number, r: number, h: number) => { const a = run(p, g, 1, r, F, h), t = a.target / cal.target, w = cal.pd2Wide / a.pd2Wide, n = cal.pd2Narrow / a.pd2Narrow; return [lab, g, f2(t), f2(w), f2(w / t), f2(n), f2(n / t)]; };
  table(["Case", "Gap (mm)", "True dose rate", "Reported, PD2 sees widely", "Reported ÷ true", "Reported, PD2 sees 15° cone", "Reported ÷ true"], [
    ...[1, 3, 5, 10, 15, 20].map((g) => meter("Seven tiles, bald", "seven", g, R, 1)), ...[1, 5, 10, 20].map((g) => meter("One tile, bald", "one", g, R, 1)),
    meter("Seven tiles, hair takes 20 %", "seven", 10, R, 0.8), meter("Seven tiles, hair takes 50 %", "seven", 10, R, 0.5), meter("Seven tiles, darker scalp (30 % back)", "seven", 10, 0.3, 1), meter("Seven tiles, paler scalp (65 % back)", "seven", 1, 0.65, 1), meter("The same", "seven", 10, 0.65, 1)]);
  const edges = GAPS.map((g) => [g, run("seven", g).edge] as const);
  say("### T6. Blur at the cortex", "Scalp edge combined with the 26.2 mm floor of `NP-OPT-PSF-001` as the root of the sum of squares (my approximation).");
  table(["Gap (mm)", "Edge at scalp (mm)", "Edge at cortex (mm)"], edges.map(([g, e]) => [g, f0(e), f0(hyp(e, DOC.psfEdge))]));
}

function heat() {
  // hair layer (1.3 mm, k 0.04) next to the scalp; its absorbed light is released half way through it. Above it still air plus radiation to a face held at Tf.
  const solve = (gap: number, I: number, loss: number, Tf: number) => {
    const Rh = loss ? 0.0013 / 2 / 0.04 : 0, air = Math.max(0.0005, (gap - (loss ? 1.3 : 0)) / 1000), hg = DOC.kAir / air + 5.8, G0 = 1 / DOC.rScalpCore; // W/m²K
    const qh = I * 10 * loss, qs = I * 10 * (1 - loss) * DOC.scalpDeposit; // W/m²
    if (!loss) { const Ts = (DOC.core * G0 + Tf * hg + qs) / (G0 + hg); return Ts; }
    const g1 = 1 / Rh, g2 = 1 / (Rh + 1 / hg); // scalp to mid-hair, mid-hair to face
    // Ts(G0+g1) - g1 Tm = G0 core + qs ; -g1 Ts + (g1+g2) Tm = g2 Tf + qh
    const a = G0 + g1, b = g1 + g2, D = a * b - g1 * g1; return ((G0 * DOC.core + qs) * b + g1 * (g2 * Tf + qh)) / D;
  };
  say("### T7. Scalp temperature against gap", "Steady, °C. Core 37 °C, scalp resistance 0.035 m²K/W, 5 % of the light left in the scalp, all from `NP-THERM-BEZEL-001` §4.2; still air plus radiation across the gap; hair as a 1.3 mm layer (my model). The limit is 42 °C at the scalp.");
  table(["Gap (mm)", ...[["none", 0], ["35 %", 0.35]].flatMap(([l]) => [50, 100, 200].map((i) => `Hair ${l}, ${i} mW/cm², face 42 °C`)), "Hair none, 100 mW/cm², face 50 °C"], [1, 3, 5, 10, 15, 20].map((g) => [g, ...[0, 0.35].flatMap((l) => [50, 100, 200].map((i) => f1(solve(g, i, l, 42)))), f1(solve(g, 100, 0, 50))]));
}

function electrodes() {
  const g = 9.81e-3, area = Math.PI * (ASSUMED.tipMm / 20) ** 2;
  say("### T8. Force on the head from nine sprung electrodes", "Best seating for EEG in the present shell at each travel. Force falls evenly from 120 g flush to 80 g fully out. Vectors use the scalp normal at each site. \"Lift\" pushes the helmet up off the head.");
  const sh = mk("present"), rows: (string | number)[][] = [];
  for (const T of [12, 25]) for (const k of ["small: Chinese women, 5th percentile", "median: US Army women", "median: US Army men", "large: US Army men, 90th percentile"]) {
    LIMITS.podTravel = T; const h = headOf(NAMED[k]!()), q = seat(sh, h).eeg; LIMITS.podTravel = 12; let n = 0, sum = 0; const v: V3 = [0, 0, 0];
    for (const s of NINE) { const p = marks(h).pts[s], a = siteGap(sh, h, p, q); if (a.over < 0 || a.d > T) continue; const F = (DOC.podHi - ((DOC.podHi - DOC.podLo) * Math.max(0, a.d)) / T) * g, u = unit(h.grad(...p)); n++; sum += F; for (let i = 0; i < 3; i++) v[i]! += u[i]! * F; }
    rows.push([k, T, `${n} of 9`, f1(sum), f1(v[2]), f1(Math.abs(v[0])) + (v[0] >= 0 ? " forward" : " back")]);
  }
  table(["Head", "Travel (mm)", "Touching", "Sum of forces (N)", "Lift on the helmet (N)", "Push along the head (N)"], rows);
  say("### T9. Pressure and spring", `Contact taken as ${ASSUMED.tipMm} mm across (${f2(area)} cm²); the documents give no contact size.`);
  table(["Travel (mm)", "Spring rate to stay within 80–120 g (N/mm)", "Force if today's rate is kept, flush at 120 g (g at full reach)", "Pressure at 80 g (kPa)", "Pressure at 120 g (kPa)"], [12, 16, 20, 25, 30].map((T) => [T, ((40 * g) / T).toFixed(3), f0(120 - (40 / 12) * T), f1((80 * g) / area * 10), f1((120 * g) / area * 10)]));
}

function noise() {
  say("### T10. Two electrical estimates for a net under the tiles", "First order, my arithmetic. (a) Pickup by an unshielded 1 cm² electrode back facing a switching conductor that swings 24 V at 40 Hz, into 20 kΩ of contact impedance. (b) Share of tACS or tDCS current that takes a 10 mm wide, 0.2 mm deep film of saline (1.4 S/m) between two electrodes 25 mm apart instead of a 5 kΩ path through the head.");
  table(["Distance to tile face (mm)", "Pickup (µV)"], [1, 2, 5, 10, 15].map((s) => [s, f1(1e6 * 2 * Math.PI * 40 * ((8.854e-12 * 1e-4) / (s / 1000)) * 24 * 20000)]));
  const film = 0.025 / (1.4 * 0.01 * 0.0002);
  table(["Path between electrodes", "Resistance (kΩ)", "Current that bypasses the head (%)"], [["Wet film as described", film], ["The document's wet limit (REQ-NET-09)", 100e3], ["The document's dry limit", 10e6]].map(([l, r]) => [l as string, f0((r as number) / 1000), f1((100 * 5000) / (5000 + (r as number)))]));
}

function builds(P: Record<string, Rec[]>) {
  const eight = (v: number[], T: number) => v.slice(0, 4).every((d) => d <= T), nine = (v: number[], T: number) => v.every((d) => d <= T);
  say("### T11. Longer electrode travel (build a)", "Percent of adults, six groups pooled, 720 calculated people. \"Best for EEG\" lets the helmet sit wherever most electrodes touch; \"best for tiles\" is the seating with the smallest average tile gap. Both assume perfect seating.");
  const rowsA: (string | number)[][] = []; for (const [id, lab] of [["present", "Present"], ["L104B94", "4 % longer, 6 % narrower"]] as const) TRAVELS.forEach((T, i) => rowsA.push([lab, T, f0(pct(P[id]!, (r) => r.in && eight(r.eeg[i]!, T))), f0(pct(P[id]!, (r) => r.in && nine(r.eeg[i]!, T))), f0(pct(P[id]!, (r) => r.in && nine(r.tiles, T))), f0(Math.min(...MAIN.map((g) => pct(P[id]!.filter((r) => r.g === g.id), (r) => r.in && nine(r.eeg[i]!, T)))))]));
  table(["Shell", "Travel (mm)", "Eight sites, best for EEG", "Nine sites, best for EEG", "Nine sites, best for tiles", "Nine sites, best for EEG, worst group"], rowsA);
  say("### T12. Gap at each electrode site, tile-closest seating", "mm, people who go in: 5th / 50th / 95th percentile. \"Off\" is the share for whom the site is past the shell's edge.");
  table(["Shell", ...HALF.map((s) => s.replace("2", "1/2").replace(/^([FCP])4$/, "$13/4"))], (["present", "L104B94", "one99"] as const).map((id) => { const r = P[id]!.filter((x) => x.in); return [SHELLS.find((s) => s.id === id)!.label, ...HALF.map((_, i) => { const v = r.map((x) => x.tiles[i]!), on = v.filter((d) => d < 99); return `${f1(quant(on, 0.05))} / ${f1(quant(on, 0.5))} / ${f1(quant(on, 0.95))}` + (on.length < v.length ? `, off ${f0((100 * (v.length - on.length)) / v.length)} %` : ""); })]; }));

  const two = P.small60!.map((s, i) => (s.in ? s : P.one99![i]!)), twoBest = P.small60!.map((s, i) => { const l = P.one99![i]!; return s.in && nine(s.eeg[0]!, 12) ? s : l.in ? l : s; });
  const net = (r: Rec) => r.in && r.C >= DOC.netLo && r.C <= DOC.netHi, base = (r: Rec[], i: number, lim: number, sh = 0) => { const v = r.filter((x) => x.in); return [f1(avg(v.map((x) => meanH(x.H, sh)))), f0(avg(v.map((x) => shareH(x.H, lim, sh))))]; };
  const lifted = (r: Rec[], i: number) => { const v = r.map((x) => x.lift[i]).filter((x) => x); return { m: avg(v.map((x) => meanH(x!.H))), s: avg(v.map((x) => shareH(x!.H, 12))), ok: (100 * v.length) / r.length, up: avg(v.map((x) => x!.up)) }; };
  say("### T13. The builds side by side", "Percent of adults, pooled. For the net, contact is counted when the head goes in and is within 52 to 62 cm, the range the net's sizes are planned for; it assumes the net itself keeps contact, which no test has shown. Build e is counted the same way for its three band electrodes. Tile gap is the average over the scalp-facing face among those who go in.");
  const row = (l: string, inn: Rec[], c: number, w: number, m: (string | number)[], up: number | string) => [l, f0(pct(inn, (r) => r.in)), f0(c), f0(w), typeof up === "number" ? f0(up) : up, ...m]; const worst = (r: Rec[], ok: (x: Rec) => boolean) => Math.min(...MAIN.map((g) => pct(r.filter((x) => x.g === g.id), ok)));
  const rows: (string | number)[][] = []; const T25 = TRAVELS.indexOf(25), pr = P.present!, lb = P.L104B94!;
  rows.push(row("Today: present shell, 12 mm", pr, pct(pr, (r) => r.in && nine(r.eeg[0]!, 12)), worst(pr, (r) => r.in && nine(r.eeg[0]!, 12)), base(pr, 0, 12), pct(pr, (r) => r.in && nine(r.off[0]!, 12))));
  rows.push(row("a. Present shell, 25 mm travel", pr, pct(pr, (r) => r.in && nine(r.eeg[T25]!, 25)), worst(pr, (r) => r.in && nine(r.eeg[T25]!, 25)), base(pr, 0, 12), pct(pr, (r) => r.in && nine(r.off[T25]!, 25))));
  rows.push(row("a. 4 % longer, 6 % narrower, 25 mm travel", lb, pct(lb, (r) => r.in && nine(r.eeg[T25]!, 25)), worst(lb, (r) => r.in && nine(r.eeg[T25]!, 25)), base(lb, 0, 12), pct(lb, (r) => r.in && nine(r.off[T25]!, 25))));
  rows.push(row("b. Two head-shaped sizes, 12 mm", two, pct(twoBest, (r) => r.in && nine(r.eeg[0]!, 12)), worst(twoBest, (r) => r.in && nine(r.eeg[0]!, 12)), base(two, 0, 12), pct(twoBest, (r) => r.in && nine(r.off[0]!, 12))));
  rows.push(row("b. The same, 16 mm", two, pct(two, (r) => r.in && nine(r.eeg[1]!, 16)), worst(two, (r) => r.in && nine(r.eeg[1]!, 16)), base(two, 0, 12), pct(two, (r) => r.in && nine(r.off[1]!, 16))));
  for (const [lab, r] of [["c. Present shell with net", pr], ["c. 4 % longer, 6 % narrower, with net", lb], ["c. Two head-shaped sizes, with net", two]] as const) for (const i of [0, 1]) { const l = lifted(r, i); rows.push(row(`${lab}, ${[DOC.puckClear, ASSUMED.lowPuck][i]} mm kept clear`, r, pct(r, net), worst(r, net), [f1(l.m), f0(l.s)], "not affected")); }
  for (const t of [8, 12]) rows.push(row(`d. Present shell, tiles sprung ${t} mm, pods 12 mm on them`, pr, pct(pr, (r) => r.in && nine(r.tiles, 12 + t)), worst(pr, (r) => r.in && nine(r.tiles, 12 + t)), base(pr, 0, 12, t), "not calculated"));
  const six = (v: number[]) => v.slice(1, 4).every((d) => d <= 12);
  for (const [l, r] of [["e. Present shell, Fp1, Fp2 and Oz on the fit band", pr], ["e. 4 % longer, 6 % narrower, the same", lb]] as const) rows.push(row(l, r, pct(r, (x) => net(x) && six(x.eeg[0]!)), worst(r, (x) => net(x) && six(x.eeg[0]!)), base(r, 0, 12), pct(r, (x) => net(x) && six(x.off[0]!))));
  table(["Build", "Head goes in", "All nine sites in contact", "Worst group, nine sites", "All nine, helmet worn 5 mm high", "Mean tile gap (mm)", "Tile face within 12 mm (%)"], rows);

  say("### T14. Room for the net under the shell, all adults", "Share of people who go in with at least the stated clearance at every electrode site the shell covers.");
  const c14: (string | number)[][] = []; for (const [id, r] of [["present", pr], ["L104B94", lb]] as const) for (const i of [0, 1]) { const need = [DOC.puckClear, ASSUMED.lowPuck][i]!, inn = r.filter((x) => x.in), l = lifted(r, i), clear = (x: Rec) => x.tiles.every((d) => d >= need); c14.push([SHELLS.find((s) => s.id === id)!.label, need, f0(pct(inn, clear)), HALF[quant(inn.map((x) => x.tiles.indexOf(Math.min(...x.tiles))), 0.5)]!.replace("4", "3/4"), f0((100 * inn.filter((x) => x.lift[i]).length) / inn.length), f1(l.up)]); }
  table(["Shell", "Clearance (mm)", "Clear in the tile-closest seating (%)", "Tightest site, typical", "Clear once the shell is held off the crown (%)", "Average lift needed (mm)"], c14);
  say("### T15. NET-CAD-01 on the largest heads", "Gap in mm at each site, tile-closest seating. The 62 cm heads take the pooled 90th percentile height.");
  const p62 = (ci: number): Person => { const p = pooledHead(0.5).p, H = pooledHead(0.9).H; let lo = 170, hi = 250; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2; if (perimeter(m, m * ci, p) < 620) lo = m; else hi = m; } return { L: lo, B: lo * ci, H, C: 620, p }; };
  const heads: [string, Person][] = [["62 cm, long (breadth 72 % of length)", p62(0.72)], ["62 cm, average (78 %)", p62(0.78)], ["62 cm, round (85 %)", p62(0.85)], ["US Army men, 90th percentile throughout", NAMED["large: US Army men, 90th percentile"]!()], ["US Army men, 95th percentile throughout", NAMED["large: US Army men, 95th percentile"]!()]];
  const c15: (string | number)[][] = []; for (const id of ["present", "L104B94"]) { const sh = mk(id); for (const [l, q] of heads) { const h = headOf(q), s = seat(sh, h), v = gapsAt(sh, h, s.tiles), li = s.reach >= 5.7 ? lift(sh, h, s.tiles, 7) : null; c15.push([id === "present" ? "Present" : "4 % longer, 6 % narrower", l, `${f0(q.L)} × ${f0(q.B)}`, s.reach >= 5.7 ? "yes" : "**no**", ...v.map((d) => (d >= 99 ? "off the edge" : d < 7 ? `**${f1(d)}**` : f1(d))), s.reach < 5.7 ? "head does not go in" : v.every((d) => d >= 7) ? "pass" : li ? `only if lifted ${li.up} mm` : "**fail**"]); } }
  table(["Shell", "Head", "Length × breadth", "Goes in", "Fp1/2", "F3/4", "C3/4", "P3/4", "Oz", "7 mm clear"], c15);
  say("### T16. How far from the true site a shell-fixed electrode lands", "mm along a straight line, people who go in: median / 95th percentile, and the share within the 10 mm tolerance of `NP-HW-EEGNET-001` §3.4. Each electrode is fixed at the place that is right for the median head. Sockets come in 40 mm steps, so the real figure is worse unless the electrode can be moved within its tile. The net's own budget is 8.7 mm, also untested.");
  table(["Shell and seating", ...HALF.map((s) => s.replace("2", "1/2").replace(/^([FCP])4$/, "$13/4")), "All nine within 10 mm (%)"], (["present", "L104B94", "one99"] as const).flatMap((id) => ([["miss", "tile-closest"], ["missUp", "5 mm high"]] as const).map(([k, l]) => { const v = P[id]!.filter((x) => x.in).map((x) => x[k]); return [SHELLS.find((s) => s.id === id)!.label + ", " + l, ...HALF.map((_, n) => { const c = v.map((x) => x[n]!); return `${f0(quant(c, 0.5))} / ${f0(quant(c, 0.95))}`; }), f0((100 * v.filter((x) => x.every((d) => d <= 10)).length) / v.length)]; })));
  say("### T17. Sprung tiles run into each other (build d)", "Tiles that move inward close up like the staves of a barrel. Shell radius 100 mm (typical inside radius here).");
  table(["Inward travel (mm)", "Pitch needed at the shell so 40 mm tiles do not touch (mm)", "Tiles left, against today's 40 mm pitch (%)"], [5, 8, 12, 15].map((t) => { const p = 40 / (1 - t / 100); return [t, f1(p), f0(100 * (40 / p) ** 2)]; }));
}

// ── 5. drawings ──────────────────────────────────────────────────────────────
const SVG: Record<string, string> = {};
function drawing(file: string, title: string, note: string[], panels: { sh: Shell; head: Person; label: string; mode: "pod" | "net" | "tile" | "band"; travel: number; lift?: number }[]) {
  const S = 1.45, PW = 460, W = PW * panels.length + 40, top = 40, H = 440; let g = "";
  panels.forEach((pn, k) => {
    const h = headOf(pn.head), sh = pn.sh; let q = seat(sh, h).tiles; if (pn.lift) { const l = lift(sh, h, q, pn.lift); if (l) q = l.q; }
    const ox = 20 + PW * k + 215, oy = top + 300, P = (v: V3) => `${(ox - v[0] * S).toFixed(1)},${(oy - v[2] * S).toFixed(1)}`; // front of the head to the left
    // shell midline in the head frame
    const c0 = toShell([0, 0, h.zg], q), shell: V3[] = [], norm: V3[] = [];
    for (let a = -40; a <= 220; a += 1) { const d: V3 = [Math.cos(a * RAD), 0, Math.sin(a * RAD)]; let lo = 0, hi = 300; for (let i = 0; i < 30; i++) { const m = (lo + hi) / 2; if (sh.level(step(c0, d, m)) < 1) lo = m; else hi = m; } const s = step(c0, d, lo); if (sh.over(s) < 0) continue; shell.push(toHead(s, q)); const n = shellNormalIn(sh, s), e = toHead(step(s, n, 1), q), b = toHead(s, q); norm.push(unit([e[0] - b[0], 0, e[2] - b[2]])); }
    const off = (t: number) => shell.map((s, i) => step(s, norm[i]!, -t)), poly = (a: V3[], b: V3[], fill: string) => `<polygon points="${[...a, ...[...b].reverse()].map(P).join(" ")}" fill="${fill}"/>`;
    const head: V3[] = []; for (let x = 0; x <= 60; x++) head.push(h.ray([Math.cos((x * 3) * RAD), 0, Math.sin((x * 3) * RAD)], h.zg)); const low: V3[] = [40, 20, 0].map((z) => h.ray([-1, 0, 0], Math.min(z, h.zg - 1))), lowF: V3[] = [0, 20].map((z) => h.ray([1, 0, 0], Math.min(z, h.zg - 1)));
    g += `<polygon points="${[...lowF, ...head, ...low].map(P).join(" ")}" fill="#f1d9c4" stroke="#8a6a50" stroke-width="1.5"/>`;
    g += poly(off(18), off(20), "#9aa7b4") + poly(off(26), off(29), "#3c4650");
    // tiles, 40 mm along the shell's inner face
    const len: number[] = [0]; for (let i = 1; i < shell.length; i++) len.push(len[i - 1]! + hyp(shell[i]![0] - shell[i - 1]![0], shell[i]![2] - shell[i - 1]![2]));
    const total = len[len.length - 1]!, n = Math.floor(total / 42), pad = (total - n * 42) / 2;
    for (let t = 0; t < n; t++) {
      const a = pad + t * 42 + 1, idx = (l: number) => len.findIndex((v) => v >= l), i0 = idx(a), i1 = idx(a + 40), mid = Math.round((i0 + i1) / 2); let shift = 0;
      if (pn.mode === "tile") { let gap = 1e9; for (let i = i0; i <= i1; i++) gap = Math.min(gap, h.nearest(shell[i]!).d); shift = Math.max(0, Math.min(pn.travel, gap - 1)); }
      const pts = [i0, i1].map((i) => step(shell[i]!, norm[mid]!, shift)), back = [i1, i0].map((i) => step(shell[i]!, norm[mid]!, shift - 13)); g += `<polygon points="${[...pts, ...back].map(P).join(" ")}" fill="#f6b26b" stroke="#a35a00" stroke-width="1"/>`;
      if (pn.mode === "tile") { const a1 = step(shell[mid]!, norm[mid]!, shift - 13), b1 = step(shell[mid]!, norm[mid]!, -18), z: string[] = []; for (let i = 0; i <= 8; i++) { const c = [0, 1, 2].map((j) => a1[j]! + ((b1[j]! - a1[j]!) * i) / 8) as V3, tg: V3 = [-norm[mid]![2], 0, norm[mid]![0]]; z.push(P(step(c, tg, i % 8 ? (i % 2 ? 3 : -3) : 0))); } g += `<polyline points="${z.join(" ")}" fill="none" stroke="#555" stroke-width="1"/>`; }
    }
    // electrodes at the 10-30-50-70-90 % points of the midline, the side sites shown in the same plane
    const st = sites1020(h), arc: V3[] = []; for (let a = 0; a <= 180; a += 1) { const p = h.ray([Math.cos(a * RAD), 0, Math.sin(a * RAD)], st.nasion[2]); arc.push(p); } const al: number[] = [0]; for (let i = 1; i < arc.length; i++) al.push(al[i - 1]! + hyp(arc[i]![0] - arc[i - 1]![0], arc[i]![2] - arc[i - 1]![2]));
    const names = ["Fp", "F", "C", "P", "Oz"], pts = names.map((nm, i) => (nm === "Oz" ? st.pts.Oz : nm === "Fp" ? st.Fpz : arc[al.findIndex((v) => v >= al[al.length - 1]! * (0.02 + 0.2 * i + 0.1))]!));
    if (pn.mode === "net") { const strap = arc.filter((_, i) => i > 2 && i < arc.length - 4).map((p) => step(p, unit(h.grad(...p)), 1.6)); g += `<polyline points="${strap.map(P).join(" ")}" fill="none" stroke="#1f7a4d" stroke-width="1.6"/>`; }
    if (pn.mode === "band") for (const [a, b] of [[4, 34], [arc.length - 40, arc.length - 4]] as const) g += `<polyline points="${arc.slice(a, b).map((p) => P(step(p, unit(h.grad(...p)), 1.6))).join(" ")}" fill="none" stroke="#1f7a4d" stroke-width="3"/>`;
    pts.forEach((p, i) => { const soft = pn.mode === "net" || (pn.mode === "band" && (i === 0 || i === 4));
      const u = unit(h.grad(...p)), s = siteGap(sh, h, p, q); let col = "#1f7a4d", end = step(p, u, 5);
      if (!soft) { const ok = s.over >= 0 && s.d <= pn.travel + (pn.mode === "tile" ? DOC.podTravel : 0); col = ok ? "#1f7a4d" : "#c0392b"; const from = step(p, u, Math.min(s.d, 95)), tip = ok ? p : step(p, u, s.d - pn.travel - (pn.mode === "tile" ? DOC.podTravel : 0)); end = from; if (s.over >= 0) g += `<line x1="${P(from).split(",")[0]}" y1="${P(from).split(",")[1]}" x2="${P(tip).split(",")[0]}" y2="${P(tip).split(",")[1]}" stroke="${col}" stroke-width="5"/>`; }
      else g += `<line x1="${P(p).split(",")[0]}" y1="${P(p).split(",")[1]}" x2="${P(end).split(",")[0]}" y2="${P(end).split(",")[1]}" stroke="${col}" stroke-width="9"/>`;
      const t = P(step(p, u, -13)).split(","); g += `<text x="${t[0]}" y="${Number(t[1]) + 4}" text-anchor="middle" font-size="12" fill="${col}" font-weight="bold">${names[i]}</text>`;
    });
    g += `<text x="${ox}" y="${oy - 60}" text-anchor="middle" font-size="13" fill="#5b4636">head</text><text x="${40 + PW * k}" y="${top + 375}" font-size="13" fill="#222">${pn.label}</text>`;
  });
  const key = [["#3c4650", "outer bowl (shield, coils, heat)"], ["#9aa7b4", "inner bowl (sockets)"], ["#f6b26b", "tile"], ["#1f7a4d", "electrode touching"], ["#c0392b", "electrode cannot reach"]];
  let kx = 40; const keyS = key.map(([c, l]) => { const s = `<rect x="${kx}" y="${H + 8}" width="12" height="12" fill="${c}"/><text x="${kx + 16}" y="${H + 18}" font-size="11" fill="#222">${l}</text>`; kx += 24 + l!.length * 5.7; return s; }).join(""), width = Math.max(W, kx + 10, 760);
  SVG[file] = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${Math.ceil(width)} ${H + 40 + note.length * 17}" font-family="Helvetica, Arial, sans-serif"><rect width="100%" height="100%" fill="#fff"/><text x="40" y="30" font-size="18" font-weight="bold" fill="#111">${title}</text><text x="40" y="50" font-size="12" fill="#444">Section along the midline, front to the left, to scale, tiles as close as this build allows. F, C and P sites are off to the sides and are drawn at their front-to-back position.</text>${g}${keyS}${note.map((n, i) => `<text x="40" y="${H + 42 + i * 17}" font-size="12" fill="#222">${n}</text>`).join("")}</svg>\n`;
}
function drawings() {
  const med = pooledHead(0.5), small = NAMED["small: Chinese women, 5th percentile"]!(), big = NAMED["large: US Army men, 90th percentile"]!(), pr = mk("present"), lb = mk("L104B94");
  drawing("coupling-a-long-travel.svg", "Build a: one hard shell, longer electrode travel", ["Each electrode rides on a tile and springs inward up to 25 mm. The tiles stay where they are, so the gap under them does not change.", "Oz on the small head is out of reach as drawn; tilting the helmet for the electrodes brings it in and moves other tiles away.", "The retracted electrode has to fit inside a tile 12 to 16 mm deep, so 25 mm needs a telescoping pod that does not exist yet."], [{ sh: pr, head: small, label: "Small head, present shell", mode: "pod", travel: 25 }, { sh: pr, head: big, label: "Large head, same shell", mode: "pod", travel: 25 }]);
  drawing("coupling-b-two-sizes.svg", "Build b: two hard shell sizes, today's 12 mm travel", ["Tiles and electrodes both sit closer because the shell follows the head. Two sets of shell tooling and stock.", "The scalp area differs by size, so the two sizes hold different numbers of tiles."], [{ sh: mk("small60"), head: small, label: "Small head, small shell", mode: "pod", travel: 12 }, { sh: mk("one99"), head: big, label: "Large head, large shell", mode: "pod", travel: 12 }]);
  drawing("coupling-c-net.svg", "Build c: one hard shell, soft electrode net inside", ["The net stretches to the head and carries every electrode, so contact does not depend on the shell. The green line is the net.", "The shell is drawn held off the crown to leave 7 mm for the electrodes at every site (NET-CAD-01)."], [{ sh: lb, head: small, label: "Small head, shell 4 % longer, 6 % narrower", mode: "net", travel: 0, lift: 7 }, { sh: lb, head: big, label: "Large head, same shell", mode: "net", travel: 0, lift: 7 }]);
  drawing("coupling-e-fit-band.svg", "Build e: hard shell, forehead and back-of-head electrodes on the fit band", ["The band that already holds the helmet on carries Fp1, Fp2 and Oz. F, C and P stay on sprung pods in tiles with today's 12 mm travel.", "Those six still depend on how the helmet sits."], [{ sh: lb, head: small, label: "Small head, shell 4 % longer, 6 % narrower", mode: "band", travel: 12 }, { sh: lb, head: big, label: "Large head, same shell", mode: "band", travel: 12 }]);
  drawing("coupling-d-sprung-tiles.svg", "Build d: hard shell, each tile on its own spring", ["Each tile moves inward up to 12 mm and carries its electrode, which springs a further 12 mm.", "Neighbouring tiles close up as they move in, so they need wider spacing. Every tile needs a sliding heat path, seal and cable."], [{ sh: pr, head: med, label: "Median head, present shell", mode: "tile", travel: 12 }, { sh: pr, head: big, label: "Large head, same shell", mode: "tile", travel: 12 }]);
}

// ── run ──────────────────────────────────────────────────────────────────────
/** Checks with known answers. */
function selfTest() {
  const bad: string[] = [], S = (SPEC.one ??= fft2(sourceMap(PATCH.one!)));
  if (Math.abs((S.re[0]! * DX * DX) / (DOC.fieldCm2 * 100) - 1) > 1e-6) bad.push("emitted power is not conserved");
  // with no bounces the point under the centre of a hexagon 35 mm across must lie between the values for its inner and outer circles, a²/(a²+g²)
  { const g = 20, v = flat("one", g, 1, 0, 0).peak, a = 17.5 ** 2, b = (35 / Math.sqrt(3)) ** 2; if (v < a / (a + g * g) || v > b / (b + g * g)) bad.push(`light at 20 mm ${v}`); }
  for (const [x, v] of [[0.5, 1.656441120 * 0.5], [1, 0.6019072302], [2, 0.1398658818 * 2], [4, 0.0124834989 * 4]] as const) if (Math.abs(xK1(x) - v) > 1e-5) bad.push(`xK1(${x})`);
  return bad;
}
if (import.meta.main) {
  const t0 = performance.now(), check = process.argv.includes("--check"), REPORT = join(HERE, "coupling-report.md"), A = "<!-- coupling.ts tables: begin -->", Z = "<!-- coupling.ts tables: end -->";
  const bad = selfTest(); if (bad.length) { console.error("self-test failed:", bad.join("; ")); process.exit(1); }
  const pop = population(); light(); heat(); electrodes(); noise(); builds(await pop); drawings();
  const block = `${A}\n\n${out.join("\n").trim()}\n\n${Z}`; let fail = false;
  const old = existsSync(REPORT) ? readFileSync(REPORT, "utf8") : `# draft\n\n${A}\n${Z}\n`, i = old.indexOf(A), j = old.indexOf(Z); if (i < 0 || j < 0) { console.error("coupling-report.md has lost its table markers"); process.exit(1); }
  if (check) { if (old.slice(i, j + Z.length) !== block) { fail = true; console.error("coupling-report.md: the stored tables differ from this run"); } for (const [f, s] of Object.entries(SVG)) if (!existsSync(join(HERE, f)) || readFileSync(join(HERE, f), "utf8") !== s) { fail = true; console.error(`${f} differs from this run`); } }
  else { writeFileSync(REPORT, old.slice(0, i) + block + old.slice(j + Z.length)); for (const [f, s] of Object.entries(SVG)) writeFileSync(join(HERE, f), s); }
  console.log(`${check ? (fail ? "FAILED" : "reproduced") : "written"} in ${((performance.now() - t0) / 1000).toFixed(0)} s`); process.exit(fail ? 1 : 0);
}
