/**
 * Independent steady heat check of the one-shell helmet. CALCULATED, nothing measured. It changes no limit.
 *   bun hardware/design/checks/thermal/thermal.ts            write thermal.json and thermal.svg
 *   bun hardware/design/checks/thermal/thermal.ts --check    write nothing, exit 1 if either differs
 *
 * METHOD. The shell is a curved thin sheet: div(K grad T) = h (T - room) + g (T - body) - heat landing from the posts. It is solved with
 * bilinear finite elements on a grid fitted to the shell's own edge and ear notch, and a banded Cholesky factor. No code is taken from
 * scripts/check-thermal-*.ts, radial-stack.ts or structure.ts. Section 7 copies their cell rule on purpose, to find out what it does wrong.
 * Lengths in metres inside the solver, mm in the geometry. W, K, °C.
 */
import { join } from "path";
import { edgeZ, headOf, LARGE } from "../../cad/large/shape";

type V3 = [number, number, number];
const HERE = import.meta.dir, sum = (v: ArrayLike<number>) => { let s = 0; for (let i = 0; i < v.length; i++) s += v[i]!; return s; };
const rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; };
const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], along = (a: V3, b: V3, k: number): V3 => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k], len = (a: V3) => Math.hypot(a[0], a[1], a[2]), dist = (a: V3, b: V3) => len(sub(a, b)), dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const must = (ok: boolean, what: string) => { if (!ok) throw new Error(`thermal.ts: ${what}`); };

// ── 1. inputs, each with its source ──────────────────────────────────────────────────────────────────────────────────
const IN = {
  limit: 42, core: 37, // CLAUDE.md §4.2; NP-THERM-CFD-R1-001 §3
  tileArea: (Math.sqrt(3) / 2) * 0.04 ** 2, // hexagon 40 mm across flats
  heatShare: 0.65, tileW: 1.3, // NP-THERM-CFD-001 §4: 35 % leaves as light. 1.3 W electrical is NP-SES-PWR-001's old lowest protocol
  rBoardToFace: 0.005, rFaceToSkin: 0.039, rSkinToCore: 0.066, // m²K/W, NP-THERM-CFD-R1-001 as split in check-thermal-multitile.ts
  rGap: 0.23, rWall: 0.0051, // still air behind a tile; shell through its thickness (NP-THERM-SINK-001 §3.1, §3a)
  K: 0.291, Kbare: 0.021, // W/K in the sheet: five 40 µm graphite sheets 0.270, carbon and mu-metal 0.021 (structure.ts, radial-stack.md §7)
  emissivity: 0.9, view: 0.85, // NP-THERM-SINK-001 §3.2
  covered: 74, // cm² behind the rear dial and rear cover, radial-stack.md §7
  stack: 25, // mm, face to outside with the first, 14 mm deep, module. Kept for sections 7 and `firstPost`, and for heat-options.ts, which are history. The present stack is NOW.t
  plateK: 167, plateArea: 1186, // W/m·K; mm², board-envelopes.md
};
const R_IN = IN.rBoardToFace + IN.rFaceToSkin + IN.rSkinToCore, A = IN.tileArea;

// ── 2. grid, elements, banded solver ─────────────────────────────────────────────────────────────────────────────────
interface Grid { v: V3[]; el: number[][]; band: number; na: number }
/** ni rings of na points. `pole` joins ring 0 to one point; `wrap` closes the rings. Points of a ring are numbered from both ends at once, which keeps the matrix narrow. */
function grid(ni: number, na: number, pos: (i: number, j: number) => V3, o: { pole: boolean; wrap: boolean }): Grid {
  const v: V3[] = [], slot = (j: number) => (!o.wrap ? j : j < na / 2 ? 2 * j : 2 * (na - j) - 1), id = (i: number, j: number) => { const k = o.wrap ? j % na : j; return o.pole ? (i === 0 ? 0 : 1 + (i - 1) * na + slot(k)) : i * na + slot(k); };
  if (o.pole) v[0] = pos(0, 0);
  for (let i = o.pole ? 1 : 0; i <= ni; i++) for (let j = 0; j < na; j++) v[id(i, j)] = pos(i, j);
  const el: number[][] = []; let band = 0;
  for (let i = 0; i < ni; i++) for (let j = 0; j < (o.wrap ? na : na - 1); j++) { const e = [id(i, j), id(i + 1, j), id(i + 1, j + 1), id(i, j + 1)]; el.push(e); for (const a of e) for (const b of e) band = Math.max(band, a - b); }
  return { v, el, band, na };
}
const shape = (x: number, y: number) => [(1 - x) * (1 - y) / 4, (1 + x) * (1 - y) / 4, (1 + x) * (1 + y) / 4, (1 - x) * (1 + y) / 4], dx = (y: number) => [-(1 - y) / 4, (1 - y) / 4, (1 + y) / 4, -(1 + y) / 4], dy = (x: number) => [-(1 - x) / 4, -(1 + x) / 4, (1 + x) / 4, (1 - x) / 4];
const comb = (P: V3[], w: number[]): V3 => { const r: V3 = [0, 0, 0]; for (let a = 0; a < 4; a++) for (let c = 0; c < 3; c++) r[c]! += P[a]![c]! * w[a]!; return r; };
/** Area in m² of the patch round (x, y), and its metric. */
function metric(P: V3[], x: number, y: number) { const t = comb(P, dx(y)), s = comb(P, dy(x)), a = dot(t, t), b = dot(t, s), c = dot(s, s); return { a, b, c, J: Math.sqrt(Math.max(a * c - b * b, 0)) }; }
interface Field { g: Grid; /** m², share of area at each point */ area: Float64Array; /** lower band of the stiffness for K = 1 at every point */ stiff: Float64Array }
/** `thick` multiplies the conductivity from place to place. */
function assemble(g: Grid, thick: (p: V3) => number = () => 1): Field {
  const n = g.v.length, w = g.band + 1, stiff = new Float64Array(n * w), area = new Float64Array(n), G = 1 / Math.sqrt(3);
  for (const e of g.el) { const P = e.map((i) => g.v[i]!); for (const x of [-G, G]) for (const y of [-G, G]) { const m = metric(P, x, y), N = shape(x, y); if (m.J <= 0) continue; const X = dx(y), Y = dy(x), k = thick(comb(P, N)) / m.J;
    for (let a = 0; a < 4; a++) { area[e[a]!]! += (N[a]! * m.J) / 1e6; for (let b = 0; b < 4; b++) if (e[a]! >= e[b]!) stiff[e[a]! * w + e[b]! - e[a]! + g.band]! += k * (m.c * X[a]! * X[b]! - m.b * (X[a]! * Y[b]! + Y[a]! * X[b]!) + m.a * Y[a]! * Y[b]!); } } }
  return { g, area, stiff }; // dimensionless: mm cancel in a 2-D sheet
}
/** Factor K·stiff + diag(d), then solve for any number of loads. */
function factor(f: Field, K: number, d: Float64Array) {
  const n = f.g.v.length, b = f.g.band, w = b + 1, L = new Float64Array(n * w);
  for (let i = 0; i < n * w; i++) L[i] = K * f.stiff[i]!; for (let i = 0; i < n; i++) L[i * w + b]! += d[i]!;
  for (let i = 0; i < n; i++) { const lo = Math.max(0, i - b), oi = i * w + b - i; for (let j = lo; j <= i; j++) { const oj = j * w + b - j; let s = L[oi + j]!; for (let k = Math.max(lo, j - b); k < j; k++) s -= L[oi + k]! * L[oj + k]!; L[oi + j] = j === i ? Math.sqrt(s) : s / L[oj + j]!; } }
  return (load: Float64Array) => { const x = load.slice(); for (let i = 0; i < n; i++) { const o = i * w + b - i; let s = x[i]!; for (let k = Math.max(0, i - b); k < i; k++) s -= L[o + k]! * x[k]!; x[i] = s / L[o + i]!; } for (let i = n - 1; i >= 0; i--) { const o = i * w + b - i; x[i]! /= L[o + i]!; const v = x[i]!; for (let k = Math.max(0, i - b); k < i; k++) x[k]! -= L[o + k]! * v; } return x; };
}
/** Share of a unit load that each point takes, when it is spread evenly over the points of the sheet that `inside` accepts. */
function patch(f: Field, centre: V3, r: number, fineness = 6): Float64Array {
  const out = new Float64Array(f.g.v.length); let tot = 0;
  for (const e of f.g.el) { const P = e.map((i) => f.g.v[i]!); if (Math.min(...P.map((p) => dist(p, centre))) > r + 14) continue; for (let a = 0; a < fineness; a++) for (let b = 0; b < fineness; b++) { const x = -1 + (2 * a + 1) / fineness, y = -1 + (2 * b + 1) / fineness, N = shape(x, y); if (dist(comb(P, N), centre) > r) continue; const J = metric(P, x, y).J; tot += J; e.forEach((i, k) => (out[i]! += N[k]! * J)); } }
  must(tot > 0, "a heat patch missed the grid"); for (let i = 0; i < out.length; i++) out[i]! /= tot; return out;
}

