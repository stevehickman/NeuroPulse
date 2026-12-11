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
 * What is a definition. A line that opens with the ID once its leading markup (quote, list marker, checkbox, heading,
 * table pipe, bold, strike and code marks) is set aside, in one of these forms:
 *   - Markdown anywhere in the tree, outside fenced code: a table row whose first cell opens with the ID, or whose first
 *     cell is a number or empty and whose second cell opens with the ID in bold or struck through (a plan table,
 *     `| **0** | **OI-FAN-01a** — … |`); a heading; a checklist, bullet or numbered item with the ID in bold or struck
 *     through; a paragraph (after a blank line, a heading or a table) that opens with the ID in bold, or with the ID and
 *     a separator (`:`, `—`, `–`, ` - `, ` (`). docs/status/pending-decisions.md is read with every pending fragment's
 *     `## OPEN` hunks applied, as check-open-item-ids.ts reads it, so a pull request that raises an item through its
 *     fragment can cite it. docs/superseded/ counts: a superseded document keeps its items.
 *   - a .docx or .xlsx under docs/: a paragraph that opens with the ID (after a warning or bullet sign, if any) and a
 *     separator, including ` [`, as NP-PROC-FPC-001 writes `OI-LED-02 [BLOCKING …]: …`.
 *   - a source file under firmware/: a comment line that opens with the ID, or a range of IDs, and `:`, `—`, `–`, `=` or
 *     ` (`, as a HAL seam is labelled (` * OI-VNS-04: np_mod_vns_hal_ppg_start() …`).
 * A group label defines every ID it names: `OI-PRES-01` to `OI-PRES-05`, `OI-UPG-01`, `-02`, `OI-LOG-01..04`,
 * `OI-HUB-MAIN-01d/e`. A lettered
 * ID (`OI-HUB-C17b`) is also defined by its parent's definition when that line names it (`C17b`), as NP-HW-HUB-001's
 * `OI-HUB-C17` row names `C17a`, `C17b` and `C17c`. A line that only mentions an ID (wrapped prose that happens to start
 * with one, a revision note that "raises" it) defines nothing: the item needs its own row.
 *
 * The baseline. ci/open-item-refs-baseline.txt lists the IDs that were cited and defined nowhere when this gate was
 * added, one line each: the ID, the open item that owns its repair, and why it has no definition. A listed ID passes,
 * and the list only shrinks:
 *   B1 an entry whose ID is now defined, or no longer cited, fails until its line is removed;
 *   B2 an entry whose owning open item is not itself defined fails;
 *   B3 against a base, an entry the base's list did not have fails: a lost row is restored, never listed. A base with
 *      no list (the change that adds it) passes B3, as check-wavelength-register.ts treats a new register;
 *   B4 a malformed line, or an ID listed twice, fails.
 *
 * What it does not do. It cannot see a citation that names the wrong item, or an ID renumbered and then given to
 * another item (`OI-PRIV-21` to `OI-PRIV-28`, NP-PRIV-ANALYSIS-005 §8): both are defined. It does not read RISK-, REQ- or
 * UC- IDs, or decide whether the row it finds is current.
 *
 * Usage:
 *     bun scripts/check-open-item-refs.ts [--base <ref>]   exit 1 on a violation
 *     bun scripts/check-open-item-refs.ts --list-undefined   every cited ID with no definition, listed or not, and where
 *     bun scripts/check-open-item-refs.ts --self-test
 *
 * Without --base, the base is HEAD^1 on a pull_request merge checkout (HEAD^2 exists) and there is none otherwise, in
 * which case B3 is not checked and the run says so.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-open-item-refs.ts --self-test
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
 *  suffix or number that ends a range. A bare number ends a range only after `..`, `…` or `–`, so a label that goes on
 *  in words ("`OI-X-01` to 5 sites") names one ID. */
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
      if (/to/.test(sep ?? "") && !/^(OI-|-)/.test(to ?? "")) break;
      ids.push(...through(prev, resolve(prev, to as string)));
    }
    rest = rest.slice(g[0].length);
  }
  return { ids: [...new Set(ids)], rest };
}

// ── Definition forms ─────────────────────────────────────────────────────────

