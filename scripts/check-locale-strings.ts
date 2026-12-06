#!/usr/bin/env bun
/**
 * check-locale-strings.ts — user-facing text lives in locales/, never in code.
 *
 * The rule this enforces, stated in CLAUDE.md §17:
 *
 *   > Generated non-firmware code must not embed user-facing strings. Every
 *   > string a person reads is a key in locales/*.json, resolved at render.
 *   > Firmware renders no text at all and references no locale file.
 *
 * ── Why a gate rather than a convention ──────────────────────────────────────
 *
 * The convention already existed and had already failed. Before this check the
 * repository carried a complete i18n layer — 11 canonical locale files, a
 * generator, a String Catalog, `t()` — and the entire web protocol editor
 * rendered English literals through it: ten components, ~5,000 lines, with
 * `t()` called in exactly one file. iOS was in the same state across 222 view
 * call sites. The locale files were not wrong; nothing was reading them.
 *
 * That is the failure mode this catches, and it is invisible to every other
 * check in the tree. The code compiles. The tests pass. The screen renders
 * correctly — in English, for everyone, forever. Only a scan that asks "is this
 * literal being shown to a person?" sees it, so that is what this asks.
 *
 * ── What is actually checked ─────────────────────────────────────────────────
 *
 *   1. FIRMWARE names no locale key and includes no locale file. Firmware
 *      communicates through tones, LEDs and numeric status; text is the app's
 *      job. A locale reference appearing under firmware/ means that boundary
 *      moved, which is a decision, not a detail.
 *   2. COVERED non-firmware paths embed no user-facing prose. In TSX,
 *      "user-facing" means the literal reaches a render API — JSX text or a
 *      placeholder/title/aria-label attribute. In Kotlin and Swift it means
 *      ANY string literal in a covered file (see kotlinStringLiterals and
 *      swiftStringLiterals for why), and in Swift a persisted `.rawValue`
 *      handed to a render API too. Not every string: an identifier, a CSS
 *      class, a part number, a unit symbol or an SF Symbol name is not prose
 *      (see isProse, isIdentifierLiteral, acceptKotlinLiteral,
 *      swiftNotCopyContext).
 *   3. Every key referenced by code exists in locales/en.json, and every key in
 *      en.json is referenced by code. Both directions matter — a missing key
 *      renders as the key itself, and an orphan key is untranslated weight that
 *      translators are still asked to pay for.
 *   4. All 11 locale files carry every en.json key, so a locale cannot
 *      silently drop a string — and nothing more, except the extra CLDR plural
 *      categories of a family en.json defines (OI-I18N-03).
 *   5. TRANSLATIONS enter only verified, and stay as verified (#191). A locale
 *      value that differs from the English must have an entry in
 *      locales/_translations.json, and must still hash to what was verified;
 *      a current translation must keep the English's placeholders. See
 *      the ledger section below for the states and scripts/translations.ts for the
 *      only path that writes one.
 *   6. The CODEBASE TUTORIAL keeps the rule with its OWN locale files,
 *      tutorial/locales/<bcp47>.json, never locales/*.json and never the
 *      ledger: why, and what is checked, at checkTutorial.
 *
 * ── The reach, stated narrowly ───────────────────────────────────────────────
 *
 * This is a TEXT scan, not a parse. For TSX it reads the literal at a render
 * call site and cannot follow a string that arrives through a variable, so
 * `{someEnglishConstant}` passes. Kotlin and Swift are scanned per literal and
 * do not have that hole: a helper returning English from a `when`/`switch` is
 * seen where it is written. What they cannot see is English assembled from
 * something that is not a literal — an identifier's `.capitalized`, say. The
 * Swift exclusions are contexts (swiftNotCopyContext), so a new kind of
 * identifier position is flagged until someone names it there. That limit is
 * real and is the reason COVERED_PATHS is a list rather than "everything".
 *
 * PENDING_PATHS names the code this rule has NOT yet reached, with the reason.
 * Those trees are not silently excluded — they are excluded on the record, and
 * the list is the migration backlog. A gate that quietly skipped them would
 * report a clean tree that is not clean.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-locale-strings.ts --self-test
 * CI-Scans: locale key usage, and user-facing literals in covered app code and the tutorial
 * CI-Scan-Paths: app/** locales/** firmware/** common/core/** tutorial/**
 */
import { createHash } from "crypto";
import { existsSync, readFileSync, readdirSync, writeFileSync } from "fs";
import { join, basename } from "path";
import { execFileSync } from "child_process";

const ROOT = join(import.meta.dir, "..");
const LOCALES_DIR = join(ROOT, "locales");

/**
 * Trees where the rule is ENFORCED. The scan is literal-at-the-call-site, so a
 * tree only belongs here once its UI actually renders keys rather than passing
 * English through a variable.
 */
const COVERED_PATHS = [
  "app/web/src/",
  "common/", // the sources the web app shares with the simulator bundle
  "app/android/app/src/main/kotlin/life/neurone/app/ui/",
  "app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/", // the screens every platform shares (Compose Multiplatform)
  "tutorial/", // the codebase tutorial's JavaScript; its keys are in tutorial/locales/ (rule 6)
];

/**
 * Code this rule has NOT reached yet, and why. Listed so the gate's reach is
 * legible: each entry is work, not an exemption on principle.
 */
const PENDING_PATHS: Array<[string, string]> = [
  ["common/cloudstore/", "a Kotlin multiplatform module with no UI or resource dependency, like common/core: it holds the HTTP and object-store seams and the cloud adapters, whose strings are URLs, headers and exception diagnostics, and it cannot reference R.string or Res.string. `common/` is covered for the TypeScript the web app and the simulator share, so this module is carved out of it (NON_UI_MODULES)"],
  ["common/cloudauth/", "a Kotlin multiplatform module with no UI or resource dependency, like common/cloudstore: it holds OAuth endpoints, parameter names and exception diagnostics, and cannot reference R.string or Res.string. `common/` is covered for the TypeScript the web app and the simulator share, so this module is carved out of it (NON_UI_MODULES)"],
  ["common/core/", "a multiplatform module with no UI or resource dependency by design (no Android plugin, ISC-2..4), so it cannot reference R.string or Res.string at all; its display text needs a key-to-resource indirection first"],
  ["app/android/app/ (outside ui/)", "BLE, upload and signing code — diagnostics and protocol constants, not rendered text"],
  ["app/NeurOneUI/shared/ (outside ui/)", "the hub link and composition root — storage keys and protocol constants, not rendered text"],
  ["simulator/", "developer harness, not shipped UI"],
];

/**
 * Deliberately English, everywhere. These are not translated, and keying them
 * would add noise without adding reach.
 *
 *   - .npps parser and hub-compiler diagnostics name grammar keywords and token
 *     classes that are English by definition ("Expected 'protocol', got ...").
 *     They read as compiler output; the DSL itself is not localized.
 *   - Exhaustiveness/invariant throws are programmer errors that never render.
 *   - Generated constants (scripts/sync-constants.ts): the GATT UUID strings are wire identifiers, not copy.
 *   - Generated bounds (scripts/sync-constants.ts): each edge's `basis` and `source` note is an audit record in
 *     the data, never rendered.
 */
const DIAGNOSTIC_FILES = [
  "common/lib/nppsParser.ts",
  "common/lib/nppsCore.ts",
  "common/lib/nppsSerializer.ts",
  "app/web/src/lib/hubCompiler.ts",
];

/** A locale key: SCREAMING_SNAKE, which no prose string looks like. */
export const KEY_RE = /^[A-Z][A-Z0-9_]*$/;

/**
 * Prose = translatable words a person reads.
 *
 * Everything below is text that renders but is NOT translated, and each
 * exclusion is a category rather than a special case:
 *   - unit symbols and numbers: "Hz", "mA", "42%", "1064nm", "4×1"
 *   - product/tier designations and part numbers: "T1", "T2", "ZM-PBM-DUAL"
 *   - single glyphs and emoji used as icons: "x", ">", an arrow
 *   - identifiers and enum values: "pbm_transcranial", "ring_4x1"
 *
 * The test is deliberately "two or more letters forming a word, outside any
 * interpolation" — text inside ${...} or \(...) is an expression, not copy, and
 * counting it would flag "\(count)%" as prose because `count` contains letters.
 */
export function isProse(raw: string): boolean {
  const outside = raw
    .replace(/\$\{[^}]*\}/g, " ")        // TS/JS and Kotlin ${...}
    .replace(/\$[A-Za-z_]\w*/g, " ")      // Kotlin's bare $identifier form
    .replace(/\\\([^)]*\)/g, " ")        // Swift interpolation
    // 10-20 electrode designations ("Fp1", "Cz", "PO8") are labels, not words.
    .replace(/\b(Fp|AF|FC|FT|CP|TP|PO|[FCTPOA])(\d{1,2}|z)\b/g, " ");
  const words = outside.match(/[A-Za-z]{2,}/g);
  if (!words) return false;
  // Unit symbols and designations that survive the word test on their own.
  const NOT_PROSE = new Set([
    "Hz", "kHz", "mA", "uA", "mW", "cm", "mm", "nm", "ms", "sec", "min",
    "BPM", "MT", "px", "em", "rem", "id", "px", "T1", "T2", "EEG", "PBM",
    "MB", "KB", "GB", "DFU", "USB", "LED", "NIR", "TMS", "VNS", "HRV",
    "mC", "uC", "NeurOne",
  ]);
  return words.some((w) => !NOT_PROSE.has(w));
}

/**
 * Render sites in TSX: JSX text nodes, and attributes a person reads.
 *
 * The lookbehind excludes `=>`, `<=`, `>=` and `<>`: without it the arrow in
 * `onChange={v => update<typeof params>({...})}` reads as a closing tag and the
 * generic's `<` as the next opening one, so every generic call in the file is
 * reported as the JSX text "update".
 */
const JSX_TEXT = /(?<![=!<>-])>([^<>{}]*?)</g;
const JSX_ATTR = /\b(title|placeholder|aria-label|alt|label)=(?:"([^"]*)"|'([^']*)')/g;

/**
 * Kotlin is scanned by LITERAL, not by render call site.
 *
 * The first version matched only `Text("...")`, `Button("...")` and friends, and
 * missed the shape Compose code actually uses for enumerated copy: a helper that
 * returns English from a `when`, rendered later through a variable.
 *
 *     private fun phaseLabel(p: OtaPhase): String = when (p) {
 *         OtaPhase.FAILED -> "Update failed"          // never reaches Text("...")
 *     }
 *
 * SetupWizardScreen.kt and OtaScreen.kt shipped 30+ such strings past the gate.
 * So in covered Kotlin every string literal is copy unless it shows it is not:
 * a locale key (KEY_RE), an identifier (isIdentifierLiteral), or a raw `"""`
 * literal, which in this tree is `.npps` source and English by definition
 * (localization.md §17.3). There is no exemption for log or exception
 * messages; none exists in covered code, and one that appears is a decision.
 */
interface Literal { text: string; index: number; raw: boolean; end?: number; }

/**
 * Every Kotlin string literal in `body`, in source order.
 *
 * A tokenizer, not a regex, because literals nest inside templates:
 * `"${if (on) "On" else "Off"} mode"`. A `"[^"]*"` regex pairs the wrong quotes
 * there. Each literal is yielded with its `${...}` and `$name` templates blanked,
 * and the literals nested inside a template are yielded on their own. A char
 * literal `'"'` is skipped so its quote does not open a string.
 */
