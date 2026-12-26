/**
 * The two head-shaped helmet sizes in detail (program plan G2, follow-up): counts, controller groups, shared numbering, socket lists, zones.
 *
 *   bun hardware/design/checks/packing/two-size.ts --search [seed]   counts with ordinary allowances, and layouts whose groups are all 3, 5, 6 or 7 sockets (about 1 min a seed set)
 *   bun hardware/design/checks/packing/two-size.ts --subset          can the small layout be the large one with sockets left out?
 *   bun hardware/design/checks/packing/two-size.ts --lists           socket lists, zones and drawings, from the stored layouts
 *   bun hardware/design/checks/packing/two-size.ts --check           audit the stored layouts and repeat --lists; writes nothing, exit 1 on a difference
 *
 * Results go to the `twoSize` part of packing.json and to proposed-two-size-map.json. Run after packing.ts, one step after another.
 */
import { readFileSync, writeFileSync } from "fs";
import { join } from "path";
import { add, audit, hexCm2, len, mirror, relax, rng, settle, spec, search, sub, symmetrise, type KeepOut, type Layout, type Surf, type TileSpec, type V3 } from "./pack-core";
import { hexDist, body, cross, dot, mul, unit, BEZEL_W } from "./pack-core";
import { clusters, eegScore, faceCover, fitShell, flip, gaps, land, landSites, longestSpan, oldOnHead, scalp, seatAll, surfOf, svg, toHead, zones, type Seated } from "./pack-study";
import { Head, pooledHead, seat, sites1020 } from "../headfit";
import { defOf, load, pack, save } from "./packing";

export const SHELLS2 = ["small60", "one99"] as const, SIZES_OK = [3, 5, 6, 7], NEAR = 1.25, PROCS = 7;
const KEEP: KeepOut[] = [{ end: "front", half: 30, up: 20 }, { end: "rear", half: 30, up: 20 }], ALLOW: Partial<TileSpec> = { gap: 1, edge: 5 };
type Case = "none" | "allowances";
export const surfFor = (shell: string, c: Case) => surfOf(defOf(shell), c === "allowances" ? KEEP : []), specFor = (W: number, c: Case) => spec(W, c === "allowances" ? ALLOW : {});
interface SJob { shell: string; W: number; c: Case; seed: number; starts: number; moves: number }

export function without(L: Layout, out: number[]): Layout { const keep = L.tiles.map((_, i) => i).filter((i) => !out.includes(i)); return { tiles: keep.map((i) => L.tiles[i]!), mate: keep.map((i) => (L.mate[i]! < 0 ? -1 : keep.indexOf(L.mate[i]!))) }; }
/** One search. Besides the fullest layout, it keeps for every tile count met on the way the layout that groups into the fewest boards using only groups of 3, 5, 6 or 7. */
function run(j: SJob) {
  const S = surfFor(j.shell, j.c), s = specFor(j.W, j.c), land = seatAll(defOf(j.shell)).map((h) => ({ name: h.name, land: landSites(S, h) })), sites = eegScore(j.W, land), by = new Map<number, { boards: number; v: number; L: Layout }>();
  const note = (L: Layout): number => {
    const k = clusters(L.tiles, L.mate, NEAR * j.W, 60000, SIZES_OK).clusters.length; if (!k) return 0; const v = sites(L), n = L.tiles.length, old = by.get(n);
    if (!old || k < old.boards || (k === old.boards && v > old.v)) by.set(n, { boards: k, v, L: { tiles: L.tiles.map((t) => ({ ...t })), mate: [...L.mate] } }); return k;
  };
  const score = (L: Layout) => { // if the layout does not group, try it with one midline socket or one mirror pair left out
    const k = note(L); let q = k ? 1000 - 10 * k : 0; if (!k) for (let i = 0; i < L.tiles.length; i++) if (L.mate[i]! >= i) { const n = note(without(L, [i, L.mate[i]!])); if (n) q = Math.max(q, 500 - 10 * n - (L.mate[i] === i ? 0 : 5)); } return q + sites(L);
  };
  const L = search(S, s, { sym: true, seed: j.seed, starts: j.starts, moves: j.moves, score }), ok = (Q: Layout) => { const a = audit(S, Q, s); if (a.minClear < s.gap - 0.005 || a.minEdge < s.edge - 0.005) throw new Error("layout fails its audit " + JSON.stringify([j, a])); return { n: Q.tiles.length, ...pack(Q) }; };
  return { n: L.tiles.length, L: ok(L), grouped: [...by].sort((a, b) => b[0] - a[0]).slice(0, 3).map(([n, g]) => ({ n, boards: g.boards, v: g.v, L: ok(g.L) })) };
}
export async function children(args: string[][]): Promise<any[]> { const out: any[] = Array(args.length); let next = 0; await Promise.all(Array.from({ length: PROCS }, async () => { while (next < args.length) { const i = next++, p = Bun.spawn(["bun", import.meta.path, ...args[i]!], { stdout: "pipe", stderr: "inherit" }), t = await new Response(p.stdout).text(); if (await p.exited) throw new Error("failed: " + args[i]!.join(" ")); out[i] = JSON.parse(t); } })); return out; }

