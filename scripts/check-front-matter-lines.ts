#!/usr/bin/env bun
/**
 * check-front-matter-lines.ts — every front-matter field starts on its own line, after a blank line.
 *
 * Why this exists. Markdown joins consecutive lines into one paragraph. Front matter written the
 * natural way, one `**Field:**` per line with no blank line between, renders on GitHub as a single
 * run-on line: "Project: NeurOne Document: NP-CONV-001 Revision: 11 Date: …". When the rule was set
 * (docs/FRONT_MATTER_TEMPLATES.md rules 6 and 7), 257 files had fields run together that way. About 50
 * more wrote two or three fields on one line (`**Status:** … **From:** … **To:** …`), 17 had a
 * `**GitHub issue:**` line inserted into the middle of another field's wrapped sentence, and 8 had
 * a field directly under a `>` quote line, which renders inside the quote. Every one of them read
 * correctly in the raw file, so nobody could see it by reading the source.
 *
 * The rules, inside a file's front matter:
 *   A. a field line follows a blank line (or the H1). A field directly under another field's line,
 *      under a wrapped continuation of one, or under a `>` quote line fails. This also catches a
 *      field inserted between the lines of another field's wrapped value, since that insert sits
 *      directly under a non-blank line;
 *   B. no line holds a second field. A recognised field label (FIELD_NAMES) after text on the same
 *      line fails, whether joined by a sentence break, `·` or `;`. Bold text inside a field's value
 *      that is not a field name, such as `**Rev 7 (2026-11-19):**` in a Change Summary, is not a field
 *      and is not flagged.
 *
 * Front matter: the lines after the H1 (or from the top of a file without one), made of field
 * paragraphs (a paragraph whose first line starts `**Label:**`, followed by that field's wrapped
 * lines) and `>` quote blocks between them. It ends at the first `---`, heading, or paragraph that
 * is not a field. A file that opens with YAML front matter (`---` on line 1) is not scanned.
 *
 * Why a blank line and not two trailing spaces (a Markdown hard break): trailing spaces are invisible,
 * editors strip them, and scripts/assign-revisions.ts rewrites a `**Revision:**` line whole, which
 * drops them. A trailing backslash would break every script that reads the `**Revision:**` number.
 *
 * Scope: every `.md` file in the tree, skipping build and vendor directories, like
 * check-section-refs.ts. The rule names `.md` files in `docs/`, and the same fix was applied to
 * every `.md` file in the repository, so the gate holds them all and runs in the unconditional
 * `section-refs` job (a repo-wide population has no narrower relevance list, NP-SW-CI-001 §5.0).
 *
 *   bun scripts/check-front-matter-lines.ts            check the repository
 *   bun scripts/check-front-matter-lines.ts --self-test
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-front-matter-lines.ts --self-test
 * CI-Scans: the front matter of every .md file in the tree
 * CI-Scan-Paths: <tree>
 */
import { mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join, relative, resolve } from "path";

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

const ROOT = resolve(flagValue(process.argv, "--root") ?? join(import.meta.dir, ".."));

const SKIP_DIRS = new Set([
  ".git", "node_modules", "dist", "build", ".next", "out",
  "Pods", ".build", "DerivedData", ".venv", "__pycache__", ".claude",
]);

/** A field label at the start of a line: `**Label:**`. */
const LABEL = /^\*\*([A-Z][^*\n]{0,50}?):\*\*/;

/**
 * Field names, for rule B only (a second field on one line). Rule A needs no list: any line that
 * starts `**Label:**` inside the front matter is a field. Rule B cannot use "any bold label",
 * because a field's value may hold bold text ending in a colon that is not a field. These are the
 * names in docs/FRONT_MATTER_TEMPLATES.md and the ones the human-input, external-facing and
 * reference records use; add a name here when a new field is introduced.
 */
export const FIELD_NAMES = new Set([
  // docs/FRONT_MATTER_TEMPLATES.md: base and type-specific fields
  "Project", "Document", "Revision", "Date", "Status", "Effective Date", "Author", "Approved By",
  "References", "Related Issues", "Gate", "IEC 62304 Class", "Applicable Standard", "Next Review",
  "Supersedes", "Parent Document", "Change Summary", "Review Cadence", "Jurisdiction Scope", "Prepared For",
  // human-input requests and external-facing records
  "GitHub issue", "From", "To", "Response needed", "Response received", "Why now", "Sender", "Addressee",
  "Owning item", "Owning open item", "Owning open items", "Open item", "Requirement", "Related",
  // reference records, briefs and run cards
  "Program", "Parent", "Feeds", "Brief", "Effort", "Written", "First written", "Reflects", "Scope",
  "Owner of the figures", "Added", "Code", "Rule that keeps it current", "Version", "Applies to", "Sources",
]);

