/**
 * Options for the heat gap of the one-shell helmet. CALCULATED, nothing measured. It changes no limit and no protocol.
 *   bun hardware/design/checks/heat-options/heat-options.ts            write heat-options.json and heat-options.svg
 *   bun hardware/design/checks/heat-options/heat-options.ts --check    write nothing, exit 1 if either differs
 *
 * SOLVER. The steady solver is ../thermal/thermal.ts itself, loaded as it stands: the plugin below only adds an export line, because that
 * file exports nothing. Its base case is asserted against thermal.json before anything else runs. The transient march is new; it uses the
 * same grid, elements and factor, and is asserted against the steady solver.
 * UNITS. thermal.ts states power as ELECTRICAL watts, of which it turns 65 % into heat. Everything here is in watts of HEAT.
 */
import { join } from "path";
import { readdirSync, readFileSync } from "fs";

const HERE = import.meta.dir, ROOT = join(HERE, "../../../..");
Bun.plugin({ name: "open-thermal", setup(b) { b.onLoad({ filter: /checks[\\/]thermal[\\/]thermal\.ts$/ }, async (a) => ({ loader: "ts", contents: (await Bun.file(a.path).text()) + "\nexport { IN, BASE, STD, ALL, S34, M34, helmet, shellOf34, factor, postStep, plateStep, pl, hOut };\n" })); } });
const T: any = await import(join(HERE, "../thermal/thermal.ts"));
const { IN, BASE, STD, ALL, M34, helmet, shellOf34, factor, postStep, plateStep, pl } = T;
const ref = await Bun.file(join(HERE, "../thermal/thermal.json")).json();
const rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: ArrayLike<number>) => { let s = 0; for (let i = 0; i < v.length; i++) s += v[i]!; return s; };
const must = (ok: boolean, what: string) => { if (!ok) throw new Error(`heat-options.ts: ${what}`); };
const LIMIT = IN.limit as number, MARGIN = ref.margin.used as number, HS = IN.heatShare as number, ROOMS = [25, 30];

