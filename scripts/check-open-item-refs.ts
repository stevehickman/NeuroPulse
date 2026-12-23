#!/usr/bin/env bun
/**
 * Verify that every open-item ID cited in the repository is defined somewhere.
 *
 * Why this exists. An open item is cited by its ID, and NP-CONV-001 §6 keeps every ID for good: append-only, never
 * renumbered, a closed item struck through and retained, never deleted. A citation is a promise that the reader can find
 * the item, and nothing checked it. On 2026-08-18 cdb450a14 (#279), closing `OI-HEXTILE-14`, deleted the rows of
 * `OI-HEXTILE-18` and `OI-HEXTILE-19` from NP-HW-HEXTILE-001 §11. Both stayed cited in that document, on the open-items
 * page and in the unjustified-choices register (UC-021) for four months, until #1373 restored the rows on 2026-12-11.
 * check-open-item-ids.ts reads the page for two items with one ID; it cannot see an ID with none, and three in four cited
 * IDs are defined only in their owning document, not on the page. Run on the trees before and after cdb450a14, this gate
 * reports exactly those two IDs as new.
 *
 * What is a citation. An open-item ID written in full in a tracked text file: `OI-<AREA>[-<SUB>]-<N>`, the number
 * optionally led by a capital (`OI-HUB-C08`) and followed by a small letter (`OI-FAN-01a`). `OI-X-18/19` cites
 * `OI-X-18` only: shorthand is not expanded, because reading `-19` as an ID is a guess. Not read: scripts/ (the gates and
 * their self-tests, whose fixtures invent IDs on purpose), the baseline below, fenced code in Markdown (examples), binary
 * files, and office documents outside docs/.
 *
 * What is a definition. An entry where open items are kept, and nothing else:
 *   - Where, in Markdown (outside fenced code): the open-items page, docs/status/pending-decisions.md, read with every
 *     pending fragment's `## OPEN` hunks applied in check-revision-fragments rule N's order (the fragments queued on the
 *     base first, the pull request's own last), so a pull request that raises an item through its fragment can cite it;
 *     and a controlled document (an `np_` document under docs/, superseded ones included: a superseded document keeps its
 *     items) in its open-items section: under a heading that names open items, issues or questions, follow-ups or
 *     pending items, or after a paragraph that opens "Open items" (NP-FW-EMMC-002's "Open items created by this
 *     document:"). A fragment whose hunks cannot be read or applied fails, since the items it raises cannot be read.
 *   - How, there: a line that opens with the ID once its leading markup (list marker, checkbox, heading, table pipe,
 *     bold, strike and code marks) is set aside, as a table row whose first cell opens with the ID; a heading; a
 *     checklist, bullet or numbered item with the ID in bold or struck through; or a paragraph (after a blank line, a
 *     heading or a table) that opens with the ID and `:`, `—` or `–`. Anywhere in a controlled document, a plan row also
 *     defines: a first cell that is a number or empty, and a second that opens with the ID in bold or struck through
 *     (`| **0** | **OI-FAN-01a** — … |`, NP-PLAN-FANHEALTH-001).
 *   - a .docx or .xlsx under docs/: a paragraph that opens with the ID (after a warning or bullet sign, if any) and a
 *     separator, including ` [`, as NP-PROC-FPC-001 writes `OI-LED-02 [BLOCKING …]: …`. A tracked deletion is not read.
 *   - a source file under firmware/: a comment line that opens with the ID, or a range of IDs, and `:`, `—`, `–`, `=` or
 *     ` (`, as a HAL seam is labelled (` * OI-VNS-04: np_mod_vns_hal_ppg_start() …`), when no document defines an item of
 *     its family (the ID less its number). Where documents own the family, a comment in that shape cites their item, as
 *     np_cvns_session.c's `OI-SIMFW-23: keep a latched interlock FAULT …` does.
 * Nothing else defines: an index of questions (docs/human-input/), a log (completed-decisions.md, the frozen document
 * register), docs/reference/, a callout, a paragraph opening with the ID in bold or with ` (`, a line inside a
 * paragraph, prose or a cross-reference table elsewhere, or a comment citing an item. Each only mentions it, and each
 * kept a deleted row "defined" in the first version (the review of #1415). A group label defines every ID it names
 * (`OI-PRES-01` to `OI-PRES-05`, `OI-UPG-01`, `-02`, `OI-LOG-01..04`, `OI-HUB-MAIN-01d/e`); a bare number ends a range
 * only after `..`, `…` or `–` and where the label ends, so `OI-PWR-03 – 12 V` names one ID. A lettered ID is also
 * defined by its parent's line when that names it (NP-HW-HUB-001's `OI-HUB-C17` row names `C17a`, `C17b`, `C17c`).
 *
 * The baseline. ci/open-item-refs-baseline.txt lists the IDs cited and defined nowhere when this gate was added: the
 * ID, the open item that owns its repair, and why. A listed ID passes, and the list only shrinks:
 *   B1 an entry whose ID is now defined, or no longer cited, fails until its line is removed;
 *   B2 an entry whose owning open item is not itself defined fails;
 *   B3 against a base, an entry the base's list lacked fails: a lost row is restored, never listed. A base before this
 *      gate passes with a note; a base with the gate and no list has an empty one;
 *   B4 a malformed line, or an ID listed twice, fails.
 * The owning item's row names the listed IDs by group, never in full, or its own citation would hide a repair from B1.
 *
 * What it does not do. It cannot see a citation that names the wrong item, or an ID renumbered and given to another
 * (`OI-PRIV-21` to `OI-PRIV-28`, NP-PRIV-ANALYSIS-005 §8); it does not read RISK-, REQ- or UC- IDs, or judge whether a
 * row is current. A fence indented inside a list item or a quote is read as Markdown; none holds an ID today.
 *
 * Usage:
 *     bun scripts/check-open-item-refs.ts [--base <ref> | --no-base]   exit 1 on a violation
 *     bun scripts/check-open-item-refs.ts --list-undefined   every cited ID with no definition, listed or not, and where
 *     bun scripts/check-open-item-refs.ts --self-test
 * Without --base, the base is HEAD^1 on a pull_request merge checkout (HEAD^2 exists), else there is none: B3 is not
 * checked and the run says so, except that a pull_request run (GITHUB_EVENT_NAME) fails, its checkout too shallow.
 * --no-base asks for no base: check-gate-coverage's probe (CI-Scan-Probe) runs every gate in its own job's one-commit
 * checkout, where none can be read. This gate's step, in the section-refs job, fetches two commits and passes no flag.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-open-item-refs.ts --self-test
 * CI-Scan-Probe: bun scripts/check-open-item-refs.ts --no-base
 * CI-Self-Test-Reads-Tree: imports scripts/revision-lib.ts (the fragment parser and applyOpen, shared with check-open-item-ids.ts), which a lone copy of this file does not have; every fixture is built in a temporary repository
 * CI-Scans: every open-item ID cited in a tracked text file outside scripts/, against the definitions in Markdown, in office documents under docs/ and in firmware comment labels, and ci/open-item-refs-baseline.txt as it is and as it was at the base
 * CI-Scan-Paths: <tree>
 */
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";
import { deflateRawSync, inflateRawSync } from "zlib";
import { OPEN_FILE, applyOpen, git, hunksFor, lineHash, parseFragment, pendingFragments, show } from "./revision-lib";

