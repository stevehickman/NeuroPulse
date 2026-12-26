/**
 * One-shell structure of the large helmet: socket frame, tile catch, heat post, shell, stack, mass. CALCULATED, nothing measured.
 *   bun hardware/design/structure/structure.ts            write structure.json and the SVG drawings
 *   bun hardware/design/structure/structure.ts --check    write nothing, exit 1 if any differs
 * Units mm, N, g, W, K unless named. Frame of reference: +x forward, +y right, +z up, origin midway between the ear canals.
 * "r" is distance outward from the emitting face of a tile, along the tile's own normal. Socket positions are read from
 * checks/weight/weight.json and are never changed here. Values marked (A) are assumed and are listed in structure.md section 12.
 */
import { join } from "path";
import { edgeZ, headOf, LARGE } from "../cad/large/shape";
import { drawings } from "./drawings";

type V3 = [number, number, number];
const HERE = import.meta.dir, ROOT = join(HERE, "../../.."), RAD = Math.PI / 180, hyp = Math.hypot;
const rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), rss = (v: number[]) => hyp(...v);
const add = (a: V3, b: V3, k = 1): V3 => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k], sub = (a: V3, b: V3) => add(a, b, -1), dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = (a: V3): V3 => { const l = hyp(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; }, dist = (a: V3, b: V3) => hyp(...sub(a, b));
const circ = (d: number) => (Math.PI * d * d) / 4;

// ── 1. sockets as given, and the wedge between neighbours ───────────────────────────────────────────────────────────
const WJ = await Bun.file(join(HERE, "../checks/weight/weight.json")).json(), flip = (p: V3): V3 => [p[0], p[1], -p[2]];
interface S { p: V3; n: V3; e: V3; b: V3 }
const SOCK: S[] = WJ.repacked.layout.sockets.map((s: any) => { const n = flip(s.n), e = flip(s.e); return { p: flip(s.p), n, e, b: cross(n, e) }; }), BOARDS: number[][] = WJ.repacked.layout.boards, NS = SOCK.length, NT = 20;
const W = 40, HEXA = (Math.sqrt(3) / 2) * W * W, PER = (6 * W) / Math.sqrt(3), RC = W / Math.sqrt(3);
const at = (s: S, x: number, y: number, r: number): V3 => add(add(add(s.p, s.e, x), s.b, y), s.n, r);
const outside = (s: S, q: V3) => { const d = sub(q, s.p), x = dot(d, s.e), y = dot(d, s.b); return Math.max(...[0, 1, 2, 3, 4, 5].map((k) => x * Math.cos(k * 60 * RAD) + y * Math.sin(k * 60 * RAD))) - W / 2; };
/** Least distance from flat k of tile i, over +-half of its length, to any other tile's prism at depth r. */
function room(i: number, k: number, r: number, half: number) { const a = k * 60 * RAD; let m = 99; for (let j = -8; j <= 8; j++) { const s = (j / 8) * half, q = at(SOCK[i]!, 20 * Math.cos(a) - s * Math.sin(a), 20 * Math.sin(a) + s * Math.cos(a), r); SOCK.forEach((t, u) => { if (u !== i && dist(t.p, SOCK[i]!.p) < 62) m = Math.min(m, outside(t, q)); }); } return m; }
const q05 = (v: number[], q: number) => [...v].sort((a, b) => a - b)[Math.floor(q * (v.length - 1))]!;
const wedge = [0, 2.5, 5, 7, 13, 16].map((r) => { const v = SOCK.flatMap((_, i) => [0, 1, 2, 3, 4, 5].map((k) => room(i, k, r, 11.5))); return { r, least: rd(Math.min(...v)), median: rd(q05(v, 0.5)) }; });
/** The pair of opposite flats with the most room for the two catches of each tile. */
const axis = SOCK.map((_, i) => [0, 1, 2].map((k) => ({ k, room: Math.min(room(i, k, 3.5, 7), room(i, k + 3, 3.5, 7)) })).sort((a, b) => b.room - a.room)[0]!);

// ── 2. sizes chosen here ─────────────────────────────────────────────────────────────────────────────────────────────
const G = {
  window: 0.75, body: 14, floor: 1.5, gap: 5.25, L3: 0.1, L2: 0.5, L1: 2.5, spread: 0.4, // radial
  wall: 0.7, wallTop: 2.5, skin: 0.7, floorOpen: 0.5, rib: 0.7, ribDepth: 12, rim: 0.8, clear: 0.3, clearCatch: 0.15, // frame (A)
  board: 0.8, pinAbove: 2.16, pinBelow: 3.05, stroke: 1.27, offset: 12.5, // Mill-Max 0921-1, spring 72; 1.40 - 0.13 stroke
  leafW: 12, leafTop: 0.5, leafRoot: 1.2, cap: -0.3, hookR: 3.5, root: 11.8, protrude: 0.65, lipR: 13, // catch (A)
  screws: 12,
};
const MAT = { pbt: { E: 9000, Elong: 4500, rho: 1.53 }, pcabs: { E: 2400, Elong: 1500, rho: 1.18 }, pom: { E: 2600, rho: 1.41 }, al: 2.7, cf: 1.55, si: 1.03, ti: 4.43, mu: 8.7, petg: 1.27 }; // moduli (A)
const stackT = (tile: number) => G.window + tile + G.floor + G.gap + G.L3 + G.L2 + G.L1 + G.spread, T14 = stackT(14), T16 = stackT(16);

// ── 3. the edge with the chosen notch: the formula and figures of checks/weight/weight.ts, notch "57 high, 40 wide, flared 12" ──
const H0 = headOf(LARGE), NOTCH = { z: 57, mid: -13, width: 40, ramp: 12 };
const edge = (x: number) => { const e = edgeZ(H0, x), d = Math.abs(x - NOTCH.mid) - NOTCH.width / 2; return Math.max(e, NOTCH.z - Math.max(0, d) * ((NOTCH.z - 30) / NOTCH.ramp) * (d > NOTCH.ramp ? 1e3 : 1)); };
const outBy = (p: V3, t: number): V3 => add(p, unit(H0.grad(...p) as V3), t);
/** Rim points on the inside face, every `step` degrees of azimuth, on the edge line. */
const rimAt = (azDeg: number): V3 => { const a = azDeg * RAD; let lo = -60, hi = 89; const ray = (el: number) => H0.ray([Math.cos(el * RAD) * Math.cos(a), Math.cos(el * RAD) * Math.sin(a), Math.sin(el * RAD)]) as V3; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2, p = ray(m); if (p[2] < edge(p[0])) lo = m; else hi = m; } return ray(hi); };

