/**
 * Second search for a lighter helmet: the present mass line by line, savings, combined sets, balance and neck load. CALCULATED; nothing is weighed.
 *   bun hardware/design/lighter-2/lighter-2.ts            write lighter-2.json, steps.svg and builds.svg
 *   bun hardware/design/lighter-2/lighter-2.ts --check    write nothing; exit 1 if any of them differs
 * Masses are COPIED here from structure.json and lighter.json as they stood on 2026-12-29 (16 mm sockets, 34 sockets, 20 tiles), because other sessions are changing those files.
 * Places and the neck sum come from module-shape/weight.ts by import. Units g, mm. "(A)" marks a judgement.
 */
import { join } from "path";
import { readFileSync, readdirSync } from "fs";
import { items, neck, type Item } from "../module-shape/weight";
import { TODAY } from "../module-shape/analyse";
import { len, sub, type V3 } from "../module-shape/geom";

const HERE = import.meta.dir, rd = (x: number, n = 0) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0);
const circ = (d: number) => (Math.PI * d * d) / 4, HEX = 1385.64, PER = 138.56, NS = 34, NT = 20;
type R3 = [low: number, nominal: number, high: number];
interface Line { id: string; part: string; g: R3; from: string; at: string }
const times = (g: R3, k: number): R3 => g.map((x) => x * k) as R3, plus = (g: R3, k: number): R3 => g.map((x) => x + k) as R3;

// ── 1. the design as it stands, 16 mm sockets ────────────────────────────────────────────────────────────────────────
const GROW = 1145 / 1109; // outside area, 27 mm stack against 25: structure.json envelope
const frame16 = (NS * PER * 2 * 0.7 * 1.53) / 1000, blankSkirt = (14 * PER * 2 * 0.7 * 1.18) / 1000;
const LISTED: Line[] = [
  { id: "tiles", part: "20 light tiles, 16 mm deep", g: [188, 234, 313], from: "lighter.json, tile option T2", at: "Modules" },
  { id: "tilechg", part: "Tile changes: domed LEDs, ledge, window skirt", g: [14, 25, 40], from: "structure.json", at: "Modules" },
  { id: "leaves", part: "Tile catches", g: [7, 9, 14], from: "structure.json", at: "Modules" },
  { id: "posts", part: "Heat posts and caps, 20", g: [130, 145, 174], from: "structure.json, 7.26 g each at 16 mm; band -10, +20 %", at: "Heat posts" },
  { id: "blanks", part: "Blanks, 14", g: plus([45, 56, 84], blankSkirt), from: "structure.json, plus 2 mm more skirt, which its 16 mm total leaves out", at: "Blanks" },
  { id: "frame", part: "Socket frame", g: plus([194, 229, 309], frame16), from: "structure.json, walls 2 mm deeper", at: "frame" },
  { id: "trim", part: "Frame screws, edge trim, cable seal", g: [20, 33, 60], from: "structure.json", at: "Frame screws" },
  { id: "ctrl", part: "Controller boards, tails, contacts", g: [90, 122, 186], from: "lighter.json, option B1", at: "Controller" },
  { id: "spacers", part: "Contact spacers, 34", g: [4, 6, 9], from: "structure.json", at: "Contacts" },
  { id: "inserts", part: "Heat inserts in the shell, 34", g: [9, 11, 16], from: "structure.json", at: "Heat inserts" },
  { id: "L3", part: "Shield Layer 3, palladium cloth", g: times([6, 8, 13], GROW), from: "structure.json, scaled to the larger shell", at: "Shield L3" },
  { id: "L2", part: "Shield Layer 2, mu-metal 0.2 in plastic 0.3", g: times([211, 225, 239], GROW), from: "structure.json, scaled", at: "Shield L2" },
  { id: "L1", part: "Shield Layer 1 and structure, carbon sandwich", g: times([265, 289, 349], GROW), from: "structure.json, scaled", at: "Shield L1" },
  { id: "spread", part: "Heat spreader, bonds, cover film", g: times([55, 69, 103], GROW), from: "structure.json, scaled", at: "Heat spreader" },
  { id: "coils", part: "Cancellation coils, field sensors", g: [41, 61, 99], from: "lighter.json, option K1", at: "Cancellation" },
  { id: "headend", part: "Head electronics and cable end", g: [72, 87, 115], from: "lighter.json, option H1", at: "Head end" },
  { id: "eeg", part: "EEG board, wiring node, cables", g: [20, 30, 52], from: "lighter.json, option E1", at: "EEG board" },
  { id: "net", part: "EEG net", g: [29, 42, 71], from: "lighter.json, option N1", at: "EEG net" },
  { id: "hang", part: "Hang point and patch", g: [3, 3, 4], from: "structure.json", at: "Hang" },
  { id: "fit", part: "Fit parts and side pads", g: [120, 180, 280], from: "weight.json, an allowance; no design", at: "Fit parts" },
  { id: "goggles", part: "Goggles and arms", g: [44, 66, 109], from: "lighter.json, option G1", at: "Goggles" },
  { id: "cups", part: "Ear cups and arms", g: [90, 131, 214], from: "lighter.json, option C1", at: "Ear cups" },
];
/** Parts the design needs but no mass list holds. All small, all estimates. */
const MISSING: Line[] = [
  { id: "plates", part: "Full controller plates, not the stiff areas only", g: [6, 12, 18], from: "board-envelopes.md section 2 says 6 to 18", at: "Controller" },
  { id: "copper", part: "Copper in the controller boards", g: [2, 8, 14], from: "160 cm2, four layers of 35 um, 40 % left (A); no copper weight is on file", at: "Controller" },
  { id: "bscrews", part: "Screws and inserts, boards to frame, 68", g: [4, 8, 16], from: "two a socket, 0.12 g each (A)", at: "Controller" },
  { id: "joints", part: "Lap joints and glue between the seven frame pieces", g: [3, 8, 18], from: "about 1.2 m of 6 mm lap (A)", at: "frame" },
  { id: "film", part: "Insulating film inside the shell", g: [0, 7, 11], from: "50 um over about 1,050 cm2; structure.md section 7 names the film, not its size", at: "Shield L3" },
  { id: "glue3", part: "Glue for the palladium cloth, rim bond", g: [2, 5, 10], from: "25 to 50 um (A)", at: "Shield L3" },
  { id: "paint", part: "Outside finish and labels", g: [0, 5, 12], from: "beyond the cover film already counted (A)", at: "Heat spreader" },
  { id: "L5", part: "Layer 5 filter plate at the cable entry", g: [1, 3, 8], from: "the plate only; its chokes are in the head electronics (A)", at: "Head end" },
  { id: "controls", part: "Run control, power and in-use lights", g: [1, 3, 6], from: "no size on file (A)", at: "Head end" },
];
/** Counted twice: node connectors against tail plugs, cable seal against strain relief. */
const TWICE: Line = { id: "twice", part: "Counted twice: tail plugs and node connectors; cable seal and strain relief", g: [-12, -6, 0], from: "comparing lighter.json options B1, E1 and H1 (A)", at: "Head end" };
const NOW = [...LISTED, ...MISSING, TWICE];

