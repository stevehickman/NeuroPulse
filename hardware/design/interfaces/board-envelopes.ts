/**
 * Board outlines for the large helmet, 35 tiles on seven controller boards. CALCULATED, nothing measured.
 *   bun hardware/design/interfaces/board-envelopes.ts            write board-envelopes.json and the two SVG sheets
 *   bun hardware/design/interfaces/board-envelopes.ts --check    write nothing, exit 1 if any differs
 * Units mm. 3D frame as cad/large/shape.ts (+x forward, +y right, +z up). Board drawings are laid flat: u points from the board's middle towards
 * the wiring node at the back of the head, v across it, seen from outside the helmet. Values marked (A) are assumed; board-envelopes.md lists them.
 */
import { join } from "path";
import { headOf, LARGE } from "../cad/large/shape";

type V3 = [number, number, number]; type P2 = [number, number];
const HERE = import.meta.dir, hyp = Math.hypot, RAD = Math.PI / 180;
const add = (a: V3, b: V3, k = 1): V3 => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k], sub = (a: V3, b: V3) => add(a, b, -1), dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = (a: V3): V3 => { const l = hyp(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const rd = (x: number, n = 1) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0);

const W = 40, RC = W / Math.sqrt(3), H0 = headOf(LARGE), flip = (p: V3): V3 => [p[0], p[1], -p[2]];
/** Distance from the emitting face to the bowl's outer face, to the bottom of the bowl gap and to the outer bowl. T2 depth adds 2. */
const BACK = 17.0, GAP0 = 20.5, OUTER = 26.5, BOARD = 0.8, TALL = 1.45, CLOSE_TOL = 1.58;
/** (A) Post and draw stud 12 across, with its collar; clamp boss; contact island; flex arm; tail. */
const POST_R = 8, BOSS_R = 5, CI: P2 = [24, 8], CI_OFF = 12, ARM = 10, TAIL = 10;
/** (A) A board may reach this far past its own tiles, about half the usual gap between tiles. */
const EDGE = 5;
/** Least clear flex between two rigid islands: 5 from each edge before a bend may start (REQ-BR2-03) plus 3 for the bend, which is 14 degrees at the 12.5 radius of REQ-BR2-01. 16 leaves no room on at least one board. */
const GAP = 13;
const PAN: V3 = [-1, 0, 0.12]; // direction of the node from the middle of the widest level (A): back midline, just above the edge

const TJ = await Bun.file(join(HERE, "../cad/large/tiles.json")).json(), CASE = TJ.cases.allowances;
interface T { p: V3; n: V3; e: V3 }
const TILES: T[] = CASE.sockets_mm.map((s: any) => ({ p: flip(s.p), n: flip(s.normal), e: flip(s.flat) })), BOARDS: number[][] = CASE.boards.map((b: number[]) => b.map((i) => i - 1));

// ── flat layout of each board ───────────────────────────────────────────────────────────────────────────────────────
const rot = (a: V3, b: V3) => (v: V3): V3 => { const c = dot(a, b), k = cross(a, b), s = hyp(...k); if (s < 1e-9) return v; const u = unit(k); return add(add([v[0] * c, v[1] * c, v[2] * c], cross(u, v), s), u, dot(u, v) * (1 - c)); };
const onOffset = (q: V3, t: number): V3 => { const f = H0.nearest(q).foot as V3, g = unit(H0.grad(...f) as V3); return add(f, g, t); };
const panPoint = onOffset([-96, 0, 13], BACK);
interface Flat { o: V3; n: V3; ux: V3; uy: V3; c: P2[]; ang: number[] }
function flatten(b: number[]): Flat {
  const q = b.map((i) => add(TILES[i]!.p, TILES[i]!.n, BACK)), n0 = unit(b.reduce((a, i) => add(a, TILES[i]!.n), [0, 0, 0] as V3)), m = q.reduce((a, p) => add(a, p, 1 / q.length), [0, 0, 0] as V3);
  const o = onOffset(m, BACK), n = unit(H0.grad(...(H0.nearest(o).foot as V3)) as V3), d = sub(panPoint, o), ux = unit(add(d, n, -dot(d, n))), uy = cross(n, ux);
  const c: P2[] = [], ang: number[] = [];
  b.forEach((i, k) => { const v = sub(q[k]!, o), h = Math.acos(Math.min(1, dot(n, TILES[i]!.n))) / 2, arc = hyp(...v) * (h < 1e-4 ? 1 : h / Math.sin(h)), a = dot(v, ux), w = dot(v, uy), l = hyp(a, w) || 1; c.push([(a / l) * arc, (w / l) * arc]); const e = rot(TILES[i]!.n, n)(TILES[i]!.e); ang.push(Math.atan2(dot(e, uy), dot(e, ux))); });
  void n0; return { o, n, ux, uy, c, ang };
}
const corners = (c: P2, a: number, r = RC): P2[] => [30, 90, 150, 210, 270, 330].map((k) => [c[0] + r * Math.cos(a + k * RAD), c[1] + r * Math.sin(a + k * RAD)]);
const inPoly = (p: P2, q: P2[]) => { let c = false; for (let i = 0, j = q.length - 1; i < q.length; j = i++) if (q[i]![1] > p[1] !== q[j]![1] > p[1] && p[0] < ((q[j]![0] - q[i]![0]) * (p[1] - q[i]![1])) / (q[j]![1] - q[i]![1]) + q[i]![0]) c = !c; return c; };
interface Rect { x: number; y: number; w: number; h: number; a: number }
const local = (r: Rect, p: P2): P2 => { const c = Math.cos(r.a), s = Math.sin(r.a), x = p[0] - r.x, y = p[1] - r.y; return [c * x + s * y, -s * x + c * y]; };
const rectDist = (r: Rect, p: P2) => { const q = local(r, p), dx = Math.max(0, Math.abs(q[0]) - r.w / 2), dy = Math.max(0, Math.abs(q[1]) - r.h / 2); return hyp(dx, dy); };
const rectPts = (r: Rect, step = 2): P2[] => { const nx = Math.max(1, Math.ceil(r.w / step)), ny = Math.max(1, Math.ceil(r.h / step)), o: P2[] = [], c = Math.cos(r.a), s = Math.sin(r.a); for (let i = 0; i <= nx; i++) for (let j = 0; j <= ny; j++) { const x = -r.w / 2 + (r.w * i) / nx, y = -r.h / 2 + (r.h * j) / ny; o.push([r.x + c * x - s * y, r.y + s * x + c * y]); } return o; };
const segDist = (p: P2, a: P2, b: P2) => { const d: P2 = [b[0] - a[0], b[1] - a[1]], L = d[0] ** 2 + d[1] ** 2 || 1, t = Math.max(0, Math.min(1, ((p[0] - a[0]) * d[0] + (p[1] - a[1]) * d[1]) / L)); return hyp(p[0] - a[0] - t * d[0], p[1] - a[1] - t * d[1]); };

// ── parts and areas ─────────────────────────────────────────────────────────────────────────────────────────────────
/** name, count, length, width, height over the board; sizes include leads. kind: csv = size in parts/electronic-candidates.csv; pkg = usual size of the named package (check the datasheet); allow = allowance, no part. */
type Part = [string, number, number, number, number, "csv" | "pkg" | "allow"];
const need = (parts: Part[], use: number) => { const net = sum(parts.map((p) => p[1] * (p[2] + 0.5) * (p[3] + 0.5))); return { partsMm2: rd(net, 0), fillLimit: use, boardMm2: rd(net / use, 0), tallestMm: Math.max(...parts.map((p) => p[4])) }; };
const CTRL: Part[] = [
  ["STM32G071KB, UFQFPN32", 1, 5, 5, 0.6, "pkg"], ["TCA9548A I2C switch, VQFN-24", 1, 4, 4, 1.0, "pkg"], ["TMUX1108 photodiode mux", 2, 2.6, 1.8, 0.55, "csv"], ["TMUX1208 temperature mux", 1, 2.6, 1.8, 0.55, "csv"],
  ["OPA388 amplifier, SOT-23-5", 1, 2.9, 2.8, 1.45, "pkg"], ["DG2788A gain switch", 1, 2.6, 1.8, 0.55, "csv"], ["TPS27S100 24 V switch, HTSSOP-14", 1, 5, 6.4, 1.2, "pkg"], ["SN74LVC1G27 NOR, SC70-6", 3, 2, 2.1, 1.1, "pkg"], ["SN74LVC1G11 AND, SC70-6", 1, 2, 2.1, 1.1, "pkg"],
  ["Electrode mux footprint, not fitted on T1", 2, 2.6, 1.8, 0.55, "csv"], ["Over-temperature: quad comparator, WQFN-16", 4, 3, 3, 0.8, "csv"], ["Over-temperature: test switch, SOT-23", 1, 2.9, 2.4, 1.1, "allow"], ["Over-temperature: test pulls, dual transistor SOT-363", 4, 2.2, 2.4, 1.1, "allow"], ["Over-temperature: tap buffer amplifier, SC70", 1, 2, 2.1, 1.1, "allow"], ["Ground diode, SOD-123", 1, 3.7, 1.7, 1.35, "allow"], ["Over-temperature: output driver, SC70", 1, 2, 2.1, 1.1, "csv"],
  ["0402 resistors, capacitors, diodes", 60, 1, 0.5, 0.55, "allow"], ["24 V and 3.3 V capacitors, 0805", 6, 2, 1.25, 1.25, "allow"], ["Test and programming pads", 10, 1, 1, 0, "allow"], ["Fixing points", 2, 4, 4, 0, "allow"],
];
const CTRL_NEED = need(CTRL, 0.55), OT_MM2 = sum(CTRL.filter((p) => p[0].startsWith("Over")).map((p) => p[1] * (p[2] + 0.5) * (p[3] + 0.5))) + 18 * 1.5;

// ── each controller board ───────────────────────────────────────────────────────────────────────────────────────────
interface Placed { rect: Rect; two: Rect | null; ci: Rect[]; arms: [P2, P2][]; boss: P2 }
function place(f: Flat, hex: P2[][], foreign: P2[][]): Placed {
  // Clamp boss: the own-board corner nearest the middle where three tiles meet (two for a three-tile strip), nearer the node first.
  const vs = hex.flat(), cand: { p: P2; k: number }[] = []; for (const v of vs) { const g = vs.filter((w) => hyp(w[0] - v[0], w[1] - v[1]) < 8); cand.push({ p: [sum(g.map((x) => x[0])) / g.length, sum(g.map((x) => x[1])) / g.length], k: g.length }); }
  const most = Math.max(...cand.map((c) => Math.min(3, c.k))), boss = cand.filter((c) => Math.min(3, c.k) === most).sort((a, b) => hyp(...a.p) - a.p[0] * 0.3 - (hyp(...b.p) - b.p[0] * 0.3))[0]!.p;
  const own = (p: P2) => hex.some((h) => inPoly(p, h)) || hex.some((h) => h.some((v, i) => segDist(p, v, h[(i + 1) % 6]!) < EDGE)), other = (p: P2) => foreign.some((h) => inPoly(p, h));
  // Component island: a 0.8 mm rigid rectangle between the posts, as near the middle as it fits so the farthest contact is as close as it can be, with every contact field still able to turn clear of it.
  const ciAt = (i: number, k: number): Rect => { const a = f.ang[i]! + k * 60 * RAD; return { x: f.c[i]![0] + CI_OFF * Math.cos(a), y: f.c[i]![1] + CI_OFF * Math.sin(a), w: CI[1], h: CI[0], a }; };
  const hit = (a: Rect, b: Rect) => rectPts(a).some((p) => rectDist(b, p) < GAP) || rectPts(b).some((p) => rectDist(a, p) < GAP);
  let best: { r: Rect; v: number; ks: number[] } | null = null; const umax = Math.max(...hex.flat().map((p) => p[0]));
  for (const [w, h] of [[45, 20], [50, 18], [42, 20], [46, 18], [40, 20], [50, 16], [36, 20], [40, 18], [44, 16], [36, 18], [32, 20], [30, 18], [28, 16]] as P2[]) {
    for (let u = -umax; u <= umax; u += 2) for (let v = -65; v <= 65; v += 2) for (let a = 0; a < 180; a += 15) {
      const r: Rect = { x: u, y: v, w, h, a: a * RAD }, s = w * h - Math.max(...f.c.map((c) => hyp(c[0] - u, c[1] - v))); if (best && s <= best.v) continue;
      if (f.c.some((c) => rectDist(r, c) < POST_R + 0.5) || rectDist(r, boss) < BOSS_R + 0.5) continue; const pts = rectPts(r, 4); if (!pts.every((p) => own(p) && !other(p))) continue;
      const ks = f.c.map((_, i) => { const ok = [0, 1, 2, 3, 4, 5].filter((k) => { const c = ciAt(i, k); return !hit(c, r) && rectDist(c, boss) > BOSS_R + 0.5; }); return ok.length ? ok.sort((x, y) => { const A = ciAt(i, x), B = ciAt(i, y); return hyp(A.x - u, A.y - v) - hyp(B.x - u, B.y - v); })[0]! : -1; }); if (ks.includes(-1)) continue;
      best = { r, v: s, ks };
    }
  }
  if (!best) throw new Error("no room for the component island: " + JSON.stringify({ c: f.c, boss }));
  // Where one island is too small for the parts, a second one, as near the first as it fits.
  let two: { r: Rect; v: number; ks: number[] } | null = null; const lack = CTRL_NEED.boardMm2 - best.r.w * best.r.h;
  if (lack > 0) for (const [w, h] of [[28, 18], [24, 16], [22, 14], [18, 18], [20, 12], [16, 16], [16, 14]] as P2[]) { if (w * h < lack) continue; for (let u = -umax; u <= umax; u += 2) for (let v = -65; v <= 65; v += 2) for (let a = 0; a < 180; a += 15) {
    const r: Rect = { x: u, y: v, w, h, a: a * RAD }, s = -hyp(u - best.r.x, v - best.r.y) + w * h * 0.02; if (two && s <= two.v) continue;
    if (f.c.some((c) => rectDist(r, c) < POST_R + 0.5) || rectDist(r, boss) < BOSS_R + 0.5) continue; const pts = rectPts(r, 4); if (!pts.every((p) => own(p) && !other(p)) || hit(r, best.r)) continue;
    const ks = f.c.map((_, i) => { const ok = [0, 1, 2, 3, 4, 5].filter((k) => { const c = ciAt(i, k); return !hit(c, r) && !hit(c, best!.r) && rectDist(c, boss) > BOSS_R + 0.5; }); return ok.length ? ok.sort((x, y) => { const A = ciAt(i, x), B = ciAt(i, y); return hyp(A.x - best!.r.x, A.y - best!.r.y) - hyp(B.x - best!.r.x, B.y - best!.r.y); })[0]! : -1; }); if (ks.includes(-1)) continue;
    two = { r, v: s, ks };
  } }
  const ci = (two ?? best).ks.map((k, i) => ciAt(i, k)), rc = best.r;
  // Flex arms: shortest tree over islands, contact fields and tile corners that stays clear of the posts and the boss.
  const goals: P2[] = [...ci.map((c) => [c.x, c.y] as P2), ...(two ? [[two.r.x, two.r.y] as P2] : [])], nodes: P2[] = [[rc.x, rc.y], ...goals, ...hex.flat()], cost = (a: P2, b: P2) => { if (f.c.some((c) => segDist(c, a, b) < POST_R + ARM / 2) || segDist(boss, a, b) < BOSS_R + ARM / 2) return Infinity; return hyp(a[0] - b[0], a[1] - b[1]); };
  // The last few mm into a contact field pass its own post; the field itself is clear by placement, so its own post is not tested there.
  const link = (i: number, j: number) => { const a = nodes[i]!, b = nodes[j]!, mine = [i, j].filter((k) => k >= 1 && k <= ci.length).map((k) => f.c[k - 1]!); const far = f.c.filter((c) => !mine.includes(c)); if (far.some((c) => segDist(c, a, b) < POST_R + ARM / 2) || mine.some((c) => segDist(c, a, b) < POST_R - 1.5) || segDist(boss, a, b) < BOSS_R + 1) return Infinity; return hyp(a[0] - b[0], a[1] - b[1]); }; void cost;
  const tree = new Set([0]), left = new Set(goals.map((_, i) => i + 1)), arms: [P2, P2][] = [];
  while (left.size) {
    const D = nodes.map((_, i) => (tree.has(i) ? 0 : Infinity)), P = nodes.map(() => -1), done = new Set<number>();
    for (;;) { let u = -1; for (let i = 0; i < nodes.length; i++) if (!done.has(i) && D[i]! < (u < 0 ? Infinity : D[u]!)) u = i; if (u < 0) break; done.add(u); for (let j = 0; j < nodes.length; j++) if (!done.has(j)) { const d = D[u]! + link(u, j); if (d < D[j]!) { D[j] = d; P[j] = u; } } }
    const t = [...left].sort((a, b) => D[a]! - D[b]!)[0]!; if (D[t] === Infinity) throw new Error("a contact field cannot be reached"); for (let k = t; !tree.has(k); k = P[k]!) { arms.push([nodes[P[k]!]!, nodes[k]!]); tree.add(k); left.delete(k); if (P[k]! < 0) break; }
    tree.add(t); left.delete(t);
  }
  return { rect: rc, two: two ? two.r : null, ci, arms, boss };
}
/** Outline of the whole board by scan on a 0.5 mm grid, then simplified. */
function outline(pl: Placed): { area: number; box: P2; poly: P2[]; hullMm2: number; off: P2 } {
  const shapes = [pl.rect, ...(pl.two ? [pl.two] : []), ...pl.ci], inside = (p: P2) => shapes.some((r) => rectDist(r, p) < 1e-6) || pl.arms.some(([a, b]) => segDist(p, a, b) < ARM / 2), g = 0.5;
  const pts = [...shapes.flatMap((r) => rectPts(r, 50)), ...pl.arms.flat()], x0 = Math.min(...pts.map((p) => p[0])) - 7, y0 = Math.min(...pts.map((p) => p[1])) - 7, nx = Math.ceil((Math.max(...pts.map((p) => p[0])) + 7 - x0) / g), ny = Math.ceil((Math.max(...pts.map((p) => p[1])) + 7 - y0) / g);
  const on = Array.from({ length: nx + 1 }, (_, i) => Array.from({ length: ny + 1 }, (_, j) => inside([x0 + i * g, y0 + j * g]))), at = (i: number, j: number) => !!on[i]?.[j];
  let n = 0, a = Infinity, b = -Infinity, c = Infinity, d = -Infinity; for (let i = 0; i <= nx; i++) for (let j = 0; j <= ny; j++) if (on[i]![j]) { n++; a = Math.min(a, i); b = Math.max(b, i); c = Math.min(c, j); d = Math.max(d, j); }
  // Trace cell edges with the board on the left; keep the longest loop (the others are holes, drawn from the shapes).
  const next = new Map<string, P2[]>(), put = (p: P2, q: P2) => { const k = p.join(); next.set(k, [...(next.get(k) ?? []), q]); };
  for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) if (at(i, j)) { if (!at(i, j - 1)) put([i, j], [i + 1, j]); if (!at(i + 1, j)) put([i + 1, j], [i + 1, j + 1]); if (!at(i, j + 1)) put([i + 1, j + 1], [i, j + 1]); if (!at(i - 1, j)) put([i, j + 1], [i, j]); }
  let loop: P2[] = []; while (next.size) { const s = next.keys().next().value as string, L: P2[] = []; let k = s; do { const v = next.get(k)!, q = v.pop()!; if (!v.length) next.delete(k); L.push(q); k = q.join(); } while (k !== s && next.has(k)); if (L.length > loop.length) loop = L; }
  const simp = (P: P2[], e: number): P2[] => { if (P.length < 3) return P; let m = 0, k = 0; for (let i = 1; i < P.length - 1; i++) { const q = segDist(P[i]!, P[0]!, P.at(-1)!); if (q > m) { m = q; k = i; } } return m > e ? [...simp(P.slice(0, k + 1), e).slice(0, -1), ...simp(P.slice(k), e)] : [P[0]!, P.at(-1)!]; };
  const h = Math.floor(loop.length / 2), e = 1.7, poly = [...simp(loop.slice(0, h + 1), e).slice(0, -1), ...simp([...loop.slice(h), loop[0]!], e).slice(0, -1)].map((p) => [rd(x0 + (p[0] - 0.5) * g), rd(y0 + (p[1] - 0.5) * g)] as P2);
  return { area: n * g * g, box: [(b - a + 1) * g, (d - c + 1) * g], poly, hullMm2: 0, off: [x0, y0] };
}
/** A flat rectangle resting on the bowl at its middle, with its underside `at` from the emitting face: how far each corner stands off the curve, and the least room to the outer bowl above the parts. */
function sits(c: V3, n: V3, ax: V3, w: number, h: number, at: number, top = BOARD + TALL) {
  const ay = cross(n, ax); let lift = 0, room = 99; for (let i = -4; i <= 4; i++) for (let j = -4; j <= 4; j++) { const p = add(add(add(c, n, at - BACK), ax, (w / 2) * (i / 4)), ay, (h / 2) * (j / 4)); lift = Math.max(lift, H0.nearest(p).d - at); room = Math.min(room, OUTER - H0.nearest(add(p, n, top)).d); } return { cornerStandOffMm: rd(lift, 2), roomToOuterBowlMm: rd(room, 2), roomWorstCaseMm: rd(room - CLOSE_TOL, 2) };
}
const tailLen = (a: V3, b: V3) => { let L = 0, q = onOffset(a, BACK); for (let i = 1; i <= 60; i++) { const r = onOffset(add(a, sub(b, a), i / 60), BACK); L += hyp(...sub(r, q)); q = r; } return L; };

