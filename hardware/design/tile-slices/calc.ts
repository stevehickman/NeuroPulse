/**
 * Home light module T1-A in six slices: light, drive options, heat, faults. CALCULATED, nothing measured. It changes no limit and no protocol.
 * No command of its own: tile-slices.ts writes and checks the files.
 *
 * LOADED AS THEY STAND: ../tile/tile.ts (LED curves, window), ../module-1064/module-1064.ts (14 mm sizes, lattice, slices, light, heat plate) and
 * ../checks/heat-options/heat-options.ts (protocols, helmet). The plugins only add export lines, and cut the lines of module-1064.ts that write files.
 * "Rated" is all the light of a fully lit module divided by 10.61 cm². The current of a string never depends on how many slices are lit.
 * Figures marked (J) are judgement and have no source.
 */
import { join } from "path";
const HERE = import.meta.dir, D = join(HERE, "..");
Bun.plugin({ name: "tile-slices", setup(b) {
  b.onLoad({ filter: /checks[\\/]heat-options[\\/]heat-options\.ts$/ }, async (a) => ({ loader: "ts", contents: (await Bun.file(a.path).text()) + "\nexport { ask, allowed, readProtocols, zoneOf, march, EMITTERS, LIMIT, MARGIN, T, TILE_CM2, front, FRONT };\n" }));
  b.onLoad({ filter: /design[\\/]tile[\\/]tile\.ts$/ }, async (a) => ({ loader: "ts", contents: (await Bun.file(a.path).text()) + "\nexport { LEDS, drive, WIN, CA, NIR_NM };\n" }));
  b.onLoad({ filter: /module-1064[\\/]module-1064\.ts$/ }, async (a) => ({ loader: "ts", contents: (await Bun.file(a.path).text()).split("\nconst o = run()")[0] + "\nexport { Z, OVER, PLATE, SITES, FIELD, SPOT, kern, sliceOf, inSlice, turn, inHex, field, part, zSource, OFF, PITCH, BODY, GAPS };\n" }));
} });
const M: any = await import(join(D, "module-1064/module-1064.ts")), TL: any = await import(join(D, "tile/tile.ts")), H: any = await import(join(D, "checks/heat-options/heat-options.ts"));
export const { Z, SITES, sliceOf, inSlice, turn, inHex, PITCH, BODY, OFF, FIELD } = M;
const { OVER, PLATE, kern, field, part, zSource } = M, { LEDS, drive, WIN, CA, NIR_NM } = TL, { readProtocols, zoneOf, LIMIT, MARGIN, T, TILE_CM2: AREA } = H, { IN, BASE, STD, ALL, M34, helmet } = T;
export const rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), mean = (v: number[]) => sum(v) / v.length;
export const must = (ok: boolean, what: string) => { if (!ok) throw new Error(`tile-slices: ${what}`); };
export type P2 = [number, number];
const m = { n: LEDS.sst.m as number, r: LEDS.xpl.m as number };

