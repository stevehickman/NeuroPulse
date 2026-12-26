/**
 * What a finished layout means (program plan G2): scalp covered, gaps, electrode sites, old zones, controllers, drawing. Used by packing.ts.
 * Head model, seating and populations come from ../headfit.ts (z up there, z down here).
 */
import { readFileSync } from "fs";
import { join } from "path";
import { Head, headShell, pooledHead, scaledShell, seat, sites1020, SITES, ASSUME, type Person, type Pose, type Shell } from "../headfit";
import { add, along, BEZEL_W, body, cross, dot, headSurf, hexDist, len, POD, mul, RAD, scanSurf, sub, unit, type KeepOut, type Layout, type Surf, type Tile, type V3 } from "./pack-core";
import type { ShellScale } from "../../cad/skeleton/surface";

const ROOT = join(import.meta.dir, "../../../..");
export const flip = (a: V3): V3 => [a[0], a[1], -a[2]];

// ── shells ───────────────────────────────────────────────────────────────────
export interface ShellDef { id: string; label: string; scale?: ShellScale; /** Head-shaped: quantiles of length and of breadth and height. */ head?: [number, number]; heads: ("small" | "median" | "large")[] }
export const scaled = (id: string, label: string, scale: ShellScale): ShellDef => ({ id, label, scale, heads: ["small", "median", "large"] });
export const SHELLS: Record<string, ShellDef> = {
  present: scaled("present", "Present", {}),
  L104B94: scaled("L104B94", "4 % longer, 6 % narrower", { length: 1.04, breadth: 0.94 }),
  small60: { id: "small60", label: "Head-shaped, small", head: [0.6, 0.6], heads: ["small", "median"] },
  one99: { id: "one99", label: "Head-shaped, large", head: [0.99, 0.97], heads: ["median", "large"] },
};
const headOf = (d: ShellDef) => { const q = pooledHead(d.head![1]), p = pooledHead(0.8).p; return new Head(pooledHead(d.head![0]).L, q.B, q.H, p); };
export function surfOf(d: ShellDef, keepOuts: KeepOut[] = []): Surf {
  if (!d.head) return scanSurf(d.id, d.scale, keepOuts);
  const h0 = headOf(d), h = h0.grown(ASSUME.hairCompressed), k = h0.a / h.a;
  return headSurf(d.id, h0.zg, (u) => h.ray(u, h0.zg), (p) => h.grad(...p), (p) => p[2] - h0.scalpEdge(p[0] * k), keepOuts);
}
export const fitShell = (d: ShellDef): Shell => d.head ? headShell(d.id, d.label, headOf(d), ASSUME.hairCompressed) : scaledShell(d.id, d.label, d.scale?.length ?? 1, d.scale?.breadth ?? 1, d.scale?.height ?? 1);

// ── heads ────────────────────────────────────────────────────────────────────
/** Pooled quantiles of the six main groups, every dimension at the same quantile. */
export const QUANT = { small: 0.05, median: 0.5, large: 0.85 } as const;
const person = new Map<string, Person>();
export function headAt(k: keyof typeof QUANT): Head { let q = person.get(k); if (!q) person.set(k, (q = pooledHead(QUANT[k]))); return new Head(q.L, q.B, q.H, q.p); }
export const toHead = (s: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD), X = s[0] - q.tx, Z = s[2] - q.tz; return [c * X - n * Z, s[1], n * X + c * Z]; };
const toShell = (h: V3, q: Pose): V3 => { const c = Math.cos(q.pitch * RAD), n = Math.sin(q.pitch * RAD); return [c * h[0] + n * h[2] + q.tx, h[1], -n * h[0] + c * h[2] + q.tz]; };
export interface Seated { name: string; head: Head; tiles: Pose; eeg: Pose; goesIn: boolean }
export function seatAll(d: ShellDef): Seated[] { const sh = fitShell(d); return d.heads.map((k) => { const h = headAt(k), s = seat(sh, h); return { name: k, head: h, tiles: s.tiles, eeg: s.eeg, goesIn: s.reach >= 5.7 }; }); }
/** Where the line outward from a scalp point meets the shell, in this folder's frame. */
export function land(S: Surf, h: Head, p: V3, q: Pose): { p: V3; gap: number; margin: number } {
  const n = unit(h.grad(...p)); let lo = -15, hi = 95; const at = (t: number) => flip(toShell(add(p, mul(n, t)), q));
  for (let i = 0; i < 18; i++) { const m = (lo + hi) / 2, w = at(m), f = S.foot(w); if (dot(sub(w, f.p), f.n) < 0) lo = m; else hi = m; } const w = at(lo); return { p: w, gap: lo, margin: S.margin(w) };
}
export type Landing = { site: string; p: V3; gap: number; margin: number };
export const landSites = (S: Surf, s: Seated): Landing[] => { const { pts } = sites1020(s.head); return SITES.slice(0, 9).map((k) => ({ site: k, ...land(S, s.head, pts[k], s.eeg) })); };