/** The proposed layout of each size: the fullest one whose groups are all 3, 5, 6 or 7 sockets, unless one socket fewer saves two boards or more. */
export function chosen(shell: string, c: Case, W = 40): { n: number; boards: number; L: Layout } { const g = load().twoSize.search[shell][W][c].grouped, x = g[1] && g[0].n - g[1].n === 1 && g[0].boards - g[1].boards >= 2 ? g[1] : g[0]; return { n: x.n, boards: x.boards, L: renumber({ tiles: x.L.tiles, mate: x.L.mate }) }; }
/** Numbers run from front to back; of a mirror pair, left comes first. */
function renumber(L: Layout): Layout {
  const ang = (i: number) => Math.atan2(-L.tiles[i]!.p[2], L.tiles[i]!.p[0]), key = (i: number) => (L.mate[i] === i ? ang(i) : Math.min(ang(i), ang(L.mate[i]!))) , o = L.tiles.map((_, i) => i).sort((a, b) => key(a) - key(b) || Math.min(a, L.mate[a]!) - Math.min(b, L.mate[b]!) || L.tiles[a]!.p[1] - L.tiles[b]!.p[1]);
  return { tiles: o.map((i) => L.tiles[i]!), mate: o.map((i) => o.indexOf(L.mate[i]!)) };
}

/** Where a point of one shell belongs on another: the same share of the length, breadth and height. */
export function carry(A: Surf, B: Surf): (p: V3) => V3 {
  const box = (S: Surf) => [0, 1, 2].map((k) => [Math.min(...S.samples.map((q) => q.p[k]!)), Math.max(...S.samples.map((q) => q.p[k]!))]), a = box(A), b = box(B);
  return (p) => B.foot([0, 1, 2].map((k) => b[k]![0]! + ((p[k]! - a[k]![0]!) / (a[k]![1]! - a[k]![0]!)) * (b[k]![1]! - b[k]![0]!)) as V3).p;
}
/** Large layout carried to the small shell; sockets are left out, worst first, until the rest fit. No socket is ever added, so every survivor keeps its number. */
function subset(c: Case, seed: number, tries: number) {
  const A = surfFor("one99", c), B = surfFor("small60", c), s = specFor(40, c), big: Layout = chosen("one99", c).L, to = carry(A, B), want = big.tiles.map((t) => to(t.p)), R = rng(seed); let best: any = null;
  for (let k = 0; k < tries; k++) {
    let ids = big.tiles.map((_, i) => i), L: Layout = { tiles: big.tiles.map((t, i) => settle(B, add(want[i]!, [(R() - 0.5) * 8, (R() - 0.5) * 8, (R() - 0.5) * 8]), t.e)), mate: [...big.mate] };
    const cut = (o: number[]) => { ids = ids.filter((_, i) => !o.includes(i)); L = without(L, o); };
    for (let q = Math.floor(R() * 4); q > 0; q--) { const i = Math.floor(R() * L.tiles.length); cut([i, L.mate[i]!]); } symmetrise(B, L);
    for (;;) { const r = relax(B, L, s, 220); if (r.worst <= 0 || !L.tiles.length) break; const o = r.load.map((v, i) => ({ v: v * (0.7 + 0.6 * R()), i })).sort((x, y) => y.v - x.v)[0]!; cut([o.i, L.mate[o.i]!]); }
    if (!L.tiles.length) continue; const move = ids.map((id, i) => len(sub(L.tiles[i]!.p, want[id]!))).sort((x, y) => x - y), sum = move.reduce((x, y) => x + y, 0) / move.length;
    if (!best || ids.length > best.n || (ids.length === best.n && sum < best.meanMm)) { const p = clusters(L.tiles, L.mate, NEAR * 40, 60000, SIZES_OK); best = { n: ids.length, meanMm: sum, maxMm: move[move.length - 1], kept: ids.map((i) => i + 1), left: want.map((_, i) => i + 1).filter((i) => !ids.includes(i - 1)), boardsIfGrouped: p.clusters.length || null, L: pack(L) }; }
  }
  const a = audit(B, best.L, s); if (a.minClear < s.gap - 0.005 || a.minEdge < s.edge - 0.005) throw new Error("subset fails its audit"); return best;
}

