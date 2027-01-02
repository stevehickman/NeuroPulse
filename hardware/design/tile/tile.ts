/**
 * Light tile T1-A with efficient LEDs. CALCULATED, nothing measured. It changes no limit and no protocol.
 *   bun hardware/design/tile/tile.ts            write tile.json, tile-light-board.svg and tile-circuit.svg
 *   bun hardware/design/tile/tile.ts --check    write nothing, exit 1 if any differs
 *
 * HEAT. The allowed heat comes from ../checks/heat-options/heat-options.ts and, through it, ../checks/thermal/thermal.ts. Both are loaded
 * as they stand; the plugin only adds an export line. Watts are watts of HEAT unless a name says electrical.
 * LIGHT. Each LED is a point source with intensity cos^m. The window's refraction is left out of the evenness figures.
 * WINDOW. Light lost in the window is counted since 2026-12-26 (section 1b): the LEDs must give that much more, and what does not leave is heat.
 */
import { join } from "path";
const HERE = import.meta.dir;
Bun.plugin({ name: "open-heat-options", setup(b) { b.onLoad({ filter: /checks[\\/]heat-options[\\/]heat-options\.ts$/ }, async (a) => ({ loader: "ts", contents: (await Bun.file(a.path).text()) + "\nexport { ask, allowed, readProtocols, zoneOf, EMITTERS, LIMIT, MARGIN, T, TILE_CM2, front, FRONT };\n" })); } });
const H: any = await import(join(HERE, "../checks/heat-options/heat-options.ts"));
const { ask, allowed, readProtocols, zoneOf, EMITTERS, LIMIT, MARGIN, TILE_CM2, front, FRONT } = H, { BASE, ALL, helmet, postStep, plateStep, pl } = H.T;
/** Depths, clearances and post length are settled in ../structure; this file must agree with them. */
const ST = await Bun.file(join(HERE, "../structure/structure.json")).json(), SZ = ST.sizes, LEAF = ST.tileBody.squeezedLeafInsideFace as Record<string, number>, Z_LED: number = ST.tileBody.depths.lightSource;
const rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), mean = (v: number[]) => sum(v) / v.length;
const must = (ok: boolean, what: string) => { if (!ok) throw new Error(`tile.ts: ${what}`); };

// ── 1. LEDs in the design. Each figure's source is in tile.md §2 ─────────────────────────────────────────────────────
type Ch = "r" | "n";
/** 0 typical, 1 worst flux and voltage in the datasheet, 2 worst flux with the typical voltage. */
type Bin = 0 | 1 | 2;
interface Led { name: string; evidence: string; body: number; bodyMax: number; high: number; m: number; mW: [number, number, number]; iRef: number; vShift: [number, number, number]; V: [number, number][]; fluxPerAmp: [number, number][]; known: number; dV: number; hot: (tj: number) => number; warmNote: string }
const lerp = (P: [number, number][], x: number, f: (x: number) => number = (q) => q) => { if (x <= P[0]![0]) { const [a, b] = [P[0]!, P[1]!]; return f === Math.log ? a[1] + ((b[1] - a[1]) * (f(x) - f(a[0]))) / (f(b[0]) - f(a[0])) : a[1]; } for (let i = 1; i < P.length; i++) if (x <= P[i]![0]) { const a = P[i - 1]!, b = P[i]!; return a[1] + ((b[1] - a[1]) * (f(x) - f(a[0]))) / (f(b[0]) - f(a[0])); } return P[P.length - 1]![1]; };
/** SST-10-IRD-B130H-V810, Luminus PDS-003127 Rev 05, read. Page 4: 625 mW and 3.0 V (2.8 to 3.2) at 350 mA. Page 5, traced from the curves: change of voltage, and light over light at 350 mA. The curves start at 100 mA. */
const SST_DV: [number, number][] = [[100, -0.077], [150, -0.061], [200, -0.045], [350, 0], [500, 0.038], [1000, 0.174]], SST_LIGHT: [number, number][] = [[100, 0.288], [150, 0.4315], [200, 0.574], [350, 1], [500, 1.421], [1000, 2.795]], SST_WARM: [number, number][] = [[25, 1], [30, 0.992], [50, 0.9545], [70, 0.911], [80, 0.887], [90, 0.864], [110, 0.811]];
const LEDS: Record<string, Led> = {
  xpl: { name: "Cree XLamp XP-L Photo Red S Line", evidence: "read", body: 3.45, bodyMax: 3.58, high: 2.48, m: Math.log(0.5) / Math.log(Math.cos((62.5 * Math.PI) / 180)), mW: [1122, 1085 * 0.93, 1085 * 0.93], iRef: 700, vShift: [0, 0.28, 0.08], V: [[100, 1.764], [350, 1.843], [500, 1.877], [700, 1.92], [1050, 1.986]], fluxPerAmp: [[100, 0.987], [350, 1.0], [500, 0.998], [700, 1.0], [1000, 0.987]], known: 100, dV: -0.0009, hot: (t) => lerp([[25, 1], [55, 0.962], [85, 0.912], [105, 0.864], [125, 0.799]], t), warmNote: "curve read" },
  sst: { name: "Luminus SST-10-IRD-B130H-V810", evidence: "read", body: 3.45, bodyMax: 3.5, high: 1.98, m: Math.log(0.5) / Math.log(Math.cos((65 * Math.PI) / 180)), mW: [625, 565 * 0.94, 565 * 0.94], iRef: 350, vShift: [0, 0.2, 0], V: SST_DV.map(([i, d]) => [i, 3.0 + d] as [number, number]), fluxPerAmp: SST_LIGHT.map(([i, q]) => [i, (q * 350) / i] as [number, number]), known: 100, dV: -0.00194, hot: (t) => lerp(SST_WARM, t), warmNote: "curves read; voltage falls 1.94 mV/°C on the curve, 3 in the table, so the curve is used" },
  smbb: { name: "Ushio SMBB830D-1100", evidence: "read", body: 5.2, bodyMax: 5.4, high: 2.2, m: 0.85, mW: [250, 178, 178], iRef: 350, vShift: [0, 0.3, 0.3], V: [[100, 1.386], [150, 1.414], [200, 1.436], [350, 1.494]], fluxPerAmp: [[100, 0.971], [150, 0.98], [200, 0.985], [350, 1]], known: 100, dV: 0, hot: () => 1, warmNote: "none in the datasheet" },
};
/** One LED giving `mW` of light: current, voltage, efficiency. The current is raised until the warm LED gives the light. Below `known`, the lowest current with data, the efficiency is held, because nothing shows that it rises. */
function drive(L: Led, mW: number, tj: number, bin: Bin) { let i = 100; const w = L.mW[bin] * L.hot(tj); for (let k = 0; k < 40; k++) i = (mW / (w * lerp(L.fluxPerAmp, i))) * L.iRef; const at = (q: number) => lerp(L.V, q, Math.log) + L.vShift[bin] + L.dV * (tj - 25), top = (w * lerp(L.fluxPerAmp, L.known)) / (L.iRef * at(L.known)), v = at(i), eta = Math.min(mW / (i * v), i < L.known ? top : 1); return { mA: mW / (eta * v), v, cold: v - L.dV * (tj - 25), eta }; }