// ── 4. frame stiffness: 3-D beams along every pocket wall, ribs between pockets, a rim ring, pinned at the screws ─────
interface Beam { a: number; b: number; A: number; Ir: number; It: number; J: number; up: V3; g: number; ex: number; ey: number }
function frameModel(o: { wall?: number; thin?: number; E?: number; joint?: number; screws?: number; rho?: number; skip?: number[] } = {}) {
  const E = o.E ?? MAT.pbt.E, nu = 0.38, GG = E / (2 * (1 + nu)), wall = o.wall ?? G.wall, rib = o.thin ?? G.rib, skin = o.thin ?? G.skin, dep = G.window + 14 + G.floor - G.wallTop, rm = G.wallTop + dep / 2, rho = o.rho ?? MAT.pbt.rho;
  const N: V3[] = [], up: V3[] = [], B: Beam[] = [], corner = (i: number, k: number) => 6 * i + k;
  SOCK.forEach((s) => { for (let k = 0; k < 6; k++) { const f = (30 + 60 * k) * RAD; N.push(at(s, RC * Math.cos(f), RC * Math.sin(f), rm)); up.push(s.n); } });
  const beam = (a: number, b: number, w: number, d: number, extra: { flangeW?: number; flangeT?: number; k?: number } = {}) => { const L = dist(N[a]!, N[b]!), fA = (extra.flangeW ?? 0) * (extra.flangeT ?? 0), k = extra.k ?? 1; B.push({ a, b, A: k * (w * d + fA), Ir: k * ((w * d ** 3) / 12), It: k * ((d * w ** 3) / 12 + ((extra.flangeT ?? 0) * (extra.flangeW ?? 0) ** 3) / 12), J: k * ((d * w ** 3) / 3 + ((extra.flangeW ?? 0) * (extra.flangeT ?? 0) ** 3) / 3), up: unit(add(up[a]!, up[b]!)), g: ((w * d + (extra.flangeW === 12 ? 0 : fA)) * L * rho) / 1000, ex: Math.max(d / 2, (extra.flangeT ?? 0) / 2), ey: Math.max(w, extra.flangeW ?? 0) / 2 }); };
  for (let i = 0; i < NS; i++) for (let k = 0; k < 6; k++) beam(corner(i, k), corner(i, (k + 1) % 6), wall, dep, { flangeW: 4, flangeT: 1 }); // wall with its share of floor rim and skin
  const board = (i: number) => BOARDS.findIndex((b) => b.includes(i)); let links = 0;
  for (let i = 0; i < NS; i++) for (let j = i + 1; j < NS; j++) { if (dist(SOCK[i]!.p, SOCK[j]!.p) > 60) continue; const c = [0, 1, 2, 3, 4, 5].flatMap((a) => [0, 1, 2, 3, 4, 5].map((b) => ({ a: corner(i, a), b: corner(j, b), d: dist(N[corner(i, a)]!, N[corner(j, b)]!) }))).filter((x) => x.d < 26).sort((x, y) => x.d - y.d); const got: typeof c = []; for (const x of c) if (got.length < 2 && !got.some((g) => g.a === x.a || g.b === x.b)) got.push(x); for (const x of got) { beam(x.a, x.b, rib, G.ribDepth, { flangeW: 12, flangeT: skin, k: board(i) !== board(j) ? o.joint ?? 1 : 1 }); links++; } }
  // rim ring: closing wall from the face skin to the shell, with a landing strip on the shell
  const M = 60, r0 = N.length; let rimLen = 0; for (let k = 0; k < M; k++) { const p = rimAt((k * 360) / M); N.push(outBy(add(p, [0, 0, 5]), 11)); up.push(unit(H0.grad(...p) as V3)); }
  for (let k = 0; k < M; k++) { beam(r0 + k, r0 + ((k + 1) % M), G.rim, 17, { flangeW: 10, flangeT: 1.4 }); rimLen += dist(N[r0 + k]!, N[r0 + ((k + 1) % M)]!); }
  for (let k = 0; k < M; k++) { const near = Array.from({ length: 6 * NS }, (_, i) => ({ i, d: dist(N[i]!, N[r0 + k]!) })).sort((a, b) => a.d - b.d)[0]!; if (near.d < 45) beam(r0 + k, near.i, rib, G.ribDepth, { flangeW: 12, flangeT: skin }); }
  // 6 x 6 blocks into a dense symmetric matrix, then Cholesky
  const n = 6 * N.length, K = new Float64Array(n * n);
  for (const b of B) {
    const L = dist(N[b.a]!, N[b.b]!), x = unit(sub(N[b.b]!, N[b.a]!)), y0 = cross(b.up, x), y = unit(y0), z = cross(x, y), R = [x, y, z], k = Array.from({ length: 12 }, () => new Float64Array(12));
    const set = (i: number, j: number, v: number) => { k[i]![j]! += v; if (i !== j) k[j]![i]! += v; }, ea = (E * b.A) / L, gj = (GG * b.J) / L;
    set(0, 0, ea); set(6, 6, ea); set(0, 6, -ea); set(3, 3, gj); set(9, 9, gj); set(3, 9, -gj);
    const ben = (I: number, u: number, t: number, s: number) => { const c = (E * I) / L ** 3; set(u, u, 12 * c); set(u + 6, u + 6, 12 * c); set(u, u + 6, -12 * c); set(t, t, 4 * c * L * L); set(t + 6, t + 6, 4 * c * L * L); set(t, t + 6, 2 * c * L * L); set(u, t, s * 6 * c * L); set(u, t + 6, s * 6 * c * L); set(t, u + 6, -s * 6 * c * L); set(u + 6, t + 6, -s * 6 * c * L); };
    ben(b.It, 1, 5, 1); ben(b.Ir, 2, 4, -1);
    const T = Array.from({ length: 12 }, (_, i) => { const o2 = new Float64Array(12), q = Math.floor(i / 3); for (let c = 0; c < 3; c++) o2[3 * q + c] = R[i % 3]![c]!; return o2; }), id = [...Array(6).keys()].map((i) => 6 * b.a + i).concat([...Array(6).keys()].map((i) => 6 * b.b + i));
    const kT = k.map((row) => { const o2 = new Float64Array(12); for (let j = 0; j < 12; j++) if (row[j]) for (let c = 0; c < 12; c++) o2[c]! += row[j]! * T[j]![c]!; return o2; });
    for (let i = 0; i < 12; i++) for (let j = 0; j < 12; j++) { let v = 0; for (let c = 0; c < 12; c++) v += T[c]![i]! * kT[c]![j]!; K[id[i]! * n + id[j]!]! += v; }
  }
  const count = o.screws ?? G.screws, cum = [0]; for (let k = 0; k < M; k++) cum.push(cum[k]! + dist(N[r0 + k]!, N[r0 + ((k + 1) % M)]!)); const screw = Array.from({ length: count }, (_, i) => { const s = ((i + 0.5) / count) * cum[M]!; return cum.slice(0, M).reduce((m, c, k) => (Math.abs(c - s) < Math.abs(cum[m]! - s) ? k : m), 0); });
  for (const k of new Set(screw)) for (let c = 0; c < 3; c++) K[(6 * (r0 + k) + c) * (n + 1)]! += 1e5; // screw and insert, 100 N per micrometre
  for (let i = 0; i < n; i++) K[i * (n + 1)]! += 1e-3;
  for (let i = 0; i < n; i++) { for (let j = 0; j <= i; j++) { let s = K[i * n + j]!; const ri = i * n, rj = j * n; for (let k = 0; k < j; k++) s -= K[ri + k]! * K[rj + k]!; K[ri + j] = i === j ? Math.sqrt(s) : s / K[rj + j]!; } }
  const solve = (f: Float64Array) => { const x = f.slice(); for (let i = 0; i < n; i++) { let s = x[i]!; for (let k = 0; k < i; k++) s -= K[i * n + k]! * x[k]!; x[i] = s / K[i * n + i]!; } for (let i = n - 1; i >= 0; i--) { x[i]! /= K[i * n + i]!; const v = x[i]!; for (let k = 0; k < i; k++) x[k]! -= K[i * n + k]! * v; } return x; };
  /** Greatest bending plus direct stress in any beam, MPa. */
  const stress = (x: Float64Array) => { let m = 0; for (const b of B) { const L = dist(N[b.a]!, N[b.b]!), X = unit(sub(N[b.b]!, N[b.a]!)), Y = unit(cross(b.up, X)), Z = cross(X, Y), q = (k: number, off: number, v: V3) => x[6 * k + off]! * v[0] + x[6 * k + off + 1]! * v[1] + x[6 * k + off + 2]! * v[2]; const end = (I: number, v1: number, t1: number, v2: number, t2: number, s: number) => ((E * I) / (L * L)) * Math.max(Math.abs(6 * (v1 - v2) + s * L * (4 * t1 + 2 * t2)), Math.abs(6 * (v1 - v2) + s * L * (2 * t1 + 4 * t2))); const Mt = end(b.It, q(b.a, 0, Y), q(b.a, 3, Z), q(b.b, 0, Y), q(b.b, 3, Z), 1), Mr = end(b.Ir, q(b.a, 0, Z), q(b.a, 3, Y), q(b.b, 0, Z), q(b.b, 3, Y), -1), ax = (E * (q(b.b, 0, X) - q(b.a, 0, X))) / L; m = Math.max(m, Math.abs(ax) + (Mt * b.ey) / b.It + (Mr * b.ex) / b.Ir); } return m; };
  /** Force on socket i along its normal (+ outward), shared by the corners that end the two catch flats. */
  const push = (f: Float64Array, i: number, F: number, catches = true) => { const ks = catches ? [axis[i]!.k, axis[i]!.k + 5, axis[i]!.k + 2, axis[i]!.k + 3].map((k) => k % 6) : [0, 1, 2, 3, 4, 5]; for (const k of ks) for (let c = 0; c < 3; c++) f[6 * corner(i, k) + c]! += (F / ks.length) * SOCK[i]!.n[c]!; };
  const move = (x: Float64Array, i: number) => sum([0, 1, 2, 3, 4, 5].map((k) => dot([x[6 * corner(i, k)]!, x[6 * corner(i, k) + 1]!, x[6 * corner(i, k) + 2]!], SOCK[i]!.n))) / 6;
  const all = (F: (i: number) => number) => { const f = new Float64Array(n); for (let i = 0; i < NS; i++) push(f, i, F(i)); const x = solve(f), d = SOCK.map((_, i) => move(x, i)), w = d.reduce((m, v, i) => (Math.abs(v) > Math.abs(d[m]!) ? i : m), 0), react = screw.map((k) => hyp(...[0, 1, 2].map((c) => 1e5 * x[6 * (r0 + k) + c]!))); return { most: rd(Math.abs(d[w]!), 2), socket: w + 1, greatestScrewLoadN: rd(Math.max(...react), 0), stressMPa: rd(stress(x), 0) }; };
  const one = (F: number) => { let st = 0, m = { most: 0, socket: 0 }; for (let i = 0; i < NS; i++) { const f = new Float64Array(n); push(f, i, F, false); const x = solve(f), v = Math.abs(move(x, i)); st = Math.max(st, stress(x)); if (v > m.most) m = { most: v, socket: i + 1 }; } return { most: rd(m.most, 2), socket: m.socket, stressMPa: rd(st, 0) }; };
  return { all, one, nodes: N.length, beams: B.length, links, rimLength: rd(rimLen, 0), ribGrams: sum(B.slice(6 * NS).map((b) => b.g)), screws: screw.map((k) => { const p = rimAt((k * 360) / M); return { azimuthDeg: (k * 360) / M, at: outBy(add(p, [0, 0, 5]), G.window + 14 + G.floor + G.gap).map((v) => rd(v, 0)) }; }) };
}