// ── 1. LED patterns ──────────────────────────────────────────────────────────────────────────────────────────────────
/** Every way of filling `fold` slices (1: all six alike; 2: slices taken in pairs, the pattern repeated three times). Keeps the pattern whose less even colour is the most even at 3.7 mm. */
function pattern(per: { n: number; r: number }[]) {
  const fold = per.length, turns = Array.from({ length: 6 / fold }, (_, k) => k * fold), base = (SITES as P2[]).filter((s) => { const q = sliceOf(s); return q >= 0 && q < fold; }).sort((a, b) => sliceOf(a) - sliceOf(b)), pts = (FIELD as P2[]).filter((q) => inHex(q, 14)), z = zSource + 3.7;
  const orb = (mm: number) => base.map((s) => { const six = turns.map((k) => turn(s, k) as P2); return pts.map((q) => sum(six.map((w) => kern((q[0] - w[0]) ** 2 + (q[1] - w[1]) ** 2, z, mm)))); });
  const pre = (["n", "r"] as const).map((c) => { const f = orb(m[c]); return { mean: f.map(mean), G: f.map((a) => f.map((b) => mean(a.map((x, i) => x * b[i]!)))) }; }), uneven = (c: 0 | 1, ix: number[]) => { let a = 0, g = 0; for (const i of ix) { a += pre[c]!.mean[i]!; for (const j of ix) g += pre[c]!.G[i]![j]!; } return g / a / a - 1; };
  const pick = (from: number[], k: number): number[][] => (k === 0 ? [[]] : from.length < k ? [] : [...pick(from.slice(1), k - 1).map((q) => [from[0]!, ...q]), ...pick(from.slice(1), k)]);
  // spare sites must lie over the thick part of the heat plate, because the temperature parts sit on them: within 8 mm of the middle
  const options = per.map((p, s) => { const all = base.flatMap((q, i) => (sliceOf(q) === s ? [i] : [])), inner = all.filter((i) => Math.hypot(...base[i]!) < 8), spare = all.length - p.n - p.r; return pick(inner, spare).flatMap((sp) => { const left = all.filter((i) => !sp.includes(i)); return pick(left, p.n).map((n) => ({ n, r: left.filter((i) => !n.includes(i)) })); }); });
  const top: { c: number; n: number[]; r: number[] }[] = [], go = (s: number, n: number[], r: number[]) => { if (s === fold) { const c = uneven(0, n) + uneven(1, r); if (top.length < 150 || c < top[top.length - 1]!.c) { top.push({ c, n, r }); top.sort((a, b) => a.c - b.c); if (top.length > 150) top.pop(); } return; } for (const o of options[s]!) go(s + 1, [...n, ...o.n], [...r, ...o.r]); };
  go(0, [], []); const sites = (ix: number[]) => turns.flatMap((k) => ix.map((i) => turn(base[i]!, k) as P2));
  let best = { s: -1, t: top[0]! }; for (const t of top) { const s = Math.min(field(sites(t.n), 3.7, m.n).evennessPct, field(sites(t.r), 3.7, m.r).evennessPct) - t.c * 10; if (s > best.s + 1e-9) best = { s, t }; }
  const n = sites(best.t.n), r = sites(best.t.r), near = (p: P2, v: P2[]) => v.some((q) => Math.hypot(p[0] - q[0], p[1] - q[1]) < 0.1);
  return { n, r, use: (SITES as P2[]).map((s) => (sliceOf(s) < 0 ? "PD" : near(s, n) ? "n" : near(s, r) ? "r" : "-")) };
}
const now = (await Bun.file(join(D, "tile/tile.json")).json()).chosenSites as { x: number; y: number; use: string }[], P28 = { n: now.filter((s) => /^n/.test(s.use)).map((s) => [s.x, s.y] as P2), r: now.filter((s) => /^r/.test(s.use)).map((s) => [s.x, s.y] as P2) };
export const PAT = { pairs: pattern([{ n: 4, r: 6 }, { n: 3, r: 6 }]), p46: pattern([{ n: 4, r: 6 }]), p36: pattern([{ n: 3, r: 6 }]), p45: pattern([{ n: 4, r: 5 }]), p35: pattern([{ n: 3, r: 5 }]) };
must(PAT.pairs.n.length === 21 && PAT.pairs.r.length === 36 && P28.n.length === 28 && P28.r.length === 24, "LED counts");
const lightRow = (id: string, what: string, p: { n: P2[]; r: P2[] }) => ({ id, what, nir: p.n.length, red: p.r.length, spareSites: 60 - p.n.length - p.r.length, atGaps: [1.0, 3.7, 7.9].map((g) => ({ gapMm: g, nir: field(p.n, g, m.n), red: field(p.r, g, m.r) })) });
export const light = [lightRow("today", "Today, no slices", P28), lightRow("pairs", "Proposed: 4 or 3 near-infrared and 6 red a slice", PAT.pairs), lightRow("p46", "4 and 6 in every slice", PAT.p46), lightRow("p45", "4 and 5", PAT.p45), lightRow("p36", "3 and 6", PAT.p36), lightRow("p35", "3 and 5", PAT.p35)];
/** Even numbers (0, 2, 4) are the slices with 4 near-infrared LEDs, odd ones have 3. */
const SETS: number[][] = [[0], [1], [0, 1], [1, 2], [0, 1, 2], [1, 2, 3], [0, 1, 2, 3], [0, 1, 2, 3, 4], [0, 1, 2, 3, 4, 5]];
const trim = (p: any) => (p.slicesLit === 6 ? { ...p, averageInDarkSlicesOfRated: null } : p);
export const partly = [1.0, 3.7, 7.9].flatMap((g) => SETS.map((s) => ({ slices: s.map((q) => q + 1), nir: trim(part(PAT.pairs.n, s, g, m.n)), red: trim(part(PAT.pairs.r, s, g, m.r)) })));
/** Light sent out by one slice, of rated: the 4-LED and 3-LED slices differ. */
export const sliceLevel = { fourLeds: rd((4 / 21) * 6, 3), threeLeds: rd((3 / 21) * 6, 3) };