const flats = BOARDS.map(flatten);
function controllers() {
  return BOARDS.map((b, k) => {
    const f = flats[k]!, hex = f.c.map((c, i) => corners(c, f.ang[i]!)), foreign: P2[][] = TILES.map((_, i) => i).filter((i) => !b.includes(i)).map((i) => { const q = add(TILES[i]!.p, TILES[i]!.n, BACK), v = sub(q, f.o), hh = Math.acos(Math.max(-1, Math.min(1, dot(f.n, TILES[i]!.n)))) / 2; if (hh > 50 * RAD) return null; const arc = hyp(...v) * (hh < 1e-4 ? 1 : hh / Math.sin(hh)), a = dot(v, f.ux), w = dot(v, f.uy), l = hyp(a, w) || 1, e = rot(TILES[i]!.n, f.n)(TILES[i]!.e); return corners([(a / l) * arc, (w / l) * arc], Math.atan2(dot(e, f.uy), dot(e, f.ux))); }).filter((x): x is P2[] => !!x);
    // Mirror pairs: boards 5 and 7 are drawn from 4 and 6 so that both hands match exactly.
    const mir = k === 4 || k === 6 ? k - 1 : -1; let pl: Placed; if (mir >= 0) { const m = cached[mir]!, r = (q: Rect): Rect => ({ ...q, y: -q.y, a: -q.a }), idx = b.map((i) => BOARDS[mir]!.findIndex((j) => CASE.sockets_mm[j].mirror === i + 1)); pl = { rect: r(m.rect), two: m.two ? r(m.two) : null, ci: idx.map((i) => r(m.ci[i]!)), arms: m.arms.map((a) => a.map((p) => [p[0], -p[1]] as P2) as [P2, P2]), boss: [m.boss[0], -m.boss[1]] }; } else pl = place(f, hex, foreign); cached[k] = pl;
    const out = outline(pl), c3 = onOffset(add(add(f.o, f.ux, pl.rect.x), f.uy, pl.rect.y), BACK), n3 = unit(H0.grad(...(H0.nearest(c3).foot as V3)) as V3), ax0 = add(add([0, 0, 0], f.ux, Math.cos(pl.rect.a)), f.uy, Math.sin(pl.rect.a)), ax = unit(add(ax0, n3, -dot(ax0, n3)));
    // Laying a curved group flat stretches it: compare neighbour spacing on the surface and on the drawing.
    let strain = 0; for (let i = 0; i < b.length; i++) for (let j = 0; j < i; j++) { const P = add(TILES[b[i]!]!.p, TILES[b[i]!]!.n, BACK), Q = add(TILES[b[j]!]!.p, TILES[b[j]!]!.n, BACK), t = Math.acos(Math.min(1, dot(TILES[b[i]!]!.n, TILES[b[j]!]!.n))) / 2, d = hyp(...sub(P, Q)) * (t < 1e-4 ? 1 : t / Math.sin(t)); if (d < 62) strain = Math.max(strain, Math.abs(d - hyp(f.c[i]![0] - f.c[j]![0], f.c[i]![1] - f.c[j]![1]))); }
    let near = 1e9; for (let u = -70; u <= 70; u++) for (let v = -70; v <= 70; v++) near = Math.min(near, Math.max(...f.c.map((c) => hyp(c[0] - u, c[1] - v)))); const reach = Math.max(...pl.ci.map((c) => hyp(c.x - pl.rect.x, c.y - pl.rect.y) + CI[0] / 2)), island = pl.rect.w * pl.rect.h + (pl.two ? pl.two.w * pl.two.h : 0);
    return { board: k + 1, tiles: b.map((i) => i + 1), hand: ["own mirror", "own mirror", "own mirror", "right, mirror of 5", "left, mirror of 4", "right, mirror of 7", "left, mirror of 6"][k], outlineBoxMm: out.box.map((x) => rd(x, 0)), boardAreaCm2: rd(out.area / 100), componentIslandMm: [pl.rect.w, pl.rect.h], secondIslandMm: pl.two ? [pl.two.w, pl.two.h] : null, secondIsland: pl.two ? { u: rd(pl.two.x), v: rd(pl.two.y), angleDeg: rd(pl.two.a / RAD, 0) } : null, islandMm2: island, needMm2: CTRL_NEED.boardMm2, islandFillPct: rd((100 * CTRL_NEED.partsMm2) / island, 0), fits: island >= CTRL_NEED.boardMm2, islandCentre: [rd(pl.rect.x), rd(pl.rect.y)], islandAngleDeg: rd(pl.rect.a / RAD, 0), farthestContactMm: rd(reach, 0), leastPossibleReachToSocketCentreMm: rd(near, 0), flatVersusCurvedMm: rd(strain), tailLengthMm: rd(tailLen(c3, panPoint) , 0),
      islandOnBowlFace: sits(c3, n3, ax, pl.rect.w, pl.rect.h, BACK), islandOnTopOfClampStation: sits(c3, n3, ax, pl.rect.w, pl.rect.h, GAP0), contactIslands: pl.ci.map((c, i) => ({ socket: b[i]! + 1, u: rd(c.x), v: rd(c.y), angleDeg: rd((c.a / RAD) % 360, 0) })), posts: f.c.map((c) => c.map((x) => rd(x))), clampBoss: pl.boss.map((x) => rd(x)), outline: out.poly, _pl: pl, _hex: hex };
  });
}
const cached: Placed[] = [];