// ── 3. checks of the solver against exact answers ────────────────────────────────────────────────────────────────────
const bessel = { I: (m: number, x: number) => { let t = m ? x / 2 : 1, s = t; for (let k = 1; k < 60; k++) { t *= (x * x) / 4 / (k * (k + m)); s += t; } return s; }, K: (m: number, x: number) => { const N = 6000, U = 14; let s = 0; for (let i = 0; i < N; i++) { const u = ((i + 0.5) * U) / N; s += Math.exp(-x * Math.cosh(u)) * Math.cosh(m * u); } return (s * U) / N; } };
function verify() {
  const K = 0.291, h = 7.8, order = (e: number[], r: number) => rd(Math.log(Math.abs(e.at(-2)! / e.at(-1)!)) / Math.log(r), 1);
  // (a) fin 120 x 30 mm, 1 W into one end, both faces lumped into h: T = q cosh(m(L-x)) / (K w m sinh(mL))
  const m = Math.sqrt(h / K), fin = [8, 16, 32].map((n) => { const g = grid(n, 5, (i, j) => [(120 * i) / n, (30 * j) / 4, 0], { pole: false, wrap: false }), f = assemble(g), q = new Float64Array(g.v.length), W = [1, 2, 2, 2, 1]; for (let j = 0; j < 5; j++) q[j] = W[j]! / 8; const T = factor(f, K, f.area.map((a) => a * h))(q)[2]!; return T - Math.cosh(m * 0.12) / (K * 0.03 * m * Math.sinh(m * 0.12)); });
  // (b) disc source 10 mm radius on a round sheet 90 mm radius, insulated edge
  const a = 0.01, b = 0.09, { I, K: Kb } = bessel, q0 = 1 / (Math.PI * a * a * h), r = I(1, m * b) / Kb(1, m * b), out = (x: number) => I(0, m * x) + r * Kb(0, m * x), dOut = (x: number) => I(1, m * x) - r * Kb(1, m * x), C1 = q0 / ((out(a) * I(1, m * a)) / dOut(a) - I(0, m * a)), mean = q0 + (C1 * 2 * I(1, m * a)) / (m * a), edge = ((C1 * I(1, m * a)) / dOut(a)) * out(b);
  const discs = [12, 24, 48].map((n) => { const g = grid(n, 4 * n, (i, j) => { const R = 90 * (i / n), p = (2 * Math.PI * j) / (4 * n); return [R * Math.cos(p), R * Math.sin(p), 0]; }, { pole: true, wrap: true }), f = assemble(g), s = patch(f, [0, 0, 0], 10, 10), T = factor(f, K, f.area.map((x) => x * h))(s); let mm = 0; s.forEach((w, i) => (mm += w * T[i]!)); return { mean: mm - mean, edge: T[1 + (n - 1) * 4 * n]! - edge }; });
  // (c) curved sheet: on a hemisphere T = (3 cos² - 1)/2 has no flow across the rim and needs a load of (6K/R² + h) T
  const sphere = [8, 16, 32].map((n) => { const R = 130, g = grid(n, 4 * n, (i, j) => { const t = (Math.PI / 2) * (i / n), p = (2 * Math.PI * j) / (4 * n); return [R * Math.sin(t) * Math.cos(p), R * Math.sin(t) * Math.sin(p), R * Math.cos(t)]; }, { pole: true, wrap: true }), f = assemble(g), ex = g.v.map((p) => (3 * (p[2] / R) ** 2 - 1) / 2), T = factor(f, K, f.area.map((x) => x * h))(Float64Array.from(ex, (e, i) => e * f.area[i]! * ((6 * K) / 0.13 ** 2 + h))); return Math.max(...ex.map((e, i) => Math.abs(T[i]! - e))); });
  return { fin: { exactKperW: rd(Math.cosh(m * 0.12) / (K * 0.03 * m * Math.sinh(m * 0.12)), 3), errors: fin.map((x) => rd(x, 4)), order: order(fin, 2) }, discOnSheet: { exactMeanKperW: rd(mean, 3), errors: discs.map((d) => rd(d.mean, 4)), order: order(discs.map((d) => d.mean), 2), exactEdgeKperW: rd(edge, 3), edgeErrors: discs.map((d) => rd(d.edge, 5)) }, curvedSheet: { errorsOfOne: sphere.map((x) => rd(x, 5)), order: order(sphere, 2) } };
}

// ── 4. the shell ─────────────────────────────────────────────────────────────────────────────────────────────────────
const H0 = headOf(LARGE), RAD = Math.PI / 180, flip = (p: V3): V3 => [p[0], p[1], -p[2]], json = async (p: string) => Bun.file(join(HERE, p)).json();
interface Socket { p: V3; n: V3 }
const M34 = await json("../../layout34/np_socket_map_layout34.draft.json"), RAW: Socket[] = (await json("../weight/weight.json")).repacked.layout.sockets.map((s: any) => ({ p: flip(s.p), n: flip(s.n) }));
/** Sockets in the numbering of layout34; positions in both files are the same points. */
const S34: Socket[] = M34.sockets.map((s: any) => ({ p: flip([s.xMm, s.yMm, s.zMm]), n: flip(s.normal) })), STD: number[] = (await json("../../layout34/layout34.json")).standard20.sockets.map((i: number) => i - 1);
must(S34.length === 34 && STD.length === 20 && S34.every((s) => RAW.some((r) => dist(r.p, s.p) < 0.02)), "the two socket files disagree");
const boardsOf = (B: number[][]) => B.map((b) => b.map((i) => S34.findIndex((s) => dist(s.p, RAW[i]!.p) < 0.02))), BOARDS = boardsOf((await json("../weight/weight.json")).repacked.layout.boards);
const T2 = (await json("../../cad/large/tiles.json")).cases.allowances, TWO: Socket[] = T2.sockets_mm.map((s: any) => ({ p: flip(s.p), n: flip(s.normal) })), SEVEN: number[] = T2.boards.find((b: number[]) => b.length === 7).map((i: number) => i - 1);
/** Edge with the ear notch, structure.ts §3: 57 mm high, 40 wide at x = -13, flared 12. */
const edge = (x: number, notch: boolean) => { const e = edgeZ(H0, x), d = Math.abs(x + 13) - 20; return !notch || d > 12 ? e : Math.max(e, 57 - (Math.max(0, d) * 27) / 12); };
/** Grid of rings from the crown to the true edge, moved out by t. */
function shellGrid(ni: number, na: number, t: number, notch: boolean): Grid {
  const ray = (el: number, a: number) => H0.ray([Math.cos(el) * Math.cos(a), Math.cos(el) * Math.sin(a), Math.sin(el)]) as V3, rim = Array.from({ length: na }, (_, j) => { const a = (2 * Math.PI * j) / na; let lo = -60 * RAD, hi = 89 * RAD; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2, p = ray(m, a); if (p[2] < edge(p[0], notch)) lo = m; else hi = m; } return hi; });
  return grid(ni, na, (i, j) => { const el = Math.PI / 2 - ((Math.PI / 2 - rim[j]!) * i) / ni, p = ray(i ? el : Math.PI / 2, (2 * Math.PI * j) / na), g = H0.grad(...p) as V3; return along(p, g, t / len(g)); }, { pole: true, wrap: true });
}
/** Room side: free convection from a sphere (Churchill 1983) and radiation, both at the shell's mean temperature. */
function hOut(rise: number, room: number, D: number) { const film = room + rise / 2 + 273.15, nu = 1.6e-5 * (film / 303) ** 1.8, al = nu / 0.71, k = 0.0263 * (film / 303) ** 0.85, Ra = (9.81 * Math.max(rise, 0.1) * D ** 3) / (film * nu * al), hc = ((2 + (0.589 * Ra ** 0.25) / (1 + (0.469 / 0.71) ** (9 / 16)) ** (4 / 9)) * k) / D, Ts = room + rise + 273.15, Ta = room + 273.15; return hc + IN.emissivity * IN.view * 5.67e-8 * (Ts + Ta) * (Ts * Ts + Ta * Ta); }

