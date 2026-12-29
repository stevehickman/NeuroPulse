/**
 * Searches layouts that mix two rigid outlines. Writes layouts.json, one entry a case, three independent seeds each.
 *   bun hardware/design/two-shapes/pack.ts --all            every case not yet stored, one after another
 *   bun hardware/design/two-shapes/pack.ts --one hex40 hex25
 *   bun hardware/design/two-shapes/pack.ts --check          re-audit every stored layout and repeat one search; exit 1 on a difference
 * Seed k starts from the one-shape layout found with seed k in ../module-shape/layouts.json (large outline only) and from random scatters.
 */
import { join } from "path";
import { cross, overhang, RULE, type V3 } from "../module-shape/geom";
import { load as loadSingle } from "../module-shape/pack";
import { AIM, all, clear, gain, litSlices, counts, improve, kit, outline, random, rd, S, scatter, shrink, USABLE, value, type Layout, type Pair } from "./mix";

const FILE = join(import.meta.dir, "layouts.json"), SEEDS = [1, 2, 3], SCATTER = 8, MOVES = 420;
export interface Stored { a: string; b: string | null; share: number[]; count: [number, number][]; lead: { k: 0 | 1; side: "pair" | "mid"; p: V3; n: V3; e: V3 }[][] }
/** Large outline, small outline (null: one shape only, same search, as the fair baseline), what it stands for. */
export const CASES: [string, string | null, string][] = [
  ["hex40", null, "one shape"], ["hex45", null, "one shape"], ["hex50", null, "one shape"],
  ["hex40", "pent23.1", "pentagon and hexagon, equal sides"], ["hex45", "pent26", "pentagon and hexagon, equal sides"], ["hex50", "pent28.9", "pentagon and hexagon, equal sides"],
  ["hex40", "hex25", "large and small hexagon"], ["hex45", "hex30", "large and small hexagon"], ["hex45", "hex25", "large and small hexagon"], ["hex50", "hex35", "large and small hexagon"], ["hex50", "hex30", "large and small hexagon"], ["hex50", "hex25", "large and small hexagon"],
  ["hex40", "half40", "hexagon and half-hexagon"], ["hex45", "half45", "hexagon and half-hexagon"], ["hex50", "half50", "hexagon and half-hexagon"],
  ["hex40", "tri40", "hexagon and triangle"], ["hex45", "rho30", "hexagon and rhombus"], ["hex45", "rect45x20", "hexagon and strip"],
  ["sq37.2", "tri37.2", "square and triangle, equal sides"], ["sq37.2", "sq22", "large and small square"], ["oct45", "sq18.6", "octagon and square, equal sides"],
];
export const keyOf = (a: string, b: string | null) => (b ? `${a} + ${b}` : a);
export const pairOf = (a: string, b: string | null): Pair => { const A = outline(a); return [A, b ? outline(b) : A]; };
export const load = async (): Promise<Record<string, Stored>> => ((await Bun.file(FILE).exists()) ? (await Bun.file(FILE).json()).cases : {});
export const layoutOf = (l: Stored["lead"][number]): Layout => l.map((m) => ({ ...m, b: cross(m.n, m.e) }));
const BASE: Record<string, string> = { "sq37.2": "square 40", hex40: "hexagon 40", hex45: "hexagon 45", hex50: "hexagon 50" };
async function one(a: string, b: string | null): Promise<Stored> {
  const Q = pairOf(a, b), K = kit(Q), base = (await loadSingle())[BASE[a] ?? ""], r = (v: V3, n: number) => v.map((x) => rd(x, n)) as V3;
  const Ls = SEEDS.map((seed) => { const R = random(seed * 7919), pool: Layout[] = []; if (base) for (let k = 0; k < 2; k++) pool.push(shrink(K, base.lead[seed - 1]!.map((m) => ({ k: 0, side: m.mid ? "mid" : "pair", p: m.p, n: m.n, e: m.e, b: cross(m.n, m.e) }) as Layout[number]), 90)); for (let k = 0; k < SCATTER; k++) pool.push(scatter(K, R)); return improve(K, pool, R, MOVES); });
  return { a, b, share: Ls.map((L) => rd((100 * value(Q, L)) / USABLE, 2)), count: Ls.map(counts), lead: Ls.map((L) => L.map((m) => ({ k: m.k, side: m.side, p: r(m.p, 3), n: r(m.n, 6), e: r(m.e, 6) }))) };
}
/** Least gap over all pairs, and how far along the face the farthest rim point lies outside the allowed area (../module-shape/geom.ts explains why not straight up). */
export function audit(Q: Pair, L: Layout) { const M = all(L); let gap = Infinity; for (let i = 0; i < M.length; i++) { for (let j = 0; j < i; j++) { const a = M[i]!, b = M[j]!; if (Math.hypot(a.p[0] - b.p[0], a.p[1] - b.p[1], a.p[2] - b.p[2]) < Q[a.k].reach + Q[b.k].reach + 6) gap = Math.min(gap, clear(Q[a.k], a, Q[b.k], b)); } } return { gap, over: Math.max(...([0, 1] as const).map((k) => overhang(S, Q[k], M.filter((m) => m.k === k)))) }; }
const save = async (c: Record<string, Stored>) => { const ord = CASES.map(([a, b]) => keyOf(a, b)), k = Object.keys(c).sort((x, y) => (ord.indexOf(x) + 1 || 99) - (ord.indexOf(y) + 1 || 99)); await Bun.write(FILE, `{"_generator": "hardware/design/two-shapes/pack.ts", "_status": "Calculated, not measured. Trial layouts, not a socket map.", "_frame": "mm: +x forward, +y right, +z DOWN; left-hand and midline modules only, the rest are mirror images; k 0 is the large outline, 1 the small one",\n"cases": {\n${k.map((q) => `${JSON.stringify(q)}: ${JSON.stringify(c[q])}`).join(",\n")}\n}}\n`); };
if (import.meta.main) {
  const [cmd, a, b] = process.argv.slice(2), c = await load();
  const run = async (x: string, y: string | null) => { const T = performance.now(), q = await one(x, y); c[keyOf(x, y)] = q; await save(c); console.log(keyOf(x, y), q.share.join(" / "), JSON.stringify(q.count), `${((performance.now() - T) / 1000).toFixed(0)} s`); };
  if (cmd === "--one") await run(a!, b ?? null); else if (cmd === "--all") { for (const [x, y] of CASES) if (!c[keyOf(x, y)]) await run(x, y); }
  else { let bad = 0, n = 0, g = 9, e = 0; for (const [k, q] of Object.entries(c)) for (const l of q.lead) { const A = audit(pairOf(q.a, q.b), layoutOf(l)); n++; g = Math.min(g, A.gap); e = Math.max(e, A.over); if (A.gap < RULE.gap - 0.04 || A.over > 0.65) { bad++; console.log("FAIL", k, A); } } const again = await one("hex50", null), same = JSON.stringify(again) === JSON.stringify(c.hex50); const h = outline("hex40"), m0 = layoutOf(c.hex40!.lead[0]!)[0]!; AIM.slices = 6; AIM.faces = () => true; const whole = Math.abs(gain(h, m0) - h.activeCm2) < 1e-6; AIM.faces = (p) => p[0] > m0.p[0]; const lit = litSlices(h, m0).filter((x) => x.lit).length; AIM.faces = null; AIM.slices = 1; if (!whole || lit < 2 || lit > 4) { bad++; console.log("FAIL slices", whole, lit); }
    console.log(`${n} layouts, ${bad} fail; a module half over a target line lights ${lit} of 6 slices; least gap ${g.toFixed(2)}, farthest outside the allowed area ${e.toFixed(1)} mm; repeat search ${same ? "identical" : "DIFFERS"}`); process.exit(bad || !same ? 1 : 0); }
}
