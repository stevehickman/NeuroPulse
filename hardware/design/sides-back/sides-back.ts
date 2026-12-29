/**
 * Side modules on the ear mount, a removable back section, and shoulder rests: brain-facing area, light, heat, mass and neck load. Writes sides-back.json.
 *   bun hardware/design/sides-back/sides-back.ts            write, and print the tables of sides-back.md
 *   bun hardware/design/sides-back/sides-back.ts --check    write nothing, exit 1 if the file differs
 * CALCULATED; nothing is measured. Geometry says where light could meet brain, not that it does any good there. Figures marked (J) are judgement.
 */
import { existsSync, readFileSync, writeFileSync } from "fs";
import { join } from "path";
import { caseOf, faces, H0, J, toShell, type V3 } from "../brain-cover/core";
import { TODAY } from "../module-shape/analyse";
import { place, RAD, rd, rimOf, toHead } from "../module-shape/geom";
import { items, neck, PIVOT } from "../module-shape/weight";
import { by, covered, fixedAt, HEADS, HEX, MODS, now, RULES, S, section, jointLine, sectionIdeal, spot, targetCm2, under, type By } from "./geo";

const HERE = import.meta.dir, read = (f: string) => JSON.parse(readFileSync(join(HERE, f), "utf8")), G = 9.81, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), add = (a: By, b: By, k = 1): By => ({ small: a.small + b.small * k, median: a.median + b.median * k, large: a.large + b.large * k });

// ── 1. side modules: one a side, on the ear mount ────────────────────────────────────────────────────────────────────
const PLACES = [
  { id: "behind the ear", rim: "new rim", x: [-110, -40], touch: false }, { id: "in front of the ear, with the temple step", rim: "new rim", x: [7, 75], touch: false },
  { id: "in front of the ear, without the temple step", rim: "today's edge", x: [7, 75], touch: false }, { id: "above the ear, clear of it", rim: "new rim", x: [-40, 12], touch: false }, { id: "over the ear", rim: "new rim", x: [-40, 20], touch: true }] as const;
const side = PLACES.map((p) => { const best = [0, 1, 2].map((k) => spot(k, p.rim, [...p.x] as [number, number], p.touch)), one = best[2] ?? best[1] ?? best[0];
  return { place: p.id, bestOnEachHead: Object.fromEntries(HEADS.map((h, k) => [h, best[k] ? { x: best[k]!.x, height: best[k]!.height, besideCm2: best[k]!.besideCm2, underEarCm2: best[k]!.underEarCm2, earOverlapPct: best[k]!.earOverlapPct } : null])),
    pairBeside: by((k) => 2 * (best[k]?.besideCm2 ?? 0)), pairUnderEar: by((k) => 2 * (p.touch ? best[k]?.underEarCm2 ?? 0 : 0)), pairAtOneFixedPlace: one ? by((k) => 2 * fixedAt(one.m)[HEADS[k]]) : null, at: one ? { p: one.m.p, n: one.m.n, e: one.m.e, b: one.m.b } : null }; });

