/**
 * How many hexagonal tiles really fit inside the helmet? (program plan G2)
 *
 *   bun hardware/design/checks/packing/packing.ts --tests          packer and rules on cases with a known answer (about 1 min)
 *   bun hardware/design/checks/packing/packing.ts --pack <shell>   pack one shell: present | L104B94 | small60 | one99 | k80 (about 1 min each)
 *   bun hardware/design/checks/packing/packing.ts --deep <shell>   longer search on the symmetric layouts of one shell; keeps the better result. Add 40 for six longer searches at 40 mm
 *   bun hardware/design/checks/packing/packing.ts --sites <shell>  put tiles on the median head's electrode sites first, then fill in
 *   bun hardware/design/checks/packing/packing.ts --find80         smallest evenly enlarged shell that holds 80 tiles. Then, two scales at a time: --find80 1.33,1.34 deep
 *   bun hardware/design/checks/packing/packing.ts --sens           what the assumptions are worth, at 40 mm
 *   bun hardware/design/checks/packing/packing.ts --fit80          head fit of the shells that hold 80
 *   bun hardware/design/checks/packing/packing.ts --study          coverage, gaps, electrode sites, zones, controllers; SVGs and the proposed map
 *   bun hardware/design/checks/packing/packing.ts --check          audit every stored layout and repeat the study; writes nothing, exit 1 on a difference
 *
 * Each step merges its part into packing.json, so run steps one after another. Order: --tests, --pack, --deep and --sites (each shell), --find80,
 * --pack k80, --deep k80 40, --sens, --fit80, --study. Searches are seeded with fixed budgets, so repeating a step gives the same layouts.
 */
import { existsSync, readFileSync, writeFileSync } from "fs";
import { join } from "path";
import { audit, BEZEL_W, body, clear, dot, hexCm2, len, mul, POD, rectSurf, rows, scanSurf, search, spec, sphereSurf, sub, add, cross, RAD, rng, type KeepOut, type Layout, type Surf, type Tile, type TileSpec, type V3 } from "./pack-core";
import { clusters, eeg, eegScore, faceCover, fitShell, gaps, landSites, longestSpan, oldMap, scaled, scalpCover, seatAll, SHELLS, surfOf, svg, uncertain, zoneMap, zones, type ShellDef } from "./pack-study";
import { GROUPS, people, summarise, test } from "../headfit";