// ── inside a tile? ───────────────────────────────────────────────────────────
export const nearHex = (T: Tile[], W: number, p: V3): number => { let m = Infinity; for (const t of T) { if (Math.abs(p[0] - t.p[0]) > 60 || len(sub(p, t.p)) > 60) continue; m = Math.min(m, hexDist(t, W, p)); } return m; };

export interface EegHit { site: string; tile: number; /** Site to tile centre, mm. */ offset: number; /** How far the pod sticks out of the active field, mm (negative: inside by that much). */ over: number; gap: number; inReach: boolean }
/** For each site, a tile whose active field can hold a whole pod there. Each tile serves one site. NP-HW-EEGNET-001 §1.4 allows 14.5 mm from the centre in any direction, which is true only towards a corner; towards a flat it is 11.8 mm. */
export function eeg(L: Layout, W: number, sites: Landing[]): EegHit[] {
  const used = new Set<number>(), out = new Map<string, EegHit>();
  const cand = sites.flatMap((s) => L.tiles.map((t, i) => { const d = sub(s.p, t.p); return { s, i, o: len(sub(d, mul(t.n, dot(d, t.n)))), x: len(d) > 60 ? 99 : hexDist(t, W - 2 * BEZEL_W, s.p) + POD }; })).filter((c) => c.s.margin >= 0 && c.x < 60).sort((a, b) => a.x - b.x);
  for (const c of cand) { if (c.x > 0 || out.has(c.s.site) || used.has(c.i)) continue; used.add(c.i); out.set(c.s.site, { site: c.s.site, tile: c.i + 1, offset: c.o, over: c.x, gap: c.s.gap, inReach: true }); }
  return sites.map((s) => out.get(s.site) ?? (() => { const c = cand.find((q) => q.s === s); return { site: s.site, tile: c ? c.i + 1 : 0, offset: c ? c.o : NaN, over: c ? c.x : NaN, gap: s.gap, inReach: false }; })());
}
/** Tie-break for the search: electrode sites served, the median head counting double. */
export const eegScore = (W: number, all: { name: string; land: Landing[] }[]) => (L: Layout) => { let v = 0; for (const h of all) for (const x of eeg(L, W, h.land)) v += (x.inReach ? 1 : x.over < 15 ? 0.4 * (1 - x.over / 15) : 0) * (h.name === "median" ? 2 : 1); return v; };

