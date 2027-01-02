/**
 * Driver board of the six-slice module: part lists of the drive options, first placement on the 0.5 mm board, first routing plan. CALCULATED, nothing built.
 * No command of its own: tile-slices.ts writes and checks the files. Seen from the head, x to the right, y up, contacts behind the top catch, as the light board.
 * Body sizes: package drawings read as search extracts or general package sizes; heights and densities are judgement (J).
 */
import { must, rd, sum, type P2 } from "./calc";

// ── 1. parts ─────────────────────────────────────────────────────────────────────────────────────────────────────────
type Kind = [w: number, h: number, tall: number, density: number]; // mm, body with its leads or solder lands; g/mm³ (J)
const K: Record<string, Kind> = {
  mcu24: [4, 4, 0.9, 0.0025], quad2: [2, 2, 0.4, 0.0025], sot23: [2.9, 2.4, 1.1, 0.0025], wson2: [2, 2, 0.8, 0.0025], comp4: [3, 3, 0.8, 0.0025], latch: [3, 2.5, 0.8, 0.0025], gate: [1.45, 1, 0.5, 0.0025], mux: [2.6, 1.8, 0.55, 0.0025],
  dualN: [2, 2, 0.8, 0.003], smallN: [1.1, 1, 0.5, 0.0025], r0603: [2.2, 0.9, 0.5, 0.002], c1210: [3.2, 2.5, 2.5, 0.0055], c0402: [1.5, 0.7, 0.55, 0.0019], coil: [4, 4, 2.1, 0.194 / 33.6], bridge: [9, 9, 1.0, 0.0025],
};
type Line = [string, keyof typeof K, number];
const CORE: Line[] = [["Module processor", "mcu24", 1], ["Fixed reference", "sot23", 1], ["Averaging limiter, one a colour", "wson2", 2], ["24 V capacitor", "c1210", 2]];
const LIST: Record<string, { what: string; lines: Line[]; small: number }> = {
  today: { what: "Today, no slices", lines: [...CORE, ["Amplifier, four in one", "quad2", 2], ["Regulator transistors, two in one", "dualN", 3], ["Channel switch", "smallN", 2], ["Sense resistor", "r0603", 6]], small: 26 },
  pairs: { what: "Six slices in pairs, proposed", lines: [...CORE, ["Amplifier, four in one", "quad2", 2], ["Over-current trip, four in one", "comp4", 2], ["Regulator transistors, two in one", "dualN", 6], ["Feed switch, P-type", "sot23", 9], ["Gate hold-off and level shift, two in one", "smallN", 13], ["Slice latch", "latch", 1], ["Logic gate", "gate", 8], ["Read-back selector", "mux", 2], ["Sense resistor", "r0603", 6]], small: 74 },
  three: { what: "Three slices of 120°", lines: [...CORE, ["Amplifier, four in one", "quad2", 2], ["Over-current trip, four in one", "comp4", 2], ["Regulator transistors, two in one", "dualN", 3], ["Feed switch, P-type", "sot23", 3], ["Gate hold-off and level shift, two in one", "smallN", 6], ["Slice latch", "latch", 1], ["Logic gate", "gate", 2], ["Read-back selector", "mux", 1], ["Sense resistor", "r0603", 6]], small: 46 },
  buck: { what: "Six slices with a converter", lines: [...CORE, ["Converter", "quad2", 1], ["Coil", "coil", 1], ["Low-rail capacitor", "c1210", 2], ["Amplifier, four in one", "quad2", 3], ["Over-current trip, four in one", "comp4", 3], ["Regulator transistors, two in one", "dualN", 6], ["Feed switch, P-type", "sot23", 6], ["Gate hold-off and level shift, two in one", "smallN", 10], ["Slice latch", "latch", 1], ["Logic gate", "gate", 2], ["Read-back selector", "mux", 3], ["Sense resistor", "r0603", 12]], small: 84 },
  direct: { what: "Six slices straight on 24 V", lines: [...CORE, ["Amplifier, four in one", "quad2", 3], ["Over-current trip, four in one", "comp4", 3], ["Regulator transistors, two in one", "dualN", 6], ["Feed switch, P-type", "sot23", 6], ["Gate hold-off and level shift, two in one", "smallN", 10], ["Slice latch", "latch", 1], ["Logic gate", "gate", 2], ["Read-back selector", "mux", 3], ["Sense resistor", "r0603", 12]], small: 78 },
  bypass: { what: "All slices in series, bypass switches", lines: [...CORE, ["Bypass chip, 12 switches", "bridge", 3], ["Amplifier, four in one", "quad2", 2], ["Over-current trip, four in one", "comp4", 2], ["Regulator transistors, two in one", "dualN", 3], ["Feed switch, P-type", "sot23", 1], ["Slice latch", "latch", 1], ["Sense resistor", "r0603", 6]], small: 60 },
};
const LEDS: Record<string, [number, number]> = { today: [28, 24], pairs: [21, 36], three: [21, 36], buck: [24, 36], direct: [24, 36], bypass: [24, 24] }, LED_G = 3.45 * 3.45 * 1.0 * 0.0035; // ceramic base about 1 mm thick over its whole height, dome counted as air (J)
const grams = (id: string) => { const l = LIST[id]!; return sum([...l.lines, ["", "c0402", l.small] as Line].map(([, k, n]) => n * K[k]![0] * K[k]![1] * K[k]![2] * K[k]![3])) * 1.1; }; // 10 % solder (J)
export const options = Object.entries(LIST).map(([id, l]) => { const area = sum([...l.lines, ["", "c0402", l.small] as Line].map(([, k, n]) => n * K[k]![0] * K[k]![1])), n = sum(l.lines.map((q) => q[2])) + l.small, leds = LEDS[id]!, g = grams(id) + (leds[0] + leds[1]) * LED_G; return { id, what: l.what, parts: n, bodiesMm2: rd(area, 0), boardNeededMm2: rd(area / 0.6, 0), partsAndLedsG: rd(g), moreThanTodayG: rd(g - grams("today") - 52 * LED_G), moreForTwentyG: rd(20 * (g - grams("today") - 52 * LED_G), 0), moreForThirtyFourG: rd(34 * (g - grams("today") - 52 * LED_G), 0), nirLeds: leds[0], redLeds: leds[1] }; });
export const boardMass = { squareMm: 0, fr4At0p5G: 0, copperFourLayersG: 0 };

