/**
 * Mass budget, lighter layouts and ear notch for the large helmet. CALCULATED on modelled adults and assumed parts; nothing is measured.
 *   bun hardware/design/checks/weight/weight.ts            write weight.json and weight-options.svg (keeps the stored re-packed layouts)
 *   bun hardware/design/checks/weight/weight.ts --check    write nothing; exit 1 if either differs or a stored layout fails its audit
 *   bun hardware/design/checks/weight/weight.ts --search   re-pack the tiles round the notch first (seeded, a few minutes)
 * cad/large/tiles.ts exports nothing, so its method is called through the same functions that it imports (pack-core, pack-study).
 * Units g, mm. Shell frame as cad/large/shape.ts: +x forward, +y right, +z up, origin midway between the ear canals. pack-core has +z down.
 */
import { join } from "path";
import { Head, people, pooledHead, seat, test, type Person } from "../headfit";
import { audit, len, rimPoints, headSurf, search, spec, sub, type KeepOut, type Layout, type V3 } from "../packing/pack-core";
import { clusters, eeg, eegScore, gaps, landSites, land, longestSpan, scalpCover, type Seated } from "../packing/pack-study";
import { sites21, without } from "../packing/two-size";
import { edgeZ, headOf, LARGE, MAIN, netFit, shellOf } from "../../cad/large/shape";

const HERE = import.meta.dir, FILE = join(HERE, "weight.json"), SVG = join(HERE, "weight-options.svg"), RAD = Math.PI / 180, W = 40;
const rd = (x: number, n = 0) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0);
const h0 = headOf(LARGE), sh = shellOf(LARGE), T = (await Bun.file(join(HERE, "../../cad/large/tiles.json")).json()).cases.allowances;
const BASE: Layout = { tiles: T.sockets_mm.map((s: any) => ({ p: s.p, n: s.normal, e: s.flat })), mate: T.sockets_mm.map((s: any) => s.mirror - 1) };

// ── the edge, with an optional notch over the ear ────────────────────────────────────────────────────────────────────
/** Flat top `width` long at height `z`, centred on x = `mid`, then straight ramps `ramp` long down to the present edge. */
export interface Notch { id: string; z: number; mid: number; width: number; ramp: number }
const edge = (x: number, n?: Notch) => { const e = edgeZ(h0, x); if (!n) return e; const d = Math.abs(x - n.mid) - n.width / 2; return Math.max(e, n.z - Math.max(0, d) * ((n.z - 30) / Math.max(0.01, n.ramp)) * (d > n.ramp ? 1e3 : 1)); };
const NOTCHES: Notch[] = [
  { id: "57 high, 40 wide, centred at -8", z: 57, mid: -8, width: 40, ramp: 5 }, { id: "45 high, 40 wide, flared 12", z: 45, mid: -13, width: 40, ramp: 12 }, { id: "50 high, 40 wide, flared 12", z: 50, mid: -13, width: 40, ramp: 12 },
  { id: "57 high, 40 wide, square sides", z: 57, mid: -13, width: 40, ramp: 2 }, { id: "57 high, 40 wide, flared 12", z: 57, mid: -13, width: 40, ramp: 12 }, { id: "57 high, 50 wide, flared 20", z: 57, mid: -13, width: 50, ramp: 20 },
  { id: "72 high, 96 wide, for a cup round the ear", z: 72, mid: -13, width: 96, ramp: 10 },
];
const PICK = NOTCHES[4]!;

// ── areas, integrated here and not taken from radial-stack.ts ────────────────────────────────────────────────────────
function area(t: number, n?: Notch): { cm2: number; cx: number; cz: number } {
  const N = 360, M = 200; let A = 0, X = 0, Z = 0; const P: { q: V3; over: number }[][] = [];
  for (let j = 0; j <= M; j++) { const el = (-45 + (135 * j) / M) * RAD; P.push(Array.from({ length: N }, (_, i) => { const az = (2 * Math.PI * i) / N, p = h0.ray([Math.cos(el) * Math.cos(az), Math.cos(el) * Math.sin(az), Math.min(0.999999, Math.sin(el))]) as V3, g = h0.grad(...p) as V3, l = len(g); return { q: [p[0] + (g[0] / l) * t, p[1] + (g[1] / l) * t, p[2] + (g[2] / l) * t] as V3, over: p[2] - edge(p[0], n) }; })); }
  for (let j = 0; j < M; j++) for (let i = 0; i < N; i++) { const c = [P[j]![i]!, P[j]![(i + 1) % N]!, P[j + 1]![(i + 1) % N]!, P[j + 1]![i]!], o = c.map((k) => k.over), w = Math.max(0, Math.min(1, 0.5 + sum(o) / 4 / Math.max(0.2, Math.max(...o) - Math.min(...o)))); if (!w) continue;
    const u = sub(c[2]!.q, c[0]!.q), v = sub(c[3]!.q, c[1]!.q), a = 0.5 * Math.hypot(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]) * w; A += a; X += (a * sum(c.map((k) => k.q[0]))) / 4; Z += (a * sum(c.map((k) => k.q[2]))) / 4; }
  return { cm2: A / 100, cx: X / A, cz: Z / A };
}

