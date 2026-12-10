#!/usr/bin/env bun
/**
 * check-open-item-ids.ts — no open-item ID is defined twice on docs/status/pending-decisions.md, as the page will read
 * once every pending fragment's `## OPEN` hunks are applied.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-open-item-ids.ts --self-test
 * CI-Self-Test-Reads-Tree: imports scripts/revision-lib.ts (the fragment parser and hunk applier assign-revisions.ts uses), which a lone copy of this file does not have; every fixture is built in a temporary repository
 * CI-Scans: every open-item definition on docs/status/pending-decisions.md, after the `## OPEN` hunks of every fragment under docs/revisions/pending/
 * CI-Scan-Paths: docs/status/pending-decisions.md docs/revisions/pending/**
 *
 * Why. An open-item ID names one item, and every other document cites the item by it. Two IDs reached `main` defined
 * twice with nothing to stop them. #1341, stacked on #1338, brought #1338's applied fragment back in its squash merge,
 * and the run after #1353 (5595c4fd) put OI-SVC-01 to OI-SVC-09 on the page a second time, byte for byte. #1340 and
 * #1342 each raised an OI-SVC-10, for different items, in their own fragments, and both insertions apply.
 * check-revision-fragments rule N refuses an insertion that repeats a line already on the page (#1357), but it compares
 * lines, and two items with one ID differ in their text. This gate compares IDs.
 *
 * What it reads. The page, then the `## OPEN` hunks of every pending fragment, applied in the order the assign-revisions
 * workflow takes them: oldest first by the commit that added each (pendingFragments), with the fragments this pull
 * request adds last (added since --base, or since HEAD^1 on a pull_request merge checkout), since its merge adds them
 * after everything already on main. A duplicate that only a fragment's insertion creates therefore fails on the pull
 * request that writes it, and the message names the fragment. A fragment the pull request edits but did not add keeps
 * its place, as it does in the workflow. Rule N takes every fragment a pull request changes last, and so failed #1358,
 * which edits #1340's fragment, once #1342's newer fragment was on main (2026-12-10). With no base (a push to main)
 * every fragment is taken oldest first.
 *
 * What defines an item: an item line whose label begins with the ID.
 *   - A task-list item at the start of a line, `- [ ] **`OI-X-01` …` or `- [x] …`, struck through or not
 *     (`- [x] ~~**…`), with or without backticks round the ID (`- [x] **OI-X-01 CLOSED: …`).
 *   - A table row whose first cell's bold label begins with it: `| **OI-ACC-01: …** |`, `| ~~**`OI-CONV-07` …`.
 *   - A group label defines every ID it names: `OI-PRES-01` to `OI-PRES-05`; `OI-UPG-01`, `-02`, `-04`…`-08`;
 *     OI-FAULTMSG-02…04.
 * An open item and a closed one with the same ID are two definitions.
 *
 * What does not: a mention of an ID anywhere else in a line, including in an item's label when the ID is not its first
 * word (`**The heatsink `OI-N1-02` asks for does not exist…`); an indented list item, which belongs to the item above it
 * (a finding of that item, or the "as raised" copy kept under a resolved one, as under OI-DOC-01 and OI-TACSDRV-06); a
 * bullet with no checkbox (§13.1a lists `OI-SESPWR-02` among the consumers of RISK-03); a heading (§13.2d is about
 * OI-LED-W1, which a §13.2 row defines). The cost: three rows of §13.1 and §13.2 name their IDs at the end of the label,
 * in parentheses (OI-FAULTMSG-01, OI-LED-W1, OI-THBOWL-01 and -02), and this gate does not see those definitions.
 *
 * A part of an item recorded on its own line (PARTS) is keyed by its whole label: it is held to one copy of itself and
 * does not collide with its item.
 *
 * A fragment that does not apply. The gate reports it, says that rule N owns the failure (on main, the assign-revisions
 * workflow, which stops at that fragment), applies nothing from it or from any fragment after it, and checks the page
 * as it reads before it: the page main keeps while the fragment is stuck. A fragment that cannot be read is treated the
 * same way (rule F). That alone does not fail this gate: rule N fails the pull request, and on main a red Tooling CI run
 * would hold every pull request not up to date with main (main-health.yml) for a fault the assign-revisions workflow
 * already reports.
 *
 * Usage: bun scripts/check-open-item-ids.ts [--base <ref>] | --self-test
 */
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";
import { OPEN_FILE, PENDING_DIR, applyOpen, git, hunksFor, lineHash, parseFragment, pendingFragments } from "./revision-lib";

