/**
 * Lighter head parts: goggles, ear cups, tiles, coils, EEG set, controller boards, head electronics. CALCULATED from assumed geometry; nothing is weighed.
 *   bun hardware/design/checks/lighter/lighter.ts            write lighter.json and lighter.svg
 *   bun hardware/design/checks/lighter/lighter.ts --check    write nothing; exit 1 if either file differs
 * Units g, mm. Shell frame: +x forward, +z up, origin midway between the ear canals.
 */
import { join } from "path";
import { edgeZ, headOf, LARGE } from "../../cad/large/shape";

const HERE = import.meta.dir, FILE = join(HERE, "lighter.json"), SVG = join(HERE, "lighter.svg");
const rd = (x: number, n = 0) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0);
type R3 = [low: number, nominal: number, high: number];
/** Where a figure comes from: doc = a repository document; geo = geometry times density; ext = search extract of a real part; read = maker's page opened; asm = assumed. */
type Src = "doc" | "geo" | "ext" | "read" | "asm";
const BAND: Record<Src, [number, number]> = { doc: [0.9, 1.2], read: [0.95, 1.05], geo: [0.8, 1.35], ext: [0.8, 1.35], asm: [0.6, 1.7] };
interface Line { item: string; g: number; src: Src; note?: string }
interface Build { id: string; name: string; lines: Line[]; growth: boolean; at: [number, number] }
const RHO = { pc: 1.2, pcabs: 1.18, pa12gf: 1.24, si: 1.1, foam: 0.12, al: 2.7, steel: 7.85, ndfeb: 7.5, board: 1.9, cfrp: 1.55, ptfe: 2.15, win: 1.03 };
const v = (mm2: number, mm: number, rho: number) => (mm2 * mm * rho) / 1000, disc = (d: number) => (Math.PI * d * d) / 4;
const L = (item: string, g: number, src: Src, note?: string): Line => ({ item, g, src, note });
/** Parts without a drawing always gain weight later: 0, 12 and 30 % is added to the sum of the lines. */
const GROW: R3 = [0, 0.12, 0.3];
function mass(b: Build): R3 { const s = [0, 1, 2].map((k) => sum(b.lines.map((l) => l.g * (k === 0 ? BAND[l.src][0] : k === 2 ? BAND[l.src][1] : 1)))); return s.map((x, k) => x * (1 + (b.growth ? GROW[k]! : 0))) as R3; }

// ── goggles ──────────────────────────────────────────────────────────────────────────────────────────────────────────
// Lens 60 x 46 mm oval, 2,170 mm2, rim 168 mm round. Rail 38 mm, slot 2.5/4.0/3.0, magnets 5 x 2 with 1 mm of wall: NP-TOOL-LENS-001.
const LENS = 2170, RIM = 168, magnet = v(disc(5), 2, RHO.ndfeb);
const goggles = (o: { lens: number; rim: number; seal: number; mount: "arms" | "temples" | "strap"; hinge: number; shade?: boolean }): Line[] => [
  L("Two lenses, polycarbonate", 2 * v(LENS, o.lens, RHO.pc), "geo", `${o.lens} mm; only a floor of 0.38 mm is on file`),
  L("Light film: 108 micro-LEDs a lens, flex, diffuser", 2 * 1.4, "geo", "0.35 kg/m2 of flex and parts"),
  L("Two rims, PA12 with 30 % glass", 2 * ((RIM * o.rim * RHO.pa12gf) / 1000 + 6 * v(56 - o.rim, 7, RHO.pa12gf) * 0.6), "geo", `${o.rim} mm2 between magnet pockets; full 1 mm walls at each pocket`),
  L("Shade rail and lens catch", 2.5, "geo"), L("Twelve magnets, 5 x 2 mm N42", 12 * magnet, "doc", "NP-TOOL-LENS-001"), L("Bridge", 4, "asm"), L("Light seal", o.seal, "geo", o.seal > 5 ? "solid silicone skirt" : "closed-cell foam, replaceable"),
  L("Two boards, sensors, seat magnet", 3, "geo", "45 x 9 mm each"), L("Cable and plug", o.mount === "arms" && o.hinge > 5 ? 11 : 7, "asm"),
  ...(o.mount === "arms" ? [L("Two arms", 2 * (o.hinge > 5 ? 8 : 5), "geo", "110 mm hollow section"), L("Hinges and joints to the shell edge", o.hinge, "asm")] : o.mount === "temples" ? [L("Two spectacle temples and hinges", 13, "asm"), L("Nose pads", 1.5, "asm")] : [L("Head strap and buckles", 16, "asm"), L("Nose pads", 1.5, "asm")]),
  ...(o.shade ? [L("Opaque shade, fitted", 2 * v(LENS, 1.2, RHO.pcabs) + 12 * magnet * 0.5 + 2, "geo")] : []),
];

