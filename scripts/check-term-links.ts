#!/usr/bin/env bun
/**
 * check-term-links.ts — a term's first use in a document links to its definition, and every reference a document's
 * front matter lists is a link (NP-CONV-001 §4.5).
 *
 * Why this exists. The document set defines its terms in many places: a few hundred abbreviations in an old
 * abbreviations file, NeurOne's own terms in CLAUDE.md and the reference files, and the rest nowhere a reader could
 * find from the page they were reading. The principal set the rule on 2026-12-13: every document links the first use
 * of each term to a definition, terms used in more than one document have one entry in a single glossary
 * (docs/GLOSSARY.md), and every reference the `**References:**` field lists is a link. A rule like this rots the day
 * after a sweep unless something checks it, so the sweep and the check are one script.
 *
 * What it reads. docs/GLOSSARY.md: each `### <term>` entry, its `Forms:` line (the exact strings the term is written as,
 * in backticks; `Forms: none (…)` means the term is ambiguous in this corpus and is linked by hand), and its `Source:`
 * links. A source link to a file in the repository (not a URL, not an anchor) marks that file as the term's defining
 * document, where the term is not linked back. A source URL of an entry in the standards section is the official page
 * of that standard, which a `**References:**` field links to directly.
 *
 * The rules, for every Markdown document in scope (SCOPE below):
 *   A. the first use of each glossary term in the body is a link. The body is everything after the front matter (the
 *      fields up to the first `---`, or the H1 alone in a file without fields), less: change logs (a section whose
 *      heading names a revision history, change log or document history, and any `**Rev N (…)` revision note),
 *      headings, fenced code, inline code, HTML, URLs and the targets of links. An existing link of any target counts:
 *      the rule asks for a link to a definition, and the author may have linked a better one. Within a longer term the
 *      shorter one is not a use (`IEC 62304` is not a use of `IEC`; `HD-tDCS` not of `tDCS`), and a plural `s` is
 *      the same term;
 *   B. every reference in the `**References:**` field that can be resolved is a link: a document serial (`NP-SW-001`,
 *      to its file), CLAUDE.md, a path in the repository, a standard or regulation with a glossary entry (to its
 *      official page), and a GitHub issue or pull request number. An item that resolves to nothing is reported by
 *      --list-unresolved and does not fail: the field is free text.
 *
 *   bun scripts/check-term-links.ts               check; exit 1 on any unlinked first use or reference
 *   bun scripts/check-term-links.ts --fix         write the links
 *   bun scripts/check-term-links.ts --list-unresolved   print the References items nothing resolves
 *   bun scripts/check-term-links.ts --self-test
 *
 * A new glossary entry makes the check fail wherever the term is used and unlinked; `--fix` writes those links, and
 * each controlled document it touches takes a revision fragment section (docs/revisions/README.md).
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-term-links.ts --self-test
 * CI-Scans: docs/GLOSSARY.md and the body and References field of every document under docs/ in SCOPE
 * CI-Scan-Paths: docs/**
 */
import { existsSync, mkdtempSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync, mkdirSync } from "node:fs";
import { dirname, join, posix, relative, resolve } from "node:path";
import { tmpdir } from "node:os";
import { execSync } from "node:child_process";

export const GLOSSARY = "docs/GLOSSARY.md";