// ── clamp plates: one shape or seven? ───────────────────────────────────────────────────────────────────────────────
function plates() {
  const g = BOARDS.map((b) => { const c = b.map((i) => add(TILES[i]!.p, TILES[i]!.n, BACK)), m = c.reduce((a, p) => add(a, p, 1 / c.length), [0, 0, 0] as V3), n = unit(b.reduce((a, i) => add(a, TILES[i]!.n), [0, 0, 0] as V3)), u = unit(cross(n, [0, 1, 0.01])), w = cross(n, u); return c.map((p) => { const d = sub(p, m), h = dot(d, n); return { h, x: dot(d, u), y: dot(d, w), r2: Math.max(0, dot(d, d) - h * h) }; }); });
  const fit = (R: number, q: (typeof g)[number]) => { let e = q.map((t) => t.h + t.r2 / (2 * R)); for (let it = 0; it < 60; it++) { const m = sum(e) / e.length; e = e.map((v) => v - m); for (const k of ["x", "y"] as const) { const b = sum(q.map((t, i) => t[k] * e[i]!)) / (sum(q.map((t) => t[k] ** 2)) || 1); e = e.map((v, i) => v - b * q[i]![k]); } } return e; };
  const half = (e: number[]) => (Math.max(...e) - Math.min(...e)) / 2, search = (qs: (typeof g)) => { let R = 0, best = 1e9; for (let k = 60; k <= 400; k++) { const w = Math.max(...qs.map((q) => half(fit(k, q)))); if (w < best - 1e-9) { best = w; R = k; } } return { R, best }; };
  const all = search(g), own = g.map((q) => search([q])), steps = (s: number) => { const v = g.flatMap((q) => { const e = fit(all.R, q), mid = (Math.max(...e) + Math.min(...e)) / 2; return e.map((x) => x - mid); }); return { stepMm: s, lengths: new Set(v.map((x) => Math.round(x / s))).size, leftOverMm: rd(Math.max(...v.map((x) => Math.abs(x - Math.round(x / s) * s))), 2) }; };
  // Plan: can one five-tile outline serve boards 3 to 7? Best rigid match of the tile centres, either hand, every pairing.
  const perms = (n: number): number[][] => (n === 1 ? [[0]] : perms(n - 1).flatMap((p) => Array.from({ length: n }, (_, i) => [...p.slice(0, i), n - 1, ...p.slice(i)]))), P5 = perms(5);
  const match = (a: P2[], b: P2[], flipOk: boolean) => { const cen = (q: P2[]) => { const m = [sum(q.map((p) => p[0])) / q.length, sum(q.map((p) => p[1])) / q.length]; return q.map((p) => [p[0] - m[0]!, p[1] - m[1]!] as P2); }, A = cen(a); let best = 1e9; for (const f of flipOk ? [1, -1] : [1]) { const B = cen(b).map((p) => [p[0], f * p[1]] as P2); for (const o of P5) { let c = 0, s = 0; for (let i = 0; i < 5; i++) { const p = B[o[i]!]!, q = A[i]!; c += p[0] * q[0] + p[1] * q[1]; s += p[0] * q[1] - p[1] * q[0]; } const t = Math.atan2(s, c), w = Math.max(...A.map((q, i) => { const p = B[o[i]!]!; return hyp(Math.cos(t) * p[0] - Math.sin(t) * p[1] - q[0], Math.sin(t) * p[0] + Math.cos(t) * p[1] - q[1]); })); best = Math.min(best, w); } } return best; };
  const five = [2, 3, 4, 5, 6], plan = five.flatMap((i, a) => five.slice(a + 1).map((j) => ({ boards: [i + 1, j + 1], sameHandMm: rd(match(flats[i]!.c, flats[j]!.c, false)), eitherHandMm: rd(match(flats[i]!.c, flats[j]!.c, true)) })));
  return { sharedRadiusMm: all.R, sharedRadiusMissMm: rd(all.best, 2), ownSphere: own.map((o, k) => ({ board: k + 1, tiles: BOARDS[k]!.length, bestRadiusMm: o.R, missMm: rd(o.best, 2) })), plungerLengthsOnSharedCurve: [steps(0.5), steps(1)], planMatchFiveTileBoards: plan, tileCounts: BOARDS.map((b) => b.length) };
}

