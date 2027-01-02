/**
 * Searches layouts for the brain target of goal.ts. Writes brain.json, one entry a case, three seeds each.
 *   bun hardware/design/two-shapes/brain.ts --all              every case not yet stored, one after another
 *   bun hardware/design/two-shapes/brain.ts --one new hex42
 *   bun hardware/design/two-shapes/brain.ts --more 9          carry one shape on the new rim, and 40 mm on the edge of today, on to nine seeds
 *   bun hardware/design/two-shapes/brain.ts --check            re-audit every stored layout and repeat one search; exit 1 on a difference
 * Same packer as pack.ts. Seed k starts from the layouts already found for the old face, cut down to the new ground, and from random scatters.
 */
import { join } from "path";
import { cross, RULE, type V3 } from "../module-shape/geom";
import { aim, type Rim } from "./goal";
import { counts, improve, kit, random, rd, scatter, shrink, value, type Layout } from "./mix";
import { audit, layoutOf, load as loadOld, pairOf, type Stored } from "./pack";

const FILE = join(import.meta.dir, "brain.json"), SEEDS = [1, 2, 3], SCATTER = 8, MOVES = 900;
/** rim, large outline, small outline */
export const CASES: [Rim, string, string | null][] = [
  ["new", "hex40", null], ["new", "hex42", null], ["new", "hex45", null],
  ["new", "hex40", "pent23.1"], ["new", "hex40", "hex25"], ["new", "hex40", "half40"],
  ["new", "hex45", "hex25"], ["new", "hex45", "pent26"], ["new", "hex45", "hex30"],
  ["today", "hex40", null], ["today", "hex42", null], ["today", "hex45", null], ["today", "hex40", "pent23.1"], ["today", "hex45", "hex25"],
];
export type Brain = Stored & { rim: Rim };
export const keyOf = (r: Rim, a: string, b: string | null) => `${r} rim: ${b ? `${a} + ${b}` : a}`;
export const load = async (): Promise<Record<string, Brain>> => ((await Bun.file(FILE).exists()) ? (await Bun.file(FILE).json()).cases : {});
export const bestSeed = (q: { share: number[] }) => q.share.indexOf(Math.max(...q.share));
/** `share` holds the search score in cm2 (goal.ts), not a share. */
async function one(rim: Rim, a: string, b: string | null, seeds = SEEDS): Promise<Brain> {
  aim(rim); const Q = pairOf(a, b), K = kit(Q), old = await loadOld(), r = (v: V3, n: number) => v.map((x) => rd(x, n)) as V3, own = old[b ? `${a} + ${b}` : a], solo = old[a === "hex42" ? "hex40" : a]!;
  const Ls = seeds.map((seed) => { const R = random(seed * 6151), pool: Layout[] = []; for (const q of [own, solo]) if (q) pool.push(shrink(K, layoutOf(q.lead[(seed - 1) % 3]!), 90)); for (let k = 0; k < SCATTER; k++) pool.push(scatter(K, R)); return improve(K, pool, R, MOVES); });
  return { rim, a, b, share: Ls.map((L) => rd(value(Q, L), 2)), count: Ls.map(counts), lead: Ls.map((L) => L.map((m) => ({ k: m.k, side: m.side, p: r(m.p, 3), n: r(m.n, 6), e: r(m.e, 6) }))) };
}
const save = async (c: Record<string, Brain>) => { const ord = CASES.map((x) => keyOf(...x)), k = Object.keys(c).sort((x, y) => ord.indexOf(x) - ord.indexOf(y)); await Bun.write(FILE, `{"_generator": "hardware/design/two-shapes/brain.ts", "_status": "Calculated, not measured. Trial layouts, not a socket map.", "_frame": "mm: +x forward, +y right, +z DOWN; left-hand and midline modules only, the rest are mirror images; k 0 is the large outline, 1 the small one; share is the search score in cm2",\n"cases": {\n${k.map((q) => `${JSON.stringify(q)}: ${JSON.stringify(c[q])}`).join(",\n")}\n}}\n`); };
if (import.meta.main) {
  const [cmd, r, a, b] = process.argv.slice(2), c = await load();
  const run = async (x: Rim, y: string, z: string | null) => { const T = performance.now(), q = await one(x, y, z); c[keyOf(x, y, z)] = q; await save(c); console.log(keyOf(x, y, z), q.share.join(" / "), JSON.stringify(q.count), `${((performance.now() - T) / 1000).toFixed(0)} s`); };
  if (cmd === "--one") await run(r as Rim, a!, b ?? null); else if (cmd === "--all") { for (const x of CASES) if (!c[keyOf(...x)]) await run(...x); }
  else if (cmd === "--more") { for (const x of CASES) { const k = keyOf(...x), q = c[k]; if ((x[0] !== "new" && x[1] !== "hex40") || x[2] || !q) continue; while (q.lead.length < +r!) { const m = await one(x[0], x[1], null, [q.lead.length + 1]); q.share.push(...m.share); q.count.push(...m.count); q.lead.push(...m.lead); await save(c); console.log(k, q.share.join(" / "), JSON.stringify(q.count)); } } }
  else { let bad = 0, n = 0, g = 9, e = 0; for (const [k, q] of Object.entries(c)) { aim(q.rim); for (const l of q.lead) { const A = audit(pairOf(q.a, q.b), layoutOf(l)); n++; g = Math.min(g, A.gap); e = Math.max(e, A.over); if (A.gap < RULE.gap - 0.04 || A.over > 0.65) { bad++; console.log("FAIL", k, A); } } } const same = JSON.stringify((await one("new", "hex45", null, [1])).lead[0]) === JSON.stringify(c[keyOf("new", "hex45", null)]!.lead[0]);
    console.log(`${n} layouts, ${bad} fail; least gap ${g.toFixed(2)}, farthest outside the allowed area ${e.toFixed(1)} mm; repeat search ${same ? "identical" : "DIFFERS"}`); process.exit(bad || !same ? 1 : 0); }
}