// ── 2. heat post: the layer sums of structure.ts section 8, copied ───────────────────────────────────────────────────
const slab = (mm: number, k: number, mm2: number) => (mm / k / mm2) * 1000;
const plate = (d: number) => { const a = d / 2, R = Math.sqrt(1186 / Math.PI), n = 4000; let v = 0; for (let i = 0; i < n; i++) { const x = a + ((i + 0.5) / n) * (R - a), q = (R * R - x * x) / (R * R), t = 1.3 + (-0.9 * (x - a)) / (R - a); v += (q * q * (R - a)) / n / (2 * Math.PI * x * 0.167 * t); } return v; };
/** `foil`: the palladium cloth is replaced under the cap by a bonded, palladium-plated copper foil, 0.05 mm, on 0.05 mm of glue at 1.5 W/mK (A). `guess` multiplies the three uncertain layers. */
function post(d: number, foil: boolean, guess = 1) {
  const L = 22 - 1.4 - 4.93, cap = 15, l3 = foil ? slab(0.05, 1.5, circ(cap)) : slab(0.1, 1, circ(cap));
  const K = slab(0.05, 0.2, 1186) + 0.1 + slab(L - 2, 167, circ(d)) + slab(0.1, 3, Math.PI * d * 4) + 0.1 + slab(0.5, 6, circ(cap)) + guess * l3 + slab(0.2, 20, circ(cap)) + guess * slab(0.3, 3, circ(20)) + slab(1.5, 167, circ(9)) + 0.12 + guess * slab(0.1, 1, circ(20)) + plate(d) + 0.4;
  const g = (circ(d) * L * 2.7 + (circ(cap) + (circ(d + 2) - circ(d)) * 5.4) * 2.7 + (circ(d + 2) - circ(d + 0.1)) * 0.8 * 2.7 + circ(1.2) * 14.8 * 7.85) / 1000 + 0.3;
  return { post: d, foil, KperW: rd(K, 2), target: 4.29, gramsEach: rd(g, 2) };
}
const P13 = post(13, false), P11 = post(11, true), foilG = (NS * circ(20) * 0.05 * 8.96) / 1000;
const posts = [P13, post(12, false), post(11, false), post(12, true), P11, post(10, true)].map((p) => ({ ...p, ifUncertainLayersHalfAsBadAgain: post(p.post, p.foil, 1.5).KperW }));