// ── 1b. the window. The dose is counted where the light leaves the tile, so the LEDs must make up what the window sends back ─────────────
/** Share of an LED's light (intensity cos^m) that passes a clear sheet of index n: Fresnel's equations, both polarisations, all bounces inside the sheet, no absorption. */
function clearSheet(n: number, m = LEDS.sst!.m) { let a = 0, b = 0; for (let i = 0; i < 900; i++) { const t = ((i + 0.5) / 900) * (Math.PI / 2), c = Math.cos(t), q = Math.sqrt(1 - (Math.sin(t) / n) ** 2), rs = ((c - n * q) / (c + n * q)) ** 2, rp = ((n * c - q) / (n * c + q)) ** 2, w = c ** m * Math.sin(t); a += w * ((1 - rs) / (1 + rs) + (1 - rp) / (1 + rp)) / 2; b += w; } return a / b; }
/** Index: acrylic 1.49 (Edmund Optics, search extract), polycarbonate 1.58 and clear silicone 1.41 (mechanical-candidates.md section 9). The material is not chosen, so the least kind is used. RECOVER is ASSUMED: half of what the window sends back leaves on a second pass, off the white board between the LEDs. */
const INDEX = { silicone: 1.41, acrylic: 1.49, polycarbonate: 1.58 }, RECOVER = 0.5, passed = clearSheet(INDEX.polycarbonate), WIN = { none: 1, typical: passed / (1 - (1 - passed) * RECOVER), worst: passed };