const ID = String.raw`OI-[A-Z0-9]+(?:-[A-Z0-9]+)*`;
/** An item line up to its bold label: a task-list item (struck through or not), or a table row's first cell. */
const OPENER = /^(?:- \[[ xX]\] |\|\s*)(?:~~)?\*\*/;
const FIRST = new RegExp(String.raw`^\`?(${ID})\`?`);
/**
 * The next member of a group label: `, ` then an ID or a suffix (`-02`); ` to ` then the ID or suffix that ends a range;
 * `…` then the ID, suffix or bare number that ends one (`OI-FAULTMSG-02…04`). A bare number is read only after `…`, so
 * a label that goes on in words ("`OI-X-01` to 5 sites") defines nothing more.
 */
const NEXT = new RegExp(String.raw`^(?:, \`?(?<item>${ID}|-[A-Z0-9]+)\`?| to \`?(?<to>${ID}|-[A-Z0-9]+)\`?|…\`?(?<dots>${ID}|-?[0-9]+)\`?)`);

/**
 * Labels that begin with an item's ID but define a part of that item, recorded on its own line. Each is keyed by its
 * whole label, backticks dropped, so a second copy of the part fails and the item itself is still held to one line.
 * Each entry says why the part has a line of its own.
 */
export const PARTS: readonly { label: string; why: string }[] = [
  {
    label: "`OI-UI-KMP-11` M12 space",
    why: "decision point M12 of OI-UI-KMP-11 (the device-replacement migration), closed on its own line on 2026-11-13 " +
      "(GitHub #566) and cited by that name in completed-decisions.md and NP-SW-CLOUDSTORE-001 §7.11",
  },
];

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

