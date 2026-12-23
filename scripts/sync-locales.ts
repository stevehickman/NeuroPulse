#!/usr/bin/env bun
/**
 * sync-locales.ts — Canonical JSON → platform-native locale file generator.
 *
 * Source of truth: locales/*.json (flat key-value per BCP 47 locale) — the ONLY
 * copy of any user-facing string that is committed to the repository.
 * Build outputs (all are generated at build time and git-ignored):
 *   - Web:     common/generated/locales/*.json (copy; the web app and the simulator bundle both import it)
 *   - Android: <buildDir>/generated/res/locales/values-<qualifier>/strings.xml
 *   - Tutorial: tutorial/generated/locales.js, from the tutorial's OWN locale files, with --tutorial only
 *     (see TUTORIAL_LOCALES_DIR)
 *
 * Pass --verify-untracked to assert that no output is committed (CI).
 *
 * ── Why the outputs are not committed ───────────────────────────────────────
 *
 * A generated file under version control is a second source of truth whether or
 * not anyone means it to be, and this tree has already paid for that: 26 keys
 * once existed only in the committed String Catalog, 18 of them referenced by
 * the source of the retired SwiftUI app, and the NP-HFE-002 rewording of two setup strings was applied to
 * the catalogue alone — regenerating would have reverted live copy to
 * describing retired hardware. A `--check` job caught staleness after the fact;
 * it could not stop the edit from being made in the wrong file, because the
 * wrong file was sitting right there in the working tree, tracked and editable.
 *
 * So the outputs left the repository. Each app build regenerates its own from
 * canonical (Vite plugin, Gradle task, Xcode run-script phase), which makes the
 * hand-edit unrepresentable rather than merely detectable: there is nothing to
 * hand-edit that survives the next build, and nothing to review that is not
 * canonical. What CI now guards is the invariant itself — that no output path
 * is tracked — which is what --verify-untracked does.
 *
 * ── Translation state is DERIVED, not stored ────────────────────────────────
 *
 * A String Catalog records a `state` per string per locale. Canonical
 * locales/*.json is a flat key->string map with nowhere to put that, so an
 * earlier version of this generator emitted a constant ("new" for en,
 * "needs_review" otherwise) and regeneration overwrote whatever Xcode had
 * written — every en entry flipped translated -> new on every run.
 *
 * The fix is not to give canonical somewhere to store state, nor to merge state
 * back out of the generated catalogue. Both make the .xcstrings a second source
 * of truth for something, which is precisely how this file drifted: the
 * NP-HFE-002 rewording of SETUP_INSTR_ZONE_MODULES / SETUP_ERROR_ZONE_MISSING
 * was done in the generated catalogue and never back-ported, so regenerating
 * would have reverted two live strings to describing retired hardware.
 *
 * Instead the state is a pure function of the canonical content:
 *
 *   - source language (en), value present      -> "translated"
 *   - other locale, value differs from en      -> "translated"
 *   - other locale, value identical to en      -> "needs_review"
 *
 * A non-source locale still carrying the English source text has, by
 * definition, not been translated yet; one carrying something else has. This
 * keeps canonical the single source of truth, keeps the generator
 * deterministic and idempotent (so --check is a plain equality test), and lets
 * a locale flip to "translated" the moment real translations land in its JSON
 * file — no second store to keep in sync.
 *
 * Known limitation: a translation that is legitimately identical to the English
 * source stays at "needs_review". This mostly affects en-GB (where many strings
 * are correctly identical) and short proper nouns such as "EEG". The state
 * field is advisory metadata for translators and drives no runtime behaviour,
 * so the failure mode is a benign prompt to re-check, never a wrong string.
 *
 * Future extension point: generateAndroidXml(locales, outputDir)
 */

import { readFileSync, writeFileSync, readdirSync, mkdirSync, existsSync } from "fs";
import { execFileSync } from "child_process";
import { join, basename, dirname, resolve } from "path";

/** Refuses any argument this script does not take (exit 2): an ignored flag is a silent wrong run (`--chek` would
 *  regenerate the outputs where a check was meant). A `valued` flag takes the next argument as its value; a `prefixed` one is `--name=<dir>`. */
