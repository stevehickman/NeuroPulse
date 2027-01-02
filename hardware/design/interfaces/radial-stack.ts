/**
 * Radial stack of the large helmet: layers, envelope, tolerance stacks, net clearance, heat and mass. CALCULATED, nothing measured.
 *   bun hardware/design/interfaces/radial-stack.ts            write radial-stack.json and radial-stack.svg
 *   bun hardware/design/interfaces/radial-stack.ts --check    write nothing, exit 1 if either differs
 * Units mm, g, W, °C. Frame as cad/large/shape.ts: +x forward, +y right, +z up, origin midway between the ear canals.
 * Values marked (A) are assumed by this session and are listed in radial-stack.md section 11.
 */
import { join } from "path";
import { Head, seat, sites1020, SITES, type Person, people, GROUPS } from "../checks/headfit";
import { edgeZ, headOf, LARGE, MAIN, shellOf, type Dims } from "../cad/large/shape";
import { hexDist } from "../checks/packing/pack-core";

type V3 = [number, number, number];
const HERE = import.meta.dir, ROOT = join(HERE, "../../.."), hyp = Math.hypot, RAD = Math.PI / 180;
const add = (a: V3, b: V3, k = 1): V3 => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k], sub = (a: V3, b: V3): V3 => add(a, b, -1), dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = (a: V3): V3 => { const l = hyp(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const rd = (x: number, n = 1) => Math.round(x * 10 ** n) / 10 ** n, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), pct = (v: boolean[]) => rd((100 * v.filter(Boolean).length) / v.length);
const quant = (v: number[], q: number) => { const s = [...v].sort((a, b) => a - b); return s[Math.round(q * (s.length - 1))]!; };

const RM = 87, W = 40, RC = W / Math.sqrt(3), BEZEL = 1.0, BEZEL_W = 2.5, sag = (r: number) => RM - Math.sqrt(RM * RM - r * r);
const H0 = headOf(LARGE), flip = (p: V3): V3 => [p[0], p[1], -p[2]];
const TJ = await Bun.file(join(HERE, "../cad/large/tiles.json")).json(), CASE = TJ.cases.allowances;
interface T { p: V3; n: V3; e: V3 }
const TILES: T[] = CASE.sockets_mm.map((s: any) => ({ p: flip(s.p), n: flip(s.normal), e: flip(s.flat) })), BOARDS: number[][] = CASE.boards.map((b: number[]) => b.map((i) => i - 1));

// ── 1. layers, outward from the emitting face (the 216 x 170 x 146 face) ─────────────────────────────────────────────
interface Layer { id: string; nom: number; lo: number; hi: number; tol: number | null; t2: number }
const LAYERS: Layer[] = [
  { id: "optical window", nom: 0.75, lo: 0.5, hi: 1.0, tol: null, t2: 0.75 },
  { id: "tile body", nom: 14, lo: 12, hi: 16, tol: 0.3, t2: 16 },
  { id: "socket wall and flex", nom: 2.25, lo: 2.0, hi: 2.5, tol: 0.2, t2: 2.25 },
  { id: "cluster clamp station", nom: 3.5, lo: 3.0, hi: 4.0, tol: 0.3, t2: 3.5 },
  { id: "gap between bowls (holds controller boards and wiring)", nom: 6, lo: 5, hi: 7, tol: 0.5, t2: 6 },
  { id: "EMF L3 palladium-polyester", nom: 0.1, lo: 0.1, hi: 0.1, tol: null, t2: 0.1 },
  { id: "EMF L2 mu-metal in PETG", nom: 0.5, lo: 0.5, hi: 0.5, tol: 0.1, t2: 0.5 },
  { id: "EMF L1 carbon-fibre shell", nom: 2.5, lo: 2.5, hi: 2.5, tol: 0.3, t2: 2.5 },
  { id: "heat spreader, bonds and overwrap", nom: 0.4, lo: 0.2, hi: 0.6, tol: null, t2: 0.4 }, // (A)
];
const tT1 = sum(LAYERS.map((l) => l.nom)), tT2 = sum(LAYERS.map((l) => l.t2)), tMin = sum(LAYERS.map((l) => l.lo - (l.tol ?? 0))), tMax = sum(LAYERS.map((l) => l.hi + (l.tol ?? 0)));
const env = (t: number) => ({ stack: rd(t, 2), length: rd(LARGE.L + 2 * t), breadth: rd(LARGE.B + 2 * t), crownAboveEarCanal: rd(LARGE.H + t), browFromOrigin: rd(LARGE.L / 2 + t), sideFromOrigin: rd(LARGE.B / 2 + t), backFromOrigin: rd(LARGE.L / 2 + t) });

// ── 2. surface mesh of the shell offset outward by t ────────────────────────────────────────────────────────────────
interface Mesh { v: V3[]; a: number[]; adj: { j: number[]; w: number[] }[]; area: number }
function icosphere(level: number): { v: V3[]; f: V3[] } {
  const g = (1 + Math.sqrt(5)) / 2, v: V3[] = ([[-1, g, 0], [1, g, 0], [-1, -g, 0], [1, -g, 0], [0, -1, g], [0, 1, g], [0, -1, -g], [0, 1, -g], [g, 0, -1], [g, 0, 1], [-g, 0, -1], [-g, 0, 1]] as V3[]).map(unit);
  let f: V3[] = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]];
  for (let l = 0; l < level; l++) { const mid = new Map<string, number>(), m = (a: number, b: number) => { const k = a < b ? `${a},${b}` : `${b},${a}`; let i = mid.get(k); if (i === undefined) { i = v.push(unit(add(v[a]!, v[b]!))) - 1; mid.set(k, i); } return i; }; f = f.flatMap(([a, b, c]) => { const x = m(a, b), y = m(b, c), z = m(c, a); return [[a, x, z], [b, y, x], [c, z, y], [x, y, z]] as V3[]; }); }
  return { v, f };
}
/** Surface from any ray function; `keep` says whether an inner point is above the edge; `out` moves it outward. */
function meshOf(level: number, ray: (d: V3) => V3, keep: (p: V3) => boolean, out: (p: V3) => V3): Mesh {
  const S = icosphere(level), inner = S.v.map(ray), ok = inner.map(keep), id = new Map<number, number>(), v: V3[] = [];
  const faces = S.f.filter((f) => f.every((i) => ok[i])), get = (i: number) => { let k = id.get(i); if (k === undefined) { k = v.push(out(inner[i]!)) - 1; id.set(i, k); } return k; };
  const tri = faces.map((f) => f.map(get) as V3), a = v.map(() => 0), w = v.map(() => new Map<number, number>()); let area = 0;
  for (const t of tri) { const P = t.map((i) => v[i]!) as [V3, V3, V3], A = hyp(...cross(sub(P[1], P[0]), sub(P[2], P[0]))) / 2; area += A; for (let k = 0; k < 3; k++) { const i = t[k]!, j = t[(k + 1) % 3]!, o = P[(k + 2) % 3]!; a[i]! += A / 3; const c = 0.5 * dot(sub(v[i]!, o), sub(v[j]!, o)) / (2 * A); w[i]!.set(j, (w[i]!.get(j) ?? 0) + c); w[j]!.set(i, (w[j]!.get(i) ?? 0) + c); } }
  return { v, a, adj: w.map((m) => ({ j: [...m.keys()], w: [...m.values()] })), area };
}
const outBy = (t: number) => (p: V3): V3 => add(p, unit(H0.grad(...p) as V3), t);
const largeMesh = (t: number, level = 4) => meshOf(level, (d) => H0.ray(d) as V3, (p) => p[2] >= edgeZ(H0, p[0]), outBy(t));
/** Exact-edge area at offset t, cm²: many small patches, so the edge steps average out. */
const grossArea = (t: number) => largeMesh(t, 6).area / 100;