// ── 1. what the protocols ask ────────────────────────────────────────────────────────────────────────────────────────
const TILE_CM2 = 10.61; // lit area of a tile, NP-HW-HEXTILE-001 §4.3
type Ch = "r" | "n" | "x"; // 660-670, 808-830, 1064 nm
/** Wall-plug efficiency at the emitter, and the share of the 24 V feed that reaches the emitters (the rest heats the tile's regulator). */
const EMITTERS: Record<string, { what: string; eta: Record<Ch, number>; feed: Record<Ch, number>; peak: Record<Ch, number> }> = {
  target: { what: "Design targets, NP-HW-HEXTILE-001 §4.3 and §8.1", eta: { r: 95 / 315, n: 95 / 240, x: 10 / 210 }, feed: { r: 23.1 / 24, n: 22.4 / 24, x: 23.8 / 24 }, peak: { r: 403, n: 403, x: 28 } },
  today: { what: "Best parts that fit the present 3.80 mm lattice: Cree JE2835AHR and Ushio SMT830, electronic-candidates.md", eta: { r: 94.3 / (95 * 2.05), n: 27 / (50 * 1.6), x: 10 / 210 }, feed: { r: 22.55 / 24, n: 22.4 / 24, x: 23.8 / 24 }, peak: { r: 403, n: 229, x: 28 } },
  best: { what: "Best figures recorded, needing a wider lattice: Luminus MP-2835-1100-DR and SST-10-IRD-810", eta: { r: 63 / (60 * 2.0), n: 220 / (150 * 2.82), x: 10 / 210 }, feed: { r: 22 / 24, n: 22.56 / 24, x: 23.8 / 24 }, peak: { r: 403, n: 403, x: 28 } },
};
interface Block { ch: Ch | null; mw: number; duty: number; zones: string[]; start: number; on: number; off: number; reps: number }
interface Proto { file: string; name: string; hz40: boolean; cw: boolean; minutes: number; blocks: Block[]; tiles: number[]; std: boolean; note: string }
const SHORT: Record<string, string> = { "01-gamma-focus": "Gamma Focus", "02-alpha-calm": "Alpha Calm", "03-deep-sleep": "Deep Sleep", "04-memory-boost": "Memory Boost", "05-anxiety-relief": "Anxiety Relief", "06-flow-state": "Flow State", "07-vascular-baseline": "Vascular Baseline", "08-adhd-focus": "ADHD Focus", "13-focus-prime": "Focus Prime", "14-gamma-theta-coupled": "Gamma + Theta", "15-full-t1-immersive": "Full T1 Immersive", "clinical-01-pbm-alzheimers-chun": "Alzheimer's, Chun", "clinical-01-pbm-alzheimers-wozniak": "Alzheimer's, Woźniak-Mitał", "clinical-02-pbm-mci": "Mild impairment, Papi", "clinical-03-pbm-alzheimers-1064": "Alzheimer's 1064 nm", "clinical-04-pbm-depression-cassano": "Depression, Cassano", "clinical-04-pbm-depression-schiffer": "Depression, Schiffer", "clinical-05-pbm-anxiety-maiello": "Anxiety, Maiello", "clinical-05-pbm-anxiety-wang": "Anxiety, Wang", "clinical-06-pbm-tbi": "Brain injury, Naeser", "clinical-07-pbm-autism": "Autism", "clinical-08-pbm-parkinsons": "Parkinson's" };
const zoneOf = (z: string[]): number[] => ALL.filter((i: number) => M34.sockets[i].zones.some((q: string) => z.includes(q))), secs = (s?: string) => (s ? parseFloat(s) * (/\dm/.test(s) ? 60 : 1) : 0);
function readProtocols(): Proto[] {
  const dir = join(ROOT, "protocols/predefined"), out: Proto[] = [];
  for (const f of readdirSync(dir).sort()) { const id = f.replace(".npps", ""), raw = readFileSync(join(dir, f), "utf8").replace(/#.*$/gm, ""); if (!/pbm_transcranial\s*\{/.test(raw) || !SHORT[id]) continue; const session = secs(/\n {4}duration:\s*(\S+)/.exec(raw)![1]);
    const blocks = [...raw.matchAll(/pbm_transcranial\s*\{([\s\S]*?)\n {4}\}/g)].map((m): Block => { const g = (k: string) => new RegExp(`\\b${k}:\\s*([^\\n]+)`).exec(m[1]!)?.[1]?.trim(), nm = parseFloat(g("wavelength")!.replace(/"/g, "")), ch: Ch | null = nm < 700 ? "r" : nm <= 830 ? "n" : nm === 1064 ? "x" : null, hz = parseFloat(g("frequency") ?? "0"), on = secs(g("interval_on")); return { ch, mw: parseFloat(g("irradiance")!), duty: hz === 0 ? 1 : parseFloat(g("duty_cycle") ?? "100") / 100, zones: [...g("zones")!.matchAll(/"([^"]+)"/g)].map((q) => q[1]!), start: secs(g("start")), on: on || session, off: on ? secs(g("interval_off")) : 0, reps: on ? parseFloat(g("repeat") ?? "1") : 1 }; });
    const tiles = [...new Set(blocks.flatMap((b) => zoneOf(b.zones)))].sort((a, b) => a - b), x = blocks.some((b) => b.ch === "x"), none = blocks.some((b) => b.ch === null); must(tiles.length > 0, `${id} names no tile`);
    out.push({ file: f, name: SHORT[id]!, hz40: /frequency:\s*40Hz/.test(raw), cw: blocks.some((b) => b.duty === 1), minutes: session / 60, blocks, tiles, std: tiles.every((t) => STD.includes(t)), note: x ? "The emitters give 28 mW/cm² at most; heat is at that" : none ? "No channel gives 850 nm; heat as if 830 nm" : "" }); }
  must(out.length === 22, `expected 22 fixed-zone light protocols, found ${out.length}`); return out;
}
/** Heat and light, W per tile while the block is on, for each tile of a protocol. `at` in seconds picks what is lit then; without it, blocks that never overlap (Schiffer) are taken one at a time. */
function ask(p: Proto, em = "target", o: { feedOff?: boolean; blocks?: Block[] } = {}) {
  const E = EMITTERS[em]!, phases = [...new Set((o.blocks ?? p.blocks).map((b) => b.start))].map((s) => { const heat = new Map<number, number>(), light = new Map<number, number>(), elec = new Map<number, number>(); let short = false; for (const b of (o.blocks ?? p.blocks).filter((q) => q.start === s)) { const c = b.ch ?? "n", mw = Math.min(b.mw, E.peak[c]), L = (mw * b.duty * TILE_CM2) / 1000, e = L / E.eta[c] / (o.feedOff ? 1 : E.feed[c]); if (b.mw > E.peak[c]) short = true; for (const t of zoneOf(b.zones)) { heat.set(t, (heat.get(t) ?? 0) + e - L); light.set(t, (light.get(t) ?? 0) + L); elec.set(t, (elec.get(t) ?? 0) + e); } } return { heat, light, elec, short }; });
  const top = phases.reduce((a, b) => (sum([...b.heat.values()]) > sum([...a.heat.values()]) ? b : a)), W = Math.max(...top.heat.values());
  return { ...top, tile: W, total: sum([...top.heat.values()]), totalElec: sum([...top.elec.values()]), lightTile: Math.max(...top.light.values()), tiles: [...top.heat.keys()] };
}

// ── 2. what the helmet can shed ──────────────────────────────────────────────────────────────────────────────────────
type H = any;
/** Heat in the busiest lit tile, W, that brings the hottest face to the limit, keeping the protocol's own pattern of heat between tiles. */
function allowed(h: H, pattern: Map<number, number>, room: number, lim = LIMIT) {
  const top = Math.max(...pattern.values()), w = (k: number) => h.c.tiles.map((t: number) => ((pattern.get(t) ?? 0) / top) * (k / HS)); let q = 0.8;
  for (let i = 0; i < 8; i++) { const c = h.hFor(w(q), room), a = h.temps(w(0), room, "face", c), b = h.temps(w(1), room, "face", c); q = Math.max(0, Math.min(...a.map((x: number, k: number) => (b[k] - x > 1e-9 ? (lim - x) / (b[k] - x) : 99)))); }
  return q;
}

// ── 3. forced air over the shell, under a thin outer cover ───────────────────────────────────────────────────────────
const AREA = sum(shellOf34(BASE).f.area) - IN.covered / 1e4; // m² that cools
/**
 * Air is drawn between the shell and a cover `gap` mm away, along a path of `path` m from the rim to a fan (or hose). Laminar duct flow heated on one side
 * (Nu 4.86 fully developed, entry length after Hausen, scaled by the same ratio), radiation from shell to cover, cover to room 7.5 W/m²K. Marched along the path.
 * `spread` 0.8 is an assumption: air never spreads evenly. Returns the coefficient that thermal.ts needs, referred to shell less room.
 */
function duct(lps: number, gap: number, o: { path?: number; spread?: number; area?: number } = {}) {
  const L = o.path ?? 0.2, area = o.area ?? AREA, wide = area / L, g = gap / 1000, v = lps / 1000 / (wide * g), nu = 1.6e-5, k = 0.0265, Dh = 2 * g, Re = (v * Dh) / nu, Gz = (Re * 0.71 * Dh) / L, Nu = (4.86 / 7.54) * (7.54 + (0.03 * Gz) / (1 + 0.016 * Gz ** (2 / 3))), hc = ((Nu * k) / Dh) * (o.spread ?? 0.8), hr = 5.0, ho = 7.5, mc = 1.16 * 1007 * (lps / 1000), n = 200; let air = 0, q = 0;
  for (let i = 0; i < n; i++) { const dA = area / n, cover = (hr + hc * air) / (hr + hc + ho), shell = hr * (1 - cover) + hc * (1 - air); q += shell * dA; air += ((hc * (1 - air) + hc * (cover - air)) * dA) / mc; }
  const dp = (96 / Re) * (L / Dh) * 0.5 * 1.16 * v * v + 2.5 * 0.5 * 1.16 * v * v; must(Re < 2300, "the duct formula needs laminar flow");
  return { lps, gap, h: q / area, hc, v, Re, dp, airRise: air };
}
/** Plain fins 8 mm high, 12 mm apart: 2.33 times the area for convection, taken at 80 % because the fins hinder each other. Radiation gains nothing. */
const FIN = (() => { const conv = 2.9, rad = 4.8; return (conv * (1 + (2 * 8) / 12) * 0.8 + rad) / (conv + rad); })();
/** Water loop: 2.5 m of 4/6 mm plastic tube laid on the shell's graphite, half its wall touching, and a radiator with a fan in the off-head unit. */
const LOOP = (() => { const len = 2.5, k = 0.2, wall = (2 * Math.log(6 / 4)) / (2 * Math.PI * k), film = 1 / (4 * 0.62 * Math.PI), radiator = 0.15; return { KperW: (wall + film) / len + radiator, h: 1 / ((wall + film) / len + radiator) / AREA }; })();

// ── 4. options ───────────────────────────────────────────────────────────────────────────────────────────────────────
const POST2 = { rPost: postStep(13, 1, 18).KperW, plate: pl(plateStep(13, 1.3, 0.4)) }; // last row of thermal.md §4
const FAN = duct(4, 5), HOSE = duct(2, 4), FRONT = duct(3, 5, { area: AREA * 0.6 }), STOPPED = 1 / (1 / (0.0265 / 0.005 + 5.0) + 1 / 7.5); // cover on, fan stopped: still air and radiation across 5 mm, then the cover to the room
/** A desk or stand fan off the head: 1.5 m/s of air past a 0.24 m ball (Whitaker's formula) plus radiation. */
const BREEZE = (() => { const Re = (1.5 * 0.24) / 1.6e-5; return ((2 + (0.4 * Re ** 0.5 + 0.06 * Re ** (2 / 3)) * 0.71 ** 0.4) * 0.0265) / 0.24 + 4.8; })();
const front = (d: { h: number }, back = 7.7) => ({ hFix: d.h, cover: { at: [-133, 0, 60], share: 0.4, r: 1 / back - 1 / d.h } }); // the rear 40 % keeps still air
interface Opt { id: string; name: string; over: Record<string, unknown>; em?: string; feedOff?: boolean; grams: number | null; shell?: number }
const OPTIONS: Opt[] = [
  { id: "base", name: "As designed", over: {}, grams: 0 },
  { id: "post", name: "Better post: 13 mm, 18 mm cap, tapered plate", over: POST2, grams: 20 },
  { id: "today", name: "Best emitters that fit now", over: {}, em: "today", grams: 0 },
  { id: "best", name: "Best emitters recorded, new lattice", over: {}, em: "best", grams: 0 },
  { id: "feed", name: "Regulator loss off the head", over: {}, feedOff: true, grams: 0 },
  { id: "fan", name: "Cover and fan on the shell, 4 L/s", over: { hFix: FAN.h }, grams: 110 },
  { id: "front", name: "Cover over the front 60 % and fan, 3 L/s", over: front(FRONT), grams: 75 },
  { id: "hose", name: "Cover, air drawn down a hose, 2 L/s", over: { hFix: HOSE.h }, grams: 120 },
  { id: "stopped", name: "The front cover with its fan stopped", over: front({ h: STOPPED }), grams: 75 },
  { id: "breeze", name: "Desk fan beside the user, 1.5 m/s, no cover", over: { hFix: BREEZE }, grams: 0 },
  { id: "loop", name: "Water loop to the off-head unit", over: { hFix: 7.7 + LOOP.h }, grams: 115 },
  { id: "chamber", name: "Vapour chamber over the shell", over: { K: 2.5 }, grams: 250 },
  { id: "fins", name: "Fins 8 mm high", over: { hk: FIN }, grams: 70 },
  { id: "larger", name: "Shell 10 mm larger all round", over: { t: IN.stack + 10, rPost: BASE.rPost + (10 * 1000) / IN.plateK / ((Math.PI * 11.5 ** 2) / 4) }, grams: 100 },
  { id: "ideal", name: "Shell held at room temperature (a bound, not a design)", over: { hFix: 2000 }, grams: null },
  { id: "fanBest", name: "Fan, better post, best emitters", over: { hFix: FAN.h, ...POST2 }, em: "best", grams: 130 },
  { id: "frontBest", name: "Front cover and fan, better post, best emitters", over: { ...front(FRONT), ...POST2 }, em: "best", grams: 95 },
  { id: "passiveBest", name: "Better post, best emitters, no fan", over: POST2, em: "best", grams: 20 },
  { id: "breezeBest", name: "Desk fan, better post, best emitters", over: { hFix: BREEZE, ...POST2 }, em: "best", grams: 20 },
  { id: "loopBest", name: "Water loop, better post, best emitters", over: { hFix: 7.7 + LOOP.h, ...POST2 }, em: "best", grams: 135 },
];
function assess(o: Opt, P: Proto[]) {
  const h20 = helmet({ ...BASE, ...o.over }), h34 = helmet({ ...BASE, ...o.over, tiles: ALL }), all20 = new Map<number, number>(STD.map((t: number) => [t, 1]));
  const rows = P.map((p) => { const a = ask(p, o.em, { feedOff: o.feedOff }), h = p.std ? h20 : h34, get = (r: number, l = LIMIT) => allowed(h, a.heat, r, l); return { name: p.name, askTile: a.tile, askTotal: a.total, short: a.short, a25: get(25), a30: get(30), m25: get(25, LIMIT - MARGIN), m30: get(30, LIMIT - MARGIN) }; });
  const count = (k: "a25" | "a30" | "m25" | "m30", std: boolean) => rows.filter((r, i) => P[i]!.std === std && !P[i]!.note && !r.short && r.askTile <= r[k]).map((r) => r.name), room = (r: number, l = LIMIT) => 20 * allowed(h20, all20, r, l);
  return { id: o.id, name: o.name, grams: o.grams, total20: { c20: room(20), c25: room(25), c30: room(30), c25m: room(25, LIMIT - MARGIN), c30m: room(30, LIMIT - MARGIN) }, passStd: { c25: count("a25", true), c30: count("a30", true), c25m: count("m25", true), c30m: count("m30", true) }, passFull: { c25: count("a25", false), c30: count("a30", false), c25m: count("m25", false), c30m: count("m30", false) }, rows };
}

// ── 5. time-limited sessions ─────────────────────────────────────────────────────────────────────────────────────────
/** Heat capacities, J/K. Tile: 9 g plastic and silicone at 1.4, 9.2 g aluminium at 0.9, 3.4 g boards at 1.0 J/gK (lighter.md, structure.md). Skin: 5 mm. Shell: structure.json masses. Frame, boards and cover are left out, which is the cautious side. */
const CAP = { tile: 24, skin: 0.005 * 1050 * 3600 * IN.tileArea, shell: 289 * 1.0 + 206 * 0.46 + 19 * 1.3 + 69 * 0.8 };
/** Rise of every fitted tile's face per watt of heat, stepping in time from the settled unlit helmet. `on(t, s)` gives each tile's heat as a share of the busiest. */
function march(tiles: number[], h: number, on: (tile: number, sec: number) => number, end: number, over: Record<string, unknown> = {}, dt = 5) {
  const c = { ...BASE, tiles, level: [16, 64], ...over }, s = shellOf34(c), n = s.f.area.length, at = sum(s.f.area), bare = IN.covered / 1e4 / at, gOpen = Math.max(0, s.faceM2 - 34 * IN.tileArea) / (IN.rBoardToFace + c.rFS + c.rSC + IN.rGap + IN.rWall) / sum(s.open), cs = CAP.shell / at;
  const solve = factor(s.f, c.K, s.f.area.map((a: number, i: number) => a * (cs / dt + (1 - bare) * h) + gOpen * s.open[i])), A = IN.tileArea, gp = 1 / (c.rPost + c.plate[0]), gg = A / (IN.rGap + IN.rWall), gb = 1 / ((IN.rBoardToFace + c.rFS + c.rSC) / A + 1 / gg), gs = A / (IN.rBoardToFace + c.rFS), gc = A / c.rSC, dot = (p: Float64Array, q: Float64Array) => { let v = 0; for (let i = 0; i < n; i++) v += p[i]! * q[i]!; return v; };
  let S: Float64Array = new Float64Array(n); const J = tiles.map(() => 0), K = tiles.map(() => 0), out: { min: number; face: number[] }[] = [];
  for (let k = 1; k * dt <= end + 1e-9; k++) { const load = s.f.area.map((a: number, i: number) => (a * cs * S[i]!) / dt) as Float64Array, add = (p: Float64Array, q: number) => { for (let i = 0; i < n; i++) load[i]! += p[i]! * q; }; const post: number[] = [];
    ALL.forEach((b: number) => { const t = tiles.indexOf(b), Tf = dot(s.foot[b], S); if (t < 0) { add(s.foot[b], -gb * Tf); return; } const Ti = dot(s.ins[b], S), q = on(b, k * dt - dt / 2), a11 = CAP.tile / dt + gp + gg + gs, a22 = CAP.skin / dt + gs + gc, r1 = (CAP.tile / dt) * J[t]! + gp * Ti + gg * Tf + q, r2 = (CAP.skin / dt) * K[t]!, det = a11 * a22 - gs * gs; J[t] = (r1 * a22 + gs * r2) / det; K[t] = (r2 * a11 + gs * r1) / det; post[t] = gp * (J[t]! - Ti); add(s.ins[b], post[t]!); add(s.foot[b], gg * (J[t]! - Tf)); });
    S = solve(load); out.push({ min: (k * dt) / 60, face: J.map((j, t) => j + post[t]! * (c.plate[1] - c.plate[0]) - ((j - K[t]!) * IN.rBoardToFace) / (IN.rBoardToFace + c.rFS)) }); }
  return out;
}
/** Heat share of the busiest tile at a moment of the session, from the file's own intervals. */
function schedule(p: Proto, a: ReturnType<typeof ask>) { const E = EMITTERS.target!; return (tile: number, sec: number) => { let q = 0; for (const b of p.blocks) { const t = sec - b.start; if (t < 0) continue; const c = b.on + b.off, i = Math.floor(t / c); if (i >= b.reps || t - i * c >= b.on || !zoneOf(b.zones).includes(tile)) continue; const ch = b.ch ?? "n", L = (Math.min(b.mw, E.peak[ch]) * b.duty * TILE_CM2) / 1000; q += L / E.eta[ch] / E.feed[ch] - L; } return q / a.tile; }; }
function sessions(P: Proto[], over: Record<string, unknown> = {}) {
  return P.map((p) => { const a = ask(p), tiles = p.std ? STD : ALL, H0 = helmet({ ...BASE, ...over, tiles }), steady = Object.fromEntries(ROOMS.map((r) => [r, allowed(H0, a.heat, r)])), h = H0.hFor(tiles.map((t: number) => ((a.heat.get(t) ?? 0) / a.tile) * (steady[25]! / HS)), 25), sch = schedule(p, a), memo = new Map<string, number>(), T2 = march(tiles, h, (t, s) => { const k = `${t},${s}`; if (!memo.has(k)) memo.set(k, sch(t, s)); return memo.get(k)!; }, p.minutes * 60, over);
    const res = Object.fromEntries(ROOMS.map((r) => { const idle: number[] = H0.temps(tiles.map(() => 0), r, "face", h), peak = idle.map((_, i) => Math.max(...T2.map((x) => x.face[i]!))), can = Math.min(...idle.map((t, i) => (peak[i]! > 1e-9 ? (LIMIT - t) / peak[i]! : 99))), hit = T2.find((x) => x.face.some((f, i) => idle[i]! + f * a.tile > LIMIT)); return [`c${r}`, { steady: steady[r]!, session: can, over: hit ? hit.min : null }]; })); return { name: p.name, minutes: p.minutes, ask: a.tile, ...(res as any) }; });
}
function checkMarch() { const lit = [3, 4, 5, 6], h = 8, on = (t: number) => (lit.includes(t) ? 1 : 0), end = march(STD, h, on, 6 * 3600, {}, 20).at(-1)!.face, H0 = helmet({ ...BASE, level: [16, 64], hFix: h }), w = (k: number) => STD.map((t: number) => (lit.includes(t) ? k / HS : 0)), a = H0.temps(w(0), 25, "face"), b = H0.temps(w(1), 25, "face"), err = Math.max(...end.map((e, i) => Math.abs(e - (b[i] - a[i])))), fine = march(STD, h, on, 1200, {}, 1).at(-1)!.face, used = march(STD, h, on, 1200, {}, 5).at(-1)!.face, step = Math.max(...fine.map((x, i) => Math.abs(x - used[i]!))); must(err < 0.02 && step < 0.1, `the time march misses: ${err}, ${step}`); return { settledAgainstSteadyKperW: rd(err, 4), stepOf5sAgainst1sKperW: rd(step, 4), risePerWatt: rd(Math.max(...end), 2) }; }

// ── 6. light in the skin ─────────────────────────────────────────────────────────────────────────────────────────────
/** Skin temperature if a share of the light turns to heat at its surface: thermal.ts's own crude model, fed this protocol's heat and light. */
function skin(p: Proto, o: Opt, room: number, share: number, rSC: number) { const a = ask(p, o.em), e = a.tile / HS, tiles = p.std ? STD : ALL, H0 = helmet({ ...BASE, ...o.over, tiles, rSC, skinLight: (share * a.lightTile) / (e * (1 - HS)) }); return Math.max(...H0.temps(tiles.map((t: number) => (a.heat.get(t) ?? 0) / HS), room, "skin")); }

function run() {
  const P = readProtocols(), B = helmet(BASE), w20 = 20 * HS * B.cap(STD, 25); must(Math.abs(w20 / HS - ref.standard20.wattsAll20.c25) < 0.06, "thermal.ts no longer gives its own published figure"); const r2 = (x: any): any => (typeof x === "number" ? rd(x, 2) : Array.isArray(x) ? x.map(r2) : x && typeof x === "object" ? Object.fromEntries(Object.entries(x).map(([k, v]) => [k, r2(v)])) : x);
  const res = OPTIONS.map((o) => assess(o, P)), base = res[0]!, by = (id: string) => res.find((r) => r.id === id)!;
  const table = P.map((p, i) => { const a = ask(p), b = base.rows[i]!; return { name: p.name, fits20: p.std, tiles: a.tiles.length, note: p.note, continuous: p.cw, hz40: p.hz40, minutes: p.minutes, lightAtFace: rd((1000 * a.lightTile) / TILE_CM2, 0), askTile: rd(a.tile), askTotal: rd(a.total, 1), askElectrical: rd(a.totalElec, 1), askTileToday: rd(ask(p, "today").tile), askTileBest: rd(ask(p, "best").tile), askTileFeedOff: rd(ask(p, "target", { feedOff: true }).tile), allowed25: rd(b.a25), allowed30: rd(b.a30), allowed25m: rd(b.m25), allowed30m: rd(b.m30), times25: rd(a.tile / b.a25, 1), times30: rd(a.tile / b.a30, 1), times30m: rd(a.tile / b.m30, 1), ideal25: rd(by("ideal").rows[i]!.a25) }; });
  // small zones at the trial's sites: tiles nearest F3, F4 (4, 6, 5, 7), F5 (8), F4 (5); socket numbers less one
  const small = ([["Depression, Cassano", [3, 5, 4, 6]], ["Anxiety, Maiello", [3, 5, 4, 6]], ["Mild impairment, Papi", [3, 5, 4, 6]], ["Depression, Schiffer", [3]], ["Anxiety, Wang", [7]]] as [string, number[]][]).map(([n, lit]) => { const p = P.find((q) => q.name === n)!, one = (id: string) => { const o = OPTIONS.find((q) => q.id === id)!, h = helmet({ ...BASE, ...o.over }), pat = new Map(lit.map((t) => [t, 1])); return { ask: ask(p, o.em).tile, a25: allowed(h, pat, 25), a30: allowed(h, pat, 30), m25: allowed(h, pat, 25, LIMIT - MARGIN), m30: allowed(h, pat, 30, LIMIT - MARGIN) }; }; return { name: n, sockets: lit.map((t) => t + 1), base: one("base"), passiveBest: one("passiveBest"), frontBest: one("frontBest"), fanBest: one("fanBest") }; });
  // dimmer or in turns, for the paths
  const PATHS = ["base", "passiveBest", "frontBest", "fanBest"], reduce = P.map((p, i) => { const a = ask(p); return { name: p.name, light: rd((1000 * a.lightTile) / TILE_CM2, 0), ...Object.fromEntries(PATHS.map((id) => { const r = by(id).rows[i]!, f = Math.min(1, r.a30 / r.askTile), fm = Math.min(1, r.m30 / r.askTile), L = (1000 * a.lightTile) / TILE_CM2, litS = p.blocks.filter((b) => zoneOf(b.zones).includes(p.tiles[0]!)).reduce((s, b) => Math.max(s, b.on * b.reps), 0); return [id, { keep: rd(f, 2), keepMargin: rd(fm, 2), mw: rd(f * L, 0), mwMargin: rd(fm * L, 0), dose: rd((f * L * litS) / 1000, 0), doseMargin: rd((fm * L * litS) / 1000, 0), turns: Math.ceil(r.askTile / r.a30 - 1e-9), minutes: Math.ceil(r.askTile / r.a30 - 1e-9) * p.minutes }]; })) }; });
  // store: shell held at 34 °C by a melting pack
  const pack = helmet({ ...BASE, hFix: 2000 }), packFull = helmet({ ...BASE, hFix: 2000, tiles: ALL }), store = P.map((p, i) => { const a = ask(p), can = allowed(p.std ? pack : packFull, a.heat, 34), left = Math.max(0, a.total - (base.rows[i]!.a30 / a.tile) * a.total); return { name: p.name, tileLimitAt34: rd(can), reaches: can >= a.tile, grams: rd(((left * p.minutes * 60) / 180) * 1.6, 0) }; });
  const flows = [1, 2, 3, 4, 6].flatMap((q) => [4, 5].map((g) => duct(q, g))).filter((d) => d.v < 4).map((d) => ({ litresPerSecond: d.lps, gapMm: d.gap, h: rd(d.h, 1), airSpeed: rd(d.v, 1), pressurePa: rd(d.dp, 1), ...(() => { const h = helmet({ ...BASE, hFix: d.h }), m = new Map<number, number>(STD.map((t: number) => [t, 1])); return { all20At25: rd(20 * allowed(h, m, 25), 1), all20At30: rd(20 * allowed(h, m, 30), 1) }; })() }));
  const light = P.map((p) => ({ name: p.name, base25: rd(skin(p, OPTIONS[0]!, 25, 0.35, 0.035), 1), best25: rd(skin(p, OPTIONS.find((o) => o.id === "frontBest")!, 25, 0.35, 0.035), 1), best25noLight: rd(skin(p, OPTIONS.find((o) => o.id === "frontBest")!, 25, 0, 0.035), 1) }));
  const local = Object.fromEntries(["base", "post", "chamber", "fan", "front", "loop", "fins", "larger"].map((id) => [id, rd(by(id).rows[P.findIndex((p) => p.name === "Parkinson's")]!.a30)]));
  return { _generator: "hardware/design/checks/heat-options/heat-options.ts", _status: "Calculated, not measured. Working file, not a controlled document. No limit and no protocol is changed.", units: "Watts are heat unless a name says electrical. thermal.md's 18.7 and 13.9 W are electrical.", checks: { all20Heat25: rd(w20, 1), all20Electrical25: rd(w20 / HS, 1), march: checkMarch() }, emitters: r2(Object.fromEntries(Object.entries(EMITTERS).map(([k, v]) => [k, { what: v.what, efficiency: v.eta, feedShare: v.feed, peakMwCm2: v.peak }]))), protocols: table, sessions: sessions(P).map((s) => r2(s)), sessionsHeatCapacityJperK: r2(CAP), air: { fan: r2(FAN), front: r2(FRONT), hose: r2(HOSE), coverOnFanStopped: r2(STOPPED), deskFan: r2(BREEZE), sweep: flows, loop: r2(LOOP), finFactor: rd(FIN) }, options: res.map((r) => ({ id: r.id, name: r.name, grams: r.grams, all20: Object.fromEntries(Object.entries(r.total20).map(([k, v]) => [k, rd(v, 1)])), passStd: r.passStd, passFull: r.passFull, askTile: Object.fromEntries(r.rows.map((x) => [x.name, rd(x.askTile)])), allowed25: Object.fromEntries(r.rows.map((x) => [x.name, rd(x.a25)])), allowed30: Object.fromEntries(r.rows.map((x) => [x.name, rd(x.a30)])) })), motorZone30: local, smallZones: r2(small), dimmerOrInTurns: reduce, store, skinIfLightHeatsIt: light };
}
export type Out = ReturnType<typeof run>;

// ── 7. chart ─────────────────────────────────────────────────────────────────────────────────────────────────────────
function draw(o: Out) {
  const s: string[] = [], X0 = 230, X1 = 1010, lo = Math.log(0.2), hi = Math.log(16), x = (v: number) => rd(X0 + ((Math.log(v) - lo) / (hi - lo)) * (X1 - X0), 1), t = (px: number, py: number, m: string, a = "") => s.push(`<text x="${px}" y="${py}" ${a}>${m}</text>`), opt = (id: string) => o.options.find((q) => q.id === id)!;
  const LIM = [["base", "As designed", "#257de0"], ["front", "Front cover and fan", "#f47230"], ["loop", "Water loop", "#00a888"]] as const, G = 'fill="#666"', rows = [...o.protocols].sort((a, b) => Number(b.fits20) - Number(a.fits20) || a.askTile - b.askTile);
  t(24, 34, "Most light protocols make far more heat than any practical cooling removes", 'font-size="20" font-weight="bold"'); t(24, 56, "Heat in the busiest tile, W, on a scale where each step doubles. 30 °C room, long session, 42 °C face, no margin. Calculated, not measured.", G);
  s.push(`<path d="M${X0} 84 H${X0 + 40}" stroke="#8a8a8a" stroke-width="2"/><circle cx="${X0 + 40}" cy="84" r="5" fill="#191919"/><circle cx="${X0}" cy="84" r="4.5" fill="#fff" stroke="#191919" stroke-width="2"/>`); t(X0 + 54, 88, "Asked: hollow, best emitters recorded; solid, design-target emitters"); LIM.forEach(([, n, c], i) => { s.push(`<rect x="${X0 + i * 190}" y="100" width="4" height="16" rx="1.5" fill="${c}"/>`); t(X0 + 12 + i * 190, 113, `Allowed: ${n.toLowerCase()}`); });
  let y = 158; const top = y - 22, line: number[] = []; let last: boolean | null = null; const body: (() => void)[] = [];
  for (const r of rows) { if (r.fits20 !== last) { if (last !== null) y += 30; const yy = y; body.push(() => t(24, yy, r.fits20 ? "Tiles all in the standard 20" : "Needs 16 to 34 tiles", 'font-weight="bold"')); y += 24; last = r.fits20; } const yy = y; line.push(yy); body.push(() => { t(X0 - 14, yy + 4, r.name, 'text-anchor="end"'); if (r.askTile > r.askTileBest) s.push(`<path d="M${x(r.askTileBest)} ${yy} H${x(r.askTile)}" stroke="#8a8a8a" stroke-width="2"/>`); s.push(`<circle cx="${x(r.askTile)}" cy="${yy}" r="5" fill="#191919" stroke="#fff" stroke-width="1.5"/>`); if (r.askTile > r.askTileBest) s.push(`<circle cx="${x(r.askTileBest)}" cy="${yy}" r="4.5" fill="#fff" stroke="#191919" stroke-width="2"/>`); LIM.forEach(([id, , c]) => s.push(`<rect x="${rd(x(opt(id).allowed30[r.name]!) - 2, 1)}" y="${yy - 8}" width="4" height="16" rx="1.5" fill="${c}"/>`)); }); y += 24; }
  const bot = y - 6; for (const v of [0.25, 0.5, 1, 2, 4, 8, 16]) { s.push(`<path d="M${x(v)} ${top} V${bot}" stroke="#e4e4e4"/>`); t(x(v), bot + 18, `${v}`, `text-anchor="middle" ${G}`); } body.forEach((f) => f()); t((X0 + X1) / 2, bot + 40, "Heat in the busiest lit tile, W", `text-anchor="middle" ${G}`);
  t(24, bot + 64, "A protocol passes when its circle is left of the coloured bar. Memory Boost and Alzheimer's 1064 nm are drawn at the 28 mW/cm² their emitters can give.", `${G} font-size="12"`); t(24, bot + 80, "No tile has the 850 nm that Autism asks for; it is drawn as if 830 nm would do.", `${G} font-size="12"`);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1050 ${bot + 96}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#191919"><rect width="1050" height="${bot + 96}" fill="#fff"/>${s.join("\n")}</svg>\n`;
}

if (import.meta.main) {
  const o = run(), js = JSON.stringify(o, null, 1) + "\n", sv = draw(o), J = join(HERE, "heat-options.json"), V = join(HERE, "heat-options.svg");
  if (process.argv.includes("--check")) { const ok = [(await Bun.file(J).text()) === js, (await Bun.file(V).text()) === sv]; console.log(ok[0] ? "heat-options.json reproduces" : "heat-options.json DIFFERS", ok[1] ? "chart reproduces" : "chart DIFFERS"); process.exit(ok.every(Boolean) ? 0 : 1); }
  await Bun.write(J, js); await Bun.write(V, sv);
}