// ── 2. how fine must the slices be? A straight brain edge, every angle and offset, across one module ────────────────────────
const FULL = [0, 1, 2, 3, 4, 5], EDGES: number[][] = [];
export const grain = (() => {
  const pts: P2[] = []; for (let x = -20; x <= 20; x += 1.25) for (let y = -17.5; y <= 17.5; y += 1.25) if (inHex([x, y], 17.5)) pts.push([x, y]);
  const six = pts.map((p) => { for (let k = 0; k < 6; k++) if (inSlice(p, k)) return k; return Math.floor((((Math.atan2(p[1], p[0]) * 180) / Math.PI + 360) % 360) / 60) % 6; }), deg = pts.map((p) => ((Math.atan2(p[1], p[0]) * 180) / Math.PI + 360) % 360);
  const cuts: [string, number, number[]][] = [["No slices", 1, pts.map(() => 0)], ["2 halves", 2, six.map((s) => Math.floor(s / 3))], ["3 slices of 120°", 3, six.map((s) => Math.floor(s / 2))], ["4 slices of 90°", 4, deg.map((d) => Math.floor(d / 90) % 4)], ["6 slices of 60°", 6, six], ["12 slices of 30°", 12, deg.map((d) => Math.floor(d / 30) % 12)]];
  let broken = 0, litSix = 0, count = 0;
  const rows = cuts.map(([name, n, of]) => { let waste = 0, miss = 0, wasteAny = 0, c = 0; for (let a = 0; a < 360; a += 7.5) for (let d = -18; d <= 18; d += 1.5) { const u = Math.cos((a * Math.PI) / 180), v = Math.sin((a * Math.PI) / 180), on = pts.map((p) => p[0] * u + p[1] * v < d), f = mean(on.map(Number)); if (f < 0.02 || f > 0.98) continue; c++; const all = new Array(n).fill(0), good = new Array(n).fill(0); of.forEach((s, i) => { all[s]++; if (on[i]) good[s]++; }); const lit = all.map((q, s) => good[s] / q >= 0.5); of.forEach((s, i) => { if (lit[s] && !on[i]) waste++; if (!lit[s] && on[i]) miss++; if (good[s] / all[s] > 0.02 && !on[i]) wasteAny++; }); if (n === 6) { EDGES.push(all.map((q, s) => good[s] / q)); const k = lit.filter(Boolean).length; count++; litSix += k; broken += [0, 2, 4].filter((q) => lit[q] !== lit[q + 1]).length; } } const w = (q: number) => rd((100 * q) / c / pts.length, 0); return { cut: name, slices: n, litHalfRule: { wastedPct: w(waste), brainMissedPct: w(miss) }, litIfAnyBrain: { wastedPct: w(wasteAny) } }; });
  return { rule: "straight brain edge at every angle and offset across one 40 mm module; percent of the module's lit field", rows, sixSlices: { averageSlicesLit: rd(litSix / count, 1), averageLoneSlices: rd(broken / count, 2) } };
})();