// ── socket lists and zones ───────────────────────────────────────────────────
/** The middle wearer of each size: 32 % of people go into the small shell (headfit.json), so its middle is the 16th percentile, and that of the rest the 66th. */
const WEARER: Record<string, number> = { small60: 0.16, one99: 0.66 };
function wearer(q: number, shell: string): Seated { const p = pooledHead(q), h = new Head(p.L, p.B, p.H, p.p), s = seat(fitShell(defOf(shell)), h); return { name: `${Math.round(q * 100)}th percentile`, head: h, tiles: s.tiles, eeg: s.eeg, goesIn: s.reach >= 5.7 }; }

/** The 21 sites of the 10-20 system. headfit.ts has eleven of them; the rest follow by the same percentages, on curves cut by planes through three points. */
export function sites21(h: Head): Record<string, V3> {
  const b = sites1020(h), curve = (A: V3, M: V3, Z: V3): ((f: number) => V3) => {
    const n = unit(cross(sub(Z, A), sub(M, A))), c: V3 = [0, (A[1] + Z[1]) / 2, h.zg * 0.8], o = sub(c, mul(n, dot(sub(c, A), n))), e1 = unit(sub(A, o)); let e2 = cross(n, e1); if (dot(sub(M, o), e2) < 0) e2 = mul(e2, -1);
    let end = Math.atan2(dot(sub(Z, o), e2), dot(sub(Z, o), e1)); if (end < 0) end += 2 * Math.PI; const P: V3[] = [], d = [0];
    for (let i = 0; i <= 120; i++) { const a = (end * i) / 120, u = add(mul(e1, Math.cos(a)), mul(e2, Math.sin(a))); let lo = 0, hi = 260; for (let q = 0; q < 24; q++) { const m = (lo + hi) / 2, w = add(o, mul(u, m)); if (h.f(...w) < 1) lo = m; else hi = m; } P.push(add(o, mul(u, lo))); if (i) d.push(d[i - 1]! + len(sub(P[i]!, P[i - 1]!))); }
    return (f) => { const w = f * d[120]!; let i = 1; while (i < 120 && d[i]! < w) i++; return add(P[i - 1]!, mul(sub(P[i]!, P[i - 1]!), (w - d[i - 1]!) / (d[i]! - d[i - 1]!))); };
  };
  const sag = curve(b.nasion, [0, 0, h.H], b.inion), Cz = sag(0.5), cor = curve(h.ray([0, -1, 0], 0), Cz, h.ray([0, 1, 0], 0)), Fpz = sag(0.1), Oz = sag(0.9), T7 = cor(0.1), left = curve(Fpz, T7, Oz), F7 = left(0.3), P7 = left(0.7), Fz = sag(0.3), Pz = sag(0.7), F = curve(F7, Fz, mirror(F7)), P = curve(P7, Pz, mirror(P7));
  const l: Record<string, V3> = { Fp1: left(0.1), F7, F3: F(0.25), T7, C3: cor(0.3), P7, P3: P(0.25), O1: left(0.9) }, twin: Record<string, string> = { Fp1: "Fp2", F7: "F8", F3: "F4", T7: "T8", C3: "C4", P7: "P8", P3: "P4", O1: "O2" }, o: Record<string, V3> = { Fpz, Fz, Cz, Pz, Oz };
  for (const k in l) { o[k] = l[k]!; o[twin[k]!] = mirror(l[k]!); }
  for (const k in b.pts) { const e = len(sub(o[k]!, b.pts[k as keyof typeof b.pts])); if (e > 1) throw new Error(`site ${k} is ${e.toFixed(1)} mm from headfit.ts`); } return o;
}
const LOBES = ["Frontal", "Temporal", "Parietal", "Occipital"] as const, r1 = (x: number) => Math.round(x * 10) / 10, r3 = (x: number) => Math.round(x * 1e3) / 1e3, pc = (x: number) => Math.round(x * 1000) / 10;
/** Which tile, if any, lies over each scalp point, and which old socket the point belongs to. */
function footprint(S: Surf, L: Layout, W: number, s: Seated) {
  const old = oldOnHead(s.head), near = (p: V3) => { let m = Infinity, k = 0; for (const o of old) { const d = len(sub(o.p, p)); if (d < m) { m = d; k = o.id; } } return k; };
  return scalp(s.head, 6000).map((q) => { const g = land(S, s.head, q.p, s.tiles); let tile = -1; if (g.margin >= 0) for (let i = 0; i < L.tiles.length; i++) if (len(sub(g.p, L.tiles[i]!.p)) < 40 && hexDist(L.tiles[i]!, W, g.p) <= 0) { tile = i; break; } return { w: q.w, old: near(q.p), tile, close: g.gap <= 12 }; });
}
/**
 * Zones of each new socket. Each old socket is in one lobe of the zone file. A new socket takes the lobe that holds most of the scalp under it, counted together
 * with its mirror partner so that pairs agree; midline sockets go to both sides, as in the zone file. Motor / SMA: at least MOTOR of that scalp lies in the old zone.
 */