// ── 5. the whole helmet: posts, tiles, blanks, open scalp ────────────────────────────────────────────────────────────
interface Case {
  socks: Socket[]; /** sockets that hold a tile with a post */ tiles: number[]; t: number; notch: boolean; level: [number, number];
  K: number; rPost: number; /** plate steps, mean and at the hottest corner, K/W */ plate: [number, number]; /** radius over which a post lands on the sheet, mm */ land: number;
  rFS: number; rSC: number; /** share of the emitted light that turns to heat at the skin or in the hair */ skinLight: number; /** multiplies the outside coefficient */ hk: number; /** fixed coefficient, for like-for-like runs */ hFix?: number;
  /** covering: middle of the covered part, share of the area, added m²K/W */ cover?: { at: V3; share: number; r: number }; /** other heat spread over the shell, W */ extra: number;
}
const POST = 3.47; // K/W, structure.md §4 less its 0.40 for the hot spot, which the grid here resolves
interface Net { C: number[][]; body: number[]; mean: number[]; meanBody: number; ext: number[]; meanExt: number }
interface Rows { idle: number[]; per: number[][]; skinIdle: number[]; skinPer: number[][]; rise: (w: number[], room: number) => number; balance: (w: number[], room: number) => { inW: number; outW: number } }
const NODES = [6.5, 8, 9.5];
const gridMemo = new Map<string, { f: Field; ins: Float64Array[]; foot: Float64Array[]; open: Float64Array; faceM2: number }>();
function shellOf34(c: Case) {
  const key = JSON.stringify([c.t, c.notch, c.level, c.land, c.socks.length, c.socks[0]!.p]); let g = gridMemo.get(key); if (g) return g;
  const f = assemble(shellGrid(...c.level, c.t, c.notch)), at = c.socks.map((s) => along(s.p, s.n, c.t)), rT = Math.sqrt((A * 1e6) / Math.PI), foot = at.map((p) => patch(f, p, rT)), ins = c.land === rT ? foot : at.map((p) => patch(f, p, c.land));
  const used = new Float64Array(f.area.length); for (const p of foot) p.forEach((w, i) => (used[i]! += (w * A) / f.area[i]!)); const open = f.area.map((a, i) => a * Math.max(0, 1 - used[i]!)), faceM2 = sum(assemble(shellGrid(...c.level, 0, c.notch)).area);
  g = { f, ins, foot, open, faceM2 }; gridMemo.set(key, g); return g;
}
/** Response of the shell at each post landing and tile footprint, for one outside coefficient. */
function shellNet(c: Case, h: number): Net {
  const s = shellOf34(c), n = s.f.area.length, bare = IN.covered / 1e4 / sum(s.f.area), gOpen = Math.max(0, s.faceM2 - c.socks.length * A) / (IN.rBoardToFace + c.rFS + c.rSC + IN.rGap + IN.rWall) / sum(s.open);
  const under = new Uint8Array(n); if (c.cover) { const id = Array.from({ length: n }, (_, i) => i).sort((a, b) => dist(s.f.g.v[a]!, c.cover!.at) - dist(s.f.g.v[b]!, c.cover!.at)), want = c.cover.share * sum(s.f.area); let q = 0; for (const i of id) { if (q >= want) break; q += s.f.area[i]!; under[i] = 1; } }
  const out = s.f.area.map((a, i) => a * (1 - bare) * (under[i] ? 1 / (1 / h + c.cover!.r) : h)), d = out.map((x, i) => x + gOpen * s.open[i]!), solve = factor(s.f, c.K, d), pat = [...c.tiles.map((i) => s.ins[i]!), ...s.foot], X = pat.map(solve), B = solve(s.open.map((a) => a * gOpen)), at = sum(s.f.area), E = solve(s.f.area.map((a) => a / at)), pd = (a: Float64Array, b: Float64Array) => { let q = 0; for (let i = 0; i < n; i++) q += a[i]! * b[i]!; return q; };
  return { C: pat.map((p) => X.map((x) => pd(p, x))), body: pat.map((p) => pd(p, B)), mean: X.map((x) => pd(out, x)), meanBody: pd(out, B), ext: pat.map((p) => pd(p, E)), meanExt: pd(out, E) }; // `mean` is heat to the room per watt
}
function gauss(M: number[][], R: number[][]) { const n = M.length; for (let c = 0; c < n; c++) { let p = c; for (let r = c + 1; r < n; r++) if (Math.abs(M[r]![c]!) > Math.abs(M[p]![c]!)) p = r; [M[c], M[p]] = [M[p]!, M[c]!]; [R[c], R[p]] = [R[p]!, R[c]!]; const P = M[c]!, Q = R[c]!; for (let r = c + 1; r < n; r++) { const f = M[r]![c]! / P[c]!; if (!f) continue; const a = M[r]!, b = R[r]!; for (let k = c; k < n; k++) a[k]! -= f * P[k]!; for (let k = 0; k < b.length; k++) b[k]! -= f * Q[k]!; } } for (let r = n - 1; r >= 0; r--) { const b = R[r]!; for (let k = r + 1; k < n; k++) { const f = M[r]![k]!; if (f) for (let q = 0; q < b.length; q++) b[q]! -= f * R[k]![q]!; } for (let q = 0; q < b.length; q++) b[q]! /= M[r]![r]!; } return R; }
/** Join the tiles to the shell. Column 0: body at 1 K over the room and nothing lit. Column 1 + k: one electrical watt in tile k. Last: 1 W of other heat. */
function joinUp(c: Case, S: Net) {
  const nT = c.tiles.length, nS = c.socks.length, n = 2 * nT + nS, rIn = IN.rBoardToFace + c.rFS + c.rSC, gi = A / rIn, gp = 1 / (c.rPost + c.plate[0]), gg = A / (IN.rGap + IN.rWall), gb = 1 / (1 / gi + 1 / gg), cols = nT + 2, M = Array.from({ length: n }, () => new Array(n).fill(0)), R = Array.from({ length: n }, () => new Array(cols).fill(0)), eLight = (1 - IN.heatShare) * c.skinLight; // unknowns: post heat, footprint heat, board temperature
  for (let i = 0; i < nT + nS; i++) { for (let k = 0; k < nT + nS; k++) M[i]![k] = S.C[i]![k]!; R[i]![0] = -S.body[i]!; R[i]![cols - 1] = -S.ext[i]!; const s = i - nT, t = i < nT ? i : c.tiles.indexOf(s); M[i]![i]! += 1 / (i < nT ? gp : t >= 0 ? gg : gb); if (t >= 0) M[i]![nT + nS + t] = -1; else R[i]![0]! += 1; }
  for (let t = 0; t < nT; t++) { const r = nT + nS + t; M[r]![r] = gi; M[r]![t] = 1; M[r]![nT + c.tiles[t]!] = 1; R[r]![0] = gi; R[r]![1 + t] = IN.heatShare + eLight * (c.rSC / rIn); }
  const X = gauss(M, R), a = IN.rBoardToFace, b = c.rFS, s = c.rSC, face: number[][] = [], skin: number[][] = [];
  for (let t = 0; t < nT; t++) { const J = X[nT + nS + t]!, q = X[t]!; face.push([]); skin.push([]); for (let k = 0; k < cols; k++) { const Th = (k === 0 ? 1 : 0) + (k === t + 1 ? (eLight * s) / A : 0), hot = q[k]! * (c.plate[1] - c.plate[0]); face[t]!.push(J[k]! + hot + ((Th - J[k]!) * a) / rIn); skin[t]!.push(J[k]! + ((Th - J[k]!) * (a + b)) / rIn); } }
  const out = Array.from({ length: cols }, (_, k) => sum(X.slice(0, nT + nS).map((x, i) => x[k]! * S.mean[i]!)) + (k === 0 ? S.meanBody : 0) + (k === cols - 1 ? S.meanExt : 0));
  return { face, skin, out, flows: X.slice(0, nT + nS) };
}
type Lin = ReturnType<typeof joinUp>;
/** A helmet that can be asked for temperatures. The outside coefficient follows the shell's own mean temperature. */
function helmet(c: Case) {
  const D = 2 * Math.sqrt(sum(shellOf34(c).f.area) / (2 * Math.PI)), exposed = sum(shellOf34(c).f.area) - IN.covered / 1e4, at = (c.hFix ? [c.hFix] : NODES).map((h) => joinUp(c, shellNet(c, h * c.hk))), mix = (h: number, pick: (l: Lin) => number) => { if (c.hFix) return pick(at[0]!); let s = 0; NODES.forEach((a, i) => { let w = 1; NODES.forEach((b, k) => { if (k !== i) w *= (h - b) / (a - b); }); s += w * pick(at[i]!); }); return s; };
  const cov = (h: number) => (c.cover ? exposed * (1 - c.cover.share + (c.cover.share / (1 / (h * c.hk) + c.cover.r)) / (h * c.hk)) : exposed) * h * c.hk;
  const col = (k: number, w: number[], room: number) => (k === 0 ? IN.core - room : k === c.tiles.length + 1 ? c.extra : w[k - 1]!), nC = c.tiles.length + 2;
  const hFor = (w: number[], room: number) => { let h = 8; if (c.hFix) return c.hFix; for (let i = 0; i < 12; i++) { let q = 0; for (let k = 0; k < nC; k++) q += col(k, w, room) * mix(h, (l) => l.out[k]!); h = Math.min(9.8, Math.max(6.2, hOut(q / cov(h), room, D))); } return h; };
  const temps = (w: number[], room: number, what: "face" | "skin" = "face", h = hFor(w, room)) => c.tiles.map((_, t) => { let s = room; for (let k = 0; k < nC; k++) s += col(k, w, room) * mix(h, (l) => l[what][t]![k]!); return s; });
  const watts = (lit: number[], each: number) => c.tiles.map((s) => (lit.includes(s) ? each : 0));
  return { c, temps, watts, hFor, hottest: (lit: number[], room: number, each = IN.tileW, what: "face" | "skin" = "face") => Math.max(...temps(watts(lit, each), room, what)), /** W to the room */ out: (w: number[], room: number) => { const h = hFor(w, room); let q = 0; for (let k = 0; k < nC; k++) q += col(k, w, room) * mix(h, (l) => l.out[k]!); return q; },
    /** Electrical watts in each lit tile that bring the hottest face to `limit`. */ cap: (lit: number[], room: number, limit = IN.limit) => { const w0 = watts(lit, 0), w1 = watts(lit, 1); let W = 1.5; for (let i = 0; i < 8; i++) { const h = hFor(watts(lit, W), room), a = temps(w0, room, "face", h), b = temps(w1, room, "face", h); W = Math.max(0, Math.min(...a.map((x, k) => (b[k]! - x > 1e-9 ? (limit - x) / (b[k]! - x) : 99)))); } return W; },
    /** Face rise of tile t per watt in tile s, at 8 W/m²K: ranks choices of tiles. */ G: () => { const h = c.hFix ?? 8; return c.tiles.map((_, s) => c.tiles.map((_, t) => mix(h, (l) => l.face[t]![1 + s]!))); }, idle: (room: number) => temps(watts([], 0), room, "face", c.hFix ?? 8) };
}

