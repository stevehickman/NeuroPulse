#!/usr/bin/env bun
/**
 * check-prediction-catalogue.ts — every fault the app shows as a prediction is a reminder by the reminder engine's rules
 * (NP-SW-001 §6.3.11, SWR-PF-03 (e); CLAUDE.md §5.2; OI-PRIV-126).
 *
 * The fleet sends a part and a fault by name. The app shows one only if the catalogue has a row for it, and the row is where
 * the rules live, so this holds each row to them:
 *
 *   P1  The class is performance-critical or comfort/longevity. A prediction is never safety-critical (the user's answer Q1 A,
 *       2026-12-29): a server-sent block would make baseline safety depend on registering a helmet and having reports on.
 *       The enum has those two classes and no other, with the snooze limits of CLAUDE.md §5.2, 3 and 5.
 *   P2  The row names at least one condition, and each is one the app reads from the helmet (READABLE_CONDITIONS). A
 *       reminder carries the data that triggered it, and that data is the helmet's own measurement, never the fleet's.
 *   P3  Both names are keys of every locale file, and the UI's PREDICTION_NAMES has a resource for each.
 *   P4  The part and fault types fit the fleet schema's columns (24 and 64 printable ASCII characters), and no two rows are for
 *       one part and fault.
 *   P5  Every row was read. A row is written on one line as
 *       CataloguedFault("PART", "fault", PredictionClass.X, "PART_KEY", "FAULT_KEY", listOf("condition", …)),
 *       and one this cannot read fails rather than being passed over.
 *
 * The catalogue may be empty, and is printed as empty: the app then shows no prediction.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-prediction-catalogue.ts --self-test
 * CI-Scans: every row of the prediction catalogue and the reminder classes in the shared Kotlin core, against the locale files and the UI's name table
 * CI-Scan-Paths: common/core/** locales/** app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/PredictedFaults.kt
 */
import { mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from "fs";
import { dirname, join } from "path";
import { tmpdir } from "os";

const CATALOGUE = "common/core/src/commonMain/kotlin/life/neurone/core/prediction/PredictionCatalogue.kt";
const NAMES = "app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/PredictedFaults.kt";
const CLASSES: Record<string, number> = { PERFORMANCE_CRITICAL: 3, COMFORT_LONGEVITY: 5 };

interface Row { part: string; fault: string; cls: string; partKey: string; faultKey: string; conditions: string[] }

const code = (text: string) => text.replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/[^\n]*/g, "");
const strings = (text: string) => [...text.matchAll(/"([^"\\]*)"/g)].map((m) => m[1]!);

/** The text between the parentheses that open at `from`. */
function inside(text: string, from: number): string {
  let depth = 0;
  for (let i = from; i < text.length; i++) {
    if (text[i] === "(") depth++;
    if (text[i] === ")" && --depth === 0) return text.slice(from + 1, i);
  }
  throw new Error("unbalanced parentheses");
}

function listAfter(src: string, declaration: RegExp, what: string): string {
  const m = declaration.exec(src);
  if (!m) throw new Error(`${what} was not found`);
  return inside(src, m.index + m[0].length - 1);
}

