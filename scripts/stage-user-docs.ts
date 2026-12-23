#!/usr/bin/env bun
/**
 * stage-user-docs.ts — collect every user document into one folder, so each platform's installation package carries them.
 *
 * What counts as a user document (the principal, 2026-12-01): a document a warranty owner or a user may need to read. They live in
 * docs/external-facing/. Controlled documents that are user documents stay where they are and are LISTED in docs/external-facing/README.md as
 * relative links of the form `../np_<name>.md`; this script reads those links, so adding a link there adds the document to every
 * package and there is no second list to keep in step.
 *
 * A draft is packaged like any other document (the principal, 2026-12-01): every document the README lists ships, whatever its status.
 * A linked controlled document that has no readable **Status:** line is still packaged; the manifest records its status as it reads.
 *
 * Output: <out>/user-docs/docs/external-facing/**, <out>/user-docs/docs/<controlled>.md, <out>/user-docs/docs/GLOSSARY.md and <out>/user-docs/MANIFEST.txt. The tree mirrors
 * docs/, so the relative links between the documents still resolve. Every platform build calls this script and ships <out>/user-docs:
 *   Android  app/android/app/build.gradle.kts   assets/user-docs/
 *   Desktop  app/NeurOneUI/desktop/build.gradle.kts   <app resources>/common/user-docs/ (macOS, Windows and Linux packages)
 *   Browser  app/NeurOneUI/web/build.gradle.kts   <site root>/user-docs/
 *   iOS      app/NeurOneUI/iosApp/project.yml    <app bundle>/user-docs/ (a folder reference)
 *
 * Usage: bun scripts/stage-user-docs.ts --out <dir>      stage (the output folder is emptied first)
 *        bun scripts/stage-user-docs.ts --check          verify the sources only: every linked document exists and is readable
 *
 * CI-Kind: tool
 */
import { cpSync, existsSync, mkdirSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from "fs";
import { dirname, join, relative, resolve } from "path";

const root = resolve(dirname(import.meta.path), "..");
const userDoc = join(root, "docs/external-facing");
const readme = join(userDoc, "README.md");

export type Controlled = { file: string; status: string };

/** The controlled documents the README links, in README order, de-duplicated. */
export function linkedControlled(readmeText: string): string[] {
  const seen: string[] = [];
  for (const m of readmeText.matchAll(/\]\(\.\.\/(np_[a-z0-9_]+\.md)\)/g)) if (!seen.includes(m[1])) seen.push(m[1]);
  return seen;
}

/** The **Status:** line of a controlled document, or "" when there is none. */
export function statusOf(text: string): string {
  const m = text.match(/^\*\*Status:\*\*\s*(.+)$/m);
  return m ? m[1].trim() : "";
}

function walk(dir: string): string[] {
  return readdirSync(dir).flatMap((n) => {
    const p = join(dir, n);
    return statSync(p).isDirectory() ? walk(p) : [p];
  });
}

export function collect(): { userDocs: string[]; controlled: Controlled[] } {
  const userDocs = walk(userDoc).filter((p) => p.endsWith(".md")).sort();
  const controlled = linkedControlled(readFileSync(readme, "utf8")).map((file) => {
    const p = join(root, "docs", file);
    if (!existsSync(p)) throw new Error(`docs/external-facing/README.md links ../${file}, which does not exist`);
    const status = statusOf(readFileSync(p, "utf8"));
    return { file, status };
  });
  return { userDocs, controlled };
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

function main() {
  const args = process.argv.slice(2);
  const { userDocs, controlled } = collect();
  if (args.includes("--check")) {
    console.log(`stage-user-docs: ${userDocs.length} user document(s), ${controlled.length} controlled document(s) packaged`);
    return;
  }
  const out = flagValue(args, "--out");
  if (out === undefined) {
    console.error("usage: bun scripts/stage-user-docs.ts --out <dir> | --check");
    process.exit(2);
  }
  const dest = join(resolve(out), "user-docs");
  rmSync(dest, { recursive: true, force: true });
  mkdirSync(join(dest, "docs/external-facing"), { recursive: true });
  const lines = ["NeurOne user documents (staged by scripts/stage-user-docs.ts)", ""];
  for (const p of userDocs) {
    const rel = relative(userDoc, p);
    mkdirSync(dirname(join(dest, "docs/external-facing", rel)), { recursive: true });
    cpSync(p, join(dest, "docs/external-facing", rel));
    lines.push(`included  docs/external-facing/${rel}`);
  }
  for (const c of controlled) {
    cpSync(join(root, "docs", c.file), join(dest, "docs", c.file));
    lines.push(`included  docs/${c.file}  (${c.status.slice(0, 40) || "no status line"})`);
  }
  // Every packaged document links the first use of a term to the glossary (NP-CONV-001 §4.5), so the glossary ships too.
  cpSync(join(root, "docs/GLOSSARY.md"), join(dest, "docs/GLOSSARY.md"));
  lines.push("included  docs/GLOSSARY.md  (the glossary every packaged document links)");
  writeFileSync(join(dest, "MANIFEST.txt"), lines.join("\n") + "\n");
  console.log(lines.join("\n"));
}

if (import.meta.main) main();
