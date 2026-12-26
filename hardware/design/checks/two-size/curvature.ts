/**
 * Two-size study: does one module curvature (R_m = 87 mm, NP-HEX-ZM-001 §3) suit both helmet sizes?
 * For each shell: principal curvatures over the inner face, area-weighted, and the edge mismatch of a 40 mm tile
 * by the document's own relation ds = (W^2/6)*|k - 1/R_m| (a hexagon's corner radius squared, over two).
 * Head-shaped shells are modelled (superellipse plan), so their local curvature is only as good as that model.
 * Run: bun hardware/design/checks/two-size/curvature.ts
 */
import { SHELLS, pooledHead, Head } from "../headfit";
import { loadSurface } from "../../cad/skeleton/surface";
type V3 = [number, number, number];
const W = 40, K = W * W / 6, RM = 87;
const wq = (v: { x: number; w: number }[], q: number) => { const s = [...v].sort((a, b) => a.x - b.x), T = s.reduce((a, b) => a + b.w, 0); let c = 0; for (const e of s) { c += e.w; if (c >= q * T) return e.x; } return s.at(-1)!.x; };
/** Principal curvatures of the level set f = c at p, sampled over `h` mm so that a tile-sized patch is judged, not a point. */
function curv(f: (p: V3) => number, p: V3, h: number): [number, number] {
  const d = 0.05, g: V3 = [0, 1, 2].map((i) => { const a = [...p] as V3, b = [...p] as V3; a[i]! += d; b[i]! -= d; return (f(a) - f(b)) / (2 * d); }) as V3;
  const m = Math.hypot(...g), n = g.map((x) => x / m) as V3, t: V3 = Math.abs(n[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0];
  const cr = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
  let u = cr(n, t); const ul = Math.hypot(...u); u = u.map((x) => x / ul) as V3; const v = cr(n, u), c0 = f(p);
  // drop from the tangent plane to the surface at distance h, along the inward normal
  const drop = (a: number) => { const w = [0, 1, 2].map((i) => p[i]! + h * (Math.cos(a) * u[i]! + Math.sin(a) * v[i]!)) as V3; let lo = -5, hi = 60; for (let k = 0; k < 40; k++) { const s = (lo + hi) / 2; f([w[0] - s * n[0], w[1] - s * n[1], w[2] - s * n[2]]) > c0 ? (lo = s) : (hi = s); } return lo; };
  let max = -9, min = 9; for (let i = 0; i < 12; i++) { const a = i * Math.PI / 12, s = (drop(a) + drop(a + Math.PI)) / 2, k = 2 * s / (h * h + s * s); if (k > max) max = k; if (k < min) min = k; }
  return [max, min];
}
type Row = { k1: number; k2: number; w: number };
function report(label: string, rows: Row[], area: number) {
  const all = rows.flatMap((r) => [{ x: r.k1, w: r.w }, { x: r.k2, w: r.w }]);
  const kmed = wq(all, 0.5), mis = (rm: number) => rows.map((r) => ({ x: K * Math.max(Math.abs(r.k1 - 1 / rm), Math.abs(r.k2 - 1 / rm)), w: r.w }));
  const best = Array.from({ length: 81 }, (_, i) => 60 + i).map((rm) => ({ rm, e: wq(mis(rm), 0.95) })).sort((a, b) => a.e - b.e)[0]!;
  const m = mis(RM), T = rows.reduce((a, b) => a + b.w, 0), over = (l: number) => Math.round(100 * m.filter((x) => x.x > l).reduce((a, b) => a + b.w, 0) / T);
  console.log(`${label.padEnd(34)} ${String(Math.round(area)).padStart(5)} cm2 | median R ${(1 / kmed).toFixed(0).padStart(4)} | R 5-95%: ${(1 / wq(all, 0.95)).toFixed(0)}-${(1 / Math.max(1e-4, wq(all, 0.05))).toFixed(0)} | mismatch at 87: median ${wq(m, 0.5).toFixed(2)} p95 ${wq(m, 0.95).toFixed(2)} max ${wq(m, 1).toFixed(2)} mm, >1.04 mm on ${over(1.04)} %, >2 mm on ${over(2)} % | best single R ${best.rm} gives p95 ${best.e.toFixed(2)}`);
}
// check on spheres first
for (const R of [65, 87, 130]) { const [a, b] = curv((p) => Math.hypot(...p) / R, [0, R * Math.SQRT1_2, R * Math.SQRT1_2], 20); console.log(`check sphere R ${R}: ${(1 / a).toFixed(1)} ${(1 / b).toFixed(1)}`); }
const ids = ["present", "L104B94", "small60", "one99"];
for (const id of ids) {
  const s = SHELLS.find((x) => x.id === id)!.make(), step = Math.max(1, Math.floor(s.nodes.length / 1200)), rows: Row[] = [];
  s.nodes.forEach((n, i) => { if (i % step) return; const [k1, k2] = curv(s.level, n.s as V3, 20); if (Number.isFinite(k1) && Number.isFinite(k2)) rows.push({ k1, k2, w: n.w }); });
  report(id, rows, s.areaCm2);
}
for (const [n, q] of [["scalp, 5th percentile head", 0.05], ["scalp, median head", 0.5], ["scalp, 95th percentile head", 0.95]] as const) {
  const p = pooledHead(q), h = new Head(p.L, p.B, p.H, p.p), rows: Row[] = []; let A = 0;
  for (let i = 0; i < 1200; i++) { const z = 1 - (i + 0.5) / 1200, a = i * 2.399963, d: V3 = [Math.sqrt(1 - z * z) * Math.cos(a), Math.sqrt(1 - z * z) * Math.sin(a), z]; const s = h.ray(d) as V3; if (!h.onScalp(s)) continue; const r = Math.hypot(s[0], s[1], s[2] - h.zg), g = h.grad(...s), c = Math.abs((g[0] * d[0] + g[1] * d[1] + g[2] * d[2]) / Math.hypot(...g)), w = (2 * Math.PI / 1200) * r * r / c / 100; A += w; const [k1, k2] = curv((x) => h.f(...x), s, 20); rows.push({ k1, k2, w }); }
  report(n, rows, A);
}
const S = loadSurface("symmetric"); console.log("surface.ts keys:", Object.keys(S).slice(0, 14).join(", "));