// ── coverage and gaps ────────────────────────────────────────────────────────
export interface Cover { faceCm2: number; tileCm2: number; share: number; activeCm2: number }
export function faceCover(S: Surf, L: Layout, W: number): Cover { let a = 0, act = 0; for (const s of S.samples) { const d = nearHex(L.tiles, W, s.p); if (d <= 0) a += s.w; if (d <= -BEZEL_W) act += s.w; } return { faceCm2: S.areaCm2, tileCm2: a, share: a / S.areaCm2, activeCm2: act }; }
/** Scalp points, evenly spread, with area weights (cm²): forehead above the brow, down to the ear tops and the inion line. */
export function scalp(h: Head, n = 6000): { p: V3; w: number }[] {
  const o: { p: V3; w: number }[] = [], zl = -0.75;
  for (let i = 0; i < n; i++) { const z = 1 - ((i + 0.5) / n) * (1 - zl), c = Math.sqrt(1 - z * z), a = i * 2.399963229728653, d: V3 = [c * Math.cos(a), c * Math.sin(a), z], p = h.ray(d); if (!h.onScalp(p)) continue; const r = Math.hypot(p[0], p[1], p[2] - h.zg); o.push({ p, w: (r * r / Math.max(0.05, dot(unit(h.grad(...p)), d))) * (2 * Math.PI * (1 - zl) / n) / 100 }); }
  return o;
}
export interface ScalpCover { scalpCm2: number; facing: number; tile: number; active: number; /** Under a tile and no more than 12 mm from the shell. */ close: number }
export function scalpCover(S: Surf, L: Layout, W: number, s: Seated): ScalpCover {
  let A = 0, f = 0, t = 0, act = 0, cl = 0; for (const q of scalp(s.head, 3000)) { A += q.w; const g = land(S, s.head, q.p, s.tiles); if (g.margin < 0) continue; f += q.w; const d = nearHex(L.tiles, W, g.p); if (d <= 0) { t += q.w; if (g.gap <= 12) cl += q.w; } if (d <= -BEZEL_W) act += q.w; }
  return { scalpCm2: A, facing: f / A, tile: t / A, active: act / A, close: cl / A };
}
/** Empty places on the face where a circle half a tile across fits, clear of tiles and of the edge. */
export function gaps(S: Surf, L: Layout, W: number): { count: number; largestMm: number; at: V3[] } {
  const c = S.samples.map((s) => { const m = S.margin(s.p), d = m < W / 4 ? 0 : Math.min(m, nearHex(L.tiles, W, s.p)); return { p: s.p, d }; }).sort((a, b) => b.d - a.d), at: V3[] = [];
  for (const q of c) { if (q.d < W / 4) break; if (at.every((p) => len(sub(p, q.p)) >= W / 2)) at.push(q.p); } return { count: at.length, largestMm: 2 * (c[0]?.d ?? 0), at };
}
/** Is this place in the labelled-front patch where fit hardware hid the bowl (surface-report.md §4.2)? Scan-based shells only. */
export function uncertain(d: ShellDef, p: V3): boolean {
  if (d.head) return false; const l = d.scale?.length ?? 1, b = d.scale?.breadth ?? 1, h = d.scale?.height ?? 1, q: V3 = [p[0] / l, p[1] / b, p[2] / h + 55], az = Math.atan2(q[1], q[0]) / RAD, el = Math.atan2(-q[2], Math.hypot(q[0], q[1])) / RAD;
  return az >= -40 && az <= 40 && el <= 55; // the report gives -40 to +38; widened to +40 so that mirror pairs are marked alike
}