function refuseUnknownArgs(flags: readonly string[], valued: readonly string[] = [], prefixed: readonly string[] = []): void {
  const args = process.argv.slice(2);
  for (let i = 0; i < args.length; i++) {
    const a = args[i]!;
    if (valued.includes(a)) { i++; continue; }
    if (flags.includes(a) || prefixed.some((p) => a.startsWith(p))) continue;
    const takes = [...flags, ...valued.map((v) => `${v} <value>`), ...prefixed.map((p) => `${p}<dir>`)];
    console.error(`unknown argument ${a}; this script takes ${takes.length ? takes.join(", ") : "no arguments"}`);
    process.exit(2);
  }
}
refuseUnknownArgs(["--tutorial", "--verify-untracked"], [], ["--android-res=", "--compose-res="]);

const ROOT = join(import.meta.dir, "..");
const LOCALES_DIR = join(ROOT, "locales");

/**
 * The codebase tutorial keeps its strings in tutorial/locales/<bcp47>.json, one file per app locale, and NOT in
 * locales/*.json. It follows the same rule (code carries keys, text lives in a locale file), but its text is a
 * learning aid that changes as the architecture does: it is not a controlled document, it needs no legal or
 * regulatory review, and it never ships in an app, so it stays out of the apps' files, their translation ledger
 * and their bundles. A browser cannot fetch() JSON from file://, so the page reads one generated classic script.
 *
 * It is written only by `bun scripts/sync-locales.ts --tutorial`, and that run writes nothing else. The app builds
 * (Vite, Gradle) run this script without the flag, so they never read tutorial/ and a tutorial edit never touches
 * an app build or its CI relevance list.
 */
const TUTORIAL_LOCALES_DIR = join(ROOT, "tutorial", "locales");
const TUTORIAL_OUT = join(ROOT, "tutorial", "generated", "locales.js");

/**
 * The web copies go to a directory that is entirely generated — not alongside
 * the hand-written supportedLocales.ts in src/locales/. Vite and tsc both
 * resolve these as ordinary module imports, so they have to sit inside the
 * project root; putting them in their own `generated/` tree lets .gitignore
 * name one directory instead of a glob inside a source folder, and makes the
 * import site say where the file came from.
 */
const WEB_LOCALES_OUT = join(ROOT, "common", "generated", "locales");

/**
 * Android needs no source-tree output at all: a generated res directory is a
 * first-class Gradle concept, so the strings land under the module build
 * directory and are added as a res srcDir. --android-res=<dir> lets Gradle pass
 * its own layout.buildDirectory rather than trusting this default to match.
 */
const ANDROID_RES_DEFAULT = join(
  ROOT, "app", "android", "app", "build", "generated", "res", "locales",
);

/** The directory of a `--name=<dir>` flag, or null when it is absent. An empty value is a usage error (exit 2): it would
 *  resolve to the working directory and write the resources there. */
function dirFlag(name: string): string | null {
  const flag = process.argv.find((a) => a.startsWith(`${name}=`));
  if (flag === undefined) return null;
  const dir = flag.slice(name.length + 1);
  if (dir === "" || dir.startsWith("-")) { console.error(`${name}= needs a directory, got "${dir}"`); process.exit(2); }
  return resolve(dir);
}

function androidResOut(): string {
  return dirFlag("--android-res") ?? ANDROID_RES_DEFAULT;
}

/**
 * Compose Multiplatform resources (app/NeurOneUI/shared) read the same strings.xml, from a directory the
 * Gradle build passes with --compose-res=<dir>. Omitted, nothing is written for them.
 */
function composeResOut(): string | null {
  return dirFlag("--compose-res");
}

const SOURCE_LANGUAGE = "en";

const REQUIRED_LOCALES = [
  "en", "en-GB", "es-419", "ca", "zh-Hans", "ar", "fr", "hi", "bn", "id", "ru",
];

interface LocaleData {
  [key: string]: string;
}

/**
 * The sort is load-bearing, not cosmetic. Map iteration order is insertion
 * order, and the generators write each entry's `localizations` in that
 * order — so an unsorted readdirSync leaks the filesystem's directory order
 * into the generated JSON. That makes the output differ between machines
 * (APFS yielded "bn, ru, en, ..."; the Linux CI runner yields another order)
 * for byte-identical inputs, which a --check that compares bytes would flag as
 * stale forever on one platform or the other. Sorting makes the generator a
 * pure function of the locale file names and contents.
 */