// ── 3. savings ───────────────────────────────────────────────────────────────────────────────────────────────────────
const a1 = (289 * GROW) / (0.12 * 3.875 + 0.88 * 2.425 + 0.06) / 1000 * 1e4, a2 = (225 * GROW) / (1.74 + 0.381) / 1000 * 1e4; // cm2 behind the two shield lines
const skins = (a1 / 1e4) * 0.88 * (0.5 * 1.55 - 0.5 * 0.1) * 1000, halfMu = (a2 / 1e4) * 0.1 * 8.7 * 1000, films = (a2 / 1e4) * 0.15 * 1.27 * 1000;
const blankNew = (HEX * 0.4 * 1.27 + PER * 15 * 0.4 * 1.27) / 1000 + 1.19, blankOld = (56 + blankSkirt) / 14, driver = (NT * 1061 * 0.3 * 1.9) / 1000;
const phones = 1.12 * (2 * 5.5 + 6 + 19.2 + 8 + 7 + 5 + 5);
interface Change { id: string; set: "a" | "b" | "c"; line: string; what: string; to: (g: R3) => R3 }
const less = (k: number) => (g: R3): R3 => g.map((x) => x - k) as R3;
const CHANGES: Change[] = [
  { id: "fit", set: "a", line: "fit", what: "Fit parts designed to 125 g", to: () => [90, 125, 200] },
  { id: "frame", set: "a", line: "frame", what: "Frame in glass-filled PA12, not PBT", to: (g) => times(g, 1.24 / 1.53) },
  { id: "posts", set: "a", line: "posts", what: "11 mm posts, plated foil at each landing", to: (g) => plus(times(g, P11.gramsEach / P13.gramsEach), foilG) },
  { id: "blanks", set: "a", line: "blanks", what: "Blanks formed from 0.4 mm sheet", to: (g) => times(g, blankNew / blankOld) },
  { id: "plug", set: "a", line: "headend", what: "Cable plug at the clothing clip", to: less(13) },
  { id: "driver", set: "a", line: "tiles", what: "Tile driver boards 0.5 mm, not 0.8", to: less(driver) },
  { id: "mu", set: "b", line: "L2", what: "Mu-metal 0.1 mm, not 0.2", to: less(halfMu) },
  { id: "skins", set: "b", line: "L1", what: "Carbon skins 0.5 mm on 1.5 mm of foam", to: less(skins) },
  { id: "films", set: "b", line: "L2", what: "Plastic round the mu-metal 0.15 mm, not 0.3", to: less(films) },
  { id: "phones", set: "c", line: "cups", what: "Planar in-ear phones, bone elements on short arms", to: () => [phones * 0.7, phones, phones * 1.6] },
  { id: "contacts", set: "c", line: "ctrl", what: "Contacts in the 20 used sockets only", to: less(14 * 1.5) },
];
const apply = (L: Line[], C: Change[]) => L.map((l) => ({ ...l, g: C.filter((c) => c.line === l.id).reduce((g, c) => c.to(g), l.g) }));
const saves = CHANGES.map((c, i) => { const before = apply(NOW, CHANGES.slice(0, i)).find((l) => l.id === c.line)!.g[1], after = apply(NOW, CHANGES.slice(0, i + 1)).find((l) => l.id === c.line)!.g[1]; return { id: c.id, set: c.set, what: c.what, grams: rd(before - after) }; });

