/**
 * The curvature the sockets must take up, and three kinds of module face: flat, one fixed curve, and soft. Writes curvature.json.
 *   bun hardware/design/module-shape/curvature.ts [--check]
 * CALCULATED on the project's head model; nothing is measured. Curvature is judged over 20 mm, about half a module, not at a point.
 */
import { join } from "path";
import { scalp } from "../checks/packing/pack-study";
import { cross, dot, flip, H0, len, outlineDist, place, quant, RAD, rd, RULE, shape, sum, surface, unit, type Mod, type Shape, type V3 } from "./geom";
import { bestOf, faceGap, field, HEADS, light, MED, TODAY } from "./analyse";
import { load } from "./pack";

type F3 = (p: V3) => number;
/** Principal curvatures (1/mm) of a level face at p, z up, and the angle of the more curved direction from the front-to-back direction, 0 to 90 degrees. */
export function curv(f: F3, g: (p: V3) => V3, p: V3, h = 20): { k1: number; k2: number; dir: number; axis: V3 } {
  const n = unit(g(p)), t: V3 = Math.abs(n[1]) < 0.95 ? [0, 1, 0] : [0, 0, 1], side = unit([t[0] - n[0] * dot(t, n), t[1] - n[1] * dot(t, n), t[2] - n[2] * dot(t, n)]), fb = cross(side, n), c0 = f(p);
  const drop = (a: number) => { const w = [0, 1, 2].map((i) => p[i]! + h * (Math.cos(a) * fb[i]! + Math.sin(a) * side[i]!)) as V3; let lo = -8, hi = 40; for (let k = 0; k < 28; k++) { const s = (lo + hi) / 2; f([w[0] - s * n[0], w[1] - s * n[1], w[2] - s * n[2]]) > c0 ? (lo = s) : (hi = s); } return lo; };
  const k = Array.from({ length: 12 }, (_, i) => { const a = (i * Math.PI) / 12, s = (drop(a) + drop(a + Math.PI)) / 2; return (2 * s) / (h * h + s * s); }), i = k.indexOf(Math.max(...k)), a = i * 15; return { k1: k[i]!, k2: Math.min(...k), dir: Math.min(a, 180 - a), axis: unit([0, 1, 2].map((q) => Math.cos(a * RAD) * fb[q]! + Math.sin(a * RAD) * side[q]!) as V3) };
}
const Q = [0.05, 0.5, 0.95], row = (name: string, v: { c: ReturnType<typeof curv>; w: number }[]) => { const q = (f: (c: ReturnType<typeof curv>) => number) => Q.map((k) => rd(quant(v.map((e) => ({ x: f(e.c), w: e.w })), k), 0)), W = sum(v.map((e) => e.w)); return { face: name, tightRadiusMm: q((c) => 1 / c.k1), flatterRadiusMm: q((c) => 1 / Math.max(1e-4, c.k2)), ratioOfTheTwo: rd(quant(v.map((e) => ({ x: e.c.k1 / Math.max(1e-4, e.c.k2), w: e.w })), 0.5), 2), tightAxisWithin30OfFrontToBackPct: rd((100 * sum(v.filter((e) => e.c.dir <= 30).map((e) => e.w))) / W, 0), tightAxisWithin30OfSideToSidePct: rd((100 * sum(v.filter((e) => e.c.dir >= 60).map((e) => e.w))) / W, 0), cornerRise40mmHexagonMm: Q.map((k) => rd(quant(v.map((e) => ({ x: (23.1 ** 2 * e.c.k1) / 2, w: e.w })), k), 1)) }; };
export const INNER = (() => { const S = surface(), v = S.samples.filter((q, i) => i % 7 === 0 && S.margin(q.p) >= RULE.edge); return v.map((q) => ({ p: q.p, c: curv((x) => H0.f(...x), (x) => H0.grad(...x) as V3, flip(q.p)), w: q.w })); })();
if (import.meta.main) {
  const rows = [row("inner face, fixed", INNER), ...HEADS.map((w) => row(`scalp, ${w.name}`, scalp(w.h, 1100).map((q) => ({ c: curv((x) => w.h.f(...x), (x) => w.h.grad(...x) as V3, q.p as V3), w: q.w }))))];
  const c = await load(), pick = (k: string): [Shape, Mod[]] => { const q = c[k]!; return [shape(q.shape, q.W), bestOf(q)]; };
  /** One fixed curve: the rim comes towards the head. Where it would pass inside the fixed inner shape, the whole module must move out by that much. */
  const inside = (s: Shape, M: Mod[], bow: number) => { let m = 0; const pts = [...field(s, 6).map((f) => [f.u, f.v, 0]), ...Array.from({ length: 24 }, (_, i) => { const a = i * 15 * RAD; let r = s.reach; while (outlineDist(s, r * Math.cos(a), r * Math.sin(a)) > -0.5) r -= 0.25; return [r * Math.cos(a), r * Math.sin(a), 1]; })]; for (const t of M) for (const [u, v, rim] of pts) { const r2 = u! * u! + v! * v!, d = (bow === Infinity ? 0 : bow - Math.sqrt(bow * bow - r2)) + rim! * RULE.hIn, k = H0.nearest(flip(place(t, u!, v!, -d))); m = Math.max(m, -k.d); } return m; };
  const faces = (["hexagon 40", "hexagon 45", "hexagon 50"] as const).map((id) => { const [s, M] = pick(id); return { module: id, faces: [Infinity, 200, 150, 120, 100, 87, 75].map((R) => { const g = HEADS.map((w) => faceGap(s, M, w, R)), out = inside(s, M, R); return { radiusMm: R === Infinity ? "flat" : R, gapMeanMm: g.map((x) => x.meanMm), gapP95Mm: g.map((x) => x.p95Mm), gapLeastMm: g.map((x) => x.leastMm), spreadInOneModuleMm: g.map((x) => x.spreadInOneModuleMm), spreadWorstMm: g.map((x) => x.spreadWorstMm), tiltMeanDeg: g.map((x) => x.tiltMeanDeg), mustMoveOutMm: rd(out, 1), gapMeanAfterMovingOutMm: rd(g[1]!.meanMm + out, 1) }; }) }; });
  /** Light in the seams between modules: at scalp points whose landing lies in no emitting field, against points under a field, median head. */
  const [s, M] = pick("hexagon 40"), pts = scalp(MED.h, 900).map((q) => ({ p: q.p as V3, n: unit(MED.h.grad(...(q.p as V3)) as V3), w: q.w })), E = light(s, M, MED, pts), src = M.map((m) => ({ m, c: m.p })), under = pts.map((q) => { const d = Math.min(...src.map(({ m }) => { const o = toHeadLocal(m, q.p); return outlineDist(s, o[0], o[1]); })); return d; }), avg = (f: (d: number) => boolean) => { const i = under.map((d, k) => (f(d) ? k : -1)).filter((k) => k >= 0); return rd(sum(i.map((k) => E[k]!)) / i.length, 2); };
  const seams = { underAField: avg((d) => d <= -RULE.border), underABorderOrSeam: avg((d) => d > -RULE.border && d <= 2.5), inLargerGaps: avg((d) => d > 4), note: "share of the light leaving the emitting field" };
  /** Soft clear face: what it must fill, weigh and press. Silicone gel, 20 kPa, 1.03 g/cm3, 0.2 W/mK: general figures, judgement. */
  const t = faces[0]!.faces[0]!, need = t.gapP95Mm[1]!, soft = { module: "hexagon 40", mustFillMm: { median: t.gapMeanMm[1], p95: need }, thicknessForHalfSqueezeMm: rd(2 * t.spreadInOneModuleMm[1]!), gramsAModule: rd((s.activeCm2 * 2 * t.spreadInOneModuleMm[1]! * 1.03) / 10, 1), pressureAtHalfSqueezeKPa: 10, forceAModuleN: rd((10 * s.activeCm2) / 10, 1), addedHeatResistanceM2KperW: rd((2 * t.spreadInOneModuleMm[1]!) / 1000 / 0.2, 3), todayFaceToSkinM2KperW: 0.044 };
  const out = { _generator: "hardware/design/module-shape/curvature.ts", _status: "Calculated on modelled heads, not measured. Three values are the 5, 50 and 95 % points of area; three gaps are the small, median and large head.", curvature: rows, faces, seams, soft }, js = JSON.stringify(out, null, 1).replace(/\[\s+([-\d.,\s]+?)\s+\]/g, (_, a) => `[${a.replace(/\s+/g, " ")}]`) + "\n", file = join(import.meta.dir, "curvature.json");
  if (process.argv[2] === "--check") { const ok = (await Bun.file(file).text()) === js; console.log(ok ? "curvature.json reproduces" : "curvature.json DIFFERS"); process.exit(ok ? 0 : 1); }
  await Bun.write(file, js); for (const r of rows) console.log(JSON.stringify(r)); for (const f of faces) { console.log(f.module); for (const r of f.faces) console.log("  ", JSON.stringify(r)); } console.log(JSON.stringify(seams), JSON.stringify(soft));
}
/** A head point in a module's own (u, v), median head. */
function toHeadLocal(m: Mod, p: V3): [number, number] { const w = MED.pose, c = Math.cos(w.pitch * RAD), n = Math.sin(w.pitch * RAD), q: V3 = [c * p[0] + n * p[2] + w.tx, p[1], -(-n * p[0] + c * p[2] + w.tz)], d: V3 = [q[0] - m.p[0], q[1] - m.p[1], q[2] - m.p[2]]; return len(d) > 60 ? [99, 99] : [dot(d, m.e), dot(d, m.b)]; }
