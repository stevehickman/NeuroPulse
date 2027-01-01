#!/usr/bin/env bun
/**
 * Verify that a document's revision callouts name revisions it has, and name each one once.
 *
 * Why this exists. A controlled document marks what a revision changed with a callout at the place it changed:
 * `> **Rev 22 (2026-11-26): ...**`. The number is how a reader goes from the note to the history row. No gate read
 * callouts, and two kinds of wrong number got through:
 *
 *   A. One number, two revisions. NP-NPPS-REF-001 carried two callouts numbered Rev 38, dated 2026-11-13 and
 *      2026-11-20, while its Rev 38 history row recorded a third change. Both callouts were written correctly, as
 *      `{NP-NPPS-REF-001 to}`, by two pull requests (dd639516, 33ca029b). The assign-revisions workflow then resolved
 *      every such token in the document while assigning a third pull request's fragment (#861, aca664ff, 2026-11-21,
 *      with some 50 fragments queued), so both became 38 and the later assignments found no token left. The assigner
 *      resolving tokens it does not own is fixed in scripts/assign-revisions.ts; this rule catches the result whatever
 *      produced it. Found by hand on 2026-11-29 and repaired in PR #1109 (the callouts are Rev 42 and Rev 39).
 *   B. A number the document has not reached. Under assign-at-merge a branch writes a callout as `{SERIAL to}` and the
 *      number is set when the change merges (docs/revisions/README.md). A callout written by hand as the next number
 *      (`Rev 23` on a document at Rev 22) guesses what the merge will assign. If another change merges first, the guess
 *      names someone else's revision and produces case A. check-revision-fragments.ts rule O catches every hand-written
 *      number a pull request adds; this rule catches one above the revision wherever it came from.
 *
 * The rules, within one document:
 *   A. Two callouts with the same revision number must carry the same date. One revision has one date, so a number
 *      with two dates names two revisions.
 *   B. No callout's number is above the document's `**Revision:**`. A revision the document has not reached has no
 *      history row to point at.
 *   C. A document listed in docs/revisions/policy.json `notePerRevision` has a callout for every revision from 2 to its
 *      `**Revision:**`, and every listed serial names a document here. Those documents carry one note per revision
 *      (NP-NPPS-REF-001, since #1266 and #1295); check-revision-fragments.ts rule P makes each PR add its own, and this
 *      catches a revision that reached the document without one however it got there. Rev 1 is not required: a first
 *      issue changes nothing a note could mark, and a revision older than a document's history table has no row a note
 *      could copy (docs/revisions/README.md). Opt-in, because most documents note only some revisions.
 *
 * What rule A deliberately allows. The same number with the same date is one revision noted in several sections, and
 * that is common (NP-FW-EMMC-002 Rev 14, NP-THERM-COOL-001 Rev 4, NP-FW-NVRAM-001 Rev 16, and more). A callout with no
 * date in its parentheses (`> **Rev 18 (§4.2)**`) cannot be compared and is not counted against another.
 *
 * What it cannot see. Two branches that took the same number on the same day leave two callouts rule A reads as one
 * revision. Rule B catches the hand-written next number on the branch, before that can happen: on a pull request the
 * document's `**Revision:**` is still the base's, so a guessed number is above it.
 *
 * Scope:
 *   - Every Markdown file under docs/ that has a `**Revision:**` line. A callout's number is a revision of the document
 *     that holds it, so a file with no revision has none to check. This keeps out the briefs and notes that quote
 *     callouts from several other documents (docs/human-input/, docs/revisions/README.md).
 *   - Rule B needs a numeric revision: the leading integer of the `**Revision:**` value (`2 (Rev 1 was written as Rev A)`
 *     reads as 2). A document revised by letter (`A`, `E`, in docs/superseded/) or a template placeholder is skipped.
 *   - A callout is a line that starts `**Rev N (`, with or without a leading `> `. Its date is the first YYYY-MM-DD
 *     inside the parentheses. A `{SERIAL to}` token is not a number yet and is skipped. Fenced code blocks are skipped.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-rev-callouts.ts --self-test
 * CI-Scans: every revision callout in docs/**.md
 * CI-Scan-Paths: docs/**
 */
import { readdirSync, readFileSync, statSync, mkdirSync, mkdtempSync, writeFileSync, rmSync } from "fs";
import { join, relative } from "path";
import { tmpdir } from "os";

const CALLOUT = /^(?:>\s*)?\*\*Rev\s+(\d+)\s*\(([^)]*)\)/;
const DATE = /\d{4}-\d{2}-\d{2}/;
const HAS_REVISION = /^\*\*Revision:\*\*/m;
const REVISION = /^\*\*Revision:\*\*\s*(\d+)(?![\d.])/m;

