#!/usr/bin/env bun
/**
 * stage-user-docs.ts — collect every user document into one folder, so each platform's installation package carries them.
 *
 * What counts as a user document (the principal, 2026-12-01): a document a warranty owner or a user may need to read. They live in
 * docs/external-facing/. Controlled documents that are user documents stay where they are and are LISTED in docs/external-facing/README.md as
 * relative links of the form `../np_<name>.md`; this script reads those links, so adding a link there adds the document to every
 * package and there is no second list to keep in step.
 *
 * A controlled document whose **Status:** says DRAFT is NOT packaged. NP-IFU-001 says nothing in it may be shown to a user until its
 * release gate is met, and a package is shown to a user. It is listed in MANIFEST.txt as excluded, with the reason, and joins the
 * package the build after its status stops saying DRAFT. Documents in docs/external-facing/ itself are not controlled and are always packaged.
 *
 * Output: <out>/user-docs/docs/external-facing/**, <out>/user-docs/docs/<controlled>.md and <out>/user-docs/MANIFEST.txt. The tree mirrors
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

export type Controlled = { file: string; status: string; included: boolean };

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

/** A controlled document is packaged unless its status says DRAFT (or it has no status to read: fail closed). */
export function isPackaged(status: string): boolean {
  return status !== "" && !/\bDRAFT\b/i.test(status);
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
    return { file, status, included: isPackaged(status) };
  });
  return { userDocs, controlled };
}

function main() {
  const args = process.argv.slice(2);
  const { userDocs, controlled } = collect();
  if (args.includes("--check")) {
    console.log(`stage-user-docs: ${userDocs.length} user document(s), ${controlled.filter((c) => c.included).length} controlled packaged, ${controlled.filter((c) => !c.included).length} withheld`);
    return;
  }
  const i = args.indexOf("--out");
  if (i < 0 || !args[i + 1]) {
    console.error("usage: bun scripts/stage-user-docs.ts --out <dir> | --check");
    process.exit(2);
  }
  const dest = join(resolve(args[i + 1]), "user-docs");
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
    if (c.included) {
      cpSync(join(root, "docs", c.file), join(dest, "docs", c.file));
      lines.push(`included  docs/${c.file}  (${c.status.slice(0, 40)})`);
    } else {
      lines.push(`withheld  docs/${c.file}  (status: ${c.status.slice(0, 40) || "none"}; a draft is not shown to a user)`);
    }
  }
  writeFileSync(join(dest, "MANIFEST.txt"), lines.join("\n") + "\n");
  console.log(lines.join("\n"));
}

if (import.meta.main) main();