// ── the other boards: proposed outlines and first area checks ───────────────────────────────────────────────────────
interface Other { id: string; name: string; outline: P2 | "hexagon"; areaMm2?: number; sides: number; thickness: number; form: string; heightTop: number | string; heightBottom: number | string; use: number; parts: Part[]; mount: string; connectors: string; keepOut: string; status: string }
const hexArea = (w: number) => (Math.sqrt(3) / 2) * w * w, c0402 = (n: number, note = ""): Part => [`0402 resistors and capacitors${note}`, n, 1, 0.5, 0.55, "allow"];
const driver = (strings: number, fets: number): Part[] => [["Tile MCU, UFQFPN20", 1, 3, 3, 0.6, "csv"], ["TPS92612 string regulator, SOT-23-5", strings, 2.9, 2.8, 1.45, "pkg"], ["Low-side switch, 1.0 × 0.6", fets, 1, 0.6, 0.36, "csv"], ["TLV7012 average-current trip, WSON", fets, 2, 2, 0.8, "csv"], ["24 V capacitor, 1210", 2, 3.2, 2.5, 2.5, "allow"], ["Sense resistor, 0603", strings, 1.6, 0.8, 0.5, "allow"], c0402(26)];
const OTHERS: Other[] = [
  { id: "TILE-LED", name: "Tile light board, all tile types", outline: "hexagon", areaMm2: hexArea(37), sides: 1, thickness: 0.2, form: "Flex, curved to 87 mm", heightTop: 2.25, heightBottom: 0, use: 0.97, parts: [["LED 3.5 × 2.8 on a 3.80 mm lattice, 90 sites", 90, 3.3, 2.79, 0.8, "csv"], ["VEMD4080 photodiode, site 0", 1, 2, 1.25, 0.7, "csv"]], mount: "Bonded to the tile's front ledge; middle of the lattice on the tile axis", connectors: "Flex tongue to the driver board", keepOut: "Whole face is optical. No other part fits between the LEDs", status: "Lattice specified; layers, copper and thickness open (OI-HEXTILE-12)" },
  { id: "TILE-DRV-A", name: "Tile driver board, T1-A (7 strings)", outline: [22, 14], sides: 1, thickness: 0.8, form: "Flat", heightTop: 2.7, heightBottom: 0, use: 0.6, parts: driver(7, 2), mount: "Cavity in the tile back", connectors: "Flex to the light board and to the 20 pads", keepOut: "The heat post wants the same middle, see §4", status: "Outline not settled; cavity depth 3.5 belongs to the retired tile" },
  { id: "TILE-DRV-C", name: "Tile driver board, T1-C (3 channels, 7 strings at 30 sites each)", outline: [22, 14], sides: 1, thickness: 0.8, form: "Flat", heightTop: 2.7, heightBottom: 0, use: 0.6, parts: driver(7, 3), mount: "As T1-A", connectors: "As T1-A", keepOut: "As T1-A", status: "String count for T1-C assumed equal to T1-A" },
  { id: "TILE-DRV-B", name: "Tile driver board, T1-B (about 4 strings)", outline: [22, 14], sides: 1, thickness: 0.8, form: "Flat", heightTop: 2.7, heightBottom: 0, use: 0.6, parts: driver(4, 2), mount: "As T1-A", connectors: "As T1-A, and two electrodes", keepOut: "Two electrode pods", status: "Not a T1 part while EEG is in the net" },
  { id: "TILE-RING", name: "Tile driver board, ring form round a 12 mm post (concept)", outline: "hexagon", areaMm2: hexArea(35) - Math.PI * 49 - 24 * 9, sides: 1, thickness: 0.8, form: "Flat", heightTop: 2.7, heightBottom: 0, use: 0.6, parts: driver(7, 3), mount: "Three bosses inside the tile wall", connectors: "20 pads on the same board, 12 mm off the middle", keepOut: "Post, contact field, seal band", status: "Concept of this session" },
  { id: "BLANK", name: "Blanking plug insert", outline: [20, 6], sides: 2, thickness: 0.8, form: "Flat", heightTop: 0.6, heightBottom: 0, use: 0.6, parts: [["Contact pad", 2, 1.6, 1.6, 0, "pkg"], ["1 kΩ, 0402", 1, 1, 0.5, 0.55, "allow"]], mount: "Overmoulded; pads at the SEAT# and PGND places", connectors: "Two gold pads", keepOut: "None", status: "Decided in principle; pad places open (OI-SHELL2-15)" },
  { id: "NODE", name: "Wiring node (PAN)", outline: [60, 20], sides: 2, thickness: 1.6, form: "Flat", heightTop: 6, heightBottom: 4, use: 0.6, parts: [["Tail connector, 14 way at 0.5 mm", 8, 10, 4, 2, "allow"], ["Rear boss contacts, 68 at 2.0 mm in four rows", 1, 38, 12, 6, "allow"], ["TCA9548A, VQFN-24", 2, 4, 4, 1, "pkg"], ["PCA9615, TSSOP-10", 2, 3, 4.9, 1.1, "pkg"], ["Fluxgate converter", 1, 5, 5, 1, "allow"], ["Link to the EEG board, 20 way", 1, 11, 4, 2, "allow"], c0402(40), ["Bulk capacitor, 1210", 3, 3.2, 2.5, 2.5, "allow"], ["Fixing points", 2, 5, 5, 0, "allow"]], mount: "Two bosses on the inner bowl at the back midline; the boss contacts are its datum", connectors: "Tails on the inner side, boss contacts on the outer side", keepOut: "Coils; no loop round the bowl", status: "No document owns it" },
  { id: "EEG", name: "EEG amplifier board, nine channels, two ADS1299", outline: [60, 20], sides: 2, thickness: 1.0, form: "Flat", heightTop: 1.5, heightBottom: 2.5, use: 0.55, parts: [["ADS1299, TQFP-64 with leads", 2, 12, 12, 1.2, "pkg"], ["Input resistor, capacitors and clamp per channel", 11, 4, 3, 1, "allow"], ["Reference and supply capacitors, 0805", 14, 2, 1.25, 1.25, "allow"], ["Low-noise regulator, SOT-23-5", 3, 2.9, 2.8, 1.45, "allow"], ["Return-electrode and guard amplifier, SOIC-8", 1, 5, 6, 1.75, "allow"], ["Clock, 3.2 × 2.5", 1, 3.2, 2.5, 1, "allow"], ["Net connector, 16 way", 1, 25, 6, 2.5, "allow"], ["Link to the node, 20 way", 1, 11, 4, 2, "allow"], c0402(40), ["Fixing points", 2, 5, 5, 0, "allow"]], mount: "On standoffs inboard of the node", connectors: "Net connector towards the wearer's neck edge", keepOut: "LED supply pairs, tail bundle, any clock but its own", status: "Two chips decided 2026-12-26; chip open (OI-EEGNET-29)" },
  { id: "HUB", name: "Hub board", outline: [100, 64], sides: 2, thickness: 1.6, form: "Flat", heightTop: 14, heightBottom: 4, use: 0.5, parts: [
    ["STM32N657, 264-ball, 14 × 14", 1, 14, 14, 1.2, "pkg"], ["eMMC, 11.5 × 13", 1, 13, 11.5, 1, "csv"], ["STM32G071RB, LQFP64 with leads", 1, 12, 12, 1.6, "pkg"], ["Radio module and its antenna space", 1, 20, 14, 2.2, "allow"], ["PD controller, 4 × 4", 1, 4, 4, 1, "csv"], ["USB-C receptacle", 1, 9, 8, 3.3, "pkg"], ["USB and port filters (EMF L5)", 7, 6, 5, 2, "allow"],
    ["24 V boost: controller", 1, 6.5, 6.4, 1.2, "pkg"], ["24 V boost: two switches", 2, 6, 5, 1, "allow"], ["24 V boost: coil", 1, 11, 11, 6, "allow"], ["24 V boost: capacitors, 1210", 10, 3.2, 2.5, 2.5, "allow"], ["Inrush and vault feed switches", 2, 5, 6.4, 1.2, "pkg"], ["Store charger and discharge resistor", 1, 12, 10, 2.5, "allow"],
    ["Power-loss sense and fast output cut", 1, 10, 8, 1.5, "allow"], ["3.3 V, 1.8 V and core supplies with coils", 4, 8, 8, 2, "allow"], ["Inverting buffers and pulls for ten enables", 10, 2, 2.1, 1.1, "pkg"], ["Codec and two headphone amplifiers", 3, 4, 4, 0.8, "csv"], ["Bone-conduction driver", 1, 5, 5, 1, "allow"],
    ["Stimulation converter and output stage, two", 2, 14, 10, 2, "allow"], ["Isolators, wide SOIC-16", 4, 10.3, 10.3, 2.65, "pkg"], ["Isolated supply", 2, 12.8, 10.3, 2.65, "pkg"], ["Coil drivers, HSOP-20", 3, 16, 14, 3.5, "pkg"], ["Vibration amplifier", 1, 3, 3, 1, "allow"], ["Impedance sense and protection", 1, 14, 10, 1.5, "allow"], ["Heart-sensor and nasal light-sensor amplifiers", 1, 10, 8, 1.5, "allow"], ["Nasal light drivers", 1, 8, 6, 1.5, "allow"],
    ["Accessory connectors: audio ×2, goggles ×2, nasal, clip, pads, vibration", 8, 10, 8, 5, "allow"], ["Rear boss mate, 68 contacts", 1, 40, 14, 8, "allow"], ["Fan, LED and debug headers", 4, 6, 4, 4, "allow"], c0402(260), ["Fixing points", 4, 7, 7, 0, "allow"]], mount: "Four screws to the hub housing; the boss mate is the datum", connectors: "USB-C and accessory ports on the lower and side edges, boss mate towards the head", keepOut: "Antenna end; isolation gap round the patient outputs (width missing, OI-PWRSRC-10); heatsink over the boost", status: "Concept outline. The 22 F store (12.5 × 40) lies beside the board, not on it. No document gives a size" },
  { id: "GOG", name: "Goggle board, one per side, 12 drive channels", outline: [45, 9], sides: 2, thickness: 0.8, form: "Flat in the arm, flex tail to the lens", heightTop: 1.6, heightBottom: 1.2, use: 0.55, parts: [["PCA9957 driver, 5 × 5", 1, 5, 5, 1, "csv"], ["Hardware current limit", 1, 6, 5, 1.45, "allow"], ["DRV5032 seat sensor, SOT-23", 1, 2.9, 2.4, 1.1, "pkg"], ["Eye-open sensor", 1, 4, 3, 1.2, "allow"], ["Supply switch", 1, 3, 3, 1, "allow"], ["Lens and hub connectors", 2, 9, 4, 1.5, "allow"], c0402(24)], mount: "Slot in the arm", connectors: "Lens flex at the front, cable at the back", keepOut: "8 mm from the lens magnets except the seat sensor", status: "Concept; arm size missing. Lens LEDs have no part" },
  { id: "NASAL", name: "Nasal probe tip flex, one per side", outline: [16, 6], sides: 1, thickness: 0.2, form: "Flex", heightTop: 1.6, heightBottom: 0, use: 0.6, parts: [["Light sources, 660 and 808 nm", 2, 3.5, 2.8, 0.8, "allow"], ["Photodiode", 1, 2, 1.25, 0.7, "allow"], ["Reference LED, 0603", 1, 1.6, 0.8, 0.6, "allow"], ["Temperature sensor, 0402", 1, 1, 0.5, 0.55, "allow"]], mount: "Inside the tip", connectors: "Soldered cable", keepOut: "Optical window", status: "Concept; the tip has no size (OI-NASAL-09)" },
  { id: "CLIP", name: "Ear clip heart-sensor flex", outline: [12, 7], sides: 1, thickness: 0.2, form: "Flex", heightTop: 1.2, heightBottom: 0, use: 0.6, parts: [["Light source", 1, 2, 1.25, 0.8, "allow"], ["Photodiode", 1, 2, 1.8, 0.6, "allow"], ["Plug identity", 1, 3, 3, 1, "allow"], c0402(4)], mount: "One jaw of the clip", connectors: "Soldered cable", keepOut: "Stimulation pads and A1/A2 pads", status: "Concept (OI-VNSCLIP-03)" },
  { id: "PLUGS", name: "Pad, vibration and net plug boards", outline: [22, 8], sides: 1, thickness: 0.8, form: "Flat", heightTop: 1.5, heightBottom: 0, use: 0.6, parts: [["Identity chip or resistor", 1, 3, 3, 1, "allow"], ["Clamp", 2, 2, 1.3, 1, "allow"], c0402(6)], mount: "In the plug", connectors: "The plug contacts", keepOut: "None", status: "Concept; audio cups need no board (REQ-AUDIO-04a)" },
  { id: "TESTER", name: "Owner's module tester", outline: [70, 50], sides: 1, thickness: 1.6, form: "Flat, under a socket with an 87 mm seat", heightTop: 4, heightBottom: 2, use: 0.5, parts: [["USB-C receptacle, USB 2.0", 1, 9, 8, 3.3, "pkg"], ["MCU with USB, LQFP48", 1, 9, 9, 1.6, "allow"], ["3.3 V supply", 1, 8, 6, 1.5, "allow"], ["Socket contacts, 20 at 2.0 mm", 1, 24, 8, 2.3, "allow"], ["Seat and contact-resistance test", 1, 12, 10, 1.5, "allow"], ["Temperature and photodiode reading", 1, 10, 8, 1.5, "allow"], ["Good and replace lights", 2, 3.2, 1.6, 1, "allow"], ["Protection", 1, 6, 4, 1, "allow"], c0402(50), ["Fixing points", 4, 7, 7, 0, "allow"]], mount: "Four screws; the socket seat is the datum", connectors: "USB-C on one short edge", keepOut: "No 24 V supply is fitted, so the lights in a module cannot be driven", status: "Kind decided 2026-12-26; design in P9" },
];
function others() {
  return OTHERS.map((o) => { const face = o.outline === "hexagon" ? o.areaMm2! : o.outline[0] * o.outline[1], n = need(o.parts, o.use), have = face * o.sides; return { id: o.id, name: o.name, outlineMm: o.outline, faceMm2: rd(face, 0), sidesUsed: o.sides, thicknessMm: o.thickness, form: o.form, heightTopMm: o.heightTop, heightBottomMm: o.heightBottom, ...n, fillPct: rd((100 * n.partsMm2) / have, 0), fits: n.boardMm2 <= have, mount: o.mount, connectors: o.connectors, keepOut: o.keepOut, status: o.status, parts: o.parts }; });
}
/** Flat boards at the back of the helmet: how far a flat rectangle's corners stand from the curve there. */
function rearFit() {
  const at = (z: number, off: number, w: number, h: number) => { const f = H0.ray([-1, 0, 0], z) as V3, n = unit(H0.grad(...f) as V3), y: V3 = [0, 1, 0], v = cross(n, y); let m = -99, l = 99; for (let i = -6; i <= 6; i++) for (let j = -6; j <= 6; j++) { const d = H0.nearest(add(add(add(f, n, off), y, (w / 2) * (i / 6)), v, (h / 2) * (j / 6))).d - off; m = Math.max(m, d); l = Math.min(l, d); } return rd(m - l); };
  return { hub100x64: { at: "outside of the shell, middle 45 above the ear canals", cornerGapMm: at(45, 32, 100, 64) }, hub80x64: { cornerGapMm: at(45, 32, 80, 64) }, node60x20: { at: "bowl gap, 13 above the ear canals", cornerGapMm: at(13, BACK, 60, 20) }, room: "no tile covers the 60 × 20 strip at the back, so the depth from inner face to outer bowl is 26.5" };
}

