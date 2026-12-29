/**
 * The soccer-ball pattern itself: pentagons and hexagons with equal sides at the places a ball puts them, laid on the head and allowed to settle.
 * Writes ball.json.   bun hardware/design/two-shapes/ball.ts [--check]
 * T = 3 is the soccer ball (12 pentagons, 20 hexagons); T = 4, 9, 12 are the finer patterns of the same family (12 pentagons, 10(T-1) hexagons).
 * T = 7 has no left-right even position and is left out. The mirror plane of the ball is kept on the midline of the head; the one turn left, tipping the
 * ball forward, is swept through its whole half circle in 6 degree steps. A piece that cannot settle clear of its neighbours, or of the rim, is taken out.
 */
import { join } from "path";
import { dot, sub, unit, add, RAD, type V3 } from "../module-shape/geom";
import { all, ball, counts, kit, outline, put, rd, relax, S, S3, shrink, USABLE, value, type Layout, type Pair } from "./mix";

const PATTERNS: { T: number; m: number; n: number; sizes: number[] }[] = [{ T: 3, m: 1, n: 1, sizes: [66, 70, 74, 78, 82] }, { T: 4, m: 2, n: 0, sizes: [58, 61, 64, 67, 70] }, { T: 9, m: 3, n: 0, sizes: [40, 42, 43, 44, 45, 47] }, { T: 12, m: 2, n: 2, sizes: [35, 36, 37, 38, 39, 41] }];
const LAID: V3 = [108, 85, 146]; // half length, half breadth and height of the inner face, so that the pattern stretches with the head
const lay = (d: V3): V3 => S.foot([d[0] * LAID[0], d[1] * LAID[1], d[2] * LAID[2] * 0.95 + 5]).p;
const rows = PATTERNS.flatMap(({ T, m, n, sizes }) => { const B = ball(m, n); return sizes.map((W) => {
  const Q: Pair = [outline(`hex${W}`), outline(`pent${rd(W / S3, 1)}`)], K = kit(Q, 2.5); const runs: { tip: number; share: number; hex: number; pent: number; full: number }[] = [];
  for (let tip = 0; tip < 180; tip += 6) { const c = Math.cos(tip * RAD), s = Math.sin(tip * RAD), D = B.map((q) => ({ ...q, d: [c * q.d[0] + s * q.d[2], q.d[1], -s * q.d[0] + c * q.d[2]] as V3 })), L: Layout = [];
    for (const q of D) { if (q.d[1] > 1e-6) continue; const p = lay(q.d); if (S.margin(p) < 5 + Q[q.pent ? 1 : 0].across * 0.25) continue; const near = D.filter((x) => x !== q).reduce((a, x) => (dot(x.d, q.d) > dot(a.d, q.d) ? x : a)), e = unit(sub(lay(near.d), p)); put(Q, L, q.pent ? 1 : 0, p, q.pent ? add([0, 0, 0], e, -1) : e); }
    const full = all(L).length, G = shrink(K, L, 200), f = G.slice(); const ok = relax(kit(Q, 0.8), f, 400).worst <= 0.05, [h, pn] = counts(ok ? f : G); runs.push({ tip, share: rd((100 * value(Q, G)) / USABLE, 1), hex: h, pent: pn, full }); }
  runs.sort((a, b) => b.share - a.share); return { T, hexagonMm: W, sideMm: rd(W / S3, 1), hexCm2: rd(Q[0].activeCm2, 1), pentCm2: rd(Q[1].activeCm2, 1), best: runs[0], threeBestPositions: runs.slice(0, 3).map((r) => r.share), median: runs[runs.length >> 1]!.share, worst: runs.at(-1)!.share }; }); });
const js = JSON.stringify({ _generator: "hardware/design/two-shapes/ball.ts", _status: "Calculated, not measured.", positionsTried: 30, rows: rows }, null, 0).replaceAll('{"T"', '\n{"T"') + "\n", f = join(import.meta.dir, "ball.json");
if (process.argv[2] === "--check") { const ok = (await Bun.file(f).text()) === js; console.log(ok ? "ball.json reproduces" : "ball.json DIFFERS"); process.exit(ok ? 0 : 1); }
await Bun.write(f, js); for (const r of rows) console.log(r.T, r.hexagonMm, JSON.stringify(r.best), r.median, r.worst);
