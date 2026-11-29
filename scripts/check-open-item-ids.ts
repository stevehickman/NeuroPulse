#!/usr/bin/env bun
/**
 * check-open-item-ids.ts — an open-item ID names one open item.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-open-item-ids.ts --self-test
 * CI-Scans: every open-item definition in docs/**.md (table rows led by a bold code-span ID, and the item lines of docs/status/pending-decisions.md after the pending fragments' OPEN edits), for an ID defined twice in one document or in two documents
 * CI-Scan-Paths: docs/** scripts/check-open-item-ids.ts scripts/revision-lib.ts
 *
 * Why this exists. On 2026-11-25 two unrelated open items were both numbered `OI-FWHUB-38` in
 * NP-FW-HUB-001 §13: the accessory-identity row (PR #1054) and, about seven hours later, the photic
 * citation-check row (PR #1079). Each PR took "the next free number" from the tree it was branched
 * from, and nothing compared the two. Every citation of `OI-FWHUB-38` after that was ambiguous.
 *
 * NP-CONV-001 §6 already states the rule for the open-item family: `OI-<DOC>-<NN>`, append-only,
 * never renumbered, closed items struck through and retained. Append-only means a number is taken
 * once. This gate makes the "once" mechanical. Resolving a collision is not a renumbering of the
 * item that held the number first: the later-raised item never owned it, and takes the next free one.
 *
 * ── What counts as a DEFINITION ──────────────────────────────────────────────
 *
 *   1. A table row whose first cell opens with the ID as a bold code span, live or struck through:
 *        | **`OI-FWHUB-38`** | …
 *        | ~~**`OI-FWHUB-37`**~~ | …
 *        | ~~**`OI-CONV-07` — three supersession registers …**~~ | …   (the bold span opens with the ID)
 *      A struck row is a closed item kept in place, and it still owns its number.
 *   2. On docs/status/pending-decisions.md only: a `- [ ]` / `- [x]` item line whose bold lead is the
 *      ID, backticked or not, struck or not:
 *        - [ ] **`OI-PRIV-42` (raised …) — …**
 *        - [x] ~~**`OI-PRIV-01` (raised …)**~~ …
 *        - [x] **OI-CHARGE-04: …**
 *      Before reading the page, the `## OPEN` edits of every fragment under docs/revisions/pending/ are
 *      applied, oldest first, exactly as check-revision-fragments rule N dry-runs them. A pull request
 *      never edits the page directly (rule M), so reading the bare page would never see the item a PR
 *      adds, and the duplicate would first exist on `main`.
 *
 * Everything else is a MENTION and is not read: an ID in prose, in a later cell, in a revision-history
 * row, in a list item whose bold lead is something else, in a fenced code block, and anywhere in
 * docs/status/completed-decisions.md (the decision log quotes IDs; it defines none).
 *
 * ── The three rules ──────────────────────────────────────────────────────────
 *
 *   A. Within one document, an ID is defined at most once.
 *   B. Across documents, an ID is defined in at most one document. pending-decisions.md is NOT part of
 *      this comparison: it is the index of open items across the set, and many of its items are the
 *      same items a controlled document owns. It is held to rule A on its own.
 *   C. Every ALLOWED entry is still a live duplicate. An exemption that outlives its duplicate is a
 *      hole kept open for the next one.
 *
 * Out of scope, deliberately:
 *   - docs/superseded/**: frozen copies whose successors legitimately reuse the same IDs.
 *   - docs/revisions/**: fragments; their OPEN edits are applied to the page instead (above).
 *   - Open-item tables written in other shapes (`| **OI-X-01** |`, `| \`OI-X-01\` |`, `| OI-X-01 |`).
 *     Those shapes are also used by tables that only CITE items (docs/human-input/README.md, the
 *     privacy analyses' "existing item" tables, NP-PWRSRC-001's "inherited from" table), so reading
 *     them would turn mentions into definitions. Moving a document's open-item table to the
 *     bold-code-span shape brings it under this gate.
 *
 * Run:  bun scripts/check-open-item-ids.ts [--self-test]
 */
import { readdirSync, readFileSync, statSync } from "fs";
import { join, relative } from "path";

const ROOT = join(import.meta.dir, "..");

/** The repository's open-item ID shape (as scripts/check-unjustified-register.ts reads it). */
const ID = String.raw`OI-[A-Z0-9]+(?:-[A-Z0-9]+)*-\d+[a-z]?`;
/** A table row whose first cell opens with the ID as a bold code span, optionally struck through. */
const ROW = new RegExp(String.raw`^\|\s*(?:~~)?\*\*\x60(${ID})\x60`);
/** A checklist item whose bold lead is the ID, backticked or not, optionally struck through. */
const ITEM = new RegExp(String.raw`^\s*- \[[ xX]\]\s+(?:~~)?\*\*\x60?(${ID})(?![A-Za-z0-9-])`);

