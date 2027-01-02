/**
 * Trace lengths over the controller boards, and the search for the best grouping. No command of its own; boards.ts calls it. CALCULATED.
 * A trace keeps 1 mm from the post's hole, crosses between plates only at the middle of facing flats, and is measured from the middle of the contact field to
 * the middle of the analogue area, as ../../interfaces/board-envelopes.ts measures it. Values marked (J) are judgement.
 */
import { dot, len, place, RAD, sub, type Mod, type V3 } from "../../module-shape/geom";
import { dir, FLOOR, IF, type Plan } from "./plan";

export const BACK = FLOOR[1], HOLE = IF.backFloor.holeForPostAndCap / 2, FIELD_AT = IF.contacts.middleOfFieldAtY as number, FIELD: [number, number] = [18.8, 9.2];
/** Plate: hexagon 39 across flats, about 85 % of the module's width as before (34 on 40); (J). A tongue at the contacts reaches 20.9, 1.3 past the spacer. */
export const PLATE = 39, TONGUE = 20.9, ROUND = HOLE + 1, EDGE_FLAT = 5, BEND_R = 12.5, RULE50 = 50, NEAR = 1.25 * 45;
/** Room beside the tool's blade (J, as the coordinator asked), and at the hook: two facing hooks can share a wall at 2.6 (../tool-catch/tool-catch.md). */
export const BLADE_ROOM = 1.15, HOOK_ROOM = 2.6, SAME = 0.5;
export const onFloor = (m: Mod, r: number, deg: number, up = 0): V3 => place(m, r * Math.cos(deg * RAD), r * Math.sin(deg * RAD), BACK + up);
const turnOf = (a: number, b: number) => Math.abs(((((a - b) % 360) + 540) % 360) - 180);
/** Shortest way between two points of one plate, round the hole. */
export function onPlate(r1: number, a1: number, r2: number, a2: number) { const d = turnOf(a1, a2) * RAD, p = Math.acos(ROUND / r1), q = Math.acos(ROUND / r2); return d <= p + q ? Math.sqrt(Math.max(0, r1 * r1 + r2 * r2 - 2 * r1 * r2 * Math.cos(d))) : Math.sqrt(r1 * r1 - ROUND ** 2) + Math.sqrt(r2 * r2 - ROUND ** 2) + ROUND * (d - p - q); }
export interface Bridge { i: number; j: number; ki: number; kj: number; turnDeg: number; needs: number; gap: number; cutTo: number; span: number }
export interface Spot { i: number; a: number }
export interface Run { socket: number; side: number; trace: number; area: number }
export interface Best { w: number; spots: Spot[]; runs: Run[]; used: Bridge[] }
const STEPS = Array.from({ length: 12 }, (_, q) => q * 30);