// ── 3. heat: the network of scripts/check-thermal-sink.ts, on the real shape with a fine exterior mesh ───────────────
process.chdir(ROOT);
const SK = await import("../../../scripts/check-thermal-sink"), MT = await import("../../../scripts/check-thermal-multitile");
const A_T = MT.TILE_AREA, R_IN = MT.R_IN, FACE = MT.FACE_LIMIT, R_CX = MT.R_GAP_STAGNANT + SK.R_SOLID_OUT, heat = MT.heatW, TILE_W = MT.OP.libMin;
interface HeatCfg { mesh: Mesh; centres: V3[]; hEff: number; kt: number; openCm2: number; rFS?: number }
/** Influence of each driven tile on each face, plus the undriven split between room and head. Every conductance is constant, so results add up. */
function influence(c: HeatCfg, only?: number[]) {
  const { v, a, adj } = c.mesh, nV = v.length, nT = c.centres.length, rIn = R_IN - MT.R_FS + (c.rFS ?? MT.R_FS), foot: { i: number; g: number }[][] = [], used = new Uint8Array(nV), rFoot = Math.sqrt((A_T * 1e6) / Math.PI);
  const best = v.map((p) => { let b = -1, d = rFoot; c.centres.forEach((q, i) => { const e = hyp(...sub(p, q)); if (e < d) { d = e; b = i; } }); return b; });
  for (let t = 0; t < nT; t++) { let ids = best.flatMap((b, i) => (b === t ? [i] : [])); if (!ids.length) ids = [v.reduce((m, p, i) => (hyp(...sub(p, c.centres[t]!)) < hyp(...sub(v[m]!, c.centres[t]!)) ? i : m), 0)]; const s = sum(ids.map((i) => a[i]!)), G = A_T * (1 / MT.R_VIA + 1 / R_CX); foot.push(ids.map((i) => ({ i, g: (G * a[i]!) / s }))); ids.forEach((i) => (used[i] = 1)); }
  const open = sum(a.filter((_, i) => !used[i])), gOpen = (c.openCm2 / 1e4) / (rIn + R_CX), gA = a.map((x) => (x / 1e6) * c.hEff), gH = a.map((x, i) => (used[i] || !open ? 0 : (gOpen * x) / open)), gC = A_T / rIn;
  const n = nV + nT, D = new Float64Array(n); for (let i = 0; i < nV; i++) D[i] = gA[i]! + gH[i]! + c.kt * sum(adj[i]!.w); foot.forEach((f, t) => { D[nV + t] = gC; for (const { i, g } of f) { D[i]! += g; D[nV + t]! += g; } });
  const mul = (x: Float64Array) => { const y = new Float64Array(n); for (let i = 0; i < nV; i++) { let s = D[i]! * x[i]!; const { j, w } = adj[i]!; for (let k = 0; k < j.length; k++) s -= c.kt * w[k]! * x[j[k]!]!; y[i] = s; } foot.forEach((f, t) => { let s = D[nV + t]! * x[nV + t]!; for (const { i, g } of f) { s -= g * x[i]!; y[i]! -= g * x[nV + t]!; } y[nV + t] = s; }); return y; };
  const solve = (b: Float64Array) => { const x = new Float64Array(n), r = b.slice(), z = r.map((e, i) => e / D[i]!), p = z.slice(); let rz = 0, r0 = 0; for (let i = 0; i < n; i++) { rz += r[i]! * z[i]!; } r0 = rz; for (let it = 0; it < 4000 && rz > 1e-14 * r0; it++) { const q = mul(p); let pq = 0; for (let i = 0; i < n; i++) pq += p[i]! * q[i]!; const al = rz / pq; let nz = 0; for (let i = 0; i < n; i++) { x[i]! += al * p[i]!; r[i]! -= al * q[i]!; z[i] = r[i]! / D[i]!; nz += r[i]! * z[i]!; } const be = nz / rz; rz = nz; for (let i = 0; i < n; i++) p[i] = z[i]! + be * p[i]!; } return x; };
  const room = new Float64Array(n); gA.forEach((g, i) => (room[i] = g)); const u = solve(room), kF = 1 - MT.R_JF / rIn; // face = core + (junction - core) * kF
  const J: number[][] = Array.from({ length: nT }, (_, t) => { if (only && !only.includes(t)) return []; const b = new Float64Array(n); b[nV + t] = 1; const x = solve(b); return Array.from({ length: nT }, (_, k) => x[nV + k]! * kF); });
  return { idle: (amb: number) => Array.from({ length: nT }, (_, k) => MT.T_CORE + (amb - MT.T_CORE) * u[nV + k]! * kF), J, bodyHeat: (amb: number) => { let q = 0; for (let i = 0; i < nV; i++) q += gA[i]! * (MT.T_CORE - amb) * (1 - u[i]!); return q; } };
}
type Inf = ReturnType<typeof influence>;
const faceMax = (f: Inf, set: number[], elec: number, amb: number) => { const i0 = f.idle(amb); return Math.max(...i0.map((t, k) => t + sum(set.map((s) => f.J[s]![k]!)) * heat(elec))); };
/** Total electrical watts, shared equally over the set, that put the hottest face at 42 °C. */
const maxWatts = (f: Inf, set: number[], amb: number) => { const i0 = f.idle(amb); return set.length * Math.max(0, Math.min(...i0.map((t, k) => (FACE - t) / (sum(set.map((s) => f.J[s]![k]!)) * heat(1))))); };
const spreadOrder = (() => { const c = TILES.map((t) => t.p), crown = c.reduce((m, p, i) => (p[2] > c[m]![2] ? i : m), 0), o = [crown]; while (o.length < c.length) { let b = -1, bd = -1; c.forEach((p, i) => { if (o.includes(i)) return; const d = Math.min(...o.map((k) => hyp(...sub(p, c[k]!)))); if (d > bd) { bd = d; b = i; } }); o.push(b); } return o; })();
const ceiling = (f: Inf, elec: number, amb: number) => { let n = 0; while (n < TILES.length && faceMax(f, spreadOrder.slice(0, n + 1), elec, amb) <= FACE) n++; return n; };
/** Six tiles spread as far apart as possible, and the seven that share the largest controller board. */
const SIX = spreadOrder.slice(0, 6), BIG = BOARDS.find((b) => b.length === 7)!;
const HUB_DIAL = 74, EARS = 100, dSphere = (t: number) => 2 * ((LARGE.L / 2 + LARGE.B / 2 + (LARGE.H - H0.zg)) / 3 + t) / 1000;
const FACE_CM2 = shellOf(LARGE).areaCm2, OPEN = FACE_CM2 - TILES.length * A_T * 1e4;
const cfg = (t: number, kt: number, o: { ears?: boolean; occl?: number; rFS?: number; hk?: number; level?: number; fine?: boolean } = {}): HeatCfg => {
  const mesh = o.level && o.level !== 4 ? largeMesh(t, o.level) : o.fine ? meshAt(t) : gridAt(t), gross = grossAt(t), h = SK.hExtCorrelation(10, 303, dSphere(t)) * (o.hk ?? 1), f = o.occl ?? 0, hO = (1 - f) * h + f / (1 / h + SK.OCCLUSION.rAdd);
  return { mesh, centres: TILES.map((x) => add(x.p, x.n, t)), hEff: (hO * (gross - HUB_DIAL - (o.ears ? EARS : 0)) * 100) / mesh.area, kt: SK.KT_SHELL_BARE + kt, openCm2: OPEN, rFS: o.rFS };
};
const memo = <R,>(fn: (t: number) => R) => { const m = new Map<number, R>(); return (t: number) => { const k = rd(t, 3); if (!m.has(k)) m.set(k, fn(t)); return m.get(k)!; }; }, meshAt = memo((t) => largeMesh(t)), grossAt = memo(grossArea);
/** The documented model's cell size, one 40 mm cell per tile plus blank cells, joined by the border each pair really shares and the distance between them.
 * Until 2026-12-26 cells were joined by a cut-off distance, which left some driven cells with two or three joins and read high (checks/thermal/thermal.md section 10). */
