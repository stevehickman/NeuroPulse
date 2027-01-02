/**
 * Validates parts-register.csv and prints the summary used in parts-register.md.
 *
 *   bun hardware/design/parts/parts-register.ts           print the errors, the mismatches and the summary
 *   bun hardware/design/parts/parts-register.ts --check   the same checks, and the summary in the .md must match; exit 1 on any error
 *
 * The CSV is edited by hand. This script never writes a file.
 */
import { readFileSync, readdirSync } from "node:fs";
import { join } from "node:path";

const HERE = import.meta.dir, DESIGN = join(HERE, ".."), REPO = join(HERE, "../../..");
const text = (p: string) => readFileSync(p, "utf8");
const errors: string[] = [];
const err = (m: string) => errors.push(m);

/** Reads quoted CSV into rows of cells. */
function parseCsv(s: string): string[][] {
  const out: string[][] = []; let row: string[] = [], cell = "", quoted = false;
  for (let i = 0; i < s.length; i++) {
    const c = s[i];
    if (quoted) { if (c !== '"') cell += c; else if (s[i + 1] === '"') { cell += '"'; i++; } else quoted = false; }
    else if (c === '"') quoted = true;
    else if (c === ",") { row.push(cell); cell = ""; }
    else if (c === "\n") { row.push(cell); out.push(row); row = []; cell = ""; }
    else if (c !== "\r") cell += c;
  }
  if (cell || row.length) { row.push(cell); out.push(row); }
  return out;
}
const list = (s: string) => s.split(";").map((x) => x.trim()).filter(Boolean);

// ── inputs ──────────────────────────────────────────────────────────────────
const COLUMNS = ["part_id", "assembly", "sub_assembly", "item", "tier", "qty_per_helmet", "qty_basis", "status", "candidate", "candidate_row", "candidate_rating", "alternative", "alternative_row", "material_or_package", "mass_g_per_helmet", "source", "has_id", "has_test", "open_item", "artifact", "nets_interface", "cad_id", "notes"] as const;
type Part = Record<(typeof COLUMNS)[number], string>;
const csvText = text(join(HERE, "parts-register.csv"));
const [head, ...body] = parseCsv(csvText);
if (head.join() !== COLUMNS.join()) err(`header is not the expected ${COLUMNS.length} columns`);
body.forEach((r, i) => { if (r.length !== COLUMNS.length) err(`line ${i + 2}: ${r.length} columns, expected ${COLUMNS.length}`); });
const parts = body.map((r) => Object.fromEntries(COLUMNS.map((c, i) => [c, r[i] ?? ""])) as Part);

/** Candidate files. A reference is a file letter and the slot, for example "E T-U4". The name picks the row, so added rows move nothing. */
const candidates = { E: parseCsv(text(join(HERE, "electronic-candidates.csv"))), M: parseCsv(text(join(HERE, "mechanical-candidates.csv"))) };
const nets = ["nets.csv", "split-nets.csv"].flatMap((f) => parseCsv(text(join(DESIGN, "interfaces", f))).slice(1)).filter((r) => r.length > 1);
const bench = parseCsv(text(join(DESIGN, "test/bench-matrix.csv"))).slice(1).filter((r) => r.length > 1);
const boards = JSON.parse(text(join(DESIGN, "interfaces/board-envelopes.json"))).controllers as { sockets: number[] }[];
/** The standard fit is the socket list in layout34.md §4, which the principal confirmed as sockets 1-15, 18, 19 and 26-28. */
const SOCKETS = boards.reduce((n, b) => n + b.sockets.length, 0), TILES = 20, BOARDS = boards.length;

// ── row checks ──────────────────────────────────────────────────────────────
const STATUS = ["decided", "candidate", "no candidate", "undesigned"];
const TIERS = ["T1", "T1 accessory", "T1 option", "Not fitted", "Tester", "Depot", "T2"];
const HAS_ID = ["yes", "recommended", "type only", "no", "with its assembly"];
const RATINGS = ["GOOD", "POSSIBLE", "LEAD", "FAILS", "NONE"];
const seenIds = new Set<string>(), seenItems = new Set<string>(), usedSlots = new Set<string>(), usedBench = new Set<string>();
const benchIds = new Set(bench.map((r) => r[0]));