/** The keys an item line defines: the IDs its label begins with, or a part's whole label (PARTS). None for any other line. */
export function definedKeys(line: string): string[] {
  const o = OPENER.exec(line);
  if (!o) return [];
  const label = line.slice(o[0].length);
  const part = PARTS.find((p) => label.startsWith(p.label));
  if (part) return [part.label.replace(/`/g, "")];
  const f = FIRST.exec(label);
  if (!f) return [];
  const ids = [f[1]];
  let rest = label.slice(f[0].length);
  let m = NEXT.exec(rest);
  while (m) {
    const prev = ids[ids.length - 1];
    const g = m.groups as { item?: string; to?: string; dots?: string };
    if (g.item !== undefined) ids.push(resolve(prev, g.item));
    else ids.push(...through(prev, resolve(prev, (g.to ?? g.dots) as string)));
    rest = rest.slice(m[0].length);
    m = NEXT.exec(rest);
  }
  return ids;
}

export interface Verdict {
  violations: string[];
  /** Fragments that do not apply or cannot be read: rule N's or rule F's to fail, reported here. */
  warnings: string[];
  definitions: number;
  ids: number;
  applied: number;
  pending: number;
}

const excerpt = (l: string): string => (l.length > 90 ? `${l.slice(0, 90)}…` : l);

export function evaluate(root: string, base: string | null): Verdict {
  const violations: string[] = [], warnings: string[] = [];
  if (!existsSync(join(root, OPEN_FILE))) {
    return { violations: [`${OPEN_FILE} does not exist`], warnings, definitions: 0, ids: 0, applied: 0, pending: 0 };
  }
  const original = readFileSync(join(root, OPEN_FILE), "utf8");
  const pending = pendingFragments(root);
  // Added, not changed: a fragment this pull request only edits keeps the place of the commit that added it, as in the workflow.
  const own = new Set(base === null ? [] : git(root, "diff", "--name-only", "--diff-filter=A", base, "HEAD").split("\n").filter((f) => pending.includes(f)));
  const order = [...pending.filter((p) => !own.has(p)), ...pending.filter((p) => own.has(p))];

  let page = original, applied = 0;
  const wrote = new Map<string, string[]>();                      // fragment → the lines its OPEN hunks write, in order applied
  for (const p of order) {
    const later = order.length - applied - 1;
    const tail = `; IDs are checked on the page as it reads before that fragment${later > 0 ? ` (${later} later fragment${later === 1 ? "" : "s"} not applied either)` : ""}`;
    const f = parseFragment(p, readFileSync(join(root, p), "utf8"));
    if (typeof f === "string") {
      warnings.push(`${f}. check-revision-fragments rule F owns that failure${tail}`);
      break;
    }
    const hs = hunksFor(f.open, OPEN_FILE);
    if (hs.length > 0) {
      try { page = applyOpen(page, hs, p); } catch (e) {
        warnings.push(`${(e as Error).message}. check-revision-fragments rule N owns that failure (on main, the assign-revisions workflow stops at it)${tail}`);
        break;
      }
      wrote.set(p, hs.flatMap((h) => h.lines));
    }
    applied++;
  }

  const was = original.split("\n");
  const writers = [...wrote.keys()];
  const seen = new Map<string, number>();
  /**
   * Where a line of the page as applied comes from: the last fragment that writes it, or its line in the file today.
   * The rank orders a duplicate's definitions as they came about, the page's first, then each fragment's as applied.
   */
  const from = (l: string, at: number): { rank: [number, number]; where: string } => {
    const writer = [...wrote].reverse().find(([, ls]) => ls.includes(l))?.[0];
    if (writer !== undefined) return { rank: [1 + writers.indexOf(writer), at], where: `${writer} writes` };
    const k = seen.get(l) ?? 0;
    seen.set(l, k + 1);
    let n = 0;
    for (let i = 0; i < was.length; i++) if (was[i] === l && n++ === k) return { rank: [0, i], where: `${OPEN_FILE} line ${i + 1}` };
    return { rank: [0, at], where: OPEN_FILE };
  };
  const defs = new Map<string, { rank: [number, number]; where: string }[]>();
  let count = 0;
  page.split("\n").forEach((l, at) => {
    const keys = definedKeys(l);
    if (keys.length === 0) return;
    const o = from(l, at);
    const d = { rank: o.rank, where: `${o.where} "${excerpt(l)}"` };
    for (const k of keys) {
      defs.set(k, [...(defs.get(k) ?? []), d]);
      count++;
    }
  });
  for (const [k, ds] of defs) {
    if (ds.length < 2) continue;
    const ws = [...ds].sort((x, y) => x.rank[0] - y.rank[0] || x.rank[1] - y.rank[1]).map((d) => d.where);
    violations.push(`\`${k}\` is defined ${ws.length} times on ${OPEN_FILE} as the pending fragments leave it, oldest first: ${ws.join("; ")}`);
  }
  return { violations, warnings, definitions: count, ids: defs.size, applied, pending: pending.length };
}

const HINT = "An open-item ID names one item. Two items with one ID: give the newer one (listed last) the next free ID, in " +
  "the fragment that raises it (`bun scripts/assign-revisions.ts --expand-open`, rename it, `--convert-open`), or, once " +
  "that fragment is applied, in a new edit of the page through a fragment. One item twice: delete one copy through a " +
  "fragment (`--convert-open` writes the deletion). Procedure: docs/revisions/README.md.";

// ── Self-test ────────────────────────────────────────────────────────────────

