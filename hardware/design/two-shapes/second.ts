/**
 * Checks two pairs by other means. Writes second.json.   bun hardware/design/two-shapes/second.ts [--check]
 * A. Do the stored layouts really not touch? Points spread through each body are tested against every neighbour; no clearance formula is used.
 * B. Is there really room for that much? A second search that shares nothing with mix.ts but the face and the outlines: the large hexagons come from the
 *    engine of ../checks/packing, some are taken out, and small modules are dropped only where a point-by-point test says they fit. Nothing is pushed.
 *    It cannot nudge modules, so it should find less. If it found more, the main search would be weak.
 */
import { join } from "path";
import { rng, search } from "../checks/packing/pack-core";
import { cross, dot, outlineDist, place, rimOf, RULE, settle, sub, type Mod, type Shape, type V3 } from "../module-shape/geom";
import { all, rd, S, USABLE, type Body, type Pair } from "./mix";
import { layoutOf, load, pairOf } from "./pack";

export const PICK = ["hex45 + hex25", "hex50 + pent28.9"], DEPTH = [-1, 2, 5, 8, 11, 14, 17];
export const spots = (s: Shape, h: number) => { const o: [number, number][] = [], R = Math.ceil(s.reach); for (let u = -R; u <= R; u += h) for (let v = -R; v <= R; v += h) if (outlineDist(s, u, v) <= 0) o.push([u, v]); return [...o, ...rimOf(s, 1)]; };
/** Least sideways distance from the points of body a to body b. */
export function reach(P: [number, number][], a: Mod, s: Shape, b: Mod, stop = -Infinity) { let least = 99; for (const [u, v] of P) for (const r of DEPTH) { const x = sub(place(a, u, v, r), b.p), h = dot(x, b.n); if (h < -RULE.hIn || h > RULE.hOut) continue; const d = outlineDist(s, dot(x, b.e), dot(x, b.b)); if (d < least) { least = d; if (d < stop) return d; } } return least; }
if (import.meta.main) {
const c = await load(), out: any[] = [];
for (const id of PICK) { const q = c[id]!, Q: Pair = pairOf(q.a, q.b), M = all(layoutOf(q.lead[q.share.indexOf(Math.max(...q.share))]!)), P = Q.map((s) => spots(s, 1.5)); let least = 99, edge = 99;
  for (let i = 0; i < M.length; i++) { for (let j = 0; j < M.length; j++) if (i !== j && Math.hypot(...sub(M[i]!.p, M[j]!.p)) < 90) least = Math.min(least, reach(P[M[i]!.k]!, M[i]!, Q[M[j]!.k], M[j]!)); for (const [u, v] of rimOf(Q[M[i]!.k], 0.5)) edge = Math.min(edge, S.margin(place(M[i]!, u, v)) - RULE.edge); }
  // B
  const W = +q.a.slice(3), R = rng(99), rimS = [rimOf(Q[0], 3), rimOf(Q[1], 3)], best = { share: 0, large: 0, small: 0 };
  const ok = (k: 0 | 1, m: Mod, L: Body[]) => { for (const [u, v] of rimOf(Q[k], 2)) if (S.margin(place(m, u, v)) < RULE.edge) return false; for (const t of L) { const d = Math.hypot(...sub(t.p, m.p)); if (d > Q[k].reach + Q[t.k].reach + 6) continue; if (reach(rimS[k]!, m, Q[t.k], t, 1.05) < 1.05 || reach(rimS[t.k]!, t, Q[k], m, 1.05) < 1.05) return false; } return true; };
  for (const seed of [1, 2]) { const L0 = search(S, { W, hIn: RULE.hIn, hOut: RULE.hOut, gap: RULE.gap, edge: RULE.edge, discs: false }, { sym: true, seed, starts: 14, moves: 160 }).tiles.map((t): Body => ({ p: t.p, n: t.n, e: t.e, b: cross(t.n, t.e), k: 0 }));
    for (let run = 0; run < 16; run++) { const L = L0.slice(), out0 = run === 0 ? 0 : 1 + (run % 3); for (let k = 0; k < out0; k++) L.splice(Math.floor(R() * L.length), 1);
      const order = S.samples.filter((s) => S.margin(s.p) > RULE.edge + Q[1].across * 0.4).map((s) => ({ p: s.p, r: R() })).sort((a, b) => a.r - b.r); for (const { p } of order) { if (L.some((t) => { const x = sub(p, t.p); return dot(x, x) < 4000 && outlineDist(Q[t.k], dot(x, t.e), dot(x, t.b)) < Q[1].across * 0.42; })) continue; for (let g = 0; g < 4; g++) { const m = settle(S, p, [R() - 0.5, R() - 0.5, R() - 0.5] as V3); if (ok(1, m, L)) { L.push({ ...m, k: 1 }); break; } } }
      const n = [0, 1].map((k) => L.filter((m) => m.k === k).length), share = (100 * (n[0]! * Q[0].activeCm2 + n[1]! * Q[1].activeCm2)) / USABLE; if (share > best.share) Object.assign(best, { share: rd(share), large: n[0], small: n[1] }); } }
  out.push({ pair: id, modules: M.length, pointsEachBody: P.map((p) => p.length * DEPTH.length), leastSidewaysDistanceMm: rd(least, 2), lowestRimAgainstTheLineMm: rd(edge, 2), mainSearchPct: Math.max(...q.share), secondSearch: best }); console.log(out.at(-1)); }
const js = JSON.stringify({ _generator: "hardware/design/two-shapes/second.ts", checks: out }, null, 1) + "\n", f = join(import.meta.dir, "second.json");
if (process.argv[2] === "--check") { const same = (await Bun.file(f).text()) === js; console.log(same ? "second.json reproduces" : "second.json DIFFERS"); process.exit(same ? 0 : 1); } await Bun.write(f, js);
}
