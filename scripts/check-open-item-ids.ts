#!/usr/bin/env bun
/**
 * Verify that no two open items on docs/status/pending-decisions.md carry the same ID.
 *
 * Why this exists. An open item is cited everywhere by its ID (`OI-SVC-10`), so two items with one ID make every
 * citation ambiguous. Nothing refused it. On 2026-12-10 #1340 and #1342, in flight together, each raised a different
 * `OI-SVC-10` as an `## OPEN` insertion, and both merged: two insertions anchored on different lines both apply
 * (docs/revisions/README.md). The same day the assign-revisions workflow applied #1338's fragment a second time
 * (5595c4fd), and the page carried `OI-SVC-01` to `OI-SVC-09` twice; nothing read the page and said so.
 *
 * What it checks. The page as it will read once every pending fragment under docs/revisions/pending/ is applied, in
 * the order the workflow takes them (scripts/revision-lib.ts pendingFragments): a pull request's own `## OPEN` hunks,
 * and those of pull requests merged before it and not yet assigned, are applied before the page is read. Two
 * insertions of one ID fail on the pull request that adds the second, and on `main` too (this runs on every push),
 * because with `strict` off (NP-SW-CI-001 §6.20) the first PR need not have landed when the second was checked.
 *
 * What is an item. A line that starts with an open-item ID, after a list marker (`- `, `- [ ] `, `- [x] `) or a table
 * pipe, and the bold, strike and code marks around it: `- [ ] **`OI-SVC-10` (raised …`, `| **`OI-B-01`** row |`,
 * `| **OI-ACC-13: the …`. A line that only cites an ID later in its text is not one. The item's key is its ID and any
 * name written after the ID and before the first `(`, `*`, `—`, `:`, `|` or backtick: `OI-UI-KMP-11` and its sub-item
 * `` `OI-UI-KMP-11` M12 space (raised 2026-11-13 …`` (closed separately, GitHub #566) are two keys, and two lines with
 * one key are two items with one ID. Lines inside fenced code are not read.
 *
 * What it does not do. It does not choose which item keeps the ID: whoever owns the two items decides, and one is
 * renumbered through a pull request's `## OPEN` edit. A fragment whose hunks do not apply is skipped here and reported
 * by check-revision-fragments rule N (or stops the workflow on `main`). RISK-nn rows and the human-input index are not
 * read. It cannot see two items that mean one thing under two IDs.
 *
 * Usage:
 *     bun scripts/check-open-item-ids.ts             exit 1 if two items carry one ID
 *     bun scripts/check-open-item-ids.ts --self-test
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-open-item-ids.ts --self-test
 * CI-Self-Test-Reads-Tree: imports scripts/revision-lib.ts (the fragment parser and applyOpen, shared with assign-revisions.ts), which a lone copy of this file does not have; every fixture is built in a temporary repository
 * CI-Scans: docs/status/pending-decisions.md, with every fragment under docs/revisions/pending/ applied
 * CI-Scan-Paths: docs/**
 */
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";
import { OPEN_FILE, applyOpen, git, hunksFor, lineHash, parseFragment, pendingFragments } from "./revision-lib";

const ITEM = /^(?:- (?:\[[ xX]\] )?|\| *)(?:~~)?\*\*`?(OI-[A-Z0-9]+(?:-[A-Z0-9]+)*-\d+[a-z]?)`?([^(*—:|`]*)/;

/** The item key a line defines (its ID, and the sub-item name after it if any), or null. */
export function itemKey(line: string): string | null {
  const m = ITEM.exec(line);
  if (m === null) return null;
  const name = m[2].trim();
  return name === "" ? m[1] : `${m[1]} ${name}`;
}

/** Each item key on the page and the 1-based lines that define it, outside fenced code. */
export function itemLines(page: string): Map<string, number[]> {
  const out = new Map<string, number[]>();
  let fence = false;
  page.split("\n").forEach((l, i) => {
    if (/^\s*(```|~~~)/.test(l)) { fence = !fence; return; }
    const k = fence ? null : itemKey(l);
    if (k !== null) out.set(k, [...(out.get(k) ?? []), i + 1]);
  });
  return out;
}

export interface Report { duplicates: string[]; skipped: string[]; items: number; fragments: number }