const HERE = import.meta.dir, FILE = join(HERE, "packing.json"), SIZES = [34, 36, 38, 40], PROCS = 7;
const r3 = (x: number) => Math.round(x * 1e3) / 1e3, r1 = (x: number) => Math.round(x * 10) / 10, pc = (x: number) => Math.round(x * 1000) / 10;
export const load = (): any => (existsSync(FILE) ? JSON.parse(readFileSync(FILE, "utf8")) : { _generator: "hardware/design/checks/packing/packing.ts", _status: "Study output. Layouts are proposals, not a controlled socket map.", _units: "mm, cm², degrees; frame of cad/skeleton/surface.ts (+x forward, +y right, +z down)" });
export const save = (part: string, v: any, sub?: string) => { const j = load(); if (sub) (j[part] ??= {})[sub] = v; else j[part] = v; writeFileSync(FILE, JSON.stringify(j).replace(/("(?:tests|find80|sensitivity|fit80|layouts|study|twoSize)":)/g, "\n$1").replace(/(\{"p":)/g, "\n$1") + "\n"); };
export const pack = (L: Layout) => ({ tiles: L.tiles.map((t) => ({ p: t.p.map(r3), n: t.n.map((x) => Math.round(x * 1e6) / 1e6), e: t.e.map((x) => Math.round(x * 1e6) / 1e6) })), mate: L.mate });
export const defOf = (id: string): ShellDef => { if (SHELLS[id]) return SHELLS[id]!; const m = /^k(\d+)$/.exec(id); if (id === "k80") { const k = load().find80?.chosen; if (!k) throw new Error("run --find80 first"); return scaled("k80", `Present shape, ${Math.round((k - 1) * 100)} % larger all round`, { length: k, breadth: k, height: k }); } if (m) { const k = +m[1]! / 1000; return scaled(id, `x ${k}`, { length: k, breadth: k, height: k }); } throw new Error("unknown shell " + id); };

// ── jobs, each in its own process ────────────────────────────────────────────
type Mode = "rows" | "symmetric" | "free" | "centres" | "sitesFirst";
const MODES: Mode[] = ["rows", "symmetric", "free", "sitesFirst"];
export interface Job { shell: string; W: number; mode: Mode; seed: number; o?: Partial<TileSpec>; keep?: KeepOut[]; starts?: number; moves?: number }
function runJob(j: Job): { n: number; score: number; L: any; edge: number; clear: number } {
  const d = defOf(j.shell), S = surfOf(d, j.keep), land = seatAll(d).map((h) => ({ name: h.name, land: landSites(S, h) })), s = spec(j.W, { ...j.o, discs: j.mode === "centres" }), score = j.mode === "centres" ? undefined : eegScore(j.W, land);
  if (j.mode === "sitesFirst") s.pins = land.find((h) => h.name === "median")!.land.filter((q) => q.margin >= POD + BEZEL_W + 0.3).map((q) => S.foot(q.p).p); // a site nearer the edge than bezel plus pod cannot be served by any whole tile
  const L = j.mode === "rows" ? rows(S, s, j.seed, j.moves ?? 420, score) : search(S, s, { sym: j.mode !== "free" && j.mode !== "centres", seed: j.seed, starts: j.starts ?? 20, moves: j.moves ?? 280, score });
  const a = audit(S, L, s); if (L.tiles.length && (a.minClear < -0.005 || (!s.discs && a.minEdge < s.edge - 0.005))) throw new Error("layout fails its audit: " + JSON.stringify([j, a]));
  return { n: L.tiles.length, score: score?.(L) ?? 0, L: pack(L), edge: a.minEdge, clear: a.minClear };
}
export async function pool(jobs: Job[]): Promise<ReturnType<typeof runJob>[]> {
  const out: any[] = Array(jobs.length); let next = 0; const cost = (j: Job) => (j.mode === "rows" ? 0.5 : 1) * (40 / j.W) ** 3, order = jobs.map((_, i) => i).sort((a, b) => cost(jobs[b]!) - cost(jobs[a]!));
  await Promise.all(Array.from({ length: PROCS }, async () => { while (next < order.length) { const i = order[next++]!, p = Bun.spawn(["bun", import.meta.path, "--job", JSON.stringify(jobs[i])], { stdout: "pipe", stderr: "inherit" }), t = await new Response(p.stdout).text(); if (await p.exited) throw new Error("job failed: " + JSON.stringify(jobs[i])); out[i] = JSON.parse(t); } })); return out;
}
const better = (a: any, b: any) => !b || a.n > b.n || (a.n === b.n && a.score > b.score);

async function packShell(id: string) {
  const big = id === "k80", jobs: Job[] = []; for (const W of SIZES) { jobs.push({ shell: id, W, mode: "rows", seed: 1, moves: big ? 160 : undefined }); for (const seed of big ? [1] : [1, 2]) jobs.push({ shell: id, W, mode: "symmetric", seed, moves: big ? 110 : undefined, starts: big ? 10 : undefined }); if (!big) jobs.push({ shell: id, W, mode: "free", seed: 1 }); }
  if (!big) jobs.push({ shell: id, W: 40, mode: "centres", seed: 1, moves: 200 });
  const res = await pool(jobs), d = defOf(id), S = surfOf(d), out: any = { label: d.label, faceCm2: r1(S.areaCm2), sizes: {} };
  for (const W of SIZES) { const o: any = (out.sizes[W] = { areaBound: Math.floor(S.areaCm2 / hexCm2(W)) }); for (const m of ["rows", "symmetric", "free"] as Mode[]) { let b: any = null; jobs.forEach((j, i) => { if (j.W === W && j.mode === m && better(res[i], b)) b = res[i]; }); if (b) o[m] = { n: b.n, ...b.L }; } }
  const c = jobs.findIndex((j) => j.mode === "centres"); if (c >= 0) out.centresOnly40 = res[c]!.n;
  save("layouts", out, id); console.log(id, out.faceCm2, "cm²", SIZES.map((W) => `${W}: bound ${out.sizes[W].areaBound} rows ${out.sizes[W].rows.n} sym ${out.sizes[W].symmetric.n} free ${out.sizes[W].free?.n ?? "-"}`).join(" | "), "centres only", out.centresOnly40 ?? "-");
}

// ── known answers ────────────────────────────────────────────────────────────
/** Are two prisms apart? By brute force: points through one body, looked up in the other. */
function touchByPoints(a: Tile, b: Tile, s: TileSpec, n = 14): boolean {
  const inB = (p: V3, B: ReturnType<typeof body>) => { const d = sub(p, B.p), z = dot(d, B.n); return z >= -s.hIn && z <= s.hOut && B.f.every((f) => Math.abs(dot(d, f)) <= s.W / 2); };
  const A = body(a, s.W), B = body(b, s.W), go = (P: typeof A, Q: typeof A) => { for (let k = 0; k <= n; k++) { const z = -s.hIn + ((s.hIn + s.hOut) * k) / n; for (let i = -2 * n; i <= 2 * n; i++) for (let j = -2 * n; j <= 2 * n; j++) { const x = add(mul(P.f[0]!, (i / (2 * n)) * s.W * 0.578), mul(P.g[0]!, (j / (2 * n)) * s.W * 0.578)); if (!P.f.every((f) => Math.abs(dot(x, f)) <= s.W / 2)) continue; if (inB(add(add(P.p, x), mul(P.n, z)), Q)) return true; } } return false; }; return go(A, B) || go(B, A);
}
function runTest(k: string): any {
  const W = 40, a = W / Math.sqrt(3), flat = (slack: number) => rectSurf(5.5 * W + slack, 7.5 * a + 2 * a - a * 0 - (a * 0) + slack), s0 = spec(W, { hIn: 0 });
  const go = (S: Surf, s: TileSpec, free = true) => { const L = free ? search(S, s, { sym: false, seed: 1, starts: 40, moves: 200 }) : rows(S, s, 1, 300), q = audit(S, L, s); return { got: L.tiles.length, bound: Math.floor(S.areaCm2 / hexCm2(W)), minClear: s.discs ? null : r3(q.minClear) }; };
  if (k === "flat1") return { test: "Flat rectangle cut to hold 6 rows of 5, 1 mm spare, free search", known: "30 fit", ...go(flat(1), s0) };
  if (k === "flat0") return { test: "The same with only 0.1 mm spare, free search", known: "30 fit", ...go(flat(0.1), s0) };
  if (k === "sphere20") return { test: "Sphere that holds the 20 hexagons of a football, flat-faced tiles", known: "20 fit; 24 is the best known for the spacing alone", ...go(sphereSurf(2.26728 * a + 0.05), s0) };
  if (k === "d12") return { test: "Sphere, centre spacing only, 40 mm = 63.43 deg", known: "12 exactly (proven)", ...go(sphereSurf(W / (63.4349 * RAD) + 0.05), spec(W, { discs: true })) };
  if (k === "d24") return { test: "Sphere, centre spacing only, 40 mm = 43.69 deg", known: "24 (the densest known)", ...go(sphereSurf(W / (43.6908 * RAD) + 0.05), spec(W, { discs: true })) };
  if (k === "body") { // collision test against brute force, on random neighbouring poses
    const R = rng(7), s = spec(W); let missed = 0, strict = 0, n = 0, hit = 0; while (n < 260) { const t = (R() - 0.25) * 0.9, u = (R() - 0.5) * 0.3, na: V3 = [0, 0, -1], nb: V3 = [Math.sin(t), Math.sin(u), -Math.cos(t)], l = len(nb), q = mul(nb, 1 / l) as V3, f = R() * 6.283, dist = 34 + R() * 14, A: Tile = { p: [0, 0, 0], n: na, e: [Math.cos(f), Math.sin(f), 0] }, e0: V3 = [Math.cos(R() * 6.283), 0.3, 0], pe = sub(e0, mul(q, dot(e0, q))), B: Tile = { p: [dist, (R() - 0.5) * 10, dist * Math.tan(t / 2)], n: q, e: mul(pe, 1 / len(pe)) }; const c = clear(body(A, W), body(B, W), s), h = touchByPoints(A, B, s, 9); n++; if (h) hit++; if (h && c >= 0) missed++; if (!h && c < -0.8) strict++; }
    return { test: "Body collision test against brute-force points, 260 random tilted pairs", known: "no missed collision", got: missed, overlapping: hit, flaggedButNotSeenByPoints: strict };
  }
  const old = oldMap.sockets, pos = old.map((q) => ({ p: [-q.row * 34.64, q.x * 40, 0] as V3, n: [0, 0, -1] as V3, e: [0, 1, 0] as V3 })), c = clusters(pos, old.map((q) => old.findIndex((z) => z.row === q.row && Math.abs(z.x + q.x) < 1e-6)), 44);
  return { test: "Controller grouping on the documented 80-tile lattice", known: "18 (NP-HEX-ZM-001 §5.4a)", got: c.clusters.length, provenLeast: c.proven };
}

// ── study ────────────────────────────────────────────────────────────────────
const REC = [["present", 40], ["L104B94", 40], ["small60", 40], ["one99", 40]] as const, NEAR = 1.25;
function studyOne(id: string, W: number, mode: Mode, full: boolean) {
  const j = load().layouts[id], L: Layout = j.sizes[W][mode], d = defOf(id), S = surfOf(d), s = spec(W), a = audit(S, L, s), fc = faceCover(S, L, W), g = gaps(S, L, W), heads = seatAll(d), sites = heads.map((h) => ({ name: h.name, land: landSites(S, h) }));
  const tilt = a.tiltDeg.map(r1), o: any = { tiles: L.tiles.length, minBodyGapMm: r3(a.minClear), minCentreSpacingMm: r1(a.minAlong), lowestRimAboveEdgeMm: r3(a.minEdge), neighbourTiltDeg: { median: tilt[0], p95: tilt[1], max: tilt[2] }, tileAreaCm2: r1(L.tiles.length * hexCm2(W)), activeAreaCm2: r1(L.tiles.length * hexCm2(W - 5)), faceShare: pc(fc.share), gaps: { count: g.count, largestMm: r1(g.largestMm) }, uncertainTiles: L.tiles.filter((t) => uncertain(d, t.p)).length, scalp: {}, eeg: {} };
  for (const h of heads) { const c = scalpCover(S, L, W, h); o.scalp[h.name] = { goesIn: h.goesIn, scalpCm2: r1(c.scalpCm2), facingShell: pc(c.facing), underTile: pc(c.tile), underActive: pc(c.active), underTileWithin12mm: pc(c.close) }; const e = eeg(L, W, sites.find((x) => x.name === h.name)!.land); o.eeg[h.name] = { sites: e.filter((x) => x.inReach).length, missed: e.filter((x) => !x.inReach).map((x) => `${x.site}${Number.isFinite(x.over) ? " by " + r1(x.over) : ""}`), detail: full ? e.map((x) => ({ site: x.site, tile: x.tile, offsetMm: r1(x.offset), overMm: r1(x.over), gapMm: r1(x.gap), ok: x.inReach })) : undefined }; }
  let part: ReturnType<typeof clusters> | null = null; if (mode !== "free") { part = clusters(L.tiles, L.mate, NEAR * W); o.controllers = { count: part.clusters.length, least: part.floor, proven: part.proven, longestSpanMm: r1(longestSpan(L, W, part.clusters)), sizes: part.clusters.map((c) => c.length).sort((x, y) => y - x) }; }
  let map: any = null, pic = ""; if (full) {
    const m = heads.find((h) => h.name === "median")!, z = zoneMap(S, L, W, m); o.zones = z.rows.map((q) => ({ zone: q.zone, oldSockets: q.oldSockets, newTiles: q.newTiles.length, scalpCm2: r1(q.scalpCm2), coveredShare: pc(q.share) }));
    const label = `${d.label}: ${L.tiles.length} tiles of ${W} mm${mode === "sitesFirst" ? ", electrode sites first" : ""}`;
    pic = svg(S, d, L, W, part!.clusters, sites, label, [`Mirror-symmetric. Upper bound by area ${j.sizes[W].areaBound}. Controllers: ${part!.clusters.length}.`]);
    map = { shell: id, search: mode, label, tileMm: W, clusters: part!.clusters.map((c, i) => ({ id: `P${i + 1}`, centre: c[0]! + 1, tiles: c.map((x) => x + 1) })), sockets: L.tiles.map((t, i) => ({ id: i + 1, xMm: r3(t.p[0]), yMm: r3(t.p[1]), zMm: r3(t.p[2]), normal: t.n, flatDirection: t.e, mirrorOf: L.mate[i]! + 1, nearestOldSocket: z.nearestOld[i], zones: z.rows.filter((q) => q.newTiles.includes(i + 1)).map((q) => q.zone), positionUncertain: uncertain(d, t.p) })) };
  } return { o, map, pic };
}
async function study(write: boolean) {
  const lay = load().layouts, todo = Object.keys(lay).flatMap((id) => SIZES.flatMap((W) => MODES.filter((m) => lay[id].sizes[W][m]).map((m) => ({ id, W, m })))), full = (t: any) => (t.m === "symmetric" || t.m === "sitesFirst") && REC.some(([i, w]) => i === t.id && w === t.W), res: any[] = Array(todo.length); let next = 0;
  await Promise.all(Array.from({ length: PROCS }, async () => { while (next < todo.length) { const i = next++, t = todo[i]!, p = Bun.spawn(["bun", import.meta.path, "--one", t.id, String(t.W), t.m, String(full(t))], { stdout: "pipe", stderr: "inherit" }), x = await new Response(p.stdout).text(); if (await p.exited) throw new Error("study failed " + JSON.stringify(t)); res[i] = JSON.parse(x); } }));
  const out: any = {}, maps: any[] = []; todo.forEach((t, i) => { ((out[t.id] ??= {})[t.W] ??= {})[t.m] = res[i].o; if (res[i].map) { maps.push(res[i].map); if (write) writeFileSync(join(HERE, `layout-${t.id}-${t.W}mm${t.m === "sitesFirst" ? "-sites-first" : ""}.svg`), res[i].pic); } });
  const map = { _status: "PROPOSAL ONLY. Not a controlled socket map; does not replace hardware/np_socket_map_v1.json. The principal has not chosen a layout.", _generator: "hardware/design/checks/packing/packing.ts --study", _frame: "mm, frame of hardware/design/cad/skeleton/surface.ts: +x forward, +y right, +z down, z = 0 the plane the helmet stands on. The front and back labels of the scan may be reversed. Head-shaped shells: z = 0 the ear-eye plane, x = 0 midway between the ears.", layouts: maps };
  if (write) { save("study", out); writeFileSync(join(HERE, "proposed-socket-map.json"), JSON.stringify(map, null, 1).replace(/\[\s+([-\d.]+),\s+([-\d.]+),\s+([-\d.]+)\s+\]/g, "[$1, $2, $3]") + "\n"); } return out;
}

// ── commands ─────────────────────────────────────────────────────────────────
const SENS: { id: string; label: string; o?: Partial<TileSpec>; keep?: KeepOut[]; scale?: number }[] = [
  { id: "base", label: "Base case" }, { id: "bevel", label: "Tile rims bevelled, so bodies meet at the centre plane and not 4.1 mm nearer the scalp", o: { hIn: 0 } },
  { id: "gap05", label: "0.5 mm air gap between neighbours", o: { gap: 0.5 } }, { id: "gap1", label: "1 mm air gap", o: { gap: 1 } }, { id: "gap2", label: "2 mm (a thin wall between sockets)", o: { gap: 2 } },
  { id: "edge+5", label: "Whole tile at least 5 mm above the edge", o: { edge: 5 } }, { id: "edge+10", label: "At least 10 mm above", o: { edge: 10 } }, { id: "edge-5", label: "Edge really 5 mm lower than traced", o: { edge: -5 } },
  { id: "fit", label: "Assumed strips for the forehead bridge and rear cradle: 60 mm wide, 20 mm high, on the midline", keep: [{ end: "front", half: 30, up: 20 }, { end: "rear", half: 30, up: 20 }] },
  { id: "all", label: "Ordinary allowances together: 1 mm air gap, 5 mm at the edge, and the assumed strips", o: { gap: 1, edge: 5 }, keep: [{ end: "front", half: 30, up: 20 }, { end: "rear", half: 30, up: 20 }] },
  { id: "k97", label: "Face 6 % smaller than measured (low end of the range)", scale: 0.97 }, { id: "k103", label: "Face 6 % larger (high end)", scale: 1.03 },
];
const [cmd, arg, a2, a3, a4] = process.argv.slice(2);
if (import.meta.main) {
  if (cmd === "--job") console.log(JSON.stringify(runJob(JSON.parse(arg!))));
  else if (cmd === "--test") console.log(JSON.stringify(runTest(arg!)));
  else if (cmd === "--one") { const r = studyOne(arg!, +a2!, a3 as Mode, a4 === "true"); await Bun.write(Bun.stdout, JSON.stringify(r)); }
  else if (cmd === "--tests") { const t = await Promise.all(["flat1", "flat0", "sphere20", "d12", "d24", "body", "clusters"].map(async (k) => JSON.parse(await new Response(Bun.spawn(["bun", import.meta.path, "--test", k], { stdout: "pipe", stderr: "inherit" }).stdout).text()))); save("tests", t); console.table(t.map((x) => ({ test: x.test.slice(0, 60), known: x.known, got: x.got }))); }
  else if (cmd === "--pack") await packShell(arg!);
  else if (cmd === "--deep") { // more seeds and more moves on the symmetric layouts; keeps whichever is better
    const only40 = a2 === "40", jobs = only40 ? [11, 12, 13, 14, 15, 16].map((seed): Job => ({ shell: arg!, W: 40, mode: "symmetric", seed, starts: 60, moves: 900 })) : SIZES.flatMap((W) => [21, 22].map((seed): Job => ({ shell: arg!, W, mode: "symmetric", seed, starts: 40, moves: arg === "k80" ? 220 : 700 }))), res = await pool(jobs), out = load().layouts[arg!], d = defOf(arg!), S = surfOf(d), heads = seatAll(d).map((h) => ({ name: h.name, land: landSites(S, h) })), note: string[] = [];
    for (const W of SIZES) { const now = out.sizes[W].symmetric; let b = { n: now.n, score: eegScore(W, heads)(now), L: { tiles: now.tiles, mate: now.mate } } as any; jobs.forEach((j, i) => { if (j.W === W && better(res[i], b)) b = res[i]; }); note.push(`${W}: ${now.n} -> ${b.n}`); out.sizes[W].symmetric = { n: b.n, ...b.L }; } save("layouts", out, arg!); console.log(arg, note.join(" | "));
  }
  else if (cmd === "--sites") { // tiles placed on the median head's electrode sites first, the rest filled in round them
    const jobs = SIZES.flatMap((W) => (W === 40 ? [1, 2, 3] : [1, 2]).map((seed): Job => ({ shell: arg!, W, mode: "sitesFirst", seed, starts: 40, moves: 450 }))), res = await pool(jobs), out = load().layouts[arg!], note: string[] = [];
    for (const W of SIZES) { let b: any = null; jobs.forEach((j, i) => { if (j.W === W && better(res[i], b)) b = res[i]; }); note.push(`${W}: ${b.n}`); if (b.n) out.sizes[W].sitesFirst = { n: b.n, ...b.L }; } save("layouts", out, arg!); console.log(arg, "sites first", note.join(" | "));
  } else if (cmd === "--find80") {
    const ks = (arg ?? "1.32,1.33,1.34,1.35,1.36,1.37,1.38").split(",").map(Number), W = 40, seeds = a2 === "deep" ? [11, 12, 13] : [1], all = await pool(ks.flatMap((k) => seeds.map((seed) => ({ shell: `k${Math.round(k * 1000)}`, W, mode: "symmetric" as Mode, seed, starts: a2 === "deep" ? 60 : 20, moves: a2 === "deep" ? 900 : 450 })))), res = ks.map((_, i) => all.slice(i * seeds.length, (i + 1) * seeds.length).sort((x, y) => y.n - x.n)[0]!), j = load().find80 ?? { runs: {} };
    ks.forEach((k, i) => { ((j.runs[W] ??= {})[k.toFixed(3)] = { tiles: Math.max(res[i]!.n, a2 === "deep" ? j.runs[W]?.[k.toFixed(3)]?.tiles ?? 0 : 0), search: a2 === "deep" ? "long" : "short", faceCm2: r1(surfOf(defOf(`k${Math.round(k * 1000)}`)).areaCm2) }); }); const good = Object.entries<any>(j.runs[40] ?? {}).filter(([, v]) => v.tiles >= 80).map(([k]) => +k).sort((x, y) => x - y)[0]; if (good) j.chosen = good; save("find80", j); console.log(W, JSON.stringify(j.runs[W]), "chosen", j.chosen);
  } else if (cmd === "--sens") {
    const jobs = SENS.flatMap((x) => [["present", 1, 1], ["L104B94", 1.04, 0.94]].map(([id]) => ({ x, id: id as string }))); // scale rows apply to the present shell only
    const use = jobs.filter((q) => !(q.x.scale && q.id !== "present")), res = await pool(use.map((q): Job => ({ shell: q.x.scale ? `k${Math.round(q.x.scale * 1000)}` : q.id, W: 40, mode: "symmetric", seed: 1, o: q.x.o, keep: q.x.keep, moves: 200 }))), out: any[] = SENS.map((x) => { const v: any = { id: x.id, label: x.label }; use.forEach((q, i) => { if (q.x === x) v[q.id] = res[i]!.n; }); return v; }); save("sensitivity", out); console.table(out.map((x) => ({ ...x, label: x.label.slice(0, 60) })));
  } else if (cmd === "--fitone") { const d = defOf(arg!), sh = fitShell(d); console.log(JSON.stringify(summarise(GROUPS.filter((g) => g.main).flatMap((g) => people(g, 40).map((q) => test(sh, q)))))); }
  else if (cmd === "--fit80") { const ids = ["present", "k80"], out: any = {}; await Promise.all(ids.map(async (id) => { const s = JSON.parse(await new Response(Bun.spawn(["bun", import.meta.path, "--fitone", id], { stdout: "pipe", stderr: "inherit" }).stdout).text()); out[id] = { pass: s.pass, eightWithoutOz: s.eightWithoutOz, meanGapMm: s.meanGap, gapSideMm: s.gapSide, frontPlusRearMm: s.slackFrontRear, faceWithin12mmCm2: s.withinCm2[3], peoplePerGroup: 40 }; })); save("fit80", out); console.log(JSON.stringify(out, null, 1)); }
  else if (cmd === "--study") { await study(true); console.log("study written"); }
  else if (cmd === "--check") {
    let bad = 0; const j = load(); for (const [id, v] of Object.entries<any>(j.layouts)) { const S = surfOf(defOf(id)); for (const W of SIZES) for (const m of MODES) { const L = v.sizes[W][m]; if (!L) continue; const a = audit(S, L, spec(W)); if (a.tiles !== L.n || a.minClear < -0.005 || a.minEdge < -0.005) { bad++; console.log("FAIL", id, W, m, a); } } }
    const again = await study(false); if (JSON.stringify(again) !== JSON.stringify(j.study)) { bad++; console.log("FAIL study differs"); } console.log(bad ? `${bad} problem(s)` : "all stored layouts pass and the study repeats exactly"); process.exit(bad ? 1 : 0);
  } else console.log("see the header of packing.ts for commands");
}