export function net(P: Plan) {
  const M = P.M, N = M.length, facing = (i: number, j: number) => { const d = sub(M[j]!.p, M[i]!.p); let k = 0, b = -9; for (let q = 0; q < 6; q++) { const v = dot(d, dir(M[i]!, 60 * q)); if (v > b + 1e-9) { b = v; k = q; } } return k; };
  const near = (i: number, j: number) => { const c = len(sub(M[i]!.p, M[j]!.p)), t = Math.acos(Math.min(1, dot(M[i]!.n, M[j]!.n))) / 2; return i !== j && (t < 1e-4 ? c : (c * t) / Math.sin(t)) < NEAR; };
  const bridges: Bridge[] = [];
  for (let i = 0; i < N; i++) for (let j = i + 1; j < N; j++) if (near(i, j)) { const ki = facing(i, j), kj = facing(j, i), th = Math.acos(Math.min(1, dot(M[i]!.n, M[j]!.n))), needs = 2 * EDGE_FLAT + BEND_R * th, gap = (a: number) => len(sub(onFloor(M[i]!, a, ki * 60), onFloor(M[j]!, a, kj * 60))); let a = PLATE / 2; while (a > 13 && gap(a) < needs) a -= 0.1; if (gap(a) >= needs) bridges.push({ i, j, ki, kj, turnDeg: th / RAD, needs, gap: gap(PLATE / 2), cutTo: a, span: gap(PLATE / 2) }); }
  /** Flats that a socket's contacts may use: the tool's blade and the hook need their room on both catch flats. */
  const sides = P.room.map((r, i) => { const w = [0, 1, 2].map((k) => Math.min(r[k]!, r[k + 3]!)), most = Math.max(...w), ok = [0, 1, 2].filter((k) => w[k]! >= Math.min(BLADE_ROOM, most) && Math.min(P.hook[i]![k]!, P.hook[i]![k + 3]!) >= HOOK_ROOM); if (!ok.length) throw new Error(`socket ${i + 1}: no turn with room for the tool`); return ok.flatMap((k) => [k, k + 3]); });
  /** The side of socket i's twin that mirrors side k of socket i. */
  const twinSide = (i: number, k: number) => { const d = dir(M[i]!, 60 * k), w: V3 = [d[0], -d[1], d[2]], m = M[P.mate[i]!]!; return (Math.round(Math.atan2(dot(w, m.b), dot(w, m.e)) / RAD / 60) + 6) % 6; };
  /** Port-to-port lengths inside a group. A flat that carries contacts (`busy`) lets no bridge through. */
  function ports(b: number[], busy?: Map<number, number>) {
    const Q: { i: number; k: number }[] = [], at = new Map<string, number>(), idx = (i: number, k: number) => { const s = `${i},${k}`; let n = at.get(s); if (n === undefined) { n = Q.length; at.set(s, n); Q.push({ i, k }); } return n; }, use = bridges.filter((x) => b.includes(x.i) && b.includes(x.j) && !(busy && (busy.get(x.i) === x.ki || busy.get(x.j) === x.kj))), E = use.map((x) => [idx(x.i, x.ki), idx(x.j, x.kj), x.span] as [number, number, number]), n = Q.length, D = Array.from({ length: n }, () => new Float64Array(n).fill(1e9));
    for (let u = 0; u < n; u++) for (let v = 0; v < n; v++) if (Q[u]!.i === Q[v]!.i) D[u]![v] = u === v ? 0 : onPlate(PLATE / 2, Q[u]!.k * 60, PLATE / 2, Q[v]!.k * 60); for (const [u, v, l] of E) { D[u]![v] = Math.min(D[u]![v]!, l); D[v]![u] = D[u]![v]!; }
    for (let k = 0; k < n; k++) for (let u = 0; u < n; u++) { const a = D[u]![k]!; if (a < 1e8) for (let v = 0; v < n; v++) if (a + D[k]![v]! < D[u]![v]!) D[u]![v] = a + D[k]![v]!; }
    return { Q, D, use };
  }
  /** Best one or two analogue areas, each for at most four sockets (eight light sensors on one multiplexer). `fixed` gives the contact side of each socket. */
  function areas(b: number[], fixed?: Map<number, number>, most = 2): Best {
    const { Q, D, use } = ports(b, fixed), S: Spot[] = b.flatMap((i) => STEPS.map((a) => ({ i, a })));
    const row = S.map((s) => { const from = Q.map((q, u) => ({ u, l: q.i === s.i ? onPlate(FIELD_AT, s.a, PLATE / 2, q.k * 60) : 0 })).filter((x) => x.l), out = Q.map((_, v) => { let m = 1e9; for (const f of from) m = Math.min(m, f.l + D[f.u]![v]!); return m; }); return b.map((i) => { let best = { t: 1e9, k: -1 }; for (const k of fixed ? [fixed.get(i)!] : sides[i]!) { let t = 1e9; if (i === s.i) { if (turnOf(s.a, k * 60) >= 75) t = onPlate(FIELD_AT, s.a, FIELD_AT, k * 60); } else Q.forEach((q, v) => { if (q.i === i && q.k !== k) t = Math.min(t, out[v]! + onPlate(PLATE / 2, q.k * 60, FIELD_AT, k * 60)); }); if (t < best.t - 1e-6) best = { t, k }; } return best; }); });
    let m = 1e9, pick: [number, number] = [0, 0]; const n = b.length;
    if (n <= 4) row.forEach((r, x) => { const w = Math.max(...r.map((q) => q.t)) + 0.001 * r.reduce((a, q) => a + q.t, 0); if (w < m - 1e-9) { m = w; pick = [x, x]; } });
    if (most > 1 && (n > 4 || m > 48)) { m += 1.5; for (let x = 0; x < S.length; x++) for (let y = 0; y < x; y++) { if (S[x]!.i === S[y]!.i) continue; let w = 0, tot = 0, c = 0; for (let q = 0; q < n; q++) { const A = row[x]![q]!.t, B = row[y]![q]!.t, t = A <= B ? A : B; if (A <= B) c++; tot += t; if (t > w) w = t; if (w > m) break; } if (w > m || c > 4 || n - c > 4 || !c || c === n) continue; w += 0.001 * tot; if (w < m - 1e-9) { m = w; pick = [x, y]; } } }
    const [x, y] = pick, runs = b.map((i, q): Run => { const A = row[x]![q]!, B = row[y]![q]!, one = A.t <= B.t; return { socket: i, side: (one ? A : B).k, trace: (one ? A : B).t, area: one || x === y ? 0 : 1 }; });
    return { w: Math.max(...runs.map((r) => r.trace)), spots: x === y ? [S[x]!] : [S[x]!, S[y]!], runs, used: use };
  }
  /** Do the bridges that no contact field blocks still join all plates of the board? */
  const whole = (b: number[], f: Map<number, number>) => { const use = bridges.filter((x) => b.includes(x.i) && b.includes(x.j) && f.get(x.i) !== x.ki && f.get(x.j) !== x.kj), s = new Set([b[0]!]); for (let n = 0; n !== s.size; ) { n = s.size; for (const x of use) if (s.has(x.i) || s.has(x.j)) { s.add(x.i); s.add(x.j); } } return s.size === b.length; };
  /** Tries every set of contact sides with no bridge over a contact field, twins on one board mirrored; keeps the shortest worst trace. */
  function settle(b: number[]): Best | null { let best: Best | null = null; const go = (q: number, f: Map<number, number>) => { if (q === b.length) { if (!whole(b, f)) return; const a = areas(b, f); if (a.w < 1e8 && (!best || score(a) < score(best) - 1e-6)) best = a; return; } const t = P.mate[b[q]!]!, tk = t !== b[q] && f.has(t) ? twinSide(t, f.get(t)!) : -1; for (const k of sides[b[q]!]!) { if (tk >= 0 && k !== tk) continue; f.set(b[q]!, k); go(q + 1, f); f.delete(b[q]!); } }; const score = (a: Best) => a.w + 0.02 * a.runs.reduce((t, r) => t + r.trace, 0) + (a.spots.length > 1 ? 1.5 : 0) - 0.15 * a.runs.reduce((t, r) => t + Math.min(2, P.room[r.socket]![r.side]!, P.room[r.socket]![(r.side + 3) % 6]!), 0); go(0, new Map()); return best; }
  /** Mirror-symmetric groupings into `boards` connected groups of at most `max`: least worst trace, then least total. */
  function groups(max: number) {
    const mid = M.map((_, i) => i).filter((i) => P.mate[i] === i), left = M.map((_, i) => i).filter((i) => M[i]!.p[1] < -1), base = [...left, ...mid], bit = new Map(base.map((i, q) => [i, q])), adj = M.map((_, i) => bridges.flatMap((x) => (x.i === i ? [x.j] : x.j === i ? [x.i] : []))), out: { b: number[]; mask: number; n: 1 | 2; w: number; tot: number }[] = [], full = (1 << base.length) - 1;
    const joined = (b: number[]) => { const s = new Set([b[0]!]), st = [b[0]!]; while (st.length) for (const j of adj[st.pop()!]!) if (b.includes(j) && !s.has(j)) { s.add(j); st.push(j); } return s.size === b.length; };
    const put = (b: number[], n: 1 | 2) => { const a = areas(b); if (a.w < 75) out.push({ b, mask: b.reduce((m, i) => m | (bit.has(i) ? 1 << bit.get(i)! : 0), 0), n, w: a.w, tot: a.runs.reduce((t, r) => t + r.trace, 0) + (a.spots.length > 1 ? 20 : 0) }); };
    const grow = (seeds: number[], ok: (i: number) => boolean, top: number) => { const seen = new Set<string>(), all: number[][] = []; let L = seeds.map((i) => [i]); L.forEach((b) => seen.add(b.join())); while (L.length) { all.push(...L); const nx: number[][] = []; if (L[0]!.length < top) for (const b of L) for (const i of b) for (const j of adj[i]!) if (ok(j) && !b.includes(j)) { const q = [...b, j].sort((x, y) => x - y), k = q.join(); if (!seen.has(k)) { seen.add(k); nx.push(q); } } L = nx; } return all; };
    for (const b of grow(left, (i) => left.includes(i), max)) if (b.length >= 2) put(b, 2);
    // groups that are their own mirror image: any set of midline sockets with any left sockets and their twins
    const L2 = [[] as number[]]; for (const i of left) for (const s of [...L2]) if (s.length < Math.floor(max / 2)) L2.push([...s, i]); const M2 = [[] as number[]]; for (const i of mid) for (const s of [...M2]) M2.push([...s, i]);
    for (const m of M2) if (m.length) for (const l of L2) { const b = [...m, ...l, ...l.map((i) => P.mate[i]!)].sort((x, y) => x - y); if (b.length >= 2 && b.length <= max && joined(b)) put(b, 1); }
    const memo = new Map<string, { w: number; tot: number; g: number[][] } | null>();
    return (boards: number, not: Set<string> = new Set()) => { memo.clear(); const go = (mask: number, left2: number): { w: number; tot: number; g: number[][] } | null => { if (mask === full) return left2 === 0 ? { w: 0, tot: 0, g: [] } : null; if (left2 <= 0) return null; const key = `${mask},${left2}`; const c = memo.get(key); if (c !== undefined) return c; let q = 0; while ((mask >> q) & 1) q++; let best: { w: number; tot: number; g: number[][] } | null = null; for (const g of out) { if (!((g.mask >> q) & 1) || g.mask & mask || g.n > left2 || not.has(g.b.join())) continue; if (best && g.w > best.w + SAME) continue; const r = go(mask | g.mask, left2 - g.n); if (!r) continue; const w = Math.max(r.w, g.w), tot = r.tot + g.tot * g.n; if (!best || w < best.w - SAME || (w < best.w + SAME && tot < best.tot)) best = { w, tot, g: [g.b, ...(g.n === 2 ? [g.b.map((i) => P.mate[i]!).sort((x, y) => x - y)] : []), ...r.g] }; } memo.set(key, best); return best; }; return go(0, boards); };
  }
  return { bridges, sides, areas, settle, groups, near };
}
