/**
 * Checks layout45.json by other means than the search used. Writes layout45-check.json.   bun hardware/design/helmet45/structure/verify.ts [--check]
 * It reads only the written file and the module's outline points from ../module/interface.json, not the shapes and formulas the search used.
 * A. Bodies: points every 0.75 mm round each outline, at every mm of depth, against each neighbour's outline as a plain polygon. No clearance formula.
 * B. Rim: straight distance from every edge point to the rim line of ../../brain-cover/target.json, not the packer's table. Rear strip the same way.
 * C. Inner and outer face: every edge point against the inner face, and the back corners of each pocket against the shell's shield line.
 * D. Coverage: each face sample moved by a random step, the brain looked up in the atlas itself, light and body as point-in-polygon tests.
 */
import { CASES as HEADS, extended, faces } from "../../brain-cover/core";
import { rng } from "../../checks/packing/pack-core";
import { H0 } from "../../module-shape/geom";
import { finish, IF, rd, read, sum } from "./plan";

type V3 = [number, number, number]; type P2 = [number, number]; const L = read("layout45.json"), RIM = read("../../brain-cover/target.json").rim.outline as V3[], dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
interface S { id: number; p: V3; n: V3; k: V3; c: V3 } const M: S[] = L.sockets.map((s: any) => ({ id: s.id, p: s.centre, n: s.normal, k: s.cutCorner, c: s.contacts }));
const at = (m: S, x: number, y: number, r: number): V3 => [0, 1, 2].map((i) => m.p[i]! + m.k[i]! * x + m.c[i]! * y + m.n[i]! * r) as V3, local = (m: S, q: V3): V3 => { const d = sub(q, m.p); return [dot(d, m.k), dot(d, m.c), dot(d, m.n)]; };
const OUT = IF.outline.points as P2[], POCKET = IF.pocket.points as P2[];
/** Signed distance to a convex polygon, negative inside. */
const poly = (v: P2[], x: number, y: number) => { let inside = true, m = 1e9; for (let i = 0; i < v.length; i++) { const p = v[i]!, q = v[(i + 1) % v.length]!, ex = q[0] - p[0], ey = q[1] - p[1], t = Math.max(0, Math.min(1, ((x - p[0]) * ex + (y - p[1]) * ey) / (ex * ex + ey * ey))); m = Math.min(m, Math.hypot(x - p[0] - t * ex, y - p[1] - t * ey)); if (ex * (y - p[1]) - ey * (x - p[0]) < 0) inside = false; } return inside ? -m : m; };
const round = (v: P2[], step: number) => v.flatMap((p, i) => { const q = v[(i + 1) % v.length]!, n = Math.ceil(Math.hypot(q[0] - p[0], q[1] - p[1]) / step); return Array.from({ length: n }, (_, j) => [p[0] + ((q[0] - p[0]) * j) / n, p[1] + ((q[1] - p[1]) * j) / n] as P2); });
/** The outline with its five whole corners rounded by r. The interface allows at most 1; the packing took 2. */
const soft = (r: number): P2[] => { const w = IF.outline.acrossFlats / 2 - r, c = w / Math.cos(Math.PI / 6), o: P2[] = []; for (const a of [60, 120, 180, 240, 300]) for (let k = -3; k <= 3; k++) o.push([c * Math.cos((a * Math.PI) / 180) + r * Math.cos(((a + k * 10) * Math.PI) / 180), c * Math.sin((a * Math.PI) / 180) + r * Math.sin(((a + k * 10) * Math.PI) / 180)]); return [OUT[0]!, OUT[1]!, ...o]; };
// A
const gaps = (V: P2[]) => { const pairs: { a: number; b: number; all: number; deep: number }[] = [], EDGE = round(V, 0.75);
for (const a of M) for (const b of M) { if (a === b || Math.hypot(...sub(a.p, b.p)) > 90) continue; let all = 99, deep = 99; for (const [x, y] of EDGE) for (let r = -1; r <= 16.25; r += 0.75) { const [u, v, w] = local(b, at(a, x, y, r)); if (w < -1 || w > 16.25) continue; const d = poly(V, u, v); if (d < all) all = d; if (r >= 2 && w >= 2 && d < deep) deep = d; } pairs.push({ a: a.id, b: b.id, all, deep }); }
const least = pairs.reduce((m, q) => (q.all < m.all ? q : m)), deep = pairs.reduce((m, q) => (q.deep < m.deep ? q : m)); return { leastSidewaysMm: rd(least.all), between: [least.a, least.b], pairsUnder1Mm: pairs.filter((q) => q.a < q.b && Math.min(q.all, pairs.find((t) => t.a === q.b && t.b === q.a)!.all) < 0.97).length, least2mmDeepAndMoreMm: rd(deep.deep), betweenThere: [deep.a, deep.b] }; };
const sharp = gaps(OUT), one = gaps(soft(1)), two = gaps(soft(2));
// B
const toRim = (p: V3) => { const q: V3 = [p[0], Math.abs(p[1]), p[2]]; let d = 1e9; for (let i = 1; i < RIM.length; i++) { const a = RIM[i - 1]!, e = sub(RIM[i]!, a), w = sub(q, a), t = Math.max(0, Math.min(1, dot(w, e) / (dot(e, e) || 1))); d = Math.min(d, Math.hypot(w[0] - e[0] * t, w[1] - e[1] * t, w[2] - e[2] * t)); } return d; };
let rim = { mm: 99, socket: 0 }, strip = 99; for (const m of M) for (const [x, y] of round(soft(1), 0.5)) { const p = at(m, x, y, 0), d = toRim(p); if (d < rim.mm) rim = { mm: d, socket: m.id }; if (p[0] < 0) strip = Math.min(strip, Math.max(Math.abs(p[1]) - 30, -p[2] - 20)); }
// C: distance from the inner face, found here by stepping along the ray from the middle, with the face's own formula
const off = (p: V3) => H0.nearest([p[0], p[1], -p[2]]).d * (H0.f(p[0], p[1], -p[2]) < 1 ? -1 : 1);
let inn = { mm: 99, socket: 0 }, bow = { mm: -99, socket: 0 }, back = { mm: -99, socket: 0 }; const SH = IF.depth.faceToOutside - 3.5; for (const m of M) { for (const [x, y] of OUT) { const f = off(at(m, x, y, -1)); if (f < inn.mm) inn = { mm: f, socket: m.id }; const w = off(at(m, x, y, 0)); if (w > bow.mm) bow = { mm: w, socket: m.id }; } for (const [x, y] of POCKET) { const s = (Math.hypot(x, y) + 0.8) / Math.hypot(x, y), d = off(at(m, x * s, y * s, 16.25)); if (d > back.mm) back = { mm: d, socket: m.id }; } }
// D
const h = IF.outline.acrossFlats / 2 - IF.outline.border, FIELD: P2[] = [0, 1, 2, 3, 4, 5].map((i) => [(h / Math.cos(Math.PI / 6)) * Math.cos((i * Math.PI) / 3), (h / Math.cos(Math.PI / 6)) * Math.sin((i * Math.PI) / 3)]), G = extended(() => 1), R = rng(77), tot = [0, 0, 0], lit = [0, 0, 0], body = [0, 0, 0];
for (const s of G.samples) { const f = G.foot([s.p[0] + (R() - 0.5) * 5, s.p[1] + (R() - 0.5) * 5, s.p[2] + (R() - 0.5) * 5]), near = M.filter((m) => Math.hypot(...sub(m.p, f.p)) < 28).map((m) => local(m, f.p)), b = near.some(([u, v]) => poly(OUT, u, v) <= 0), l = near.some(([u, v]) => poly(FIELD, u, v) <= 0); HEADS.forEach((c, k) => { if (faces(c, f.p, f.n) !== "faces") return; tot[k]! += s.w; if (b) body[k]! += s.w; if (l) lit[k]! += s.w; }); }
const pct = (v: number[]) => Object.fromEntries(["small", "median", "large"].map((n, k) => [n, rd((100 * v[k]!) / tot[k]!, 1)])), mir = Math.max(...M.map((m) => { const t = M[L.sockets[m.id - 1].mirrorOf - 1]!; return Math.hypot(m.p[0] - t.p[0], m.p[1] + t.p[1], m.p[2] - t.p[2]); }));
const right = Math.max(...M.map((m) => Math.hypot(m.k[1] * m.n[2] - m.k[2] * m.n[1] - m.c[0], m.k[2] * m.n[0] - m.k[0] * m.n[2] - m.c[1], m.k[0] * m.n[1] - m.k[1] * m.n[0] - m.c[2])));
const js = { _generator: "hardware/design/helmet45/structure/verify.ts", _status: "Calculated from the written files, by a second method. Nothing is measured.", modules: M.length,
  bodies: { wantedMm: 1, wanted2mmDeepMm: 1.3, cornersRounded2AsThePackingTook: two, cornersRounded1AsTheInterfaceAllows: one, cornersSharp: sharp, note: "1.3 at 2 mm deep is one shared wall of 0.7 with 0.3 of clearance each side" }, rim: { leastMm: rd(rim.mm), socket: rim.socket, wanted: 5 }, rearStrip: { leastMm: rd(strip), wanted: 0 },
  innerFace: { borderReachesInsideMm: rd(-inn.mm), atSocket: inn.socket, windowCornerStandsOffMm: rd(bow.mm), atSocketToo: bow.socket }, back: { shieldLineAtMm: SH, farthestPocketCornerAtMm: rd(back.mm), socket: back.socket, leftMm: rd(SH - back.mm) }, coverage: { targetCm2: tot.map((x) => rd(x, 0)), underModulePct: pct(body), underLightPct: pct(lit), study: L.coverage.underLightPct, areaOfTheLightsCm2: rd(sum(M.map(() => (2 * Math.sqrt(3) * h * h) / 100)), 0) }, twins: { farthestApartMm: rd(mir, 3) }, key: { worstDisagreement: rd(right, 4) } };
const pass = { gapsWithCornersRounded2: two.leastSidewaysMm >= 0.95, gapsWithCornersRounded1: one.leastSidewaysMm >= 0.95, wall: sharp.least2mmDeepAndMoreMm >= 1.3, rim: js.rim.leastMm >= 4.95, strip: js.rearStrip.leastMm >= -0.1, back: js.back.leftMm > 0.5, coverage: Object.values(js.coverage.underLightPct).every((v, i) => Math.abs((v as number) - (Object.values(js.coverage.study)[i] as number)) < 1), key: right < 0.001 };
console.log(JSON.stringify({ ...js, pass }, null, 1)); await finish({ "layout45-check.json": JSON.stringify({ ...js, pass }, null, 1) + "\n" });
