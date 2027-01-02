/**
 * Checks two layouts of brain.json by other means. Writes second-brain.json.   bun hardware/design/two-shapes/second-brain.ts [--check]
 * A. Bodies: points spread through each body are tested against every neighbour; no clearance formula is used.
 * B. Ground: rim points every 0.5 mm, straight distance to the rim line itself, not the table that the packer reads.
 * C. Cover: each face sample is moved by a random step, the brain is looked up in the atlas itself (../brain-cover/core.ts), not in the target table, and a
 *    point counts as lit by a plain test against the three sides of each lit slice.
 * D. Search: the engine of ../checks/packing on the same ground, which shares only the face with mix.ts and counts modules; large hexagon only. It should not score higher.
 */
import { join } from "path";
import { rng, search } from "../checks/packing/pack-core";
import { CASES as HEADS, extended, faces } from "../brain-cover/core";
import { cross, dot, outlineDist, place, rimOf, RULE, sub, type V3 } from "../module-shape/geom";
import { load } from "./brain";
import { aim, litOn, OLD, pie, RIM, score, type Rim } from "./goal";
import { all, rd, S, type Body, type Pair } from "./mix";
import { layoutOf, pairOf } from "./pack";
import { reach, spots } from "./second";

/** The recommended layout, at the seed recommend.ts chose, and the best pair. */
export const PICK = ["new rim: hex40", "new rim: hex45 + hex25"];
const line = (L: V3[], p: V3) => { let d = 1e9; for (let i = 1; i < L.length; i++) { const a = L[i - 1]!, e = sub(L[i]!, a), q = sub([p[0], Math.abs(p[1]), p[2]], a), t = Math.min(1, Math.max(0, dot(q, e) / (dot(e, e) || 1))), r = sub(q, [e[0] * t, e[1] * t, e[2] * t]); d = Math.min(d, Math.hypot(...r)); } return d; };
if (import.meta.main) {
  const c = await load(), seeds = JSON.parse(await Bun.file(join(import.meta.dir, "candidates.json")).text()).rows as any[], out: any[] = [], G = extended(() => 1);
  for (const id of PICK) { const q = c[id]!, Q: Pair = pairOf(q.a, q.b), k0 = (seeds.find((r) => r.id === id)?.seed ?? q.share.indexOf(Math.max(...q.share)) + 1) - 1, M = all(layoutOf(q.lead[k0]!)), P = Q.map((s) => spots(s, 1.5)), R = rng(4242); aim(q.rim as Rim); let least = 99, rim = 99, strip = 99;
    for (let i = 0; i < M.length; i++) { for (let j = 0; j < M.length; j++) if (i !== j && Math.hypot(...sub(M[i]!.p, M[j]!.p)) < 90) least = Math.min(least, reach(P[M[i]!.k]!, M[i]!, Q[M[j]!.k], M[j]!)); for (const [u, v] of rimOf(Q[M[i]!.k], 0.5)) { const p = place(M[i]!, u, v); rim = Math.min(rim, line(q.rim === "new" ? RIM : OLD, p)); if (p[0] < 0) strip = Math.min(strip, Math.max(Math.abs(p[1]) - 30, -p[2] - 20)); } }
    const lit = M.map((m) => litOn(Q[m.k], m)), tot = [0, 0, 0], got = [0, 0, 0], body = [0, 0, 0], side = (a: number[], b: number[], u: number, v: number) => (b[0]! - a[0]!) * (v - a[1]!) - (b[1]! - a[1]!) * (u - a[0]!) >= 0;
    for (const s of G.samples) { const f = G.foot([s.p[0] + (R() - 0.5) * 5, s.p[1] + (R() - 0.5) * 5, s.p[2] + (R() - 0.5) * 5]), near = M.map((m, i) => ({ m, i })).filter(({ m }) => Math.hypot(...sub(m.p, f.p)) < Q[m.k].reach + 2).map(({ m, i }) => ({ m, i, u: dot(sub(f.p, m.p), m.e), v: dot(sub(f.p, m.p), m.b) })), on = near.some(({ m, u, v }) => outlineDist(Q[m.k], u, v) <= 0);
      HEADS.forEach((h, k) => { if (faces(h, f.p, f.n) !== "faces") return; tot[k]! += s.w; if (on) body[k]! += s.w; if (near.some(({ m, i, u, v }) => pie(Q[m.k]).slices.some((z, n) => (lit[i]![k]! >> n) & 1 && side(z.tri[0]!, z.tri[1]!, u, v) && side(z.tri[1]!, z.tri[2]!, u, v) && side(z.tri[2]!, z.tri[0]!, u, v)))) got[k]! += s.w; }); }
    const W = +q.a.slice(3), other = [1, 2, 3].map((seed) => { const L = search(S, { W, hIn: RULE.hIn, hOut: RULE.hOut, gap: RULE.gap, edge: RULE.edge, discs: false }, { sym: true, seed, starts: 14, moves: 160 }).tiles.map((t): Body => ({ p: t.p, n: t.n, e: t.e, b: cross(t.n, t.e), k: 0 })); return { modules: L.length, scoreCm2: rd(score(Q, L.map((m) => ({ ...m, side: "mid" as const }))), 1) }; });
    out.push({ layout: id, modules: M.length, leastSidewaysDistanceMm: rd(least, 2), leastDistanceToRimMm: rd(rim, 2), leastRoomToRearStripMm: rd(strip, 2), targetCm2: tot.map((x) => rd(x, 0)), underBodyPct: got.map((_, k) => rd((100 * body[k]!) / tot[k]!)), underLitPct: got.map((x, k) => rd((100 * x) / tot[k]!)), mainSearchScoreCm2: q.share[k0], secondSearchLargeHexagonOnly: other }); console.log(JSON.stringify(out.at(-1))); }
  const js = JSON.stringify({ _generator: "hardware/design/two-shapes/second-brain.ts", checks: out }, null, 1) + "\n", f = join(import.meta.dir, "second-brain.json");
  if (process.argv[2] === "--check") { const same = (await Bun.file(f).text()) === js; console.log(same ? "second-brain.json reproduces" : "second-brain.json DIFFERS"); process.exit(same ? 0 : 1); } await Bun.write(f, js);
}