// ── 6. sideways heat in the tile's plate ─────────────────────────────────────────────────────────────────────────────
/** Hexagonal plate 1,186 mm², heated evenly, drained by a post of diameter d at its middle. Thickness falls in a straight line from `hub` to `rim` mm. K/W above the post's edge. */
function plateStep(d: number, hub: number, rim = hub, n = 24) {
  const a = d / 2, half = Math.sqrt(IN.plateArea / (2 * Math.sqrt(3))), na = 96, R = Math.sqrt(IN.plateArea / Math.PI), thick = (p: V3) => (IN.plateK * (hub + ((rim - hub) * Math.min(1, Math.max(0, (Math.hypot(p[0], p[1]) - a) / (R - a)))))) / 1000;
  const g = grid(n, na, (i, j) => { const p = (2 * Math.PI * j) / na, q = ((p + Math.PI / 6) % (Math.PI / 3)) - Math.PI / 6, r = a + (half / Math.cos(q) - a) * (i / n); return [r * Math.cos(p), r * Math.sin(p), 0]; }, { pole: false, wrap: true }), f = assemble(g, thick), tot = IN.plateArea / 1e6, hold = f.area.map((_, i) => (i < na ? 1e9 : 0)), T = factor(f, 1, hold)(f.area.map((x) => x / tot));
  let mean = 0, vol = Math.PI * a * a * hub; f.area.forEach((x, i) => { mean += (T[i]! * x) / tot; vol += (x * 1e6 * thick(g.v[i]!) * 1000) / IN.plateK; }); return { mean, corner: Math.max(...T), grams: (vol * 2.7) / 1000 };
}
/** Post length, mm. The first post was 16.45. The light board and plate have since moved back 2.7 mm, so structure.md's chosen post is shorter; its length is read from structure.json. The default stays the first post, because heat-options.ts and tile.ts load this file and compare against that case. */
const FIRST_LENGTH = 16.45, ST = await json("../../structure/structure.json"), CHOSEN = ST.post.chosen as { length: number; post: number; cap: number };
/** The present design, from structure.json: 16 mm module, 27 mm from face to outside, hub of the plate 1.7 mm. */
const Z = ST.sizes, NOW = { t: Z.body + Z.window + Z.floor + Z.gap + Z.L3 + Z.L2 + Z.L1 + Z.spread as number, hub: Z.plateHub as number, rim: Z.plateRim as number };
must(Math.abs(NOW.t - 27) < 1e-9, "the stack is 27 mm");
/** Post, cap, pad and insert, K/W, from the sizes and materials of structure.md §4. Its hot spot on the sheet is left out: section 4's grid holds it. `worse` multiplies the three layers it calls uncertain. */
function postStep(d: number, worse = 1, cap = Math.max(15, d + 2), insert = 20, length = FIRST_LENGTH) {
  const mm2 = (x: number) => (Math.PI * x * x) / 4, slab = (t: number, k: number, a: number) => (t * 1000) / k / a, b = cap / d, flare = cap > Math.max(15, d + 2) ? (1000 * (Math.log(b) - 0.75 + 1 / (b * b) - 1 / (4 * b ** 4))) / (2 * Math.PI * IN.plateK) : 0; // `flare`: sideways step in the 1 mm end of a cap wider than drawn
  const rest = flare + slab(0.05, 0.2, IN.plateArea) + 0.1 + slab(length - 2, IN.plateK, mm2(d)) + slab(0.1, 3, Math.PI * d * 4) + 0.1 + slab(0.5, 6, mm2(cap)) + slab(0.2, 20, mm2(cap)) + slab(1.5, IN.plateK, mm2(9)) + 0.12;
  return { KperW: rest + worse * (slab(0.1, 1, mm2(cap)) + slab(0.3, 3, mm2(insert)) + slab(0.1, 1, mm2(insert))), grams: ((mm2(d) * length + mm2(cap) + (mm2(d + 2) - mm2(d)) * 5.4) * 2.7) / 1000 + 0.3 };
}