// ── 2. the room on the board ─────────────────────────────────────────────────────────────────────────────────────────
/** 35 mm hexagon, 14 mm hole for the 13 mm post, cut to 17.3 at the two catches over 14.9 mm, to 19.5 at the key corner, contact field 20 × 9.5 mm, three bosses in the wall. Sizes: ../interfaces/board-envelopes.md section 4. */
export const B = { flat: 17.5, hole: 7, catchY: 17.3, catchHalf: 7.45, keyX: 19.5, edge: 0.4, contact: { x: 10, y0: 7.75, y1: 17.25 }, boss: [[-17.6, 0], [8.8, -15.24], [-8.8, -15.24]] as P2[], bossR: 1.5 };
const inBoard = (p: P2, m = 0) => [30, 90, 150].every((d) => Math.abs(p[0] * Math.cos((d * Math.PI) / 180) + p[1] * Math.sin((d * Math.PI) / 180)) <= B.flat - m) && Math.hypot(...p) >= B.hole + m && !(Math.abs(p[0]) < B.catchHalf + m && Math.abs(p[1]) > B.catchY - m) && p[0] <= B.keyX - m;
const inContact = (p: P2, m = 0) => Math.abs(p[0]) < B.contact.x + m && p[1] > B.contact.y0 - m && p[1] < B.contact.y1 + m;
const free = (p: P2) => inBoard(p, B.edge) && !inContact(p, 0.2) && B.boss.every((b) => Math.hypot(p[0] - b[0], p[1] - b[1]) > B.bossR + 0.2);
let cells = 0, whole = 0; for (let x = -21; x < 21; x += 0.1) for (let y = -18; y < 18; y += 0.1) { if (inBoard([x, y])) whole++; if (free([x, y])) cells++; }
export const room = { boardMm2: rd(whole / 100, 0), usableMm2: rd(cells / 100, 0) };
boardMass.squareMm = room.boardMm2; boardMass.fr4At0p5G = rd(room.boardMm2 * 0.5 * 0.00185); boardMass.copperFourLayersG = rd(room.boardMm2 * 4 * 0.018 * 0.5 * 0.00896); // 18 µm, half left (J)