// ── 5. contacts: force, stack, order ─────────────────────────────────────────────────────────────────────────────────
const spring72 = (d: number) => (d <= 0 ? 0 : 0.147 + ((0.441 - 0.147) / 0.7) * d); // Mill-Max spring 72: 15 g at the start, 45 g at 0.70 mm
function contacts() {
  const bottomed = G.pinAbove - G.floor + 0.19, play = 0.1, tolSeat = [0.1, 0.1, 0.1, 0.1], tolPlay = 0.1, nominal = bottomed - play; // 0.19: contact pads stand 0.19 proud of the tile's back
  const lo = nominal - sum(tolSeat) - tolPlay, hi = bottomed + sum(tolSeat), r = rss([...tolSeat, tolPlay]), recess = 0.3;
  const f = (d: number) => rd(spring72(d), 2), F = (d: number) => rd(20 * spring72(d), 1), worst = rd(20 * (spring72(hi) + 0.196), 1), near = (20 + G.offset) / 40;
  const share = (contact: number, cap: number, other = 0) => ({ near: rd(contact * near + (cap + other) / 2, 1), far: rd(contact * (1 - near) + (cap + other) / 2, 1) });
  const accel = (F(nominal) + 3) / 0.018, tm = (s: number) => Math.sqrt((2 * s) / 1000 / accel) * 1000; // ms, tile thrown out by its own springs from rest
  return { part: "Mill-Max 0921-1, spring 72, three rows at 2.54 mm (7 + 7 + 6)", padsProud: 0.19, deflection: { nominal: rd(nominal), rssRange: [rd(nominal - r), rd(nominal + r)], worstRange: [rd(lo), rd(hi)], strokeAvailable: G.stroke, wanted: 0.3, missesWorstBy: rd(Math.max(0, 0.3 - lo)) }, forceEachN: { nominal: f(nominal), rss: [f(nominal - r), f(nominal + r)], worst: [f(lo), f(hi)], makerToleranceN: 0.2 }, forceTileN: { nominal: F(nominal), stackWorst: F(hi), everyPinHighToo: worst }, hookLoadN: { nominal: share(F(nominal), 3), worst: share(worst, 3.7) },
    seatPad: { recess, deflectionNominal: rd(nominal - recess), rssLeast: rd(nominal - recess - r), worstLeast: rd(lo - recess), orderMarginPinToPin: rd(recess - 0.2), tiltInPocketDeg: rd(Math.atan((2 * G.clear) / 12) / RAD, 1), tiltLift15mm: rd((15 * 2 * G.clear) / 12) }, breakAwayMs: { seatOpensAt: rd(tm(nominal - recess), 2), powerOpensAt: rd(tm(nominal), 2), gapNominal: rd(tm(nominal) - tm(nominal - recess), 2), gapLeast: rd(tm(nominal) - tm(nominal - (recess - 0.2)), 2) } };
}