// ── 7. the cell rule of the older method, copied to find its fault ───────────────────────────────────────────────────
/** radial-stack.ts lines 97-98 and structure.ts line 149: a cell per tile and blank cells put where there is most room, joined when closer than 1.35 times the median spacing, every join worth K / √3. */
function cellRule(socks: Socket[], t: number, notch: boolean, K: number, rPost: number, lit: number[], room: number, how: "rule" | "geometry", shift = 0) {
  const gold = (1 + Math.sqrt(5)) / 2, unit = (p: V3): V3 => along([0, 0, 0], p, 1 / len(p)); let v: V3[] = ([[-1, gold, 0], [1, gold, 0], [-1, -gold, 0], [1, -gold, 0], [0, -1, gold], [0, 1, gold], [0, -1, -gold], [0, 1, -gold], [gold, 0, -1], [gold, 0, 1], [-gold, 0, -1], [-gold, 0, 1]] as V3[]).map(unit), fc: V3[] = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]];
  for (let l = 0; l < 4; l++) { const m = new Map<string, number>(), mid = (a: number, b: number) => { const k = a < b ? `${a},${b}` : `${b},${a}`; if (!m.has(k)) m.set(k, v.push(unit(along(v[a]!, v[b]!, 1))) - 1); return m.get(k)!; }; fc = fc.flatMap(([a, b, c]) => { const x = mid(a, b), y = mid(b, c), z = mid(c, a); return [[a, x, z], [b, y, x], [c, z, y], [x, y, z]] as V3[]; }); }
  const inner = v.map((d) => H0.ray(d) as V3), ok = inner.map((p) => p[2] >= edge(p[0], notch)), out = inner.map((p) => { const g = H0.grad(...p) as V3; return along(p, g, t / len(g)); }), tri = fc.filter((f) => f.every((i) => ok[i])), pt = [...new Set(tri.flat())], ar = new Float64Array(v.length); // the same candidate points as theirs, in the same order
  for (const [a, b, c] of tri) { const p = sub(out[b]!, out[a]!), q = sub(out[c]!, out[a]!), s = Math.sqrt(Math.max(0, dot(p, p) * dot(q, q) - dot(p, q) ** 2)) / 2; for (const i of [a, b, c]) ar[i]! += s / 3; }
  const area = sum(ar), full = AREA(t, notch) * 1e6, cells = socks.map((s) => along(s.p, s.n, t + shift)), nT = socks.length, n = Math.round(full / 1406.1); while (cells.length < n) { let b = -1, bd = -1; for (const i of pt) { const d = Math.min(...cells.map((q) => dist(out[i]!, q))); if (d > bd) { bd = d; b = i; } } cells.push(out[b]!); } // 14.06 cm² a cell: check-thermal-sink.ts A_EXT_TILE
  const own = v.map(() => -1), a = cells.map(() => 0); for (const i of pt) { let b = 0; cells.forEach((q, k) => { if (dist(out[i]!, q) < dist(out[i]!, cells[b]!)) b = k; }); own[i] = b; a[b]! += ar[i]! / 1e6; }
  const D = cells.map((p) => cells.map((q) => dist(p, q))), near = D.map((r, i) => Math.min(...r.filter((_, j) => j !== i))), cut = 1.35 * [...near].sort((x, y) => x - y)[Math.floor(n / 2)]!, W = D.map((r) => r.map(() => 0));
  if (how === "rule") D.forEach((r, i) => r.forEach((x, j) => { if (i !== j && x < cut) W[i]![j] = 1 / Math.sqrt(3); }));
  else for (const f of tri) { const L = f.map((i) => own[i]!); for (let k = 0; k < 3; k++) { const i = L[k]!, j = L[(k + 1) % 3]!; if (i === j) continue; const P = f.map((q) => out[q]!), m = along(P[k]!, sub(P[(k + 1) % 3]!, P[k]!), 0.5), g = comb([P[0]!, P[1]!, P[2]!, P[0]!], [1 / 3, 1 / 3, 1 / 3, 0]); const w = dist(m, g) / D[i]![j]! * 0.87; W[i]![j]! += w; W[j]![i]! += w; } } // shared border over distance; 0.87 takes out the zigzag of the border drawn on small triangles
  const h = (7.85 * (full - IN.covered * 100)) / area, rX = IN.rGap + IN.rWall, rIn = R_IN, faceM2 = AREA(0, notch), foot = cells.map((p, i) => (i < nT ? i : socks.reduce((b, s, k) => (dist(p, along(s.p, s.n, t + shift)) < (b < 0 ? Math.sqrt((A * 1e6) / Math.PI) : dist(p, cells[b]!)) ? k : b), -1))), openA = sum(a.filter((_, i) => foot[i]! < 0)), gO = (faceM2 - nT * A) / (rIn + rX), M = Array.from({ length: n + nT }, () => new Array(n + nT).fill(0)), R = Array.from({ length: n + nT }, () => [0]);
  for (let i = 0; i < n; i++) { const o = foot[i]! < 0 ? (gO * a[i]!) / openA : 0; M[i]![i] += a[i]! * h + o; R[i]![0]! += o * (IN.core - room); for (let j = 0; j < n; j++) if (W[i]![j]) { M[i]![i] += K * W[i]![j]!; M[i]![j] -= K * W[i]![j]!; } }
  for (let k = 0; k < nT; k++) { const mine = foot.flatMap((f, i) => (f === k ? [i] : [])), s = sum(mine.map((i) => a[i]!)), g = 1 / rPost + A / rX, r = n + k; for (const i of mine) { const w = (g * a[i]!) / s; M[i]![i] += w; M[r]![r] += w; M[i]![r] -= w; M[r]![i] -= w; } M[r]![r] += A / rIn; R[r]![0] = (A / rIn) * (IN.core - room) + (lit.includes(k) ? IN.heatShare * IN.tileW : 0); }
  const X = gauss(M, R), face = socks.map((_, k) => { const J = X[n + k]![0]! + room; return J + ((IN.core - J) * IN.rBoardToFace) / rIn; }), joins = W.map((r) => r.filter((x) => x > 0.02).length); // patch test: the sheet's conductance, from the energy of straight temperature ramps along x, y and z
  let e = 0; for (let i = 0; i < n; i++) for (let j = 0; j < i; j++) e += W[i]![j]! * (D[i]![j]! / 1000) ** 2;
  const hot = face.indexOf(Math.max(...face)); return { cells: n, hottest: face[hot]!, hottestSocket: hot + 1, meanJoins: sum(joins) / n, joinsOfLit: lit.map((k) => joins[k]!), sheetConductanceShare: e / (2 * sum(a)), cut, nextMissedMm: Math.min(...D[hot]!.filter((x, j) => j !== hot && x >= cut)) };
}
const areaMemo = new Map<string, number>(), AREA = (t: number, notch: boolean) => { const k = `${t}${notch}`; if (!areaMemo.has(k)) areaMemo.set(k, sum(assemble(shellGrid(36, 144, t, notch)).area)); return areaMemo.get(k)!; };

// ── 8. cases ─────────────────────────────────────────────────────────────────────────────────────────────────────────
const rTile = Math.sqrt((A * 1e6) / Math.PI), ALL = S34.map((_, i) => i), name = (v: number[]) => v.map((i) => i + 1).sort((a, b) => a - b), PL = plateStep(11.5, 1), pl = (p: { mean: number; corner: number }): [number, number] => [p.mean, p.corner];
/** The first post: 11.5 mm, 16.45 long, flat 1 mm plate. 20 standard tiles, blanks elsewhere, plate step added, room-side coefficient that follows the temperature. Kept for heat-options.ts and tile.ts. */
const BASE: Case = { socks: S34, tiles: STD, t: IN.stack, notch: true, level: [30, 120], K: IN.K, rPost: POST, plate: pl(PL), land: 10, rFS: IN.rFaceToSkin, rSC: IN.rSkinToCore, skinLight: 0, hk: 1, extra: 0 };
/** Best estimate, used for every result but section 7's comparison: structure.md's 16 mm module, its chosen post, 13 mm across and 15.3 long, and its tapered plate. */
const post = (o: { d?: number; worse?: number; cap?: number; length?: number } = {}) => postStep(o.d ?? 13, o.worse ?? 1, o.cap ?? 15, 20, o.length ?? CHOSEN.length), LIVE: Case = { ...BASE, t: NOW.t, rPost: post().KperW, plate: pl(plateStep(13, NOW.hub, NOW.rim)) };
/** The same with the 14 mm module of 2026-12-26: 25 mm stack, 13.7 mm post, 1.3 mm hub. For the before and after only. */
const LIVE14: Case = { ...BASE, rPost: post({ length: 13.7 }).KperW, plate: pl(plateStep(13, 1.3, 0.4)) };
/** Like for like with the older work: its fixed coefficient, 34 posts at 3.87 K/W landing over a tile's width, no plate step. */
const LIKE: Case = { ...BASE, tiles: ALL, rPost: 3.87, plate: [0, 0], land: rTile, hFix: 7.85 };
const farthest = (p: V3[]) => { const o = [p.reduce((m, q, i) => (q[2] > p[m]![2] ? i : m), 0)]; while (o.length < p.length) { let b = -1, bd = -1; p.forEach((q, i) => { if (o.includes(i)) return; const d = Math.min(...o.map((k) => dist(q, p[k]!))); if (d > bd) { bd = d; b = i; } }); o.push(b); } return o; };
const SIXOLD = farthest(RAW.map((s) => s.p)).slice(0, 6).map((i) => S34.findIndex((s) => dist(s.p, RAW[i]!.p) < 0.02)), BIG = BOARDS.reduce((a, b) => (b.length > a.length ? b : a));
/** Coolest and hottest choice of n lit tiles, by trying every one (tiles <= 20). Ranked at 8 W/m²K, then solved in full. */
function choices(H: ReturnType<typeof helmet>, room: number, each = IN.tileW) {
  const G = H.G(), id = H.idle(room), n = H.c.tiles.length, T = Float64Array.from(id), on = new Uint8Array(n), best = Array.from({ length: n + 1 }, () => ({ v: 1e9, s: 0 })), worst = Array.from({ length: n + 1 }, () => ({ v: -1e9, s: 0 })); let bits = 0, k = 0;
  for (let c = 1; c < 2 ** n; c++) { const b = 31 - Math.clz32(c & -c), g = G[b]!, s = on[b] ? -each : each; on[b] ^= 1; bits ^= 1 << b; k += on[b] ? 1 : -1; let m = -1e9; for (let i = 0; i < n; i++) { const t = (T[i]! += s * g[i]!); if (t > m) m = t; } if (m < best[k]!.v) best[k] = { v: m, s: bits }; if (m > worst[k]!.v) worst[k] = { v: m, s: bits }; }
  const set = (s: number) => H.c.tiles.filter((_, i) => (s >> i) & 1); return { best: best.map((x) => set(x.s)), worst: worst.map((x) => set(x.s)) };
}
/** Six of 34, every choice (1.3 million). */
function sixOf(H: ReturnType<typeof helmet>, room: number) { const G = H.G(), id = H.idle(room), n = H.c.tiles.length, W = IN.tileW; let lo = 1e9, hi = -1e9, ls: number[] = [], hs: number[] = []; const add = (T: number[], g: number[]) => T.map((t, i) => t + W * g[i]!), go = (T: number[], from: number, s: number[]) => { if (s.length === 6) { let m = -1e9; for (const t of T) if (t > m) m = t; if (m < lo) { lo = m; ls = s; } if (m > hi) { hi = m; hs = s; } return; } for (let i = from; i < n; i++) go(add(T, G[i]!), i + 1, [...s, i]); }; go(id, 0, []); return { best: ls.map((i) => H.c.tiles[i]!), worst: hs.map((i) => H.c.tiles[i]!) }; }