// ── ear cups, both sides ─────────────────────────────────────────────────────────────────────────────────────────────
/** One side of a planar motor: 3 mm wide bar magnets over a 40 mm face, and a half-open steel plate. */
const motor = (thick: number, plate: number) => 7 * v(32 * 3, thick, RHO.ndfeb) + 0.5 * v(disc(48), plate, RHO.steel);
const cups = (o: { driver: "two-sided" | "one-sided" | "moving-coil" | "none"; wall: number; arm: "steel" | "carbon"; bone: number; boneG: number; cable: number; bayonet: number }): Line[] => {
  const cup = o.driver !== "none", d = o.driver === "two-sided" ? 2 * motor(1.5, 1) + 4 : o.driver === "one-sided" ? motor(1.5, 1) + 4 : 7;
  return [...(cup ? [L(`Two ${o.driver} drivers, 40 mm working face`, 2 * d, "geo", "no maker's part or mass on file"), L("Two cup shells, 56 mm", 2 * v(disc(56) + Math.PI * 56 * 18, o.wall, RHO.pcabs), "geo", `${o.wall} mm wall`), L("Two foam pads with skin", 6, "geo"), L("Two mesh frames, microphones", 5, "geo"), L("Two aluminium bayonets", 2 * o.bayonet, "geo", "REQ-AUDIO-06 keeps them aluminium")] : [L("Two shells and pads for the bone elements", 8, "asm")]),
    L(`${o.bone === 2 ? "Two bone elements" : "One bone element"}`, o.bone * o.boneG, "ext", "9 to 9.6 g for small ones, 20 g for the B-81"), L("Silicone isolators and springs", o.bone * 3.5, "asm"),
    L("Two arms, sliders, pivots", 2 * (o.arm === "steel" ? v(12 * 100, 1, RHO.steel) + 6.5 : v(12 * 100, 1.2, RHO.cfrp) + 5), "geo", o.arm), L("Two cables, plugs", 2 * o.cable, "asm")];
};

// ── one light tile ───────────────────────────────────────────────────────────────────────────────────────────────────
const HEX = (Math.sqrt(3) / 2) * 1600, PER = 240 / Math.sqrt(3), PLATE = 1186;
type Plate = { hub: number; rim: number };
/** Plate thickness falls in a straight line from the post to the edge. Mean and edge rise per watt over the post's rim, heat spread evenly. */
function plate(p: Plate, a = 5.75, k = 167) {
  const b = Math.sqrt(PLATE / Math.PI), n = 4000, h = (b - a) / n, t = (r: number) => p.hub + ((p.rim - p.hub) * (r - a)) / (b - a); let T = 0, mean = 0, vol = Math.PI * a * a * p.hub;
  for (let i = 0; i < n; i++) { const r = a + (i + 0.5) * h; T += (((b * b - r * r) / (b * b)) * h) / (2 * Math.PI * r * (k / 1000) * t(r)); mean += (T * 2 * r * h) / (b * b); vol += 2 * Math.PI * r * t(r) * h; }
  return { grams: rd((vol * RHO.al) / 1000, 2), meanKperW: rd(mean, 2), edgeKperW: rd(T, 2) };
}
const tile = (o: { wall: number; back: number; win: number; p: Plate; ring: boolean; depth?: number }): Line[] => [
  L("Side walls, PC/ABS", v(PER * ((o.depth ?? 14) - 2), o.wall, RHO.pcabs), "geo", `${o.wall} mm`), L("Back, PC/ABS", v(HEX, o.back, RHO.pcabs) + (o.back < 1.4 ? 0.3 : 0), "geo", `${o.back} mm${o.back < 1.4 ? " with ribs" : ""}`), L("Silicone window", v(HEX, o.win, RHO.win), "doc", `${o.win} mm; 0.5 to 1.0 allowed`),
  L("Aluminium plate behind the lights", plate(o.p).grams, "geo", `${o.p.hub} mm at the post, ${o.p.rim} mm at the edge`), L("Light board and about 90 emitters", 1.8, "geo"), L("Driver board and parts", o.ring ? 1.9 : 1.6, "geo"), L("Gasket, adhesive, screws", 0.9, "geo"),
];