/** The page with every pending fragment's `## OPEN` hunks applied, and every key that more than one item carries. */
export function evaluate(root: string): Report {
  const report: Report = { duplicates: [], skipped: [], items: 0, fragments: 0 };
  if (!existsSync(join(root, OPEN_FILE))) return report;
  let page = readFileSync(join(root, OPEN_FILE), "utf8");
  const raisedBy = new Map<string, string[]>();
  for (const p of pendingFragments(root)) {
    const f = parseFragment(p, readFileSync(join(root, p), "utf8"));
    if (typeof f === "string") { report.skipped.push(`${p}: cannot be read (${f})`); continue; }
    const hs = hunksFor(f.open, OPEN_FILE);
    if (hs.length === 0) continue;
    let next: string;
    try { next = applyOpen(page, hs, p); } catch (e) { report.skipped.push(`${p}: its edits do not apply (${(e as Error).message})`); continue; }
    report.fragments++;
    const before = itemLines(page), after = itemLines(next);
    for (const [k, ls] of after) {
      const more = ls.length - (before.get(k)?.length ?? 0);
      for (let i = 0; i < more; i++) raisedBy.set(k, [...(raisedBy.get(k) ?? []), p]);
    }
    page = next;
  }
  const items = itemLines(page);
  report.items = items.size;
  for (const [k, ls] of items) {
    if (ls.length < 2) continue;
    const by = [...new Set(raisedBy.get(k) ?? [])];
    const where = `lines ${ls.join(", ")} of ${OPEN_FILE}${report.fragments > 0 ? " once every pending fragment is applied" : ""}`;
    report.duplicates.push(`${k}: ${ls.length} items carry this ID (${where}${by.length > 0 ? `; added by ${by.join(", ")}` : ""}). ` +
      "Give all but one a new number, through a pull request's ## OPEN edit (bun scripts/assign-revisions.ts --convert-open); which one keeps the ID is the items' owner's decision.");
  }
  return report;
}

// ── Self-test ────────────────────────────────────────────────────────────────