function loadLocales(): Map<string, LocaleData> {
  // Sorted on the locale code, not the file name: "en-GB.json" sorts before
  // "en.json" ('-' < '.'), which would emit en-GB ahead of en for no reason.
  const codes = readdirSync(LOCALES_DIR)
    .filter((f) => f.endsWith(".json") && !f.startsWith("_"))
    .map((f) => basename(f, ".json"))
    .sort();

  const locales = new Map<string, LocaleData>();
  for (const locale of codes) {
    const data: LocaleData = JSON.parse(
      readFileSync(join(LOCALES_DIR, `${locale}.json`), "utf-8"),
    );
    locales.set(locale, data);
  }
  return locales;
}

/**
 * The tutorial's locales, if the tree has them: the same locale codes as the apps, each carrying exactly the keys of
 * the tutorial's en.json (check-locale-strings.ts holds the same rule; failing here keeps a broken page from building).
 */
function tutorialOutputs(appLocales: Map<string, LocaleData>): Array<[string, string]> {
  if (!existsSync(TUTORIAL_LOCALES_DIR)) return [];
  const codes = readdirSync(TUTORIAL_LOCALES_DIR).filter((f) => f.endsWith(".json")).map((f) => basename(f, ".json")).sort();
  const want = [...appLocales.keys()].sort();
  if (codes.join() !== want.join()) {
    console.error(`tutorial/locales must hold the app locales exactly (${want.join(", ")}); it holds ${codes.join(", ")}`);
    process.exit(1);
  }
  const all: Record<string, LocaleData> = {};
  for (const code of codes) all[code] = JSON.parse(readFileSync(join(TUTORIAL_LOCALES_DIR, `${code}.json`), "utf-8"));
  const keys = Object.keys(all[SOURCE_LANGUAGE]!).sort().join("\n");
  for (const code of codes) {
    if (Object.keys(all[code]!).sort().join("\n") !== keys) {
      console.error(`tutorial/locales/${code}.json does not carry exactly the keys of tutorial/locales/en.json`);
      process.exit(1);
    }
  }
  return [[TUTORIAL_OUT,
    "/* Generated by scripts/sync-locales.ts from tutorial/locales/*.json. Do not edit; edit those files and rerun it. */\n" +
    `window.TUTORIAL_LOCALES = ${JSON.stringify(all)};\n`]];
}

function validateLocales(locales: Map<string, LocaleData>): void {
  const missing = REQUIRED_LOCALES.filter((l) => !locales.has(l));
  if (missing.length > 0) {
    console.error(`Missing required locale files: ${missing.join(", ")}`);
    process.exit(1);
  }

  // A key ending _ONE/_OTHER/... is read as a plural MEMBER by all three
  // generators, so a name that merely looks like one silently becomes a
  // one-item <plurals>/variation that no caller can resolve. Caught in review
  // as VALIDATE_LIMIT_AT_LEAST_ONE — a limit label reading "at least one",
  // not a plural — after it had already shipped into the String Catalog.
  const pluralFamilies = new Map<string, string[]>();
  for (const k of Object.keys(locales.get("en")!)) {
    if (!isPluralSuffix(k)) continue;
    const base = k.replace(/_(?:ZERO|ONE|TWO|FEW|MANY|OTHER)$/, "");
    pluralFamilies.set(base, [...(pluralFamilies.get(base) ?? []), k]);
  }
  let malformed = 0;
  for (const [base, members] of pluralFamilies) {
    if (members.length >= 2) continue;
    console.error(
      `${members[0]}: reads as a plural member of "${base}", but no sibling ` +
        `category exists. Rename it (a trailing _ONE is reserved for plurals) ` +
        `or add the missing _OTHER.`,
    );
    malformed++;
  }
  if (malformed > 0) process.exit(1);

  const enKeys = Object.keys(locales.get("en")!);
  for (const [locale, data] of locales) {
    if (locale === "en") continue;
    const localeKeys = Object.keys(data);
    const missingKeys = enKeys.filter((k) => !localeKeys.includes(k));
    if (missingKeys.length > 0) {
      console.warn(`${locale}: ${missingKeys.length} keys missing from en.json`);
    }
  }
}

function isPluralSuffix(key: string): boolean {
  return /_(?:ZERO|ONE|TWO|FEW|MANY|OTHER)$/.test(key);
}

const escapePercent = (value: string): string => value.replace(/%/g, "%%");
const hasPlaceholder = (value: string): boolean => /\{\d+\}/.test(value);

// --- Web locale copy ---

function webOutputs(locales: Map<string, LocaleData>): Array<[string, string]> {
  return [...locales].map(([locale, data]): [string, string] => [
    join(WEB_LOCALES_OUT, `${locale}.json`),
    JSON.stringify(data, null, 2) + "\n",
  ]);
}