/** Checks one candidate reference and gives back its rating. */
function reference(p: Part, name: string, ref: string): string | undefined {
  const m = /^([EM]) (\S+)$/.exec(ref);
  const inSlot = m ? candidates[m[1] as "E" | "M"].filter((r) => r[0] === m[2]) : [];
  const row = name ? inSlot.find((r) => name === r[4] || name.startsWith(`${r[4]} (`)) : inSlot.find((r) => r[11].startsWith("NONE"));
  if (!m || !row) { err(`${p.part_id}: no row "${name}" in slot "${ref}"`); return; }
  const rating = RATINGS.find((r) => row[11].startsWith(r));
  usedSlots.add(m[2]);
  return rating ?? "NOT RATED";
}

for (const p of parts) {
  const id = p.part_id, key = `${p.assembly}/${p.item}`;
  if (!/^PR-\d{4}$/.test(id)) err(`${id}: bad part_id`);
  if (seenIds.has(id)) err(`${id}: used twice`); seenIds.add(id);
  if (seenItems.has(key)) err(`${id}: "${key}" appears twice`); seenItems.add(key);
  for (const c of ["assembly", "sub_assembly", "item", "qty_per_helmet", "qty_basis", "source", "has_test"] as const) if (!p[c]) err(`${id}: ${c} is empty`);
  if (!STATUS.includes(p.status)) err(`${id}: status "${p.status}"`);
  if (!TIERS.includes(p.tier)) err(`${id}: tier "${p.tier}"`);
  if (!HAS_ID.includes(p.has_id)) err(`${id}: has_id "${p.has_id}"`);

  const rating = p.candidate_row ? reference(p, p.candidate, p.candidate_row) : undefined;
  if ((rating ?? "") !== p.candidate_rating) err(`${id}: candidate_rating is "${p.candidate_rating}", the row says "${rating ?? ""}"`);
  if (p.status === "candidate" && !["GOOD", "POSSIBLE", "LEAD"].includes(rating ?? "")) err(`${id}: status candidate, but its row is rated ${rating}`);
  if (p.status === "no candidate" && rating && rating !== "NONE") err(`${id}: status no candidate, but it names a ${rating} row`);
  if (p.alternative_row) { const r = reference(p, p.alternative, p.alternative_row); if (r === "FAILS" || r === "NONE") err(`${id}: the alternative is rated ${r}`); }

  // Quantities: "N … × M" multiplies out, and tiles and boards follow the layout.
  if (p.qty_per_helmet !== "not set") {
    if (!/^\d+$/.test(p.qty_per_helmet)) err(`${id}: quantity "${p.qty_per_helmet}"`);
    const qty = Number(p.qty_per_helmet), product = /^(\d+) [^×;]*× (\d+)( tiles| sockets| boards)?/.exec(p.qty_basis), plain = /^(\d+) /.exec(p.qty_basis);
    if (product) {
      if (Number(product[1]) * Number(product[2]) !== qty) err(`${id}: ${product[0]} is not ${qty}`);
      if (product[3] === " tiles" && Number(product[2]) !== TILES) err(`${id}: the standard fit has ${TILES} tiles`);
      if (product[3] === " sockets" && Number(product[2]) !== SOCKETS) err(`${id}: the layout has ${SOCKETS} sockets`);
      if (product[3] === " boards" && Number(product[2]) !== BOARDS) err(`${id}: the layout has ${BOARDS} boards`);
    }
    const onHelmet = p.tier === "T1";
    if (onHelmet && qty === 0) err(`${id}: T1 part with quantity 0`);
    if (!onHelmet && qty !== 0) err(`${id}: ${p.tier} part must have quantity 0 per helmet`);
    if (onHelmet && !product && plain && Number(plain[1]) !== qty && !/^1 (of|for) each|^1 (pair|pack) /.test(p.qty_basis) && !/^1 and a spare/.test(p.qty_basis)) err(`${id}: basis starts with ${plain[1]}, quantity is ${qty}`);
  }
  if (p.has_test !== "none") for (const t of list(p.has_test)) { if (!benchIds.has(t)) err(`${id}: bench row ${t} does not exist`); usedBench.add(t); }
  if (p.mass_g_per_helmet && !/^\d+$/.test(p.mass_g_per_helmet)) err(`${id}: mass "${p.mass_g_per_helmet}"`);
}
if (/[$€£]/.test(csvText)) err("the register may hold no cost figure");

