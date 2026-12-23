#!/usr/bin/env bun
/**
 * Verify that a pull request follows the revision scheme in force (docs/revisions/policy.json).
 *
 * The decision: docs/human-input/np-qms-dc-001-revision-assignment.md (option A, the principal, 2026-11-02). Hand-
 * assigned revision numbers collided whenever two sessions worked in parallel (125 commits touched the DHF in
 * two weeks). In mode `assign-at-merge` a PR writes no revision number; it adds one fragment
 * (docs/revisions/pending/<slug>.md) and the assign-revisions workflow writes the numbers when the PR merges
 * (scripts/assign-revisions.ts). This gate holds the PR to that. In mode `hand` (the mode the repository ships in,
 * until the workflow's GitHub App secrets exist) it checks only that any fragment present can be read.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-revision-fragments.ts --self-test
 * CI-Self-Test-Reads-Tree: imports scripts/revision-lib.ts, shared with assign-revisions.ts, and scripts/check-md-tables.ts for its table scan (rule N), which a lone copy of this file does not have; every fixture is built in a temporary repository
 * CI-Scans: every controlled document under docs/ and every fragment under docs/revisions/pending/
 * CI-Scan-Paths: docs/**
 *   (Declared here, not at the end: gatesOf() in check-ci-scope.ts and check-gate-coverage.ts read only a file's
 *   first 80 lines, and this header outgrew them.)
 *
 * What it checks, against the PR's own changes (the diff from the base, HEAD^1 on a pull_request merge checkout):
 *
 *   F. every fragment under docs/revisions/pending/ parses (assign-revisions.ts would accept it);
 *   G. a PR adds at most one fragment (one DHF bump per PR); its fragments, here and in J, L, N and P, are those it adds;
 *   H. a PR does not write an assigned number: it changes no `**Revision:**` of an existing controlled document, adds no
 *      history row (a row whose number the base lacked) to a document or to a docs/reference/*-revision-history.md, and
 *      changes no `Rev` cell of the NP-DHF-001 index. New documents (absent from the base) start at their first revision
 *      by hand, and the text of an existing history row may be corrected;
 *   J. every existing controlled document whose text changed is named by a `## <serial>` section, and the DHF, if it
 *      changed or any other section exists, by `## DHF` (the principal, 2026-11-02: a change without a bump fails);
 *   K. a PR adds no entry to docs/status/completed-decisions.md (no `- ` line the base lacked): the entry goes in the
 *      fragment's `## LOG` section and the workflow appends it at merge. Every PR used to append to that file's last
 *      line, so any two in flight conflicted there. The header (lines that are not entries) may still be edited;
 *   L. a PR does not number a CLAUDE.md revision: it changes no `**Revision:** N (current)` in CLAUDE.md, no Rev cell
 *      of CLAUDE.md's row in the NP-DHF-001 index, and adds no `**Rev N (date)` entry to
 *      docs/reference/claude-md-revision-history.md; and a PR that changes CLAUDE.md has a `## CLAUDE.md` section,
 *      which holds the history entry. The workflow numbers it at merge;
 *   M. a PR leaves each in-place page as it is on the base: docs/status/pending-decisions.md, whose edit goes in the
 *      fragment as `## OPEN` hunks, and docs/human-input/README.md, whose edit goes as `## INPUT` hunks
 *      (`bun scripts/assign-revisions.ts --convert-open` writes both), and the workflow applies them at merge. PRs that
 *      edited neighbouring items or index rows conflicted, because git refuses adjacent changed lines;
 *   N. every pending fragment's hunks apply to their page, the others' first in the order the workflow takes them and
 *      this PR's last (a fragment already queued on the base that this PR edits, such as a repair to a stuck one, keeps
 *      its place in that order), so an edit written against an older page fails here and not on `main`. With `main` requiring a
 *      branch to be up to date, this runs again whenever another PR's edit lands first. An insertion hunk (`after:` /
 *      `before:`) whose line with content is already on the page fails too: a replacement applied twice fails because
 *      its lines are gone, but an insertion applied twice adds its items twice. #1341, stacked on #1338's branch,
 *      brought #1338's applied and deleted fragment back to `main` in its squash merge, and nothing caught it; this job
 *      checks out two commits, so the rule reads the page, not git history. Lines with no letter or digit (blank, `>`,
 *      `|---|`) are layout and exempt. N also fails a hunk that leaves a table on its page with a row of the wrong cell
 *      count (check-md-tables.ts): such a hunk applies cleanly and then stops assign-revisions on `main` (an OI-SVC-08
 *      INPUT row one `|` short stopped it for six merges, 2026-12-09);
 *   O. a PR adds no revision callout with a hand-written number to an existing controlled document: a new callout is
 *      written `> **Rev {SERIAL to} (date) …**` and the workflow writes the number at merge. A number written by hand
 *      guesses what the merge will assign, and a guess that loses the race names another change's revision: two callouts
 *      with one number, the defect check-rev-callouts.ts rule A finds (NP-NPPS-REF-001's Rev 38 pair, fixed in #1109,
 *      had the same shape, though the assigner made that one, not a hand). check-rev-callouts.ts rule B
 *      catches a guess above the document's revision; this catches the rest, a new callout at or below it. Two edits to
 *      an existing callout stay open: renumbering one in place (a removed callout line identical but for its number,
 *      the #1109 correction) and correcting its text (a removed callout line with the same number and date). A callout
 *      is a line that starts `**Rev N (`, with or without `> `, outside fenced code. New documents start by hand, as
 *      under H.
 *      Two kinds of new callout record a revision already assigned, so they are not guesses and pass:
 *        (a) a copy of a row. Its number, date and text repeat a row of the document's revision history table on the
 *            base (or of docs/reference/<serial>-revision-history.md), the text being the row's description less a
 *            leading `**`: `> **Rev 35 (2026-11-09) — <row text>`. The text is part of the match because the date is
 *            not unique: a document often takes several revisions in one day (NP-NPPS-REF-001 took 57 to 62 on
 *            2026-12-06), so a hand-written next number dated today could match another change's row on number and
 *            date alone. Only a callout that also says what that row says is a record of it.
 *        (b) a letter relabel. A removed callout line `**Rev B (` that is identical to the added line apart from the
 *            letter, which becomes its integer under NP-CONV-001 §4.1 (positional and total: A=1 … Z=26, AA=27).
 *      A revision older than the first table row (NP-NPPS-REF-001's first issue, Rev A of 2026-05-17) has no row, and
 *      its only evidence is the document's front matter in git history. That is not exempt: the job that runs this gate
 *      checks out two commits (tooling-ci.yml, fetch-depth: 2), so the gate could not see the evidence and would have to
 *      take the callout on trust, which is the hole this rule closes. A first issue changes nothing that a callout could
 *      mark, so its note is not missing; a row for it would be the record, added through a fragment's history text.
 *   P. a PR that bumps a document listed in docs/revisions/policy.json `notePerRevision` adds that revision's note: a
 *      callout `> **Rev {SERIAL to} ({date}) — …**` the base lacks, in that document. Those documents carry one note per
 *      revision (NP-NPPS-REF-001 since #1266 and #1295), and without this every PR could leave its revision without one:
 *      Rev 65, 67 and 68 landed so within a day of the backfill. The list is opt-in because most documents note only some
 *      revisions; check-rev-callouts.ts rule C holds a listed document to a note for every revision it has reached.
 *   Q. a PR adds no placeholder (`{date}`, `{X to}`, `{X from}`, `{X from → to}`) the merge will not fill: only a fragment's
 *      `text:` lines and the documents it bumps are filled (UC-136 kept "({date})" from #1297, 8543a83b). In lines added
 *      to docs/**.md outside docs/revisions/: in a file the fragment does not bump, one outside inline or fenced code
 *      fails; in one it bumps, a token naming a target with no section fails (the assigner stops on it at merge). The
 *      in-place pages are M's and an unnamed controlled document J's. docs/revisions/README.md, "Nowhere else".
 *
 * Only for pull requests: on `main` the assign-revisions workflow's own commits change exactly what H forbids.
 */