/** Files under docs/ that are not checked, and why. */
const EXCLUDED: Array<[RegExp, string]> = [
  [/^docs\/GLOSSARY\.md$/, "the definitions themselves"],
  [/^docs\/superseded\//, "frozen history"],
  [/^docs\/revisions\//, "revision fragments: change log text"],
  [/^docs\/reference\/[a-z0-9-]+-revision-history\.md$/, "change logs"],
  [/^docs\/status\/(completed-decisions|document-register|pr-defect-retrospective)\.md$/, "logs: dated entries, frozen or appended at merge"],
  [/^docs\/status\/pending-decisions\.md$/, "edited only through fragment ## OPEN hunks (check-revision-fragments rule M)"],
  [/^docs\/human-input\/README\.md$/, "edited only through fragment ## INPUT hunks (check-revision-fragments rule M)"],
];
export const inScope = (rel: string): boolean => rel.endsWith(".md") && rel.startsWith("docs/") && !EXCLUDED.some(([re]) => re.test(rel));

// ---------------------------------------------------------------------------------------------------------------
// Glossary

export interface Term {
  heading: string;
  anchor: string;
  forms: string[];
  /** Repository files (relative to the root) that define the term: it is not linked back in them. */
  definedIn: string[];
  /** The first external URL of the entry's Source, if any. */
  url: string | null;
  /** In the standards section: a References field links the URL directly. */
  standard: boolean;
}

/** GitHub's heading slug: lower case, drop what is not a letter, digit, space, hyphen or underscore, spaces to hyphens. */
export function slug(heading: string): string {
  return heading.trim().toLowerCase().replace(/[^\p{L}\p{M}\p{N}\p{Pc} -]/gu, "").replace(/ /g, "-");
}

/** A CommonMark fence tracker: true for a fence line or a line inside a fence. A fence closes only on the same character,
 *  at least as long, with nothing after it, so a ```` fence that quotes a ``` fence stays open. */
export function fenceTracker(): (line: string) => boolean {
  let open: { ch: string; n: number } | null = null;
  return (line: string) => {
    const m = /^ {0,3}(`{3,}|~{3,})(.*)$/.exec(line);
    if (!open) {
      if (m && !(m[1][0] === "`" && m[2].includes("`"))) { open = { ch: m[1][0], n: m[1].length }; return true; }
      return false;
    }
    if (m && m[1][0] === open.ch && m[1].length >= open.n && m[2].trim() === "") open = null;
    return true;
  };
}

/** Heading text without HTML: everything from a `<` to the next `>` (or to the end) is dropped, by a scan, so no partial
 *  tag can survive the way it can after one regex pass. The result is only slugged and compared with anchors, never rendered. */
export function stripTags(s: string): string {
  let out = "";
  let inTag = false;
  for (const ch of s) {
    if (inTag) { if (ch === ">") inTag = false; continue; }
    if (ch === "<") { inTag = true; continue; }
    if (ch !== ">") out += ch;
  }
  return out;
}

/** Every heading slug in a Markdown text, with GitHub's -1, -2 suffixes for repeats. */
export function anchorsOf(text: string): Set<string> {
  const out = new Set<string>();
  const count = new Map<string, number>();
  const inFence = fenceTracker();
  for (const line of text.split("\n")) {
    if (inFence(line)) continue;
    const m = /^#{1,6}\s+(.*?)\s*#*\s*$/.exec(line);
    if (!m) continue;
    const plain = stripTags(m[1].replace(/!?\[([^\]]*)\]\([^)]*\)/g, "$1").replace(/`/g, ""));
    const s = slug(plain);
    const n = count.get(s) ?? 0;
    out.add(n === 0 ? s : `${s}-${n}`);
    count.set(s, n + 1);
  }
  return out;
}

export function parseGlossary(text: string, glossaryPath = GLOSSARY): { terms: Term[]; errors: string[] } {
  const terms: Term[] = [];
  const errors: string[] = [];
  const lines = text.split("\n");
  const count = new Map<string, number>();
  let section = "";
  let cur: Term | null = null;
  let sawForms = false;
  const finish = () => {
    if (cur && !sawForms) errors.push(`${glossaryPath}: entry "${cur.heading}" has no Forms: line`);
    if (cur) terms.push(cur);
    cur = null;
  };
  for (const line of lines) {
    const h2 = /^## (.*)$/.exec(line);
    if (h2) { finish(); section = h2[1]; continue; }
    const h3 = /^### (.*?)\s*$/.exec(line);
    if (h3) {
      finish();
      const s = slug(h3[1].replace(/`/g, ""));
      const n = count.get(s) ?? 0;
      count.set(s, n + 1);
      cur = { heading: h3[1], anchor: n === 0 ? s : `${s}-${n}`, forms: [], definedIn: [], url: null, standard: /standard|regulation/i.test(section) };
      sawForms = false;
      continue;
    }
    if (!cur) continue;
    const fm = /^Forms:\s*(.*)$/.exec(line);
    if (fm) {
      sawForms = true;
      const [formsPart, sourcePart = ""] = fm[1].split(/\s+·\s+Source:\s*/);
      if (!/^none\b/i.test(formsPart.trim())) {
        for (const m of formsPart.matchAll(/`([^`]+)`/g)) {
          const f = m[1];
          if (f.length < 2) errors.push(`${glossaryPath}: "${cur.heading}" form \`${f}\` is shorter than 2 characters`);
          else cur.forms.push(f);
        }
        if (cur.forms.length === 0) errors.push(`${glossaryPath}: "${cur.heading}" Forms: lists no form (write \`Forms: none (why)\` to link by hand)`);
      }
      for (const m of sourcePart.matchAll(/\]\(([^)\s]+)\)/g)) {
        const target = m[1];
        if (/^https?:\/\//.test(target)) { cur.url ??= target; continue; }
        if (target.startsWith("#")) continue;
        const file = posix.normalize(posix.join(posix.dirname(glossaryPath), target.split("#")[0]));
        if (!cur.definedIn.includes(file)) cur.definedIn.push(file);
      }
    }
  }
  finish();
  return { terms, errors };
}

// ---------------------------------------------------------------------------------------------------------------
// Matching

const esc = (s: string) => s.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");

/** The case variants a form is matched in: as written, and for a multi-word phrase, with its first letter's case swapped. */
function variants(form: string): string[] {
  const out = new Set([form]);
  if (/\s/.test(form) && /^[A-Za-z]/.test(form) && /[a-z]/.test(form.slice(1))) {
    const c = form[0];
    out.add((c === c.toUpperCase() ? c.toLowerCase() : c.toUpperCase()) + form.slice(1));
  }
  return [...out];
}

export interface Matcher { re: RegExp; termOf: Map<string, Term> }

export function buildMatcher(terms: Term[]): Matcher {
  const termOf = new Map<string, Term>();
  for (const t of terms) for (const f of t.forms) for (const v of variants(f)) if (!termOf.has(v)) termOf.set(v, t);
  const alts = [...termOf.keys()].sort((a, b) => b.length - a.length).map(esc);
  // Before: not a letter, digit, underscore, hyphen, dot, slash, hash, at or backslash. After: not a letter, digit or
  // underscore, nor a hyphen or dot followed by one (HD-tDCS is not tDCS; EEG.md is a file name). A plural s or es is the term.
  const re = alts.length === 0 ? /(?!)/gu : new RegExp(String.raw`(?<![\p{L}\p{N}_\-./#@\\])(${alts.join("|")})(?:e?s)?(?![\p{L}\p{N}_]|[-.][\p{L}\p{N}])`, "gu");
  return { re, termOf };
}

/** Ranges of a line that are not prose: inline code, link targets, URLs, HTML, and (separately) link texts. */
function protectedRanges(line: string): { skip: Array<[number, number]>; linkText: Array<[number, number]> } {
  const skip: Array<[number, number]> = [];
  const linkText: Array<[number, number]> = [];
  for (const m of line.matchAll(/`+[^`]*`+/g)) skip.push([m.index!, m.index! + m[0].length]);
  for (const m of line.matchAll(/<!--.*?-->|<[A-Za-z/][^>]*>|<https?:[^>]*>/g)) skip.push([m.index!, m.index! + m[0].length]);
  for (const m of line.matchAll(/https?:\/\/[^\s)>\]]+/g)) skip.push([m.index!, m.index! + m[0].length]);
  // [text](target) and ![alt](src): the text is linked, the target is not prose.
  for (const m of line.matchAll(/(!?)\[((?:[^\[\]]|\[[^\]]*\])*)\]\(([^)\s]*(?:\s+"[^"]*")?)\)/g)) {
    const start = m.index!;
    const textStart = start + m[1].length + 1;
    const textEnd = textStart + m[2].length;
    if (m[1]) skip.push([start, start + m[0].length]);
    else { linkText.push([textStart, textEnd]); skip.push([textEnd, start + m[0].length]); }
  }
  // [text][ref] reference links
  for (const m of line.matchAll(/\[([^\]]+)\]\[[^\]]*\]/g)) linkText.push([m.index! + 1, m.index! + 1 + m[1].length]);
  return { skip, linkText };
}
const within = (rs: Array<[number, number]>, a: number, b: number) => rs.some(([s, e]) => a >= s && b <= e);
const overlaps = (rs: Array<[number, number]>, a: number, b: number) => rs.some(([s, e]) => a < e && b > s);

const CHANGELOG_HEADING = /revision history|change ?log|document history|history of changes|revision notes/i;
const REV_NOTE = /^\s*(?:>\s*)*\*\*Rev(?:ision)?\s+[\w{]/;

/** The index of the first body line: after the front-matter fields' closing `---`, or after the H1. */
export function bodyStart(lines: string[]): number {
  let i = 0;
  if (lines[0]?.trim() === "---") { // YAML front matter
    for (i = 1; i < lines.length && lines[i].trim() !== "---"; i++);
    return i + 1;
  }
  const stop = lines.findIndex((l, k) => k > 0 && (/^#{2,6} /.test(l) || /^\s*(```|~~~)/.test(l)));
  const head = lines.slice(0, stop < 0 ? 60 : Math.min(stop, 60)).join("\n");
  const hasFields = /^\*\*(Project|Document|Revision|Status|References):\*\*/m.test(head);
  if (hasFields) {
    for (i = 0; i < lines.length; i++) if (/^\s*---+\s*$/.test(lines[i]) && i > 0) return i + 1;
  }
  for (i = 0; i < Math.min(lines.length, 10); i++) if (/^# /.test(lines[i])) return i + 1;
  return 0;
}