// ── 2. lattices and uniformity ───────────────────────────────────────────────────────────────────────────────────────
type P2 = [number, number];
const FLAT = 17.5, S3 = Math.sqrt(3) / 2; // half the lit field, NP-HW-HEXTILE-001 §4.3
const inHex = (p: P2, a: number) => [0, 60, 120].every((d) => Math.abs(p[1] * Math.cos((d * Math.PI) / 180) - p[0] * Math.sin((d * Math.PI) / 180)) <= a); // flats at the top and bottom
function lattice(rings: number, pitch: number): P2[] { const v: P2[] = []; for (let r = -rings; r <= rings; r++) for (let q = -rings; q <= rings; q++) if (Math.abs(q + r) <= rings) v.push([(q + r / 2) * pitch, r * S3 * pitch]); return v.sort((a, b) => Math.hypot(...a) - Math.hypot(...b) || a[1] - b[1] || a[0] - b[0]); }
const FIELD: P2[] = (() => { const v: P2[] = []; for (let x = -20; x <= 20; x += 1.25) for (let y = -17.5; y <= 17.5; y += 1.25) if (inHex([x, y], FLAT)) v.push([x, y]); return v; })();
const SPOT: P2[] = [[0, 0], ...[0, 60, 120, 180, 240, 300].flatMap((d) => [0.75, 1.45].map((r) => [r * Math.cos((d * Math.PI) / 180), r * Math.sin((d * Math.PI) / 180)] as P2))]; // 3.5 mm aperture
/** mW/cm² per mW from a source `z` mm away: intensity cos^m, so E = P (m+1)/(2 pi) cos^(m+3) / z². */
const kern = (d2: number, z: number, m: number) => (((m + 1) / (2 * Math.PI)) * Math.pow(z / Math.sqrt(z * z + d2), m + 3) * 100) / (z * z);
const overSpot = (p: P2, s: P2, z: number, m: number) => mean(SPOT.map((a) => kern((p[0] + a[0] - s[0]) ** 2 + (p[1] + a[1] - s[1]) ** 2, z, m)));
interface Plan { id: string; what: string; rings: number; pitch: number; nir: number; red: number; perNir: number; perRed: number; body: number; half: [number, number]; zFace: number }
const PLANS: Plan[] = [
  { id: "now", what: "Present: 91 sites, 2835 bodies", rings: 5, pitch: 3.8, nir: 45, red: 45, perNir: 15, perRed: 11, body: 3.5, half: [1.75, 1.4], zFace: 0.9 },
  { id: "chosen", what: "61 sites, near-infrared underdriven", rings: 4, pitch: 4.4, nir: 28, red: 24, perNir: 7, perRed: 12, body: 3.45, half: [1.725, 1.725], zFace: Z_LED },
  { id: "fourteen", what: "61 sites, 14 near-infrared", rings: 4, pitch: 4.4, nir: 14, red: 24, perNir: 7, perRed: 12, body: 3.45, half: [1.725, 1.725], zFace: Z_LED },
  { id: "large", what: "37 sites, fewer LEDs", rings: 3, pitch: 5.9, nir: 21, red: 12, perNir: 7, perRed: 12, body: 3.45, half: [1.725, 1.725], zFace: Z_LED },
];
/** Gaps from the tile's face to the skin: the bezel alone, the least, average and greatest of radial-stack.md §2. */
const GAPS = [1.0, 3.7, 7.9, 11.2];
/** Sites 1.. get "n0".."r1" string names or "-" (spare). Swaps lower the unevenness of each colour, and of each string at a quarter of the weight. */
function assign(p: Plan) {
  const S = lattice(p.rings, p.pitch), n = S.length, lab: string[] = ["PD"]; for (let i = 0; i < p.nir; i++) lab.push(`n${Math.floor(i / p.perNir)}`); for (let i = 0; i < p.red; i++) lab.push(`r${Math.floor(i / (p.red / Math.max(1, Math.round(p.red / p.perRed))))}`); while (lab.length < n) lab.push("-");
  const z = p.zFace + 3.0, pts = FIELD.filter((_, i) => i % 2 === 0), K = S.map((s) => Float64Array.from(pts, (q) => kern((q[0] - s[0]) ** 2 + (q[1] - s[1]) ** 2, z, 1))); let seed = 12345; const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
  for (let i = n - 1; i > 1; i--) { const j = 1 + Math.floor(rnd() * i); [lab[i], lab[j]] = [lab[j]!, lab[i]!]; }
  const names = [...new Set(lab)].filter((q) => /[nr]\d/.test(q)), F = new Map<string, Float64Array>(); for (const k of [...names, "n", "r"]) F.set(k, new Float64Array(pts.length)); lab.forEach((l, i) => { if (F.has(l)) for (const k of [l, l[0]!]) { const f = F.get(k)!; for (let q = 0; q < f.length; q++) f[q]! += K[i]![q]!; } });
  const uneven = (f: Float64Array) => { let a = 0, b = 0; for (const x of f) { a += x; b += x * x; } a /= f.length; return b / f.length / (a * a) - 1; }, cost = () => sum([...F].map(([k, f]) => (k.length === 1 ? 1 : 0.25 / names.filter((q) => q[0] === k[0]).length) * uneven(f)));
  const move = (l: string, i: number, s: number) => { if (F.has(l)) for (const k of [l, l[0]!]) { const f = F.get(k)!, g = K[i]!; for (let q = 0; q < f.length; q++) f[q]! += s * g[q]!; } };
  let c = cost(); const N = 9000; for (let t = 0; t < N; t++) { const i = 1 + Math.floor(rnd() * (n - 1)), j = 1 + Math.floor(rnd() * (n - 1)), a = lab[i]!, b = lab[j]!; if (a === b) continue; const swap = (x: string, y: string) => { move(x, i, -1); move(y, i, 1); move(y, j, -1); move(x, j, 1); }; swap(a, b); const d = cost(); if (d < c || rnd() < Math.exp((c - d) / (0.004 * (1 - t / N) ** 2 + 1e-9))) { c = d; lab[i] = b; lab[j] = a; } else swap(b, a); }
  return { S, lab };
}
/** `skip` leaves a string out. Figures are for the whole lit field; "inner" is the part 3.5 mm or more inside its edge. */
function field(sites: P2[], z: number, m: number) {
  const mW = (1000 * TILE_CM2) / 1000 / sites.length * 1; // so that total light / lit area = 1 mW/cm²
  const E = FIELD.map((p) => ({ in: inHex(p, FLAT - 3.5), e: sum(sites.map((s) => overSpot(p, s, z, m))) * mW })), all = E.map((q) => q.e), inn = E.filter((q) => q.in).map((q) => q.e), avg = mean(all);
  return { meanOfNominal: rd(avg), maxOfNominal: rd(Math.max(...all)), innerMinToMax: rd(Math.min(...inn) / Math.max(...inn)), edgeMinToMean: rd(Math.min(...all) / avg) };
}
const reach = (p: Plan) => p.rings * S3 * p.pitch + p.half[1];

// ── 3. strings ───────────────────────────────────────────────────────────────────────────────────────────────────────
const RAIL = 24, RAIL_LOW = 24 * 0.95, DROP = 0.3; // V. 5 % and 0.3 V are assumptions: OI-HEXTILE-18, -19
const PEAK = 400;
/** Bench-test limits on the product, percent. Rounded up from leastNirProductPct: 51.7 (Cassano) and 46.8 (Naeser), at 30 °C. */
const GO = 52, STOP = 47;
function strings(L: Led, dies: number, per: number, level: number, tj: number, bin: Bin, win = WIN.typical) { const n = dies / per, d = drive(L, (level * TILE_CM2) / dies / win, tj, bin); return { strings: n, mAPerString: d.mA, vLed: d.v, vString: d.v * per, vStringCold: d.cold * per, fits: d.cold * per <= RAIL_LOW - DROP, eta: d.eta, feed: (d.v * per) / RAIL }; }