function kotlinStringLiterals(body: string): Literal[] {
  const out: Literal[] = [];
  const n = body.length;
  let i = 0;

  const skipChar = (): void => {
    const end = body.indexOf("'", body[i + 1] === "\\" ? i + 3 : i + 2);
    i = end < 0 ? n : end + 1;
  };

  const skipTemplate = (): void => {
    let depth = 1;
    while (i < n && depth > 0) {
      const c = body[i]!;
      if (c === '"') { readLiteral(); continue; }
      if (c === "'") { skipChar(); continue; }
      if (c === "{") depth++;
      else if (c === "}") depth--;
      i++;
    }
  };

  const readLiteral = (): void => {
    const start = i;
    const raw = body.startsWith('"""', i);
    const quote = raw ? '"""' : '"';
    i += quote.length;
    let text = "";
    while (i < n) {
      if (body.startsWith(quote, i)) { i += quote.length; break; }
      const c = body[i]!;
      if (!raw && c === "\n") break;                        // unterminated: stop at EOL
      if (!raw && c === "\\") { text += body.slice(i, i + 2); i += 2; continue; }
      if (c === "$" && body[i + 1] === "{") { i += 2; skipTemplate(); text += " "; continue; }
      if (c === "$" && /[A-Za-z_]/.test(body[i + 1] ?? "")) {
        i++;
        while (i < n && /\w/.test(body[i]!)) i++;
        text += " ";
        continue;
      }
      text += c;
      i++;
    }
    out.push({ text, index: start, raw });
  };

  while (i < n) {
    const c = body[i]!;
    if (c === '"') { readLiteral(); continue; }
    if (c === "'") { skipChar(); continue; }
    i++;
  }
  return out;
}

/**
 * A literal shaped like an identifier rather than copy: no whitespace, and at
 * least one `.`, `_`, `/` or `:` joining its parts. Store keys
 * (`np.onboarding.age-confirmed`), `.npps` tokens (`eeg_review`), paths and
 * URIs. A bare word such as "none" or "Verified" is NOT an identifier here:
 * it renders, so it is copy.
 */
export function isIdentifierLiteral(text: string): boolean {
  return /^[\w.\-\/:]+$/.test(text) && /\w[._\/:]\w/.test(text);
}

function acceptKotlinLiteral(lit: Literal): boolean {
  if (lit.raw) return false;
  const text = lit.text;
  if (KEY_RE.test(text)) return false;
  if (isIdentifierLiteral(text)) return false;
  return isProse(text);
}

/**
 * Every Swift string literal in `body`, in source order.
 *
 * Swift's literal grammar differs from Kotlin's in every place a regex breaks:
 *   - interpolation is `\(...)`, parenthesis-balanced, and may hold literals of
 *     its own: `"\(on ? "Stimulation on" : "off")"`;
 *   - `"""` opens a multi-line literal that runs to the next `"""`;
 *   - `#"..."#` is a raw literal (any number of `#`), where `\` is ordinary text
 *     and interpolation is spelled `\#(...)` with the same count of `#`;
 *   - there are no character literals, so `'` is never a delimiter;
 *   - block comments NEST: an inner `/*` needs its own close before the outer one ends.
 * Comments are handled here rather than by stripComments, whose `//` rule would
 * cut a literal such as `"a // b"` in half.
 *
 * Each literal is yielded with each interpolation replaced by HOLE, so a caller
 * can tell `"zone:\(name)"` (an identifier with a value in it) from
 * `"zone \(name)"` (a word and a value). The literals inside an interpolation
 * are yielded on their own. `raw` marks a `#"` literal.
 */
/** Stands in for an interpolation in a Swift literal's text; see acceptSwiftLiteral. */
const HOLE = "\u0001";

export function swiftStringLiterals(body: string): Literal[] {
  const out: Literal[] = [];
  const n = body.length;
  let i = 0;

  /** Skip a comment starting at i, if any. Returns whether one was skipped. */
  const skipComment = (): boolean => {
    if (body.startsWith("//", i)) {
      const end = body.indexOf("\n", i);
      i = end < 0 ? n : end;
      return true;
    }
    if (body.startsWith("/*", i)) {
      let depth = 0;
      while (i < n) {
        if (body.startsWith("/*", i)) { depth++; i += 2; continue; }
        if (body.startsWith("*/", i)) { depth--; i += 2; if (depth === 0) break; continue; }
        i++;
      }
      return true;
    }
    return false;
  };

  /** Skip an interpolation body; i is just past its `(`. Stops past the matching `)`. */
  const skipInterpolation = (): void => {
    let depth = 1;
    while (i < n && depth > 0) {
      if (skipComment()) continue;
      if (atLiteral()) { readLiteral(); continue; }
      const c = body[i]!;
      if (c === "(") depth++;
      else if (c === ")") depth--;
      i++;
    }
  };

  /** Does a literal (plain, multi-line or raw) open at i? */
  const atLiteral = (): boolean => {
    if (body[i] === '"') return true;
    if (body[i] !== "#") return false;
    let j = i;
    while (body[j] === "#") j++;
    return body[j] === '"';
  };

  const readLiteral = (): void => {
    const start = i;
    let hashes = 0;
    while (body[i] === "#") { hashes++; i++; }
    const multi = body.startsWith('"""', i);
    const open = multi ? '"""' : '"';
    i += open.length;
    const close = open + "#".repeat(hashes);
    const escape = "\\" + "#".repeat(hashes);
    let text = "";
    while (i < n) {
      if (body.startsWith(close, i)) { i += close.length; break; }
      if (!multi && body[i] === "\n") break;               // unterminated: stop at EOL
      if (body.startsWith(escape, i)) {
        const after = i + escape.length;
        if (body[after] === "(") { i = after + 1; skipInterpolation(); text += HOLE; continue; }
        text += body.slice(i, after + 1);
        i = after + 1;
        continue;
      }
      text += body[i]!;
      i++;
    }
    out.push({ text, index: start, raw: hashes > 0, end: i });
  };

  while (i < n) {
    if (skipComment()) continue;
    if (atLiteral()) { readLiteral(); continue; }
    i++;
  }
  return out;
}

/**
 * Swift is scanned by LITERAL too, for the same reason Kotlin is.
 *
 * The render-site scan this replaced matched `Text("...")`, a list of SwiftUI
 * views and `label:`/`title:`-style arguments. It could not see copy returned
 * from a helper and rendered through a variable:
 *
 *     private var summary: String {
 *         if parts.isEmpty { return "No modality limits configured" }   // passed
 *     }
 *
 * The first run of the literal rule found that shape in 21 covered files.
 *
 * A literal is copy unless its TEXT or its CONTEXT shows it is not. Each context
 * below is a category in the covered tree. None is a single string:
 *
 *   - an SF Symbol name: the argument of `systemName:`, `systemImage:`, or the
 *     project's `symbol:`/`icon:` parameters (including both arms of a ternary
 *     there), or a `return` inside a property or function whose name says it
 *     yields a symbol (`var systemImage`, `func iconName`);
 *   - an identifier by position: an `enum` raw value (`case x = "..."`, the
 *     persisted Codable form, see SWIFT_RAWVALUE_RENDER for the other half), a
 *     `.tag(...)` selection value, a subscript key (`message["alert"]`), an
 *     `encode(...)` wire token, a `.npps` block name (a `.named([...])` zone,
 *     an `NPLimitsSet(name:)`, which NPProtocolScripting writes back out as
 *     `limits "<name>" {`, so keying it would make a saved script depend on
 *     the locale it was saved in), a `case "..."` pattern, the right of
 *     `==`/`!=`,
 *     a `hasPrefix`/`hasSuffix` operand, and the `param:`, `parameterKey:`,
 *     `forKey:`, `subsystem:`, `category:` arguments;
 *   - a diagnostic that never renders: os.Logger levels, `print`, `fatalError`,
 *     `precondition*`, `assert*`, and a `DecodingError` `debugDescription:`;
 *   - anything inside a `#Preview` (it does not ship).
 *
 * Unlike Kotlin, a raw `#"..."#` literal is NOT exempt. No covered Swift uses
 * one for `.npps` source, so there is no category to exempt.
 */