// --- Android string resources ---

/**
 * Android resource name for a canonical key.
 *
 * Lowercasing is injective here because every canonical key matches
 * /^[A-Z][A-Z0-9_]*$/ — two keys cannot differ only by case — and the result
 * matches Android's required /^[a-zA-Z][a-zA-Z0-9_]*$/ for a resource name.
 * So `WEB_SAVE_CHANGES` is always and only `R.string.web_save_changes`, with no
 * mapping table to keep in sync.
 */
function androidName(key: string): string {
  return key.toLowerCase();
}

/**
 * Resource directory qualifier per locale.
 *
 * A single-subtag locale takes the conventional short form (`values-fr`) that
 * translators and Android tooling expect. Anything carrying a region or script
 * takes the BCP 47 form (`values-b+es+419`, `values-b+zh+Hans`), which is the
 * only spelling that expresses them unambiguously — `values-es-r419` is not a
 * legal region and `zh-Hans` has no `-r` spelling at all. minSdk is 29, well
 * past the API 24 that introduced `b+`.
 */
function androidValuesDir(locale: string): string {
  if (locale === SOURCE_LANGUAGE) return "values";
  const parts = locale.split("-");
  return parts.length === 1 ? `values-${locale}` : `values-b+${parts.join("+")}`;
}

/**
 * Escape a string for a Compose Multiplatform `<string>` body. Its resource compiler decodes `\n` and the XML
 * entities and nothing else: a backslash-escaped apostrophe or quote reaches the screen as `\'` (seen in the web
 * build: "hub\'s"). So only the entities and the newline are written, and quotes and apostrophes go through raw,
 * which XML text permits.
 */
function composeEscape(value: string): string {
  return value
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/\n/g, "\\n");
}

/**
 * Resource directory qualifier per locale for Compose Multiplatform, which understands a language and a
 * two-letter region (`values-fr`, `values-en-rGB`) and neither a script nor a numeric region, so `b+` forms
 * do not parse. `zh-Hans` becomes `values-zh` and `es-419` becomes `values-es`: the nearest language, which
 * is also where the platform falls back for any region without its own directory. Two locales reducing to
 * one directory would silently drop one of them, so that throws.
 */
function composeValuesDir(locale: string): string {
  if (locale === SOURCE_LANGUAGE) return "values";
  const [language, ...rest] = locale.split("-");
  const region = rest.find((part) => /^[A-Z]{2}$/.test(part));
  return region ? `values-${language}-r${region}` : `values-${language}`;
}

/**
 * Escape a string for an Android <string> body.
 *
 * Android's rules are not XML's. Beyond the XML entities, an apostrophe or a
 * double quote in an unquoted resource is a parse error, and a leading @ or ?
 * would be read as a resource reference — all four are backslash-escaped. This
 * matters more here than it looks: canonical is full of copy like "your card is
 * not charged" and "Alzheimer's / Dementia".
 */