// ── field-cancelling coils ───────────────────────────────────────────────────────────────────────────────────────────
/** Six coils of 115 mm radius, two an axis. Conductor mass for a field held on every axis at once at a fixed total power. No document states the range or the power. */
function coil(uT: number, watts: number, metal: "copper" | "aluminium") { const R = 0.115, NI = (uT * 1e-6 * R) / (0.8 ** 1.5 * 4e-7 * Math.PI), len = 2 * Math.PI * R, [rho, d] = metal === "copper" ? [1.72e-8, 8960] : [2.82e-8, 2700]; return { uT, watts, metal, ampTurnsPerCoil: rd(NI, 2), conductorGrams: rd(1000 * 6 * (rho * d * (len * NI) ** 2) / (watts / 6), 1) }; }
const COILW = 0.3, foil = 6 * 2 * Math.PI * 115 * 10; // six 10 mm wide bands
const coilsNow: Line[] = [L("Six wound coils on formers", 65, "asm", "the weight report's guess, split here"), L("Fluxgate stations and brackets", 15, "asm"), L("Leads and connector", 15, "asm")];
const coilsLight: Line[] = [L("Six printed aluminium bands, conductor", coil(20, COILW, "aluminium").conductorGrams, "geo", `for ±20 uT on all axes at ${COILW} W; the range is not set by any document`), L("Their film and glue", v(foil, 0.1, 1.4), "geo"), L("Four sensor stations, three DRV425 each", 4 * (3 * 0.03 + 1.6), "geo", "chip 4 x 4 x 0.8 mm; station count assumed"), L("Leads, plated tails, connector", 10, "asm")];

// ── EEG, boards, electronics ─────────────────────────────────────────────────────────────────────────────────────────
const net = (o: { lead: number; fabric: number; edge: number; puck: number }): Line[] => [L("Eleven electrodes, 4 mm, with damp inserts", 11 * o.puck, "geo", "nine sites, reference and driven ground"), L("Net and struts", o.fabric, "geo"), L("Eleven guarded leads, 0.35 m", 11 * 0.35 * o.lead, "geo", `${o.lead} g/m`), L("Edge band and closure", o.edge, "asm"), L("Plug, 16-way, both halves", 5, "asm")];
const eegBoard = (o: { can: number; cable: number; hold: number }): Line[] => [L("Amplifier board and parts, 60 x 20 x 1.0", 4.8, "geo"), L("Shield can", o.can, "geo"), L("Wiring node, 60 x 20 x 1.6, and its connectors", 9.6, "geo"), L("Internal cables and link", o.cable, "asm"), L("Mounts and cover", o.hold, "asm")];
const RIGID = 7 * 870 + 34 * 260;
const controllers = (o: { contacts: number; tail: number; boss: number }): Line[] => [L("Seven boards, stiff areas, 0.8 mm", v(RIGID, 0.8, RHO.board), "doc", "areas from board-envelopes.json; copper weight not on file"), L("Flexible arms", v(23390 - RIGID, 0.2, 2.2), "doc"), L("Parts on the boards", 7 * 1.8, "geo"), L("Spring contacts and carriers", o.contacts, "geo", "20 pins of 0.045 g and a 0.6 g carrier"), L("Seven tails with plugs", 7 * o.tail, "geo"), L("Shared rear connector", o.boss, "asm")];
const head = (o: { cover: number; leads: number }): Line[] => [L("Board and parts", 37 - o.leads, "doc", "split-architecture.md section 6.1"), L("Shield lid", 5, "doc"), L("Cover", o.cover, "doc"), L("Two connector halves, strain relief", 21, "asm"), L("0.3 m of cable", 17, "doc")];

