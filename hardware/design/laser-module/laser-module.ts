// Socket depth study: what the 1064 nm and 1170 nm modules need, in depth and in heat.
// bun hardware/design/laser-module/laser-module.ts          writes laser-module.json and stack.svg
// bun hardware/design/laser-module/laser-module.ts --check  fails if either file would change
// Calculated only. Nothing has been drawn, built or measured.
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";

const r = (x: number, d = 2) => Math.round(x * 10 ** d) / 10 ** d;

// ---- 1. Depth. Fixed needs copied from structure.json "depth" at commit 6f46b3cd.
const FIXED = { front: 0.75, driver: 3.5, back: 3.75, offset: 0.75 }; // a 16 mm body ends at 16.75
const other = FIXED.front + FIXED.driver + FIXED.back - FIXED.offset; // 7.25
type Layer = [name: string, mm: number, kind: string, basis: string];
type Stack = { module: string; estimate: string; layers: Layer[] };
const D = "drawn in structure.json", X = "search extract, sheet not opened", M = "recalled, no drawing opened", J = "judgement";
const stacks: Stack[] = [
  { module: "Home light, T1-A", estimate: "as drawn", layers: [["LEDs", 2.48, "emitter", D], ["Light board", 0.4, "plate", D], ["Heat plate at post", 1.7, "plate", D]] },
  { module: "1064 nm, T1-C", estimate: "low", layers: [["ams red LED, sets the height", 2.17, "emitter", "tile.md, datasheet read"], ["Light board", 0.4, "plate", D], ["Heat plate, thin choice", 1.3, "plate", D]] },
  { module: "1064 nm, T1-C", estimate: "likely", layers: [["Cree red LED, sets the height", 2.48, "emitter", "tile.md, datasheet read"], ["Light board", 0.4, "plate", D], ["Heat plate at post", 1.7, "plate", D]] },
  { module: "1064 nm, T1-C", estimate: "high", layers: [["VIAVI EDC-5 diffuser", 2.0, "optics", X], ["Air to spread laser chips", 1.0, "optics", J], ["Cree red LED beside 1064 nm VCSELs", 2.48, "emitter", "tile.md, datasheet read"], ["Metal-core board", 1.0, "plate", J], ["Heat plate at post", 1.7, "plate", D]] },
  { module: "1170 nm laser, T2-D", estimate: "low", layers: [["Air to spread the beam", 1.0, "optics", J], ["Thorlabs 1.5 mm diffuser", 1.5, "optics", X + "; listed only to 1100 nm"], ["Laser chip on submount with turning prism", 2.0, "emitter", J], ["Cold plate", 0.5, "plate", J], ["Wakefield 9 x 11 cooler", 2.36, "cooler", X], ["Hot plate at post", 1.0, "plate", J], ["Bond lines", 0.2, "plate", J]] },
  { module: "1170 nm laser, T2-D", estimate: "likely", layers: [["Air to spread the beam", 3.0, "optics", J], ["VIAVI EDC-5 diffuser", 2.0, "optics", X], ["Innolume BA-1160 on C-mount", 4.0, "emitter", M], ["Cold plate", 1.0, "plate", J], ["Wakefield TEC-30-32-127 cooler", 3.2, "cooler", X], ["Hot plate at post", 1.7, "plate", J], ["Bond lines", 0.3, "plate", J], ["Coilcraft XAL7030 choke, over the 2.7 allowed", 0.4, "driver", X]] },
  { module: "1170 nm laser, T2-D", estimate: "high", layers: [["Air to spread the beam", 6.0, "optics", J], ["VIAVI EDC-5 diffuser", 2.0, "optics", X], ["Innolume 300 mW lasers in TO-9 cans", 5.1, "emitter", M], ["Cold plate", 1.5, "plate", J], ["Wakefield TEC-30-36-127 cooler", 3.6, "cooler", X], ["Hot plate at post", 2.5, "plate", J], ["Bond lines", 0.4, "plate", J], ["Taller driver parts", 1.5, "driver", J]] },
  { module: "1170 nm flat emitter, none on sale", estimate: "what if", layers: [["Air to spread the beam", 1.0, "optics", J], ["VIAVI EDC-5 diffuser", 2.0, "optics", X], ["Flat 1170 nm package", 0.8, "emitter", J], ["Cold plate", 1.0, "plate", J], ["Wakefield 9 x 11 cooler", 2.36, "cooler", X], ["Hot plate at post", 1.7, "plate", J], ["Bond lines", 0.2, "plate", J]] },
];
const depth = stacks.map((s) => {
  const middle = s.layers.reduce((a, l) => a + l[1], 0), need = middle + other;
  return { module: s.module, estimate: s.estimate, middleMm: r(middle), needsDepthMm: r(need), spareIn14: r(14 - need), spareIn16: r(16 - need), layers: s.layers.map(([part, mm, kind, basis]) => ({ part, mm, kind, basis })) };
});
// Largest square that fits a hexagon: (3 - sqrt 3) x side. Inside width 35.96 mm at the driver board (structure.json).
const largestSquare = (35.96 / Math.sqrt(3)) * (3 - Math.sqrt(3));

