/**
 * Mass, balance and neck load for any module layout, with the parts and grams of structure.json. Writes neck.json.
 *   bun hardware/design/module-shape/weight.ts [--check]
 * Every design is worked out with modules 16 mm deep, 2 mm more than the packing study used. The mass is the listed parts of structure.json
 * plus the small parts that lighter-2.json found missing from the lists.
 * CALCULATED; nothing is weighed. The moment is what the neck muscles must hold for the helmet alone, sitting still.
 */
import { join } from "path";
import { readFileSync } from "fs";
import { flip, len, place, RAD, rd, shape, sub, sum, surface, toHead, type Mod, type Shape, type V3 } from "./geom";
import { load } from "./pack";
import { bestOf, MED, serve, stackOf, TODAY, zonesOf } from "./analyse";

const HERE = import.meta.dir, J = JSON.parse(readFileSync(join(HERE, "../structure/structure.json"), "utf8")).mass, L34 = JSON.parse(readFileSync(join(HERE, "../layout34/layout34.json"), "utf8")), g0 = (n: string): number => { const r = J.rows.find((x: any) => x.part.startsWith(n)); if (!r) throw new Error(n); return r.nominal; };
const A40 = 13.856, P40 = 138.56, E40 = 10.61, S = surface(false), G = 9.81;
/** Pivots in the head's own frame, mm from the ear canals: x forward, z up. */
export const PIVOT = {
  skull: { x: -18.4, z: -31.0, what: "joint of skull and first neck bone. Chancey 2007, read as a search extract" }, c7: { x: -8.0, z: -145.0, what: "lowest neck joint. Table 1 of PMC2605616, read through a page summary; that its origin is the ear canal is my reading" },
  head: { x: 8.2, z: 28.2, kg: 4.5, what: "the head's own centre of gravity, same table; 4.5 kg is my round figure" } };
