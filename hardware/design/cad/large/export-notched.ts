/**
 * The trial shell for the weight test, with both ear notches already cut. The un-notched large-trial-shell.stl stays as it is.
 *   bun hardware/design/cad/large/export-notched.ts            writes large-trial-shell-notched.stl, .svg and .json
 *   bun hardware/design/cad/large/export-notched.ts --check    reads the STL back and tests it, and checks that the .svg and .json reproduce
 * Notch: checks/weight/weight-report.md section 6, the chosen row. Its height, 57 mm, is measured from the EAR CANAL LEVEL (z = 0), not from
 * the edge. The edge over the ear is already at 30 mm (earTop in checks/headfit.ts), so the cut is 27 mm deep.
 * Calculated on modelled adults. Nothing has been printed or worn.
 */
import { join } from "path";
import { ASSUME, Head, people, pooledHead, seat } from "../../checks/headfit";
import { edgeZ, headOf, LARGE, MAIN, netFit, shellOf, type V3 } from "./shape";
const HERE = import.meta.dir, OUT = (x: string) => join(HERE, "large-trial-shell-notched." + x), h = headOf(LARGE), RAD = Math.PI / 180, rd = (x: number, d = 1) => Math.round(x * 10 ** d) / 10 ** d;
const WALL = 3, NE = 40;
/** weight.ts, PICK. `ease` rounds the corners; it only ever widens the notch, by up to 2 mm a side, so the ears lose nothing. */
const N = { top: 57, mid: -13, flat: 40, flare: 12, ease: 2 }, RIM = ASSUME.earTop, SLOPE = (N.top - RIM) / N.flare;
/** Edge height at x. The ramp carries on until it meets the plain edge, where weight.ts has a small upright step. */
const edgeN = (x: number) => { const u = Math.abs(x - N.mid) - N.flat / 2 - N.ease, w = N.ease, drop = u <= -w ? 0 : u < w ? (u + w) ** 2 / (4 * w) : u; return Math.max(edgeZ(h, x), N.top - SLOPE * drop); };
const ray = (az: number, el: number): V3 => h.ray([Math.cos(el) * Math.cos(az), Math.cos(el) * Math.sin(az), Math.sin(el)]) as V3;
const normal = (p: V3): V3 => { const g = h.grad(...p) as V3, m = Math.hypot(...g); return [g[0] / m, g[1] / m, g[2] / m]; };
const edgeEl = (az: number) => { let lo = -70 * RAD, hi = 75 * RAD; for (let i = 0; i < 48; i++) { const m = (lo + hi) / 2, p = ray(az, m); if (p[2] < edgeN(p[0])) lo = m; else hi = m; } return hi; };
/** Columns every 2 degrees, and every half degree round the notches. */
const HALF: number[] = []; for (let d = 0; d <= 180; d += d >= 64 && d < 128 ? 0.5 : 2) HALF.push(d); const AZ = [...HALF, ...HALF.slice(1, -1).reverse().map((d) => 360 - d)].map((d) => d * RAD);
const grid = AZ.map((az) => { const e0 = edgeEl(az); return Array.from({ length: NE }, (_, k) => ray(az, e0 + ((Math.PI / 2 - e0) * k) / NE)); }), crown: V3 = [0, 0, LARGE.H], edge = grid.map((c) => c[0]!);
const off = (p: V3, t = WALL): V3 => { const n = p === crown ? ([0, 0, 1] as V3) : normal(p); return [p[0] + n[0] * t, p[1] + n[1] * t, p[2] + n[2] * t]; };