// ── mass ─────────────────────────────────────────────────────────────────────────────────────────────────────────────
type R3 = [low: number, nominal: number, high: number];
interface Part { part: string; g: R3; at: [number, number]; basis: string }
const HEX = (Math.sqrt(3) / 2) * W * W, PER = (6 * W) / Math.sqrt(3), g = (mm2: number, mm: number, rho: number) => (mm2 * mm * rho) / 1000, cyl = (d: number) => (Math.PI * d * d) / 4;
const RHO = { pcabs: 1.18, pbt: 1.53, si: 1.03, cf: 1.55, mu: 8.7, petg: 1.27, al: 2.7, bond: 1.3, film: 1.8 };
interface Cfg { id: string; name: string; sockets: number; tiles: number; notch: boolean; bowls: 1 | 2; stack: number; sandwich: boolean; hub: "head" | "split"; trims: boolean; mu: number; goggles: boolean; cups: boolean; frame?: boolean; held?: number }
/** Sockets left once the tiles are packed again round the notch; 31 if they are not. */
const NS: number = ((await Bun.file(FILE).exists()) && process.argv[2] !== "--search" ? (await Bun.file(FILE).json()).repacked?.layout.sockets.length : 0) || 31;
const areas = new Map<string, ReturnType<typeof area>>(), ar = (t: number, n: boolean) => { const k = `${t.toFixed(2)}${n}`; if (!areas.has(k)) areas.set(k, area(t, n ? PICK : undefined)); return areas.get(k)!; };
function parts(c: Cfg): Part[] {
  const o: Part[] = [], put = (part: string, l: number, m: number, h: number, basis: string, at?: [number, number]) => o.push({ part, g: [l, m, h], basis, at: at ?? [mid.cx, mid.cz] }), A = (t: number) => ar(t, c.notch).cm2 * 100, mid = ar(c.stack / 2, c.notch), t = c.stack, open = Math.max(0, A(0) - c.sockets * HEX), blank = c.sockets - c.tiles;
  const tile = (wall: number, back: number, d: number, e: number) => g(PER * (d - 2), wall, RHO.pcabs) + g(HEX, back, RHO.pcabs) + g(HEX, 0.75, RHO.si) + e;
  put("Tiles", c.tiles * tile(1.2, 1.5, 12, 4), c.tiles * (c.trims ? tile(1.2, 1.5, 14, 6) : tile(1.5, 2, 14, 6)), c.tiles * tile(2, 2, 16, 12), "hollow PC/ABS body, window, 6 g of electronics and gasket");
  if (blank) put("Blank covers", blank * 3, blank * 4.5, blank * 8, "shallow PC/ABS cap, gasket, seat-detect insert; no such part is designed");
  // post: 22 mm of aluminium in the two-bowl stack, 17 in one bowl; cap 14.5 mm; insert replaces carbon
  const post = c.bowls === 2 ? g(cyl(12), 22, RHO.al) : g(cyl(10), 17, RHO.al), cap = g(cyl(14.5) - cyl(12), 5.4, RHO.al) + g(cyl(14.5), 1.5, RHO.al) + 0.4, ins = g(cyl(16), 2.5, RHO.al - RHO.cf);
  put("Heat posts, caps, inserts", c.tiles * post * 0.8, c.tiles * (post + cap) + c.sockets * ins, c.tiles * (post * 1.25 + cap * 1.5) + c.sockets * ins * 1.5, "one post on each fitted tile; an insert at every socket");
  if (c.bowls === 2) {
    const bowl = (f: number, w: number, d: number, k: number, r: number) => g(A(15.9), f, r) + c.sockets * g(PER * d, w, r) + g(open, k, r);
    put("Inner bowl", bowl(2, 1, 10, 1.2, RHO.pbt), bowl(2.25, 1.2, 12, c.trims ? 1 : 1.5, RHO.pbt), bowl(2.5, 1.5, 14, 2, RHO.pbt), "glass-filled PBT: floor, pocket walls, face between tiles");
    const cl = (f: number, lv: number, pl: number) => c.sockets * (g(HEX, f, RHO.pbt) + pl) + 7 * lv; put("Clamp plates and levers", cl(1, 5, 0.3), cl(c.trims ? 1.2 : 1.75, 8, 0.5), cl(3, 15, 1), "seven plates, one lever each");
  } else {
    const lat = (f: number, w: number, k: number) => c.sockets * (g(HEX, f, RHO.pbt) + g(PER * 12, w, RHO.pbt) + 0.8) + g(open, k, RHO.pcabs); put("Socket frame, screwed into the shell", lat(0.7, 1, 0.8), lat(1, 1.2, 1), lat(1.8, 1.5, 1.5), "pocket walls, thin sealed floors, face between tiles; replaces the inner bowl");
    put("Tile catches", c.sockets * 1, c.sockets * 2, c.sockets * 4, "one quarter-turn or push catch a tile; replaces clamps");
  }
  put("Controller boards, tails, contacts", 57 + c.sockets, 70 + 30 + c.sockets * 1.5, 126 + 60 + c.sockets * 3, "allowances, as radial-stack.md");
  if (!c.frame) {
    put("Shield L3, palladium fabric", A(t - 3.2) * 6e-5, A(t - 3.2) * 8e-5, A(t - 3.2) * 12e-5, "60 to 120 g/m2");
    const a2 = A(t - 3.2); put("Shield L2, mu-metal and PETG", g(a2, c.mu, RHO.mu) + g(a2, 0.2, RHO.petg), g(a2, c.mu, RHO.mu) + g(a2, 0.3, RHO.petg), g(a2, c.mu, 8.74) + g(a2, 0.4, RHO.petg), `${c.mu} mm mu-metal`);
    const a1 = A(t - 1.65), solid = g(a1, 2.5, RHO.cf), sw = 0.12 * solid + 0.88 * (g(a1, 1.5, RHO.cf) + g(a1, 1, 0.1)) + g(a1, 0.15, 1.2); put("Shield L1, carbon shell", c.sandwich ? sw * 0.92 : g(a1, 2.2, 1.5), c.sandwich ? sw : solid, c.sandwich ? sw * 1.2 : g(a1, 2.8, 1.6), c.sandwich ? "two 0.75 mm skins on 1 mm foam, 12 % solid, 0.15 mm of glue" : "2.5 mm solid laminate");
    const a0 = A(t), film = g(a0, 0.2, RHO.film); put("Heat spreader, bonds, overwrap", film + g(a0, 0.1, RHO.bond), film + g(a0, 0.2, RHO.bond), film * 1.3 + g(a0, 0.35, RHO.bond), "five 40 um graphite sheets");
    put("Cancellation coils, fluxgates", 50, 95, 230, "no coil design exists");
  } else put("Open ribs", 120, 200, 320, "ribs between the sockets; no shell, shield or spreader");
  put("Latches, rim, bead", c.bowls === 2 ? 65 : 25, c.bowls === 2 ? 105 : 45, c.bowls === 2 ? 180 : 80, c.bowls === 2 ? "four latches, lip and conductive bead" : "edge trim and frame screws");
  if (c.hub === "head") put("Hub", 200, 300, 450, "board, supercapacitor, fan, housing; no design", [-150, 45]);
  else put("Head end of the hub cable", 60, 110, 190, "safety processor and power cut-off board, plug, strain relief, a third of a 1 m cable", [-120, 25]);
  put("EEG board and cables", 30, 60, 100, "one place: at the rear", [-110, 20]); put("EEG net", 40, 60, 100, "textile, nine electrodes, cable", [0, 90]);
  put("Fit parts and side pads", 120, 180, 280, "dial, lace, forehead bridge, pads", [-40, 40]);
  if (c.goggles) put("Goggles and arms", 90, 130, 220, "no mass is on file", [100, 12]); if (c.cups) put("Ear cups and arms", 100, 180, 300, "two on-ear planar cups and bone elements; no mass is on file", [0, 5]);
  return o;
}
const total = (p: Part[]) => { const s = [0, 1, 2].map((k) => sum(p.map((r) => r.g[k]!))) as R3, up = Math.hypot(...p.map((r) => r.g[2] - r.g[1])), dn = Math.hypot(...p.map((r) => r.g[1] - r.g[0])); return { low: rd(s[0], -1), nominal: rd(s[1], -1), high: rd(s[2], -1), likely: [rd(s[1] - dn, -1), rd(s[1] + up, -1)], forwardMm: rd(sum(p.map((r) => r.g[1] * r.at[0])) / s[1]), aboveMm: rd(sum(p.map((r) => r.g[1] * r.at[1])) / s[1]) }; };
const now: Cfg = { id: "0", name: "As drawn today", sockets: 35, tiles: 35, notch: false, bowls: 2, stack: 30, sandwich: false, hub: "head", trims: false, mu: 0.2, goggles: true, cups: true };
const A1: Cfg = { ...now, id: "A", name: "Trims and ear notch only", sockets: NS, tiles: NS, notch: true, sandwich: true, trims: true };
const OPT: Cfg[] = [now, A1, { ...A1, id: "B", name: `A, with 20 tiles and ${NS - 20} blanks`, tiles: 20 }, { ...A1, id: "C", name: "A, with the hub off the head", hub: "split" }, { ...A1, id: "D", name: "A, as one bowl", bowls: 1, stack: 25 },
  { ...A1, id: "E", name: "A, held up by an arm that takes 60 %", held: 0.6 }, { ...A1, id: "F", name: "A, with mu-metal halved", mu: 0.1 }, { ...A1, id: "G", name: "Open frame, no shield", frame: true, sandwich: false },
  { ...A1, id: "R1", name: "B and C: two bowls, 20 tiles, hub off", tiles: 20, hub: "split" }, { ...A1, id: "R2", name: `C and D: one bowl, ${NS} tiles, hub off`, bowls: 1, stack: 25, hub: "split" }, { ...A1, id: "R", name: "B, C and D: one bowl, 20 tiles, hub off", tiles: 20, bowls: 1, stack: 25, hub: "split" }];