// ── 3. drive options ─────────────────────────────────────────────────────────────────────────────────────────────────
export const RAIL = 24, RAIL_LOW = 24 * 0.95 - 0.3, BUCK = 0.92, HEADROOM = 0.5; // the last two (J); 22.5 V is tile.ts's own
const PEAK = 400, FIXED_BUCK = 0.05; // W lost by a converter held at one frequency, whatever the load (J); section 6 of the report varies it
type Bin = 0 | 1; type C = "n" | "r";
interface Opt { id: string; name: string; n: number; r: number; per: { n: number; r: number }; how: "today" | "pairs" | "three" | "buck" | "direct" | "bypass"; kind?: boolean }
export const OPTS: Opt[] = [
  { id: "today", name: "Today: no slices, strings of 7 and 12 on 24 V", n: 28, r: 24, per: { n: 7, r: 12 }, how: "today" },
  { id: "pairs", name: "Six slices, each string shared by a pair of slices, on 24 V", n: 21, r: 36, per: { n: 7, r: 12 }, how: "pairs" },
  { id: "three", name: "Three slices of 120°, the same LEDs and strings", n: 21, r: 36, per: { n: 7, r: 12 }, how: "three" },
  { id: "buck", name: "Six slices, converter to a low rail, 4 and 6 LEDs a slice", n: 24, r: 36, per: { n: 4, r: 6 }, how: "buck" },
  { id: "buckKind", name: "The same with a kinder converter: rail trimmed to each module, 94 %, 0.02 W fixed", n: 24, r: 36, per: { n: 4, r: 6 }, how: "buck", kind: true },
  { id: "buck35", name: "The same with 3 and 5 LEDs a slice", n: 18, r: 30, per: { n: 3, r: 5 }, how: "buck" },
  { id: "direct", name: "Six slices, short strings straight on 24 V", n: 24, r: 36, per: { n: 4, r: 6 }, how: "direct" },
  { id: "pairs18", name: "Pairs with 3 and 3 near-infrared LEDs", n: 18, r: 36, per: { n: 6, r: 12 }, how: "pairs" },
  { id: "bypass", name: "All six slices in series on 24 V, bypass switches", n: 24, r: 24, per: { n: 6, r: 12 }, how: "bypass" },
];
const L = { n: LEDS.sst, r: LEDS.xpl };
/** At the highest voltage group 12 red LEDs no longer fit the low rail; as in tile.ts two sites are bridged. */
const count = (o: Opt, c: C, b: Bin) => { const N = o[c], per = o.per[c]; if (c === "r" && per === 12 && b === 1) return { N: (N / 12) * 10, per: 10 }; return { N, per }; };
const oneLed = (o: Opt, c: C, level: number, b: Bin) => drive(L[c], (level * AREA) / count(o, c, b).N / (b ? WIN.worst : WIN.typical), 60, b) as { mA: number; v: number; cold: number; eta: number };
/** Low rail of the converter: high enough for the highest voltage group, because groups cannot be ordered. */
const lowRail = (o: Opt) => Math.max(...(["n", "r"] as C[]).map((c) => drive(L[c], (PEAK * AREA) / o[c] / (o.kind ? WIN.typical : WIN.worst), 25, o.kind ? 0 : 1).cold * o.per[c])) + HEADROOM;
const weight = (o: Opt, c: C, s: number) => (c === "n" && o.n === 21 ? (s % 2 ? 3 : 4) / 21 : 1 / 6);
/** Heat and light of one module, W, time-averaged. `lit`: slices lit. Three-slice and unsliced modules light more than was asked: whole pairs, or everything. */
export function module(o: Opt, blocks: { c: C; mw: number; duty: number }[], lit: number[], b: Bin = 0, fixed = FIXED_BUCK) {
  const all = [0, 1, 2, 3, 4, 5], on = !lit.length ? [] : o.how === "today" ? all : o.how === "three" ? all.filter((s) => lit.some((q) => q >> 1 === s >> 1)) : lit; let el = 0, out = 0;
  for (const k of blocks) { const d = oneLed(o, k.c, k.mw, b), { N, per } = count(o, k.c, b), A = d.mA / 1000, W = (k.mw * k.duty * AREA) / 1000, share = sum(on.map((s) => weight(o, k.c, s))), str = N / per; out += W * share;
    const pairs = [0, 1, 2].filter((p) => on.includes(2 * p) || on.includes(2 * p + 1)).length;
    if (o.how === "buck") el += (A * str * share * lowRail(o) * k.duty) / (o.kind ? 0.94 : BUCK); else el += RAIL * A * k.duty * (o.how === "today" ? (on.length ? str : 0) : o.how === "pairs" || o.how === "three" ? (str / 3) * pairs : o.how === "bypass" ? (on.length ? str : 0) : str * share); }
  if (o.how === "buck" && on.length) el += o.kind ? 0.02 : fixed; return { heat: el - out, light: out, el, on: on.length };
}
export const strings = OPTS.map((o) => ({ id: o.id, name: o.name, ...(Object.fromEntries((["n", "r"] as C[]).map((c) => { const d = oneLed(o, c, PEAK, 0), w = oneLed(o, c, PEAK, 1), per = o.per[c], rail = o.how === "buck" ? lowRail(o) : RAIL, dim = [22, 36, 60].map((l) => { const q = oneLed(o, c, l, 0); return { level: l, mA: rd(q.mA, 1), shareReachingLedsPct: rd((100 * q.v * per) / rail * (o.how === "buck" ? (o.kind ? 0.94 : BUCK) : 1), 0) }; }); return [c === "n" ? "nir" : "red", { leds: o[c], inSeries: per, strings: o[c] / per, mAPerStringAt400: rd(d.mA, 0), stringVoltsCold: rd(d.cold * per, 1), highestGroupVoltsCold: rd(w.cold * count(o, c, 1).per, 1), fitsLowRail: o.how === "buck" || w.cold * count(o, c, 1).per <= RAIL_LOW, shareReachingLedsPct: rd(((100 * d.v * per) / rail) * (o.how === "buck" ? (o.kind ? 0.94 : BUCK) : 1), 0), dim }]; }))), railVolts: rd(o.how === "buck" ? lowRail(o) : RAIL, 1) }));
must(strings.every((s: any) => s.id === "buckKind" || s.nir.fitsLowRail && s.red.fitsLowRail), "every string fits the low rail");
/** What one transistor loses at the pulse peak when only one slice of a pair is lit, W; feed at 24 V. */
export const lone = (() => { const o = OPTS[1]!, f = (c: C, k: number) => { const d = oneLed(o, c, PEAK, 0); return { ledsLit: k, volts: rd(RAIL - d.v * k, 1), wattsAt400: rd((d.mA / 1000) * (RAIL - d.v * k)) }; }; return { nir: [f("n", 7), f("n", 4), f("n", 3)], red: [f("r", 12), f("r", 6)] }; })();
export const oneModule = OPTS.flatMap((o) => [[0], [1], [0, 1], [0, 1, 2], [1, 2, 3], [0, 1, 2, 3], [0, 1, 2, 3, 4, 5]].map((s) => { const at = (c: C, l: number) => { const q = module(o, [{ c, mw: l, duty: 1 }], s); return { heatW: rd(q.heat, 3), heatPerLight: rd(q.heat / ((l * AREA * s.length) / 6000), 2) }; }; return { option: o.id, slicesAsked: s.map((q) => q + 1), slicesLit: module(o, [{ c: "n", mw: 36, duty: 1 }], s).on, nir36: at("n", 36), nir22: at("n", 22), red50: at("r", 50) }; }));