// ── cross-file checks ───────────────────────────────────────────────────────
const docs = readdirSync(join(REPO, "docs")).filter((f) => f.endsWith(".md")).map((f) => join(REPO, "docs", f));
const known = ["pending-decisions", "completed-decisions"].map((f) => join(REPO, "docs/status", `${f}.md`)).concat(docs).map(text).join("\n");
const knownItems = new Set(known.match(/OI-[A-Z0-9]+-[A-Z]*\d+/g));
for (const p of parts) for (const o of list(p.open_item)) if (!knownItems.has(o)) err(`${p.part_id}: open item ${o} is in no document`);

const artifacts = [...text(join(REPO, "docs/np_art_001.md")).matchAll(/^\| \*\*(A\d+)\*\* \| (.*)$/gm)];
const artifactIds = [...new Set(artifacts.map((m) => m[1]))];
const covered = new Set(parts.flatMap((p) => list(p.artifact)));
for (const a of artifactIds) if (!covered.has(a)) err(`NP-ART-001 ${a} has no part`);
for (const a of covered) if (!artifactIds.includes(a)) err(`${a} is not in NP-ART-001`);

/** Interfaces that stay on one board, or that are a signal path through parts listed under other interfaces. */
const interfaces = [...new Set(nets.map((r) => r[0]))];
const linked = new Map<string, Part[]>();
for (const p of parts) for (const n of list(p.nets_interface)) { if (!interfaces.includes(n)) err(`${p.part_id}: ${n} is not in nets.csv`); linked.set(n, [...(linked.get(n) ?? []), p]); }
const ON_BOARD = ["enables", "mcu_link", "safety_sense", "i2c_tree", "head_entry", "off_head"], WIRED = ["latch_sensors", "status_leds", "fluxgate_coils"];
for (const n of interfaces) {
  const got = linked.get(n) ?? [];
  if (!got.length) err(`nets.csv interface ${n} has no part`);
  else if (!ON_BOARD.includes(n) && !WIRED.includes(n) && !got.some((p) => /connector|contact|receptacle|port/i.test(p.item))) err(`nets.csv interface ${n} has no connector part`);
}
const qtyOf = (item: string) => Number(parts.find((p) => p.item === item)?.qty_per_helmet);
const socketPins = nets.filter((r) => r[0] === "tile_socket").length;
if (qtyOf("Socket spring contact") !== socketPins * SOCKETS) err(`socket contacts are not ${socketPins} × ${SOCKETS}`);
if (qtyOf("Blank body") !== SOCKETS - TILES) err(`blanks are not ${SOCKETS} - ${TILES}`);
const sites = nets.filter((r) => r[0] === "eeg_net" && /^EEG_(FP|F|C|P|O)[Z\d]+$/.test(r[3])).length;
if (qtyOf("Electrode for hair sites") + qtyOf("Electrode for forehead sites") !== sites) err(`electrodes are not the ${sites} sites in nets.csv`);

const mass = parts.reduce((s, p) => s + Number(p.mass_g_per_helmet || 0), 0);
const stated = Number(/\*\*about ([\d,]+)\*\*/.exec(text(join(DESIGN, "interfaces/mechanical.md")))?.[1].replace(",", ""));
if (Math.abs(mass - stated) > 10) err(`masses add up to ${mass} g, mechanical.md §6 says about ${stated} g`);