const times = (ls: Line[], n: number) => ls.map((l) => ({ ...l, g: l.g * n })), AT = { gog: [100, 12] as [number, number], cup: [-10, -5] as [number, number], rear: [-110, 20] as [number, number], elec: [-120, 25] as [number, number], net: [0, 90] as [number, number] };
const FLAT: Plate = { hub: 1, rim: 1 }, TAPER: Plate = { hub: 1.3, rim: 0.4 }, socketG = 20 * 0.045 + 0.6;
const tNow = { wall: 1.2, back: 1.5, win: 0.75, p: FLAT, ring: false }, tLight = { wall: 0.8, back: 1, win: 0.5, p: TAPER, ring: true };
type Key = "goggles" | "cups" | "tiles" | "coils" | "net" | "eeg" | "controllers" | "electronics";
const LABEL: Record<Key, string> = { goggles: "Goggles and arms", cups: "Ear cups and arms", tiles: "Light tiles", coils: "Cancellation coils, fluxgates", net: "EEG net", eeg: "EEG board and cables", controllers: "Controller boards, tails, contacts", electronics: "Head electronics and cable end" };
/** Figures of weight.json, recommended layout, for the same parts. */
const REPORT: Record<Key, R3> = { goggles: [90, 130, 220], cups: [100, 180, 300], tiles: [190, 238, 418], coils: [50, 95, 230], net: [40, 60, 100], eeg: [30, 60, 100], controllers: [91, 151, 288], electronics: [60, 110, 190] };

// ── centres of mass ──────────────────────────────────────────────────────────────────────────────────────────────────
const MAP = (await Bun.file(join(HERE, "../../layout34/np_socket_map_layout34.draft.json")).json()).sockets as { id: number; xMm: number; zMm: number; normal: number[]; standardFit: boolean }[];
/** Middle of each socket, 7 mm out from the emitting face. The map has +z down. */
const ordered = [...MAP].sort((q, r) => q.id - r.id).map((q) => ({ x: q.xMm + 7 * q.normal[0]!, z: -(q.zMm + 7 * q.normal[2]!) })), STD = MAP.filter((q) => q.standardFit).map((q) => q.id), g0 = headOf(LARGE);
const cm = (ids: number[]): [number, number] => [sum(ids.map((i) => ordered[i - 1]!.x)) / ids.length, sum(ids.map((i) => ordered[i - 1]!.z)) / ids.length];
const ALL = Array.from({ length: 34 }, (_, i) => i + 1), BLANK = ALL.filter((i) => !STD.includes(i));
/** Middle of the shell's area above its edge, with the ear notch cut. */
const SHELL: [number, number] = (() => { let A = 0, X = 0, Z = 0; const N = 180, M = 90, P = (i: number, j: number) => { const az = (2 * Math.PI * i) / N, el = ((-45 + (135 * j) / M) * Math.PI) / 180, q = g0.ray([Math.cos(el) * Math.cos(az), Math.cos(el) * Math.sin(az), Math.min(0.999999, Math.sin(el))]) as number[], l = Math.hypot(...q); return q.map((c) => c * (1 + 20 / l)); };
  for (let j = 0; j < M; j++) for (let i = 0; i < N; i++) { const c = [P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1)], m = [0, 1, 2].map((k) => sum(c.map((q) => q[k]!)) / 4), notch = Math.abs(m[0]! + 13) < 26 ? 57 : -99; if (m[2]! < Math.max(edgeZ(g0, m[0]!), notch)) continue; const u = c[2]!.map((q, k) => q - c[0]![k]!), w = c[3]!.map((q, k) => q - c[1]![k]!), a = 0.5 * Math.hypot(u[1]! * w[2]! - u[2]! * w[1]!, u[2]! * w[0]! - u[0]! * w[2]!, u[0]! * w[1]! - u[1]! * w[0]!); A += a; X += a * m[0]!; Z += a * m[2]!; } return [X / A, Z / A]; })();