function selfTest(): void {
  let failures = 0;
  const check = (ok: boolean, msg: string): void => { if (!ok) { failures++; console.error(`FAIL: ${msg}`); } else console.log(`PASS: ${msg}`); };
  const page = ["# Open items", "", "> See `OI-A-01` and `OI-A-02` below.", "", "## 13.2", "", "| Issue | Action |", "|---|---|",
    "| **`OI-B-01`** row | act |", "| **OI-B-02: the second row** | act |", "", "## 13.4", "",
    "- [ ] **`OI-A-01` (raised 2026-12-01) — one.** Cites `OI-B-01`.", "- [x] **`OI-A-02`** two", "- [ ] **`OI-A-02` M12 space (raised 2026-12-02) — a sub-item.**", ""].join("\n");
  const ins = (afterLine: string, text: string[]): string => `## OPEN e\nafter: ${lineHash(afterLine)} 1\n${text.map((l) => `text: ${l}\n`).join("")}`;
  const was = (line: string, text: string): string => `## OPEN e\nwas: ${lineHash(line)} 1\ntext: ${text}\n`;
  /** A repository whose page is `p`, with each fragment committed in turn (the order the workflow takes them). */
  const run = (p: string, frags: [string, string][] = []): Report => {
    const r = mkdtempSync(join(tmpdir(), "oi-ids-"));
    try {
      const w = (f: string, t: string): void => { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w(OPEN_FILE, p);
      c("base");
      for (const [name, body] of frags) { w(`docs/revisions/pending/${name}`, body); c(name); }
      return evaluate(r);
    } finally { rmSync(r, { recursive: true, force: true }); }
  };

  check(itemKey("- [ ] **`OI-SVC-10` (raised 2026-12-10, …) — x.**") === "OI-SVC-10", "a checklist item's key is its ID");
  check(itemKey("| **`OI-B-01`** row | act |") === "OI-B-01" && itemKey("| **OI-ACC-13: the vacuum** | x |") === "OI-ACC-13" && itemKey("| ~~**`OI-CONV-07` — retired**~~ |") === "OI-CONV-07",
    "a table row's key is the ID that opens its first cell, with or without code marks or a strike");
  check(itemKey("- [x] **`OI-UI-KMP-11` M12 space (raised 2026-11-13; …") === "OI-UI-KMP-11 M12 space", "a sub-item's key carries its name");
  check(itemKey("- [ ] **Does the photodiode see 660 nm? — `OI-HEXTILE-26`**") === null && itemKey("> See `OI-A-01`.") === null && itemKey("  - **`OI-A-01`** nested") === null,
    "a line that only cites an ID, a quote and a nested bullet define no item");

  const clean = run(page);
  check(clean.duplicates.length === 0 && clean.items === 5, "the page passes: five items, a sub-item beside its parent, and citations not counted");
  const twice = run(page.replace("- [x] **`OI-A-02`** two\n", "- [x] **`OI-A-02`** two\n- [ ] **`OI-A-01` (raised 2026-12-03) — another one.**\n"));
  check(twice.duplicates.length === 1 && /^OI-A-01: 2 items carry this ID \(lines 14, 16 of docs\/status\/pending-decisions\.md\)\. Give all but one a new number/.test(twice.duplicates[0]),
    "two items with one ID on the page fail, naming the ID and both lines");
  check(run(page.replace("| **`OI-B-01`** row | act |", "| **`OI-A-01`** row | act |")).duplicates.some((d) => d.startsWith("OI-A-01: 2 items")),
    "a table row and a checklist item with one ID fail");
  check(run(page.replace("## 13.4", "```\n- [ ] **`OI-A-01`** an example\n```\n\n## 13.4")).duplicates.length === 0, "an item inside fenced code is not read");
  // #1340 and #1342: each raised a different OI-SVC-10, both merged, and neither fragment had been assigned.
  const last = "- [ ] **`OI-A-02` M12 space (raised 2026-12-02) — a sub-item.**";
  const two = run(page, [["claude-a.md", ins(last, ["- [ ] **`OI-A-10` (raised 2026-12-09) — from one PR.**"])], ["claude-b.md", ins("- [x] **`OI-A-02`** two", ["- [ ] **`OI-A-10` (raised 2026-12-10) — from another.**"])]]);
  check(two.duplicates.length === 1 && /^OI-A-10: 2 items carry this ID \(lines \d+, \d+ of docs\/status\/pending-decisions\.md once every pending fragment is applied; added by docs\/revisions\/pending\/claude-a\.md, docs\/revisions\/pending\/claude-b\.md\)/.test(two.duplicates[0]),
    "two pending fragments that each raise one ID fail before either is assigned, naming both fragments (the OI-SVC-10 pair)");
  check(run(page, [["claude-a.md", ins(last, ["- [ ] **`OI-A-10` (raised 2026-12-09) — from one PR.**"])], ["claude-b.md", ins("- [x] **`OI-A-02`** two", ["- [ ] **`OI-A-11` (raised 2026-12-10) — from another.**"])]]).duplicates.length === 0,
    "with the second renumbered, both pass");
  check(run(page, [["claude-a.md", was("- [x] **`OI-A-02`** two", "- [x] **`OI-A-01`** two, mislabelled")], ["claude-b.md", was("- [x] **`OI-A-01`** two, mislabelled", "- [x] **`OI-A-02`** two")]]).duplicates.length === 0,
    "a duplicate one fragment makes and a later one removes is not reported: the page is read once all are applied");
  const doubled = page.replace(last, `${last}\n- [ ] **\`OI-A-01\` (raised 2026-12-01) — one.** Cites \`OI-B-01\`.`);
  check(run(doubled, [["claude-fix.md", `## OPEN e\nwas: ${lineHash(`${last}\n- [ ] **\`OI-A-01\` (raised 2026-12-01) — one.** Cites \`OI-B-01\`.`)} 2\ntext: ${last}\n`]]).duplicates.length === 0,
    "a page already doubled on main passes once a pending fragment deletes the second copy (#1363)");
  const broken = run(page, [["claude-stale.md", was("- [ ] **`OI-Z-99`** gone", "- [ ] **`OI-A-01`** again")]]);
  check(broken.duplicates.length === 0 && broken.skipped.length === 1 && /claude-stale\.md: its edits do not apply/.test(broken.skipped[0]),
    "a fragment whose edits do not apply is skipped and reported, not applied (rule N of check-revision-fragments fails it)");

  if (failures > 0) { console.error(`\nFAILED (${failures})`); process.exit(1); }
  console.log("\nALL PASS");
}

if (import.meta.main) {
  if (process.argv.includes("--self-test")) selfTest();
  else {
    const r = evaluate(process.cwd());
    console.log(`scanned: ${r.items} item key(s) on ${OPEN_FILE}, with ${r.fragments} pending fragment(s) applied`);
    for (const s of r.skipped) console.log(`note: skipped ${s}`);
    for (const d of r.duplicates) console.error(`::error::${d}`);
    if (r.duplicates.length > 0) { console.error(`\n${r.duplicates.length} ID(s) carried by more than one item.`); process.exit(1); }
    console.log("PASS");
  }
}