// ── 3. nets and placement ────────────────────────────────────────────────────────────────────────────────────────────
export interface Part { ref: string; kind: string; label: string; group: string; w: number; h: number; at: P2; nets: string[]; x: number; y: number }
const parts: Part[] = [], add = (ref: string, kind: keyof typeof K, label: string, group: string, at: P2, nets: string[], w = K[kind]![0], h = K[kind]![1]) => parts.push({ ref, kind, label, group, w, h, at, nets, x: 0, y: 0 });
/** The three power groups sit round the board; the logic and the quiet parts sit beside the contacts. */
const polar = (r: number, d: number): P2 => [r * Math.cos((d * Math.PI) / 180), r * Math.sin((d * Math.PI) / 180)], POWER = [200, 262, 325];
[0, 1, 2].forEach((p) => {
  const c = POWER[p]!, g = `pair ${p + 1}`; add(`Q${p}A`, "sot23", "P1", g, polar(12.5, c + 20), [`va${p}`, `gp${p}`]);
  (["n", "r"] as const).forEach((k, i) => { const s = `${k}${p}`, d = c + (i ? 9 : -9); add(`QT${s}`, "dualN", i ? "T red" : "T NIR", g, polar(9.6, d), [`m${s}`, `b${s}`, `s${s}`, `ga${s}`, `gb${s}`]); add(`Q2${s}`, "sot23", "P2", g, polar(13.5, c + (i ? 2 : -16)), [`m${s}`, `gm${p}`]); add(`RS${s}`, "r0603", "Rs", g, polar(12, d), [`s${s}`]);
    add(`QH${s}`, "smallN", "", g, polar(12, d + 4), [`ga${s}`, `gb${s}`, `na${p}`, `nb${p}`]); add(`R1${s}`, "c0402", "", g, polar(12, d), [`o${s}`, `ga${s}`]); add(`R2${s}`, "c0402", "", g, polar(12, d), [`o${s}`, `gb${s}`]); add(`R3${s}`, "c0402", "", g, polar(12, d), [`ga${s}`]); add(`R4${s}`, "c0402", "", g, polar(12, d), [`gb${s}`]); add(`C1${s}`, "c0402", "", g, polar(12, d), [`o${s}`, `s${s}`]);
    add(`R5${s}`, "c0402", "", g, polar(14, d), [`m${s}`, `vm${s}`]); add(`R6${s}`, "c0402", "", g, polar(14, d), [`vm${s}`]); add(`R7${s}`, "c0402", "", g, polar(14, d), [`b${s}`, `vb${s}`]); add(`R8${s}`, "c0402", "", g, polar(14, d), [`vb${s}`]); });
  add(`QL${p}`, "smallN", "", g, polar(14, c + 12), [`gp${p}`, `gm${p}`, `a${p}`, `np${p}`]); for (const [r, n] of [["R9", `gp${p}`], ["R10", `gm${p}`], ["R11", `gp${p}`], ["R12", `gm${p}`]] as const) add(`${r}_${p}`, "c0402", "", g, polar(14, c + 12), [n]);
  add(`UG${p}`, "gate", "", "logic", polar(12, 25), [`a${p}`, `b${p}`, `na${p}`]); add(`UH${p}`, "gate", "", "logic", polar(12, 25), [`a${p}`, `b${p}`, `np${p}`]); add(`QN${p}`, "smallN", "", "logic", polar(12, 20), [`b${p}`, `nb${p}`]);
});
add("U1", "mcu24", "Processor", "logic", [14, 5], ["sda", "scl", "sync", "alert", "pwmn", "pwmr", "setn", "setr", "dat", "clk", "v24ok", "sel0", "sel1", "sel2", "adc0", "adc1", "trip"]);
add("U6", "latch", "Latch", "logic", [12, 0], ["dat", "ck2", "clr", "a0", "a1", "a2", "b0", "b1", "b2"]); add("UL", "gate", "", "logic", [12, 1], ["clk", "v24ok", "ck2"]); add("UE", "gate", "", "logic", [12, 1], ["v24ok", "clr"]);
add("U2", "quad2", "Amp", "analog", [0, -10], ["on0", "on1", "on2", "sn0", "sn1", "sn2", "refn"]); add("U3", "quad2", "Amp", "analog", [3, -10], ["or0", "or1", "or2", "sr0", "sr1", "sr2", "refr"]);
add("U7", "comp4", "Trip", "analog", [-4, -14], ["sn0", "sn1", "sn2", "vtrip", "trip"]); add("U8", "comp4", "Trip", "analog", [4, -14], ["sr0", "sr1", "sr2", "vtrip", "trip"]);
add("U9", "mux", "Select", "analog", [10, -8], ["vmn0", "vmn1", "vmn2", "vbn0", "vbn1", "vbn2", "sel0", "sel1", "sel2", "adc0"]); add("U10", "mux", "Select", "analog", [12, -6], ["vmr0", "vmr1", "vmr2", "vbr0", "vbr1", "vbr2", "sel0", "sel1", "sel2", "adc1"]);
add("U5", "sot23", "Ref", "analog", [14, -4], ["vtrip", "vref"]); add("U4N", "wson2", "Avg", "analog", [15, -2], ["pwmn", "setn", "refn", "vref"]); add("U4R", "wson2", "Avg", "analog", [15, -4], ["pwmr", "setr", "refr", "vref"]);
add("QC", "smallN", "", "analog", [10, -4], ["refn", "refr", "trip"]);
add("C1", "c1210", "24 V", "power", [-13, 9], []); add("C2", "c1210", "24 V", "power", [-15, 5], []); add("J1", "c0402", "Flex to light board, 26 ways", "flex", [-13.9, -6.5], ["va0", "va1", "va2", ...["n", "r"].flatMap((k) => [0, 1, 2].flatMap((p) => [`m${k}${p}`, `b${k}${p}`])), "pd1", "pd2", "ntc", "cut", "test"], 2.6, 13.2);
for (let i = 0; i < 8; i++) add(`CD${i}`, "c0402", "", "logic", i < 4 ? [11, 3] : [10, -10], i === 0 ? ["v24ok"] : i === 1 ? ["clr"] : i === 2 ? ["refn"] : i === 3 ? ["refr"] : []);
const PADS: P2[] = [9.96, 12.5, 15.04].flatMap((y, r) => Array.from({ length: r < 2 ? 7 : 6 }, (_, i) => [(i - (r < 2 ? 3 : 2.5)) * 2.54, y] as P2)); // 7 + 7 + 6 at 2.54 mm; which contact sits on which pad is assumed to run in number order from the middle (J)
const CONTACT: [string, number, number][] = ([["sda", 9], ["scl", 10], ["sync", 11], ["alert", 12], ["pd1", 13], ["pd2", 14], ["ntc", 15]] as [string, number][]).map(([n, k]) => [n, ...PADS[k - 1]!]);
const flexTilt = 210; // the tongue lies along the flat at lower left

