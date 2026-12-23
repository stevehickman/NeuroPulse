#!/usr/bin/env bun
/**
 * check-id-collisions.ts — no two open pull requests define one new requirement or register ID.
 *
 * Why this exists. Requirement and register IDs are numbered in sequence (`REQ-FWHUB-139`, `RISK-26`,
 * `FAI-HUB-33`), so two pull requests in flight that each take the next number collide, and nothing on
 * `main` says so: scripts/req-trace.ts files a second definition of a requirement ID as a "verification
 * note" of the first (the shape every verification table uses), so both merge green and every citation of
 * the ID becomes ambiguous. Open-item IDs and the unjustified-choices register had the same failure
 * (#1477 and #1478 each took `OI-FWHUB-53`; #1508 and #1509 each took `UC-420`) and are held by their own
 * gates' `--open-prs` modes (check-open-item-ids.ts, check-unjustified-register.ts R6). This is the same
 * check for every other ID a document defines.
 *
 * What is a definition. A line of a Markdown file under docs/ (not docs/superseded/ or docs/revisions/)
 * that is
 *   · a table row whose first cell is an ID, after the bold, code and strike marks and an optional
 *     trailing `(…)`:  `| **`REQ-FWTILE-03`** | text |`, `| RISK-25 | … |`, `| ~~`DI-USE-04`~~ | … |`;
 *   · or, for a requirement ID, req-trace's blockquote or paragraph form: `> **`REQ-NET-01`** — text`,
 *     `**REQ-X-01:** text`, `**Requirement HUB-REQ-C01:** text`;
 *   · or, for a risk ID or an FAI item, a heading that opens with it and a dash or colon, or ends with a dash and
 *     it (after any section number): `### 2.1 RISK-SHELL-03 — basis changed`, `## 13. Risk Register Entry —
 *     RISK-25`, `### 12.1 FAI-HD01 — sLORETA source localisation accuracy`.
 * An ID cited later in a row, in a heading in any other way (`### 10.1 RISK-15's severity`), or in prose, is not a
 * definition. `OI-…` and `UC-…` IDs are left to their own
 * gates, and the open-items page, the register, the decision log and the human-input index are not read.
 *
 * Keys. A requirement ID (req-trace's families: `REQ-<AREA>-<NN>`, `<PREFIX>-REQ-<ID>`, `DI-<CAT>-<NN>`,
 * `SWR-<AREA>-<NN>`), a risk ID (`RISK-<NN>`, `RISK-<AREA>-<NN>`) and an FAI item (`FAI-<GROUP><NN>`, with or
 * without a hyphen before the number: `FAI-HD01`, `FAI-TC04a`, `FAI-HUB-11`, `FAI-T2-01`) are each one
 * project-wide namespace, so the key is the ID. NP-RISK-002 carried NP-RISK-001's `RISK-01`…`RISK-26` into
 * NP-RISK-003 and NP-RISK-004 under the same IDs, and `RISK-25`'s register entry is in NP-FW-CVNS-001, so
 * `RISK-27` added to two different documents is one ID taken twice. An FAI group lives in its owning document
 * (NP-FAI-001 §3.1: `FAI-SM-` in NP-FW-PBM1064-001, `FAI-HD` in NP-FW-HD-001, …) and an item restated
 * elsewhere keeps its ID (`FAI-IPX-02` in NP-FAI-001 and NP-QMS-DC-001), so `FAI-HD05` is one item wherever it
 * is written. An HFE requirement (`HFE-R-<NN>`) is defined in NP-HFE-002 §8 and cited bare elsewhere (NP-HFE-001
 * names "HFE-R-01..15", NP-HW-EEGNET-001 `HFE-R-05`), so it too is one ID wherever it is written. Every other ID
 * is numbered per document (many documents have a `D-01`), so its key is the file
 * and the ID.
 *
 * What it checks (`--open-prs`, run on every pull request). The keys this branch defines that its base does
 * not (the definitions on the lines its diff from the base adds: HEAD^1 on CI's merge checkout, else the
 * merge base with origin/main, or `--base`; a local merge commit's HEAD^1 is the branch itself, so never the base), against the keys each other open pull request's diff
 * adds (its patch, through GitHub's REST API with `gh api`; when GitHub gives no patch, the file at the pull
 * request's head), less every key the base already defines. A key in both fails. Not reported: a new row
 * for an ID the base already defines (a verification note, a restatement in another document, a row
 * moved), two other pull requests that collide with each other (their own runs report it), and draft pull
 * requests are counted: an ID a draft defines is taken. It fails on both pull requests alike and does not
 * choose which keeps the number. If GitHub cannot be read the run fails (exit 2) rather than pass unread.
 *
 * What it does not do. It cannot see a collision once the other pull request has merged: the ID is then the
 * base's, and this branch's row reads as a second row for an existing ID, which is also how a verification
 * note reads. A branch whose run predates the other's merge is not re-run (NP-SW-CI-001 §6.20, `strict`
 * off). Without `--open-prs` it reads nothing from GitHub: it counts the definitions in the tree and lists
 * the new keys this branch defines.
 *
 * Usage:
 *     bun scripts/check-id-collisions.ts              the definitions in the tree, and this branch's new keys
 *     bun scripts/check-id-collisions.ts --open-prs   also exit 1 if another open pull request defines a new
 *                                                     key this branch defines; [--repo owner/name] [--pr N]
 *                                                     [--base REF] (defaults: GITHUB_REPOSITORY or the origin
 *                                                     remote; the event's pull request, else the open pull
 *                                                     request whose branch is checked out; see above)
 *     bun scripts/check-id-collisions.ts --self-test
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-id-collisions.ts --self-test
 * CI-Scans: every requirement and register ID defined in a table row (or req-trace's blockquote and paragraph forms) of the Markdown under docs/, and with --open-prs the IDs each open pull request's diff defines
 * CI-Scan-Paths: docs/**
 */
