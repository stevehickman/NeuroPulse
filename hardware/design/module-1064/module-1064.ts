/**
 * First layout of the 1064 nm light module (T1-C) in a 14 mm deep socket. CALCULATED, nothing measured. It changes no limit and no protocol.
 *   bun hardware/design/module-1064/module-1064.ts            write module-1064.json, height.svg and layout.svg
 *   bun hardware/design/module-1064/module-1064.ts --check    write nothing, exit 1 if any differs
 *
 * HEAT comes from ../checks/heat-options/heat-options.ts and, through it, ../checks/thermal/thermal.ts, loaded as they stand (the 14 mm shell).
 * LIGHT: each LED is a point source with intensity cos^m, as in ../tile/tile.ts. Refraction in the window is left out.
 * SLICES: six, each switched by itself (PROGRAM_PLAN.md §8, "Cover the brain, light only what faces it"). Current per string never depends on how many slices are lit.
 * PART FIGURES are search extracts. No datasheet could be opened. Figures marked judgement have no source.
 */
import { join } from "path";
const HERE = import.meta.dir;
Bun.plugin({ name: "open-heat-options", setup(b) { b.onLoad({ filter: /checks[\\/]heat-options[\\/]heat-options\.ts$/ }, async (a) => ({ loader: "ts", contents: (await Bun.file(a.path).text()) + "\nexport { allowed, readProtocols, march, LIMIT, MARGIN, T };\n" })); } });
const H: any = await import(join(HERE, "../checks/heat-options/heat-options.ts"));
const { allowed, readProtocols, march, LIMIT, MARGIN, T } = H, { IN, BASE, STD, ALL, helmet, postStep, plateStep, pl } = T;
const rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), mean = (v: number[]) => sum(v) / v.length;
const must = (ok: boolean, what: string) => { if (!ok) throw new Error(`module-1064.ts: ${what}`); };

// ── 1. sizes of the 14 mm module, structure.json at commit 6a8f15fa; the key from the present structure.json ──────────────────
const Z = { windowBack: 0.5, domeTops: 0.75, body: 14, back: 14.75, driver: [8.2, 9.0], ribs: 11, driverParts: 2.7, driverBoard: 0.8, contacts: 3.75, post: 13, postEnd: 13.7 + 4.93, skirtIn: 17.2, boardEdge: 17.35, notchHalf: 7.45, wallIn: 17.45, wallOut: 18.2, plateRadius: 16.5, keyBoard: 19.7, keyCut: 20.6, leaf: 18.35, ledBase: 0.64 };
const FREE = rd(Z.back - Z.domeTops - Z.driverParts - Z.driverBoard - Z.contacts); must(FREE === 6.75, "6.75 mm is left for source, optics, board and plate");
const HUB = 1.7, RIM = 0.4, BOARD = 0.4; // plate at the post: the thicker 16 mm choice for height; heat uses the 1.3 of the 14 mm drawing
type Row = { id: string; name: string; parts: [string, number, string][]; note: string };
const STACKS: Row[] = [
  { id: "chosen", name: "Chosen: 1060 nm LEDs beside the red and 810 nm LEDs", parts: [["Red LED, the tallest part", 2.48, "led"], ["Light board", BOARD, "board"], ["Heat plate at the post", HUB, "plate"]], note: "1060 nm LED 1.95 to 2.0 high" },
  { id: "tall", name: "The same with the tallest 1060 nm LED found and a metal board", parts: [["1060 nm LED with a 60° lens", 2.95, "led"], ["Metal-core board", 1.0, "board"], ["Heat plate at the post", HUB, "plate"]], note: "Everything unkind, still LEDs" },
  { id: "film", name: "Chosen, with a diffusing film added", parts: [["Film and its air", 0.75, "optics"], ["Red LED, the tallest part", 2.48, "led"], ["Light board", BOARD, "board"], ["Heat plate at the post", HUB, "plate"]], note: "Film 0.25 and air 0.5, judgement" },
  { id: "vcsel", name: "Laser chips under a 2 mm diffuser, no red LED", parts: [["Diffuser", 2.0, "optics"], ["Air to spread the beam", 1.0, "optics"], ["Laser chip package", 1.0, "led"], ["Metal-core board", 1.0, "board"], ["Heat plate at the post", HUB, "plate"]], note: "Package height is judgement" },
  { id: "vcselRed", name: "The same beside the red LED", parts: [["Diffuser", 2.0, "optics"], ["Air to spread the beam", 1.0, "optics"], ["Red LED", 2.48, "led"], ["Metal-core board", 1.0, "board"], ["Heat plate at the post", HUB, "plate"]], note: "The old worst case" },
];
const height = STACKS.map((s) => { const used = sum(s.parts.map((p) => p[1])); return { ...s, parts: s.parts.map(([part, mm]) => ({ part, mm })), usedMm: rd(used), spareMm: rd(FREE - used), moduleDepthNeededMm: rd(14 - FREE + used) }; });
const tallestLed = { flexBoard: rd(FREE - BOARD - HUB), metalBoard: rd(FREE - 1.0 - HUB) };