function mass() {
  const line = (c: Cfg) => { const full = total(parts(c)), bare = total(parts({ ...c, goggles: false, cups: false })), k = 1 - (c.held ?? 0), s = (x: number) => rd(x * k, -1); return { id: c.id, name: c.name, sockets: c.sockets, tiles: c.tiles, bowls: c.bowls, stackMm: c.stack, outsideCm2: c.frame ? null : rd(ar(c.stack, c.notch).cm2), onNeck: { low: s(full.low), nominal: s(full.nominal), high: s(full.high), likely: full.likely.map((x) => s(x!)) }, withoutGogglesAndCups: s(bare.nominal), massOfHelmet: full.nominal, balance: { forwardMm: full.forwardMm, aboveMm: full.aboveMm } }; };
  const show = (c: Cfg) => parts(c).map((p) => ({ part: p.part, low: rd(p.g[0]), nominal: rd(p.g[1]), high: rd(p.g[2]), basis: p.basis })), pick = OPT.at(-1)!;
  const one = (what: string, c: Partial<Cfg>, from = now) => ({ what, saves: total(parts(from)).nominal - total(parts({ ...from, ...c })).nominal });
  const post = (d: number, L: number) => rd(0.21 + 0.1 + L / 1000 / 167 / (cyl(d) / 1e6) + 0.1 / 1000 / 3 / ((Math.PI * d * 3) / 1e6) + 0.5 + 0.5 + 0.05 + 0.5 + 0.07 + 0.5, 1), a = (x: boolean) => rd(ar(30, x).cm2);
  return { check: { helmetAsRadialStackCounts: total(parts(now).filter((p) => !/Heat posts|Hub|EEG|Fit|Goggles|Ear/.test(p.part))), radialStackSays: 2330, outsideCm2: { mine: a(false), radialStack: 1240, withNotch: a(true) }, posts: { mine: rd(parts(now).find((p) => p.part.startsWith("Heat"))!.g[1]), mechanicalSays: 350, why: "350 used a 28.9 mm post; the drawn one is 22 mm" } },
    today: show(now), recommended: show(pick), options: OPT.map(line), single: [one("Hub to a split unit", { hub: "split" }), one("One bowl", { bowls: 1, stack: 25 }), one("15 of 35 tiles become blanks", { tiles: 20 }), one("Sandwich carbon shell", { sandwich: true }), one("Lighter tile, face and clamp parts", { trims: true }), one("Ear notch and its lost sockets", { notch: true, sockets: NS, tiles: NS }), one("Mu-metal 0.1 mm", { mu: 0.1 }), one("Goggles left off when not used", { goggles: false }), one("Ear cups left off when not used", { cups: false }), one("From R: 12 tiles, not 20", { tiles: 12 }, OPT.at(-1)!), one("From R: mu-metal 0.1 mm", { mu: 0.1 }, OPT.at(-1)!)],
    postKperW: { target: 4.3, twoBowls12mm: post(12, 22), oneBowl10mm: post(10, 17), oneBowl8mm: post(8, 17) } };
}

