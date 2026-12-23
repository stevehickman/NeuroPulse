#!/usr/bin/env bun
/**
 * check-wavelength-register.ts — a released set of wavelength rules is never changed.
 *
 * `common/npps/wavelength-rules-register.json` lists every wavelength-rules set NeurOne has shipped: one row per
 * release, a version `major.minor` that NeurOne assigns and the hash of the set's canonical form that the core computes
 * (`NP-NPPS-REF-001` §7a.1, `OI-WRV-01`, `SWR-HV-03`). A session record carries the windows of the set it ran under and
 * a reader recognises a release by finding its hash here, so a row that is edited, removed or reordered after release
 * changes what an old record says it ran under. The register is append-only, and this gate holds a pull request to that.
 *
 * What it checks, against the register as it stands in the pull request and as it stood at its base:
 *
 *   A. the register is well formed: every version is `major.minor` in whole numbers of at most 255 (the stamp's two
 *      bytes), every hash is 64 lowercase hex digits, no hash is released twice, and the versions strictly go up, so a
 *      version is never reused or lowered;
 *   B. every row the base had is still there, in the same place, with the same version and the same hash. Rows may be
 *      appended and nothing else may happen. Whitespace and the `$comment` are not rows.
 *
 * What it does not check, because other tests own it: that the shipped file `protocols/predefined/00-wavelength-rules.npps`
 * hashes to the last row, or states its version (`common/npps-core/tests/wavelength_version.rs`, which needs the core's
 * hash). This gate needs only the register and git.
 *
 * Without a base (a push to `main`, a local run) it checks A only and says so. On CI's merge checkout (pull_request, or
 * merge_group with the MERGE method) the base is HEAD^1, the tip of the branch the pull request merges into, so the
 * comparison is exactly the pull request's change. A local merge commit's HEAD^1 is the branch itself, so it is never
 * the base there (chooseBase).
 *
 *   C. (`--open-prs`, run on every pull request) no other open pull request releases one of this pull request's new
 *      versions with a different set, or this pull request's new set under a different version. A and B see one tree,
 *      so two pull requests in flight that each append `1.1` both pass and the second to merge meets the first's row
 *      only then; and a renumbered release changes the shipped file's stated version and its test as well as the row.
 *      A release is new when the base (as above, else the merge base with origin/main, or `--base`) does not have it;
 *      each other open pull request's register is read at its head through GitHub's REST API (`gh api`), and only the
 *      rows the base lacks are compared. One row in both (the same version and the same hash: a stacked pull request,
 *      or the same set released twice alike) is noted, not failed, and so are two different new releases, which can
 *      both merge only in version order. It fails on both pull requests alike and does not choose which keeps the
 *      version. If GitHub cannot be read it fails (exit 2) rather than pass unread. It cannot see a pull request that
 *      merged after this one's run: A sees that one, on the next run after main is merged in.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-wavelength-register.ts --self-test
 * CI-Scans: common/npps/wavelength-rules-register.json, as it is in the pull request and as it is at its base, and with --open-prs as it is at the head of every other open pull request that changes it
 * CI-Scan-Paths: common/npps/wavelength-rules-register.json
 */
