#!/usr/bin/env bun
/**
 * check-conflict-markers.ts — no tracked file holds a merge-conflict marker.
 *
 * Why this exists. #1482 merged with an unresolved conflict block in
 * docs/np_acc_priority_001.md §8: two copies of six open-item rows between the
 * opening and closing markers, one copy stale. Every other gate passed. A table
 * row is still a table row, a heading check does not read marker lines, and the
 * file still had its serial, so nothing in CI looked at the one thing wrong. It
 * was found by a person reading the file a day later (#1490 removed it).
 *
 * The rule: a line that starts with exactly seven `<`, `>` or `|` characters,
 * followed by a space or the end of the line, is a marker that git writes into a
 * conflicted file (`|` is the base section of the diff3 style). Such a line fails
 * wherever it is, except:
 *   - inside a fenced code block (``` or ~~~) of a Markdown file, where a
 *     document may show what a conflict looks like;
 *   - in a binary file (one with a NUL byte), which git does not mark.
 * The `=======` separator is not checked on its own: seven `=` under a line of text
 * is a legitimate Markdown heading, and a conflict always has an opening marker,
 * which is caught. Eight or more of a character, or an indented run, is not a
 * marker and passes.
 *
 * Scope: every file git tracks (`git ls-files`), so the whole tree. Untracked
 * files are not read. It runs in the unconditional `section-refs` job with the
 * other repo-wide rules (a repo-wide population has no narrower relevance list,
 * NP-SW-CI-001 §5.0).
 *
 * The self-test builds its fixtures in a temporary git repository, and writes
 * every marker as `"<".repeat(7)` and the like, so this file holds no marker
 * line of its own.
 *
 *   bun scripts/check-conflict-markers.ts               check the repository
 *   bun scripts/check-conflict-markers.ts --self-test
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-conflict-markers.ts --self-test
 * CI-Scans: every file git tracks, for a line that is a merge-conflict marker
 * CI-Scan-Paths: <tree>
 */
import { execFileSync } from "child_process";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join, resolve } from "path";

const ROOT = resolve(dirname(new URL(import.meta.url).pathname), "..");

