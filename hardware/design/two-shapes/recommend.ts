/**
 * Heat, mass and part fit of the one-shape candidates, and the recommended layout for the redraw. Writes candidates.json and recommended-layout.json.
 *   bun hardware/design/two-shapes/recommend.ts [--check]
 * CALCULATED; nothing is measured. Heat: brain-heat.ts. Mass: the parts list of ../module-shape/weight.ts at 14 mm deep, with 24 g for the longer rim
 * (../brain-cover/results.json). Neither holds the 0.6 g a module of the slice circuit (../tile-slices).
 */
import { join } from "path";
import { readFileSync } from "fs";
import { add, cross, dot, len, outlineDist, place, RAD, sub, sum, type Mod, type Shape, type V3 } from "../module-shape/geom";
import { PROT, stackOf, TODAY, zonesOf } from "../module-shape/analyse";
import { items, neck, UNLISTED } from "../module-shape/weight";
import { solve, type Job } from "./brain-heat";
import { load } from "./brain";
import { litOn, lowTemple, pie, RIM, WHO, type Rim } from "./goal";
import { all, rd } from "./mix";
import { measure, pick } from "./measure";
import { layoutOf, pairOf } from "./pack";

export const RECOMMENDED = "new rim: hex40", CANDIDATES = ["new rim: hex40", "new rim: hex42", "new rim: hex45"];
const read = (p: string) => JSON.parse(readFileSync(join(import.meta.dir, p), "utf8")), pop = (x: number) => x.toString(2).replace(/0/g, "").length;
const STD34 = (read("../layout34/layout34.json").standard20.sockets as number[]).map((i) => i - 1), MAP34 = read("../layout34/np_socket_map_layout34.draft.json").sockets as any[], ADD = read("../brain-cover/results.json").mass, RIM_G = sum(ADD.parts.map((p: any) => p.g)) + ADD.longerRimG;
const LINE: [number, number][] = (() => { const o: [number, number][] = [[66.01, 42.3]]; for (const p of RIM) if (p[0] <= 66 && p[0] < o.at(-1)![0]) o.push([p[0], -p[2]]); return o; })();
interface Plan { id: string; W: number; s: Shape; M: Mod[]; rim: Rim; zones: string[][]; part: number[]; served: string[]; mate: number[] }
const mates = (M: Mod[]) => M.map((m) => M.findIndex((q) => len(sub(q.p, [m.p[0], -m.p[1], m.p[2]])) < 0.5));
/** The protocols whose modules today's standard 20 hold. */
const NEED34 = PROT.map((p) => MAP34.flatMap((s, i) => (s.zones.some((z: string) => p.zones.includes(z)) ? [i] : []))), SERVED = PROT.filter((_, i) => NEED34[i]!.every((k) => STD34.includes(k))).map((p) => p.file);
/** Fewest modules that hold the same protocols: the union of what those protocols name. */
const partOf = (zones: string[][]) => [...new Set(PROT.filter((p) => SERVED.includes(p.file)).flatMap((p) => zones.flatMap((z, i) => (z.some((q) => p.zones.includes(q)) ? [i] : []))))].sort((a, b) => a - b);
const servedBy = (zones: string[][], part: number[]) => PROT.filter((p) => zones.every((z, i) => !z.some((q) => p.zones.includes(q)) || part.includes(i))).map((p) => p.file);
const namesOf = (s: Shape, M: Mod[]) => { const { Z } = zonesOf(s, M); return M.map((_, i) => Object.entries(Z).filter(([, v]) => v.includes(i)).map(([n]) => n)); };
async function plan(id: string, seed = -1): Promise<Plan> {
  if (id === "today") { const M = MAP34.map((s) => ({ p: [s.xMm, s.yMm, s.zMm] as V3, n: s.normal as V3, e: s.flatDirection as V3 })).map((m): Mod => ({ ...m, b: cross(m.n, m.e) })); return { id: "today, 34 sockets", W: 40, s: TODAY.s, M, rim: "today", zones: MAP34.map((s) => s.zones), part: STD34, served: SERVED, mate: mates(M) }; }
  const q = (await load())[id]!, s = pairOf(q.a, null)[0], M0 = all(layoutOf(q.lead[seed < 0 ? pick(q) : seed]!)) as Mod[];
  // numbered front to back by the angle round the ear-to-ear line, left of a pair first
  const ang = (m: Mod) => Math.atan2(-m.p[2] - 20, m.p[0]), M = M0.slice().sort((a, b) => { const d = rd(ang(a), 3) - rd(ang(b), 3); return Math.abs(d) > 0.002 ? d : a.p[1] - b.p[1]; }), zones = namesOf(s, M), part = partOf(zones); return { id, W: +q.a.slice(3), s, M, rim: q.rim, zones, part, served: servedBy(zones, part), mate: mates(M) };
}
const litShare = (P: Plan, h: number) => P.M.map((m) => pop(litOn(P.s, m)[h]!) / pie(P.s).slices.length);
const job = (P: Plan, lit: number[], part = P.part): Job => ({ W: P.W, emitCm2: P.s.activeCm2, stackMm: P.id.startsWith("today") ? 25 : stackOf(P.s, P.M), rim: P.rim, line: LINE, part, sockets: P.M.map((m, i) => ({ p: m.p, n: m.n, zones: P.zones[i]!, lit: lit[i]! })) });
const fits = (r: Awaited<ReturnType<typeof solve>>, t: 25 | 30) => r.lines.filter((l) => (t === 25 ? l.face25 : l.face30) <= 42 && l.askW <= (t === 25 ? l.allow25 : l.allow30)).map((l) => l.name);
function mass(P: Plan) {
  const stack = P.id.startsWith("today") ? 25 : stackOf(P.s, P.M), F = P.M.map((_, i) => i), extra = [{ part: "small parts not in the lists", g: UNLISTED, at: [-20, 90] as [number, number] }, ...(P.rim === "new" ? [{ part: "longer rim and temples", g: RIM_G, at: [40, 32] as [number, number] }] : [])], f = (fitted: number[], g: boolean) => { const n = neck(items(P.s, P.M, { fitted, goggles: g, cups: g, stack, extra })); return { grams: rd(sum(items(P.s, P.M, { fitted, goggles: g, cups: g, stack, extra }).map((i) => i.g)), 0), forwardMm: n.fromEarCanals.forwardMm, skullJointNm: n.skullJointNm }; };
  return { partFit: f(P.part, true), partFitNoGogglesNoCups: f(P.part, false), everySocketFilled: f(F, true), everySocketFilledNoGogglesNoCups: f(F, false) };
}

