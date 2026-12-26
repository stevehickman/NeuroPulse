/**
 * Fit of the idealized large helmet on modelled adults. Writes fit.json.
 *   bun hardware/design/cad/large/fit.ts [--check]     --check: write nothing, exit 1 if the result differs
 */
import { join } from "path";
import { GROUPS, summarise } from "../../checks/headfit";
import { LARGE, MAIN, runAll, SENS, shellOf, type Job } from "./shape";
const HAIR = [1.3, 3, 5, 10], N = 120, r1 = (x: number) => Math.round(x * 10) / 10, jobs: Job[] = [], key: string[] = [];
const add = (k: string, j: Omit<Job, "d">) => { key.push(k + "|" + j.group); jobs.push({ d: LARGE, ...j }); };
for (const g of GROUPS) add("h1.3", { group: g.id, n: N, hair: 1.3 });
for (const g of MAIN) { for (const h of HAIR.slice(1)) add("h" + h, { group: g.id, n: N, hair: h }); for (const s of Object.keys(SENS)) add("s" + s, { group: g.id, n: 60, hair: 1.3, sens: s }); for (const net of [4, 7]) add("n" + net, { group: g.id, n: N, hair: 1.3, net }); }
const res = await runAll(jobs), get = (k: string, g: string) => res[key.indexOf(k + "|" + g)]!, pool = (k: string) => summarise(MAIN.flatMap((g) => get(k, g.id)));
const row = (s: ReturnType<typeof summarise>) => ({ goesIn: s.pass[0], slackTakenUp: s.pass[2], nineSites12mm: s.pass[3], tilesClose: s.pass[4], eightSitesNoOz: s.eightWithoutOz, meanGapMm: s.meanGap, regionGapMm: { front: s.region[0], crown: s.region[1], side: s.region[2], rear: s.region[3] } });
const worst = (k: string) => Math.min(...MAIN.map((g) => summarise(get(k, g.id)).pass[0]!));
const out: any = { _generator: "hardware/design/cad/large/fit.ts", _status: "PROVISIONAL calculation on modelled heads. Percent of people; mm.", size: LARGE, faceCm2: Math.round(shellOf(LARGE).areaCm2),
  hair: Object.fromEntries(HAIR.map((h) => [h, { ...row(pool("h" + h)), worstGroupGoesIn: worst("h" + h) }])),
  groups: Object.fromEntries(GROUPS.map((g) => [g.id, { main: g.main, ...row(summarise(get("h1.3", g.id))) }])),
  sensitivity: Object.fromEntries(Object.entries(SENS).map(([k, s]) => [k, { label: s.label, ...row(pool("s" + k)), worstGroupGoesIn: worst("s" + k) }])),
  net: Object.fromEntries([4, 7].map((c) => { const v = MAIN.flatMap((g) => get("n" + c, g.id)), ok = v.filter((x) => x.ok), pc = (n: number) => r1((100 * n) / v.length), av = (f: (x: any) => number) => r1(ok.reduce((a, x) => a + f(x), 0) / ok.length); return [c, { goesInAndNetHasRoom: pc(v.filter((x) => x.goes).length), andStillReachesForeheadAndBack: pc(ok.length), withoutRaising: pc(v.filter((x) => x.ok && x.lift === 0).length), meanRaiseMm: av((x) => x.lift), meanTileGapMm: av((x) => x.gap) }]; })) };
const text = JSON.stringify(out, null, 1) + "\n", file = join(import.meta.dir, "fit.json");
if (process.argv.includes("--check")) { const same = (await Bun.file(file).text()) === text; console.log(same ? "fit.json reproduced exactly" : "DIFFERENT from fit.json"); process.exit(same ? 0 : 1); }
await Bun.write(file, text); const show = (k: string, v: any) => console.log(k.padEnd(62), "in", v.goesIn, v.worstGroupGoesIn ?? "", "slack", v.slackTakenUp, "9 sites", v.nineSites12mm, "8", v.eightSitesNoOz, "close", v.tilesClose, "gap", v.meanGapMm, Object.values(v.regionGapMm).join("/"));
for (const h of HAIR) show(`hair ${h} mm`, out.hair[h]); for (const g in out.groups) show((out.groups[g].main ? "" : "(check) ") + g, out.groups[g]); for (const s of Object.values<any>(out.sensitivity)) show(s.label, s); console.log(out.faceCm2, JSON.stringify(out.net));