type Callout = { rev: number; date: string | null; line: number };

export function callouts(text: string): Callout[] {
  const out: Callout[] = [];
  let inFence = false;
  text.split("\n").forEach((l, i) => {
    if (/^\s*(```|~~~)/.test(l)) { inFence = !inFence; return; }
    if (inFence) return;
    const m = CALLOUT.exec(l);
    if (m) out.push({ rev: Number(m[1]), date: DATE.exec(m[2])?.[0] ?? null, line: i + 1 });
  });
  return out;
}

/** The document's numeric revision, or null when it is revised by letter or is a template. */
export function revisionOf(text: string): number | null {
  const m = REVISION.exec(text);
  return m ? Number(m[1]) : null;
}

/** Rule A: one message per revision number that carries more than one date. */
export function collisions(text: string): string[] {
  const byRev = new Map<number, Callout[]>();
  for (const c of callouts(text)) byRev.set(c.rev, [...(byRev.get(c.rev) ?? []), c]);
  const out: string[] = [];
  for (const [rev, cs] of [...byRev].sort((a, b) => a[0] - b[0])) {
    const dated = cs.filter((c) => c.date !== null);
    if (new Set(dated.map((c) => c.date)).size > 1) {
      out.push(`Rev ${rev} has callouts with different dates: ${dated.map((c) => `line ${c.line} (${c.date})`).join(", ")}`);
    }
  }
  return out;
}

/** Rule B: one message per callout whose number is above the document's revision. */
export function aboveRevision(text: string): string[] {
  const rev = revisionOf(text);
  if (rev === null) return [];
  return callouts(text)
    .filter((c) => c.rev > rev)
    .map((c) => `line ${c.line}: Rev ${c.rev} is above the document's revision, ${rev}`);
}

const DOCUMENT = /^\*\*Document:\*\*\s*(NP-[A-Z0-9-]+)/m;
const POLICY = "docs/revisions/policy.json";

/** The serials whose documents carry one note per revision (policy.json `notePerRevision`); empty when unset. */
export function listedSerials(): string[] {
  let raw: string;
  try { raw = readFileSync(POLICY, "utf8"); } catch { return []; }
  const l = (JSON.parse(raw) as { notePerRevision?: unknown }).notePerRevision ?? [];
  if (!Array.isArray(l) || l.some((x) => typeof x !== "string" || !/^NP-[A-Z0-9-]+$/.test(x))) {
    throw new Error(`${POLICY}: notePerRevision must be a list of document serials`);
  }
  return l as string[];
}

/** Rule C: the revisions from 2 to the document's own that no callout names. */
export function missingNotes(text: string): number[] {
  const rev = revisionOf(text);
  if (rev === null) return [];
  const have = new Set(callouts(text).map((c) => c.rev));
  const out: number[] = [];
  for (let n = 2; n <= rev; n++) if (!have.has(n)) out.push(n);
  return out;
}

function walk(dir: string, acc: string[] = []): string[] {
  for (const e of readdirSync(dir).sort()) {
    const p = join(dir, e);
    if (statSync(p).isDirectory()) walk(p, acc);
    else if (e.endsWith(".md")) acc.push(p);
  }
  return acc;
}

// ── Self-test ────────────────────────────────────────────────────────────────
// Drives the real entry point against fixture trees, in both directions, before the checker is trusted (NP-CONV-001 §8).
if (process.argv.includes("--self-test")) {
  const root = mkdtempSync(join(tmpdir(), "np-revcallouts-"));
  const docs = join(root, "docs");
  const failures: string[] = [];
  const run = (files: Record<string, string>) => {
    rmSync(docs, { recursive: true, force: true });
    mkdirSync(docs, { recursive: true });
    for (const [rel, body] of Object.entries(files)) {
      mkdirSync(join(docs, rel, ".."), { recursive: true });
      writeFileSync(join(docs, rel), body);
    }
    const r = Bun.spawnSync([process.execPath, import.meta.path], { cwd: root, stdout: "pipe", stderr: "pipe" });
    return { code: r.exitCode, out: new TextDecoder().decode(r.stdout) + new TextDecoder().decode(r.stderr) };
  };
  const expect = (label: string, want: 0 | 1, files: Record<string, string>, needle?: string) => {
    const { code, out } = run(files);
    if (code !== want) failures.push(`${label} — expected exit ${want}, got ${code}\n${out}`);
    else if (needle && !out.includes(needle)) failures.push(`${label} — output lacked ${JSON.stringify(needle)}\n${out}`);
  };
  const head = (rev: string) => `# T\n\n**Document:** NP-A-001\n**Revision:** ${rev}\n\n`;
  const H = head("42");

  // Rule A.
  expect("distinct numbers accepted", 0,
    { "a.md": H + "> **Rev 42 (2026-11-20) — one.**\n\n> **Rev 39 (2026-11-13) — two.**\n" }, "PASS");
  // The NP-NPPS-REF-001 defect: two revisions both numbered 38.
  expect("A: one number with two dates rejected (the NP-NPPS-REF-001 pair)", 1,
    { "a.md": H + "> **Rev 38 (2026-11-20) — one.**\n\n> **Rev 38 (2026-11-13) — two.**\n" },
    "docs/a.md: Rev 38 has callouts with different dates: line 6 (2026-11-20), line 8 (2026-11-13)");
  expect("A: one revision noted in two sections accepted", 0,
    { "a.md": H + "> **Rev 14 (2026-11-23).** here.\n\n> **Rev 14 (2026-11-23).** and here.\n" });
  expect("A: a callout with no date is not counted against a dated one", 0,
    { "a.md": H + "> **Rev 18 (2026-11-25) — x.**\n\n> **Rev 18 (§4.2) — y.**\n" });
  expect("A: a callout without the blockquote is read", 1,
    { "a.md": H + "**Rev 5 (2026-08-18):** x\n\n> **Rev 5 (2026-08-19) — y.**\n" }, "Rev 5 has callouts");
  expect("A: the date is found later in the parentheses", 1,
    { "a.md": H + "> **Rev 7 (the principal, 2026-11-20, `OI-X-01`)** x\n\n> **Rev 7 (2026-11-21) — y.**\n" }, "Rev 7 has callouts");
  // Rule B.
  expect("B: a callout above the document's revision rejected (a guessed next number)", 1,
    { "a.md": head("22") + "> **Rev 22 (2026-11-25) — x.**\n\n> **Rev 23 (2026-11-26) — y.**\n" },
    "docs/a.md: line 8: Rev 23 is above the document's revision, 22");
  expect("B: a callout at the document's revision accepted", 0,
    { "a.md": head("22") + "> **Rev 22 (2026-11-26) — x.**\n" });
  expect("B: an undated callout above the revision rejected too", 1,
    { "a.md": head("3") + "> **Rev 4 (§4.2) — x.**\n" }, "Rev 4 is above the document's revision, 3");
  expect("B: a revision with a note after it reads as its number", 1,
    { "a.md": head("2 (Rev 1 was written as Rev A)") + "> **Rev 3 (2026-01-01)**\n" }, "Rev 3 is above the document's revision, 2");
  expect("B: a document revised by letter is skipped", 0,
    { "a.md": head("E") + "> **Rev 7 (2026-01-01)**\n" });
  // Both rules.
  expect("an unassigned token is skipped by both rules", 0,
    { "a.md": head("1") + "> **Rev {NP-A-001 to} (2026-11-26) — x.**\n\n> **Rev {NP-A-001 to} (2026-11-27) — y.**\n" });
  expect("fenced callouts are not read", 0,
    { "a.md": head("1") + "```\n> **Rev 3 (2026-01-01)**\n> **Rev 3 (2026-01-02)**\n```\n" });
  expect("a file with no Revision line is not scanned (a brief quoting other documents)", 0,
    { "brief.md": "# Q\n\n> **Rev 3 (2026-01-01)** from one doc\n\n> **Rev 3 (2026-01-02)** from another\n", "a.md": H });
  expect("nested directories are scanned", 1,
    { "sub/b.md": H + "> **Rev 2 (2026-01-01)**\n> **Rev 2 (2026-01-02)**\n" }, "docs/sub/b.md");
  expect("an empty scope is not a pass", 1, {});
  // Rule C.
  const P = (serials: string[]) => ({ "revisions/policy.json": JSON.stringify({ mode: "assign-at-merge", notePerRevision: serials }) });
  const notes = (ns: number[]) => ns.map((n) => `> **Rev ${n} (2026-01-0${n}) — x.**\n`).join("\n");
  expect("C: a listed document with a note for every revision from 2 accepted", 0,
    { ...P(["NP-A-001"]), "a.md": head("3") + notes([2, 3]) }, "C. Every revision");
  expect("C: a listed document missing a revision's note rejected", 1,
    { ...P(["NP-A-001"]), "a.md": head("4") + notes([2, 4]) }, "docs/a.md: no note for Rev 3");
  expect("C: Rev 1 needs no note", 0, { ...P(["NP-A-001"]), "a.md": head("2") + notes([2]) });
  expect("C: a token note does not stand for a numbered revision", 1,
    { ...P(["NP-A-001"]), "a.md": head("3") + notes([2]) + "\n> **Rev {NP-A-001 to} ({date}) — x.**\n" }, "no note for Rev 3");
  expect("C: a document the policy does not list may skip notes", 0, { ...P(["NP-B-001"]), "a.md": head("4") + notes([2]), "b.md": head("1").replace("NP-A-001", "NP-B-001") });
  expect("C: a listed serial that names no document rejected", 1, { ...P(["NP-Z-001"]), "a.md": H }, "NP-Z-001 names no document");
  expect("C: a listed document revised by letter rejected", 1,
    { ...P(["NP-A-001"]), "a.md": head("E") }, "has no numeric revision");
  expect("C: with no policy file nothing is listed", 0, { "a.md": head("4") + notes([2]) });

  rmSync(root, { recursive: true, force: true });
  console.log("check-rev-callouts self-test");
  if (failures.length) {
    console.error(`\nSELF-TEST FAIL — ${failures.length} assertion(s):`);
    for (const f of failures) console.error("  " + f);
    process.exit(1);
  }
  console.log("  A: one number with two dates proven to fail; one revision in two places and undated callouts proven not to");
  console.log("  B: a number above the revision proven to fail; the revision itself and letter revisions proven not to");
  console.log("  C: a missing note, a token standing for a number and a stale serial proven to fail; Rev 1 and unlisted documents proven not to");
  console.log("  tokens, fences and files with no revision proven not to be read");
  console.log("SELF-TEST PASS — the checker has teeth.");
  process.exit(0);
}

let files: string[] = [];
try { files = walk("docs"); } catch { /* reported below */ }
const revised = files.filter((f) => HAS_REVISION.test(readFileSync(f, "utf8")));
if (revised.length === 0) {
  console.error("no Markdown file under docs/ has a **Revision:** line — refusing to report an empty scan as a pass");
  process.exit(1);
}
const violA: string[] = [], violB: string[] = [], violC: string[] = [];
const listed = new Set(listedSerials()), seen = new Set<string>();
let count = 0, numeric = 0;
for (const f of revised) {
  const text = readFileSync(f, "utf8"), rel = relative(".", f);
  const serial = DOCUMENT.exec(text)?.[1];
  if (serial !== undefined && listed.has(serial)) {
    seen.add(serial);
    if (revisionOf(text) === null) violC.push(`${rel}: ${serial} is listed in ${POLICY} notePerRevision but has no numeric revision`);
    for (const n of missingNotes(text)) violC.push(`${rel}: no note for Rev ${n}`);
  }
  count += callouts(text).length;
  if (revisionOf(text) !== null) numeric++;
  for (const v of collisions(text)) violA.push(`${rel}: ${v}`);
  for (const v of aboveRevision(text)) violB.push(`${rel}: ${v}`);
}
console.log(`scanned: ${revised.length} revised Markdown files under docs/ (${numeric} numbered), ${count} revision callouts`);
console.log(`A. No revision number is claimed by two callouts with different dates:  ${violA.length ? "FAIL" : "PASS"}`);
violA.forEach((v) => console.log("   " + v));
console.log(`B. No callout names a revision above its document's:                  ${violB.length ? "FAIL" : "PASS"}`);
violB.forEach((v) => console.log("   " + v));
for (const s2 of listed) if (!seen.has(s2)) violC.push(`${POLICY}: ${s2} names no document with a **Revision:** line under docs/`);
console.log(`C. Every revision of a one-note-per-revision document has a note:    ${violC.length ? "FAIL" : "PASS"}`);
violC.forEach((v) => console.log("   " + v));
if (violA.length) {
  console.log("\nA: one revision has one date, so a number with two dates names two revisions. Find each callout's change in");
  console.log("the document's history and renumber the callout to that row (PR #1109 is the worked case). If the date is");
  console.log("the error, correct the date.");
}
if (violB.length) {
  console.log("\nB: the document has not reached that revision. On a branch, write the callout as `{SERIAL to}` and the number");
  console.log("is assigned when the change merges (docs/revisions/README.md). Do not guess the next number.");
}
if (violC.length) {
  console.log(`\nC: the document carries one note per revision (${POLICY} notePerRevision). Add the missing note as a copy of`);
  console.log("its history row, `> **Rev N (date) — <row text less its leading **>`, which check-revision-fragments rule O accepts;");
  console.log("a PR that bumps the document writes its own as `> **Rev {SERIAL to} ({date}) — …**` (rule P).");
}
process.exit(violA.length || violB.length || violC.length ? 1 : 0);