const gridAt = memo((t) => { const m = meshAt(t), v = TILES.map((x) => add(x.p, x.n, t)), n = Math.round((grossAt(t) * 100) / (SK.A_EXT_TILE * 1e6)); while (v.length < n) { let b = m.v[0]!, bd = -1; for (const p of m.v) { const d = Math.min(...v.map((q) => hyp(...sub(p, q)))); if (d > bd) { bd = d; b = p; } } v.push(b); } const a = v.map(() => 0), own = m.v.map((p, i) => { let b = 0, d = 1e9; v.forEach((q, k) => { const e = hyp(...sub(p, q)); if (e < d) { d = e; b = k; } }); a[b]! += m.a[i]!; return b; });
  const joins = v.map(() => new Map<number, number>()); m.adj.forEach((e, i) => e.j.forEach((k, q) => { const A = own[i]!, B = own[k]!; if (A === B) return; const u = sub(v[B]!, v[A]!), D2 = dot(u, u); joins[A]!.set(B, (joins[A]!.get(B) ?? 0) + (e.w[q]! * dot(sub(m.v[k]!, m.v[i]!), u)) / D2); }));
  return { v, a, area: sum(a), adj: joins.map((x) => ({ j: [...x.keys()], w: [...x.values()] })) } as Mesh; });
const FILMS = [ // conductivity, density and electrical conductivity: Panasonic PGS datasheet as read in review/G1-emf-thermal.md 5.3
  { id: "none", n: 0, um: 0, k: 0, rho: 0, S: 0 }, { id: "1 x 100 µm", n: 1, um: 100, k: 700, rho: 0.85, S: 1e6 }, { id: "2 x 70 µm", n: 2, um: 70, k: 1000, rho: 1.21, S: 1e6 }, { id: "2 x 100 µm", n: 2, um: 100, k: 700, rho: 0.85, S: 1e6 },
  { id: "4 x 25 µm", n: 4, um: 25, k: 1600, rho: 1.9, S: 2e6 }, { id: "3 x 40 µm", n: 3, um: 40, k: 1350, rho: 1.8, S: 1e6 }, { id: "3 x 70 µm", n: 3, um: 70, k: 1000, rho: 1.21, S: 1e6 }, { id: "4 x 40 µm", n: 4, um: 40, k: 1350, rho: 1.8, S: 1e6 }, { id: "5 x 40 µm", n: 5, um: 40, k: 1350, rho: 1.8, S: 1e6 }, { id: "6 x 40 µm", n: 6, um: 40, k: 1350, rho: 1.8, S: 1e6 } ];
