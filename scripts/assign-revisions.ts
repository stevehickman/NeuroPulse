#!/usr/bin/env bun
/**
 * assign-revisions.ts — assign revision numbers when a change merges, instead of by the author.
 *
 * The scheme (docs/revisions/README.md; the decision: docs/human-input/np-qms-dc-001-revision-assignment.md,
 * option A, the principal, 2026-11-02): a PR does not write a revision number. It adds one fragment,
 * docs/revisions/pending/<slug>.md, naming the documents it bumps and the history text for each. When the PR
 * merges, the assign-revisions workflow runs this script on `main`, once per fragment, oldest first. For each
 * document named it sets `**Revision:**` (current + 1) and `**Date:**`, the document's row in the NP-DHF-001 index,
 * and appends the history row (in the linked docs/reference/*-revision-history.md if there is one, else in the
 * document; a document with no history table at all gets one, started at its end). The DHF is bumped once per fragment. The fragment is deleted. Numbers are never chosen by an author,
 * so two PRs cannot take the same one.
 *
 * A fragment may also carry a `## LOG` section: one `text:` line per entry for docs/status/completed-decisions.md,
 * which is appended to that log's end, in order, when the fragment is assigned. Every PR used to append its entry to
 * the same last line of that file, so any two in flight conflicted; the entry now waits in the fragment. A fragment
 * may hold only a LOG section (a decision that changes no controlled document), and then bumps nothing.
 *
 * A `## CLAUDE.md` section holds the CLAUDE.md revision-history entry, one `text:` line per paragraph, the first
 * starting `**Rev {CLAUDE.md to} ({date}) — `. CLAUDE.md's `**Revision:** N (current)` becomes N + 1, its row in the
 * NP-DHF-001 index takes the new number and date, and the entry goes at the top of the history's "Current revision"
 * section (newest first). Every CLAUDE.md change used to set the same three lines by hand.
 *
 * `## OPEN` sections are edits of docs/status/pending-decisions.md, and `## INPUT` sections edits of
 * docs/human-input/README.md (IN_PLACE_PAGES), applied in place: each replaces the lines whose hash it names
 * (`was: <hash> <n>`) or inserts after or before the lines it names (`after:` / `before: <hash> <n>`; it falls back to
 * the second if another PR changed the first), with its `text:` lines. An insertion one of whose lines with content is
 * already on the page is refused (applyOpen): it is a fragment applied before and brought back by a merge (#1341).
 * Nobody writes them by hand: edit the pages as usual, then `--convert-open` turns the edits into hunks in this branch's
 * fragment and puts the pages back as the branch found them; `--expand-open` reverses that, to edit again.
 *
 * Fragment:
 *
 *     date: 2026-11-02                 (optional; default: today, UTC)
 *     ## DHF
 *     author: NeurOne Firmware Engineering
 *     text: **{NP-SW-001 from → to}: what changed.** …
 *     ## NP-SW-001
 *     author: NeurOne Software Engineering
 *     text: **§6.3: …**
 *     ## LOG
 *     text: **{date} — `OI-X-01` CLOSED: what was decided (who; where).** …
 *
 * `{X from}`, `{X to}` and `{X from → to}` (X is a serial, or DHF) become the numbers assigned, and `{date}` the date assigned. They work in a
 * history text, a LOG or CLAUDE.md entry, an OPEN hunk's `text:` lines (resolved after the hunk's anchor is matched,
 * so its hash is unaffected) and, for a bumped document, anywhere in the document's own text (a "> **Rev {X to} ({date})**" callout).
 *
 * Which tokens in a document's own text a fragment resolves: the ones its own pull request wrote. While another pending
 * fragment also bumps the document, only the token lines that the commit adding this fragment added are filled in
 * (ownTokenLines); with none pending, every token is this fragment's. If that commit cannot be found in the contested
 * case, the run refuses rather than guess. The PR's own diff was chosen over a slug in each token (longer callouts, a
 * slug to get right) and over refusing a PR whose document holds another pending token (it blocks parallel work on a
 * busy document). Why, and the 2026-11-21 NP-NPPS-REF-001 Rev 38 failure it fixes: docs/revisions/README.md.
 *
 * A fragment that an earlier commit already applied and deleted, brought back with the same text by the merge or squash
 * of a stacked branch, is refused by --peek and --next with nothing changed (replayedBy): assigned again, every section
 * would apply a second time, and applyOpen guards only the insertions. That needs git history, which the workflow has
 * (fetch-depth 0) and the pull-request job of check-revision-fragments does not (fetch-depth 2).
 *
 * Usage:
 *     bun scripts/assign-revisions.ts --mode      print the policy mode (hand | assign-at-merge)
 *     bun scripts/assign-revisions.ts --peek      print the oldest pending fragment; exit 3 if there is none, 1 if it
 *                                                 was applied before (brought back by a merge)
 *     bun scripts/assign-revisions.ts --next      assign the oldest pending fragment; exit 3 if there is none
 *     bun scripts/assign-revisions.ts --convert-open  move this branch's edits of pending-decisions.md and of
 *                                                 docs/human-input/README.md into its fragment
 *     bun scripts/assign-revisions.ts --expand-open   put the fragment's edits of those pages back into them
 *                                                 (both: --base <ref> to change the base, default origin/main)
 *     bun scripts/assign-revisions.ts --convert   turn this branch's hand-numbered bump into a fragment
 *                                                 (after `git merge origin/main`; --base <ref> to change the base)
 *     bun scripts/assign-revisions.ts --self-test
 *
 * --next changes files and does not commit. It runs check-dhf-index.ts and check-md-tables.ts afterwards and exits 1
 * if either fails, so the workflow does not push a result that breaks them.
 *
 * CI-Kind: report
 * CI-Self-Test: bun scripts/assign-revisions.ts --self-test
 */
import { spawnSync } from "child_process";
export { pendingFragments } from "./revision-lib";
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, statSync, unlinkSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";
import {
  CLAUDE_DHF_ROW, CLAUDE_ENTRY, CLAUDE_FILE, CLAUDE_HISTORY, CLAUDE_REV_LINE, CLAUDE_TARGET,
  DATE, DATE_LINE, DATE_TOKEN, DECISIONS_FILE, DHF_FILE, DHF_SERIAL, HISTORY_ROW, IN_PLACE_PAGES, IN_PLACE_HEAD, INPUT_FILE, OPEN_FILE, PENDING_DIR, REV_LINE, SERIAL,
  END_ANCHOR, ReappliedHunk, applyOpen, controlledDocs, git, hasTokens, hunksFor, pendingFragments, historyFile, lineHash, parseFragment, readMode, resolveTokens, revOf, serialOf, show,
  type Fragment, type Hunk,
} from "./revision-lib";

/* The serial cell may be bold (`| **NP-RISK-002** |`: the DHF index bolds some rows); the bold is matched and kept. */
const INDEX_ROW = new RegExp(String.raw`^\| (?:\*\*)?(${SERIAL})(?:\*\*)?(?: \([^)]*\))? \|.*\| \d+ \| ${DATE} \| \[`);
/** The serial in an index row's first cell, without the bold some rows carry. */
const rowSerial = (l: string): string => l.split("|")[1].trim().replace(/^\*\*(.*)\*\*$/, "$1");
const read = (root: string, f: string): string => readFileSync(join(root, f), "utf8");
const write = (root: string, f: string, t: string): void => writeFileSync(join(root, f), t);


/** The heading and table a document gets when it has no history table to append to (its first row is the one assigned). */
const NEW_TABLE_HEAD = "## Revision history\n\nRevisions before the first row below were not recorded in a table in this document.\n\n| Rev | Date | Author | Description |\n|---|---|---|---|";

/**
 * Insert a history row after the last row of the run that holds the highest number. A document with no history table
 * at all (`startTable`: it has no linked history file either) gets one, at its end, holding this row.
 */