const SWIFT_SYMBOL_ARG = /\b(systemName|systemImage|symbol|icon)\s*:\s*[^,(){}]*$/;
const SWIFT_IDENT_ARG = /\b(param|parameterKey|forKey|subsystem|category|debugDescription|target|source)\s*:\s*$/;
const SWIFT_DIAGNOSTIC_CALL =
  /(\blogger\.(trace|debug|info|notice|warning|error|critical|fault)|\bprint|\bfatalError|\bprecondition|\bpreconditionFailure|\bassert|\bassertionFailure)\(\s*$/;
const SWIFT_POSITIONAL_IDENT =
  /(\.tag|\bencode|\bhasPrefix|\bhasSuffix)\(\s*$|\.named\(\[\s*$|\bNPLimitsSet\(\s*name:\s*$|\w\[\s*$|\bcase\s+$|[=!]=\s*$/;
const SWIFT_RAW_VALUE = /\bcase\s+\w+\s*=\s*$/;
const SWIFT_DECODED_DEFAULT = /\bdecode\w*\([^()]*\)\s*\?\?\s*$/;
/** A `return` inside one of these yields a symbol name or a wire token. */
const SWIFT_IDENT_DECL_NAME = /symbol|icon|systemImage|slug|wireName/i;
const SWIFT_SYMBOL_DECL = /\b(?:var|func)\s+(\w+)/g;

/** Index ranges of `#Preview { ... }` / `#Preview("name") { ... }` bodies. */
function swiftPreviewRanges(body: string, lits: Literal[]): Array<[number, number]> {
  const inLiteral = (i: number) => lits.some((l) => i >= l.index && i < (l.end ?? l.index));
  const out: Array<[number, number]> = [];
  for (const m of body.matchAll(/#Preview\b/g)) {
    let i = m.index!;
    let depth = 0;
    let opened = false;
    for (; i < body.length; i++) {
      if (inLiteral(i)) continue;
      if (body[i] === "{") { depth++; opened = true; }
      else if (body[i] === "}" && --depth === 0 && opened) break;
    }
    out.push([m.index!, i]);
  }
  return out;
}

/** Why a Swift literal is not copy, or null if it is. `body` is the whole file. */
function swiftNotCopyContext(body: string, lit: Literal): string | null {
  const before = body.slice(Math.max(0, lit.index - 160), lit.index);
  if (SWIFT_SYMBOL_ARG.test(before)) return "symbol";
  if (SWIFT_IDENT_ARG.test(before)) return "identifier argument";
  if (SWIFT_DIAGNOSTIC_CALL.test(before)) return "diagnostic";
  if (SWIFT_POSITIONAL_IDENT.test(before)) return "identifier position";
  if (SWIFT_RAW_VALUE.test(before)) return "raw value";
  if (SWIFT_DECODED_DEFAULT.test(before)) return "decoded default";
  if (/\breturn\s*$/.test(before)) {
    let name = "";
    for (const m of body.slice(0, lit.index).matchAll(SWIFT_SYMBOL_DECL)) name = m[1]!;
    if (SWIFT_IDENT_DECL_NAME.test(name)) return "symbol";
  }
  return null;
}

/**
 * The Swift literals in `body` that are user-facing copy.
 *
 * Two rules need the whole file, not one literal:
 *   - A literal CONTINUED by `+` keeps the context of the literal it continues,
 *     so a `debugDescription:` split over two lines stays a diagnostic.
 *   - A bare value is an identifier if the same file uses that exact text in an
 *     identifier position. `"none"` returned from a Picker binding's `get:` is
 *     the value its `.tag("none")` and `val == "none"` name, not a word on
 *     screen. Raw values do not propagate this way: `case global = "Global"`
 *     must not license a `"Global"` shown elsewhere.
 */
function swiftCopyLiterals(body: string): Literal[] {
  const lits = swiftStringLiterals(body);
  const previews = swiftPreviewRanges(body, lits);
  const contexts = lits.map((l) => swiftNotCopyContext(body, l));
  const identifiers = new Set(
    lits.filter((_, k) => contexts[k] === "identifier position" || contexts[k] === "decoded default")
      .map((l) => l.text),
  );
  const out: Literal[] = [];
  let previous: string | null = null;
  for (let k = 0; k < lits.length; k++) {
    const lit = lits[k]!;
    const prev = lits[k - 1];
    const continues = prev !== undefined &&
      /^\s*\+\s*$/.test(body.slice(prev.end ?? prev.index, lit.index));
    const context: string | null = contexts[k] ?? (continues ? previous : null);
    previous = context;

    const text = lit.text.replaceAll(HOLE, " ");
    if (KEY_RE.test(text)) continue;
    // An interpolation inside an identifier is part of it: "zone:\(name)".
    if (isIdentifierLiteral(lit.text.replaceAll(HOLE, "x"))) continue;
    if (!isProse(text)) continue;
    if (previews.some(([a, b]) => lit.index >= a && lit.index <= b)) continue;
    if (context !== null) continue;
    if (identifiers.has(lit.text)) continue;
    out.push({ ...lit, text });
  }
  return out;
}

/**
 * The other half of the raw-value exclusion. A raw value is excluded above
 * because it is persisted, so it must not also be what a person reads:
 * `Text(freq.rawValue)` renders the Codable value "Weekly" verbatim, in
 * English, next to a `displayName` that was keyed for exactly this. So is
 * `String(format: String(localized: "X_FORMAT"), tier.rawValue)`: the format
 * is translated, the tier name in it is not. Both are violations.
 */
const SWIFT_RAWVALUE_RENDER =
  /\b(Text|Button|Label|Toggle|Section|LabeledContent|navigationTitle)\(\s*(?:verbatim:\s*)?[\w.$]*\.rawValue\s*\)/g;

/** `.rawValue` among the arguments of a localized `String(format:)`. */
function swiftRawValueInLocalizedFormat(body: string): number[] {
  const out: number[] = [];
  for (const m of body.matchAll(/String\(\s*format:\s*String\(\s*localized:/g)) {
    let depth = 0;
    let i = m.index! + "String".length;
    for (; i < body.length; i++) {
      if (body[i] === "(") depth++;
      else if (body[i] === ")" && --depth === 0) break;
    }
    const span = body.slice(m.index!, i);
    for (const r of span.matchAll(/\w\.rawValue\b/g)) out.push(m.index! + r.index!);
  }
  return out;
}

interface Violation { file: string; line: number; text: string; why: string; }

/** Remove // and /* *\/ comments so commented-out markup is not scanned. */
function stripComments(body: string): string {
  return body
    .replace(/\/\*[\s\S]*?\*\//g, (m) => m.replace(/[^\n]/g, " "))
    .replace(/(^|[^:])\/\/[^\n]*/g, (m, p1) => p1 + " ".repeat(m.length - p1.length));
}

function lineOf(body: string, index: number): number {
  let n = 1;
  for (let i = 0; i < index && i < body.length; i++) if (body[i] === "\n") n++;
  return n;
}

/**
 * JSX text is matched over the WHOLE file, not line by line.
 *
 * This is the second version of this function. The first matched `>text<` within
 * a single line and was demonstrated not to catch the very regression it exists
 * for: a button written as
 *
 *     <button onClick={onFormat}>
 *       Format
 *     </button>
 *
 * puts the `>`, the text and the `<` on three different lines, which is how most
 * JSX in this repository is actually formatted. A line-scoped scan reports that
 * tree clean.
 */
/**
 * A JavaScript string literal: its text (escapes resolved, each `${...}` kept as a hole) and the 40 characters
 * before it, which say how it is used.
 */
export interface JsLiteral { text: string; index: number; before: string; }

/**
 * Every string literal in a classic JavaScript file, in source order, skipping comments and regular-expression
 * literals. A `/` opens a regex where an operand is expected (after `(`, `,`, `=`, an operator or the start), and
 * divides after an operand; that is the whole of the ambiguity in the tutorial's ES5, and getting it wrong would read
 * the quote inside `/"/g` as the start of a string.
 */
export function jsStringLiterals(body: string): JsLiteral[] {
  const out: JsLiteral[] = [];
  let i = 0;
  let prev = ""; // the last significant character, or "x" for the end of an operand
  while (i < body.length) {
    const c = body[i]!;
    if (c === "/" && body[i + 1] === "/") { const e = body.indexOf("\n", i); i = e < 0 ? body.length : e; continue; }
    if (c === "/" && body[i + 1] === "*") { const e = body.indexOf("*/", i + 2); i = e < 0 ? body.length : e + 2; continue; }
    if (c === "/" && prev !== "x") {
      let j = i + 1, inClass = false;
      while (j < body.length && body[j] !== "\n") {
        const d = body[j]!;
        if (d === "\\") { j += 2; continue; }
        if (inClass) { if (d === "]") inClass = false; } else if (d === "[") inClass = true; else if (d === "/") break;
        j++;
      }
      i = j + 1;
      while (i < body.length && /[a-z]/i.test(body[i]!)) i++;
      prev = "x";
      continue;
    }
    if (c === '"' || c === "'" || c === "`") {
      let j = i + 1, text = "";
      while (j < body.length && body[j] !== c) {
        if (body[j] === "\\") { text += body[j + 1] === "n" ? "\n" : body[j + 1] ?? ""; j += 2; continue; }
        if (c === "`" && body[j] === "$" && body[j + 1] === "{") {
          let depth = 1; j += 2; text += "${}";
          while (j < body.length && depth) { if (body[j] === "{") depth++; else if (body[j] === "}") depth--; j++; }
          continue;
        }
        text += body[j]; j++;
      }
      out.push({ text, index: i, before: body.slice(Math.max(0, i - 40), i) });
      i = j + 1;
      prev = "x";
      continue;
    }
    if (!/\s/.test(c)) prev = /[\w$)\]]/.test(c) ? "x" : c;
    i++;
  }
  return out;
}

/**
 * Is this JavaScript literal copy a person reads? The tutorial builds its markup as strings, so the test looks at
 * the text OUTSIDE tags and entities. Not copy: a key, an identifier or path, a value that is only compared
 * (`ev.key === "Enter"`), a class list, a CSS selector or media query handed to the DOM, and the directive
 * "use strict". One word with no space is copy only when it is a capitalised word ("Next"): lower-case single words
 * are event names, attribute values and storage keys.
 */
export function jsCopyLiteral(lit: JsLiteral): boolean {
  if (lit.text === "use strict") return false;
  if (/(===|!==|==|!=)\s*$/.test(lit.before)) return false;
  if (/["']?class(Name)?["']?\s*[:=]\s*$/.test(lit.before)) return false;
  if (/(querySelector(All)?|closest|matchMedia)\(\s*$/.test(lit.before)) return false;
  const text = lit.text.replace(/<[^>]*>/g, " ").replace(/&[a-z]+;|&#\d+;/g, " ").trim();
  if (!text || KEY_RE.test(text) || isIdentifierLiteral(text)) return false;
  if (!/\s/.test(text)) return /^[A-Z][a-z]+$/.test(text);
  return isProse(text);
}

function scanSource(file: string, rawBody: string): Violation[] {
  const out: Violation[] = [];
  const body = stripComments(rawBody);

  if (file.endsWith(".js")) {
    // Tokenized from the RAW body: jsStringLiterals skips comments itself, and stripComments would read the `//` in
    // "http://www.w3.org/2000/svg" as a comment and cut the literal in half.
    for (const lit of jsStringLiterals(rawBody)) {
      if (jsCopyLiteral(lit)) out.push({ file, line: lineOf(rawBody, lit.index), text: lit.text, why: "string literal" });
    }
    return out;
  }

  if (file.endsWith(".kt")) {
    for (const lit of kotlinStringLiterals(body)) {
      if (acceptKotlinLiteral(lit)) {
        out.push({ file, line: lineOf(body, lit.index), text: lit.text, why: "string literal" });
      }
    }
    return out;
  }

  if (file.endsWith(".swift")) {
    // Tokenized from the RAW body: the tokenizer skips comments itself, and
    // stripComments would cut a literal holding "//" in half.
    for (const lit of swiftCopyLiterals(rawBody)) {
      out.push({ file, line: lineOf(rawBody, lit.index), text: lit.text, why: "string literal" });
    }
    for (const m of body.matchAll(SWIFT_RAWVALUE_RENDER)) {
      out.push({ file, line: lineOf(body, m.index!), text: m[0], why: "rawValue rendered" });
    }
    for (const at of swiftRawValueInLocalizedFormat(body)) {
      out.push({ file, line: lineOf(body, at), text: ".rawValue", why: "rawValue in a localized format" });
    }
    return out;
  }

  if (file.endsWith(".tsx")) {
    for (const m of body.matchAll(JSX_TEXT)) {
      const text = m[1]!.trim();
      if (accept(text)) out.push({ file, line: lineOf(body, m.index!), text, why: "JSX text" });
    }
    for (const m of body.matchAll(JSX_ATTR)) {
      const text = m[2] ?? m[3];
      if (text && accept(text)) {
        out.push({ file, line: lineOf(body, m.index!), text, why: `${m[1]}=` });
      }
    }
  }
  return out;
}

/**
 * A JSX-text capture that is really source code.
 *
 * Matching `>...<` across the whole file also brackets TypeScript generics:
 * `useState<AppView>({ view: 'menu' })` ... `Partial<NPLimitsSet>` puts a slab
 * of ordinary code between a `>` and a `<`. Real JSX text is copy — it carries
 * no statement separator, no arrow, and no declaration keyword.
 */
function looksLikeCode(text: string): boolean {
  if (/[;]/.test(text)) return true;
  if (/=>/.test(text)) return true;
  if (/^\(/.test(text.trim())) return true;
  return /\b(const|let|var|return|function|interface|type|import|export|new|extends|keyof)\b/.test(text);
}

/** Is this literal user-facing prose that should have been a key? */
function accept(text: string): boolean {
  if (looksLikeCode(text)) return false;
  if (KEY_RE.test(text)) return false;      // already a locale key
  // A capture with an unclosed interpolation is a mis-parse, not a string:
  // Text("\(x, specifier: "%.1f") Hz") ends the literal at the inner quote,
  // leaving "\(x, specifier: " — whose "specifier" would read as prose.
  if ((text.match(/\\\(/g)?.length ?? 0) > (text.match(/\)/g)?.length ?? 0)) return false;
  return isProse(text);
}

function tracked(): string[] {
  return execFileSync("git", ["ls-files"], { cwd: ROOT, encoding: "utf-8" })
    .split("\n")
    .filter(Boolean);
}

/** Kotlin modules under a covered tree that have no UI to render keys (see their PENDING_PATHS entries). */
const NON_UI_MODULES = ["common/cloudauth/", "common/cloudstore/", "common/core/"]; // common/core was app/android/core

function isCovered(f: string): boolean {
  if (DIAGNOSTIC_FILES.includes(f)) return false;
  if (NON_UI_MODULES.some((m) => f.startsWith(m))) return false;
  if (f.includes("/locales/") || f.startsWith("locales/")) return false;
  if (/\.(test|spec)\.[tj]sx?$/.test(f) || f.includes("Tests/")) return false;
  // .js is scanned in the tutorial only: elsewhere it is generated output or tooling, not app UI.
  if (f.startsWith("tutorial/") && f.endsWith(".js")) return true;
  if (!/\.(ts|tsx|swift|kt)$/.test(f)) return false;
  return COVERED_PATHS.some((p) => f.startsWith(p));
}

// ─── Checks ───────────────────────────────────────────────────────────────────

function loadCanonical(): Record<string, string> {
  return JSON.parse(readFileSync(join(LOCALES_DIR, "en.json"), "utf-8"));
}

/** (1) Firmware names no locale key and includes no locale file. */
function checkFirmware(files: string[], keys: Set<string>): string[] {
  const errs: string[] = [];
  for (const f of files.filter((x) => x.startsWith("firmware/") && !x.includes("/vendor/"))) {
    let body: string;
    try { body = readFileSync(join(ROOT, f), "utf-8"); } catch { continue; }
    if (/\blocales?\/[a-z-]+\.json\b|Localizable\.xcstrings/.test(body)) {
      errs.push(`${f}: references a locale file — firmware renders no text`);
    }
    for (const k of keys) {
      // Word-boundary match: NP_SESSION_STATUS_ACTIVE must not read as
      // SESSION_STATUS_ACTIVE, which is a different thing that happens to be a
      // suffix of it.
      if (new RegExp(`(^|[^A-Za-z0-9_])${k}([^A-Za-z0-9_]|$)`).test(body)) {
        errs.push(`${f}: names locale key ${k} — firmware renders no text`);
      }
    }
  }
  return errs;
}

/** (2) Covered app code embeds no user-facing prose. */
function checkEmbedded(files: string[]): Violation[] {
  const out: Violation[] = [];
  for (const f of files.filter(isCovered)) {
    let body: string;
    try { body = readFileSync(join(ROOT, f), "utf-8"); } catch { continue; }
    out.push(...scanSource(f, body));
  }
  return out;
}

/** (3) Key usage is bidirectional: none missing, none orphaned. */
function checkKeyUsage(files: string[], keys: Set<string>): string[] {
  const errs: string[] = [];
  // This file is excluded for the same reason as Markdown: its own comments
  // spell out the lookup forms (`t('KEY')`, `tPlural('BASE', n)`) as examples,
  // and a checker must not read its own documentation as a call site.
  //
  // Markdown is excluded: CLAUDE.md §17 documents the API with example calls
  // (`t('KEY')`, `tPlural('BASE', n)`), and reading prose as code would demand
  // canonical define KEY and BASE. Docs describe the lookup; they never perform
  // one, so a key mentioned only in prose is still an orphan.
  //
  // tutorial/ is excluded because its keys are not these keys: they live in
  // tutorial/locales/ and checkTutorial holds them (rule 6). Its quiz text, which
  // quotes the lookup forms (`t('SESSION_PAUSED_CONTACT_LOST', …)`) and turned main
  // red when it landed in code (#1242), is now in those locale files anyway.
  //
  // Tests are excluded from BOTH directions. i18n.test.ts deliberately looks up
  // "NONEXISTENT_KEY_12345" to prove t() returns the key when one is missing —
  // counting that as a reference would demand canonical define it. The same cut
  // keeps a key that only a test mentions from reading as "used".
  const sources = files.filter(
    (f) =>
      /\.(ts|tsx|js|mjs|swift|kt|kts|cs|py|rs|json|xml|npps|sh)$/.test(f) &&
      !f.startsWith("locales/") &&
      !f.startsWith("tutorial/") &&
      !f.includes("/locales/") &&
      !f.endsWith("Localizable.xcstrings") &&
      !/\.(test|spec)\.[tj]sx?$/.test(f) &&
      !f.includes("Tests/") &&
      !f.includes("/test/") &&
      // The codebase tutorial teaches the lookup forms by quoting them (`t('SESSION_PAUSED_CONTACT_LOST', …)` as a quiz answer);
      // a quotation is not a lookup, and no app builds from it.
      !f.startsWith("tutorial/") &&
      f !== "scripts/check-locale-strings.ts",
  );
  let blob = "";
  for (const f of sources) {
    try { blob += readFileSync(join(ROOT, f), "utf-8") + "\n"; } catch { /* binary */ }
  }
  // Keys a data table names by rule are referenced by the table, not by any source line: sync-uhdr-elements.ts
  // and sync-clinician-tiers.ts fail the build when one is missing from en.json, so none is an orphan. The
  // names are built here exactly as those scripts build them (the Swift app that read them is retired,
  // OI-UI-KMP-05; no Kotlin screen shows them yet, so deleting them would lose the translations).
  try {
    const elements = JSON.parse(readFileSync(join(ROOT, "app/NeurOneShared/Resources/uhdr-elements.json"), "utf-8"));
    for (const e of (elements.elements ?? elements) as Array<{ name: string }>) {
      const suffix = e.name.replace(/_/g, "");
      blob += `\nCONSENT_ELEMENT_${suffix}\nCONSENT_ELEMENT_DESC_${suffix}\n`;
    }
    const tiers = JSON.parse(readFileSync(join(ROOT, "app/NeurOneShared/Resources/clinician-tiers.json"), "utf-8"));
    for (const t of (tiers.tiers ?? tiers) as Array<{ name: string; priceUnit: string }>) {
      blob += `\nCLINICIAN_TIER_${t.name}\nCLINICIAN_TIER_PRICE_PER_${t.priceUnit}\n`;
    }
  } catch { /* the sync scripts report an unreadable table themselves */ }

  // A plural member is used when its BASE is referenced: tPlural('X', n) picks
  // X_ONE / X_OTHER at runtime, so neither member ever appears literally.
  const PLURAL = /_(ZERO|ONE|TWO|FEW|MANY|OTHER)$/;

  // Android never names the canonical key: sync-locales lowercases it into a
  // resource name, and Kotlin says R.string.tab_history / @string/tab_history, or
  // Res.string.tab_history in the Compose Multiplatform code under app/NeurOneUI.
  // Collect those so a key used only by Android does not read as an orphan.
  const androidRefs = new Set<string>();
  for (const m of blob.matchAll(/(?:\bR\.string\.|\bR\.plurals\.|\bRes\.string\.|\bRes\.plurals\.|@string\/|@plurals\/)([a-z0-9_]+)/g)) {
    androidRefs.add(m[1]!);
  }
  const usedByAndroid = (k: string) => androidRefs.has(k.toLowerCase());

  const orphans = [...keys].filter((k) => {
    if (blob.includes(k)) return false;
    if (usedByAndroid(k)) return false;
    if (PLURAL.test(k)) {
      const base = k.replace(PLURAL, "");
      if (blob.includes(base) || usedByAndroid(base)) return false;
    }
    return true;
  });
  for (const k of orphans.sort()) {
    errs.push(`locales/en.json: ${k} is referenced by no code — delete it from every locale file`);
  }

  // Keys the code names that canonical does not define. Only the explicit
  // lookup forms are read, so an ordinary SCREAMING_SNAKE constant is not
  // mistaken for a key.
  const LOOKUPS = [
    /\bt\(\s*['"]([A-Z][A-Z0-9_]*)['"]/g,
    /\btPlural\(\s*['"]([A-Z][A-Z0-9_]*)['"]/g,
    /String\(\s*localized:\s*"([A-Z][A-Z0-9_]*)"/g,
  ];
  const referenced = new Set<string>();
  for (const re of LOOKUPS) for (const m of blob.matchAll(re)) referenced.add(m[1]);
  const lowerKeys = new Set([...keys].map((k) => k.toLowerCase()));
  const pluralBases = new Set(
    [...keys].filter((k) => PLURAL.test(k)).map((k) => k.replace(PLURAL, "").toLowerCase()),
  );
  for (const name of [...androidRefs].sort()) {
    if (lowerKeys.has(name) || pluralBases.has(name)) continue;
    // A CLDR category English lacks (few, many, two, zero) of a family it defines: the Compose output declares
    // it in every locale that has the category and in the default (sync-locales.ts, OI-UI-KMP-08).
    const member = name.match(/^(.*)_(zero|one|two|few|many|other)$/);
    if (member && pluralBases.has(member[1]!)) continue;
    errs.push(`Android references @string/${name}, which no canonical key generates`);
  }

  for (const k of [...referenced].sort()) {
    if (keys.has(k)) continue;
    if (PLURAL.test(k) ? keys.has(k.replace(PLURAL, "")) : false) continue;
    // tPlural names a base; its members carry the suffixes.
    if ([...keys].some((x) => x.startsWith(k + "_"))) continue;
    errs.push(`code references key ${k}, which locales/en.json does not define`);
  }
  return errs;
}

/**
 * (4) Every locale carries every en.json key, so a locale cannot silently drop
 * a string. The one thing it may add is a plural category its own language
 * has and English does not (OI-I18N-03): `_FEW` / `_MANY` for Russian, `_ZERO`
 * / `_TWO` / `_FEW` / `_MANY` for Arabic, `_MANY` (exact millions) for French,
 * Spanish and Catalan — on a family en.json already defines.
 * Anything else extra is an orphan.
 */
export function localeParityErrors(
  canonical: Record<string, string>,
  locale: string,
  values: Record<string, string>,
): string[] {
  const errs: string[] = [];
  const allowed = sourcesFor(canonical, locale);
  for (const k of Object.keys(canonical)) {
    if (!(k in values)) errs.push(`locales/${locale}.json: missing key ${k}`);
  }
  for (const k of Object.keys(values)) {
    if (k in allowed) continue;
    errs.push(
      PLURAL_MEMBER.test(k)
        ? `locales/${locale}.json: extra key ${k} — not a plural family in en.json, or not a CLDR ` +
            `plural category of "${locale}" (it has ${localePluralCategories(locale).join(", ")})`
        : `locales/${locale}.json: extra key ${k} not in en.json`,
    );
  }
  return errs;
}

function checkLocaleParity(canonical: Record<string, string>): string[] {
  const errs: string[] = [];
  for (const f of readdirSync(LOCALES_DIR).filter((x) => x.endsWith(".json") && !x.startsWith("_"))) {
    const code = basename(f, ".json");
    if (code === "en") continue;
    const d = JSON.parse(readFileSync(join(LOCALES_DIR, f), "utf-8"));
    errs.push(...localeParityErrors(canonical, code, d));
  }
  return errs;
}

/**
 * A canonical value must never carry a platform's own interpolation syntax.
 * `String(localized: "K")` and `stringResource(R.string.k)` are lookups, not
 * string literals — a `\\(expr)` or `${expr}` that survives into the value is
 * rendered to the user verbatim, and the argument it names is silently dropped
 * at the call site. Placeholders are `{0}`, `{1}` (§17); `${0}` is a literal
 * dollar sign in front of one, which is fine.
 *
 * The `@` conversion is the same class of defect and the reason this rule was
 * widened (OI-I18N-01). `%@` and `%1$@` are Apple-only spellings, and
 * `sync-locales.ts` converts placeholders by matching `{n}` — so a value
 * carrying `@` matches nothing, both generators copy it through verbatim, and
 * it lands in `Localizable.xcstrings` as exactly what `String(format:)` wants.
 * Apple therefore renders it correctly and nothing fails. Android's
 * `Resources.getString(id, args)` runs `java.util.Formatter`, where `@` is an
 * unknown conversion: `UnknownFormatConversionException`, a crash rather than a
 * mis-render. Ten keys sat in that state for months because the only platform
 * reading them was the one it happens to be correct on.
 *
 * The rest of the printf family followed (OI-I18N-02). `%d` and `%.1f` are
 * valid in both `String(format:)` and `java.util.Formatter`, so they never
 * crashed — but a bare `%d` is consumed in source order, so a translator could
 * not reorder arguments, and web's `t()` rendered it literally. Fourteen keys
 * were converted before translation started (#191) so none has to be
 * re-translated; the rule now rejects every conversion, not only `@`.
 */
function checkInterpolationSyntax(canonical: Record<string, string>): string[] {
  const errs: string[] = [];
  for (const [k, v] of Object.entries(canonical)) {
    if (v.includes("\\(")) {
      errs.push(`${k}: carries Swift interpolation \\(…) — use {0} and String(format:) at the call site`);
    }
    if (/\$\{[^0-9]/.test(v)) {
      errs.push(`${k}: carries \${…} interpolation — use {0} and pass the value as an argument`);
    }
    const apple = v.match(/%(?:\d+\$)?@/g);
    if (apple) {
      errs.push(
        `${k}: carries the Apple-only ${apple[0]} conversion — use {0} (Android's Formatter ` +
          `throws UnknownFormatConversionException on @, so this crashes rather than mis-renders). ` +
          `Convert EVERY conversion in the value, not just this one: the generator escapes a ` +
          `literal % only once a {n} is present, so a half-converted value emits %%1$d.`,
      );
    }
    // OI-I18N-02: the rest of the printf family. %d / %.1f / %1$d are valid on
    // both native platforms, so they never crash — what they cost is §17.2's
    // purpose. A canonical {n} is positional by construction, so a translator
    // may reorder arguments; a bare %d is consumed in source order, and web's
    // t() substitutes {n} and nothing else, so it renders the specifier itself.
    // No space in the flag set: a literal percent before a word ("{0}% of")
    // and the %MT unit are text, not conversions.
    const printf = v.match(/%(?:\d+\$)?[-#+0,(]*\d*(?:\.\d+)?[diouxXeEfgGcs]/g);
    if (printf && !apple) {
      errs.push(
        `${k}: carries the printf conversion ${printf[0]} — use {0}/{1} so a translation can reorder ` +
          `its arguments, and format the value at the call site (on Apple, String(…) or ` +
          `NPNumberFormatter; {n} generates %n$@, which takes an object). Convert EVERY ` +
          `conversion in the value.`,
      );
    }
    // A lone backslash is the signature of a literal that was split mid-escape:
    // `delete \"\\(name)\"` keyed only as far as the escaped quote leaves the
    // value ending in `\`, and the remainder stranded as code at the call site.
    if (v.includes("\\")) {
      errs.push(`${k}: contains a backslash — a keyed value is plain text, so this is a literal truncated mid-escape`);
    }
  }
  return errs;
}

// ─── Translation ledger (#191) ─────────────────────────────────────────────────

/**
 * Which locale values are verified translations (#191). Exported for
 * scripts/translations.ts, the only writer; kept in this file so the gate's
 * self-test stays hermetic.
 *
 * Every locale file carries the full key set (CLAUDE.md §17), and until a key is
 * translated its value is the English. That makes "is this string translated?"
 * unanswerable from the locale files alone: a French value equal to the English
 * may be untranslated or may be a product name that is the same in French, and a
 * French value that differs may be a verified translation or somebody's guess.
 *
 * The ledger, `locales/_translations.json`, answers it. One entry per
 * (locale, key) that a native speaker has verified, holding two hashes:
 *
 *   source  hash of the en.json value the translation was made FROM
 *   value   hash of the locale value that was verified
 *
 * From those, every (locale, key) has exactly one state:
 *
 *   untranslated  no entry. The value must still equal the English — an
 *                 unverified translation cannot enter a locale file.
 *   translated    source matches en.json today; value matches the file.
 *   stale         the English has changed since. The translation stays in place
 *                 (#191: adding or editing strings never modifies a translated
 *                 one) and is re-issued to translators by the next export.
 *   tampered      the locale value no longer matches what was verified — it was
 *                 edited outside `scripts/translations.ts import`. A gate failure.
 *
 * `en` is the source locale and never has entries. A key deleted from en.json
 * must also leave the ledger, or the gate reports the orphan.
 *
 * Hash, not text: the ledger must not become a second copy of any string (the
 * §17.5 failure), and a hash says "this exact value" without saying it twice.
 */
export const SOURCE_LOCALE = "en";

export interface LedgerEntry {
  /** hash of the en.json value translated from */
  source: string;
  /** hash of the verified locale value */
  value: string;
  /** who verified it as a native speaker — an identifier the importer supplies */
  verifiedBy: string;
  /** ISO date (YYYY-MM-DD) of the import */
  verifiedOn: string;
}

/** locale → key → entry */
export type Ledger = Record<string, Record<string, LedgerEntry>>;

export type TranslationState = "untranslated" | "translated" | "stale" | "tampered";

export function hashText(s: string): string {
  return createHash("sha256").update(s, "utf8").digest("hex").slice(0, 16);
}

export function ledgerPath(localesDir: string): string {
  return join(localesDir, "_translations.json");
}

export function loadLedger(localesDir: string): Ledger {
  const p = ledgerPath(localesDir);
  if (!existsSync(p)) return {};
  return JSON.parse(readFileSync(p, "utf-8")) as Ledger;
}

/** Sorted at both levels, so a write is a pure function of content. */
export function saveLedger(localesDir: string, ledger: Ledger): void {
  const out: Ledger = {};
  for (const loc of Object.keys(ledger).sort()) {
    const entries = ledger[loc]!;
    if (Object.keys(entries).length === 0) continue;
    out[loc] = {};
    for (const k of Object.keys(entries).sort()) out[loc]![k] = entries[k]!;
  }
  writeFileSync(ledgerPath(localesDir), JSON.stringify(out, null, 2) + "\n");
}

/** The target locale codes: every locale file except the source and `_` files. */
export function targetLocales(localesDir: string): string[] {
  return readdirSync(localesDir)
    .filter((f) => f.endsWith(".json") && !f.startsWith("_"))
    .map((f) => basename(f, ".json"))
    .filter((c) => c !== SOURCE_LOCALE)
    .sort();
}

export function stateOf(
  source: string,
  value: string,
  entry: LedgerEntry | undefined,
): TranslationState {
  if (!entry) return "untranslated";
  if (entry.value !== hashText(value)) return "tampered";
  if (entry.source !== hashText(source)) return "stale";
  return "translated";
}

/** `{0}`, `{1}` … in first-appearance order, deduplicated and sorted. */
export function placeholders(s: string): string[] {
  return [...new Set(s.match(/\{\d+\}/g) ?? [])].sort();
}

// ─── Plural categories (OI-I18N-03) ───────────────────────────────────────────
//
// en.json's plural families carry English's categories: `_ONE` / `_OTHER`, and
// sometimes an explicit `_ZERO` (count === 0 exactly, in every language). CLDR
// gives other languages more — Russian one/few/many/other, Arabic
// zero/one/two/few/many/other — and a family that can only hold English's two
// forces one wrong sentence for 2, 5 or 21. A locale may therefore carry the
// extra CLDR categories of a family en.json defines, and nothing else extra.
// An extra category has no English of its own; it is translated FROM the
// family's `_OTHER`, which is what the source hash is taken of.

export const PLURAL_MEMBER = /_(ZERO|ONE|TWO|FEW|MANY|OTHER)$/;
const CATEGORY_ORDER = ["ZERO", "ONE", "TWO", "FEW", "MANY", "OTHER"];

/** The locale's CLDR plural categories, upper-case, in a fixed order. */
export function localePluralCategories(locale: string): string[] {
  const cats = new Intl.PluralRules(locale).resolvedOptions().pluralCategories.map((c) => c.toUpperCase());
  return CATEGORY_ORDER.filter((c) => cats.includes(c));
}

/** Bases of the plural families in canonical — those with an `_OTHER` member. */
export function pluralBases(canonical: Record<string, string>): string[] {
  return Object.keys(canonical)
    .filter((k) => k.endsWith("_OTHER"))
    .map((k) => k.slice(0, -"_OTHER".length))
    .sort();
}

/**
 * Every key a locale may carry, mapped to the English it is translated from:
 * en.json itself, plus each extra CLDR category → the family's `_OTHER`.
 */
export function sourcesFor(canonical: Record<string, string>, locale: string): Record<string, string> {
  const out: Record<string, string> = { ...canonical };
  if (locale === SOURCE_LOCALE) return out;
  for (const base of pluralBases(canonical)) {
    for (const cat of localePluralCategories(locale)) {
      const k = `${base}_${cat}`;
      if (!(k in out)) out[k] = canonical[`${base}_OTHER`]!;
    }
  }
  return out;
}

/**
 * An English plural member no selector ever reads in this locale: `_ONE` in
 * Chinese or Indonesian, whose only category is `other`. `_ZERO` is never
 * unused — every platform's explicit-zero rule reads it for count 0.
 */
export function isUnusedPluralMember(canonical: Record<string, string>, locale: string, key: string): boolean {
  const m = key.match(PLURAL_MEMBER);
  if (!m || !(key in canonical) || m[1] === "ZERO") return false;
  if (!(`${key.slice(0, -m[0].length)}_OTHER` in canonical)) return false;
  return !localePluralCategories(locale).includes(m[1]!);
}

/**
 * A few counts that select `category` in `locale`, for a translator. Whole
 * numbers first; a category no whole number reaches (Russian `other`) gets
 * fractional examples instead, so the translator sees why it exists.
 */
export function pluralExamples(locale: string, category: string): number[] {
  const rules = new Intl.PluralRules(locale);
  const out: number[] = [];
  for (let n = 0; n <= 1_000_000 && out.length < 6; n = n < 1000 ? n + 1 : n * 10) {
    if (rules.select(n).toUpperCase() === category) out.push(n);
  }
  for (let n = 0.5; n < 10 && out.length === 0; n++) {
    if (rules.select(n).toUpperCase() === category) out.push(n, n + 1);
  }
  return out;
}

/**
 * Does `category` select exactly one whole number in `locale`? Arabic zero,
 * one and two do (0, 1, 2), and so does English one; Russian one does not
 * (1, 21, 31 …), and nor does French many (1,000,000, 2,000,000 …).
 */
function selectsOneCount(locale: string, category: string): boolean {
  const rules = new Intl.PluralRules(locale);
  const probe = [...Array.from({ length: 2001 }, (_, n) => n), 10_000, 100_000, 1_000_000, 2_000_000, 10_000_000];
  return probe.filter((n) => rules.select(n).toUpperCase() === category).length === 1;
}

/**
 * Why a translation's placeholders do not fit its source, or null if they do.
 * Every `{n}` must survive — with one exception: a plural member whose category
 * selects exactly one count may drop the count `{0}`, because the word already
 * says it (Arabic dual "سطران", "two lines"). Where the category spans many
 * counts (Russian one: 1, 21, 31) the number must stay.
 */
export function placeholderMismatch(
  canonical: Record<string, string>,
  locale: string,
  key: string,
  source: string,
  translation: string,
): string | null {
  const want = placeholders(source);
  const got = placeholders(translation);
  if (want.join(",") === got.join(",")) return null;
  const m = key.match(PLURAL_MEMBER);
  const isFamily = m !== null && `${key.slice(0, -m[0].length)}_OTHER` in canonical;
  const onlyCountDropped =
    want.filter((p) => !got.includes(p)).join(",") === "{0}" && got.every((p) => want.includes(p));
  if (isFamily && onlyCountDropped && selectsOneCount(locale, m![1]!)) return null;
  return `placeholders [${got.join(",")}] do not match the English [${want.join(",")}]`;
}

/**
 * The ledger's own invariants, for the gate. Returns one message per violation.
 * Stale entries are NOT violations: an English copy edit must never be blocked
 * on a translator.
 */
export function checkLedger(
  canonical: Record<string, string>,
  locales: Record<string, Record<string, string>>,
  ledger: Ledger,
): string[] {
  const errs: string[] = [];
  if (ledger[SOURCE_LOCALE]) {
    errs.push(`_translations.json: "${SOURCE_LOCALE}" is the source locale and cannot carry entries`);
  }
  for (const loc of Object.keys(ledger)) {
    if (loc !== SOURCE_LOCALE && !locales[loc]) {
      errs.push(`_translations.json: entries for "${loc}", which has no locale file`);
    }
  }
  for (const [loc, values] of Object.entries(locales)) {
    const entries = ledger[loc] ?? {};
    const sources = sourcesFor(canonical, loc);
    for (const k of Object.keys(entries)) {
      if (!(k in sources)) {
        errs.push(`_translations.json: ${loc}/${k} — key no longer exists in en.json; remove the entry`);
      }
    }
    for (const [k, en] of Object.entries(sources)) {
      const v = values[k];
      if (v === undefined) continue; // parity is reported by its own check
      const st = stateOf(en, v, entries[k]);
      if (st === "untranslated" && !(k in canonical)) {
        // An extra plural category has no English to hold while untranslated,
        // so it exists only as a verified translation.
        errs.push(
          `locales/${loc}.json: ${k} is a plural category English does not have, with no verified ` +
            `translation on record — it enters only through \`bun scripts/translations.ts import\``,
        );
      } else if (st === "untranslated" && v !== en) {
        errs.push(
          `locales/${loc}.json: ${k} differs from en.json but has no verified translation on record. ` +
            `If the English was edited, run \`bun scripts/translations.ts fill\`; a translation enters ` +
            `only through \`bun scripts/translations.ts import\` (#191)`,
        );
      } else if (st === "tampered") {
        errs.push(
          `locales/${loc}.json: ${k} is a verified translation that has been edited since it was ` +
            `verified — restore it, or re-import the corrected value with its reviewer`,
        );
      }
      // Placeholder parity on a current translation. A translation that drops
      // {1} silently loses an argument on every platform. Not on a stale one:
      // the English may have gained a placeholder the translator has not seen.
      if (st === "translated") {
        const why = placeholderMismatch(canonical, loc, k, en, v);
        if (why) errs.push(`locales/${loc}.json: ${k} — ${why}`);
      }
    }
  }
  return errs;
}

// ─── Self-test ────────────────────────────────────────────────────────────────

/**
 * Proves each rule can FAIL. A gate that has never been seen to reject is not
 * known to be a gate.
 */
// ─── (6) The codebase tutorial ────────────────────────────────────────────────

const TUTORIAL_LOCALES_DIR = join(ROOT, "tutorial", "locales");
/** Data-table fields whose value is text, so must be a key (an array of them for `options`). */
const TUTORIAL_TEXT_FIELDS = new Set(["title", "blurb", "why", "intro", "prompt", "explain", "code", "label", "sub", "detail", "say"]);
/** Fields whose entries are a repository path (an identifier) or, when they carry a note, a key. */
const TUTORIAL_PATH_FIELDS = new Set(["cite", "read", "files"]);
const PLACEHOLDER = /\{\d+\}/g;

/**
 * The codebase tutorial follows rule (6): code and data carry keys, and the text lives in tutorial/locales/<bcp47>.json,
 * one file per app locale with the keys of its en.json. Its keys stay out of locales/*.json because the tutorial is a
 * learning aid that changes with the architecture, not a controlled document; its text needs no legal or regulatory
 * review, so it has no ledger entry and never reaches an app bundle or a translator export.
 *
 * Every problem with the tutorial's strings: a text field that names no key, a lookup of a key the English lacks, a
 * key nothing uses, a locale missing a key or carrying an extra one, a locale set that differs from the apps', and a
 * locale value that drops or adds a placeholder. The embedded-prose scan of its JavaScript is check (2).
 */
export function checkTutorial(files: string[]): string[] {
  const errs: string[] = [];
  const js = files.filter((f) => f.startsWith("tutorial/") && f.endsWith(".js"));
  if (!js.length && !existsSync(TUTORIAL_LOCALES_DIR)) return errs;
  if (!existsSync(join(TUTORIAL_LOCALES_DIR, "en.json"))) return ["tutorial/locales/en.json is missing"];
  const en: Record<string, string> = JSON.parse(readFileSync(join(TUTORIAL_LOCALES_DIR, "en.json"), "utf-8"));
  const keys = new Set(Object.keys(en));

  // The data tables: every text field names a key.
  const data: Record<string, unknown> = {};
  for (const f of js.filter((x) => !x.endsWith("/app.js"))) {
    try { new Function("window", readFileSync(join(ROOT, f), "utf-8"))(data); } catch (e) { errs.push(`${f}: does not evaluate (${e})`); }
  }
  const walk = (v: unknown, field: string, where: string): void => {
    if (typeof v === "string") {
      if (TUTORIAL_TEXT_FIELDS.has(field) && !keys.has(v)) errs.push(`${where}.${field}: "${v.slice(0, 60)}" is not a key in tutorial/locales/en.json`);
      if (TUTORIAL_PATH_FIELDS.has(field) && /\s/.test(v)) errs.push(`${where}.${field}: "${v.slice(0, 60)}" is text, not a path: make it a key`);
      if (TUTORIAL_PATH_FIELDS.has(field) && KEY_RE.test(v) && !keys.has(v)) errs.push(`${where}.${field}: ${v} is not a key in tutorial/locales/en.json`);
      return;
    }
    if (Array.isArray(v)) {
      if (field === "options" && v.every((x) => typeof x === "string")) for (const x of v) walk(x, "prompt", where + ".options");
      else if (field === "options") for (const x of v) walk(Array.isArray(x) ? x[1] : x, "label", where + ".options");
      else if (field === "edges") for (const e of v) { if (Array.isArray(e) && e.length > 2) walk(e[2], "label", where + ".edges"); }
      else for (const x of v) walk(x, field, where);
      return;
    }
    if (v && typeof v === "object") {
      const id = (v as { id?: unknown }).id;
      for (const [k, x] of Object.entries(v)) walk(x, k, typeof id === "string" ? `${where}[${id}]` : where);
    }
  };
  for (const [name, v] of Object.entries(data)) walk(v, name, name);

  // Lookups name a defined key, and every defined key is used.
  let blob = "";
  for (const f of js) blob += readFileSync(join(ROOT, f), "utf-8") + "\n";
  for (const m of blob.matchAll(/\bt(?:Plural|Html)?\(\s*["']([A-Z][A-Z0-9_]*)["']/g)) {
    const k = m[1]!;
    if (!keys.has(k) && ![...keys].some((x) => x.startsWith(k + "_"))) errs.push(`tutorial: t("${k}") names no key in tutorial/locales/en.json`);
  }
  const PLURAL = /_(ZERO|ONE|TWO|FEW|MANY|OTHER)$/;
  for (const k of [...keys].sort()) {
    const quoted = (x: string) => blob.includes(`"${x}"`) || blob.includes(`'${x}'`);
    if (quoted(k) || (PLURAL.test(k) && quoted(k.replace(PLURAL, "")))) continue;
    errs.push(`tutorial/locales/en.json: ${k} is used by nothing in tutorial/ — delete it from every tutorial locale`);
  }

  // The same locales as the apps, each with exactly the English keys and the English placeholders.
  const appCodes = targetLocales(LOCALES_DIR).concat("en").filter((c, i, a) => a.indexOf(c) === i).sort();
  const codes = readdirSync(TUTORIAL_LOCALES_DIR).filter((x) => x.endsWith(".json")).map((x) => x.slice(0, -5)).sort();
  if (codes.join() !== appCodes.join()) errs.push(`tutorial/locales holds ${codes.join(", ")}; the apps' locales are ${appCodes.join(", ")}`);
  for (const code of codes) {
    const text = readFileSync(join(TUTORIAL_LOCALES_DIR, `${code}.json`), "utf-8");
    const loc: Record<string, string> = JSON.parse(text);
    if (Object.keys(loc).join() !== Object.keys(loc).sort().join()) errs.push(`tutorial/locales/${code}.json: keys are not sorted`);
    if (text !== JSON.stringify(loc, null, 2) + "\n") errs.push(`tutorial/locales/${code}.json: not 2-space JSON with a trailing newline`);
    for (const k of keys) {
      if (!(k in loc)) { errs.push(`tutorial/locales/${code}.json: missing ${k}`); continue; }
      const want = (en[k]!.match(PLACEHOLDER) ?? []).sort().join(), got = (loc[k]!.match(PLACEHOLDER) ?? []).sort().join();
      if (want !== got) errs.push(`tutorial/locales/${code}.json: ${k} has placeholders [${got}], the English has [${want}]`);
    }
    for (const k of Object.keys(loc)) if (!keys.has(k)) errs.push(`tutorial/locales/${code}.json: ${k} is not in tutorial/locales/en.json`);
  }
  return errs;
}

function selfTest(): void {
  const cases: Array<[string, boolean]> = [
    // [what the scanner is given, should it be flagged]
    ['        <div className="x">Save Changes</div>', true],
    ["        <span>{t('WEB_SAVE_CHANGES')}</span>", false],
    ['        <input placeholder="Protocol name" />', true],
    ["        <input placeholder={t('WEB_PLACEHOLDER_PROTOCOL_NAME')} />", false],
    ['        <span>{value}Hz</span>', false],          // unit symbol
    ['        <span>42%</span>', false],                // number
    ['        <div>T2</div>', false],                   // tier designation
    ["        // <div>a comment mentioning Save Changes</div>", false],
    // The regression the first version of scanSource did not catch: JSX text on
    // its own line, which is how most markup in this repository is formatted.
    ['      <button onClick={onFormat}>\n        Format\n      </button>', true],
    ["      <button onClick={onFormat}>\n        {t('SCRIPT_FORMAT')}\n      </button>", false],
  ];
  let bad = 0;
  for (const [src, shouldFlag] of cases) {
    const flagged = scanSource("x.tsx", src).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: ${JSON.stringify(src)} -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  const swiftCases: Array<[string, boolean]> = [
    ['            Text("Save Changes")', true],
    ['            Text("WEB_SAVE_CHANGES")', false],
    ['            Button("Add Helmet") {}', true],
    ['            Text("\\(count)%")', false],           // value + unit
    ['            Text("T2")', false],
    ['            OptionalDoubleField(label: "Max Intensity", unit: "%", value: b)', true],
    ['            OptionalDoubleField(label: String(localized: "LIMITS_MAX_INTENSITY"), unit: "%", value: b)', false],
    ['            Image(systemName: "waveform.path.ecg")', false],   // SF Symbol, not text
    ['            InfoRow(title: "HRV Biofeedback", detail: "Coherence training.")', true],
    // The regression the render-site scan missed: copy returned from a
    // `switch` and rendered later through a variable. (ModalityEditorView,
    // LimitsSettingsView, SessionStatusView all shipped this shape.)
    ['        switch target {\n        case .clinicianSelected: return "Clinician selects at session start"\n        }', true],
    ['        if parts.isEmpty { return "No modality limits configured" }', true],
    ['        saveError = "Protocol name cannot be empty."', true],
    // A ternary inside a render call: the first argument is not a literal.
    ['            Text(connected ? "Hub connected" : "Hub not connected")', true],
    ['            Button(allowed ? "Cancel" : "Close") { dismiss() }', true],
    // Literals nested in an interpolation are found; the interpolation is not prose.
    ['        let s = "\\(on ? "Stimulation on" : "off")"', true],
    ['        let s = "\\(on ? "ON" : "OFF") \\(unit)"', false],
    ['            Text("\\(value, specifier: "%.1f") Hz")', false],
    // Multi-line and raw literals are literals too.
    ['        let s = """\n            Fix the following errors\n            """', true],
    ['        let s = #"Say "hello" to \\#(name)"#', true],
    ['        let s = #"\\d+"#', false],
    // Quotes inside a raw literal do not close it. Paired as a plain literal,
    // this reads as "x " and " y", and the copy between them is missed.
    ['        let s = #"x "Copy here" y"#', true],
    // A `+` continuation is copy when what it continues is copy.
    ['        static let intro = "You can still use NeurOne, but"\n            + " a few features rely on health data."', true],
    // A persisted raw value rendered verbatim is English on every locale.
    ['                Text(freq.rawValue).tag(freq)', true],
    ['        Text(String(format: String(localized: "TIER_FORMAT"),\n                    tier.rawValue, tier.monthlyPrice))', true],
    ['                Text(freq.displayName).tag(freq)', false],
    // SF Symbol names, by argument and by the declaration they are returned from.
    ['            Image(systemName: on ? "wifi" : "wifi.slash")', false],
    ['            Label("UI_DELETE", systemImage: "trash")', false],
    ['    var systemImage: String {\n        switch self {\n        case .pbmIntranasal: return "nose"\n        }\n    }', false],
    // Identifiers by position.
    ['    case weekly = "Weekly"', false],
    ['        if host == "localhost" { return true }', false],
    ['        if let alert = message["alert"] as? String {}', false],
    ['        return NPProtocolEntry.syntheticID("zone:\\(z.name)")', false],
    ['    var target: NPPBMTarget = .named(["All"])', false],
    ['        editingLimits = NPLimitsSet(name: "Global", level: .global)', false],
    ['        let t = try c.decodeIfPresent(String.self, forKey: .timingType) ?? "duration"', false],
    // The same text in an identifier position elsewhere in the file makes a bare value an identifier...
    ['        get: { params.noiseType?.rawValue ?? "none" }\n        Text("UI_NONE").tag("none")', false],
    // ...and without one, a bare word renders, so it is copy.
    ['        get: { params.noiseType?.rawValue ?? "none" }', true],
    // Diagnostics that never render.
    ['        Self.logger.error("EDF download failed: \\(error)")', false],
    ['            throw DecodingError.dataCorrupted(.init(codingPath: p,\n                debugDescription: "Socket mask must be hex "\n                    + "(\\(n) bytes); got \\(hex.count)."))', false],
    ['#Preview("Allowed") {\n    ConditionChipsView(conditions: ["Major Depressive Disorder", "Insomnia"])\n}', false],
    // Comments are not code, and Swift block comments nest.
    ['        /* outer /* inner */ return "Still a comment" */', false],
    ['        let url = "https://neurone.life" // Visit the site', false],
    ['        let s = "a // b is not a comment"', true],
  ];
  for (const [src, shouldFlag] of swiftCases) {
    const flagged = scanSource("x.swift", src).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: ${JSON.stringify(src)} -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  const kotlinCases: Array<[string, boolean]> = [
    ['            Text("Save Changes")', true],
    ['            Text(stringResource(R.string.web_save_changes))', false],
    ['            OutlinedButton(onClick = {}) { Text("Add Helmet") }', true],
    // Kotlin's bare $identifier form: the only prose here is the variable name.
    ['            Text("+ $protocolName")', false],
    ['            Text("${count}%")', false],
    // The regression the render-site scan missed: copy returned from a `when`
    // and rendered later through a variable.
    ['    OtaPhase.FAILED -> "Update failed"', true],
    ['private fun label(): String = "Insert the zone modules"', true],
    ['    OtaPhase.FAILED -> R.string.ota_phase_failed', false],
    ['.ifEmpty { "none" }', true],                                   // a bare word renders
    ['    if (empty) "No device connected." else "Requires: " + names', true],
    ['    Log.d(TAG, "Return the hub to the case")', true],           // a code word inside prose is still prose
    // Literals nested in a template are found; the template text is not prose.
    ['    Text("${if (on) "Stimulation on" else "off"}")', true],
    ['    Text("${if (on) "ON" else "OFF"}")', false],
    ['    val q = \'"\'; val t = "x"', false],                        // char literal does not open a string
    // Identifiers, keys and units are not copy.
    ['const val AGE_CONFIRMED = "np.onboarding.age-confirmed"', false],
    ['    "adherence_monitoring" -> stringResource(R.string.x)', false],
    ['    @Suppress("UNUSED_EXPRESSION") session', false],
    ['    rmssd?.let { "$it ms" } ?: "—"', false],
    // A raw string in covered Kotlin is .npps source (§17.3).
    ['const val T = """protocol "New Protocol" {\n    author: "You"\n}"""', false],
  ];
  for (const [src, shouldFlag] of kotlinCases) {
    const flagged = scanSource("x.kt", src).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: ${JSON.stringify(src)} -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  // checkInterpolationSyntax reads canonical values rather than source lines, so
  // it needs its own fixture. Without these the `@` rule could be inverted and
  // every case above would still pass.
  const canonicalCases: Array<[string, boolean]> = [
    // [canonical value, should it be flagged]
    ["Coherence {0}", false],
    ["Coherence %@", true],                    // OI-I18N-01: the un-positional spelling
    ["%1$@, %2$@ module connected", true],     // and the positional one — same crash
    ["Socket {0} — {1}", false],
    ["Electrode %d", true],                    // OI-I18N-02: valid on both platforms, but not reorderable
    ["%1$d of %2$d sockets populated", true],  // positional printf is still printf
    ["Coherence %.1f", true],                  // precision is formatted at the call site, not here
    ["%d:%02d into session", true],            // flags and width
    ["{0}% exceeds limit", false],             // literal percent followed by a space
    ["±{0} %MT", false],                       // unit symbol, not a conversion
    ["Duty cycle must be ≤ {0}%", false],      // literal percent, escaped by the generator
    ["Order {0}", false],
    ["delete \\(name)", true],                 // pre-existing rule: Swift interpolation
    ["${name} is not defined", true],          // pre-existing rule: template interpolation
    ["A zone named “{0}” already exists.", false],
  ];
  for (const [value, shouldFlag] of canonicalCases) {
    const flagged = checkInterpolationSyntax({ SELF_TEST_KEY: value }).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: ${JSON.stringify(value)} -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  // checkLedger: every state the ledger distinguishes, driven directly. Without
  // these, a checkLedger that returned [] would pass every run on today's tree,
  // where nothing is translated yet.
  const en = { K: "Socket {0}" };
  const entry = (source: string, value: string) =>
    ({ source: hashText(source), value: hashText(value), verifiedBy: "t", verifiedOn: "2026-01-01" });
  const ledgerCases: Array<[string, Record<string, string>, Record<string, ReturnType<typeof entry>>, boolean]> = [
    ["untranslated, still English", { K: "Socket {0}" }, {}, false],
    ["unverified translation", { K: "Prise {0}" }, {}, true],
    ["verified translation", { K: "Prise {0}" }, { K: entry("Socket {0}", "Prise {0}") }, false],
    ["verified, identical to English", { K: "Socket {0}" }, { K: entry("Socket {0}", "Socket {0}") }, false],
    ["stale: English moved on", { K: "Prise {0}" }, { K: entry("Old socket {0}", "Prise {0}") }, false],
    ["tampered: edited after verification", { K: "Prise n° {0}" }, { K: entry("Socket {0}", "Prise {0}") }, true],
    ["verified but dropped a placeholder", { K: "Prise" }, { K: entry("Socket {0}", "Prise") }, true],
    ["entry for a deleted key", { K: "Socket {0}" }, { GONE: entry("x", "y") }, true],
  ];
  for (const [name, fr, entries, shouldFlag] of ledgerCases) {
    const flagged = checkLedger(en, { fr }, { fr: entries }).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: ledger case "${name}" -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  // Parity with plural categories (OI-I18N-03), driven directly with a fixture.
  const pluralEn = { N_ONE: "{0} file", N_OTHER: "{0} files", PLAIN: "Save" };
  const parityCases: Array<[string, string, Record<string, string>, boolean]> = [
    ["ru carries en's key set", "ru", { ...pluralEn }, false],
    ["ru adds its own FEW and MANY", "ru", { ...pluralEn, N_FEW: "{0} файла", N_MANY: "{0} файлов" }, false],
    ["ru adds TWO, which Russian does not have", "ru", { ...pluralEn, N_TWO: "{0}" }, true],
    ["ar adds ZERO and TWO", "ar", { ...pluralEn, N_ZERO: "{0}", N_TWO: "{0}" }, false],
    ["fr adds FEW, which French does not have", "fr", { ...pluralEn, N_FEW: "{0}" }, true],
    ["a category on a family en.json lacks", "ru", { ...pluralEn, M_FEW: "{0}" }, true],
    ["a plain extra key", "ru", { ...pluralEn, EXTRA: "x" }, true],
    ["a missing en key", "ru", { N_ONE: "{0}", N_OTHER: "{0}" }, true],
  ];
  for (const [name, loc, values, shouldFlag] of parityCases) {
    const flagged = localeParityErrors(pluralEn, loc, values).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: parity case "${name}" -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  // An extra category is translated FROM _OTHER, and exists only verified.
  const ruExtra = { ...pluralEn, N_FEW: "{0} файла" };
  const pluralLedgerCases: Array<[string, Record<string, ReturnType<typeof entry>>, boolean]> = [
    ["extra category with no ledger entry", {}, true],
    ["extra category verified against _OTHER", { N_FEW: entry("{0} files", "{0} файла") }, false],
    ["extra category verified against _ONE (wrong source) reads stale, not failed", { N_FEW: entry("{0} file", "{0} файла") }, false],
  ];
  for (const [name, entries, shouldFlag] of pluralLedgerCases) {
    const flagged = checkLedger(pluralEn, { ru: ruExtra }, { ru: entries }).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: plural ledger case "${name}" -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  const placeholderCases: Array<[string, string, string, string, boolean]> = [
    // [locale, key, translation, name, should it be flagged]
    ["ar", "N_TWO", "ملفان", "Arabic dual drops the count", false],
    ["ar", "N_ZERO", "لا ملفات", "Arabic zero drops the count", false],
    ["ru", "N_ONE", "файл", "Russian one drops the count — 21 would read as 1", true],
    ["fr", "N_MANY", "de fichiers", "French many spans 1e6, 2e6 …", true],
    ["ru", "PLAIN", "", "not a plural member", true],
    ["ru", "N_FEW", "{0} {1} файла", "an invented placeholder", true],
  ];
  const phEn = { ...pluralEn, PLAIN: "Save {0}" };
  for (const [loc, key, tr, name, shouldFlag] of placeholderCases) {
    const flagged = placeholderMismatch(phEn, loc, key, phEn[key as keyof typeof phEn] ?? phEn.N_OTHER, tr) !== null;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED: placeholder case "${name}" -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  const unusedCases: Array<[string, string, boolean]> = [
    ["zh-Hans", "N_ONE", true],   // Chinese has only `other`
    ["ru", "N_ONE", false],
    ["zh-Hans", "N_OTHER", false],
    ["zh-Hans", "PLAIN", false],
  ];
  for (const [loc, key, want] of unusedCases) {
    if (isUnusedPluralMember(pluralEn, loc, key) !== want) {
      console.error(`self-test FAILED: isUnusedPluralMember(${loc}, ${key}) !== ${want}`);
      bad++;
    }
  }
  {
    // The goldens must differ from Intl when one cell is wrong, and the generated text must carry the
    // categories the CLDR gives (Russian few, Arabic two), so the comparison can fail and is not vacuous.
    const good = pluralGoldensSource(["ru", "ar"]);
    const bad1 = good.replace('2 to "few"', '2 to "other"');
    if (bad1 === good || !good.includes('2 to "few"') || !good.includes('2 to "two"')) {
      console.error("self-test FAILED: plural goldens are vacuous or cannot be perturbed");
      bad++;
    }
  }
  // The tutorial's JavaScript (rule 6): copy is flagged; markup, keys, identifiers, selectors, class lists, compared
  // values, regex literals and comments are not.
  const jsCases: Array<[string, boolean]> = [
    ['  var b = el("button", null, "Check answer");', true],
    ['  var b = el("button", null, esc(t("CHECK_ANSWER")));', false],
    ['  verdict.textContent = "Correct";', true],                           // one capitalised word is a label
    ['  li.appendChild(el("span", { "class": "txt" }, fmt(t(o))));', false], // class value and key lookup
    ['  var h = "<span class=\\"qtype\\">" + n + "</span>";', false],        // markup only
    ['  var h = "<p>Click a box to see what it does.</p>";', true],         // copy inside markup
    ['  if (ev.key === "Enter" || ev.key === " ") go();', false],            // compared, never rendered
    ['  document.querySelector(".top .meter > span");', false],              // a selector
    ['  var NS = "http://www.w3.org/2000/svg";', false],                     // an identifier, not a comment
    ['  s = String(s).replace(/"/g, "&quot;"); var x = "Not quite";', true], // the quote in the regex opens no string
    ['  // el("p", null, "A comment mentioning copy")', false],
    ['  /* "Block comment copy" */ var k = "neurone-tutorial-v1";', false],
    ['  "use strict";', false],
    ['  var cite = ["firmware/safety_mcu/src/np_safety_main.c"];', false],
  ];
  for (const [src, shouldFlag] of jsCases) {
    const flagged = scanSource("tutorial/x.js", src).length > 0;
    if (flagged !== shouldFlag) {
      console.error(`self-test FAILED (tutorial js): ${JSON.stringify(src)} -> flagged=${flagged}, expected ${shouldFlag}`);
      bad++;
    }
  }
  if (bad > 0) { console.error(`\n${bad} self-test case(s) failed.`); process.exit(1); }
  console.log(
    `check-locale-strings self-test: ` +
      `${cases.length + swiftCases.length + kotlinCases.length + canonicalCases.length + ledgerCases.length +
        parityCases.length + pluralLedgerCases.length + placeholderCases.length + unusedCases.length + 1} cases, all correct.`,
  );
}

// ─── Kotlin plural-rule goldens (OI-UI-KMP-08) ────────────────────────────────
//
// The shared UI (`pluralCategory`, app/NeurOneUI/shared/.../i18n/PluralRules.kt) chooses a plural
// resource by hand-written CLDR rules, because Compose Multiplatform 1.7 has no plural
// resources. The rules are checked in two halves that meet at one committed file: the
// Kotlin test asserts the Kotlin function against it, and this gate asserts it against the
// runtime's Intl.PluralRules, which is where web's `tPlural` and this gate's category lists
// already come from. A rule that drifts from CLDR breaks one half or the other.

export const PLURAL_GOLDENS_PATH = "app/NeurOneUI/shared/src/desktopTest/kotlin/life/neurone/shared/PluralGoldens.kt";
const PLURAL_GOLDEN_COUNTS = [
  ...Array.from({ length: 31 }, (_, i) => i), 99, 100, 101, 102, 103, 104, 105, 111, 112, 113, 114, 121, 122, 1000, 1001, 1_000_000, 1_000_001, 2_000_000, 5_000_000,
];

/** The golden file's text for these locale tags, from `Intl.PluralRules`. */
export function pluralGoldensSource(tags: string[]): string {
  const rows = [...tags].sort().map((tag) => {
    const rules = new Intl.PluralRules(tag);
    const cells = PLURAL_GOLDEN_COUNTS.map((n) => `${n} to "${rules.select(n)}"`).join(", ");
    return `    "${tag}" to listOf(${cells}),`;
  });
  return [
    "package life.neurone.shared",
    "",
    "// GENERATED by `bun scripts/check-locale-strings.ts --write-plural-goldens` from Intl.PluralRules; do not edit.",
    "// check-locale-strings.ts fails when this file differs from what the runtime's CLDR data gives (OI-UI-KMP-08).",
    "internal val pluralGoldens: Map<String, List<Pair<Int, String>>> = mapOf(",
    ...rows,
    ")",
    "",
  ].join("\n");
}

function localeTags(): string[] {
  return readdirSync(LOCALES_DIR).filter((x) => x.endsWith(".json") && !x.startsWith("_")).map((x) => x.slice(0, -5));
}

// ─── Main ─────────────────────────────────────────────────────────────────────

function main(): void {
  if (process.argv.includes("--self-test")) { selfTest(); return; }
  if (process.argv.includes("--write-plural-goldens")) {
    writeFileSync(PLURAL_GOLDENS_PATH, pluralGoldensSource(localeTags()));
    console.log(`wrote ${PLURAL_GOLDENS_PATH}`);
    return;
  }

  const canonical = loadCanonical();
  const keys = new Set(Object.keys(canonical));
  const files = tracked();

  const fw = checkFirmware(files, keys);
  const embedded = checkEmbedded(files);
  const usage = checkKeyUsage(files, keys);
  const parity = checkLocaleParity(canonical);
  const interp = checkInterpolationSyntax(canonical);
  const locales: Record<string, Record<string, string>> = {};
  for (const loc of targetLocales(LOCALES_DIR)) {
    locales[loc] = JSON.parse(readFileSync(join(LOCALES_DIR, `${loc}.json`), "utf-8"));
  }
  const ledger = checkLedger(canonical, locales, loadLedger(LOCALES_DIR));
  const tutorial = checkTutorial(files);

  let failed = 0;

  if (interp.length) {
    console.error("\nRAW INTERPOLATION in a canonical value (CLAUDE.md §17):");
    for (const e of interp) console.error(`  ${e}`);
    failed += interp.length;
  }

  if (fw.length) {
    console.error("\nFIRMWARE must not reference locale data (CLAUDE.md §17):");
    for (const e of fw) console.error(`  ${e}`);
    failed += fw.length;
  }
  if (embedded.length) {
    console.error("\nEMBEDDED user-facing strings — move each to a locale key (CLAUDE.md §17):");
    for (const v of embedded) {
      console.error(`  ${v.file}:${v.line}  ${v.why}  ${JSON.stringify(v.text)}`);
    }
    failed += embedded.length;
  }
  if (usage.length) {
    console.error("\nLOCALE KEY USAGE:");
    for (const e of usage) console.error(`  ${e}`);
    failed += usage.length;
  }
  if (parity.length) {
    console.error("\nLOCALE PARITY:");
    for (const e of parity.slice(0, 40)) console.error(`  ${e}`);
    if (parity.length > 40) console.error(`  ... and ${parity.length - 40} more`);
    failed += parity.length;
  }

  if (ledger.length) {
    console.error("\nTRANSLATION LEDGER (#191 — see scripts/translations.ts):");
    for (const e of ledger.slice(0, 40)) console.error(`  ${e}`);
    if (ledger.length > 40) console.error(`  ... and ${ledger.length - 40} more`);
    failed += ledger.length;
  }

  if (tutorial.length) {
    console.error("\nTUTORIAL STRINGS (tutorial/locales/, rule 6):");
    for (const e of tutorial.slice(0, 40)) console.error(`  ${e}`);
    if (tutorial.length > 40) console.error(`  ... and ${tutorial.length - 40} more`);
    failed += tutorial.length;
  }

  const goldensNow = existsSync(PLURAL_GOLDENS_PATH) ? readFileSync(PLURAL_GOLDENS_PATH, "utf8") : "";
  if (goldensNow !== pluralGoldensSource(localeTags())) {
    console.error(
      `${PLURAL_GOLDENS_PATH}: differs from the CLDR categories the runtime gives for the eleven locales. ` +
        `Run \`bun scripts/check-locale-strings.ts --write-plural-goldens\`, and if the Kotlin test then fails, ` +
        `fix pluralCategory in PluralRules.kt (OI-UI-KMP-08).`,
    );
    failed++;
  }

  if (failed > 0) {
    console.error(`\n${failed} violation(s). See scripts/check-locale-strings.ts for the rule.`);
    process.exit(1);
  }

  const covered = files.filter(isCovered).length;
  const fwFiles = files.filter((f) => f.startsWith("firmware/") && !f.includes("/vendor/")).length;
  // The population line check-gate-coverage.ts reads back. CI-Scans is prose and
  // can say anything; this is the number the run actually computed, and a gate
  // reporting `scanned: 0` while exiting 0 is the shape that check exists for.
  console.log(
    `scanned: ${covered} covered source file(s), ${fwFiles} firmware file(s), ` +
      `${keys.size} canonical key(s) across ${readdirSync(LOCALES_DIR).filter((x) => x.endsWith(".json") && !x.startsWith("_")).length} locales`,
  );
  const tutorialKeys = existsSync(join(TUTORIAL_LOCALES_DIR, "en.json"))
    ? Object.keys(JSON.parse(readFileSync(join(TUTORIAL_LOCALES_DIR, "en.json"), "utf-8"))).length : 0;
  console.log(`tutorial: ${tutorialKeys} key(s) in tutorial/locales/, held to the same rule (rule 6)`);
  console.log(
    `check-locale-strings: every key is referenced and present in every locale; ` +
      `covered source carries no embedded user-facing text; firmware names no key.`,
  );
  console.log("not yet covered (migration backlog, see PENDING_PATHS):");
  for (const [p, why] of PENDING_PATHS) console.log(`  ${p} — ${why}`);
}

// Imported by scripts/translations.ts for the ledger; run only when invoked.
if (import.meta.main) main();