// ── ears ─────────────────────────────────────────────────────────────────────────────────────────────────────────────
const N = 40, POP = MAIN.flatMap((x) => people(x, N)), EAR = { front: 8, rear: -28, top: 30 };
const pose = (q: Person) => { const h = new Head(q.L, q.B, q.H, q.p), s = seat(sh, h).tiles; return { h, s, lift: netFit(sh, q, 4, 1.3).lift }; };
function ears() {
  const P = POP.map(pose), pct = (v: boolean[]) => rd((100 * v.filter(Boolean).length) / v.length), med = (v: number[]) => rd([...v].sort((a, b) => a - b)[Math.floor(v.length / 2)]!, 1);
  const room = (p: (typeof P)[number], lift: number, top: number, n?: Notch) => { const c = Math.cos(p.s.pitch * RAD), s = Math.sin(p.s.pitch * RAD); let m = 99; for (let x = EAR.rear; x <= EAR.front; x += 2) { const z = top - 0.02 * (x + 10) ** 2, X = c * x + s * z + p.s.tx, Z = -s * x + c * z + p.s.tz - lift; m = Math.min(m, edge(X, n) - Z); } return m; };
  const surf = (n?: Notch, keep = true) => headSurf("large", h0.zg, (u) => h0.ray(u) as V3, (p) => h0.grad(...p) as V3, (p) => p[2] - edge(p[0], n), keep ? KEEP : []), lost = (n: Notch, need = 5) => { const S = surf(n, false); return BASE.tiles.flatMap((t, i) => (Math.min(...rimPoints(t, W).map((p) => S.margin(p))) < need - 0.05 ? [i + 1] : [])); };
  const drop = (ids: number[]) => without(BASE, ids.map((i) => i - 1)), heads = seated();
  const cover = (L: Layout, n?: Notch) => { const S = surf(n), gp = gaps(S, L, W); return { tiles: L.tiles.length, scalpUnderTilePct: Object.fromEntries(heads.map((h) => [h.name, rd(100 * scalpCover(S, L, W, h).tile, 1)])), within12mmPct: Object.fromEntries(heads.map((h) => [h.name, rd(100 * scalpCover(S, L, W, h).close, 1)])), largestHoleMm: rd(gp.largestMm, 1), sitesUnderATile: Object.fromEntries(heads.map((h) => [h.name, eeg(L, W, landSites(S, h)).filter((x) => x.inReach).map((x) => x.site)])) }; };
  const rows = NOTCHES.map((n) => { const l = lost(n), L = drop(l), v = cover(L, n).scalpUnderTilePct; return { ...n, pctEarsClear: pct(P.map((p) => room(p, p.lift, EAR.top, n) >= 0)), tilesLost: l, tilesPhysicallyCut: lost(n, 0), tilesLeft: L.tiles.length, scalpUnderTilePctMedian: v.median, scalpUnderTilePctLarge: v.large }; });
  const site = (n?: Notch) => { const S = surf(n, false); return Object.fromEntries(heads.map((h) => [h.name, Object.fromEntries(Object.entries(sites21(h.head)).filter(([k]) => /^(T7|C3|F7|P7|F3|P3|Oz)$/.test(k)).map(([k, p]) => [k, rd(land(S, h.head, p, h.tiles).margin)]))])); };
  const lifts = [0, 5, 10].map((k) => ({ liftMm: k, pctEarsClear: pct(P.map((p) => room(p, Math.max(k, p.lift), EAR.top) >= 0)), pctTilesClose: pct(POP.map((q) => test(sh, q, { tzOffset: -k }).t[4]!)) }));
  const w = lost(PICK), kept = drop(w), at33 = (allow: number[]) => { const c = clusters(kept.tiles, kept.mate, 1.25 * W, 60000, allow).clusters; return c.map((x) => x.length); };
  return { people: P.length, edgeAboveTopOfEarMedian: med(P.map((p) => room(p, 0, EAR.top))), canalToEdgeMedian: med(P.map((p) => room(p, 0, EAR.top) + EAR.top)), earCentreInShellX: med(P.map((p) => -10 * Math.cos(p.s.pitch * RAD) + 30 * Math.sin(p.s.pitch * RAD) + p.s.tx)), notches: rows, earHeightSensitivity: [24, 27, 30, 33, 36].map((top) => ({ topOfEarAboveCanal: top, now: pct(P.map((p) => room(p, p.lift, top) >= 0)), at50: pct(P.map((p) => room(p, p.lift, top, NOTCHES[2]) >= 0)), chosen: pct(P.map((p) => room(p, p.lift, top, PICK) >= 0)) })),
    liftInstead: lifts, coverage: { today: cover(BASE), notchedSameLayout: cover(kept, PICK) }, boardsAfterNotch: { sizes3567: at33([3, 5, 6, 7]), sizes34567: at33([3, 4, 5, 6, 7]) }, siteHeightAboveEdgeMm: { today: site(), notched: site(PICK) }, chosen: PICK.id };
}
const KEEP: KeepOut[] = [{ end: "front", half: 30, up: 20 }, { end: "rear", half: 30, up: 20 }], SP = spec(W, { gap: 1, edge: 5 });
const seated = (): Seated[] => ([["median", 0.5], ["large", 0.85]] as const).map(([name, q]) => { const p = pooledHead(q), h = new Head(p.L, p.B, p.H, p.p), s = seat(sh, h); return { name, head: h, tiles: s.tiles, eeg: s.eeg, goesIn: s.reach >= 5.7 }; });
const notchSurf = () => headSurf("large", h0.zg, (u) => h0.ray(u) as V3, (p) => h0.grad(...p) as V3, (p) => p[2] - edge(p[0], PICK), KEEP);
const passes = (L: Layout) => { const a = audit(notchSurf(), L, SP); return a.minClear >= 0.995 && a.minEdge >= 4.995; };
/** As the job() of cad/large/tiles.ts, on the notched face. */
function repack(seed: number) {
  const S = notchSurf(), land2 = seated().map((h) => ({ name: h.name, land: landSites(S, h) })), sites = eegScore(W, land2); let best: { n: number; boards: number[][]; v: number; L: Layout } | null = null;
  const note = (L: Layout) => { const b = clusters(L.tiles, L.mate, 1.25 * W, 60000, [3, 5, 6, 7]).clusters; if (!b.length) return 0; const v = sites(L), n = L.tiles.length; if (!best || n > best.n || (n === best.n && (b.length < best.boards.length || (b.length === best.boards.length && v > best.v)))) best = { n, boards: b, v, L: structuredClone(L) }; return b.length; };
  const L = search(S, SP, { sym: true, seed, starts: 40, moves: 500, score: (x) => { const k = note(x); let q = k ? 1000 - 10 * k : 0; if (!k) for (let i = 0; i < x.tiles.length; i++) if (x.mate[i]! >= i) { const m = note(without(x, [i, x.mate[i]!])); if (m) q = Math.max(q, 500 - 10 * m); } return q + sites(x); } });
  return { seed, full: L.tiles.length, best };
}
const NEW = (r: any) => { const L: Layout = { tiles: r.sockets.map((s: any) => ({ p: s.p, n: s.n, e: s.e })), mate: r.sockets.map((s: any) => s.mate) }; if (!passes(L)) throw new Error("stored notched layout fails its audit"); const S = notchSurf(), hs = seated(); return { tiles: L.tiles.length, scalpUnderTilePct: Object.fromEntries(hs.map((h) => [h.name, rd(100 * scalpCover(S, L, W, h).tile, 1)])), within12mmPct: Object.fromEntries(hs.map((h) => [h.name, rd(100 * scalpCover(S, L, W, h).close, 1)])), largestHoleMm: rd(gaps(S, L, W).largestMm, 1), longestBoardMm: rd(longestSpan(L, W, r.boards)), sitesUnderATile: Object.fromEntries(hs.map((h) => [h.name, eeg(L, W, landSites(S, h)).filter((x) => x.inReach).map((x) => x.site)])) }; };

