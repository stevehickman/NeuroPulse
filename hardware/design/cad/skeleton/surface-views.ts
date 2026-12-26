/** The two SVG views written by surface.ts. Static images: labels stand in for hover, light background only. */
import { HelmetSurface, STATIONS, dirOf, type V3 } from "./surface";

const INK = "#191919", MUTED = "#666666", GRID = "#d9d9d9", BG = "#ffffff";
const BLUE = "#257de0", ORANGE = "#f47230", AQUA = "#00b894";
const RAD = Math.PI / 180;
const open = (w: number, h: number, title: string, desc: string) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" font-family="system-ui, sans-serif" role="img" aria-label="${title}. ${desc}"><rect width="${w}" height="${h}" fill="${BG}"/><text x="24" y="34" font-size="19" font-weight="600" fill="${INK}">${title}</text><text x="24" y="56" font-size="13" fill="${MUTED}">${desc}</text>`;
const text = (x: number, y: number, s: string, a = "start", c = INK, z = 13) => `<text x="${x.toFixed(1)}" y="${y.toFixed(1)}" font-size="${z}" text-anchor="${a}" fill="${c}">${s}</text>`;
const path = (p: [number, number][], stroke: string, w = 2, dash = "", close = false) => `<path d="M${p.map((q) => `${q[0].toFixed(1)} ${q[1].toFixed(1)}`).join("L")}${close ? "Z" : ""}" fill="none" stroke="${stroke}" stroke-width="${w}"${dash ? ` stroke-dasharray="${dash}"` : ""}/>`;

export interface MapCell { az: number; el: number; cls: number; res: number | null }
/** Seen from above the crown, front at the top: left, how well each place is measured; right, scan minus fit. */
export function coverageSvg(cells: MapCell[], h: HelmetSurface, lip: (az: number) => number): string {
  const R = 1.95, cy = 330, at = (cx: number, az: number, el: number): [number, number] => [cx + (90 - el) * R * Math.sin(az * RAD), cy - (90 - el) * R * Math.cos(az * RAD)];
  const quad = (cx: number, c: MapCell) => `M${([[0, 0], [2, 0], [2, 2], [0, 2]] as const).map(([a, e]) => at(cx, c.az + a, c.el + e).map((v) => v.toFixed(1)).join(" ")).join("L")}Z`;
  const CLS = ["#9dc8f7", AQUA, ORANGE, INK], NAMES = ["Measured: 10 or more scan points within 10 mm", "Thin: 1 to 9 points", "Hidden by fit hardware: the fit passes behind it", "No scan points: extrapolated"];
  // diverging blue <-> red, grey middle, equal steps
  const STEP = [-8, -4, -2, 2, 4, 8], RAMP = ["#dc3c3d", "#ec8f90", "#f5cdcd", "#efefef", "#cce3fd", "#84b9f3", "#257de0"], NAME = ["more than 8 mm inside the fit", "4 to 8 mm inside", "2 to 4 mm inside", "within 2 mm", "2 to 4 mm outside", "4 to 8 mm outside", "more than 8 mm outside"];
  let s = open(980, 690, "Where the reference surface is measured", "Looking down on the crown; the end the documents call front is at the top. Distance from the centre is the angle from the crown.");
  for (const [cx, side] of [[245, 0], [735, 1]] as const) {
    const by = new Map<string, string>(); // one path per colour keeps the file small
    for (const c of cells) { const f = side === 0 ? CLS[c.cls]! : c.res === null ? INK : RAMP[STEP.filter((t) => c.res! > t).length]!; by.set(f, (by.get(f) ?? "") + quad(cx, c)); }
    for (const [f, d] of by) s += `<path d="${d}" fill="${f}" stroke="${f}" stroke-width=".4"/>`;
    const ring = (f: (az: number) => number) => Array.from({ length: 180 }, (_, i) => at(cx, i * 2 - 180, f(i * 2 - 180)));
    s += path(ring((a) => h.edgeElevation(a)), INK, 2, "", true) + path(ring(lip), MUTED, 1.5, "5 4", true);
    s += text(cx, 96, "front", "middle", MUTED) + text(cx, 566, "back", "middle", MUTED) + text(cx, 84 - 4, side ? "Scan minus fitted surface" : "Coverage", "middle", INK, 15).replace("<text", '<text font-weight="600"');
  }
  NAMES.forEach((n, i) => { const y = 598 + i * 21; s += `<rect x="60" y="${y - 11}" width="14" height="14" fill="${CLS[i]}"/>` + text(82, y, n); });
  NAME.forEach((n, i) => { const x = i < 4 ? 520 : 760, y = 598 + (i % 4) * 21; s += `<rect x="${x}" y="${y - 11}" width="14" height="14" fill="${RAMP[i]}" stroke="${GRID}"/>` + text(x + 22, y, n); });
  s += path([[760, 657], [774, 657]], INK, 2) + text(782, 661, "bowl edge; dashed: helmet lip");
  return s + "</svg>\n";
}

