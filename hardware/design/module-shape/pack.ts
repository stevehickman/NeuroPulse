/**
 * Fits each module outline and size to the fixed inner shape. Writes layouts.json (one entry a shape, size and case, three seeds each).
 *   bun hardware/design/module-shape/pack.ts --one hexagon 40 [turn]   search one case, about 30 s; `turn` fixes every module's turn, degrees
 *   bun hardware/design/module-shape/pack.ts --all                     every case not yet stored, one after another (about 30 min)
 *   bun hardware/design/module-shape/pack.ts --check                   re-audit every stored layout and repeat one search; exit 1 on a difference (about 30 s)
 * Seeded, so a search repeats exactly.
 */
import { join } from "path";
import { all, auditLayout, count, overhang, FIXED, pack, rd, RULE, shape, SHAPES, surface, type Layout, type Mod, type ShapeId, type V3 } from "./geom";

const FILE = join(import.meta.dir, "layouts.json"), SEEDS = [1, 2, 3], STARTS = 24, MOVES = 260;
export const SIZES = [25, 30, 35, 40, 45, 50, 55, 60];
export interface Stored { shape: ShapeId; W: number; turn: number | null; bySeed: number[]; lead: { p: V3; n: V3; e: V3; mid: boolean }[][] }
const key = (s: string, W: number, t: number | null) => `${s} ${W}${t === null ? "" : ` turn ${t}`}`;
export const load = async (): Promise<Record<string, Stored>> => ((await Bun.file(FILE).exists()) ? (await Bun.file(FILE).json()).cases : {});
export const layoutOf = (l: Stored["lead"][number]): Layout => ({ lead: l.map((m): Mod => ({ p: m.p, n: m.n, e: m.e, b: [m.n[1] * m.e[2] - m.n[2] * m.e[1], m.n[2] * m.e[0] - m.n[0] * m.e[2], m.n[0] * m.e[1] - m.n[1] * m.e[0]] })), onMid: l.map((m) => m.mid) });
const S = surface();
function one(id: ShapeId, W: number, turn: number | null): Stored {
  FIXED.turn = turn; const s = shape(id, W), Ls = SEEDS.map((seed) => pack(S, s, { seed, starts: STARTS, moves: MOVES })); FIXED.turn = null; const r = (v: V3, n: number) => v.map((x) => rd(x, n)) as V3;
  return { shape: id, W, turn, bySeed: Ls.map(count), lead: Ls.map((L) => L.lead.map((m, i) => ({ p: r(m.p, 3), n: r(m.n, 6), e: r(m.e, 6), mid: L.onMid[i]! }))) };
}
const save = async (c: Record<string, Stored>) => { const k = Object.keys(c).sort((a, b) => SHAPES.indexOf(c[a]!.shape) - SHAPES.indexOf(c[b]!.shape) || c[a]!.W - c[b]!.W || (c[a]!.turn ?? -1) - (c[b]!.turn ?? -1)); await Bun.write(FILE, `{"_generator": "hardware/design/module-shape/pack.ts", "_status": "Calculated, not measured. Trial layouts, not a socket map.", "_frame": "mm: +x forward, +y right, +z DOWN; left-hand and midline modules only, the rest are mirror images",\n"cases": {\n${k.map((q) => `${JSON.stringify(q)}: ${JSON.stringify(c[q])}`).join(",\n")}\n}}\n`); };
/** Turns tried when the turn is fixed: the outline square to the ear-to-ear direction, and its other mirror-true turn. */
const FIX: [ShapeId, number, number][] = [["hexagon", 40, 0], ["hexagon", 40, 90], ["square", 40, 0], ["square", 40, 45], ["rectangle", 40, 0], ["rectangle", 40, 90], ["hexagon", 45, 0], ["hexagon", 45, 90], ["hexagon", 50, 0], ["hexagon", 50, 90]];
if (import.meta.main) {
  const [cmd, a, b, t] = process.argv.slice(2), c = await load();
  if (cmd === "--one") { const q = one(a as ShapeId, +b!, t === undefined ? null : +t); c[key(q.shape, q.W, q.turn)] = q; await save(c); console.log(key(q.shape, q.W, q.turn), q.bySeed.join(" ")); }
  else if (cmd === "--all") { const jobs: [ShapeId, number, number | null][] = [...[40, 45, 50, 35, 55, 30, 60, 25].flatMap((W) => SHAPES.map((s) => [s, W, null] as [ShapeId, number, null])), ...FIX]; for (const [s, W, f] of jobs) { if (c[key(s, W, f)]) continue; const T = performance.now(), q = one(s, W, f); c[key(s, W, f)] = q; await save(c); console.log(key(s, W, f), q.bySeed.join(" "), `${((performance.now() - T) / 1000).toFixed(0)} s`); } }
  else { let bad = 0, n = 0, gap = 9, edge = 0, wall = 9; for (const [k, q] of Object.entries(c)) for (const l of q.lead) { const L = layoutOf(l), A = auditLayout(S, shape(q.shape, q.W), L), over = overhang(S, shape(q.shape, q.W), all(L)); n++; gap = Math.min(gap, A.leastGap); edge = Math.max(edge, over); wall = Math.min(wall, A.leastAtWalls); if (A.leastGap < RULE.gap - 0.03 || over > 0.65 || all(L).length !== count(L)) { bad++; console.log("FAIL", k, A.leastGap, over); } }
    const again = one("hexagon", 60, null), same = JSON.stringify(again) === JSON.stringify(c["hexagon 60"]); console.log(`${n} layouts in ${Object.keys(c).length} cases, ${bad} fail; least gap ${gap.toFixed(2)}, at the pocket walls ${wall.toFixed(2)}, farthest outside the allowed area ${edge.toFixed(1)} mm; repeat search ${same ? "identical" : "DIFFERS"}`); process.exit(bad || !same ? 1 : 0); }
}