import { execFileSync } from "child_process";
import { mkdtempSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";

const REGISTER = "common/npps/wavelength-rules-register.json";

export type Row = { version: string; hash: string };
/** `base` says what there was to compare: no base ref at all, a base without the register (it is new in this change), or the base's rows. */
export type Verdict = { violations: string[]; rows: number; baseRows: number | null; base: "none" | "absent" | "present" };

function git(cwd: string, ...args: string[]): string {
  return execFileSync("git", args, { cwd, encoding: "utf8", stdio: ["ignore", "pipe", "pipe"] });
}
function show(cwd: string, ref: string, path: string): string | null {
  try { return git(cwd, "show", `${ref}:${path}`); } catch { return null; }
}

/** The rows of a register text, or the reason it has none. */
export function parse(text: string): { rows: Row[] } | { error: string } {
  let v: unknown;
  try { v = JSON.parse(text); } catch (e) { return { error: `is not JSON: ${(e as Error).message}` }; }
  const list = (v as { releases?: unknown } | null)?.releases;
  if (!Array.isArray(list)) return { error: "has no `releases` array" };
  const rows: Row[] = [];
  for (const [i, r] of list.entries()) {
    if (typeof r?.version !== "string" || typeof r?.hash !== "string") return { error: `row ${i + 1} has no string version and hash` };
    rows.push({ version: r.version, hash: r.hash });
  }
  return { rows };
}

/** `major.minor` as two whole numbers of at most 255, or null. */
function release(v: string): [number, number] | null {
  const m = /^(0|[1-9]\d*)\.(0|[1-9]\d*)$/.exec(v);
  if (!m) return null;
  const a = Number(m[1]), b = Number(m[2]);
  return a <= 255 && b <= 255 ? [a, b] : null;
}

export function wellFormed(rows: Row[]): string[] {
  const out: string[] = [];
  if (rows.length === 0) out.push("A: the register has no release");
  rows.forEach((r, i) => {
    const at = `row ${i + 1} (${r.version})`;
    const v = release(r.version);
    if (!v) out.push(`A: ${at}: the version is not major.minor in whole numbers of at most 255`);
    if (!/^[0-9a-f]{64}$/.test(r.hash)) out.push(`A: ${at}: the hash is not 64 lowercase hex digits`);
    if (rows.slice(0, i).some((p) => p.hash === r.hash)) out.push(`A: ${at}: this hash is already released`);
    const p = i > 0 ? release(rows[i - 1]!.version) : null;
    if (v && p && (v[0] < p[0] || (v[0] === p[0] && v[1] <= p[1]))) {
      out.push(`A: ${at}: a version never goes down and is never reused (the row before it is ${rows[i - 1]!.version})`);
    }
  });
  return out;
}

export function evaluate(root: string, base: string | null): Verdict {
  const violations: string[] = [];
  const head = parse(readFileSync(join(root, REGISTER), "utf8"));
  if ("error" in head) return { violations: [`A: ${REGISTER} ${head.error}`], rows: 0, baseRows: null, base: "none" };
  violations.push(...wellFormed(head.rows));
  let baseRows: number | null = null;
  const baseText = base === null ? null : show(root, base, REGISTER);
  const state: Verdict["base"] = base === null ? "none" : baseText === null ? "absent" : "present";
  if (baseText !== null) {
    const b = parse(baseText);
    if ("error" in b) return { violations, rows: head.rows.length, baseRows: null, base: state };   // a base that was already broken has nothing to hold
    baseRows = b.rows.length;
    b.rows.forEach((was, i) => {
      const now = head.rows[i];
      if (!now) {
        violations.push(`B: row ${i + 1} (${was.version}) was released and is gone: a released row is never removed`);
      } else if (now.version !== was.version || now.hash !== was.hash) {
        const same = head.rows.some((r) => r.version === was.version && r.hash === was.hash);
        violations.push(
          `B: row ${i + 1} was released as ${was.version} ${was.hash} and is now ${now.version} ${now.hash}: ` +
          (same ? "a released row is never moved" : "a released row is never edited, and a new set is a new row at the end"),
        );
      }
    });
  }
  return { violations, rows: head.rows.length, baseRows, base: state };
}

/** An open pull request and its register's rows at its head (null: it does not change the register, or it cannot be read). */
export type OpenPull = { number: number; title: string; rows: Row[] | null };
export type PullReport = { collisions: string[]; notes: string[]; ours: number; theirs: number; pulls: number };

const same = (a: Row, b: Row): boolean => a.version === b.version && a.hash === b.hash;
/** The rows of `rows` that `base` does not have. */
export const fresh = (base: Row[], rows: Row[]): Row[] => rows.filter((r) => !base.some((b) => same(b, r)));

/** C: every new release of ours (`head` less `base`) whose version, or whose set, another open pull request releases differently. */
export function openPullCollisions(base: Row[], head: Row[], pulls: OpenPull[]): PullReport {
  const ours = fresh(base, head);
  const rep: PullReport = { collisions: [], notes: [], ours: ours.length, theirs: 0, pulls: pulls.length };
  for (const pr of pulls) {
    if (pr.rows === null) continue;
    const theirs = fresh(base, pr.rows);
    rep.theirs += theirs.length;
    const who = `open pull request #${pr.number} "${pr.title}"`;
    for (const t of theirs) {
      const v = ours.find((o) => o.version === t.version);
      const h = ours.find((o) => o.hash === t.hash);
      if (v && same(v, t)) { rep.notes.push(`${t.version} ${t.hash} is new here and in ${who} alike (a stacked pull request, or one set released twice alike): not a collision`); continue; }
      if (v) rep.collisions.push(`C: version ${t.version} is released by this pull request as ${v.hash} and by ${who} as ${t.hash}: two open pull requests may not take one version`);
      if (h) rep.collisions.push(`C: the set ${t.hash} is released by this pull request as ${h.version} and by ${who} as ${t.version}: one set is released once, under one version`);
      if (!v && !h && ours.length > 0) rep.notes.push(`${who} also releases ${t.version}: both can merge only in version order, the lower first, and each changes the shipped set`);
    }
  }
  if (rep.collisions.length > 0) rep.collisions.push("Give one pull request the next version free on main and in every open pull request, with its shipped file and test; which keeps the version is its owners' decision.");
  return rep;
}

/** `gh api` over every page of `path`, one JSON value per line of `jq`'s output. Throws if gh fails. */
function ghLines(path: string, jq: string): string[] {
  const r = Bun.spawnSync(["gh", "api", "--paginate", path, "--jq", jq], { stdout: "pipe", stderr: "pipe" });
  if (r.exitCode !== 0) throw new Error(`'gh api ${path}' failed: ${new TextDecoder().decode(r.stderr).trim().split("\n").pop()}`);
  return new TextDecoder().decode(r.stdout).split("\n").filter((l) => l.trim() !== "");
}

/** Every open pull request of `repo` but `self` (or, with no number known, but the one whose branch is `branch`), with its register at its head if it changes it. */
export function fetchOpenPulls(repo: string, self: number | null, branch: string | null): { pulls: OpenPull[]; unreadable: string[] } {
  const list = ghLines(`repos/${repo}/pulls?state=open&per_page=100`, ".[] | {number, title, sha: .head.sha, ref: .head.ref}")
    .map((l) => JSON.parse(l) as { number: number; title: string; sha: string; ref: string });
  const pulls: OpenPull[] = [], unreadable: string[] = [];
  for (const pr of list) {
    if (self !== null ? pr.number === self : pr.ref === branch) continue;
    const touches = ghLines(`repos/${repo}/pulls/${pr.number}/files?per_page=100`, `.[] | select(.filename == "${REGISTER}" and .status != "removed") | .filename`).length > 0;
    let rows: Row[] | null = null;
    if (touches) {
      const b64 = ghLines(`repos/${repo}/contents/${REGISTER}?ref=${pr.sha}`, ".content").join("");
      const p = parse(Buffer.from(b64, "base64").toString("utf8"));
      if ("error" in p) unreadable.push(`#${pr.number}: its register ${p.error}`); else rows = p.rows;
    }
    pulls.push({ number: pr.number, title: pr.title, rows });
  }
  return { pulls, unreadable };
}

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
  const check = (ok: boolean, name: string): void => { console.log(`${ok ? "PASS" : "FAIL"}: ${name}`); if (!ok) failures++; };
  const h = (c: string): string => c.repeat(64);
  const reg = (rows: Row[], comment = "c"): string => JSON.stringify({ $comment: comment, releases: rows }, null, 2);
  const R10: Row = { version: "1.0", hash: h("a") };
  const R11: Row = { version: "1.1", hash: h("b") };
  const R20: Row = { version: "2.0", hash: h("c") };

  /** A repository whose main holds `baseText` (or no register) and whose topic branch holds `headText`. */
  const scenario = (baseText: string | null, headText: string): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "wlreg-"));
    try {
      const w = (p: string, t: string): void => { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      w("README", "x");
      if (baseText !== null) w(REGISTER, baseText);
      c("base");
      git(r, "checkout", "-q", "-b", "topic");
      w(REGISTER, headText);
      c("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const codes = (v: Verdict): string => v.violations.map((s) => s[0]).sort().join("");
  const base = reg([R10, R11]);

  check(codes(scenario(base, base)) === "", "an unchanged register passes");
  check(scenario(base, base).baseRows === 2 && scenario(base, base).rows === 2, "and the gate reports the rows it compared");
  check(codes(scenario(base, reg([R10, R11, R20]))) === "", "appending a release passes");
  check(codes(scenario(base, reg([R10, R11], "a different comment"))) === "", "a changed $comment is not a row");
  check(codes(scenario(base, JSON.stringify({ releases: [R10, R11] }))) === "", "nor is whitespace or key order");
  check(codes(scenario(base, reg([{ ...R10, hash: h("d") }, R11]))) === "B", "editing a released hash fails (B)");
  check(codes(scenario(base, reg([R10, { ...R11, version: "1.2" }]))) === "B", "editing a released version fails (B)");
  check(codes(scenario(base, reg([R10]))) === "B", "removing the last released row fails (B)");
  check(codes(scenario(base, reg([R11]))) !== "", "removing the first released row fails");
  check(codes(scenario(base, reg([R11, R10]))).includes("B"), "reordering released rows fails (B)");
  check(scenario(base, reg([R11, R10])).violations.some((s) => /never moved/.test(s)), "and says a row was moved, not edited");
  check(scenario(base, reg([R10, R11, { version: "2.0", hash: R10.hash }])).violations.some((s) => /already released/.test(s)), "appending a hash that is already released fails (A)");
  check(codes(scenario(base, reg([R10, R11, { version: "1.1", hash: h("e") }]))) === "A", "appending a reused version fails (A)");
  check(codes(scenario(base, reg([R10, R11, { version: "1.0", hash: h("e") }]))) === "A", "appending a lower version fails (A)");
  check(codes(scenario(base, reg([R10, R11, { version: "2.0", hash: "ABC" }]))) === "A", "appending a hash that is not 64 lowercase hex digits fails (A)");
  check(codes(scenario(base, reg([R10, R11, { version: "2.0", hash: h("E") }]))) === "A", "uppercase hex fails (A)");
  for (const bad of ["2", "2.0.1", "v2.0", "02.0", "2.256", "", "2.x"]) {
    check(codes(scenario(base, reg([R10, R11, { version: bad, hash: h("e") }]))) === "A", `appending the version '${bad}' fails (A)`);
  }
  check(codes(scenario(null, reg([R10]))) === "" && scenario(null, reg([R10])).base === "absent", "a register with no base file (its first commit) passes if well formed, and the gate says the register is new");
  check(codes(scenario(null, reg([{ version: "1.0", hash: "short" }]))) === "A", "and fails if it is not");
  check(codes(scenario(base, "not json")) === "A", "a register that is not JSON fails (A)");
  check(codes(scenario(base, JSON.stringify({ releases: [] }))).includes("A"), "an empty register fails (A)");
  check(codes(scenario(base, JSON.stringify({ rows: [R10] }))) === "A", "a register with no releases array fails (A)");

  const noBase = ((): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "wlreg-"));
    try {
      mkdirSync(join(r, "common/npps"), { recursive: true });
      writeFileSync(join(r, REGISTER), reg([R10, R11]));
      return evaluate(r, null);
    } finally { rmSync(r, { recursive: true, force: true }); }
  })();
  check(codes(noBase) === "" && noBase.baseRows === null && noBase.base === "none", "with no base only well-formedness is checked, and the gate says it had no base");

  // C: two open pull requests that each append a release.
  const R12: Row = { version: "1.2", hash: h("f") };
  const pr = (number: number, rows: Row[] | null): OpenPull => ({ number, title: `PR ${number}`, rows });
  const mine = [R10, R11, R12];
  const both = openPullCollisions([R10, R11], mine, [pr(7, [R10, R11, { version: "1.2", hash: h("9") }])]);
  check(both.collisions.length === 2 && /^C: version 1\.2 is released by this pull request as f+ and by open pull request #7 "PR 7" as 9+/.test(both.collisions[0]!),
    "C: another open pull request releasing the same version with a different set fails, naming it");
  check(openPullCollisions([R10, R11], mine, [pr(8, [R10, R11, { version: "1.3", hash: R12.hash }])]).collisions.some((x) => /^C: the set f+ is released by this pull request as 1\.2 and by open pull request #8 "PR 8" as 1\.3/.test(x)),
    "C: another open pull request releasing the same set under a different version fails");
  const stacked = openPullCollisions([R10, R11], mine, [pr(9, [R10, R11, R12, R20])]);
  check(stacked.collisions.length === 0 && stacked.notes.length === 2 && /not a collision/.test(stacked.notes[0]!) && /version order/.test(stacked.notes[1]!),
    "C: the same row in both (a stacked pull request) is noted, and a different new release is noted, neither failed");
  check(openPullCollisions([R10, R11, R12], mine, [pr(10, [R10, R11, R12])]).collisions.length === 0,
    "C: a release the base already has is new on neither side");
  check(openPullCollisions([R10, R11], [R10, R11], [pr(11, [R10, R11, R12])]).collisions.length === 0, "C: a pull request that releases nothing new collides with nothing");
  check(openPullCollisions([R10, R11], mine, [pr(12, null)]).collisions.length === 0, "C: an open pull request that does not change the register is not compared");
  check(openPullCollisions([R10], mine, [pr(13, [R10, R11])]).collisions.length === 0 && fresh([R10], mine).length === 2,
    "C: an older base's row that both have is the same row, not a collision");


  // The base (#1511): a local merge of main into the branch is compared with the merge base, never with its own HEAD^1.
  {
    const r = mkdtempSync(join(tmpdir(), "wlreg-base-"));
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
      check(chooseBase(r, null, {}, false) === null, "with no fallback (the plain run), a local merge commit has no base: it is not compared with the branch itself");
      g("checkout", "-q", "--detach", "HEAD^1");
      const before = g("merge-base", "HEAD", "origin/main").trim();
      check(before !== mb && chooseBase(r, null, { GITHUB_ACTIONS: "true" }) === before, "on CI with no merge checkout (a push), the merge base with origin/main is used");
    } finally { rmSync(r, { recursive: true, force: true }); }
  }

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
    const open = a.includes("--open-prs");
    // The plain run (merge_group) compares only on CI's merge checkout; --open-prs falls back to the merge base.
    const base = chooseBase(root, flagValue(a, "--base") ?? null, process.env, open);
    const v = evaluate(root, base);
    console.log(
      `scanned: ${v.rows} released set(s) in ${REGISTER}` +
        (v.base === "none" ? ", no base to compare (well-formedness only)"
          : v.base === "absent" ? `, new since ${base} (well-formedness only: there is no earlier row to hold)`
          : `, against ${v.baseRows} at ${base}`),
    );
    if (v.violations.length) {
      console.error("\nThe wavelength-rules register is append-only (NP-NPPS-REF-001 §7a.1):");
      for (const x of v.violations) console.error(`  - ${x}`);
      process.exit(1);
    }
    console.log("The register is well formed and every released row is as it was released: PASS");
    if (!open) process.exit(0);
    const baseText = base === null ? null : show(root, base, REGISTER);
    if (base === null) { console.error("::error::--open-prs: no base to find this pull request's new releases (give --base REF). Nothing was compared."); process.exit(2); }
    const baseRows = baseText === null ? [] : (((p) => ("error" in p ? [] : p.rows))(parse(baseText)));
    const headRows = (parse(readFileSync(join(root, REGISTER), "utf8")) as { rows: Row[] }).rows;
    if (fresh(baseRows, headRows).length === 0) { console.log("open pull requests: this pull request releases no new set: nothing to compare: PASS"); process.exit(0); }
    const tryGit = (...g: string[]): string | null => { try { return git(root, ...g).trim() || null; } catch { return null; } };
    const repo = flagValue(a, "--repo") ?? process.env.GITHUB_REPOSITORY ??
      /github\.com[:/]([^/]+\/[^/.]+?)(?:\.git)?$/.exec(tryGit("remote", "get-url", "origin") ?? "")?.[1] ?? null;
    if (repo === null) { console.error("::error::--open-prs: no repository (give --repo owner/name). Nothing was compared."); process.exit(2); }
    const prFlag = flagValue(a, "--pr");
    let self: number | null = prFlag !== undefined ? Number(prFlag) : null;
    if (self === null && process.env.GITHUB_EVENT_PATH) {
      try { self = (JSON.parse(readFileSync(process.env.GITHUB_EVENT_PATH, "utf8")) as { pull_request?: { number?: number } }).pull_request?.number ?? null; } catch { self = null; }
    }
    const branch = process.env.GITHUB_HEAD_REF || tryGit("rev-parse", "--abbrev-ref", "HEAD");
    let got: { pulls: OpenPull[]; unreadable: string[] };
    try { got = fetchOpenPulls(repo, self, branch); } catch (e) {
      console.error(`::error::--open-prs: ${(e as Error).message}. The open pull requests were not read, so nothing was compared.`);
      process.exit(2);
    }
    const rep = openPullCollisions(baseRows, headRows, got.pulls);
    console.log(`open pull requests: ${rep.ours} new release(s) here compared with ${rep.theirs} new release(s) in ${got.pulls.filter((p) => p.rows !== null).length} of ${rep.pulls} other open pull request(s) of ${repo} that change the register`);
    for (const n of [...got.unreadable.map((u) => `not compared: ${u}`), ...rep.notes]) console.log(`  note: ${n}`);
    if (rep.collisions.length > 0) {
      for (const c of rep.collisions) console.error(`::error::${c}`);
      process.exit(1);
    }
    console.log("No other open pull request releases a new version or set of this one differently: PASS");
  }
}