/** Centre sections: scan points, fitted face, socket plane, the back of the inner bowl and the documented ellipsoid. */
export function sectionsSvg(h: HelmetSurface, mesh: { v: V3[] }, ax: V3): string {
  const k = 1.5, base = 372; let s = open(980, 470, "Centre sections: scan, fitted surface and documented ellipsoid", "Millimetres. Height is above the resting plane, where the lip would stand on a table. Mirror-symmetric version.");
  for (const [cx, name, u, az, lo, hi] of [[250, "Fore-aft (y = 0)", 0, 0, "back", "front"], [735, "Side to side (x = 0)", 1, 90, "left", "right"]] as const) {
    const X = (v: number) => cx + v * k, Y = (z: number) => base + z * k;
    for (const z of [0, 50, 100, 150]) s += `<line x1="${cx - 215}" x2="${cx + 215}" y1="${Y(-z)}" y2="${Y(-z)}" stroke="${GRID}"/>` + text(cx - 220, Y(-z) + 4, String(z), "end", MUTED, 12);
    s += text(cx, 88, name, "middle", INK, 15).replace("<text", '<text font-weight="600"') + text(cx - 200, base + 20, lo, "start", MUTED) + text(cx + 200, base + 20, hi, "end", MUTED);
    for (const v of mesh.v) if (Math.abs(v[1 - u]!) < 1.5 && Math.abs(v[u]!) < 145 && v[2] > -149 + Math.max(0, Math.abs(v[u]!) - 60) * 0.35 && v[2] < 8) s += `<circle cx="${X(v[u]!).toFixed(1)}" cy="${Y(v[2]).toFixed(1)}" r="1.1" fill="${MUTED}"/>`;
    const e: [number, number][] = Array.from({ length: 91 }, (_, i) => { const t = (i * 2) * RAD; return [X(ax[u]! * Math.cos(t)), Y(-ax[2]! * Math.sin(t))]; }); s += path(e, AQUA, 2, "2 4");
    for (const [d, c, w, dash] of [[0, BLUE, 2.5, ""], [STATIONS.tileBack.mid, ORANGE, 2, ""], [STATIONS.innerBowlBack.mid, ORANGE, 1.5, "6 4"]] as const) {
      const p: [number, number][] = []; for (const [a, sg] of [[az, 1], [az - 180, -1]] as const) { const e0 = h.edgeElevation(a), n = 60, seg = Array.from({ length: n + 1 }, (_, i) => { const q = h.at(dirOf(a, e0 + ((90 - e0) * i) / n), d).p; return [X(q[u]!), Y(q[2])] as [number, number]; }); p.push(...(sg === 1 ? seg : seg.reverse())); } s += path(p, c, w, dash);
    }
  }
  const L: [string, string, string][] = [["", BLUE, "Fitted scalp face"], ["", ORANGE, `Socket plane, ${STATIONS.tileBack.mid} mm out`], ["6 4", ORANGE, `Back of inner bowl, ${STATIONS.innerBowlBack.mid} mm out`], ["2 4", AQUA, "Documented ellipsoid"]];
  let x = 24; for (const [d, c, n] of L) { s += path([[x, 436], [x + 24, 436]], c, 2.5, d) + text(x + 32, 440, n); x += 50 + n.length * 6.6; } s += `<circle cx="${x + 6}" cy="436" r="2" fill="${MUTED}"/>` + text(x + 16, 440, "Scan points");
  return s + "</svg>\n";
}