// ── 2. sources ───────────────────────────────────────────────────────────────────────────────────────────────────────
const AREA = 10.61, WIN = 0.9, WIN_WORST = 0.82, RAIL = 24, RAIL_LOW = 24 * 0.95 - 0.3; // tile.ts
const lerp = (P: [number, number][], x: number) => { for (let i = 1; i < P.length; i++) if (x <= P[i]![0] || i === P.length - 1) { const a = P[i - 1]!, b = P[i]!; return a[1] + ((b[1] - a[1]) * (x - a[0])) / (b[0] - a[0]); } return P[0]![1]; };
/** EPIGAP OSA OCI-460 ID1060, extract of the maker's preliminary sheet: 210, 545, 760 mW at 350, 1000, 1500 mA; 1.3 V typical and 1.8 at most at 350 mA; 1.5 V at 1000. */
const LED = { V: [[350, 1.3], [1000, 1.5]] as [number, number][], mW: [[350, 210], [1000, 545], [1500, 760]] as [number, number][] };
/** Warm figures are judgement: no curve was found. Worst: 15 % less light than typical as well, and the highest voltage the maker allows. */
const CASE = { typical: { light: 0.9, dV: -0.045, V: 0, win: WIN }, worst: { light: 0.85 * 0.8, dV: -0.045, V: 0.5, win: WIN_WORST } };
const efficiency = (mA: number, c: keyof typeof CASE | "cold") => { const k = c === "cold" ? { light: 1, dV: 0, V: 0 } : CASE[c], per = mA <= 350 ? 210 / 350 : lerp(LED.mW, mA) / mA; const flat = 210 / 350 / (1.3 + k.V + k.dV); return mA <= 350 ? flat * k.light : (per * k.light) / (lerp(LED.V, mA) + k.V + k.dV); };
/** One buck converter makes a low rail for all strings; each string has its own regulator on it. Both figures are judgement. */
const BUCK = 0.9, HEADROOM = 0.5, SLICES = 6, PER = { x: 5, n: 2, r: 3 };
interface Board { id: string; x: number; perX: number }
const PLAN: Board = { id: "threeColour", x: SLICES * PER.x, perX: PER.x }, LONG: Board = { id: "longStrings", x: 30, perX: 15 };
function drive(b: Board, level: number, c: "typical" | "worst") { const k = CASE[c], mW = (level * AREA) / k.win / b.x; let mA = 200; for (let i = 0; i < 40; i++) { const slope = mA <= 350 ? 210 / 350 : lerp(LED.mW, mA) / mA; mA = mW / (slope * k.light); } const vCold = lerp(LED.V, mA) + k.V, str = (vCold + k.dV) * b.perX, long = b.id === "longStrings", share = long ? str / RAIL : (BUCK * str) / (str + HEADROOM), eta = efficiency(mA, c), light = (level * AREA) / 1000, elec = light / k.win / eta / share; return { mWPerLed: mW, mA, voltsCold: vCold, stringVolts: str, railVolts: long ? RAIL : str + HEADROOM, efficiency: eta, shareReachingLeds: share, lowRailAmps: (mA * b.x) / b.perX / 1000, feedWatts: elec, heatW: elec - light, regulatorW: (mA / 1000) * (long ? RAIL - str : HEADROOM) }; }
const heatOf = (b: Board, level: number, c: "typical" | "worst") => drive(b, level, c).heatW, FEED = drive(PLAN, 100, "typical").shareReachingLeds;
interface Source { id: string; name: string; eta: number; pass: number; feed: number; basis: string }
const HOT = 0.9; // warm over cold where no figure exists, judgement
const OTHERS: Source[] = [
  { id: "documented", name: "Documented LED, EPITEX L1064-02AU", eta: 10 / 210, pass: WIN, feed: 23.8 / 24, basis: "NP-HW-HEXTILE-001 §4.3: 10 mW at 150 mA and 1.40 V" },
  { id: "flatLed", name: "Flat 1050 nm LED, Ushio SMBB1050GD-1100-05", eta: (750 / 1500) * HOT, pass: WIN, feed: FEED, basis: "750 mW at 1 A, 1.5 V" },
  { id: "secondLed", name: "Second 1060 to 1080 nm LED, Yingfeng HYR35E42N1060AB-D1", eta: (750 / 1400) * HOT, pass: WIN, feed: FEED, basis: "700 to 800 mW at 1 A, 1.2 to 1.6 V; middle of both" },
  { id: "vcselSmall", name: "Small laser chips, DE-RAY 30 mW", eta: 0.41 * HOT, pass: WIN * 0.9, feed: FEED, basis: "41 % in short pulses at 25 °C; diffuser passes 90 %, judgement" },
  { id: "vcselLarge", name: "Large laser chip in a 3535 package, 2 W at 4 A", eta: (2000 / (4000 * 1.8)) * HOT, pass: WIN * 0.9, feed: FEED, basis: "1.5 to 2.1 V, middle taken; diffuser as above" },
  { id: "vcselResearch", name: "Best research laser chip", eta: 0.55, pass: WIN * 0.9, feed: FEED, basis: "up to 55 % at 50 °C, one device; diffuser as above" },
];