// ── 2. back section ──────────────────────────────────────────────────────────────────────────────────────────────────
const strips = ([["All 34 stay, two modules below them", -30, "none"], ["All 34 stay, four modules below them", -45, "none"], ["Joint moved up, lower edge at -15", -15, "low"], ["Joint moved up, lower edge at -25", -25, "low"]] as const).map(([name, low, cut]) => ({ name, ...section(low, cut) }));
const kept = section(-60, "none", RULES.joint, 0, 3, true), jl = jointLine("none");
const plain = [...strips, { name: "Today's rear rim not cut", ...kept }].map(({ M, ...q }) => ({ ...q, places: M.map((m) => ({ x: m.p[0], y: m.p[1], height: -m.p[2] })) })), ideal = sectionIdeal(RULES.low);
/** From which head size does it pay? The same sums on more heads: length, breadth and height at one percentile together. */
const sizes = [0.5, 0.6, 0.7, 0.8, 0.9, 0.95].map((q) => { const c = caseOf("", q), hit = S.samples.map((s, i) => !now[i] && s.p[0] < -40 && faces(c, s.p, s.n) === "faces"), g = (M: typeof MODS) => S.samples.reduce((a, s, i) => a + (hit[i] && under(M, s.p) ? s.w : 0), 0); return { percentile: q * 100, headLengthMm: c.w.h.L, twoModules: g(strips[0]!.M), fourModules: g(strips[1]!.M) }; });
/** Closest average skin to the middle of the lower edge, and how far the head tips back before that edge is 40 mm above the neck base (brain-cover's rule). */
const atH = (az: number, h: number): V3 => { let lo = -45, hi = 85; const f = (e: number) => S.foot([Math.cos(e * RAD) * Math.cos(az * RAD), Math.cos(e * RAD) * Math.sin(az * RAD), -H0.zg - Math.sin(e * RAD)]).p; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2; if (-f(m)[2] > h) hi = m; else lo = m; } return f((lo + hi) / 2); };
const heads = [caseOf("small", 0.05), caseOf("median", 0.5), caseOf("large", 0.95)], P0 = PIVOT.skull, C7 = PIVOT.c7.z;
const low = [0, -15, -30, -45].map((h) => ({ edge: h, skinGapMm: by((k) => { const c = heads[k]!, P = J.skin.map((p) => toShell([p[0] * c.sx, p[1] * c.sy, p[2] * c.sz], c.w.pose)); return Math.min(...[180, 170, 160].map((a) => { const q = atH(a, h); return Math.min(...P.map((p) => Math.hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2]))); })); }), tipBackDeg: by((k) => { const q = toHead([-112, 40, -h], heads[k]!.w.pose), r = Math.hypot(q[0] - P0.x, q[2] - P0.z); return (Math.atan2(q[2] - P0.z, P0.x - q[0]) + Math.asin(Math.min(1, (P0.z - C7 - 40) / r))) / RAD; }) }));

// ── 3. light: only as a way to rank the places ───────────────────────────────────────────────────────────────────────
const SHARE = { forehead: 2.1, temple: 0.9, back: 11.7 }; // % of 830 nm through scalp and skull, one fixed head, Jagdeo 2012
const mu = Math.sqrt(3 * 0.235 * (0.235 + 7.3)), muRed = Math.sqrt(3 * 0.22 * (0.22 + 9.1)); // per cm, living neck muscle, 22 people, PMC4731400: 830 and 690 nm
const muscle = [3, 5, 7, 10].map((mm) => ({ mm, passes830: Math.exp((-mu * mm) / 10), passes690: Math.exp((-muRed * mm) / 10) }));
const disc = (h: number) => { const r = Math.sqrt((HEX.activeCm2 * 100) / Math.PI), X = 2 + (h / r) ** 2; return (X - Math.sqrt(X * X - 4)) / 2; }; // share of an even, spread field that lands on an equal disc h mm away
const standOff = [4, 8, 20].map((mm) => ({ mm, lands: disc(mm) }));
const rank = (a: By, share: number) => by((k) => (a[HEADS[k]] * share) / 100), over = side[4]!, behind = side[0]!;
const light = { shareThroughPct: SHARE, musclePerCm: { nm830: mu, nm690: muRed }, muscle, standOff,
  clearSkinEquivalentCm2: { "behind the ear, at the temple's share": rank(behind.pairBeside, SHARE.temple), "behind the ear, at the back's share": rank(behind.pairBeside, SHARE.back), "over the ear, no loss counted in the ear itself": rank(add(over.pairBeside, over.pairUnderEar), SHARE.temple * disc(20) / disc(4)), "neck piece, two modules, at the back's share": rank(strips[0]!.gain, SHARE.back), "neck piece, two modules, with 7 mm more muscle": rank(strips[0]!.gain, SHARE.back * Math.exp(-mu * 0.7)) } };

// ── 4. heat of a module that hangs outside the shell ─────────────────────────────────────────────────────────────────
const POST = 3.93, H_AIR = 10, POD = { across: 50, deep: 25 }, podCm2 = (0.866 * POD.across ** 2 + 6 * (POD.across / Math.sqrt(3)) * POD.deep) / 100;
const heat = { postKperW: POST, airWm2K: H_AIR, podCm2, rooms: [25, 30].map((room) => ({ room, wattsAt42: (42 - room) / (POST + 1e4 / (H_AIR * podCm2)), coolingAreaFor1W3: 1e4 / H_AIR / ((42 - room) / 1.3 - POST) })), full: 1.3 };