// ---- 2. Heat. One lit module alone, long session, from thermal.json "standard20" (hottest socket).
const FIELD = 10.61, WINDOW = 0.9, DRIVER = 0.9; // cm2; tile.md typical window; judgement
const rooms = { c25: { idle: 29.9, watts: 3.24, wattsMargin: 2.58 }, c30: { idle: 32.9, watts: 2.44, wattsMargin: 1.77 } };
const HEAT_SHARE = 0.65; // thermal.md: heat is 65 % of electrical watts
const room = Object.fromEntries(Object.entries(rooms).map(([k, v]) => [k, { idle: v.idle, heatAllowedW: v.watts * HEAT_SHARE, heatWithMarginW: v.wattsMargin * HEAT_SHARE, KperW: (42 - v.idle) / (v.watts * HEAT_SHARE) }])) as Record<"c25" | "c30", { idle: number; heatAllowedW: number; heatWithMarginW: number; KperW: number }>;
const heatPerLight = (eff: number) => 1 / (WINDOW * eff * DRIVER) - 1; // heat in the module per watt of light leaving it
const innolume = 7 / (14 * 1.4); // 7 W at 14 A and 1.4 V

const run = (name: string, mWcm2: number, area: number, eff: number, elecFixed?: number) => {
  const light = (mWcm2 * area) / 1000, heat = elecFixed ? elecFixed - light : light * heatPerLight(eff);
  return { case: name, efficiency: r(eff, 3), lightOutW: r(light), electricalW: r(light + heat, 1), heatW: r(heat, 1), faceNoCooler25: r(room.c25.idle + heat * room.c25.KperW, 0), faceNoCooler30: r(room.c30.idle + heat * room.c30.KperW, 0), overSocketFeed25W: light + heat > 25 };
};
const cases = [
  run("1064 nm LEDs as documented, 28 mW/cm2 (OI-HEXTILE-21)", 28, FIELD, 0.048, 30 * 0.15 * 1.4),
  run("1064 nm VCSELs, 28 mW/cm2", 28, FIELD, 0.41),
  run("1064 nm VCSELs, 250 mW/cm2 steady", 250, FIELD, 0.41),
  run("1170 nm, 1000 mW/cm2 steady, whole 10.61 cm2", 1000, FIELD, innolume),
  run("1170 nm, same, best research efficiency", 1000, FIELD, 0.5),
  run("1170 nm, 1000 mW/cm2 steady, 1 cm2 spot", 1000, 1, innolume),
  run("1170 nm, same spot, best research efficiency", 1000, 1, 0.5),
];
const ceiling = (eff: number) => Object.fromEntries((["c25", "c30"] as const).map((k) => [k, { lightW: r(room[k].heatAllowedW / heatPerLight(eff)), mWcm2Average: r((1000 * room[k].heatAllowedW) / heatPerLight(eff) / FIELD, 0), mWcm2WithMargin: r((1000 * room[k].heatWithMarginW) / heatPerLight(eff) / FIELD, 0) }]));