// ── the rest of the helmet: another session's figures, copied, not worked here ───────────────────────────────────────
interface Row { part: string; g: R3; at: [number, number]; mine?: Key }
const POST: R3 = [5.35, 5.95, 7.15], CATCH: R3 = [0.22, 0.27, 0.41], COVER: R3 = [3.2, 4, 6], x3 = (r: R3, n: number) => r.map((q) => q * n) as R3;
const others = (n: number): Row[] => [
  { part: "Tile catches", g: x3(CATCH, 34), at: cm(ALL) }, ...(n < 34 ? [{ part: "Blanks", g: x3(COVER, 34 - n), at: cm(n === 20 ? BLANK : ALL) }] : []), { part: "Heat posts and caps", g: x3(POST, n), at: cm(n === 20 ? STD : ALL) }, { part: "Heat inserts in the shell", g: [9, 11, 16], at: cm(ALL) },
  { part: "Socket frame", g: [192, 225, 304], at: SHELL }, { part: "Frame screws, trim, cable seal", g: [20, 33, 60], at: [SHELL[0], 25] }, { part: "Shield L3, palladium fabric", g: [6, 8, 13], at: SHELL }, { part: "Shield L2, mu-metal and PETG", g: [211, 225, 239], at: SHELL }, { part: "Shield L1, carbon sandwich", g: [265, 289, 349], at: SHELL }, { part: "Heat spreader, bonds, overwrap", g: [55, 69, 103], at: SHELL }, { part: "Fit parts and side pads", g: [120, 180, 280], at: [-40, 40] },
];