/** Heat and stray light of one edge module, averaged over every straight brain edge, for near-infrared at 36 mW/cm². Each option decides by its own slices. */
export const edgeAverage = (["today", "three", "pairs", "buck", "buckKind", "bypass"] as const).map((id) => { const o = OPTS.find((q) => q.id === id)!, unit = id === "today" ? 6 : id === "three" ? 2 : 1, f = (any: boolean) => { let heat = 0, el = 0; for (const e of EDGES) { const lit = FULL.filter((s) => { const g = Math.floor(s / unit) * unit, v = e.slice(g, g + unit), x = mean(v); return any ? x > 0.02 : x >= 0.5; }), q = module(o, [{ c: "n", mw: 36, duty: 1 }], lit); heat += q.heat; el += q.el; } return { heatW: rd(heat / EDGES.length, 3), feedW: rd(el / EDGES.length, 3) }; }; return { option: id, litIfHalfFacesBrain: f(false), litIfAnyFacesBrain: f(true) }; });

// ── 4. protocols in the helmet, 14 mm modules, long session ──────────────────────────────────────────────────────────
const P = readProtocols() as any[], HS = IN.heatShare as number, h20 = helmet({ ...BASE, ...OVER }), h34 = helmet({ ...BASE, ...OVER, tiles: ALL });
/** Lower ring, taken to have half its slices past the brain until brain-cover/ gives a list (J): sockets whose middle is under 84 mm above the ear canals. */
export const LOWER: number[] = M34.sockets.flatMap((s: any, i: number) => (-s.zMm < 84 ? [i] : []));
function face(h: any, q: Map<number, number>, slices: Map<number, number>, room: number) { const w = h.c.tiles.map((t: number) => (q.get(t) ?? 0) / HS), t = h.temps(w, room, "face", h.hFor(w, room)) as number[]; return Math.max(...t.map((x, i) => { const k = h.c.tiles[i], n = slices.get(k) ?? 6; return x + (q.get(k) ?? 0) * Math.max(0, PLATE[n - 1] - PLATE[5]); })); }
export function protocol(p: any, o: Opt, edge: number[] | null, b: Bin, room: number, fixed = FIXED_BUCK) {
  const phases = [...new Set(p.blocks.map((x: any) => x.start))].map((s) => p.blocks.filter((x: any) => x.start === s)); let hot = 0, most = 0, total = 0, feed = 0;
  for (const bl of phases) { const q = new Map<number, number>(), sl = new Map<number, number>(); let tot = 0, el = 0; for (const t of new Set<number>(bl.flatMap((x: any) => zoneOf(x.zones)))) { const mine = bl.filter((x: any) => zoneOf(x.zones).includes(t)).map((x: any) => ({ c: x.ch as C, mw: x.mw, duty: x.duty })), r = module(o, mine, edge && LOWER.includes(t) ? edge : FULL, b, fixed); q.set(t, r.heat); sl.set(t, r.on); tot += r.heat; el += r.el; } hot = Math.max(hot, face(p.std ? h20 : h34, q, sl, room)); most = Math.max(most, ...q.values()); total = Math.max(total, tot); feed = Math.max(feed, el); }
  return { hot, most, total, feed };
}
const avgTerm = (p: any, nirShare = 1) => Math.max(...[...new Set(p.blocks.map((x: any) => x.start))].map((s) => { const bl = p.blocks.filter((x: any) => x.start === s); return Math.max(...p.tiles.map((t: number) => sum(bl.filter((x: any) => zoneOf(x.zones).includes(t)).map((x: any) => ((x.ch === "n" ? nirShare : 1) * x.mw * x.duty) / (200 * CA(x.ch === "r" ? 660 : NIR_NM[p.name] ?? 808)))))); }));
const mine = P.filter((p) => p.blocks.every((x: any) => x.ch === "n" || x.ch === "r"));
const HALF = [[0, 1, 2], [1, 2, 3]];
export const protocols = mine.map((p) => { const refused = avgTerm(p) > 1, lower = p.tiles.filter((t: number) => LOWER.includes(t)).length; return { name: p.name, modules: p.tiles.length, ofThemInLowerRing: lower, averageTermOf1: rd(avgTerm(p), 3), averageTermInFourLedSlice: rd(avgTerm(p, sliceLevel.fourLeds), 3), refusedByAverage: refused,
  options: Object.fromEntries(OPTS.map((o) => [o.id, Object.fromEntries(([0, 1] as Bin[]).map((b) => { const all = [25, 30].map((r) => protocol(p, o, null, b, r)), half = [25, 30].map((r) => { const v = HALF.map((s) => protocol(p, o, s, b, r)); return v[0]!.hot > v[1]!.hot ? v[0]! : v[1]!; }); return [b ? "worst" : "typical", { heatPerModuleW: rd(all[0]!.most, 3), allLitTotalW: rd(all[0]!.total, 1), allLitC: all.map((q) => rd(q.hot, 1)), lowerRingHalfLitTotalW: rd(half[0]!.total, 1), lowerRingHalfLitC: half.map((q) => rd(q.hot, 1)), feedW: rd(all[0]!.feed, 1), feedHalfW: rd(half[0]!.feed, 1), exact: { all: all.map((q) => q.hot), half: half.map((q) => q.hot) } }]; }))])) }; });
