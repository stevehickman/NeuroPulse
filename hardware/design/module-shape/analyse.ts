/**
 * Compares every stored layout of layouts.json. Writes sweep.json.
 *   bun hardware/design/module-shape/analyse.ts            write
 *   bun hardware/design/module-shape/analyse.ts --check    write nothing; exit 1 if the result differs
 * CALCULATED on modelled heads; nothing is measured. "Usable face" is the inner face at least 5 mm above the shell's edge and outside the two 60 x 20 mm fit strips.
 */
import { join } from "path";
import { readdirSync, readFileSync } from "fs";
import { ASSUME, type Head } from "../checks/headfit";
import { oldOnHead, scalp, zones as OLD } from "../checks/packing/pack-study";
import { all, auditLayout, dot, H0, inset, len, outlineDist, place, quant, RAD, rd, RULE, settle, shape, SHAPES, sub, sum, surface, toHead, toShell, unit, flip, wear, cross, type Layout, type Mod, type Shape, type V3, type Worn } from "./geom";
import { layoutOf, load, type Stored } from "./pack";

export const S = surface(), USABLE = sum(S.samples.filter((q) => S.margin(q.p) >= RULE.edge).map((q) => q.w)), FACE = surface(false).areaCm2;
export const HEADS = [wear("small, 5th percentile", 0.05), wear("median", 0.5), wear("large, 95th percentile", 0.95)], MED = HEADS[1]!;