// ── drawing ──────────────────────────────────────────────────────────────────────────────────────────────────────────
function draw(m: ReturnType<typeof mass>, e: ReturnType<typeof ears>, packed: any) {
  const s: string[] = [], t = (x: number, y: number, v: string, a = "") => s.push(`<text x="${rd(x, 1)}" y="${rd(y, 1)}" ${a}>${v}</text>`), rows = m.options, X = (v: number) => 330 + v * 0.115;
  t(24, 34, "Weight on the neck, by layout", 'font-size="19" font-weight="bold"'); t(24, 54, "With goggles and ear cups. Dot: nominal. Thick bar: likely range. Thin line: every part at its low or high. Calculated, not measured.");
  const y0 = 92; for (let v = 0; v <= 6000; v += 1000) { s.push(`<path d="M${X(v)} ${y0 - 14} V${y0 + rows.length * 27 - 8}" stroke="#ddd"/>`); t(X(v), y0 + rows.length * 27 + 8, `${v / 1000} kg`, 'text-anchor="middle" fill="#555"'); }
  s.push(`<path d="M${X(2000)} ${y0 - 14} V${y0 + rows.length * 27 - 8}" stroke="#b3261e" stroke-width="1.5" stroke-dasharray="5 4"/>`); t(X(2000) + 4, y0 - 17, "proposed ceiling, 2.0 kg", 'fill="#b3261e"');
  rows.forEach((r, i) => { const y = y0 + i * 27, k = r.onNeck, c = r.id === "R" ? "#0b6e4f" : "#3b5b92"; t(316, y + 4, `${r.id === "0" ? "" : r.id + ". "}${r.name}`, `text-anchor="end" ${r.id === "R" ? 'font-weight="bold"' : ""}`); s.push(`<path d="M${X(k.low)} ${y} H${X(k.high)}" stroke="${c}" stroke-width="1.2"/><path d="M${X(k.likely[0]!)} ${y} H${X(k.likely[1]!)}" stroke="${c}" stroke-width="8" opacity="0.45"/><circle cx="${X(k.nominal)}" cy="${y}" r="5" fill="${c}"/>`); t(X(6000) + 14, y + 4, `${(k.nominal / 1000).toFixed(2)} kg`, 'font-weight="bold"'); });
  // side view, right side, front to the right, scale 2.0
  const oy = 750, ox = 240, K = 1.7, P = (x: number, z: number) => `${rd(ox + x * K, 1)} ${rd(oy - z * K, 1)}`;
  const top = 440; t(24, top, "The ear notch, seen from the right side", 'font-size="19" font-weight="bold"'); t(24, top + 20, "Inner face of the shell, front to the right. Blue: tiles packed again round the notch. Dashed red: tiles and edge that go.");
  const pr: [number, number][] = []; for (let a = 0; a <= 180; a += 2) { const p = h0.ray([Math.cos(a * RAD), 0, Math.sin(a * RAD)]) as V3; if (p[2] >= edge(p[0])) pr.push([p[0], p[2]]); }
  const xs = Array.from({ length: 217 }, (_, i) => -108 + i).filter((x) => x > pr.at(-1)![0] && x < pr[0]![0]), low = (n?: Notch) => xs.map((x) => P(x, edge(x, n)));
  s.push(`<path d="M${pr.map((p) => P(...p)).join(" L")} L${low(PICK).join(" L")} Z" fill="#eef1f6" stroke="#333" stroke-width="1.6"/><path d="M${low().join(" L")}" fill="none" stroke="#b3261e" stroke-width="1.6" stroke-dasharray="6 4"/>`);
  const lost = new Set(e.notches.find((n) => n.id === PICK.id)!.tilesLost); const hex = (q: Layout["tiles"][number], old: boolean) => { const o: string[] = [], b: V3 = [q.n[1] * q.e[2] - q.n[2] * q.e[1], q.n[2] * q.e[0] - q.n[0] * q.e[2], q.n[0] * q.e[1] - q.n[1] * q.e[0]]; for (let k = 0; k < 6; k++) { const f = (30 + 60 * k) * RAD, r = W / Math.sqrt(3); o.push(P(q.p[0] + r * (q.e[0] * Math.cos(f) + b[0] * Math.sin(f)), -(q.p[2] + r * (q.e[2] * Math.cos(f) + b[2] * Math.sin(f))))); } s.push(`<path d="M${o.join(" L")} Z" ${old ? 'fill="none" stroke="#b3261e" stroke-width="1.4" stroke-dasharray="4 3"' : 'fill="#c9dcef" stroke="#3b5b92"'}/>`); }; for (const q of packed?.sockets ?? []) if (q.p[1] > 1) hex(q, false); BASE.tiles.forEach((q, i) => { if (q.p[1] > 1 && lost.has(i + 1)) hex(q, true); });
  s.push(`<path d="M${low(PICK).join(" L")}" fill="none" stroke="#0b6e4f" stroke-width="3"/>`);
  const mp = seated()[0]!.tiles, eq = (x: number, z: number): [number, number] => { const c = Math.cos(mp.pitch * RAD), n = Math.sin(mp.pitch * RAD); return [c * x + n * z + mp.tx, -n * x + c * z + mp.tz]; }, ear = ([[-24, -20], [-28, 6], [-27, 18], [-22, 26], [-10, 30], [2, 27], [8, 20], [5, 8], [6, -8], [0, -24], [-8, -34], [-16, -32]] as [number, number][]).map(([x, z]) => eq(x, z)), [ex, dz] = eq(0, 0); s.push(`<path d="M${ear.map((p) => P(...p)).join(" L")} Z" fill="#e9b9a0" fill-opacity="0.75" stroke="#7a4a35" stroke-width="1.5"/>`); const cc = P(ex, dz).split(" "); s.push(`<circle cx="${cc[0]}" cy="${cc[1]}" r="3" fill="#7a4a35"/>`);
  const tag = (x: number, z: number, lx: number, ly: number, v: string) => { const [a, b] = P(x, z).split(" "); s.push(`<path d="M${a} ${b} L${lx - 5} ${ly - 4}" stroke="#555" fill="none"/>`); t(lx, ly, v); }, rx = 520;
  tag(-20, 30, rx, 695, "Present edge, cut away here"); tag(7, 57, rx, 635, `New edge: ${PICK.z} mm high, ${PICK.width} mm flat, sides flared ${PICK.ramp} mm`); tag(14, 72, rx, 575, `Old tiles ${[...lost].filter((i) => BASE.tiles[i - 1]!.p[1] > 0).join(" and ")} and their twins do not fit; packing again gives ${NS} in all`); tag(ear[8]![0], ear[8]![1], rx, 755, `Ear: its canal is ${rd(e.canalToEdgeMedian)} mm below the present edge on the median person`);
  t(rx, 795, `Ears clear on ${e.notches.find((n) => n.id === PICK.id)!.pctEarsClear} % of ${e.people} modelled adults, against ${e.earHeightSensitivity[2]!.now} % now.`, 'font-weight="bold"');
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1110 850" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#222"><rect width="1110" height="850" fill="#fff"/>${s.join("\n")}</svg>\n`;
}

const cmd = process.argv[2];
if (import.meta.main) {
  if (cmd === "--job") await Bun.write(Bun.stdout, JSON.stringify(repack(+process.argv[3]!)));
  else {
    const old = (await Bun.file(FILE).exists()) ? await Bun.file(FILE).json() : null; let stored = old?.repacked?.layout ?? null, seeds = old?.repacked?.seeds ?? null;
    if (cmd === "--search") { const ids = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], res: any[] = []; let k = 0; await Promise.all(Array.from({ length: 6 }, async () => { while (k < ids.length) { const i = k++, p = Bun.spawn(["bun", import.meta.path, "--job", String(ids[i])], { stdout: "pipe", stderr: "inherit" }); res[i] = JSON.parse(await new Response(p.stdout).text()); } }));
      seeds = res.map((r) => [r.full, r.best ? `${r.best.n} in ${r.best.boards.length}` : "none"]); const b = res.map((r) => r.best).filter(Boolean).sort((a, c) => c.n - a.n || a.boards.length - c.boards.length || c.v - a.v)[0]!; const r3 = (v: V3, n: number) => v.map((x) => rd(x, n)); stored = { boards: b.boards, sockets: b.L.tiles.map((q: any, i: number) => ({ p: r3(q.p, 3), n: r3(q.n, 6), e: r3(q.e, 6), mate: b.L.mate[i] })) }; }
    const m = mass(), e = ears(), out = { _generator: "hardware/design/checks/weight/weight.ts", _status: "Calculated on modelled adults and assumed parts, not measured. Working file, not a controlled document.", mass: m, ears: e, repacked: stored ? { seeds, result: NEW(stored), layout: stored } : null }, js = JSON.stringify(out, null, 1) + "\n", sv = draw(m, e, stored);
    if (cmd === "--check") { const ok = [(await Bun.file(FILE).text()) === js, (await Bun.file(SVG).text()) === sv]; console.log(ok[0] ? "weight.json reproduces" : "weight.json DIFFERS", ok[1] ? "drawing reproduces" : "drawing DIFFERS"); process.exit(ok.every(Boolean) ? 0 : 1); }
    await Bun.write(FILE, js); await Bun.write(SVG, sv); console.log(JSON.stringify({ ...out, repacked: out.repacked && { seeds, result: out.repacked.result, boards: stored.boards.map((b: any) => b.length) } }, null, 0));
  }
}