// ── 5. mass and neck load, with 14 mm modules ────────────────────────────────────────────────────────────────────────
const L34 = read("../layout34/layout34.json"), map = read("../layout34/np_socket_map_layout34.draft.json").sockets as any[], std = map.filter((q) => L34.standard20.sockets.includes(q.id)).map((q) => TODAY.M.reduce((b, m, i) => { const d = Math.hypot(m.p[0] - q.xMm, m.p[1] - q.yMm, m.p[2] - q.zMm); return d < b.d ? { d, i } : b; }, { d: 1e9, i: -1 }).i);
type It = { part: string; g: number; at: [number, number] };
const base: It[] = [...items(TODAY.s, TODAY.M, { fitted: std, goggles: true, cups: true, stack: 25 }), { part: "Small parts not in the lists", g: 53, at: [-10, 80] }], g = (n: string) => base.find((i) => i.part.startsWith(n))!.g;
const per = { module: g("Modules") / 20 + g("Heat posts") / 20, socket: (g("Socket frame: pockets") + g("Controller") + g("Contacts") + g("Heat inserts")) / 34, shellPerCm2: (g("Shield L1") + g("Shield L2") + g("Shield L3") + g("Heat spreader")) / 711, edgePerMm: (g("Socket frame: rim ring") + g("Frame screws")) / 610 };
const cups = read("../checks/lighter/lighter.json").parts.cups.options, arm = (14.5 + 5) / 2;
const podParts = { "module with heat post": per.module, "socket, board, contacts, insert": per.socket, "cover, 1 mm plastic": podCm2 * 0.11, "aluminium 0.5 mm to spread the heat": podCm2 * 0.135, "pad and light seal": 3, "arm, slide and quarter-turn mount": arm, "lead and plug": 4 }, podG = sum(Object.values(podParts));
const bandOf = (h: number) => S.samples.reduce((a, s) => a + (s.p[0] < -46 && -s.p[2] > h && -s.p[2] < (s.p[0] < -90 ? 0 : 24 + ((s.p[0] + 47) / 43) * 24) ? s.w : 0), 0), joint = Math.PI * 95 * 0.72;
const neckPiece = (n: number, h: number) => { const cm2 = bandOf(h), p = { modules: n * per.module, sockets: n * per.socket, "shell, all layers": cm2 * per.shellPerCm2, "its two edges": 2 * joint * per.edgePerMm, "two catches and guide pins": 25, "contacts, lead, cover": 12, "conducting seal and trim": 6, "helmet's half of the joint, always carried": 15 }; return { modules: n, edge: h, shellCm2: cm2, jointMm: joint, parts: p, grams: sum(Object.values(p)) }; };
const np2 = neckPiece(2, -30), np4 = neckPiece(4, -45), noCups = base.filter((i) => i.part !== "Ear cups");
const row = (name: string, it: It[]) => { const q = neck(it), b = neck(base); return { name, grams: q.grams, added: q.grams - b.grams, skullJointNm: q.skullJointNm, neckBaseNm: q.neckBaseNm }; };
const podAt = (x: number, h: number): It => ({ part: "side modules", g: 2 * podG, at: [x, h] }), boneOnly = cups.find((c: any) => c.id === "C4").nominal as number;
const REST = { grams: 200, low: 120, high: 350, lift: 10 }, rest = (x: number, h: number): It[] => [{ part: "rests", g: REST.grams, at: [x, h - 40] }, { part: "lift", g: (-REST.lift / G) * 1000, at: [x, h] }];
const mass = { perPart: per, side: { gramsEach: podG, parts: podParts }, neckPiece: [np2, np4], cases: [row("Nothing added: 20 modules, goggles and ear cups", base), row("Side modules behind the ears, ear cups kept", [...base, podAt(-72, -12)]), row("Side modules over the ears, bone conduction in place of cups", [...noCups, podAt(-14, 30), { part: "bone", g: boneOnly, at: [-25, -5] }]), row("Neck piece, two modules", [...base, { part: "neck piece", g: np2.grams, at: [-104, -10] }]), row("Neck piece, four modules", [...base, { part: "neck piece", g: np4.grams, at: [-95, -15] }]), row("Neck piece, two modules, and side modules behind the ears", [...base, podAt(-72, -12), { part: "neck piece", g: np2.grams, at: [-104, -10] }])] };

