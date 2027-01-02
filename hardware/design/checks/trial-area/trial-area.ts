// Heat when a protocol lights only the area its trial lit. Calculated, not measured. Changes no protocol and no limit.
//   bun trial-area.ts [--check]
// The helmet model is that of ../shield-value/shield-value.ts, cut before its own result tables so that it loads fast.
import { join } from "path";
const HERE = import.meta.dir, rd = (x: number, n = 1) => Math.round(x * 10 ** n) / 10 ** n;
Bun.plugin({ name: "trial-area", setup(b) { b.onLoad({ filter: /shield-value[\\/]shield-value\.ts$/ }, async (a) => { const t = await Bun.file(a.path).text(), i = t.indexOf("const fitCount"); if (i < 0) throw new Error("trial-area: shield-value.ts changed"); return { loader: "ts", contents: t.slice(0, i) + "\nexport { helmet, plan, breezeH, STD, ALL, IN, MOD };\n" }; }); } });
const { helmet, plan, breezeH, STD, ALL, IN, MOD }: any = await import(join(HERE, "../shield-value/shield-value.ts"));
const heatOf = (file: string) => MOD.heat.protocols.find((p: any) => p.file === `clinical-${file}.npps`), START = 39.5;
// module numbers are 1 to 31. `k` scales the protocol's own heat per module.
const CASES: { name: string; what: string; heat: [number, number]; at: number[] }[] = [];
const add = (name: string, what: string, file: string, at: number[], k = 1) => { const h = heatOf(file); CASES.push({ name, what, heat: [h.heatW * k, h.heatWorstLedW * k], at }); };
add("Cassano", "two modules each side, both sides at once, 36 mW/cm2 continuous", "04-pbm-depression-cassano", [7, 9, 8, 10]);
add("Maiello", "six modules across the forehead, 30 mW/cm2 continuous", "05-pbm-anxiety-maiello", [1, 2, 3, 4, 7, 8]);
add("Naeser, set A", "10 minutes: hairline, forehead left and right, back, crown", "06-pbm-tbi", [11, 1, 2, 29, 14]);
add("Naeser, set B", "the next 10 minutes: behind the hairline, temples, above and behind the ears", "06-pbm-tbi", [7, 8, 5, 6, 27, 28]);
add("Schiffer", "one module at a time, 250 mW/cm2 continuous, settled", "04-pbm-depression-schiffer", [7]);
add("Chun, pulsed", "one module each side, 300 mW/cm2 at 25 % duty, as our file has it", "01-pbm-alzheimers-chun", [7, 8]);
add("Chun, continuous", "one module each side, 300 mW/cm2 continuous", "01-pbm-alzheimers-chun", [7, 8], 4);
add("Papi, whole module", "one module, 285 mW/cm2 at 25 % duty, as our file has it; not what the paper describes", "02-pbm-mci", [2]);
add("Papi, whole module, continuous", "one module, 285 mW/cm2 continuous, which the paper's dose needs; settled", "02-pbm-mci", [2], 4);
add("Papi, trial's light", "0.4 W of light in all, from a few LEDs of one module", "02-pbm-mci", [2], 0.4 / (0.285 * 0.25 * 15.28));
add("Wang, trial's light", "0.243 W of light in all, from a few LEDs of one module", "05-pbm-anxiety-wang", [3], (0.31 * 0.785) / (0.31 * 15.28));
const rows = [0, 0.3, 0.8, 1.5, 2.5].flatMap((v) => { const c = { ...plan, extra: 0, ...(v ? { hFix: breezeH(v) } : {}) }, HS = helmet({ ...c, tiles: STD }), HA = helmet({ ...c, tiles: ALL }), pick = (at: number[]) => (at.every((i) => STD.includes(i - 1)) ? HS : HA); return [22.2, 24.4, 27, 30].map((roomC) => ({ breezeMs: v, roomC, faceC: Object.fromEntries(CASES.map((p) => { const H = pick(p.at); return [p.name, p.heat.map((w) => rd(Math.max(...H.temps(H.c.tiles.map((i: number) => (p.at.includes(i + 1) ? w / IN.heatShare : 0)), roomC)))) ]; })) })); });
const js = JSON.stringify({ _generator: "hardware/design/checks/trial-area/trial-area.ts", _status: "Calculated, not measured. Settled temperatures. Modules nearest each site are a reading of the layout, not a registered fit.", startLimitC: START, note: "each pair is typical LEDs, worst LEDs the maker may ship", cases: CASES, rows }, null, 1) + "\n", OUT = join(HERE, "trial-area.json");
if (process.argv.includes("--check")) { const ok = (await Bun.file(OUT).text()) === js; console.log(ok ? "trial-area.json reproduces" : "trial-area.json differs"); process.exit(ok ? 0 : 1); }
await Bun.write(OUT, js);
for (const c of CASES) console.log(c.name.padEnd(22), c.heat.map((x) => rd(x, 2)).join("/").padEnd(12), rows.filter((r: any) => [24.4, 30].includes(r.roomC) && r.breezeMs < 1).map((r: any) => `${r.breezeMs}@${r.roomC}: ${r.faceC[c.name].join("/")}`).join("  "));