// ── 3. light board ───────────────────────────────────────────────────────────────────────────────────────────────────
type P2 = [number, number];
const S3 = Math.sqrt(3) / 2, PITCH = 4.4, BODY = 3.5, zSource = Z.domeTops + 2.48 - Z.ledBase; // light sources are taken 0.64 above the board, as in tile.ts
const M = { x: Math.log(0.5) / Math.log(Math.cos((67.5 * Math.PI) / 180)), n: Math.log(0.5) / Math.log(Math.cos((65 * Math.PI) / 180)), r: Math.log(0.5) / Math.log(Math.cos((62.5 * Math.PI) / 180)) };
const SITES: P2[] = (() => { const v: P2[] = []; for (let r = -4; r <= 4; r++) for (let q = -4; q <= 4; q++) if (Math.abs(q + r) <= 4) v.push([(q + r / 2) * PITCH, r * S3 * PITCH]); return v.sort((a, b) => Math.hypot(...a) - Math.hypot(...b) || a[1] - b[1] || a[0] - b[0]); })();
const inHex = (p: P2, a: number) => [0, 60, 120].every((d) => Math.abs(p[1] * Math.cos((d * Math.PI) / 180) - p[0] * Math.sin((d * Math.PI) / 180)) <= a);
const FIELD: P2[] = (() => { const v: P2[] = []; for (let x = -20; x <= 20; x += 1.1) for (let y = -17.6; y <= 17.6; y += 1.1) if (inHex([x, y], 17.5)) v.push([x, y]); return v; })();
const SPOT: P2[] = [[0, 0], ...[0, 60, 120, 180, 240, 300].flatMap((d) => [0.75, 1.45].map((r) => [r * Math.cos((d * Math.PI) / 180), r * Math.sin((d * Math.PI) / 180)] as P2))]; // 3.5 mm circle
const kern = (d2: number, z: number, m: number) => (((m + 1) / (2 * Math.PI)) * Math.pow(z / Math.sqrt(z * z + d2), m + 3) * 100) / (z * z);
/** Slice of each site: 60° sectors of the lattice, one corner row in each. Ten sites a slice, and all six are the same pattern turned by 60°. */
const sliceOf = (p: P2) => (Math.hypot(...p) < 0.1 ? -1 : Math.floor(((((Math.atan2(p[1], p[0]) * 180) / Math.PI + 360.01) % 360) / 60)));
const turn = (p: P2, k: number): P2 => { const a = (k * Math.PI) / 3; return [p[0] * Math.cos(a) - p[1] * Math.sin(a), p[0] * Math.sin(a) + p[1] * Math.cos(a)]; };
/** Tries every way of giving the ten sites of a slice 5, 2 and 3 LEDs, and keeps the most even at 3.7 mm. The 1060 nm light counts double. */
function assign() {
  const base = SITES.filter((s) => sliceOf(s) === 0), z = zSource + 3.7, pts = FIELD.filter((q) => inHex(q, 14)), orb = base.map((s) => { const six = [0, 1, 2, 3, 4, 5].map((k) => turn(s, k)); return pts.map((q) => sum(six.map((w) => kern((q[0] - w[0]) ** 2 + (q[1] - w[1]) ** 2, z, 0.8)))); });
  must(base.length === 10, "ten sites a slice"); let best = { c: 1e9, use: [] as string[] };
  const uneven = (ix: number[]) => { let a = 0, b = 0; for (let q = 0; q < pts.length; q++) { let e = 0; for (const i of ix) e += orb[i]![q]!; a += e; b += e * e; } a /= pts.length; return b / pts.length / a / a - 1; };
  const go = (use: string[], left: { x: number; n: number; r: number }) => { if (use.length === 10) { const ix = (c: string) => use.flatMap((u, i) => (u === c ? [i] : [])), c = 2 * uneven(ix("x")) + uneven(ix("n")) + uneven(ix("r")); if (c < best.c - 1e-12) best = { c, use: [...use] }; return; } for (const c of ["x", "n", "r"] as const) if (left[c]) go([...use, c], { ...left, [c]: left[c] - 1 }); };
  go([], { ...PER }); return SITES.map((s) => { const k = sliceOf(s); if (k < 0) return "PD"; const b = turn(s, -k), i = base.findIndex((q) => Math.hypot(q[0] - b[0], q[1] - b[1]) < 0.1); return `${best.use[i]!}${k + 1}`; });
}
/** The straight edges between slices run 1.9 mm beside the corner lines, half-way between two rows of LEDs, so no LED is cut. */
const OFF = (PITCH * S3) / 2, inSlice = (p: P2, k: number, grow = 0) => { const q = turn(p, -k), a: P2 = turn(q, -1); return q[1] >= -OFF - grow && a[1] <= -OFF + grow && q[0] > -99; };
/** Lit slices only: average over the lit slices, share of the light that lands outside them on the skin plane, brightest spot. Current per LED is as with all six lit. */
function part(sites: P2[], slices: number[], gap: number, m: number) { const lit = sites.filter((s) => slices.includes(sliceOf(s))), z = zSource + gap, k = (1000 * AREA) / 1000 / sites.length, at = (p: P2) => k * sum(lit.map((s) => mean(SPOT.map((a) => kern((p[0] + a[0] - s[0]) ** 2 + (p[1] + a[1] - s[1]) ** 2, z, m))))); const E = FIELD.map((p) => ({ in: slices.some((q) => inSlice(p, q)), e: at(p) })), a = E.filter((q) => q.in).map((q) => q.e), o = E.filter((q) => !q.in).map((q) => q.e); return { slicesLit: slices.length, gapMm: gap, averageInLitSlicesOfRated: rd(mean(a)), averageInDarkSlicesOfRated: o.length ? rd(mean(o)) : 0, brightestSpotOfRated: rd(Math.max(...E.map((q) => q.e), ...lit.map(at))) }; }
const GAPS = [1.0, 3.7, 7.9, 11.2]; // face to skin: bezel touching, then the least, average and greatest of radial-stack.md §2
function field(sites: P2[], gap: number, m: number) { const z = zSource + gap, k = (1000 * AREA) / 1000 / sites.length, E = FIELD.map((p) => ({ in: inHex(p, 14), e: k * sum(sites.map((s) => mean(SPOT.map((a) => kern((p[0] + a[0] - s[0]) ** 2 + (p[1] + a[1] - s[1]) ** 2, z, m)))) ) })), inn = E.filter((q) => q.in).map((q) => q.e), under = Math.max(...sites.map((s0) => k * sum(sites.map((s) => mean(SPOT.map((a) => kern((s0[0] + a[0] - s[0]) ** 2 + (s0[1] + a[1] - s[1]) ** 2, z, m))))))), top = Math.max(under, ...E.map((q) => q.e)); return { gapMm: gap, averageOfRated: rd(mean(E.map((q) => q.e))), evennessPct: rd((100 * Math.min(...inn)) / Math.max(...inn), 0), brightestSpotOfRated: rd(top), ratedThatReaches400: rd(400 / top, 0) }; }
/** A narrow laser beam: one chip's light in the 3.5 mm circle, neighbours left out. */
function beam(name: string, mW: number, fullDeg: number, chips: number) { return { name, chips, ratedMwCm2: rd((mW * WIN * chips) / AREA, 0), spots: [1.0, 3.7].map((gap) => { const z = Z.domeTops + 1 + gap, r = z * Math.tan((fullDeg / 2) * (Math.PI / 180)), share = Math.min(1, (1.75 / r) ** 2); return { gapMm: gap, beamAcrossMm: rd(2 * r, 1), inThe3p5mmCircle: rd((mW * WIN * share) / (Math.PI * 0.175 ** 2), 0) }; }) }; }