// ── 6. catch: a tapered POM leaf rooted deep in the tile's side, hook on its outside, thumb cap at the face ──────────
function catchCalc(c: ReturnType<typeof contacts>) {
  const L = G.root - G.cap, h = G.root - G.hookR, E = MAT.pom.E, t = (s: number) => G.leafRoot + (G.leafTop - G.leafRoot) * (s / L), I = (s: number) => (G.leafW * t(s) ** 3) / 12, n = 4000;
  const flex = (load: number, read: number) => { let v = 0; for (let i = 0; i < n; i++) { const s = ((i + 0.5) / n) * Math.min(load, read); v += ((load - s) * (read - s)) / (E * I(s)); } return (v * Math.min(load, read)) / n; }; // unit-load method, mm per N
  const pull = G.protrude + 0.05, atHook = flex(L, h), atCap = flex(L, L), Fcap = pull / atHook, capMove = Fcap * atCap; // 0.05 beyond clear
  const strain = Math.max(...Array.from({ length: 200 }, (_, i) => (i / 200) * L).map((s) => (Fcap * (L - s) * t(s)) / 2 / (E * I(s)))), Fsnap = (G.protrude - G.clearCatch) / flex(h, h), mu = 0.2, lead = 35 * RAD, axial = (Fsnap * (Math.tan(lead) + mu)) / (1 - mu * Math.tan(lead));
  const buckle = (Math.PI ** 2 * 1800 * I(h / 2)) / (4 * h * h), engage = { nominal: rd(G.protrude - G.clearCatch), least: rd(G.protrude - 2 * G.clearCatch - 0.1) }, tileG = 0.018, hair = 20, drop = tileG * 200 * 9.81;
  const nearAt = (extra: number) => rd(c.hookLoadN.worst.near + extra / 2, 1), bear = (F: number) => rd(F / (G.leafW * engage.least), 1);
  return { leaf: { width: G.leafW, thickness: [G.leafTop, G.leafRoot], free: rd(L, 1), rootToHook: rd(h, 1) }, hook: { protrudes: G.protrude, engages: engage, faceAt: G.hookR }, squeezeEachSideN: rd(Fcap, 1), capTravel: rd(capMove), strainPct: rd(100 * strain), travelAtLightBoard: rd(Fcap * flex(L, L - 0.7)), leftToLightSources: rd(20 - 0.1 - G.leafTop - 17.85 - Fcap * flex(L, L - 0.7)), notchInLightBoard: rd(18.5 - (20 - 0.1 - G.leafTop - Fcap * flex(L, L - 0.7)) + 0.05), pressOnEachCapToDragItN: { grip0p5: rd(Fcap / 0.5, 0), grip0p8: rd(Fcap / 0.8, 0) }, frictionAddsN: rd((c.hookLoadN.nominal.near * mu * h) / L, 1), pressThatUnloadsHooksN: rd(c.forceTileN.nominal + 3, 1), insertPeakN: rd(2 * axial + c.forceTileN.nominal + 3, 0), insertWorstN: rd(2 * axial + c.forceTileN.everyPinHighToo + 3.7, 0), bucklingN: rd(buckle, 0),
    loads: { contactsAndPost: nearAt(0), withHairPull20N: nearAt(hair), withDrop200g: nearAt(drop), dropForceOnTile: rd(drop, 0) }, marginOnBuckling: { hair: rd(buckle / nearAt(hair), 1), drop: rd(buckle / nearAt(drop), 1) }, bearingMPa: { nominal: bear(c.hookLoadN.nominal.near), drop: bear(nearAt(drop)) }, headPressOnCapN: rd((14 * 2 * 20) / 1000, 1) };
}

// ── 7. seal lip ──────────────────────────────────────────────────────────────────────────────────────────────────────
function seal() {
  const E = 1.7, t = 0.5, L = 1.6, reach = 1.0, k = (E * t ** 3) / (4 * L ** 3), gapHi = 2 * G.clear + 0.15, band = 0.3, at2 = (squeeze: number) => ({ squeeze: rd(squeeze), kPa: rd((1000 * k * squeeze) / band, 0), ringN: rd(k * squeeze * PER, 1) });
  return { lip: { thickness: t, length: L, reach, atDepth: G.lipR }, nominal: at2(reach - G.clear), widestGap: at2(reach - gapHi), closedGap: at2(reach), splashKPa: rd(0.5 * 1000 * 4 ** 2 / 1000, 0), waterHeadAtWidest: rd((1000 * k * (reach - gapHi)) / band / 9.81 * 1000, 0) };
}

// ── 8. heat post ─────────────────────────────────────────────────────────────────────────────────────────────────────
process.chdir(ROOT);
const SK = await import("../../../scripts/check-thermal-sink"), MT = await import("../../../scripts/check-thermal-multitile");
const A_T = MT.TILE_AREA, FACE = MT.FACE_LIMIT, R_CX = MT.R_GAP_STAGNANT + SK.R_SOLID_OUT, heat = MT.heatW, TILE_W = MT.OP.libMin, FILM = 0.27, KT_ONE = SK.KT_SHELL_BARE - 10 * 0.001 + FILM; // five 40 um sheets; 1 mm of carbon fewer in the sandwich
const bes = (m: number, x: number, k: boolean) => { let s = 0; const N = 4000, U = k ? 12 : Math.PI; for (let i = 0; i < N; i++) { const u = ((i + 0.5) * U) / N; s += k ? Math.exp(-x * Math.cosh(u)) * Math.cosh(m * u) : (Math.exp(x * Math.cos(u)) * Math.cos(m * u)) / Math.PI; } return (s * U) / N; };
const disc = (r: number, kt: number, h = 7.8) => { const x = r * Math.sqrt(h / kt); return (1 - 2 * bes(1, x, true) * bes(1, x, false)) / (Math.PI * r * r * h); }; // mean rise per watt of a heated disc on a cooled sheet
const landing = (d: number) => disc(d / 2000, KT_ONE) - disc(Math.sqrt(A_T / Math.PI), KT_ONE);
interface Post { d: number; insert: number; spool: boolean; tile?: number; guess?: number; overlap?: number }
function post(p: Post) {
  const slab = (mm: number, k: number, mm2: number) => mm / 1000 / k / (mm2 / 1e6), tile = p.tile ?? 14, L3at = G.window + tile + G.floor + G.gap, capOD = Math.max(15, p.d + 2), over = p.overlap ?? 4, end = L3at - 0.5 - 1, len = end - 1.4 - 2.15, run = len - over / 2, g = p.guess ?? 1, land = circ(p.insert);
  const steps: [string, number][] = [["Light board's insulation", slab(0.05, 0.2, 1186)], ["Joint to the post", 0.1], [`Aluminium post, ${p.d} across, ${rd(run, 1)} of ${rd(len, 1)} long`, slab(run, 167, circ(p.d))], [`Sliding cap, ${over} overlap, 0.1 of grease`, slab(0.1, 3, Math.PI * p.d * over)], ["Cap end, spreading", 0.1], [`Pad, 0.5, on the ${capOD} cap`, slab(0.5, 6, circ(capOD))], ["Shield fabric (L3)", g * slab(0.1, 1, circ(capOD))], ["Mu-metal (L2), uncut", slab(0.2, 20, circ(capOD))], ["Filler in place of the PETG", g * slab(0.3, 3, land)], [p.spool ? "Aluminium insert, spool form" : "Aluminium insert, solid", p.spool ? slab(1.5, 167, circ(9)) + 0.12 : slab(2.5, 167, land)], ["Bond to the spreader", g * slab(0.1, 1, land)]];
  const total = sum(steps.map((s) => s[1])), hot = landing(p.insert), rod = (circ(p.d) * len * MAT.al) / 1000, cap = ((circ(capOD) * 1 + (circ(p.d + 2) - circ(p.d)) * 5.4) * MAT.al) / 1000 + 0.3, ins = ((p.spool ? 2 * circ(p.insert) * 0.5 + circ(9) * 1.5 : land * 2.5) * MAT.al - land * 1.6 * MAT.cf) / 1000;
  return { ...p, steps: steps.map(([part, k]) => ({ part, KperW: rd(k) })), total: rd(total), hotSpot: rd(hot), withHotSpot: rd(total + hot), target: rd(MT.R_VIA / A_T), marginPct: rd(100 * (1 - (total + hot) / (MT.R_VIA / A_T)), 0), gramsRodAndCap: rd(rod + cap), gramsInsertNet: rd(ins), length: rd(len, 1) };
}

