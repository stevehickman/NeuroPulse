#!/usr/bin/env bun
/**
 * Two-size study: can each helmet size deliver the energy the PBM protocols ask for? Notes and conclusions: energy.md.
 *
 *   bun hardware/design/checks/two-size/energy.ts                          # assumed ranges, or packing.json's counts if it has them
 *   bun hardware/design/checks/two-size/energy.ts --small 36 --large 46    # a count or a list for each: --small 35,40,44 (also --present)
 *
 * Reads only; writes nothing. The demand model is scripts/check-pbm-power.ts (NP-SES-PWR-001), imported, not copied. The heat model
 * is the uniform cell of scripts/check-thermal-sink.ts (NP-THERM-SINK-001 §8.1), re-solved for another tile count and exterior area.
 *
 * INFERENCES MADE HERE (no document states them):
 *  I-1  A zone keeps its share of the lattice, so a zone of n of today's 80 sockets has n x N/80 on a size with N sockets. Real zone
 *       lists cannot be written until the packing and REG-1 are done. Motor / SMA is one row across the head, so it scales with sqrt.
 *  I-2  Light across the gap is read from table T1 of ../coupling-report.md (DRAFT, another session's ray trace: bald scalp, bounces
 *       included, tile face sends back 40 %), interpolated at each region's AVERAGE gap. It is a model, not a measurement.
 *  I-3  The exterior that rejects heat scales with outside length x breadth, at today's shell-plus-stack thickness.
 * Every flux, voltage and wattage is a DESIGN TARGET: no emitter is selected (OI-HEXTILE-02).
 */
import { existsSync, readFileSync, readdirSync } from "fs";
import { join } from "path";

const ROOT = join(import.meta.dir, "../../../..");
process.chdir(ROOT); // the audit scripts read repository-relative paths
const { analyse, TILE_W, AVAILABLE_W } = await import(join(ROOT, "scripts/check-pbm-power.ts"));
const { THERMAL_BUDGET_W } = await import(join(ROOT, "scripts/pbm-model.ts"));
const sink = await import(join(ROOT, "scripts/check-thermal-sink.ts"));
const cell = await import(join(ROOT, "scripts/check-thermal-multitile.ts"));

const ACTIVE_CM2 = 10.61, TILE_CM2 = 13.86; // NP-HW-HEXTILE-001 §3
const FULL_MW = 403, FULL_1064 = 28; // §4.3.1, §4.3.2; hardware/profiles/hw-v1.json
const N80 = 80, FLOOR_J = 10; // NP-PWR-BUDGET-001 §3.4: at least 10 J/cm²
const ETA = (FULL_MW * ACTIVE_CM2) / 1000 / (TILE_W["660_808nm"] / 2); // optical W per rail W of one 660 or 808 channel
const CA = (nm: number) => (nm < 700 ? 1 : nm < 1050 ? 10 ** (0.002 * (nm - 700)) : 5); // NP-BIB-PBMIRR-001 §3.1, unverified (OI-BIBPBM-01)
const f = (x: number, d = 0) => x.toFixed(d), pad = (s: unknown, n: number) => String(s).padStart(n);
const head = (s: string) => console.log(`\n${s}\n${"-".repeat(Math.min(s.length, 150))}`);

// ── socket counts per size: command line, then packing.json, then a stated range ────────────────────────────────────────────────
/** 40 mm tiles that a real packing got into the shell (packing.ts --pack): fewest and most over its methods. */
function fromPacking(id: string): number[] | null {
  const p = join(ROOT, "hardware/design/checks/packing/packing.json");
  if (!existsSync(p)) return null;
  try {
    const z = JSON.parse(readFileSync(p, "utf8")).layouts?.[id]?.sizes?.["40"]; if (!z) return null;
    const n = ["rows", "symmetric", "free"].map((m) => z[m]?.n).filter((x) => typeof x === "number") as number[];
    return n.length ? [...new Set([Math.min(...n), Math.max(...n)])] : null;
  } catch { return null; } // the packing study may be writing the file
}
const arg = (k: string) => { const i = process.argv.indexOf(k); return i < 0 ? null : process.argv[i + 1]!.split(",").map(Number); };
const pick = (k: string, id: string, dflt: number[]): [number[], string] => { const a = arg(k); if (a) return [a, "command line"]; const p = fromPacking(id); return p ? [p, "packing.json"] : [dflt, "assumed: 80 % of area up to the area bound"]; };
const [SMALL, srcS] = pick("--small", "small60", [35, 44]);
const [LARGE, srcL] = pick("--large", "one99", [42, 53]);
const [REAL, srcR] = pick("--present", "present", [44]); // the present shell as it can really be filled; its best packing
console.log(`Sockets. Present shell, really: ${REAL.join(" to ")} (${srcR}). small60: ${SMALL.join(" to ")} (${srcS}). one99: ${LARGE.join(" to ")} (${srcL}). Today's map says ${N80}.`);