// ── 4. heat of a protocol in the busiest tile ────────────────────────────────────────────────────────────────────────
interface Build { id: string; name: string; r: Led; n: Led; nr: number; nn: number; perR: number; perN: number; tj: number; bin: Bin; win: number }
const CH = PLANS[1]!;
/** Longest string whose cold voltage at the 400 mW/cm² peak still fits the low rail. */
function longest(L: Led, dies: number, most: number, bin: Bin, win: number) { for (let k = most; k > 0; k--) if (drive(L, (PEAK * TILE_CM2) / dies / win, 25, bin).cold * k <= RAIL_LOW - DROP) return k; return 0; }
const mk = (id: string, name: string, n: Led, nn: number, tj: number, bin: Bin, nom: number, win: number = WIN.typical): Build => { const r = LEDS.xpl!, perR = longest(r, CH.red, CH.perRed, bin, win), perN = longest(n, nn, nom, bin, win); return { id, name, r, n, nr: (CH.red / CH.perRed) * perR, nn: Math.round(nn / nom) * perN, perR, perN, tj, bin, win }; };
const NN = CH.nir, NP = CH.perNir;
const BUILDS: Build[] = [mk("typical", "Typical LEDs, junction 60 °C", LEDS.sst!, NN, 60, 0, NP), mk("warm", "Typical LEDs, junction 80 °C", LEDS.sst!, NN, 80, 0, NP), mk("worst", "Worst datasheet flux and voltage, 60 °C, worst window", LEDS.sst!, NN, 60, 1, NP, WIN.worst), mk("lowFlux", "Worst flux at typical voltage, 60 °C", LEDS.sst!, NN, 60, 2, NP), mk("worstHot", "Worst flux, voltage and window, 80 °C", LEDS.sst!, NN, 80, 1, NP, WIN.worst), mk("noLoss", "Typical LEDs, 60 °C, window loss left out (as before)", LEDS.sst!, NN, 60, 0, NP, WIN.none), mk("second", "Next best near-infrared LED, Ushio SMBB830D-1100", LEDS.smbb!, NN, 60, 0, 14), mk("secondWorst", "The same at its minimum flux", LEDS.smbb!, NN, 80, 1, 14)];
function tileHeat(b: Build, blocks: { ch: Ch; mw: number; duty: number }[]) { let q = 0, light = 0, el = 0; for (const k of blocks) { const L = b[k.ch], dies = k.ch === "r" ? b.nr : b.nn, per = k.ch === "r" ? b.perR : b.perN, s = strings(L, dies, per, k.mw, b.tj, b.bin, b.win), W = (k.mw * k.duty * TILE_CM2) / 1000, e = W / b.win / s.eta / s.feed; el += e; light += W; q += e - W; } return { q, light, el }; }
/** Time-averaged Σ Ē / (200 C_A). C_A as in CLAUDE.md §3 and NP-HW-HEXTILE-001. */
const CA = (nm: number) => (nm < 700 ? 1 : nm <= 1050 ? 10 ** (0.002 * (nm - 700)) : 5);
const NIR_NM: Record<string, number> = { "Alzheimer's, Woźniak-Mitał": 810, "Mild impairment, Papi": 810, "Depression, Cassano": 823, "Depression, Schiffer": 810, "Anxiety, Maiello": 830, "Anxiety, Wang": 820, "Brain injury, Naeser": 810, "Parkinson's": 810 };
const SMALL: Record<string, number[]> = { "Depression, Cassano": [3, 5, 4, 6], "Anxiety, Maiello": [3, 5, 4, 6], "Mild impairment, Papi": [3, 5, 4, 6], "Depression, Schiffer": [3], "Anxiety, Wang": [7] }; // heat-options.ts, socket numbers less one