// ── 9. face temperature: the network of interfaces/radial-stack.ts section 3, copied because that file exports nothing ──
interface Mesh { v: V3[]; a: number[]; adj: { j: number[]; w: number[] }[]; area: number }
function icosphere(level: number) { const g = (1 + Math.sqrt(5)) / 2, v: V3[] = ([[-1, g, 0], [1, g, 0], [-1, -g, 0], [1, -g, 0], [0, -1, g], [0, 1, g], [0, -1, -g], [0, 1, -g], [g, 0, -1], [g, 0, 1], [-g, 0, -1], [-g, 0, 1]] as V3[]).map(unit); let f: V3[] = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]]; for (let l = 0; l < level; l++) { const mid = new Map<string, number>(), m = (a: number, b: number) => { const k = a < b ? `${a},${b}` : `${b},${a}`; let i = mid.get(k); if (i === undefined) { i = v.push(unit(add(v[a]!, v[b]!))) - 1; mid.set(k, i); } return i; }; f = f.flatMap(([a, b, c]) => { const x = m(a, b), y = m(b, c), z = m(c, a); return [[a, x, z], [b, y, x], [c, z, y], [x, y, z]] as V3[]; }); } return { v, f }; }
function shellMesh(t: number, level: number, notched: boolean): Mesh {
  const I = icosphere(level), inner = I.v.map((d) => H0.ray(d) as V3), ok = inner.map((p) => p[2] >= (notched ? edge(p[0]) : edgeZ(H0, p[0]))), id = new Map<number, number>(), v: V3[] = [], get = (i: number) => { let k = id.get(i); if (k === undefined) { k = v.push(outBy(inner[i]!, t)) - 1; id.set(i, k); } return k; };
  const tri = I.f.filter((f) => f.every((i) => ok[i])).map((f) => f.map(get) as V3), a = v.map(() => 0), w = v.map(() => new Map<number, number>()); let area = 0;
  for (const q of tri) { const P = q.map((i) => v[i]!) as [V3, V3, V3], A = hyp(...cross(sub(P[1], P[0]), sub(P[2], P[0]))) / 2; area += A; for (let k = 0; k < 3; k++) { const i = q[k]!, j = q[(k + 1) % 3]!, o = P[(k + 2) % 3]!; a[i]! += A / 3; const c = 0.5 * dot(sub(v[i]!, o), sub(v[j]!, o)) / (2 * A); w[i]!.set(j, (w[i]!.get(j) ?? 0) + c); w[j]!.set(i, (w[j]!.get(i) ?? 0) + c); } }
  return { v, a, adj: w.map((m) => ({ j: [...m.keys()], w: [...m.values()] })), area };
}
const areaMemo = new Map<string, number>(), area = (t: number, n = true) => { const k = `${rd(t, 3)}${n}`; if (!areaMemo.has(k)) areaMemo.set(k, shellMesh(t, 6, n).area / 100); return areaMemo.get(k)!; };
/** The documented grid: one cell per tile plus blank cells of about the same size. */
function gridMesh(t: number, C: V3[], notched: boolean, joins?: number): Mesh { const m = shellMesh(t, 4, notched), v = [...C], n = Math.round((area(t, notched) * 100) / (SK.A_EXT_TILE * 1e6)); while (v.length < n) { let b = m.v[0]!, bd = -1; for (const p of m.v) { const d = Math.min(...v.map((q) => dist(p, q))); if (d > bd) { bd = d; b = p; } } v.push(b); } const a = v.map(() => 0); m.v.forEach((p, i) => { let b = 0, d = 1e9; v.forEach((q, k) => { const e = dist(p, q); if (e < d) { d = e; b = k; } }); a[b]! += m.a[i]!; }); const D = v.map((p) => v.map((q) => dist(p, q))), nn = D.map((r, i) => Math.min(...r.filter((_, j) => j !== i))), cut = joins ? D.flatMap((r, i) => r.filter((_, j) => j > i)).sort((x, y) => x - y)[Math.round((joins * v.length) / 2)]! : 1.35 * [...nn].sort((x, y) => x - y)[Math.floor(v.length / 2)]!, k = MT.HEX_EDGE_M / MT.CENTRE_PITCH_M; return { v, a, area: sum(a), adj: D.map((r, i) => { const j = r.flatMap((x, q) => (q !== i && x < cut ? [q] : [])); return { j, w: j.map(() => k) }; }) }; }
interface Heat { tiles: V3[]; t: number; kt: number; notched: boolean; rKperW: (i: number) => number; fine?: boolean; joins?: number; only?: number[]; faceCm2: number }
function influence(o: Heat) {
  const m = o.fine ? shellMesh(o.t, 4, o.notched) : gridMesh(o.t, o.tiles, o.notched, o.joins), { v, a, adj } = m, nV = v.length, nT = o.tiles.length, rIn = MT.R_IN, dS = (2 * ((LARGE.L / 2 + LARGE.B / 2 + (LARGE.H - H0.zg)) / 3 + o.t)) / 1000, hE = (SK.hExtCorrelation(10, 303, dS) * (area(o.t, o.notched) - 74) * 100) / m.area, openCm2 = o.faceCm2 - nT * A_T * 1e4, rFoot = Math.sqrt((A_T * 1e6) / Math.PI);
  const best = v.map((p) => { let b = -1, d = rFoot; o.tiles.forEach((q, i) => { const e = dist(p, q); if (e < d) { d = e; b = i; } }); return b; }), used = new Uint8Array(nV), foot = o.tiles.map((c, t) => { let ids = best.flatMap((b, i) => (b === t ? [i] : [])); if (!ids.length) ids = [v.reduce((q, p, i) => (dist(p, c) < dist(v[q]!, c) ? i : q), 0)]; const s = sum(ids.map((i) => a[i]!)), GG = 1 / o.rKperW(t) + A_T / R_CX; ids.forEach((i) => (used[i] = 1)); return ids.map((i) => ({ i, g: (GG * a[i]!) / s })); });
  const open = sum(a.filter((_, i) => !used[i])), gO = openCm2 / 1e4 / (rIn + R_CX), gA = a.map((x) => (x / 1e6) * hE), gH = a.map((x, i) => (used[i] || !open ? 0 : (gO * x) / open)), gC = A_T / rIn, n = nV + nT, D = new Float64Array(n);
  for (let i = 0; i < nV; i++) D[i] = gA[i]! + gH[i]! + o.kt * sum(adj[i]!.w); foot.forEach((f, t) => { D[nV + t] = gC; for (const { i, g } of f) { D[i]! += g; D[nV + t]! += g; } });
  const mul = (x: Float64Array) => { const y = new Float64Array(n); for (let i = 0; i < nV; i++) { let s = D[i]! * x[i]!; const { j, w } = adj[i]!; for (let k = 0; k < j.length; k++) s -= o.kt * w[k]! * x[j[k]!]!; y[i] = s; } foot.forEach((f, t) => { let s = D[nV + t]! * x[nV + t]!; for (const { i, g } of f) { s -= g * x[i]!; y[i]! -= g * x[nV + t]!; } y[nV + t] = s; }); return y; };
  const solve = (b: Float64Array) => { const x = new Float64Array(n), r = b.slice(), z = r.map((e, i) => e / D[i]!), p = z.slice(); let rz = 0; for (let i = 0; i < n; i++) rz += r[i]! * z[i]!; const r0 = rz; for (let it = 0; it < 4000 && rz > 1e-14 * r0; it++) { const q = mul(p); let pq = 0; for (let i = 0; i < n; i++) pq += p[i]! * q[i]!; const al = rz / pq; let nz = 0; for (let i = 0; i < n; i++) { x[i]! += al * p[i]!; r[i]! -= al * q[i]!; z[i] = r[i]! / D[i]!; nz += r[i]! * z[i]!; } const be = nz / rz; rz = nz; for (let i = 0; i < n; i++) p[i] = z[i]! + be * p[i]!; } return x; };
  const roomv = new Float64Array(n); gA.forEach((g, i) => (roomv[i] = g)); const u = solve(roomv), kF = 1 - MT.R_JF / rIn, J = o.tiles.map((_, t) => { if (o.only && !o.only.includes(t)) return [] as number[]; const b = new Float64Array(n); b[nV + t] = 1; const x = solve(b); return o.tiles.map((_, k) => x[nV + k]! * kF); });
  const idle = (amb: number) => o.tiles.map((_, k) => MT.T_CORE + (amb - MT.T_CORE) * u[nV + k]! * kF);
  return { face: (set: number[], amb: number) => rd(Math.max(...idle(amb).map((t, k) => t + sum(set.map((s) => J[s]![k]!)) * heat(TILE_W))), 1), watts: (set: number[], amb: number) => rd(set.length * Math.max(0, Math.min(...idle(amb).map((t, k) => (FACE - t) / (sum(set.map((s) => J[s]![k]!)) * heat(1))))), 1) };
}
const spreadOrder = (c: V3[]) => { const o = [c.reduce((m, p, i) => (p[2] > c[m]![2] ? i : m), 0)]; while (o.length < c.length) { let b = -1, bd = -1; c.forEach((p, i) => { if (o.includes(i)) return; const d = Math.min(...o.map((k) => dist(p, c[k]!))); if (d > bd) { bd = d; b = i; } }); o.push(b); } return o; };
function temperatures(chosen: ReturnType<typeof post>, chosen16: ReturnType<typeof post>) {
  const need = MT.R_VIA / A_T, TJ = require(join(HERE, "../cad/large/tiles.json")).cases.allowances, old: S[] = TJ.sockets_mm.map((s: any) => ({ p: flip(s.p), n: flip(s.normal) })), oldBig: number[] = TJ.boards.find((b: number[]) => b.length === 7).map((i: number) => i - 1), faceOf = (n: boolean) => area(0, n);
  const run = (name: string, src: { p: V3; n: V3 }[], big: number[], t: number, kt: number, notched: boolean, r: (i: number) => number, set?: number[]) => { const tiles = src.map((s) => add(s.p, s.n, t)), order = spreadOrder(src.map((s) => s.p)), six = set ? set.slice(0, 6) : order.slice(0, 6), f = influence({ tiles, t, kt, notched, rKperW: r, faceCm2: faceOf(notched) }), F = influence({ tiles, t, kt, notched, rKperW: r, faceCm2: faceOf(notched), fine: true }), M = influence({ tiles, t, kt, notched, rKperW: r, faceCm2: faceOf(notched), joins: 4.65 }), /* 4.65 is the mean number of joins in the check's own grid, radial-stack.md */ c = (q: typeof f) => ({ six25: q.face(six, 25), six30: q.face(six, 30), board25: q.face(big, 25), board30: q.face(big, 30) }); return { name, litOnOneBoard: big.length, outsideCm2: rd(area(t, notched), 0), documentedGrid: c(f), documentedGridJoinsAsOriginal: c(M), fineMesh: c(F), wattsSix30: { joinsAsOriginal: M.watts(six, 30), fineMesh: F.watts(six, 30) } }; };
  const big = BOARDS.find((b) => b.length === Math.max(...BOARDS.map((x) => x.length)))!, order = spreadOrder(SOCK.map((s) => s.p)), twenty = order.slice(0, NT), hot = chosen.withHotSpot, bigIn = big.filter((i) => twenty.includes(i));
  return [run("Two bowls, 35 tiles, as radial-stack.md (check: 38.5, 41.4, 42.5, 45.4)", old, oldBig, 30, SK.KT_SHELL_BARE + FILM, false, () => need), run("One shell, 34 tiles, post at exactly 4.3 K/W", SOCK, big, T14, KT_ONE, true, () => need), run("One shell, 34 tiles, chosen post with its hot spot", SOCK, big, T14, KT_ONE, true, () => hot), run("Same, 16 mm tiles", SOCK, big, T16, KT_ONE, true, () => chosen16.withHotSpot), run("One shell, 20 tiles; blanks have no post", SOCK, bigIn, T14, KT_ONE, true, (i) => (twenty.includes(i) ? hot : 1e6)), run("Same, moved out 1 mm", SOCK.map((s) => ({ p: add(s.p, s.n, 1), n: s.n })), bigIn, T14, KT_ONE, true, (i) => (twenty.includes(i) ? hot : 1e6))];
}