// ── 4. heat ──────────────────────────────────────────────────────────────────────────────────────────────────────────
const OVER = { rPost: postStep(13, 1, 15).KperW - (16.45 - 13.7) / 0.167 / ((Math.PI * 13 * 13) / 4), plate: pl(plateStep(13, 1.3, 0.4)) };
const P = readProtocols(), MB = P.find((p: any) => p.name === "Memory Boost"), AD = P.find((p: any) => p.name === "Alzheimer's 1064 nm"); must(P.filter((p: any) => p.blocks.some((b: any) => b.ch === "x")).length === 2, "two shipped protocols use 1064 nm");
const CASES = [
  { id: "alz", name: "Alzheimer's 1064 nm, as written", level: AD.blocks[0].mw, on: AD.blocks[0].on, lit: AD.tiles as number[], fitted: ALL as number[] },
  { id: "memory", name: "Memory Boost, as written", level: MB.blocks[0].mw, on: MB.blocks[0].on, lit: MB.tiles as number[], fitted: STD as number[] },
  { id: "two", name: "Two modules, right forehead (not a shipped protocol)", level: 250, on: 480, lit: [4, 6], fitted: STD as number[] },
  { id: "one", name: "One module at F4 (not a shipped protocol)", level: 250, on: 480, lit: [4], fitted: STD as number[] },
];
const ROOMS = [25, 30] as const, HS = IN.heatShare as number;
const heatRoom = CASES.map((c) => {
  const h = helmet({ ...BASE, ...OVER, tiles: c.fitted }), pat = new Map(c.lit.map((t) => [t, 1])), steady = Object.fromEntries(ROOMS.map((r) => [r, { limit: allowed(h, pat, r), margin: allowed(h, pat, r, LIMIT - MARGIN) }])) as any;
  const w = (q: number) => c.fitted.map((t) => (c.lit.includes(t) ? q / HS : 0));
  const face = (q: number, r: number) => Math.max(...h.temps(w(q), r, "face", h.hFor(w(q), r)));
  const out = ROOMS.map((r) => { const hh = h.hFor(w(steady[r].limit), r), idle: number[] = h.temps(w(0), r, "face", hh), rise = march(c.fitted, hh, (t: number) => (c.lit.includes(t) ? 1 : 0), c.on, OVER).at(-1)!.face as number[]; const can = (lim: number) => Math.min(...idle.map((t, i) => (rise[i]! > 1e-6 ? (lim - t) / rise[i]! : 99))); const at = (q: number) => Math.max(...idle.map((t, i) => t + q * rise[i]!)); return { room: r, steadyW: steady[r].limit, steadyMarginW: steady[r].margin, sessionW: can(LIMIT), sessionMarginW: can(LIMIT - MARGIN), at, face: (q: number) => face(q, r) }; });
  return { c, out };
});
/** The aluminium plate heated only under n slices and cooled only at the post: hottest point per watt. Square grid, the same taper as thermal.ts. */
function plateRise(slices: number[]) {
  const h = 0.7, N = 29, id = (i: number, j: number) => (i + N) * (2 * N + 1) + j + N, size = (2 * N + 1) ** 2, a = Math.sqrt(IN.plateArea / (2 * Math.sqrt(3))), R = Math.sqrt(IN.plateArea / Math.PI), on = new Uint8Array(size), hot = new Uint8Array(size), t = new Float64Array(size), post = new Uint8Array(size); let n = 0;
  for (let i = -N; i <= N; i++) for (let j = -N; j <= N; j++) { const p: P2 = [i * h, j * h], q = id(i, j), d = Math.hypot(...p); if (!inHex(p, a)) continue; on[q] = 1; t[q] = 1.3 + (0.4 - 1.3) * Math.min(1, Math.max(0, (d - 6.5) / (R - 6.5))); if (d <= 6.5) post[q] = 1; if (slices.some((s) => inSlice(p, s))) { hot[q] = 1; n++; } }
  // the post is a uniform sink over its end, as in thermal.ts plateStep
  let np = 0; post.forEach((v) => (np += v)); const T1 = new Float64Array(size), k = IN.plateK / 1000, src = new Float64Array(size); for (let q = 0; q < size; q++) src[q] = (hot[q] ? 1 / n : 0) - (post[q] ? 1 / np : 0);
  for (let it = 0; it < 1500; it++) for (let i = -N; i <= N; i++) for (let j = -N; j <= N; j++) { const q = id(i, j); if (!on[q]) continue; let g = 0, f = src[q]!; for (const w of [i > -N ? id(i - 1, j) : -1, i < N ? id(i + 1, j) : -1, j > -N ? id(i, j - 1) : -1, j < N ? id(i, j + 1) : -1]) if (w >= 0 && on[w]) { const c = (k * (t[q]! + t[w]!)) / 2; g += c; f += c * T1[w]!; } T1[q] = T1[q]! + 1.9 * (f / g - T1[q]!); }
  let pm = 0, top = -1e9; for (let q = 0; q < size; q++) { if (post[q]) pm += T1[q]! / np; if (on[q]) top = Math.max(top, T1[q]!); } return top - pm;
}
const PLATE = [1, 2, 3, 4, 5, 6].map((n) => plateRise(Array.from({ length: n }, (_, i) => i)));
const heatOther = (s: Source, level: number) => { const L = (level * AREA) / 1000; return L / s.pass / s.eta / s.feed - L; };
/** Highest average, mW/cm², whose heat is q watts. */
const levelFor = (f: (l: number) => number, q: number) => { let a = 0, b = 2000; for (let i = 0; i < 50; i++) { const m = (a + b) / 2; if (f(m) > q) b = m; else a = m; } return a; };
const ALLSRC: { id: string; name: string; basis: string; f: (l: number) => number }[] = [
  { id: "ledTypical", name: "1060 nm LED, EPIGAP OCI-460, typical, warm", basis: "extract, with judged warm loss", f: (l) => heatOf(PLAN, Math.max(l, 1), "typical") * Math.min(l, 1) },
  { id: "ledWorst", name: "The same, worst light, voltage and window", basis: "maker's highest voltage; light loss is judgement", f: (l) => heatOf(PLAN, Math.max(l, 1), "worst") * Math.min(l, 1) },
  { id: "ledLong", name: "Typical, on strings of 15 with no slices", basis: "for comparison: the home module's present way of driving", f: (l) => heatOf(LONG, Math.max(l, 1), "typical") * Math.min(l, 1) },
  ...OTHERS.map((s) => ({ id: s.id, name: s.name, basis: s.basis, f: (l: number) => heatOther(s, l) })),
];