export const fits = OPTS.flatMap((o) => (["typical", "worst"] as const).flatMap((b) => (["all", "half"] as const).map((k) => { const f = (i: number, lim: number) => protocols.filter((p) => !p.refusedByAverage && (p.options[o.id] as any)[b].exact[k][i] <= lim).map((p) => p.name); return { option: o.id, leds: b, slices: k === "all" ? "all lit" : "lower ring half lit", at25: f(0, LIMIT), at30: f(1, LIMIT), at25WithMargin: f(0, LIMIT - MARGIN), at30WithMargin: f(1, LIMIT - MARGIN) }; })));
for (const p of protocols) for (const o of Object.values(p.options) as any[]) for (const b of Object.values(o) as any[]) delete b.exact;
const now5 = fits.find((f) => f.option === "today" && f.leds === "typical" && f.slices === "all lit")!; must(now5.at25.length === 5 && now5.at30.length === 4 && now5.at25WithMargin.length === 4, "today's board gives tile.md's five, four and four");
export const converterLoss = [0.02, 0.05, 0.1].map((f) => ({ fixedLossW: f, heatAtNir22W: rd(module(OPTS[3]!, [{ c: "n", mw: 22, duty: 1 }], FULL, 0, f).heat, 3), heatAtNir36W: rd(module(OPTS[3]!, [{ c: "n", mw: 36, duty: 1 }], FULL, 0, f).heat, 3), cassanoFace30C: rd(protocol(P.find((p) => p.name === "Depression, Cassano"), OPTS[3]!, null, 0, 30, f).hot, 1) }));
/** Peak level times the brightest 3.5 mm spot, for each protocol. The limit is 400 mW/cm² (CLAUDE.md §3); where it is judged is open. */
export const spots = mine.map((p) => { const top = (c: C) => Math.max(0, ...p.blocks.filter((x: any) => x.ch === c).map((x: any) => x.mw)), at = (id: string, g: number, c: "nir" | "red") => light.find((l) => l.id === id)!.atGaps[g]![c].brightestSpotOfRated as number; return { name: p.name, peakNir: top("n"), peakRed: top("r"), touching: { today: { nir: rd(top("n") * at("today", 0, "nir"), 0), red: rd(top("r") * at("today", 0, "red"), 0) }, pairs: { nir: rd(top("n") * at("pairs", 0, "nir"), 0), red: rd(top("r") * at("pairs", 0, "red"), 0) } }, at3p7: { today: { nir: rd(top("n") * at("today", 1, "nir"), 0), red: rd(top("r") * at("today", 1, "red"), 0) }, pairs: { nir: rd(top("n") * at("pairs", 1, "nir"), 0), red: rd(top("r") * at("pairs", 1, "red"), 0) } } }; });