// ── 10. mass ─────────────────────────────────────────────────────────────────────────────────────────────────────────
type R3 = [number, number, number];
function mass(P: ReturnType<typeof post>, ribGrams: number) {
  const kept = Object.fromEntries(WJ.mass.recommended.map((r: any) => [r.part, [r.low, r.nominal, r.high] as R3])) as Record<string, R3>, find = (k: string) => Object.entries(kept).find(([n]) => n.startsWith(k))![1], rho = MAT.pbt.rho, face = area(0) * 100, faceOpen = face - NS * HEXA;
  const pocket = (PER * (G.window + 14 + G.floor - G.wallTop) * G.wall * rho) / 1000, floor = (HEXA * G.floor * (1 - G.floorOpen) * rho) / 1000, skin = (faceOpen * G.skin * rho) / 1000, screws = G.screws * 0.9, small = NS * 0.25;
  const glue = (area(T14) * 100 * 0.1 * 1.2) / 1000, frame = NS * (pocket + floor) + skin + ribGrams + small, leaf = (2 * (G.leafW * 0.8 * 12.1 + 14 * 2 * 0.6 + G.leafW * 1.2 * 1.5) * MAT.pom.rho) / 1000;
  const tile = (w: number, b: number, d: number, e: number) => (PER * (d - 2) * w * MAT.pcabs.rho + HEXA * b * MAT.pcabs.rho + HEXA * 0.75 * MAT.si) / 1000 + e, blank = (HEXA * 0.8 * MAT.pcabs.rho + PER * 13 * 0.7 * MAT.pcabs.rho) / 1000 + 0.35 + 0.4 + leaf; // face, skirt, lip, seat insert, two leaves
  const rows = (tiles: number, depth = 14) => { const b = NS - tiles, d = depth - 14, extraFrame = (NS * PER * d * G.wall * rho) / 1000, q: [string, R3, string][] = [
    ["Tiles", [tiles * tile(1.2, 1.5, 12 + d, 4), tiles * tile(1.2, 1.5, 14 + d, 6), tiles * tile(2, 2, 14 + d, 12)], "body, window and electronics as weight.ts"],
    ["Tile catches (two leaves on each tile)", [tiles * leaf * 0.8, tiles * leaf, tiles * leaf * 1.6], "POM leaves; the hook's ledge is part of the frame"],
    ["Blanks", [b * blank * 0.8, b * blank, b * blank * 1.5], "0.8 face, 0.7 skirt, lip, seat insert, two leaves"],
    ["Heat posts and caps, on tiles", [tiles * P.gramsRodAndCap * 0.9, tiles * (P.gramsRodAndCap + d * circ(P.d) * MAT.al / 1000), tiles * P.gramsRodAndCap * 1.2], `${P.d} post, 15 cap`],
    ["Heat inserts in the shell, all 34", [NS * P.gramsInsertNet * 0.8, NS * P.gramsInsertNet, NS * P.gramsInsertNet * 1.4], "net of the carbon and foam they replace"],
    ["Socket frame", [frame * 0.85 + extraFrame, frame + extraFrame, frame * 1.35 + extraFrame], "walls, floors, skin, ribs, rim ring; from the model"],
    ["Frame screws, inserts, edge trim, cable seal", [20, screws + 22, 60], "twelve titanium M3 with inserts; 22 g of trim (A)"],
    ["Controller boards, tails, contacts", find("Controller"), "weight.json"], ["Shield L3, palladium fabric", find("Shield L3"), "weight.json, not changed"], ["Shield L2, mu-metal and PETG", find("Shield L2"), "weight.json, not changed"], ["Shield L1, carbon sandwich", find("Shield L1").map((x) => x - glue) as R3, "weight.json, less 0.10 mm of its 0.15 mm glue; the carbon is not changed"], ["Heat spreader, bonds, overwrap", find("Heat spreader"), "weight.json"], ["Cancellation coils, fluxgates", find("Cancellation"), "weight.json; no design exists"], ["Head end of the hub cable", find("Head end"), "weight.json"], ["EEG board and cables", find("EEG board"), "weight.json"], ["EEG net", find("EEG net"), "weight.json"], ["Fit parts and side pads", find("Fit parts"), "weight.json; no design exists"], ["Goggles and arms", find("Goggles"), "weight.json"], ["Ear cups and arms", find("Ear cups"), "weight.json"]]; const grow = d / 100; return q.map(([part, g, basis]) => ({ part, g: (/Shield|spreader,/.test(part) ? g.map((x) => x * (area(T14 + d) / area(T14))) : g) as R3, basis: basis + (grow && /Shield/.test(part) ? "" : "") })); };
  const tot = (tiles: number, depth = 14) => { const r = rows(tiles, depth), t = (q: typeof r) => ({ low: rd(sum(q.map((x) => x.g[0])), -1), nominal: rd(sum(q.map((x) => x.g[1])), -1), high: rd(sum(q.map((x) => x.g[2])), -1), likely: [rd(sum(q.map((x) => x.g[1])) - hyp(...q.map((x) => x.g[1] - x.g[0])), -1), rd(sum(q.map((x) => x.g[1])) + hyp(...q.map((x) => x.g[2] - x.g[1])), -1)] }); return { bare: t(r.filter((x) => !/Goggles|Ear cups/.test(x.part))), all: t(r) }; };
  const base = { wall: 1.2, floor: 1.5, skin: 1, rib: 1 }, save = (x: number) => rd(x, 0), big = post({ d: 12, insert: 16, spool: false }), wide = post({ d: P.d, insert: P.insert, spool: false });
  const savings = [
    { what: "Pocket walls 0.7, not 1.2", grams: save(NS * pocket * (base.wall / G.wall - 1)), cost: "Thin to mould 14 deep; one pushed tile moves 0.16 mm, not 0.11; no UL94 V-0 claim at this thickness" },
    { what: "Floors half open", grams: save((NS * HEXA * G.floor * G.floorOpen * rho) / 1000), cost: "The tile's lip is the only seal; nothing behind it stops water" },
    { what: "Skin and ribs 0.7, not 1.0", grams: save((skin + ribGrams * 0.8) * (1 / 0.7 - 1)), cost: "Easier to dent between tiles" },
    { what: "Heat inserts as spools, not solid", grams: save(NS * (wide.gramsInsertNet - P.gramsInsertNet)), cost: `${rd(P.total - wide.total)} K/W more, inside the target; a machined or bonded part` },
    { what: "Post 11.5 with a 20 insert, not 12 with a 16 insert, 20 tiles", grams: save(20 * (big.gramsRodAndCap - P.gramsRodAndCap)), cost: "None in heat: the wider insert more than pays for it" },
    { what: "Two leaves on the tile, not a separate catch part", grams: save(34 * 2 - 34 * leaf), cost: "The leaf must fit beside the light board" },
    { what: "Blanks hollow: 0.8 face, 0.7 skirt", grams: save(14 * (4.5 - blank)), cost: "Easier to dent; same lip and catch as a tile" },
    { what: "Sandwich cured in one step, 0.05 of glue", grams: save(glue), cost: "Needs a lay-up trial; a dry bond line would weaken the shell" },
  ];
  const per = { pocketWall: rd(pocket), floor: rd(floor), skin: rd(skin, 0), ribsAndRim: rd(ribGrams, 0), frame: rd(frame, 0), leafPair: rd(leaf), blank: rd(blank, 1) };
  return { rows: rows(NT).map((r) => ({ part: r.part, low: rd(r.g[0], 0), nominal: rd(r.g[1], 0), high: rd(r.g[2], 0), basis: r.basis })), per, totals: { tiles20: tot(20), tiles34: tot(34), tiles20deep16: tot(20, 16), tiles34deep16: tot(34, 16) }, savings, savedInAll: sum(savings.map((x) => x.grams)), faceOpenCm2: rd(faceOpen / 100, 0) };
}