const GAP = 0.25, boxes: { x: number; y: number; w: number; h: number; tilt: number }[] = [];
const corners = (x: number, y: number, w: number, h: number): P2[] => { const v: P2[] = []; const nx = Math.max(1, Math.ceil(w / 0.8)), ny = Math.max(1, Math.ceil(h / 0.8)); for (let i = 0; i <= nx; i++) for (let j = 0; j <= ny; j++) v.push([x - w / 2 + (w * i) / nx, y - h / 2 + (h * j) / ny]); return v; };
/** The flex pads are a box turned by 30°, tested point by point. */
const J = parts.find((p) => p.ref === "J1")!, jc = polar(B.flat - B.edge - J.w / 2 - 0.1, flexTilt), inFlex = (p: P2, m: number) => { const a = (-flexTilt * Math.PI) / 180, dx = p[0] - jc[0], dy = p[1] - jc[1], u = dx * Math.cos(a) - dy * Math.sin(a), v = dx * Math.sin(a) + dy * Math.cos(a); return Math.abs(u) < J.w / 2 + m && Math.abs(v) < J.h / 2 + m; };
J.x = jc[0]; J.y = jc[1];
export const flexPads = Array.from({ length: 26 }, (_, i) => { const v = (i - 12.5) * 0.5, a = (flexTilt * Math.PI) / 180; return [jc[0] - v * Math.sin(a), jc[1] + v * Math.cos(a)] as P2; });
/** Greedy: large parts first, each at the free place nearest its target; later passes pull each part towards the parts it is wired to. */
function place() {
  const rest = parts.filter((p) => p !== J); let target = new Map(rest.map((p) => [p.ref, p.at]));
  for (let pass = 0; pass < 3; pass++) { boxes.length = 0; const order = [...rest].sort((a, b) => b.w * b.h - a.w * a.h || (a.ref < b.ref ? -1 : 1));
    for (const p of order) { const t = target.get(p.ref)!; let best = { d: 1e9, x: 0, y: 0, w: p.w, h: p.h }; const W = [Math.max(p.w, p.h), Math.min(p.w, p.h)]; for (const [w, h] of [[W[0]!, W[1]!], [W[1]!, W[0]!]]) for (let x = -20; x <= 20; x += 0.25) for (let y = -17.5; y <= 17.5; y += 0.25) { const d = Math.hypot(x - t[0], y - t[1]); if (d >= best.d - 1e-9 || !free([x, y])) continue; if (boxes.some((b) => Math.abs(b.x - x) < (b.w + w!) / 2 + GAP - 1e-9 && Math.abs(b.y - y) < (b.h + h!) / 2 + GAP - 1e-9)) continue; if (!corners(x, y, w!, h!).every((q) => free(q) && !inFlex(q, 0.3))) continue; best = { d, x, y, w: w!, h: h! }; }
      must(best.d < 1e8, `no room for ${p.ref}`); p.x = best.x; p.y = best.y; p.w = best.w; p.h = best.h; boxes.push({ ...best, tilt: 0 }); }
    const on = new Map<string, P2[]>(); for (const q of parts) for (const n of q.nets) on.set(n, [...(on.get(n) ?? []), [q.x, q.y]]); CONTACT.forEach(([n, x, y]) => on.set(n, [...(on.get(n) ?? []), [x, y]]));
    if (pass < 2) target = new Map(rest.map((p) => { const v = p.nets.flatMap((n) => { const a = on.get(n)!; return a.length > 6 ? [] : a.filter((q) => q[0] !== p.x || q[1] !== p.y); }); const o = target.get(p.ref)!; return [p.ref, v.length ? ([(o[0] + sum(v.map((q) => q[0])) / v.length) / 2, (o[1] + sum(v.map((q) => q[1])) / v.length) / 2] as P2) : o]; })); }
}
place();
for (const a of parts) for (const b of parts) if (a.ref < b.ref && a !== J && b !== J) must(Math.abs(a.x - b.x) >= (a.w + b.w) / 2 + GAP - 0.01 || Math.abs(a.y - b.y) >= (a.h + b.h) / 2 + GAP - 0.01, `${a.ref} and ${b.ref} stand clear`);