// ── 4. builds: mass, balance, neck ───────────────────────────────────────────────────────────────────────────────────
/** The standard 20 of layout34 (sockets 1 to 15, 18, 19, 26 to 28), matched by position as module-shape/weight.ts does. */
const std20 = (() => { const map = JSON.parse(readFileSync(join(HERE, "../layout34/np_socket_map_layout34.draft.json"), "utf8")).sockets as any[], want = new Set([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 18, 19, 26, 27, 28]); return map.filter((q) => want.has(q.id)).map((q) => TODAY.M.reduce((b, m, i) => { const d = len(sub(m.p, [q.xMm, q.yMm, q.zMm] as V3)); return d < b.d ? { d, i } : b; }, { d: 1e9, i: -1 }).i); })();
const PLACES = items(TODAY.s, TODAY.M, { fitted: std20, goggles: true, cups: true, stack: 27 });
const place = (k: string): [number, number] => { const p = PLACES.filter((q) => q.part.startsWith(k === "frame" ? "Socket frame" : k)); if (!p.length) throw new Error(k); const T = sum(p.map((q) => q.g)); return [sum(p.map((q) => q.g * q.at[0])) / T, sum(p.map((q) => q.g * q.at[1])) / T]; };
const at = (l: Line, C: Change[]): [number, number] => (l.id === "cups" && C.some((c) => c.id === "phones") ? [-20, -3] : place(l.at));
interface Build { id: string; name: string; sets: string; goggles: boolean; cups: boolean; without?: string[] }
const BUILDS: Build[] = [
  { id: "now", name: "Present design, everything on", sets: "", goggles: true, cups: true }, { id: "now-", name: "Present design, no goggles or cups", sets: "", goggles: false, cups: false },
  { id: "a", name: "Set (a), everything on", sets: "a", goggles: true, cups: true }, { id: "ac", name: "Set (a), ear cups only", sets: "a", goggles: false, cups: true }, { id: "a-", name: "Set (a), no goggles or cups", sets: "a", goggles: false, cups: false },
  { id: "b", name: "Set (b), everything on", sets: "ab", goggles: true, cups: true }, { id: "bc", name: "Set (b), ear cups only", sets: "ab", goggles: false, cups: true }, { id: "bg", name: "Set (b), goggles only", sets: "ab", goggles: true, cups: false }, { id: "b-", name: "Set (b), no goggles or cups", sets: "ab", goggles: false, cups: false },
  { id: "c", name: "Set (b+), everything on", sets: "abc", goggles: true, cups: true }, { id: "c-", name: "Set (b+), no goggles or phones", sets: "abc", goggles: false, cups: false },
  { id: "x", name: "Set (b+), no mu-metal or coils: NOT advised", sets: "abc", goggles: true, cups: true, without: ["L2", "coils"] },
];
const linesOf = (b: Build) => { const C = CHANGES.filter((c) => b.sets.includes(c.set)); return apply(NOW, C).filter((l) => (b.goggles || l.id !== "goggles") && (b.cups || l.id !== "cups") && !b.without?.includes(l.id)).map((l) => ({ ...l, xz: at(l, C) })); };
const builds = BUILDS.map((b) => { const L = linesOf(b), t = (k: number) => sum(L.map((l) => l.g[k]!)), dn = Math.hypot(...L.map((l) => l.g[1] - l.g[0])), up = Math.hypot(...L.map((l) => l.g[2] - l.g[1])), n = neck(L.map((l): Item => ({ part: l.part, g: l.g[1], at: l.xz })));
  return { id: b.id, name: b.name, low: rd(t(0), -1), likely: [rd(t(1) - dn, -1), rd(t(1) + up, -1)], nominal: rd(t(1), -1), high: rd(t(2), -1), fromEarCanals: n.fromEarCanals, skullJointNm: n.skullJointNm, neckBaseNm: n.neckBaseNm }; });