import { createHash } from "crypto";
import { mkdirSync, mkdtempSync, readdirSync, rmSync, writeFileSync } from "fs";
import { existsSync, readFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";
import {
  CLAUDE_DHF_ROW, CLAUDE_ENTRY, CLAUDE_FILE, CLAUDE_HISTORY, CLAUDE_REV_LINE, CLAUDE_TARGET, DATE_TOKEN, DECISIONS_FILE, DHF_FILE, IN_PLACE_PAGES, INPUT_FILE, OPEN_FILE,
  ReappliedHunk, applyOpen, hasTokens, hunksFor, pendingFragments, tokenTargets, DHF_SERIAL, HISTORY_ROW, PENDING_DIR, REV_LINE, SERIAL, DATE,
  controlledDocs, git, logEntries, notePerRevision, parseFragment, readMode, revOf, show, type Fragment,
} from "./revision-lib";
import { scan as scanTables } from "./check-md-tables";

const INDEX_REV = new RegExp(String.raw`^\| (${SERIAL})(?: \([^)]*\))? \|.*\| (\d+) \| ${DATE} \| \[`);

const historyNumbers = (t: string | null): Set<number> => {
  const s = new Set<number>();
  for (const l of (t ?? "").split("\n")) { const m = HISTORY_ROW.exec(l); if (m) s.add(Number(m[1])); }
  return s;
};
const indexRevs = (t: string | null): Map<string, string> => {
  const m = new Map<string, string>();
  for (const l of (t ?? "").split("\n")) {
    if (!INDEX_REV.test(l)) continue;
    const c = l.split("|");
    m.set(c[1].trim(), l);
  }
  return m;
};
const CALLOUT = /^(?:>\s*)?\*\*Rev\s+(\d+)\s*\(([^)]*)\)/;
/** The literal-numbered revision callout lines of a document, outside fenced code. A `{SERIAL to}` token is not one. */
export const calloutLines = (t: string): string[] => {
  const out: string[] = [];
  let fence = false;
  for (const l of t.split("\n")) {
    if (/^\s*(```|~~~)/.test(l)) { fence = !fence; continue; }
    if (!fence && CALLOUT.test(l)) out.push(l);
  }
  return out;
};
const LETTER_CALLOUT = /^((?:>\s*)?\*\*Rev\s+)([A-Z]{1,2})(?=\s*\()/;
/** NP-CONV-001 §4.1: a letter revision's integer, positional and total (A=1 … Z=26, AA=27). */
export const letterRev = (x: string): number => [...x].reduce((n, c) => n * 26 + c.charCodeAt(0) - 64, 0);
/** The letter-revision callout lines of a document (`**Rev B (`), outside fenced code. */
const letterCalloutLines = (t: string): string[] => {
  const out: string[] = [];
  let fence = false;
  for (const l of t.split("\n")) {
    if (/^\s*(```|~~~)/.test(l)) { fence = !fence; continue; }
    if (!fence && LETTER_CALLOUT.test(l)) out.push(l);
  }
  return out;
};
/** The callout text that copies a history row: `<number>|<date>|<description less a leading **>`. */
const rowKey = (n: string, date: string, text: string): string => `${n}|${date}|${text.trim().replace(/^\*\*/, "")}`;
/** Exemption (a): the rows of the given texts (a document and its linked history file, on the base) as callout keys. */
export const assignedRows = (...texts: (string | null)[]): Set<string> => {
  const s = new Set<string>();
  for (const t of texts) for (const l of (t ?? "").split("\n")) {
    const m = HISTORY_ROW.exec(l);
    if (m) s.add(rowKey(m[1], m[2], m[4]));
  }
  return s;
};
const calloutRowKey = (l: string): string | null => {
  const m = /^(?:>\s*)?\*\*Rev\s+(\d+)\s*\((\d{4}-\d{2}-\d{2})\)\s*—\s*(.*)$/.exec(l);
  return m ? rowKey(m[1], m[2], m[3]) : null;
};

/**
 * Rule O: the callouts `h` adds to `b` with a hand-written number, less renumberings and text corrections of existing
 * ones, letter relabels (b), and copies of a row in `rows` (a, from assignedRows on the base).
 */
export function handNumberedCallouts(b: string, h: string, rows: Set<string> = new Set()): string[] {
  const removed = calloutLines(b), added: string[] = [];
  for (const l of calloutLines(h)) {
    const i = removed.indexOf(l);
    if (i >= 0) removed.splice(i, 1); else added.push(l);
  }
  const lettersLeft = letterCalloutLines(h), lettersRemoved: string[] = [];
  for (const l of letterCalloutLines(b)) {
    const i = lettersLeft.indexOf(l);
    if (i >= 0) lettersLeft.splice(i, 1); else lettersRemoved.push(l);
  }
  const relabel = (r: string): string => r.replace(LETTER_CALLOUT, (_, p: string, x: string) => `${p}${letterRev(x)}`);
  const key = (l: string): { rev: string; date: string | null; rest: string } => {
    const m = CALLOUT.exec(l) as RegExpExecArray;
    return { rev: m[1], date: /\d{4}-\d{2}-\d{2}/.exec(m[2])?.[0] ?? null, rest: l.replace(/\*\*Rev\s+\d+/, "**Rev #") };
  };
  return added.filter((l) => {
    const a = key(l);
    const i = removed.findIndex((r) => { const k = key(r); return k.rest === a.rest || (k.rev === a.rev && k.date === a.date); });
    if (i >= 0) { removed.splice(i, 1); return false; }
    const j = lettersRemoved.findIndex((r) => relabel(r) === l);
    if (j >= 0) { lettersRemoved.splice(j, 1); return false; }
    const k = calloutRowKey(l);
    return k === null || !rows.has(k);
  });
}

/** Rule P: how many note lines of document `serial` carry its unassigned `{SERIAL to}` token, outside fenced code. */
export const tokenNotes = (t: string, serial: string): number => {
  const lit = serial.replace(/[.*+?^${}()|[\]\\-]/g, "\\$&");   // every regex metacharacter, backslash included
  const re = new RegExp(String.raw`^(?:>\s*)?\*\*Rev\s+\{${lit} to\}\s*\(`);
  let fence = false, n = 0;
  for (const l of t.split("\n")) {
    if (/^\s*(```|~~~)/.test(l)) { fence = !fence; continue; }
    if (!fence && re.test(l)) n++;
  }
  return n;
};

/** The 1-based numbers of the lines the working tree adds to `file` against `base` (a zero-context diff's hunk heads). */
const addedLineNumbers = (root: string, base: string, file: string): number[] => {
  const out: number[] = [];
  for (const l of git(root, "diff", "--unified=0", "--no-color", "--no-ext-diff", base, "--", file).split("\n")) {
    const m = /^@@ -\S+ \+(\d+)(?:,(\d+))? @@/.exec(l);
    if (m) for (let i = 0; i < Number(m[2] ?? 1); i++) out.push(Number(m[1]) + i);
  }
  return out;
};
/**
 * Rule Q (a): of the lines of `text` numbered in `added`, those holding a placeholder (`{date}` or a revision token)
 * outside inline code and outside fenced code, with their numbers. A placeholder quoted in backticks describes the
 * syntax and is not one.
 */
export function strayPlaceholders(text: string, added: readonly number[]): { n: number; line: string }[] {
  const want = new Set(added), out: { n: number; line: string }[] = [];
  let fence = false;
  text.split("\n").forEach((l, i) => {
    if (/^\s*(```|~~~)/.test(l)) { fence = !fence; return; }
    if (fence || !want.has(i + 1)) return;
    const bare = l.replace(/(`+)[\s\S]*?\1/g, "");
    if (hasTokens(bare) || bare.includes(DATE_TOKEN)) out.push({ n: i + 1, line: l });
  });
  return out;
}

const revCell = (l: string): string => /\| (\d+) \| \d{4}-\d{2}-\d{2} \| \[/.exec(l)?.[1] ?? "";

export interface Verdict { violations: string[]; documents: number; fragments: number }

export function evaluate(root: string, base: string | null): Verdict {
  const v: string[] = [];
  const docs = controlledDocs(root);
  const dir = join(root, PENDING_DIR);
  const fragFiles = existsSync(dir) ? readdirSync(dir).filter((f) => f.endsWith(".md") && f.toLowerCase() !== "readme.md") : [];
  const frags: Fragment[] = [];
  for (const f of fragFiles) {
    const p = parseFragment(`${PENDING_DIR}/${f}`, readFileSync(join(dir, f), "utf8"));
    if (typeof p === "string") v.push(`F: ${p}`); else frags.push(p);
  }
  const verdict = (): Verdict => ({ violations: v, documents: docs.size, fragments: fragFiles.length });
  if (readMode(root) === "hand" || base === null) return verdict();

  const changed = git(root, "diff", "--name-only", base, "HEAD").split("\n").filter(Boolean);
  // This PR's own fragments (G, J, L, P) are the ones it adds, paths the base lacks, as --convert-open finds the
  // branch's fragment. One it edits was added by another PR, is on the base, and stays that PR's: it names no document
  // for this one (J, L, P) and is not counted against this PR's one fragment (G), so one PR can repair several queued
  // fragments, or repair one and carry its own. N keeps it in its queued place (`order` below, #1363). Counted as the
  // PR's own, a repair to #1340's fragment that carried a second repair failed G (2026-12-10). `addedFrags` is every
  // fragment this PR adds or edits: N names a failing one without the advice to wait for the workflow, because this PR
  // is changing it. --no-renames: a fragment moved to a path the base lacks is a new one, as the workflow will date it.
  const addedFrags = changed.filter((f) => f.startsWith(`${PENDING_DIR}/`) && f.endsWith(".md") && f.toLowerCase() !== `${PENDING_DIR}/readme.md` && existsSync(join(root, f)));
  const isNew = new Set(git(root, "diff", "--name-only", "--no-renames", "--diff-filter=A", base, "HEAD", "--", PENDING_DIR).split("\n"));
  const ownFrags = addedFrags.filter((f) => isNew.has(f));
  if (ownFrags.length > 1) v.push(`G: this PR adds ${ownFrags.length} fragments (${ownFrags.join(", ")}); one DHF bump per PR means one fragment`);
  const named = new Set<string>();
  let claudeSection = false;
  for (const f of frags) if (ownFrags.includes(f.path)) {
    for (const s of f.sections) named.add(s.target);
    if (f.claude.length > 0) claudeSection = true;
  }

  const listed = notePerRevision(root);
  const POLICY = "docs/revisions/policy.json notePerRevision";
  for (const [file, serial] of docs) {
    const b = show(root, base, file);
    if (b === null) continue;                                     // a new document: first revision by hand
    const h = readFileSync(join(root, file), "utf8");
    if (b === h) continue;
    const rb = revOf(b), rh = revOf(h);
    if (rb !== rh) v.push(`H: ${file} changes its **Revision:** from ${rb} to ${rh}; the workflow assigns it (docs/revisions/README.md)`);
    const newRows = [...historyNumbers(h)].filter((n) => !historyNumbers(b).has(n));
    if (newRows.length > 0) v.push(`H: ${file} adds history row(s) ${newRows.join(", ")}; the workflow writes them from the fragment`);
    const rows = assignedRows(b, show(root, base, `docs/reference/${serial.toLowerCase()}-revision-history.md`));
    for (const l of handNumberedCallouts(b, h, rows)) {
      const n = (CALLOUT.exec(l) as RegExpExecArray)[1];
      v.push(`O: ${file} adds a callout numbered Rev ${n} by hand ("${l.slice(0, 60)}…"); write it as "**Rev {${serial === DHF_SERIAL ? "DHF" : serial} to} (date)" and the workflow numbers it at merge (a note for a revision already assigned passes as a copy of its history row: same number, date and text, docs/revisions/README.md)`);
    }
    const target = serial === DHF_SERIAL ? "DHF" : serial;
    if (file === DHF_FILE) {
      const bi = indexRevs(b), hi = indexRevs(h);
      for (const [s, line] of hi) {
        const old = bi.get(s);
        if (old !== undefined && revCell(old) !== revCell(line)) v.push(`H: ${DHF_FILE} changes the Rev cell of ${s} from ${revCell(old)} to ${revCell(line)}; the workflow assigns it`);
      }
    }
    if (named.has(target) && listed.has(serial) && tokenNotes(h, serial) <= tokenNotes(b, serial)) {
      v.push(`P: ${file} takes a new revision but this PR adds no note for it; it carries one note per revision (${POLICY}), so add "> **Rev {${serial} to} ({date}) — …**" beside the change or at the end of its revision notes`);
    }
    if (!named.has(target)) v.push(`J: ${file} changed but no fragment of this PR has a "## ${target}" section: add docs/revisions/pending/<slug>.md`);
  }
  for (const f of changed) {
    const m = /^docs\/reference\/(np-[a-z0-9-]+)-revision-history\.md$/.exec(f);
    if (!m || !existsSync(join(root, f))) continue;
    const b = show(root, base, f);
    const newRows = [...historyNumbers(readFileSync(join(root, f), "utf8"))].filter((n) => !historyNumbers(b).has(n));
    if (newRows.length > 0) v.push(`H: ${f} adds history row(s) ${newRows.join(", ")}; the workflow writes them from the fragment`);
  }
  if (named.size > 0 && !named.has("DHF")) v.push(`J: the fragment has no "## DHF" section`);
  const fileOfTarget = new Map([...docs].map(([f, s]) => [s === DHF_SERIAL ? "DHF" : s, f]));
  const filled = new Set([...named].map((t) => fileOfTarget.get(t)).filter((f): f is string => f !== undefined));
  const assigned = new Set([...named, ...(claudeSection ? [CLAUDE_TARGET] : [])]);
  const inPlace = new Set(IN_PLACE_PAGES.map((p) => p.file));
  for (const f of changed) {
    if (!/^docs\/.+\.md$/.test(f) || f.startsWith("docs/revisions/") || inPlace.has(f) || !existsSync(join(root, f))) continue;
    if (docs.has(f) && !filled.has(f)) continue;                 // J reports it
    const text = readFileSync(join(root, f), "utf8"), added = addedLineNumbers(root, base, f);
    if (filled.has(f)) {
      const lines = text.split("\n");
      for (const n of added) for (const t of new Set(tokenTargets(lines[n - 1] ?? ""))) {
        if (!assigned.has(t)) v.push(`Q: ${f}:${n} uses a {${t} …} token but the fragment has no "## ${t}" section, so the assign-revisions workflow would stop at merge with no revision for it; add the section or write the number`);
      }
    } else for (const p of strayPlaceholders(text, added)) {
      v.push(`Q: ${f}:${p.n} adds a placeholder ("${p.line.trim().slice(0, 80)}…") that nothing fills: the assign-revisions workflow fills {date} and revision tokens only in a fragment's text: lines and in the documents the fragment bumps, and this file is neither. Write the date or number itself, or quote the token in backticks if the line describes it (docs/revisions/README.md)`);
    }
  }
  const cb = show(root, base, CLAUDE_FILE);
  if (cb !== null && existsSync(join(root, CLAUDE_FILE))) {
    const ch = readFileSync(join(root, CLAUDE_FILE), "utf8");
    const rb = CLAUDE_REV_LINE.exec(cb)?.[1], rh = CLAUDE_REV_LINE.exec(ch)?.[1];
    if (rb !== rh) v.push(`L: ${CLAUDE_FILE} changes its **Revision:** from ${rb} to ${rh}; the workflow assigns it from the fragment's "## ${CLAUDE_FILE}" section`);
    if (cb !== ch && !claudeSection) v.push(`L: ${CLAUDE_FILE} changed but no fragment of this PR has a "## ${CLAUDE_FILE}" section (its revision-history entry)`);
  }
  const claudeRow = (t: string | null): string | undefined => (t ?? "").split("\n").map((l) => CLAUDE_DHF_ROW.exec(l)?.[1]).find((x) => x !== undefined);
  const dhfBase = show(root, base, DHF_FILE);
  if (dhfBase !== null && existsSync(join(root, DHF_FILE)) && claudeRow(dhfBase) !== claudeRow(readFileSync(join(root, DHF_FILE), "utf8"))) {
    v.push(`L: ${DHF_FILE} changes the Rev cell of the CLAUDE.md row; the workflow assigns it`);
  }
  if (changed.includes(CLAUDE_HISTORY) && existsSync(join(root, CLAUDE_HISTORY))) {
    const revs = (t: string | null): Set<string> => new Set((t ?? "").split("\n").map((l) => CLAUDE_ENTRY.exec(l)?.[1]).filter((x): x is string => x !== undefined));
    const had = revs(show(root, base, CLAUDE_HISTORY));
    const added = [...revs(readFileSync(join(root, CLAUDE_HISTORY), "utf8"))].filter((n) => !had.has(n));
    if (added.length > 0) v.push(`L: ${CLAUDE_HISTORY} adds Rev ${added.join(", ")} by hand; write the entry in the fragment's "## ${CLAUDE_FILE}" section ("**Rev {CLAUDE.md to} ({date}) — …")`);
  }
  const byPath = new Map(frags.map((f) => [f.path, f]));
  // A fragment this PR adds goes last. One already queued on the base keeps its place even when this PR edits it: the
  // workflow still takes it oldest first. A repair to a stuck fragment (#1353's, and the OI-SVC-01 fragment's deletion
  // of the OI-SVC-01 to OI-SVC-09 second copy) was otherwise dry-run behind the fragments queued after it, and failed.
  const queued = (p: string): boolean => show(root, base, p) !== null;
  const order = [...pendingFragments(root, base).filter((p) => !addedFrags.includes(p) || queued(p)), ...addedFrags.filter((p) => !queued(p))];
  for (const { key, file } of IN_PLACE_PAGES) {
    if (changed.includes(file) && show(root, base, file) !== (existsSync(join(root, file)) ? readFileSync(join(root, file), "utf8") : null)) {
      v.push(`M: ${file} is edited directly; run \`bun scripts/assign-revisions.ts --convert-open\` to move the edit into the fragment as "## ${key}" hunks, which the workflow applies at merge`);
    }
    if (!existsSync(join(root, file))) continue;
    let page = readFileSync(join(root, file), "utf8");
    // A table row a hunk writes with the wrong cell count applies cleanly, and then assign-revisions stops on `main`
    // when check-md-tables.ts fails after it (OI-SVC-08's INPUT row, short its Status `|`, stopped six merges). The
    // rows already wrong on the page are not this rule's; a row is keyed by its text, since hunks move line numbers.
    const rowText = (x: string): string => x.replace(/^\d+: /, "");
    const known = new Set(scanTables(page).map(rowText));
    for (const p of order) {
      const hs = hunksFor(byPath.get(p)?.open ?? [], file);
      if (hs.length === 0) continue;
      const theirs = addedFrags.includes(p) ? "" : " (another PR's fragment, waiting for the assign-revisions workflow: let it run, then update this branch)";
      try { page = applyOpen(page, hs, p); } catch (e) {
        const why = theirs === "" ? "" : e instanceof ReappliedHunk
          ? " (a fragment already on main: delete it there, or merge main once a PR that deletes it has landed)"
          : theirs;
        v.push(`N: ${(e as Error).message}${why}`);
        break;
      }
      const bad = scanTables(page).filter((x) => !known.has(rowText(x)));
      if (bad.length > 0) {
        v.push(`N: ${p} leaves a table in ${file} with a row of the wrong cell count (check-md-tables.ts), at ${bad.join("; ")}${theirs}`);
        break;
      }
    }
  }
  if (changed.includes(DECISIONS_FILE) && existsSync(join(root, DECISIONS_FILE))) {
    const had = new Set(logEntries(show(root, base, DECISIONS_FILE)));
    const added = logEntries(readFileSync(join(root, DECISIONS_FILE), "utf8")).filter((l) => !had.has(l));
    if (added.length > 0) v.push(`K: ${DECISIONS_FILE} gains ${added.length} entr${added.length === 1 ? "y" : "ies"} ("${added[0].slice(0, 60)}…"); move ${added.length === 1 ? "it" : "them"} to the "## LOG" section of docs/revisions/pending/<slug>.md, one "text:" line each, and the workflow appends ${added.length === 1 ? "it" : "them"} at merge`);
  }
  return verdict();
}

// ── Self-test ────────────────────────────────────────────────────────────────

function selfTest(): void {
  let failures = 0;
  const check = (ok: boolean, msg: string): void => { if (!ok) { failures++; console.error(`FAIL: ${msg}`); } else console.log(`PASS: ${msg}`); };
  const row = (n: number): string => `| ${n} | 2026-10-0${Math.min(n, 9)} | Eng | text ${n} |`;
  const hist = (n: number): string => `| Rev | Date | Author | Description |\n|---|---|---|---|\n${Array.from({ length: n }, (_, i) => row(i + 1)).join("\n")}\n`;
  const doc = (rev: number, body: string): string => `**Document:** NP-SW-001\n**Revision:** ${rev}\n**Date:** 2026-10-01\n\n${body}\n\n${hist(rev)}`;
  const dhf = (dr: number, sr: number): string =>
    `**Document:** NP-DHF-001\n**Revision:** ${dr}\n**Date:** 2026-10-01\n\n| Serial | Title | Rev | Date | File | Status | Owner |\n|---|---|---|---|---|---|---|\n` +
    `| NP-DHF-001 | DHF | ${dr} | 2026-10-01 | [a](./np_dhf_001.md) | ACTIVE | QMS |\n| NP-SW-001 | SW | ${sr} | 2026-10-01 | [b](./np_sw_001.md) | ACTIVE | QMS |\n`;
  const frag = "## DHF\nauthor: A\ntext: **{NP-SW-001 from → to}: x.**\n## NP-SW-001\nauthor: A\ntext: **x**\n";

  /** Build a repo whose main is the base, then a branch with the edit `f` applied and committed. */
  const scenario = (mode: string, f: (w: (p: string, t: string) => void, r: string) => void): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_sw_001.md", doc(2, "body"));
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/reference/np-dhf-001-revision-history.md", hist(2));
      w("docs/revisions/policy.json", JSON.stringify({ mode }));
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      f(w, r);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const codes = (x: Verdict): string => x.violations.map((s) => s[0]).sort().join("");
  const A = "assign-at-merge";

  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag); })) === "", "a content change with its fragment passes");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag); })) === "" &&
        scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag); }).fragments === 1, "and the gate reports the population it read");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); })).includes("J"), "a controlled document changed with no fragment fails (J)");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(3, "new body")); w(`${PENDING_DIR}/x.md`, frag); })).includes("H"), "a hand-bumped Revision fails (H)");
  check(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "body").replace("**Revision:** 2", "**Revision:** 3")); w(`${PENDING_DIR}/x.md`, frag); }).violations.some((s) => /changes its \*\*Revision/.test(s)), "a Revision line changed on its own fails (H)");
  check(scenario(A, (w) => { w("docs/np_sw_001.md", doc(3, "body")); w(`${PENDING_DIR}/x.md`, frag); }).violations.some((s) => /adds history row/.test(s)), "a hand-added history row fails (H)");
  check(codes(scenario(A, (w) => { w("docs/np_dhf_001.md", dhf(2, 3)); w(`${PENDING_DIR}/x.md`, frag); })).includes("H"), "a hand-changed DHF Rev cell fails (H)");
  check(codes(scenario(A, (w) => { w("docs/reference/np-dhf-001-revision-history.md", hist(3)); w(`${PENDING_DIR}/x.md`, frag); })).includes("H"), "a hand-added DHF history row fails (H)");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag); w(`${PENDING_DIR}/y.md`, frag); })).includes("G"), "two fragments fail (G)");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, "## DHF\nauthor: A\ntext: a | b\n"); })).includes("F"), "a fragment that cannot be read fails (F)");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, "## DHF\nauthor: A\ntext: t\n"); })).includes("J"), "a changed document the fragment does not name fails (J)");
  check(codes(scenario(A, (w) => { w("docs/np_dhf_001.md", dhf(2, 2).replace("DHF |", "DHF index |")); })).includes("J"), "a hand edit to the DHF with no fragment fails (J)");
  check(codes(scenario(A, (w) => { w("docs/new.txt", "x"); })) === "", "a PR that touches no controlled document passes");
  // Rule O. The base document carries one callout, Rev 1; a branch adds or edits callouts and has its fragment.
  const cdoc = (body: string): string => doc(2, `> **Rev 1 (2026-10-01) — the first note.**\n\n${body}`);
  const oScenario = (mode: string, edited: string): Verdict => scenario(mode, (w) => { w("docs/np_sw_001.md", edited); w(`${PENDING_DIR}/x.md`, frag); });
  const withBase = (f: (w: (p: string, t: string) => void) => void) => (mode: string): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_sw_001.md", cdoc("body"));
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/reference/np-dhf-001-revision-history.md", hist(2));
      w("docs/revisions/policy.json", JSON.stringify({ mode }));
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      f(w);
      w(`${PENDING_DIR}/x.md`, frag);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  check(oScenario(A, doc(2, "body\n\n> **Rev 2 (2026-10-02) — a note.**")).violations.some((x) => /^O: docs\/np_sw_001\.md adds a callout numbered Rev 2 by hand/.test(x)),
    "a new callout with a hand-written number fails (O), even at the document's own revision");
  check(codes(oScenario(A, doc(2, "body\n\n> **Rev {NP-SW-001 to} (2026-10-02) — a note.**"))) === "", "the same callout written as a token passes");
  check(codes(oScenario(A, doc(2, "body\n\n**Rev 1 (2026-10-02):** a note, no blockquote."))).includes("O"), "a hand-numbered callout without the blockquote fails too (O)");
  check(codes(oScenario(A, doc(2, "body\n\n```\n> **Rev 2 (2026-10-02)** quoted\n```"))) === "", "a callout inside fenced code is not one");
  check(codes(withBase((w) => w("docs/np_sw_001.md", cdoc("new body").replace("**Rev 1 (", "**Rev 2 (")))(A)) === "",
    "renumbering an existing callout in place passes (the #1109 correction)");
  check(codes(withBase((w) => w("docs/np_sw_001.md", cdoc("new body").replace("the first note", "the first note, corrected")))(A)) === "",
    "correcting the text of an existing callout passes (same number and date)");
  check(codes(withBase((w) => w("docs/np_sw_001.md", cdoc("new body") + "\n> **Rev 1 (2026-10-01) — the first note.**\n"))(A)).includes("O"),
    "a second copy of an existing callout is a new callout and fails (O)");
  // Rule O exemption (a): a note that copies a history row on the base. The fixture's row 2 is "| 2 | 2026-10-02 | Eng | text 2 |".
  check(codes(oScenario(A, doc(2, "body\n\n> **Rev 2 (2026-10-02) — text 2"))) === "", "a note copying an assigned row's number, date and text passes (O, a)");
  check(codes(oScenario(A, doc(2, "body\n\n**Rev 2 (2026-10-02) — text 2"))) === "", "and so does the same copy without the blockquote");
  check(codes(oScenario(A, doc(2, "body\n\n> **Rev 2 (2026-10-03) — text 2"))).includes("O"), "near miss: the row's number and text with another date fails (O)");
  check(codes(oScenario(A, doc(2, "body\n\n> **Rev 1 (2026-10-02) — text 2"))).includes("O"), "near miss: the row's date and text under another number fails (O)");
  check(codes(oScenario(A, doc(2, "body\n\n> **Rev 2 (2026-10-02) — another change made that day."))).includes("O"),
    "near miss: the row's number and date with other text fails (O): a same-day guess of the next number");
  check(codes(scenario(A, (w) => { w("docs/np_sw_001.md", doc(3, "body\n\n> **Rev 3 (2026-10-03) — text 3")); w(`${PENDING_DIR}/x.md`, frag); })).includes("O"),
    "near miss: a copy of a row the same PR adds fails (O), as the row does (H)");
  check(codes(withBase((w) => w("docs/np_sw_001.md", cdoc("new body") + "\n> **Rev 2 (2026-10-02) — text 2\n"))(A)) === "",
    "a note copying a row passes beside existing callouts too");
  check(codes(scenario(A, (w) => { w("docs/np_dhf_001.md", dhf(2, 2) + "\n> **Rev 2 (2026-10-02) — text 2\n"); w(`${PENDING_DIR}/x.md`, frag); })) === "",
    "a DHF note copying a row of its linked docs/reference history file passes (O, a)");
  check(codes(scenario(A, (w) => { w("docs/np_dhf_001.md", dhf(2, 2) + "\n> **Rev 2 (2026-10-02) — text 9\n"); w(`${PENDING_DIR}/x.md`, frag); })).includes("O"),
    "near miss: a DHF note whose text is no row of the linked history file fails (O)");
  // Rule O exemption (b): a letter callout relabelled in place to its NP-CONV-001 §4.1 integer.
  const ldoc = (callout: string): string => doc(2, `${callout}\n\nbody`);
  const lScenario = (from: string, to: string): Verdict => scenario(A, (w, r) => {
    w("docs/np_sw_001.md", ldoc(from)); git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "letter on main");
    git(r, "branch", "-f", "main"); w("docs/np_sw_001.md", ldoc(to)); w(`${PENDING_DIR}/x.md`, frag);
  });
  check(letterRev("A") === 1 && letterRev("B") === 2 && letterRev("Z") === 26 && letterRev("AA") === 27, "the §4.1 mapping: A=1, B=2, Z=26, AA=27");
  check(codes(lScenario("> **Rev B (2026-07-17) — zones.** Text.", "> **Rev 2 (2026-07-17) — zones.** Text.")) === "", "relabelling Rev B to Rev 2 in place passes (O, b)");
  check(codes(lScenario("**Rev AA (2026-07-17):** zones.", "**Rev 27 (2026-07-17):** zones.")) === "", "and Rev AA to Rev 27, without the blockquote");
  check(codes(lScenario("> **Rev B (2026-07-17) — zones.** Text.", "> **Rev 3 (2026-07-17) — zones.** Text.")).includes("O"), "near miss: Rev B relabelled to the wrong integer fails (O)");
  check(codes(lScenario("> **Rev B (2026-07-17) — zones.** Text.", "> **Rev 2 (2026-07-18) — zones.** Text.")).includes("O"), "near miss: a relabel that also changes the date fails (O)");
  check(codes(lScenario("> **Rev B (2026-07-17) — zones.** Text.", "> **Rev 2 (2026-07-17) — zones.** Text, edited.")).includes("O"), "near miss: a relabel that also changes the text fails (O)");
  check(codes(lScenario("> **Rev B (2026-07-17) — zones.** Text.", "> **Rev B (2026-07-17) — zones.** Text.\n\n> **Rev 2 (2026-07-17) — zones.** Text.")).includes("O"),
    "near miss: a mapped copy that leaves the letter callout in place is a new callout and fails (O)");
  check(codes(scenario(A, (w) => { w("docs/np_new_001.md", "**Document:** NP-NEW-001\n**Revision:** 1\n\n> **Rev 1 (2026-10-01) — first.**\n"); })) === "",
    "a new document's callouts are numbered by hand, as its revision is");
  check(codes(oScenario("hand", doc(2, "body\n\n> **Rev 3 (2026-10-02) — a note.**"))).includes("O") === false, "in mode hand a hand-numbered callout passes");
  check(codes(scenario(A, (w) => { w("docs/np_new_001.md", "**Document:** NP-NEW-001\n**Revision:** 1\n"); })) === "", "a new document starts at its first revision by hand");
  // Rule P. The policy lists NP-SW-001 (or not); the branch bumps it through its fragment.
  const pScenario = (listed: string[] | undefined, baseBody: string, headBody: string, withFrag = true): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (q: string, t: string): void => { mkdirSync(dirname(join(r, q)), { recursive: true }); writeFileSync(join(r, q), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_sw_001.md", doc(2, baseBody));
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/revisions/policy.json", JSON.stringify(listed === undefined ? { mode: A } : { mode: A, notePerRevision: listed }));
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      w("docs/np_sw_001.md", doc(2, headBody));
      if (withFrag) w(`${PENDING_DIR}/x.md`, frag);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const tok = "> **Rev {NP-SW-001 to} ({date}) — a note.**";
  check(codes(pScenario(["NP-SW-001"], "body", `new body\n\n${tok}`)) === "", "a bump of a listed document with its token note passes (P)");
  check(pScenario(["NP-SW-001"], "body", "new body").violations.some((x) => /^P: docs\/np_sw_001\.md takes a new revision but this PR adds no note/.test(x)),
    "a bump of a listed document with no note fails (P)");
  check(codes(pScenario(undefined, "body", "new body")) === "" && codes(pScenario(["NP-OTHER-001"], "body", "new body")) === "",
    "a bump of a document the policy does not list needs no note");
  check(codes(pScenario(["NP-SW-001"], `body\n\n${tok}`, `new body\n\n${tok}`)).includes("P"),
    "near miss: another PR's token note already on the base does not count for this one (P)");
  check(codes(pScenario(["NP-SW-001"], "body", "new body\n\n> **Rev {NP-SW-0012 to} ({date}) — wrong serial.**")).includes("P"),
    "near miss: a token for another serial is not this document's note (P)");
  check(codes(pScenario(["NP-SW-001"], "body", `new body\n\n\`\`\`\n${tok}\n\`\`\``)).includes("P"),
    "near miss: a token note inside fenced code is not a note (P)");
  check(codes(pScenario(["NP-SW-001"], "body", "new body\n\n> **Rev 2 (2026-10-02) — text 2")).includes("P"),
    "near miss: a row-copy note for an old revision is not the new revision's note (P)");
  check(!codes(pScenario(["NP-SW-001"], "body", "new body", false)).includes("P"), "a change with no fragment section is J's failure, not P's");
  let threw = false;
  try { pScenario(["np-sw-001"], "body", "new body"); } catch { threw = true; }
  check(threw, "a notePerRevision entry that is not a serial is refused");
  const LOG = "docs/status/completed-decisions.md";
  const logBase = "# Log\n\n> header\n\n- **2026-11-01 — old.**\n";
  // The log must exist on main for an edit on the branch to be a diff against it.
  const logScenario = (mode: string, edit: string | null, fragment: string | null): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_sw_001.md", doc(2, "body"));
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/revisions/policy.json", JSON.stringify({ mode }));
      w(LOG, logBase);
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      if (edit !== null) w(LOG, edit);
      if (fragment !== null) w(`${PENDING_DIR}/x.md`, fragment);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  check(codes(logScenario(A, `${logBase}\n- **2026-11-21 — new.**\n`, null)).includes("K"), "an entry appended to the decision log by hand fails (K)");
  check(codes(logScenario(A, null, "## LOG\ntext: **{date} — new.**\n")) === "", "the same entry in a LOG-only fragment passes, with no DHF section");
  check(codes(logScenario(A, logBase.replace("> header", "> a corrected header"), null)) === "", "an edit to the log's header, not an entry, passes");
  check(codes(logScenario("hand", `${logBase}\n- **2026-11-21 — new.**\n`, null)) === "", "in mode hand an entry appended by hand passes");
  const claudeScenario = (mode: string, f: (w: (p: string, t: string) => void) => void): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_sw_001.md", doc(2, "body"));
      w("docs/np_dhf_001.md", dhf(2, 2) + "| — | CLAUDE.md — Project Design Memory | 9 | 2026-11-01 | [CLAUDE.md](../CLAUDE.md) | ACTIVE | REQ |\n");
      w("docs/revisions/policy.json", JSON.stringify({ mode }));
      w("CLAUDE.md", "# C\n**Revision:** 9 (current)  \n\nbody\n");
      w("docs/reference/claude-md-revision-history.md", "## Current revision\n\n**Rev 9 (2026-11-01) — old.**\n");
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      f(w);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const cfrag = "## DHF\nauthor: A\ntext: **CLAUDE.md Rev {CLAUDE.md from → to}.**\n## CLAUDE.md\ntext: **Rev {CLAUDE.md to} ({date}) — t.**\n";
  check(codes(claudeScenario(A, (w) => { w("CLAUDE.md", "# C\n**Revision:** 9 (current)  \n\nnew body\n"); w(`${PENDING_DIR}/x.md`, cfrag); })) === "", "a CLAUDE.md change with its CLAUDE.md section passes");
  check(codes(claudeScenario(A, (w) => { w("CLAUDE.md", "# C\n**Revision:** 9 (current)  \n\nnew body\n"); })).includes("L"), "a CLAUDE.md change with no CLAUDE.md section fails (L)");
  check(claudeScenario(A, (w) => { w("CLAUDE.md", "# C\n**Revision:** 10 (current)  \n\nnew body\n"); w(`${PENDING_DIR}/x.md`, cfrag); }).violations.some((x) => /^L: CLAUDE\.md changes its/.test(x)), "a hand-bumped CLAUDE.md Revision fails (L)");
  check(claudeScenario(A, (w) => { w("docs/reference/claude-md-revision-history.md", "## Current revision\n\n**Rev 10 (2026-11-21) — new.**\n\n**Rev 9 (2026-11-01) — old.**\n"); w(`${PENDING_DIR}/x.md`, cfrag); }).violations.some((x) => /adds Rev 10 by hand/.test(x)), "a hand-added CLAUDE.md history entry fails (L)");
  check(claudeScenario(A, (w) => { w("docs/np_dhf_001.md", dhf(2, 2) + "| — | CLAUDE.md — Project Design Memory | 10 | 2026-11-21 | [CLAUDE.md](../CLAUDE.md) | ACTIVE | REQ |\n"); w(`${PENDING_DIR}/x.md`, cfrag); }).violations.some((x) => /Rev cell of the CLAUDE\.md row/.test(x)), "a hand-changed CLAUDE.md DHF row fails (L)");
  const page = "# Open\n\n- [ ] **`OI-A-01`** one\n- [ ] **`OI-A-02`** two\n";
  const openScenario = (mode: string, f: (w: (p: string, t: string) => void, r: string) => void, onMain?: (w: (p: string, t: string) => void) => void,
    base?: (w: (p: string, t: string) => void) => void): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/revisions/policy.json", JSON.stringify({ mode }));
      w(OPEN_FILE, page);
      base?.(w);
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      f(w, r);
      c("topic");
      if (onMain) { git(r, "checkout", "-q", "main"); onMain(w); c("main moves"); git(r, "checkout", "-q", "topic"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "merge", "-q", "--no-edit", "main"); }
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const hunkFor = (from: string, to: string): string => {
    const h = (t: string): string => createHash("sha256").update(t).digest("hex").slice(0, 16);
    const a = from.split("\n"), b = to.split("\n");
    const i = a.findIndex((l, k) => l !== b[k]);
    return `## OPEN e\nwas: ${h(a[i])} 1\ntext: ${b[i]}\n`;
  };
  const closed1 = page.replace("- [ ] **`OI-A-01`** one", "- [x] **`OI-A-01`** one");
  const closed2 = page.replace("- [ ] **`OI-A-02`** two", "- [x] **`OI-A-02`** two");
  check(codes(openScenario(A, (w) => { w(OPEN_FILE, closed2); })).includes("M"), "a direct edit of pending-decisions.md fails (M)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, hunkFor(page, closed2)); })) === "", "the same edit as an OPEN hunk in the fragment passes");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, hunkFor(page, closed2)); }, (w) => { w(OPEN_FILE, closed1); })) === "",
    "it still passes after main changed the neighbouring item (git would have conflicted)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, hunkFor(page, closed2)); }, (w) => { w(OPEN_FILE, page.replace("**`OI-A-02`** two", "**`OI-A-02`** two, edited on main")); })).includes("N"),
    "it fails once main changed the same item (N), instead of overwriting that change at merge");
  check(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, hunkFor(page, closed2)); }, (w) => { w(`${PENDING_DIR}/y.md`, hunkFor(page, page.replace("two", "two, by a PR merged first"))); }).violations.some((x) => /^N: .*another PR's fragment/.test(x) || /^N: docs\/revisions\/pending\/x\.md/.test(x)),
    "an OPEN edit to the same item still waiting in another PR's merged fragment fails it too (N)");
  // An insertion fragment applied and deleted by the workflow, then brought back by the squash of a stacked branch
  // (#1341, 748f5af4, restored #1338's OI-SVC-01 to OI-SVC-09 fragment): its anchor still matches, so before this rule it
  // dry-ran clean and the workflow would have added every item a second time.
  const insHunk = (afterLine: string, text: string[]): string =>
    `## OPEN e\nafter: ${createHash("sha256").update(afterLine).digest("hex").slice(0, 16)} 1\n${text.map((l) => `text: ${l}\n`).join("")}`;
  const raised = page.replace("- [ ] **`OI-A-02`** two\n", "- [ ] **`OI-A-02`** two\n- [ ] **`OI-A-09`** nine\n");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, insHunk("- [ ] **`OI-A-02`** two", ["- [ ] **`OI-A-09`** nine"])); })) === "",
    "a normal insertion hunk passes (N)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, insHunk("- [ ] **`OI-A-02`** two", ["", ">", "|---|---|", "- [ ] **`OI-A-09`** nine"])); })) === "",
    "an insertion that repeats only lines with no letter or digit (blank, >, |---|) passes (N)");
  const resurrected = openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, hunkFor(raised, raised.replace("- [ ] **`OI-A-01`** one", "- [x] **`OI-A-01`** one"))); },
    undefined, (w) => { w(OPEN_FILE, raised); w(`${PENDING_DIR}/old.md`, insHunk("- [ ] **`OI-A-02`** two", ["- [ ] **`OI-A-09`** nine"])); });
  check(resurrected.violations.some((x) => /^N: docs\/revisions\/pending\/old\.md: the docs\/status\/pending-decisions\.md edit "e" inserts a line that is already on the page \("- \[ \] \*\*`OI-A-09`\*\* nine"\).*delete the fragment.*\(a fragment already on main: delete it there/.test(x)),
    "a brought-back insertion fragment already on main, whose line the page already holds, fails every PR (N), saying to delete it");
  // A PR that repairs a fragment already queued on main (here: deletes a doubled item before the edits queued behind it)
  // is dry-run in the workflow's order, not with its edited fragment last.
  const doubled = `${page}- [ ] **\`OI-A-02\`** two\n`;
  const sha = (t: string): string => createHash("sha256").update(t).digest("hex").slice(0, 16);
  const q2 = `## OPEN e\nwas: ${sha("- [ ] **`OI-A-02`** two")} 1\ntext: - [x] **\`OI-A-02\`** two\n`;
  const q1 = `## OPEN e\nwas: ${sha("- [ ] **`OI-A-01`** one")} 1\ntext: - [x] **\`OI-A-01\`** one\n`;
  const queuedPair = (w: (p: string, t: string) => void): void => { w(OPEN_FILE, doubled); w(`${PENDING_DIR}/q1.md`, q1); w(`${PENDING_DIR}/q2.md`, q2); };
  check(codes(openScenario(A, () => {}, undefined, queuedPair)).includes("N"), "an edit queued behind a doubled item fails (N)");
  const dedupe = `## OPEN dup\nwas: ${sha("- [ ] **`OI-A-02`** two\n- [ ] **`OI-A-02`** two")} 2\ntext: - [ ] **\`OI-A-02\`** two\n`;
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/q1.md`, dedupe + q1); }, undefined, queuedPair)) === "",
    "a PR that edits the older queued fragment to remove the copy passes: that fragment keeps its place in the queue (N)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/z.md`, dedupe); }, undefined, queuedPair)).includes("N"),
    "the same removal in a fragment this PR adds runs last, after the queued edit it should have unblocked (N)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, insHunk("- [ ] **`OI-A-02`** two", ["- [ ] **`OI-A-01`** one"])); })).includes("N"),
    "a PR's own insertion that repeats an item already on the page fails (N)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, `## OPEN e\nwas: ${createHash("sha256").update("- [ ] **`OI-A-02`** two").digest("hex").slice(0, 16)} 1\ntext: - [ ] **\`OI-A-01\`** one\n`); })) === "",
    "a replacement (was:) is not checked for repeated lines (N)");
  // This PR's fragment is one it adds. The #1358 shape: `older`, on main, closes OI-A-01; `newer`, added after it, closes
  // OI-A-02, which is on the page twice, so it applies only once something deletes the second copy, the repair this PR
  // makes to `older`. Unless named otherwise, `older` sorts after `newer` by name, so only the order they were added in
  // passes.
  const twice = "# Open\n\n- [ ] **`OI-A-01`** one\n- [ ] **`OI-A-02`** two\n- [ ] **`OI-A-03`** three\n- [ ] **`OI-A-02`** two\n";
  const h16 = (t: string): string => createHash("sha256").update(t).digest("hex").slice(0, 16);
  const older = `## OPEN OI-A-01\nwas: ${h16("- [ ] **`OI-A-01`** one")} 1\ntext: - [x] **\`OI-A-01\`** one\n`;
  const unDouble = `## OPEN OI-A-03\nwas: ${h16("- [ ] **`OI-A-03`** three\n- [ ] **`OI-A-02`** two")} 2\ntext: - [ ] **\`OI-A-03\`** three\n`;
  const newer = `## OPEN OI-A-02\nwas: ${h16("- [ ] **`OI-A-02`** two")} 1\ntext: - [x] **\`OI-A-02\`** two\n`;
  const logFrag = (t: string): string => `## LOG\ntext: **{date} — ${t}.**\n`;
  /** main takes `older` (committed at second 1000 of the fixture's clock), then `newer` (2000), as two merged PRs. The
   *  topic branch writes (null deletes) fragments with `f`, which may commit (2500), and commits at 3000. With `ci` the
   *  verdict is read as the CI job reads it: GitHub's merge of the topic into main, fetched two commits deep, against HEAD^1. */
  const queueScenario = (f: (w: (name: string, t: string | null) => void, c: (m: string) => void) => void, names = ["z-older.md", "a-newer.md"], ci = false): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      // The queue is ordered by commit time, so each commit is dated. Under Bun, a GIT_COMMITTER_DATE set in process.env at
      // run time does not reach the child process of the git() helper, hence spawnSync with an explicit env.
      const at = (m: string, s: number): void => {
        git(r, "add", "-A");
        const p = Bun.spawnSync(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m],
          { cwd: r, env: { ...process.env, GIT_COMMITTER_DATE: `${1_700_000_000 + s} +0000` }, stdout: "pipe", stderr: "pipe" });
        if (p.exitCode !== 0) throw new Error(`git commit: ${new TextDecoder().decode(p.stderr)}`);
      };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/revisions/policy.json", JSON.stringify({ mode: A }));
      w(OPEN_FILE, twice);
      w(`${PENDING_DIR}/${names[0]}`, older);
      at("older", 1000);
      w(`${PENDING_DIR}/${names[1]}`, newer);
      at("newer", 2000);
      git(r, "checkout", "-q", "-b", "topic");
      f((name, t) => { if (t === null) rmSync(join(r, PENDING_DIR, name)); else w(`${PENDING_DIR}/${name}`, t); }, (m) => at(m, 2500));
      at("topic", 3000);
      if (!ci) return evaluate(r, "main");
      git(r, "checkout", "-q", "-b", "merge", "main");
      git(r, "-c", "user.name=t", "-c", "user.email=t@t", "merge", "-q", "--no-ff", "--no-edit", "topic");
      git(r, "clone", "-q", "--depth", "2", "--branch", "merge", `file://${r}`, join(r, "ci"));
      return evaluate(join(r, "ci"), "HEAD^1");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  check(queueScenario(() => { /* the queue as main has it */ }).violations.some((x) => /^N: docs\/revisions\/pending\/a-newer\.md: .*occur 2 times.*another PR's fragment/.test(x)),
    "fixture: as main has it, the queue is stuck, `newer` meeting two copies of its item (N)");
  check(codes(queueScenario((w) => { w("z-older.md", unDouble + older); })) === "",
    "a PR that edits a fragment already on main has it applied where the workflow takes it, by the commit that added it, not last (N, the #1358 repair)");
  check(codes(queueScenario((w) => { w("x-older.md", unDouble + older); }, ["x-older.md", "y-newer.md"], true)) === "",
    "and in the CI job's two-commit checkout, where this PR's edit is the newest commit, the edited fragment keeps its place (N)");
  check(codes(queueScenario((w) => { w("z-older.md", unDouble + older); w("a-newer.md", newer.replace("two\n", "two, as this PR words it\n")); })) === "",
    "a PR that edits two fragments already on main adds none and passes (G)");
  check(codes(queueScenario((w, c) => {
    w("mine.md", logFrag("a first draft")); c("draft");
    w("mine.md", `## OPEN OI-A-02\nwas: ${h16("- [x] **`OI-A-02`** two")} 1\ntext: - [x] **\`OI-A-02\`** two, and so noted\n`);
    w("z-older.md", unDouble + older);
  })) === "", "a PR that adds a fragment, rewritten in a later commit, and edits another passes (G); its own goes last, once the line it edits exists (N)");
  check(queueScenario((w) => { w("z-older.md", unDouble + older); w("m1.md", logFrag("one")); w("m2.md", logFrag("two")); })
    .violations.some((x) => /^G: this PR adds 2 fragments \(docs\/revisions\/pending\/m1\.md, docs\/revisions\/pending\/m2\.md\)/.test(x)),
    "near miss: a PR that adds two fragments and edits a third fails (G), counting the two it adds");
  check(queueScenario((w) => { w("z-older.md", null); w("z-moved.md", older); w("m1.md", logFrag("one")); })
    .violations.some((x) => /^G: this PR adds 2 fragments \(docs\/revisions\/pending\/m1\.md, docs\/revisions\/pending\/z-moved\.md\)/.test(x)),
    "near miss: a fragment moved to a new path is one this PR adds, as the workflow will date it, and with its own makes two (G)");
  check(codes(queueScenario((w) => { w("a-newer.md", null); })) === "", "a PR that deletes a fragment already on main passes (G, N; #1357 deleted one)");
  check(queueScenario((w) => { w("a-newer.md", newer.replace(/was: \S+/, `was: ${h16("- [ ] **`OI-A-09`** gone")}`)); })
    .violations.some((x) => /^N: docs\/revisions\/pending\/a-newer\.md: .*no longer there/.test(x) && !/another PR's fragment/.test(x)),
    "a failing fragment this PR edits is named without the advice to wait for the workflow, since this PR is changing it (N)");
  check(scenario(A, (w, r) => {
    w(`${PENDING_DIR}/x.md`, frag); git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "x merged"); git(r, "branch", "-f", "main");
    w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag.replace("text: **x**\n", "text: **x, reworded**\n"));
  }).violations.some((x) => /^J: docs\/np_sw_001\.md changed but no fragment of this PR has a "## NP-SW-001" section/.test(x)),
    "a fragment this PR edits names no document for it: a document it changes needs a fragment it adds (J)");
  check(codes(openScenario("hand", (w) => { w(OPEN_FILE, closed2); })) === "", "in mode hand a direct edit of pending-decisions.md passes");
  const index = "# Human-input requests\n\n| Item | Document | Asks | Status |\n|---|---|---|---|\n| `OI-A-01` | `a.md` | Q | DRAFT |\n";
  const inputScenario = (mode: string, f: (w: (p: string, t: string) => void) => void, onMain?: (w: (p: string, t: string) => void) => void): Verdict =>
    openScenario(mode, f, onMain, (w) => { w(INPUT_FILE, index); });
  const answered = index.replace("| DRAFT |", "| ANSWERED 2026-11-22 |");
  const inputHunk = (from: string, to: string): string => hunkFor(from, to).replace("## OPEN", "## INPUT");
  check(codes(inputScenario(A, (w) => { w(INPUT_FILE, answered); })).includes("M"), "a direct edit of the human-input index fails (M)");
  check(codes(inputScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, inputHunk(index, answered)); })) === "", "the same edit as an INPUT hunk in the fragment passes");
  check(codes(inputScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, inputHunk(index, answered)); }, (w) => { w(INPUT_FILE, index.replace("| Q |", "| Q, reworded on main |")); })).includes("N"),
    "it fails once main changed the same row (N)");
  check(codes(inputScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, inputHunk(index, answered).replace("## INPUT", "## OPEN")); })).includes("N"),
    "an index edit filed under OPEN is applied to pending-decisions.md, where its lines are not, and fails (N)");
  // A row that applies cleanly but has the wrong cell count: the OI-SVC-08 INPUT row, its Status `|` missing, passed N
  // and then stopped assign-revisions on `main` at check-md-tables.ts.
  const addRow = (row: string): string => {
    const h = (t: string): string => createHash("sha256").update(t).digest("hex").slice(0, 16);
    return `## INPUT OI-B-01\nafter: ${h("| `OI-A-01` | `a.md` | Q | DRAFT |")} 1\ntext: ${row}\n`;
  };
  check(codes(inputScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, addRow("| `OI-B-01` | `b.md` | Q | DRAFT, not sent |")); })) === "",
    "an INPUT row with the table's cell count passes");
  check(inputScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, addRow("| `OI-B-01` | `b.md` | Q. DRAFT, not sent |")); }).violations.some((x) => /^N: .*x\.md leaves a table .*3 cells, header has 4/.test(x)),
    "an INPUT row one `|` short fails (N), as the OI-SVC-08 row would have");
  check(codes(inputScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, addRow("| `OI-B-01` | `b.md` | Q | DRAFT | extra |")); })).includes("N"),
    "an INPUT row with a cell past the header fails (N)");
  check(inputScenario(A, () => { /* this PR adds nothing */ }, (w) => { w(`${PENDING_DIR}/y.md`, addRow("| `OI-B-01` | `b.md` | Q. DRAFT |")); }).violations.some((x) => /^N: .*y\.md leaves a table .*another PR's fragment/.test(x)),
    "a short row waiting in another PR's merged fragment fails this PR too, naming that fragment (N)");
  check(codes(openScenario(A, (w) => { w(`${PENDING_DIR}/x.md`, addRow("| `OI-B-01` | `b.md` | Q | DRAFT |")); }, undefined, (w) => { w(INPUT_FILE, index + "| `OI-Z-01` | `z.md` | already short |\n"); })) === "",
    "a row already wrong on the page is not the hunk's and does not fail it");
  check(codes(inputScenario("hand", (w) => { w(INPUT_FILE, answered); })) === "", "in mode hand a direct edit of the human-input index passes");
  check(codes(claudeScenario("hand", (w) => { w("CLAUDE.md", "# C\n**Revision:** 10 (current)  \n\nnew body\n"); })) === "", "in mode hand a hand-numbered CLAUDE.md change passes");
  check(codes(scenario("hand", (w) => { w("docs/np_sw_001.md", doc(3, "new body")); })) === "", "in mode hand a hand-numbered change passes");
  check(codes(scenario("hand", (w) => { w(`${PENDING_DIR}/x.md`, "nonsense"); })).includes("F"), "in mode hand a fragment that cannot be read still fails");
  // Rule Q. UC-136 kept "since `OI-FWHUB-48` ({date})" after PR #1297 merged: the register is not a controlled document,
  // so no fragment fills a placeholder in it.
  const REG = "docs/status/unjustified-choices.md";
  const regBase = "| UC-1 | a choice | x |\n";
  const qOnBase = (edited: string, extra?: (w: (p: string, t: string) => void) => void, mode = A): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "revfrag-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("docs/np_sw_001.md", doc(2, "body"));
      w("docs/np_dhf_001.md", dhf(2, 2));
      w("docs/reference/np-dhf-001-revision-history.md", hist(2));
      w("docs/revisions/policy.json", JSON.stringify({ mode }));
      w(REG, regBase);
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      w(REG, edited);
      extra?.(w);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const uc136 = regBase + "| UC-136 | since `OI-FWHUB-48` ({date}) a scenario | y |\n";
  check(qOnBase(uc136).violations.some((x) => /^Q: docs\/status\/unjustified-choices\.md:2 adds a placeholder/.test(x)), "a {date} added to a file no fragment bumps fails (Q), with its line (the UC-136 case)");
  check(codes(qOnBase(uc136, (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag); })).includes("Q"), "and still fails when the PR has a fragment for other documents");
  check(codes(qOnBase(regBase + "| UC-2 | Rev {NP-SW-001 to} | y |\n", (w) => { w("docs/np_sw_001.md", doc(2, "new body")); w(`${PENDING_DIR}/x.md`, frag); })).includes("Q"), "a revision token added to a file no fragment bumps fails (Q), even when the token's document is bumped");
  check(codes(qOnBase(regBase + "| UC-2 | since 2026-12-09 a scenario | y |\n")) === "", "the date written out passes");
  check(codes(qOnBase(regBase + "| UC-2 | write `{date}` or `{NP-SW-001 to}` in a fragment | y |\n")) === "", "a placeholder quoted in backticks (a line describing the syntax) passes");
  check(codes(qOnBase(regBase + "```\ntext: **{date} — x.**\n```\n")) === "", "a placeholder in fenced code passes");
  check(codes(qOnBase(regBase + "| UC-2 | a | y |\n", (w) => { w(REG.replace(".md", "-x.md"), "nothing\n"); })) === "", "a file with no placeholder added passes");
  check(strayPlaceholders("a {date}\nb {date}\n", [2]).map((p) => p.n).join() === "2", "only the lines the PR adds are read: a placeholder already on the base is not this PR's");
  check(codes(qOnBase(uc136, undefined, "hand")) === "", "in mode hand a placeholder is not checked (nothing is assigned at merge)");
  check(codes(qOnBase(regBase, (w) => { w("docs/np_sw_001.md", doc(2, "> **Rev {NP-SW-001 to} ({date}) — a note.**\n\nbody")); w(`${PENDING_DIR}/x.md`, frag); })) === "", "a token and {date} in a document the fragment bumps pass");
  check(scenario(A, (w) => { w("docs/np_sw_001.md", doc(2, "body, see {NP-FW-HUB-001 to}")); w(`${PENDING_DIR}/x.md`, frag); }).violations.some((x) => /^Q: docs\/np_sw_001\.md:\d+ uses a \{NP-FW-HUB-001 …\} token/.test(x)),
    "a token in a bumped document naming a document the fragment does not bump fails (Q): the assigner would stop at merge");
  check(codes(qOnBase(regBase, (w) => { w("docs/np_sw_001.md", doc(2, "new body {date}")); })).split("").filter((c) => c === "Q").length === 0, "a controlled document with no fragment is left to J, not reported twice");

  void REV_LINE;
  if (failures > 0) { console.error(`\nFAILED (${failures})`); process.exit(1); }
  console.log("\nALL PASS");
}

