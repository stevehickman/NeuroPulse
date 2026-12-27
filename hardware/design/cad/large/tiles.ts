/**
 * How many 40 mm tiles fit the idealized large helmet, with the packer of checks/packing. Writes tiles.json and layout-*.svg.
 *   bun hardware/design/cad/large/tiles.ts --search    about 1 min; seeded, so it repeats exactly
 *   bun hardware/design/cad/large/tiles.ts --check     re-audit the stored layouts, exit 1 on a fault
 * "none": the most that fit. "allowances": 1 mm of air between tiles, 5 mm at the edge, and a 60 × 20 mm strip kept free front and rear for the fit parts (all assumed).
 */
import { join } from "path";
import { ASSUME, Head, pooledHead, seat } from "../../checks/headfit";
import { audit, body, dot, headSurf, hexCm2, len, mul, add, sag, search, spec, sub, type KeepOut, type Layout, type V3 } from "../../checks/packing/pack-core";
import { clusters, eeg, eegScore, faceCover, gaps, landSites, longestSpan, scalpCover, svg, type Seated } from "../../checks/packing/pack-study";
import { without } from "../../checks/packing/two-size";
import { edgeZ, headOf, LARGE, shellOf } from "./shape";
const HERE = import.meta.dir, FILE = join(HERE, "tiles.json"), W = 40, OK = [3, 5, 6, 7], r1 = (x: number) => Math.round(x * 10) / 10, r3 = (x: number) => Math.round(x * 1e3) / 1e3;
type Case = "none" | "allowances"; const KEEP: KeepOut[] = [{ end: "front", half: 30, up: 20 }, { end: "rear", half: 30, up: 20 }];
const h0 = headOf(LARGE), surf = (c: Case) => headSurf("large", h0.zg, (u) => h0.ray(u) as V3, (p) => h0.grad(...p) as V3, (p) => p[2] - edgeZ(h0, p[0]), c === "allowances" ? KEEP : []), sp = (c: Case) => spec(W, c === "allowances" ? { gap: 1, edge: 5 } : {});
const seated = (): Seated[] => { const sh = shellOf(LARGE); return ([["median", 0.5], ["large", 0.85]] as const).map(([name, q]) => { const p = pooledHead(q), h = new Head(p.L, p.B, p.H, p.p), s = seat(sh, h); return { name, head: h, tiles: s.tiles, eeg: s.eeg, goesIn: s.reach >= 5.7 }; }); };
const pass = (c: Case, L: Layout) => { const a = audit(surf(c), L, sp(c)), s = sp(c); return a.minClear >= s.gap - 0.005 && a.minEdge >= s.edge - 0.005; };
function job(c: Case, seed: number) {
  const S = surf(c), land = seated().map((h) => ({ name: h.name, land: landSites(S, h) })), sites = eegScore(W, land); const by = new Map<number, { n: number; boards: number; v: number; L: Layout }>();
  const note = (L: Layout) => { const k = clusters(L.tiles, L.mate, 1.25 * W, 60000, OK).clusters.length; if (!k) return 0; const n = L.tiles.length, v = sites(L); const old = by.get(n); if (!old || k < old.boards || (k === old.boards && v > old.v)) by.set(n, { n, boards: k, v, L: { tiles: L.tiles.map((t) => ({ ...t })), mate: [...L.mate] } }); return k; };
  const score = (L: Layout) => { const k = note(L); let q = k ? 1000 - 10 * k : 0; if (!k) for (let i = 0; i < L.tiles.length; i++) if (L.mate[i]! >= i) { const n = note(without(L, [i, L.mate[i]!])); if (n) q = Math.max(q, 500 - 10 * n); } return q + sites(L); };
  const L = search(S, sp(c), { sym: true, seed, starts: 40, moves: 500, score }); return { c, seed, full: L, groups: [...by.values()].sort((a, b) => b.n - a.n).slice(0, 3) };
}
/** Front to back; of a mirror pair, left comes first. */
const renumber = (L: Layout): Layout => { const ang = (i: number) => Math.atan2(-L.tiles[i]!.p[2], L.tiles[i]!.p[0]), key = (i: number) => Math.min(ang(i), ang(L.mate[i]!)), o = L.tiles.map((_, i) => i).sort((a, b) => key(a) - key(b) || Math.min(a, L.mate[a]!) - Math.min(b, L.mate[b]!) || L.tiles[a]!.p[1] - L.tiles[b]!.p[1]); return { tiles: o.map((i) => L.tiles[i]!), mate: o.map((i) => o.indexOf(L.mate[i]!)) }; };
/** Worst difference at a tile's corners between the shell and the tile's own 87 mm dome, mm. */
const dome = (t: Layout["tiles"][number]) => { const R = W / Math.sqrt(3), b = body(t, W), up = (p: V3): V3 => [p[0], p[1], -p[2]]; return Math.max(...b.v.flatMap((v) => [v, mul(v, -1)]).map((v) => { const q = add(t.p, mul(v, R / len(v))); let lo = -10, hi = 40; for (let i = 0; i < 30; i++) { const m = (lo + hi) / 2, w = up(sub(q, mul(t.n, m))); if (h0.f(...w) > 1) lo = m; else hi = m; } return Math.abs(lo - sag(R)); })); };
const cmd = process.argv[2];
if (cmd === "--job") await Bun.write(Bun.stdout, JSON.stringify(job(process.argv[3] as Case, +process.argv[4]!)));
else if (cmd === "--search") {
  const jobs = [...[1, 2, 3].map((s) => ["none", String(s)]), ...Array.from({ length: 11 }, (_, i) => ["allowances", String(i + 1)])]; let next = 0; const res: any[] = [];
  await Promise.all(Array.from({ length: 7 }, async () => { while (next < jobs.length) { const i = next++, p = Bun.spawn(["bun", import.meta.path, "--job", ...jobs[i]!], { stdout: "pipe", stderr: "inherit" }); res[i] = JSON.parse(await new Response(p.stdout).text()); if (await p.exited) throw new Error("job failed"); } }));
  const out: any = { _generator: "hardware/design/cad/large/tiles.ts --search", _status: "PROPOSAL ONLY. Not a controlled socket map.", _frame: "mm: +x forward, +y right, +z DOWN (as checks/packing); origin midway between the ear canals", size: LARGE, cases: {} }, me = seated();
  for (const c of ["none", "allowances"] as Case[]) {
    const mine = res.filter((r) => r.c === c), full = mine.map((r) => r.full as Layout).sort((a, b) => b.tiles.length - a.tiles.length)[0]!, gs = mine.flatMap((r) => r.groups).sort((a, b) => b.n - a.n || a.boards - b.boards || b.v - a.v), less = gs.find((g) => g.n === gs[0].n - 1), L = renumber((less && gs[0].boards - less.boards >= 2 ? less : gs[0]).L) /* one socket fewer if that saves two boards */, S = surf(c);
    if (![full, L].every((x) => pass(c, x))) throw new Error("a layout fails its audit");
    const cl = clusters(L.tiles, L.mate, 1.25 * W, 400000, OK), a = audit(S, L, sp(c)), d = L.tiles.map(dome).sort((x, y) => x - y), land = me.map((h) => ({ name: h.name, land: landSites(S, h) })), gp = gaps(S, L, W);
    out.cases[c] = { faceCm2: r1(S.areaCm2), areaBound: Math.floor(S.areaCm2 / hexCm2(W)), fullest: full.tiles.length, bySeed: mine.map((r) => [r.full.tiles.length, r.groups.map((g: any) => `${g.n} in ${g.boards}`).join(", ")]), sockets: L.tiles.length, boards: cl.clusters.map((g) => g.map((i) => i + 1)), longestGroupMm: Math.round(longestSpan(L, W, cl.clusters)), minBodyGapMm: r3(a.minClear), lowestRimAboveEdgeMm: r3(a.minEdge), faceCoveredPct: r1(100 * faceCover(S, L, W).share), largestHoleMm: r1(gp.largestMm), domeMismatchMm: { median: r1(d[Math.floor(d.length / 2)]!), worst: r1(d.at(-1)!) },
      scalp: Object.fromEntries(me.map((h) => { const s = scalpCover(S, L, W, h); return [h.name, { scalpCm2: Math.round(s.scalpCm2), underTilePct: r1(100 * s.tile), underTileWithin12mmPct: r1(100 * s.close) }]; })), eegSitesUnderATile: Object.fromEntries(land.map((h) => [h.name, eeg(L, W, h.land).filter((x) => x.inReach).map((x) => x.site)])),
      sockets_mm: L.tiles.map((t, i) => ({ id: i + 1, p: t.p.map(r3), normal: t.n.map((x) => Math.round(x * 1e6) / 1e6), flat: t.e.map((x) => Math.round(x * 1e6) / 1e6), mirror: L.mate[i]! + 1 })) };
    await Bun.write(join(HERE, `layout-${c}.svg`), svg(S, { id: "large", label: "Idealized large", head: [0, 0], heads: [] }, L, W, cl.clusters, land, `Idealized large: ${L.tiles.length} tiles of 40 mm${c === "allowances" ? ", with spare room" : ""}`, [`Mirror-symmetric. ${cl.clusters.length} controller boards.`]).replace("Front is up, but the scan's front and back labels may be reversed. ", "Front is up. "));
    const { sockets_mm, boards, ...show } = out.cases[c]; console.log(c, "boards", boards.map((g: number[]) => g.length).join(" "), JSON.stringify(show));
  }
  await Bun.write(FILE, JSON.stringify(out, null, 1) + "\n");
} else if (cmd === "--check") {
  const j = await Bun.file(FILE).json(); let bad = 0; for (const c of ["none", "allowances"] as Case[]) { const L: Layout = { tiles: j.cases[c].sockets_mm.map((s: any) => ({ p: s.p, n: s.normal, e: s.flat })), mate: j.cases[c].sockets_mm.map((s: any) => s.mirror - 1) }; if (!pass(c, L)) bad++; console.log(c, L.tiles.length, "tiles", pass(c, L) ? "pass" : "FAIL"); } process.exit(bad ? 1 : 0);
}