// ── 5. checks beside the savings ─────────────────────────────────────────────────────────────────────────────────────
const D = (skin: number, core: number) => ((core + 2 * skin) ** 3 - core ** 3) / 12, sheet = (mm: number) => 20 * Math.log10((377 * 1e4 * mm) / 1000 / 2);
const checks = {
  frame: { note: "movement is taken to rise as 1/stiffness, which reproduces structure.json's own PC/ABS case: 0.16 x 9000/2400 = 0.60 against 0.59", PBT: { density: 1.53, MPa: 9000, pushed45N: 0.16, drop200g: 0.26 }, PA12: { density: 1.24, MPaDry: 6800, MPaDamp: 5500, pushed45N: rd((0.16 * 9000) / 5500, 2), drop200g: rd((0.26 * 9000 * 1.24) / 5500 / 1.53, 2), postSpringsLongTerm: rd((0.04 * 9000) / 5500, 2) } },
  shell: { bendingStiffnessPct: rd((100 * D(0.5, 1.5)) / D(0.75, 1)), inPlaneStiffnessPct: rd(100 * (2 / 3)), oneSkinBendingStrengthPct: rd(100 * (0.5 / 0.75) ** 2), sheetReflectionDb: { skins075: rd(sheet(1.5)), skins05: rd(sheet(1)), carbonConductivitySperM: 1e4, note: "bare sheet, no seams or openings; thin-sheet formula" } },
  muMetal: { gramsAt02: rd((a2 / 1e4) * 1740), gramsPlastic: rd((a2 / 1e4) * 381), lossIfThicknessGovernsDb: rd(20 * Math.log10(2), 1) },
  posts,
};
const dir = join(HERE, "../../../protocols/predefined"), files = readdirSync(dir).filter((f) => f.endsWith(".npps") && !/^(00-|composite)/.test(f)), has = (f: string, k: string) => new RegExp(`^    ${k} \\{`, "m").test(readFileSync(join(dir, f), "utf8")), vis = files.filter((f) => has(f, "visual_stimulation")), aud = files.filter((f) => has(f, "audio_entrainment"));
const protocols = { counted: files.length, useGoggles: vis, useSound: aud.length, useBoth: vis.filter((f) => aud.includes(f)) };

// ── 6. drawings ──────────────────────────────────────────────────────────────────────────────────────────────────────
const INK = "#191919", GREY = "#666666", TONE = { a: "#00b894", b: "#f47230", c: "#6a4ce2" }, open = (w: number, h: number, title: string, note: string) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="${INK}"><rect width="${w}" height="${h}" fill="#ffffff"/><text x="24" y="32" font-size="18" font-weight="bold">${title}</text><text x="24" y="52" fill="${GREY}">${note}</text>`;
const text = (x: number, y: number, s: string, a = "") => `<text x="${rd(x, 1)}" y="${rd(y, 1)}" ${a}>${s.replace(/&/g, "&amp;")}</text>`, end = 'text-anchor="end"', mid = 'text-anchor="middle"', grey = `fill="${GREY}"`;
function steps() {
  const W = 940, X = (g: number) => 380 + (g - 1600) * 0.8, rows: { label: string; from: number; to: number; col: string; v: string; bold?: boolean }[] = [], tot = (s: string) => builds.find((b) => b.id === s)!.nominal; let g = sum(NOW.map((l) => l.g[1]));
  const total = (label: string, v: number) => rows.push({ label, from: 1600, to: v, col: "#257de0", v: `${rd(v / 1000, 2).toFixed(2)} kg`, bold: true }); total("Present design", tot("now"));
  for (const s of ["a", "b", "c"] as const) { for (const c of saves.filter((q) => q.set === s)) { rows.push({ label: c.what, from: g - c.grams, to: g, col: TONE[s], v: `−${c.grams} g` }); g -= c.grams; } total({ a: "Set (a): no loss of function", b: "Set (b): the principal decides", c: "Set (b+): sound and sockets cut too" }[s], tot(s)); }
  const y0 = 92, H = y0 + rows.length * 27 + 40, o = [open(W, H, "Where the grams can come from", "Everything on, 20 tiles, 16 mm sockets. Nominal, calculated, nothing weighed. The scale starts at 1.6 kg.")];
  for (const v of [1600, 1700, 1800, 1900, 2000, 2100, 2200]) o.push(`<path d="M${X(v)} ${y0 - 8}V${H - 36}" stroke="${v === 1700 || v === 2000 ? GREY : "#e7e7e7"}" ${v === 1700 || v === 2000 ? 'stroke-dasharray="5 4"' : ""}/>`, text(X(v), y0 - 14, v === 1700 ? "target 1.7" : v === 2000 ? "ceiling 2.0" : (v / 1000).toFixed(1), `${mid} ${grey}`));
  rows.forEach((r, i) => { const y = y0 + i * 27; o.push(text(368, y + 14, r.label, `${end} ${r.bold ? 'font-weight="bold"' : ""}`), `<rect x="${rd(X(r.from), 1)}" y="${y}" width="${rd(X(r.to) - X(r.from), 1)}" height="19" rx="3" fill="${r.col}"/>`, text(X(r.to) + 7, y + 14, r.v, `stroke="#ffffff" stroke-width="4" paint-order="stroke" ${r.bold ? 'font-weight="bold"' : ""}`)); });
  return o.join("\n") + "\n</svg>\n";
}
function ranges() {
  const W = 1080, X = (g: number) => 370 + (g - 1200) * 0.3, y0 = 104, H = y0 + builds.length * 32 + 30, o = [open(W, H, "Mass on the head, and what the neck holds", "Dot: nominal. Thick bar: likely range. Thin line: every part at its low or high. Right: turning force at the skull joint, helmet only, N·m. Calculated.")];
  for (const v of [1200, 1400, 1700, 2000, 2300, 2600, 2900]) o.push(`<path d="M${X(v)} ${y0 - 14}V${H - 24}" stroke="${v === 1700 || v === 2000 ? GREY : "#e7e7e7"}" ${v === 1700 || v === 2000 ? 'stroke-dasharray="5 4"' : ""}/>`, text(X(v), y0 - 20, v === 1700 ? "target 1.7" : v === 2000 ? "ceiling 2.0" : `${v / 1000} kg`, `${mid} ${grey}`));
  ["upright", "20°", "40°"].forEach((s, k) => o.push(text(940 + k * 58, y0 - 20, s, `${end} ${grey}`)));
  builds.forEach((b, i) => { const y = y0 + i * 32 + 6, col = b.id.startsWith("now") ? "#257de0" : b.id[0] === "a" ? TONE.a : b.id[0] === "b" ? TONE.b : b.id[0] === "c" ? TONE.c : GREY, hi = Math.min(b.high, 2900); o.push(text(350, y + 5, b.name, end), `<path d="M${X(b.low)} ${y}H${X(hi)}" stroke="${col}" stroke-width="1.5"/>`, `<path d="M${X(b.likely[0]!)} ${y}H${X(b.likely[1]!)}" stroke="${col}" stroke-width="8" stroke-opacity="0.45"/>`, `<circle cx="${rd(X(b.nominal), 1)}" cy="${y}" r="6" fill="${col}" stroke="#ffffff" stroke-width="2"/>`, text(X(b.nominal), y - 9, (b.nominal / 1000).toFixed(2), `stroke="#ffffff" stroke-width="3" paint-order="stroke" ${mid} font-size="12"`)); b.skullJointNm.forEach((m, k) => o.push(text(940 + k * 58, y + 5, m.toFixed(2), end))); });
  o.push(text(24, H - 8, "Thin lines are cut at 2.9 kg where they run further.", `font-size="12" ${grey}`));
  return o.join("\n") + "\n</svg>\n";
}