// ── the turn of each socket ──────────────────────────────────────────────────────────────────────────────────────────
/** Least distance at 3.5 mm deep from the middle 14 mm of the flat facing `a` degrees to any other module: room for the catch, as structure.ts measures it. */
function room(s: Shape, M: Mod[], i: number, a: number) { const m = M[i]!, c = Math.cos(a * RAD), n = Math.sin(a * RAD), h = s.across / 2; let least = 99; for (let j = -8; j <= 8; j++) { const t = (j / 8) * 7, q = place(m, h * c - t * n, h * n + t * c, 3.5); M.forEach((o, k) => { if (k === i || len(sub(o.p, m.p)) > 90) return; const x = sub(q, o.p); least = Math.min(least, outlineDist(s, dot(x, o.e), dot(x, o.b))); }); } return least; }
const turn = (m: Mod, a: number): V3 => add(add([0, 0, 0], m.e, Math.cos(a * RAD)), m.b, Math.sin(a * RAD)), r4 = (v: V3) => v.map((x) => rd(x, 4)) as V3;
function sockets(P: Plan) {
  const cut: V3[] = [];
  P.M.forEach((m, i) => { const j = P.mate[i]!; if (j < i && j >= 0) { const q = cut[j]!; cut[i] = [q[0], -q[1], q[2]]; return; }
    const f = [0, 60, 120].map((a) => ({ a, r: Math.min(room(P.s, P.M, i, a), room(P.s, P.M, i, a + 180)) })).sort((x, y) => y.r - x.r || x.a - y.a)[0]!, o = [f.a + 90, f.a - 90].map((a) => turn(m, a)).sort((x, y) => x[2] - y[2] || y[0] - x[0]); cut[i] = o[0]!; });
  return P.M.map((m, i) => { const K = cut[i]!, C = cross(K, m.n), lit = litOn(P.s, m), Q = pie(P.s).slices, num = Q.map((z) => { const d = turn(m, z.angle), t = Math.atan2(dot(d, C), dot(d, K)) / RAD; return Math.floor(((t + 360) % 360) / 60) + 1; }), list = (h: number) => num.filter((_, k) => (lit[h]! >> k) & 1).sort((a, b) => a - b);
    const a = Math.atan2(dot(C, m.b), dot(C, m.e)) / RAD; return { id: i + 1, centre: m.p.map((x) => rd(x, 2)), normal: r4(m.n), cutCorner: r4(K), contacts: r4(C), mirrorOf: P.mate[i]! + 1, zones: P.zones[i]!, inPartFit: P.part.includes(i), catchRoomMm: rd(Math.min(room(P.s, P.M, i, a), room(P.s, P.M, i, a + 180))), usesSmallHeadList: lowTemple(P.s, m), slicesLit: Object.fromEntries(WHO.map((w, h) => [w, list(h)])) }; });
}
/** Seeds score nearly alike, so among those within 2 % of the best score, which is the spread between searches, the one that keeps most protocols is taken: at 30 °C, then at 25, then the better score. */
async function choose(id: string) { if (id === "today") return { P: await plan(id), seed: -1, tried: [] as any[] }; const q = (await load())[id]!, top = Math.max(...q.share), tried: any[] = []; for (let k = 0; k < q.share.length; k++) { if (q.share[k]! < 0.98 * top) continue; const P = await plan(id, k), r = await solve(job(P, P.M.map(() => 1))); tried.push({ seed: k + 1, scoreCm2: q.share[k], sockets: P.M.length, fit25: fits(r, 25).length, fit30: fits(r, 30).length, cassano30C: r.lines.find((l) => l.name.includes("Cassano"))!.face30, frontalModules: P.zones.filter((z) => z.includes("Frontal")).length }); } tried.sort((a, b) => b.fit30 - a.fit30 || b.fit25 - a.fit25 || b.scoreCm2 - a.scoreCm2); return { P: await plan(id, tried[0].seed - 1), seed: tried[0].seed as number, tried }; }
if (import.meta.main) {
  const rows: any[] = [], chosen: Record<string, Plan> = {};
  for (const id of ["today", ...CANDIDATES]) { const { P, seed, tried } = await choose(id); chosen[id] = P; const lit = litShare(P, 2), r = await solve(job(P, P.M.map(() => 1))), z = await solve(job(P, lit)), zs = await solve(job(P, litShare(P, 0)));
    const zone = (n: string) => rd(P.zones.filter((q) => q.includes(n)).length * P.s.activeCm2, 0);
    const c = r.lines.find((l) => l.name.includes("Cassano"))!, body = P.M.map((m) => ({ ...m, k: 0 as const })), leastCatchRoomMm = Math.min(...sockets(P).map((k) => k.catchRoomMm));
    rows.push({ id: P.id, seed, seedsWithin2Pct: tried, sockets: P.M.length, cover: measure([P.s, P.s], body, P.rim), leastCatchRoomMm, frontalCm2ThatWouldFitCassanoAt30: rd((c.areaCm2 * c.allow30) / c.askW, 0), emittingCm2EachModule: rd(P.s.activeCm2, 2), partFit: P.part.length, partFitProtocols: P.served.length, sameAsToday: SERVED.every((f) => P.served.includes(f)), frontalCm2: zone("Frontal"), motorCm2: zone("Motor / SMA"), vaultCm2: zone("Vault (excl. Occipital)"), fit25: fits(r, 25), fit30: fits(r, 30), fit25Slices: fits(z, 25), fit30Slices: fits(z, 30), fit25SmallHead: fits(zs, 25), fit30SmallHead: fits(zs, 30), wholeHelmetHeat: r.whole, pathKperW: r.kPerW, mass: mass(P), protocols: r.lines, protocolsWithSlicesSmallHead: zs.lines.map((l) => ({ name: l.name, totalHeatW: l.totalHeatW, face25: l.face25, face30: l.face30 })) });
    const q = rows.at(-1); console.log(q.id, q.seed, JSON.stringify(q.seedsWithin2Pct), "catch", q.leastCatchRoomMm, "cassano cm2", q.frontalCm2ThatWouldFitCassanoAt30, JSON.stringify(q.cover.underLitPct), JSON.stringify(q.cover.underBodyPct), JSON.stringify(q.cover.darkGapMm), JSON.stringify(q.cover.slicesOff), "\n", q.id, q.sockets, "part", q.partFit, q.partFitProtocols, q.sameAsToday, "F/M/V", q.frontalCm2, q.motorCm2, q.vaultCm2, "whole", JSON.stringify(q.wholeHelmetHeat), q.pathKperW, "\n  25:", q.fit25.join(", "), "\n  30:", q.fit30.join(", "), "\n  small 30:", q.fit30SmallHead.join(", "), "\n ", JSON.stringify(q.mass)); for (const l of r.lines) if (l.askW < l.allow25 * 1.4) console.log("   ", l.name, l.modules, l.areaCm2, l.askW, l.allow25, l.allow30, l.face25, l.face30, l.totalHeatW, l.electricalW); }
  // What could bring back a protocol lost at 30 °C: slices, and where Clinical draws the front zone. Tried on 40 and 45 mm; nothing here is adopted.
  const ways: any[] = []; for (const id of ["new rim: hex40", "new rim: hex45"]) { const P = chosen[id]!, show = (r: Awaited<ReturnType<typeof solve>>) => r.lines.filter((l) => /Cassano|Maiello|Parkinson/.test(l.name)).map((l) => ({ name: l.name, modules: l.modules, litCm2: l.areaCm2, face30: l.face30, neededShareOfLitArea: rd(Math.min(1, l.allow30 / l.askW)) })), base = await solve(job(P, P.M.map(() => 1))), half = await solve(job(P, litShare(P, 0))), low = P.M.map((m) => lowTemple(P.s, m)), moved = P.zones.map((z, i) => (low[i] && z.includes("Frontal") ? [...z.filter((q) => !q.startsWith("Frontal")), P.M[i]!.p[1] < 0 ? "Temporal Left" : "Temporal Right"] : z)), other = await solve(job({ ...P, zones: moved }, P.M.map(() => 1), partOf(moved)));
    ways.push({ layout: id, allLit: show(base), slicesOfTheSmallHead: show(half), lowTempleModulesCountedAsTemporal: { modulesMoved: low.filter(Boolean).length, protocols: show(other), fit30: fits(other, 30), partFit: partOf(moved).length } }); console.log(JSON.stringify(ways.at(-1))); }
  const P = chosen[RECOMMENDED]!, K = sockets(P), lay = { _generator: "hardware/design/two-shapes/recommend.ts", _status: "Calculated, not measured. A layout for the redraw, not a released socket map. The lowered temples are a trial.", frame: "mm: +x forward, +y right, +z DOWN, origin midway between the shell's ear canals. centre lies on the inner face; the module stands square to it, 14 mm deep.", module: { outline: P.s.describe, lightFieldCm2: rd(P.s.activeCm2, 2), borderMm: 2.5 }, turn: "cutCorner points from the middle of the module to its cut corner; contacts points to the flat that the contacts face, a quarter turn anticlockwise from the cut corner seen from the head, as key.svg draws it. The catches are on that flat and the opposite one.", slices: "numbered 1 to 6 anticlockwise from the cut corner, seen from the head, 60 degrees each, as in tile-slices. A slice is listed if at least half its light area faces brain on that head size. Sockets marked usesSmallHeadList use the small list on every head.", rim: "../brain-cover/target.json", keptClear: "rear strip, 30 mm each side of the middle, up to 20 mm high", sockets: K };
  const js1 = `{${["_generator", "_status"].map((k) => `${JSON.stringify(k)}: ${JSON.stringify(k === "_generator" ? "hardware/design/two-shapes/recommend.ts" : "Calculated, not measured. Watts are heat unless a name says electrical.")}`).join(",\n")},\n"waysBackAt30C": ${JSON.stringify(ways)},\n"todaysPartFitProtocols": ${JSON.stringify(SERVED)},\n"rows": [\n${rows.map((r) => JSON.stringify(r)).join(",\n")}\n]}\n`, js2 = `{${Object.entries(lay).map(([k, v]) => `${JSON.stringify(k)}: ${k === "sockets" ? `[\n${K.map((s) => JSON.stringify(s)).join(",\n")}\n]` : JSON.stringify(v)}`).join(",\n")}}\n`;
  console.log("recommended:", P.M.length, "least catch room", Math.min(...K.map((k) => k.catchRoomMm)), "part", P.part.map((i) => i + 1).join());
  let bad = false; for (const [f, t] of [["candidates.json", js1], ["recommended-layout.json", js2]] as const) { const p = join(import.meta.dir, f); if (process.argv[2] === "--check") { const ok = (await Bun.file(p).text()) === t; console.log(ok ? `${f} reproduces` : `${f} DIFFERS`); bad ||= !ok; } else await Bun.write(p, t); } process.exit(bad ? 1 : 0);
}