const ktF = (f: (typeof FILMS)[number]) => f.n * f.um * 1e-6 * f.k, PICK = FILMS.find((f) => f.id === "5 x 40 µm")!;
function caseRow(f: Inf) {
  const fi = (s: number[], amb: number) => rd(faceMax(f, s, TILE_W, amb)), w = (s: number[], amb: number) => rd(maxWatts(f, s, amb));
  return { faceSixSpread: { c25: fi(SIX, 25), c30: fi(SIX, 30), c35: fi(SIX, 35) }, faceOneBoardOfSeven: { c25: fi(BIG, 25), c30: fi(BIG, 30), c35: fi(BIG, 35) }, tilesHeld: { c25: ceiling(f, TILE_W, 25), c30: ceiling(f, TILE_W, 30), c35: ceiling(f, TILE_W, 35) }, wattsSixSpread: { c25: w(SIX, 25), c30: w(SIX, 30) }, wattsBoardOfSeven: { c25: w(BIG, 25), c30: w(BIG, 30) }, wattsAll35: { c25: w(spreadOrder, 25), c30: w(spreadOrder, 30) } };
}
function heatStudy() {
  // The original model, unmodified, on its own 80-socket shell.
  const drv = (n: number) => { const q = new Array(MT.N_SOCKETS).fill(0); for (const i of MT.distributed(n)) q[i] = heat(TILE_W); return q; }, old = (kt: number) => rd(Math.max(...SK.steadySink(drv(6), { amb: 25, ktSpreader: kt }).f), 2);
  // Bridge: this solver on that same shell and those sockets.
  const map = require(join(ROOT, "hardware/np_socket_map_v1.json")), E = map.ellipsoidSemiAxesMm, ax: V3 = [E.foreAft + 9, E.lateral + 9, E.vertical + 9], onE = (d: V3): V3 => { const k = 1 / hyp(d[0] / ax[0], d[1] / ax[1], d[2] / ax[2]); return [d[0] * k, d[1] * k, d[2] * k]; };
  const m80 = meshOf(4, onE, (p) => p[2] >= 0, (p) => p), c80 = map.sockets.map((s: any) => onE([s.xMm, s.yMm, Math.max(0, -s.zMm)])) as V3[], set80 = MT.distributed(6);
  const bridge = (kt: number) => { const f = influence({ mesh: m80, centres: c80, hEff: (SK.H_EXT_SPEC * SK.A_EXT_EFF * 1e6) / m80.area, kt: SK.KT_SHELL_BARE + kt, openCm2: 0 }, set80); return rd(Math.max(...f.idle(25).map((t, k) => t + sum(set80.map((s) => f.J[s]![k]!)) * heat(TILE_W))), 2); };
  const c80g = MT.SOCKETS.map((_, i) => [i * 1000, 0, 0] as V3), g80: Mesh = { v: c80g, a: c80g.map(() => SK.A_EXT_TILE * 1e6), area: SK.A_EXT_EFF * 1e6, adj: MT.NEIGH.map((j) => ({ j, w: j.map(() => MT.HEX_EDGE_M / MT.CENTRE_PITCH_M) })) };
  const port = (kt: number) => { const f = influence({ mesh: g80, centres: c80g, hEff: SK.H_EXT_SPEC, kt: SK.KT_SHELL_BARE + kt, openCm2: 0 }, set80); return rd(Math.max(...f.idle(25).map((t, k) => t + sum(set80.map((s) => f.J[s]![k]!)) * heat(TILE_W))), 2); };
  // Hand check of the fine mesh: one evenly heated 40 mm tile-sized disc on a wide cooled sheet, mean rise per watt, against the closed form (Bessel functions).
  const bes = (m: number, x: number, k: boolean) => { let s = 0; const N = 4000, U = k ? 12 : Math.PI; for (let i = 0; i < N; i++) { const u = ((i + 0.5) * U) / N; s += k ? Math.exp(-x * Math.cosh(u)) * Math.cosh(m * u) : (Math.exp(x * Math.cos(u)) * Math.cos(m * u)) / Math.PI; } return (s * U) / N; };
  const discRise = (kt: number, h: number) => { const r = Math.sqrt(A_T / Math.PI), x = r * Math.sqrt(h / kt); return (1 - 2 * bes(1, x, true) * bes(1, x, false)) / (A_T * h); };
  const sheet = (() => { const n = 121, p = 6, v: V3[] = [], a: number[] = [], adj: Mesh["adj"] = []; for (let i = 0; i < n * n; i++) { const x = i % n, y = (i - x) / n; v.push([(x - 60) * p, (y - 60) * p, 0]); a.push(p * p); const j = [x > 0 ? i - 1 : -1, x < n - 1 ? i + 1 : -1, y > 0 ? i - n : -1, y < n - 1 ? i + n : -1].filter((q) => q >= 0); adj.push({ j, w: j.map(() => 1) }); } return { v, a, adj, area: sum(a) } as Mesh; })();
  const G = 1 / MT.R_VIA + 1 / R_CX, kF0 = 1 - MT.R_JF / R_IN, handCheck = [0.031, 0.101, 0.181].map((kt) => { const h = 7.8, f = influence({ mesh: sheet, centres: [[0, 0, 0]], hEff: h, kt, openCm2: 0 }), j = f.J[0]![0]! / kF0, up = (1 - (j * A_T) / R_IN); return { kt, solver: rd((j - up / (G * A_T)) / up, 1), closedForm: rd(discRise(kt, h), 1) }; });
  const t = tT1, films = FILMS.map((f) => { const g = f.n * f.um * 1e-6 * f.S, i = influence(cfg(t, ktF(f))); return { film: f.id, filmWperK: rd(ktF(f), 3), withShellWperK: rd(ktF(f) + SK.KT_SHELL_BARE, 3), filmMm: rd((f.n * f.um) / 1000, 3), sheetS: rd(g, 0), under250S: g <= 250, grams: rd((f.n * f.um * 1e-4) * f.rho * grossAt(t), 0), ...caseRow(i), fineMesh: caseRow(influence(cfg(t, ktF(f), { fine: true }))) }; });
  const grid = [0, 0.03, 0.06, 0.09, 0.12, 0.15, 0.2, 0.25, 0.35, 0.5, 0.8, 100], sweepG = grid.map((k) => influence(cfg(t, k))), sweepF = grid.map((k) => influence(cfg(t, k, { fine: true })));
  const need = (sweep: Inf[], s: number[], amb: number) => { const y = sweep.map((f) => faceMax(f, s, TILE_W, amb)); if (y.at(-1)! > FACE) return null; const i = y.findIndex((v) => v <= FACE); return i <= 0 ? rd(SK.KT_SHELL_BARE, 3) : rd(SK.KT_SHELL_BARE + grid[i - 1]! + ((y[i - 1]! - FACE) / (y[i - 1]! - y[i]!)) * (grid[i]! - grid[i - 1]!), 3); };
  const required = Object.fromEntries([25, 30, 35].map((a) => [`c${a}`, { sixSpread: need(sweepG, SIX, a), boardOfSeven: need(sweepG, BIG, a), fineMesh: { sixSpread: need(sweepF, SIX, a), boardOfSeven: need(sweepF, BIG, a) } }])), perfect = caseRow(sweepG.at(-1)!);
  const pick = ktF(PICK), S = (o: Parameters<typeof cfg>[2], kt = pick) => { const f = influence(cfg(t, kt, o)); return { faceSixSpread25: rd(faceMax(f, SIX, TILE_W, 25)), faceBoardOfSeven25: rd(faceMax(f, BIG, TILE_W, 25)), faceBoardOfSeven30: rd(faceMax(f, BIG, TILE_W, 30)), tiles25: ceiling(f, TILE_W, 25), tiles30: ceiling(f, TILE_W, 30) }; };
  const gapR = (mm: number) => 1 / (0.026 / (mm / 1000) + 6); // still air plus radiation (A)
  const sens = { base: S({}), earsAlsoTaken100cm2: S({ ears: true }), filmAt80PercentOfDatasheet: S({}, 0.8 * pick), outsideCoefficientMinus25Percent: S({ hk: 0.75 }), outsideCoefficientPlus25Percent: S({ hk: 1.25 }), faceToScalpGap7p9mm: S({ rFS: MT.R_FS + gapR(7.9) }), covered70Percent: S({ occl: 0.7 }), fineMesh: S({ fine: true }), fineMeshHalved: S({ level: 5 }) };
  const base = influence(cfg(t, pick));
  // OI-SINK-10: exterior as stacked, against exterior 3 mm larger.
  // On the fine mesh: the coarse cells are laid out afresh for each size, and that alone moves the answer by more than the effect sought.
  const loft = (dt: number) => { const T = t + dt, f = influence(cfg(T, pick, { fine: true })), covered = (x: number) => rd(faceMax(influence(cfg(T, pick, { fine: true, occl: x }), BIG), BIG, TILE_W, 25), 2), area = grossAt(T) - HUB_DIAL; return { ...env(T), grossCm2: rd(grossAt(T), 0), coolingCm2: rd(area, 0), rSinkKperW: rd(1 / ((SK.hExtCorrelation(10, 303, dSphere(T)) * area) / 1e4), 2), face: { six25: rd(faceMax(f, SIX, TILE_W, 25), 2), seven25: rd(faceMax(f, BIG, TILE_W, 25), 2), seven30: rd(faceMax(f, BIG, TILE_W, 30), 2) }, seven25With70PercentCovered: covered(0.7), seven25AllCovered: covered(1), wattsSeven25: rd(maxWatts(f, BIG, 25), 2) }; };
  const A = loft(0), B = loft(3), extra = influence(cfg(t, pick + 0.054, { fine: true })), T2 = loft(tT2 - tT1);
  const add3 = (grossAt(t) + grossAt(t + 3)) / 2 * 0.3;
  const metal = (d: number, k: number, rho: number) => { const L = t - 0.75 - 0.4, area = Math.PI * (d / 2) ** 2; return { diameterMm: d, lengthMm: rd(L), KperW: rd(L / 1000 / (k * area * 1e-6), 2), gramsEach: rd((area * L * rho) / 1000, 1), gramsAll35: rd((35 * area * L * rho) / 1000, 0) }; };
  return { tileWattsElectrical: TILE_W, faceLimitC: FACE, original80: { film1500: old(0.15), film700: old(0.07), bare: old(0) }, samePort80: { film1500: port(0.15), film700: port(0.07), bare: port(0) }, fineMeshHandCheckKperW: handCheck, fineMeshOn80: { film1500: bridge(0.15), film700: bridge(0.07), bare: bridge(0) }, idleBodyHeatW: { c25: rd(base.bodyHeat(25)), c30: rd(base.bodyHeat(30)) }, films, requiredTotalWperK: required, perfectSpreader: perfect, chosen: PICK.id, sensitivity: sens,
    loft: { A_asStacked: A, B_exterior3mmLarger: B, T2_16mmTiles: T2, B_extraGramsSolidCarbon: rd(add3 * 1.55, 0), B_extraGramsFoamCore: rd(add3 * 0.1, 0), oneMoreSheetInsteadOfB_seven25: rd(faceMax(extra, BIG, TILE_W, 25), 2) },
    landing: { note: "extra rise per watt if a post lands on an 8 mm spot and not over the tile's width", KperW: rd(((r) => { const kt = SK.KT_SHELL_BARE + pick, h = 7.8, x = r * Math.sqrt(h / kt); return (1 - 2 * bes(1, x, true) * bes(1, x, false)) / (Math.PI * r * r * h); })(0.004) - discRise(SK.KT_SHELL_BARE + pick, 7.8), 1) }, post: { modelNeedsKperW: rd(MT.R_VIA / A_T, 2), copper8mm: metal(8, 400, 8.96), aluminium8mm: metal(8, 167, 2.7), aluminium12mm: metal(12, 167, 2.7) } };
}