export function audit(root: string): { rows: Row[]; violations: string[] } {
  const v: string[] = [];
  const rows: Row[] = [];
  const src = code(readFileSync(join(root, CATALOGUE), "utf8"));

  const cls = /enum class PredictionClass\(val maxSnooze: Int\)\s*\{([^}]*)\}/.exec(src);
  if (!cls) throw new Error("the enum PredictionClass was not found");
  const declared = Object.fromEntries([...cls[1]!.matchAll(/(\w+)\((\d+)\)/g)].map((m) => [m[1]!, Number(m[2])]));
  if (JSON.stringify(Object.entries(declared).sort()) !== JSON.stringify(Object.entries(CLASSES).sort())) {
    v.push(`P1: PredictionClass is ${JSON.stringify(declared)}; a prediction has the classes ${JSON.stringify(CLASSES)} and no other (never safety-critical)`);
  }

  const readable = strings(listAfter(src, /val READABLE_CONDITIONS: List<String> = listOf\(/, "READABLE_CONDITIONS"));
  const body = listAfter(src, /val rows: List<CataloguedFault> = listOf\(/, "the catalogue's rows");
  const S = `"([^"\\\\]*)"`;
  const ROW = new RegExp(`^CataloguedFault\\(${S}, ${S}, PredictionClass\\.(\\w+), ${S}, ${S}, listOf\\(([^()]*)\\)\\),?$`);
  for (const line of body.split("\n").map((l) => l.trim()).filter(Boolean)) {
    const m = ROW.exec(line);
    if (!m) { v.push(`P5: not a row this can read: ${line}`); continue; }
    rows.push({ part: m[1]!, fault: m[2]!, cls: m[3]!, partKey: m[4]!, faultKey: m[5]!, conditions: strings(m[6]!) });
  }

  const locales = readdirSync(join(root, "locales")).filter((f) => f.endsWith(".json") && !f.startsWith("_"));
  const keys = locales.map((f) => [f, new Set(Object.keys(JSON.parse(readFileSync(join(root, "locales", f), "utf8"))))] as const);
  const names = new Map(
    [...listAfter(code(readFileSync(join(root, NAMES), "utf8")), /val PREDICTION_NAMES: Map<String, StringResource> = mapOf\(/, "PREDICTION_NAMES")
      .matchAll(/"([^"]+)"\s+to\s+Res\.string\.(\w+)/g)].map((m) => [m[1]!, m[2]!]),
  );
  const seen = new Set<string>();
  for (const r of rows) {
    const at = `${r.part} ${r.fault}`;
    if (!(r.cls in CLASSES)) v.push(`P1: ${at} has the class ${r.cls}, which a prediction may not have`);
    if (r.conditions.length === 0) v.push(`P2: ${at} names no condition of the helmet, so its reminder would carry no measured data`);
    for (const c of r.conditions) if (!readable.includes(c)) v.push(`P2: ${at} rests on "${c}", which the app does not read from the helmet (READABLE_CONDITIONS)`);
    for (const key of [r.partKey, r.faultKey]) {
      for (const [f, has] of keys) if (!has.has(key)) v.push(`P3: ${at} is named by ${key}, which locales/${f} does not have`);
      if (names.get(key) !== key.toLowerCase()) v.push(`P3: ${at} is named by ${key}, which PREDICTION_NAMES does not give Res.string.${key.toLowerCase()}`);
    }
    for (const [what, text, max] of [["part type", r.part, 24], ["fault type", r.fault, 64]] as const) {
      if (!new RegExp(`^[ -~]{1,${max}}$`).test(text)) v.push(`P4: the ${what} "${text}" is not 1 to ${max} printable ASCII characters`);
    }
    if (seen.has(at)) v.push(`P4: two rows are for ${at}`);
    seen.add(at);
  }
  return { rows, violations: v };
}

if (process.argv.includes("--self-test")) {
  const box = mkdtempSync(join(tmpdir(), "np-prediction-"));
  const failures: string[] = [];
  let n = 0;
  // Split, so check-locale-strings.ts does not read the fixtures' names as references to real keys.
  const RES = ["Res", "string", ""].join(".");
  interface Tree { row?: string; classes?: string; readable?: string; names?: string; locale?: Record<string, string>; other?: Record<string, string> }
  const ROW = `CataloguedFault("SUPERCAP", "capacitance_low", PredictionClass.PERFORMANCE_CRITICAL, "P_CAP", "F_LOW", listOf("capacitance")),`;
  const build = (t: Tree): string => {
    const root = join(box, `t${n++}`);
    const put = (rel: string, body: string) => { mkdirSync(dirname(join(root, rel)), { recursive: true }); writeFileSync(join(root, rel), body); };
    const words = { P_CAP: "x", F_LOW: "y" };
    put(CATALOGUE, `/** CataloguedFault("IN_A_COMMENT") */\nenum class PredictionClass(val maxSnooze: Int) {\n    ${t.classes ?? "PERFORMANCE_CRITICAL(3),\n    COMFORT_LONGEVITY(5),"}\n}\n` +
      `object PredictionCatalogue {\n    val rows: List<CataloguedFault> = listOf(\n        ${t.row ?? ROW}\n    )\n}\nval READABLE_CONDITIONS: List<String> = listOf(${t.readable ?? '"capacitance"'})\n`);
    put(NAMES, `internal val PREDICTION_NAMES: Map<String, StringResource> = mapOf(${t.names ?? `"P_CAP" to ${RES}p_cap, "F_LOW" to ${RES}f_low`})\n`);
    put("locales/en.json", JSON.stringify(t.locale ?? words));
    put("locales/ar.json", JSON.stringify(t.other ?? words));
    put("locales/_metadata.json", "{}");
    return root;
  };
  const expect = (label: string, t: Tree, needle: string | null) => {
    let found: string[];
    try { found = audit(build(t)).violations; } catch (e) { found = [`threw: ${(e as Error).message}`]; }
    if (needle === null ? found.length > 0 : !found.some((x) => x.includes(needle))) failures.push(`${label}: wanted ${needle ?? "no violation"}, got ${JSON.stringify(found)}`);
  };
  expect("a good row", {}, null);
  expect("an empty catalogue", { row: "" }, null);
  expect("a safety-critical row", { row: ROW.replace("PERFORMANCE_CRITICAL", "SAFETY_BLOCKING") }, "P1: SUPERCAP");
  expect("a safety-critical class", { classes: "SAFETY_BLOCKING(0),\n    PERFORMANCE_CRITICAL(3),\n    COMFORT_LONGEVITY(5)," }, "P1: PredictionClass");
  expect("a longer snooze", { classes: "PERFORMANCE_CRITICAL(4),\n    COMFORT_LONGEVITY(5)," }, "P1: PredictionClass");
  expect("no condition", { row: ROW.replace('"capacitance"', "") }, "P2: SUPERCAP capacitance_low names no condition");
  expect("a condition nothing reads", { readable: "" }, "does not read from the helmet");
  expect("a name missing from one locale", { other: { P_CAP: "x" } }, "locales/ar.json does not have");
  expect("a name the UI has no words for", { names: `"P_CAP" to ${RES}p_cap` }, "PREDICTION_NAMES");
  expect("a name given another string", { names: `"P_CAP" to ${RES}f_low, "F_LOW" to ${RES}f_low` }, `${RES}p_cap`);
  expect("a part type the fleet cannot send", { row: ROW.replace("SUPERCAP", "S".repeat(25)) }, "P4: the part type");
  expect("two rows for one fault", { row: `${ROW}\n        ${ROW}` }, "P4: two rows");
  expect("a row in another shape", { row: ROW.replace("listOf(", "conditionsOf(") }, "P5:");
  rmSync(box, { recursive: true, force: true });
  if (failures.length) {
    failures.forEach((f) => console.error(`  ${f}`));
    console.error("check-prediction-catalogue self-test: FAIL");
    process.exit(1);
  }
  console.log(`check-prediction-catalogue self-test: ${n} trees, P1 to P5 each shown to fire`);
  process.exit(0);
}

const { rows, violations } = audit(join(import.meta.dir, ".."));
console.log(`scanned: ${Object.keys(CLASSES).length} reminder class(es) and ${rows.length} catalogue row(s)${rows.length === 0 ? " — the app shows no prediction (OI-PRIV-126)" : ""}`);
if (violations.length) {
  violations.forEach((x) => console.error(`  ${x}`));
  console.error("check-prediction-catalogue: FAIL");
  process.exit(1);
}
console.log("check-prediction-catalogue: ok");