// ── builds ───────────────────────────────────────────────────────────────────────────────────────────────────────────
const build = (id: string, name: string, lines: Line[], at: [number, number], growth = true): Build => ({ id, name, lines, at, growth });
const gN = { lens: 2, rim: 35, seal: 11.9, mount: "arms" as const, hinge: 8 }, gL = { lens: 1.5, rim: 18, seal: 3, mount: "arms" as const, hinge: 5 };
const cN = { driver: "two-sided" as const, wall: 1.5, arm: "steel" as const, bone: 2, boneG: 9.6, cable: 7.5, bayonet: 4 }, cL = { ...cN, driver: "one-sided" as const, wall: 1, arm: "carbon" as const, cable: 5, bayonet: 2.5 };
const midT = (n: number) => cm(n === 20 ? STD : ALL);
const OPT: Record<Key, Build[]> = {
  goggles: [build("G0", "Plain build", goggles(gN), AT.gog), build("G1", "Thinner lens, cored rims, foam seal, slim arms", goggles(gL), AT.gog), build("G2", "G1 on its own spectacle temples", goggles({ ...gL, mount: "temples" }), [90, 10]), build("G3", "G1 on its own head strap", goggles({ ...gL, mount: "strap" }), [82, 14]), build("G4", "G1 with the opaque shade on", goggles({ ...gL, shade: true }), AT.gog), build("G5", "Left off when a protocol does not use it", [], AT.gog)],
  cups: [build("C0", "Planar driver, magnets both sides, steel arms", cups(cN), AT.cup), build("C1", "Planar driver, magnets one side, thin cups, carbon arms", cups(cL), AT.cup), build("C2", "C1 with one bone element", cups({ ...cL, bone: 1 }), AT.cup), build("C3", "C1 with a moving-coil driver", cups({ ...cL, driver: "moving-coil" }), AT.cup), build("C4", "Bone conduction only", cups({ ...cL, driver: "none", cable: 4 }), [-25, -5]), build("C5", "C0 with the 20 g B-81 vibrator", cups({ ...cN, boneG: 20 }), AT.cup)],
  tiles: [build("T0", "As drawn, 14 mm, 1 mm plate", times(tile(tNow), 20), midT(20), false), build("T1", "Thin walls and back, tapered plate, 0.5 mm window", times(tile(tLight), 20), midT(20), false), build("T2", "T1 at 16 mm depth, for later T2 tiles", times(tile({ ...tLight, depth: 16 }), 20), midT(20), false), build("T3", "T1 with a flat 0.5 mm plate", times(tile({ ...tLight, p: { hub: 0.5, rim: 0.5 } }), 20), midT(20), false)],
  coils: [build("K0", "Wound coils on formers", coilsNow, SHELL, false), build("K1", "Printed aluminium bands bonded to the shell", coilsLight, SHELL)],
  net: [build("N0", "Plain build", net({ lead: 2.5, fabric: 11, edge: 8, puck: 1.7 }), AT.net), build("N1", "Finer leads, open net, lighter edge", net({ lead: 1.4, fabric: 7, edge: 4, puck: 1.5 }), AT.net)],
  eeg: [build("E0", "Separate cover and cables", eegBoard({ can: 4, cable: 12, hold: 8 }), AT.rear), build("E1", "Under the rear cover, short flex link, thin can", eegBoard({ can: 2.5, cable: 7, hold: 3 }), AT.rear)],
  controllers: [build("B0", "Bottom-up, 34 full contact sets", controllers({ contacts: 34 * socketG, tail: 2.7, boss: 8 }), cm(ALL)), build("B1", "Direct tail plugs on the rear board, no shared connector", controllers({ contacts: 34 * socketG, tail: 2.7, boss: 0 }), cm(ALL)), build("B2", "B1 with the springs on the tiles", controllers({ contacts: 20 * socketG + 34 * 0.35, tail: 2.7, boss: 0 }), cm(ALL))],
  electronics: [build("H0", "As itemised in the split design", head({ cover: 15, leads: 0 }), AT.elec, false), build("H1", "Cover made from the shell's rear edge", head({ cover: 7, leads: 0 }), AT.elec, false), build("H2", "H1 with fixed leads for cups and goggles", head({ cover: 7, leads: 3 }), AT.elec, false)],
};
const by = (k: Key, id: string) => OPT[k].find((b) => b.id === id)!;
type Pick = Partial<Record<Key, string>>;
const REC: Record<Key, string> = { goggles: "G1", cups: "C1", tiles: "T1", coils: "K1", net: "N1", eeg: "E1", controllers: "B1", electronics: "H1" }, PLAIN: Record<Key, string> = { goggles: "G0", cups: "C0", tiles: "T0", coils: "K0", net: "N0", eeg: "E0", controllers: "B0", electronics: "H0" };
const KEYS = Object.keys(LABEL) as Key[];
const mine = (p: Record<Key, string>, n = 20): Row[] => KEYS.map((k) => { const b = by(k, p[k]), m = mass(b); return { part: LABEL[k], g: k === "tiles" ? x3(m, n / 20) : m, at: k === "tiles" ? midT(n) : b.at, mine: k }; });
/** Neck: joint assumed 10 mm behind and 25 mm below the ear-canal line. Positive moment tips the head forward. */
function total(rows: Row[]) {
  const s = [0, 1, 2].map((k) => sum(rows.map((r) => r.g[k]!))), up = Math.hypot(...rows.map((r) => r.g[2] - r.g[1])), dn = Math.hypot(...rows.map((r) => r.g[1] - r.g[0])), x = sum(rows.map((r) => r.g[1] * r.at[0])) / s[1]!, z = sum(rows.map((r) => r.g[1] * r.at[1])) / s[1]!, M = (t: number) => (s[1]! / 1000) * 9.81 * ((x + 10) * Math.cos((t * Math.PI) / 180) + (z + 25) * Math.sin((t * Math.PI) / 180)) / 1000;
  return { low: rd(s[0]!, -1), nominal: rd(s[1]!, -1), high: rd(s[2]!, -1), likely: [rd(s[1]! - dn, -1), rd(s[1]! + up, -1)], forwardMm: rd(x), aboveMm: rd(z), neckNmUpright: rd(M(0), 2), neckNmHead20Down: rd(M(20), 2) };
}
const report = (): Row[] => KEYS.map((k) => ({ part: LABEL[k], g: REPORT[k], at: by(k, PLAIN[k]).at, mine: k }));
const set = (p: Pick = {}, n = 20, change?: (r: Row[]) => Row[]) => { const r = [...mine({ ...REC, ...p }, n), ...others(n)]; return total(change ? change(r) : r); }, no = (re: RegExp) => (r: Row[]) => r.filter((q) => !re.test(q.part));
const deep = (n: number) => (r: Row[]) => r.map((q) => (/Light tiles/.test(q.part) ? { ...q, g: x3(mass(by("tiles", "T2")), n / 20) } : /Heat posts/.test(q.part) ? { ...q, g: q.g.map((g) => g * 1.09) as R3 } : /^Shield|spreader/.test(q.part) ? { ...q, g: q.g.map((g) => g * 1.03) as R3 } : /Socket frame/.test(q.part) ? { ...q, g: q.g.map((g) => g * 1.07) as R3 } : q));