// ── 9. results ─────────────────────────────────────────────────────────────────────────────────────────────────────────
const HOTSPOT = 0.4; // K/W for a 20 mm insert, structure.md §4; `hotSpotResolvedInstead` in the output confirms it
/** Whole path, plate and hot spot included, for the chosen post and its neighbours. Grams are per tile, against the chosen one. */
function plateOptions() {
  const now = post().grams + plateStep(13, NOW.hub, NOW.rim).grams, one = (d: number, cap: number, hub: number, rim: number, length = CHOSEN.length) => { const s = plateStep(d, hub, rim), p = post({ d, cap, length }), w = post({ d, cap, length, worse: 1.5 }); return { post: d, cap, length, hub, rim, plateMean: rd(s.mean), plateCorner: rd(s.corner), total: rd(p.KperW + s.mean + HOTSPOT), totalIfLayersWorse: rd(w.KperW + s.mean + HOTSPOT), grams: rd(p.grams + s.grams - now, 1) }; };
  return { firstPost: one(11.5, 15, 1, 1, FIRST_LENGTH), chosenPostAtOldLength: one(13, 15, NOW.hub, NOW.rim, FIRST_LENGTH), chosen: one(13, 15, NOW.hub, NOW.rim), chosenHub1p3: one(13, 15, 1.3, 0.4), before14mm: one(13, 15, 1.3, 0.4, 13.7), chosenFlatPlate: one(13, 15, 1, 1), chosenThinFlatPlate: one(13, 15, 0.5, 0.5), narrower12p5: one(12.5, 15, NOW.hub, NOW.rim), narrower11p5: one(11.5, 15, NOW.hub, NOW.rim), cap18WhichDoesNotFit: one(13, 18, NOW.hub, NOW.rim) };
}
/** Every tile lit and the shell at one temperature: the most the outside can shed. For comparing helmet sizes. */
function allLit(N: number, cm2: number, room: number) { const D = 2 * Math.sqrt(cm2 / 1e4 / (2 * Math.PI)), gi = (N * A) / R_IN, go = N * (1 / 4.29 + A / (IN.rGap + IN.rWall)), J = (IN.limit - (IN.core * IN.rBoardToFace) / R_IN) / (1 - IN.rBoardToFace / R_IN); let x = 5; for (let i = 0; i < 60; i++) { const h = hOut(x, room, D); x = (go * (J - room)) / (go + (h * cm2) / 1e4); } return (go * (J - room - x) + gi * (J - IN.core)) / IN.heatShare; }

/** Three plain resistances by hand against the full model with a perfectly conducting sheet and every tile lit. */
function stackCheck() { const c: Case = { ...LIKE, K: 1e4 }, H = helmet(c), s = shellOf34(c), rX = IN.rGap + IN.rWall, out = 7.85 * (sum(s.f.area) - IN.covered / 1e4), gi = A / R_IN, go = 1 / c.rPost + A / rX, open = (s.faceM2 - 34 * A) / (R_IN + rX), q = IN.heatShare * IN.tileW, dT = IN.core - 25, X = (34 * go * (q + gi * dT) / (gi + go) + open * dT) / (out + open + 34 * go - (34 * go * go) / (gi + go)), J = (q + gi * dT + go * X) / (gi + go) + 25, hand = J + ((IN.core - J) * IN.rBoardToFace) / R_IN, model = H.hottest(ALL, 25); must(Math.abs(hand - model) < 0.01, `stack check: ${hand} by hand, ${model} by the model`); return { handC: rd(hand, 3), modelC: rd(model, 3) }; }