/** Area-weighted middle of the shell at `t` mm out, and its area against that of today's 25 mm. */
const shell = (t: number) => { let a = 0, x = 0, z = 0; const R = 85; for (const q of S.samples) { const k = q.w * (1 + t / R) ** 2; a += k; x += k * (q.p[0] + q.n[0] * t); z += k * -(q.p[2] + q.n[2] * t); } return { a, x: x / a, z: z / a }; };
type Item = { part: string; g: number; at: [number, number] };
export interface Fit { fitted: number[]; goggles: boolean; cups: boolean; stack: number; extra?: Item[]; /** mm of module depth over 14. Left out, the places are those of the 14 mm drawing; lighter-2.ts takes only places that way. */ deep?: number }
/** Extra depth of the accepted 16 mm module over the 14 mm one that the packing study used. */
export const DEEP = 2;
const L2 = JSON.parse(readFileSync(join(HERE, "../lighter-2/lighter-2.json"), "utf8"));
/** Small parts that no mass list holds, less what is listed twice, put where they sit. The grams are lighter-2.json's; the assertion keeps them so. */
const SMALL = { boards: 28, frame: 8, shell: 17, cableEnd: 0 }; // cable end: filter plate 3 and controls 3, less 6 listed twice
export const UNLISTED = sum(Object.values(SMALL)); if (UNLISTED !== L2.missingTotal + sum(L2.countedTwice.map((x: any) => x.nominal))) throw new Error("the small parts no longer agree with lighter-2.json");
export function items(s: Shape, M: Mod[], f: Fit): Item[] {
  const kA = s.cm2 / A40, kP = s.perimeter / P40, kE = s.activeCm2 / E40, n = M.length, o: Item[] = [], d = f.deep ?? 0, k = shell(f.stack - 1.65).a / shell(25.35).a, sh = shell(f.stack - 1.65), fr = shell(9), open = (S.areaCm2 - n * s.cm2) / (S.areaCm2 - 34 * A40), put = (part: string, g: number, at: [number, number]) => o.push({ part, g, at });
  const mid = (ids: number[], r: number): [number, number] => ids.length ? [sum(ids.map((i) => place(M[i]!, 0, 0, r)[0])) / ids.length, sum(ids.map((i) => -place(M[i]!, 0, 0, r)[2])) / ids.length] : [0, 0], every = M.map((_, i) => i), blank = every.filter((i) => !f.fitted.includes(i)), m = f.fitted.length;
  // one module: walls and seal follow the edge, back, window, plate and half the driver follow the area, lights follow the emitting field, two leaves and half the driver are fixed (lighter.json T1, structure.json)
  put("Modules", m * ((1.57 + 0.12 * d) * kP + 0.9 * kP + 1.94 * kA + (0.72 + 0.31 * d) * kA + 2.61 * kA + 3.05 * kE + 0.95 * kA + 0.95 + 0.44), mid(f.fitted, 7 + d / 2)); put("Heat posts", m * (6.54 + 0.285 * d) * kE, mid(f.fitted, 11 + d)); put("Blanks", blank.length * (1.31 * kA + (1.49 + 0.105 * d) * kP + 1.19), mid(blank, 7 + d / 2));
  put("Socket frame: pockets, floors, catch edges", n * ((2.12 + 0.11 * d) * kP + 1.59 * kA + 0.29), mid(every, 9 + d / 2)); put("Socket frame: skin and ribs between pockets", (25 + 36) * open, [fr.x, fr.z]); put("Socket frame: rim ring", 32 + 1.75 * d, [-5, 38]);
  put("Controller boards and tails", 71, mid(every, 17 + d)); put("Contacts, spacers", n * (1.5 + 6 / 34), mid(every, 17 + d)); put("Heat inserts", (n * 11 * kE) / 34, mid(every, 23 + d));
  for (const p of ["Shield L3", "Shield L2", "Shield L1", "Heat spreader"]) put(p, g0(p) * k, [sh.x, sh.z]);
  put("Cancellation coils", g0("Cancellation"), [-11, 96]); put("Frame screws, trim", g0("Frame screws"), [-5, 38]); put("Head end of the cable", g0("Head end"), [-120, 25]); put("EEG board", g0("EEG board"), [-110, 20]); put("EEG net", g0("EEG net"), [0, 90]); put("Hang point", 3, [-31, 168 + d]); put("Fit parts and side pads", g0("Fit parts"), [-40, 40]);
  if (d) { put("Small parts not in the lists: boards and their screws", SMALL.boards, mid(every, 17 + d)); put("Small parts not in the lists: frame joints", SMALL.frame, mid(every, 9 + d / 2)); put("Small parts not in the lists: film, glue and finish on the shell", SMALL.shell, [sh.x, sh.z]); }
  if (f.goggles) put("Goggles", g0("Goggles"), [100, 12]); if (f.cups) put("Ear cups", g0("Ear cups"), [-10, -5]); if (f.extra) o.push(...f.extra); return o;
}
/** Total, balance point on the median head, and moments in N·m at 0, 20 and 40 degrees forward about both pivots. */
export function neck(it: Item[]) {
  const T = sum(it.map((i) => i.g)), sx = sum(it.map((i) => i.g * i.at[0])) / T, sz = sum(it.map((i) => i.g * i.at[1])) / T, h = toHead([sx, 0, -sz], MED.pose), mom = (P: { x: number; z: number }, a: number, kg = T / 1000, at = [h[0], h[2]]) => kg * G * ((at[0]! - P.x) * Math.cos(a * RAD) + (at[1]! - P.z) * Math.sin(a * RAD)) / 1000;
  return { grams: rd(T, -1), inShell: { forwardMm: rd(sx, 0), aboveMm: rd(sz, 0) }, fromEarCanals: { forwardMm: rd(h[0], 0), aboveMm: rd(h[2], 0) }, fromHeadsOwnBalance: { forwardMm: rd(h[0] - PIVOT.head.x, 0), aboveMm: rd(h[2] - PIVOT.head.z, 0) }, skullJointNm: [0, 20, 40].map((a) => rd(mom(PIVOT.skull, a), 2)), neckBaseNm: [0, 20, 40].map((a) => rd(mom(PIVOT.c7, a), 2)) };
}
const headAlone = (P: { x: number; z: number }) => [0, 20, 40].map((a) => rd((PIVOT.head.kg * G * ((PIVOT.head.x - P.x) * Math.cos(a * RAD) + (PIVOT.head.z - P.z) * Math.sin(a * RAD))) / 1000, 2));
/** Today's standard 20, found by position from layout34's rule (sockets 1 to 15, 18, 19, 26 to 28). */
const std34 = (): number[] => { const map = JSON.parse(readFileSync(join(HERE, "../layout34/np_socket_map_layout34.draft.json"), "utf8")), sk = map.sockets as any[], want = new Set<number>(L34.standard20.sockets), pos = (q: any): V3 => [q.xMm, q.yMm, q.zMm]; return sk.filter((q) => want.has(q.id)).map((q) => { const p = pos(q); return TODAY.M.reduce((b, m, i) => { const d = len(sub(m.p, p)); return d < b.d ? { d, i } : b; }, { d: 1e9, i: -1 }).i; }); };
/** A part fit with today's light: the modules its protocols need, then the pairs or midline ones that best balance the head. */
export function partFit(s: Shape, M: Mod[], stack: number): number[] {
  const { Z } = zonesOf(s, M), n = Math.round((20 * E40) / s.activeCm2), set = new Set(serve(Z, n).set), mate = M.map((m) => M.findIndex((q) => len(sub(q.p, [m.p[0], -m.p[1], m.p[2]])) < 0.5)); for (const i of [...set]) if (mate[i]! >= 0) set.add(mate[i]!);
  while (set.size < n) { const c = M.map((_, i) => i).filter((i) => !set.has(i) && set.size + (mate[i] === i ? 1 : 2) <= n).map((i) => { const f = [...new Set([...set, i, mate[i]!])]; return { f, v: Math.abs(neck(items(s, M, { fitted: f, goggles: true, cups: true, stack, deep: DEEP })).skullJointNm[1]!) }; }).sort((a, b) => a.v - b.v)[0]; if (!c) break; c.f.forEach((i) => set.add(i)); } return [...set];
}
export function cases(name: string, s: Shape, M: Mod[], part?: number[]) {
  const stack = (name.startsWith("today") ? 25 : stackOf(s, M)) + DEEP, P = part ?? partFit(s, M, stack), F = M.map((_, i) => i), f = (fitted: number[], g: boolean, extra?: Item[]) => items(s, M, { fitted, goggles: g, cups: g, stack, extra, deep: DEEP }), one = (l: string, it: Item[]) => ({ fit: l, ...neck(it) }), worn = f(P, true), base = neck(worn);
  const lead = (grams: number, at: [number, number]) => one(`Part fit, with ${grams} g of ballast at the rear rim`, f(P, true, [{ part: "ballast", g: grams, at }])), rear: [number, number] = [-130, 45];
  // ballast that brings the upright moment at the skull joint to nothing
  const r = toHead([rear[0], 0, -rear[1]], MED.pose), need = base.skullJointNm[0]! > 0 ? (base.skullJointNm[0]! * 1e6) / G / (PIVOT.skull.x - r[0]) : 0;
  return { name, modules: M.length, partFit: P.length, stackMm: rd(stack), fits: [one("Part fit, goggles and ear cups on", worn), one("Part fit, goggles and ear cups off", f(P, false)), one("Every socket filled, goggles and ear cups on", f(F, true)), one("Every socket filled, goggles and ear cups off", f(F, false))],
    changes: [lead(rd(need, -1), rear), one("Part fit, goggles off only", items(s, M, { fitted: P, goggles: false, cups: true, stack, deep: DEEP })), one("Part fit, head end of the cable moved to the off-head unit (Safety forbids: it holds the cut-off)", worn.filter((i) => !i.part.startsWith("Head end"))), one("Part fit, fit parts behind the ears (20 mm further back)", worn.map((i) => (i.part.startsWith("Fit") ? { ...i, at: [-60, 40] as [number, number] } : i))), one("Part fit, an arm taking 60 % of the weight at the balance point", worn.map((i) => ({ ...i, g: i.g * 0.4 })))], rows: worn.map((i) => ({ part: i.part, g: rd(i.g, 0) })) };
}
export const FINAL: [string, number][] = [["hexagon", 45], ["hexagon", 50]];
if (import.meta.main) {
  const c = await load(), out: any = { _generator: "hardware/design/module-shape/weight.ts", _status: "Calculated, not weighed. Working file, not a controlled document.", mass: { moduleDepthMm: 14 + DEEP, listed: J.totals.tiles20.all.nominal, notInTheLists: L2.missingTotal, listedTwice: -sum(L2.countedTwice.map((x: any) => x.nominal)), note: "each total below is the listed parts plus the small parts not in the lists, less what is listed twice" }, pivots: PIVOT, headAlone: { skullJointNm: headAlone(PIVOT.skull), neckBaseNm: headAlone(PIVOT.c7) }, designs: [cases("today: hexagon 40, 34 sockets, 20 filled", TODAY.s, TODAY.M, std34())] };
  for (const [id, W] of [["hexagon", 40], ...FINAL] as [string, number][]) { const q = c[`${id} ${W}`]; if (!q) continue; out.designs.push(cases(`${id} ${W}`, shape(q.shape, W), bestOf(q))); }
  const js = JSON.stringify(out, null, 1) + "\n", file = join(HERE, "neck.json"); if (process.argv[2] === "--check") { const ok = (await Bun.file(file).text()) === js; console.log(ok ? "neck.json reproduces" : "neck.json DIFFERS"); process.exit(ok ? 0 : 1); }
  await Bun.write(file, js); console.log(JSON.stringify(out.headAlone)); for (const d of out.designs) { console.log(d.name, d.partFit, d.stackMm); for (const f of [...d.fits, ...d.changes]) console.log("  ", f.fit.padEnd(70), f.grams, JSON.stringify(f.inShell), JSON.stringify(f.fromEarCanals), f.skullJointNm.join(" "), "|", f.neckBaseNm.join(" ")); }
}
