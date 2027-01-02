/**
 * Weight of the 45 mm helmet as planned from 2026-12-31: no mu-metal, no plastic films round it, no cancellation coils or field sensors. Writes weight-without.json.
 *   bun hardware/design/checks/shield-value/weight-without.ts [--check]
 * CALCULATED, nothing weighed. ../../helmet45/weight/weight45.ts as it stands, with those lines left out in memory. The drawings, and the 0.5 mm the layer took, are not changed.
 */
import { join } from "path";
const HERE = import.meta.dir;
Bun.plugin({ name: "without", setup(b) { b.onLoad({ filter: /weight[\\/]weight45\.ts$/ }, async (a) => { const t = await Bun.file(a.path).text(), k = "  return o;\n}\n\n// ── balance"; if (t.split(k).length !== 2) throw new Error("weight45.ts changed"); return { loader: "ts", contents: t.replace(k, "  return (globalThis as any).__drop ? o.filter((i) => !(globalThis as any).__drop(i)) : o;\n}\n\n// ── balance") + "\nexport { STD, ALL };\n" }; }); } });
const { total, items, STD, ALL }: any = await import(join(HERE, "../../helmet45/weight/weight45.ts")), drop = (i: any) => i.group === "Coils and field sensors" || i.part === "L2, mu-metal 0.2" || i.part === "Its plastic films, 0.3 in all";
const FITS: [string, any][] = [["Standard fit, goggles and ear cups on", { fitted: STD, goggles: true, cups: true }], ["Standard fit, nothing on it", { fitted: STD, goggles: false, cups: false }], ["All 31 filled, goggles and ear cups on", { fitted: ALL, goggles: true, cups: true }], ["All 31 filled, nothing on it", { fitted: ALL, goggles: false, cups: false }]];
const pick = (t: any) => ({ g: t.g, ...t.withSharedError, balanceFromEarCanalsMedianMm: t.heads[1].fromEarCanals, skullJointNmMedian: t.heads[1].skullJointNm }), gone = items(FITS[0]![1]).filter(drop);
if (gone.length !== 7) throw new Error(`expected 7 lines to leave, found ${gone.length}`);
const before = FITS.map(([n, f]) => pick(total(n, f))); (globalThis as any).__drop = drop; const after = FITS.map(([n, f]) => pick(total(n, f)));
const js = { _generator: "hardware/design/checks/shield-value/weight-without.ts", _status: "Calculated, not weighed. Working draft.", leftOutG: +gone.reduce((s: number, i: any) => s + i.g, 0).toFixed(1), fits: FITS.map(([name], i) => ({ name, withThem: before[i], withoutThem: after[i] })) }, file = join(HERE, "weight-without.json"), t = JSON.stringify(js, null, 1) + "\n";
if (process.argv[2] === "--check") { const ok = (await Bun.file(file).exists()) && (await Bun.file(file).text()) === t; console.log(ok ? "weight-without.json reproduces" : "weight-without.json DIFFERS"); process.exit(ok ? 0 : 1); }
await Bun.write(file, t); console.log(js.leftOutG); for (const f of js.fits) console.log(f.name, "\n ", JSON.stringify(f.withThem), "\n ", JSON.stringify(f.withoutThem));
