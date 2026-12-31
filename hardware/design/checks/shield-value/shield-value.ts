/**
 * What the magnetic shield costs in heat, and what the EEG gains from each shield layer. Writes shield-value.json.
 *   bun hardware/design/checks/shield-value/shield-value.ts [--check]
 * CALCULATED, nothing measured. No layer, limit or protocol is changed. The heat solver is ../thermal/thermal.ts as it stands, loaded the way ../../helmet45/module/heat.ts loads it.
 */
import { join } from "path";
import { G, HEAT, rd } from "../../helmet45/module/geometry";
const HERE = import.meta.dir, D = join(HERE, "../.."), text = (p: string) => Bun.file(p).text(), swap = (t: string, a: string, b: string) => { if (t.split(a).length !== 2) throw new Error(`shield-value: "${a}" is not there once`); return t.replace(a, b); };
const p = Bun.spawnSync(["bun", join(D, "helmet45/module/heat.ts"), "layout"]), o = p.stdout.toString(), j = JSON.parse(o.slice(o.indexOf("{"))), MOD = JSON.parse(await text(join(D, "helmet45/module/module.json")));
(globalThis as any).__line = (x: number) => { const l = j.line; for (let i = 1; i < l.length; i++) if (x >= l[i][0] && x <= l[i - 1][0]) return l[i][1] + ((l[i - 1][1] - l[i][1]) * (x - l[i][0])) / (l[i - 1][0] - l[i][0] || 1); return x > l[0][0] ? l[0][1] : l.at(-1)[1]; };
Bun.plugin({ name: "shield-value", setup(b) {
  b.onLoad({ filter: /checks[\\/]thermal[\\/]thermal\.ts$/ }, async (a) => { let t = await text(a.path); t = swap(t, "tileArea: (Math.sqrt(3) / 2) * 0.04 ** 2", "tileArea: (Math.sqrt(3) / 2) * 0.045 ** 2"); t = swap(t, "plateArea: 1186,", `plateArea: ${HEAT.plate.mm2},`); t = swap(t, "const edge = (x: number, notch: boolean) => {", "const edge = (x: number, notch: boolean) => { return (globalThis as any).__line(x) as number;"); return { loader: "ts", contents: t + "\nexport { IN, BASE, STD, ALL, S34, M34, helmet, shellOf34, factor, plateStep, postStep, pl, hOut };\n" }; });
  b.onLoad({ filter: /checks[\\/]heat-options[\\/]heat-options\.ts$/ }, async (a) => ({ loader: "ts", contents: (await text(a.path)) + "\nexport { ask, readProtocols, zoneOf, LIMIT, T, BREEZE, FRONT, FAN, front, FIN };\n" }));
} });
const { ask, readProtocols, LIMIT, T, BREEZE, FRONT, FAN, front, FIN }: any = await import(join(D, "checks/heat-options/heat-options.ts")), { IN, BASE, STD, ALL, S34, M34, helmet, plateStep, pl } = T, put = (a: any[], v: any[]) => a.splice(0, a.length, ...v);
put(S34, j.sockets.map((s: any) => ({ p: [s.p[0], s.p[1], -s.p[2]], n: [s.n[0], s.n[1], -s.n[2]] }))); put(M34.sockets, j.sockets.map((s: any) => ({ zones: s.zones }))); put(ALL, j.sockets.map((_: any, i: number) => i)); put(STD, j.part);