function androidEscape(value: string): string {
  let out = value
    .replace(/\\/g, "\\\\")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/'/g, "\\'")
    .replace(/"/g, '\\"')
    .replace(/\n/g, "\\n");
  if (/^[@?]/.test(out)) out = "\\" + out;
  return out;
}

/** `{0}` → `%1$s`. Positional, so a translation may reorder its arguments. */
function canonicalToAndroid(
  value: string,
  escape: (v: string) => string = androidEscape,
  // Android's format treats `%` as an escape and wants `%%`; Compose Multiplatform's does not, so a literal percent is
  // written as is there, or "50%" would read "50%%".
  percent: (v: string) => string = escapePercent,
): string {
  const out = escape(value);
  if (!hasPlaceholder(value)) return out;
  return percent(out).replace(/\{(\d+)\}/g, (_m, n) => `%${Number(n) + 1}$s`);
}

/** Plural items count, so the first argument is `%d` rather than `%1$s`. */
function canonicalToAndroidPlural(value: string): string {
  const out = androidEscape(value);
  if (!hasPlaceholder(value)) return out;
  return escapePercent(out)
    .replace(/\{0\}/, "%d")
    .replace(/\{(\d+)\}/g, (_m, n) => `%${Number(n) + 1}$s`);
}

/**
 * One strings.xml per locale. Plural key families collapse into <plurals>,
 * which is what makes Android pick the right form — a flat string per suffix
 * would leave the choosing to the caller, which is the bug _ZERO/_OTHER exists
 * to avoid.
 */
function generateAndroidXml(
  locales: Map<string, LocaleData>,
  resOut: string,
  valuesDir: (locale: string) => string = androidValuesDir,
  /**
   * Compose Multiplatform 1.7 has no plural resources, so its output writes each plural family as flat
   * `<name>_one`, `<name>_other` strings (the canonical keys, lowercased) and the app picks (`pluralString`).
   */
  flatPlurals = false,
  escape: (v: string) => string = androidEscape,
  percent: (v: string) => string = escapePercent,
): Array<[string, string]> {
  const en = locales.get(SOURCE_LANGUAGE)!;
  const outputs: Array<[string, string]> = [];

  for (const [locale, data] of locales) {
    const lines: string[] = [
      '<?xml version="1.0" encoding="utf-8"?>',
      "<!--",
      "  GENERATED by scripts/sync-locales.ts from locales/*.json — do not edit.",
      "  Add or change a string in locales/<bcp47>.json and re-run the script.",
      "  CLAUDE.md §17 states the rule; scripts/check-locale-strings.ts enforces it.",
      "-->",
      "<resources>",
    ];

    const pluralBases = new Set<string>();
    if (flatPlurals) {
      // Compose generates its `Res.string` accessors from the DEFAULT values only, so a category English lacks
      // (few, many, two, zero) has no accessor unless the default file declares it. The default declares the
      // union of every locale's CLDR categories, each reading as the family's `_OTHER`; a locale declares its own
      // categories, each falling back to ITS `_other` when untranslated (localization.md §17.2). OI-UI-KMP-08.
      const cats = locale === SOURCE_LANGUAGE
        ? new Set([...locales.keys()].flatMap((l) => cldrCategories(l)))
        : new Set(cldrCategories(locale));
      for (const key of Object.keys(en).sort()) {
        if (!key.endsWith("_OTHER")) continue;
        const base = key.slice(0, -"_OTHER".length);
        for (const c of [...cats].sort()) {
          const k = `${base}_${c}`;
          if (en[k] !== undefined) continue; // the loop below writes the keys English carries
          const text = data[k] ?? data[key] ?? en[key];
          lines.push(`    <string name="${androidName(k)}">${canonicalToAndroid(text, escape, percent)}</string>`);
        }
      }
    }
    for (const key of Object.keys(en).sort()) {
      if (isPluralSuffix(key)) {
        if (flatPlurals) {
          if (data[key] !== undefined) lines.push(`    <string name="${androidName(key)}">${canonicalToAndroid(data[key], escape, percent)}</string>`);
          continue;
        }
        pluralBases.add(key.replace(/_(?:ZERO|ONE|TWO|FEW|MANY|OTHER)$/, ""));
        continue;
      }
      if (data[key] === undefined) continue;
      lines.push(`    <string name="${androidName(key)}">${canonicalToAndroid(data[key], escape, percent)}</string>`);
    }

    for (const base of [...pluralBases].sort()) {
      const items: string[] = [];
      for (const suffix of ["zero", "one", "two", "few", "many", "other"]) {
        const k = `${base}_${suffix.toUpperCase()}`;
        if (data[k] === undefined) continue;
        items.push(`        <item quantity="${suffix}">${canonicalToAndroidPlural(data[k])}</item>`);
      }
      if (items.length === 0) continue;
      lines.push(`    <plurals name="${androidName(base)}">`, ...items, "    </plurals>");
    }

    lines.push("</resources>", "");
    outputs.push([join(resOut, valuesDir(locale), "strings.xml"), lines.join("\n")]);
  }
  return outputs;
}

/** A locale's CLDR plural categories, upper-case (`Intl.PluralRules`, as check-locale-strings.ts reads them). */
function cldrCategories(locale: string): string[] {
  return new Intl.PluralRules(locale).resolvedOptions().pluralCategories.map((c) => c.toUpperCase());
}

function generateComposeXml(locales: Map<string, LocaleData>, composeOut: string): Array<[string, string]> {
  const seen = new Map<string, string>();
  for (const locale of locales.keys()) {
    const dir = composeValuesDir(locale);
    const other = seen.get(dir);
    if (other) throw new Error(`Compose resources: ${other} and ${locale} would both be written to ${dir}`);
    seen.set(dir, locale);
  }
  return generateAndroidXml(locales, composeOut, composeValuesDir, true, composeEscape, (v) => v);
}

// --- Main ---

/**
 * Paths that must never be tracked, as git pathspecs.
 *
 * The two legacy locations are listed even though nothing writes to them any
 * more. They are exactly where a re-committed artifact would do damage without
 * announcing itself: Gradle merges app/src/main/res unconditionally, so a
 * stale strings.xml under a values-* qualifier there would silently win over
 * the generated tree, and a re-appearing app/web/src/locales/*.json would
 * resolve for any import that still names the old path. Guarding the path is
 * cheaper than diagnosing either.
 */
const GENERATED_PATHSPECS = [
  "app/NeurOneShared/Resources/Localizable.xcstrings",
  "common/generated/",
  "tutorial/generated/",
  "app/web/src/generated/", // pre-common/ location
  "app/android/app/build/",
  // Legacy output locations — retired 2026-09-08, still forbidden.
  "app/web/src/locales/*.json",
  "app/android/app/src/main/res/values/strings.xml",
  "app/android/app/src/main/res/values-*/strings.xml",
];

/**
 * Fail if any generated locale artifact is tracked.
 *
 * This is the whole of what CI can check now, and it is the check that matters:
 * staleness was only ever a symptom of the outputs being committed. `git
 * ls-files` lists tracked paths, so an ignored-but-present working copy — the
 * normal state after a build — is correctly silent, and only `git add` of an
 * output trips it.
 */
function verifyUntracked(): void {
  const tracked = execFileSync("git", ["ls-files", "--", ...GENERATED_PATHSPECS], {
    cwd: ROOT,
    encoding: "utf-8",
  })
    .split("\n")
    .filter(Boolean);

  if (tracked.length > 0) {
    console.error(
      "Generated locale artifacts are committed. locales/*.json is the only\n" +
        "copy of a user-facing string that belongs in the repository; these are\n" +
        "build outputs (CLAUDE.md §17):\n",
    );
    for (const f of tracked) console.error(`  ${f}`);
    console.error(
      "\nRemove them from the index and let the build regenerate them:\n" +
        `  git rm --cached ${tracked.length > 4 ? "<the paths above>" : tracked.join(" ")}`,
    );
    process.exit(1);
  }

  console.log(
    `verify-untracked: no generated locale artifact is committed ` +
      `(${GENERATED_PATHSPECS.length} pathspecs checked).`,
  );
}

function main(): void {
  if (process.argv.includes("--verify-untracked")) {
    verifyUntracked();
    return;
  }

  if (process.argv.includes("--tutorial")) {
    const out = tutorialOutputs(loadLocales());
    if (!out.length) { console.error("sync-locales --tutorial: tutorial/locales/ does not exist"); process.exit(1); }
    mkdirSync(dirname(TUTORIAL_OUT), { recursive: true });
    const [path, content] = out[0]!;
    const same = existsSync(path) && readFileSync(path, "utf-8") === content;
    if (!same) writeFileSync(path, content, "utf-8");
    console.log(`sync-locales --tutorial: ${same ? "up to date" : "wrote"} ${path.slice(ROOT.length + 1)}`);
    return;
  }

  const resOut = androidResOut();
  const composeOut = composeResOut();
  const locales = loadLocales();
  validateLocales(locales);

  const keyCount = Object.keys(locales.get(SOURCE_LANGUAGE)!).length;

  const outputs: Array<[string, string]> = [
    ...webOutputs(locales),
    ...generateAndroidXml(locales, resOut),
    ...(composeOut ? generateComposeXml(locales, composeOut) : []),
  ];

  for (const dir of [
    WEB_LOCALES_OUT,
    ...[...locales.keys()].map((l) => join(resOut, androidValuesDir(l))),
    ...(composeOut ? [...locales.keys()].map((l) => join(composeOut, composeValuesDir(l))) : []),
  ]) {
    if (!existsSync(dir)) mkdirSync(dir, { recursive: true });
  }

  // Written unconditionally-if-changed rather than always: a build that
  // rewrites byte-identical content still bumps mtime, which is enough to make
  // Gradle and Xcode redo every downstream resource step on a no-op build.
  let written = 0;
  for (const [path, content] of outputs) {
    let existing: string | null = null;
    try {
      existing = readFileSync(path, "utf-8");
    } catch {
      existing = null;
    }
    if (existing === content) continue;
    writeFileSync(path, content, "utf-8");
    written++;
  }

  console.log(
    `sync-locales: ${locales.size} locales, ${keyCount} keys — ` +
      `${written} of ${outputs.length} output file(s) rewritten.`,
  );
}

main();