export interface Finding { file: string; line: number; text: string; term?: string }

/** Rule A for one document: return the new text and what was (or would be) linked. */
export function linkFirstUses(rel: string, text: string, terms: Term[], matcher: Matcher, glossaryPath = GLOSSARY): { text: string; findings: Finding[] } {
  const lines = text.split("\n");
  const done = new Set<Term>(terms.filter((t) => t.definedIn.includes(rel)));
  const findings: Finding[] = [];
  const toGlossary = posix.relative(posix.dirname(rel), glossaryPath);
  const inFence = fenceTracker();
  let skipLevel = 0; // inside a change-log section of this heading level
  let inRevNote = false;
  for (let i = bodyStart(lines); i < lines.length; i++) {
    const line = lines[i];
    if (inFence(line)) continue;
    const h = /^(#{1,6})\s+(.*)$/.exec(line);
    if (h) {
      const level = h[1].length;
      if (skipLevel && level <= skipLevel) skipLevel = 0;
      if (!skipLevel && CHANGELOG_HEADING.test(h[2])) skipLevel = level;
      continue;
    }
    if (skipLevel) continue;
    if (line.trim() === "") { inRevNote = false; continue; }
    if (REV_NOTE.test(line)) inRevNote = true;
    if (inRevNote) continue;
    if (/^\s*\[[^\]]+\]:\s/.test(line)) continue; // reference definitions
    const { skip, linkText } = protectedRanges(line);
    const edits: Array<[number, number, string]> = [];
    matcher.re.lastIndex = 0;
    for (const m of line.matchAll(matcher.re)) {
      const a = m.index!, b = a + m[0].length;
      const term = matcher.termOf.get(m[1])!;
      if (done.has(term)) continue;
      if (overlaps(skip, a, b)) continue;
      done.add(term);
      if (within(linkText, a, b)) continue;
      edits.push([a, b, `[${m[0]}](${toGlossary}#${term.anchor})`]);
      findings.push({ file: rel, line: i + 1, text: m[0], term: term.heading });
    }
    if (edits.length) {
      let out = line;
      for (const [a, b, rep] of edits.reverse()) out = out.slice(0, a) + rep + out.slice(b);
      lines[i] = out;
    }
  }
  return { text: lines.join("\n"), findings };
}