const OPEN_PAGE = "docs/status/pending-decisions.md";
const EXCLUDED: Record<string, string> = {
  "docs/status/completed-decisions.md": "the decision log quotes IDs; it defines none",
  "docs/superseded/": "frozen copies; their successors reuse the same IDs",
  "docs/revisions/": "fragments; their OPEN edits are applied to the page before it is read",
};

/**
 * IDs allowed to be defined more than once: how many definitions the ID may have in all (the
 * open-items page's index line included), and why.
 * Pinning the count keeps an entry from also excusing the next duplicate of the same ID. Every entry
 * must still match the tree exactly (rule C), so it is removed in the change that resolves it.
 */
type Allowance = { sites: number; why: string };
const ALLOWED: Record<string, Allowance> = {
  "OI-FWHUB-38": {
    sites: 3, // the two §13 rows, and the open-items page's index line for the photic one
    why:
      "NOT a legitimate duplicate: two unrelated items in NP-FW-HUB-001 §13, the photic citation check " +
      "(PR #1079) and accessory identity (PR #1054), the incident this gate was written for. Found on " +
      "main on 2026-11-29 with no renumbering merged and none in an open PR. Remove this entry in the " +
      "change that gives the photic row the next free number (OI-FWHUB-39)",
  },
  "OI-UI-KMP-11": {
    sites: 2,
    why:
      "ONE item, not two: pending-decisions.md carries the open item and, on its own closed line, its " +
      "M12 sub-question (GitHub #566), which code cites as `OI-UI-KMP-11 M12 space` " +
      "(common/lib/migrationFlow.test.ts, DropboxObjectStore.kt). Renumbering would split one item",
  },
};

export type Def = { id: string; file: string; line: number };