function run() {
  // light board
  const plans = PLANS.map((p) => { const a = assign(p), of = (c: string) => a.S.filter((_, i) => a.lab[i]![0] === c && a.lab[i] !== "PD"), m = { n: p.id === "now" ? 1 : LEDS.sst!.m, r: p.id === "now" ? 1 : LEDS.xpl!.m }; return { p, a, row: { id: p.id, what: p.what, sites: a.S.length, pitchMm: p.pitch, nir: p.nir, red: p.red, outerSourceReachMm: rd(reach(p)), leafClearanceMm: rd((p.zFace < 1 ? LEAF["r0.4"]! : LEAF["r2.6"]!) - reach(p)), wallAt17p2: rd(SZ.skirtIn - reach(p)), boardEdgeBeyondLedMm: rd(SZ.boardEdge - reach(p)), rowGapAtNominalBodyMm: rd(p.pitch * S3 - p.half[1] * 2), uniformity: GAPS.map((g) => ({ gapMm: g, nir: field(of("n"), p.zFace + g, m.n), red: field(of("r"), p.zFace + g, m.r) })) } }; });
  const c = plans.find((x) => x.p.id === "chosen")!, oneOpen = ["n0", "n1", "n2", "n3", "r0", "r1"].map((s) => ({ string: s, left: rd(1 - 1 / (s[0] === "n" ? 4 : 2)), atGap3p7: field(c.a.S.filter((_, i) => c.a.lab[i]![0] === s[0] && c.a.lab[i] !== s && c.a.lab[i] !== "PD"), CH.zFace + 3.7, LEDS[s[0] === "n" ? "sst" : "xpl"]!.m).innerMinToMax }));
  must(c.a.lab.filter((l) => l[0] === "n").length === 28 && c.a.lab.filter((l) => l[0] === "r").length === 24 && c.a.lab[0] === "PD", "the chosen board has 28 + 24 LEDs"); must(Math.abs(reach(c.p) - SZ.ledReach) < 0.01 && Math.max(LEDS.xpl!.high, LEDS.sst!.high) === SZ.ledHigh, "LED reach and height agree with structure.json");
  // one corner of the board, at +x, is cut for the key; no LED may cross it
  must(Math.max(...c.a.S.map((s) => s[0] + c.p.half[0])) < SZ.keyBoard - 0.2, "the key corner clears the LEDs");
  // strings: every bin, at the peak
  const show = (s: ReturnType<typeof strings>) => ({ strings: s.strings, mAPerString: rd(s.mAPerString, 0), voltsPerLed: rd(s.vLed, 3), stringVoltsCold: rd(s.vStringCold, 1), fitsLowRail: s.fits, efficiency: rd(s.eta, 3), shareOfFeedReachingLeds: rd(s.feed, 3) });
  const levels = [400, 322.4, 121, 60, 36, 22], str = { nir: levels.map((l) => ({ level: l, ...show(strings(LEDS.sst!, NN, NP, l, 60, 0)) })), red: levels.map((l) => ({ level: l, ...show(strings(LEDS.xpl!, 24, 12, l, 60, 0)) })), nirFourteen: show(strings(LEDS.sst!, 14, 7, 400, 60, 0)), nirEightInSeries: show(strings(LEDS.sst!, 32, 8, 400, 60, 0)), nirHighBin7: show(strings(LEDS.sst!, 28, 7, 400, 60, 1)), redHighBin12: show(strings(LEDS.xpl!, 24, 12, 400, 60, 1)) };
  const eff = Object.entries(LEDS).map(([k, L]) => ({ id: k, name: L.name, evidence: L.evidence, warm: L.warmNote, at: [100, 150, 200, 350].map((i) => { const f = (tj: number, bin: Bin) => { const mW = L.mW[bin] * L.hot(tj) * (i / L.iRef) * lerp(L.fluxPerAmp, i), v = lerp(L.V, i, Math.log) + L.vShift[bin] + L.dV * (tj - 25); return mW / (i * v); }; return { mA: i, typ25: rd(f(25, 0), 3), typ60: rd(f(60, 0), 3), typ80: rd(f(80, 0), 3), worst60: rd(f(60, 1), 3), lowFlux60: rd(f(60, 2), 3), worst80: rd(f(80, 1), 3), lowFlux80: rd(f(80, 2), 3) }; }) }));
  // currents and regulator loss at both peaks together
  const b0 = BUILDS[0]!, sN = strings(b0.n, b0.nn, b0.perN, 400, 60, 0), sR = strings(b0.r, b0.nr, b0.perR, 400, 60, 0), amps = (sN.mAPerString * sN.strings + sR.mAPerString * sR.strings) / 1000;
  const reg = { feedAmpsBothPeaks: rd(amps), perContactOf3: rd(amps / 3), perContactOneLost: rd(amps / 2), regulatorWattsPerStringPeak: { nir: rd((sN.mAPerString / 1000) * (RAIL * 1.05 - sN.vString)), red: rd((sR.mAPerString / 1000) * (RAIL * 1.05 - sR.vString)) }, oneLedShorted: { nir: rd((sN.mAPerString / 1000) * (RAIL * 1.05 - (sN.vString * (NP - 1)) / NP)), red: rd((sR.mAPerString / 1000) * (RAIL * 1.05 - (sR.vString * 11) / 12)) } };
  // protocols
  const shorter = (16.45 - ST.post.chosen.length) / 0.167 / ((Math.PI * 13 * 13) / 4), POSTS = { asDesigned: {}, structurePost: { rPost: postStep(13, 1, 15).KperW - shorter, /* thermal.ts holds the old length */ plate: pl(plateStep(13, SZ.plateHub, SZ.plateRim)) }, frontFan: { ...front(FRONT), rPost: postStep(13, 1, 15).KperW - shorter, plate: pl(plateStep(13, SZ.plateHub, SZ.plateRim)) } }, P = readProtocols(), rooms = [25, 30];
  const hs = Object.fromEntries(Object.entries(POSTS).map(([k, o]) => [k, { h20: helmet({ ...BASE, ...o }), h34: helmet({ ...BASE, ...o, tiles: ALL }) }]));
  const rows = P.map((p: any) => {
    const phases = [...new Set(p.blocks.map((b: any) => b.start))].map((s) => p.blocks.filter((b: any) => b.start === s)), std = p.std, x = p.blocks.some((b: any) => b.ch === "x"), none = p.blocks.some((b: any) => b.ch === null);
    const askOf = (b: Build) => Math.max(...phases.map((bl) => { const m = new Map<number, number>(); for (const k of bl) for (const t of zoneOf(k.zones)) m.set(t, (m.get(t) ?? 0) + tileHeat(b, [{ ch: k.ch === "r" ? "r" : "n", mw: k.mw, duty: k.duty }]).q); return Math.max(...m.values()); }));
    const pat = ask(p, "target").heat as Map<number, number>, allow = Object.fromEntries(Object.entries(hs).map(([k, h]) => [k, Object.fromEntries(rooms.flatMap((r) => [[`a${r}`, allowed(std ? h.h20 : h.h34, pat, r)], [`m${r}`, allowed(std ? h.h20 : h.h34, pat, r, LIMIT - MARGIN)]]))]));
    const avg = Math.max(...phases.map((bl) => { const m = new Map<number, number>(); for (const k of bl) for (const t of zoneOf(k.zones)) m.set(t, (m.get(t) ?? 0) + (k.mw * k.duty) / (200 * CA(k.ch === "r" ? 660 : k.ch === "x" ? 1064 : k.ch === null ? 850 : NIR_NM[p.name] ?? 808))); return Math.max(...m.values()); }));
    const lit = SMALL[p.name], small = lit && Object.fromEntries(Object.entries(hs).map(([k, h]) => { const q = new Map(lit.map((t) => [t, 1])); return [k, Object.fromEntries(rooms.flatMap((r) => [[`a${r}`, allowed(h.h20, q, r)], [`m${r}`, allowed(h.h20, q, r, LIMIT - MARGIN)]]))]; }));
    return { name: p.name, file: p.file, tiles: p.tiles.length, skip: x ? "1064 nm, not a T1-A channel" : none ? "850 nm, no channel" : "", averageTermOf1: avg, ask: { designTarget: ask(p, "target").tile, ...Object.fromEntries(BUILDS.map((b) => [b.id, askOf(b)])) } as Record<string, number>, allow, small };
  });
  // the same loop with the design-target heat must give heat-options' own three passes
  const passes = (post: string, id: string, k: string, zones: "own" | "small") => rows.filter((r: any) => !r.skip && r.averageTermOf1 <= 1 && r.ask[id]! <= (zones === "small" && r.small ? r.small[post][k] : r.allow[post][k])).map((r: any) => r.name);
  must(passes("asDesigned", "designTarget", "a25", "own").length === 3 && passes("asDesigned", "designTarget", "a30", "own").length === 0, "heat-options.md passes 3 and 0 with the design targets");
  const counts = ["designTarget", ...BUILDS.map((b) => b.id)].flatMap((id) => ["asDesigned", "structurePost", "frontFan"].flatMap((post) => (["own", "small"] as const).map((zones) => ({ leds: id, post, zones, ...Object.fromEntries(["a25", "a30", "m25", "m30"].map((k) => [k, passes(post, id, k, zones)])) }))));
  const dim = rows.filter((r: any) => !r.skip).map((r: any) => ({ name: r.name, room25: rd(100 * Math.min(1, r.allow.structurePost.a25 / r.ask.typical), 0), room30: rd(100 * Math.min(1, r.allow.structurePost.a30 / r.ask.typical), 0) }));
  // least near-infrared efficiency for each near-infrared protocol, with the chosen strings
  const need = rows.filter((r: any) => !r.skip && r.averageTermOf1 <= 1 && P.find((p: any) => p.name === r.name).blocks.every((b: any) => b.ch === "n")).map((r: any) => { const b = P.find((p: any) => p.name === r.name).blocks[0], L = (b.mw * b.duty * TILE_CM2) / 1000, f = strings(LEDS.sst!, NN, NP, b.mw, 60, 0).feed, of = (a: number) => rd((100 * L) / (L + a) / f, 1); return { name: r.name, ownZones: { room25: of(r.allow.structurePost.a25), room30: of(r.allow.structurePost.a30) }, ...(r.small ? { smallZones: { room25: of(r.small.structurePost.a25), room30: of(r.small.structurePost.a30) } } : {}) }; });
  // the bench test decides on LED efficiency times window pass, because that product is what the heat depends on
  const at = (p: number) => need.filter((q: any) => q.ownZones.room30 <= p).map((q: any) => q.name), at25 = (p: number) => need.filter((q: any) => q.ownZones.room25 <= p).map((q: any) => q.name), e60 = (bin: Bin) => { const L = LEDS.sst!, v = lerp(L.V, 100, Math.log) + L.vShift[bin] + L.dV * 35; return (L.mW[bin] * L.hot(60) * (100 / L.iRef) * lerp(L.fluxPerAmp, 100)) / (100 * v); };
  const outcome = (p: number) => (p >= GO ? "go" : p >= STOP ? "part" : "stop"), cases = [["typical LEDs", 0], ["least light, typical volts", 2], ["least light, most volts", 1]].flatMap(([w, b]) => (["typical", "worst"] as const).map((k) => { const p = 100 * e60(b as Bin) * WIN[k]; return { leds: w, window: k, ledPct: rd(100 * e60(b as Bin), 1), windowPassPct: rd(100 * WIN[k], 1), productPct: rd(p, 1), outcome: outcome(p), fitAt30: at(p), fitAt25: at25(p) }; }));
  must(new Set(cases.map((c) => c.outcome)).size === 3, "all three outcomes of the bench test can happen with parts the maker may ship"); must(at(GO).length === 3 && at(STOP).length === 2 && at(STOP - 1).length < 2, "the go limit lets three near-infrared protocols fit at 30 °C and the stop limit two");
  const bench = { decidesOn: "LED efficiency at a 60 °C junction, 5 to 120 mA, times the share the window passes", goPct: GO, stopUnderPct: STOP, cases }, byLoss = [0, 5, 8, 10, 15].map((l) => ({ windowLossPct: l, leastLedPctAt30: Object.fromEntries(need.filter((q: any) => q.ownZones.room30 < 60).map((q: any) => [q.name, rd(q.ownZones.room30 / (1 - l / 100), 0)])) }));
  const pk = rows.find((r: any) => r.name === "Parkinson's")!, redNeed = [0.55, 0.52, 0.47].map((eN) => { const L = (201.5 * 0.25 * TILE_CM2) / 1000, fN = strings(LEDS.sst!, NN, NP, 201.5, 60, 0).feed, fR = strings(LEDS.xpl!, 24, 12, 201.5, 60, 0).feed, left = (pk.allow as any).structurePost.a30 - (L / eN / fN - L); return { withNirProductPct: 100 * eN, leastRedProductPct: rd((100 * L) / (L + left) / fR, 0) }; });
  const deep = (o: any): any => (typeof o === "number" ? rd(o, 3) : Array.isArray(o) ? o.map(deep) : o && typeof o === "object" ? Object.fromEntries(Object.entries(o).map(([k, v]) => [k, deep(v)])) : o);
  return { layout: c.a, json: { _generator: "hardware/design/tile/tile.ts", _status: "Calculated, not measured. Working file, not a controlled document. No limit and no protocol is changed.", units: "mm, V, mA, mW/cm²; watts are heat in the busiest tile unless a name says electrical", assumed: { railTolerancePct: 5, dropoutV: DROP, junctionC: [60, 80], ledSourceToFaceMm: Z_LED, windowIndex: INDEX.polycarbonate, shareOfReturnedLightRecovered: RECOVER }, window: { passPct: { typical: rd(100 * WIN.typical, 1), worst: rd(100 * WIN.worst, 1) }, clearSheetByMaterialPct: Object.fromEntries(Object.entries(INDEX).map(([k, n]) => [k, rd(100 * clearSheet(n), 1)])), straightThroughPct: Object.fromEntries(Object.entries(INDEX).map(([k, n]) => { const r = ((n - 1) / (n + 1)) ** 2; return [k, rd((100 * (1 - r)) / (1 + r), 1)]; })) }, efficiency: eff, boards: plans.map((x) => x.row), chosenSites: c.a.S.map((s, i) => ({ site: i, x: rd(s[0]), y: rd(s[1]), use: c.a.lab[i] })), strings: str, regulator: reg, oneStringOpen: oneOpen, builds: BUILDS.map((b) => ({ id: b.id, name: b.name, nirPerString: b.perN, redPerString: b.perR, nirLeds: b.nn, redLeds: b.nr })), protocols: deep(rows), passes: counts, shareOfAuthoredLightThatFitsPct: dim, leastNirProductPct: need, leastLedEfficiencyByWindowLoss: byLoss, leastRedProductPctParkinsons30: redNeed, benchTest: bench } };
}