const MOTOR = 0.4;
function zonesOf(L: Layout, fp: ReturnType<typeof footprint>): { zones: string[]; lobeShare: number; motorShare: number }[] {
  const lobe = new Map<number, number>(); LOBES.forEach((k, i) => { for (const z of k === "Frontal" ? ["Frontal"] : [`${k} Left`, `${k} Right`]) for (const id of zones[z]!) lobe.set(id, i); }); const motor = new Set(zones["Motor / SMA"]);
  const A = L.tiles.map(() => [0, 0, 0, 0]), M = L.tiles.map(() => 0); for (const q of fp) if (q.tile >= 0) { A[q.tile]![lobe.get(q.old)!]! += q.w; if (motor.has(q.old)) M[q.tile]! += q.w; }
  return L.tiles.map((t, i) => {
    const j = L.mate[i]!, a = A[i]!.map((v, k) => v + A[j]![k]!), sum = a.reduce((x, y) => x + y, 0), k = a.indexOf(Math.max(...a)), m = (M[i]! + M[j]!) / sum, mid = i === j, side = mid ? ["Left", "Right"] : [t.p[1] < 0 ? "Left" : "Right"], n = LOBES[k]!, z = side.map((s) => `${n} ${s}`);
    z.push("All"); if (k === 0) z.push("Frontal"); if (k !== 3) z.push("Vault (excl. Occipital)"); if (k === 0 && !mid) z.push(`Frontal ${side[0]} (excl. midline)`); if (m >= MOTOR) z.push("Motor / SMA"); if (k >= 2) z.push("Posterior"); return { zones: z, lobeShare: a[k]! / sum, motorShare: m };
  });
}
function describe(shell: string, c: Case) {
  const S = surfFor(shell, c), s = specFor(40, c), ch = chosen(shell, c), L = ch.L, d = defOf(shell), a = audit(S, L, s), me = wearer(WEARER[shell]!, shell), fp = footprint(S, L, 40, me), z = zonesOf(L, fp), cl = clusters(L.tiles, L.mate, NEAR * 40, 400000, SIZES_OK), site = sites21(me.head), now = load().layouts.present.sizes[40].symmetric as Layout, hp = wearer(WEARER[shell]!, "present"), was = footprint(surfOf(defOf("present")), now, 40, hp);
  const all = fp.reduce((x, q) => x + q.w, 0), share = (f: ReturnType<typeof footprint>, ok: (q: any) => boolean) => f.reduce((x, q) => x + (ok(q) ? q.w : 0), 0), rows = Object.entries(zones).map(([k, ids]) => { const set = new Set(ids), T = share(fp, (q) => set.has(q.old)), list = z.map((q, i) => (q.zones.includes(k) ? i : -1)).filter((i) => i >= 0), lit = share(fp, (q) => list.includes(q.tile));
    return { zone: k, oldSockets: ids.length, sockets: list.length, socketIds: list.map((i) => i + 1), scalpCm2: r1(T), coveredCm2: r1(share(fp, (q) => set.has(q.old) && q.tile >= 0)), coveredPct: pc(share(fp, (q) => set.has(q.old) && q.tile >= 0) / T), within12mmPct: pc(share(fp, (q) => set.has(q.old) && q.tile >= 0 && q.close) / T), byOwnSocketsPct: pc(share(fp, (q) => set.has(q.old) && list.includes(q.tile)) / T), outsideZonePct: lit ? pc(share(fp, (q) => list.includes(q.tile) && !set.has(q.old)) / lit) : null, presentShellCoveredPct: pc(share(was, (q) => set.has(q.old) && q.tile >= 0) / share(was, (q) => set.has(q.old))), presentShellWithin12mmPct: pc(share(was, (q) => set.has(q.old) && q.tile >= 0 && q.close) / share(was, (q) => set.has(q.old))) }; });
  const gp = gaps(S, L, 40), board = new Map<number, number>(); cl.clusters.forEach((g, k) => g.forEach((i) => board.set(i, k)));
  const sockets = L.tiles.map((t, i) => { const h = me.head.nearest(toHead(flip(t.p), me.tiles)).foot as V3, n = Object.entries(site).map(([k, p]) => ({ k, d: len(sub(p, h)) })).sort((x, y) => x.d - y.d)[0]!; return { id: i + 1, xMm: r3(t.p[0]), yMm: r3(t.p[1]), zMm: r3(t.p[2]), normal: t.n, flatDirection: t.e, mirrorOf: L.mate[i]! + 1, nearest1020: n.k, siteDistanceMm: r1(n.d), zones: z[i]!.zones, lobeSharePct: pc(z[i]!.lobeShare), motorSharePct: pc(z[i]!.motorShare), board: `P${board.get(i)! + 1}` }; });
  const f1 = seatAll(d).map((h) => ({ name: h.name, land: landSites(S, h) })), title = `${d.label}: ${L.tiles.length} tiles of 40 mm${c === "allowances" ? ", with ordinary allowances" : ""}`, sizes = cl.clusters.map((g) => g.length).sort((x, y) => y - x);
  const pic = svg(S, d, L, 40, cl.clusters, f1, title, [`Mirror-symmetric. ${cl.clusters.length} boards of ${sizes.join(", ")} sockets.`]);
  const o = { shell, case: c, sockets: L.tiles.length, areaBound: Math.floor(S.areaCm2 / hexCm2(40)), wearer: me.name, wearerGoesIn: me.goesIn, wearerScalpCm2: r1(all), minBodyGapMm: r3(a.minClear), lowestRimAboveEdgeMm: r3(a.minEdge), faceCoveredPct: pc(faceCover(S, L, 40).share), gaps: { count: gp.count, largestMm: r1(gp.largestMm), largestNear: gp.at[0] ? Object.entries(site).map(([k, p]) => ({ k, d: len(sub(p, me.head.nearest(toHead(flip(gp.at[0]!), me.tiles)).foot as V3)) })).sort((x, y) => x.d - y.d)[0]!.k : null }, workingAreaCm2: r1(L.tiles.length * hexCm2(40 - 2 * BEZEL_W)), boards: { count: cl.clusters.length, proven: cl.proven, sizes, longestSpanMm: r1(longestSpan(L, 40, cl.clusters)) }, zones: rows };
  return { o, pic, map: { shell, case: c, label: title, tileMm: 40, wearer: me.name, boards: cl.clusters.map((g, k) => ({ id: `P${k + 1}`, centre: g[0]! + 1, sockets: g.map((i) => i + 1) })), sockets } };
}

