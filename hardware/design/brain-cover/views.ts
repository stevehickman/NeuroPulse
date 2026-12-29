/**
 * Side, front and back drawings from target.json and results.json.
 *   bun hardware/design/brain-cover/views.ts [--check]
 */
import { readFileSync, writeFileSync, existsSync } from "fs";
import { join } from "path";
import { CASES, extended, H0, J, RAD, shellEdge, toShell, type V3 } from "./core";
import { cross, place, rimOf, shape, type Mod } from "../module-shape/geom";

const HERE = import.meta.dir, T = JSON.parse(readFileSync(join(HERE, "target.json"), "utf8")), S = extended(() => 1), check = process.argv.includes("--check"), bad: string[] = [];
const at = (az: number, el: number) => { const e = Math.max(-44.9, Math.min(89.9, el)) * RAD, a = az * RAD; return S.foot([Math.cos(e) * Math.cos(a), Math.cos(e) * Math.sin(a), -H0.zg - Math.sin(e)]); };
const FILL: Record<string, string> = { m: "#7fb3d9", e: "#f2b84b", b: "#8cc48a", x: "#d9d9d9", n: "#e58f7b" }, mods: Mod[] = JSON.parse(readFileSync(join(HERE, "../checks/weight/weight.json"), "utf8")).repacked.layout.sockets.map((k: any) => ({ p: k.p, n: k.n, e: k.e, b: cross(k.n, k.e) })), hex = shape("hexagon", 40, 0.5);
const VIEW = { side: { t: "Right side", u: (p: V3) => p[0], d: (n: V3) => n[1] }, front: { t: "Front", u: (p: V3) => p[1], d: (n: V3) => n[0] }, back: { t: "Back", u: (p: V3) => -p[1], d: (n: V3) => -n[0] } } as const;
const med = CASES[1]!, big = CASES[2]!, head = (c: typeof med, p: V3): V3 => toShell([p[0] * c.sx, p[1] * c.sy, p[2] * c.sz], c.w.pose);
/** Outline of the average skin, stretched to a head, seen from one side: the farthest point in each direction from a middle point. */
const silhouette = (c: typeof med, u: (p: V3) => number, slab: (p: V3) => boolean) => { const P = J.skin.filter(slab).map((p) => head(c, p)).map((p) => [u(p), -p[2]] as const), o: string[] = []; const cu = 0, cz = 45; for (let a = 0; a < 360; a += 5) { let b: readonly [number, number] | null = null, r = -1; for (const q of P) { const d = Math.hypot(q[0] - cu, q[1] - cz), g = ((Math.atan2(q[1] - cz, q[0] - cu) / RAD - a + 540) % 360) - 180; if (Math.abs(g) < 4 && d > r) { r = d; b = q; } } if (b) o.push(`${X(b[0])},${Y(b[1])}`); } return o.join(" "); };
const X = (u: number) => (u * 2.6 + 330).toFixed(1), Y = (h: number) => (440 - h * 2.6).toFixed(1);
for (const [id, v] of Object.entries(VIEW)) {
  const o: string[] = [], vis = (n: V3) => v.d(n) > 0.02, path = (L: V3[]) => L.map((p) => `${X(v.u(p))},${Y(-p[2])}`).join(" ");
  const runs = (L: { p: V3; n: V3 }[], st: string) => { let r: V3[] = []; for (const q of [...L, null]) { if (q && vis(q.n)) r.push(q.p); else { if (r.length > 1) o.push(`<polyline points="${path(r)}" fill="none" ${st}/>`); r = []; } } };
  o.push(`<polygon points="${silhouette(big, v.u, (p) => p[2] > -36 && (id !== "side" || Math.abs(p[1]) < 14))}" fill="#f7f3ee" stroke="#b9ab98" stroke-width="1.5"/>`);
  T.table.reach.forEach((row: string, j: number) => [...row].forEach((c, i) => { let k = c; const el = T.table.el0 + j * 2, az = i * 2; if (c === "." || i === 90 && id !== "front") { if (c === ".") return; } for (const s of [1, -1]) { const m = at(s * az, el); if (!vis(m.n)) continue; if (c === "x" && T.table.rows[j][i] !== "0") k = "n"; o.push(`<polygon points="${path([[az - 1, el - 1], [az + 1, el - 1], [az + 1, el + 1], [az - 1, el + 1]].map(([a, e]) => at(s * a!, e!).p))}" fill="${FILL[k]}" stroke="${FILL[k]}" stroke-width="0.6"/>`); } }));
  for (const m of mods) if (vis(m.n)) o.push(`<polygon points="${path(rimOf(hex, 6).map(([a, b]) => place(m, a, b)))}" fill="none" stroke="#1f4e79" stroke-width="1"/>`);
  const edge = Array.from({ length: 721 }, (_, i) => { const a = i / 2 - 180; let e = 40; while (e > -44 && -at(a, e).p[2] >= shellEdge(at(a, e).p[0])) e -= 0.4; return at(a, e); }); runs(edge, 'stroke="#444" stroke-width="2" stroke-dasharray="5 4"');
  for (const s of [1, -1]) runs((T.rim.outline as V3[]).map((p) => S.foot([p[0], s * p[1], p[2]])), 'stroke="#b3202a" stroke-width="3"');
  const mark = (p: V3, t: string, dx = 6, dy = 4) => o.push(`<circle cx="${X(v.u(p))}" cy="${Y(-p[2])}" r="4" fill="#111"/><text x="${+X(v.u(p)) + dx}" y="${+Y(-p[2]) + dy}">${t}</text>`);
  if (id === "side") { mark(head(big, [88, 32, 16]), "eye"); mark(head(big, [-7, 84, 0]), "ear canal"); mark(head(big, J.marks.nasion as V3), "nose root", 8, 14); mark(head(big, [-104, 0, -4]), "inion", -48, 4); }
  if (id === "front") { mark(head(big, [88, 32, 16]), "eye"); mark(head(big, [88, -32, 16]), "eye"); mark(head(big, J.marks.nasion as V3), "nose root", 8, 14); }
  if (id === "back") mark(head(big, [-104, 0, -4]), "inion");
  const key = [["#7fb3d9", "Target a module inside the new rim can reach"], ["#f2b84b", "Brain beside or under the ear"], ["#8cc48a", "Only a removable back section"], ["#e58f7b", "Target lost next to the rim"], ["#d9d9d9", "Brain behind, blocked for good"]], ky = 565;
  const legend = key.map(([c, t], i) => `<rect x="${20 + (i % 2) * 330}" y="${ky + Math.floor(i / 2) * 22}" width="14" height="14" fill="${c}"/><text x="${40 + (i % 2) * 330}" y="${ky + 12 + Math.floor(i / 2) * 22}">${t}</text>`).join("") + `<line x1="350" y1="${ky + 51}" x2="380" y2="${ky + 51}" stroke="#b3202a" stroke-width="3"/><text x="386" y="${ky + 56}">New rim</text><line x1="460" y1="${ky + 51}" x2="490" y2="${ky + 51}" stroke="#444" stroke-width="2" stroke-dasharray="5 4"/><text x="496" y="${ky + 56}">Today's edge</text>`;
  const text = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 680 650" font-family="Arial, sans-serif" font-size="13" fill="#111"><rect width="680" height="650" fill="#fff"/><text x="20" y="26" font-size="17" font-weight="bold">${v.t}: brain-facing target on the inner face</text><text x="20" y="45">Colours: any of the three heads. Beige outline: the large head. Blue outlines: today's 34 modules. Calculated.</text>${o.join("")}${legend}<line x1="20" y1="548" x2="150" y2="548" stroke="#111" stroke-width="2"/><text x="60" y="542">50 mm</text></svg>\n`;
  const f = join(HERE, `${id}.svg`); if (check) { if (!existsSync(f) || readFileSync(f, "utf8") !== text) bad.push(id); } else writeFileSync(f, text);
}
if (check) { if (bad.length) { console.error("differs:", bad.join(", ")); process.exit(1); } console.log("the three views reproduce"); }