// ── 1. heat ──────────────────────────────────────────────────────────────────────────────────────────────────────────
const circ = (d: number) => (Math.PI * d * d) / 4, slab = (mm: number, k: number, mm2: number) => mm / 1000 / k / (mm2 / 1e6); // K/W
const base = { ...BASE, t: j.stackMm, land: G.insert / 2, plate: pl(plateStep(G.post, G.plateHub, G.plateRim)), rPost: HEAT.withoutCrowding - HEAT.plate.KperW };
const MU = slab(0.2, 20, circ(G.cap)) + slab(0.3, 3, circ(G.insert)), FOIL = slab(0.05, 1.5, circ(G.cap)), KMU = 0.0002 * 20; // the same terms as geometry.ts heatPath; the metal's own share of heat carried sideways
const COIL_W = 0.3; // assumed, checks/lighter/lighter.md
// openings that a shell without mu-metal could have: chimney flow through the 5 mm space behind the modules
const vent = (cm2: number, rise = 5, height = 0.1) => 0.6 * Math.sqrt((2 * 9.81 * height * rise) / 303) * (cm2 / 2 / 1e4) * 1.16 * 1005 * rise, VENT_CM2 = 20;
const CASES: [string, any, number][] = [
  ["Today: every layer, coils on", base, COIL_W],
  ["Coils left out, mu-metal kept", base, 0],
  ["Mu-metal and coils left out, shell drawn in 0.5 mm", { ...base, t: base.t - 0.5, rPost: base.rPost - MU, K: base.K - KMU }, 0],
  ["Cloth and foil also left out", { ...base, t: base.t - 0.6, rPost: base.rPost - MU - FOIL, K: base.K - KMU }, 0],
  [`Mu-metal and coils left out, and ${VENT_CM2} cm² of openings added`, { ...base, t: base.t - 0.5, rPost: base.rPost - MU, K: base.K - KMU }, -vent(VENT_CM2)],
];
const ROOMS = [22.2, 24.4, 30], NAMES = ["Brain injury, Naeser", "Parkinson's", "Anxiety, Maiello", "Depression, Cassano", "Alzheimer's, Woźniak-Mitał"], all = readProtocols() as any[];
const heat = CASES.map(([name, c, extra]) => { const H = { part: helmet({ ...c, extra, tiles: STD }), full: helmet({ ...c, extra, tiles: ALL }) } as any;
  return { name, extraW: rd(extra, 2), faces: Object.fromEntries(NAMES.map((n) => { const q = all.find((x) => x.name === n), m = MOD.heat.protocols.find((x: any) => x.name === n), a = ask(q), top = Math.max(...a.heat.values()), h = H[q.std ? "part" : "full"]; return [n, ROOMS.map((r) => rd(Math.max(...h.temps(h.c.tiles.map((i: number) => (((a.heat.get(i) ?? 0) / top) * m.heatW) / IN.heatShare), r)), 2))]; })), wholeHelmetHeatW24: rd(H.full.cap(ALL, 24.4) * ALL.length * IN.heatShare, 2) }; });

// which protocols stay at or under the limit, all 19 light protocols, typical LEDs. Cooling options are those of ../heat-options/heat-options.ts
const plan = CASES[2]![1], COOL: [string, any, number][] = [["Today, shield and coils in", base, COIL_W], ["Planned: without them", plan, 0], ["Planned, desk fan beside the user", { ...plan, hFix: BREEZE }, 0], ["Planned, front cover and fan on the head, about 75 g", { ...plan, ...front(FRONT) }, 0], ["Planned, full cover and fan on the head, about 110 g", { ...plan, hFix: FAN.h }, 0]];
// air drawn through the space between the modules and the shell, which only a shell with openings allows. The outside keeps cooling as before, so a stopped fan does no harm.
// Usable gap 3 of 5.25 mm, path 0.2 m, 0.1 m² of shell inside, spread 0.6 because boards and posts are in the way (all J). Heat crosses the shell's foam first. The posts' own cooling in the stream is left out.
const channel = (lps: number) => { const gap = 0.003, L = 0.2, area = 0.1, v = lps / 1000 / ((area / L) * gap), Dh = 2 * gap, Re = (v * Dh) / 1.6e-5, h = 1 / (1 / ((4.86 * 0.0265 / Dh) * 0.6) + 0.001 / 0.035), c = 1.16 * 1007 * (lps / 1000), WperK = c * (1 - Math.exp((-h * area) / c)); if (Re > 2300) throw new Error("not laminar"); return { lps, speedMs: rd(v, 1), pressurePa: rd(((96 / Re) * (L / Dh) + 2.5) * 0.5 * 1.16 * v * v, 0), WperK: rd(WperK, 2), hk: 1 + WperK / (7.7 * 0.11) }; }, C1 = channel(1), C2 = channel(2), C4 = channel(4);
COOL.push(["Planned, 20 cm² of openings, no fan", plan, -vent(VENT_CM2)], ["Planned, ribs 8 mm high outside, about 70 g", { ...plan, hk: FIN }, 0], ["Planned, openings and 1 L/s drawn through", { ...plan, hk: C1.hk }, 0], ["Planned, openings and 2 L/s drawn through", { ...plan, hk: C2.hk }, 0], ["Planned, openings and 4 L/s drawn through", { ...plan, hk: C4.hk }, 0], ["Planned, 2 L/s drawn through and a desk fan", { ...plan, hFix: BREEZE + C2.WperK / 0.11 }, 0]);
const protocols = COOL.map(([name, c, extra]) => { const H = { part: helmet({ ...c, extra, tiles: STD }), full: helmet({ ...c, extra, tiles: ALL }) } as any, at = (r: number, w = "heatW") => MOD.heat.protocols.map((m: any) => { const q = all.find((x) => x.name === m.name), a = ask(q), top = Math.max(...a.heat.values()), h = H[q.std ? "part" : "full"]; return { name: m.name, face: rd(Math.max(...h.temps(h.c.tiles.map((i: number) => (((a.heat.get(i) ?? 0) / top) * m[w]) / IN.heatShare), r)), 1) }; }).sort((x: any, y: any) => x.face - y.face), sum = (r: number) => { const v = at(r), fit = v.filter((x: any) => x.face <= LIMIT); return { fits: fit.length, which: fit, nextHottest: v[fit.length] }; }; return { name, room24: sum(24.4), room30: sum(30), worstLedFits24: at(24.4, "heatWorstLedW").filter((x: any) => x.face <= LIMIT).length, worstLedFits30: at(30, "heatWorstLedW").filter((x: any) => x.face <= LIMIT).length, wholeHelmetHeatW24: rd(H.full.cap(ALL, 24.4) * ALL.length * IN.heatShare, 1) }; });

