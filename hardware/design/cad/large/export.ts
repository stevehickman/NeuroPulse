/**
 * Geometry files for the idealized large helmet.
 *   bun hardware/design/cad/large/export.ts            writes large-trial-shell.stl, large-shape.json and large-drawing.svg
 *   bun hardware/design/cad/large/export.ts --check    reads the STL back and tests it: closed, right size, right area
 * The STL is a 3 mm thick shell whose INSIDE is the designed face, so it can be printed and tried on. The 3 mm is only for the trial part.
 */
import { join } from "path";
import { ASSUME, Head, NAMED, pooledHead, seat } from "../../checks/headfit";
import { edgeZ, headOf, LARGE, shellOf, type V3 } from "./shape";
const HERE = import.meta.dir, h = headOf(LARGE), RAD = Math.PI / 180, WALL = 3, NA = 180, NE = 48, r1 = (x: number) => Math.round(x * 10) / 10;
const ray = (az: number, el: number): V3 => h.ray([Math.cos(el) * Math.cos(az), Math.cos(el) * Math.sin(az), Math.sin(el)]) as V3;
const edgeEl = (az: number) => { let lo = -70 * RAD, hi = 60 * RAD; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2, p = ray(az, m); if (p[2] < edgeZ(h, p[0])) lo = m; else hi = m; } return hi; };
const normal = (p: V3): V3 => { const g = h.grad(...p) as V3, m = Math.hypot(...g); return [g[0] / m, g[1] / m, g[2] / m]; };
/** Rows from the edge (0) to just below the crown; the crown is one point. */
const grid = Array.from({ length: NA }, (_, i) => { const az = (i / NA) * 2 * Math.PI, e0 = edgeEl(az); return Array.from({ length: NE }, (_, k) => ray(az, e0 + ((Math.PI / 2 - e0) * k) / NE)); }), crown: V3 = [0, 0, LARGE.H];
const edge = grid.map((c) => c[0]!);