const MARKUP = /^(\s+|>|\|(?!\|)|[-*+](?=\s)|\d+\.(?=\s)|\[[ xX]\]|#{1,6}(?=\s)|~~|\*\*|__|`)/;
/** After the ID: a separator that makes the line a label. */
const LABELLED = /^(?:\*\*|~~|`)*\s*(?:[:—–(]|\s-\s|$)/;

/** The IDs a Markdown line defines; none for a line that only mentions one. `paraStart`: the line opens a paragraph. */
export function mdDefines(line: string, paraStart: boolean): string[] {
  if (/^\s*\|/.test(line)) {
    const cells = line.trim().replace(/^\|/, "").split("|");
    if (cells.length >= 2 && /^[\s*_~`]*(\d+[a-z]?)?[\s*_~`]*$/.test(cells[0])) {
      const m = /^\s*(?:\*\*|__|~~)+`?/.exec(cells[1]);
      const id = m ? AT_START.exec(cells[1].slice(m[0].length)) : null;
      if (id) return label(id[1], cells[1].slice(m![0].length + id[1].length)).ids;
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
  if (m === null) return [];
  const { ids, rest } = label(m[1], s.slice(m[1].length));
  const defines = (pipe && !quoted) || heading || (item && marked) || (paraStart && (marked || (!quoted && LABELLED.test(rest))));
  return defines ? ids : [];
}

/** The IDs an office-document paragraph defines. */
export function officeDefines(paragraph: string): string[] {
  const s = paragraph.replace(/^[\s\uFE0F⚠•▪▶►■□●○◦✓✔✗✘*-]+/u, "");
  const m = AT_START.exec(s);
  if (m === null) return [];
  const { ids, rest } = label(m[1], s.slice(m[1].length));
  return /^\s*(?:[:—–([]|\s-\s|$)/.test(rest) ? ids : [];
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

/** The text of a .docx (paragraphs) or .xlsx (shared strings), one paragraph a line. */
export function officeText(zip: Buffer): string {
  const xml = (zipMember(zip, "word/document.xml") ?? zipMember(zip, "xl/sharedStrings.xml"))?.toString("utf8") ?? "";
  return xml.replace(/<\/w:p>|<\/si>/g, "\n").replace(/<w:tab\/>/g, "\t").replace(/<[^>]+>/g, "")
    .replace(/&lt;/g, "<").replace(/&gt;/g, ">").replace(/&quot;/g, '"').replace(/&apos;/g, "'").replace(/&amp;/g, "&");
}

// ── The tree ─────────────────────────────────────────────────────────────────

/** Tracked files, and untracked ones not ignored, so a local run sees a file not yet added. */
function files(root: string): string[] {
  return git(root, "ls-files", "-z", "--cached", "--others", "--exclude-standard").split("\0")
    .filter((f) => f !== "" && existsSync(join(root, f))).sort();
}

/** The open-items page with every pending fragment's `## OPEN` hunks applied, as check-open-item-ids.ts reads it. */
function pageWithPending(root: string, notes: string[]): string {
  let page = readFileSync(join(root, OPEN_FILE), "utf8");
  for (const p of pendingFragments(root)) {
    const f = parseFragment(p, readFileSync(join(root, p), "utf8"));
    if (typeof f === "string") { notes.push(`skipped ${p}: cannot be read (${f})`); continue; }
    const hs = hunksFor(f.open, OPEN_FILE);
    if (hs.length === 0) continue;
    try { page = applyOpen(page, hs, p); } catch (e) { notes.push(`skipped ${p}: its edits do not apply (${(e as Error).message})`); }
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

/** `base`: the ref whose baseline the pull request may only shrink, or null when there is none. */
export function evaluate(root: string, base: string | null): Report {
  const notes: string[] = [];
  const cites = new Map<string, string[]>();
  const defs = new Map<string, string[]>();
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
      text = f === OPEN_FILE ? pageWithPending(root, notes) : buf.toString("utf8");
    }
    read++;
    if (!text.includes("OI-")) continue;
    const md = f.endsWith(".md"), office = OFFICE.test(f), fw = FIRMWARE_SOURCE.test(f);
    const lines = text.split("\n");
    let fence: string | null = null;
    lines.forEach((line, i) => {
      if (md) {
        const next = fenceAfter(fence, line);
        if (next !== fence) { fence = next; return; }   // the fence line itself
      }
      if (fence !== null || !line.includes("OI-")) return;
      for (const m of line.matchAll(TOKEN)) put(cites, m[1], `${f}:${i + 1}`);
      const prev = i === 0 ? "" : lines[i - 1];
      const ids = md ? mdDefines(line, i === 0 || /^\s*(>\s*)?$/.test(prev) || /^\s*(#|\||---)/.test(prev))
        : office ? officeDefines(line) : fw ? codeLabel(line) : [];
      for (const id of ids) put(defs, id, line);
    });
  }
  /** Defined: a line of its own, or its parent's definition names it (`OI-HUB-C17` names `C17b`). */
  const defined = (id: string): boolean => {
    if (defs.has(id)) return true;
    const m = /^(.*-[A-Z]?\d+)[a-z]$/.exec(id);
    if (m === null || !defs.has(m[1])) return false;
    const seg = new RegExp(String.raw`(?<![A-Za-z0-9])${id.slice(id.lastIndexOf("-") + 1)}(?![A-Za-z0-9])`);
    return (defs.get(m[1]) as string[]).some((l) => seg.test(l));
  };
  const undefinedIds = new Map([...cites].filter(([id]) => !defined(id)).sort(([a], [b]) => a.localeCompare(b)));

  const violations: string[] = [];
  const listed = existsSync(join(root, BASELINE)) ? parseBaseline(readFileSync(join(root, BASELINE), "utf8")) : { entries: new Map<string, Entry>(), errors: [] };
  violations.push(...listed.errors);
  for (const [id, where] of undefinedIds) {
    if (listed.entries.has(id)) continue;
    violations.push(`${id} is cited and defined nowhere (${where.slice(0, 3).join(", ")}${where.length > 3 ? `, and ${where.length - 3} more` : ""}). ` +
      "Give it its row in its owning document (a closed item keeps its struck-through row, NP-CONV-001 §6), raise it if it was never raised, " +
      `or correct the citation. A deleted row is restored, never listed in ${BASELINE}.`);
  }
  for (const e of listed.entries.values()) {
    if (!cites.has(e.id)) violations.push(`${BASELINE}:${e.line}: ${e.id} is no longer cited. Remove its line: the list only shrinks.`);
    else if (defined(e.id)) violations.push(`${BASELINE}:${e.line}: ${e.id} is defined now. Remove its line: the list only shrinks.`);
    if (!defined(e.owner)) violations.push(`${BASELINE}:${e.line}: ${e.id}'s owning open item ${e.owner} is defined nowhere. An entry names an item that exists.`);
  }
  if (base === null) notes.push(`no base: B3 (the list only shrinks) not checked`);
  else {
    const before = show(root, base, BASELINE);
    if (before === null) notes.push(`the base (${base}) has no ${BASELINE}: B3 not checked, this change adds the list`);
    else {
      const had = parseBaseline(before).entries;
      for (const e of listed.entries.values()) if (!had.has(e.id)) {
        violations.push(`${BASELINE}:${e.line}: ${e.id} was not listed at the base (${base}). The list only shrinks: restore the item's row or correct the citation instead.`);
      }
    }
  }
  return { files: read, cited: cites.size, defined: [...cites.keys()].filter(defined).length, baselined: listed.entries.size, undefinedIds, violations, notes };
}

// ── Self-test ────────────────────────────────────────────────────────────────

/** A zip archive of `members`, each deflated (method 8) unless `stored`; enough for officeText. */
function zipOf(members: Record<string, string>, stored = false): Buffer {
  const parts: Buffer[] = [], dir: Buffer[] = [];
  let off = 0;
  for (const [name, text] of Object.entries(members)) {
    const raw = Buffer.from(text, "utf8"), data = stored ? raw : deflateRawSync(raw), n = Buffer.from(name, "utf8");
    const local = Buffer.alloc(30);
    local.writeUInt32LE(0x04034b50, 0); local.writeUInt16LE(20, 4); local.writeUInt16LE(stored ? 0 : 8, 8);
    local.writeUInt32LE(data.length, 18); local.writeUInt32LE(raw.length, 22); local.writeUInt16LE(n.length, 26);
    const cd = Buffer.alloc(46);
    cd.writeUInt32LE(0x02014b50, 0); cd.writeUInt16LE(20, 4); cd.writeUInt16LE(20, 6); cd.writeUInt16LE(stored ? 0 : 8, 10);
    cd.writeUInt32LE(data.length, 20); cd.writeUInt32LE(raw.length, 24); cd.writeUInt16LE(n.length, 28); cd.writeUInt32LE(off, 42);
    parts.push(local, n, data); dir.push(cd, n); off += 30 + n.length + data.length;
  }
  const d = Buffer.concat(dir), end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0); end.writeUInt16LE(dir.length / 2, 8); end.writeUInt16LE(dir.length / 2, 10);
  end.writeUInt32LE(d.length, 12); end.writeUInt32LE(off, 16);
  return Buffer.concat([...parts, d, end]);
}

function selfTest(): void {
  let failures = 0;
  const check = (ok: boolean, msg: string): void => { if (!ok) { failures++; console.error(`FAIL: ${msg}`); } else console.log(`PASS: ${msg}`); };
  type Tree = Record<string, string | Buffer>;
  const docx = (paragraphs: string[]): Buffer => zipOf({ "[Content_Types].xml": "<Types/>",
    "word/document.xml": `<w:document><w:body>${paragraphs.map((p) => `<w:p><w:r><w:t>${p.replace(/&/g, "&amp;")}</w:t></w:r></w:p>`).join("")}</w:body></w:document>` });
  const owning = ["# NP-A-001", "", "## 9. Open items", "", "| ID | Description |", "|---|---|",
    "| **OI-A-01** | first, open |", "| ~~OI-A-02~~ | closed, struck through and kept |",
    "| **OI-HUB-C17** | parts: **C17a** adopted, **C17b** open |", "",
    "- [ ] **`OI-A-03` (raised 2026-12-01) — a checklist item.**", "- [ ] **`OI-G-01` to `OI-G-03` — a group label.**", "",
    "### OI-A-04 — a heading item", "", "| Phase | Step |", "|---|---|", "| **0** | **OI-FAN-01a** — a plan step |", ""].join("\n");
  const citing = "See OI-A-01, OI-A-02, OI-A-03, OI-A-04, OI-HUB-C17b, OI-G-02, OI-FAN-01a, OI-SM-01, OI-VNS-04, OI-LED-02 and OI-P-01.\n";
  const page = "# Open items\n\n## 13.4\n\n- [ ] **`OI-P-01` (raised 2026-12-01) — on the page.**\n";
  const tree: Tree = {
    "docs/np_a_001.md": owning,
    "docs/np_b_001.md": `# NP-B-001\n\n${citing}`,
    "docs/superseded/np_old_001.md": "| ID | Item |\n|---|---|\n| OI-SM-01 | kept with its superseded document |\n",
    "docs/status/pending-decisions.md": page,
    "docs/np_c_001.docx": docx(["9 Open items", "OI-LED-02 [BLOCKING for the uniformity spec]: bench-measure it.", "Cites OI-A-01 in passing."]),
    "firmware/hub/np_x.h": "/*\n * OI-VNS-04: np_mod_vns_hal_ppg_start() starts the PPG.\n */\n",
    "scripts/check-x.ts": "// fixture: OI-ZZ-99 is invented here and never read\n",
  };
  /** A repository holding `files` (after `baseFiles`, when given, as the parent commit), each fragment committed in turn. */
  const run = (files: Tree, opt: { frags?: [string, string][]; baseFiles?: Tree } = {}): Report => {
    const r = mkdtempSync(join(tmpdir(), "oi-refs-"));
    try {
      const w = (t: Tree): void => { for (const [f, x] of Object.entries(t)) { mkdirSync(dirname(join(r, f)), { recursive: true }); writeFileSync(join(r, f), x); } };
      const c = (m: string): void => { git(r, "add", "-A"); git(r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", m); };
      git(r, "init", "-q", "-b", "main");
      if (opt.baseFiles) { w(opt.baseFiles); c("base"); for (const f of Object.keys(opt.baseFiles)) if (!(f in files)) rmSync(join(r, f)); }
      w(files); c("head");
      for (const [name, body] of opt.frags ?? []) { w({ [`docs/revisions/pending/${name}`]: body }); c(name); }
      return evaluate(r, opt.baseFiles ? "HEAD^1" : null);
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
  check(mdDefines("   **OI-HEXTILE-18** and **OI-HEXTILE-19** in `NP-HW-HEXTILE-001` Rev 4 §11.", false).length === 0
    && mdDefines("> touches §8.1 and raises OI-HEXTILE-18/19; Rev 5 touches §8.4", true).length === 0
    && mdDefines("`OI-HEXMAP-01` is open. The seams are unimplemented externs.", true).length === 0,
    "wrapped prose that starts with an ID, a note that raises one and a paragraph that only mentions one define nothing (the OI-HEXTILE-18/-19 lines on main)");
  check(JSON.stringify(mdDefines("**OI-W-01** — an item written as a paragraph.", true)) === '["OI-W-01"]' && JSON.stringify(mdDefines("OI-W-02: a labelled paragraph.", true)) === '["OI-W-02"]',
    "a paragraph that opens with the ID in bold, or with the ID and a separator, defines it");
  check(mdDefines("| 5 | **State a dropout** — OI-HEXTILE-18 / OI-HEXTILE-19 | EE |", false).length === 0 && mdDefines("| HAL | **OI-VNS-99** — x |", false).length === 0,
    "a table that cites an ID after its first cell, or in a second cell beside a label, defines nothing");
  check(JSON.stringify(officeDefines("⚠ OI-LED-07 — VERIFIED RESULT, 2026-09-21")) === '["OI-LED-07"]' && officeDefines("Cites OI-A-01 in passing.").length === 0,
    "an office paragraph that opens with the ID and a separator defines it; one that mentions it does not");
  check(JSON.stringify(codeLabel(" * OI-VNS-04: np_mod_vns_hal_ppg_start()")) === '["OI-VNS-04"]'
    && JSON.stringify(codeLabel("# OI-LOG-01..03: session-log eMMC backing")) === '["OI-LOG-01","OI-LOG-02","OI-LOG-03"]'
    && JSON.stringify(codeLabel("/* OI-HUB-MAIN-01d/e: guard the shared state.")) === '["OI-HUB-MAIN-01d","OI-HUB-MAIN-01e"]'
    && codeLabel(" * HAL stub OI-PROTO-01: x").length === 0 && codeLabel("np_hub_status_t f(void); /* OI-LOG-02 */").length === 0,
    "a firmware comment that opens with an ID or a range and a separator labels it; a mention inside a comment or after code does not");
  check(officeText(zipOf({ "word/document.xml": "<w:p><w:t>OI-Q-01 [x]: a &amp; b</w:t></w:p>" }, true)).includes("OI-Q-01 [x]: a & b")
    && officeText(docx(["OI-Q-02: deflated"])).includes("OI-Q-02: deflated"), "a .docx is read whether its members are stored or deflated");

  // The tree.
  const clean = run(tree);
  check(clean.violations.length === 0 && clean.cited === 14 && clean.defined === 14,
    "the fixture passes: rows, a struck row, a checklist item, a heading, a group label, a plan row, a superseded document, a .docx, a firmware label, the page, and a lettered ID its parent names");
  check(clean.undefinedIds.size === 0 && !clean.undefinedIds.has("OI-ZZ-99"), "scripts/ is not read: a fixture there invents IDs on purpose");
  const lost = run(edit("docs/np_a_001.md", "| **OI-A-01** | first, open |\n", ""));
  check(lost.violations.length === 1 && /^OI-A-01 is cited and defined nowhere \(docs\/np_b_001\.md:3, docs\/np_c_001\.docx:3\)\. Give it its row/.test(lost.violations[0]),
    "a deleted row whose ID stays cited fails, naming the ID and each place that cites it (the OI-HEXTILE-18/-19 case)");
  check(fails(run(edit("docs/np_a_001.md", "C17b", "C17x")), /^OI-HUB-C17b is cited and defined nowhere/), "a lettered ID its parent does not name is undefined");
  check(fails(run({ ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}\n\`\`\`\n| **OI-Z-01** | an example row |\n\`\`\`\n\nSee OI-Z-01.\n` }), /^OI-Z-01 is cited/)
    && run({ ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}\n\`\`\`\nSee OI-Z-02.\n\`\`\`\n` }).violations.length === 0,
    "a row inside fenced code defines nothing, and a citation inside fenced code is not read");
  check(fenceAfter("```", " ~~~~~~~~~~  ← scalp") === "```" && fenceAfter("```", "```") === null && fenceAfter("````", "```") === "````"
    && fenceAfter(null, "```c") === "```" && fenceAfter(null, "~~~") === "~~~" && fenceAfter(null, "``` inline `x` ```") === null,
    "a fence closes only on the same character, at least as long (NP-HEX-ZM-001's `~~~~ ← scalp` drawing does not close a backtick fence)");
  check(run({ ...tree, "docs/np_d_001.md": "# NP-D-001\n\n```\n ~~~~~~  ← scalp\n```\n\n| ID | x |\n|---|---|\n| OI-L-02 | after the drawing |\n", "docs/np_e_001.md": "See OI-L-02.\n" }).violations.length === 0,
    "a row after a fenced drawing is read");
  check(fails(run({ ...tree, "app/x.kt":"// OI-AND-01: a label outside firmware defines nothing\n" }), /^OI-AND-01 is cited/), "a comment label outside firmware/ is a citation, not a definition");
  check(fails(run({ ...tree, "docs/superseded/np_old_001.md": "nothing here\n" }), /^OI-SM-01 is cited/), "the superseded document is what defined OI-SM-01");

  // A pull request that raises an item through its fragment, and cites it.
  const raisedLine = "- [ ] **`OI-P-01` (raised 2026-12-01) — on the page.**";
  const cites2 = { ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}Also OI-P-02.\n` };
  check(fails(run(cites2), /^OI-P-02 is cited/), "an item raised nowhere fails");
  check(run(cites2, { frags: [["claude-a.md", `## OPEN e\nafter: ${lineHash(raisedLine)} 1\ntext: - [ ] **\`OI-P-02\` (raised 2026-12-11) — from a fragment.**\n`]] }).violations.length === 0,
    "an item raised by a pending fragment's ## OPEN hunk is defined: the page is read with every fragment applied");

  // The baseline.
  const under = { ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}And OI-L-01.\n` };
  const line = "OI-L-01  OI-A-01  row deleted in abc123; NP-A-001 still cites it\n";
  check(fails(run(under), /^OI-L-01 is cited/) && run({ ...under, [BASELINE]: `# header\n\n${line}` }).violations.length === 0, "a listed undefined ID passes; the same ID unlisted fails");
  const stale = run({ ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}And OI-A-03.\n`, [BASELINE]: "OI-A-03  OI-A-01  wrongly listed\n" });
  check(stale.violations.length === 1 && /OI-A-03 is defined now\. Remove its line/.test(stale.violations[0]), "B1: an entry whose ID is defined fails until its line is removed");
  check(fails(run({ ...tree, [BASELINE]: "OI-L-09  OI-A-01  no longer cited\n" }), /OI-L-09 is no longer cited/), "B1: an entry whose ID is no longer cited fails");
  check(fails(run({ ...under, [BASELINE]: "OI-L-01  OI-Q-77  owner invented\n" }), /owning open item OI-Q-77 is defined nowhere/), "B2: an entry whose owning item is defined nowhere fails");
  const bad = run({ ...under, [BASELINE]: `${line}${line}OI-L-01 no owner\n` });
  check(fails(bad, /listed twice/) && fails(bad, /not "<ID> <owning open item>/), "B4: an ID listed twice and a malformed line fail");
  check(fails(run({ ...under, [BASELINE]: line }, { baseFiles: { ...under, [BASELINE]: "# empty list\n" } }), /OI-L-01 was not listed at the base \(HEAD\^1\)\. The list only shrinks/),
    "B3: an entry the base did not list fails: a lost row is restored, never listed");
  const fixed = { ...tree, "docs/np_b_001.md": `# NP-B-001\n\n${citing}And OI-L-01.\n`, "docs/np_a_001.md": `${owning}\n| ID | x |\n|---|---|\n| **OI-L-01** | restored |\n`, [BASELINE]: "# empty list\n" };
  check(run(fixed, { baseFiles: { ...under, [BASELINE]: line } }).violations.length === 0, "B3: removing an entry whose row is restored passes");
  const added = run({ ...under, [BASELINE]: line }, { baseFiles: under });
  check(added.violations.length === 0 && added.notes.some((n) => /has no ci\/open-item-refs-baseline\.txt: B3 not checked, this change adds the list/.test(n)),
    "B3: a base with no list (the change that adds it) passes, and says so");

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
    let base = flagValue(a, "--base") ?? null;
    if (base !== null) {
      try { git(root, "rev-parse", "-q", "--verify", `${base}^{commit}`); } catch { console.error(`--base ${base}: no such commit`); process.exit(2); }
    } else {
      try { git(root, "rev-parse", "-q", "--verify", "HEAD^2"); base = "HEAD^1"; } catch { base = null; }   // a pull_request merge checkout
    }
    const r = evaluate(root, base);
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