function selfTest(): void {
  // One committer time for every fixture commit: fragment order is then decided by name, the same on every run.
  process.env.GIT_COMMITTER_DATE = "2026-12-01T00:00:00Z";
  let failures = 0;
  const check = (ok: boolean, msg: string, got?: unknown): void => {
    if (ok) { console.log(`PASS: ${msg}`); return; }
    failures++;
    console.error(`FAIL: ${msg}${got === undefined ? "" : `\n      got: ${JSON.stringify(got)}`}`);
  };
  const head = "# Open items\n\n## 13.2 Moderate\n\n| Issue | Status |\n|-------|--------|\n| **OI-ACC-01: a row item** | OPEN |\n\n## 13.4 Pending decisions\n\n";
  const item = (id: string, text: string, box = " "): string => `- [${box}] **\`${id}\` (raised 2026-12-01) — ${text}.**`;
  const page = (...lines: string[]): string => `${head}${lines.join("\n")}\n`;   // the first item is line 11
  const insert = (anchor: string, ...lines: string[]): string => `## OPEN raise\nafter: ${lineHash(anchor)} 1\n${lines.map((l) => `text: ${l}`).join("\n")}\n`;
  const remove = (...run: string[]): string => `## OPEN delete\nwas: ${lineHash(run.join("\n"))} ${run.length}\n`;
  const replace = (from: string, to: string): string => `## OPEN edit\nwas: ${lineHash(from)} 1\ntext: ${to}\n`;
  const frag = (name: string): string => `${PENDING_DIR}/${name}`;

  /** A repository whose main holds `onMain` and, if `onTopic` is given, a branch adding it; evaluated against main then. */
  const scenario = (onMain: Record<string, string>, onTopic?: Record<string, string>): Verdict => {
    const r = mkdtempSync(join(tmpdir(), "oi-ids-"));
    try {
      const write = (files: Record<string, string>): void => {
        for (const [p, t] of Object.entries(files)) { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); }
      };
      const commit = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      write(onMain);
      commit("main");
      if (onTopic === undefined) return evaluate(r, null);
      git(r, "checkout", "-q", "-b", "topic");
      write(onTopic);
      commit("topic");
      return evaluate(r, "main");
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const fails = (x: Verdict, id: string): boolean => x.violations.some((s) => s.startsWith(`\`${id}\` is defined`));
  const clean = (x: Verdict): boolean => x.violations.length === 0 && x.warnings.length === 0;

  const a1 = item("OI-A-01", "one"), a2 = item("OI-A-02", "two");

  // Definitions, read line by line.
  check(JSON.stringify(definedKeys("- [ ] **`OI-C-01`, `-02`, `-04`…`-06`: a group.**")) === JSON.stringify(["OI-C-01", "OI-C-02", "OI-C-04", "OI-C-05", "OI-C-06"]),
    "a group label with suffixes and a range defines each ID it names, and no other", definedKeys("- [ ] **`OI-C-01`, `-02`, `-04`…`-06`: a group.**"));
  check(JSON.stringify(definedKeys("| **OI-D-02…04: a row group** | OPEN |")) === JSON.stringify(["OI-D-02", "OI-D-03", "OI-D-04"]), "a row label `OI-D-02…04` defines 02, 03 and 04");
  check(JSON.stringify(definedKeys("- [x] **OI-E-01 CLOSED: no backticks**")) === JSON.stringify(["OI-E-01"]), "a label with no backticks defines its ID");
  check(definedKeys("- [ ] **The heatsink `OI-A-01` asks for does not exist.**").length === 0, "an ID that is not the label's first word is a mention");

  // The page alone.
  check(clean(scenario({ [OPEN_FILE]: page(a1, a2, item("OI-A-03", "builds on `OI-A-01`")) })), "a page with one definition per ID passes");
  const dup = scenario({ [OPEN_FILE]: page(a1, a2, a1) });
  check(fails(dup, "OI-A-01") && dup.violations[0].includes(`${OPEN_FILE} line 11`) && dup.violations[0].includes(`${OPEN_FILE} line 13`),
    "a duplicated list item fails, naming both lines of the page", dup.violations);
  check(fails(scenario({ [OPEN_FILE]: page(item("OI-A-01", "one", "x"), item("OI-A-01", "raised again")) }), "OI-A-01"), "a closed item and an open one with the same ID fail");
  check(fails(scenario({ [OPEN_FILE]: page("- [x] ~~**`OI-A-01` (raised 2026-12-01) — retired.**~~", a1) }), "OI-A-01"), "a struck-through closed item and an open one with the same ID fail");
  check(fails(scenario({ [OPEN_FILE]: page(item("OI-ACC-01", "also a list item")) }), "OI-ACC-01"), "a table row's ID and a list item's ID collide");
  const mentions = page(a1, a2,
    "  - **(a) `OI-A-01` — a finding of the item above, indented.**",
    "  - *(2026-12-01, as raised)* **`OI-A-02` (raised 2026-12-01) — the as-raised copy under the item.**",
    "- **`OI-A-01`** — a bullet in prose, with no checkbox.",
    "### 13.2z About OI-A-01",
    "| **Something else** | **OI-A-01** in the second cell |",
    "- [ ] **The heatsink `OI-A-01` asks for — an ID that is not the first word of a label.**");
  check(clean(scenario({ [OPEN_FILE]: mentions })), "mentions inside other items, indented items, bullets with no checkbox, headings and later cells pass");
  check(fails(scenario({ [OPEN_FILE]: page("- [ ] **`OI-B-01` to `OI-B-03` (raised 2026-12-01) — a group.**", item("OI-B-02", "split out")) }), "OI-B-02"),
    "an ID inside a group label's range, defined again on its own, fails");
  check(clean(scenario({ [OPEN_FILE]: page("- [ ] **`OI-C-01`, `-02`, `-04`…`-06`: a group.**", item("OI-C-03", "not in the group")) })), "an ID a group skips is free");
  check(fails(scenario({ [OPEN_FILE]: page("- [ ] **`OI-C-01`, `-02`, `-04`…`-06`: a group.**", item("OI-C-05", "in the group")) }), "OI-C-05"), "an ID a group's range covers is taken");
  const part = "- [x] **`OI-UI-KMP-11` M12 space (raised 2026-11-13; CLOSED 2026-11-13) — a part of the item.**";
  check(clean(scenario({ [OPEN_FILE]: page(item("OI-UI-KMP-11", "the item"), part) })), "a part listed in PARTS does not collide with its item");
  check(fails(scenario({ [OPEN_FILE]: page(item("OI-UI-KMP-11", "the item"), part, part) }), "OI-UI-KMP-11 M12 space"), "a second copy of a part fails");

  // The page as the pending fragments leave it.
  const ins = scenario({ [OPEN_FILE]: page(a1, a2), [frag("raise.md")]: insert(a2, item("OI-A-02", "a different item")) });
  /** `v` names each of `wheres`, in that order. */
  const inOrder = (v: string, ...wheres: string[]): boolean => wheres.every((w, i) => v.includes(w) && (i === 0 || v.indexOf(wheres[i - 1]) < v.indexOf(w)));
  check(fails(ins, "OI-A-02") && inOrder(ins.violations[0], `${OPEN_FILE} line 12`, `${frag("raise.md")} writes`),
    "a duplicate that only a pending fragment's insertion creates fails, naming the page's line, then the fragment", ins.violations);
  // two.md is applied second, so its line lands right after the anchor, above one.md's: listed oldest first all the same.
  const both = scenario({ [OPEN_FILE]: page(a1, a2), [frag("one.md")]: insert(a2, item("OI-A-03", "first")), [frag("two.md")]: insert(a2, item("OI-A-03", "second")) });
  check(fails(both, "OI-A-03") && inOrder(both.violations[0], frag("one.md"), frag("two.md")),
    "two pending fragments raising one new ID for different items fail, naming both, oldest first (the OI-SVC-10 shape)", both.violations);
  check(clean(scenario({ [OPEN_FILE]: page(a1, a2, a1, a2), [frag("fix.md")]: remove(a2, a1) })),
    "a pending deletion that leaves one copy of a duplicated block passes (the deletion #1358 adds)");
  check(clean(scenario({ [OPEN_FILE]: page(a1, a2), [frag("rename.md")]: replace(a2, item("OI-A-03", "renumbered")) })), "a pending replacement that renames an item passes");
  const stuckDup = scenario({ [OPEN_FILE]: page(a1, a2, a1, a2), [frag("stuck.md")]: replace(a1, item("OI-A-01", "edited")) });
  check(fails(stuckDup, "OI-A-01") && fails(stuckDup, "OI-A-02") && stuckDup.warnings.some((s) => s.includes(frag("stuck.md")) && s.includes("rule N owns")),
    "a fragment that does not apply is reported as rule N's, and the page before it is still checked and fails", stuckDup);
  const stuck = scenario({ [OPEN_FILE]: page(a1, a2), [frag("stuck.md")]: replace(item("OI-A-09", "gone"), a1) });
  check(stuck.violations.length === 0 && stuck.warnings.length === 1 && stuck.applied === 0, "a fragment that does not apply, on a page with no duplicate, warns and does not fail", stuck);
  const unread = scenario({ [OPEN_FILE]: page(a1, a1), [frag("bad.md")]: "nonsense\n" });
  check(fails(unread, "OI-A-01") && unread.warnings.some((s) => s.includes("rule F owns")), "a fragment that cannot be read is reported as rule F's, and the page is still checked", unread);
  // Every commit here has one committer time (GIT_COMMITTER_DATE, set above), so pendingFragments breaks the tie by name
  // and would take a-pr.md first. Its anchor is a line z-main.md inserts, so it applies, and makes its duplicate, only
  // if the fragment the pull request adds goes last.
  const mains = item("OI-A-04", "main's new item");
  const pr = scenario({ [OPEN_FILE]: page(a1, a2), [frag("z-main.md")]: insert(a2, mains) }, { [frag("a-pr.md")]: insert(mains, item("OI-A-04", "the PR's, the same ID")) });
  check(fails(pr, "OI-A-04") && pr.warnings.length === 0 && inOrder(pr.violations[0], frag("z-main.md"), frag("a-pr.md")),
    "a fragment the pull request adds is applied after the others, and its duplicate names it last", pr);
  // The #1358 shape: the pull request edits the older fragment to delete a duplicated block first. Taken last, as rule N
  // takes it, the newer fragment's edit would meet two copies and stop; in the workflow's order both apply.
  const edited = scenario(
    { [OPEN_FILE]: page(a1, a2, a1, a2), [frag("a-old.md")]: replace(a1, item("OI-A-01", "edited")), [frag("b-new.md")]: replace(a2, item("OI-A-02", "edited")) },
    { [frag("a-old.md")]: remove(a2, a1) + replace(a1, item("OI-A-01", "edited")) });
  check(clean(edited), "a fragment the pull request edits but did not add keeps its place in the queue", edited);

  // The entry point, as CI runs it.
  const run = (files: Record<string, string>): { code: number; out: string } => {
    const r = mkdtempSync(join(tmpdir(), "oi-ids-cli-"));
    try {
      for (const [p, t] of Object.entries(files)) { mkdirSync(dirname(join(r, p)), { recursive: true }); writeFileSync(join(r, p), t); }
      git(r, "init", "-q", "-b", "main");
      git(r, "add", "-A");
      git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "main");
      const x = Bun.spawnSync([process.execPath, import.meta.path], { cwd: r, stdout: "pipe", stderr: "pipe" });
      return { code: x.exitCode, out: new TextDecoder().decode(x.stdout) + new TextDecoder().decode(x.stderr) };
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const bad = run({ [OPEN_FILE]: page(a1, a1) });
  check(bad.code === 1 && /^scanned: 3 open-item definition\(s\) of 2 ID\(s\)/m.test(bad.out) && bad.out.includes("::error::`OI-A-01` is defined 2 times"),
    "the entry point exits 1 on a duplicate, after its scanned: line", bad);
  const good = run({ [OPEN_FILE]: page(a1, a2) });
  check(good.code === 0 && /^PASS$/m.test(good.out), "the entry point exits 0 and prints PASS on a clean page", good);

  if (failures > 0) { console.error(`\nFAILED (${failures})`); process.exit(1); }
  console.log("\nALL PASS");
}

if (import.meta.main) {
  const a = process.argv.slice(2);
  if (a.includes("--self-test")) selfTest();
  else {
    const root = process.cwd();
    const i = a.indexOf("--base");
    let base: string | null = i < 0 ? null : a[i + 1] ?? "";
    if (base !== null && (base === "" || base.startsWith("-"))) { console.error("--base needs a ref"); process.exit(2); }
    if (base === null) {
      try { git(root, "rev-parse", "-q", "--verify", "HEAD^2"); base = "HEAD^1"; } catch { base = null; }   // a pull_request merge checkout
    }
    const v = evaluate(root, base);
    console.log(`scanned: ${v.definitions} open-item definition(s) of ${v.ids} ID(s) on ${OPEN_FILE}, after ${v.applied} of ${v.pending} pending fragment(s)${base === null ? ", oldest first" : `, oldest first and those added since ${base} last`}`);
    for (const s of v.warnings) console.log(`::warning::${s}`);
    for (const s of v.violations) console.error(`::error::${s}`);
    if (v.violations.length > 0) { console.error(`\n${v.violations.length} ID(s) defined more than once. ${HINT}`); process.exit(1); }
    console.log("PASS");
  }
}