// ── drawings ────────────────────────────────────────────────────────────────────────────────────────────────────────
const esc = (s: string) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;");
function sheet(cs: ReturnType<typeof controllers>) {
  const k = 2.6, cw = 440, ch = 470, s: string[] = []; const pt = (p: P2, ox: number, oy: number) => `${rd(ox + p[0] * k)},${rd(oy - p[1] * k)}`;
  cs.forEach((c, i) => {
    const col = i % 3, row = Math.floor(i / 3), hx = c._hex.flat(), mx = (Math.max(...hx.map((p) => p[0])) + Math.min(...hx.map((p) => p[0]))) / 2, my = (Math.max(...hx.map((p) => p[1])) + Math.min(...hx.map((p) => p[1]))) / 2, ox = 20 + cw * col + cw / 2 - mx * k, oy = 90 + ch * row + ch / 2 + my * k, P = (p: P2) => pt(p, ox, oy);
    s.push(`<text x="${30 + cw * col}" y="${84 + ch * row}" class="h">Board ${c.board}: ${c.tiles.length} tiles, box ${c.outlineBoxMm[0]} × ${c.outlineBoxMm[1]} mm</text><text x="${30 + cw * col}" y="${101 + ch * row}">Island ${c.componentIslandMm[0]} × ${c.componentIslandMm[1]}${c.secondIslandMm ? ` and ${c.secondIslandMm[0]} × ${c.secondIslandMm[1]}` : ""} mm, ${c.islandFillPct} % filled, tail ${c.tailLengthMm} mm</text>`);
    c._hex.forEach((h, j) => { s.push(`<polygon points="${h.map(P).join(" ")}" fill="#f4f1ea" stroke="#a8a194"/>`); void j; });
    const R = (r: Rect) => [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([a, b]) => { const x = (a! * r.w) / 2, y = (b! * r.h) / 2; return P([r.x + Math.cos(r.a) * x - Math.sin(r.a) * y, r.y + Math.sin(r.a) * x + Math.cos(r.a) * y]); }).join(" ");
    for (const [a, b] of c._pl.arms) { const [x1, y1] = P(a).split(","), [x2, y2] = P(b).split(","); s.push(`<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="#f0b35e" stroke-width="${ARM * k}" stroke-linecap="round"/>`); }
    for (const r of [c._pl.rect, ...(c._pl.two ? [c._pl.two] : [])]) s.push(`<polygon points="${R(r)}" fill="#2e7d4f"/>`); c._pl.ci.forEach((r) => s.push(`<polygon points="${R(r)}" fill="#6bb187"/>`)); s.push(`<polygon points="${c.outline.map(P).join(" ")}" fill="none" stroke="#222" stroke-width="1.2"/>`);
    c.posts.forEach((q, j) => { const [x, y] = P(q as P2).split(","); s.push(`<circle cx="${x}" cy="${y}" r="${6 * k}" fill="#d9dde3" stroke="#59636e"/><text x="${x}" y="${+y! + 4}" text-anchor="middle">${c.tiles[j]}</text>`); }); { const [x, y] = P(c._pl.boss).split(","); s.push(`<circle cx="${x}" cy="${y}" r="${4 * k}" fill="#b3473e"/>`); }
    const ax = 20 + cw * col + cw - 70, ay = 100 + ch * row + ch - 40; s.push(`<path d="M${ax} ${ay} h40 m-8 -5 l8 5 l-8 5" stroke="#222" fill="none"/><text x="${ax - 4}" y="${ay + 4}" text-anchor="end">to the node</text>`);
  });
  const lx = 20 + cw + 30, ly = 90 + 2 * ch + 60, L: [string, string][] = [["#2e7d4f", "Component island, rigid 0.8 mm"], ["#6bb187", "Contact island, one per socket"], ["#f0b35e", "Flex arm, 10 mm wide"], ["#d9dde3", "Heat post and draw stud (concept), with socket number"], ["#b3473e", "Clamp boss"], ["#f4f1ea", "Tile behind the board"]];
  L.forEach(([f, t], i) => s.push(`<rect x="${lx}" y="${ly + i * 26}" width="20" height="14" fill="${f}" stroke="#777"/><text x="${lx + 30}" y="${ly + 12 + i * 26}">${t}</text>`)); s.push(`<line x1="${lx}" y1="${ly + 180}" x2="${lx + 50 * k}" y2="${ly + 180}" stroke="#222" stroke-width="2"/><text x="${lx + 50 * k + 10}" y="${ly + 184}">50 mm</text>`);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${cw * 3 + 40} ${ch * 3 + 110}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#222"><style>.h{font-size:15px;font-weight:bold}</style><rect width="100%" height="100%" fill="#fff"/><text x="30" y="36" font-size="22" font-weight="bold">Seven controller boards, laid flat</text><text x="30" y="56">Calculated from tiles.json. Seen from outside the helmet. Boards 4 and 5, and 6 and 7, are mirror pairs.</text>${s.join("\n")}</svg>\n`;
}
function sheet2(os: ReturnType<typeof others>) {
  const k = 3, s: string[] = [], W0 = 1200; let x = 30, y = 90, row = 0; const list = os.filter((o) => !["TILE-DRV-C", "TILE-DRV-B"].includes(o.id)).sort((a, b) => b.faceMm2 - a.faceMm2);
  for (const o of list) { const hx = o.outlineMm === "hexagon", w0 = o.id === "TILE-LED" ? 37 : 35, w = hx ? (w0 * 2) / Math.sqrt(3) : (o.outlineMm as P2)[0], h = hx ? w0 : (o.outlineMm as P2)[1], cell = Math.max(w * k, 270) + 30; if (x + cell > W0) { x = 30; y += row + 70; row = 0; }
    const cx = x + (w * k) / 2, cy = y + (h * k) / 2, col = o.fits ? "#cfe5d6" : "#f3c9c4"; if (hx) { s.push(`<polygon points="${[0, 60, 120, 180, 240, 300].map((a) => `${rd(cx + ((w * k) / 2) * Math.cos(a * RAD))},${rd(cy + ((w * k) / 2) * Math.sin(a * RAD))}`).join(" ")}" fill="${col}" stroke="#222"/>`); if (o.id === "TILE-RING") s.push(`<circle cx="${cx}" cy="${cy}" r="${7 * k}" fill="#fff" stroke="#222"/><rect x="${cx - 12 * k}" y="${cy + 8.5 * k}" width="${24 * k}" height="${7 * k}" fill="#fff" stroke="#222"/>`); } else s.push(`<rect x="${x}" y="${y}" width="${w * k}" height="${h * k}" fill="${col}" stroke="#222"/>`);
    const t = y + h * k + 17, size = hx ? `hexagon ${w0} mm across flats` : `${w} × ${h} mm`; s.push(`<text x="${x}" y="${t}" font-weight="bold">${esc(o.name.replace(/ \(.*/, "").replace(", nine channels, two ADS1299", ""))}</text><text x="${x}" y="${t + 16}">${size}, ${o.fillPct} % filled, ${o.sidesUsed} side${o.sidesUsed > 1 ? "s" : ""}</text>`); x += cell; row = Math.max(row, h * k); }
  const H = y + row + 60; return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W0} ${rd(H, 0)}" font-family="Helvetica, Arial, sans-serif" font-size="12" fill="#222"><rect width="100%" height="100%" fill="#fff"/><text x="30" y="36" font-size="22" font-weight="bold">The other T1 boards, to one scale</text><text x="30" y="58" font-size="13">Proposed outlines. Green: the listed parts fit within the fill limit. Red: they do not.</text>${s.join("\n")}</svg>\n`;
}