// ── 11. hang point on the midline, clear of every heat landing ───────────────────────────────────────────────────────
function hang() {
  const bal = { x: WJ.mass.options.at(-1).balance.forwardMm, z: WJ.mass.options.at(-1).balance.aboveMm }, L = SOCK.map((s) => add(s.p, s.n, T14)), c = Array.from({ length: 161 }, (_, i) => { const a = (30 + i * 0.75) * RAD, p = outBy(H0.ray([Math.cos(a), 0, Math.sin(a)]) as V3, T14); return { x: p[0], z: p[2], clear: Math.min(...L.map((q) => dist(q, p))) }; });
  const ok = c.filter((p) => p.clear >= 8 + 12 + 2).sort((a, b) => Math.abs(a.x - bal.x) - Math.abs(b.x - bal.x)), best = ok[0]!; const flange = 24;
  return { balance: bal, at: { x: rd(best.x, 0), y: 0, z: rd(best.z, 0) }, toNearestLandingCentre: rd(best.clear, 0), tiltIfHungFreeDeg: rd(Math.atan((best.x - bal.x) / (best.z - bal.z)) / RAD, 0), designLoadN: 100, basis: "about four times 2.5 kg", threadShearMPa: rd(100 / (Math.PI * 3.3 * 2 * 0.6), 0), skinPunchMPa: rd(100 / (Math.PI * flange * 0.75), 1), grams: rd((circ(flange) * 0.8 * 0.6 + 60) * MAT.ti / 1000 + (circ(40) * 1 * (MAT.cf - 0.1)) / 1000, 1) };
}