function stl(): Uint8Array {
  const T: [V3, V3, V3][] = [], off = (p: V3): V3 => { const n = p === crown ? ([0, 0, 1] as V3) : normal(p); return [p[0] + n[0] * WALL, p[1] + n[1] * WALL, p[2] + n[2] * WALL]; }, outer = grid.map((c) => c.map(off)), oc = off(crown);
  for (let i = 0; i < NA; i++) { const j = (i + 1) % NA; for (let k = 0; k < NE - 1; k++) { const a = grid[i]![k]!, b = grid[j]![k]!, c = grid[j]![k + 1]!, d = grid[i]![k + 1]!, A = outer[i]![k]!, B = outer[j]![k]!, C = outer[j]![k + 1]!, D = outer[i]![k + 1]!; T.push([A, B, C], [A, C, D], [a, c, b], [a, d, c]); }
    T.push([outer[i]![NE - 1]!, outer[j]![NE - 1]!, oc], [grid[i]![NE - 1]!, crown, grid[j]![NE - 1]!], [grid[i]![0]!, grid[j]![0]!, outer[j]![0]!], [grid[i]![0]!, outer[j]![0]!, outer[i]![0]!]); }
  const buf = new ArrayBuffer(84 + 50 * T.length), v = new DataView(buf); new Uint8Array(buf).set(new TextEncoder().encode("Idealized large helmet, trial shell, mm, inside = design face")); v.setUint32(80, T.length, true);
  T.forEach((t, i) => { const [a, b, c] = t, u = [0, 1, 2].map((k) => b[k]! - a[k]!), w = [0, 1, 2].map((k) => c[k]! - a[k]!), n = [u[1]! * w[2]! - u[2]! * w[1]!, u[2]! * w[0]! - u[0]! * w[2]!, u[0]! * w[1]! - u[1]! * w[0]!], m = Math.hypot(...n) || 1; [...n.map((x) => x / m), ...a, ...b, ...c].forEach((x, k) => v.setFloat32(84 + 50 * i + 4 * k, x, true)); });
  return new Uint8Array(buf);
}
async function check() {
  const v = new DataView(await Bun.file(join(HERE, "large-trial-shell.stl")).arrayBuffer()), N = v.getUint32(80, true), E = new Map<string, number>(), key = (p: number[]) => p.map((x) => x.toFixed(3)).join(","); let vol = 0, area = 0, bad = 0; const lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9], ilo = [1e9, 1e9], ihi = [-1e9, -1e9]; let worst = 0;
  for (let i = 0; i < N; i++) {
    const P = [0, 1, 2].map((q) => [0, 1, 2].map((k) => v.getFloat32(84 + 50 * i + 12 + 12 * q + 4 * k, true))) as [number[], number[], number[]], [a, b, c] = P;
    vol += (a[0]! * (b[1]! * c[2]! - b[2]! * c[1]!) - a[1]! * (b[0]! * c[2]! - b[2]! * c[0]!) + a[2]! * (b[0]! * c[1]! - b[1]! * c[0]!)) / 6;
    const on = P.every((p) => Math.abs(h.f(p[0]!, p[1]!, p[2]!) - 1) < 1e-4); if (on) { const u = [0, 1, 2].map((k) => b[k]! - a[k]!), w = [0, 1, 2].map((k) => c[k]! - a[k]!); area += Math.hypot(u[1]! * w[2]! - u[2]! * w[1]!, u[2]! * w[0]! - u[0]! * w[2]!, u[0]! * w[1]! - u[1]! * w[0]!) / 200; }
    for (const p of P) { for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k]!, p[k]!); hi[k] = Math.max(hi[k]!, p[k]!); if (on && k < 2) { ilo[k] = Math.min(ilo[k]!, p[k]!); ihi[k] = Math.max(ihi[k]!, p[k]!); } } if (on) worst = Math.max(worst, Math.abs(p[2]! - edgeZ(h, p[0]!)) < 0.01 ? 0 : edgeZ(h, p[0]!) - p[2]!); }
    for (const [p, q] of [[a, b], [b, c], [c, a]] as const) { const s = key(p) + "|" + key(q), t = key(q) + "|" + key(p); if (E.has(t)) { E.set(t, E.get(t)! - 1); if (!E.get(t)) E.delete(t); } else E.set(s, (E.get(s) ?? 0) + 1); }
  }
  const want = shellOf(LARGE).areaCm2, say = (ok: boolean, m: string) => { if (!ok) bad++; console.log(ok ? "pass" : "FAIL", m); };
  say(E.size === 0, `closed: ${E.size} open edges in ${N} triangles`); say(vol > 0, `solid volume ${(vol / 1000).toFixed(0)} cm³, facets facing outwards`);
  say(Math.abs(ihi[0]! - ilo[0]! - LARGE.L) < 0.3 && Math.abs(ihi[1]! - ilo[1]! - LARGE.B) < 0.3, `inside ${(ihi[0]! - ilo[0]!).toFixed(1)} × ${(ihi[1]! - ilo[1]!).toFixed(1)} mm`); say(Math.abs(area - want) / want < 0.015, `inner face ${area.toFixed(0)} cm² against ${want.toFixed(0)} in the fit test`); say(worst < 0.05, `nothing below the edge line`);
  console.log(`overall ${lo.map((x, k) => (hi[k]! - x).toFixed(0)).join(" × ")} mm`); process.exit(bad ? 1 : 0);
}