function run() {
  const lab = assign(), of = (c: string) => SITES.filter((_, i) => lab[i]![0] === c && lab[i] !== "PD");
  must(of("x").length === 30 && of("n").length === 12 && of("r").length === 18, "30 + 12 + 18 LEDs"); for (let k = 0; k < 6; k++) must(SITES.every((s) => sliceOf(s) < 0 || (sliceOf(s) === k) === inSlice(s, k)), "the straight slice edges pass between the LEDs");
  const reach = 4 * S3 * PITCH + BODY / 2, keyReach = Math.max(...SITES.map((s) => s[0])) + BODY / 2;
  const fit = { sites: SITES.length, pitchMm: PITCH, bodyMm: BODY, rowGapMm: rd(PITCH * S3 - BODY), outerReachMm: rd(reach), boardLeftAtCatchMm: rd(Z.boardEdge - reach), toSqueezedLeafMm: rd(Z.leaf - reach), boardLeftAtKeyMm: rd(Z.keyBoard - keyReach), roomAtCentreMm: { along: rd(2 * (PITCH - BODY / 2), 1), across: rd(2 * (PITCH * S3 - BODY / 2), 1) } };
  must(fit.boardLeftAtCatchMm > 0.3 && fit.boardLeftAtKeyMm > 0.3 && fit.rowGapMm > 0.2, "the LEDs fit beside the catches and the key");
  const light = GAPS.map((g) => ({ nm1060: field(of("x"), g, M.x), nm810: field(of("n"), g, M.n), red: field(of("r"), g, M.r) })), partly = [1, 2, 3, 4, 5, 6].flatMap((n) => [3.7, 7.9].map((g) => part(of("x"), Array.from({ length: n }, (_, i) => i), g, M.x)));
  const show = (d: any) => Object.fromEntries(Object.entries(d).map(([k, v]) => [k, rd(v as number, k === "mA" || k === "mWPerLed" ? 0 : 3)])), drives = [400, 250, 100, 28].map((l) => ({ level: l, typical: show(drive(PLAN, l, "typical")), worst: show(drive(PLAN, l, "worst")), longStrings: show(drive(LONG, l, "typical")) }));
  // partly lit: one module alone at F4, 8 min and left on. The plate's step for n slices replaces the one for a fully lit module
  const one = heatRoom[3]!.out, slices = [100, 250].flatMap((level) => [1, 2, 3, 4, 5, 6].map((n) => { const Q = (heatOf(PLAN, level, "typical") * n) / 6, extra = Q * Math.max(0, PLATE[n - 1]! - PLATE[5]!); return { level, slicesLit: n, heatW: rd(Q), plateExtraC: rd(extra, 1), rooms: one.map((o) => ({ room: o.room, after8min: rd(o.at(Q) + extra, 1), leftOn: rd(o.face(Q) + extra, 1) })) }; }));
  must(slices.every((q, i) => q.slicesLit === 1 || q.rooms[0]!.after8min > slices[i - 1]!.rooms[0]!.after8min), "a module with fewer slices lit is always cooler");
  const lim = heatRoom.map(({ c, out }) => ({ id: c.id, name: c.name, litModules: c.lit.length, fittedModules: c.fitted.length, minutes: c.on / 60, rooms: out.map((o) => ({ room: o.room, steadyW: rd(o.steadyW), steadyWithMarginW: rd(o.steadyMarginW), sessionW: rd(o.sessionW), sessionWithMarginW: rd(o.sessionMarginW) })) }));
  const verdict = heatRoom.map(({ c, out }) => ({ id: c.id, name: c.name, level: c.level, skinDose: rd((c.level * c.on) / 1000, 0), averageTermOf1: rd(c.level / 1000), sources: ALLSRC.map((s) => { const q = s.f(c.level); return { id: s.id, heatW: rd(q), totalHeatW: rd(q * c.lit.length, 0), rooms: out.map((o) => ({ room: o.room, steadyFace: q > 8 ? "over 100" : rd(o.face(q), 1), endOfSessionFace: o.at(q) > 100 ? "over 100" : rd(o.at(q), 1), runs: q <= o.sessionW, runsSteady: q <= o.steadyW })) }; }) }));
  const most = ALLSRC.map((s) => ({ id: s.id, name: s.name, basis: s.basis, watts: rd(s.f(100)), cases: heatRoom.map(({ c, out }) => ({ id: c.id, rooms: out.map((o) => ({ room: o.room, steady: rd(levelFor(s.f, o.steadyW), 0), steadyMargin: rd(levelFor(s.f, o.steadyMarginW), 0), session: rd(levelFor(s.f, o.sessionW), 0), sessionMargin: rd(levelFor(s.f, o.sessionMarginW), 0) })) })) }));
  // LED efficiency that each case would need at the level written, end of session, with this window and string
  const need = heatRoom.map(({ c, out }) => { const L = (c.level * AREA) / 1000, d = drive(PLAN, c.level, "typical"), share = d.shareReachingLeds; return { id: c.id, ledEfficiencyNeededPct: out.map((o) => ({ room: o.room, session: rd((100 * L) / (L + o.sessionW) / WIN / share, 0), steady: rd((100 * L) / (L + o.steadyW) / WIN / share, 0) })), feedWattsAllLit: rd(((L + heatOf(PLAN, c.level, "typical")) * c.lit.length), 0) }; });
  const lightAll = (AD.blocks[0].mw * AREA * AD.tiles.length) / 1000, wholeHead = { lightLeavingW: rd(lightAll, 1), feedWattsAtHeatLimit25: rd(lightAll + heatRoom[0]!.out[0]!.sessionW * AD.tiles.length, 0) };
  const beams = [beam("DE-RAY 30 mW chip, 21° beam, one at each of 60 sites", 30, 21, 60), beam("Large 3535 chip, 18° beam, 14 chips at 211 mW, 250 mW/cm² rated", 210.5, 18, 14)];
  // two checks against other files
  must(Math.abs(heatOther(OTHERS[0]!, 28) - (6.3 - 0.297)) < 0.8, "the documented LED makes about 6 W at 28 mW/cm2, as laser-module.md says"); must(Math.abs(heatRoom[3]!.out[0]!.steadyW - 2.1) < 0.15, "one module sheds about 2.1 W at 25 °C, as laser-module.md says");
  return { lab, json: { _generator: "hardware/design/module-1064/module-1064.ts", _status: "Calculated, not measured. Working file, not a controlled document. No limit and no protocol is changed. Part figures are search extracts.", freeHeightMm: FREE, height, tallestLedThatFitsMm: tallestLed, board: { fit, light, partlyLit: partly, sites: SITES.map((s, i) => ({ site: i, x: rd(s[0]), y: rd(s[1]), slice: sliceOf(s) + 1, use: lab[i] })) }, efficiency1060: { cold350mAPct: rd(100 * efficiency(350, "cold"), 1), cold1000mAPct: rd(100 * efficiency(1000, "cold"), 1), typicalWarmPct: rd(100 * efficiency(200, "typical"), 1), worstWarmPct: rd(100 * efficiency(200, "worst"), 1) }, drive: drives, partlyLit: { plateHottestPointKperW: PLATE.map((x) => rd(x)), rows: slices }, narrowBeams: beams, heatAllowed: lim, protocols: verdict, highestAverage: most, needed: need, wholeHead } };
}