/** Average loss of the one transistor that carries a pair with a single slice lit, for the protocols that fit; the warmest transistor counts. */
export const loneAverage = mine.filter((p) => now5.at25.includes(p.name)).map((p) => { const o = OPTS[1]!, one = (c: C, k: number) => Math.max(0, ...p.blocks.filter((x: any) => x.ch === c).map((x: any) => { const d = oneLed(o, c, x.mw, 0); return (d.mA / 1000) * (RAIL - d.v * k) * x.duty; })); return { name: p.name, nirW: rd(one("n", 3)), redW: rd(one("r", 6)), riseAt185CperW: rd(Math.max(one("n", 3), one("r", 6)) * 185, 0) }; });

// ── 5. sensor shares ─────────────────────────────────────────────────────────────────────────────────────────────────
/** Share of each slice in light that comes back from a white, dull skin to the middle of the module. Shares only: the size of the signal is not calculated. */
export const sensor = [3.7, 7.9].map((g) => { const f = (sites: P2[], mm: number) => { const v = FULL.map((s) => sum((FIELD as P2[]).map((q) => sum(sites.filter((w) => sliceOf(w) === s).map((w) => kern((q[0] - w[0]) ** 2 + (q[1] - w[1]) ** 2, zSource + g, mm))) * kern(q[0] ** 2 + q[1] ** 2, zSource + g, 1)))), t = sum(v); return v.map((x) => rd((100 * x) / t, 1)); }; return { gapMm: g, nirSharePct: f(PAT.pairs.n, m.n), redSharePct: f(PAT.pairs.r, m.r) }; });