/** `<<<<<<< `, `>>>>>>> `, `||||||| ` at the start of a line, or the bare run of seven. */
const MARKER = /^([<>|])\1{6}(?: |$)/;
/** A Markdown code fence: three or more backticks or tildes, indented at most three spaces. */
const FENCE = /^ {0,3}(`{3,}|~{3,})/;

export interface Finding { file: string; line: number; text: string }

/** The marker lines of one file's text. Fenced code in a Markdown file is skipped. */
export function scanText(file: string, text: string): Finding[] {
  const out: Finding[] = [];
  const markdown = /\.(md|markdown)$/i.test(file);
  let fence: string | null = null; // the opening run, while inside a fence
  text.split("\n").forEach((raw, i) => {
    const line = raw.replace(/\r$/, "");
    if (markdown) {
      const f = FENCE.exec(line);
      if (fence === null && f) { fence = f[1]!; return; }
      // A fence closes on a run of the same character at least as long as the one that opened it.
      if (fence !== null) {
        if (f && f[1]![0] === fence[0] && f[1]!.length >= fence.length && line.trim() === f[1]) fence = null;
        return;
      }
    }
    if (MARKER.test(line)) out.push({ file, line: i + 1, text: line });
  });
  return out;
}

/** Every finding in the files git tracks under `root`, and how many text files were read. */
export function scanRepo(root: string): { found: Finding[]; scanned: number } {
  const files = execFileSync("git", ["ls-files", "-z"], { cwd: root, encoding: "utf8", maxBuffer: 1 << 28 })
    .split("\0").filter(Boolean);
  const out: Finding[] = [];
  let scanned = 0;
  for (const f of files) {
    let buf: Buffer;
    try { buf = readFileSync(join(root, f)); } catch { continue; } // tracked but deleted in the work tree
    if (buf.subarray(0, 8192).includes(0)) continue; // binary
    scanned++;
    out.push(...scanText(f, buf.toString("utf8")));
  }
  return { found: out, scanned };
}

/** Prints the findings and the `scanned: <n>` line that check-gate-coverage's population probe reads. */
function report(found: Finding[], scanned: number): number {
  for (const f of found) console.log(`::error file=${f.file},line=${f.line}::merge-conflict marker: ${f.text}`);
  console.log(`scanned: ${scanned} tracked text file(s)`);
  if (found.length === 0) {
    console.log("No merge-conflict marker in any tracked file. PASS");
    return 0;
  }
  const files = new Set(found.map((f) => f.file)).size;
  console.log(`\n${found.length} merge-conflict marker line(s) in ${files} file(s). Resolve the conflict: keep one version of the block and delete the markers.`);
  return 1;
}

// ── self-test ────────────────────────────────────────────────────────────────
function selfTest(): number {
  const lt = "<".repeat(7), gt = ">".repeat(7), bar = "|".repeat(7), eq = "=".repeat(7);
  const conflict = `${lt} HEAD\nmine\n${eq}\ntheirs\n${gt} origin/main\n`;
  let failures = 0;
  const check = (ok: boolean, name: string) => {
    console.log(`${ok ? "PASS" : "FAIL"}: ${name}`);
    if (!ok) failures++;
  };

  // Text-level cases.
  check(scanText("a.md", `# T\n\n${conflict}`).length === 2, "a conflict in a Markdown body fails on both markers");
  check(scanText("a.ts", conflict).length === 2, "a conflict in source fails");
  check(scanText("a.md", `${lt}\nx\n${gt}\n`).length === 2, "a bare marker run with no label fails");
  check(scanText("a.md", `${lt} a\n${bar} base\n${eq}\n${gt} b\n`).length === 3, "the diff3 base marker fails too");
  check(scanText("a.md", `x\r\n${lt} HEAD\r\n`).length === 1, "a marker on a CRLF line fails");
  check(scanText("a.md", "```\n" + conflict + "```\n").length === 0, "a conflict inside a backtick fence in Markdown passes");
  check(scanText("a.md", "~~~text\n" + conflict + "~~~\n").length === 0, "inside a tilde fence passes");
  check(scanText("a.md", "````\n```\n" + conflict + "```\n````\n").length === 0, "a shorter fence inside a longer one does not close it");
  check(scanText("a.md", "```\nx\n```\n" + conflict).length === 2, "after a fence closes, a marker fails again");
  check(scanText("a.ts", "```\n" + conflict + "```\n").length === 2, "fences are not honoured outside Markdown");
  check(scanText("a.md", `Title\n${eq}\n`).length === 0, "seven = under a line (a Markdown heading) passes");
  check(scanText("a.md", `${lt}< x\n${gt}> y\n`).length === 0, "eight of a character is not a marker");
  check(scanText("a.md", `  ${lt} x\n`).length === 0, "an indented run is not a marker");
  check(scanText("a.md", `${lt}x\n`).length === 0, "seven followed by text with no space is not a marker");
  check(scanText("a.md", "`" + lt + " HEAD`\n").length === 0, "a marker quoted inline in backticks passes");

  // Repository-level cases, in a real git repository.
  const dir = mkdtempSync(join(tmpdir(), "conflict-markers-"));
  try {
    const git = (...a: string[]) => execFileSync("git", a, { cwd: dir, stdio: "pipe" });
    git("init", "-q");
    mkdirSync(join(dir, "docs"));
    writeFileSync(join(dir, "docs", "clean.md"), "# Clean\n\nNothing here.\n");
    writeFileSync(join(dir, "docs", "example.md"), "# How a conflict looks\n\n```\n" + conflict + "```\n");
    writeFileSync(join(dir, "blob.bin"), Buffer.concat([Buffer.from([0, 1, 2]), Buffer.from(conflict)]));
    writeFileSync(join(dir, "untracked.md"), conflict);
    git("add", "docs", "blob.bin");
    const clean = scanRepo(dir);
    check(clean.found.length === 0, "a clean tree, a fenced example, a binary and an untracked file all pass");
    check(clean.scanned === 2, "only tracked text files are counted (the binary and the untracked file are not)");
    writeFileSync(join(dir, "docs", "bad.md"), `# Bad\n\n${conflict}`);
    git("add", "docs/bad.md");
    const { found } = scanRepo(dir);
    check(found.length === 2 && found.every((f) => f.file === "docs/bad.md"), "a tracked file with a conflict fails, and only it is named");
    check(found[0]!.line === 3, "the finding names the marker's line");
    check(report(found, 3) === 1, "the report exits 1 when there is a finding");
    check(report([], 3) === 0, "and 0 when there is none");
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }

  // This file holds no marker of its own.
  check(scanText("scripts/check-conflict-markers.ts", readFileSync(new URL(import.meta.url), "utf8")).length === 0,
    "this script's own source has no marker line");

  console.log(failures === 0 ? "\nALL PASS" : `\n${failures} FAILED`);
  return failures === 0 ? 0 : 1;
}

if (import.meta.main) {
  const args = process.argv.slice(2);
  if (args.includes("--self-test")) process.exit(selfTest());
  if (args.length > 0) {
    console.error(`unknown argument: ${args[0]}\nusage: bun scripts/check-conflict-markers.ts [--self-test]`);
    process.exit(2);
  }
  const { found, scanned } = scanRepo(ROOT);
  process.exit(report(found, scanned));
}