/** The open-item definitions in one document. Item lines are read on the open-items page only. */
export function definitions(file: string, text: string, openPage = OPEN_PAGE): Def[] {
  const out: Def[] = [];
  let fence: string | null = null;
  text.split("\n").forEach((l, i) => {
    const f = /^\s*(```|~~~)/.exec(l);
    if (f) {
      if (fence === null) fence = f[1]!;
      else if (fence === f[1]) fence = null;
      return;
    }
    if (fence !== null) return;
    const m = ROW.exec(l) ?? (file === openPage ? ITEM.exec(l) : null);
    if (m) out.push({ id: m[1]!, file, line: i + 1 });
  });
  return out;
}

export function audit(
  docs: { path: string; text: string }[],
  allowed: Record<string, Allowance> = ALLOWED,
  openPage = OPEN_PAGE,
): { violations: string[]; defs: number } {
  const v: string[] = [];
  const byId = new Map<string, Def[]>();
  let defs = 0;
  for (const d of docs) {
    for (const def of definitions(d.path, d.text, openPage)) {
      (byId.get(def.id) ?? byId.set(def.id, []).get(def.id)!).push(def);
      defs++;
    }
  }
  const live = new Map<string, number>();
  for (const [id, sites] of [...byId].sort(([a], [b]) => a.localeCompare(b))) {
    const perFile = new Map<string, number[]>();
    for (const s of sites) (perFile.get(s.file) ?? perFile.set(s.file, []).get(s.file)!).push(s.line);
    const found: string[] = [];
    for (const [file, lines] of perFile) {
      if (lines.length > 1) found.push(`A: ${id} is defined ${lines.length} times in ${file} (lines ${lines.join(", ")})`);
    }
    const owners = [...perFile.keys()].filter((f) => f !== openPage);
    if (owners.length > 1) {
      found.push(`B: ${id} is defined in ${owners.length} documents (${owners.map((f) => `${f}:${perFile.get(f)![0]}`).join(", ")})`);
    }
    if (found.length === 0) continue;
    live.set(id, sites.length);
    const a = allowed[id];
    if (a === undefined) v.push(...found.map((x) => `${x} — the later-raised item takes the next free number in its family (NP-CONV-001 §6)`));
    else if (sites.length > a.sites) {
      v.push(`C: ${id} is defined ${sites.length} times; its ALLOWED entry covers ${a.sites} (${sites.map((s) => `${s.file}:${s.line}`).join(", ")})`);
    }
  }
  for (const [id, a] of Object.entries(allowed)) {
    if (a.why.trim().length < 10) v.push(`C: ALLOWED entry ${id} must say why the duplicate stands, got "${a.why}"`);
    const n = live.get(id);
    if (n === undefined) v.push(`C: ALLOWED entry ${id} is no longer a duplicate; remove it`);
    else if (n < a.sites) v.push(`C: ALLOWED entry ${id} covers ${a.sites} definitions but ${n} remain; lower it to ${n}`);
  }
  return { violations: v, defs };
}

function walk(dir: string, out: string[]): void {
  for (const e of readdirSync(dir)) {
    const p = join(dir, e);
    if (statSync(p).isDirectory()) walk(p, out);
    else if (e.endsWith(".md")) out.push(p);
  }
}

/** The open-items page as it will read once every pending fragment's OPEN edits are applied. */
async function pageAfterPendingEdits(text: string): Promise<string> {
  // Imported here, not at the top, so the self-test needs nothing beside this file (hermetic).
  const lib = await import("./revision-lib.ts");
  let page = text;
  for (const p of lib.pendingFragments(ROOT)) {
    const f = lib.parseFragment(p, readFileSync(join(ROOT, p), "utf8"));
    if (typeof f === "string" || f.open.length === 0) continue;
    try {
      page = lib.applyOpen(page, f.open, p);
    } catch (e) {
      // Rule N of check-revision-fragments owns this failure; read the page as far as it applied.
      console.warn(`warning: ${(e as Error).message.split(";")[0]}; reading ${OPEN_PAGE} without it`);
      break;
    }
  }
  return page;
}

async function load(): Promise<{ path: string; text: string }[]> {
  const paths: string[] = [];
  walk(join(ROOT, "docs"), paths);
  const docs: { path: string; text: string }[] = [];
  for (const abs of paths.sort()) {
    const path = relative(ROOT, abs);
    if (Object.keys(EXCLUDED).some((x) => (x.endsWith("/") ? path.startsWith(x) : path === x))) continue;
    const text = readFileSync(abs, "utf8");
    docs.push({ path, text: path === OPEN_PAGE ? await pageAfterPendingEdits(text) : text });
  }
  return docs;
}

if (process.argv.includes("--self-test")) {
  const fail: string[] = [];
  const P = OPEN_PAGE;
  const expect = (
    label: string,
    docs: { path: string; text: string }[],
    needle: string | null,
    allowed: Record<string, Allowance> = {},
  ) => {
    const { violations } = audit(docs, allowed);
    if (needle === null) {
      if (violations.length) fail.push(`${label} — expected clean, got: ${violations[0]}`);
    } else if (!violations.some((x) => x.includes(needle))) {
      fail.push(`${label} — no violation matching ${JSON.stringify(needle)}${violations.length ? `; got: ${violations[0]}` : ""}`);
    }
  };
  const table = (...rows: string[]) => `| ID | Description |\n|---|---|\n${rows.join("\n")}\n`;
  const row = (id: string, text = "an item") => `| **\`${id}\`** | ${text} |`;
  const struck = (id: string) => `| ~~**\`${id}\`**~~ | **CLOSED** — an item |`;

  // The incident itself: two rows, one number, one document.
  expect("the OI-FWHUB-38 shape is caught", [
    { path: "docs/np_fw_hub_001.md", text: table(row("OI-FWHUB-37"), row("OI-FWHUB-38", "citations"), row("OI-FWHUB-38", "accessory identity")) },
  ], "A: OI-FWHUB-38 is defined 2 times in docs/np_fw_hub_001.md (lines 4, 5)");
  expect("distinct numbers pass", [
    { path: "docs/a.md", text: table(row("OI-X-01"), row("OI-X-02"), row("OI-X-02a")) },
  ], null);
  expect("a struck (closed) row still owns its number", [
    { path: "docs/a.md", text: table(struck("OI-X-01"), row("OI-X-01")) },
  ], "A: OI-X-01 is defined 2 times");
  expect("a bold span that opens with the ID is a definition", [
    { path: "docs/a.md", text: table(row("OI-X-01"), "| ~~**`OI-X-01` — the old text**~~ **✅ CLOSED** | x |") },
  ], "A: OI-X-01 is defined 2 times");
  expect("a hyphenated family is read whole", [
    { path: "docs/a.md", text: table(row("OI-UI-KMP-01"), row("OI-UI-KMP-01")) },
  ], "A: OI-UI-KMP-01 is defined 2 times");
  expect("a letter suffix is a different ID", [
    { path: "docs/a.md", text: table(row("OI-X-03"), row("OI-X-03a")) },
  ], null);
  expect("two documents owning one ID are caught", [
    { path: "docs/a.md", text: table(row("OI-X-01")) },
    { path: "docs/b.md", text: table(row("OI-X-01")) },
  ], "B: OI-X-01 is defined in 2 documents (docs/a.md:3, docs/b.md:3)");

  // Mentions are not definitions.
  expect("an ID cited in prose, a later cell, a history row or a code fence is not a definition", [
    { path: "docs/a.md", text: table(row("OI-X-01")) },
    {
      path: "docs/b.md",
      text:
        "See `OI-X-01` and **`OI-X-01`**.\n" +
        table("| **`REQ-B-01`** | per **`OI-X-01`** |") +
        "\n| Rev | Date | Change |\n|---|---|---|\n| 3 | 2026-11-25 | **`OI-X-01`** raised |\n" +
        "\n```\n| **`OI-X-01`** | an example row |\n```\n" +
        "\n- [ ] **`OI-X-01`** a checklist outside the open-items page\n",
    },
    { path: "docs/status/completed-decisions.md", text: "- **2026-11-25** `OI-X-01` closed\n" },
  ], null);

  // The open-items page.
  expect("two item lines with one bold-lead ID are caught", [
    { path: P, text: "- [ ] **`OI-X-01` (raised 2026-11-25) — one**\n- [x] ~~**`OI-X-01` (raised 2026-11-26) — two**~~ closed\n" },
  ], `A: OI-X-01 is defined 2 times in ${P} (lines 1, 2)`);
  expect("an unbackticked bold lead is read", [
    { path: P, text: "- [x] **OI-CHARGE-04: one** — x\n- [ ] **OI-CHARGE-04 two**\n" },
  ], "A: OI-CHARGE-04 is defined 2 times");
  expect("an item whose bold lead is not the ID only mentions it", [
    { path: P, text: "- [ ] **`OI-X-01` (raised) — one**\n- [ ] **Hub mould — `NP-TOOL-HUB-001` OI-X-01 / OI-Y-09**\n- [ ] OI-X-01 again, unbolded\n" },
  ], null);
  expect("an item lead that only begins like the ID is not it", [
    { path: P, text: "- [ ] **`OI-X-01` one**\n- [ ] **`OI-X-012` two**\n- [ ] **OI-X-01b three**\n- [ ] **OI-X-01bc four**\n" },
  ], null);
  expect("the open-items page indexes items a controlled document owns", [
    { path: "docs/a.md", text: table(row("OI-X-01")) },
    { path: P, text: "- [ ] **`OI-X-01` (raised) — mirrored here**\n" },
  ], null);

  // The allowlist.
  const why = "both rows are the same item, split for a stated reason";
  expect("an allowlisted duplicate passes", [
    { path: "docs/a.md", text: table(row("OI-X-01"), row("OI-X-01")) },
  ], null, { "OI-X-01": { sites: 2, why } });
  expect("a definition beyond the allowed count is caught", [
    { path: "docs/a.md", text: table(row("OI-X-01"), row("OI-X-01"), row("OI-X-01")) },
  ], "C: OI-X-01 is defined 3 times; its ALLOWED entry covers 2", { "OI-X-01": { sites: 2, why } });
  expect("an allowlist entry with no reason is caught", [
    { path: "docs/a.md", text: table(row("OI-X-01"), row("OI-X-01")) },
  ], "must say why", { "OI-X-01": { sites: 2, why: "dup" } });
  expect("a stale allowlist entry is caught", [
    { path: "docs/a.md", text: table(row("OI-X-01")) },
  ], "C: ALLOWED entry OI-X-01 is no longer a duplicate", { "OI-X-01": { sites: 2, why } });
  expect("an allowlist count above the tree is caught", [
    { path: "docs/a.md", text: table(row("OI-X-01"), row("OI-X-01")) },
  ], "lower it to 2", { "OI-X-01": { sites: 3, why } });

  // Vacuity: a document with no open-item rows defines nothing, and that is clean.
  expect("no definitions is clean", [{ path: "docs/a.md", text: "# Title\n" }], null);

  if (fail.length) {
    console.error("check-open-item-ids self-test FAILED:\n" + fail.map((f) => "  - " + f).join("\n"));
    process.exit(1);
  }
  console.log("check-open-item-ids self-test: PASS (19 cases)");
} else {
  const docs = await load();
  const { violations, defs } = audit(docs);
  if (violations.length) {
    console.error("Open-item ID violations:\n" + violations.map((v) => "  - " + v).join("\n"));
    process.exit(1);
  }
  console.log(`scanned: ${defs} open-item definition(s) in ${docs.length} document(s) — every ID names one item. PASS`);
}