// ── 4. tiles against the shell; the plate each board needs ───────────────────────────────────────────────────────────
const alongTo = (h: Head, p: V3, n: V3) => { let lo = -30, hi = 40; for (let i = 0; i < 34; i++) { const m = (lo + hi) / 2; if (h.f(...add(p, n, m)) < 1) lo = m; else hi = m; } return lo; };
function tileShape() {
  const corners = TILES.flatMap((t) => { const b = cross(t.n, t.e); return [30, 90, 150, 210, 270, 330].map((a) => { const c = Math.cos(a * RAD) * RC, s = Math.sin(a * RAD) * RC; return alongTo(H0, add(add(add(t.p, t.e, c), b, s), t.n, -sag(RC)), t.n); }); });
  // Height of each tile's back above its board's middle plane, against one shared plate curve for all seven boards.
  const pts = BOARDS.map((b) => { const c = b.map((i) => add(TILES[i]!.p, TILES[i]!.n, 17)), m = c.reduce((a, p) => add(a, p, 1 / c.length), [0, 0, 0] as V3), n = unit(b.reduce((a, i) => add(a, TILES[i]!.n), [0, 0, 0] as V3)); return c.map((p) => { const d = sub(p, m), h = dot(d, n); const u = unit(cross(n, [0, 1, 0.01])), w = cross(n, u); return { h, x: dot(d, u), y: dot(d, w), r2: Math.max(0, dot(d, d) - h * h) }; }); });
  const res = (R: number, g: { h: number; x: number; y: number; r2: number }[]) => { let e = g.map((q) => q.h + q.r2 / (2 * R)); for (let it = 0; it < 60; it++) { const m = sum(e) / e.length; e = e.map((v) => v - m); for (const k of ["x", "y"] as const) { const b = sum(g.map((q, i) => q[k] * e[i]!)) / (sum(g.map((q) => q[k] ** 2)) || 1); e = e.map((v, i) => v - b * g[i]![k]); } } return (Math.max(...e) - Math.min(...e)) / 2; };
  let R = 0, best = 1e9; for (let k = 70; k <= 200; k++) { const w = Math.max(...pts.map((g) => res(k, g))); if (w < best) { best = w; R = k; } }
  return { cornerTowardHeadMm: { p95: rd(quant(corners, 0.95), 2), worst: rd(Math.max(...corners), 2) }, cornerAwayFromHeadMm: { p95: rd(-quant(corners, 0.05), 2), worst: rd(-Math.min(...corners), 2) }, sharedPlateRadiusMm: R, plungerMismatchPlusMinusMm: { perBoard: pts.map((g) => rd(res(R, g), 2)), worst: rd(best, 2) } };
}