function insertRow(text: string, row: string, n: number, where: string, startTable = false): string {
  const lines = text.split("\n");
  let max = -1, at = -1;
  lines.forEach((l, i) => {
    const m = HISTORY_ROW.exec(l);
    if (m && Number(m[1]) >= max) { max = Number(m[1]); at = i; }
  });
  if (at < 0) {
    if (!startTable) throw new Error(`${where}: no history row to append after`);
    if (/^#+ +Revision history\s*$/im.test(text)) throw new Error(`${where}: has a "Revision history" heading but no history row to append after; fix the table by hand`);
    return `${text.replace(/\s+$/, "")}\n\n${NEW_TABLE_HEAD}\n${row}\n`;
  }
  if (max >= n) throw new Error(`${where}: its history already reaches ${max}, so revision ${n} would not be the newest`);
  let end = at;
  while (end + 1 < lines.length && HISTORY_ROW.test(lines[end + 1])) end++;
  // A table with no Author column takes the row without its author cell (the row is built with one).
  let top = at;
  while (top > 0 && lines[top - 1].startsWith("|")) top--;
  const head = lines.slice(top, at).find((l) => /^\| *Rev *\|/.test(l));
  if (head !== undefined && head.split("|").length - 2 === 3) row = row.replace(/^(\| [^|]+ \| [^|]+ \|) [^|]* \|/, "$1");
  lines.splice(end + 1, 0, row);
  return lines.join("\n");
}

/** The highest revision a history table holds (0 if it has no rows). */
function newestHistoryRow(text: string): number {
  let max = 0;
  for (const l of text.split("\n")) { const m = HISTORY_ROW.exec(l); if (m) max = Math.max(max, Number(m[1])); }
  return max;
}

function setRevision(text: string, rev: number, date: string): string {
  return text.split("\n").map((l) => (REV_LINE.test(l) ? `**Revision:** ${rev}` : DATE_LINE.test(l) ? l.replace(new RegExp(DATE), date) : l)).join("\n");
}

/** Set the Rev and Date cells of the DHF index row whose first cell is exactly `serial`. */
function setIndexRow(dhf: string, serial: string, rev: number, date: string): string {
  let hit = 0;
  const out = dhf.split("\n").map((l) => {
    if (!INDEX_ROW.test(l)) return l;
    const cells = l.split("|");
    if (rowSerial(l) !== serial) return l;
    hit++;
    const k = cells.findIndex((c, i) => i >= 2 && /^\s*\d+\s*$/.test(c) && new RegExp(`^\\s*${DATE}\\s*$`).test(cells[i + 1] ?? ""));
    cells[k] = ` ${rev} `;
    cells[k + 1] = ` ${date} `;
    return cells.join("|");
  });
  if (hit !== 1) throw new Error(`${DHF_FILE}: expected one index row for ${serial}, found ${hit}`);
  return out.join("\n");
}

export type Assigned = { status: "none" } | { status: "done"; fragment: string; revisions: Record<string, string>; logged: number; opened: number };

const CURRENT_HEAD = "## Current revision";

/** The newest revision CLAUDE.md's history records (0 if none). */
function newestClaudeEntry(text: string): number {
  let max = 0;
  for (const l of text.split("\n")) { const m = CLAUDE_ENTRY.exec(l); if (m) max = Math.max(max, Number(m[1])); }
  return max;
}

/** Insert a CLAUDE.md history entry (paragraphs) at the top of the "Current revision" section. */
function insertClaudeEntry(text: string, paragraphs: string[]): string {
  const at = text.indexOf(`\n${CURRENT_HEAD}\n`);
  if (at < 0) throw new Error(`${CLAUDE_HISTORY}: no "${CURRENT_HEAD}" heading to insert the entry under`);
  const head = at + CURRENT_HEAD.length + 2;
  const rest = text.slice(head).replace(/^\n+/, "");
  return `${text.slice(0, head)}\n${paragraphs.join("\n\n")}\n\n${rest}`;
}

/** Set the Rev and Date cells of the DHF index row for CLAUDE.md. */
function setClaudeRow(dhf: string, rev: number, date: string): string {
  let hit = 0;
  const out = dhf.split("\n").map((l) => {
    const m = CLAUDE_DHF_ROW.exec(l);
    if (!m) return l;
    hit++;
    return l.replace(CLAUDE_DHF_ROW, (row) => row.replace(`| ${m[1]} | ${m[2]} |`, `| ${rev} | ${date} |`));
  });
  if (hit !== 1) throw new Error(`${DHF_FILE}: expected one index row for CLAUDE.md, found ${hit}`);
  return out.join("\n");
}

/** Append entries to the end of the decision log, each a `- ` item set off by a blank line, as the log is written. */
function appendLog(text: string, entries: string[]): string {
  return `${text.replace(/\s+$/, "")}\n\n${entries.map((e) => `- ${e}`).join("\n\n")}\n`;
}

/**
 * The placeholder lines (a revision token or `{date}`) that the commit which brought `fragPath` onto the branch added to `file` (a multiset, as text),
 * or null when that commit cannot be found. That commit is the pull request's squash or merge commit; its first parent
 * is the branch before it, so the diff is the pull request's own change.
 */
function ownTokenLines(root: string, fragPath: string, file: string): string[] | null {
  let c = "";
  try { c = git(root, "log", "-1", "--diff-filter=A", "--format=%H", "--", fragPath).trim(); } catch { return null; }
  if (c === "") return null;
  let diff = "";
  try { diff = git(root, "diff", "--unified=0", `${c}^1`, c, "--", file); } catch { return null; }
  return diff.split("\n").filter((l) => l.startsWith("+") && !l.startsWith("+++")).map((l) => l.slice(1)).filter(hasPlaceholder);
}

/** A line holding a revision token or `{date}`: both are filled in by the fragment of the pull request that wrote them. */
const hasPlaceholder = (l: string): boolean => hasTokens(l) || l.includes(DATE_TOKEN);

/**
 * The commit that already applied and deleted this fragment, as it now reads, or null. A fragment is deleted only by
 * the commit that assigns it, so the same text at the same path, deleted once before, is a fragment brought back: the
 * merge or squash of a branch stacked on the pull request that added it still holds it (#1341's squash 748f5af4
 * brought back #1338's fragment, which 6bae6b70 had applied and deleted, and 5595c4fd applied it again). Applied a
 * second time, its `## LOG` entries are appended again, its documents bumped again and its `## CLAUDE.md` entry
 * numbered again; applyOpen catches only its `## OPEN` / `## INPUT` insertions.
 *
 * The path alone is not enough: a worktree branch names its fragment after itself and opens one pull request after
 * another, so the same path is added, assigned and added again with new text (to 2026-12-10, 35 times across 11
 * paths on `main`; `claude-sleepy-sagan-195604.md` 9 times). Only 748f5af4 re-added text a commit had deleted.
 * Needs the history (the workflow checks out with fetch-depth 0); without it, nothing is found and null is returned.
 */
export function replayedBy(root: string, path: string): { commit: string; subject: string } | null {
  let now = "", deletes: string[] = [];
  try {
    now = git(root, "hash-object", "--", path).trim();
    deletes = git(root, "log", "--diff-filter=D", "--format=%H", "--", path).split("\n").filter(Boolean);
  } catch { return null; }
  for (const d of deletes) {
    let was = "";
    try { was = git(root, "rev-parse", "--verify", "-q", `${d}^:${path}`).trim(); } catch { continue; }
    if (was === now) return { commit: d, subject: git(root, "log", "-1", "--format=%s", d).trim() };
  }
  return null;
}

/** Refuse a fragment that an earlier commit already applied and deleted (replayedBy), with what to do about it. */
function refuseReplayed(root: string, path: string): void {
  const r = replayedBy(root, path);
  if (r === null) return;
  throw new Error(`${path}: this fragment was already applied, and deleted, by ${r.commit.slice(0, 8)} ("${r.subject}"); ` +
    "it is back because the merge or squash of a branch stacked on the pull request that added it brought it back. " +
    "Assigned again, its documents would be bumped a second time, its LOG entries appended a second time, its CLAUDE.md entry numbered a second time and its OPEN / INPUT edits applied a second time. " +
    `Nothing was changed. Delete the fragment on main (git rm ${path}) and run the workflow again (docs/revisions/README.md, "What can go wrong").`);
}

/** The oldest pending fragment, or null when none is pending. Throws on one an earlier commit already applied (replayedBy). */
export function peekNext(root: string): string | null {
  const pending = pendingFragments(root);
  if (pending.length === 0) return null;
  refuseReplayed(root, pending[0]);
  return pending[0];
}

export function assignNext(root: string, validate = true): Assigned {
  const pending = pendingFragments(root);
  if (pending.length === 0) return { status: "none" };
  const path = pending[0];
  refuseReplayed(root, path);
  const frag = parseFragment(path, read(root, path));
  if (typeof frag === "string") throw new Error(frag);
  const docs = controlledDocs(root);
  const fileOf = new Map([...docs].map(([f, s]) => [s, f]));
  const date = frag.date ?? new Date().toISOString().slice(0, 10);

  const revs = new Map<string, { from: number; to: number }>();
  const texts = new Map<string, string>();
  const get = (f: string): string => texts.get(f) ?? (texts.set(f, read(root, f)), texts.get(f) as string);
  const serialFor = (t: string): string => (t === "DHF" ? DHF_SERIAL : t);
  for (const s of frag.sections) {
    const file = fileOf.get(serialFor(s.target));
    if (file === undefined) throw new Error(`${path}: ${s.target} is not a controlled document under docs/`);
    const line = revOf(get(file));
    if (line === null) throw new Error(`${file}: no revision`);
    // The newest history row is what happened; the Revision line can be behind it when two hand-numbered changes
    // set the same line (git merges an identical edit without a conflict) and each added its own row. Never reuse a
    // number the history already has: the revision is the higher of the two, and this change takes the next.
    const cur = Math.max(line, newestHistoryRow(get(historyFile(root, serialFor(s.target), file))));
    revs.set(s.target, { from: cur, to: cur + 1 });
  }
  if (frag.claude.length > 0) {
    const line = CLAUDE_REV_LINE.exec(get(CLAUDE_FILE));
    if (line === null) throw new Error(`${CLAUDE_FILE}: no "**Revision:** N (current)" line`);
    // As for a document: never reuse a number the history already has.
    const cur = Math.max(Number(line[1]), newestClaudeEntry(get(CLAUDE_HISTORY)));
    revs.set(CLAUDE_TARGET, { from: cur, to: cur + 1 });
  }
  // A token in a document (a revision token, or `{date}`) is filled in by the fragment of the pull request that wrote it. While another pending fragment
  // also bumps the document, its tokens are in the text too and look the same, so only the lines this fragment's own
  // pull request added are resolved. Resolving every token used to number other pull requests' callouts with this one's
  // revision: on 2026-11-21, with some 50 fragments queued, #861's assignment (aca664ff) turned two other pull requests'
  // {NP-NPPS-REF-001 to} callouts into Rev 38 (repaired in #1109). With no other pending fragment naming the document,
  // every token in it is this fragment's to resolve, including one a later edit changed.
  const contested = new Set<string>();
  for (const p of pending.slice(1)) {
    const other = parseFragment(p, read(root, p));
    if (typeof other !== "string") for (const t of other.sections) contested.add(serialFor(t.target));
  }
  const fill = (t: string): string => resolveTokens(t.split(DATE_TOKEN).join(date), revs);
  const resolveOwn = (file: string, serial: string, text: string): string => {
    if (!contested.has(serial)) return fill(text);
    const own = ownTokenLines(root, path, file);
    if (own === null) {
      if (!text.split("\n").some(hasPlaceholder)) return text;
      throw new Error(`${file}: another pending fragment also bumps ${serial} and the commit that added ${path} cannot be found, so its tokens cannot be told from the other's; resolve them by hand`);
    }
    return text.split("\n").map((l) => {
      const i = hasPlaceholder(l) ? own.indexOf(l) : -1;
      if (i < 0) return l;
      own.splice(i, 1);
      return fill(l);
    }).join("\n");
  };
  for (const s of frag.sections) {
    const serial = serialFor(s.target), file = fileOf.get(serial) as string, r = revs.get(s.target) as { from: number; to: number };
    texts.set(file, resolveOwn(file, serial, setRevision(get(file), r.to, date)));
    const hf = historyFile(root, serial, file);
    texts.set(hf, insertRow(get(hf), `| ${r.to} | ${date} | ${s.author} | ${resolveTokens(s.text.split(DATE_TOKEN).join(date), revs)} |`, r.to, hf, hf === file));
  }
  for (const s of frag.sections) {
    const r = revs.get(s.target) as { from: number; to: number };
    texts.set(DHF_FILE, setIndexRow(get(DHF_FILE), serialFor(s.target), r.to, date));
  }
  if (frag.claude.length > 0) {
    const r = revs.get(CLAUDE_TARGET) as { from: number; to: number };
    texts.set(CLAUDE_FILE, get(CLAUDE_FILE).replace(CLAUDE_REV_LINE, `**Revision:** ${r.to} (current)`));
    texts.set(CLAUDE_HISTORY, insertClaudeEntry(get(CLAUDE_HISTORY), frag.claude.map((p) => resolveTokens(p.split(DATE_TOKEN).join(date), revs))));
    texts.set(DHF_FILE, setClaudeRow(get(DHF_FILE), r.to, date));
  }
  // A hunk is found by the hash of the page lines it names, which hold no token; only its `text:` lines are resolved,
  // after matching, so the anchor still matches and the page takes the numbers and the date, not the token. `{date}`
  // used to be left as written here, and reached the page literally (OI-PRIV-43, PR #1102).
  for (const { file } of IN_PLACE_PAGES) {
    const hs = hunksFor(frag.open, file);
    if (hs.length > 0) texts.set(file, applyOpen(get(file), hs.map((h) => ({ ...h, lines: h.lines.map((l) => resolveTokens(l.split(DATE_TOKEN).join(date), revs)) })), path));
  }
  if (frag.log.length > 0) {
    if (!existsSync(join(root, DECISIONS_FILE))) throw new Error(`${path}: has a LOG section but ${DECISIONS_FILE} does not exist`);
    texts.set(DECISIONS_FILE, appendLog(get(DECISIONS_FILE), frag.log.map((e) => resolveTokens(e.split(DATE_TOKEN).join(date), revs))));
  }
  for (const [f, t] of texts) write(root, f, t);
  unlinkSync(join(root, path));

  if (validate) {
    for (const g of ["check-dhf-index.ts", "check-md-tables.ts"]) {
      const r = spawnSync("bun", [join(import.meta.dir, g)], { cwd: root, encoding: "utf8" });
      if (r.status !== 0) throw new Error(`${g} fails after assigning ${path}:\n${r.stdout}${r.stderr}`);
    }
  }
  return { status: "done", fragment: path, revisions: Object.fromEntries([...revs].map(([k, v]) => [k, `${v.from} → ${v.to}`])), logged: frag.log.length, opened: frag.open.length };
}

// ── Moving an edit of an in-place page into the fragment, and back ──────────

/** The fragment this branch added (relative path), or null. */
function branchFragment(root: string, mb: string): string | null {
  const committed = git(root, "diff", "--name-only", "--diff-filter=A", mb, "--", PENDING_DIR).split("\n");
  const untracked = git(root, "ls-files", "--others", "--exclude-standard", "--", PENDING_DIR).split("\n");
  const found = [...new Set([...committed, ...untracked])].filter((f) => f.endsWith(".md") && !/readme\.md$/i.test(f) && existsSync(join(root, f)));
  if (found.length > 1) throw new Error(`this branch adds ${found.length} fragments (${found.join(", ")}); one per PR`);
  return found[0] ?? null;
}

const OI_ID = /\b(?:OI-[A-Z0-9]+(?:-[A-Z0-9]+)*-\d+[a-z]?|RISK-\d+)\b/;

/** The hunks that turn `from` into `to` (the text of `file`), each found by content (see Hunk). Throws if they would not reproduce `to`. */
export function openHunks(root: string, from: string, to: string, file: string = OPEN_FILE): Hunk[] {
  const dir = mkdtempSync(join(tmpdir(), "open-"));
  let diff: string;
  try {
    writeFileSync(join(dir, "a"), from);
    writeFileSync(join(dir, "b"), to);
    const r = spawnSync("git", ["diff", "--no-index", "--no-color", "-U0", "a", "b"], { cwd: dir, encoding: "utf8", maxBuffer: 1 << 28 });
    if (r.status !== 0 && r.status !== 1) throw new Error(`git diff failed: ${r.stderr}`);
    diff = r.stdout;
  } finally { rmSync(dir, { recursive: true, force: true }); }
  const A = from.split("\n"), B = to.split("\n");
  // Spans: [s, e) in A and [ns, ne) in B, 0-based. With -U0 an insertion "-k,0" goes after line k (1-based).
  const spans: { s: number; e: number; ns: number; ne: number }[] = [];
  for (const m of diff.matchAll(/^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@/gm)) {
    const a = Number(m[1]), b = m[2] === undefined ? 1 : Number(m[2]), c = Number(m[3]), d = m[4] === undefined ? 1 : Number(m[4]);
    const s = b === 0 ? a : a - 1, ns = d === 0 ? c : c - 1;
    spans.push({ s, e: s + b, ns, ne: ns + d });
  }
  const count = (t: string, n: number): number => { let k = 0; for (let i = 0; i + n <= A.length; i++) if (lineHash(A.slice(i, i + n).join("\n")) === t) k++; return k; };
  const anchor = (s: number, e: number): { hash: string; n: number } | undefined =>
    s >= 0 && e <= A.length && e > s && count(lineHash(A.slice(s, e).join("\n")), e - s) === 1 ? { hash: lineHash(A.slice(s, e).join("\n")), n: e - s } : undefined;
  /** The shortest run of up to 4 lines ending at `at` (side "after") or starting there ("before") that occurs once. */
  const side = (at: number, dir: "after" | "before"): { hash: string; n: number } | undefined => {
    for (let n = 1; n <= 4; n++) { const a = dir === "after" ? anchor(at - n, at) : anchor(at, at + n); if (a) return a; }
    return undefined;
  };
  // Widen a replacement until the lines it replaces occur once; widen an insertion into a replacement when it has no
  // anchor on either side. Then merge spans that touch, so no two hunks name the same line.
  for (const sp of spans) {
    if (sp.s === sp.e && (side(sp.s, "after") || side(sp.s, "before"))) continue;
    if (sp.s === sp.e) { if (sp.s > 0) { sp.s--; sp.ns--; } else { sp.e++; sp.ne++; } }
    while (count(lineHash(A.slice(sp.s, sp.e).join("\n")), sp.e - sp.s) !== 1) {
      if (sp.s > 0) { sp.s--; sp.ns--; } else if (sp.e < A.length) { sp.e++; sp.ne++; } else throw new Error(`${file}: no unique lines to anchor an edit to`);
    }
  }
  spans.sort((x, y) => x.s - y.s);
  const merged: typeof spans = [];
  for (const sp of spans) {
    const last = merged[merged.length - 1];
    if (last && sp.s <= last.e) { last.e = Math.max(last.e, sp.e); last.ne = Math.max(last.ne, sp.ne); } else merged.push({ ...sp });
  }
  const hunks: Hunk[] = merged.map((sp) => {
    const old = A.slice(sp.s, sp.e), lines = B.slice(sp.ns, sp.ne);
    const label = ((lines.join("\n").match(OI_ID) ?? old.join("\n").match(OI_ID)) ?? ["edit"])[0];
    if (old.length > 0) return { label, file, was: { hash: lineHash(old.join("\n")), n: old.length }, lines };
    // Merging can put another hunk's lines inside an insertion's anchor; an anchor that overlaps a neighbour is dropped.
    const ok = (a: { n: number } | undefined, s: number, e: number): boolean => a !== undefined && !merged.some((o) => o !== sp && o.s < e && s < o.e);
    const after = side(sp.s, "after");
    // At the end of the page (nothing after it but blank lines) the end of the file is the "before" anchor.
    const before = A.slice(sp.s).every((l) => l === "") ? { hash: END_ANCHOR, n: A.length - sp.s } : side(sp.s, "before");
    const h: Hunk = { label, file, lines };
    if (after && ok(after, sp.s - after.n, sp.s)) h.after = after;
    if (before && (before.hash === END_ANCHOR || ok(before, sp.s, sp.s + before.n))) h.before = before;
    if (!h.after && !h.before) throw new Error(`${file}: an insertion has no anchor that another edit of this change leaves alone`);
    return h;
  });
  if (applyOpen(from, hunks, "--convert-open") !== to) throw new Error(`${file}: the hunks would not reproduce the edit; nothing was changed`);
  return hunks;
}

const renderHunk = (h: Hunk): string =>
  `## ${(IN_PLACE_PAGES.find((p) => p.file === (h.file ?? OPEN_FILE)) as { key: string }).key} ${h.label}\n` + (["was", "after", "before"] as const).filter((k) => h[k]).map((k) => `${k}: ${(h[k] as { hash: string }).hash} ${(h[k] as { n: number }).n}\n`).join("") +
  h.lines.map((l) => (l === "" ? "text:" : `text: ${l}`)).join("\n") + (h.lines.length ? "\n" : "");

/** Drop the `## OPEN` and `## INPUT` sections from a fragment's text. */
const withoutOpen = (t: string): string => {
  const out: string[] = [];
  let skip = false;
  for (const l of t.split("\n")) {
    if (/^## /.test(l)) skip = IN_PLACE_HEAD.test(l);
    if (!skip) out.push(l);
  }
  return out.join("\n").replace(/\n{3,}/g, "\n\n");
};

/**
 * Move this branch's edits of the in-place pages (IN_PLACE_PAGES) into its fragment as hunks, and put each page back as
 * the branch found it. Pages the branch did not change are left alone.
 */
export function convertOpen(root: string, base = "origin/main"): string {
  const mb = git(root, "merge-base", "HEAD", base).trim();
  const edits: { file: string; was: string; now: string }[] = [];
  for (const { file } of IN_PLACE_PAGES) {
    const was = show(root, mb, file);
    if (was === null) {
      if (existsSync(join(root, file))) throw new Error(`${file} is not in ${base}`);
      continue;
    }
    const now = existsSync(join(root, file)) ? read(root, file) : null;
    if (now === null) throw new Error(`${file} is deleted on this branch; an in-place page is edited, never removed`);
    if (now !== was) edits.push({ file, was, now });
  }
  if (edits.length === 0) throw new Error(`${IN_PLACE_PAGES.map((p) => p.file).join(" and ")} are unchanged: nothing to convert`);
  const existing = branchFragment(root, mb);
  if (existing !== null) {
    const f = parseFragment(existing, read(root, existing));
    if (typeof f === "string") throw new Error(f);
    for (const { file } of edits) {
      if (hunksFor(f.open, file).length > 0) throw new Error(`${existing} already holds ${file} edits: run --expand-open first, then edit, then --convert-open`);
    }
  }
  const hunks = edits.flatMap(({ file, was, now }) => openHunks(root, was, now, file));
  const out = existing ?? `${PENDING_DIR}/${(git(root, "rev-parse", "--abbrev-ref", "HEAD").trim().replace(/[^A-Za-z0-9._-]+/g, "-") || "change").slice(0, 60)}.md`;
  const prev = existing === null ? "" : read(root, existing).replace(/\s+$/, "") + "\n";
  mkdirSync(join(root, PENDING_DIR), { recursive: true });
  write(root, out, prev + hunks.map(renderHunk).join(""));
  const check = parseFragment(out, read(root, out));
  if (typeof check === "string") throw new Error(check);
  for (const { file, was } of edits) write(root, file, was);
  return `${out}: ${edits.map(({ file }) => `${hunksFor(hunks, file).length} edit(s) of ${file}`).join(", ")}`;
}

/** Put the fragment's edits of the in-place pages back into them and drop them from the fragment, so the pages can be edited again. */
export function expandOpen(root: string, base = "origin/main"): string {
  const mb = git(root, "merge-base", "HEAD", base).trim();
  const fp = branchFragment(root, mb);
  if (fp === null) throw new Error("this branch adds no fragment");
  const f = parseFragment(fp, read(root, fp));
  if (typeof f === "string") throw new Error(f);
  if (f.open.length === 0) throw new Error(`${fp} holds no edits of ${IN_PLACE_PAGES.map((p) => p.file).join(" or ")}`);
  const done: string[] = [];
  for (const { file } of IN_PLACE_PAGES) {
    const hs = hunksFor(f.open, file);
    if (hs.length === 0) continue;
    write(root, file, applyOpen(read(root, file), hs, fp));
    done.push(`${file}: ${hs.length} edit(s)`);
  }
  const rest = withoutOpen(read(root, fp));
  if (rest.trim() === "") unlinkSync(join(root, fp)); else write(root, fp, rest.replace(/\s+$/, "") + "\n");
  return `${done.join(", ")} put back from ${fp}`;
}

// ── Converting a hand-numbered branch ────────────────────────────────────────

/** After `git merge origin/main`: undo this branch's hand-assigned numbers and write the fragment that assigns them. */
export function convertBranch(root: string, base = "origin/main"): string {
  const mb = git(root, "merge-base", "HEAD", base).trim();
  const docs = controlledDocs(root);
  const bumped = new Map<string, { file: string; from: number; to: number }>();
  for (const [file, serial] of docs) {
    const b = show(root, mb, file), to = revOf(read(root, file));
    const from = b === null ? null : revOf(b);
    if (from !== null && to !== null && to > from) bumped.set(serial, { file, from, to });
  }
  if (bumped.size === 0) throw new Error("this branch bumps no controlled document: nothing to convert");
  if (!bumped.has(DHF_SERIAL)) throw new Error(`this branch bumps documents but not ${DHF_SERIAL}: the scheme needs the DHF bumped once`);
  const key = (serial: string): string => (serial === DHF_SERIAL ? "DHF" : serial);
  const tokenize = (text: string): string => {
    let t = text;
    for (const [s, b] of bumped) {
      t = t.split(`${s} Rev ${b.from} → ${b.to}`).join(`${s} Rev {${key(s)} from → to}`);
      t = t.split(`${s} Rev ${b.to}`).join(`${s} Rev {${key(s)} to}`);
    }
    return t;
  };
  const sections: string[] = [];
  const order = [DHF_SERIAL, ...[...bumped.keys()].filter((s) => s !== DHF_SERIAL).sort()];
  const files = new Map<string, string>();
  const get = (f: string): string => files.get(f) ?? (files.set(f, read(root, f)), files.get(f) as string);
  for (const serial of order) {
    const b = bumped.get(serial) as { file: string; from: number; to: number };
    const hf = historyFile(root, serial, b.file);
    const lines = get(hf).split("\n");
    const added = lines.map((l, i) => ({ m: HISTORY_ROW.exec(l), i })).filter((x) => x.m && Number(x.m[1]) > b.from && Number(x.m[1]) <= b.to);
    if (added.length !== 1) throw new Error(`${hf}: expected one history row for ${serial} between Rev ${b.from} and ${b.to}, found ${added.length}`);
    const m = added[0].m as RegExpExecArray;
    sections.push(`## ${key(serial)}\nauthor: ${m[3] ?? "unknown"}\ntext: ${tokenize(m[4])}\n`);
    lines.splice(added[0].i, 1);
    files.set(hf, lines.join("\n"));
    const baseText = show(root, mb, b.file) as string;
    const dateBase = /^\*\*Date:\*\*\s*(\d{4}-\d{2}-\d{2})/m.exec(baseText)?.[1] ?? "";
    files.set(b.file, setRevision(get(b.file), b.from, dateBase));
  }
  let dhf = get(DHF_FILE);
  const baseDhf = show(root, mb, DHF_FILE) as string;
  for (const serial of order) {
    const row = baseDhf.split("\n").find((l) => INDEX_ROW.test(l) && rowSerial(l) === serial);
    if (row === undefined) continue;
    const cells = row.split("|");
    const k = cells.findIndex((c, i) => i >= 2 && /^\s*\d+\s*$/.test(c) && new RegExp(`^\\s*${DATE}\\s*$`).test(cells[i + 1] ?? ""));
    dhf = setIndexRow(dhf, serial, Number(cells[k]), cells[k + 1].trim());
  }
  files.set(DHF_FILE, dhf);
  for (const [f, t] of files) write(root, f, t);
  const slug = (git(root, "rev-parse", "--abbrev-ref", "HEAD").trim().replace(/[^A-Za-z0-9._-]+/g, "-") || "change").slice(0, 60);
  const out = `${PENDING_DIR}/${slug}.md`;
  mkdirSync(join(root, PENDING_DIR), { recursive: true });
  write(root, out, sections.join("\n"));
  return out;
}

// ── Self-test ────────────────────────────────────────────────────────────────

function selfTest(): void {
  let failures = 0;
  const check = (ok: boolean, msg: string): void => { if (!ok) { failures++; console.error(`FAIL: ${msg}`); } else console.log(`PASS: ${msg}`); };
  const row = (n: number, text: string): string => `| ${n} | 2026-10-0${Math.min(n, 9)} | Eng | ${text} |`;
  const hist = (rows: string[]): string => `| Rev | Date | Author | Description |\n|---|---|---|---|\n${rows.join("\n")}\n`;
  const doc = (serial: string, rev: number, rows: string[] | null, body = "text"): string =>
    `**Document:** ${serial}\n**Revision:** ${rev}\n**Date:** 2026-10-01  \n\n${body}\n\n${rows ? hist(rows) : ""}`;
  const idx = (dhf: number, sw: number, fw: number): string =>
    `**Document:** NP-DHF-001\n**Revision:** ${dhf}\n**Date:** 2026-10-01\n\n| Serial | Title | Rev | Date | File | Status | Owner |\n|---|---|---|---|---|---|---|\n` +
    `| NP-DHF-001 | DHF | ${dhf} | 2026-10-01 | [a](./np_dhf_001.md) | ACTIVE | QMS |\n` +
    `| NP-SW-001 | SW | ${sw} | 2026-10-01 | [b](./np_sw_001.md) | ACTIVE | QMS |\n` +
    `| NP-FW-HUB-001 | HUB | ${fw} | 2026-10-01 | [c](./np_fw_hub_001.md) | DRAFT | FW |\n`;

  const mk = (): string => {
    const r = mkdtempSync(join(tmpdir(), "assign-"));
    const w = (f: string, t: string): void => { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), t); };
    git(r, "init", "-q", "-b", "main");
    w("docs/np_dhf_001.md", idx(2, 2, 1));
    w("docs/reference/np-dhf-001-revision-history.md", hist([row(1, "a"), row(2, "b")]));
    w("docs/np_sw_001.md", doc("NP-SW-001", 2, [row(1, "a"), row(2, "b")]));
    w("docs/np_fw_hub_001.md", doc("NP-FW-HUB-001", 1, null, "> **Rev {NP-FW-HUB-001 to} ({date}) — the callout.**"));
    w("docs/reference/np-fw-hub-001-revision-history.md", hist([row(1, "a")]));
    return r;
  };
  const commit = (r: string, m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
  const frag = (r: string, name: string, body: string): void => { mkdirSync(join(r, PENDING_DIR), { recursive: true }); writeFileSync(join(r, PENDING_DIR, name), body); };

  {
    const bold = "| **NP-RISK-002** | Risk File | 16 | 2026-10-08 | [r](./np_risk_002.md) | ACTIVE | RISK |";
    check(setIndexRow(bold, "NP-RISK-002", 17, "2026-11-02") === "| **NP-RISK-002** | Risk File | 17 | 2026-11-02 | [r](./np_risk_002.md) | ACTIVE | RISK |",
      "an index row whose serial cell is bold is found, its Rev and Date set, and its bold kept");
  }
  const r = mk();
  try {
    commit(r, "base");
    frag(r, "a-first.md", "date: 2026-11-02\n## DHF\nauthor: Eng A\ntext: **{NP-SW-001 from → to}, {NP-FW-HUB-001 from → to}: first.**\n## NP-SW-001\nauthor: Eng A\ntext: **first** (now Rev {NP-SW-001 to})\n## NP-FW-HUB-001\nauthor: Eng A\ntext: **first** hub, {date}\n");
    frag(r, "b-second.md", "date: 2026-11-03\n## DHF\nauthor: Eng B\ntext: **{NP-SW-001 from → to}: second.**\n## NP-SW-001\nauthor: Eng B\ntext: **second**\n");
    commit(r, "fragments");
    const one = assignNext(r, false);
    check(one.status === "done" && one.fragment.endsWith("a-first.md"), "the oldest fragment is assigned first (ties by name)");
    let dhf = read(r, DHF_FILE), sw = read(r, "docs/np_sw_001.md"), fw = read(r, "docs/np_fw_hub_001.md");
    const dh = read(r, "docs/reference/np-dhf-001-revision-history.md"), fh = read(r, "docs/reference/np-fw-hub-001-revision-history.md");
    check(/^\*\*Revision:\*\* 3$/m.test(dhf) && /\| NP-DHF-001 \| DHF \| 3 \| 2026-11-02 \|/.test(dhf), "the DHF is bumped once: header and its own index row");
    check(/\| NP-SW-001 \| SW \| 3 \| 2026-11-02 \|/.test(dhf) && /\| NP-FW-HUB-001 \| HUB \| 2 \| 2026-11-02 \|/.test(dhf), "each named document's index row carries its new Rev and the date");
    check(/^\*\*Revision:\*\* 3$/m.test(sw) && /^\*\*Date:\*\* 2026-11-02  $/m.test(sw), "a document's Revision and Date are set, and the trailing spaces of the Date line are kept");
    check(/\| 3 \| 2026-11-02 \| Eng A \| \*\*NP-SW-001 2 → 3|\| 3 \| 2026-11-02 \| Eng A \| \*\*2 → 3, 1 → 2: first/.test(dh), "the DHF history row is appended with the tokens resolved");
    check(/\| 3 \| 2026-11-02 \| Eng A \| \*\*first\*\* \(now Rev 3\) \|/.test(sw), "the document's own inline history takes the row, and a token in it resolves");
    check(/\| 2 \| 2026-11-02 \| Eng A \| \*\*first\*\* hub, 2026-11-02 \|/.test(fh), "a document with a linked history file gets the row there, and {date} in its text becomes the date assigned");
    check(/> \*\*Rev 2 \(2026-11-02\) — the callout\.\*\*/.test(fw), "a token and {date} in a bumped document's own text resolve");
    check(!existsSync(join(r, PENDING_DIR, "a-first.md")) && existsSync(join(r, PENDING_DIR, "b-second.md")), "the assigned fragment is deleted and the next stays");
    const two = assignNext(r, false);
    dhf = read(r, DHF_FILE); sw = read(r, "docs/np_sw_001.md");
    check(two.status === "done" && /^\*\*Revision:\*\* 4$/m.test(dhf) && /^\*\*Revision:\*\* 4$/m.test(sw), "the second fragment takes the next numbers: DHF 4, SW 4");
    check(/\| 4 \| 2026-11-03 \| Eng B \|/.test(sw) && !/\| 4 \|[^\n]*first/.test(sw), "and its row follows the first's");
    check(assignNext(r, false).status === "none", "with nothing pending it reports so");
  } finally { rmSync(r, { recursive: true, force: true }); }

  const bad = mk();
  try {
    commit(bad, "base");
    frag(bad, "x.md", "## DHF\nauthor: A\ntext: t\n## NP-NOPE-001\nauthor: A\ntext: t\n");
    commit(bad, "frag");
    const before = read(bad, DHF_FILE);
    let msg = "";
    try { assignNext(bad, false); } catch (e) { msg = (e as Error).message; }
    check(/not a controlled document/.test(msg) && read(bad, DHF_FILE) === before && existsSync(join(bad, PENDING_DIR, "x.md")), "an unknown document stops it with nothing changed and the fragment kept");
  } finally { rmSync(bad, { recursive: true, force: true }); }

  // A Revision line behind its own history (two hand-numbered changes set the same line): the history is the truth.
  const heal = mk();
  try {
    const w = (f: string, t: string): void => writeFileSync(join(heal, f), t);
    w("docs/np_sw_001.md", doc("NP-SW-001", 2, [row(1, "a"), row(2, "b"), row(3, "an earlier change whose Revision edit was lost")]));
    commit(heal, "base");
    frag(heal, "h.md", "date: 2026-11-02\n## DHF\nauthor: A\ntext: **{NP-SW-001 from → to}: healed.**\n## NP-SW-001\nauthor: A\ntext: **next**\n");
    commit(heal, "fragment");
    const res = assignNext(heal, false);
    const sw = read(heal, "docs/np_sw_001.md"), dh = read(heal, "docs/reference/np-dhf-001-revision-history.md");
    check(res.status === "done" && /^\*\*Revision:\*\* 4$/m.test(sw) && /\| 4 \| 2026-11-02 \| A \| \*\*next\*\* \|/.test(sw), "a Revision line behind its history takes the next number after the history's newest row (3 -> 4, not 2 -> 3)");
    check(/\*\*3 → 4: healed\./.test(dh) && /\| NP-SW-001 \| SW \| 4 \|/.test(read(heal, DHF_FILE)), "and the text and the DHF index follow it");
  } finally { rmSync(heal, { recursive: true, force: true }); }

  // A history table with no Author column, bold Rev and Date cells and a dated note (the shape of NP-FW-EMMC-002).
  const th = mk();
  try {
    const three = "**Document:** NP-SW-001\n**Revision:** 5\n**Date:** 2026-10-01\n\n| Rev | Date | Description |\n|---|---|---|\n| **5** | **2026-09-27** | **newest** |\n| 4 | 2026-09-26 | older |\n| 1 | 2026-06-02 (§G: 2026-06-03) | first |\n\nafter\n";
    writeFileSync(join(th, "docs/np_sw_001.md"), three);
    commit(th, "base");
    frag(th, "t.md", "date: 2026-11-02\n## DHF\nauthor: A\ntext: **{NP-SW-001 from → to}: three columns.**\n## NP-SW-001\nauthor: A\ntext: **sixth**\n");
    commit(th, "fragment");
    const res = assignNext(th, false);
    const sw = read(th, "docs/np_sw_001.md");
    check(res.status === "done" && /^\*\*Revision:\*\* 6$/m.test(sw), "a three-column table with a bold newest row is read: 5 -> 6");
    check(sw.includes("| **5** | **2026-09-27** | **newest** |\n| 4 | 2026-09-26 | older |\n| 1 | 2026-06-02 (§G: 2026-06-03) | first |\n"), "and the existing rows are left as written")
    check(/\| 1 \| 2026-06-02 \(§G: 2026-06-03\) \| first \|\n\| 6 \| 2026-11-02 \| \*\*sixth\*\* \|\n\nafter/.test(sw), "the new row has no author cell and follows the last row of the table");
  } finally { rmSync(th, { recursive: true, force: true }); }

  // A document with no history table anywhere: the assigner starts one.
  const nt = mk();
  try {
    unlinkSync(join(nt, "docs/reference/np-fw-hub-001-revision-history.md"));
    commit(nt, "base");
    frag(nt, "n.md", "date: 2026-11-02\n## DHF\nauthor: A\ntext: **{NP-FW-HUB-001 from → to}: started.**\n## NP-FW-HUB-001\nauthor: A\ntext: **first recorded row**\n");
    commit(nt, "fragment");
    const res = assignNext(nt, false);
    const fw = read(nt, "docs/np_fw_hub_001.md");
    check(res.status === "done" && /^\*\*Revision:\*\* 2$/m.test(fw), "a document with no history table is bumped from its Revision line (1 -> 2)");
    check(/\n## Revision history\n\nRevisions before the first row below were not recorded[^\n]*\n\n\| Rev \| Date \| Author \| Description \|\n\|---\|---\|---\|---\|\n\| 2 \| 2026-11-02 \| A \| \*\*first recorded row\*\* \|\n$/.test(fw), "and gets a history table at its end holding the row");
    check(/> \*\*Rev 2 \(2026-11-02\) — the callout\.\*\*/.test(fw), "with its own tokens resolved as before");
    const nt2 = read(nt, DHF_FILE);
    check(/\| NP-FW-HUB-001 \| HUB \| 2 \| 2026-11-02 \|/.test(nt2), "and its DHF index row follows");
    // The next change appends to the table the first one started.
    frag(nt, "m.md", "date: 2026-11-03\n## DHF\nauthor: B\ntext: **{NP-FW-HUB-001 from → to}: again.**\n## NP-FW-HUB-001\nauthor: B\ntext: **second row**\n");
    commit(nt, "fragment 2");
    assignNext(nt, false);
    const fw2 = read(nt, "docs/np_fw_hub_001.md");
    check((fw2.match(/## Revision history/g) ?? []).length === 1 && /\| 2 \|[^\n]*\n\| 3 \| 2026-11-03 \| B \| \*\*second row\*\* \|\n$/.test(fw2), "the next change appends to that table, and no second table is started");
  } finally { rmSync(nt, { recursive: true, force: true }); }

  // Converting a hand-numbered branch gives back the same numbers when assigned.
  const cv = mk();
  try {
    commit(cv, "base");
    git(cv, "checkout", "-q", "-b", "claude/topic");
    const w = (f: string, t: string): void => writeFileSync(join(cv, f), t);
    w("docs/np_dhf_001.md", idx(3, 3, 1).replace("| NP-SW-001 | SW | 3 | 2026-10-01 |", "| NP-SW-001 | SW | 3 | 2026-11-02 |").replace("| NP-DHF-001 | DHF | 3 | 2026-10-01 |", "| NP-DHF-001 | DHF | 3 | 2026-11-02 |").replace("**Date:** 2026-10-01", "**Date:** 2026-11-02"));
    w("docs/reference/np-dhf-001-revision-history.md", hist([row(1, "a"), row(2, "b"), "| 3 | 2026-11-02 | Eng A | **NP-SW-001 Rev 2 → 3: the change.** |"]));
    w("docs/np_sw_001.md", doc("NP-SW-001", 3, [row(1, "a"), row(2, "b"), "| 3 | 2026-11-02 | Eng A | **the change** |"]).replace("**Date:** 2026-10-01", "**Date:** 2026-11-02"));
    commit(cv, "hand-numbered");
    const hand = [DHF_FILE, "docs/np_sw_001.md", "docs/reference/np-dhf-001-revision-history.md"].map((f) => read(cv, f));
    const out = convertBranch(cv, "main");
    const conv = read(cv, out);
    check(/## DHF\nauthor: Eng A\ntext: \*\*NP-SW-001 Rev \{NP-SW-001 from → to\}: the change/.test(conv), "converting turns the numbers in the text into tokens");
    check(/^\*\*Revision:\*\* 2$/m.test(read(cv, DHF_FILE)) && !/\| 3 \|/.test(read(cv, "docs/np_sw_001.md")), "and puts back the base's revisions and removes the hand-added rows");
    // The fixture's hand-numbered files carry 2026-11-02; a fragment with no date takes today's, so pin it.
    writeFileSync(join(cv, out), `date: 2026-11-02\n${conv}`);
    const res = assignNext(cv, false);
    const again = [DHF_FILE, "docs/np_sw_001.md", "docs/reference/np-dhf-001-revision-history.md"].map((f) => read(cv, f));
    check(res.status === "done" && again.every((t, i) => t === hand[i]), "assigning the converted fragment reproduces the hand-numbered files exactly");
  } finally { rmSync(cv, { recursive: true, force: true }); }

  // A LOG section appends to the decision log at assignment, after whatever main appended meanwhile.
  const lg = mk();
  try {
    const log = "# Completed and Locked Decisions\n\n## Dated entries\n\n- **2026-11-01 — an old entry.**\n";
    mkdirSync(join(lg, "docs/status"), { recursive: true });
    writeFileSync(join(lg, DECISIONS_FILE), log);
    commit(lg, "base");
    frag(lg, "a.md", "date: 2026-11-21\n## DHF\nauthor: A\ntext: **{NP-SW-001 from → to}: logged.**\n## NP-SW-001\nauthor: A\ntext: **x**\n## LOG\ntext: **{date} — `OI-X-01` CLOSED (NP-SW-001 Rev {NP-SW-001 to}); a | is allowed here.**\ntext: - **{date} — a second entry.**\n");
    commit(lg, "fragment");
    // Another PR's entry reached main first: this one goes after it, with no conflict.
    writeFileSync(join(lg, DECISIONS_FILE), `${log}\n- **2026-11-20 — merged first.**\n`);
    commit(lg, "main moved");
    const res = assignNext(lg, false);
    const out = read(lg, DECISIONS_FILE);
    check(res.status === "done" && res.logged === 2, "a fragment's LOG entries are counted");
    check(out === `${log}\n- **2026-11-20 — merged first.**\n\n- **2026-11-21 — \`OI-X-01\` CLOSED (NP-SW-001 Rev 3); a | is allowed here.**\n\n- **2026-11-21 — a second entry.**\n`,
      "LOG entries are appended at the end, after what main added, with {date} and revision tokens resolved and one leading '- ' each");
    check(/^\*\*Revision:\*\* 3$/m.test(read(lg, "docs/np_sw_001.md")), "and the same fragment's revisions are assigned as before");
    frag(lg, "b.md", "## LOG\ntext: **{date} — a decision that changes no controlled document.**\n");
    commit(lg, "log-only fragment");
    const dhfBefore = read(lg, DHF_FILE);
    const res2 = assignNext(lg, false);
    check(res2.status === "done" && Object.keys(res2.revisions).length === 0 && read(lg, DHF_FILE) === dhfBefore, "a LOG-only fragment bumps nothing, not even the DHF");
    check(read(lg, DECISIONS_FILE).endsWith(`- **${new Date().toISOString().slice(0, 10)} — a decision that changes no controlled document.**\n`), "and with no date: line its {date} is the merge date");
  } finally { rmSync(lg, { recursive: true, force: true }); }

  // A CLAUDE.md section sets CLAUDE.md's revision, its DHF row and its history, after whatever main did meanwhile.
  const cl = mk();
  try {
    const claudeHist = "# CLAUDE.md — revision history\n\n> header\n\n## Current revision\n\n**Rev 9 (2026-11-01) — older.**\n\nIts body.\n\n## Earlier revisions\n";
    writeFileSync(join(cl, CLAUDE_FILE), "# C\n**Revision:** 9 (current)  \n\nbody\n");
    mkdirSync(join(cl, "docs/reference"), { recursive: true });
    writeFileSync(join(cl, CLAUDE_HISTORY), claudeHist);
    writeFileSync(join(cl, DHF_FILE), read(cl, DHF_FILE) + "| — | CLAUDE.md — Project Design Memory | 9 | 2026-11-01 | [CLAUDE.md](../CLAUDE.md) | ACTIVE | REQ |\n");
    commit(cl, "base");
    frag(cl, "c.md", "date: 2026-11-21\n## DHF\nauthor: A\ntext: **CLAUDE.md Rev {CLAUDE.md from → to}: x.**\n## CLAUDE.md\ntext: **Rev {CLAUDE.md to} ({date}) — §2: a | b.**\ntext: **What changed.** The second paragraph.\n## LOG\ntext: **{date} — logged with CLAUDE.md Rev {CLAUDE.md to}.**\n");
    commit(cl, "fragment");
    // Another PR's history entry reached main first (it was assigned 10): this one takes 11, above it.
    writeFileSync(join(cl, CLAUDE_HISTORY), claudeHist.replace("## Current revision\n\n", "## Current revision\n\n**Rev 10 (2026-11-20) — merged first.**\n\n"));
    writeFileSync(join(cl, CLAUDE_FILE), "# C\n**Revision:** 10 (current)  \n\nbody\n");
    commit(cl, "main moved");
    mkdirSync(join(cl, "docs/status"), { recursive: true });
    writeFileSync(join(cl, DECISIONS_FILE), "# Log\n");
    const res = assignNext(cl, false);
    const h = read(cl, CLAUDE_HISTORY), c = read(cl, CLAUDE_FILE), d = read(cl, DHF_FILE);
    check(res.status === "done" && res.revisions[CLAUDE_TARGET] === "10 → 11", "a CLAUDE.md section takes the number after main's (10 -> 11)");
    check(c === "# C\n**Revision:** 11 (current)  \n\nbody\n", "CLAUDE.md's Revision line is set, its ' (current)' and trailing spaces kept");
    check(h.includes("## Current revision\n\n**Rev 11 (2026-11-21) — §2: a | b.**\n\n**What changed.** The second paragraph.\n\n**Rev 10 (2026-11-20) — merged first.**\n"),
      "the entry goes at the top of Current revision, newest first, paragraphs set off by blank lines, tokens resolved");
    check(/\| — \| CLAUDE\.md — Project Design Memory \| 11 \| 2026-11-21 \|/.test(d) && /\*\*CLAUDE\.md Rev 10 → 11: x\.\*\*/.test(read(cl, "docs/reference/np-dhf-001-revision-history.md")),
      "the DHF's CLAUDE.md row takes the new number, and the DHF history text resolves the CLAUDE.md token");
    check(read(cl, DECISIONS_FILE).includes("logged with CLAUDE.md Rev 11"), "a LOG entry can name the CLAUDE.md revision assigned");
  } finally { rmSync(cl, { recursive: true, force: true }); }

  // pending-decisions.md edits: found by content, so edits to neighbouring items apply in either order.
  {
    const page = ["# Open items", "", "> header", ">", "> more", "", "## 13.2", "", "- [ ] **`OI-A-01`** one", "- [ ] **`OI-A-02`** two", "- [ ] **`OI-A-03`** three", "",
      "| Issue | Action |", "|---|---|", "| **`OI-B-01`** row | act |", "| **`OI-B-02`** row | act |", "", "## 13.3", "", "- [ ] **`OI-C-01`** last", ""].join("\n");
    const edit = (f: (l: string[]) => void): string => { const l = page.split("\n"); f(l); return l.join("\n"); };
    const cases: [string, string][] = [
      ["replace one item", edit((l) => { l[9] = "- [x] **`OI-A-02`** two, closed"; })],
      ["insert an item at the end of a block", edit((l) => { l.splice(11, 0, "- [ ] **`OI-A-04`** four"); })],
      ["delete an item", edit((l) => { l.splice(10, 1); })],
      ["edit a table row with a | in it", edit((l) => { l[15] = "| **`OI-B-02`** row | closed \\| done |"; })],
      ["edit a duplicated header line (> )", edit((l) => { l[3] = "> a new line"; })],
      ["insert after a blank line", edit((l) => { l.splice(17, 0, "New paragraph.", ""); })],
      ["insert at the very start", edit((l) => { l.splice(0, 0, "<!-- top -->"); })],
      ["several edits at once", edit((l) => { l[8] = "- [x] one"; l[10] = "- [x] three"; l.splice(19, 1, "- [x] **`OI-C-01`** last", "- [ ] **`OI-C-02`** new"); })],
    ];
    for (const [name, to] of cases) {
      let ok = false;
      try { ok = applyOpen(page, openHunks("", page, to), "t") === to; } catch (e) { console.error(String(e)); }
      check(ok, `--convert-open round trip: ${name}`);
    }
    const p1 = openHunks("", page, edit((l) => { l[9] = "- [x] **`OI-A-02`** closed by PR 1"; }));
    const p2 = openHunks("", page, edit((l) => { l[10] = "- [x] **`OI-A-03`** closed by PR 2"; }));
    const p3 = openHunks("", page, edit((l) => { l.splice(11, 0, "- [ ] **`OI-A-04`** raised by PR 3"); }));
    const both = applyOpen(applyOpen(applyOpen(page, p1, "1"), p2, "2"), p3, "3");
    check(both.includes("closed by PR 1\n- [x] **`OI-A-03`** closed by PR 2\n- [ ] **`OI-A-04`** raised by PR 3\n"),
      "PRs that edit neighbouring items, and one that adds after them, all apply, in that order (git conflicted on these)");
    check(applyOpen(applyOpen(applyOpen(page, p3, "3"), p2, "2"), p1, "1") === both, "and in the reverse order, to the same page");
    const same = openHunks("", page, edit((l) => { l[9] = "- [x] **`OI-A-02`** closed differently by PR 4"; }));
    let msg = "";
    try { applyOpen(applyOpen(page, p1, "1"), same, "frag4.md"); } catch (e) { msg = (e as Error).message; }
    check(/frag4\.md: the docs\/status\/pending-decisions\.md edit "OI-A-02" replaces lines that are no longer there/.test(msg),
      "two PRs that change the same item: the second is refused, not applied over the first");
  }
  const op = mk();
  try {
    mkdirSync(join(op, "docs/status"), { recursive: true });
    const page = "# Open\n\n- [ ] **`OI-A-01`** one\n- [ ] **`OI-A-02`** two\n";
    writeFileSync(join(op, OPEN_FILE), page);
    writeFileSync(join(op, DECISIONS_FILE), "# Log\n");
    commit(op, "base");
    git(op, "checkout", "-q", "-b", "claude/topic");
    frag(op, "claude-topic.md", "## LOG\ntext: **{date} — x.**\n");
    const edited = page.replace("- [ ] **`OI-A-02`** two", "- [x] **`OI-A-02`** two | done");
    writeFileSync(join(op, OPEN_FILE), edited);
    convertOpen(op, "main");
    const fr = read(op, `${PENDING_DIR}/claude-topic.md`);
    check(read(op, OPEN_FILE) === page && /## LOG\ntext: \*\*\{date\} — x\.\*\*\n## OPEN OI-A-02\nwas: [0-9a-f]{16} 1\ntext: - \[x\] \*\*`OI-A-02`\*\* two \| done\n$/.test(fr),
      "--convert-open writes the edit into the branch's own fragment, after what it held, and puts the page back");
    let refused = "";
    try { writeFileSync(join(op, OPEN_FILE), edited); convertOpen(op, "main"); } catch (e) { refused = (e as Error).message; }
    check(/run --expand-open first/.test(refused), "a second --convert-open over a fragment that already holds edits is refused");
    writeFileSync(join(op, OPEN_FILE), page);
    expandOpen(op, "main");
    check(read(op, OPEN_FILE) === edited && read(op, `${PENDING_DIR}/claude-topic.md`) === "## LOG\ntext: **{date} — x.**\n", "--expand-open puts the edit back and leaves the rest of the fragment");
    convertOpen(op, "main");
    commit(op, "fragment");
    const res = assignNext(op, false);
    check(res.status === "done" && res.opened === 1 && read(op, OPEN_FILE) === edited, "at merge the edit is applied to the page in place");
    // A revision token in an OPEN hunk's text resolves at merge, as in every other text of the fragment. It used to be
    // applied to the page as written (OI-PRIV-27 read "Rev {NP-FW-EMMC-002 to} callout" after PR #1078 merged).
    git(op, "checkout", "-q", "-b", "claude/token");
    frag(op, "claude-token.md", "date: 2026-11-04\n## DHF\nauthor: A\ntext: **{NP-SW-001 from → to}: t.**\n## NP-SW-001\nauthor: A\ntext: **t**\n");
    const tokened = edited.replace("- [ ] **`OI-A-01`** one", "- [x] **`OI-A-01`** one, closed {date} by the NP-SW-001 Rev {NP-SW-001 to} callout");
    writeFileSync(join(op, OPEN_FILE), tokened);
    convertOpen(op, "main");
    check(/\ntext: - \[x\] \*\*`OI-A-01`\*\* one, closed \{date\} by the NP-SW-001 Rev \{NP-SW-001 to\} callout\n/.test(read(op, `${PENDING_DIR}/claude-token.md`)),
      "--convert-open keeps a token and {date} in an OPEN hunk's text as written");
    commit(op, "token fragment");
    const tr = assignNext(op, false), tp = read(op, OPEN_FILE);
    check(tr.status === "done" && tr.revisions["NP-SW-001"] === "2 → 3" && tp === edited.replace("- [ ] **`OI-A-01`** one", "- [x] **`OI-A-01`** one, closed 2026-11-04 by the NP-SW-001 Rev 3 callout"),
      "at merge a token in an OPEN hunk's text resolves to the number assigned, and {date} to the date assigned (the hunk's anchor still matches)");
    check(!tp.includes("{NP-SW-001") && !tp.includes("{date}"), "and no literal token reaches pending-decisions.md");
  } finally { rmSync(op, { recursive: true, force: true }); }

  // docs/human-input/README.md travels as ## INPUT hunks, beside ## OPEN ones for pending-decisions.md.
  const ip = mk();
  try {
    mkdirSync(join(ip, "docs/status"), { recursive: true });
    mkdirSync(join(ip, "docs/human-input"), { recursive: true });
    const page = "# Open\n\n- [ ] **`OI-A-01`** one\n- [ ] **`OI-A-02`** two\n";
    const index = "# Human-input requests\n\n## Index\n\n| Item | Document | Asks | Status |\n|------|----------|------|--------|\n| `OI-A-01` | `oi-a-01-x.md` | Q1 | DRAFT |\n| `OI-A-02` | `oi-a-02-y.md` | Q2 | DRAFT |\n";
    writeFileSync(join(ip, OPEN_FILE), page);
    writeFileSync(join(ip, INPUT_FILE), index);
    commit(ip, "base");
    git(ip, "checkout", "-q", "-b", "claude/both");
    const editedIndex = index.replace("| Q1 | DRAFT |", "| Q1 | ANSWERED 2026-11-22 |") + "| `OI-A-03` | `oi-a-03-z.md` | Q3 | DRAFT |\n";
    writeFileSync(join(ip, INPUT_FILE), editedIndex);
    convertOpen(ip, "main");
    const fr = read(ip, `${PENDING_DIR}/claude-both.md`);
    check(read(ip, INPUT_FILE) === index && /^## INPUT OI-A-01\nwas: [0-9a-f]{16} 1\n/m.test(fr) && /^## INPUT OI-A-03\n(after|before): /m.test(fr) && !/## OPEN/.test(fr),
      "--convert-open moves an edit of the human-input index into ## INPUT hunks, and leaves an unchanged pending-decisions.md alone");
    const editedPage = page.replace("- [ ] **`OI-A-02`** two", "- [x] **`OI-A-02`** two");
    writeFileSync(join(ip, OPEN_FILE), editedPage);
    convertOpen(ip, "main");
    const fr2 = read(ip, `${PENDING_DIR}/claude-both.md`);
    check(/## INPUT OI-A-03[\s\S]*## OPEN OI-A-02/.test(fr2) && read(ip, OPEN_FILE) === page,
      "a later --convert-open of the other page adds its hunks to the same fragment");
    let refused = "";
    try { writeFileSync(join(ip, INPUT_FILE), editedIndex); convertOpen(ip, "main"); } catch (e) { refused = (e as Error).message; }
    check(/already holds docs\/human-input\/README\.md edits: run --expand-open first/.test(refused), "converting the index again over its own hunks is refused");
    writeFileSync(join(ip, INPUT_FILE), index);
    expandOpen(ip, "main");
    check(read(ip, INPUT_FILE) === editedIndex && read(ip, OPEN_FILE) === editedPage && !existsSync(join(ip, `${PENDING_DIR}/claude-both.md`)),
      "--expand-open puts both pages' edits back, and drops a fragment left empty");
    convertOpen(ip, "main");
    commit(ip, "fragment");
    // Main moves first: another PR answered OI-A-02's row, the neighbour of this PR's edit (git would have conflicted).
    git(ip, "checkout", "-q", "main");
    writeFileSync(join(ip, INPUT_FILE), index.replace("| Q2 | DRAFT |", "| Q2 | SENT 2026-11-21 |"));
    commit(ip, "main moved");
    git(ip, "-c", "user.name=t", "-c", "user.email=t@t", "merge", "-q", "--no-edit", "claude/both");
    const res = assignNext(ip, false);
    check(res.status === "done" && res.opened === 3 && read(ip, OPEN_FILE) === editedPage &&
      read(ip, INPUT_FILE) === editedIndex.replace("| Q2 | DRAFT |", "| Q2 | SENT 2026-11-21 |"),
      "at merge both pages are edited in place, over a neighbouring row main changed first");
  } finally { rmSync(ip, { recursive: true, force: true }); }
  check(typeof parseFragment("f.md", "## INPUT OI-A-01\nwas: 0123456789abcdef 1\ntext: | a | b |\n") !== "string", "an INPUT hunk parses");
  check(typeof parseFragment("f.md", "## INPUT x\ntext: a\n") === "string", "an INPUT hunk with no anchor is refused");
  check(typeof parseFragment("f.md", "## INPUT x\nafter: 0123456789abcdef 1\nbefore: end 1\ntext: a\n") !== "string", "an insertion anchored to the end of the file parses");
  check(typeof parseFragment("f.md", "## INPUT x\nwas: end 1\ntext: a\n") === "string", "only before: takes the end of the file");
  {
    const t = "a\nb\n";
    const h = openHunks("", t, "a\nb\nc\n");
    check(h.length === 1 && h[0].before?.hash === END_ANCHOR && applyOpen("a\nB\n", h, "t") === "a\nB\nc\n",
      "an append at the end of a page lands after a last line another PR changed");
    check(applyOpen(applyOpen(t, openHunks("", t, "a\nb\nc\n"), "1"), openHunks("", t, "a\nb\nd\n"), "2") === "a\nb\nd\nc\n",
      "two PRs that both append at the end both apply");
  }
  // A fragment applied, deleted, and brought back by the squash of a stacked branch: #1341 (748f5af4) restored #1338's
  // fragment of OI-SVC-01 to OI-SVC-09 insertions after the workflow had applied and deleted it (6bae6b70). Applied
  // again, an insertion found its anchor and added every item a second time.
  {
    const page = "# Open\n\n- [ ] **`OI-A-01`** one\n- [ ] **`OI-A-02`** two\n\n## 13.3\n\n- [ ] **`OI-C-01`** last\n";
    const raised = page.replace("- [ ] **`OI-A-02`** two\n", "- [ ] **`OI-A-02`** two\n- [ ] **`OI-A-03`** three\n- [ ] **`OI-A-04`** four\n");
    const ins = openHunks("", page, raised);
    check(ins.length === 1 && !ins[0].was && applyOpen(page, ins, "f.md") === raised, "a normal insertion applies");
    let msg = "", kind = false;
    try { applyOpen(applyOpen(page, ins, "f.md"), ins, "frag-again.md"); } catch (e) { msg = (e as Error).message; kind = e instanceof ReappliedHunk; }
    check(kind && /^frag-again\.md: the docs\/status\/pending-decisions\.md edit "[^"]*" inserts a line that is already on the page \("- \[ \] \*\*`OI-A-03`\*\* three"\)\..*brought back by the merge or squash of a stacked branch.*delete the fragment/.test(msg),
      "the same insertion applied a second time is refused, naming the fragment, the page, the item and the line, not added twice");
    const once = applyOpen(page, ins, "f.md");
    const later = once.replace("- [ ] **`OI-A-03`** three", "- [x] **`OI-A-03`** three, closed");
    msg = "";
    try { applyOpen(later, ins, "frag-again.md"); } catch (e) { msg = (e as Error).message; }
    check(/inserts a line that is already on the page \("- \[ \] \*\*`OI-A-04`\*\* four"\)/.test(msg),
      "and it is refused when only one of its lines is still on the page as written (another item closed since)");
    const closed = page.replace("- [ ] **`OI-A-02`** two", "- [x] **`OI-A-02`** two, closed");
    const rep = openHunks("", page, closed);
    check(rep.length === 1 && rep[0].was !== undefined && applyOpen(page, rep, "f.md") === closed, "a replacement (was:) applies as before");
    msg = "";
    try { applyOpen(closed, rep, "frag-again.md"); } catch (e) { msg = (e as Error).message; kind = e instanceof ReappliedHunk; }
    check(!kind && /replaces lines that are no longer there/.test(msg), "a replacement applied a second time still fails on its own anchor, as before (not as a repeated line)");
    const dupText: Hunk[] = [{ label: "OI-A-01", was: { hash: lineHash("- [ ] **`OI-A-01`** one"), n: 1 }, lines: ["- [ ] **`OI-C-01`** last"] }];
    check(applyOpen(page, dupText, "f.md") === page.replace("- [ ] **`OI-A-01`** one", "- [ ] **`OI-C-01`** last"), "a replacement whose text repeats a line elsewhere is not checked for repeats");
    const layout = page.replace("## 13.3\n", "## 13.3\n\n>\n\n| A | B |\n|---|---|\n| `OI-D-01` | new |\n\n---\n");
    let lok = false;
    try { lok = applyOpen(page, openHunks("", page, layout), "f.md") === layout; } catch (e) { console.error(String(e)); }
    check(lok, "an insertion may repeat a line with no letter or digit (blank, >, |---|, ---): layout, not an item");
    const moved = "# Open\n\n- [ ] **`OI-A-02`** two\n\n## 13.3\n\n- [ ] **`OI-C-01`** last\n- [ ] **`OI-A-01`** one\n";
    let mok = false;
    try { mok = applyOpen(page, openHunks("", page, moved), "f.md") === moved; } catch (e) { console.error(String(e)); }
    check(mok, "moving an item down (its deletion above, its insertion below, in one fragment) still applies");
    // At merge: the workflow stops on the brought-back fragment with nothing changed and the fragment kept.
    const rv = mk();
    try {
      mkdirSync(join(rv, "docs/status"), { recursive: true });
      writeFileSync(join(rv, OPEN_FILE), once);
      writeFileSync(join(rv, DECISIONS_FILE), "# Log\n");
      const body = ins.map((h) => `## OPEN ${h.label}\n` + (["after", "before"] as const).filter((k) => h[k]).map((k) => `${k}: ${(h[k] as { hash: string }).hash} ${(h[k] as { n: number }).n}\n`).join("") + h.lines.map((l) => `text: ${l}\n`).join("")).join("");
      frag(rv, "claude-service-open-items.md", body);
      commit(rv, "brought back by a squash");
      let stop = "";
      try { assignNext(rv, false); } catch (e) { stop = (e as Error).message; }
      check(/claude-service-open-items\.md: .*inserts a line that is already on the page/.test(stop) && read(rv, OPEN_FILE) === once && existsSync(join(rv, PENDING_DIR, "claude-service-open-items.md")),
        "at merge a brought-back insertion fragment stops the run with the page unchanged and the fragment kept");
    } finally { rmSync(rv, { recursive: true, force: true }); }
  }

  // The parser refuses what would write a bad row.
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: a | b\n") === "string", "a '|' in the text is refused");
  check(typeof parseFragment("f.md", "## NP-SW-001\nauthor: A\ntext: t\n") === "string", "a fragment without a DHF section is refused");
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: {NP-SW-001 to}\n") === "string", "a token naming a document with no section is refused");
  check(typeof parseFragment("f.md", "## NP-DHF-001\nauthor: A\ntext: t\n") === "string", "the DHF is named DHF, not by serial");
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: t\n") !== "string", "a minimal fragment parses");
  check(typeof parseFragment("f.md", "## LOG\ntext: t\n") !== "string", "a LOG-only fragment parses, with no DHF section");
  check(typeof parseFragment("f.md", "## OPEN OI-A-01\nwas: 0123456789abcdef 1\ntext: | a | b |\ntext:\n## LOG\ntext: t\n") !== "string", "an OPEN hunk parses, with a table row and a blank line, and ends at the next section");
  check(typeof parseFragment("f.md", "## OPEN x\ntext: a\n") === "string", "an OPEN hunk with no was:, after: or before: is refused");
  check(typeof parseFragment("f.md", "## OPEN x\nafter: 0123456789abcdef 1\n") === "string", "an OPEN insertion with no text is refused");
  check(typeof parseFragment("f.md", "## OPEN x\nwas: 0123456789abcdef\ntext: a\n") === "string", "was: without a line count is refused");
  check(typeof parseFragment("f.md", "## OPEN x\nwas: 0123456789abcdef 1\nafter: 0123456789abcdef 1\ntext: a\n") === "string", "was: with an insertion anchor is refused");
  check(typeof parseFragment("f.md", "## OPEN x\nafter: 0123456789abcdef 1\nbefore: 0123456789abcdef 2\ntext: a\n") !== "string", "an insertion with both anchors parses");
  check(typeof parseFragment("f.md", "## OPEN x\nwas: 0123456789abcdef 1\ntext: Rev {NP-SW-001 to}\n") === "string", "an OPEN token naming a document with no section is refused");
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: t\n## NP-SW-001\nauthor: A\ntext: t\n## OPEN x\nwas: 0123456789abcdef 1\ntext: Rev {NP-SW-001 to}\n") !== "string", "an OPEN token naming a section of the fragment parses");
  check(typeof parseFragment("f.md", "## CLAUDE.md\ntext: **Rev {CLAUDE.md to} ({date}) — t.**\n") === "string", "a CLAUDE.md section with no DHF section is refused (it changes the DHF index)");
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: t\n## CLAUDE.md\ntext: **Rev 86 (2026-11-21) — t.**\n") === "string", "a CLAUDE.md entry with a hand-written number is refused");
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: {CLAUDE.md to}\n") === "string", "a CLAUDE.md token with no CLAUDE.md section is refused");
  check(typeof parseFragment("f.md", "## DHF\nauthor: A\ntext: t\n## CLAUDE.md\ntext: **Rev {CLAUDE.md to} ({date}) — t.**\ntext: more | prose\n") !== "string", "a CLAUDE.md section with its DHF section parses, and its prose may hold a '|'");
  check(typeof parseFragment("f.md", "## LOG\n## DHF\nauthor: A\ntext: t\n") === "string", "an empty LOG section is refused");
  check(typeof parseFragment("f.md", "## LOG\ntext: a\n## LOG\ntext: b\n") === "string", "a second LOG section is refused");
  check(typeof parseFragment("f.md", "## LOG\nauthor: A\ntext: t\n") === "string", "an author line in LOG is refused");
  check(typeof parseFragment("f.md", "## LOG\ntext: {NP-SW-001 to}\n") === "string", "a LOG token naming a document with no section is refused");
  check(typeof parseFragment("f.md", "## LOG\ntext: t\n## NP-SW-001\nauthor: A\ntext: t\n") === "string", "a LOG section does not excuse a missing DHF section when a document is named");
  // Two pull requests each write a {NP-SW-001 to} callout and both merge before either fragment is assigned: the queue
  // of 2026-11-21, when #861's assignment (aca664ff) numbered two other pull requests' NP-NPPS-REF-001 callouts Rev 38.
  // Each callout takes the number of the fragment whose pull request wrote it.
  {
    const q = mk();
    try {
      commit(q, "base");
      const sw = (body: string): void => writeFileSync(join(q, "docs/np_sw_001.md"), doc("NP-SW-001", 2, [row(1, "a"), row(2, "b")], body));
      const sec = (who: string, day: string): string => `date: ${day}\n## DHF\nauthor: ${who}\ntext: **{NP-SW-001 from → to}: ${who}.**\n## NP-SW-001\nauthor: ${who}\ntext: **${who}**\n`;
      sw("> **Rev {NP-SW-001 to} ({date}) — the first pull request's note.**\n\ntext");
      frag(q, "a-first.md", sec("first", "2026-11-21"));
      commit(q, "first pull request");
      sw("> **Rev {NP-SW-001 to} ({date}) — the first pull request's note.**\n\ntext\n\n> **Rev {NP-SW-001 to} ({date}) — the second pull request's note.**");
      frag(q, "b-second.md", sec("second", "2026-11-22"));
      commit(q, "second pull request");
      const one = assignNext(q, false), afterOne = read(q, "docs/np_sw_001.md");
      check(one.status === "done" && one.fragment.endsWith("a-first.md") && afterOne.includes("> **Rev 3 (2026-11-21) — the first") && afterOne.includes("> **Rev {NP-SW-001 to} ({date}) — the second"),
        "with a second fragment pending for the same document, only the tokens and {date} the first fragment's pull request wrote are filled in");
      commit(q, "assign first");
      const two = assignNext(q, false), afterTwo = read(q, "docs/np_sw_001.md");
      check(two.status === "done" && afterTwo.includes("> **Rev 3 (2026-11-21) — the first") && afterTwo.includes("> **Rev 4 (2026-11-22) — the second") && !afterTwo.includes("{NP-SW-001") && !afterTwo.includes("{date}"),
        "and the second fragment then fills in its own: each callout carries the revision and date its pull request made (3 and 4, not 3 and 3)");
    } finally { rmSync(q, { recursive: true, force: true }); }
  }
  // A token whose author cannot be told while another fragment also bumps the document is refused, never guessed.
  {
    const q = mk();
    try {
      commit(q, "base");
      writeFileSync(join(q, "docs/np_sw_001.md"), doc("NP-SW-001", 2, [row(1, "a"), row(2, "b")], "> **Rev {NP-SW-001 to} (2026-11-20) — a note.**"));
      frag(q, "b-committed.md", "## DHF\nauthor: B\ntext: **b**\n## NP-SW-001\nauthor: B\ntext: **b**\n");
      commit(q, "a pull request");
      frag(q, "a-uncommitted.md", "## DHF\nauthor: A\ntext: **a**\n## NP-SW-001\nauthor: A\ntext: **a**\n");
      let refused = "";
      try { assignNext(q, false); } catch (e) { refused = (e as Error).message; }
      check(/cannot be told from the other's/.test(refused) && read(q, "docs/np_sw_001.md").includes("{NP-SW-001 to}"),
        "a fragment no commit added, with another pending for the same document, refuses rather than resolving tokens it may not own");
    } finally { rmSync(q, { recursive: true, force: true }); }
  }
  // A whole fragment applied, deleted, and brought back with the same text by the squash of a stacked branch (#1341,
  // 748f5af4, brought back #1338's fragment that 6bae6b70 had applied; 5595c4fd applied it again). applyOpen catches
  // only its insertions: its LOG would be appended again, its documents bumped again, its CLAUDE.md entry numbered again.
  {
    const rp = mk();
    try {
      mkdirSync(join(rp, "docs/status"), { recursive: true });
      writeFileSync(join(rp, DECISIONS_FILE), "# Log\n");
      commit(rp, "base");
      const body = "date: 2026-12-09\n## DHF\nauthor: A\ntext: **{NP-SW-001 from → to}: once.**\n## NP-SW-001\nauthor: A\ntext: **once**\n## LOG\ntext: **{date} — `OI-X-01` raised.**\n";
      frag(rp, "claude-stacked.md", body);
      commit(rp, "first pull request (#1338)");
      check(peekNext(rp) === `${PENDING_DIR}/claude-stacked.md`, "--peek names a fragment no commit has applied before");
      check(assignNext(rp, false).status === "done", "the fragment is assigned once");
      commit(rp, "Assign revisions for: first pull request (#1338)");
      const after = [DHF_FILE, "docs/np_sw_001.md", DECISIONS_FILE].map((f) => read(rp, f));
      frag(rp, "claude-stacked.md", body);
      commit(rp, "stacked pull request squash-merged (#1341)");
      let peeked = "", nexted = "";
      try { peekNext(rp); } catch (e) { peeked = (e as Error).message; }
      try { assignNext(rp, false); } catch (e) { nexted = (e as Error).message; }
      const why = /^docs\/revisions\/pending\/claude-stacked\.md: this fragment was already applied, and deleted, by [0-9a-f]{8} \("Assign revisions for: first pull request \(#1338\)"\).*Nothing was changed\. Delete the fragment on main \(git rm docs\/revisions\/pending\/claude-stacked\.md\)/;
      check(why.test(peeked), "--peek refuses a fragment brought back with the text an earlier commit deleted, naming that commit and saying to delete the fragment");
      check(why.test(nexted) && [DHF_FILE, "docs/np_sw_001.md", DECISIONS_FILE].every((f, i) => read(rp, f) === after[i]) && existsSync(join(rp, PENDING_DIR, "claude-stacked.md")),
        "--next refuses it too, with no document bumped, no LOG entry appended again and the fragment kept");
      check((read(rp, DECISIONS_FILE).match(/OI-X-01/g) ?? []).length === 1 && /^\*\*Revision:\*\* 3$/m.test(read(rp, "docs/np_sw_001.md")), "so the decision log holds the entry once and NP-SW-001 stays at 3");
      // The same path with new text is a later pull request from the same worktree branch, not a replay.
      frag(rp, "claude-stacked.md", body.replace(/once/g, "the next change").replace("2026-12-09", "2026-12-10"));
      commit(rp, "a later pull request from the same branch");
      check(peekNext(rp) === `${PENDING_DIR}/claude-stacked.md` && assignNext(rp, false).status === "done" && /^\*\*Revision:\*\* 4$/m.test(read(rp, "docs/np_sw_001.md")),
        "a fragment at a path used before but with new text is assigned as usual (a worktree branch reuses its fragment's name)");
    } finally { rmSync(rp, { recursive: true, force: true }); }
  }
  void statSync; void serialOf;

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
  try {
    if (a.includes("--self-test")) selfTest();
    else if (a.includes("--mode")) console.log(readMode(process.cwd()));
    else if (a.includes("--peek")) {
      const p = peekNext(process.cwd());
      if (p === null) process.exit(3);
      console.log(p);
    } else if (a.includes("--next")) {
      const r = assignNext(process.cwd());
      if (r.status === "none") process.exit(3);
      console.log(`assigned ${r.fragment}: ${JSON.stringify(r.revisions)}${r.logged > 0 ? `, ${r.logged} entr${r.logged === 1 ? "y" : "ies"} appended to ${DECISIONS_FILE}` : ""}${r.opened > 0 ? `, ${r.opened} edit(s) applied in place (${IN_PLACE_PAGES.map((p) => p.file).join(", ")})` : ""}`);
    } else if (a.includes("--convert-open") || a.includes("--expand-open")) {
      const b = flagValue(a, "--base") ?? "origin/main";
      console.log(a.includes("--convert-open") ? convertOpen(process.cwd(), b) : expandOpen(process.cwd(), b));
    } else if (a.includes("--convert")) {
      console.log(`wrote ${convertBranch(process.cwd(), flagValue(a, "--base") ?? "origin/main")}`);
    } else { console.error("usage: assign-revisions.ts --mode | --peek | --next | --convert [--base ref] | --convert-open | --expand-open | --self-test"); process.exit(1); }
  } catch (e) {
    console.error(String((e as Error).message));
    process.exit(1);
  }
}