// ── 2. what reaches the EEG ──────────────────────────────────────────────────────────────────────────────────────────
const w = 2 * Math.PI * 60, LOOP = 10e-4, uV = (uT: number) => w * uT * 1e-6 * LOOP * 1e6 * 2 * Math.SQRT2; // microvolts peak to peak from an rms field, 10 cm² loop (np_bib_emf_001.md §4.3)
const LIMIT_UV = 5, NOISE_UV = 1; // SH2-DRC-16; ADS1299 data sheet, about 1 µV peak to peak at 70 Hz bandwidth
const magnetic = [["Typical home, WHO, 0.11 µT", 0.11], ["Poor spot at home, 1 µT", 1], ["Hair dryer at 30 cm, WHO upper value, 7 µT", 7], ["Test field of IEC 61000-4-8, 30 A/m, 37.7 µT", 37.7]].map(([what, b]: any) => ({ what, uVpp: rd(uV(b), 3), shareOfLimit: rd(uV(b) / LIMIT_UV, 3) }));
// electric: current into a bare lead, area L x 2 cm (J), through the contact's resistance
const elec = (E: number, ohm: number) => w * 8.854e-12 * E * 0.2 * 0.02 * ohm * 1e6 * 2 * Math.SQRT2, electric = [[10, 20e3], [10, 50e3], [100, 50e3]].map(([E, ohm]) => ({ fieldVperM: E, contactOhm: ohm, bareLeadNoShellUVpp: rd(elec(E!, ohm!), 2), with30dBUVpp: rd(elec(E!, ohm!) / 10 ** 1.5, 3) }));
// mu-metal bowl: closed ball, then what comes in at the open mouth
const R = 115, MUR = 20000, closed = 1 + (4 / 3) * MUR * (0.2 / (2 * R)), mouth = [0, 30, 60, 90].map((z) => ({ mmAboveRim: z, dBThroughMouthSideways: rd((20 * 1.841 * z) / R / Math.LN10, 0), dBThroughMouthUpward: rd((20 * 2.405 * z) / R / Math.LN10, 0) }));
// ── 3. ranges: p50 and p95 of my own estimates (J), drawn 200,000 times from a fixed seed. Not measurements ──────────
let seed = 45; const rnd = () => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }, gauss = () => Math.sqrt(-2 * Math.log(1 - rnd())) * Math.cos(2 * Math.PI * rnd()), Z95 = 1.645;
const by = (p50: number, p95: number) => p50 * Math.exp((Math.log(p95 / p50) / Z95) * gauss()), dB = (p50: number, sd: number) => 10 ** (-Math.max(0, p50 + sd * gauss()) / 20);
const INPUTS = { fieldUT: [0.1, 0.5], loopCm2: [10, 25], muMetalAndCoilsDb: [9, 4], fieldVperM: [5, 50], crowdingAtHead: [3, 8], contactOhm: [20e3, 60e3], leadGuardDb: [25, 6], shellAndClothDb: [20, 6], coilW: [0.3, 1], layersWorse: [1, 1.5] } as const, I = INPUTS;
const N = 200000, S: Record<string, number[]> = { magneticWithoutShield: [], magneticRemovedByMuMetalAndCoils: [], electricBareHead: [], electricRemovedByShellAndCloth: [], electricLeftWithShell: [], electricLeftUnguardedLeads: [], coolerWithoutMuMetalAndCoils: [] };
const one = (i: number) => heat[i]!.faces["Anxiety, Maiello"]![1]!, perCoilW = (one(0) - one(1)) / COIL_W, metal = one(1) - one(2);
for (let i = 0; i < N; i++) { const m = uV(by(...I.fieldUT)) * (by(...I.loopCm2) / 10), k = dB(...I.muMetalAndCoilsDb), e0 = elec(by(...I.fieldVperM) * by(...I.crowdingAtHead), by(...I.contactOhm)), g = dB(...I.leadGuardDb), c = dB(...I.shellAndClothDb), e = e0 * g;
  S.magneticWithoutShield!.push(m); S.magneticRemovedByMuMetalAndCoils!.push(m * (1 - k)); S.electricBareHead!.push(e); S.electricRemovedByShellAndCloth!.push(e * (1 - c)); S.electricLeftWithShell!.push(e * c); S.electricLeftUnguardedLeads!.push(e0 * c); S.coolerWithoutMuMetalAndCoils!.push(perCoilW * by(...I.coilW) + metal * by(...I.layersWorse)); }