type Tri = [V3, V3, V3];
function mesh(): Tri[] {
  const T: Tri[] = [], O = grid.map((c) => c.map((p) => off(p))), oc = off(crown), M = grid.length;
  for (let i = 0; i < M; i++) { const j = (i + 1) % M; for (let k = 0; k < NE - 1; k++) { const a = grid[i]![k]!, b = grid[j]![k]!, c = grid[j]![k + 1]!, d = grid[i]![k + 1]!, A = O[i]![k]!, B = O[j]![k]!, C = O[j]![k + 1]!, D = O[i]![k + 1]!; T.push([A, B, C], [A, C, D], [a, c, b], [a, d, c]); }
    T.push([O[i]![NE - 1]!, O[j]![NE - 1]!, oc], [grid[i]![NE - 1]!, crown, grid[j]![NE - 1]!], [grid[i]![0]!, grid[j]![0]!, O[j]![0]!], [grid[i]![0]!, O[j]![0]!, O[i]![0]!]); }
  return T;
}
const cross = (a: V3, b: V3, c: V3): V3 => { const u = [0, 1, 2].map((k) => b[k]! - a[k]!), w = [0, 1, 2].map((k) => c[k]! - a[k]!); return [u[1]! * w[2]! - u[2]! * w[1]!, u[2]! * w[0]! - u[0]! * w[2]!, u[0]! * w[1]! - u[1]! * w[0]!]; };
function stl(T: Tri[]): Uint8Array {
  const buf = new ArrayBuffer(84 + 50 * T.length), v = new DataView(buf); new Uint8Array(buf).set(new TextEncoder().encode("Trial shell with ear notches, mm, inside = design face")); v.setUint32(80, T.length, true);
  T.forEach((t, i) => { const n = cross(...t), m = Math.hypot(...n) || 1; [...n.map((x) => x / m), ...t.flat()].forEach((x, k) => v.setFloat32(84 + 50 * i + 4 * k, x, true)); }); return new Uint8Array(buf);
}
function read(b: ArrayBuffer): Tri[] { const v = new DataView(b), M = v.getUint32(80, true); return Array.from({ length: M }, (_, i) => [0, 1, 2].map((q) => [0, 1, 2].map((k) => v.getFloat32(84 + 50 * i + 12 + 12 * q + 4 * k, true))) as Tri); }

/** Volume, centre and surface facing down, for a print direction `up`. */
function measure(T: Tri[]) {
  let vol = 0; const c = [0, 0, 0]; for (const [a, b, d] of T) { const w = (a[0] * (b[1] * d[2] - b[2] * d[1]) - a[1] * (b[0] * d[2] - b[2] * d[0]) + a[2] * (b[0] * d[1] - b[1] * d[0])) / 6; vol += w; for (let k = 0; k < 3; k++) c[k]! += (w * (a[k]! + b[k]! + d[k]!)) / 4; }
  const steep = (up: V3) => { let A = 0; for (const t of T) { const n = cross(...t), m = Math.hypot(...n); if (m > 1e-9 && (n[0] * up[0] + n[1] * up[1] + n[2] * up[2]) / m < -Math.SQRT1_2) A += m / 200; } return rd(A, 0); };
  const P = T.flat(), span = (f: (p: V3) => number) => { let lo = 1e9, hi = -1e9; for (const p of P) { const x = f(p); if (x < lo) lo = x; if (x > hi) hi = x; } return hi - lo; };
  let bed = { side: 1e9, deg: 0 }; for (let d = 0; d < 90; d++) { const s = Math.sin(d * RAD), k = Math.cos(d * RAD), side = Math.max(span((p) => k * p[0] + s * p[1]), span((p) => -s * p[0] + k * p[1])); if (side < bed.side - 1e-9) bed = { side, deg: d }; }
  return { volumeCm3: rd(vol / 1000), centreMm: c.map((x) => rd(x / vol)), overallMm: [0, 1, 2].map((k) => rd(span((p) => p[k]!))), smallestSquareBedMm: rd(bed.side), turnedDeg: bed.deg, faceNeedingSupportCm2: { crownDown: steep([0, 0, -1]), upright: steep([0, 0, 1]) } };
}