/** `**Name:**` after text on the same line, with the separator before it (space, `·` or `;`). */
const MID = /(\S)[ \t]+(?:[·;][ \t]+)?\*\*([A-Z][^*\n]{0,50}?):\*\*/g;

export function scan(text: string): string[] {
  const L = text.split("\n");
  const out: string[] = [];
  if (L[0]?.trim() === "---") return out;                         // YAML front matter: not this format
  let i = 0;
  const h1 = L.slice(0, 15).findIndex((l) => l.startsWith("# "));
  if (h1 >= 0) i = h1 + 1;
  const fieldLine = (j: number): void => {
    const l = L[j]!;
    const prev = j > 0 ? L[j - 1]! : "";
    if (j > 0 && prev.trim() !== "" && !prev.startsWith("# ")) {
      out.push(`${j + 1}: A: field does not start after a blank line (the line above ${prev.startsWith(">") ? "is a quote" : "is not blank"}) — ${l.slice(0, 70)}`);
    }
  };
  const secondField = (j: number): void => {
    const l = L[j]!;
    MID.lastIndex = 0;
    for (let m = MID.exec(l); m; m = MID.exec(l)) {
      if (m.index === 0 && LABEL.test(l) && l.startsWith(`**${m[2]}:**`)) continue;
      if (FIELD_NAMES.has(m[2]!)) out.push(`${j + 1}: B: a second field on one line, **${m[2]}:** — ${l.slice(0, 70)}`);
    }
  };
  while (i < L.length) {
    while (i < L.length && L[i]!.trim() === "") i++;
    if (i >= L.length) break;
    const l = L[i]!;
    if (l.trim() === "---" || l.startsWith("#")) break;
    if (l.startsWith(">")) {
      while (i < L.length && L[i]!.startsWith(">")) i++;
      continue;                                                    // a field directly below is caught as A
    }
    if (!LABEL.test(l)) break;
    for (; i < L.length; i++) {
      const c = L[i]!;
      if (c.trim() === "" || c.trim() === "---" || c.startsWith("#")) break;
      if (c.startsWith(">")) break;
      if (LABEL.test(c)) fieldLine(i);
      secondField(i);
    }
  }
  return out;
}

function* walk(dir: string): Generator<string> {
  for (const entry of readdirSync(dir).sort()) {
    if (SKIP_DIRS.has(entry)) continue;
    const full = join(dir, entry);
    let st;
    try { st = statSync(full); } catch { continue; }               // broken symlink
    if (st.isDirectory()) yield* walk(full);
    else if (entry.endsWith(".md")) yield full;
  }
}

