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
 * `| **OI-ACC-13: the …`. A line that only cites an ID later in its text is not one. The item's key is its ID, and two
 * lines with one key are two items with one ID. A word written after the ID is not part of the key: the closed item
 * `- [x] **OI-CHARGE-01 CLOSED: …` is keyed `OI-CHARGE-01` and `` - [ ] **`OI-HEXTILE-09` scoping — …`` is keyed
 * `OI-HEXTILE-09`, so a new item that reuses either ID fails. The one exception is a part of an item kept on a line of
 * its own, which PARTS lists with the reason: its key is its ID and its name (what follows the ID, up to the first `(`,
 * `*`, `—`, `:`, `|` or backtick), so `OI-UI-KMP-11` and its part `` `OI-UI-KMP-11` M12 space (raised 2026-11-13 …``
 * (closed separately, GitHub #566) are two keys. A group label names several IDs, and its line defines every one of
 * them, each a key of its own: `` `OI-PRES-01` to `OI-PRES-05` `` is five keys, `` `OI-UPG-01`, `-02`, `-04`…`-08` ``
 * seven (a suffix is read against the ID before it, so `OI-UPG-03` is not one) and `OI-FAULTMSG-02…04` three (a bare
 * number is read only after `…`). So `OI-PRES-03` raised again on a line of its own is a second item with that ID. The
 * IDs must follow one another from the start of the label, joined by `, `, ` to ` or `…`: a label that cites another
 * ID later in its text, even a range of them, defines only its first. Lines inside fenced code are not read.
 *
 * Open pull requests (`--open-prs`, run on every pull request). The page with the pending fragments applied cannot see a
 * pull request that has not merged, and every duplicate so far was two PRs in flight: #1340 and #1342 each raised
 * `OI-SVC-10`, and on 2026-12-15 #1477 and #1478 each raised `OI-FWHUB-53` and merged 51 s apart. When that was mended,
 * the next number free on `main`, `OI-FWHUB-54`, was already taken by open #1481. So this mode reads the fragments each
 * other open pull request adds (GitHub's REST API, through `gh api`) and fails when one of them raises an item key that
 * this pull request's own fragments raise. Both sides are read against one page: `main`'s with every pending fragment
 * applied except this PR's own (those its diff from the base adds: HEAD^1 on CI's merge checkout, else the merge base
 * with origin/main, or `--base`; a local merge commit's HEAD^1 is the branch itself, so it is never the base there). A key raised is one the fragments add a line for, so a renumbering
 * (`was:`) raises its new ID too. Not reported: two other PRs that collide with each other (their own runs report it),
 * another PR that reuses an ID already on the page (its own run's ordinary check fails it), a fragment another PR adds
 * that is byte for byte one already in this tree (a stacked branch), and one whose hunks do not apply to this page
 * (noted; that PR's rule N run reports it). Only fragments a PR adds are read, not repairs it makes to queued ones.
 * Draft pull requests count: an ID a draft raises is taken. It fails on both PRs alike, whichever runs; the check does
 * not choose which keeps the number either. If the API cannot be read the run fails (exit 2) rather than pass unread.
 *
 * What it does not do. It does not choose which item keeps the ID: whoever owns the two items decides, and one is
 * renumbered through a pull request's `## OPEN` edit, or, if it is a part of the other kept on a line of its own, added
 * to PARTS. A fragment whose hunks do not apply is skipped here and reported by check-revision-fragments rule N (or
 * stops the workflow on `main`). RISK-nn rows and the human-input index are not read. It cannot see two items that
 * mean one thing under two IDs.
 *
 * Usage:
 *     bun scripts/check-open-item-ids.ts             exit 1 if two items carry one ID
 *     bun scripts/check-open-item-ids.ts --open-prs  also exit 1 if another open pull request raises an ID this branch
 *                                                   raises; [--repo owner/name] [--pr N] [--base REF] (defaults:
 *                                                   GITHUB_REPOSITORY or the origin remote; the event's pull request,
 *                                                   else the open PR whose branch is checked out; see above)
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

const ID = String.raw`OI-[A-Z0-9]+(?:-[A-Z0-9]+)*-\d+[a-z]?`;
const ITEM = new RegExp(String.raw`^(?:- (?:\[[ xX]\] )?|\| *)(?:~~)?\*\*\`?(${ID})\`?`);
/**
 * The next ID of a group label: `, ` then an ID or a suffix (`-02`); ` to ` then the ID or suffix that ends a range;
 * `…` then the ID, suffix or bare number that ends one (`OI-FAULTMSG-02…04`). A bare number is read only after `…`, so
 * a label that goes on in words ("`OI-X-01` to 5 sites") names one ID. Ported from #1360, with main's ID shape.
 */
const NEXT = new RegExp(String.raw`^(?:, \`?(?<item>${ID}|-\d+[a-z]?)\`?| to \`?(?<to>${ID}|-\d+[a-z]?)\`?|…\`?(?<dots>${ID}|-?\d+[a-z]?)\`?)`);
/** The name after a label's IDs, up to the first `(`, `*`, `—`, `:`, `|` or backtick: a part's, if PARTS lists it. */
const NAME = /^[^(*—:|`]*/;
/**
 * Parts of an item kept on a line of their own, modelled on #1360. Each is keyed by its ID and its name, so it is a key
 * apart from its item and held to one copy of itself. A name no entry lists is not part of any key: #1365 read every
 * word after an ID as a name, so six closed items (`OI-CHARGE-01 CLOSED: …` and five like it) and
 * `` `OI-HEXTILE-09` scoping `` hid their IDs, and a new item that reused one passed. Each entry says why the part has
 * a line of its own.
 */
export const PARTS: readonly { key: string; why: string }[] = [
  {
    key: "OI-UI-KMP-11 M12 space",
    why: "decision point M12 of OI-UI-KMP-11 (the device-replacement migration), closed on its own line on 2026-11-13 " +
      "(GitHub #566) and cited by that name in completed-decisions.md and NP-SW-CLOUDSTORE-001 §7.11",
  },
];
const PART_KEYS = new Set(PARTS.map((p) => p.key));

/** `part` (an ID, a suffix such as `-02`, or the bare number that ends a range) read against the ID before it. */
const resolve = (prev: string, part: string): string =>
  part.startsWith("OI-") ? part : `${prev.slice(0, prev.lastIndexOf("-"))}-${part.replace(/^-/, "")}`;

/** The IDs after `from` up to and including `to`, when both are one stem and a number; otherwise `to` alone. */
function through(from: string, to: string): string[] {
  const a = /^(.*-)(\d+)$/.exec(from), b = /^(.*-)(\d+)$/.exec(to);
  if (!a || !b || a[1] !== b[1] || Number(b[2]) <= Number(a[2])) return [to];
  const out: string[] = [];
  for (let n = Number(a[2]) + 1; n <= Number(b[2]); n++) out.push(`${a[1]}${String(n).padStart(b[2].length, "0")}`);
  return out;
}

/**
 * The item keys a line defines: its ID, or every ID of a group label. An ID that PARTS lists with the name written
 * after the label's IDs is keyed with that name. None for a line that defines no item.
 */
export function itemKeys(line: string): string[] {
  const m = ITEM.exec(line);
  if (m === null) return [];
  const ids = [m[1]];
  let rest = line.slice(m[0].length);
  for (let g = NEXT.exec(rest); g !== null; g = NEXT.exec(rest)) {
    const { item, to, dots } = g.groups as { item?: string; to?: string; dots?: string };
    const prev = ids[ids.length - 1];
    if (item !== undefined) ids.push(resolve(prev, item));
    else ids.push(...through(prev, resolve(prev, (to ?? dots) as string)));
    rest = rest.slice(g[0].length);
  }
  const name = (NAME.exec(rest)?.[0] ?? "").trim();
  // A label that names one ID twice is still one item.
  return [...new Set(ids)].map((id) => (PART_KEYS.has(`${id} ${name}`) ? `${id} ${name}` : id));
}

/** Each item key on the page and the 1-based lines that define it, outside fenced code. */
export function itemLines(page: string): Map<string, number[]> {
  const out = new Map<string, number[]>();
  let fence = false;
  page.split("\n").forEach((l, i) => {
    if (/^\s*(```|~~~)/.test(l)) { fence = !fence; return; }
    if (fence) return;
    for (const k of itemKeys(l)) out.set(k, [...(out.get(k) ?? []), i + 1]);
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
      "Give all but one a new number, through a pull request's ## OPEN edit (bun scripts/assign-revisions.ts --convert-open); which one keeps the ID is the items' owner's decision." +
      (PART_KEYS.has(k) ? "" : " If one is a part of the other kept on a line of its own, list it in PARTS in scripts/check-open-item-ids.ts, with the reason."));
  }
  return report;
}

// ── Open pull requests ───────────────────────────────────────────────────────

/** A fragment as text: one in this tree, or one an open pull request adds. */
export interface FragmentText { path: string; text: string }
/** An open pull request and the fragments it adds under docs/revisions/pending/. */
export interface OpenPull { number: number; title: string; fragments: FragmentText[] }
export interface PullReport { collisions: string[]; notes: string[]; ours: number; raised: number; pulls: number; compared: number }

/**
 * Apply `frags` to `page` in order, and return each item key they add a line for, with the fragment that adds it. A
 * fragment that cannot be read or does not apply is noted and left out.
 */
function raise(page: string, frags: FragmentText[], notes: string[], who: string): Map<string, string> {
  const out = new Map<string, string>();
  for (const { path, text } of frags) {
    const f = parseFragment(path, text);
    if (typeof f === "string") { notes.push(`${who} ${path}: cannot be read (${f})`); continue; }
    const hs = hunksFor(f.open, OPEN_FILE);
    if (hs.length === 0) continue;
    let next: string;
    try { next = applyOpen(page, hs, path); } catch (e) { notes.push(`${who} ${path}: its edits do not apply to this page (${(e as Error).message})`); continue; }
    const before = itemLines(page);
    for (const [k, ls] of itemLines(next)) if (ls.length > (before.get(k)?.length ?? 0) && !out.has(k)) out.set(k, path);
    page = next;
  }
  return out;
}

/** The fragments the branch adds: those its diff from `base` adds under docs/revisions/pending/. */
export function ownFragments(root: string, base: string): string[] {
  return git(root, "diff", "--name-only", "--no-renames", "--diff-filter=A", base, "HEAD", "--", "docs/revisions/pending/")
    .split("\n").filter((f) => f.endsWith(".md") && !/\/readme\.md$/i.test(f));
}

/**
 * Every item key this branch's own fragments (`ours`, paths in `root`) raise that a fragment of another open pull
 * request raises too. Both are applied to one page: the tree's, with every pending fragment applied but `ours`.
 */
export function openPullCollisions(root: string, ours: string[], pulls: OpenPull[]): PullReport {
  const report: PullReport = { collisions: [], notes: [], ours: ours.length, raised: 0, pulls: pulls.length, compared: 0 };
  if (!existsSync(join(root, OPEN_FILE))) return report;
  const mine = new Set(ours);
  const inTree = new Map<string, string>();
  let page = readFileSync(join(root, OPEN_FILE), "utf8");
  for (const p of pendingFragments(root)) {
    const text = readFileSync(join(root, p), "utf8");
    inTree.set(p, text);
    if (mine.has(p)) continue;
    const f = parseFragment(p, text);
    if (typeof f === "string") continue;   // evaluate() reports it
    const hs = hunksFor(f.open, OPEN_FILE);
    if (hs.length === 0) continue;
    try { page = applyOpen(page, hs, p); } catch { /* evaluate() reports it */ }
  }
  const raised = raise(page, ours.filter((p) => inTree.has(p)).map((p) => ({ path: p, text: inTree.get(p) as string })), report.notes, "this branch's");
  report.raised = raised.size;
  for (const pr of pulls) {
    // A fragment already in this tree, byte for byte, is the same fragment (a branch stacked on this one, or on a
    // pull request merged and not yet assigned), not a second raise.
    const theirs = pr.fragments.filter((f) => inTree.get(f.path) !== f.text);
    report.compared += theirs.length;
    for (const [k, path] of raise(page, theirs, report.notes, `#${pr.number}`)) {
      const ourPath = raised.get(k);
      if (ourPath === undefined) continue;
      report.collisions.push(`${k}: raised by this pull request (${ourPath}) and by open pull request #${pr.number} "${pr.title}" (${path}). ` +
        "Two open pull requests may not raise one ID: whichever merges second leaves two items with it on main. Give one a new number " +
        "(the next free on main and in every open pull request), through its ## OPEN edit (bun scripts/assign-revisions.ts --convert-open); " +
        "which one keeps the ID is the items' owner's decision.");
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

/** Every open pull request of `repo` but `self` (and, with no number known, but the one whose branch is `branch`). */
export function fetchOpenPulls(repo: string, self: number | null, branch: string | null): OpenPull[] {
  const list = ghLines(`repos/${repo}/pulls?state=open&per_page=100`, ".[] | {number, title, sha: .head.sha, ref: .head.ref}")
    .map((l) => JSON.parse(l) as { number: number; title: string; sha: string; ref: string });
  const out: OpenPull[] = [];
  for (const pr of list) {
    if (self !== null ? pr.number === self : pr.ref === branch) continue;
    const paths = ghLines(`repos/${repo}/pulls/${pr.number}/files?per_page=100`,
      '.[] | select(.status == "added" and (.filename | startswith("docs/revisions/pending/")) and (.filename | endswith(".md"))) | .filename')
      .filter((p) => !/\/readme\.md$/i.test(p));
    const fragments = paths.map((path) => {
      // gh prints a string result raw; the API wraps base64 at 60 columns, so the lines are joined.
      const b64 = ghLines(`repos/${repo}/contents/${encodeURI(path)}?ref=${pr.sha}`, ".content").join("");
      return { path, text: Buffer.from(b64, "base64").toString("utf8") };
    });
    out.push({ number: pr.number, title: pr.title, fragments });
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
  const page = ["# Open items", "", "> See `OI-A-01` and `OI-UI-KMP-11` below.", "", "## 13.2", "", "| Issue | Action |", "|---|---|",
    "| **`OI-B-01`** row | act |", "| **OI-B-02: the second row** | act |", "", "## 13.4", "",
    "- [ ] **`OI-A-01` (raised 2026-12-01) — one.** Cites `OI-B-01`.", "- [x] **`OI-UI-KMP-11`** two", "- [ ] **`OI-UI-KMP-11` M12 space (raised 2026-12-02) — a sub-item.**", ""].join("\n");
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

  /** `line` defines exactly the keys `want`, in that order. */
  const defines = (line: string, ...want: string[]): boolean => JSON.stringify(itemKeys(line)) === JSON.stringify(want);
  check(defines("- [ ] **`OI-SVC-10` (raised 2026-12-10, …) — x.**", "OI-SVC-10"), "a checklist item's key is its ID");
  check(defines("| **`OI-B-01`** row | act |", "OI-B-01") && defines("| **OI-ACC-13: the vacuum** | x |", "OI-ACC-13") && defines("| ~~**`OI-CONV-07` — retired**~~ |", "OI-CONV-07"),
    "a table row's key is the ID that opens its first cell, with or without code marks or a strike");
  check(defines("- [x] **`OI-UI-KMP-11` M12 space (raised 2026-11-13; …", "OI-UI-KMP-11 M12 space"), "a part PARTS lists is keyed by its ID and its name");
  // The status-word labels on the page (2026-12-10), shortened: six closed items like `closed`, and `scoping`.
  const closed = "- [x] **OI-CHARGE-01 CLOSED: `np_charge_monitor_accumulate()` wired — 40µC/cm² charge density limit now enforced (2026-06-16)** — x.";
  const scoping = "- [ ] **`OI-HEXTILE-09` scoping — the concurrent-power governor must be denominated in watts, not tiles (NP-HW-HEXTILE-001 Rev 7, 2026-08-21)** — x.";
  check(defines(closed, "OI-CHARGE-01") && defines(scoping, "OI-HEXTILE-09") && defines("- [x] **`OI-UI-KMP-11` M13 cost (raised 2026-12-11) — x.**", "OI-UI-KMP-11"),
    "a word after the ID is not part of the key unless PARTS lists it: a status word (`CLOSED`, `scoping`), or a part's name PARTS does not list");
  check(defines("- [ ] **Does the photodiode see 660 nm? — `OI-HEXTILE-26`**") && defines("> See `OI-A-01`.") && defines("  - **`OI-A-01`** nested"),
    "a line that only cites an ID, a quote and a nested bullet define no item");
  // The three group labels on the page (2026-12-10), shortened.
  const faultmsg = "| **OI-FAULTMSG-02…04: explain offline faults when the phone connects** | **DECIDED 2026-09-22** |";
  const upg = "- [ ] **`OI-UPG-01`, `-02`, `-04`…`-08`: follow-on work (raised 2026-09-23 as `OI-UPG-01…06`; `OI-UPG-03` CLOSED as moot)** — x.";
  const pres = "- [ ] **`OI-PRES-01` to `OI-PRES-05` (raised 2026-10-21, principal ruling) — UHDR requires the person's presence.**";
  check(defines(faultmsg, "OI-FAULTMSG-02", "OI-FAULTMSG-03", "OI-FAULTMSG-04"), "a table row's group label `OI-FAULTMSG-02…04` defines 02, 03 and 04: a bare number after `…` ends a range");
  check(defines(upg, "OI-UPG-01", "OI-UPG-02", "OI-UPG-04", "OI-UPG-05", "OI-UPG-06", "OI-UPG-07", "OI-UPG-08"),
    "a group label of suffixes and a `…` range defines each ID it names, read against the ID before it, and not the one it skips (`-03`)");
  check(defines(pres, "OI-PRES-01", "OI-PRES-02", "OI-PRES-03", "OI-PRES-04", "OI-PRES-05"), "a group label `OI-PRES-01` to `OI-PRES-05` defines all five");
  check(defines("- [ ] **`OI-N-01` (raised 2026-12-01) — split from `OI-N-02` to `OI-N-04`.**", "OI-N-01") && defines("- [ ] **`OI-N-01` to 5 sites**", "OI-N-01"),
    "a label that cites other IDs later in its text, even a range of them, is not a group, and nor is one that goes on in words: each defines its first ID only");
  check(defines("- [ ] **`OI-N-01`, `-02` follow-ups (raised 2026-12-01)**", "OI-N-01", "OI-N-02") && defines("- [ ] **`OI-N-04`…`-04`: a slip**", "OI-N-04"),
    "a word after a group label's IDs is not part of their keys either, and a label that names one ID twice defines it once");

  const clean = run(page);
  check(clean.duplicates.length === 0 && clean.items === 5, "the page passes: five items, a part PARTS lists beside its item, and citations not counted");
  const twice = run(page.replace("- [x] **`OI-UI-KMP-11`** two\n", "- [x] **`OI-UI-KMP-11`** two\n- [ ] **`OI-A-01` (raised 2026-12-03) — another one.**\n"));
  check(twice.duplicates.length === 1 && /^OI-A-01: 2 items carry this ID \(lines 14, 16 of docs\/status\/pending-decisions\.md\)\. Give all but one a new number/.test(twice.duplicates[0]),
    "two items with one ID on the page fail, naming the ID and both lines");
  check(run(page.replace("| **`OI-B-01`** row | act |", "| **`OI-A-01`** row | act |")).duplicates.some((d) => d.startsWith("OI-A-01: 2 items")),
    "a table row and a checklist item with one ID fail");
  check(run(page.replace("## 13.4", "```\n- [ ] **`OI-A-01`** an example\n```\n\n## 13.4")).duplicates.length === 0, "an item inside fenced code is not read");
  // #1340 and #1342: each raised a different OI-SVC-10, both merged, and neither fragment had been assigned.
  const last = "- [ ] **`OI-UI-KMP-11` M12 space (raised 2026-12-02) — a sub-item.**";
  const two = run(page, [["claude-a.md", ins(last, ["- [ ] **`OI-A-10` (raised 2026-12-09) — from one PR.**"])], ["claude-b.md", ins("- [x] **`OI-UI-KMP-11`** two", ["- [ ] **`OI-A-10` (raised 2026-12-10) — from another.**"])]]);
  check(two.duplicates.length === 1 && /^OI-A-10: 2 items carry this ID \(lines \d+, \d+ of docs\/status\/pending-decisions\.md once every pending fragment is applied; added by docs\/revisions\/pending\/claude-a\.md, docs\/revisions\/pending\/claude-b\.md\)/.test(two.duplicates[0]),
    "two pending fragments that each raise one ID fail before either is assigned, naming both fragments (the OI-SVC-10 pair)");
  check(run(page, [["claude-a.md", ins(last, ["- [ ] **`OI-A-10` (raised 2026-12-09) — from one PR.**"])], ["claude-b.md", ins("- [x] **`OI-UI-KMP-11`** two", ["- [ ] **`OI-A-11` (raised 2026-12-10) — from another.**"])]]).duplicates.length === 0,
    "with the second renumbered, both pass");
  check(run(page, [["claude-a.md", was("- [x] **`OI-UI-KMP-11`** two", "- [x] **`OI-A-01`** two, mislabelled")], ["claude-b.md", was("- [x] **`OI-A-01`** two, mislabelled", "- [x] **`OI-UI-KMP-11`** two")]]).duplicates.length === 0,
    "a duplicate one fragment makes and a later one removes is not reported: the page is read once all are applied");
  const doubled = page.replace(last, `${last}\n- [ ] **\`OI-A-01\` (raised 2026-12-01) — one.** Cites \`OI-B-01\`.`);
  check(run(doubled, [["claude-fix.md", `## OPEN e\nwas: ${lineHash(`${last}\n- [ ] **\`OI-A-01\` (raised 2026-12-01) — one.** Cites \`OI-B-01\`.`)} 2\ntext: ${last}\n`]]).duplicates.length === 0,
    "a page already doubled on main passes once a pending fragment deletes the second copy (#1363)");
  const broken = run(page, [["claude-stale.md", was("- [ ] **`OI-Z-99`** gone", "- [ ] **`OI-A-01`** again")]]);
  check(broken.duplicates.length === 0 && broken.skipped.length === 1 && /claude-stale\.md: its edits do not apply/.test(broken.skipped[0]),
    "a fragment whose edits do not apply is skipped and reported, not applied (rule N of check-revision-fragments fails it)");
  // The base page's item is line 15 and its part line 16, so a line added after the part is 17.
  check(run(page.replace(last, `${last}\n${last}`)).duplicates.some((d) => d.startsWith("OI-UI-KMP-11 M12 space: 2 items carry this ID (lines 16, 17 ") && !d.includes("PARTS")),
    "a second copy of a part PARTS lists fails, and is not told to list it");
  const unlisted = run(page.replace(last, `${last}\n- [ ] **\`OI-UI-KMP-11\` M13 cost (raised 2026-12-11) — a part PARTS does not list.**`));
  check(unlisted.duplicates.length === 1 && unlisted.duplicates[0].startsWith("OI-UI-KMP-11: 2 items carry this ID (lines 15, 17 of docs/status/pending-decisions.md). Give all but one a new number") &&
    unlisted.duplicates[0].endsWith(" If one is a part of the other kept on a line of its own, list it in PARTS in scripts/check-open-item-ids.ts, with the reason."),
    "a part PARTS does not list carries its item's ID a second time: it fails, and the message says how to list it");

  // Group labels on a page: faultmsg is line 5, upg 9, pres 10, and the next line added is 13.
  const n02 = "- [ ] **`OI-N-02`** two";
  const groups = ["# Open items", "", "| Issue | Action |", "|---|---|", faultmsg, "", "## 13.4", "", upg, pres,
    "- [ ] **`OI-N-01` (raised 2026-12-01) — split from `OI-N-02` to `OI-N-04`.**", n02, ""].join("\n");
  const grouped = run(groups);
  check(grouped.duplicates.length === 0 && grouped.items === 17,
    "a page with the three group labels passes, with every ID they name a key (3 + 7 + 5), and an item cited in a later label's range is not a duplicate");
  const probe = run(`${groups}- [ ] **\`OI-PRES-03\`** probe item (raised 2026-12-10)\n`);
  check(probe.duplicates.length === 1 && /^OI-PRES-03: 2 items carry this ID \(lines 10, 13 of docs\/status\/pending-decisions\.md\)\. Give all but one a new number/.test(probe.duplicates[0]),
    "an ID inside a group label's range, raised again on its own line, fails, naming the group's line and the new one");
  check(run(`${groups}- [ ] **\`OI-UPG-03\`** raised again (raised 2026-12-10)\n`).duplicates.length === 0, "an ID a group label skips is free");
  const raised = run(groups, [["claude-c.md", ins(n02, ["- [ ] **`OI-FAULTMSG-03` (raised 2026-12-10) — a new item.**"])]]);
  check(raised.duplicates.length === 1 && /^OI-FAULTMSG-03: 2 items carry this ID \(lines 5, 13 of docs\/status\/pending-decisions\.md once every pending fragment is applied; added by docs\/revisions\/pending\/claude-c\.md\)/.test(raised.duplicates[0]),
    "a pending fragment that raises an ID a group label's range covers fails, naming the fragment");

  // Status-word labels on a page: closed is line 5, scoping 6, and the next line added is 7.
  const words = ["# Open items", "", "## 13.4", "", closed, scoping, ""].join("\n");
  const worded = run(words);
  check(worded.duplicates.length === 0 && worded.items === 2, "a page with the status-word labels passes, each keyed by its ID");
  const reused = run(`${words}- [ ] **\`OI-CHARGE-01\` (raised 2026-12-10) — probe reusing a closed ID.**\n`);
  check(reused.duplicates.length === 1 && /^OI-CHARGE-01: 2 items carry this ID \(lines 5, 7 of docs\/status\/pending-decisions\.md\)\. Give all but one a new number/.test(reused.duplicates[0]),
    "a new item that reuses the ID of a closed item labelled `OI-CHARGE-01 CLOSED: …` fails, naming both lines (the probe of 2026-12-10)");
  const rescoped = run(words, [["claude-d.md", ins(scoping, ["- [ ] **`OI-HEXTILE-09` (raised 2026-12-11) — a new item.**"])]]);
  check(rescoped.duplicates.length === 1 && /^OI-HEXTILE-09: 2 items carry this ID \(lines 6, 7 of docs\/status\/pending-decisions\.md once every pending fragment is applied; added by docs\/revisions\/pending\/claude-d\.md\)/.test(rescoped.duplicates[0]),
    "a pending fragment that raises the ID of `` `OI-HEXTILE-09` scoping `` fails, naming the fragment");

  // Open pull requests. `queued` are fragments on main, `ours` this branch's (committed after a base tag), and `pulls`
  // the other open pull requests with the fragments each adds.
  const runPulls = (p: string, queued: [string, string][], ours: [string, string][], pulls: OpenPull[]): PullReport => {
    const r = mkdtempSync(join(tmpdir(), "oi-ids-prs-"));
    try {
      const w = (f: string, t: string): void => { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w(OPEN_FILE, p);
      c("base");
      for (const [name, body] of queued) { w(`docs/revisions/pending/${name}`, body); c(name); }
      git(r, "tag", "base");
      for (const [name, body] of ours) { w(`docs/revisions/pending/${name}`, body); c(name); }
      const own = ownFragments(r, "base");
      return openPullCollisions(r, own, pulls);
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const frag = (name: string, body: string): FragmentText => ({ path: `docs/revisions/pending/${name}`, text: body });
  const pull = (number: number, ...fragments: FragmentText[]): OpenPull => ({ number, title: `PR ${number}`, fragments });
  const a10 = ins(last, ["- [ ] **`OI-A-10` (raised 2026-12-09) — from this branch.**"]);
  const a10there = ins("- [x] **`OI-UI-KMP-11`** two", ["- [ ] **`OI-A-10` (raised 2026-12-10) — from another open PR.**"]);

  const clash = runPulls(page, [], [["claude-mine.md", a10]], [pull(7, frag("claude-theirs.md", a10there))]);
  check(clash.ours === 1 && clash.raised === 1 && clash.collisions.length === 1 &&
    /^OI-A-10: raised by this pull request \(docs\/revisions\/pending\/claude-mine\.md\) and by open pull request #7 "PR 7" \(docs\/revisions\/pending\/claude-theirs\.md\)\. Two open pull requests may not raise one ID/.test(clash.collisions[0]),
    "an ID this branch raises that another open pull request raises too fails, naming the pull request and both fragments (the OI-FWHUB-53 pair, before either merged)");
  check(runPulls(page, [], [["claude-mine.md", a10]], [pull(7, frag("claude-theirs.md", ins(last, ["- [ ] **`OI-A-11` (raised 2026-12-10) — another.**"])))]).collisions.length === 0,
    "an open pull request that raises another number passes");
  // #1484 and #1481 both renumbered #1478's item to OI-FWHUB-54 with one `was:` hunk.
  const renumber = was("- [ ] **`OI-A-01` (raised 2026-12-01) — one.** Cites `OI-B-01`.", "- [ ] **`OI-A-12` (renumbered from `OI-A-01`) — one.**");
  const both = runPulls(page, [], [["claude-mine.md", renumber]], [pull(8, frag("claude-theirs.md", renumber))]);
  check(both.collisions.length === 1 && both.collisions[0].startsWith("OI-A-12: raised by this pull request"),
    "a renumbering raises its new ID: two pull requests that renumber to one ID fail (#1484 and #1481 with OI-FWHUB-54)");
  check(runPulls(page, [], [["claude-mine.md", a10]], [pull(9, frag("claude-mine.md", a10))]).collisions.length === 0,
    "a fragment another pull request carries byte for byte as this tree has it is the same fragment (a stacked branch), not a second raise");
  check(runPulls(page, [["claude-queued.md", a10there]], [["claude-mine.md", ins(last, ["- [ ] **`OI-A-13` (raised 2026-12-11) — mine.**"])]], [pull(10, frag("claude-queued.md", a10there))]).collisions.length === 0,
    "a fragment already queued on main that an open pull request still carries is not counted again");
  const others = runPulls(page, [], [["claude-mine.md", ins(last, ["- [ ] **`OI-A-13` (raised 2026-12-11) — mine.**"])]],
    [pull(11, frag("claude-x.md", a10there)), pull(12, frag("claude-y.md", ins(last, ["- [ ] **`OI-A-10` (raised 2026-12-12) — a third.**"])))]);
  check(others.collisions.length === 0 && others.compared === 2, "two other pull requests that collide with each other, not with this one, are not this branch's failure");
  check(runPulls(page, [], [["claude-mine.md", a10]], [pull(13, frag("claude-old.md", ins(last, ["- [ ] **`OI-A-01` (raised 2026-12-12) — reused.**"])))]).collisions.length === 0,
    "another pull request that reuses an ID already on the page is its own run's failure, not this branch's");
  const stale = runPulls(page, [], [["claude-mine.md", a10]], [pull(14, frag("claude-stale.md", was("- [ ] **`OI-Z-99`** gone", "- [ ] **`OI-A-10`** again")))]);
  check(stale.collisions.length === 0 && stale.notes.length === 1 && /^#14 docs\/revisions\/pending\/claude-stale\.md: its edits do not apply/.test(stale.notes[0]),
    "another pull request's fragment that does not apply to this page is noted, not compared");
  check(runPulls(page, [], [["claude-mine.md", ins(last, ["- [ ] **`OI-PRES-03` (raised 2026-12-12) — a probe.**"])]],
    [pull(15, frag("claude-group.md", ins("- [x] **`OI-UI-KMP-11`** two", ["- [ ] **`OI-PRES-01` to `OI-PRES-05` (raised 2026-12-12) — a group.**"])))]).collisions.some((d) => d.startsWith("OI-PRES-03: raised by this pull request")),
    "an ID inside another pull request's group label collides with the same ID raised here");
  check(runPulls(page, [], [], [pull(16, frag("claude-theirs.md", a10there))]).collisions.length === 0, "a branch that raises nothing collides with nothing");


  // The base (#1511): a local merge of main into the branch is compared with the merge base, never with its own HEAD^1.
  {
    const r = mkdtempSync(join(tmpdir(), "oi-ids-base-"));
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
  if (process.argv.includes("--self-test")) selfTest();
  else {
    const root = process.cwd();
    const argv = process.argv.slice(2);
    const flag = (name: string): string | null => { const i = argv.indexOf(name); return i >= 0 && i + 1 < argv.length ? argv[i + 1] : null; };
    const r = evaluate(root);
    console.log(`scanned: ${r.items} item key(s) on ${OPEN_FILE}, with ${r.fragments} pending fragment(s) applied`);
    for (const s of r.skipped) console.log(`note: skipped ${s}`);
    for (const d of r.duplicates) console.error(`::error::${d}`);
    let failed = r.duplicates.length;
    if (argv.includes("--open-prs")) {
      const tryGit = (...a: string[]): string | null => { try { return git(root, ...a).trim() || null; } catch { return null; } };
      const repo = flag("--repo") ?? process.env.GITHUB_REPOSITORY ??
        /github\.com[:/]([^/]+\/[^/.]+?)(?:\.git)?$/.exec(tryGit("remote", "get-url", "origin") ?? "")?.[1] ?? null;
      const base = chooseBase(root, flag("--base"), process.env);
      let self: number | null = flag("--pr") !== null ? Number(flag("--pr")) : null;
      if (self === null && process.env.GITHUB_EVENT_PATH && existsSync(process.env.GITHUB_EVENT_PATH)) {
        self = (JSON.parse(readFileSync(process.env.GITHUB_EVENT_PATH, "utf8")) as { pull_request?: { number?: number } }).pull_request?.number ?? null;
      }
      const branch = process.env.GITHUB_HEAD_REF || tryGit("rev-parse", "--abbrev-ref", "HEAD");
      if (repo === null || base === null) {
        console.error(`::error::--open-prs: no ${repo === null ? "repository (give --repo owner/name)" : "base to find this branch's own fragments (give --base REF)"}. Nothing was compared.`);
        process.exit(2);
      }
      let pulls: OpenPull[];
      try { pulls = fetchOpenPulls(repo, self, branch); } catch (e) {
        console.error(`::error::--open-prs: ${(e as Error).message}. The open pull requests were not read, so nothing was compared.`);
        process.exit(2);
      }
      const p = openPullCollisions(root, ownFragments(root, base), pulls);
      console.log(`open pull requests: ${p.raised} item key(s) raised by this branch's ${p.ours} fragment(s) (against ${base}), compared with ${p.compared} fragment(s) of ${p.pulls} other open pull request(s) of ${repo}`);
      for (const n of p.notes) console.log(`note: not compared: ${n}`);
      for (const c of p.collisions) console.error(`::error::${c}`);
      failed += p.collisions.length;
    }
    if (failed > 0) { console.error(`\n${failed} ID(s) carried by more than one item, on the page or in open pull requests.`); process.exit(1); }
    console.log("PASS");
  }
}