/** Same people, seating and ear outline as weight.ts: ear 8 mm ahead to 28 mm behind the canal, top 30 mm above it. */
function ears() {
  const EAR = { front: 8, rear: -28, top: 30 }, sh = shellOf(LARGE), P = MAIN.flatMap((g) => people(g, 40)).map((q) => ({ s: seat(sh, new Head(q.L, q.B, q.H, q.p)).tiles, lift: netFit(sh, q, 4, 1.3).lift }));
  const room = (p: (typeof P)[number], lift: number, top: number, e: (x: number) => number) => { const c = Math.cos(p.s.pitch * RAD), s = Math.sin(p.s.pitch * RAD); let m = 99; for (let x = EAR.rear; x <= EAR.front; x += 2) { const z = top - 0.02 * (x + 10) ** 2; m = Math.min(m, e(c * x + s * z + p.s.tx) - (-s * x + c * z + p.s.tz - lift)); } return m; };
  const pct = (f: (p: (typeof P)[number]) => boolean) => rd((100 * P.filter(f).length) / P.length, 0), med = (v: number[]) => rd([...v].sort((a, b) => a - b)[Math.floor(v.length / 2)]!);
  return { people: P.length, clearPct: pct((p) => room(p, p.lift, 30, edgeN) >= 0), clearPctPlainEdge: pct((p) => room(p, p.lift, 30, (x) => edgeZ(h, x)) >= 0), clearPctSeatedLowest: pct((p) => room(p, 0, 30, edgeN) >= 0), clearPctEar36: pct((p) => room(p, p.lift, 36, edgeN) >= 0), medianLiftMm: med(P.map((p) => p.lift)), earMiddleBehindCentreMm: med(P.map((p) => 10 * Math.cos(p.s.pitch * RAD) - 30 * Math.sin(p.s.pitch * RAD) - p.s.tx)) };
}

/**
 * Ballast: eight patches, the same left and right. Each patch's share is the same at every load, and is set so that shell, pads and ballast
 * together balance 13 mm behind the ear canals and 75 mm above them, as the recommended helmet does (weight.json, option R).
 */
const LOADS = [1.0, 1.4, 1.7, 2.0], PIECE = 7.09, PAD_G = 40, GOAL = { x: -13, z: 75 };
const PATCHES: { id: string; az: number; z: number; n: number }[] = [{ id: "Front middle", az: 0, z: 72, n: 1 }, { id: "Front corner", az: 42, z: 72, n: 2 }, { id: "Over the ear", az: 97, z: 92, n: 2 }, { id: "Back corner", az: 137, z: 56, n: 2 }, { id: "Back middle", az: 180, z: 46, n: 1 }];
function ballast(m: ReturnType<typeof measure>) {
  const shellG = m.volumeCm3 * 1.27, at = PATCHES.map((q) => { let lo = -20, hi = 89; for (let i = 0; i < 40; i++) { const e = (lo + hi) / 2; if (ray(q.az * RAD, e * RAD)[2] < q.z) lo = e; else hi = e; } const p = off(ray(q.az * RAD, lo * RAD), WALL + 3), e0 = edgeEl(q.az * RAD) / RAD; let up = 0; for (let k = 0, a = off(ray(q.az * RAD, e0 * RAD)); k < 200; k++) { const b = off(ray(q.az * RAD, (e0 + ((lo - e0) * (k + 1)) / 200) * RAD)); up += Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]); a = b; } return { p, up }; });
  // three unknown shares: front patches, ear patches, back patches; equal weight per patch inside each group
  const G = [[0, 1], [2], [3, 4]], cg = G.map((ids) => { const n = ids.reduce((a, i) => a + PATCHES[i]!.n, 0); return [0, 2].map((k) => ids.reduce((a, i) => a + PATCHES[i]!.n * at[i]!.p[k]!, 0) / n); });
  const plan = LOADS.map((kg) => {
    const W = kg * 1000 - shellG - PAD_G, want = [(GOAL.x * kg * 1000 - m.centreMm[0]! * shellG) / W, (GOAL.z * kg * 1000 - m.centreMm[2]! * shellG - 110 * PAD_G) / W];
    // x: front a, ears b, back c with a+b+c=1, meeting both x and z
    const [f, e, b] = cg as [number[], number[], number[]], A = [[f[0]! - b[0]!, e[0]! - b[0]!], [f[1]! - b[1]!, e[1]! - b[1]!]], r = [want[0]! - b[0]!, want[1]! - b[1]!], D = A[0]![0]! * A[1]![1]! - A[0]![1]! * A[1]![0]!, a = (r[0]! * A[1]![1]! - A[0]![1]! * r[1]!) / D, g = (A[0]![0]! * r[1]! - A[1]![0]! * r[0]!) / D, share = [a, g, 1 - a - g];
    const each = PATCHES.map((q, i) => { const k = G.findIndex((x) => x.includes(i)), n = G[k]!.reduce((s, j) => s + PATCHES[j]!.n, 0); return Math.round((share[k]! * W) / n / PIECE); });
    const g2 = each.reduce((s, n, i) => s + n * PATCHES[i]!.n * PIECE, 0), tot = shellG + PAD_G + g2, bal = [0, 2].map((k) => rd((m.centreMm[k]! * shellG + (k ? 110 * PAD_G : 0) + each.reduce((s, n, i) => s + n * PATCHES[i]!.n * PIECE * at[i]!.p[k]!, 0)) / tot));
    return { targetKg: kg, piecesPerPatch: Object.fromEntries(PATCHES.map((q, i) => [q.id, each[i]!])), piecesInAll: each.reduce((s, n, i) => s + n * PATCHES[i]!.n, 0), totalG: rd(tot, 0), balanceMm: { behindEarCanals: -bal[0]!, above: bal[1]! } };
  });
  // kitchen-scale check: front lip on the scale, back lip on a block, shell level
  const fx = off(edge[0]!)[0], bi = AZ.findIndex((a) => Math.abs(a - Math.PI) < 1e-6), bx = off(edge[bi]!)[0];
  return { shellAsPrintedG: rd(shellG, 0), padsAllowedG: PAD_G, pieceG: PIECE, patches: PATCHES.map((q, i) => ({ id: q.id, howMany: q.n, centreAlongOutsideFromEdgeMm: rd(at[i]!.up, 0), xyz: at[i]!.p.map((x) => rd(x, 0)) })), steps: plan, scaleCheck: { frontLipX: rd(fx), backLipX: rd(bx), frontLipHigherByMm: rd(edge[0]![2] - edge[bi]![2]), scaleReadsPctOfTotal: { goal: rd((100 * (GOAL.x - bx)) / (fx - bx)), at5mmBehindCanals: rd((100 * (-5 - bx)) / (fx - bx)), at20mmBehindCanals: rd((100 * (-20 - bx)) / (fx - bx)) } } };
}