// ── 5. drawings ──────────────────────────────────────────────────────────────────────────────────────────────────────
const COL: Record<string, string> = { x: "#1d4f91", n: "#7a3fb5", r: "#d9382c", ink: "#1d1d1d", grey: "#5f5f5f", line: "#c9c9c9", led: "#e39a3b", board: "#4f7f5b", plate: "#9aa5b1", optics: "#a9d3ee", fixed: "#e3e6ea", free: "#ffffff" };
const svg = (w: number, h: number, body: string[]) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}" font-family="Helvetica, Arial, sans-serif" font-size="14" fill="${COL.ink}"><rect width="${w}" height="${h}" fill="#fff"/>${body.join("\n")}</svg>\n`;
function drawHeight(lab: string[]) {
  const s: string[] = [], t = (x: number, y: number, m: string, e = "") => s.push(`<text x="${rd(x, 1)}" y="${rd(y, 1)}" ${e}>${m}</text>`), G = `fill="${COL.grey}"`, k = 22, cx = 480, y0 = 108, X = (x: number) => rd(cx + x * k, 1), Y = (d: number) => rd(y0 + d * k, 1);
  const box = (a: number, b: number, d0: number, d1: number, c: string, st = COL.ink) => s.push(`<rect x="${X(a)}" y="${Y(d0)}" width="${rd((b - a) * k, 1)}" height="${rd((d1 - d0) * k, 1)}" fill="${c}" stroke="${st}" stroke-width="0.8"/>`);
  t(24, 34, "1064 nm module in a 14 mm socket: cut through the middle, to scale", 'font-size="20" font-weight="bold"'); t(24, 56, "The head is at the top. Cut from flat to flat, through the contacts. Numbers are mm from the module's face.", G);
  box(-17.7, 17.7, 0, 0.5, "#d8eef8"); // window
  for (const q of [-1, 1]) { const a = q < 0 ? -18.3 : 17.5; box(a, a + 0.8, 0, 14, "#dfe6ec"); }
  const dome = (x: number, high: number, c: string) => { const f = Z.domeTops + 2.48, w = 1.75; box(x - w, x + w, f - 0.64, f, "#f2efe6"); s.push(`<path d="M${X(x - 1.45)} ${Y(f - 0.64)} Q${X(x - 1.45)} ${Y(f - high)} ${X(x)} ${Y(f - high)} Q${X(x + 1.45)} ${Y(f - high)} ${X(x + 1.45)} ${Y(f - 0.64)}Z" fill="${c}" stroke="${COL.ink}" stroke-width="0.8"/>`); };
  // rows 3.81 mm apart; every second one has a site in this plane, the others are the next site behind it. Seen here with the contacts to the right
  [-4, -3, -2, -1, 1, 2, 3, 4].forEach((row) => { const y = row * S3 * PITCH, i = SITES.reduce((a, q, j) => (Math.abs(q[1] - y) < 0.1 && Math.abs(q[0] - 0.01) < Math.abs(SITES[a]![0] - 0.01) + (Math.abs(SITES[a]![1] - y) < 0.1 ? 0 : 99) ? j : a), 0), c = lab[i]!; if (/^[xnr]\d/.test(c)) dome(y, c[0] === "r" ? 2.48 : 2.0, COL[c[0]!]!); }); box(-1.0, 1.0, 2.53, 3.23, "#2a7f62");
  box(-17.35, 17.35, 3.23, 3.63, COL.board!); s.push(`<path d="M${X(-16.5)} ${Y(3.63)}H${X(16.5)}V${Y(4.03)}L${X(6.5)} ${Y(5.33)}H${X(-6.5)}L${X(-16.5)} ${Y(4.03)}Z" fill="${COL.plate}" stroke="${COL.ink}" stroke-width="0.8"/>`);
  box(-17.3, 17.3, 8.2, 9.0, COL.board!); [[-15, 1.1, 2.4], [-11.4, 1.1, 2.4], [8.4, 1.1, 2.4], [12, 2.1, 4], [15.8, 0.6, 1]].forEach(([x, h, w]) => box(x! - w! / 2, x! + w! / 2, 8.2 - h!, 8.2, "#3a3a3a"));
  box(-17.5, 17.5, 13, 14, "#dfe6ec"); [8.6, 11.6, 13.6, 16.4].forEach((x) => box(x - 0.4, x + 0.4, 11, 13, "#dfe6ec")); [9.96, 12.5, 15.04].forEach((x) => box(x - 0.9, x + 0.9, 14, 14.25, "#d4a72c")); // ribs and pads, 2.54 mm apart
  box(-6.5, 6.5, 5.33, 17.2, COL.plate!); box(-7.5, 7.5, 15.0, 18.63, "#b7c0ca"); s.push(`<path d="M${X(-23)} ${Y(14.75)}H${X(-8.2)}M${X(8.2)} ${Y(14.75)}H${X(18.5)}" stroke="${COL.grey}" stroke-dasharray="6 4"/>`); t(X(-20.4), Y(14.75) + 18, "Frame floor, 14.75", G);
  const lead = (d: number, y: number, a: string, b = "", fx = 17.5) => { s.push(`<path d="M${X(fx)} ${Y(d)}L${X(20)} ${y - 4}H${X(20.6)}" fill="none" stroke="${COL.grey}" stroke-width="1"/>`); t(X(20.9), y, a, 'font-weight="bold"'); if (b) t(X(20.9), y + 17, b, `${G} font-size="13"`); };
  lead(0.25, 100, "Window, 0 to 0.5", "Air to 0.75"); lead(1.9, 146, "LEDs, 0.75 to 3.23", "The red one is the tallest, 2.48. The 1060 nm one is about 2.0", 16.9); lead(3.43, 192, "Light board, 3.23 to 3.63", "Heat plate behind it, 5.33 deep at the post"); lead(6.8, 252, "Driver parts, 2.1 high; room for 2.7", "Converter coil 2.1; 18 regulators; 6 slice switches", 13.5); lead(8.6, 304, "Driver board, 8.2 to 9.0", "It can move back about 1.8, to the post's spring collar", 17.3); lead(12, 366, "Contact ribs, back and pads", "11.0 to 14.75, the same as every module", 16.8); lead(16.8, 470, "Heat post, 13 across", "Its cap presses on the shell", 7.5);
  const L = 58; s.push(`<path d="M${L} ${Y(0.75)}V${Y(5.33)}M${L - 6} ${Y(0.75)}h12M${L - 6} ${Y(5.33)}h12" stroke="#b3261e" stroke-width="2" fill="none"/>`); t(L - 46, Y(2.6), "4.58", 'fill="#b3261e" font-weight="bold"'); t(L - 46, Y(2.6) + 17, "used", 'fill="#b3261e" font-size="13"');
  // bars
  const by = 585, bx = 470, bk = 58; t(24, by - 32, "Source, optics, board and plate: what each choice uses of the 6.75 mm", 'font-size="17" font-weight="bold"');
  height.forEach((h, i) => { const y = by + i * 50; t(24, y + 15, h.name, 'font-weight="bold" font-size="13"'); t(24, y + 32, h.note, `${G} font-size="12"`); let at = 0; STACKS[i]!.parts.forEach(([, mm, c]) => { s.push(`<rect x="${rd(bx + at * bk, 1)}" y="${y}" width="${rd(mm * bk, 1)}" height="30" fill="${COL[c]}" stroke="#fff"/>`); if (mm * bk > 34) t(bx + (at + mm / 2) * bk, y + 20, mm.toFixed(2).replace(/0$/, ""), 'text-anchor="middle" font-size="12"'); at += mm; }); const past = at > FREE; t(Math.max(bx + at * bk, past ? 0 : bx + FREE * bk) + 10, y + 20, past ? `${h.usedMm}: does not fit` : `${h.usedMm}: ${h.spareMm} spare`, `font-weight="bold" ${past ? 'fill="#b3261e"' : ""}`); });
  const yb = by + height.length * 50; s.push(`<path d="M${bx + FREE * bk} ${by - 12}V${yb - 4}" stroke="#b3261e" stroke-width="2" stroke-dasharray="6 4"/>`); t(bx + FREE * bk, yb + 14, "6.75, the room in a 14 mm module", 'text-anchor="middle" fill="#b3261e"');
  let kx = 24; for (const [c, m] of [["optics", "Diffuser, film, air"], ["led", "Tallest light source"], ["board", "Light board"], ["plate", "Heat plate"]] as const) { s.push(`<rect x="${kx}" y="${yb + 30}" width="16" height="16" fill="${COL[c]}"/>`); t(kx + 23, yb + 43, m); kx += 60 + m.length * 7.6; }
  return svg(1360, yb + 66, s);
}
function drawLayout(lab: string[]) {
  const s: string[] = [], k = 15, cx = 375, cy = 390, X = (x: number) => rd(cx + x * k, 1), Y = (y: number) => rd(cy - y * k, 1), t = (x: number, y: number, m: string, e = "") => s.push(`<text x="${rd(x, 1)}" y="${rd(y, 1)}" ${e}>${m}</text>`), G = `fill="${COL.grey}"`, path = (v: P2[]) => `M${v.map((q) => `${X(q[0])} ${Y(q[1])}`).join("L")}Z`;
  t(24, 34, "1064 nm module: six slices, each with 5 LEDs at 1060 nm, 2 at 810 nm and 3 red", 'font-size="20" font-weight="bold"'); t(24, 56, "Seen from the head. To scale. The number in each LED is its slice. Same LED pattern, outline and catches as the home light module.", G);
  const o = 20 / S3, w = (o - Z.keyCut) * 2 * S3, e = 18.5, n = Z.notchHalf, d = Z.boardEdge, c = e / S3; s.push(`<path d="${path([[o / 2, 20], [-o / 2, 20], [-o, 0], [-o / 2, -20], [o / 2, -20], [Z.keyCut, -w], [Z.keyCut, w]])}" fill="#f4f4f4" stroke="${COL.line}"/>`, `<path d="M${X(Z.keyCut)} ${Y(-w)}V${Y(w)}" stroke="#1d1d1d" stroke-width="5"/>`);
  const kh = (c - Z.keyBoard) * 2 * S3; s.push(`<path d="${path([[c / 2, e], [n, e], [n, d], [-n, d], [-n, e], [-c / 2, e], [-c, 0], [-c / 2, -e], [-n, -e], [-n, -d], [n, -d], [n, -e], [c / 2, -e], [Z.keyBoard, -kh], [Z.keyBoard, kh]])}" fill="#fff" stroke="${COL.ink}" stroke-width="1.5"/>`);
  // slices 1, 3, 5 shaded; straight edges between LED rows
  for (let q = 0; q < 6; q++) { const a = turn([PITCH / 4, -OFF], q), b2 = turn([18.6, -OFF], q); s.push(`<path d="M${X(a[0])} ${Y(a[1])}L${X(b2[0])} ${Y(b2[1])}" stroke="#111" stroke-width="2.5"/>`); }
  s.push(`<circle cx="${cx}" cy="${cy}" r="${6.5 * k}" fill="none" stroke="${COL.ink}" stroke-dasharray="2 4" stroke-width="1.5"/>`);
  for (const q of [1, -1]) s.push(`<rect x="${X(-6)}" y="${q > 0 ? Y(19.08) : Y(-18.43)}" width="${12 * k}" height="${rd(0.65 * k, 1)}" fill="#e8a33d"/>`, `<rect x="${X(-7.3)}" y="${q > 0 ? Y(Z.wallOut) : Y(-Z.wallIn)}" width="${14.6 * k}" height="${rd((Z.wallOut - Z.wallIn) * k, 1)}" fill="#b9cfe0"/>`);
  const b = BODY * k; SITES.forEach((p, i) => { const l = lab[i]!; if (l === "PD") { s.push(`<rect x="${X(-2.2)}" y="${Y(1.4)}" width="${2 * k}" height="${1.25 * k}" fill="#2a7f62"/>`, `<rect x="${X(-2.2)}" y="${Y(-0.15)}" width="${2 * k}" height="${1.25 * k}" fill="#2a7f62"/>`, `<rect x="${X(0.3)}" y="${Y(1.4)}" width="${1.6 * k}" height="${1.6 * k}" fill="#c46a16"/>`, `<rect x="${X(0.5)}" y="${Y(-0.6)}" width="${1 * k}" height="${0.5 * k}" fill="#c46a16"/>`); return; } s.push(`<rect x="${rd(X(p[0]) - b / 2, 1)}" y="${rd(Y(p[1]) - b / 2, 1)}" width="${rd(b, 1)}" height="${rd(b, 1)}" rx="3" fill="${COL[l[0]!]}"/>`); t(X(p[0]), Y(p[1]) + 5, l.slice(1), 'text-anchor="middle" fill="#fff" font-weight="bold"'); });
  const L = 740; let y = 118; const key = (draw: string, a: string, b2 = "") => { s.push(draw); t(L + 36, y + 5, a); if (b2) t(L + 36, y + 23, b2, `${G} font-size="12"`); y += b2 ? 50 : 36; }, sq = (f: string) => `<rect x="${L}" y="${y - 11}" width="22" height="22" rx="3" fill="${f}"/>`;
  key(sq(COL.x!), "1060 nm, 30", "One string of 5 in each slice"); key(sq(COL.n!), "810 nm, 12", "One string of 2 in each slice"); key(sq(COL.r!), "Red, 18", "One string of 3 in each slice");
  key(`<path d="M${L} ${y}h22" stroke="#111" stroke-width="2.5"/>`, "Slice edges, straight", "They pass between LED centres, 1.9 mm beside the corner lines"); key(`<rect x="${L}" y="${y - 8}" width="22" height="16" fill="#2a7f62"/>`, "Two light sensors at the middle", "All six slices look the same from here"); key(`<rect x="${L}" y="${y - 8}" width="22" height="16" fill="#c46a16"/>`, "Temperature sensor and 70 °C cutoff", "Sizes from tile.md; the exact places are not routed");
  key(`<rect x="${L}" y="${y - 4}" width="22" height="8" fill="#e8a33d"/>`, "Catch leaf, squeezed", "Blue: module wall. Contacts are behind the top catch"); key(`<path d="M${L} ${y}h22" stroke="${COL.ink}" stroke-width="1.5" stroke-dasharray="2 4"/>`, "Heat post behind the plate, 13 mm across"); key(`<path d="M${L + 11} ${y - 11}v22" stroke="${COL.ink}" stroke-width="5"/>`, "Key: the cut corner", "It fixes which slice is which in every socket");
  s.push(`<path d="M${X(-5)} 712H${X(5)}M${X(-5)} 707v10M${X(5)} 707v10" stroke="${COL.ink}" fill="none"/>`); t(cx, 734, "10 mm", 'text-anchor="middle"'); return svg(1140, 750, s);
}

const o = run(), out: [string, string][] = [["module-1064.json", JSON.stringify(o.json, null, 1) + "\n"], ["height.svg", drawHeight(o.lab)], ["layout.svg", drawLayout(o.lab)]];
if (process.argv.includes("--check")) { let ok = true; for (const [f, x] of out) { const same = (await Bun.file(join(HERE, f)).text().catch(() => "")) === x; console.log(`${f} ${same ? "reproduces" : "DIFFERS"}`); ok &&= same; } process.exit(ok ? 0 : 1); }
for (const [f, x] of out) await Bun.write(join(HERE, f), x);
