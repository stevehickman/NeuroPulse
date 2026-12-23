#!/usr/bin/env bun
/**
 * check-unjustified-register.ts — docs/status/unjustified-choices.md stays an index of what the
 * tree actually marks as unjustified (CLAUDE.md §19).
 *
 * The register lists every choice that has no derivation, no measurement or no checked source, with
 * a link to where it was decided. A list kept by reading goes stale in the direction that matters:
 * a new PROVISIONAL constant is added and nobody adds the row. This gate makes the commonest way of
 * adding an unjustified choice, marking it in the source, fail until the register names it.
 *
 * ── What this checks ─────────────────────────────────────────────────────────
 *
 *   R1  Every register row has seven cells, a unique UC-nnn ID, and one of the six classes.
 *   R2  Every firmware source or header, every hardware/*.json, and every app, common, protocol, simulator
 *       or CI file that carries an unjustified-value marker is named in the register by path. Markers:
 *       PROVISIONAL, PLACEHOLDER, UNCALIBRATED, UNVALIDATED, "NOT DERIVED" (upper case, as the source
 *       writes them), and a JSON "status": "provisional" or "placeholder". In app/, common/, protocols/,
 *       simulator/ and ci/ only a COMMENT line counts, because UI strings and locale keys such as
 *       "CLINICIAN_GRANT_NAME_PLACEHOLDER" are not choices. Tests and vendor/ are not scanned.
 *   R3  Every docs/, firmware/, hardware/ and scripts/ path the register names exists.
 *   R4  Every OI-… ID the register cites appears in at least one other file under docs/. A register
 *       that cites an item nothing else records has invented its trail.
 *   R5  A UC ID in the "Justified or retired" table is not also an active row.
 *
 * It cannot see an unjustified choice that is not marked in source or in an OI row. That is the
 * rule's job (CLAUDE.md §19), not the gate's. R2 is deliberately file-level, because line numbers
 * drift and a gate that breaks on every edit is a gate that gets deleted.
 *
 * ── Open pull requests (--open-prs, run on every pull request) ───────────────
 *
 *   R6  No other open pull request adds a UC-nnn ID that this branch adds.
 *
 * R1 sees only this branch's tree, so two pull requests in flight can each take the next free number:
 * on 2026-12-20 open #1495 and #1499 both added UC-418, and whichever merges second leaves two rows
 * with one ID. The register is edited directly, not through revision fragments, so the IDs this
 * branch adds are those its register has and the base's does not (the base is HEAD^1 on CI's
 * merge checkout, else the merge base with origin/main, or --base). The IDs another open
 * pull request adds are read from its change to the register through GitHub's REST API (`gh api`):
 * the IDs on the rows its patch adds less those on the rows it removes (so a row moved to the
 * "Justified or retired" table, or reworded, adds nothing), or, when GitHub gives no patch, the IDs in
 * the register at the pull request's head. Either way an ID already in the base's register is not
 * counted. Not reported: two other pull requests that add one ID between them (their own runs report
 * it), and an ID already on main (R1 fails the branch that duplicates it). Draft pull requests count:
 * an ID a draft adds is taken. The check fails on both pull requests alike and does not choose which
 * keeps the number. If GitHub cannot be read the run fails (exit 2) rather than pass unread. A branch
 * that adds no ID has nothing to compare and reads nothing.
 *
 * Usage:
 *     bun scripts/check-unjustified-register.ts              R1–R5
 *     bun scripts/check-unjustified-register.ts --open-prs   R1–R6; [--repo owner/name] [--pr N] [--base REF]
 *                                                            (defaults: GITHUB_REPOSITORY or the origin
 *                                                            remote; the event's pull request, else the open
 *                                                            pull request whose branch is checked out)
 *     bun scripts/check-unjustified-register.ts --self-test
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-unjustified-register.ts --self-test
 * CI-Scans: every UC row of docs/status/unjustified-choices.md, against the PROVISIONAL / PLACEHOLDER markers in firmware/, hardware/*.json and comment lines in app/, common/, protocols/, simulator/ and ci/, and the OI IDs and paths it cites under docs/
 * CI-Scan-Paths: docs/** firmware/** hardware/** app/** common/** protocols/** simulator/** ci/**
 */
import { existsSync, mkdtempSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync, mkdirSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join, relative } from "node:path";