// ── 5. room for the net at the nine electrode sites, on the modelled adults ──────────────────────────────────────────
const NINE = SITES.slice(0, 9), POD = 5.7; // electrode radius taken as the smallest pod (A)
/** Distance from a scalp point, along its normal, to the first hard surface over an electrode 11.4 mm across. */
function hardRoom(s: V3, g: V3, recess: number) {
  const u = unit(cross(g, Math.abs(g[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0])), v = cross(g, u); let min = 1e9, kind = "between tiles";
  for (let k = 0; k < 7; k++) {
    const a = k * 60 * RAD, o = k === 6 ? s : add(add(s, u, POD * Math.cos(a)), v, POD * Math.sin(a)), smooth = alongTo(H0, o, g), hit = add(o, g, smooth); let d = smooth + recess, kd = "between tiles";
    for (const t of TILES) { if (hyp(...sub(hit, t.p)) > 30) continue; const q = hexDist(t as any, W, hit); if (q > 0) continue; const c = add(t.p, t.n, -RM), oc = sub(o, c), b = dot(oc, g), D = b * b - dot(oc, oc) + RM * RM; if (D < 0) continue; const e = -b + Math.sqrt(D), rim = q > -BEZEL_W; d = e - (rim ? BEZEL : 0); kd = rim ? "bezel" : "window"; break; }
    if (d < min) { min = d; kind = kd; }
  }
  return { d: min, kind };
}
interface NetJob { group: string; n: number }
function netJob(j: NetJob) {
  const sh = shellOf(LARGE), shB = shellOf({ L: LARGE.L - 2 * BEZEL, B: LARGE.B - 2 * BEZEL, H: LARGE.H - BEZEL, p: LARGE.p } as Dims);
  return people(GROUPS.find((g) => g.id === j.group)!, j.n).map((q: Person) => {
    const h = new Head(q.L, q.B, q.H, q.p), s = seat(sh, h), { pts, zFpz } = sites1020(h), c = Math.cos(s.tiles.pitch * RAD), n = Math.sin(s.tiles.pitch * RAD), rot = (p: V3): V3 => [c * p[0] + n * p[2], p[1], -n * p[0] + c * p[2]];
    const S = NINE.map((k) => { const p = pts[k] as V3, g = unit(h.grad(...p) as V3); return { p: rot(p), g: rot(g) }; }), at = (i: number, lift: number): V3 => add(S[i]!.p, [s.tiles.tx, 0, s.tiles.tz - lift]), headZ = (p: V3, lift: number) => n * (p[0] - s.tiles.tx) + c * (p[2] - s.tiles.tz + lift);
    const covers = (lift: number) => Math.min(zFpz - headZ(sh.front as V3, lift), pts.Oz[2] - headZ(sh.rear as V3, lift)) >= POD, goes = s.reach >= POD;
    const lift = (room: number, f: (i: number, l: number) => number) => { let l = 0; while (l <= 25 && NINE.some((_, i) => f(i, l) < room)) l++; return l; }, ok = (l: number) => goes && l <= 25 && covers(l);
    const smooth = (i: number, l: number) => alongTo(H0, at(i, l), S[i]!.g), hard = (i: number, l: number) => hardRoom(at(i, l), S[i]!.g, 0).d, rec = (i: number, l: number) => hardRoom(at(i, l), S[i]!.g, 3).d;
    const L = { smooth4: lift(4, smooth), hard4: lift(4, hard), hard3: lift(3, hard), hard2: lift(2, hard), hard4recess: lift(4, rec), hard7: lift(7, hard) }, r = NINE.map((_, i) => hardRoom(at(i, 0), S[i]!.g, 0));
    return { goes, inBezel: seat(shB, h).reach >= POD, lifts: L, ok: Object.fromEntries(Object.entries(L).map(([k, l]) => [k, ok(l)])), sites: r.map((x, i) => ({ d: x.d, kind: x.kind, smooth: smooth(i, 0) })), raised: NINE.map((_, i) => hard(i, L.hard4)) };
  });
}
async function netStudy() {
  const jobs: NetJob[] = MAIN.map((g) => ({ group: g.id, n: 60 }));
  const res: any[] = (await Promise.all(jobs.map(async (j) => { const c = Bun.spawn(["bun", import.meta.path, "--job", JSON.stringify(j)], { stdout: "pipe", stderr: "inherit" }); const r = JSON.parse(await new Response(c.stdout).text()); if (await c.exited) throw new Error("job failed"); return r; }))).flat();
  const inn = res.filter((r) => r.goes), okd = (k: string) => inn.filter((r) => r.ok[k]), row = (k: string) => ({ works: pct(res.map((r) => r.ok[k])), worksWithoutRaising: pct(res.map((r) => r.ok[k] && r.lifts[k] === 0)), meanRaiseMm: rd(sum(okd(k).map((r) => r.lifts[k])) / Math.max(1, okd(k).length)) });
  return { people: res.length, goesOn: { smoothFace: pct(res.map((r) => r.goes)), bezelsStanding1mmInside: pct(res.map((r) => r.inBezel)) },
    electrode: { "4 mm, smooth face (as fit.json)": row("smooth4"), "4 mm, real bezels and tile curves": row("hard4"), "4 mm, bowl between tiles set back 3 mm": row("hard4recess"), "3 mm, real bezels and tile curves (or 4 mm with the stack moved out 1 mm)": row("hard3"), "2 mm, real bezels and tile curves (or 4 mm with the stack moved out 2 mm)": row("hard2"), "7 mm, real bezels and tile curves": row("hard7") },
    sites: NINE.map((k, i) => { const d = inn.map((r) => r.sites[i].d as number), is = (x: string) => pct(inn.map((r) => r.sites[i].kind === x)); return { site: k, smoothMedian: rd(quant(inn.map((r) => r.sites[i].smooth), 0.5)), roomP5: rd(quant(d, 0.05)), roomMedian: rd(quant(d, 0.5)), roomP95: rd(quant(d, 0.95)), has4mm: pct(d.map((x) => x >= 4)), limitedByBezel: is("bezel"), limitedByWindow: is("window"), limitedByBowl: is("between tiles"), medianOnceRaised: rd(quant(okd("hard4").map((r) => r.raised[i]), 0.5)) }; }) };
}

// ── 6. tolerance stacks ──────────────────────────────────────────────────────────────────────────────────────────────
const stack = (parts: [string, number, string][]) => ({ parts, worst: rd(sum(parts.map((p) => p[1])), 2), rss: rd(Math.sqrt(sum(parts.map((p) => p[1] ** 2))), 2) });
function tolerances(plate: number) {
  const contactA = stack([["tile body depth", 0.3, "source"], ["socket wall", 0.2, "source"], ["spring-pin height", 0.1, "assumed"], ["tile pad plane", 0.1, "assumed"], ["seat curve, both parts", 0.1, "assumed"]]);
  const contactB = stack([["tile back to pad plane", 0.1, "assumed"], ["socket seat to pin base", 0.1, "assumed"], ["spring-pin height", 0.1, "assumed"], ["seat curve, both parts", 0.1, "assumed"]]);
  const doc = stack([["clamp station", 0.3, "source"], ["gap", 0.5, "source"]]);
  const own = stack([["clamp station", 0.3, "source"], ["gap", 0.5, "source"], ["socket wall", 0.2, "source"]]), clamp = stack([...own.parts, ["one plate shape on seven boards", plate, "calculated"]]), form = 0.5;
  const close = stack([["gap", 0.5, "source"], ["board thickness", 0.08, "source"], ["inner bowl shape", form, "assumed"], ["outer bowl shape", form, "assumed"]]), comp = 0.8 + 1.45, clear = (g: number) => ({ gap: g, nominal: rd(g - comp, 2), worst: rd(g - comp - close.worst, 2), rss: rd(g - comp - close.rss, 2) });
  const pre = 0.3, order = 0.6;
  const outer = stack(LAYERS.filter((l) => l.tol).map((l) => [l.id, l.tol!, "source"] as [string, number, string]));
  return { tileToSocket: { seatOnFront: contactA, seatOnBack: contactB, documentedBlindMate: 0.5, pinTravelNeeded: { seatOnFront: rd(2 * contactA.worst + pre + order, 2), seatOnBack: rd(2 * contactB.worst + pre + order, 2), note: "two times worst case, plus 0.3 least deflection and 0.6 for three mating heights, all assumed" } }, clamp: { documented: doc, plateMadeForItsBoard: own, onePlateShapeForAll: clamp }, bowlClosing: { stack: close, componentPlane: comp, clearance: [clear(7), clear(6), clear(5), clear(3)] }, scalpToOutside: outer };
}

// ── 7. mass ──────────────────────────────────────────────────────────────────────────────────────────────────────────
function mass(film: number) {
  const ar = memo(grossArea), n = TILES.length, per = 6 * RC, cm = (mm2: number, mm: number, rho: number) => (mm2 * mm * rho) / 1000, tile = A_T * 1e6;
  const rows: { part: string; nom: number; lo: number; hi: number; basis: string }[] = [], put = (part: string, nom: number, lo: number, hi: number, basis: string) => rows.push({ part, nom: rd(nom, 0), lo: rd(lo, 0), hi: rd(hi, 0), basis });
  const tileG = (wall: number, d: number, e: number) => cm(per * (d - 2), wall, 1.18) + cm(tile, 2, 1.18) + cm(tile, 0.75, 1.03) + e, zi = (t: number) => ar(t) * 100;
  put("35 tiles", n * tileG(1.5, 14, 6), n * tileG(1.2, 12, 4), n * tileG(2.0, 16, 12), "hollow PC/ABS body, 1.5 mm wall, 2 mm back, window, 6 g of electronics each");
  const mid = zi(15.9); put("inner bowl, floor and pocket walls", cm(mid, 2.25, 1.53) + n * cm(per * 12, 1.2, 1.53) + cm(OPEN * 100, 1.5, 1.53), cm(mid, 2.0, 1.53) + n * cm(per * 10, 1.0, 1.53) + cm(OPEN * 100, 1.2, 1.53), cm(mid, 2.5, 1.53) + n * cm(per * 14, 1.5, 1.53) + cm(OPEN * 100, 2, 1.53), "glass-filled PBT, 2.25 mm floor, 1.2 mm pocket walls, 1.5 mm face between tiles");
  put("7 clamp plates, levers, plungers", n * cm(tile, 1.75, 1.53) + 7 * 8 + n * 0.5, n * cm(tile, 1.2, 1.53) + 7 * 5 + n * 0.3, n * cm(tile, 3, 1.53) + 7 * 15 + n * 1, "station half full of glass-filled polymer, 8 g lever, 0.5 g plunger");
  put("7 controller boards, tails, socket pins, rear node", 7 * 5 + 7 * 5 + n * 1.5 + 30, 7 * 3 + 7 * 3 + n * 1 + 15, 7 * 9 + 7 * 9 + n * 3 + 60, "allowances; no outline is on file");
  const oI = zi(tT1 - 3.2), oL = zi(tT1 - 0.4 - 1.25), oX = zi(tT1);
  put("EMF L3 palladium-polyester", (oI / 1e6) * 80, (oI / 1e6) * 60, (oI / 1e6) * 120, "80 g/m²");
  put("EMF L2 mu-metal and PETG", cm(oI, 0.2, 8.7) + cm(oI, 0.3, 1.27), cm(oI, 0.2, 8.7) + cm(oI, 0.2, 1.27), cm(oI, 0.2, 8.74) + cm(oI, 0.4, 1.27), "0.2 mm mu-metal, 0.3 mm PETG");
  put("EMF L1 carbon-fibre shell", cm(oL, 2.5, 1.55), cm(oL, 2.2, 1.5), cm(oL, 2.8, 1.6), "2.5 mm laminate");
  put("spreader, bonds and overwrap", film + cm(oX, 0.2, 1.3), film + cm(oX, 0.1, 1.3), film * 1.3 + cm(oX, 0.35, 1.3), "chosen film, 0.2 mm of bond and dielectric");
  put("4 latches, rim lip and bead, coils, fluxgates", 60 + 45 + 80 + 15, 40 + 25 + 40 + 10, 100 + 80 + 200 + 30, "allowances; coils have no design");
  const shell = { nom: sum(rows.map((r) => r.nom)), lo: sum(rows.map((r) => r.lo)), hi: sum(rows.map((r) => r.hi)) };
  return { rows, withoutHeatPosts: shell, notCounted: "heat posts (section heat.post), dial, bridge, wings, net, hub, goggles, ear cups, cables" };
}

// ── 8. drawing: one radial section, to scale ─────────────────────────────────────────────────────────────────────────
function drawing(out: any) {
  const K = 21, X0 = 250, X1 = 1010, gap = 7.9, top = 70, tot = 2 + gap + tT1, yOf = (r: number) => top + (tT1 - r) * K, R = (x0: number, x1: number, r0: number, r1: number, fill: string, extra = "") => `<rect x="${x0.toFixed(1)}" y="${yOf(r1).toFixed(1)}" width="${(x1 - x0).toFixed(1)}" height="${((r1 - r0) * K).toFixed(1)}" fill="${fill}" ${extra}/>`;
  const s: string[] = [], r = [0]; for (const l of LAYERS) r.push(r.at(-1)! + l.nom); const [, win, body, wall, clamp, gapO, l3, l2, l1, sp] = r as number[]; const mm = 11, ta = 330, tb = ta + W * mm, ln = 'stroke="#333" stroke-width="0.8"', w2 = tb + 1.5 * mm;
  s.push(R(X0, X1, -gap - 2, -gap, "#e9b9a0"), R(X0, X1, -gap, -gap + 1.3, "#8a6a4f"));
  s.push(R(X0, X1, 0, wall!, "#c9cfd6", ln)); // inner bowl
  const tileAt = (a: number, b: number) => { s.push(R(a, b, 0, body!, "#f4f1e8", ln), R(a + BEZEL_W * mm, b - BEZEL_W * mm, 0, win!, "#8fd0ea", ln), R(a, a + BEZEL_W * mm, -BEZEL, win!, "#e0a83a", ln), R(b - BEZEL_W * mm, b, -BEZEL, win!, "#e0a83a", ln)); };
  s.push(`<clipPath id="c"><rect x="${X0}" y="0" width="${X1 - X0}" height="2000"/></clipPath>`); tileAt(ta, tb); s.push('<g clip-path="url(#c)">'); tileAt(w2 + 9 * mm, w2 + 49 * mm); tileAt(ta - 1.5 * mm - 40 * mm, ta - 1.5 * mm); s.push("</g>");
  for (let i = 0; i < 5; i++) s.push(R(ta + 70 + i * 60, ta + 104 + i * 60, win! + 0.6, win! + 1.4, "#d9534f")); s.push(R(ta + 60, tb - 60, win! + 1.4, win! + 1.8, "#3f8f5f"), R(ta + 60, ta + 60 + 22 * mm * 0.6, body! - 3.5, body! - 2.7, "#3f8f5f"));
  for (let i = 0; i < 9; i++) s.push(R(ta + 64 + i * 14, ta + 69 + i * 14, body! - 0.5, body! + 1.1, "#b8860b"));
  s.push(R(ta + 20, w2 - 20, wall! + 0.3, wall! + 2.6, "#8d99ae", ln), R(ta + 330, ta + 346, body!, wall! + 0.3, "#555")); // plate and plunger
  s.push(R(X0, X1, clamp!, gapO!, "#ffffff"), R(ta + 40, ta + 290, clamp!, clamp! + 0.8, "#2e7d4f"), R(ta + 70, ta + 110, clamp! + 0.8, clamp! + 2.0, "#222"), R(ta + 140, ta + 166, clamp! + 0.8, clamp! + 2.25, "#222"), R(ta + 200, ta + 250, clamp! + 0.8, clamp! + 1.4, "#222"), R(ta + 290, X1, clamp!, clamp! + 0.2, "#c46a1b"));
  s.push(R(ta + 385, ta + 385 + 8 * mm * 0.5, win! + 0.6, gapO!, "#d08b5b", 'stroke="#7a4a22" stroke-dasharray="4 3"'));
  s.push(R(X0, X1, gapO!, l3!, "#7d5ba6"), R(X0, X1, l3!, l2!, "#4a6fa5"), R(X0, X1, l2!, l1!, "#3a3a3a"), R(X0, X1, l1!, sp!, "#111"), R(X0, X1, sp! - 0.12, sp!, "#e76f51"));
  const ex = w2 + 0.5 * mm, eY = -gap; s.push(R(ex, ex + 11.4 * mm * 0.7, eY, eY + 4, "#2a9d8f", ln), R(X0, X1, eY + 1.3, eY + 1.9, "#9fd8cf", 'opacity="0.75"'));
  const labR: [number, string, number?][] = [[sp! - 0.1, "Overwrap, bonds and graphite film, 0.4 mm"], [l2! + 1.2, "EMF L1, carbon-fibre shell, 2.5 mm"], [l3! + 0.25, "EMF L2, mu-metal in PETG, 0.5 mm"], [l3! - 0.05, "EMF L3, palladium-polyester, 0.1 mm"], [clamp! + 4.3, "Service gap, 6 mm; 3.75 mm left above the parts", X1 - 60], [clamp! + 0.1, "Wiring tail, 0.2 mm, in the gap"], [wall! + 1.5, "Clamp station, 3.5 mm: plate, lever, plunger"], [body! + 1.1, "Socket wall and flex, 2.25 mm"], [body! - 7, "Tile body, 14 mm (16 mm kept for Pro)"], [win! / 2, "Emitting face = datum, 0.75 mm window"], [-0.9, "Bezel, 1 mm towards the head", w2 + 11.5 * mm], [-gap + 3, "Electrode, 4 mm, in the soft net", ex + 8 * mm], [-gap + 0.6, "Hair, 1.3 mm flattened"], [-gap - 1, "Scalp"]];
  const labL: [number, number, string][] = [[clamp! + 1.8, ta + 72, "Controller parts, 1.45 mm"], [clamp! + 0.4, ta + 42, "Controller board, 0.8 mm"], [body! + 0.5, ta + 66, "Spring contacts, 20"], [body! - 3.1, ta + 62, "Driver board"], [win! + 1, ta + 72, "Light sources"], [-gap / 2, X0 + 40, "Average gap, 7.9 mm"]];
  let y = 0; for (const [q, t, x = X1] of labR) { const yy = yOf(q); y = Math.max(y + 23, yy); s.push(`<path d="M${x} ${yy.toFixed(1)} H${X1} L${X1 + 22} ${y.toFixed(1)} H${X1 + 34}" class="l"/><text x="${X1 + 40}" y="${(y + 5).toFixed(1)}">${t}</text>`); }
  y = 0; for (const [q, x, t] of labL) { const yy = yOf(q); y = Math.max(y + 23, yy); s.push(`<path d="M${x} ${yy.toFixed(1)} L${X0 - 22} ${y.toFixed(1)} H${X0 - 32}" class="l"/><text x="${X0 - 38}" y="${(y + 5).toFixed(1)}" text-anchor="end">${t}</text>`); }
  s.push(`<path d="M${X0 + 40} ${yOf(-gap)} V${yOf(0)}" stroke="#c1121f"/>`, `<path d="M${ta + 407} ${yOf(9)} L${ta + 372} ${yOf(7)}" class="l"/><text x="${ta + 368}" y="${yOf(6.6)}" text-anchor="end">Heat post: not designed</text>`, `<path d="M${X0} ${yOf(0)} H${X1}" stroke="#c1121f" stroke-width="1.6" stroke-dasharray="9 5"/>`);
  const H = Math.ceil(top + tot * K + 60);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1460 ${H}" width="1460" height="${H}" font-family="Helvetica, Arial, sans-serif" font-size="16"><style>.l{stroke:#666;stroke-width:1;fill:none}</style><rect width="1460" height="${H}" fill="#fff"/><text x="30" y="34" font-size="22" font-weight="bold">Radial section through one tile: ${out.envelope.T1.stack.toFixed(1)} mm from emitting face to outside</text><text x="30" y="56" fill="#555">Heights to scale (${K} px per mm); widths and curvature are not. Calculated, not measured.</text>${s.join("\n")}<text x="30" y="${H - 18}" fill="#c1121f">Red dashed line: the 216 × 170 × 146 mm design face, which is the datum for every layer.</text></svg>\n`;
}

if (process.argv[2] === "--job") await Bun.write(Bun.stdout, JSON.stringify(netJob(JSON.parse(process.argv[3]!))));
else {
  const net = netStudy(), shape = tileShape(), heatR = heatStudy(), film = heatR.films.find((f) => f.film === PICK.id)!.grams;
  const out: any = { _generator: "hardware/design/interfaces/radial-stack.ts", _status: "Calculated, not measured. Working file, not a controlled document.", datum: "emitting face = 216 x 170 x 146 mm inner face", tiles: TILES.length, boards: BOARDS.length, faceCm2: rd(FACE_CM2, 0), tileAreaCm2: rd(TILES.length * A_T * 1e4, 0),
    layers: LAYERS, envelope: { T1: env(tT1), T2spaceKept: env(tT2), smallest: env(tMin), largest: env(tMax) }, exteriorCm2: { T1: rd(grossAt(tT1), 0), T2spaceKept: rd(grossAt(tT2), 0) }, tileShape: shape, tolerances: tolerances(shape.plungerMismatchPlusMinusMm.worst), net: await net, heat: heatR, mass: mass(film) };
  const text = JSON.stringify(out, null, 1) + "\n", svg = drawing(out), fJ = join(HERE, "radial-stack.json"), fS = join(HERE, "radial-stack.svg");
  if (process.argv.includes("--check")) { const a = (await Bun.file(fJ).text()) === text, b = (await Bun.file(fS).text()) === svg; console.log(a ? "radial-stack.json reproduced" : "radial-stack.json DIFFERS", b ? "radial-stack.svg reproduced" : "radial-stack.svg DIFFERS"); process.exit(a && b ? 0 : 1); }
  await Bun.write(fJ, text); await Bun.write(fS, svg); console.log(text);
}
