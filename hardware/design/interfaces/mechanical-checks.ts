/**
 * Clearance and mass sums behind mechanical.md. CALCULATED on modelled adults, nothing measured.
 *   bun hardware/design/interfaces/mechanical-checks.ts           write mechanical-checks.json and mechanical-heat-post.svg
 *   bun hardware/design/interfaces/mechanical-checks.ts --check   write nothing, exit 1 if either differs
 * Units mm and g. Frame as cad/large/shape.ts: +x forward, +y right, +z up, origin midway between the ear canals.
 */
import { join } from "path";
import { Head, people, seat } from "../checks/headfit";
import { edgeZ, headOf, LARGE, MAIN, netFit, shellOf } from "../cad/large/shape";
type V3 = [number, number, number];
const HERE = import.meta.dir, RAD = Math.PI / 180, rd = (x: number, n = 1) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), q = (v: number[], p: number) => { const s = [...v].sort((a, b) => a - b); return s[Math.round((s.length - 1) * p)]!; };
/** Assumed: no source for these could be opened. The register list is in mechanical.md. */
const A = { earFront: 8, earRear: -28, earTop: 30, earProtrusion: 20, eyeBelowSellion: 5, eyeBehindSellion: 8, eyeRelief: 18, lensHalfHeight: 25, armHeight: 10, cupHalfHeight: 47, cupThick: 35, cupGap: 3, shellOut: 30, net: 4 };
const H0 = headOf(LARGE), sh = shellOf(LARGE), TILES: V3[] = (await Bun.file(join(HERE, "../cad/large/tiles.json")).json()).cases.allowances.sockets_mm.map((s: any) => [s.p[0], s.p[1], -s.p[2]]);
const N = 80, EAR: number[] = [];
function clearance(net: number) {
  const ear: number[] = [], brow: number[] = [], up: number[] = [], over: number[] = [], lens: number[] = [], side: number[] = [];
  for (const g of MAIN) for (const p of people(g, N)) {
    const h = new Head(p.L, p.B, p.H, p.p), s = seat(sh, h), lift = net ? netFit(sh, p, net, 1.3).lift : 0, t = { ...s.tiles, tz: s.tiles.tz - lift }, c = Math.cos(t.pitch * RAD), n = Math.sin(t.pitch * RAD);
    const toShell = (v: V3): V3 => [c * v[0] + n * v[2] + t.tx, v[1], -n * v[0] + c * v[2] + t.tz], toHead = (v: V3): V3 => { const X = v[0] - t.tx, Z = v[2] - t.tz; return [c * X - n * Z, v[1], n * X + c * Z]; };
    // Ear: least height of the shell's edge above the top of the ear, over the ear's width; then the room beside the ear inside the bowl.
    let e = 99; for (let x = A.earRear; x <= A.earFront; x += 4) { const w = toShell([x, 0, A.earTop - 0.02 * (x + 10) ** 2]); e = Math.min(e, edgeZ(H0, w[0]) - w[2]); } ear.push(e);
    { const w = toShell([-10, 0, A.earTop]), z = Math.max(edgeZ(H0, w[0]), w[2]), bowl = H0.ray([0, 1, 0], z)[1], back = toHead([w[0], 0, z]); side.push(bowl - h.ray([0, 1, 0], back[2])[1]); }
    // Brow: the edge at the front, against the bridge of the nose and the eye.
    const zs = 0.13 * p.H, f = toHead(sh.front as V3), xs = p.L / 2 - 6.4, eye: V3 = [xs - A.eyeBehindSellion, 0, zs - A.eyeBelowSellion], out = toHead([sh.front[0] + A.shellOut, 0, sh.front[2]]);
    brow.push(f[2] - zs); up.push(Math.atan2(Math.min(out[2], f[2]) - eye[2], out[0] - eye[0]) / RAD); lens.push(f[2] - (eye[2] + A.lensHalfHeight)); over.push(out[0] - (eye[0] + A.eyeRelief));
  }
  if (net) EAR.push(...ear);
  const o = (v: number[]) => ({ p5: rd(q(v, 0.05)), median: rd(q(v, 0.5)), p95: rd(q(v, 0.95)) }), pct = (v: number[], lim: number) => rd((100 * v.filter((x) => x >= lim).length) / v.length, 0);
  return { people: ear.length, edgeAboveEarTop: { ...o(ear), pctClear: pct(ear, 0), pctClearBy3: pct(ear, 3) }, roomBesideEarInsideBowl: { ...o(side), pctAtLeastEar: pct(side, A.earProtrusion) }, edgeAboveNoseBridge: o(brow), edgeAboveTopOfLens: { ...o(lens), pctClear: pct(lens, 0), pctClearForArm: pct(lens, A.armHeight) }, upwardViewDeg: o(up), helmetOverhangPastLens: o(over) };
}
function cups() {
  const top = A.cupHalfHeight + A.cupGap, out: any[] = [];
  for (const need of [33, 36, 40, 45, top]) { const lost = TILES.map((t, i) => ({ i: i + 1, t })).filter(({ t }) => t[0] > -45 && t[0] < 45 && t[2] - 20 < need && Math.abs(t[1]) > 40).map((x) => x.i); out.push({ edgeRaisedTo: need, tilesCut: lost }); }
  const y0 = H0.ray([0, 1, 0], 30)[1]; return { cupTopAboveCanal: A.cupHalfHeight, shellEdge: 30, overlap: A.cupHalfHeight + A.cupGap - 30, innerFaceHalfBreadth: rd(y0), outerFaceHalfBreadth: rd(y0 + A.shellOut), cupTopRoomUnderEdge: 30 - A.cupGap, earClearIfEdgeIs: [30, 35, 40, 45, 50, 57, 60].map((z) => ({ edge: z, pctOfPeople: rd((100 * EAR.filter((e) => e + z - 30 >= 0).length) / EAR.length, 0) })), lowestSideTiles: TILES.map((t, i) => ({ i: i + 1, x: rd(t[0]), y: rd(t[1]), lowestPoint: rd(t[2] - 20) })).filter((t) => Math.abs(t.x) < 50 && Math.abs(t.y) > 40).sort((a, b) => a.lowestPoint - b.lowestPoint).slice(0, 8), ifEdgeIsRaised: out };
}
// ── mass ────────────────────────────────────────────────────────────────────────────────────────────────────────────
const RS = await Bun.file(join(HERE, "radial-stack.json")).json(), rows: { part: string; nom: number }[] = RS.mass.rows, get = (k: string) => rows.find((r) => r.part.includes(k))!.nom;
function mass() {
  const total = RS.mass.withoutHeatPosts.nom, per = (6 * 40) / Math.sqrt(3), a = 1385.6, n = 35, L1 = get("L1"), walls = (n * per * 12 * 1.2 * 1.53) / 1000, posts = RS.heat.post, perMm = L1 / 2.5;
  const cut = [
    { id: "M1", what: "Shell as a sandwich: two 0.75 mm carbon skins on 1 mm foam, solid under each post, latch and boss", grams: rd(perMm * 1 - (perMm / 1.55) * 0.1 - 0.12 * perMm, 0), costs: `Bending stiffness ${rd(100 * (1 - 0.4 ** 3), 0)} % of solid; carbon for RF 1.5 mm, not 2.5; heat reaches the outside only at the solid spots` },
    { id: "M2", what: "Solid shell 2.0 mm, not 2.5 (instead of M1)", grams: rd(perMm * 0.5, 0), costs: "Bending stiffness 51 %; RF carbon 2.0 mm; less sideways heat spread", alternative: true },
    { id: "M3", what: "Inner bowl in PC/ABS (1.18), not glass-filled PBT (1.53)", grams: rd(get("inner bowl") * (1 - 1.18 / 1.53), 0), costs: "Much less stiff and less resistant to creep and heat; must still hold the clamp load" },
    { id: "M4", what: "Windows through 30 % of the bowl floor behind each tile", grams: rd((n * a * 0.3 * 2.25 * 1.53) / 1000, 0), costs: "Each window is a leak path: the socket floor must stay sealed (IPX4)" },
    { id: "M5", what: "Clamp plates as ribs and arms, not half-full plates", grams: rd((n * a * 0.55 * 1.53) / 1000, 0), costs: "Plate bends more under 42 to 70 N; must stay within the plunger stroke" },
    { id: "M6", what: "Tile wall 1.2 and back 1.5 mm, not 1.5 and 2", grams: rd((n * (per * 12 * 0.3 + a * 0.5) * 1.18) / 1000, 0), costs: "Weaker removal groove and drop strength; slightly better heat flow through the back" },
    { id: "M7", what: "Face between the tiles 1.0 mm, not 1.5", grams: rd(((743 - 485) * 100 * 0.5 * 1.53) / 1000, 0), costs: "Less stiff bowl front; easier to dent" },
  ];
  const take = cut.filter((c) => !c.alternative), saved = sum(take.map((c) => c.grams));
  const later = { note: "assumed masses for parts nobody has designed", rows: [["Hub with housing", 300], ["Heat posts, aluminium 12 mm with joints", posts.aluminium12mm.gramsAll35 + 40], ["Fit parts: dial, laces, bridge, pads", 180], ["Two ear cups and arms", 180], ["Goggles and arms", 130], ["EEG net and cable", 60], ["EEG board, node extras, cables", 60]] as [string, number][] }, extra = sum(later.rows.map((r) => r[1]));
  // Balance: shell parts at the centroid of the shell's area pushed out 20; the rest at assumed places. Forward of the ear canals is positive.
  const W = sum(sh.nodes.map((k) => k.w)), cx = sum(sh.nodes.map((k) => k.w * k.s[0])) / W, cz = sum(sh.nodes.map((k) => k.w * k.s[2])) / W * 1.15, at: [string, number, number, number][] = [["shell and tiles", total + later.rows[1]![1], cx, cz], ["hub", 300, -150, 45], ["fit parts", 180, -40, 40], ["ear cups", 180, 0, 5], ["goggles", 130, 100, 12], ["net", 60, 0, 90], ["boards", 60, -110, 20]], M = sum(at.map((r) => r[1]));
  return { helmetOnly: total, share: rows.map((r) => ({ part: r.part, grams: r.nom, pct: rd((100 * r.nom) / total, 0) })), pocketWalls: rd(walls, 0), cuts: cut, savedIfAllTaken: saved, afterCuts: total - saved, laterParts: later, worn: { now: rd(total + extra, -1), afterCuts: rd(total + extra - saved, -1) }, tileDepth16: { addsGrams: rd((n * per * 2 * 1.5 * 1.18 + n * per * 2 * 1.2 * 1.53) / 1000 + (2 * 2 / 118) * (L1 + get("L2") + 77 + 9), 0) }, balance: { grams: rd(M, 0), forwardOfEarCanals: rd(sum(at.map((r) => r[1] * r[2])) / M, 0), aboveEarCanals: rd(sum(at.map((r) => r[1] * r[3])) / M, 0) }, copperNotAluminium8mm: posts.copper8mm.gramsAll35 - posts.aluminium8mm.gramsAll35 };
}
/** Heat post concept: temperature steps in series, K/W for one tile. The mu-metal is not cut. */
function post() {
  const area = (d: number) => (Math.PI * d * d) / 4 / 1e6, slab = (mm: number, k: number, m2: number) => mm / 1000 / k / m2, face = area(14.5), land = area(16);
  const make = (name: string, d: number, slide: boolean, pad: number) => { const s: [string, number][] = [["Light board's insulation, 0.05 mm at 0.2 W/mK over the tile", slab(0.05, 0.2, 1186e-6)], ["Post pressed into the plate behind the light board (allowance)", 0.1], ["Aluminium post, 22 mm at 167 W/mK", slab(22, 167, area(d))], ...(slide ? [["Sliding cap, 3 mm overlap, 0.1 mm of grease at 3 W/mK", slab(0.1, 3, Math.PI * d * 3 / 1e6)] as [string, number]] : []), [`Pad on the cap, ${pad} mm at 6 W/mK`, slab(pad, 6, face)], ["L3 fabric, 0.1 mm at 1 W/mK", slab(0.1, 1, land)], ["Mu-metal, 0.2 mm, uncut", slab(0.2, 20, land)], ["Heat filler in place of the PETG at the landing, 0.3 mm at 3 W/mK", slab(0.3, 3, land)], ["Aluminium insert in the carbon shell, 2.5 mm", slab(2.5, 167, land)], ["Bond to the spreader, 0.1 mm at 1 W/mK", slab(0.1, 1, land)]]; return { name, steps: s.map(([a, b]) => ({ part: a, KperW: rd(b, 2) })), totalKperW: rd(sum(s.map((x) => x[1])), 1), targetKperW: RS.heat.post.modelNeedsKperW }; };
  return [make("8 mm post, sliding cap, 0.5 mm pad", 8, true, 0.5), make("12 mm post, no sliding cap, 4 mm pad to take up the closing error", 12, false, 4), make("12 mm post, no sliding cap, 1 mm pad", 12, false, 1), make("12 mm post, sliding cap, 0.5 mm pad (proposed)", 12, true, 0.5)];
}
function svg() {
  const S = 13, X = (x: number) => 400 + x * S, Y = (r: number) => 480 - r * S, s: string[] = [], box = (x: number, r: number, w: number, h: number, f: string) => s.push(`<rect x="${rd(X(x))}" y="${rd(Y(r + h))}" width="${rd(w * S)}" height="${rd(h * S)}" fill="${f}" stroke="#333" stroke-width="0.8"/>`), note = (r: number, t: string, x1: number, side = 1, at = r) => { const xe = X(24 * side); s.push(`<path d="M${rd(X(x1))} ${rd(Y(r))} L${X(22.6 * side)} ${rd(Y(at))} H${xe}" fill="none" stroke="#555" stroke-width="0.8"/><circle cx="${rd(X(x1))}" cy="${rd(Y(r))}" r="2" fill="#555"/><text x="${xe + side * 6}" y="${rd(Y(at) + 4)}" text-anchor="${side > 0 ? "start" : "end"}">${t}</text>`); };
  const two = (r: number, h: number, f: string, hole: number) => { box(-22, r, 22 - hole, h, f); box(hole, r, 22 - hole, h, f); };
  box(-20, 0, 40, 0.75, "#dbe7f2"); box(-18.5, 0.75, 37, 0.4, "#6bb187"); box(-16, 1.15, 32, 1, "#c9ccd1"); box(-20, 0.75, 1.5, 13.25, "#b9cfe0"); box(18.5, 0.75, 1.5, 13.25, "#b9cfe0"); box(-18.5, 12, 11, 2, "#b9cfe0"); box(7.5, 12, 11, 2, "#b9cfe0"); box(-17, 7.5, 9.5, 0.8, "#6bb187"); box(7.5, 7.5, 9.5, 0.8, "#6bb187");
  two(14.75, 2.25, "#d9cfae", 7.5); box(-16, 14.75, 8, 2.25, "#6bb187"); two(17.4, 2.9, "#b8a56a", 9);
  box(-6, 2.15, 12, 20, "#c9ccd1"); box(-7.25, 19, 1.25, 6.9, "#a9afb8"); box(6, 19, 1.25, 6.9, "#a9afb8"); box(-7.25, 24.4, 14.5, 1.5, "#a9afb8"); box(-7.25, 25.9, 14.5, 0.5, "#e79a6b"); box(-9, 16.3, 3, 1, "#b3473e"); box(6, 16.3, 3, 1, "#b3473e");
  box(-22, 26.5, 44, 0.1, "#8d8d8d"); box(-22, 26.6, 44, 0.2, "#7b86a6"); two(26.8, 0.3, "#e8e4da", 8); box(-8, 26.8, 16, 0.3, "#e79a6b"); two(27.1, 2.5, "#4a4a4a", 8.4); box(-8, 27.1, 16, 2.5, "#c9ccd1"); box(-22, 29.6, 44, 0.4, "#222");
  s.push(`<path d="M${X(-23)} ${rd(Y(26.45))} H${X(23)}" stroke="#c1121f" stroke-width="1.5" stroke-dasharray="7 5"/>`);
  note(29.8, "Graphite spreader, outside", 18, 1, 30.6); note(28.3, "Carbon shell (L1), 2.5", 16, 1, 28.8); note(26.7, "Mu-metal (L2), not cut", 14, 1, 27.1); note(26.45, "The bowls part here", 21, 1, 25.4); note(18.8, "Clamp plate", 17); note(15.8, "Inner bowl floor, 2.25", 17); note(10, "Tile body, 14 deep", 19.2); note(7.9, "Driver board, a ring round the post", 14, 1, 7.9); note(1, "Light board on an aluminium plate", 17, 1, 3); note(0.4, "Window; the head is below", 19, 1, 0.4);
  note(28.3, "Aluminium insert, glass sleeve", -5, -1, 30); note(26.1, "Heat pad, 0.5", -6, -1, 27.6); note(24.9, "Sprung cap, slides on the post", -6.8, -1, 24.9); note(20.5, "Post, 12 across, part of the tile", -4, -1, 21.5); note(16.8, "Clamp hook pulls the post outwards", -8.4, -1, 18.6); note(15.6, "Socket contacts", -14, -1, 15.6);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="-130 0 1070 510" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#222"><rect x="-130" width="1070" height="510" fill="#fff"/><text x="-110" y="32" font-size="20" font-weight="bold">Heat post that is also the draw stud: concept</text><text x="-110" y="52">Section through one tile. Sizes in mm. Not tested.</text>${s.join("\n")}</svg>\n`;
}
const json = { _generator: "hardware/design/interfaces/mechanical-checks.ts", _status: "Calculated on modelled adults, not measured. Working file, not a controlled document.", assumed: A, sittingDown: clearance(0), raisedForNet: clearance(A.net), earCups: cups(), heatPost: post(), mass: mass() }, out: Record<string, string> = { "mechanical-checks.json": JSON.stringify(json, null, 1) + "\n", "mechanical-heat-post.svg": svg() };
if (process.argv.includes("--check")) { let bad = 0; for (const [n, t] of Object.entries(out)) { const f = Bun.file(join(HERE, n)), same = (await f.exists()) && (await f.text()) === t; console.log(n, same ? "same" : "DIFFERS"); if (!same) bad++; } process.exit(bad ? 1 : 0); }
for (const [n, t] of Object.entries(out)) await Bun.write(join(HERE, n), t); console.log(JSON.stringify({ ...json, mass: { ...json.mass, share: 0 } }));