// ── 5. drawings ──────────────────────────────────────────────────────────────────────────────────────────────────────
const COL = { n: "#7a3fb5", r: "#d9382c", ink: "#1d1d1d", grey: "#6a6a6a", line: "#c9c9c9" };
const svg = (w: number, h: number, body: string[]) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" font-family="Helvetica, Arial, sans-serif" font-size="14" fill="${COL.ink}"><rect width="${w}" height="${h}" fill="#fff"/>${body.join("\n")}</svg>\n`;
function drawBoard(a: ReturnType<typeof assign>) {
  const s: string[] = [], k = 15, cx = 375, cy = 385, X = (x: number) => rd(cx + x * k, 1), Y = (y: number) => rd(cy - y * k, 1), t = (x: number, y: number, m: string, e = "") => s.push(`<text x="${x}" y="${y}" ${e}>${m}</text>`), G = `fill="${COL.grey}"`;
  const hex = (f: number) => [30, 90, 150, 210, 270, 330].map((d) => [(f / S3) * Math.cos(((d + 30) * Math.PI) / 180), (f / S3) * Math.sin(((d + 30) * Math.PI) / 180)] as P2), path = (v: P2[]) => `M${v.map((q) => `${X(q[0])} ${Y(q[1])}`).join("L")}Z`;
  t(24, 34, "Light board: 28 near-infrared and 24 red LEDs on a 4.4 mm lattice", 'font-size="20" font-weight="bold"'); t(24, 56, "Seen from the head. To scale. Letters name the string: A to D near-infrared, E and F red.", G);
  const o = 20 / S3, w = (o - SZ.keyCut) * 2 * S3; s.push(`<path d="${path([[o / 2, 20], [-o / 2, 20], [-o, 0], [-o / 2, -20], [o / 2, -20], [SZ.keyCut, -w], [SZ.keyCut, w]])}" fill="#f4f4f4" stroke="${COL.line}"/>`, `<path d="M${X(SZ.keyCut)} ${Y(-w)}V${Y(w)}" stroke="#1d4f91" stroke-width="5"/>`);
  // board 37 across flats with a notch at each catch at top and bottom
  const e = 18.5, n = SZ.notchHalf, d = SZ.boardEdge;
  const c = e / S3, board: P2[] = [[c / 2, e], [n, e], [n, d], [-n, d], [-n, e], [-c / 2, e], [-c, 0], [-c / 2, -e], [-n, -e], [-n, -d], [n, -d], [n, -e], [c / 2, -e], [SZ.keyBoard, -(c - SZ.keyBoard) * 2 * S3], [SZ.keyBoard, (c - SZ.keyBoard) * 2 * S3]];
  s.push(`<path d="${path(board)}" fill="#fff" stroke="${COL.ink}" stroke-width="1.5"/>`, `<path d="${path(hex(17.5))}" fill="none" stroke="${COL.grey}" stroke-dasharray="5 4"/>`, `<circle cx="${cx}" cy="${cy}" r="${6.5 * k}" fill="none" stroke="${COL.grey}" stroke-dasharray="2 4"/>`);
  for (const d of [1, -1]) { const y0 = LEAF["r3.2"]!; s.push(`<rect x="${X(-6)}" y="${d > 0 ? Y(y0 + 0.65) : Y(-y0)}" width="${12 * k}" height="${rd(0.65 * k, 1)}" fill="#e8a33d"/>`, `<rect x="${X(-7.3)}" y="${d > 0 ? Y(SZ.wallOutFoot) : Y(-SZ.wallIn)}" width="${14.6 * k}" height="${rd((SZ.wallOutFoot - SZ.wallIn) * k, 1)}" fill="#b9cfe0"/>`); }
  const NM: Record<string, string> = { n0: "A", n1: "B", n2: "C", n3: "D", r0: "E", r1: "F" }; let spare = 0;
  a.S.forEach((p, i) => { const l = a.lab[i]!, w = 3.45 * k; if (l === "PD") { s.push(`<rect x="${X(p[0]) - 15}" y="${Y(p[1]) - 9.4}" width="30" height="18.8" fill="#2a7f62"/>`); t(X(p[0]), Y(p[1]) + 5, "PD", 'text-anchor="middle" fill="#fff" font-size="12"'); return; } if (l === "-") { spare++; const m = ["T1", "T2"][spare - 1] ?? ""; s.push(`<rect x="${rd(X(p[0]) - w / 2, 1)}" y="${rd(Y(p[1]) - w / 2, 1)}" width="${rd(w, 1)}" height="${rd(w, 1)}" fill="none" stroke="${COL.line}" stroke-dasharray="3 3"/>`); if (m) t(X(p[0]), Y(p[1]) + 5, m, 'text-anchor="middle"'); return; } s.push(`<rect x="${rd(X(p[0]) - w / 2, 1)}" y="${rd(Y(p[1]) - w / 2, 1)}" width="${rd(w, 1)}" height="${rd(w, 1)}" rx="3" fill="${COL[l[0] as Ch]}"/>`); t(X(p[0]), Y(p[1]) + 5, NM[l]!, 'text-anchor="middle" fill="#fff" font-weight="bold"'); });
  const L = 740; let y = 120; const key = (draw: string, a1: string, a2 = "") => { s.push(draw); t(L + 36, y + 5, a1); if (a2) t(L + 36, y + 23, a2, `${G} font-size="12"`); y += a2 ? 50 : 36; };
  key(`<rect x="${L}" y="${y - 11}" width="22" height="22" rx="3" fill="${COL.n}"/>`, "Near-infrared, 4 strings of 7", "810 nm. One string open leaves 75 % of the light"); key(`<rect x="${L}" y="${y - 11}" width="22" height="22" rx="3" fill="${COL.r}"/>`, "Red, 2 strings of 12", "650 to 670 nm. One string open leaves 50 %");
  key(`<rect x="${L - 2}" y="${y - 9}" width="26" height="17" fill="#2a7f62"/>`, "Dose photodiodes", "At the centre, as on the present board"); key(`<rect x="${L}" y="${y - 11}" width="22" height="22" fill="none" stroke="${COL.grey}" stroke-dasharray="3 3"/>`, "Eight free sites", "T1 temperature sensor. T2 the 70 °C cutoff sensor. Six spare");
  key(`<rect x="${L}" y="${y - 4}" width="22" height="8" fill="#e8a33d"/>`, "Catch leaf, squeezed, 12 mm wide", `${rd(LEAF["r2.6"]! - reach(CH))} mm from the outer LEDs. Blue: tile wall between`); key(`<path d="M${L} ${y} h22" stroke="${COL.ink}" stroke-width="1.5"/>`, "Board, 37 mm across flats", "34.7 mm at the two catches, over 14.9 mm"); key(`<path d="M${L} ${y} h22" stroke="${COL.grey}" stroke-dasharray="5 4"/>`, "Lit field, 10.61 cm²"); key(`<path d="M${L} ${y} h22" stroke="${COL.grey}" stroke-dasharray="2 4"/>`, "Heat post behind the plate, 13 mm across"); key(`<path d="M${L + 11} ${y - 11} v22" stroke="#1d4f91" stroke-width="5"/>`, "Key: the cut corner of the module", "The board ends 19.7 mm out here. Contacts: behind the top catch");
  s.push(`<path d="M${X(-5)} 700 H${X(5)} M${X(-5)} 695 v10 M${X(5)} 695 v10" stroke="${COL.ink}" fill="none"/>`); t(cx, 722, "10 mm", 'text-anchor="middle"');
  return svg(1140, 740, s);
}
function drawCircuit(j: any) {
  const s: string[] = [], t = (x: number, y: number, m: string, e = "") => s.push(`<text x="${x}" y="${y}" ${e}>${m}</text>`), G = `fill="${COL.grey}" font-size="12"`;
  const box = (x: number, y: number, w: number, h: number, a: string, b: string[] = [], c = "#f3f5f8", st = "#57657a") => { s.push(`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="6" fill="${c}" stroke="${st}" stroke-width="1.5"/>`); t(x + 12, y + 22, a, 'font-weight="bold"'); b.forEach((q, i) => t(x + 12, y + 41 + i * 16, q, `${G}`)); };
  const wire = (d: string, c = COL.ink, dash = "") => s.push(`<path d="${d}" fill="none" stroke="${c}" stroke-width="1.8" ${dash ? `stroke-dasharray="${dash}"` : ""} marker-end="url(#a)"/>`);
  s.push(`<defs><marker id="a" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0L8 4L0 8Z" fill="${COL.ink}"/></marker></defs>`);
  t(24, 34, "Tile circuit: one regulator per string, and a cutoff that no processor controls", 'font-size="20" font-weight="bold"'); t(24, 56, "Block diagram. Orange parts are new. Contact numbers are those of NP-HW-HEXTILE-001; the count stays at 20.", `fill="${COL.grey}"`);
  box(24, 90, 170, 74, "Contacts 1 to 6", ["24 V, three contacts", "Power ground, three"]); box(24, 250, 170, 90, "Contacts 7 to 12", ["3.3 V, ground, I2C", "SYNC, ALERT#"]); box(24, 470, 170, 74, "Contacts 13 to 16", ["Two photodiodes, NTC", "Analog ground"]); box(24, 600, 170, 74, "Contacts 17 to 20", ["17, 18, 20 unused here", "19 SEAT#, 1 kΩ to ground"]);
  box(620, 90, 400, 74, "Light board", ["Near-infrared, 4 strings of 7", "Red, 2 strings of 12"], "#f6f0fb", COL.n);
  box(620, 214, 400, 90, "Six current regulators", ["Op-amp, transistor and sense resistor for each string", "Current can never pass the fixed cap I_cap", `Peak loss, 25.2 V feed: ${j.regulator.regulatorWattsPerStringPeak.nir} W near-infrared, ${j.regulator.regulatorWattsPerStringPeak.red} W red, each `]);
  box(620, 354, 400, 58, "Two channel switches, Q1 and Q2", ["One for each colour, in series with its regulators"]);
  box(270, 250, 250, 122, "Tile processor U1", ["Sets the level of each colour", "Reads the six sense voltages:", "finds an open or shorted LED", "Identity and calibration memory"]);
  box(270, 90, 250, 74, "Fixed reference", ["Sets I_cap by resistors only", "No firmware can raise it"]);
  box(270, 420, 250, 74, "Averaging limiter U4", ["Caps the time average", "Circuit open: OI-HEXTILE-30"]);
  box(620, 462, 400, 90, "70 °C cutoff U5, own sensor", ["On the light board, over the plate, by the post", "Pulls down both the reference and the switch gates", "Second barrier if the NTC, its wire or U1 fails"], "#fff3e4", "#d9822b");
  box(620, 600, 400, 74, "Photodiodes and NTC", ["Straight to the controller board's amplifier", "Not through U1"], "#eef7f3", "#2a7f62");
  wire("M194 118 H232 V76 H820 V90"); t(560, 70, "24 V", G); wire("M820 164 V214"); wire("M820 304 V354"); wire("M1020 383 H1050 V188 H206 V146 H194", COL.ink); t(880, 182, "power ground", G);
  wire("M194 295 H270"); wire("M520 137 H575 V236 H620"); wire("M520 280 H620"); t(540, 273, "level", G); wire("M620 294 H560 V340 H520", COL.ink, "4 3"); t(568, 336, "sense", G);
  wire("M395 372 V420"); wire("M520 445 H590 V390 H620"); wire("M700 462 V412", "#d9822b"); wire("M900 462 V304", "#d9822b"); t(908, 340, "cutoff", 'fill="#b0621a" font-size="12"');
  wire("M620 637 H420 V515 H194", "#2a7f62"); wire("M620 530 H232 V322 H194", "#d9822b", "4 3"); t(428, 524, "cutoff also pulls ALERT# low", 'fill="#b0621a" font-size="12"');
  return svg(1080, 700, s);
}

if (import.meta.main) {
  const o = run(), out: [string, string][] = [["tile.json", JSON.stringify(o.json, null, 1) + "\n"], ["tile-light-board.svg", drawBoard(o.layout)], ["tile-circuit.svg", drawCircuit(o.json)]];
  if (process.argv.includes("--check")) { let ok = true; for (const [f, s] of out) { const same = (await Bun.file(join(HERE, f)).text().catch(() => "")) === s; console.log(`${f} ${same ? "reproduces" : "DIFFERS"}`); ok &&= same; } process.exit(ok ? 0 : 1); }
  for (const [f, s] of out) await Bun.write(join(HERE, f), s);
}