import { execFileSync } from "child_process";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";

/** req-trace.ts's requirement families, one namespace across documents. Kept in step with its `ID`. */
const REQ_ID = String.raw`(?:[A-Z][A-Z0-9]*-)?REQ-[A-Z0-9]+-\d+[a-z]?|[A-Z][A-Z0-9]*-REQ-[A-Z]\d+|DI-[A-Z]+-\d+[a-z]?|SWR-[A-Z]+-\d+`;
/** Any other numbered ID: letters and digits in hyphenated segments, ending in a number. */
const ANY_ID = String.raw`[A-Z][A-Z0-9]*(?:-[A-Z0-9]+)*-\d+[a-z]?`;
/** The project's risk register, one namespace across NP-RISK-002/003/004 and the documents that add to it. */
const RISK_ID = String.raw`RISK(?:-[A-Z][A-Z0-9]*)*-\d+[a-z]?`;
/** Keyed by the ID alone, whatever document defines it. */
/** An FAI item, `FAI-<GROUP><NN>` (NP-FAI-001 §3): the group may end in a digit, and the hyphen before the number is optional. */
const FAI_ID = String.raw`FAI-[A-Z][A-Z0-9]*?(?:-[A-Z][A-Z0-9]*?)*-?\d+[a-z]?`;
/** An HFE requirement, `HFE-R-<NN>` (NP-HFE-002 §8). */
const HFE_ID = String.raw`HFE-R-\d+[a-z]?`;
const IS_PROJECT_WIDE = new RegExp(`^(?:${REQ_ID}|${RISK_ID}|${FAI_ID}|${HFE_ID})$`);
/** A heading that names a risk as its subject: `### 2.1 RISK-X-03 — …`, `### RISK-27: …`, `## 13. … — RISK-25`. */
const HEADING_DEF = new RegExp(String.raw`^#{1,6}\s+(?:[\d.]+\s+)?(?:\x60?(${RISK_ID}|${FAI_ID})\x60?\s*[—–:]|.*\s[—–]\s*\x60?(${RISK_ID}|${FAI_ID})\x60?\s*$)`);
const FIRST_CELL = new RegExp(`^(${REQ_ID}|${FAI_ID}|${ANY_ID})(?:\\s*\\([^)]*\\))?$`);
const QUOTE_DEF = new RegExp(String.raw`^>\s*\*\*\x60?(${REQ_ID})\x60?(?:\s*\([a-z ]+\))?:?\*{0,2}\s*[—–:-]?`);
const PARA_DEF = new RegExp(String.raw`^\*\*(?:Requirement\s+)?\x60?(${REQ_ID})\x60?(?:\s*\([a-z ]+\))?:?\*\*`);
/** Left to their own gates: check-open-item-ids.ts and check-unjustified-register.ts. */
const OWN_GATE = /^(?:OI|UC)-/;
/** Not read: history, the in-place pages and logs whose rows other gates own, and superseded copies. */
const SKIP = /^docs\/(?:superseded|revisions)\/|^docs\/status\/(?:pending-decisions|unjustified-choices|completed-decisions)\.md$|^docs\/human-input\/README\.md$/;