// ── 6. one pair of slices: every command and every single fault ───────────────────────────────────────────────────────
/** P1 feeds slice A. P2 feeds the joint between A and B. TA takes the current out at the joint, TB after B. TA and TB share one sense resistor and one amplifier, so their sum is held.
 *  If both conduct they share the set current: the joint sits at about 12 V, enough to light B. A shorted TA or TB is not held by the amplifier. */
type S = { P1: boolean; P2: boolean; TA: boolean; TB: boolean };
const want = (a: boolean, b: boolean): S => ({ P1: a, P2: b && !a, TA: a && !b, TB: b });
function result(s: S, short = "") { const joint = s.P1 || s.P2, low = short === "TA", B = joint && s.TB && !low, A = s.P1 && !s.P2 && (s.TA || s.TB); return { A, B, shared: B && s.TA, free: joint && short !== "" }; }
export const faults = (() => { const rows: { command: string; fault: string; lit: string; verdict: string }[] = [], nm = (r: { A: boolean; B: boolean }) => (r.A && r.B ? "A and B" : r.A ? "A" : r.B ? "B" : "none"); for (const [a, b] of [[false, false], [true, false], [false, true], [true, true]] as const) { const w = want(a, b), ok = result(w); must(ok.A === a && ok.B === b && !ok.shared && !ok.free, "the pair lights what was asked"); for (const k of ["P1", "P2", "TA", "TB"] as const) for (const f of ["gate stuck on", "stuck off", ...(k[0] === "T" ? ["shorted"] : [])]) { const s = { ...w, [k]: f !== "stuck off" }; if (w[k] === s[k] && f !== "shorted") continue; const r = result(s, f === "shorted" ? k : ""), wrong = (r.A && !a) || (r.B && !b), less = (a && !r.A) || (b && !r.B); rows.push({ command: nm({ A: a, B: b }), fault: `${k} ${f}`, lit: nm(r), verdict: [r.free ? "current not held, the trip must open the feed" : "", wrong ? `a slice lights that should be dark${r.free ? "" : ", at the set level or less"}` : "", less ? "a slice is dark that should be lit" : "", r.shared && b ? "slice B is dim" : ""].filter(Boolean).join("; ") || "no effect" }); } } return rows; })();
must(faults.every((f) => f.command !== "B" || !/A/.test(f.lit)), "no single fault lights slice A while only B is asked");
must(faults.filter((f) => f.command === "none").every((f) => f.lit === "none"), "no single fault lights a pair that is commanded dark");

export const all = { AREA, LOWER: LOWER.map((i) => M34.sockets[i].id as number).sort((a, b) => a - b), plate: (PLATE as number[]).map((x) => rd(x)) };