function run() {
  const ROOMS = [25, 30, 35], pick = (H: ReturnType<typeof helmet>, s: number[], f: (H: ReturnType<typeof helmet>, s: number[], r: number) => number, n = 1) => Object.fromEntries(ROOMS.map((r) => [`c${r}`, rd(f(H, s, r), n)])), hot = (H: ReturnType<typeof helmet>, s: number[], n = 1) => pick(H, s, (h, q, r) => h.hottest(q, r), n);
  // grid refinement, on the full case
  const levels: [number, number][] = [[16, 64], [24, 96], [36, 144], [54, 216]], fineness = levels.map((level) => { const H = helmet({ ...LIVE, level, hFix: 7.85 }), s = [1, 4, 6, 8, 11, 18]; return { points: shellOf34(H.c).f.area.length, six30: rd(H.hottest(s, 30), 3), cm2: rd(sum(shellOf34(H.c).f.area) * 1e4, 1) }; }), e = fineness.map((x) => x.six30), refinement = { ratio: 1.5, steps: fineness, order: rd(Math.log(Math.abs((e[2]! - e[1]!) / (e[3]! - e[2]!))) / Math.log(1.5), 1) };
  const B = helmet(LIVE), OLD = helmet(BASE);
  // energy: every flow in and out summed on its own, from the tiles' own temperatures and from the sheet solved again point by point
  const energy = (() => { const c = { ...LIVE, hFix: 7.85 }, h = 7.85, s = shellOf34(c), n = s.f.area.length, S = shellNet(c, h), J = joinUp(c, S), nT = c.tiles.length, room = 25, w = B.watts([1, 4, 6, 8, 11, 18], IN.tileW), col = (k: number) => (k === 0 ? IN.core - room : k === nT + 1 ? 0 : w[k - 1]!); let out = 0, tiles = 0; for (let k = 0; k < nT + 2; k++) out += col(k) * J.out[k]!; for (let t = 0; t < nT; t++) { let f = 0, sk = 0; for (let k = 0; k < nT + 2; k++) { f += col(k) * J.face[t]![k]!; sk += col(k) * J.skin[t]![k]!; } tiles += ((IN.core - room - sk) * A) / LIVE.rSC; } const lit = sum(w) * IN.heatShare; /* open scalp and blanks: solve the sheet once more with the loads the tiles found */ const gOpen = Math.max(0, s.faceM2 - 34 * A) / (R_IN + IN.rGap + IN.rWall) / sum(s.open), X = J.flows, sheet = new Float64Array(n); X.forEach((row, i) => { let q = 0; for (let k = 0; k < nT + 2; k++) q += col(k) * row[k]!; const p = i < nT ? s.ins[c.tiles[i]!]! : s.foot[i - nT]!; p.forEach((v, j) => (sheet[j]! += v * q)); }); const blanks = sum(X.slice(nT).map((row, i) => (c.tiles.includes(i) ? 0 : row.reduce((a, v, k) => a + v * col(k), 0)))); s.open.forEach((a, j) => (sheet[j]! += a * gOpen * (IN.core - room))); const bare = IN.covered / 1e4 / sum(s.f.area), T = factor(s.f, c.K, s.f.area.map((a, j) => a * (1 - bare) * h + gOpen * s.open[j]!))(sheet); let open = 0, away = 0; T.forEach((v, j) => { open += gOpen * s.open[j]! * (IN.core - room - v); away += s.f.area[j]! * (1 - bare) * h * v; }); const inW = lit + tiles + blanks + open; return { litTilesW: rd(lit, 3), headThroughTilesW: rd(tiles, 3), headThroughBlanksW: rd(blanks, 3), headThroughOpenPartsW: rd(open, 3), toRoomW: rd(away, 3), toRoomFromReducedModelW: rd(out, 3), imbalancePct: rd((100 * Math.abs(away - inW)) / away, 4) }; })();
  const w6 = B.watts([1, 4, 6, 8, 11, 18], IN.tileW), h6 = B.hFor(w6, 30), direct = Math.max(...helmet({ ...LIVE, hFix: h6 }).temps(w6, 30)); must(Math.abs(direct - Math.max(...B.temps(w6, 30))) < 0.01, "interpolating the outside coefficient is not good enough");
  // like for like
  const L = helmet(LIKE), two = helmet({ ...LIKE, socks: TWO, tiles: TWO.map((_, i) => i), t: 30, notch: false, K: 0.301, rPost: 4.29 }), twoNow = helmet({ ...two.c, hFix: undefined }), sixTwo = farthest(TWO.map((s) => s.p)).slice(0, 6), allTwo = TWO.map((_, i) => i), rule = (shift: number, how: "rule" | "geometry", s = SIXOLD, room = 25) => { const r = cellRule(RAW, 25, true, IN.K, 3.87, s.map((i) => RAW.findIndex((q) => dist(q.p, S34[i]!.p) < 0.02)), room, how, shift); return { hottest: rd(r.hottest, 1), socket34: S34.findIndex((q) => dist(q.p, RAW[r.hottestSocket - 1]!.p) < 0.02) + 1, meanJoins: rd(r.meanJoins), joinsOfLitTiles: r.joinsOfLit, sheetConductancePct: rd(100 * r.sheetConductanceShare, 0), cutMm: rd(r.cut, 1), nearestMissedMm: rd(r.nextMissedMm, 1) }; }, rule2 = (how: "rule" | "geometry", s: number[], room: number) => { const r = cellRule(TWO, 30, false, 0.301, 4.29, s, room, how); return { hottest: rd(r.hottest, 1), sheetConductancePct: rd(100 * r.sheetConductanceShare, 0) }; };
  const verdict = { sockets: { sixLit: name(SIXOLD), board: name(BIG) }, oneShellHere: { six: hot(L, SIXOLD), board: hot(L, BIG) }, hotSpotResolvedInstead: hot(helmet({ ...LIKE, land: 10, rPost: POST }), SIXOLD, 2), hotSpotSpread: hot(L, SIXOLD, 2), copiedRule: rule(0, "rule"), copiedRuleMovedOut1mm: rule(1, "rule"), sameCellsTrueJoins: rule(0, "geometry"), sameCellsTrueJoinsMovedOut1mm: rule(1, "geometry"), copiedRuleBoard30: rule(0, "rule", BIG, 30).hottest, twoBowls: { here: { six: hot(two, sixTwo), seven: hot(two, SEVEN), wattsAll35: pick(two, allTwo, (h, s, r) => 35 * h.cap(s, r)) }, coefficientFollowsTemperature: { six: hot(twoNow, sixTwo), seven: hot(twoNow, SEVEN), wattsAll35: pick(twoNow, allTwo, (h, s, r) => 35 * h.cap(s, r)) }, copiedRuleSix30: rule2("rule", sixTwo, 30), copiedRuleSeven30: rule2("rule", SEVEN, 30), trueJoinsSix30: rule2("geometry", sixTwo, 30), trueJoinsSeven30: rule2("geometry", SEVEN, 30) } };
  // the standard helmet
  const ch = choices(B, 30), W6 = ch.worst[6]!, B6 = ch.best[6]!, cap = (H: ReturnType<typeof helmet>, s: number[], lim = IN.limit) => pick(H, s, (h, q, r) => h.cap(q, r, lim), 2);
  // what moves the answer: the worst six, 30 °C room
  const T = (o: Partial<Case>) => helmet({ ...LIVE, ...o }), ref = B.hottest(W6, 30), rows: [string, Partial<Case>][] = [["No sideways step in the tile plate", { plate: [0, 0] }], ["Flat 1 mm plate, not tapered", { plate: pl(plateStep(13, 1)) }], ["Flat 0.5 mm plate", { plate: pl(plateStep(13, 0.5)) }], ["The first post, 11.5 mm and 16.45 long, flat plate", { rPost: BASE.rPost, plate: BASE.plate }], ["Three uncertain post layers 50 % worse", { rPost: post({ worse: 1.5 }).KperW }], ["Graphite at 80 % of its datasheet", { K: IN.Kbare + 0.216 }], ["Graphite at 60 %", { K: IN.Kbare + 0.162 }], ["Graphite missing", { K: IN.Kbare }], ["Outside cooling 25 % weaker", { hk: 0.75 }], ["Outside cooling 25 % stronger", { hk: 1.25 }], ["Tile on bare skin, half the gap", { rFS: 0.02 }], ["Hair layer, 2 mm more still air", { rFS: 0.08 }], ["Thick hair, 4 mm more", { rFS: 0.15 }], ["Blood flow high (skin 0.012 m²K/W)", { rSC: 0.012 }], ["Blood flow middling (0.035)", { rSC: 0.035 }], ["Blood flow low (0.10)", { rSC: 0.1 }], ["35 % of the light turns to heat in hair or skin", { skinLight: 0.35 }], ["The same, skin 0.035", { skinLight: 0.35, rSC: 0.035 }], ["All the light turns to heat there", { skinLight: 1 }], ["The same, skin 0.035", { skinLight: 1, rSC: 0.035 }], ["2 W of other electronics in the shell", { extra: 2 }], ["4 W", { extra: 4 }]];
  const sens = rows.map(([what, o]) => { const H = T(o); return { what, worstSix25: rd(H.hottest(W6, 25), 1), worstSix30: rd(H.hottest(W6, 30), 1), bestSix30: rd(H.hottest(B6, 30), 1), change: rd(H.hottest(W6, 30) - ref, 1), skin30: rd(H.hottest(W6, 30, IN.tileW, "skin"), 1) }; }), chg = (o: Partial<Case>) => T(o).hottest(W6, 30) - ref, parts = { postLayers: chg({ rPost: post({ worse: 1.5 }).KperW }), graphite80: chg({ K: IN.Kbare + 0.216 }), cooling: chg({ hk: 0.75 }), hair: chg({ rFS: 0.15 }), blood: chg({ rSC: 0.1 }), lightInHair: chg({ skinLight: 0.35 }), electronics2W: chg({ extra: 2 }) }, rss = Math.hypot(...Object.values(parts)), MARGIN = Math.round(rss * 2) / 2, SAFE = IN.limit - MARGIN;
  const count = [1, 2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 18, 20].map((n) => ({ lit: n, coolest: hot(B, ch.best[n]!), hottest: hot(B, ch.worst[n]!), wattsPerTile: { coolest: cap(B, ch.best[n]!), hottest: cap(B, ch.worst[n]!) }, wattsPerTileWithMargin: { coolest: cap(B, ch.best[n]!, SAFE), hottest: cap(B, ch.worst[n]!, SAFE) } })), most = (lim: number, r: number, k: "best" | "worst") => { let m = 0; for (let n = 1; n <= 20; n++) if (B.hottest(ch[k][n]!, r) <= lim) m = n; else break; return m; };
  const tilesHeld = Object.fromEntries(ROOMS.map((r) => [`c${r}`, { anySet: most(IN.limit, r, "worst"), bestSet: most(IN.limit, r, "best"), anySetWithMargin: most(SAFE, r, "worst"), bestSetWithMargin: most(SAFE, r, "best") }]));
  // covering
  const spots: [string, V3][] = [["Back of the head", [-133, 0, 60]], ["Side", [0, 110, 70]], ["Crown", [0, 0, 171]]], pillow = spots.flatMap(([where, at]) => [[0.15, 1], [0.3, 1], [0.5, 1], [0.7, 1], [0.7, 0.08]].map(([share, r]) => { const H = T({ cover: { at, share: share!, r: r! } }), c = choices(H, 30); return { where, share: share!, by: r === 1 ? "pillow" : "3 mm cloth", worstSix25: rd(H.hottest(c.worst[6]!, 25), 1), worstSix30: rd(H.hottest(c.worst[6]!, 30), 1), bestSix25: rd(H.hottest(c.best[6]!, 25), 1), bestSix30: rd(H.hottest(c.best[6]!, 30), 1), worstSet: name(c.worst[6]!) }; }));
  // 34 tiles
  const F = T({ tiles: ALL }), s34 = sixOf(F, 30), full = { coolestSix: { sockets: name(s34.best), ...hot(F, s34.best) }, hottestSix: { sockets: name(s34.worst), ...hot(F, s34.worst) }, oneBoard: hot(F, BIG), wattsAll34: pick(F, ALL, (h, s, r) => 34 * h.cap(s, r)) };
  // protocols whose tiles are all in the standard fit
  const zone = (...z: string[]) => ALL.filter((i) => M34.sockets[i].zones.some((q: string) => z.includes(q))), proto = ([["Anxiety, Maiello", 0.9, ["Frontal Left", "Frontal Right"]], ["Depression, Cassano", 1.1, ["Frontal Left", "Frontal Right"]], ["Mild impairment, Papi", 2.2, ["Frontal Left", "Frontal Right"]], ["Parkinson's", 3.1, ["Motor / SMA"]], ["Anxiety Relief", 4.1, ["Frontal"]], ["ADHD Focus", 4.4, ["Frontal"]], ["Memory Boost", 6.3, ["Frontal Right (excl. midline)"]], ["Anxiety, Wang", 9.6, ["Frontal Left (excl. midline)"]]] as [string, number, string[]][]).map(([p, w, z]) => { const s = zone(...z); must(s.length > 0 && s.every((i) => STD.includes(i)), `${p} needs a tile that the standard fit lacks`); return { protocol: p, tiles: s.length, wattsPerTile: w, face25: rd(B.hottest(s, 25, w), 1), face30: rd(B.hottest(s, 30, w), 1), allowed25: rd(B.cap(s, 25), 2), allowed30: rd(B.cap(s, 30), 2), allowed25WithMargin: rd(B.cap(s, 25, SAFE), 2) }; });
  const COOL = rd(sum(shellOf34(LIVE).f.area) * 1e4 - IN.covered, 0), sizes = [["Present, 43 tiles", 43, 1125], ["Large, 40 tiles", 40, 1012], ["Small, 34 tiles", 34, 900], ["One shell, 34 tiles", 34, COOL], ["One shell, 20 tiles", 20, COOL]].map(([what, n, a]) => ({ what, coolingCm2: a, watts25: rd(allLit(n as number, a as number, 25), 1), watts35: rd(allLit(n as number, a as number, 35), 1) }));
  return { _generator: "hardware/design/checks/thermal/thermal.ts", _status: "Calculated, not measured. Working file, not a controlled document. No limit is changed.", solverChecks: { ...verify(), isothermalStack: stackCheck() }, refinement, energy, verdict, plate: plateOptions(), standard20: { outsideCoefficient30: rd(B.hFor(B.watts(W6, IN.tileW), 30), 1), idle: Object.fromEntries(ROOMS.map((r) => [`c${r}`, rd(Math.max(...B.temps(B.watts([], 0), r)), 1)])), coolestSix: { sockets: name(B6), ...hot(B, B6) }, hottestSix: { sockets: name(W6), ...hot(B, W6) }, count, tilesHeld, wattsAll20: pick(B, STD, (h, s, r) => 20 * h.cap(s, r)), wattsAll20WithMargin: pick(B, STD, (h, s, r) => 20 * h.cap(s, r, SAFE)) }, margin: { parts: Object.fromEntries(Object.entries(parts).map(([k, v]) => [k, rd(v, 2)])), rootSumSquare: rd(rss, 2), used: MARGIN, designFace: SAFE }, sensitivity: { base: { worstSix25: rd(B.hottest(W6, 25), 1), worstSix30: rd(ref, 1), bestSix30: rd(B.hottest(B6, 30), 1), skin30: rd(B.hottest(W6, 30, IN.tileW, "skin"), 1) }, rows: sens }, graphiteMissing: { coolestSix: hot(T({ K: IN.Kbare }), choices(T({ K: IN.Kbare }), 30).best[6]!), oneTileWatts: pick(T({ K: IN.Kbare }), [27], (h, s, r) => h.cap(s, r), 2) }, firstPost: { worstSix: hot(OLD, W6), wattsAll20: pick(OLD, STD, (h, s, r) => 20 * h.cap(s, r)) }, pillow, before14mm: (() => { const H = helmet(LIVE14); return { worstSix: hot(H, W6), coolestSix: hot(H, B6), wattsAll20: pick(H, STD, (h, s, r) => 20 * h.cap(s, r)), coolingCm2: rd(sum(shellOf34(LIVE14).f.area) * 1e4 - IN.covered, 0) }; })(), coolingCm2Now: COOL, full34: full, protocols: proto, sizes };
}

