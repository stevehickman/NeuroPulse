/**
 * The 45 mm home light module, near-infrared and red, whole module lit together. Writes interface.json, module.json, module-parts.csv and six drawings.
 *   bun hardware/design/helmet45/module/module.ts [--check]        about 40 seconds; --check changes no file and fails if any would differ
 * CALCULATED; nothing is measured. It changes no limit and no protocol. A protocol over a limit is refused, never reshaped.
 * Sizes: geometry.ts. Key: key.ts. Light: light.ts. Heat and current: heat.ts. Driver board and parts: board.ts. Drawings: drawings.ts.
 */
import { join } from "path";
import { DRIVER, partsCsv } from "./board";
import { circuit, driverBoard, keyAndCatch, lightBoard, section, toolSheet } from "./drawings";
import { CATCH, CONTACT, FIELD_CM2, G, HEAT, HEAT_WORSE, interfaceJson, keyCheck, LEDS_TOTAL, MASS, must, rd, T, TARGET, VERSION } from "./geometry";
import { heatRun } from "./heat";
import { guard, reach, TURNS } from "./key";
import { assign, BODY, CHOSEN, fit, GAPS, light, M, of, PITCH, type Plan, SITES } from "./light";

const deep = (x: any, n = 2): any => (typeof x === "number" ? rd(x, n) : Array.isArray(x) ? x.map((q) => deep(q, n)) : x && typeof x === "object" ? Object.fromEntries(Object.entries(x).filter(([, v]) => typeof v !== "function").map(([k, v]) => [k, deep(v, n)])) : x);
must(CHOSEN.nir + CHOSEN.red === LEDS_TOTAL, "the weight counts the chosen LEDs");
const lab = assign(CHOSEN), even = (l: string[]) => GAPS.map((g) => ({ gapMm: g, nir: light(of(l, "n"), g, M.n), red: light(of(l, "r"), g, M.r) }));
const others: Plan[] = [{ nir: 28, red: 36, perNir: 7, perRed: 12 }, { nir: 42, red: 24, perNir: 7, perRed: 12 }, { nir: 28, red: 24, perNir: 7, perRed: 12 }], tried = others.map((p) => ({ ...p, light: even(assign(p)) }));
const old = ((await Bun.file(join(import.meta.dir, "../../tile/tile.json")).json()).chosenSites as { x: number; y: number; use: string }[]), of40 = (c: "n" | "r") => old.filter((s) => new RegExp(`^${c}\\d`).test(s.use)).map((s) => [s.x, s.y] as [number, number]), forty = GAPS.map((g) => ({ gapMm: g, nir: light(of40("n"), g, M.n, true), red: light(of40("r"), g, M.r, true) }));
must(Math.abs(forty[1]!.nir.evenPct - 66) <= 1 && Math.abs(forty[1]!.red.evenPct - 63) <= 1, "the light model gives tile.md's 66 and 63 % for the 40 mm module");
const open = [...Array.from({ length: CHOSEN.nir / CHOSEN.perNir }, (_, i) => `n${i}`), ...Array.from({ length: CHOSEN.red / CHOSEN.perRed }, (_, i) => `r${i}`)].map((s) => { const c = s[0] as "n" | "r", q = light(of(lab, c, s), 3.7, M[c]); return { string: `${c === "n" ? "near-infrared" : "red"} ${+s[1]! + 1}`, lightLeftPct: rd(100 * (1 - (c === "n" ? CHOSEN.perNir / CHOSEN.nir : CHOSEN.perRed / CHOSEN.red)), 0), evenPctAt3p7: q.evenPct }; });
const L = even(lab), heat = await heatRun(), leant = TURNS.map((t) => ({ turnDeg: t, at20: reach(t, 20), at22: reach(t, 22), at24: reach(t, 24), any: reach(t, 75) })), key = keyCheck(leant), guards = [1.2, 5].map((h) => { const v = TURNS.map((t) => reach(t, 75, guard(h), 16)); return { wallHighMm: h, leastGoldMm: Math.min(...v.map((q) => q.gold)), pinPushedInAtMostMm: rd(-Math.min(...v.map((q) => q.plastic)), 1) }; }), LIMIT = heat.limitC as number, MARGIN = heat.marginUsedC as number;
const P = heat.protocols as any[], legal = P.filter((p) => p.averageTermOf1 <= 1 && Math.max(p.peakNirMwCm2, p.peakRedMwCm2) <= 400), under = (k: string, less = 0) => legal.filter((p) => p[k] <= LIMIT - less).map((p) => p.name);
const spots = L.map((g) => ({ gapMm: g.gapMm, brightestNirMwCm2: rd(Math.max(...P.map((p) => p.peakNirMwCm2 * g.nir.spot)), 0), brightestRedMwCm2: rd(Math.max(...P.map((p) => p.peakRedMwCm2 * g.red.spot)), 0), ratedLevelAtWhichTheSpotIs400: { nir: rd(400 / g.nir.spot, 0), red: rd(400 / g.red.spot, 0) }, protocolsOver400InTheSpot: P.filter((p) => p.peakNirMwCm2 * g.nir.spot > 400 || p.peakRedMwCm2 * g.red.spot > 400).map((p) => p.name) }));
must(heat.feed.perContactOneLost < 1, "contacts carry the feed with one lost"); must(P.length === 19, "19 of the 22 protocols use these two colours"); must(HEAT.total <= TARGET, "the heat path meets the target");
const json = {
  _generator: "hardware/design/helmet45/module/module.ts", _status: "Calculated, not measured. Working draft, not a controlled document. No limit and no protocol is changed. Watts are heat unless a name says electrical.", version: VERSION,
  lightBoard: { places: SITES.length, pitchMm: PITCH, bodyMm: BODY, clearances: fit, nir: CHOSEN.nir, red: CHOSEN.red, light: L, evenPctIfEveryPlaceHadTheSameLed: GAPS.map((g) => light(SITES, g, M.n).evenPct), spots, othersTried: tried, fortyMm: forty, oneStringOpen: open, sites: SITES.map((s, i) => ({ x: rd(s[0]), y: rd(s[1]), use: lab[i] })) },
  strings: heat.strings, feed: heat.feed, driverBoard: DRIVER,
  heatPath: { targetKperW: rd(TARGET), totalKperW: rd(HEAT.total), threeUncertainLayersHalfAsBadAgain: rd(HEAT_WORSE.total), layers: HEAT.layers.map(([layer, k, u]) => ({ layer, KperW: rd(k, 3), uncertain: u })), postsCompared: heat.posts, plate: deep(HEAT.plate) },
  heat: { limitC: LIMIT, marginUsedC: MARGIN, layout: heat.layout, plateMeanAndCorner: heat.plateMeanAndCorner, protocols: P, runs: { at25: under("face25"), at30: under("face30"), at25WithMargin: under("face25", MARGIN), at30WithMargin: under("face30", MARGIN), at25WorstLeds: under("face25WorstLed"), at30WorstLeds: under("face30WorstLed"), at25WorseLayers: under("face25WorseLayers"), at30WorseLayers: under("face30WorseLayers") }, sixNeighbours: heat.sixNeighbours, wholeHelmetHeatW: heat.wholeHelmetHeatW },
  contacts: deep(CONTACT), catches: deep(CATCH), key, guardWallsTriedNotAdopted: guards, mass: { lines: MASS.lines, moduleG: rd(MASS.nominal, 1), lowG: rd(MASS.low, 1), highG: rd(MASS.high, 1), sixteenG: rd(16 * MASS.nominal, 0), thirtyOneG: rd(31 * MASS.nominal, 0) },
  border1p5: { lightFieldCm2: rd((2 * Math.sqrt(3) * 21 ** 2) / 100), now: FIELD_CM2, edgeLeftToBondTheWindowAtTheSlotMm: { now: rd(T.slotTo - G.across / 2 + G.border), with1p5: rd(T.slotTo - G.across / 2 + 1.5) }, study: "../tool-catch/tool-catch.md" }, catchSizes: T, toolG: { steel: rd((2 * (T.bladeWide * T.shank * (T.bladeEnd + 9) + 25 * T.bladeWide * T.shank) * 7.98) / 1000, 1), handle: 10 },
};
// the turn: contacts = cut corner x outward normal in a right-handed frame, tested on every socket of the recommended 40 mm layout, whose z points down
for (const q of (await Bun.file(join(import.meta.dir, "../../two-shapes/recommended-layout.json")).json()).sockets) { const [a, b] = [q.cutCorner, q.normal] as number[][], c = [a![1]! * b![2]! - a![2]! * b![1]!, a![2]! * b![0]! - a![0]! * b![2]!, a![0]! * b![1]! - a![1]! * b![0]!]; must(c.every((v, i) => Math.abs(v - q.contacts[i]) < 0.002), "contacts lie a quarter turn anticlockwise from the cut corner"); }
const text = (o: unknown) => JSON.stringify(o, null, 1).replace(/\[\s+(-?[\d.]+),\s+(-?[\d.]+)\s+\]/g, "[$1, $2]").replace(/\{\s+"x": (-?[\d.]+),\s+"y": (-?[\d.]+)(,\s+"use": "[^"]+")?\s+\}/g, (_, x, y, u) => `{ "x": ${x}, "y": ${y}${u ? u.replace(/\s+/g, " ") : ""} }`) + "\n";
const out: [string, string][] = [["interface.json", text(interfaceJson(key))], ["module.json", text(json)], ["module-parts.csv", partsCsv()], ["light-board.svg", lightBoard(lab)], ["driver-board.svg", driverBoard()], ["section.svg", section()], ["key-and-catch.svg", keyAndCatch(key.leant.leastGoldAtAnyLean)], ["circuit.svg", circuit(heat)], ["tool.svg", toolSheet()]];
if (process.argv.includes("--check")) { let ok = true; for (const [f, s] of out) { const same = (await Bun.file(join(import.meta.dir, f)).text().catch(() => "")) === s; console.log(`${f} ${same ? "reproduces" : "DIFFERS"}`); ok &&= same; } process.exit(ok ? 0 : 1); }
for (const [f, s] of out) await Bun.write(join(import.meta.dir, f), s);