// ── old zones ────────────────────────────────────────────────────────────────
interface OldSocket { id: number; row: number; x: number }
export const oldMap: { sockets: OldSocket[] } = JSON.parse(readFileSync(join(ROOT, "hardware/np_socket_map_v1.json"), "utf8"));
/** name -> sockets, from the authored zone file. */
export const zones: Record<string, number[]> = (() => { const t = readFileSync(join(ROOT, "protocols/predefined/00-zones.npps"), "utf8"), o: Record<string, number[]> = {}; for (const m of t.matchAll(/^zone "([^"]+)" \{[\s\S]*?^\s+sockets: \[([^\]]*)\]/gm)) o[m[1]!] = m[2]!.split(",").map(Number); return o; })();
/**
 * Where each old socket sits on a head, read from its documented meaning and not from its millimetre position: row r at 0.08 + 0.86 r / 11 of
 * the nasion-inion arc, and x lattice steps of 40 mm on a 419 mm ear-to-ear arc. The side-to-side arcs are cut by planes through the two ears.
 */
export function oldOnHead(h: Head): { id: number; p: V3 }[] {
  const ray = (b: number, t: number): V3 => h.ray([Math.cos(b) * Math.cos(t), Math.sin(t), Math.sin(b) * Math.cos(t)], 0), arc = (f: (i: number) => V3, n: number) => { const P = Array.from({ length: n + 1 }, (_, i) => f(i / n)), c = [0]; for (let i = 1; i <= n; i++) c.push(c[i - 1]! + len(sub(P[i]!, P[i - 1]!))); return (q: number) => { const w = q * c[n]!; let i = 1; while (i < n && c[i]! < w) i++; return (i - 1 + (w - c[i - 1]!) / (c[i]! - c[i - 1]!)) / n; }; };
  const nas = h.ray([1, 0, 0], ASSUME.sellionHeightFrac * h.H), b0 = Math.atan2(nas[2], nas[0]), bAt = (q: number) => b0 + q * (Math.PI - b0), sag = arc((q) => ray(bAt(q), 0), 200);
  return oldMap.sockets.map((s) => { const b = bAt(sag(0.08 + (s.row / 11) * 0.86)), cor = arc((q) => ray(b, (q - 0.5) * Math.PI), 200); return { id: s.id, p: ray(b, (cor(0.5 + (s.x * 40) / 419) - 0.5) * Math.PI) }; });
}
export interface ZoneRow { zone: string; oldSockets: number; newTiles: number[]; scalpCm2: number; coveredCm2: number; share: number }
/** The scalp is divided among the old sockets (each point to the nearest), so a zone is a patch of scalp; a new tile takes the zones of the old socket nearest to its centre. */
export function zoneMap(S: Surf, L: Layout, W: number, s: Seated): { rows: ZoneRow[]; nearestOld: number[] } {
  const old = oldOnHead(s.head), near = (p: V3) => { let m = Infinity, k = 0; for (const o of old) { const d = len(sub(o.p, p)); if (d < m) { m = d; k = o.id; } } return k; };
  const nearestOld = L.tiles.map((t) => near(s.head.nearest(toHead(flip(t.p), s.tiles)).foot)), pts = scalp(s.head, 4000).map((q) => { const g = land(S, s.head, q.p, s.tiles); return { w: q.w, id: near(q.p), on: g.margin >= 0 && nearHex(L.tiles, W, g.p) <= 0 }; });
  return { nearestOld, rows: Object.entries(zones).map(([zone, ids]) => { const set = new Set(ids), mine = pts.filter((q) => set.has(q.id)), A = mine.reduce((a, q) => a + q.w, 0), c = mine.reduce((a, q) => a + (q.on ? q.w : 0), 0); return { zone, oldSockets: ids.length, newTiles: nearestOld.flatMap((o, i) => (set.has(o) ? [i + 1] : [])), scalpCm2: A, coveredCm2: c, share: c / A }; }) };
}

// ── controllers ──────────────────────────────────────────────────────────────
export interface Partition { clusters: number[][]; /** Fewest possible: every tile in one group of at most 7. */ floor: number; proven: boolean }
/**
 * Fewest clusters under the documented rules: a centre tile and an unbroken arc of its neighbours (CLUSTER-1, CONTIG-1), mirror-symmetric (SYM-1).
 * `allow` limits the group sizes; if no grouping exists, `clusters` comes back empty. A cluster holding a midline tile must be its own mirror image, so it is centred on the midline. Sizes 1 and 2 are used only when nothing else works.
 */
export function clusters(pos: { p: V3; n: V3; e: V3 }[], mate: number[], reach: number, cap = 400000, allow?: number[]): Partition {
  const N = pos.length, nb = pos.map((a, i) => { const b = cross(a.n, a.e); return pos.map((q, j) => ({ j, d: along(a, q), t: Math.atan2(dot(sub(q.p, a.p), b), dot(sub(q.p, a.p), a.e)) })).filter((q) => q.j !== i && q.d < reach).sort((x, y) => x.t - y.t).map((q) => q.j); });
  const touch = (i: number, j: number) => nb[i]!.includes(j), bit = (s: number[]) => s.reduce((m, i) => m | (1n << BigInt(i)), 0n), seen = new Set<bigint>(), all: { m: bigint; s: number[]; cost: number }[] = [];
  const half = (i: number) => mate[i] === i ? 0 : pos[i]!.p[1] > 0 ? 1 : -1;
  const offer = (s: number[]) => {
    if (allow && !allow.includes(s.length)) return;
    const h = s.map(half); if (h.includes(0) || (h.includes(1) && h.includes(-1))) { if (mate[s[0]!] !== s[0] || !s.every((i) => s.includes(mate[i]!))) return; } else if (h[0] === -1) return;
    const m = bit(s); if (seen.has(m)) return; seen.add(m); all.push({ m, s, cost: (h.includes(0) ? 1 : 2) * (s.length < 3 ? 1.02 : 1) });
  };
  for (let c = 0; c < N; c++) {
    offer([c]); const r = nb[c]!, n = r.length;
    for (let a = 0; a < n; a++) { const s = [c]; for (let k = 0; k < Math.min(n, 6); k++) { const q = r[(a + k) % n]!; if (k > 0 && !touch(q, s[s.length - 1]!)) break; s.push(q); offer([...s]); } }
  }
  const need = bit(pos.map((_, i) => i).filter((i) => half(i) >= 0)), by: (typeof all)[] = pos.map((_, i) => all.filter((a) => a.m & (1n << BigInt(i))).sort((x, y) => y.s.length - x.s.length));
  const count = (m: bigint) => { let k = 0; while (m) { m &= m - 1n; k++; } return k; }, midMask = bit(pos.map((_, i) => i).filter((i) => half(i) === 0)), neg = bit(pos.map((_, i) => i).filter((i) => half(i) < 0));
  let best = Infinity, sol: typeof all = [], nodes = 0; const memo = new Map<bigint, number>();
  const go = (left: bigint, cost: number, path: typeof all) => { // `left` holds the midline and right-hand tiles still to place
    if (++nodes > cap) return; if (!left) { if (cost < best - 1e-9) { best = cost; sol = [...path]; } return; }
    const lat = count(left & ~midMask); if (cost + Math.max(left & midMask ? 1 : 0, 2 * Math.ceil((lat - 3 * count(left & midMask)) / 7)) >= best - 1e-9) return;
    const old = memo.get(left); if (old !== undefined && old <= cost + 1e-9) return; memo.set(left, cost);
    const pool = left & midMask ? left & midMask : left; let pick = -1, few = Infinity, opts: typeof all = [];
    for (let i = 0; i < N; i++) if (pool & (1n << BigInt(i))) { const o = by[i]!.filter((a) => (a.m & ~neg & ~left) === 0n); if (o.length < few) { few = o.length; pick = i; opts = o; } } if (pick < 0) return;
    for (const o of opts) { path.push(o); go(left & ~o.m, cost + o.cost, path); path.pop(); }
  };
  go(need, 0, []);
  return { clusters: sol.flatMap((a) => (a.s.some((i) => half(i) === 0) ? [a.s] : [a.s, a.s.map((i) => mate[i]!)])), floor: Math.ceil(N / 7), proven: nodes <= cap };
}

/** Longest corner-to-corner distance within one group, mm (the documented 7-tile flower: 122.2). */
export function longestSpan(L: Layout, W: number, cl: number[][]): number { let m = 0; for (const g of cl) { const P = g.flatMap((i) => { const b = body(L.tiles[i]!, W); return b.v.flatMap((v) => [add(b.p, v), sub(b.p, v)]); }); for (const a of P) for (const b of P) m = Math.max(m, len(sub(a, b))); } return m; }

// ── drawing ──────────────────────────────────────────────────────────────────
const HUES = ["#d9e8f5", "#fbe3c8", "#dcefd8", "#f3d9e6", "#e6e0f3", "#f7efc4", "#d3ecec", "#efd9cf"];
/** Flat map of a layout seen from above, front up: distance from the middle is the angle from the crown, so tiles near the rim look stretched. */
export function svg(S: Surf, d: ShellDef, L: Layout, W: number, cl: number[][], heads: { name: string; land: Landing[] }[], title: string, notes: string[]): string {
  const c = S.foot(S.chart(0, 0)).p, o: V3 = [0, 0, c[2] + 88], K = 3.1, X = 420, Y = 440, at = (p: V3): [number, number] => { const q = unit(sub(p, o)), t = Math.acos(Math.max(-1, Math.min(1, -q[2]))) / RAD, f = Math.atan2(q[1], q[0]); return [X + t * K * Math.sin(f), Y - t * K * Math.cos(f)]; };
  const poly = (P: V3[]) => P.map((p) => at(p).map((v) => v.toFixed(1)).join(",")).join(" "), ring: V3[] = [];
  for (let a = -180; a < 180; a += 2) { let lo = 0, hi = 150; const pt = (t: number) => S.foot(add(o, mul([Math.sin(t * RAD) * Math.cos(a * RAD), Math.sin(t * RAD) * Math.sin(a * RAD), -Math.cos(t * RAD)], 80))).p; for (let i = 0; i < 20; i++) { const m = (lo + hi) / 2; if (S.margin(pt(m)) >= 0) lo = m; else hi = m; } ring.push(pt(lo)); }
  const colour = new Map<number, string>(); cl.forEach((g, k) => { const near = new Set<string>(); g.forEach((i) => L.tiles.forEach((t, j) => { if (!g.includes(j) && len(sub(t.p, L.tiles[i]!.p)) < 1.3 * W && colour.has(j)) near.add(colour.get(j)!); })); const h = HUES.find((x) => !near.has(x)) ?? HUES[k % HUES.length]!; g.forEach((i) => colour.set(i, h)); });
  const centre = new Set(cl.map((g) => g[0]!)), hexes = L.tiles.map((t, i) => { const b = body(t, W), v = [b.v[0]!, b.v[1]!, b.v[2]!, mul(b.v[0]!, -1), mul(b.v[1]!, -1), mul(b.v[2]!, -1)].map((q) => add(t.p, q)), [x, y] = at(t.p), u = uncertain(d, t.p); return `<polygon points="${poly(v)}" fill="${colour.get(i) ?? "#eee"}" stroke="#334" stroke-width="1.1"${u ? ' stroke-dasharray="5 3"' : ""}/><text x="${x.toFixed(1)}" y="${(y + 4.5).toFixed(1)}" text-anchor="middle" font-size="13"${centre.has(i) ? ' font-weight="700"' : ""} fill="#223">${i + 1}</text>`; });
  const med = heads.find((h) => h.name === "median") ?? heads[0]!, dots = med.land.filter((q) => q.margin >= -8).map((q) => { const [x, y] = at(q.p); return `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="4.5" fill="#b3261e"/><text x="${(x + 7).toFixed(1)}" y="${(y - 5).toFixed(1)}" font-size="12" fill="#b3261e" font-weight="700" stroke="#fff" stroke-width="3" paint-order="stroke">${q.site}</text>`; });
  const lines = [...notes, "Red dots: electrode sites on a median head. Bold number: centre tile of a controller group; neighbouring groups differ in colour.", ...(d.head ? [] : ["Dashed outline: tile in the scan's unreliable patch, position uncertain."]), "Front is up, but the scan's front and back labels may be reversed. Tiles near the rim look wider than they are."];
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 840 ${870 + lines.length * 19}" font-family="system-ui, sans-serif"><rect width="100%" height="100%" fill="#fff"/><text x="20" y="30" font-size="18" font-weight="700" fill="#112">${title}</text><text x="20" y="51" font-size="13" fill="#b3261e" font-weight="700">PROPOSAL, not a decision and not a controlled map</text>
<polygon points="${poly(ring)}" fill="#fafafa" stroke="#111" stroke-width="2.2"/>
${hexes.join("\n")}
${dots.join("\n")}
<text x="${X}" y="${Math.min(...ring.map((p) => at(p)[1])) - 8}" text-anchor="middle" font-size="13" fill="#444">front</text>
${lines.map((t, i) => `<text x="20" y="${868 + i * 19}" font-size="13" fill="#333">${t}</text>`).join("\n")}
</svg>
`;
}