const ROOT = join(import.meta.dir, "..");
const REGISTER = "docs/status/unjustified-choices.md";
const CLASSES = new Set([
  "NO-DERIVATION", "UNMEASURED", "ASSUMED", "PLACEHOLDER", "UNVERIFIED-SOURCE", "ATTRIBUTION",
]);
const COLUMNS = 7;
/** The trees whose comment lines are scanned. `common/` joined at the move of :core out of app/android (#688): the files that moved
 * carried five markers, and the gate stopped seeing them because it did not list the directory they moved to. */
export const WIDE_DIRS = ["app", "common", "protocols", "simulator", "ci"];
/** The source extensions whose comment lines are scanned. */
export const WIDE_EXT = /\.(kt|kts|swift|ts|tsx|cs|npps|sql|js|py|rs)$/;
const SOURCE_MARKER = /PROVISIONAL|PLACEHOLDER|UNCALIBRATED|UNVALIDATED|NOT DERIVED/;
const COMMENT_MARKER = /^\s*(\/\/|\*|\/\*|#|--|\/\/\/).*(PROVISIONAL|UNVALIDATED|UNCALIBRATED|NOT DERIVED|PLACEHOLDER)/m;
const JSON_MARKER = /"status"\s*:\s*"(provisional|placeholder)"/;
const OI_ID = /OI-[A-Z0-9]+(?:-[A-Z0-9]+)*-\d+[a-z]?/g;
const PATH_REF = /\b((?:docs|firmware|hardware|scripts)\/[A-Za-z0-9_./-]*[A-Za-z0-9_])/g;

export interface Row { id: string; cells: string[]; line: number; section: "active" | "justified" }

export function parseRegister(text: string): Row[] {
  const rows: Row[] = [];
  let section: Row["section"] = "active";
  text.split("\n").forEach((l, i) => {
    if (/^##\s+Justified or retired/.test(l)) section = "justified";
    const m = /^\|\s*(UC-\d{3})\s*\|/.exec(l);
    if (!m) return;
    // Split on pipes that are not inside backticks. The register writes none inside cells.
    const cells = l.replace(/^\|/, "").replace(/\|\s*$/, "").split("|").map((c) => c.trim());
    rows.push({ id: m[1], cells, line: i + 1, section });
  });
  return rows;
}

export function checkRows(rows: Row[]): string[] {
  const errs: string[] = [];
  const seen = new Set<string>();
  for (const r of rows) {
    if (r.section === "active") {
      if (r.cells.length !== COLUMNS) errs.push(`R1 ${REGISTER}:${r.line} ${r.id} has ${r.cells.length} cells, expected ${COLUMNS}`);
      const cls = (r.cells[3] ?? "").replace(/`/g, "");
      if (!CLASSES.has(cls)) errs.push(`R1 ${REGISTER}:${r.line} ${r.id} class "${cls}" is not one of ${[...CLASSES].join(", ")}`);
    }
    if (seen.has(r.id + r.section)) errs.push(`R1 ${REGISTER}:${r.line} ${r.id} appears twice`);
    seen.add(r.id + r.section);
  }
  const active = new Set(rows.filter((r) => r.section === "active").map((r) => r.id));
  for (const r of rows) if (r.section === "justified" && active.has(r.id)) errs.push(`R5 ${REGISTER}:${r.line} ${r.id} is justified and still active`);
  return errs;
}

/** Escapes every regex metacharacter, backslash included, so an ID is matched literally. */
function escapeRegExp(text: string): string {
  return text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

function walk(dir: string, out: string[], skip: (p: string) => boolean): void {
  for (const name of readdirSync(dir)) {
    const p = join(dir, name);
    const rel = relative(ROOT, p);
    if (skip(rel)) continue;
    const st = statSync(p);
    if (st.isDirectory()) walk(p, out, skip);
    else out.push(rel);
  }
}

function markedFiles(): string[] {
  const files: string[] = [];
  const skip = (rel: string) => /(^|\/)(tests|vendor|node_modules|build)(\/|$)/.test(rel);
  walk(join(ROOT, "firmware"), files, (r) => skip(r)); // paths are relative to ROOT
  const hw: string[] = [];
  walk(join(ROOT, "hardware"), hw, skip);
  const hits: string[] = [];
  for (const f of files) {
    if (!/\.(c|h)$/.test(f)) continue;
    if (SOURCE_MARKER.test(readFileSync(join(ROOT, f), "utf8"))) hits.push(f);
  }
  for (const f of hw) {
    if (!/\.json$/.test(f)) continue;
    const t = readFileSync(join(ROOT, f), "utf8");
    if (JSON_MARKER.test(t) || /PROVISIONAL|PLACEHOLDER/.test(t)) hits.push(f);
  }
  // Second population: comment lines in app, protocol, simulator and CI sources.
  const wider: string[] = [];
  const skipWide = (rel: string) => /(^|\/)(node_modules|build|target|Pods|\.gradle)(\/|$)/.test(rel);
  for (const d of WIDE_DIRS) {
    if (existsSync(join(ROOT, d))) walk(join(ROOT, d), wider, skipWide);
  }
  for (const f of wider) {
    if (!WIDE_EXT.test(f)) continue;
    if (/(Tests?\/|\/test\/|\.test\.|Tests\.|_test|selftest)/.test(f)) continue;
    if (COMMENT_MARKER.test(readFileSync(join(ROOT, f), "utf8"))) hits.push(f);
  }
  return hits.sort();
}

function docsCorpus(): string {
  const files: string[] = [];
  walk(join(ROOT, "docs"), files, (r) => r === REGISTER || /(^|\/)superseded(\/|$)/.test(r));
  return files.filter((f) => /\.(md|csv|tsv)$/.test(f)).map((f) => readFileSync(join(ROOT, f), "utf8")).join("\n");
}

// ── Open pull requests (R6) ──────────────────────────────────────────────────

const PATCH_ROW = /^([+-])\|\s*(UC-\d{3})\s*\|/;

/** Every UC ID with a row in the register text, in either table. */
export function registerIds(text: string): Set<string> {
  return new Set(parseRegister(text).map((r) => r.id));
}

/**
 * The UC IDs a unified-diff patch of the register adds: those on the rows it adds, less those on the rows it removes
 * (a row moved to the "Justified or retired" table, or reworded in place, is removed and added with one ID).
 */
export function patchAddedIds(patch: string): Set<string> {
  const plus = new Set<string>(), minus = new Set<string>();
  for (const l of patch.split("\n")) {
    const m = PATCH_ROW.exec(l);
    if (m) (m[1] === "+" ? plus : minus).add(m[2]);
  }
  return new Set([...plus].filter((id) => !minus.has(id)));
}

/** An open pull request and its change to the register: GitHub's patch, else the register at its head. */
export interface OpenPull { number: number; title: string; patch: string | null; text: string | null }
export interface PullReport { collisions: string[]; ours: string[]; pulls: number; touching: number }

/** The IDs `pr` adds that `onBase` does not have. */
export function pullAddedIds(pr: OpenPull, onBase: Set<string>): Set<string> {
  const ids = pr.patch !== null ? patchAddedIds(pr.patch) : pr.text !== null ? registerIds(pr.text) : new Set<string>();
  return new Set([...ids].filter((id) => !onBase.has(id)));
}

/**
 * Every ID this branch adds (`ours`) that another open pull request adds too. `onBase` is the base's register: an ID
 * already there is not counted for anyone (R1 fails a branch that duplicates it).
 */
export function openPullCollisions(ours: Set<string>, onBase: Set<string>, pulls: OpenPull[]): PullReport {
  const report: PullReport = { collisions: [], ours: [...ours].sort(), pulls: pulls.length, touching: 0 };
  for (const pr of pulls) {
    const theirs = pullAddedIds(pr, onBase);
    if (pr.patch !== null || pr.text !== null) report.touching++;
    for (const id of [...theirs].sort()) {
      if (!ours.has(id)) continue;
      report.collisions.push(`R6 ${id} is added to ${REGISTER} by this pull request and by open pull request #${pr.number} "${pr.title}". ` +
        "Two open pull requests may not add one ID: whichever merges second leaves two rows with it on main. Give one row the next " +
        "number free on main and in every open pull request (an ID is never reused or renumbered once it is on main, CLAUDE.md §19).");
    }
  }
  return report;
}

function git(root: string, ...args: string[]): string {
  const r = Bun.spawnSync(["git", "-C", root, ...args], { stdout: "pipe", stderr: "pipe" });
  if (r.exitCode !== 0) throw new Error(`git ${args.join(" ")}: ${new TextDecoder().decode(r.stderr).trim()}`);
  return new TextDecoder().decode(r.stdout);
}

/** The register as `ref` has it ("" if it has none). */
export function registerAt(root: string, ref: string): string {
  try { return git(root, "show", `${ref}:${REGISTER}`); } catch { return ""; }
}

/** The IDs the branch adds: in its register and not in the base's. */
export function ownIds(root: string, base: string): { ours: Set<string>; onBase: Set<string> } {
  const onBase = registerIds(registerAt(root, base));
  const head = registerIds(readFileSync(join(root, REGISTER), "utf8"));
  return { ours: new Set([...head].filter((id) => !onBase.has(id))), onBase };
}

/** `gh api --paginate <path> --jq <jq>`, one result per line. Throws if gh fails. */
export type GhApi = (path: string, jq: string) => string[];
const ghApi: GhApi = (path, jq) => {
  const r = Bun.spawnSync(["gh", "api", "--paginate", path, "--jq", jq], { stdout: "pipe", stderr: "pipe" });
  if (r.exitCode !== 0) throw new Error(`'gh api ${path}' failed: ${new TextDecoder().decode(r.stderr).trim().split("\n").pop()}`);
  return new TextDecoder().decode(r.stdout).split("\n").filter((l) => l.trim() !== "");
};

/** Every open pull request of `repo` but `self` (with no number known, but the one whose branch is `branch`). */
export function fetchOpenPulls(gh: GhApi, repo: string, self: number | null, branch: string | null): OpenPull[] {
  const list = gh(`repos/${repo}/pulls?state=open&per_page=100`, ".[] | {number, title, sha: .head.sha, ref: .head.ref} | tojson")
    .map((l) => JSON.parse(l) as { number: number; title: string; sha: string; ref: string });
  const out: OpenPull[] = [];
  for (const pr of list) {
    if (self !== null ? pr.number === self : pr.ref === branch) continue;
    const files = gh(`repos/${repo}/pulls/${pr.number}/files?per_page=100`,
      `.[] | select(.filename == "${REGISTER}") | {status, patch: (.patch // null)} | tojson`)
      .map((l) => JSON.parse(l) as { status: string; patch: string | null });
    if (files.length === 0 || files[0].status === "removed") { out.push({ number: pr.number, title: pr.title, patch: null, text: null }); continue; }
    if (files[0].patch !== null) { out.push({ number: pr.number, title: pr.title, patch: files[0].patch, text: null }); continue; }
    // No patch (GitHub leaves it out of a large diff): read the register at the pull request's head. The API wraps
    // base64 at 60 columns, so the lines are joined; a file over 1 MB comes back with no content, which is a failure.
    const b64 = gh(`repos/${repo}/contents/${REGISTER}?ref=${pr.sha}`, ".content").join("");
    if (b64 === "") throw new Error(`#${pr.number}'s ${REGISTER} came back with no content`);
    out.push({ number: pr.number, title: pr.title, patch: null, text: Buffer.from(b64, "base64").toString("utf8") });
  }
  return out;
}

export interface OpenPrsOptions { repo: string | null; base: string | null; self: number | null; branch: string | null }

/** The options as CI or a developer's checkout gives them (flags first, then the environment, then git). */
export function openPrsOptions(root: string, argv: string[], env: Record<string, string | undefined>): OpenPrsOptions {
  const flag = (name: string): string | null => { const i = argv.indexOf(name); return i >= 0 && i + 1 < argv.length ? argv[i + 1] : null; };
  const tryGit = (...a: string[]): string | null => { try { return git(root, ...a).trim() || null; } catch { return null; } };
  const repo = flag("--repo") ?? env.GITHUB_REPOSITORY ??
    /github\.com[:/]([^/]+\/[^/.]+?)(?:\.git)?$/.exec(tryGit("remote", "get-url", "origin") ?? "")?.[1] ?? null;
  // CI's merge checkout (HEAD^2 exists on pull_request and merge_group) is compared with HEAD^1, main as the run sees
  // it. Anywhere else a merge commit is the branch merging main, whose HEAD^1 is the branch itself, so the merge base
  // with origin/main is (check-open-item-ids, check-id-collisions and check-wavelength-register use the same rule).
  const prMerge = env.GITHUB_ACTIONS === "true" && tryGit("rev-parse", "-q", "--verify", "HEAD^2") !== null;
  const base = flag("--base") ?? (prMerge ? "HEAD^1" : tryGit("merge-base", "HEAD", "origin/main"));
  let self: number | null = flag("--pr") !== null ? Number(flag("--pr")) : null;
  if (self === null && env.GITHUB_EVENT_PATH && existsSync(env.GITHUB_EVENT_PATH)) {
    self = (JSON.parse(readFileSync(env.GITHUB_EVENT_PATH, "utf8")) as { pull_request?: { number?: number } }).pull_request?.number ?? null;
  }
  const branch = env.GITHUB_HEAD_REF || tryGit("rev-parse", "--abbrev-ref", "HEAD");
  return { repo, base, self, branch };
}

/** R6: 0 pass, 1 a collision, 2 nothing could be compared (no repository or base, or GitHub not read). */
export function runOpenPrs(root: string, o: OpenPrsOptions, gh: GhApi, log: (s: string) => void, err: (s: string) => void): number {
  if (o.base === null) { err(`::error::--open-prs: no base to find the IDs this branch adds (give --base REF). Nothing was compared.`); return 2; }
  if (o.repo === null) { err(`::error::--open-prs: no repository (give --repo owner/name). Nothing was compared.`); return 2; }
  const { ours, onBase } = ownIds(root, o.base);
  if (ours.size === 0) { log(`open pull requests: this branch adds no UC ID against ${o.base}, so there is nothing to compare: PASS`); return 0; }
  let pulls: OpenPull[];
  try { pulls = fetchOpenPulls(gh, o.repo, o.self, o.branch); } catch (e) {
    err(`::error::--open-prs: ${(e as Error).message}. The open pull requests were not read, so nothing was compared.`);
    return 2;
  }
  const p = openPullCollisions(ours, onBase, pulls);
  log(`open pull requests: this branch adds ${p.ours.join(", ")} (against ${o.base}); ${p.touching} of ${p.pulls} other open pull request(s) of ${o.repo} change the register`);
  for (const c of p.collisions) err(`::error::${c}`);
  if (p.collisions.length > 0) { err(`\n${p.collisions.length} UC ID(s) added here and in another open pull request.`); return 1; }
  log("no other open pull request adds an ID this branch adds: PASS");
  return 0;
}

function main(): number {
  const text = readFileSync(join(ROOT, REGISTER), "utf8");
  const rows = parseRegister(text);
  const errs = checkRows(rows);
  if (rows.length === 0) errs.push(`R1 ${REGISTER} has no UC rows`);

  for (const f of markedFiles()) {
    if (!text.includes(f)) errs.push(`R2 ${f} marks a value PROVISIONAL / PLACEHOLDER / UNCALIBRATED / UNVALIDATED / NOT DERIVED and ${REGISTER} does not name it. Add a row (CLAUDE.md §19)`);
  }

  const bodyLines = text.split("\n");
  const paths = new Set<string>();
  for (const l of bodyLines) for (const m of l.matchAll(PATH_REF)) paths.add(m[1]);
  for (const p of paths) {
    if (!existsSync(join(ROOT, p))) errs.push(`R3 ${REGISTER} names ${p}, which does not exist`);
  }

  const corpus = docsCorpus();
  const ids = new Set<string>();
  for (const l of bodyLines) for (const m of l.matchAll(OI_ID)) ids.add(m[0]);
  for (const id of [...ids].sort()) {
    const re = new RegExp(`${RegExp.escape(id)}(?![A-Za-z0-9])`);
    if (!re.test(corpus)) errs.push(`R4 ${id} is cited in ${REGISTER} and recorded nowhere else under docs/`);
  }

  if (errs.length) {
    console.error(errs.join("\n"));
    console.error(`\n${errs.length} problem(s). ${REGISTER} must index every marked unjustified choice (CLAUDE.md §19).`);
    return 1;
  }
  console.log(`scanned: ${rows.length} register rows, ${ids.size} OI IDs, ${paths.size} paths`);
  console.log("every marked unjustified choice is indexed, and every cited ID and path exists: PASS");
  return 0;
}

function selfTest(): number {
  let bad = 0;
  const t = (name: string, cond: boolean) => { if (!cond) { console.error(`FAIL ${name}`); bad++; } };
  const good = "| UC-001 | a | b | `NO-DERIVATION` | c | d | e |";
  t("good row passes", checkRows(parseRegister(good)).length === 0);
  t("six cells fail R1", checkRows(parseRegister("| UC-001 | a | b | `NO-DERIVATION` | c | d |")).some((e) => e.startsWith("R1")));
  t("unknown class fails R1", checkRows(parseRegister("| UC-001 | a | b | `GUESS` | c | d | e |")).some((e) => e.startsWith("R1")));
  t("duplicate id fails R1", checkRows(parseRegister(good + "\n" + good)).some((e) => e.includes("twice")));
  const both = good + "\n## Justified or retired\n| UC-001 | a | d | o | j |";
  t("justified and active fails R5", checkRows(parseRegister(both)).some((e) => e.startsWith("R5")));
  t("justified-only passes", checkRows(parseRegister("## Justified or retired\n| UC-002 | a | d | o | j |")).length === 0);
  t("source marker matches", SOURCE_MARKER.test("/* PROVISIONAL */") && !SOURCE_MARKER.test("NP_HUB_ERR_TIER_UNVERIFIED"));
  t("comment marker matches code comments only", COMMENT_MARKER.test("    // UNVALIDATED PLACEHOLDER — x") && !COMMENT_MARKER.test('TextField("CLINICIAN_GRANT_NAME_PLACEHOLDER", text: $n)'));
  t("escapeRegExp neutralises backslashes and metacharacters", new RegExp(escapeRegExp("a\\b.c")).test("a\\b.c") && !new RegExp(escapeRegExp("a.c")).test("abc"));
  t("common/ and Rust sources are scanned", WIDE_DIRS.includes("common") && WIDE_EXT.test("common/npps-core/src/zones.rs") && WIDE_EXT.test("common/core/src/commonMain/kotlin/A.kt"));
  t("a Rust comment marker matches", COMMENT_MARKER.test("    // PROVISIONAL — x") && !COMMENT_MARKER.test("let x = PLACEHOLDER_LEN;"));
  t("json marker matches", JSON_MARKER.test('"status": "placeholder"') && !JSON_MARKER.test('"status": "external-limit"'));

  // R6: open pull requests. A row as the register writes one, and a patch hunk that adds or removes it.
  const row = (id: string, what = "x") => `| ${id} | ${what} | b | \`NO-DERIVATION\` | c | d | e |`;
  const done = (id: string) => `| ${id} | a | d | o | j |`;
  const patch = (...lines: string[]) => ["@@ -300,3 +300,4 @@", " | UC-417 | context |", ...lines].join("\n");
  const pr = (number: number, p: string | null, text: string | null = null): OpenPull => ({ number, title: `PR ${number}`, patch: p, text });
  const ids = (...a: string[]) => new Set(a);
  t("a patch's added rows are its IDs", [...patchAddedIds(patch(`+${row("UC-420")}`, `+${row("UC-421")}`))].join() === "UC-420,UC-421");
  t("a row a patch removes and adds again (moved to Justified or retired, or reworded) adds no ID",
    patchAddedIds(patch(`-${row("UC-100")}`, `+${done("UC-100")}`, `+${row("UC-101", "y")}`, `-${row("UC-101")}`)).size === 0);
  const onMain = ids("UC-417", "UC-418");
  const clash = openPullCollisions(ids("UC-419"), onMain, [pr(1496, patch(`+${row("UC-419")}`))]);
  t("an ID this branch adds that another open pull request adds fails R6, naming the pull request (#1495 and #1499 with UC-418)",
    clash.collisions.length === 1 && /^R6 UC-419 is added to docs\/status\/unjustified-choices\.md by this pull request and by open pull request #1496 "PR 1496"\. Two open pull requests may not add one ID/.test(clash.collisions[0]));
  t("another open pull request that adds a different ID passes", openPullCollisions(ids("UC-422"), onMain, [pr(1496, patch(`+${row("UC-419")}`))]).collisions.length === 0);
  const two = openPullCollisions(ids("UC-422"), onMain, [pr(11, patch(`+${row("UC-419")}`)), pr(12, patch(`+${row("UC-419")}`))]);
  t("two other pull requests that add one ID between them are not this branch's failure", two.collisions.length === 0 && two.touching === 2);
  t("an ID already on main that another pull request still adds is not counted (#1402's UC-349, #1495's UC-418 once #1499 merged)",
    openPullCollisions(ids("UC-419"), onMain, [pr(1495, patch(`+${row("UC-418")}`)), pr(1402, patch(`+${row("UC-419", "on main")}`))]).collisions.length === 1 &&
    openPullCollisions(ids("UC-419"), ids("UC-417", "UC-418", "UC-419"), [pr(1402, patch(`+${row("UC-419")}`))]).collisions.length === 0);
  t("another pull request that moves this branch's ID's row is not an add", openPullCollisions(ids("UC-419"), onMain, [pr(13, patch(`-${row("UC-419")}`, `+${done("UC-419")}`))]).collisions.length === 0);
  t("with no patch, the register at the pull request's head is read, less main's IDs",
    openPullCollisions(ids("UC-419"), onMain, [pr(14, null, [row("UC-417"), row("UC-418"), row("UC-419")].join("\n"))]).collisions.length === 1 &&
    openPullCollisions(ids("UC-419"), onMain, [pr(14, null, [row("UC-417"), row("UC-418")].join("\n"))]).collisions.length === 0);
  const none = openPullCollisions(ids("UC-419"), onMain, [pr(15, null)]);
  t("a pull request that does not change the register adds nothing", none.collisions.length === 0 && none.touching === 0 && none.pulls === 1);

  // The branch's own IDs come from git: the register at HEAD less the register at the base.
  const repo = mkdtempSync(join(tmpdir(), "uc-ids-prs-"));
  try {
    const w = (text: string): void => { mkdirSync(dirname(join(repo, REGISTER)), { recursive: true }); writeFileSync(join(repo, REGISTER), text); };
    const c = (m: string): void => { git(repo, "add", "-A"); git(repo, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
    git(repo, "init", "-q", "-b", "main");
    w([row("UC-417"), row("UC-418"), ""].join("\n")); c("base"); git(repo, "tag", "base");
    w([row("UC-418"), row("UC-419"), "## Justified or retired", done("UC-417"), ""].join("\n")); c("branch");
    const own = ownIds(repo, "base");
    t("the IDs a branch adds are those its register has and the base's does not (a row it moves adds nothing)",
      [...own.ours].join() === "UC-419" && [...own.onBase].sort().join() === "UC-417,UC-418");
    t("a ref with no register reads as an empty register", registerAt(repo, "no-such-ref") === "" && registerIds(registerAt(repo, "no-such-ref")).size === 0);

    // The GitHub layer, through an injected `gh api`: the list, this pull request left out, patch or contents.
    const list = [{ number: 1501, title: "mine", sha: "s1", ref: "claude/mine" }, { number: 1496, title: "theirs", sha: "s2", ref: "claude/theirs" },
      { number: 1497, title: "large", sha: "s3", ref: "claude/large" }, { number: 1498, title: "elsewhere", sha: "s4", ref: "claude/elsewhere" }];
    const b64 = Buffer.from([row("UC-418"), row("UC-419"), ""].join("\n")).toString("base64").replace(/.{60}/g, "$&\n").split("\n").filter(Boolean);
    const seen: string[] = [];
    const fake: GhApi = (path) => {
      seen.push(path);
      if (/\/pulls\?state=open/.test(path)) return list.map((x) => JSON.stringify(x));
      if (/pulls\/1501\/files/.test(path)) return [JSON.stringify({ status: "modified", patch: patch(`+${row("UC-419")}`) })];
      if (/pulls\/1496\/files/.test(path)) return [JSON.stringify({ status: "modified", patch: patch(`+${row("UC-419")}`) })];
      if (/pulls\/1497\/files/.test(path)) return [JSON.stringify({ status: "modified", patch: null })];
      if (/pulls\/1498\/files/.test(path)) return [];
      if (/contents\/.*\?ref=s3$/.test(path)) return b64;
      throw new Error(`unexpected ${path}`);
    };
    const byNumber = fetchOpenPulls(fake, "o/r", 1501, null);
    t("the open pull requests are read with this one left out by number, a patch where GitHub gives one and the head's register where it does not",
      byNumber.map((x) => x.number).join() === "1496,1497,1498" && byNumber[0].patch !== null && byNumber[1].patch === null &&
      registerIds(byNumber[1].text ?? "").has("UC-419") && byNumber[2].patch === null && byNumber[2].text === null &&
      seen.some((p) => p === `repos/o/r/contents/${REGISTER}?ref=s3`));
    t("with no pull request number, the one whose branch is checked out is left out", fetchOpenPulls(fake, "o/r", null, "claude/mine").every((x) => x.number !== 1501));
    t("a register that comes back with no content fails the read", (() => { try { fetchOpenPulls((p, j) => /contents/.test(p) ? [] : fake(p, j), "o/r", 1501, null); return false; } catch { return true; } })());

    // The base: a branch that merged main locally is compared with the merge base, not with its own HEAD^1 (which would
    // count every ID main gained as this branch's); CI's merge checkout is compared with HEAD^1.
    git(repo, "update-ref", "refs/remotes/origin/main", "base");
    git(repo, "checkout", "-q", "-b", "mainline", "base");
    w([row("UC-417"), row("UC-418"), row("UC-420"), ""].join("\n")); c("main gains UC-420");
    git(repo, "update-ref", "refs/remotes/origin/main", "mainline");
    git(repo, "checkout", "-q", "main");
    git(repo, "-c", "user.name=t", "-c", "user.email=t@t", "merge", "-q", "-X", "theirs", "--no-edit", "mainline");
    const mb = git(repo, "merge-base", "HEAD", "origin/main").trim();
    const local = openPrsOptions(repo, [], {});
    t("a local merge of main into the branch is compared with the merge base, so main's new ID is not the branch's",
      local.base === mb && ![...ownIds(repo, local.base ?? "").ours].includes("UC-420"));
    t("on CI, the merge checkout (pull_request or merge_group) is compared with HEAD^1", openPrsOptions(repo, [], { GITHUB_ACTIONS: "true" }).base === "HEAD^1");
    t("--base wins over both", openPrsOptions(repo, ["--base", "base"], { GITHUB_ACTIONS: "true" }).base === "base");
    git(repo, "reset", "-q", "--hard", "HEAD^1");

    const out: string[] = [];
    const run = (o: Partial<OpenPrsOptions>, gh: GhApi): number =>
      runOpenPrs(repo, { repo: "o/r", base: "base", self: 1501, branch: null, ...o }, gh, (x) => out.push(x), (x) => out.push(x));
    t("R6 exits 1 when another open pull request adds an ID this branch adds", run({}, fake) === 1 && out.some((l) => l.startsWith("::error::R6 UC-419")));
    const elsewhere: GhApi = (p, j) => /pulls\/149[67]\/files/.test(p) ? [JSON.stringify({ status: "modified", patch: patch(`+${row("UC-420")}`) })] : fake(p, j);
    t("R6 exits 0 when no other open pull request adds an ID this branch adds", run({}, elsewhere) === 0);
    t("R6 exits 2, not 0, when a pull request's register cannot be read", run({}, (p, j) => /contents/.test(p) ? [] : fake(p, j)) === 2);
    t("R6 exits 2, not 0, when GitHub cannot be read", run({}, () => { throw new Error("HTTP 401"); }) === 2 && out.some((l) => /not read, so nothing was compared/.test(l)));
    t("R6 exits 2 with no base or no repository", run({ base: null }, fake) === 2 && run({ repo: null }, fake) === 2);
    t("a branch that adds no ID reads nothing and passes", run({ base: "HEAD" }, () => { throw new Error("read"); }) === 0);
  } finally { rmSync(repo, { recursive: true, force: true }); }
  if (!bad) console.log("self-test ok");
  return bad ? 1 : 0;
}

if (import.meta.main) {
  if (process.argv.includes("--self-test")) process.exit(selfTest());
  const rc = main();
  if (!process.argv.includes("--open-prs")) process.exit(rc);
  const argv = process.argv.slice(2);
  const r6 = runOpenPrs(ROOT, openPrsOptions(ROOT, argv, process.env), ghApi, (s) => console.log(s), (s) => console.error(s));
  process.exit(Math.max(rc, r6));
}