// ── protocols, read from the .npps files ───────────────────────────────────────────────────────────────────────────────────────
const DIR = "protocols/predefined";
const fld = (b: string, n: string) => new RegExp(`^\\s*${n}:\\s*([^\\n#]+)`, "m").exec(b)?.[1]?.trim();
const secs = (s?: string) => { const m = /^(\d+)\s*(m|s)/.exec(s ?? ""); return m ? Number(m[1]) * (m[2] === "m" ? 60 : 1) : 0; };
const zoneSize = new Map<string, number>([...readFileSync(join(DIR, "00-zones.npps"), "utf8").matchAll(/zone\s+"([^"]+)"\s*\{[\s\S]*?sockets:\s*\[([^\]]*)\]/g)].map((m) => [m[1]!, m[2]!.split(",").length]));
zoneSize.set("Frontal Left+Frontal Right", zoneSize.get("Frontal")!); // the midline sockets count once
type Block = { nm: number; ch1064: boolean; irr: number; asked: number; duty: number; onS: number; zone: string; n80: number; start: string; hz: number };
type P = { file: string; name: string; blocks: Block[]; durS: number };
const protos: P[] = [];
for (const file of readdirSync(DIR).sort()) {
  if (!file.endsWith(".npps") || file.startsWith("00-")) continue;
  const t = readFileSync(join(DIR, file), "utf8"), name = /protocol\s+"([^"]+)"/.exec(t)?.[1];
  const bodies = [...t.matchAll(/pbm_transcranial\s*\{([\s\S]*?)\n {4}\}/g)].map((m) => m[1]!.replace(/^\s*#.*$/gm, ""));
  if (!name || !bodies.length) continue;
  const durS = secs(/\n {4}duration:\s*(\S+)/.exec(t)?.[1]);
  protos.push({ file, name, durS, blocks: bodies.map((b) => {
    const nm = parseFloat(fld(b, "wavelength")!.replace(/"/g, "")), asked = parseFloat(fld(b, "irradiance")!), hz = parseFloat(fld(b, "frequency") ?? "0");
    const zone = [...(fld(b, "zones") ?? "").matchAll(/"([^"]+)"/g)].map((m) => m[1]!).join("+") || "operator";
    const on = secs(fld(b, "interval_on")), rep = parseInt(fld(b, "repeat") ?? "1") || 1;
    return { nm, ch1064: nm > 1000, asked, irr: nm > 1000 ? Math.min(asked, FULL_1064) : asked, hz, duty: hz === 0 ? 1 : parseFloat(fld(b, "duty_cycle") ?? "100") / 100, onS: on ? on * rep : durS, zone, n80: zoneSize.get(zone) ?? 0, start: fld(b, "start") ?? "0" };
  }) });
}
/** I-1: sockets of a zone on a size with N sockets. */
const zn = (zone: string, n80: number, N: number) => (n80 === 0 ? 0 : N === N80 ? n80 : Math.max(1, Math.round(zone === "Motor / SMA" ? n80 * Math.sqrt(N / N80) : (n80 * N) / N80)));
const blockW = (b: Block) => (b.ch1064 ? TILE_W["1064nm"] * (b.irr / FULL_1064) : (TILE_W["660_808nm"] / 2) * (b.irr / FULL_MW)) * b.duty;
/** Watts, tiles and hottest tile of the worst phase at N sockets. Blocks starting at different times are not summed (NP-SES-PWR-001 Rev 2). */
function demand(p: P, N: number) {
  let W = 0, n = 0, tile = 0;
  for (const st of new Set(p.blocks.map((b) => b.start))) {
    const zones = new Map<string, { n: number; w: number }>();
    for (const b of p.blocks.filter((x) => x.start === st)) { const z = zones.get(b.zone) ?? { n: zn(b.zone, b.n80, N), w: 0 }; z.w += blockW(b); zones.set(b.zone, z); }
    const zs = [...zones.values()], w = zs.reduce((a, z) => a + z.n * z.w, 0);
    if (w >= W) { W = w; n = zs.reduce((a, z) => a + z.n, 0); } tile = Math.max(tile, ...zs.map((z) => z.w));
  }
  return { W, n, tile, fits: Math.max(1, Math.floor(AVAILABLE_W / tile)) };
}
const zoneOf1 = (p: P) => p.blocks.filter((b) => b.zone === p.blocks[0]!.zone && b.start === p.blocks[0]!.start);
/** Scalp dose at one site as authored (first zone), J/cm², all wavelengths together. */
const dose = (p: P) => zoneOf1(p).reduce((a, b) => a + (b.irr * b.duty * b.onS) / 1000, 0);
const joules = (p: P, N: number) => p.blocks.reduce((a, b) => a + ((b.irr * b.duty * b.onS) / 1000) * ACTIVE_CM2 * zn(b.zone, b.n80, N), 0);
const avgRule = (p: P) => zoneOf1(p).reduce((a, b) => a + (b.irr * b.duty) / (200 * CA(b.nm)), 0);
const deliverable = (p: P) => p.blocks.every((b) => (b.nm >= 650 && b.nm < 680) || (b.nm >= 798 && b.nm <= 840) || b.ch1064); // default windows, NP-NPPS-REF-001 §4.1a

// ── 0. the check: this script against the printed table of NP-SES-PWR-001 §2, at 80 sockets ─────────────────────────────────────
head("0. Check against NP-SES-PWR-001 §2 (80 sockets): sockets, W per tile, watts, tiles at once");
const DOC: [string, number, number, number, number][] = [
  ["07-", 80, 20.0, 1600, 2], ["clinical-03", 71, 6.3, 447, 6], ["13-", 80, 5.0, 400, 8], ["02-", 80, 4.7, 375, 8], ["15-", 80, 4.7, 375, 8], ["01-", 71, 5.0, 355, 8], ["06-", 70, 5.0, 340, 8],
  ["14-", 70, 4.7, 318, 8], ["clinical-01-pbm-alzheimers-chun", 71, 2.3, 165, 17], ["clinical-05-pbm-anxiety-wang", 17, 9.6, 163, 4], ["08-", 37, 4.4, 162, 9], ["clinical-04-pbm-depression-schiffer", 20, 7.8, 155, 5],
  ["05-", 37, 4.1, 150, 9], ["03-", 33, 3.8, 124, 10], ["04-", 17, 6.3, 107, 6], ["clinical-02", 37, 2.2, 82, 18], ["clinical-01-pbm-alzheimers-woz", 71, 0.9, 67, 42], ["clinical-06", 71, 0.7, 48, 58],
  ["clinical-04-pbm-depression-cassano", 37, 1.1, 41, 35], ["clinical-05-pbm-anxiety-maiello", 37, 0.9, 34, 42], ["clinical-08", 7, 3.1, 22, 12]];
const keep = console.error; console.error = () => {}; const audit = analyse(); console.error = keep;
let same = 0;
for (const [k, s, wt, w, c] of DOC) {
  const p = protos.find((x) => x.file.startsWith(k))!, d = demand(p, N80), a = audit.find((x: any) => x.file === p.file)!;
  const ok = d.n === s && Math.abs(d.tile - wt) < 0.051 && Math.abs(d.W - w) <= 1 && d.fits === c && Math.abs(d.W - a.requiredW) < 0.01;
  same += ok ? 1 : 0; if (!ok) console.log(`  DIFFERS ${p.name}: here ${d.n} ${f(d.tile, 2)} ${f(d.W, 1)} ${d.fits}; document ${s} ${wt} ${w} ${c}; audit ${f(a.requiredW, 1)}`);
}
console.log(`  ${same} of ${DOC.length} rows reproduce the printed table and the live audit.`);
if (same !== DOC.length) process.exitCode = 1;

// ── 1. power ────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
const COLS: [string, number][] = [["map 80", N80], [`present ${REAL.at(-1)}`, REAL.at(-1)!], ...SMALL.map((n): [string, number] => [`small ${n}`, n]), ...LARGE.map((n): [string, number] => [`large ${n}`, n])];
const NS = COLS.map((c) => c[1]), col = (_: number, i: number) => COLS[i]![0], areaAt = (i: number) => (i < 2 ? area.today : i < 2 + SMALL.length ? area.small : area.large);
const rows = protos.filter(deliverable).filter((p) => p.blocks[0]!.zone !== "operator").sort((a, b) => demand(b, N80).W - demand(a, N80).W);
head(`1. Power: sockets / watts (times the ${AVAILABLE_W} W budget). "Fits to" = most sockets on the helmet at which the zone fits ${AVAILABLE_W} W, then ${THERMAL_BUDGET_W} W`);
console.log("protocol".padEnd(40) + pad("W/tile", 7) + pad("at once", 8) + NS.map((N, i) => pad(col(N, i), 18)).join("") + pad("fits to", 12));
const fitsTo = (p: P, B: number) => { let k = 0; for (let N = 1; N <= N80; N++) if (demand(p, N).W <= B) k = N; return k; };
for (const p of rows) {
  const d = demand(p, N80);
  console.log(p.name.slice(0, 39).padEnd(40) + pad(f(d.tile, 1), 7) + pad(d.fits, 8) + NS.map((N) => { const e = demand(p, N); return pad(`${e.n} / ${f(e.W)} (${f(e.W / AVAILABLE_W, 1)}x)`, 18); }).join("") + pad(`${fitsTo(p, AVAILABLE_W)}, ${fitsTo(p, THERMAL_BUDGET_W)}`, 12));
}
for (const B of [AVAILABLE_W, THERMAL_BUDGET_W]) console.log(`Within ${B} W: ` + NS.map((N, i) => `${col(N, i)}: ${rows.filter((p) => demand(p, N).W <= B).length} of ${rows.length}`).join("; "));

head("2. Session length if the zone is lit in groups so that every site keeps its dose (authored length x groups)");
console.log("protocol".padEnd(40) + pad("authored", 9) + NS.map((N, i) => pad(col(N, i), 14)).join(""));
const mins = (s: number) => (s < 5400 ? `${f(s / 60)} min` : `${f(s / 3600, 1)} h`);
for (const p of rows) console.log(p.name.slice(0, 39).padEnd(40) + pad(mins(p.durS), 9) + NS.map((N) => { const e = demand(p, N); return pad(mins(p.durS * Math.ceil(e.n / e.fits)), 14); }).join(""));

// ── 3. dose per area against total joules ───────────────────────────────────────────────────────────────────────────────────────
head("3. Dose per cm², total light, and what the trial gave. Total = dose x 10.61 cm² active field x sockets, if power were unlimited");
const TRIAL: Record<string, [number, string]> = { // totals stated by, or worked out from, docs/pbm_neuro_protocols.md
  "clinical-01-pbm-alzheimers-chun": [4400, "stated"], "clinical-01-pbm-alzheimers-wozniak": [180, "150 mW x 20 min"], "clinical-02-pbm-mci": [240, "400 mW x 10 min"],
  "04-memory-boost": [816, "stated, one site"], "clinical-04-pbm-depression-schiffer": [300, "60 J/cm² x 2.5 cm² x 2, secondary source"], "clinical-05-pbm-anxiety-wang": [233.7, "297.6 J/cm² x 0.785 cm²"] };
console.log("protocol".padEnd(40) + pad("J/cm²", 7) + pad("avg rule", 9) + NS.map((N, i) => pad(col(N, i), 11)).join("") + pad("40 W gives", 11) + pad("trial J", 9) + pad("tiles for it", 13));
for (const p of rows) {
  const t = TRIAL[p.file.replace(".npps", "")], on = Math.max(...p.blocks.map((b) => b.onS)) * new Set(p.blocks.map((b) => b.start)).size, eta = p.blocks[0]!.ch1064 ? (FULL_1064 * ACTIVE_CM2) / 1000 / TILE_W["1064nm"] : ETA;
  console.log(p.name.slice(0, 39).padEnd(40) + pad(f(dose(p), 1), 7) + pad(f(avgRule(p), 2), 9) + NS.map((N) => pad(f(joules(p, N) / 1000, 1) + " kJ", 11)).join("") + pad(f((AVAILABLE_W * eta * on) / 1000, 1) + " kJ", 11) + pad(t ? f(t[0]) : "-", 9) + pad(t ? f(t[0] / (dose(p) * ACTIVE_CM2), 1) : "-", 13));
}
console.log("For the two 1064 nm rows the dose is what the 28 mW/cm² channel gives, not what the file asks.");

head(`4. If the whole zone is lit together and dimmed until it fits ${AVAILABLE_W} W: J/cm² per site in the authored time (floor ${FLOOR_J}, NP-PWR-BUDGET-001 §3.4)`);
console.log("protocol".padEnd(40) + pad("authored", 9) + NS.map((N, i) => pad(col(N, i), 11)).join("") + pad("small, 28 W", 12));
for (const p of rows) { const g = (N: number, B: number) => f(dose(p) * Math.min(1, B / demand(p, N).W), 1); console.log(p.name.slice(0, 39).padEnd(40) + pad(f(dose(p), 1), 9) + NS.map((N) => pad(g(N, AVAILABLE_W), 11)).join("") + pad(g(SMALL[0]!, THERMAL_BUDGET_W), 12)); }

head("5. Whole vault lit at once at 40 W: average irradiance on the lit field, and dose in 20 minutes");
for (const [i, N] of NS.entries()) { const e = (AVAILABLE_W * ETA * 1000) / (N * ACTIVE_CM2); console.log(`  ${col(N, i).padEnd(9)} ${pad(f(e, 1), 5)} mW/cm²  ${pad(f(e * 1.2, 1), 5)} J/cm²   at ${THERMAL_BUDGET_W} W: ${f((e * THERMAL_BUDGET_W) / AVAILABLE_W, 1)} mW/cm², ${f((e * 1.2 * THERMAL_BUDGET_W) / AVAILABLE_W, 1)} J/cm²`); }
console.log(`  40 W is ${f(AVAILABLE_W * ETA, 1)} W of light (efficiency ${f(100 * ETA, 1)} %; NP-PWR-BUDGET-001 §3.7 says 13 to 14 W).`);

// ── 6. gap ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
head("6. Gap from shell to scalp and the light that arrives (I-2), averages for people who can wear the size");
const HF = JSON.parse(readFileSync("hardware/design/checks/headfit.json", "utf8")).shells;
const pr = HF.present.pooled, sm = HF.small60.pooled, tw = HF.two.pooled, wS = sm.pass[0], wT = tw.pass[0];
const rest = (a: number, b: number) => (a * wT - b * wS) / (wT - wS); // the two-size pool less its small wearers
const T1: [number, number, number][] = [[1, 114, 115], [2, 105, 108], [3, 98, 103], [5, 86, 95], [8, 72, 86], [10, 64, 81], [12, 57, 77], [15, 48, 71], [20, 37, 63]]; // gap mm, one tile %, seven tiles %
const light = (g: number, c: 1 | 2) => { const i = Math.max(1, T1.findIndex((r) => r[0] >= g)), l = T1[i - 1]!, r = T1[i]!; return l[c] + ((g - l[0]) * (r[c] - l[c])) / (r[0] - l[0]); };
const gaps: [string, number, number[], number][] = [["present shell", pr.meanGap, pr.region, pr.scalpAreaCm2], ["small60", sm.meanGap, sm.region, sm.scalpAreaCm2], ["one99, the rest", rest(tw.meanGap, sm.meanGap), tw.region.map((x: number, i: number) => rest(x, sm.region[i])), rest(tw.scalpAreaCm2, sm.scalpAreaCm2)]];
console.log("".padEnd(18) + ["mean", "front", "crown", "sides", "rear"].map((x) => pad(x, 20)).join("") + pad("scalp cm²", 11) + "   (gap mm: one tile % / seven tiles % of face output)");
for (const [n, m, r, s] of gaps) console.log(n.padEnd(18) + [m, ...r].map((g) => pad(`${f(g, 1)}: ${f(light(g, 1))} / ${f(light(g, 2))} %`, 20)).join("") + pad(f(s), 11));
for (const [n, , r] of gaps) { const far = Math.max(...r), near = Math.min(...r); console.log(`  ${n}: 322.4 mW/cm² authored over a large zone arrives as ${f((322.4 * light(near, 2)) / 100)} at the closest region and ${f((322.4 * light(far, 2)) / 100)} at the farthest. Driven up so that the farthest gets 322.4, a spot 1 mm away gets ${f((322.4 * 115) / light(far, 2))} (peak ceiling 400).`); }
console.log("  Ceilings at a 1 mm spot, where bounces make the scalp figure 115 % of the face figure: " + rows.filter((p) => avgRule(p) <= 1 && (avgRule(p) * 1.15 > 1 || Math.max(...p.blocks.map((b) => b.irr)) * 1.15 > 400)).map((p) => `${p.name} average rule ${f(avgRule(p), 2)} becomes ${f(avgRule(p) * 1.15, 2)}`).join("; "));

// ── 7. heat ─────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
head("7. Heat: most PBM watts with every tile lit equally and the tile face at 42 °C (NP-THERM-SINK-001 network)");
/** Most watts with n of N tiles lit equally. spread = false: each lit tile has only its own patch of skin (no spreading at all).
 *  spread = true: the whole skin is one temperature (a perfect spreader). The real shell lies between; with n = N they are the same. */
function wattsAt42(n: number, N: number, aExt: number, amb: number, spread = true): number {
  const A = cell.TILE_AREA, idle = spread ? N - n : 0, skin = spread ? aExt : (n * aExt) / N, k = 9; // nodes: lit J F S C, idle J F S C, skin
  const face = (q: number) => {
    const M = Array.from({ length: k }, () => new Array(k + 1).fill(0)), link = (i: number, j: number, g: number) => { M[i]![i] += g; M[j]![j] += g; M[i]![j] -= g; M[j]![i] -= g; }, to = (i: number, g: number, T: number) => { M[i]![i] += g; M[i]![k] += g * T; };
    for (const [o, m] of [[0, n], [4, idle || 1e-9]] as const) { const S = A * m; link(o, o + 1, S / cell.R_JF); link(o + 1, o + 2, S / cell.R_FS); to(o + 2, S / cell.R_SC, cell.T_CORE); link(o, o + 3, S / cell.R_GAP_STAGNANT); link(o + 3, 8, S / sink.R_SOLID_OUT); link(o, 8, S / cell.R_VIA); }
    to(8, skin * sink.H_EXT_SPEC, amb); M[0]![k] += q * n;
    for (let c = 0; c < k; c++) for (let r = 0; r < k; r++) if (r !== c) { const z = M[r]![c] / M[c]![c]; for (let j = c; j <= k; j++) M[r]![j] -= z * M[c]![j]; }
    return M[1]![k] / M[1]![1];
  };
  const f0 = face(0), f1 = face(cell.heatW(1)); return Math.max(0, (n * (cell.FACE_LIMIT - f0)) / (f1 - f0));
}
const OUT = (L: number, B: number) => (L + 285 - 218) * (B + 229 - 186), A0 = sink.A_EXT_EFF; // outside sizes 285 x 229 mm: headfit.ts SENS
const area = { today: A0, small: (A0 * OUT(195, 156)) / OUT(218, 186), large: (A0 * OUT(214, 167)) / OUT(218, 186) };
console.log(`  check, today 80 sockets: ${f(wattsAt42(80, 80, A0, 25), 1)} W at 25 °C and ${f(wattsAt42(80, 80, A0, 35), 1)} W at 35 °C (NP-THERM-SINK-001 §8.1: 30.5 and 17.5)`);
for (const [i, N] of NS.entries()) { const a = areaAt(i); console.log(`  ${col(N, i).padEnd(9)} exterior ${f(a * 1e4)} cm²: ${f(wattsAt42(N, N, a, 25), 1)} W at 25 °C, ${f(wattsAt42(N, N, a, 30), 1)} at 30, ${f(wattsAt42(N, N, a, 35), 1)} at 35; ${f(wattsAt42(N, N, a, 25) / N, 2)} W per tile at 25 °C`); }
console.log(`  One tile alone: 1.3 W bare shell, 2.4 W with a 100 µm graphite spreader (NP-THERM-SINK-001 §8.1, N = 1, 25 °C, today's shell). Protocols above 2.4 W per tile: ${rows.filter((p) => demand(p, N80).tile > 2.4).length} of ${rows.length}, at any size.`);
console.log(`  check of the two bounds, today, 25 °C (NP-THERM-SINK-001 §8.1 gives 4.6 bare and 8.8 with graphite at 6 tiles, 12.0 and 17.2 at 20): 6 tiles ${f(wattsAt42(6, 80, A0, 25, false), 1)} to ${f(wattsAt42(6, 80, A0, 25), 1)} W; 20 tiles ${f(wattsAt42(20, 80, A0, 25, false), 1)} to ${f(wattsAt42(20, 80, A0, 25), 1)} W`);
console.log("  Watts the zone needs / watts heat allows (no spreading to perfect spreading), whole zone lit, 25 °C. ok = passes with no spreading, spreader = passes only with some, NO = fails even with perfect spreading");
for (const p of rows) console.log("  " + p.name.slice(0, 37).padEnd(38) + NS.map((N, i) => { const A = areaAt(i), e = demand(p, N), lo = wattsAt42(e.n, N, A, 25, false), hi = wattsAt42(e.n, N, A, 25); return pad(`${f(e.W)} / ${f(lo)}-${f(hi)} ${e.W <= lo ? "ok" : e.W <= hi ? "spreader" : "NO"}`, 20); }).join(""));

// ── 8. what is refused today, whatever the size ─────────────────────────────────────────────────────────────────────────────────
head("8. Failures that exist today at 80 sockets, before any size question");
const clinS = protos.filter((p) => p.blocks[0]!.zone === "operator");
const why = (p: P) => [!deliverable(p) && "no channel for its wavelength", p.blocks.some((b) => b.asked > b.irr) && "1064 nm channel gives 28 mW/cm²", deliverable(p) && p.blocks[0]!.zone !== "operator" && demand(p, N80).W > AVAILABLE_W && `power ${f(demand(p, N80).W)} W`, avgRule(p) > 1 && `average rule ${f(avgRule(p), 2)}`, p.blocks.some((b) => b.hz === 0) && "continuous light refused by the 25 % duty cap"].filter(Boolean);
for (const p of [...rows, ...clinS, ...protos.filter((x) => !deliverable(x))]) console.log(`  ${p.name.slice(0, 44).padEnd(45)} ${why(p).join("; ") || "none of these"}`);
console.log(`  With at least one: ${protos.filter((p) => why(p).length).length} of ${protos.length}. Power: ${protos.filter((p) => why(p).some((x) => String(x).startsWith("power"))).length}. Duty cap: ${protos.filter((p) => p.blocks.some((b) => b.hz === 0)).length}.`);

// ── 9. electrical ───────────────────────────────────────────────────────────────────────────────────────────────────────────────
head("9. tDCS charge per session on the 25 cm² pad (hw-v1.json) against 150 mC/cm²: the helmet size does not enter; the pad area does");
for (const file of readdirSync(DIR).sort()) {
  const t = readFileSync(join(DIR, file), "utf8"), b = /\n {4}tdcs\s*\{([\s\S]*?)\n {4}\}/.exec(t)?.[1]; if (!b) continue;
  const mA = parseFloat(fld(b, "intensity")!), s = secs(fld(b, "interval_on")) || secs(/\n {4}duration:\s*(\S+)/.exec(t)?.[1]);
  console.log(`  ${file.replace(".npps", "").padEnd(34)} ${mA} mA x ${s / 60} min = ${f((mA * s) / 25)} mC/cm²; smallest pad that passes ${f((mA * s) / 150, 1)} cm²`);
}

// ── 10. trial-sized zones ───────────────────────────────────────────────────────────────────────────────────────────────────────
head("10. The same doses on trial-sized zones: 2 tiles at each 10-20 site (OI-SESPWR-01), 9 tiles for Chun's 4,400 J. Same count on both sizes");
const TS: [string, number][] = [["clinical-01-pbm-alzheimers-chun", 9], ["clinical-02", 4], ["clinical-04-pbm-depression-cassano", 4], ["clinical-05-pbm-anxiety-maiello", 4], ["clinical-04-pbm-depression-schiffer", 2], ["clinical-05-pbm-anxiety-wang", 1]];
for (const [k, n] of TS) { const p = protos.find((x) => x.file.startsWith(k))!, w = demand(p, N80).tile, h = ([["small", area.small, SMALL.at(-1)!], ["large", area.large, LARGE.at(-1)!]] as const).map(([z, A, N]) => `${z} heat allows ${f(wattsAt42(n, N, A, 25, false), 1)} to ${f(wattsAt42(n, N, A, 25), 1)} W`); console.log(`  ${p.name.slice(0, 44).padEnd(45)} ${n} tiles x ${f(w, 2)} = ${pad(f(n * w, 1), 4)} W, ${f((n * dose(p) * ACTIVE_CM2) / 1000, 1)} kJ; ${h.join("; ")}`); }