const [cmd, arg] = process.argv.slice(2);
if (import.meta.main) {
  if (cmd === "--sjob") await Bun.write(Bun.stdout, JSON.stringify(run(JSON.parse(arg!))));
  else if (cmd === "--subjob") { const [c, seed, n] = arg!.split(","); await Bun.write(Bun.stdout, JSON.stringify(subset(c as Case, +seed!, +n!))); }
  else if (cmd === "--listjob") { const [s, c] = arg!.split(","); await Bun.write(Bun.stdout, JSON.stringify(describe(s!, c as Case))); }
  else if (cmd === "--lists" || cmd === "--check") {
    const jobs = SHELLS2.flatMap((s) => (["none", "allowances"] as Case[]).map((c) => [s, c])), res = await children(jobs.map((j) => ["--listjob", j.join(",")])), t = load().twoSize, o: any = {}; jobs.forEach(([s, c], i) => { (o[s!] ??= {})[c!] = res[i].o; });
    const map = JSON.stringify({ _status: "PROPOSAL ONLY. Not a controlled socket map. The principal has chosen neither a layout nor two sizes. Numbers are separate for each layout.", _generator: "hardware/design/checks/packing/two-size.ts --lists", _frame: "mm: +x forward, +y right, +z down; z = 0 the ear-eye plane, x = 0 midway between the ears.", _cases: "none: bodies may touch, rim at the shell edge. allowances: 1 mm of air, 5 mm at the edge, 60 x 20 mm strips kept free at front and back (all assumed).", layouts: res.map((r) => r.map) }, null, 1).replace(/\[\s+([-\d.e]+),\s+([-\d.e]+),\s+([-\d.e]+)\s+\]/g, "[$1, $2, $3]") + "\n", mapFile = join(import.meta.dir, "proposed-two-size-map.json"), svgOf = (i: number) => join(import.meta.dir, `layout-two-${jobs[i]![0]}${jobs[i]![1] === "allowances" ? "-allowances" : ""}.svg`);
    if (cmd === "--lists") { t.layouts = o; save("twoSize", t); writeFileSync(mapFile, map); res.forEach((r, i) => writeFileSync(svgOf(i), r.pic)); console.log("two-size lists written"); }
    else {
      let bad = 0; const fail = (m: string) => { bad++; console.log("FAIL", m); }; if (JSON.stringify(o) !== JSON.stringify(t.layouts)) fail("zones and counts differ"); if (readFileSync(mapFile, "utf8") !== map) fail("socket map differs"); res.forEach((r, i) => { if (readFileSync(svgOf(i), "utf8") !== r.pic) fail("drawing differs: " + jobs[i]); });
      for (const s in t.search) for (const W in t.search[s]) for (const c in t.search[s][W]) { const q = t.search[s][W][c], S = surfFor(s, c as Case), sp = specFor(+W, c as Case); for (const L of [q.fullest, ...q.grouped.map((g: any) => g.L)]) { const a = audit(S, L, sp); if (a.minClear < sp.gap - 0.005 || a.minEdge < sp.edge - 0.005) fail(`${s} ${W} ${c} ${L.n}`); } }
      console.log(bad ? `${bad} problem(s)` : "all two-size layouts pass and the lists repeat exactly"); process.exit(bad ? 1 : 0);
    }
  }
  else if (cmd === "--subset") {
    const jobs = (["none", "allowances"] as Case[]).flatMap((c) => [1, 2, 3, 4, 5, 6, 7].map((seed) => ({ c, seed }))), res = await children(jobs.map((j) => ["--subjob", `${j.c},${j.seed},${arg ?? 40}`])), t = load().twoSize, o: any = {};
    jobs.forEach((j, i) => { const r = res[i]; if (!o[j.c] || r.n > o[j.c].n || (r.n === o[j.c].n && r.meanMm < o[j.c].meanMm)) o[j.c] = r; }); t.subset = o; save("twoSize", t);
    for (const c in o) console.log(c, "large", chosen("one99", c as Case).n, "own small", chosen("small60", c as Case).n, "carried over", o[c].n, "moved mean/max", o[c].meanMm.toFixed(1), o[c].maxMm.toFixed(1), "left out", o[c].left.join(","), "boards", o[c].boardsIfGrouped, "all", res.filter((_, i) => jobs[i]!.c === c).map((r) => r.n).join(" "));
  }
  else if (cmd === "--search") {
    const s0 = +(arg ?? 1), jobs: SJob[] = SHELLS2.flatMap((shell) => [...[s0, s0 + 1].flatMap((seed) => (["none", "allowances"] as Case[]).map((c): SJob => ({ shell, W: 40, c, seed, starts: 40, moves: 600 }))), { shell, W: 36, c: "allowances", seed: s0, starts: 30, moves: 350 }]);
    const res = await children(jobs.map((j) => ["--sjob", JSON.stringify(j)])), t: any = load().twoSize ?? {}, k: any = (t.search ??= {});
    jobs.forEach((j, i) => { const r = res[i], o: any = (((k[j.shell] ??= {})[j.W] ??= {})[j.c] ??= {}); if (!o.fullest || r.n > o.fullest.n) o.fullest = r.L; o.grouped ??= []; for (const g of r.grouped) { const old = o.grouped.find((q: any) => q.n === g.n); if (!old) o.grouped.push(g); else if (g.boards < old.boards || (g.boards === old.boards && g.v > old.v)) Object.assign(old, g); } o.grouped.sort((a: any, b: any) => b.n - a.n); o.grouped.splice(3); });
    save("twoSize", t); for (const j of jobs) { const o = k[j.shell][j.W][j.c]; console.log(j.shell, j.W, j.c, "seed", j.seed, "| fullest", o.fullest.n, "| grouped", o.grouped.map((g: any) => `${g.n} in ${g.boards}`).join(", ")); }
  }
}