// ── 4. first routing plan: each net goes through 1 mm squares; how full is each square's side? ────────────────────────────────
const TRACK = 0.1, SPACE = 0.1, LAYERS = 2, USE = 0.5; // 0.1 mm lines and gaps, two signal layers, half kept for vias and parts (J)
export const perMm = LAYERS * USE / (TRACK + SPACE);
export const routes: { net: string; path: P2[] }[] = [];
export const routing = (() => {
  const load = new Map<string, number>(), nets = new Map<string, P2[]>(); let j = 0; for (const p of parts) for (const n of p.nets) nets.set(n, [...(nets.get(n) ?? []), p === J ? flexPads[j++]! : [p.x, p.y]]); CONTACT.forEach(([n, x, y]) => nets.set(n, [...(nets.get(n) ?? []), [x, y]]));
  const id = (x: number, y: number) => x * 100 + y, ok = (x: number, y: number) => inBoard([x + 0.0, y + 0.0], 0.3), snap = (p: P2): [number, number] => { let b: [number, number] = [0, 0], d = 99; for (let x = -20; x <= 20; x++) for (let y = -17; y <= 17; y++) if (ok(x, y) && Math.hypot(x - p[0], y - p[1]) < d) { d = Math.hypot(x - p[0], y - p[1]); b = [x, y]; } return b; };
  const key = (a: number, b: number) => (a < b ? `${a}:${b}` : `${b}:${a}`); let total = 0, lost = 0;
  const go = (from: [number, number][], to: [number, number]) => { const dist = new Map<number, number>(), prev = new Map<number, [number, number]>(), open: [number, number, number][] = from.map((q) => { dist.set(id(...q), 0); return [0, q[0], q[1]]; }); while (open.length) { let k = 0; for (let i = 1; i < open.length; i++) if (open[i]![0] < open[k]![0]) k = i; const [d, x, y] = open.splice(k, 1)[0]!; if (x === to[0] && y === to[1]) { const path: [number, number][] = [[x, y]]; let c = prev.get(id(x, y)); while (c) { path.push(c); c = prev.get(id(...c)); } return path; } if (d > dist.get(id(x, y))!) continue; for (const [u, v] of [[1, 0], [-1, 0], [0, 1], [0, -1]] as const) { const a = x + u, b = y + v; if (!ok(a, b)) continue; const f = (load.get(key(id(x, y), id(a, b))) ?? 0) / perMm, nd = d + 1 + 6 * f * f * f; if (nd < (dist.get(id(a, b)) ?? 1e9) - 1e-9) { dist.set(id(a, b), nd); prev.set(id(a, b), [x, y]); open.push([nd, a, b]); } } } return null; };
  const list = [...nets].filter(([, v]) => v.length > 1).sort((a, b) => a[1].length - b[1].length || (a[0] < b[0] ? -1 : 1));
  for (const [net, v] of list) { const pin = v.map(snap), tree = [pin[0]!], left = pin.slice(1); while (left.length) { left.sort((a, b) => Math.min(...tree.map((t) => Math.abs(t[0] - a[0]) + Math.abs(t[1] - a[1]))) - Math.min(...tree.map((t) => Math.abs(t[0] - b[0]) + Math.abs(t[1] - b[1])))); const q = left.shift()!, path = go(tree, q); if (!path) { lost++; continue; } for (let i = 1; i < path.length; i++) { const k = key(id(...path[i - 1]!), id(...path[i]!)); load.set(k, (load.get(k) ?? 0) + 1); total++; } tree.push(...path); if (path.length > 1) routes.push({ net, path: path.map((p) => [p[0], p[1]]) }); } }
  const top = Math.max(...load.values()); return { signalNets: list.length, planesAndPours: ["24 V", "power ground", "logic ground", "3.3 V", "analog ground"], linesPerMmAllowed: perMm, busiestMmHasLines: top, squaresOverHalfFull: [...load.values()].filter((x) => x > perMm / 2).length, squaresOverFull: [...load.values()].filter((x) => x > perMm).length, wireMm: total, notReached: lost };
})();
must(routing.notReached === 0, "every net reaches its parts");
must(parts.length - 1 === options.find((o) => o.id === "pairs")!.parts, "the placed parts are the listed parts");
export { parts, J, PADS, flexTilt, inBoard, K };
export const placed = { parts: parts.length - 1, bodiesMm2: rd(sum(parts.filter((p) => p !== J).map((p) => p.w * p.h)), 0), flexPadsMm2: rd(J.w * J.h, 0), usableMm2: room.usableMm2, tallestMm: 2.5, roomForHeightMm: 2.7 };