function run() {
  const combos = [
    { id: "0", name: "Weight report, one shell, 20 tiles", t: { low: 1670, nominal: 2340, high: 3680, likely: [2160, 2710] } as any },
    { id: "1", name: "Lighter frame and catches only (other session)", t: total([...report(), ...others(20)]) },
    { id: "2", name: "The same parts, added up piece by piece", t: total([...mine(PLAIN), ...others(20)]) },
    { id: "R", name: "Recommended set, 20 tiles", t: set() }, { id: "R34", name: "Recommended set, 34 tiles", t: set({}, 34) },
    { id: "R16", name: "Recommended set, 16 mm sockets, 20 tiles", t: set({}, 20, deep(20)) }, { id: "R16-34", name: "Recommended set, 16 mm sockets, 34 tiles", t: set({}, 34, deep(34)) },
    { id: "Rg", name: "Recommended, goggles left off", t: set({}, 20, no(/Goggles/)) }, { id: "Rc", name: "Recommended, ear cups left off", t: set({}, 20, no(/Ear cups/)) }, { id: "Rb", name: "Recommended, both left off", t: set({}, 20, no(/Goggles|Ear cups/)) },
    { id: "S", name: "Recommended, bone sound only", t: set({ cups: "C4" }) }, { id: "S2", name: "Bone sound only, springs on tiles, fixed leads", t: set({ cups: "C4", controllers: "B2", electronics: "H2" }) }, { id: "Rb2", name: "Both left off, springs on tiles, fixed leads", t: set({ controllers: "B2", electronics: "H2" }, 20, no(/Goggles|Ear cups/)) }, { id: "S3", name: "The same, goggles left off", t: set({ cups: "C4", controllers: "B2", electronics: "H2" }, 20, no(/Goggles/)) },
  ].map(({ id, name, t }) => ({ id, name, ...t }));
  const parts = Object.fromEntries(KEYS.map((k) => [k, { label: LABEL[k], weightReport: REPORT[k], options: OPT[k].map((b) => { const m = mass(b); return { id: b.id, name: b.name, low: rd(m[0]), nominal: rd(m[1]), high: rd(m[2]), at: b.at.map((q) => rd(q)), lines: b.lines.map((l) => ({ ...l, g: rd(l.g, 1) })) }; }) }]));
  /** Simple lever: goggles' centre x mm ahead of the ears, nose 95 mm ahead. */
  const nose = (id: string, x: number) => { const m = mass(by("goggles", id))[1]; return { goggles: rd(m), noseShareGrams: rd((m * x) / 95) }; };
  return { _generator: "hardware/design/checks/lighter/lighter.ts", _status: "Calculated from assumed geometry, not weighed. Working file, not a controlled document.", bands: BAND, growth: GROW, parts,
    othersCopiedFrom: "hardware/design/structure/structure.json as it stood on 2026-12-26; owned by that session", others: others(20).map((r) => ({ part: r.part, g: r.g.map((q) => rd(q)), at: r.at.map((q) => rd(q)) })), recommendedIds: REC, combos,
    tilePlate: { flat10: plate(FLAT), taper: plate(TAPER), flat05: plate({ hub: 0.5, rim: 0.5 }) }, oneTile: { now: rd(sum(tile(tNow).map((l) => l.g)), 1), light: rd(sum(tile(tLight).map((l) => l.g)), 1) },
    coils: [1, 10, 20, 50].flatMap((u) => [coil(u, COILW, "copper"), coil(u, COILW, "aluminium")]), nose: { temples: nose("G2", 83), strap: nose("G3", 40) }, shellCentre: SHELL.map((q) => rd(q)), tileCentre20: midT(20).map((q) => rd(q)), tileCentre34: midT(34).map((q) => rd(q)),
    forThePrincipalOrSafetyOnly: [["Leave out the mu-metal layer (L2)", 225], ["Halve the mu-metal", rd(v(118400, 0.1, 8.7))], ["Halve the plastic round the mu-metal", rd(v(110000, 0.15, 1.27))], ["Leave out active cancellation: coils, sensors and drivers", rd(mass(by("coils", "K1"))[1] + 6)], ["Leave out the palladium layer (L3)", 8]].map(([what, g]) => ({ what, grams: g })) };
}