// ── 11b. three touching sockets with the least room between them, for the test piece ─────────────────────────────────
function trio() { let best = { room: 99, ids: [0, 0, 0] }; const near = (a: number, b: number) => dist(SOCK[a]!.p, SOCK[b]!.p) < 47, rm = (a: number, b: number) => Math.min(...[0, 1, 2, 3, 4, 5].flatMap((k) => [-1, -0.5, 0, 0.5, 1].map((j) => { const t = k * 60 * RAD, q = at(SOCK[a]!, 20 * Math.cos(t) - j * 11.5 * Math.sin(t), 20 * Math.sin(t) + j * 11.5 * Math.cos(t), 2.5); return outside(SOCK[b]!, q); }))); for (let a = 0; a < NS; a++) for (let b = a + 1; b < NS; b++) if (near(a, b)) for (let c = b + 1; c < NS; c++) if (near(a, c) && near(b, c)) { const v = Math.min(rm(a, b), rm(a, c), rm(b, c)); if (v < best.room) best = { room: v, ids: [a + 1, b + 1, c + 1] }; } const [a, b, c] = best.ids.map((i) => SOCK[i - 1]!) as [S, S, S], ang = (u: S, v: S) => rd(Math.acos(dot(u.n, v.n)) / RAD, 0); return { sockets: best.ids, leastRoomAt2p5: rd(best.room), anglesDeg: [ang(a, b), ang(a, c), ang(b, c)] }; }

// ── 12. put together ─────────────────────────────────────────────────────────────────────────────────────────────────
function build() {
  const c = contacts(), F = frameModel(), post6 = (f: ReturnType<typeof frameModel>, k = 1) => f.all(() => -3.7 * k), long = MAT.pbt.E / MAT.pbt.Elong;
  const grid = [9, 9.5, 10, 10.5, 11, 11.5, 12, 13].flatMap((d) => [16, 18, 20].flatMap((insert) => [false, true].map((spool) => { const p = post({ d, insert, spool }), p16 = post({ d, insert, spool, tile: 16 }); return { d, insert, spool, KperW: p.total, withHotSpot: p.withHotSpot, deep16: p16.withHotSpot, grams20: rd(20 * p.gramsRodAndCap + NS * p.gramsInsertNet, 0) }; }))), passing = grid.filter((g) => g.deep16 <= 0.95 * MT.R_VIA / A_T).sort((a, b) => a.grams20 - b.grams20), pk = passing[0]!, P = post(pk), P16 = post({ ...pk, tile: 16 });
  const frame = { material: "PBT with 30 % glass, 1.53 g/cm3", wall: G.wall, floor: G.floor, floorOpenPct: 100 * G.floorOpen, skin: G.skin, ribs: `${G.rib} x ${G.ribDepth}`, model: { nodes: F.nodes, beams: F.beams, ribsBetweenPockets: F.links }, rimLength: F.rimLength, screws: F.screws, allPostSprings: { force: rd(3.7 * NS, 0), shortTerm: post6(F), longTermMm: rd(post6(F).most * long) }, oneTilePushed45N: F.one(45), wholeHelmetDrop200g: F.all(() => 0.018 * 200 * 9.81 + 0.012 * 200 * 9.81), floorUnderContacts: (() => { const Fc = c.forceTileN.stackWorst, b = 9, I = (b * G.floor ** 3) / 12, L = 2 * (RC - G.offset * Math.tan(30 * RAD)), ss = (5 * Fc * L ** 3) / (384 * MAT.pbt.E * I); return { span: rd(L, 1), clampedMm: rd(ss / 5), simplySupportedMm: rd(ss) }; })(), alternatives: ([["8 screws", { screws: 8 }], ["16 screws", { screws: 16 }], ["Joints between segments at 30 % stiffness", { joint: 0.3 }], ["Walls 1.2, ribs and skin 1.0", { wall: 1.2, thin: 1 }], ["Walls, ribs and skin 0.5", { wall: 0.5, thin: 0.5 }], ["PC/ABS, not PBT", { E: MAT.pcabs.E }]] as [string, object][]).map(([name, o]) => { const f = frameModel(o); return { name, allPostSpringsMm: post6(f).most, onePushed45N: f.one(45) }; }) };
  const near = F.one(45).most, posts = { shell: 0.5, frame: 0.3, screwBoss: 0.1, frameBending: rd(post6(F).most * long), tilePlay: 0.2 }, gv = Object.values(posts);
  const pinClear = G.gap - G.pinBelow, stacks = { heat: { parts: posts, worst: rd(sum(gv)), rss: rd(rss(gv)), capStroke: 3.0, needs: rd(2 * sum(gv)), overlapLeast: rd(4 - sum(gv)), atLeastOverlapKperW: post({ ...pk, overlap: 4 - sum(gv) }).withHotSpot }, pinsToShell: { nominal: rd(pinClear), worst: rd(pinClear - (0.5 + 0.3 + 0.1 + posts.frameBending)), ifTailIsMeasuredFromFarFace: rd(pinClear - G.board - (0.5 + 0.3 + 0.1 + posts.frameBending)) } };
  const env = (tile: number, out: number) => { const t = stackT(tile) + out; return { tile, movedOut: out, stack: rd(t), length: rd(LARGE.L + 2 * t, 0), breadth: rd(LARGE.B + 2 * t, 0), crown: rd(LARGE.H + t, 0), outsideCm2: rd(area(t), 0) }; };
  const m = mass(P, F.ribGrams), heavier = (d: number, insert: number, spool: boolean) => { const p = post({ d, insert, spool }); return rd(20 * p.gramsRodAndCap + NS * p.gramsInsertNet - (20 * P.gramsRodAndCap + NS * P.gramsInsertNet), 0); };
  void near;
  return { _generator: "hardware/design/structure/structure.ts", _status: "Calculated, not measured. Working file, not a controlled document.", sizes: G, sockets: NS, standardTiles: NT, wedgeBetweenTiles: wedge, catchRoomLeast: rd(Math.min(...axis.map((a) => a.room))), catchFlatOfSocket: axis.map((a) => a.k), frame, contacts: c, catch: catchCalc(c), seal: seal(),
    post: { options: grid, chosen: P, deep16: P16, guessesHalfAsLargeAgain: post({ ...pk, guess: 1.5 }).withHotSpot, solid12: { withHotSpot: post({ d: 12, insert: 16, spool: false }).withHotSpot, addsGrams: heavier(12, 16, false) } }, temperatures: temperatures(P, P16), stacks, envelope: [env(14, 0), env(14, 1), env(16, 0), env(16, 1)], mass: m, hang: hang(), testPiece: trio() };
}
const t0 = Date.now(), out = build(), files: Record<string, string> = { "structure.json": JSON.stringify(out, null, 1) + "\n", ...drawings(out, { SOCK, BOARDS, axis, RC, H0, edge, T14 }) };
if (process.argv.includes("--check")) { let bad = 0; for (const [f, t] of Object.entries(files)) { const same = (await Bun.file(join(HERE, f)).exists()) && (await Bun.file(join(HERE, f)).text()) === t; console.log(f, same ? "reproduced" : "DIFFERS"); if (!same) bad = 1; } process.exit(bad); }
for (const [f, t] of Object.entries(files)) await Bun.write(join(HERE, f), t);
console.log(`written in ${((Date.now() - t0) / 1000).toFixed(0)} s`);