const show = (L: Line[]) => L.map((l) => ({ part: l.part, low: rd(l.g[0]), nominal: rd(l.g[1]), high: rd(l.g[2]), from: l.from }));
const json = { _generator: "hardware/design/lighter-2/lighter-2.ts", _status: "Calculated, not weighed. Working file, not a controlled document.", copiedOn: "2026-12-29", listed: show(LISTED), listedTotal: rd(sum(LISTED.map((l) => l.g[1]))), missing: show(MISSING), missingTotal: rd(sum(MISSING.map((l) => l.g[1]))), countedTwice: show([TWICE]), saves, builds, checks, protocols };
const out: Record<string, string> = { "lighter-2.json": JSON.stringify(json, null, 1) + "\n", "steps.svg": steps(), "builds.svg": ranges() };
let bad = 0; for (const [f, t] of Object.entries(out)) { const p = Bun.file(join(HERE, f)); if (process.argv.includes("--check")) { const same = (await p.exists()) && (await p.text()) === t; console.log(f, same ? "reproduced" : "DIFFERS"); if (!same) bad = 1; } else await Bun.write(p, t); }
if (process.argv.includes("--check")) process.exit(bad);
console.log(json.listedTotal, json.missingTotal); console.table(saves); for (const b of builds) console.log(b.name.padEnd(46), b.nominal, JSON.stringify(b.likely), b.low, b.high, JSON.stringify(b.fromEarCanals), b.skullJointNm.join(" "), "|", b.neckBaseNm.join(" ")); console.log(JSON.stringify(checks, null, 1)); console.log(protocols, { a1, a2, phones, blankNew, blankOld });