// ── 10. chart ────────────────────────────────────────────────────────────────────────────────────────────────────────
function draw(o: ReturnType<typeof run>) {
  const s: string[] = [], COL = { c25: "#257de0", c30: "#f47230", c35: "#00a888" } as const, C = o.standard20.count, X0 = [70, 660], Wd = 450, y0 = 500, y1 = 120, t = (x: number, y: number, m: string, a = "") => s.push(`<text x="${rd(x, 1)}" y="${rd(y, 1)}" ${a}>${m}</text>`), x = (p: number, n: number) => rd(X0[p]! + ((n - 1) / 19) * Wd, 1), yT = (v: number) => rd(y0 - ((v - 34) / 20) * (y0 - y1), 1), yW = (v: number) => rd(y0 - (v / 3.5) * (y0 - y1), 1);
  t(30, 34, "Lit tiles and power that keep the tile face under 42 °C", 'font-size="20" font-weight="bold"'); t(30, 56, "One-shell helmet, 20 standard tiles, five graphite sheets, nothing covering it, long session. Calculated, not measured.", 'fill="#666"');
  t(X0[0]!, 90, "Hottest tile face at 1.3 W a tile, °C", 'font-weight="bold"'); t(X0[0]!, 106, "Band: from the coolest to the hottest choice of tiles", 'fill="#666" font-size="12"'); t(X0[1]!, 90, "Most power in each lit tile at 42 °C, W", 'font-weight="bold"'); t(X0[1]!, 106, "Hottest choice of tiles. No margin taken", 'fill="#666" font-size="12"');
  for (const v of [34, 38, 42, 46, 50, 54]) { s.push(`<path d="M${X0[0]} ${yT(v)} H${X0[0]! + Wd}" stroke="#e4e4e4"/>`); t(X0[0]! - 8, yT(v) + 4, `${v}`, 'text-anchor="end" fill="#666"'); } for (const v of [0, 1, 2, 3]) { s.push(`<path d="M${X0[1]} ${yW(v)} H${X0[1]! + Wd}" stroke="#e4e4e4"/>`); t(X0[1]! - 8, yW(v) + 4, `${v}`, 'text-anchor="end" fill="#666"'); }
  for (const p of [0, 1]) { for (const n of [1, 5, 10, 15, 20]) t(x(p, n), y0 + 20, `${n}`, 'text-anchor="middle" fill="#666"'); t(X0[p]! + Wd / 2, y0 + 42, "Tiles lit at once", 'text-anchor="middle" fill="#666"'); }
  for (const k of ["c25", "c30", "c35"] as const) { const lo = C.map((r) => `${x(0, r.lit)} ${yT((r.coolest as any)[k])}`), hi = C.map((r) => `${x(0, r.lit)} ${yT((r.hottest as any)[k])}`); s.push(`<path d="M${hi.join(" L")} L${[...lo].reverse().join(" L")} Z" fill="${COL[k]}" opacity="0.18"/><path d="M${hi.join(" L")}" fill="none" stroke="${COL[k]}" stroke-width="2"/>`); t(x(0, 20) + 8, yT((C.at(-1)!.hottest as any)[k]) + 4, `${k.slice(1)} °C room`); s.push(`<path d="M${C.map((r) => `${x(1, r.lit)} ${yW((r.wattsPerTile.hottest as any)[k])}`).join(" L")}" fill="none" stroke="${COL[k]}" stroke-width="2"/>`); t(x(1, 20) + 8, yW((C.at(-1)!.wattsPerTile.hottest as any)[k]) + 4, `${k.slice(1)} °C room`); }
  s.push(`<path d="M${X0[0]} ${yT(42)} H${X0[0]! + Wd}" stroke="#191919" stroke-width="2"/><path d="M${X0[0]} ${yT(o.margin.designFace)} H${X0[0]! + Wd}" stroke="#191919" stroke-width="1.5" stroke-dasharray="6 5"/>`); t(X0[0]! + Wd - 4, yT(42) - 6, "Limit, 42 °C", 'text-anchor="end"'); t(X0[0]! + Wd - 4, yT(o.margin.designFace) + 17, `Limit less ${o.margin.used} °C of doubt`, 'text-anchor="end"');
  o.protocols.filter((p) => p.wattsPerTile <= 3.5).forEach((p) => { const X = x(1, p.tiles), Y = yW(p.wattsPerTile); s.push(`<circle cx="${X}" cy="${Y}" r="5" fill="#191919" stroke="#fff" stroke-width="2"/>`); t(X + 10, Y + (p.wattsPerTile === 0.9 ? 33 : p.wattsPerTile === 1.1 ? -4 : 4), p.protocol); }); t(X0[1]!, y0 + 66, "Dots: light protocols whose tiles are all in the standard fit. Four more need 4.1 to 9.6 W and lie off the top.", 'fill="#666" font-size="12"');
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1240 590" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#191919"><rect width="1240" height="590" fill="#fff"/>${s.join("\n")}</svg>\n`;
}

if (import.meta.main) {
  const o = run(), js = JSON.stringify(o, null, 1) + "\n", sv = draw(o), J = join(HERE, "thermal.json"), V = join(HERE, "thermal.svg");
  if (process.argv.includes("--check")) { const ok = [(await Bun.file(J).text()) === js, (await Bun.file(V).text()) === sv]; console.log(ok[0] ? "thermal.json reproduces" : "thermal.json DIFFERS", ok[1] ? "chart reproduces" : "chart DIFFERS"); process.exit(ok.every(Boolean) ? 0 : 1); }
  await Bun.write(J, js); await Bun.write(V, sv);
}