// With a cooler: the best any single-stage cooler can do (figure of merit from a 67 K maximum difference at 25 C).
const Z = (2 * 67) / (298 - 67) ** 2;
const bestCop = (tc: number, th: number) => { const s = Math.sqrt(1 + (Z * (tc + th)) / 2); return (tc / (th - tc)) * ((s - th / tc) / (s + 1)); };
const cooled = (hotSide: number, k: "c25" | "c30", eff = innolume, laserPlate = 37, drop = 5) => {
  const total = (hotSide - room[k].idle) / room[k].KperW; // all heat the post carries at this hot side
  const cop = bestCop(laserPlate - drop + 273, hotSide + drop + 273);
  const diode = 1 / WINDOW - 1 + (1 / eff - 1) / WINDOW, driver = heatPerLight(eff) - diode; // heat per watt of light out
  const light = total / (diode * (1 + 1 / cop) + driver);
  return { hotSideC: hotSide, room: k, coolerBestCop: r(cop), heatToPostW: r(total, 1), lightOutW: r(light), mWcm2Average: r((1000 * light) / FIELD, 0) };
};
const heat = {
  basis: "One module lit alone in the hottest socket of the 14 mm design, long session. Neighbours lit means less.",
  room: Object.fromEntries(Object.entries(room).map(([k, v]) => [k, { idleC: v.idle, heatAllowedW: r(v.heatAllowedW), heatWithMarginW: r(v.heatWithMarginW), KperW: r(v.KperW) }])),
  cases, mostAverageLightNoCooler: { laser1170: ceiling(innolume), laser1170bestResearch: ceiling(0.5), vcsel1064: ceiling(0.41) },
  withCooler: [cooled(50, "c25"), cooled(50, "c30"), cooled(60, "c25"), cooled(60, "c30")],
  burst: { note: "60 J/cm2 over the whole field at 1000 mW/cm2 takes 60 s. Heat made, and rise if 10 g of aluminium held it all", heatJ: r(60 * FIELD * heatPerLight(innolume), 0), riseK: r((60 * FIELD * heatPerLight(innolume)) / 9, 0) },
  waterLoop: { note: "Water flow that carries the whole-field heat with a 3 K rise", litresPerMinute: r((FIELD * heatPerLight(innolume)) / (4180 * 3) * 60, 2) },
};

// ---- 3. Options. Scores 1 (poor) to 5 (good) are judgement.
const crit = ["oneShape", "weight", "heat", "outerSize", "costOfBeingWrong"] as const;
const options = [
  { option: "A. 14 mm, laser still promised as a module", massG: 2040, outsideMm: "266 x 220 x 171", scores: [2, 5, 1, 5, 2] },
  { option: "B. 16 mm for all", massG: 2100, outsideMm: "270 x 224 x 173", scores: [3, 3, 1, 3, 2] },
  { option: "C. 14 mm, taller Pro module", massG: 2040, outsideMm: "266 x 220 x 171 plus lumps", scores: [1, 4, 1, 3, 1] },
  { option: "D. 14 mm, laser is a separate applicator", massG: 2040, outsideMm: "266 x 220 x 171", scores: [4, 5, 4, 5, 3] },
].map((o) => ({ option: o.option, massG: o.massG, outsideMm: o.outsideMm, ...Object.fromEntries(crit.map((c, i) => [c, o.scores[i]!])), total: o.scores.reduce((a, b) => a + b, 0) }));

const out = { _generator: "hardware/design/laser-module/laser-module.ts", _status: "Calculated, not measured. Working file, not a controlled document. No limit or protocol is changed.", fixedNeedsMm: { ...FIXED, addToMiddle: other }, depth, largestSquareInsideMm: r(largestSquare, 1), heat, options };