// ── 6. shoulder rests ────────────────────────────────────────────────────────────────────────────────────────────────
const NP = { part: "neck piece", g: np2.grams, at: [-104, -10] as [number, number] }, turnR = Math.hypot(-100 - P0.x, 40), nodR = Math.hypot(-100 - P0.x, -30 - P0.z), nodBase = Math.hypot(-100 - PIVOT.c7.x, -30 - C7), chord = (r: number, a: number) => 2 * r * Math.sin((a * RAD) / 2);
const rests = { grams: REST, liftN: REST.lift, cases: [row("Neck piece, no rests", [...base, NP]), row("Rests at the neck piece's rear edge, 10 N of lift", [...base, NP, ...rest(-100, -30)]), row("Rests beside the neck, under the balance point, 10 N of lift", [...base, NP, ...rest(-12, -30)]), row("Rests carried but touching nothing", [...base, NP, { part: "rests", g: REST.grams, at: [-100, -70] }])],
  travelMm: { turn30: chord(turnR, 30), turn70: chord(turnR, 70), nod20AtSkullJoint: chord(nodR, 20), nod20AtNeckBase: chord(nodBase, 20) }, dragNm: (0.4 * REST.lift * turnR) / 1000, dragAtRimN: 0.4 * REST.lift, padKPa: (REST.lift + (REST.grams * G) / 1000) / (2 * 40e-4) / 1000, breakEvenN: (REST.grams * G) / 1000 };

// ── 7. sitting back against a head rest ──────────────────────────────────────────────────────────────────────────────
const helmet = neck(base), back = [0, 15, 30, 45].map((b) => { const m = (kg: number, x: number, z: number) => kg * G * ((x - P0.x) * Math.cos(b * RAD) - (z - P0.z) * Math.sin(b * RAD)) / 1000, M = m(4.5, PIVOT.head.x, PIVOT.head.z) + m(helmet.grams / 1000, helmet.fromEarCanals.forwardMm, helmet.fromEarCanals.aboveMm); return { reclineDeg: b, momentNm: M, headRestN: Math.max(0, -M / 0.1), downTheNeckN: (4.5 + helmet.grams / 1000) * G * Math.cos(b * RAD) }; });

const out = { _generator: "hardware/design/sides-back/sides-back.ts", _status: "CALCULATED, not measured. Geometry and mass only: no treatment claim. Areas in cm2 for both sides together; lengths in mm; moments in N m at 0, 20 and 40 degrees forward; heights above the shell's ear canals.", rules: RULES, target: targetCm2, coveredToday: covered, side, back: { freedWithNoJointOrModule: ideal, sections: plain, bySize: sizes, lowerEdge: low, jointHeight: jl.map((p) => [Math.round(p[0]), Math.round(p[1]), rd(-p[2], 0)]) }, light, heat, mass, rests, headRest: back,
  joint: jl, layouts: strips.slice(0, 2).map((q) => ({ name: q.name, M: q.M })) };
const text = JSON.stringify(out, (_, v) => (typeof v === "number" ? rd(v, 3) : v), 1).replace(/\[\s+([^\[\]{}]*?)\s+\]/g, (_, a) => "[" + a.replace(/\s+/g, " ") + "]") + "\n", file = join(HERE, "sides-back.json");
if (process.argv.includes("--check")) { const ok = existsSync(file) && readFileSync(file, "utf8") === text; console.log(ok ? "sides-back.json reproduces" : "sides-back.json DIFFERS"); process.exit(ok ? 0 : 1); }
writeFileSync(file, text); for (const [k, v] of Object.entries(out)) if (k !== "layouts" && k !== "joint") console.log(k, JSON.stringify(v, (kk, x) => (kk === "at" && !Array.isArray(x) ? undefined : typeof x === "number" ? rd(x, 2) : x)));