// ---------------------------------------------------------------------------------------------------------------
// References field (rule B)

export interface RefContext {
  root: string;
  /** serial (NP-…) → repository path of its file */
  serials: Map<string, string>;
  /** standard form → official URL */
  standards: Map<string, string>;
  /** https://github.com/owner/repo, or null */
  repoUrl: string | null;
}

export function serialFiles(root: string): Map<string, string> {
  const out = new Map<string, string>();
  const add = (dir: string) => {
    if (!existsSync(join(root, dir))) return;
    for (const f of readdirSync(join(root, dir))) {
      const m = /^(np_[a-z0-9_]+)\.(md|docx|pdf)$/.exec(f);
      if (!m) continue;
      const serial = m[1].toUpperCase().replace(/_/g, "-");
      if (!out.has(serial) || (m[2] === "md" && out.get(serial)!.startsWith(`${dir}/`))) out.set(serial, `${dir}/${f}`);
      if (f.endsWith(".md")) {
        const s = /^\*\*Document:\*\*\s*`?(NP-[A-Z0-9-]+)/m.exec(readFileSync(join(root, dir, f), "utf8").slice(0, 4000))?.[1];
        if (s && !out.has(s)) out.set(s, `${dir}/${f}`);
      }
    }
  };
  add("docs");
  add("docs/superseded");
  // A serial whose file is elsewhere (NP-SIM-001 is simulator/): the first relative link of its NP-DHF-001 index row.
  const dhf = join(root, "docs/np_dhf_001.md");
  if (existsSync(dhf)) for (const row of readFileSync(dhf, "utf8").split("\n")) {
    const m = /^\|\s*\**(NP-[A-Z0-9-]+)\**\s*\|.*?\]\(((?!https?:)[^)#\s]+)\)/.exec(row);
    if (!m || out.has(m[1])) continue;
    const p = posix.normalize(posix.join("docs", m[2]));
    if (existsSync(join(root, p))) out.set(m[1], p.replace(/\/$/, ""));
  }
  return out;
}

/** The References field's lines: [first, last] line indices, or null. */
function referencesSpan(lines: string[]): [number, number] | null {
  const end = bodyStart(lines);
  for (let i = 0; i < end; i++) {
    if (/^\*\*References:\*\*/.test(lines[i])) {
      let j = i;
      while (j + 1 < end && lines[j + 1].trim() !== "" && !/^\*\*[A-Z][\w /()-]*:\*\*/.test(lines[j + 1]) && !/^---/.test(lines[j + 1])) j++;
      return [i, j];
    }
  }
  return null;
}

const SELF = "\u0000self";

export function linkReferences(rel: string, text: string, ctx: RefContext): { text: string; findings: Finding[]; unresolved: string[] } {
  const lines = text.split("\n");
  const span = referencesSpan(lines);
  const findings: Finding[] = [];
  const unresolved: string[] = [];
  if (!span) return { text, findings, unresolved };
  const fromDir = posix.dirname(rel);
  const relTo = (p: string) => posix.relative(fromDir, p) || posix.basename(p);
  const stdAlts = [...ctx.standards.keys()].sort((a, b) => b.length - a.length).map(esc);
  const patterns: Array<[RegExp, (m: RegExpMatchArray) => string | null]> = [
    [/`?(NP-[A-Z0-9]+(?:-[A-Z0-9]+)*-\d{3}[A-Z]?)`?/g, (m) => { const f = ctx.serials.get(m[1]); return f === rel ? SELF : f ? relTo(f) : null; }],
    [/`?(CLAUDE\.md)`?/g, () => relTo("CLAUDE.md")],
    [/`((?:docs|app|common|firmware|scripts|simulator|infra|ci|tools|hardware|\.github)\/[^`\s]*)`|(?<![\w/.-])((?:docs|reference)\/[\w./-]+\.md)/g, (m) => {
      const p = (m[1] ?? m[2]).replace(/[),.;:]+$/, "");
      const repoPath = p.startsWith("reference/") ? `docs/${p}` : p;
      return existsSync(join(ctx.root, repoPath.replace(/\/$/, ""))) ? relTo(repoPath.replace(/\/$/, "")) + (p.endsWith("/") ? "/" : "") : null;
    }],
    [/(?<![\w&])#(\d{1,5})\b/g, (m) => (ctx.repoUrl ? `${ctx.repoUrl}/issues/${m[1]}` : null)],
  ];
  if (stdAlts.length) {
    patterns.push([new RegExp(String.raw`(?<![\p{L}\p{N}_-])(${stdAlts.join("|")})(?::\d{4}(?:\+A\d:\d{4})?)?(?![\p{L}\p{N}_]|-\d)`, "gu"), (m) => ctx.standards.get(m[1]) ?? null]);
  }
  for (let i = span[0]; i <= span[1]; i++) {
    let line = lines[i];
    const labelEnd = i === span[0] ? line.indexOf(":**") + 3 : 0;
    const edits: Array<[number, number, string]> = [];
    const taken: Array<[number, number]> = [];
    const { skip, linkText } = protectedRanges(line);
    for (const [re, resolveTo] of patterns) {
      for (const m of line.matchAll(re)) {
        const a = m.index!, b = a + m[0].length;
        if (a < labelEnd || overlaps(taken, a, b) || overlaps(linkText, a, b) || overlaps(skip.filter(([s, e]) => !(line.slice(s, e).startsWith("`") && s === a && e === b)), a, b)) continue;
        const target = resolveTo(m);
        taken.push([a, b]);
        if (target === SELF) continue;
        if (!target) { if (re.source.startsWith("`?(NP-")) unresolved.push(m[0]); continue; }
        edits.push([a, b, `[${m[0]}](${target})`]);
        findings.push({ file: rel, line: i + 1, text: m[0] });
      }
    }
    edits.sort((x, y) => y[0] - x[0]);
    for (const [a, b, rep] of edits) line = line.slice(0, a) + rep + line.slice(b);
    lines[i] = line;
  }
  return { text: lines.join("\n"), findings, unresolved };
}

// ---------------------------------------------------------------------------------------------------------------
// Driver

function walk(root: string, dir: string, out: string[]) {
  for (const f of readdirSync(join(root, dir))) {
    const p = `${dir}/${f}`;
    if (statSync(join(root, p)).isDirectory()) walk(root, p, out);
    else if (inScope(p)) out.push(p);
  }
}

function repoUrl(root: string): string | null {
  try {
    const u = execSync("git remote get-url origin", { cwd: root, encoding: "utf8", stdio: ["ignore", "pipe", "ignore"] }).trim();
    const m = /github\.com[:/]([^/]+\/[^/.]+?)(?:\.git)?$/.exec(u);
    return m ? `https://github.com/${m[1]}` : null;
  } catch { return null; }
}

export function run(root: string, mode: "check" | "fix" | "list"): { findings: Finding[]; errors: string[]; unresolved: Map<string, string[]>; changed: string[]; scanned: number } {
  const glossaryText = readFileSync(join(root, GLOSSARY), "utf8");
  const { terms, errors } = parseGlossary(glossaryText);
  const anchors = anchorsOf(glossaryText);
  for (const t of terms) if (!anchors.has(t.anchor)) errors.push(`${GLOSSARY}: computed anchor #${t.anchor} for "${t.heading}" is not a heading anchor`);
  for (const t of terms) for (const f of t.definedIn) {
    if (!existsSync(join(root, f))) errors.push(`${GLOSSARY}: "${t.heading}" Source names ${f}, which does not exist`);
  }
  const seenForm = new Map<string, string>();
  for (const t of terms) for (const f of t.forms) {
    const prev = seenForm.get(f);
    if (prev && prev !== t.heading) errors.push(`${GLOSSARY}: form \`${f}\` is listed by both "${prev}" and "${t.heading}"`);
    seenForm.set(f, t.heading);
  }
  const matcher = buildMatcher(terms);
  const standards = new Map<string, string>();
  for (const t of terms) if (t.standard && t.url) for (const f of t.forms) standards.set(f, t.url);
  const ctx: RefContext = { root, serials: serialFiles(root), standards, repoUrl: repoUrl(root) };
  const files: string[] = [];
  walk(root, "docs", files);
  const findings: Finding[] = [];
  const unresolved = new Map<string, string[]>();
  const changed: string[] = [];
  for (const rel of files.sort()) {
    const before = readFileSync(join(root, rel), "utf8");
    const a = linkFirstUses(rel, before, terms, matcher);
    const b = linkReferences(rel, a.text, ctx);
    findings.push(...a.findings, ...b.findings);
    if (b.unresolved.length) unresolved.set(rel, b.unresolved);
    if (b.text !== before) {
      changed.push(rel);
      if (mode === "fix") writeFileSync(join(root, rel), b.text);
    }
  }
  return { findings, errors, unresolved, changed, scanned: files.length };
}

// ---------------------------------------------------------------------------------------------------------------
// Self-test

function selfTest(): void {
  const dir = mkdtempSync(join(tmpdir(), "term-links-"));
  let failures = 0;
  const expect = (cond: boolean, what: string) => { if (!cond) { failures++; console.error(`  FAIL: ${what}`); } };
  try {
    mkdirSync(join(dir, "docs/reference"), { recursive: true });
    writeFileSync(join(dir, "CLAUDE.md"), "# CLAUDE\n");
    writeFileSync(join(dir, GLOSSARY), [
      "# Glossary", "", "## Terms", "",
      "### tDCS", "", "**Transcranial direct current stimulation.** A. B.", "", "Forms: `tDCS` · Source: [W](https://example.org/tdcs)", "",
      "### HD-tDCS", "", "**High-definition tDCS.** A. B.", "", "Forms: `HD-tDCS` · Source: [W](https://example.org/hd)", "",
      "### UHDR", "", "**User Health Data Record.** A. B.", "", "Forms: `UHDR`, `User Health Data Record` · Source: [detail](reference/data.md#51-definitions)", "",
      "### LED", "", "**Light-emitting diode.** A. B.", "", "Forms: `LED` · Source: [W](https://example.org/led)", "",
      "### PD", "", "**Ambiguous.** A. B.", "", "Forms: none (photodiode or Power Delivery) · Source: NeurOne (defined here)", "",
      "## Standards and regulations", "",
      "### IEC 62304", "", "**Software life cycle.** A. B.", "", "Forms: `IEC 62304` · Source: [IEC](https://example.org/62304)", "",
      "### IEC", "", "**International Electrotechnical Commission.** A. B.", "", "Forms: `IEC` · Source: [IEC](https://example.org/iec)", "",
    ].join("\n"));
    writeFileSync(join(dir, "docs/reference/data.md"), "# Data\n\n## 5.1 Definitions\n\nUHDR is defined here.\n");
    writeFileSync(join(dir, "docs/np_x_001.md"), "# X\n\n**Project:** NeurOne\n\n**Document:** NP-X-001\n");
    const doc = [
      "# Spec", "", "**Project:** NeurOne", "", "**Document:** NP-Y-001", "",
      "**References:** CLAUDE.md §1; `NP-X-001` §2; IEC 62304:2006; `docs/reference/data.md`; #42; NP-Q-001", "", "---", "",
      "## 1. Scope", "",
      "The HD-tDCS montage drives tDCS-like current; plain tDCS here. LEDs light. UHDR stays.",
      "Second tDCS and UHDR and LED are not first uses. IEC 62304 governs; IEC alone is next.",
      "`UHDR` in code is not a use.", "",
      "## Revision history", "", "| Rev | Change |", "|---|---|", "| 1 | First IEC issue |", "",
    ].join("\n");
    writeFileSync(join(dir, "docs/np_y_001.md"), doc);
    writeFileSync(join(dir, "docs/np_z_001.md"), "# Z\n\n**Project:** NeurOne\n\n---\n\n> **Rev 2 (2026-01-01) — added the LED.**\n\nAlready [tDCS](https://elsewhere) linked. ## not heading LED\n\n### LED heading\n\nThen LED.\n");
    // bodyStart / exclusions
    expect(inScope("docs/np_y_001.md") && !inScope("docs/GLOSSARY.md") && !inScope("docs/status/pending-decisions.md"), "scope");
    const r1 = run(dir, "check");
    expect(r1.errors.length === 0, `glossary parses cleanly (${r1.errors.join("; ")})`);
    const y = r1.findings.filter((f) => f.file === "docs/np_y_001.md" && f.term).map((f) => `${f.term}@${f.line}:${f.text}`);
    expect(y.includes("HD-tDCS@13:HD-tDCS"), "HD-tDCS linked at its first use");
    expect(y.includes("tDCS@13:tDCS"), "tDCS's first use is the standalone one, not inside HD-tDCS nor tDCS-like");
    expect(y.includes("LED@13:LEDs"), "plural is the term");
    expect(y.some((s) => s.startsWith("UHDR@13")), "UHDR linked in a non-defining document");
    expect(y.includes("IEC 62304@14:IEC 62304"), "standard linked");
    expect(y.includes("IEC@14:IEC"), "IEC's first use is not inside IEC 62304, and the change log does not count");
    expect(!y.some((s) => s.startsWith("PD")), "Forms: none is never matched");
    const refs = r1.findings.filter((f) => f.file === "docs/np_y_001.md" && !f.term).map((f) => f.text);
    for (const want of ["CLAUDE.md", "`NP-X-001`", "IEC 62304:2006", "`docs/reference/data.md`"]) expect(refs.includes(want), `References links ${want}`);
    expect(r1.unresolved.get("docs/np_y_001.md")?.includes("NP-Q-001") ?? false, "an unknown serial is reported unresolved");
    const z = r1.findings.filter((f) => f.file === "docs/np_z_001.md").map((f) => `${f.term}@${f.line}`);
    expect(z.includes("LED@9"), "revision note and heading are not uses; an existing link to anywhere counts (tDCS)");
    expect(!z.some((s) => s.startsWith("tDCS")), "existing link satisfies the rule");
    const data = r1.findings.filter((f) => f.file === "docs/reference/data.md" && f.term === "UHDR");
    expect(data.length === 0, "the defining document does not link the term back");
    expect(r1.changed.includes("docs/np_y_001.md"), "check reports the change it would make");
    // --fix then check passes
    run(dir, "fix");
    const fixed = readFileSync(join(dir, "docs/np_y_001.md"), "utf8");
    expect(fixed.includes("[tDCS](GLOSSARY.md#tdcs) here"), "fix writes a relative link with the heading anchor");
    expect(fixed.includes("[`NP-X-001`](np_x_001.md)") && fixed.includes("[CLAUDE.md](../CLAUDE.md)") && fixed.includes("[IEC 62304:2006](https://example.org/62304)"), "fix links References items");
    expect(fixed.includes("[#42](https://github.com/") || !repoUrl(dir), "issue numbers link to the repository when it has a GitHub remote");
    const r2 = run(dir, "check");
    expect(r2.changed.length === 0 && r2.findings.length === 0, `after --fix the check is clean (${r2.changed.join(", ")})`);
    // a glossary error fails
    writeFileSync(join(dir, GLOSSARY), "# G\n\n## Terms\n\n### X\n\n**X.** A.\n\nSource: none\n");
    expect(run(dir, "check").errors.some((e) => e.includes("no Forms")), "an entry without Forms: is an error");
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
  if (failures) { console.error(`check-term-links self-test: ${failures} failure(s)`); process.exit(1); }
  console.log("check-term-links self-test: all cases pass");
}

if (import.meta.main) {
  const args = process.argv.slice(2);
  if (args.includes("--self-test")) { selfTest(); process.exit(0); }
  const root = resolve(dirname(new URL(import.meta.url).pathname), "..");
  const mode = args.includes("--fix") ? "fix" : args.includes("--list-unresolved") ? "list" : "check";
  const { findings, errors, unresolved, changed, scanned } = run(root, mode);
  if (mode !== "list") console.log(`scanned: ${scanned} document(s) under docs/, ${relative(root, join(root, GLOSSARY))}`);
  if (mode === "list") {
    for (const [f, items] of unresolved) console.log(`${f}: ${items.join(", ")}`);
    process.exit(0);
  }
  for (const e of errors) console.error(`ERROR ${e}`);
  if (mode === "fix") {
    console.log(`check-term-links --fix: ${findings.length} link(s) written in ${changed.length} file(s)`);
    process.exit(errors.length ? 1 : 0);
  }
  const byFile = new Map<string, Finding[]>();
  for (const f of findings) byFile.set(f.file, [...(byFile.get(f.file) ?? []), f]);
  for (const [file, fs] of byFile) {
    for (const f of fs.slice(0, 5)) console.error(`${file}:${f.line}: ${f.term ? `first use of "${f.term}" (${f.text}) is not a link` : `References item ${f.text} is not a link`}`);
    if (fs.length > 5) console.error(`${file}: … and ${fs.length - 5} more`);
  }
  if (errors.length || findings.length) {
    console.error(`\ncheck-term-links: ${findings.length} unlinked first use(s) or reference(s) in ${byFile.size} file(s), ${errors.length} glossary error(s).`);
    console.error("Run `bun scripts/check-term-links.ts --fix` to write the links (NP-CONV-001 §4.5).");
    process.exit(1);
  }
  console.log(`check-term-links: every first use and reference is linked (${relative(root, join(root, GLOSSARY))})`);
}