// ── drawing ──────────────────────────────────────────────────────────────────────────────────────────────────────────
function draw(o: ReturnType<typeof run>) {
  const s: string[] = [], t = (x: number, y: number, q: string, a = "") => s.push(`<text x="${rd(x, 1)}" y="${rd(y, 1)}" ${a}>${q}</text>`), X = (g: number) => 300 + g * 1.7, NEW = "#0b6e4f", OLD = "#8a94a6";
  t(24, 34, "Weight of each head part, before and after", 'font-size="19" font-weight="bold"'); t(24, 55, "Grey: weight report. Green: recommended. Dot: nominal. Line: low to high. Calculated from assumed geometry, nothing weighed.");
  const y0 = 96; for (let g = 0; g <= 400; g += 100) { s.push(`<path d="M${X(g)} ${y0 - 16} V${y0 + 8 * 40 - 14}" stroke="#e3e3e3"/>`); t(X(g), y0 + 8 * 40 + 2, `${g} g`, 'text-anchor="middle" fill="#555"'); }
  KEYS.forEach((k, i) => { const y = y0 + i * 40, a = REPORT[k], b = o.parts[k]!.options.find((q) => q.id === REC[k])!, bar = (r: number[], yy: number, c: string) => s.push(`<path d="M${X(r[0]!)} ${yy} H${X(Math.min(420, r[2]!))}" stroke="${c}" stroke-width="2"/><circle cx="${X(r[1]!)}" cy="${yy}" r="5.5" fill="${c}"/>`); t(286, y + 9, LABEL[k], 'text-anchor="end"'); bar(a, y, OLD); bar([b.low, b.nominal, b.high], y + 12, NEW); t(1040, y + 9, `${a[1]} to ${b.nominal} g`, 'font-weight="bold"'); });
  const top = 480, T = (g: number) => 380 + (g - 1200) * 0.33; t(24, top, "Everything worn", 'font-size="19" font-weight="bold"'); t(24, top + 21, "Dot: nominal. Thick bar: likely range. Thin line: every part at its low or high, cut off at 3,000 g.");
  const show = ["0", "1", "R", "R34", "R16", "Rg", "Rb", "S2", "S3"].map((id) => o.combos.find((c) => c.id === id)!), y1 = top + 62; for (let g = 1200; g <= 3000; g += 200) { s.push(`<path d="M${T(g)} ${y1 - 14} V${y1 + show.length * 28 - 14}" stroke="#e3e3e3"/>`); t(T(g), y1 + show.length * 28 + 4, `${(g / 1000).toFixed(1)} kg`, 'text-anchor="middle" fill="#555"'); }
  for (const [g, q] of [[1700, "target 1.7"], [2000, "ceiling 2.0"]] as const) { s.push(`<path d="M${T(g)} ${y1 - 14} V${y1 + show.length * 28 - 14}" stroke="#b3261e" stroke-width="1.5" stroke-dasharray="5 4"/>`); t(T(g), y1 - 20, q, 'text-anchor="middle" fill="#b3261e"'); }
  show.forEach((c, i) => { const y = y1 + i * 28, col = /^R|^S/.test(c.id) ? NEW : OLD, cut = (g: number) => T(Math.max(1200, Math.min(3000, g))); t(366, y + 4, c.name, `text-anchor="end" ${c.id === "R" ? 'font-weight="bold"' : ""}`); s.push(`<path d="M${cut(c.low)} ${y} H${cut(c.high)}" stroke="${col}" stroke-width="1.2"/><path d="M${cut(c.likely[0]!)} ${y} H${cut(c.likely[1]!)}" stroke="${col}" stroke-width="9" opacity="0.4"/><circle cx="${T(c.nominal)}" cy="${y}" r="5.5" fill="${col}"/>`); t(1040, y + 4, `${(c.nominal / 1000).toFixed(2)} kg`, 'font-weight="bold"'); });
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1180 815" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#222"><rect width="1180" height="815" fill="#fff"/>${s.join("\n")}</svg>\n`;
}

if (import.meta.main) {
  const o = run(), js = JSON.stringify(o, null, 1) + "\n", sv = draw(o);
  if (process.argv[2] === "--check") { const ok = [(await Bun.file(FILE).text()) === js, (await Bun.file(SVG).text()) === sv]; console.log(ok[0] ? "lighter.json reproduces" : "lighter.json DIFFERS", ok[1] ? "drawing reproduces" : "drawing DIFFERS"); process.exit(ok.every(Boolean) ? 0 : 1); }
  await Bun.write(FILE, js); await Bun.write(SVG, sv);
  for (const k of KEYS) for (const q of o.parts[k]!.options) console.log(k, q.id, q.low, q.nominal, q.high, q.name); for (const c of o.combos) console.log(JSON.stringify(c)); console.log(JSON.stringify({ p: o.tilePlate, t: o.oneTile, c: o.coils, n: o.nose, sc: o.shellCentre, a: o.tileCentre20, b: o.tileCentre34, f: o.forThePrincipalOrSafetyOnly }));
}