const cs = controllers(), os = others(), json = { _generator: "hardware/design/interfaces/board-envelopes.ts", _status: "Calculated, not measured. Working file, not a controlled document. Outlines are proposals.", frame: "u towards the wiring node, v across, seen from outside; mm; laid flat at the inner bowl's outer face, 17.0 from the emitting face", controllerParts: CTRL, controllerNeed: { ...CTRL_NEED, overTemperatureMm2: rd(OT_MM2, 0) }, tail: { conductors: 14, was: 13, widthMm: TAIL, positions: 8, contactsAtNode: 112 }, controllers: cs.map(({ _pl, _hex, ...c }) => c), clampPlates: plates(), others: os, rear: rearFit() };
const out: Record<string, string> = { "board-envelopes.json": JSON.stringify(json, null, 1) + "\n", "board-envelopes-controllers.svg": sheet(cs), "board-envelopes-others.svg": sheet2(os) };
if (process.argv.includes("--check")) { let bad = 0; for (const [n, t] of Object.entries(out)) { const f = Bun.file(join(HERE, n)), same = (await f.exists()) && (await f.text()) === t; console.log(n, same ? "same" : "DIFFERS"); if (!same) bad++; } process.exit(bad ? 1 : 0); }
for (const [n, t] of Object.entries(out)) await Bun.write(join(HERE, n), t);
for (const c of json.controllers) console.log(c.board, c.tiles.length, "box", c.outlineBoxMm, "area", c.boardAreaCm2, "island", c.componentIslandMm, c.secondIslandMm, "fill", c.islandFillPct, c.fits, "far", c.farthestContactMm, c.leastPossibleReachToSocketCentreMm, "stretch", c.flatVersusCurvedMm, "tail", c.tailLengthMm, JSON.stringify(c.islandOnBowlFace), JSON.stringify(c.islandOnTopOfClampStation));
console.log(json.controllerNeed); console.log(JSON.stringify(json.clampPlates)); for (const o of os) console.log(o.id, o.faceMm2, "need", o.boardMm2, "fill", o.fillPct, o.fits, "tall", o.tallestMm); console.log(JSON.stringify(json.rear));
