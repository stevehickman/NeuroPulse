/**
 * Two checks of the packing by other means. Writes second.json.
 *   bun hardware/design/module-shape/second.ts [--check]
 * A. Can another program find as many? The search engine of checks/packing, written earlier and separately, with this folder's margins: hexagons as solid bodies, circles by its rule for centres.
 * B. Do the stored layouts really not touch? 12,000 to 20,000 points spread through each body are tested against every neighbour. This needs no clearance formula; pack.ts uses one.
 */
import { join } from "path";
import { search } from "../checks/packing/pack-core";
import { all, dot, outlineDist, place, RULE, rd, shape, sub, surface, type ShapeId } from "./geom";
import { layoutOf, load } from "./pack";

const S = surface(), lay = await load(), run = (W: number, discs: boolean) => [1, 2].map((seed) => search(S, { W, hIn: RULE.hIn, hOut: RULE.hOut, gap: RULE.gap, edge: RULE.edge, discs } as any, { sym: true, seed, starts: 14, moves: 160 }).tiles.length);
const ours = (id: string) => lay[id]!.bySeed, A = ([["hexagon", 40], ["hexagon", 45], ["circle", 40]] as [ShapeId, number][]).map(([id, W]) => ({ module: `${id} ${W}`, thisFolder: ours(`${id} ${W}`), otherEngine: run(id === "circle" ? rd(shape(id, W).across, 2) : W, id === "circle") }));
const B = (["hexagon 40", "hexagon 45", "hexagon 50", "rectangle 45", "circle 40"]).map((id) => { const q = lay[id]!, s = shape(q.shape, q.W), M = all(layoutOf(q.lead[q.bySeed.indexOf(Math.max(...q.bySeed))]!)), P: [number, number, number][] = [], R = Math.ceil(s.reach); for (let u = -R; u <= R; u += 1) for (let v = -R; v <= R; v += 1) if (outlineDist(s, u, v) <= 0) for (const r of [-1, 2, 5, 8, 11, 14, 17]) P.push([u, v, r]);
  let least = 99, inside = 0; for (let i = 0; i < M.length; i++) for (const [u, v, r] of P) { const p = place(M[i]!, u, v, r); for (let j = 0; j < M.length; j++) { if (j === i) continue; const x = sub(p, M[j]!.p); if (dot(x, x) > (s.reach + 20) ** 2) continue; const h = dot(x, M[j]!.n); if (h < -RULE.hIn || h > RULE.hOut) continue; const d = outlineDist(s, dot(x, M[j]!.e), dot(x, M[j]!.b)); if (d < least) least = d; if (d < 0) inside++; } } return { module: id, sockets: M.length, pointsEachBody: P.length, pointsInsideANeighbour: inside, leastSidewaysDistanceMm: rd(least, 2) }; });
const js = JSON.stringify({ _generator: "hardware/design/module-shape/second.ts", otherEngine: A, sampledBodies: B }, null, 1) + "\n", file = join(import.meta.dir, "second.json");
if (process.argv[2] === "--check") { const ok = (await Bun.file(file).text()) === js; console.log(ok ? "second.json reproduces" : "second.json DIFFERS"); process.exit(ok ? 0 : 1); } await Bun.write(file, js); console.log(js);