export const BASELINE = "ci/open-item-refs-baseline.txt";
/** This gate: a base without it predates the baseline, so B3 has nothing to compare. */
const GATE = "scripts/check-open-item-refs.ts";
/** A controlled document: an `np_` document under docs/ (superseded ones included). */
const CONTROLLED = /^docs\/(?:.+\/)?np_[a-z0-9_]+\.md$/;
/** A heading that opens a document's open-items section, and a paragraph that does. */
const OPEN_SECTION = /open[\s-]*(?:items?|issues?|questions?)|follow[\s-]?ups?|pending (?:items|decisions)/i;
const OPEN_PARAGRAPH = /^(?:\*\*|__)?open[\s-]*(?:items?|issues?|questions?)\b/i;
const ID = String.raw`OI-[A-Z0-9]+(?:-[A-Z0-9]+)*-[A-Z]?\d+[a-z]?`;
const TOKEN = new RegExp(String.raw`(?<![A-Za-z0-9_-])(${ID})(?![A-Za-z0-9_])`, "g");
const AT_START = new RegExp(String.raw`^(${ID})(?![A-Za-z0-9_])`);
const FENCE = /^ {0,3}(`{3,}|~{3,})(.*)$/;

/**
 * The open fence after `line` (its marker, such as "```"), or null outside one. CommonMark's rule: a fence closes only
 * on a line of the same character, at least as long, with nothing after it, so a `~~~~ ← scalp` drawing inside a
 * backtick fence (NP-HEX-ZM-001 §5) does not close it, and a backtick fence's info string holds no backtick.
 */
export function fenceAfter(open: string | null, line: string): string | null {
  const m = FENCE.exec(line);
  if (m === null) return open;
  if (open === null) return m[1][0] === "`" && m[2].includes("`") ? null : m[1];
  return m[1][0] === open[0] && m[1].length >= open.length && m[2].trim() === "" ? null : open;
}
const BINARY = /\.(png|jpe?g|gif|webp|ico|icns|pdf|zip|gz|tgz|xz|7z|jar|aar|so|dylib|a|o|bin|hex|elf|dfu|woff2?|ttf|otf|mp3|wav|ogg|mp4|mov|step|stp|stl|3mf|f3d|lockb|keystore|jks|p12|der|psd|pptx|xls|doc)$/i;
const OFFICE = /\.(docx|xlsx)$/i;
const FIRMWARE_SOURCE = /^firmware\/.*(\.(c|h|cc|cpp|hpp|s|S|cmake|ld)|CMakeLists\.txt)$/;

// ── Group labels ─────────────────────────────────────────────────────────────

/** The next ID of a group label: `, ` or ` / ` then an ID or a suffix (`-02`); ` to `, `..`, `…` or `–` then the ID,
 *  suffix or number that ends a range. label() takes a bare number only after `..`, `…` or `–`, and only where the
 *  label ends (`OI-LOG-01..04:`, `OI-PWR-07–10`), so a label that goes on in words ("`OI-X-01` to 5 sites", "`OI-PWR-03` –
 *  12 V", "`OI-X-01` … 40 Hz") names one ID. */
const NEXT = new RegExp(String.raw`^(?:\*\*|~~|\`)*(?:(?:,\s*|\s*\/\s*)\`?(?<item>${ID}|-[A-Z]?\d+[a-z]?)\`?|(?<sib>\s*\/\s*[a-z](?![A-Za-z0-9]))|(?<sep>\s+to\s+|\s*–\s*|\s*\.\.\s*|\s*…\s*)\`?(?<to>${ID}|-?[A-Z]?\d+[a-z]?)\`?)`);

const resolve = (prev: string, part: string): string =>
  part.startsWith("OI-") ? part : `${prev.slice(0, prev.lastIndexOf("-"))}-${part.replace(/^-/, "")}`;

/** The IDs after `from` up to and including `to`, when both are one stem and a number; otherwise `to` alone. */
function through(from: string, to: string): string[] {
  const a = /^(.*-[A-Z]?)(\d+)$/.exec(from), b = /^(.*-[A-Z]?)(\d+)$/.exec(to);
  if (!a || !b || a[1] !== b[1] || Number(b[2]) <= Number(a[2]) || Number(b[2]) - Number(a[2]) > 99) return [to];
  const out: string[] = [];
  for (let n = Number(a[2]) + 1; n <= Number(b[2]); n++) out.push(`${a[1]}${String(n).padStart(b[2].length, "0")}`);
  return out;
}

/** The IDs a label opening with `first` names, and the text after them. */
function label(first: string, rest: string): { ids: string[]; rest: string } {
  const ids = [first];
  for (let g = NEXT.exec(rest); g !== null; g = NEXT.exec(rest)) {
    const { item, sib, sep, to } = g.groups as { item?: string; sib?: string; sep?: string; to?: string };
    const prev = ids[ids.length - 1];
    if (item !== undefined) ids.push(resolve(prev, item));
    else if (sib !== undefined) { if (!/[a-z]$/.test(prev)) break; ids.push(`${prev.slice(0, -1)}${sib.replace(/[\s\/]/g, "")}`); }
    else {
      const s = sep as string, t = to as string;
      if (!/^(OI-|-)/.test(t)) {
        if (/to/.test(s)) break;
        if (!/^(?:\*\*|~~|`)*(?:\s*[:—–|,;)\]]|\s*$|\s+[-—–]\s)/.test(rest.slice(g[0].length))) break;
      }
      ids.push(...through(prev, resolve(prev, t)));
    }
    rest = rest.slice(g[0].length);
  }
  return { ids: [...new Set(ids)], rest };
}

// ── Definition forms ─────────────────────────────────────────────────────────

const MARKUP = /^(\s+|>|\|(?!\|)|[-*+](?=\s)|\d+\.(?=\s)|\[[ xX]\]|#{1,6}(?=\s)|~~|\*\*|__|`)/;
/** After the ID: a separator that makes a paragraph a labelled entry. */
const LABELLED = /^(?:\*\*|~~|`)*\s*[:—–]/;

export type Form = "row" | "plan" | "heading" | "item" | "para";

/**
 * What a Markdown line would define, and in what form; null for a line that only mentions an ID. Whether it sits where
 * open items are kept (the page, a controlled document's open-items section) is evaluate()'s to decide; only a plan row
 * defines outside one. `paraStart`: the line opens a paragraph. A callout defines nothing.
 */
export function mdDefinition(line: string, paraStart: boolean): { ids: string[]; form: Form } | null {
  if (/^\s*\|/.test(line)) {
    const cells = line.trim().replace(/^\|/, "").split("|");
    if (cells.length >= 2 && /^[\s*_~`]*(\d+[a-z]?)?[\s*_~`]*$/.test(cells[0])) {
      const m = /^\s*(?:\*\*|__|~~)+`?/.exec(cells[1]);
      const id = m ? AT_START.exec(cells[1].slice(m[0].length)) : null;
      if (id) return { ids: label(id[1], cells[1].slice(m![0].length + id[1].length)).ids, form: "plan" };
    }
  }
  let s = line, quoted = false, pipe = false, item = false, heading = false, marked = false;
  for (let m = MARKUP.exec(s); m !== null; m = MARKUP.exec(s)) {
    const t = m[1];
    if (t === ">") quoted = true;
    else if (t === "|") { if (pipe) break; pipe = true; }
    else if (/^(\[[ xX]\]|[-*+]|\d+\.)$/.test(t)) item = true;
    else if (t.startsWith("#")) heading = true;
    else if (t === "**" || t === "__" || t === "~~") marked = true;
    s = s.slice(t.length);
  }
  const m = AT_START.exec(s);
  if (m === null || quoted) return null;
  const { ids, rest } = label(m[1], s.slice(m[1].length));
  const form: Form | null = pipe ? "row" : heading ? "heading" : item ? (marked ? "item" : null)
    : paraStart && LABELLED.test(rest) ? "para" : null;
  return form === null ? null : { ids, form };
}

/** The IDs a Markdown line defines where open items are kept: mdDefinition's IDs, or none. */
export const mdDefines = (line: string, paraStart: boolean): string[] => mdDefinition(line, paraStart)?.ids ?? [];

/** The IDs an office-document paragraph defines: it opens with the ID and a separator (`:`, `—`, `–`, ` [`, ` - `). */
export function officeDefines(paragraph: string): string[] {
  const s = paragraph.replace(/^[\s\uFE0F⚠•▪▶►■□●○◦✓✔✗✘*-]+/u, "");
  const m = AT_START.exec(s);
  if (m === null) return [];
  const { ids, rest } = label(m[1], s.slice(m[1].length));
  return /^\s*(?:[:—–[]|\s-\s)/.test(rest) ? ids : [];
}

/** The IDs a firmware comment line labels: ` * OI-VNS-04: …`, `# OI-LOG-01..04: …`. */
export function codeLabel(line: string): string[] {
  const m = new RegExp(String.raw`^\s*(?:\/\/+|\/?\*+|#+|;+)\s*\`?(${ID})\`?`).exec(line);
  if (m === null) return [];
  const { ids, rest } = label(m[1], line.slice(m[0].length));
  return /^`?\s*(?:[:—–=]|\s\()/.test(rest) ? ids : [];
}

// ── Office documents ─────────────────────────────────────────────────────────

/** One member of a zip archive, read through the central directory; stored (0) and deflated (8) members only. */
export function zipMember(zip: Buffer, name: string): Buffer | null {
  let end = -1;
  for (let i = zip.length - 22; i >= Math.max(0, zip.length - 22 - 0xffff); i--) if (zip.readUInt32LE(i) === 0x06054b50) { end = i; break; }
  if (end < 0) return null;
  let p = zip.readUInt32LE(end + 16);
  for (let k = zip.readUInt16LE(end + 10); k > 0 && p + 46 <= zip.length && zip.readUInt32LE(p) === 0x02014b50; k--) {
    const method = zip.readUInt16LE(p + 10), size = zip.readUInt32LE(p + 20), n = zip.readUInt16LE(p + 28);
    const local = zip.readUInt32LE(p + 42);
    if (zip.toString("utf8", p + 46, p + 46 + n) === name && zip.readUInt32LE(local) === 0x04034b50) {
      const start = local + 30 + zip.readUInt16LE(local + 26) + zip.readUInt16LE(local + 28);
      const data = zip.subarray(start, start + size);
      return method === 0 ? Buffer.from(data) : method === 8 ? inflateRawSync(data) : null;
    }
    p += 46 + n + zip.readUInt16LE(p + 30) + zip.readUInt16LE(p + 32);
  }
  return null;
}

/** XML's five named entities and numeric references, `&amp;` last so `&amp;lt;` stays `&lt;`. */
const unescapeXml = (s: string): string => s.replace(/&#(x[0-9a-f]+|\d+);/gi, (_, n: string) => String.fromCodePoint(n[0] === "x" || n[0] === "X" ? parseInt(n.slice(1), 16) : Number(n)))
  .replace(/&lt;/g, "<").replace(/&gt;/g, ">").replace(/&quot;/g, '"').replace(/&apos;/g, "'").replace(/&amp;/g, "&");

/**
 * The text of a .docx (paragraphs) or .xlsx (shared strings), one paragraph a line: the text runs (`w:t`, `t`) read in
 * order, not the markup stripped, so field codes are not read, and neither is a tracked deletion (`w:delText`) or text
 * moved away (`w:moveFrom`, whose copy is read where it was moved to).
 */
export function officeText(zip: Buffer): string {
  const xml = (zipMember(zip, "word/document.xml") ?? zipMember(zip, "xl/sharedStrings.xml"))?.toString("utf8") ?? "";
  let out = "", run = 0, moved = 0;
  for (const [, close, tag, self, text] of xml.matchAll(/<(\/?)([A-Za-z][\w.:-]*)[^>]*?(\/?)>|([^<]+)/g)) {
    if (text !== undefined) { if (run > 0 && moved === 0) out += text; continue; }
    if (self === "/") { if (tag === "w:tab" && moved === 0) out += "\t"; continue; }
    const step = close === "/" ? -1 : 1;
    if (tag === "w:t" || tag === "t") run = Math.max(0, run + step);
    else if (tag === "w:moveFrom" || tag === "w:del") moved = Math.max(0, moved + step);
    else if (close === "/" && (tag === "w:p" || tag === "si")) out += "\n";
  }
  return unescapeXml(out);
}

// ── The tree ─────────────────────────────────────────────────────────────────

/** Tracked files, and untracked ones not ignored, so a local run sees a file not yet added. */
function files(root: string): string[] {
  return git(root, "ls-files", "-z", "--cached", "--others", "--exclude-standard").split("\0")
    .filter((f) => f !== "" && existsSync(join(root, f))).sort();
}

/**
 * The open-items page with every pending fragment's `## OPEN` hunks applied in check-revision-fragments rule N's order:
 * a fragment queued on `base` keeps its place, and those this pull request adds go last. A fragment that cannot be read
 * or applied is a violation, since the items it raises cannot be read either.
 */
function pageWithPending(root: string, base: string | null, violations: string[]): string {
  let page = readFileSync(join(root, OPEN_FILE), "utf8");
  const all = pendingFragments(root, base ?? undefined);
  const queued = (p: string): boolean => base === null || show(root, base, p) !== null;
  for (const p of [...all.filter(queued), ...all.filter((p) => !queued(p))]) {
    const f = parseFragment(p, readFileSync(join(root, p), "utf8"));
    if (typeof f === "string") { violations.push(`${p} cannot be read (${f}), so neither can the items it raises.`); continue; }
    const hs = hunksFor(f.open, OPEN_FILE);
    if (hs.length === 0) continue;
    try { page = applyOpen(page, hs, p); } catch (e) {
      violations.push(`${p}: its ## OPEN edits do not apply to ${OPEN_FILE} in rule N's order (${(e as Error).message}), so the items it raises cannot be read. Repair the fragment; any of its items cited elsewhere is reported below.`);
    }
  }
  return page;
}

export interface Entry { id: string; owner: string; why: string; line: number }

/** The baseline's entries, and what is wrong with its lines (B4). */
export function parseBaseline(text: string): { entries: Map<string, Entry>; errors: string[] } {
  const entries = new Map<string, Entry>(), errors: string[] = [];
  text.split("\n").forEach((l, i) => {
    if (/^\s*(#|$)/.test(l)) return;
    const m = new RegExp(String.raw`^(${ID})\s+(${ID})\s+(\S.*)$`).exec(l.trim());
    if (m === null) { errors.push(`${BASELINE}:${i + 1}: not "<ID> <owning open item> <why it has no definition>": ${l.trim().slice(0, 80)}`); return; }
    if (entries.has(m[1])) { errors.push(`${BASELINE}:${i + 1}: ${m[1]} is listed twice`); return; }
    entries.set(m[1], { id: m[1], owner: m[2], why: m[3], line: i + 1 });
  });
  return { entries, errors };
}

export interface Report {
  files: number; cited: number; defined: number; baselined: number;
  /** Every cited ID with no definition, listed or not, and the first places that cite it. */
  undefinedIds: Map<string, string[]>;
  violations: string[]; notes: string[];
}

/**
 * `base`: the ref whose baseline the pull request may only shrink, or null when there is none. `requireBase`: a run
 * with no base fails (a pull_request run, whose two-commit checkout has one).
 */
export function evaluate(root: string, base: string | null, opt: { requireBase?: boolean } = {}): Report {
  const notes: string[] = [], violations: string[] = [];
  const cites = new Map<string, string[]>();
  const defs = new Map<string, string[]>();
  /** Firmware comment labels: they define only an ID whose family no document defines (below). */
  const labels = new Map<string, string[]>();
  const put = (m: Map<string, string[]>, k: string, v: string): void => { const a = m.get(k); if (a) { if (a.length < 50) a.push(v); } else m.set(k, [v]); };
  let read = 0;
  for (const f of files(root)) {
    if (f.startsWith("scripts/") || f === BASELINE || BINARY.test(f)) continue;
    let text: string;
    if (OFFICE.test(f)) {
      if (!f.startsWith("docs/")) continue;
      text = officeText(readFileSync(join(root, f)));
    } else {
      const buf = readFileSync(join(root, f));
      if (buf.includes(0)) continue;
      text = f === OPEN_FILE ? pageWithPending(root, base, violations) : buf.toString("utf8");
    }
    read++;
    if (!text.includes("OI-")) continue;
    const md = f.endsWith(".md"), office = OFFICE.test(f), fw = FIRMWARE_SOURCE.test(f);
    /** Where open items are kept: the whole page; a controlled document's open-items section; nowhere else. */
    const keeps = f === OPEN_FILE ? "page" : CONTROLLED.test(f) ? "document" : null;
    const lines = text.split("\n");
    let fence: string | null = null, openParagraph = false;
    const openHeading: boolean[] = [];   // per heading level: does the heading in force name open items?
    lines.forEach((line, i) => {
      if (md) {
        const next = fenceAfter(fence, line);
        if (next !== fence) { fence = next; return; }   // the fence line itself
        if (fence !== null) return;
      }
      const prev = i === 0 ? "" : lines[i - 1];
      const paraStart = i === 0 || /^\s*(>\s*)?$/.test(prev) || /^\s*(#|\||---)/.test(prev);
      if (keeps === "document") {
        const h = /^(#{1,6})\s+(.*)$/.exec(line);
        if (h) { openHeading.length = h[1].length - 1; openHeading[h[1].length - 1] = OPEN_SECTION.test(h[2]); openParagraph = false; }
        else if (paraStart && OPEN_PARAGRAPH.test(line.trim())) openParagraph = true;
      }
      if (!line.includes("OI-")) return;
      for (const m of line.matchAll(TOKEN)) put(cites, m[1], `${f}:${i + 1}`);
      if (md) {
        const d = keeps === null ? null : mdDefinition(line, paraStart);
        const kept = keeps === "page" || openParagraph || openHeading.some(Boolean);
        if (d !== null && (kept || d.form === "plan")) for (const id of d.ids) put(defs, id, line);
      } else if (office) for (const id of officeDefines(line)) put(defs, id, line);
      else if (fw) for (const id of codeLabel(line)) put(labels, id, line);
    });
  }
  // A firmware label defines a seam only in a family no document defines: where documents own the family, a comment in
  // a label's shape cites their item (`OI-SIMFW-23: keep a latched interlock FAULT …`), and counting it would keep a
  // deleted row defined.
  const family = (id: string): string => id.replace(/-[A-Z]?\d+[a-z]?$/, "");
  const owned = new Set([...defs.keys()].map(family));
  for (const [id, ls] of labels) if (!owned.has(family(id))) for (const l of ls) put(defs, id, l);
  /** Defined: a line of its own, or its parent's definition names it (`OI-HUB-C17` names `C17b`). */
  const defined = (id: string): boolean => {
    if (defs.has(id)) return true;
    const m = /^(.*-[A-Z]?\d+)[a-z]$/.exec(id);
    if (m === null || !defs.has(m[1])) return false;
    const seg = new RegExp(String.raw`(?<![A-Za-z0-9])${id.slice(id.lastIndexOf("-") + 1)}(?![A-Za-z0-9])`);
    return (defs.get(m[1]) as string[]).some((l) => seg.test(l));
  };
  const undefinedIds = new Map([...cites].filter(([id]) => !defined(id)).sort(([a], [b]) => a.localeCompare(b)));

  const listed = existsSync(join(root, BASELINE)) ? parseBaseline(readFileSync(join(root, BASELINE), "utf8")) : { entries: new Map<string, Entry>(), errors: [] };
  violations.push(...listed.errors);
  for (const [id, where] of undefinedIds) {
    if (listed.entries.has(id)) continue;
    const hint = labels.has(id) ? ` Its firmware comment label does not count: documents define ${family(id)} items, so a comment in that shape cites one.` : "";
    violations.push(`${id} is cited and defined nowhere (${where.slice(0, 3).join(", ")}${where.length > 3 ? `, and ${where.length - 3} more` : ""}). ` +
      "Give it its row in its owning document's open items (a closed item keeps its struck-through row, NP-CONV-001 §6), raise it if it was never raised, " +
      `or correct the citation. A deleted row is restored, never listed in ${BASELINE}.${hint}`);
  }
  for (const e of listed.entries.values()) {
    if (!cites.has(e.id)) violations.push(`${BASELINE}:${e.line}: ${e.id} is no longer cited. Remove its line: the list only shrinks.`);
    else if (defined(e.id)) violations.push(`${BASELINE}:${e.line}: ${e.id} is defined now. Remove its line: the list only shrinks.`);
    if (!defined(e.owner)) violations.push(`${BASELINE}:${e.line}: ${e.id}'s owning open item ${e.owner} is defined nowhere. An entry names an item that exists.`);
  }
  if (base === null) {
    if (opt.requireBase) violations.push(`B3 needs the pull request's base, and this checkout has none (HEAD is not a merge with two parents): check out two commits (fetch-depth: 2).`);
    else notes.push(`no base: B3 (the list only shrinks) not checked`);
  } else if (show(root, base, GATE) === null) notes.push(`the base (${base}) predates this gate: B3 not checked, this change adds it`);
  else {
    const had = parseBaseline(show(root, base, BASELINE) ?? "").entries;   // a base with the gate and no list has an empty one
    for (const e of listed.entries.values()) if (!had.has(e.id)) {
      violations.push(`${BASELINE}:${e.line}: ${e.id} was not listed at the base (${base}). The list only shrinks: restore the item's row or correct the citation instead.`);
    }
  }
  return { files: read, cited: cites.size, defined: [...cites.keys()].filter(defined).length, baselined: listed.entries.size, undefinedIds, violations, notes };
}

// ── Self-test ────────────────────────────────────────────────────────────────

/**
 * A zip archive of `members`, each deflated (method 8) unless `stored`; enough for officeText. `padded` gives each member
 * an extra field and a comment and the archive a comment, as some writers do, which zipMember must step over.
 */
function zipOf(members: Record<string, string>, stored = false, padded = false): Buffer {
  const parts: Buffer[] = [], dir: Buffer[] = [];
  const extra = padded ? Buffer.from([0xfe, 0xca, 0x04, 0x00, 1, 2, 3, 4]) : Buffer.alloc(0);
  const note = padded ? Buffer.from("a member comment", "utf8") : Buffer.alloc(0);
  let off = 0;
  for (const [name, text] of Object.entries(members)) {
    const raw = Buffer.from(text, "utf8"), data = stored ? raw : deflateRawSync(raw), n = Buffer.from(name, "utf8");
    const local = Buffer.alloc(30);
    local.writeUInt32LE(0x04034b50, 0); local.writeUInt16LE(20, 4); local.writeUInt16LE(stored ? 0 : 8, 8);
    local.writeUInt32LE(data.length, 18); local.writeUInt32LE(raw.length, 22); local.writeUInt16LE(n.length, 26); local.writeUInt16LE(extra.length, 28);
    const cd = Buffer.alloc(46);
    cd.writeUInt32LE(0x02014b50, 0); cd.writeUInt16LE(20, 4); cd.writeUInt16LE(20, 6); cd.writeUInt16LE(stored ? 0 : 8, 10);
    cd.writeUInt32LE(data.length, 20); cd.writeUInt32LE(raw.length, 24); cd.writeUInt16LE(n.length, 28);
    cd.writeUInt16LE(extra.length, 30); cd.writeUInt16LE(note.length, 32); cd.writeUInt32LE(off, 42);
    parts.push(local, n, extra, data); dir.push(Buffer.concat([cd, n, extra, note]));
    off += 30 + n.length + extra.length + data.length;
  }
  const d = Buffer.concat(dir), comment = padded ? Buffer.from("an archive comment", "utf8") : Buffer.alloc(0), end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0); end.writeUInt16LE(dir.length, 8); end.writeUInt16LE(dir.length, 10);
  end.writeUInt32LE(d.length, 12); end.writeUInt32LE(off, 16); end.writeUInt16LE(comment.length, 20);
  return Buffer.concat([...parts, d, end, comment]);
}

function selfTest(): void {
  let failures = 0;
  const check = (ok: boolean, msg: string): void => { if (!ok) { failures++; console.error(`FAIL: ${msg}`); } else console.log(`PASS: ${msg}`); };
  type Tree = Record<string, string | Buffer>;
  const docx = (paragraphs: string[]): Buffer => zipOf({ "[Content_Types].xml": "<Types/>",
    "word/document.xml": `<w:document><w:body>${paragraphs.map((p) => `<w:p><w:r><w:t>${p.replace(/&/g, "&amp;")}</w:t></w:r></w:p>`).join("")}</w:body></w:document>` });
  // NP-A-001 keeps its items in every form a controlled document uses: a plan row outside its open-items sections; rows,
  // a struck row, checklist items, a group label, a heading and a labelled paragraph under "Open items"; a row under
  // "Follow-ups"; and a row after a paragraph that opens "Open items" (NP-FW-EMMC-002 puts its table after its history).
  const owning = ["# NP-A-001", "", "## 3. Sequenced tasks", "", "| Phase | Step |", "|---|---|", "| **0** | **OI-FAN-01a** — a plan step |", "",
    "## 9. Open items", "", "| ID | Description |", "|---|---|",
    "| **OI-A-01** | first, open |", "| ~~OI-A-02~~ | closed, struck through and kept |",
    "| **OI-HUB-C17** | parts: **C17a** adopted, **C17b** open |", "",
    "- [ ] **`OI-A-03` (raised 2026-12-01) — a checklist item.**", "- [ ] **`OI-G-01` to `OI-G-03` — a group label.**", "",
    "### OI-A-04 — a heading item", "", "OI-A-05: a labelled paragraph.", "",
    "## 10. Follow-ups", "", "| ID | Follow-up |", "|---|---|", "| OI-A-06 | under a follow-ups heading |", "",
    "## 11. Revision history", "", "| Rev | Change |", "|---|---|", "| 3 | a change |", "",
    "Open items created by this document:", "", "| OI-ID | Description |", "|---|---|", "| OI-A-07 | after a paragraph that opens \"Open items\" |", ""].join("\n");
  const citing = "See OI-A-01, OI-A-02, OI-A-03, OI-A-04, OI-A-05, OI-A-06, OI-A-07, OI-HUB-C17b, OI-G-02, OI-FAN-01a, OI-SM-01, OI-VNS-04, OI-LED-02 and OI-P-01.\n";
  const page = "# Open items\n\n## 13.4\n\n- [ ] **`OI-P-01` (raised 2026-12-01) — on the page.**\n";
  const tree: Tree = {
    "docs/np_a_001.md": owning,
    "docs/np_b_001.md": `# NP-B-001\n\n${citing}`,
    "docs/superseded/np_old_001.md": "# NP-OLD-001\n\n## 7. Open items\n\n| ID | Item |\n|---|---|\n| OI-SM-01 | kept with its superseded document |\n",
    "docs/status/pending-decisions.md": page,
    "docs/np_c_001.docx": docx(["9 Open items", "OI-LED-02 [BLOCKING for the uniformity spec]: bench-measure it.", "Cites OI-A-01 in passing."]),
    "firmware/hub/np_x.h": "/*\n * OI-VNS-04: np_mod_vns_hal_ppg_start() starts the PPG.\n */\n",
    "scripts/check-x.ts": "// fixture: OI-ZZ-99 is invented here and never read\n",
  };
  /** A repository holding `files` (after `baseFiles`, when given, as the parent commit), each fragment committed in turn. */
  const run = (files: Tree, opt: { frags?: [string, string][]; baseFiles?: Tree; requireBase?: boolean } = {}): Report => {
    const r = mkdtempSync(join(tmpdir(), "oi-refs-"));
    try {
      const w = (t: Tree): void => { for (const [f, x] of Object.entries(t)) { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), x); } };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      if (opt.baseFiles) { w(opt.baseFiles); c("base"); for (const f of Object.keys(opt.baseFiles)) if (!(f in files)) rmSync(join(r, f)); }
      w(files); c("head");
      for (const [name, body] of opt.frags ?? []) { w({ [`docs/revisions/pending/${name}`]: body }); c(name); }
      return evaluate(r, opt.baseFiles ? "HEAD^1" : null, { requireBase: opt.requireBase });
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  const fails = (rep: Report, re: RegExp): boolean => rep.violations.some((v) => re.test(v));
  const edit = (f: string, from: string, to: string): Tree => ({ ...tree, [f]: (tree[f] as string).replace(from, to) });

  // The definition forms, line by line.
  check(JSON.stringify(mdDefines("| **OI-A-01** | x |", false)) === '["OI-A-01"]' && JSON.stringify(mdDefines("| ~~OI-A-02~~ | x |", false)) === '["OI-A-02"]'
    && JSON.stringify(mdDefines("| OI-A-05 | x |", false)) === '["OI-A-05"]', "a table row's first cell defines its ID, bold, struck or plain");
  check(JSON.stringify(mdDefines("- [ ] **`OI-PRES-01` to `OI-PRES-03` (raised) — x.**", false)) === '["OI-PRES-01","OI-PRES-02","OI-PRES-03"]'
    && JSON.stringify(mdDefines("- [ ] **`OI-UPG-01`, `-02`, `-04`…`-05`: x**", false)) === '["OI-UPG-01","OI-UPG-02","OI-UPG-04","OI-UPG-05"]',
    "a group label defines every ID it names, and not the one it skips");
  check(JSON.stringify(mdDefines("### OI-PWR-03 – 12 V rail sag", true)) === '["OI-PWR-03"]' && JSON.stringify(mdDefines("| OI-X-01 … 40 Hz | x |", false)) === '["OI-X-01"]'
    && JSON.stringify(officeDefines("OI-LED-01–03: the LED items")) === '["OI-LED-01","OI-LED-02","OI-LED-03"]'
    && JSON.stringify(codeLabel("# OI-LOG-01..03: session-log eMMC backing")) === '["OI-LOG-01","OI-LOG-02","OI-LOG-03"]',
    "a bare number ends a range only after `..`, `…` or `–`, and only where the label ends: `OI-PWR-03 – 12 V` and `OI-X-01 … 40 Hz` name one ID");
  check(mdDefines("   **OI-HEXTILE-18** and **OI-HEXTILE-19** in `NP-HW-HEXTILE-001` Rev 4 §11.", false).length === 0
    && mdDefines("> touches §8.1 and raises OI-HEXTILE-18/19; Rev 5 touches §8.4", true).length === 0
    && mdDefines("`OI-HEXMAP-01` is open. The seams are unimplemented externs.", true).length === 0,
    "wrapped prose that starts with an ID, a note that raises one and a paragraph that only mentions one define nothing (the OI-HEXTILE-18/-19 lines on main)");
  check(JSON.stringify(mdDefines("OI-W-02: a labelled paragraph.", true)) === '["OI-W-02"]' && JSON.stringify(mdDefines("**OI-W-03** — a bold label and a dash.", true)) === '["OI-W-03"]'
    && mdDefines("**OI-W-01** is open, in bold with no separator.", true).length === 0 && mdDefines("OI-W-04 (raised 2026-12-01) is open.", true).length === 0
    && mdDefines("> **OI-W-05** — a callout.", true).length === 0 && mdDefines("OI-W-06: a line inside a paragraph.", false).length === 0,
    "a paragraph defines only when it opens with the ID and `:`, `—` or `–`: bold alone, ` (`, a callout and a line inside a paragraph do not");
  check(mdDefines("| 5 | **State a dropout** — OI-HEXTILE-18 / OI-HEXTILE-19 | EE |", false).length === 0 && mdDefines("| HAL | **OI-VNS-99** — x |", false).length === 0,
    "a table that cites an ID after its first cell, or in a second cell beside a label, defines nothing");
  check(JSON.stringify(officeDefines("⚠ OI-LED-07 — VERIFIED RESULT, 2026-09-21")) === '["OI-LED-07"]' && officeDefines("Cites OI-A-01 in passing.").length === 0
    && officeDefines("OI-Q-05 (raised 2026-12-01) is open.").length === 0 && officeDefines("OI-Q-06").length === 0,
    "an office paragraph that opens with the ID and a separator defines it; one that mentions it, follows it with ` (`, or holds it alone does not");
  check(JSON.stringify(codeLabel(" * OI-VNS-04: np_mod_vns_hal_ppg_start()")) === '["OI-VNS-04"]'
    && JSON.stringify(codeLabel("/* OI-HUB-MAIN-01d/e: guard the shared state.")) === '["OI-HUB-MAIN-01d","OI-HUB-MAIN-01e"]'
    && codeLabel(" * HAL stub OI-PROTO-01: x").length === 0 && codeLabel("np_hub_status_t f(void); /* OI-LOG-02 */").length === 0,
    "a firmware comment that opens with an ID or a range and a separator labels it; a mention inside a comment or after code does not");
  const doc = { "word/document.xml": "<w:p><w:t>OI-Q-01 [x]: a &amp; b</w:t></w:p>" };
  check(officeText(zipOf(doc, true)).includes("OI-Q-01 [x]: a & b") && officeText(docx(["OI-Q-02: deflated"])).includes("OI-Q-02: deflated")
    && officeText(zipOf(doc, false, true)).includes("OI-Q-01 [x]: a & b")
    && officeText(zipOf({ "word/document.xml": '<w:p><w:r><w:t xml:space="preserve">OI-Q-09 &#x2014; a &amp;lt; b</w:t></w:r></w:p>' })) === "OI-Q-09 — a &lt; b\n",
    "a .docx is read whether its members are stored or deflated, past extra fields and comments, with its entities decoded once");
  const tracked = zipOf({ "word/document.xml": '<w:p><w:del w:id="1"><w:r><w:delText>OI-Q-03: deleted with Track Changes on</w:delText></w:r></w:del></w:p>'
    + '<w:p><w:moveFrom w:id="2"><w:r><w:t>OI-Q-07: moved away</w:t></w:r></w:moveFrom></w:p><w:p><w:r><w:instrText>OI-Q-08: a field code</w:instrText></w:r></w:p>'
    + '<w:p><w:r><w:t>OI-Q-04: kept</w:t><w:tab/><w:t>after a tab</w:t></w:r></w:p>' });
  check(JSON.stringify(officeText(tracked).split("\n").flatMap(officeDefines)) === '["OI-Q-04"]' && officeText(tracked).includes("OI-Q-04: kept\tafter a tab"),
    "a paragraph deleted or moved away with Track Changes on, and a field code, define nothing; only text runs are read");

  // The tree.
  const clean = run(tree);
  check(clean.violations.length === 0 && clean.cited === 17 && clean.defined === 17,
    "the fixture passes: a plan row, rows, a struck row, checklist items, a group label, a heading, a labelled paragraph, a follow-ups row, a row after \"Open items created by this document:\", a superseded document, a .docx, a firmware label, the page, and a lettered ID its parent names");
  check(clean.undefinedIds.size === 0 && !clean.undefinedIds.has("OI-ZZ-99"), "scripts/ is not read: a fixture there invents IDs on purpose");
  const noRow = edit("docs/np_a_001.md", "| **OI-A-01** | first, open |\n", "");
  const lost = run(noRow);
  check(lost.violations.length === 1 && /^OI-A-01 is cited and defined nowhere \(docs\/np_b_001\.md:3, docs\/np_c_001\.docx:3\)\. Give it its row/.test(lost.violations[0]),
    "a deleted row whose ID stays cited fails, naming the ID and each place that cites it (the OI-HEXTILE-18/-19 case)");
  // Nothing that only mentions an item keeps its deleted row defined; the review of #1415 found each of these doing so.
  const masks: [string, Tree][] = [
    ["an index of questions (docs/human-input/)", { "docs/human-input/README.md": "| ID | Question |\n|---|---|\n| OI-A-01 | asked here |\n" }],
    ["a decision-log bullet", { "docs/status/completed-decisions.md": "- **OI-A-01 CLOSED — decided.**\n" }],
    ["an open-items section in docs/reference/", { "docs/reference/np-a-detail.md": "## 9. Open items\n\n| ID | x |\n|---|---|\n| OI-A-01 | restated |\n" }],
    ["a comment in a label's shape, in a family a document defines", { "firmware/hub/np_y.c": "/* OI-A-01: keep the fault latched. */\n" }],
    ["a cross-reference table outside an open-items section", { "docs/np_e_001.md": "# NP-E-001\n\n## 4. Comparison with existing identified issues\n\n| Items | Gap |\n|---|---|\n| `OI-A-01`, `-02` | x |\n" }],
    ["a paragraph in another document that opens with the ID in bold", { "docs/np_e_001.md": "# NP-E-001\n\n## 4. Analysis\n\n**`OI-A-01` is the budget in disguise.**\n" }],
    ["a numbered heading in another document", { "docs/np_e_001.md": "# NP-E-001\n\n## 6. `OI-A-01` — answered\n" }],
    ["a callout in an open-items section", { "docs/np_e_001.md": "# NP-E-001\n\n## 9. Open items\n\n> **OI-A-01** — a note about another document's item.\n" }],
    ["a line inside a paragraph, in an open-items section", { "docs/np_e_001.md": "# NP-E-001\n\n## 9. Open items\n\nThe dropout is not stated in\nOI-A-01: it stays open.\n" }],
    ["a paragraph that opens with the ID in bold, in an open-items section", { "docs/np_e_001.md": "# NP-E-001\n\n## 9. Open items\n\n**OI-A-01** and its sibling are open.\n" }],
    ["a row whose section is not an open-items one", { "docs/np_a_001.md": (noRow["docs/np_a_001.md"] as string).replace("| ~~OI-A-02~~", "| OI-A-01 | in no section |\n| ~~OI-A-02~~").replace("## 9. Open items", "## 9. Notes") }],
  ];
  for (const [what, extra] of masks) check(fails(run({ ...noRow, ...extra }), /^OI-A-01 is cited and defined nowhere/), `a deleted row stays undefined beside ${what}`);
  check(fails(run({ ...noRow, "firmware/hub/np_y.c": "/* OI-A-01: keep the fault latched. */\n" }), /^OI-A-01 is cited and defined nowhere.*Its firmware comment label does not count: documents define OI-A items/),
    "the message says why a firmware label in a document-owned family does not count");
  check(fails(run(edit("docs/np_a_001.md", "C17b", "C17x")), /^OI-HUB-C17b is cited and defined nowhere/), "a lettered ID its parent does not name is undefined");
  check(fails(run({ ...tree, "docs/np_b_001.md": `# NP-B-001\n\n## 9. Open items\n\n\`\`\`\n## Open items\n| **OI-Z-01** | an example row |\n\`\`\`\n\n${citing}See OI-Z-01.\n` }), /^OI-Z-01 is cited/)
    && run({ ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}\n\`\`\`\nSee OI-Z-02.\n\`\`\`\n` }).violations.length === 0,
    "a row inside fenced code defines nothing, even in an open-items section, and a citation inside fenced code is not read");
  check(fenceAfter("```", " ~~~~~~~~~~  ← scalp") === "```" && fenceAfter("```", "```") === null && fenceAfter("````", "```") === "````"
    && fenceAfter(null, "```c") === "```" && fenceAfter(null, "~~~") === "~~~" && fenceAfter(null, "``` inline `x` ```") === null,
    "a fence closes only on the same character, at least as long (NP-HEX-ZM-001's `~~~~ ← scalp` drawing does not close a backtick fence)");
  check(run({ ...tree, "docs/np_d_001.md": "# NP-D-001\n\n## 9. Open items\n\n```\n ~~~~~~  ← scalp\n```\n\n| ID | x |\n|---|---|\n| OI-L-02 | after the drawing |\n", "docs/np_e_001.md": "See OI-L-02.\n" }).violations.length === 0,
    "a row after a fenced drawing is read");
  check(fails(run({ ...tree, "app/x.kt": "// OI-AND-01: a label outside firmware defines nothing\n" }), /^OI-AND-01 is cited/), "a comment label outside firmware/ is a citation, not a definition");
  check(fails(run({ ...tree, "docs/superseded/np_old_001.md": "nothing here\n" }), /^OI-SM-01 is cited/), "the superseded document is what defined OI-SM-01");

  // A pull request that raises an item through its fragment, and cites it.
  const raisedLine = "- [ ] **`OI-P-01` (raised 2026-12-01) — on the page.**";
  const cites2 = { ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}Also OI-P-02.\n` };
  check(fails(run(cites2), /^OI-P-02 is cited/), "an item raised nowhere fails");
  check(run(cites2, { frags: [["claude-a.md", `## OPEN e\nafter: ${lineHash(raisedLine)} 1\ntext: - [ ] **\`OI-P-02\` (raised 2026-12-11) — from a fragment.**\n`]] }).violations.length === 0,
    "an item raised by a pending fragment's ## OPEN hunk is defined: the page is read with every fragment applied");
  check(fails(run(cites2, { frags: [["claude-b.md", `## OPEN e\nafter: ${lineHash("- [ ] no such line")} 1\ntext: - [ ] **\`OI-P-02\` (raised 2026-12-11) — x.**\n`]] }), /claude-b\.md: its ## OPEN edits do not apply/),
    "a fragment whose ## OPEN edits do not apply fails, naming it, since the items it raises cannot be read");

  // The baseline.
  const under = { ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}And OI-L-01.\n` };
  const line = "OI-L-01  OI-A-01  row deleted in abc123; NP-A-001 still cites it\n";
  const gate = { [GATE]: "// the gate, present at the base\n" };
  check(fails(run(under), /^OI-L-01 is cited/) && run({ ...under, [BASELINE]: `# header\n\n${line}` }).violations.length === 0, "a listed undefined ID passes; the same ID unlisted fails");
  const stale = run({ ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}And OI-A-03.\n`, [BASELINE]: "OI-A-03  OI-A-01  wrongly listed\n" });
  check(stale.violations.length === 1 && /OI-A-03 is defined now\. Remove its line/.test(stale.violations[0]), "B1: an entry whose ID is defined fails until its line is removed");
  check(fails(run({ ...tree, [BASELINE]: "OI-L-09  OI-A-01  no longer cited\n" }), /OI-L-09 is no longer cited/), "B1: an entry whose ID is no longer cited fails");
  check(fails(run({ ...under, [BASELINE]: "OI-L-01  OI-Q-77  owner invented\n" }), /owning open item OI-Q-77 is defined nowhere/), "B2: an entry whose owning item is defined nowhere fails");
  const bad = run({ ...under, [BASELINE]: `${line}${line}OI-L-01 no owner\n` });
  check(fails(bad, /listed twice/) && fails(bad, /not "<ID> <owning open item>/), "B4: an ID listed twice and a malformed line fail");
  check(fails(run({ ...under, [BASELINE]: line }, { baseFiles: { ...under, ...gate, [BASELINE]: "# empty list\n" } }), /OI-L-01 was not listed at the base \(HEAD\^1\)\. The list only shrinks/),
    "B3: an entry the base did not list fails: a lost row is restored, never listed");
  const fixed = { ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}And OI-L-01.\n`, "docs/np_a_001.md": `${owning}\n## 12. Open items (continued)\n\n| ID | x |\n|---|---|\n| **OI-L-01** | restored |\n`, [BASELINE]: "# empty list\n" };
  check(run(fixed, { baseFiles: { ...under, ...gate, [BASELINE]: line } }).violations.length === 0, "B3: removing an entry whose row is restored passes");
  check(fails(run({ ...under, [BASELINE]: line }, { baseFiles: { ...under, ...gate } }), /OI-L-01 was not listed at the base/),
    "B3: a base that has the gate and no list has an empty one, so a list deleted once empty cannot come back with entries");
  const added = run({ ...under, [BASELINE]: line }, { baseFiles: under });
  check(added.violations.length === 0 && added.notes.some((n) => /predates this gate: B3 not checked, this change adds it/.test(n)),
    "B3: a base that predates the gate (the change that adds it) passes, and says so");
  check(fails(run(tree, { requireBase: true }), /B3 needs the pull request's base/) && run(tree).violations.length === 0,
    "a pull_request run with no base fails: B3 needs it; a run elsewhere with none passes");
  // The command line as CI runs it, in a pull_request run on a one-commit checkout where no base can be read: the
  // section-refs step (no flag) must fail there, and gate-coverage's population probe (CI-Scan-Probe, --no-base) pass.
  const cli = (args: string[], event: string): number | null => {
    const r = mkdtempSync(join(tmpdir(), "oi-refs-cli-"));
    try {
      for (const [f, x] of Object.entries(tree)) { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), x); }
      git(r, "init", "-q", "-b", "main"); git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "head");
      return Bun.spawnSync(["bun", import.meta.path, ...args], { cwd: r, env: { ...process.env, GITHUB_EVENT_NAME: event }, stdout: "pipe", stderr: "pipe" }).exitCode;
    } finally { rmSync(r, { recursive: true, force: true }); }
  };
  check(cli([], "pull_request") === 1 && cli(["--no-base"], "pull_request") === 0 && cli([], "push") === 0 && cli(["--no-base", "--base", "HEAD"], "push") === 2,
    "on the command line, a pull_request run with no base fails unless --no-base asks for none (gate-coverage's probe); --no-base and --base do not combine");

  if (failures > 0) { console.error(`\nFAILED (${failures})`); process.exit(1); }
  console.log("\nALL PASS");
}

/** The value after `flag`, or undefined; a flag with no value is a usage error (exit 2). */
function flagValue(args: readonly string[], flag: string): string | undefined {
  const i = args.indexOf(flag);
  if (i < 0) return undefined;
  const v = args[i + 1];
  if (v === undefined || v.startsWith("-")) { console.error(`${flag} needs a value`); process.exit(2); }
  return v;
}

if (import.meta.main) {
  const a = process.argv.slice(2);
  if (a.includes("--self-test")) selfTest();
  else {
    const root = process.cwd();
    const noBase = a.includes("--no-base");
    let base = flagValue(a, "--base") ?? null;
    if (noBase && base !== null) { console.error("--no-base and --base cannot be combined"); process.exit(2); }
    if (base !== null) {
      try { git(root, "rev-parse", "-q", "--verify", `${base}^{commit}`); } catch { console.error(`--base ${base}: no such commit`); process.exit(2); }
    } else if (!noBase) {
      try { git(root, "rev-parse", "-q", "--verify", "HEAD^2"); base = "HEAD^1"; } catch { base = null; }   // a pull_request merge checkout
    }
    const r = evaluate(root, base, { requireBase: !noBase && process.env.GITHUB_EVENT_NAME === "pull_request" });
    if (a.includes("--list-undefined")) {
      for (const [id, where] of r.undefinedIds) console.log(`${id}\t${where.length}\t${where.slice(0, 4).join(" ")}`);
      process.exit(0);
    }
    console.log(`scanned: ${r.files} file(s); ${r.cited} open-item ID(s) cited, ${r.defined} defined, ${r.baselined} listed in ${BASELINE}`);
    for (const n of r.notes) console.log(`note: ${n}`);
    for (const v of r.violations) console.error(`::error::${v}`);
    if (r.violations.length > 0) { console.error(`\n${r.violations.length} violation(s).`); process.exit(1); }
    console.log("PASS");
  }
}
