#!/usr/bin/env bun
/**
 * Verify that no two revision callouts in one document claim the same revision number for different revisions.
 *
 * Why this exists. A controlled document marks what a revision changed with a callout at the place it changed:
 * `> **Rev 22 (2026-11-26): ...**`. The number is how a reader goes from the note to the history row. NP-NPPS-REF-001
 * carried two callouts numbered Rev 38, dated 2026-11-13 and 2026-11-20, while its Rev 38 history row recorded a
 * third change. Two branches had each numbered themselves 38 by hand before revisions were assigned at merge
 * (docs/revisions/README.md); the history was renumbered and the callouts were not. Nothing reported it: no gate
 * reads callouts. Found by hand on 2026-11-29 and repaired in PR #1109 (the callouts are Rev 42 and Rev 39).
 *
 * The rule: within one document, two callouts with the same revision number must carry the same date. One revision
 * has one date, so a number with two dates names two revisions.
 *
 * What it deliberately allows. The same number with the same date is one revision noted in several sections, and that
 * is common (NP-FW-EMMC-002 Rev 14, NP-THERM-COOL-001 Rev 4, NP-FW-NVRAM-001 Rev 16, and more). A callout with no date
 * in its parentheses (`> **Rev 18 (§4.2)**`) cannot be compared and is not counted against another.
 *
 * What it cannot see. Two branches that took the same number on the same day leave two callouts this rule reads as
 * one revision. The revision scheme now prevents that at the source: a callout is written `{SERIAL to}` and the number
 * is assigned when the change merges, so two pull requests never take the same one.
 *
 * Scope:
 *   - Every Markdown file under docs/ that has a `**Revision:**` line. A callout's number is a revision of the document
 *     that holds it, so a file with no revision has none to collide. This keeps out the briefs and notes that quote
 *     callouts from several other documents (docs/human-input/, docs/revisions/README.md).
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

/** One message per revision number that carries more than one date. */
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
  const H = "# T\n\n**Document:** NP-A-001\n**Revision:** 42\n\n";

  expect("distinct numbers accepted", 0,
    { "a.md": H + "> **Rev 42 (2026-11-20) — one.**\n\n> **Rev 39 (2026-11-13) — two.**\n" }, "PASS");
  // The NP-NPPS-REF-001 defect: two revisions both numbered 38.
  expect("one number with two dates rejected (the NP-NPPS-REF-001 pair)", 1,
    { "a.md": H + "> **Rev 38 (2026-11-20) — one.**\n\n> **Rev 38 (2026-11-13) — two.**\n" },
    "docs/a.md: Rev 38 has callouts with different dates: line 6 (2026-11-20), line 8 (2026-11-13)");
  expect("one revision noted in two sections accepted", 0,
    { "a.md": H + "> **Rev 14 (2026-11-23).** here.\n\n> **Rev 14 (2026-11-23).** and here.\n" });
  expect("a callout with no date is not counted against a dated one", 0,
    { "a.md": H + "> **Rev 18 (2026-11-25) — x.**\n\n> **Rev 18 (§4.2) — y.**\n" });
  expect("a callout without the blockquote is read", 1,
    { "a.md": H + "**Rev 5 (2026-08-18):** x\n\n> **Rev 5 (2026-08-19) — y.**\n" }, "Rev 5 has callouts");
  expect("the date is found later in the parentheses", 1,
    { "a.md": H + "> **Rev 7 (the principal, 2026-11-20, `OI-X-01`)** x\n\n> **Rev 7 (2026-11-21) — y.**\n" }, "Rev 7 has callouts");
  expect("an unassigned token is skipped", 0,
    { "a.md": H + "> **Rev {NP-A-001 to} (2026-11-26) — x.**\n\n> **Rev {NP-A-001 to} (2026-11-27) — y.**\n" });
  expect("fenced callouts are not read", 0,
    { "a.md": H + "```\n> **Rev 3 (2026-01-01)**\n> **Rev 3 (2026-01-02)**\n```\n" });
  expect("a file with no Revision line is not scanned (a brief quoting other documents)", 0,
    { "brief.md": "# Q\n\n> **Rev 3 (2026-01-01)** from one doc\n\n> **Rev 3 (2026-01-02)** from another\n", "a.md": H });
  expect("nested directories are scanned", 1,
    { "sub/b.md": H + "> **Rev 2 (2026-01-01)**\n> **Rev 2 (2026-01-02)**\n" }, "docs/sub/b.md");
  expect("an empty scope is not a pass", 1, {});

  rmSync(root, { recursive: true, force: true });
  console.log("check-rev-callouts self-test");
  if (failures.length) {
    console.error(`\nSELF-TEST FAIL — ${failures.length} assertion(s):`);
    for (const f of failures) console.error("  " + f);
    process.exit(1);
  }
  console.log("  one number with two dates proven to fail; one revision in two places, undated callouts, tokens, fences and");
  console.log("  files with no revision proven not to");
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
const viol: string[] = [];
let count = 0;
for (const f of revised) {
  const text = readFileSync(f, "utf8");
  count += callouts(text).length;
  for (const v of collisions(text)) viol.push(`${relative(".", f)}: ${v}`);
}
console.log(`scanned: ${revised.length} revised Markdown files under docs/, ${count} revision callouts`);
console.log(`No revision number is claimed by two callouts with different dates:  ${viol.length ? "FAIL" : "PASS"}`);
viol.forEach((v) => console.log("   " + v));
if (viol.length) {
  console.log("\nOne revision has one date, so a number with two dates names two revisions. Find each callout's change in");
  console.log("the document's history and renumber the callout to that row (PR #1109 is the worked case). If the date is");
  console.log("the error, correct the date.");
}
process.exit(viol.length ? 1 : 0);