function info() {
  const T = mesh(), m = measure(T); return { json: { _generator: "hardware/design/cad/large/export-notched.ts", _status: "Calculated. Not printed, not worn.", notch: { topAboveEarCanalMm: N.top, plainEdgeAboveEarCanalMm: RIM, cutDepthFromPlainEdgeMm: N.top - RIM, flatWidthMm: N.flat, middleBehindShellCentreMm: -N.mid, flareEachSideMm: N.flare, cornersEasedMm: N.ease }, ...m, wallMm: WALL, massG: { petg127: rd(m.volumeCm3 * 1.27, 0), nylon101: rd(m.volumeCm3 * 1.01, 0) }, ears: ears(), ballast: ballast(m) }, T };
}
function drawing(j: any): string {
  const K = 3, f = (x: number) => x.toFixed(1), sx = (x: number) => 410 - x * K, sz = (z: number) => 545 - z * K, out: string[] = [], tx = (x: number, y: number, s: string, o = "") => out.push(`<text x="${f(x)}" y="${f(y)}" ${o}>${s}</text>`), line = (P: number[][], o: string) => out.push(`<path d="M${P.map((p) => p.map(f).join(" ")).join("L")}" ${o}/>`);
  const top = Array.from({ length: 181 }, (_, i) => { const x = off([0, 0, 0] as V3) && i; return x; }), a0 = edgeEl(0), a1 = Math.PI - edgeEl(Math.PI), prof = top.map((i) => h.ray([Math.cos(a0 + ((a1 - a0) * i) / 180), 0, Math.sin(a0 + ((a1 - a0) * i) / 180)]) as V3), outer = prof.map((p) => off(p));
  const rim = edge.filter((p) => p[1] >= -1e-6); line([...outer.map((p) => [sx(p[0]), sz(p[2])]), ...rim.slice().reverse().map((p) => [sx(p[0]), sz(p[2])])], 'fill="#e9eef3" stroke="#111" stroke-width="2.4" stroke-linejoin="round"');
  const xs = Array.from({ length: 81 }, (_, i) => -46 + i * 0.85).filter((x) => edgeN(x) > edgeZ(h, x) + 0.05); line(xs.map((x) => [sx(x), sz(edgeZ(h, x))]), 'fill="none" stroke="#b3261e" stroke-width="1.6" stroke-dasharray="7 5"');
  line([[40, sz(0)], [780, sz(0)]], 'stroke="#555" stroke-dasharray="3 5"'); out.push(`<circle cx="${sx(0)}" cy="${sz(0)}" r="4"/>`); tx(sx(0) + 10, sz(0) + 22, "ear canal level, 0. Shell centre");
  const dimV = (x: number, a: number, b: number, s: string) => { line([[sx(x), sz(a)], [sx(x), sz(b)]], 'stroke="#555" marker-start="url(#a)" marker-end="url(#a)"'); tx(sx(x) + 6, (sz(a) + sz(b)) / 2 + 5, s); }, dimH = (z: number, a: number, b: number, s: string) => { line([[sx(a), sz(z)], [sx(b), sz(z)]], 'stroke="#555" marker-start="url(#a)" marker-end="url(#a)"'); tx((sx(a) + sx(b)) / 2, sz(z) - 7, s, 'text-anchor="middle"'); };
  dimV(-13, 0, 57, "57"); dimV(3, 30, 57, "27 cut"); dimV(-26, 0, 30, "30"); dimH(63, 7, -33, "40 flat"); dimH(18, 0, -13, "13"); dimH(153, 111, -111, `${j.overallMm[0]} outside`);
  tx(24, 36, "Trial shell with ear notches, seen from the left (front at left)", 'font-size="20" font-weight="700"');
  [`Wall 3.0 everywhere. Inside 216 × 170, crown 146 above the ear canal level.`, `Both sides the same. Red dashes: the edge without the notch.`, `${j.volumeCm3} cm³: ${j.massG.petg127} g in PETG, ${j.massG.nylon101} g in nylon PA12. All sizes in mm.`, `Print crown down, turned ${j.turnedDeg}° on a square bed. Calculated, not yet printed.`].forEach((s, i) => tx(24, 625 + i * 24, s));
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 800 715" font-family="system-ui, sans-serif" font-size="15" fill="#111"><defs><marker id="a" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0L8 4L0 8z" fill="#555"/></marker></defs><rect width="100%" height="100%" fill="#fff"/>\n${out.join("\n")}\n</svg>\n`;
}