// ── zones, by the rule of layout34.md section 2 ──────────────────────────────────────────────────────────────────────
/** Nasion-inion fraction and ear-to-ear fraction of a head point: the ruler of layout34.ts. */
function rulers(h: Head) {
  const ray = (b: number, t: number): V3 => h.ray([Math.cos(b) * Math.cos(t), Math.sin(t), Math.sin(b) * Math.cos(t)], 0) as V3, nas = h.ray([1, 0, 0], ASSUME.sellionHeightFrac * h.H) as V3, b0 = Math.atan2(nas[2], nas[0]);
  const table = (f: (q: number) => V3, n = 240) => { const c = [0]; let a = f(0); for (let i = 1; i <= n; i++) { const b = f(i / n); c.push(c[i - 1]! + len(sub(b, a))); a = b; } return (q: number) => { const x = Math.max(0, Math.min(1, q)) * n, i = Math.min(n - 1, Math.floor(x)); return (c[i]! + (c[i + 1]! - c[i]!) * (x - i)) / c[n]!; }; };
  const sag = table((q) => ray(b0 + q * (Math.PI - b0), 0)), cor = new Map<number, (q: number) => number>();
  return (p: V3) => { const b = Math.atan2(p[2], p[0]), t = Math.atan2(p[1], Math.hypot(p[0], p[2])), k = Math.round(b / (3 * RAD)); let c = cor.get(k); if (!c) cor.set(k, (c = table((q) => ray(k * 3 * RAD, (q - 0.5) * Math.PI)))); return { ap: sag((b - b0) / (Math.PI - b0)), lr: c(t / Math.PI + 0.5) }; };
}
const ruler = rulers(MED.h), LOBES = ["Frontal", "Temporal", "Parietal", "Occipital"] as const;
const lobeOf = (p: V3) => { const { ap, lr } = ruler(p); return Math.min(lr, 1 - lr) < 0.22 && ap >= 0.35 && ap <= 0.785 ? 1 : ap <= 0.5 ? 0 : ap <= 0.8 ? 2 : 3; };
const oldS = oldOnHead(MED.h), motor = new Set(OLD["Motor / SMA"]!);
/** Median scalp points, where each lands on the shell, its lobe, and whether today's zone file calls it motor. */
const landOn = (w: Worn, p: V3) => { const n = unit(w.h.grad(...p) as V3); let lo = -15, hi = 95; for (let i = 0; i < 16; i++) { const m = (lo + hi) / 2, q = flip(toShell([p[0] + n[0] * m, p[1] + n[1] * m, p[2] + n[2] * m], w.pose)); if (H0.f(...q) < 1) lo = m; else hi = m; } return { p: toShell([p[0] + n[0] * lo, p[1] + n[1] * lo, p[2] + n[2] * lo], w.pose), gap: lo }; };
const SC = scalp(MED.h, 2600).map((q) => { const l = landOn(MED, q.p as V3), near = oldS.reduce((a, o) => { const d = len(sub(o.p as V3, q.p as V3)); return d < a.d ? { d, id: o.id } : a; }, { d: 1e9, id: 0 }).id; return { p: q.p as V3, w: q.w, at: l.p, gap: l.gap, margin: S.margin(l.p), n: unit(MED.h.grad(...(q.p as V3)) as V3), lobe: lobeOf(q.p as V3), motor: motor.has(near) }; });
const ZF = join(import.meta.dir, "../../../protocols/predefined"), NAMES = [...readFileSync(join(ZF, "00-zones.npps"), "utf8").matchAll(/^zone "([^"]+)"/gm)].map((m) => m[1]!);
/** The 22 light protocols with fixed zones. */
export const PROT = readdirSync(ZF).filter((f) => f.endsWith(".npps") && !f.startsWith("00-")).sort().flatMap((f) => {
  const src = readFileSync(join(ZF, f), "utf8").split("\n").map((l) => l.replace(/#.*$/, "")).join("\n"); if (/^    layer "/m.test(src)) return []; const b = [...src.matchAll(/^    pbm_transcranial \{([\s\S]*?)^    \}/gm)].map((m) => m[1]!), z = [...new Set(b.flatMap((x) => [...(x.match(/^\s*zones: \[([^\]]*)\]/m)?.[1] ?? "").matchAll(/"([^"]+)"/g)].map((m) => m[1]!)))]; return z.length ? [{ file: f.replace(".npps", ""), zones: z }] : [];
});
export function zonesOf(s: Shape, M: Mod[]) {
  const under = SC.map((q) => { let b = -1, d = 0; M.forEach((m, i) => { const x = sub(q.at, m.p); if (dot(x, x) > (s.reach + 2) ** 2) return; const o = outlineDist(s, dot(x, m.e), dot(x, m.b)); if (o < d) { d = o; b = i; } }); return b; });
  const mot = M.map(() => 0), tot = M.map(() => 0); SC.forEach((q, i) => { const k = under[i]!; if (k >= 0) { tot[k]! += q.w; if (q.motor) mot[k]! += q.w; } });
  const Z: Record<string, number[]> = Object.fromEntries(NAMES.map((n) => [n, []])), lob = M.map((m) => lobeOf(MED.h.nearest(toHead(m.p, MED.pose)).foot as V3)), mid = M.map((m) => Math.abs(m.p[1]) < 1e-6);
  M.forEach((m, i) => { const l = lob[i]!, side = mid[i] ? ["Left", "Right"] : [m.p[1] < 0 ? "Left" : "Right"], z = [...side.map((x) => `${LOBES[l]} ${x}`), "All"]; if (l === 0) z.push("Frontal"); if (l !== 3) z.push("Vault (excl. Occipital)"); if (l === 0 && !mid[i]) z.push(`Frontal ${side[0]} (excl. midline)`); if (l >= 2) z.push("Posterior"); if (tot[i]! && mot[i]! / tot[i]! >= 0.4) z.push("Motor / SMA"); for (const n of z) Z[n]!.push(i); });
  const midF = M.map((_, i) => i).filter((i) => mid[i] && lob[i] === 0).sort((a, b) => mot[b]! / (tot[b]! || 1) - mot[a]! / (tot[a]! || 1))[0]; if (midF !== undefined && !Z["Motor / SMA"]!.includes(midF)) Z["Motor / SMA"]!.push(midF);
  let ok = 0, T = 0; SC.forEach((q, i) => { const k = under[i]!; if (k >= 0) { T += q.w; if (q.lobe === lob[k]) ok += q.w; } }); return { Z, wrongLobe: 1 - ok / T };
}
export const needs = (Z: Record<string, number[]>) => PROT.map((p) => [...new Set(p.zones.flatMap((z) => Z[z]!))]);
/** Most protocols that `n` modules can serve without moving any, over every union of the protocols' own socket sets. */
export function serve(Z: Record<string, number[]>, n: number) { const nd = needs(Z), usable = nd.map((x, i) => x.length > 0 && PROT[i]!.zones.every((z) => Z[z]!.length > 0)), uniq = [...new Map(nd.filter((_, i) => usable[i]).map((x) => [[...x].sort((a, b) => a - b).join(), x])).values()]; let best = 0, set: number[] = []; for (let m = 0; m < 1 << uniq.length; m++) { const u = new Set<number>(); for (let k = 0; k < uniq.length && u.size <= n; k++) if (m & (1 << k)) for (const i of uniq[k]!) u.add(i); if (u.size > n) continue; const r = nd.filter((x, i) => usable[i] && x.every((j) => u.has(j))).length; if (r > best || (r === best && u.size < set.length)) { best = r; set = [...u]; } } return { protocols: best, modules: set.length, set }; }

// ── light, gaps, depth ───────────────────────────────────────────────────────────────────────────────────────────────
/** Even points over the emitting field, about `h` mm apart. */
export function field(s: Shape, h = 5): { u: number; v: number; a: number }[] { const o: { u: number; v: number }[] = [], R = Math.ceil(s.reach / h); for (let i = -R; i <= R; i++) for (let j = -R; j <= R; j++) { const u = (i + 0.5 * (j & 1)) * h, v = j * h * 0.866; if (outlineDist(s, u, v) <= -RULE.border) o.push({ u, v }); } return o.map((q) => ({ ...q, a: s.activeCm2 / o.length })); }
/** Light at each scalp point, as a share of the light leaving the emitting field; the field shines evenly in all forward directions (Lambert). */
export function light(s: Shape, M: Mod[], w: Worn, pts: { p: V3; n: V3 }[]): number[] {
  const F = field(s), src = M.flatMap((m) => { const c = toHead(m.p, w.pose), n = sub(toHead(place(m, 0, 0, 1), w.pose), c); return F.map((f) => ({ q: toHead(place(m, f.u, f.v), w.pose), n, a: f.a * 100 })); });
  return pts.map((t) => { let e = 0; for (const k of src) { const x = k.q[0] - t.p[0], y = k.q[1] - t.p[1], z = k.q[2] - t.p[2], r2 = x * x + y * y + z * z; if (r2 > 6400) continue; const c1 = x * k.n[0] + y * k.n[1] + z * k.n[2], c2 = x * t.n[0] + y * t.n[1] + z * t.n[2]; if (c1 <= 0 || c2 <= 0) continue; const s2 = r2 + k.a / Math.PI; e += (c1 * c2 * k.a) / (Math.PI * s2 * s2); } return e; });
}
/** How far beyond its nominal depth the pocket floor's farthest corner stands from the inner face: it sets the room behind the frame. */
export const cornerExcess = (s: Shape, M: Mod[]) => { const c: [number, number][] = s.core.length > 1 ? s.core : [0, 45, 90, 135, 180, 225, 270, 315].map((a) => [s.r * Math.cos(a * RAD), s.r * Math.sin(a * RAD)]); let m = 0; for (const t of M) for (const q of c) { const k = s.core.length > 1 ? (Math.hypot(q[0], q[1]) + s.r) / Math.hypot(q[0], q[1]) : 1; m = Math.max(m, H0.nearest(flip(place(t, q[0] * k, q[1] * k, 16.25))).d - 16.25); } return m; };
/** Distance from the emitting face to the scalp and the angle between them, over the emitting fields that face scalp. `bow`: a face curved with this radius. */
export function faceGap(s: Shape, M: Mod[], w: Worn, bow = Infinity, h = 7) {
  const F = field(s, h), g: { x: number; w: number }[] = [], t: { x: number; w: number }[] = [], within: { x: number; w: number }[] = [];
  for (const m of M) { const c = toHead(m.p, w.pose), v: number[] = []; for (const f of F) { const r2 = f.u * f.u + f.v * f.v, d = bow === Infinity ? 0 : bow - Math.sqrt(bow * bow - r2), q = toHead(place(m, f.u, f.v, -d), w.pose), k = w.h.nearest(q); if (!w.h.onScalp(k.foot)) continue; const nL = bow === Infinity ? [0, 0, 1] : [f.u / bow, f.v / bow, Math.sqrt(1 - r2 / bow / bow)], n = sub(toHead(add3(m, nL as V3), w.pose), c), o = unit(w.h.grad(...(k.foot as V3)) as V3); g.push({ x: k.d, w: 1 }); t.push({ x: Math.acos(Math.min(1, dot(n, o))) / RAD, w: 1 }); v.push(k.d); } if (v.length > 0.8 * F.length) within.push({ x: Math.max(...v) - Math.min(...v), w: 1 }); }
  const mean = (v: typeof g) => sum(v.map((e) => e.x)) / v.length; return { meanMm: rd(mean(g)), p95Mm: rd(quant(g, 0.95)), leastMm: rd(quant(g, 0)), spreadInOneModuleMm: rd(quant(within, 0.5)), spreadWorstMm: rd(quant(within, 1)), tiltMeanDeg: rd(mean(t)), tiltP95Deg: rd(quant(t, 0.95)) };
}
const add3 = (m: Mod, n: V3): V3 => [0, 1, 2].map((i) => m.p[i]! + m.e[i]! * n[0] + m.b[i]! * n[1] + m.n[i]! * n[2]) as V3;
/** Largest circle on the usable face that no emitting field touches. */
export const darkHole = (s: Shape, M: Mod[]) => 2 * Math.max(...S.samples.map((q) => { const e = S.margin(q.p) - RULE.edge; if (e <= 0) return 0; let d = e; for (const m of M) { const x = sub(q.p, m.p); if (dot(x, x) > (s.reach + 60) ** 2) continue; d = Math.min(d, outlineDist(s, dot(x, m.e), dot(x, m.b)) + RULE.border); if (d <= 0) return 0; } return d; }));
/** Do today's heat post hole and contact field fit inside the module's back, with the hole scaled to the module's heat? Tried at every offset along u and v and both turns. */
export function backFits(s: Shape) {
  const hole = 8.2 * Math.sqrt(s.activeCm2 / 10.61), room = (u: number, v: number, r: number) => outlineDist(s, u, v) <= -(1.5 + r), P: string[] = []; let ok = false;
  for (const flipAx of [false, true]) for (let o = -s.reach; o <= s.reach && !ok; o += 0.5) for (let o2 = -4; o2 <= 4 && !ok; o2 += 1) { const at = (a: number, b: number): [number, number] => (flipAx ? [b + o2, a + o] : [a + o, b + o2]), c = at(0, 0); if (!room(c[0], c[1], hole)) continue; if ([[hole, 9.4], [hole, -9.4], [hole + 9.2, 9.4], [hole + 9.2, -9.4]].every(([a, b]) => { const q = at(a!, b!); return room(q[0], q[1], 0); })) ok = true; }
  const n = s.core.length, side = n > 1 ? Math.min(...[...s.core.map((p, i) => { const q = s.core[(i + 1) % n]!; return Math.hypot(q[0] - p[0], q[1] - p[1]); })]) : 0, longest = n > 1 ? Math.max(...s.core.map((p, i) => { const q = s.core[(i + 1) % n]!; return Math.hypot(q[0] - p[0], q[1] - p[1]); })) : 0;
  if (!ok) P.push("post and 20 contacts do not fit side by side"); if (n === 1) P.push("no flat side for the catch, and needs a key"); else if (n === 3) P.push("no opposite sides for the two-leaf catch"); else if (longest < 14.9) P.push("sides too short for the catch"); return { ok: P.length === 0, why: P, shortestSide: rd(side) };
}
/** Today's stored 34 sockets, as this folder's modules (sharp corners, as drawn). */
export const TODAY: { s: Shape; M: Mod[] } = (() => { const k = JSON.parse(readFileSync(join(import.meta.dir, "../checks/weight/weight.json"), "utf8")).repacked.layout.sockets as any[]; return { s: shape("hexagon", 40, 0.01), M: k.map((q) => ({ p: q.p, n: q.n, e: q.e, b: cross(q.n, q.e) })) }; })();
const EX0 = cornerExcess(TODAY.s, TODAY.M), LIT = SC.filter((q) => q.margin >= RULE.edge);
/** Radial stack: today's 25 mm, changed by what the floor corners need. At most 1.0 mm may be saved, because the pin tails keep 1.16 mm at worst (structure.md section 7). */
export const stackOf = (s: Shape, M: Mod[]) => 25 + Math.max(-1, cornerExcess(s, M) - EX0);
export function row(s: Shape, M: Mod[]) {
  const emit = M.length * s.activeCm2, { Z, wrongLobe } = zonesOf(s, M), nd = needs(Z).map((x) => x.length), std = Math.round((20 * 10.61) / s.activeCm2), sv = serve(Z, std), E = light(s, M, MED, LIT), Em = sum(E.map((e, i) => e * LIT[i]!.w)) / sum(LIT.map((q) => q.w)), g = HEADS.map((w) => faceGap(s, M, w)), st = stackOf(s, M);
  return { modules: M.length, moduleCm2: rd(s.cm2, 2), size: s.describe, longestMm: rd(s.longest), emittingCm2EachModule: rd(s.activeCm2, 2), emittingCm2: rd(emit, 0), emittingSharePct: rd((100 * emit) / USABLE), largestDarkHoleMm: rd(darkHole(s, M)), scalpGapMeanMm: g.map((x) => x.meanMm), scalpGapP95Mm: g.map((x) => x.p95Mm), tiltMeanDeg: g.map((x) => x.tiltMeanDeg),
    scalpLight: { averageOfField: rd(Em, 2), leastTenthOverAverage: rd(quant(E.map((x, i) => ({ x: x / Em, w: LIT[i]!.w })), 0.1), 2), shareOverHalfAveragePct: rd((100 * sum(E.map((e, i) => (e >= Em / 2 ? LIT[i]!.w : 0)))) / sum(LIT.map((q) => q.w)), 0) },
    zonesWithAModule: NAMES.filter((n) => Z[n]!.length).length, zoneCounts: Object.fromEntries(NAMES.map((n) => [n, Z[n]!.length])), wrongLobePct: rd(100 * wrongLobe, 0), protocolsWhenFull: PROT.filter((p) => p.zones.every((z) => Z[z]!.length > 0)).length, modulesAProtocol: { least: Math.min(...nd), median: [...nd].sort((a, b) => a - b)[11], most: Math.max(...nd) }, sameLightAsToday20: { modules: std, protocols: sv.protocols, set: sv.set },
    contacts: 20 * M.length, wattsEachModuleAtTodaysBrightness: rd((1.3 * s.activeCm2) / 10.61, 2), postTargetKperW: rd((4.29 * 10.61) / s.activeCm2, 2), wholeHelmetHeatMwPerCm2: { room25: rd(24000 / emit, 0), room30: rd(18000 / emit, 0) }, back: backFits(s), stackMm: rd(st), outsideMm: [216 + 2 * st, 170 + 2 * st, 146 + st].map((x) => rd(x, 0)) };
}
/** The layout used for a case: most sockets; among equals, most zones with a module, then most protocols from today's light area. */
export function bestOf(q: Stored): Mod[] { const s = shape(q.shape, q.W), n = Math.round((20 * 10.61) / s.activeCm2), v = q.lead.map((l, i) => { const M = all(layoutOf(l)), { Z } = zonesOf(s, M); return { i, M, k: q.bySeed[i]! * 1e4 + NAMES.filter((x) => Z[x]!.length).length * 100 + serve(Z, n).protocols }; }); return v.sort((a, b) => b.k - a.k || a.i - b.i)[0]!.M; }
if (import.meta.main) {
  const c = await load(), rows: any[] = [{ id: "today, 34 stored sockets", shape: "hexagon", W: 40, ...row(TODAY.s, TODAY.M), clearance: (() => { const A = auditLayout(S, TODAY.s, { lead: TODAY.M, onMid: TODAY.M.map(() => true) }); return { leastGapMm: rd(A.leastGap, 2), leastAtBacksMm: rd(A.leastAtBacks, 1), medianAtBacksMm: rd(A.medianAtBacks, 1), tiltMedianDeg: rd(A.tiltMedian, 0), tiltMostDeg: rd(A.tiltMost, 0) }; })() }];
  for (const [id, q] of Object.entries(c)) { const s = shape(q.shape, q.W), M = bestOf(q), A = auditLayout(S, s, { lead: M, onMid: M.map(() => true) }); rows.push({ id, shape: q.shape, W: q.W, turn: q.turn, bySeed: q.bySeed, ...row(s, M), zonesBySeed: q.lead.map((l) => { const { Z } = zonesOf(s, all(layoutOf(l))); return NAMES.filter((n) => Z[n]!.length).length; }), clearance: { leastGapMm: rd(A.leastGap, 2), leastAtBacksMm: rd(A.leastAtBacks, 1), medianAtBacksMm: rd(A.medianAtBacks, 1), tiltMedianDeg: rd(A.tiltMedian, 0), tiltMostDeg: rd(A.tiltMost, 0) } }); }
  const out = { _generator: "hardware/design/module-shape/analyse.ts", _status: "Calculated on modelled heads, not measured. Working file, not a controlled document.", innerFaceCm2: rd(FACE, 0), usableFaceCm2: rd(USABLE, 0), protocols: PROT.map((p) => p.file), rows }, js = `{${Object.entries(out).map(([k, v]) => `${JSON.stringify(k)}: ${k === "rows" ? `[\n${(v as any[]).map((r) => JSON.stringify(r)).join(",\n")}\n]` : JSON.stringify(v)}`).join(",\n")}}\n`, f = join(import.meta.dir, "sweep.json");
  if (process.argv[2] === "--check") { const ok = (await Bun.file(f).text()) === js; console.log(ok ? "sweep.json reproduces" : "sweep.json DIFFERS"); process.exit(ok ? 0 : 1); }
  await Bun.write(f, js); for (const r of rows) console.log(`${r.id.padEnd(26)} ${(r.bySeed ?? []).join("/").padEnd(9)} n ${r.modules} ${r.size.padEnd(24)} emit ${r.emittingCm2} = ${r.emittingSharePct}% hole ${r.largestDarkHoleMm} gap ${r.scalpGapMeanMm.join("/")} p95 ${r.scalpGapP95Mm[1]} tilt ${r.tiltMeanDeg[1]} light ${r.scalpLight.averageOfField} ${r.scalpLight.leastTenthOverAverage} zones ${r.zonesWithAModule} wrong ${r.wrongLobePct}% prot ${r.protocolsWhenFull} std ${r.sameLightAsToday20.modules}:${r.sameLightAsToday20.protocols} stack ${r.stackMm} back ${r.clearance.leastAtBacksMm} ${r.back.why.join("; ")}`);
}