export const inScope = (file: string): boolean => /^docs\/.*\.md$/.test(file) && !SKIP.test(file);

/** The first cell of a table row, with its bold, code and strike marks and spaces taken out. */
function firstCell(line: string): string | null {
  if (!line.startsWith("|")) return null;
  let cur = "", tick = false;
  for (let i = 1; i < line.length; i++) {
    const c = line[i];
    if (c === "`") tick = !tick;
    if (c === "|" && !tick && line[i - 1] !== "\\") break;
    cur += c;
  }
  return cur.replace(/[*`~]/g, "").replace(/\s+/g, " ").trim();
}

/** The ID a line defines, or null. */
export function definedId(line: string): string | null {
  const cell = firstCell(line);
  const h = cell === null ? HEADING_DEF.exec(line) : null;
  const id = cell !== null ? FIRST_CELL.exec(cell)?.[1] ?? null
    : QUOTE_DEF.exec(line)?.[1] ?? PARA_DEF.exec(line)?.[1] ?? h?.[1] ?? h?.[2] ?? null;
  return id === null || OWN_GATE.test(id) ? null : id;
}

/** A definition's key: the ID for a requirement or a risk, the file and the ID for any other. */
export const keyOf = (file: string, id: string): string => (IS_PROJECT_WIDE.test(id) ? id : `${file}#${id}`);

export interface Def { key: string; id: string; file: string }

/** The definitions on `lines`, all of `file`. */
export function defsIn(file: string, lines: string[]): Def[] {
  if (!inScope(file)) return [];
  const out: Def[] = [];
  for (const l of lines) { const id = definedId(l); if (id !== null) out.push({ key: keyOf(file, id), id, file }); }
  return out;
}

/** The lines a unified diff of one file adds. */
export const addedLines = (patch: string): string[] =>
  patch.split("\n").filter((l) => l.startsWith("+") && !l.startsWith("+++")).map((l) => l.slice(1));

function git(root: string, ...args: string[]): string {
  return execFileSync("git", args, { cwd: root, encoding: "utf8", maxBuffer: 1 << 28 });
}

/** Every key defined in `rev`'s tree under docs/ (read with git grep, so nothing is checked out). */
export function keysAt(root: string, rev: string): Set<string> {
  let out = "";
  try { out = git(root, "grep", "-I", "--no-color", "-E", String.raw`^(\||>|\*\*|#)`, rev, "--", "docs"); } catch (e) {
    if ((e as { status?: number }).status === 1) return new Set();   // git grep: no line matched
    throw e;
  }
  const keys = new Set<string>();
  const prefix = `${rev}:`;
  for (const raw of out.split("\n")) {
    if (!raw.startsWith(prefix)) continue;
    const rest = raw.slice(prefix.length), at = rest.indexOf(":");
    const file = rest.slice(0, at);
    if (!inScope(file)) continue;
    const id = definedId(rest.slice(at + 1));
    if (id !== null) keys.add(keyOf(file, id));
  }
  return keys;
}

/** The definitions on the lines this branch's diff from `base` adds, each file's added lines read together. */
export function branchDefs(root: string, base: string): Def[] {
  const diff = git(root, "diff", "--no-color", "--no-renames", "--unified=0", base, "HEAD", "--", "docs");
  const out: Def[] = [];
  let file: string | null = null, lines: string[] = [];
  const flush = (): void => { if (file !== null) out.push(...defsIn(file, lines)); lines = []; };
  for (const l of diff.split("\n")) {
    if (l.startsWith("+++ ")) { flush(); file = l === "+++ /dev/null" ? null : l.replace(/^\+\+\+ b\//, ""); continue; }
    if (l.startsWith("+") && file !== null) lines.push(l.slice(1));
  }
  flush();
  return out;
}

/** An open pull request and the definitions its diff adds. */
export interface OpenPull { number: number; title: string; defs: Def[] }
export interface Report { collisions: string[]; ours: number; theirs: number; pulls: number }

/** Every new key this branch defines (`ours`, less `base`) that another open pull request defines anew too. */
export function collisions(base: Set<string>, ours: Def[], pulls: OpenPull[]): Report {
  const mine = new Map<string, Def>();
  for (const d of ours) if (!base.has(d.key) && !mine.has(d.key)) mine.set(d.key, d);
  const report: Report = { collisions: [], ours: mine.size, theirs: 0, pulls: pulls.length };
  for (const pr of pulls) {
    const seen = new Set<string>();
    for (const d of pr.defs) {
      if (base.has(d.key) || seen.has(d.key)) continue;
      seen.add(d.key);
      report.theirs++;
      const m = mine.get(d.key);
      if (m === undefined) continue;
      report.collisions.push(`${m.id}: defined anew by this pull request (${m.file}) and by open pull request #${pr.number} "${pr.title}" (${d.file}). ` +
        "Two open pull requests may not take one ID: whichever merges second leaves two definitions, and req-trace files the second as a verification note of the first. " +
        "Give one the next number free on main and in every open pull request, and update its citations; which keeps the ID is its owners' decision.");
    }
  }
  return report;
}

/** `gh api` over every page of `path`, one JSON value per line of `jq`'s output. Throws if gh fails. */
function ghLines(path: string, jq: string): string[] {
  const r = Bun.spawnSync(["gh", "api", "--paginate", path, "--jq", jq], { stdout: "pipe", stderr: "pipe" });
  if (r.exitCode !== 0) throw new Error(`'gh api ${path}' failed: ${new TextDecoder().decode(r.stderr).trim().split("\n").pop()}`);
  return new TextDecoder().decode(r.stdout).split("\n").filter((l) => l.trim() !== "");
}

/** Every open pull request of `repo` but `self` (or, with no number known, but the one whose branch is `branch`). */
export function fetchOpenPulls(repo: string, self: number | null, branch: string | null): OpenPull[] {
  const list = ghLines(`repos/${repo}/pulls?state=open&per_page=100`, ".[] | {number, title, sha: .head.sha, ref: .head.ref}")
    .map((l) => JSON.parse(l) as { number: number; title: string; sha: string; ref: string });
  const out: OpenPull[] = [];
  for (const pr of list) {
    if (self !== null ? pr.number === self : pr.ref === branch) continue;
    const files = ghLines(`repos/${repo}/pulls/${pr.number}/files?per_page=100`, '.[] | select(.status != "removed") | {filename, patch}')
      .map((l) => JSON.parse(l) as { filename: string; patch?: string | null })
      .filter((f) => inScope(f.filename));
    const defs: Def[] = [];
    for (const f of files) {
      if (typeof f.patch === "string") { defs.push(...defsIn(f.filename, addedLines(f.patch))); continue; }
      // GitHub sends no patch for a large diff: read the file at the head, and let the base's keys sort out what is new.
      const b64 = ghLines(`repos/${repo}/contents/${encodeURI(f.filename)}?ref=${pr.sha}`, ".content").join("");
      defs.push(...defsIn(f.filename, Buffer.from(b64, "base64").toString("utf8").split("\n")));
    }
    out.push({ number: pr.number, title: pr.title, defs });
  }
  return out;
}

// ── Self-test ────────────────────────────────────────────────────────────────

/**
 * The ref this branch is compared with: `given` (`--base`); on CI (`GITHUB_ACTIONS`), a merge checkout's HEAD^1, which
 * is the base branch on both the pull_request and the merge_group checkout; anywhere else, when `fallback`, the merge
 * base with origin/main. A merge commit outside CI is the branch merging main, whose HEAD^1 is the branch itself: taken
 * as the base, it counts everything main gained since as this branch's own, and an --open-prs run then reports
 * collisions with open pull requests that are not there (#1511).
 */
export function chooseBase(root: string, given: string | null, env: Record<string, string | undefined>, fallback = true): string | null {
  if (given !== null) return given;
  const tryRev = (...a: string[]): string | null => { try { return git(root, ...a).trim() || null; } catch { return null; } };
  if (env.GITHUB_ACTIONS === "true" && tryRev("rev-parse", "-q", "--verify", "HEAD^2") !== null) return "HEAD^1";
  return fallback ? tryRev("merge-base", "HEAD", "origin/main") : null;
}

function selfTest(): void {
  let failures = 0;
  const check = (ok: boolean, msg: string): void => { if (!ok) { failures++; console.error(`FAIL: ${msg}`); } else console.log(`PASS: ${msg}`); };
  const ids = (...ls: string[]): (string | null)[] => ls.map(definedId);
  const eq = (a: unknown, b: unknown): boolean => JSON.stringify(a) === JSON.stringify(b);

  check(eq(ids("| **`REQ-FWHUB-139`** | text |", "| REQ-SW03-85 (Rev 4) | x |", "| ~~`DI-USE-04`~~ | retired |", "| `HUB-REQ-C06` | x |", "| SWR-MG-37 | x |"),
    ["REQ-FWHUB-139", "REQ-SW03-85", "DI-USE-04", "HUB-REQ-C06", "SWR-MG-37"]),
    "a table row's first cell defines a requirement ID, with or without bold, code, strike or a trailing (…)");
  check(eq(ids("| RISK-25 | hazard | x |", "| **FAI-HUB-33** | x |", "| `RISK-PWRSRC-23` | x |"), ["RISK-25", "FAI-HUB-33", "RISK-PWRSRC-23"]),
    "a table row's first cell defines any other numbered ID");
  check(eq(ids("> **`REQ-NET-01`** — the link", "**REQ-X-01:** text", "**Requirement HUB-REQ-C01:** text"), ["REQ-NET-01", "REQ-X-01", "HUB-REQ-C01"]),
    "req-trace's blockquote and paragraph forms define a requirement ID");
  check(eq(ids("| text | cites `REQ-FWHUB-139` |", "See `REQ-FWHUB-139`.", "|---|---|", "| ID | Text |", "| NP-SW-CI-001 rev | x |", "> RISK-25 is open", "| 12 | 2026-12-20 | x |"),
    [null, null, null, null, null, null, null]),
    "a citation, prose, a header, a cell with words after the ID and a revision row define nothing");
  check(eq(ids("| `OI-FWHUB-54` | x |", "| UC-423 | x |"), [null, null]), "OI and UC IDs are left to their own gates");
  check(keyOf("docs/np_risk_003.md", "D-01") === "docs/np_risk_003.md#D-01" && keyOf("docs/np_fw_hub_001.md", "REQ-FWHUB-139") === "REQ-FWHUB-139" &&
    keyOf("docs/np_risk_004.md", "RISK-26") === "RISK-26" && keyOf("docs/np_risk_004.md", "RISK-SHELL-05") === "RISK-SHELL-05" && keyOf("docs/x.md", "NP-RISK-002") === "docs/x.md#NP-RISK-002",
    "a requirement or risk ID's key is the ID; any other ID's (a document serial included) is its file and the ID");
  check(eq(ids("## 13. Risk Register Entry — RISK-25", "### 2.1 RISK-SHELL-03 — basis changed", "#### (3) Found while scoping (2): the film must not cover the TMS window — `RISK-SINK-07`", "### `RISK-27`: a new hazard"),
    ["RISK-25", "RISK-SHELL-03", "RISK-SINK-07", "RISK-27"]),
    "a heading that opens with a risk ID and a dash or colon, or ends with a dash and one, defines it");
  check(eq(ids("### 10.1 RISK-15's severity is lower", "## 9. RISK-03 Status Impact", "## 3. Disposition of RISK-01 … RISK-26", "## 11. The fault case, and what `RISK-26` names as its cause",
    "### 4.3 RISK-25 re-scored (Rev 5)", "### 2.1 REQ-FWHUB-139 — a heading", "## Notes — D-01"), [null, null, null, null, null, null, null]),
    "any other heading defines nothing, nor does a heading for any other ID");
  check(eq(ids("| **FAI-M01** | Visual inspection | x |", "| FAI-TC04a | x |", "| FAI-SM-01 | x |", "| **FAI-HUB-11** | x |", "| FAI-T2-01 | x |",
    "### 12.1 FAI-HD01 — sLORETA source localisation accuracy", "### FAI-CV01 — Cervical electrode placement"), ["FAI-M01", "FAI-TC04a", "FAI-SM-01", "FAI-HUB-11", "FAI-T2-01", "FAI-HD01", "FAI-CV01"]),
    "an FAI item is defined by a table row or a heading, with or without a hyphen before its number");
  check(eq(ids("| FAI-M01…M03, FAI-TC01…TC04 | No | x |", "> FAI-HD04 inspect the T2 cap", "### 4.2 Why FAI-HD01 is gated"), [null, null, null]) &&
    keyOf("docs/np_fw_hd_001.md", "FAI-HD01") === "FAI-HD01" && keyOf("docs/np_fai_001.md", "FAI-SM-01") === "FAI-SM-01" &&
    keyOf("docs/np_art_001.md", "NP-FAI-HUB-001") === "docs/np_art_001.md#NP-FAI-HUB-001",
    "a list of FAI items, a blockquote and a citing heading define nothing; an FAI item's key is the ID, an NP-FAI serial's stays per document");
  check(defsIn("docs/status/unjustified-choices.md", ["| RISK-1 | x |"]).length === 0 && defsIn("docs/superseded/np_x_001.md", ["| REQ-A-01 | x |"]).length === 0 &&
    defsIn("scripts/x.md", ["| REQ-A-01 | x |"]).length === 0, "the register, superseded copies and files outside docs/ are not read");
  check(eq(addedLines("--- a/docs/x.md\n+++ b/docs/x.md\n@@ -1,0 +2,2 @@\n+| REQ-A-02 | x |\n+text\n-| REQ-A-01 | x |\n context"), ["| REQ-A-02 | x |", "text"]),
    "a patch's added lines are read, not its file header, removed or context lines");

  const fw = "docs/np_fw_hub_001.md", nv = "docs/np_fw_nvram_001.md", r2 = "docs/np_risk_002.md", r4 = "docs/np_risk_004.md";
  const def = (file: string, id: string): Def => ({ key: keyOf(file, id), id, file });
  const pr = (number: number, ...defs: Def[]): OpenPull => ({ number, title: `PR ${number}`, defs });
  const base = new Set([keyOf(fw, "REQ-FWHUB-138"), keyOf(r2, "RISK-25")]);

  const same = collisions(base, [def(fw, "REQ-FWHUB-139")], [pr(7, def(fw, "REQ-FWHUB-139"))]);
  check(same.collisions.length === 1 && /^REQ-FWHUB-139: defined anew by this pull request \(docs\/np_fw_hub_001\.md\) and by open pull request #7 "PR 7" \(docs\/np_fw_hub_001\.md\)\./.test(same.collisions[0]),
    "two pull requests that each define one new requirement ID fail, naming the pull request and both files");
  check(collisions(base, [def(fw, "REQ-LFS-03")], [pr(8, def(nv, "REQ-LFS-03"))]).collisions.length === 1,
    "a requirement ID is one namespace: defined anew in two documents, it fails");
  check(collisions(base, [def(fw, "REQ-FWHUB-139")], [pr(9, def(fw, "REQ-FWHUB-140"))]).collisions.length === 0, "another number passes");
  check(collisions(base, [def(r2, "D-07")], [pr(10, def(r4, "D-07"))]).collisions.length === 0 &&
    collisions(base, [def(r2, "D-07")], [pr(11, def(r2, "D-07"))]).collisions.length === 1,
    "another ID is per document: D-07 new in two documents passes, new twice in one fails");
  check(collisions(base, [def(r2, "RISK-27")], [pr(18, def(r4, "RISK-27"))]).collisions.length === 1 &&
    collisions(base, [def(r4, "RISK-25")], [pr(19, def(r2, "RISK-25"))]).collisions.length === 0,
    "a risk ID is one register: RISK-27 new in two risk documents fails, and RISK-25 carried into another document (the base has it) is new on neither side");
  const known = collisions(base, [def(fw, "REQ-FWHUB-139")], [pr(12, def(fw, "REQ-FWHUB-138"), def(r2, "RISK-25"))]);
  check(known.collisions.length === 0 && known.theirs === 0 &&
    collisions(base, [def(fw, "REQ-FWHUB-138")], [pr(13, def(fw, "REQ-FWHUB-138"))]).collisions.length === 0,
    "a row for an ID the base defines (a verification note, a restatement, a row moved) is new on neither side");
  const others = collisions(base, [def(fw, "REQ-FWHUB-141")], [pr(14, def(fw, "REQ-FWHUB-139")), pr(15, def(fw, "REQ-FWHUB-139"))]);
  check(others.collisions.length === 0 && others.theirs === 2, "two other pull requests that collide with each other are not this branch's failure");
  check(collisions(base, [], [pr(16, def(fw, "REQ-FWHUB-139"))]).collisions.length === 0, "a branch that defines nothing new collides with nothing");

  // The git half: a base, then a branch that adds a new requirement, a verification row and a new risk row.
  const r = mkdtempSync(join(tmpdir(), "id-coll-"));
  try {
    const w = (f: string, t: string): void => { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), t); };
    const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
    git(r, "init", "-q", "-b", "main");
    w(fw, "# Hub\n\n| ID | Text |\n|---|---|\n| **`REQ-FWHUB-138`** | old |\n");
    w(r2, "| ID | Hazard |\n|---|---|\n| RISK-25 | old |\n\n## 4. Risk Register Entry — RISK-24\n");
    w("docs/status/unjustified-choices.md", "| UC-1 | x |\n");
    c("base");
    git(r, "tag", "base");
    w(fw, "# Hub\n\n| ID | Text |\n|---|---|\n| **`REQ-FWHUB-138`** | old |\n| **`REQ-FWHUB-139`** | new |\n\n| ID | Verified by |\n|---|---|\n| REQ-FWHUB-138 | test |\n\n> **`REQ-FWHUB-140`** — a quoted one\n");
    w(r2, "| ID | Hazard |\n|---|---|\n| RISK-25 | old |\n| RISK-26 | new |\n| RISK-24 | its row, after its heading |\n\n## 4. Risk Register Entry — RISK-24\n\n## 5. Risk Register Entry — RISK-27\n\n### 5.1 RISK-25 — re-scored\n");
    c("branch");
    const at = keysAt(r, "base");
    check(eq([...at].sort(), ["REQ-FWHUB-138", "RISK-24", "RISK-25"]), "the base's keys are read from its tree with git grep, a heading's included and the register left out");
    const mine = branchDefs(r, "base").filter((d) => !at.has(d.key)).map((d) => d.key).sort();
    check(eq(mine, ["REQ-FWHUB-139", "REQ-FWHUB-140", "RISK-26", "RISK-27"]), "the branch's new keys are its added definitions less the base's: the verification row is not new");
    check(collisions(at, branchDefs(r, "base"), [pr(17, def(r2, "RISK-26"))]).collisions.some((x) => x.startsWith("RISK-26: defined anew")),
      "end to end: a branch and an open pull request that each add RISK-26 fail");
    check(collisions(at, branchDefs(r, "base"), [pr(20, def(r4, "RISK-27"))]).collisions.some((x) => x.startsWith("RISK-27: defined anew")),
      "end to end: a risk added by a heading here and by a table row in another risk document fails");
    check(collisions(at, [def(fw, "FAI-HD05")], [pr(21, def("docs/np_qms_dc_001.md", "FAI-HD05"))]).collisions.length === 1,
      "an FAI item new in two documents is one item taken twice, and fails");
    check(keyOf("docs/np_hfe_002.md", "HFE-R-17") === "HFE-R-17" && eq(ids("| HFE-R-18 | a requirement | L1 | Formative |"), ["HFE-R-18"]) &&
      collisions(at, [def("docs/np_hfe_002.md", "HFE-R-18")], [pr(22, def("docs/np_hfe_001.md", "HFE-R-18"))]).collisions.length === 1,
      "an HFE requirement is read from its row, keyed by the ID, and new in two documents it fails");
  } finally { rmSync(r, { recursive: true, force: true }); }


  // The base (#1511): a local merge of main into the branch is compared with the merge base, never with its own HEAD^1.
  {
    const r = mkdtempSync(join(tmpdir(), "id-coll-base-"));
    try {
      const g = (...a: string[]): string => git(r, ...a);
      const id = ["-c", "user.name=t", "-c", "user.email=t@t"];
      const c = (f: string): void => { writeFileSync(join(r, f), f); g("add", "-A"); g(...id, "commit", "-q", "-m", f); };
      g("init", "-q", "-b", "main"); c("base");
      g("checkout", "-q", "-b", "mainline"); c("main-moves"); g("update-ref", "refs/remotes/origin/main", "mainline");
      g("checkout", "-q", "main"); c("branch-work");
      g(...id, "merge", "-q", "--no-edit", "mainline");
      const mb = g("merge-base", "HEAD", "origin/main").trim();
      check(chooseBase(r, null, {}) === mb, "a local merge of main into the branch is compared with the merge base, not with HEAD^1 (the branch itself)");
      check(chooseBase(r, null, { GITHUB_ACTIONS: "true" }) === "HEAD^1", "on CI a merge checkout (pull_request or merge_group) is compared with HEAD^1, the base branch");
      check(chooseBase(r, "given", { GITHUB_ACTIONS: "true" }) === "given", "--base wins over both");
      g("checkout", "-q", "--detach", "HEAD^1");
      const before = g("merge-base", "HEAD", "origin/main").trim();
      check(before !== mb && chooseBase(r, null, { GITHUB_ACTIONS: "true" }) === before, "on CI with no merge checkout (a push), the merge base with origin/main is used");
    } finally { rmSync(r, { recursive: true, force: true }); }
  }

  if (failures > 0) { console.error(`\nFAILED (${failures})`); process.exit(1); }
  console.log("\nALL PASS");
}

if (import.meta.main) {
  const argv = process.argv.slice(2);
  if (argv.includes("--self-test")) selfTest();
  else {
    const root = process.cwd();
    const flag = (name: string): string | null => { const i = argv.indexOf(name); return i >= 0 && i + 1 < argv.length ? argv[i + 1] : null; };
    const tryGit = (...a: string[]): string | null => { try { return git(root, ...a).trim() || null; } catch { return null; } };
    const head = keysAt(root, "HEAD");
    console.log(`scanned: ${head.size} requirement and register ID definition key(s) under docs/ at HEAD`);
    const base = chooseBase(root, flag("--base"), process.env);
    const open = argv.includes("--open-prs");
    if (base === null) {
      if (open) { console.error("::error::--open-prs: no base to find this branch's new IDs (give --base REF). Nothing was compared."); process.exit(2); }
      console.log("no base found: this branch's new IDs are not listed");
      process.exit(0);
    }
    const baseKeys = keysAt(root, base);
    const ours = branchDefs(root, base);
    const fresh = [...new Set(ours.filter((d) => !baseKeys.has(d.key)).map((d) => d.key))];
    console.log(`this branch defines ${fresh.length} new key(s) against ${base}${fresh.length > 0 ? `: ${fresh.join(", ")}` : ""}`);
    if (!open) { console.log("PASS"); process.exit(0); }
    if (fresh.length === 0) { console.log("open pull requests: nothing new to compare: PASS"); process.exit(0); }
    const repo = flag("--repo") ?? process.env.GITHUB_REPOSITORY ??
      /github\.com[:/]([^/]+\/[^/.]+?)(?:\.git)?$/.exec(tryGit("remote", "get-url", "origin") ?? "")?.[1] ?? null;
    if (repo === null) { console.error("::error::--open-prs: no repository (give --repo owner/name). Nothing was compared."); process.exit(2); }
    let self: number | null = flag("--pr") !== null ? Number(flag("--pr")) : null;
    if (self === null && process.env.GITHUB_EVENT_PATH && existsSync(process.env.GITHUB_EVENT_PATH)) {
      self = (JSON.parse(readFileSync(process.env.GITHUB_EVENT_PATH, "utf8")) as { pull_request?: { number?: number } }).pull_request?.number ?? null;
    }
    const branch = process.env.GITHUB_HEAD_REF || tryGit("rev-parse", "--abbrev-ref", "HEAD");
    let pulls: OpenPull[];
    try { pulls = fetchOpenPulls(repo, self, branch); } catch (e) {
      console.error(`::error::--open-prs: ${(e as Error).message}. The open pull requests were not read, so nothing was compared.`);
      process.exit(2);
    }
    const rep = collisions(baseKeys, ours, pulls);
    console.log(`open pull requests: ${rep.ours} new key(s) on this branch compared with ${rep.theirs} new key(s) in ${rep.pulls} other open pull request(s) of ${repo}`);
    for (const c of rep.collisions) console.error(`::error::${c}`);
    if (rep.collisions.length > 0) { console.error(`\n${rep.collisions.length} ID(s) defined anew by this pull request and another open one.`); process.exit(1); }
    console.log("PASS");
  }
}