// ---- 4. Drawing
const esc = (s: string) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;");
const X0 = 250, PX = 24, ROW = 58, Y0 = 112;
const col: Record<string, string> = { fixed: "#d9dde3", optics: "#a9d3ee", emitter: "#e8833a", plate: "#8b95a3", cooler: "#2f6fb0", driver: "#7a5aa6" };
const x = (mm: number) => r(X0 + mm * PX, 1);
let g = "";
const H = Y0 + stacks.length * ROW + 92;
for (let mm = 0; mm <= 30; mm += 5) g += `<line x1="${x(mm)}" x2="${x(mm)}" y1="${Y0 - 8}" y2="${H - 88}" stroke="#e6e8ec"/><text x="${x(mm)}" y="${H - 70}" text-anchor="middle" class="s">${mm}</text>`;
stacks.forEach((s, i) => {
  const y = Y0 + i * ROW, need = depth[i]!.needsDepthMm;
  g += `<text x="16" y="${y + 15}" class="b">${esc(s.module)}</text><text x="16" y="${y + 31}" class="s">${s.estimate}</text>`;
  // The 0.75 mm offset is shared between front and back, so the total is the module's own depth
  const segs: [string, number, string][] = [["", FIXED.front - FIXED.offset / 2, "fixed"], ...s.layers.map((l) => [l[0], l[1], l[2]] as [string, number, string]), ["driver", FIXED.driver, "fixed"], ["contacts", FIXED.back - FIXED.offset / 2, "fixed"]];
  let at = 0;
  for (const [n, mm, k] of segs) {
    g += `<rect x="${x(at)}" y="${y}" width="${r(mm * PX, 1)}" height="34" fill="${col[k]}" stroke="#fff" stroke-width="1"/>`;
    const label = k === "fixed" ? n : { optics: n.startsWith("Air") ? "air" : "diffuser", emitter: /LED/.test(n) ? "LEDs" : "laser", plate: "", cooler: "cooler", driver: "" }[k]!;
    if (label && label.length * 6.4 < mm * PX) g += `<text x="${x(at + mm / 2)}" y="${y + 21}" text-anchor="middle" class="s" style="fill:${k === "cooler" ? "#fff" : "#1c2430"}">${label}</text>`;
    at += mm;
  }
  const lx = at > 14.9 && at < 16.4 ? Math.max(x(at), x(16)) + 9 : x(at) + 7; // keep clear of the 16 mm line
  g += `<text x="${lx}" y="${y + 22}" class="b">${need.toFixed(1)}</text>`;
});
for (const [d, c, lab, a, dx] of [[14, "#1c2430", "14 mm", "end", -4], [16, "#b3261e", "16 mm", "start", 4]] as const) g += `<line x1="${x(d)}" x2="${x(d)}" y1="${Y0 - 14}" y2="${H - 88}" stroke="${c}" stroke-width="2" stroke-dasharray="6 4"/><text x="${x(d) + dx}" y="${Y0 - 20}" text-anchor="${a}" class="b" style="fill:${c}">${lab}</text>`;
const key: [string, string][] = [["fixed", "same in every module"], ["optics", "air, diffuser"], ["emitter", "light source"], ["plate", "boards, plates, bonds"], ["cooler", "cooler"], ["driver", "extra driver height"]];
let kx = 16; for (const [k, t] of key) { g += `<rect x="${kx}" y="${H - 34}" width="14" height="14" fill="${col[k]}"/><text x="${kx + 20}" y="${H - 22}" class="s">${t}</text>`; kx += 48 + t.length * 6.6; }
const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1040 ${H}" width="1040" height="${H}" font-family="Arial, Helvetica, sans-serif"><style>.b{font-size:14px;font-weight:bold;fill:#1c2430}.s{font-size:12px;fill:#3d4756}</style><rect width="100%" height="100%" fill="#fff"/><text x="16" y="30" style="font-size:19px;font-weight:bold;fill:#1c2430">Socket depth each module needs, mm</text><text x="16" y="52" class="s">Skin side at left. Heights are to scale. Laser package heights are recalled or judged, not read from drawings.</text>${g}<text x="${x(15)}" y="${H - 52}" text-anchor="middle" class="s">Depth from the module's face, mm</text></svg>\n`;

const files: [string, string][] = [["laser-module.json", JSON.stringify(out, null, 1) + "\n"], ["stack.svg", svg]];
if (process.argv.includes("--check")) {
  const bad = files.filter(([f, t]) => { try { return readFileSync(join(import.meta.dir, f), "utf8") !== t; } catch { return true; } });
  for (const [f] of bad) console.error(`${f} is out of date`);
  if (bad.length) process.exit(1);
  console.log("laser-module: files match");
} else for (const [f, t] of files) writeFileSync(join(import.meta.dir, f), t);