async function check(I: ReturnType<typeof info>) {
  let bad = 0; const say = (ok: boolean, m: string) => { if (!ok) bad++; console.log(ok ? "pass" : "FAIL", m); }, T = read(await Bun.file(OUT("stl")).arrayBuffer()), E = new Map<string, number>(), key = (p: number[]) => p.map((x) => x.toFixed(3)).join(",");
  for (const [a, b, c] of T) for (const [p, q] of [[a, b], [b, c], [c, a]] as const) { const s = key(p) + "|" + key(q), t = key(q) + "|" + key(p); if (E.has(t)) { E.set(t, E.get(t)! - 1); if (!E.get(t)) E.delete(t); } else E.set(s, (E.get(s) ?? 0) + 1); }
  const m = measure(T); say(E.size === 0, `closed: ${E.size} open edges in ${T.length} triangles`); say(m.volumeCm3 > 0, `solid volume ${m.volumeCm3} cm³, facets facing outwards`);
  const V = [...new Map(T.flat().map((p) => [key(p), p])).values()], inn = V.filter((p) => Math.abs(h.f(...p) - 1) < 1e-4), outv = V.filter((p) => Math.abs(h.f(...p) - 1) >= 1e-4), span = (P: V3[], k: number) => Math.max(...P.map((p) => p[k]!)) - Math.min(...P.map((p) => p[k]!));
  say(Math.abs(span(inn, 0) - LARGE.L) < 0.1 && Math.abs(Math.max(...inn.map((p) => p[2])) - LARGE.H) < 0.01, `inside: every inner point lies on the ${LARGE.L} × ${LARGE.B} × ${LARGE.H} mm face; ${rd(span(inn, 0))} long, crown at ${rd(Math.max(...inn.map((p) => p[2])))}, and ${rd(span(inn, 1))} broad, because the notches cut away the ${LARGE.B} mm level over the ears`);
  // wall: from the middle of each outer facet, square to the inner facet behind it (mesh() writes them in that order)
  let lo = 9, hi = 0; const per = (NE - 1) * 4 + 4; for (let i = 0; i < T.length; i++) { if (i % per >= per - 4 || i % 4 > 1) continue; const t = T[i]!, q = T[i + 2]!, n = cross(...q), k = Math.hypot(...n), c = [0, 1, 2].map((k) => (t[0][k]! + t[1][k]! + t[2][k]!) / 3), d = -([0, 1, 2].reduce((s, k) => s + (c[k]! - q[0][k]!) * n[k]!, 0)) / k; lo = Math.min(lo, d); hi = Math.max(hi, d); }
  say(lo > 2.98 && hi < 3.02, `wall ${lo.toFixed(2)} to ${hi.toFixed(2)} mm, facet to facet, whole shell`);
  const low = Math.max(...inn.map((p) => edgeN(p[0]) - p[2])); say(low < 0.05, "no inner point below the edge line"); say(inn.length === outv.length, `${inn.length} inner points, each with one outer point`);
  for (const s of [1, -1]) { const near = edge.filter((p) => p[1] * s > 0 && Math.abs(p[0] - N.mid) <= N.flat / 2 - 0.01), x = edge.filter((p) => p[1] * s > 0 && p[2] > RIM + 0.05 && Math.abs(p[0] - N.mid) < 45 && edgeN(p[0]) > edgeZ(h, p[0]) + 0.05).map((p) => p[0]); say(near.every((p) => Math.abs(p[2] - N.top) < 0.01), `${s > 0 ? "right" : "left"} notch: top ${rd(near[0]![2])} above the canal, ${rd(near[0]![2] - RIM)} mm above the plain edge, open from ${rd(Math.min(...x))} to ${rd(Math.max(...x))} mm`); }
  const j = I.json; say(j.ears.clearPct >= 94, `ears clear on ${j.ears.clearPct} % of ${j.ears.people} modelled adults (${j.ears.clearPctPlainEdge} % without the notch); middle of the ear ${j.ears.earMiddleBehindCentreMm} mm behind the centre`);
  say(j.ballast.steps.every((s: any) => Math.abs(s.balanceMm.behindEarCanals - 13) < 1.5 && Math.abs(s.balanceMm.above - 75) < 1.5 && Math.abs(s.totalG - s.targetKg * 1000) < 25 && Object.values(s.piecesPerPatch).every((n: any) => n > 0)), "ballast table balances 13 mm behind and 75 mm above at every load");
  say(Buffer.compare(Buffer.from(await Bun.file(OUT("stl")).arrayBuffer()), Buffer.from(stl(I.T))) === 0, "STL file reproduces"); say((await Bun.file(OUT("json")).text()) === JSON.stringify(j, null, 1) + "\n", "JSON file reproduces"); say((await Bun.file(OUT("svg")).text()) === drawing(j), "drawing reproduces");
  console.log(`overall ${m.overallMm.join(" × ")} mm; smallest square bed ${m.smallestSquareBedMm} mm, turned ${m.turnedDeg}°`); process.exit(bad ? 1 : 0);
}
const I = info();
if (process.argv.includes("--check")) await check(I);
else { await Bun.write(OUT("stl"), stl(I.T)); await Bun.write(OUT("json"), JSON.stringify(I.json, null, 1) + "\n"); await Bun.write(OUT("svg"), drawing(I.json)); console.log(JSON.stringify(I.json, null, 1)); }
