/**
 * Measures every layout of brain.json, and today's 34 sockets, against the brain target. Writes measures.json.   bun hardware/design/two-shapes/measure.ts [--check]
 * CALCULATED on three modelled heads. Shares are of the target of goal.ts, seen square to the face, on points about 3.5 mm apart.
 * Shares are read to about 0.3 points. The dark gap is the widest circle over that head's brain, on ground a module may use, that no lit slice touches.
 */
import { join } from "path";
import { extended } from "../brain-cover/core";
import { PROT, TODAY } from "../module-shape/analyse";
import { dot, outlineDist, RULE, sub, sum, type Mod, type V3 } from "../module-shape/geom";
import { zonesPair } from "./analyse";
import { CASES, keyOf, load } from "./brain";
import { litOn, lowTemple, pie, reach, roomOf, SPOTS, TARGET, WHO, type Rim } from "./goal";
import { all, rd, type Body, type Pair } from "./mix";
import { layoutOf, pairOf } from "./pack";

const G = extended(() => 1).samples, three = (f: (h: number) => number) => ({ small: f(0), median: f(1), large: f(2) }), EDGE = new Map<Rim, Float64Array[]>();
/** For each head: distance from each spot to the nearest ground that is out of reach or has no brain of that head behind it. */
function edges(rim: Rim) { let e = EDGE.get(rim); if (e) return e; const room = roomOf(rim), on = new Map(SPOTS.map((s) => [s.p.join(), s.on])); e = [0, 1, 2].map((h) => { const out = G.filter((q) => room(q.p) < 0 || !(((on.get(q.p.join()) ?? 0) >> h) & 1)).map((q) => q.p); return Float64Array.from(SPOTS, (s) => { if (!((s.on >> h) & 1) || room(s.p) < 0) return 0; let d = 1600; for (const o of out) { const x = o[0] - s.p[0], y = o[1] - s.p[1], z = o[2] - s.p[2], r = x * x + y * y + z * z; if (r < d) d = r; } return Math.max(0, Math.sqrt(d) - 1.8); }); }); EDGE.set(rim, e); return e; }
export const bodies = (Q: Pair, M: Body[]) => SPOTS.map((q) => M.some((m) => { const x = sub(q.p, m.p); return dot(x, x) < (Q[m.k].reach + 2) ** 2 && outlineDist(Q[m.k], dot(x, m.e), dot(x, m.b)) <= 0; }));
const pop = (x: number) => x.toString(2).replace(/0/g, "").length;
export function measure(Q: Pair, M: Body[], rim: Rim) {
  const U = bodies(Q, M), d = reach(Q, M, SPOTS, 40), E = edges(rim), lit = M.map((m) => litOn(Q[m.k], m)), part = (h: number, q: (i: number) => boolean) => rd((100 * sum(SPOTS.map((s, i) => ((s.on >> h) & 1 && q(i) ? s.w : 0)))) / TARGET[h]!);
  const Z = zonesPair(Q, M), slices = sum(M.map((m) => pie(Q[m.k]).slices.length));
  return { modules: [0, 1].map((k) => M.filter((m) => m.k === k).length), underBodyPct: three((h) => part(h, (i) => U[i]!)), underLitPct: three((h) => part(h, (i) => d[h]![i]! <= 0)), darkGapMm: three((h) => rd(2 * Math.max(...SPOTS.map((s, i) => ((s.on >> h) & 1 ? Math.min(d[h]![i]!, E[h]![i]!) : 0))))), slices, slicesOff: three((h) => slices - sum(lit.map((l) => pop(l[h]!)))), litCm2: three((h) => rd(sum(M.map((m, i) => { const P = pie(Q[m.k]).slices; return sum(P.map((p, k) => ((lit[i]![h]! >> k) & 1 ? p.cm2 : 0))); })), 0)), onSmallHeadList: M.filter((m) => lowTemple(Q[m.k], m)).length,
    zonesWithAModule: Object.values(Z).filter((z) => z[0] + z[1] > 0).length, protocolsWithTheirModules: PROT.filter((p) => p.zones.every((z) => Z[z]![0] + Z[z]![1] > 0)).length, zones: Object.fromEntries(Object.entries(Z).map(([n, z]) => [n, z[1] ? z : z[0]])) };
}
export const pick = (q: { share: number[] }) => q.share.indexOf(Math.max(...q.share));
const best = (r: any) => rd((r.underLitPct.small + r.underLitPct.median + r.underLitPct.large) / 3);
if (import.meta.main) {
  const c = await load(), rows: any[] = [], thin = (f: () => any) => { const b = RULE.border; RULE.border = 1.5; const r = f(); RULE.border = b; return { underLitPct: r.underLitPct, darkGapMm: r.darkGapMm }; };
  const T: Body[] = TODAY.M.map((m: Mod) => ({ ...m, k: 0 })), QT: Pair = [TODAY.s, TODAY.s]; rows.push({ id: "today, 34 sockets", rim: "today", ...measure(QT, T, "today") });
  for (const x of CASES) { const q = c[keyOf(...x)]; if (!q) continue; const [rim, a, b] = x, M = all(layoutOf(q.lead[pick(q)]!)); rows.push({ id: keyOf(...x), rim, a, b, seedScoresCm2: q.share, seedCounts: q.count, ...measure(pairOf(a, b), M, rim), border1p5: thin(() => measure(pairOf(a, b), M, rim)) }); }
  for (const r of rows) r.meanLitPct = best(r);
  const js = `{"_generator": "hardware/design/two-shapes/measure.ts",\n"_status": "Calculated on modelled heads, not measured. border1p5 is a thinner module border that no one has checked for light leak, strength or the seal.",\n"targetCm2": ${JSON.stringify(three((h) => rd(TARGET[h]!, 0)))},\n"rows": [\n${rows.map((r) => JSON.stringify(r)).join(",\n")}\n]}\n`, f = join(import.meta.dir, "measures.json");
  if (process.argv[2] === "--check") { const ok = (await Bun.file(f).text()) === js; console.log(ok ? "measures.json reproduces" : "measures.json DIFFERS"); process.exit(ok ? 0 : 1); }
  await Bun.write(f, js); const t = (o: any) => [o.small, o.median, o.large].join("/"); for (const r of rows) console.log(r.id.padEnd(30), (r.seedScoresCm2 ?? []).join("/").padEnd(21), "n", r.modules.join("+"), "body", t(r.underBodyPct), "lit", t(r.underLitPct), "mean", r.meanLitPct, "gap", t(r.darkGapMm), "off", t(r.slicesOff), "/", r.slices, "low", r.onSmallHeadList, "z", r.zonesWithAModule, "p", r.protocolsWithTheirModules, r.border1p5 ? `| 1.5: ${t(r.border1p5.underLitPct)} gap ${t(r.border1p5.darkGapMm)}` : "");
}