const ranges = Object.fromEntries(Object.entries(S).map(([k, v]) => { v.sort((a, b) => a - b); return [k, { p50: rd(v[N / 2]!, 2), p95: rd(v[0.95 * N]!, 2), ...(k.startsWith("cooler") ? {} : { shareOver1uV: rd(v.filter((x) => x > NOISE_UV).length / N, 2), shareOver5uV: rd(v.filter((x) => x > LIMIT_UV).length / N, 2) }) }]; }));
const js = { _generator: "hardware/design/checks/shield-value/shield-value.ts", _status: "Calculated, not measured. Working draft, not a controlled document. No layer or limit is changed.", limitC: LIMIT, roomsC: ROOMS,
  heatPathKperW: { total: rd(HEAT.total), muMetalAndItsPlastic: rd(MU, 3), foilGlue: rd(FOIL, 3) }, assumed: { coilW: COIL_W, ventCm2: VENT_CM2, ventRiseC: 5, ventHeightM: 0.1, loopCm2: 10, leadMm: [200, 20], permeability: MUR }, heat, channels: [C1, C2, C4], protocols,
  eeg: { limitUVpp: LIMIT_UV, chipNoiseUVpp: NOISE_UV, fieldThatReachesTheLimitUT: rd(LIMIT_UV / uV(1), 1), magnetic, electric }, ranges: { _what: "microvolts peak to peak at 60 Hz before any filter; degrees C at Maiello's face", inputsP50P95orDbMeanSd: INPUTS, ...ranges }, muMetalBowl: { closedBallDb: rd(20 * Math.log10(closed), 0), mouth } };
const file = join(HERE, "shield-value.json"), t = JSON.stringify(js, null, 1) + "\n"; if (process.argv[2] === "--check") { const ok = (await Bun.file(file).exists()) && (await text(file)) === t; console.log(ok ? "shield-value.json reproduces" : "shield-value.json DIFFERS"); process.exit(ok ? 0 : 1); }
await Bun.write(file, t); console.log(t);