// ── Self-test ────────────────────────────────────────────────────────────────
// Placed before any read of the real tree. Drives the real entry point against fixture trees, in
// both directions, before the checker is trusted (NP-CONV-001 §8).
if (process.argv.includes("--self-test")) {
  const box = mkdtempSync(join(tmpdir(), "np-fmlines-"));
  const failures: string[] = [];
  let n = 0;
  const run = (files: Record<string, string>) => {
    const root = join(box, `t${n++}`);
    mkdirSync(root, { recursive: true });
    for (const [rel, body] of Object.entries(files)) {
      mkdirSync(join(root, rel, ".."), { recursive: true });
      writeFileSync(join(root, rel), body);
    }
    const r = Bun.spawnSync([process.execPath, import.meta.path, "--root", root], { stdout: "pipe", stderr: "pipe" });
    return { code: r.exitCode, out: new TextDecoder().decode(r.stdout) + new TextDecoder().decode(r.stderr) };
  };
  const expect = (label: string, want: 0 | 1, files: Record<string, string>, needle?: string) => {
    const { code, out } = run(files);
    if (code !== want) failures.push(`${label} — expected exit ${want}, got ${code}\n${out}`);
    else if (needle && !out.includes(needle)) failures.push(`${label} — output lacked ${JSON.stringify(needle)}\n${out}`);
  };
  const GOOD = "# Title\n\n**Project:** NeurOne\n\n**Document:** NP-A-001\n\n**Revision:** 3\n\n**Change Summary:** **Rev 3 (2026-01-01):** wrapped\nonto a second line. **Rev 2:** earlier.\n\n---\n\n**A:** body\n**B:** body\n";

  expect("conforming front matter accepted (a wrapped value; bold in a value)", 0, { "docs/a.md": GOOD }, "PASS");
  expect("fields on consecutive lines rejected", 1,
    { "docs/a.md": "# T\n\n**Project:** NeurOne\n**Document:** NP-A-001\n\n---\n" }, "docs/a.md:4: A:");
  expect("trailing-space hard break is not a separator", 1,
    { "docs/a.md": "# T\n\n**Project:** NeurOne  \n**Revision:** 1\n\n---\n" }, "docs/a.md:4: A:");
  expect("a field directly under the H1 is accepted", 0,
    { "CLAUDE.md": "# C\n**Project:** NeurOne\n\n**Revision:** 9 (current)\n\nbody\n" });
  expect("two fields joined by a sentence break rejected", 1,
    { "docs/h.md": "# Q\n\n**Status:** DRAFT, not sent. **From:** a session. **To:** the principal\n" }, "B: a second field on one line, **From:**");
  expect("two fields joined by · rejected", 1,
    { "docs/h.md": "# Q\n\n**Written:** 2026-12-04 · **Reflects:** Rev 95\n" }, "**Reflects:**");
  expect("a field inserted into another field's wrapped value rejected", 1,
    { "docs/h.md": "# Q\n\n**Status:** decided (\"remove\n**GitHub issue:** [#1](u)\nit\").\n" }, "docs/h.md:4: A:");
  expect("a field directly under a quote rejected", 1,
    { "docs/h.md": "# Q\n\n**Status:** answered.\n\n> **Answer:** A.\n**To:** the principal\n" }, "the line above is a quote");
  expect("a field after a quote and a blank line accepted", 0,
    { "docs/h.md": "# Q\n\n**Status:** answered.\n\n> **Answer:** A.\n\n**To:** the principal\n" });
  expect("the body after --- is not scanned", 0,
    { "docs/a.md": "# T\n\n**Project:** NeurOne\n\n---\n\n**Pass:** x. **Status:** y\n**From:** z\n" });
  expect("the body after a heading is not scanned (file with no ---)", 0,
    { "README.md": "# R\n\n**Status:** v0\n\n## Use\n\n**From:** a\n**To:** b\n" });
  expect("YAML front matter is not scanned", 0, { "x/SKILL.md": "---\nname: x\n---\n**A:** 1\n**B:** 2\n" });
  expect("vendor directories are skipped", 0, { "node_modules/p/README.md": "# P\n\n**A:** 1\n**B:** 2\n" , "docs/a.md": GOOD });
  expect("nested directories are scanned", 1,
    { "docs/sub/deep/b.md": "# B\n\n**Status:** x\n**Date:** 2026-01-01\n" }, "docs/sub/deep/b.md:4");
  expect("an empty tree is not a pass", 1, {});

  rmSync(box, { recursive: true, force: true });
  console.log("check-front-matter-lines self-test");
  if (failures.length) {
    console.error(`\nSELF-TEST FAIL — ${failures.length} assertion(s):`);
    for (const f of failures) console.error("  " + f);
    process.exit(1);
  }
  console.log("  consecutive fields, hard breaks, two fields on a line, an inserted field and a field under a quote");
  console.log("  proven to fail; wrapped values, bold in a value, bodies, YAML and vendor directories proven not to");
  console.log("SELF-TEST PASS — the checker has teeth.");
  process.exit(0);
}

const files = [...walk(ROOT)];
if (files.length === 0) {
  console.error(`no Markdown files under ${ROOT} — refusing to report an empty scan as a pass`);
  process.exit(1);
}
const viol: string[] = [];
for (const f of files) for (const v of scan(readFileSync(f, "utf8"))) viol.push(`${relative(ROOT, f)}:${v}`);
console.log(`scanned: ${files.length} Markdown files (their front matter)`);
console.log(`Every front-matter field starts on its own line, after a blank line:  ${viol.length ? "FAIL" : "PASS"}`);
viol.forEach((v) => console.log("   " + v));
if (viol.length) {
  console.log("\nMarkdown joins consecutive lines, so these fields render run together on one line.");
  console.log("Fix: one field per line, with a blank line before each (docs/FRONT_MATTER_TEMPLATES.md rules 6 and 7).");
}
process.exit(viol.length ? 1 : 0);