/** The value after `flag`, or undefined when `flag` is absent. A flag with no value, or followed by another flag, is a
 *  usage error (exit 2): a flag is never taken as a value, so `--out --json` cannot write a file named `--json`. */
function flagValue(args: readonly string[], flag: string): string | undefined {
  const i = args.indexOf(flag);
  if (i < 0) return undefined;
  const v = args[i + 1];
  if (v === undefined || v.startsWith("-")) {
    console.error(`${flag} needs a value${v === undefined ? "" : `, not the flag ${v}`}`);
    process.exit(2);
  }
  return v;
}

if (import.meta.main) {
  const a = process.argv.slice(2);
  if (a.includes("--self-test")) selfTest();
  else {
    const root = process.cwd();
    let base: string | null = flagValue(a, "--base") ?? null;
    if (base === null) {
      try { git(root, "rev-parse", "-q", "--verify", "HEAD^2"); base = "HEAD^1"; } catch { base = null; }   // a pull_request merge checkout
    }
    const v = evaluate(root, base);
    console.log(`scanned: ${v.documents} controlled document(s) and ${v.fragments} pending fragment(s), mode ${readMode(root)}, ${base === null ? "no base to compare (fragments read only)" : `against ${base}`}`);
    for (const s of v.violations) console.error(`::error::${s}`);
    if (v.violations.length > 0) { console.error(`\n${v.violations.length} violation(s). Scheme: docs/revisions/README.md`); process.exit(1); }
    console.log("PASS");
  }
}