function drawing(): string {
  const K = 1.75, W = 1180, sh = shellOf(LARGE), out: string[] = [], f = (x: number) => x.toFixed(1), path = (P: [number, number][], close = false) => "M" + P.map((p) => p.map(f).join(" ")).join("L") + (close ? "Z" : "");
  const txt = (x: number, y: number, s: string, a = "middle", o = "") => out.push(`<text x="${f(x)}" y="${f(y)}" text-anchor="${a}" ${o}>${s}</text>`);
  const dim = (x1: number, y1: number, x2: number, y2: number, s: string) => { const v = x1 === x2; out.push(`<path d="M${f(x1)} ${f(y1)}L${f(x2)} ${f(y2)}" class="d" marker-start="url(#a)" marker-end="url(#a)"/>`); if (v) txt(x1 + 7, (y1 + y2) / 2 + 4, s, "start"); else txt((x1 + x2) / 2, y1 - 6, s); };
  const person = (q: any) => new Head(q.L, q.B, q.H, q.p), heads = [["median adult", person(pooledHead(0.5)), "#1f6fb2"], ["large man (US Army, 95th percentile)", person(NAMED["large: US Army men, 95th percentile"]!()), "#b3261e"]] as const;
  const put = heads.map(([n, k, c]) => ({ n, k, c, q: seat(sh, k).tiles })), toShell = (p: V3, q: any): V3 => { const c = Math.cos(q.pitch * RAD), s = Math.sin(q.pitch * RAD); return [c * p[0] + s * p[2] + q.tx, p[1], -s * p[0] + c * p[2] + q.tz]; };
  // side view
  const sx = (x: number) => 300 - x * K, sz = (z: number) => 390 - z * K, mid = Array.from({ length: 181 }, (_, i) => i / 180).map((u) => { const a = edgeEl(0), b = Math.PI - edgeEl(Math.PI), e = a + (b - a) * u; return h.ray([Math.cos(e), 0, Math.sin(e)]) as V3; });
  txt(300, 62, "Side, cut on the midline (front at left)", "middle", 'class="t"'); for (const p of put) out.push(`<path d="${path(Array.from({ length: 121 }, (_, i) => { const e = (-35 + (250 * i) / 120) * RAD, q = toShell(p.k.ray([Math.cos(e), 0, Math.sin(e)]) as V3, p.q); return [sx(q[0]), sz(q[2])] as [number, number]; }))}" fill="none" stroke="${p.c}" stroke-width="1.3" stroke-dasharray="6 4"/>`);
  out.push(`<path d="${path(edge.filter((p) => p[1] >= -1e-6).map((p) => [sx(p[0]), sz(p[2])]))}" fill="none" stroke="#111" stroke-width="1.2"/><path d="${path(mid.map((p) => [sx(p[0]), sz(p[2])]))}" class="s"/><circle cx="${sx(0)}" cy="${sz(0)}" r="4" fill="#111"/>`); txt(sx(0), sz(0) + 20, "ear canal (0, 0)");
  dim(sx(LARGE.L / 2), sz(LARGE.H) - 22, sx(-LARGE.L / 2), sz(LARGE.H) - 22, `${LARGE.L} inside length`); dim(sx(-LARGE.L / 2) + 26, sz(LARGE.H), sx(-LARGE.L / 2) + 26, sz(0), `${LARGE.H}`); dim(sx(LARGE.L / 2) - 46, sz(h.zg), sx(LARGE.L / 2) - 46, sz(0), `${r1(h.zg)}`); dim(sx(-8), sz(ASSUME.earTop), sx(-8), sz(0), `${ASSUME.earTop}`);
  // top view
  const px = 850, py = 250, plan = Array.from({ length: 181 }, (_, i) => ray((i / 180) * 2 * Math.PI, 0)); txt(px, 62, "From above, at the widest level (front at left)", "middle", 'class="t"');
  for (const p of put) { const P = Array.from({ length: 181 }, (_, i) => toShell(p.k.ray([Math.cos((i / 90) * Math.PI), Math.sin((i / 90) * Math.PI), 0]) as V3, p.q)); out.push(`<path d="${path(P.map((q) => [px - q[0] * K, py + q[1] * K]), true)}" fill="none" stroke="${p.c}" stroke-width="1.3" stroke-dasharray="6 4"/>`); }
  out.push(`<path d="${path(plan.map((p) => [px - p[0] * K, py + p[1] * K]), true)}" class="s"/>`); dim(px + (LARGE.L / 2) * K + 24, py - (LARGE.B / 2) * K, px + (LARGE.L / 2) * K + 24, py + (LARGE.B / 2) * K, `${LARGE.B}`); dim(px + (LARGE.L / 2) * K, py - (LARGE.B / 2) * K - 14, px - (LARGE.L / 2) * K, py - (LARGE.B / 2) * K - 14, `${LARGE.L}`);
  // front view
  const fx = 300, fz = (z: number) => 780 - z * K, e0 = edgeEl(Math.PI / 2), cor = Array.from({ length: 121 }, (_, i) => { const e = e0 + ((Math.PI - 2 * e0) * i) / 120; return h.ray([0, Math.cos(e), Math.sin(e)]) as V3; }); txt(fx, 482, "From the front, cut through the ears", "middle", 'class="t"');
  for (const p of put) out.push(`<path d="${path(Array.from({ length: 121 }, (_, i) => { const e = (-35 + (250 * i) / 120) * RAD, q = toShell(p.k.ray([0, Math.cos(e), Math.sin(e)]) as V3, p.q); return [fx + q[1] * K, fz(q[2])] as [number, number]; }))}" fill="none" stroke="${p.c}" stroke-width="1.3" stroke-dasharray="6 4"/>`);
  out.push(`<path d="${path(cor.map((p) => [fx + p[1] * K, fz(p[2])]))}" class="s"/><circle cx="${fx}" cy="${fz(0)}" r="4" fill="#111"/>`); dim(fx - (LARGE.B / 2) * K, fz(LARGE.H) - 14, fx + (LARGE.B / 2) * K, fz(LARGE.H) - 14, `${LARGE.B} inside breadth`); dim(fx + (LARGE.B / 2) * K + 26, fz(LARGE.H), fx + (LARGE.B / 2) * K + 26, fz(0), `${LARGE.H}`);
  const notes: [string, string?][] = [["Black: inner (scalp-facing) face. Thin black: its edge line."], ["Blue dashes: median adult, in the closest seating.", "#1f6fb2"], ["Red dashes: US Army man, 95th percentile in every dimension.", "#b3261e"], [`Edge above the ear canal: ${r1(h.zg)} mm at the brow, ${ASSUME.earTop} mm over the ear, 0 mm behind.`], [`Outline at the widest level: |x/${LARGE.L / 2}|^${LARGE.p} + |y/${LARGE.B / 2}|^${LARGE.p} = 1.`], [`Above that level: a dome rising ${r1(LARGE.H - h.zg)} mm, exponent ${ASSUME.domeExponent}.`], [`Inner face: ${Math.round(sh.areaCm2)} cm². All sizes in mm.`], ["PROVISIONAL: calculated from head surveys, not tried on anyone."]];
  notes.forEach(([s, c], i) => txt(560, 530 + i * 30, s, "start", c ? `fill="${c}"` : ""));
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} 830" font-family="system-ui, sans-serif" font-size="15" fill="#111"><defs><marker id="a" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0L8 4L0 8z" fill="#555"/></marker></defs><style>.s{fill:none;stroke:#111;stroke-width:2.6}.d{stroke:#555;stroke-width:1}.t{font-weight:700}</style><rect width="100%" height="100%" fill="#fff"/><text x="24" y="32" font-size="20" font-weight="700">Idealized large helmet: inner face</text>\n${out.join("\n")}\n</svg>\n`;
}
if (process.argv.includes("--check")) await check();
else {
  await Bun.write(join(HERE, "large-trial-shell.stl"), stl()); await Bun.write(join(HERE, "large-drawing.svg"), drawing());
  const r3 = (p: V3) => p.map((x) => Math.round(x * 1000) / 1000);
  await Bun.write(join(HERE, "large-shape.json"), JSON.stringify({ _generator: "hardware/design/cad/large/export.ts", _status: "PROVISIONAL. Calculated from head surveys; no helmet scan used.", _frame: "mm: +x forward, +y right, +z up; origin midway between the ear canals, z = 0 the eye-ear plane", inside: LARGE, widestLevelZ: h.zg, domeExponent: h.q, domeRise: h.c, belowWidestLevel: { frontInsetMm: ASSUME.frontInset, rearInsetMm: ASSUME.rearInset, sideTaper: ASSUME.sideTaper, note: "formula: Head.f in checks/headfit.ts" }, edge: edge.map(r3), midline: Array.from({ length: 91 }, (_, i) => r3(h.ray([Math.cos((i / 90) * Math.PI), 0, Math.sin((i / 90) * Math.PI)]) as V3)), earToEar: Array.from({ length: 91 }, (_, i) => r3(h.ray([0, Math.cos((i / 90) * Math.PI), Math.sin((i / 90) * Math.PI)]) as V3)) }, null, 1) + "\n");
  console.log("written");
}