// ── gaps between files: reported, not errors ────────────────────────────────
const slots = [...candidates.E.slice(1), ...candidates.M.slice(1)].map((r) => r[0]).filter(Boolean);
const cad = [...text(join(REPO, "cad/CAD_PARTS_LIST.md")).matchAll(/^\| ([A-Z0-9-]+(?: \([a-z]+\))?) \| /gm)].map((m) => m[1].replace(/ \(.*/, "")).filter((c) => /[A-Z]{3}/.test(c) && c !== "ID");
const cadUsed = new Set(parts.flatMap((p) => list(p.cad_id)));
for (const c of cadUsed) if (!cad.includes(c)) err(`CAD id ${c} is not in CAD_PARTS_LIST.md`);
const tail = nets.filter((r) => r[0] === "cluster_tail").length;
const gap = (label: string, xs: string[]) => console.log(`${label}: ${xs.length ? xs.join(", ") : "none"}`);
gap("Candidate slots with no part", [...new Set(slots)].filter((s) => !usedSlots.has(s)));
gap("Bench rows with no part", [...benchIds].filter((b) => !usedBench.has(b)));
gap("CAD list ids with no part", [...new Set(cad)].filter((c) => !cadUsed.has(c)));
gap("T1 parts with no bench row", parts.filter((p) => p.tier === "T1" && p.has_test === "none").map((p) => p.part_id));
console.log(`Tail conductors in nets.csv: ${tail}; the outlines need 14 with the over-temperature signal`);

// ── summary ─────────────────────────────────────────────────────────────────
const tierGroup = (p: Part) => (p.tier === "T1" ? "T1 helmet and box" : p.tier.startsWith("T1 ") ? "T1 accessories and options" : p.tier === "Not fitted" ? "Not fitted on T1" : p.tier === "T2" ? "T2 reserved" : "Module testers");
const groups = ["T1 helmet and box", "T1 accessories and options", "Not fitted on T1", "Module testers", "T2 reserved"];
const count = (g: string | null, s: string | null) => parts.filter((p) => (!g || tierGroup(p) === g) && (!s || p.status === s)).length;
const line = (label: string, g: string | null) => `| ${label} | ${STATUS.map((s) => count(g, s)).join(" | ")} | ${count(g, null)} |`;
const chosen = parts.filter((p) => p.status === "candidate");
const summary = [
  "| Group | Decided | Candidate | No candidate | Undesigned | Rows |", "|---|---|---|---|---|---|",
  ...groups.map((g) => line(g, g)), line("**All**", null), "",
  `Of the ${chosen.length} rows with a candidate, the leading one is rated GOOD on ${chosen.filter((p) => p.candidate_rating === "GOOD").length}, POSSIBLE on ${chosen.filter((p) => p.candidate_rating === "POSSIBLE").length} and LEAD on ${chosen.filter((p) => p.candidate_rating === "LEAD").length}.`,
  `${chosen.filter((p) => !p.alternative_row).length} of them have no alternative. ${parts.filter((p) => p.qty_per_helmet === "not set").length} rows have no quantity, because no source sets one.`,
].join("\n");
console.log(`\n${summary}\n`);
if (process.argv.includes("--list")) for (const s of STATUS) console.log(`${s}:\n${parts.filter((p) => p.status === s).map((p) => `  ${p.part_id} [${p.tier}] ${p.assembly}: ${p.item}${p.alternative_row ? "" : " (no alternative)"} ${p.candidate_rating}`).join("\n")}`);

if (process.argv.includes("--check") && !text(join(HERE, "parts-register.md")).includes(summary)) err("the summary in parts-register.md is out of date");
errors.forEach((e) => console.error(`ERROR ${e}`));
console.log(errors.length ? `${errors.length} errors` : `OK: ${parts.length} rows, ${SOCKETS} sockets, ${TILES} tiles, ${BOARDS} boards, ${artifactIds.length} artifacts, ${interfaces.length} interfaces`);
process.exit(errors.length ? 1 : 0);
