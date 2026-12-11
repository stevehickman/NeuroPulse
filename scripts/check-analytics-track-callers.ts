#!/usr/bin/env bun
/**
 * check-analytics-track-callers.ts — no analytics event is sent before OI-PRIV-05 clears the first one, and no call site
 * names a term of the telemetry policy (NP-APP-TELEMETRY-001 §4.1 and §7; NP-SW-001 REQ-SW03-63; OI-PRIV-05 (c), (e), (5)).
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-analytics-track-callers.ts --self-test
 * CI-Scans: every Kotlin, Swift, TypeScript and JavaScript source under app/ and common/, for a call to the analytics `track` (tests set apart); the §7 terms and the property names of common/npps/analytics-properties.json
 * CI-Scan-Paths: app/** common/** scripts/check-analytics-track-callers.ts
 *
 * The principal ruled on 2026-11-20 that no analytics event ships before the Oblivious HTTP relay is built (OI-PRIV-05 (c),
 * NP-APP-TELEMETRY-001 §4.1): the floor, NeurOne's edge forgetting the address, is not a basis for sending events. Until this
 * gate that held only because nothing called `track`, and nothing failed the first call. OI-PRIV-05 closes when the relay is
 * built and the Privacy Lead has reviewed the event names and error codes, "both before the first `track` call ships".
 *
 * ── What it checks ───────────────────────────────────────────────────────────────────────────────
 *
 *   R1  NO EVENT BEFORE THE RELAY. A call to `track` (or a reference to it, `::track`) in a source outside the tests fails
 *       while either condition in RELEASE is false. Two calls are not events: the consent gate passing an event it has checked
 *       to its backend, which FORWARDERS names, and a declaration (`fun track(`, `func track(`, a TypeScript method).
 *   R2  NO §7 TERM AT A CALL SITE. A string literal in a call outside the tests, in the event name's or a property value's
 *       place, that contains a term of `forbiddenTerms` (case ignored), fails. It is checked whatever RELEASE says, so it is
 *       already in force on the day the first call lands. A literal in a key's place (followed by `to` or `:`) or equal to a
 *       permitted property name is a key and is not checked: §7 names the event name and the values, and `screen_name`
 *       contains the term `name`. A call that needed a term could not send it anyway: the allowlist drops any name or value it
 *       does not list, and a test in common/npps-core/src/analytics.rs holds every listed one to the same terms.
 *   R3  NO STALE EXEMPTION. Each FORWARDERS entry must match exactly one call in its file. An entry that matches nothing would
 *       exempt a call written later in its place.
 *   R4  NOT VACUOUS. A run that scanned no source file, or found no §7 term to check against, fails.
 *
 * Tests are set apart by path: a directory named like a Kotlin test source set (`jvmTest`, `desktopTest`, `commonTest`, …),
 * `test`, `tests` or `__tests__`, a Swift test target (`…Tests`), or a `.test.` / `.spec.` script. Tests call `track` on
 * purpose, with forbidden names, to prove the allowlist drops them.
 *
 * ── What it does NOT check, and why ──────────────────────────────────────────────────────────────
 *
 * A value it cannot see. An event name or a property value built at run time is checked by the allowlist when it is sent
 * (REQ-SW03-07), not here. Nor does it see a request built by hand to the vendor's capture endpoint without `track`: the
 * backend (PostHogAnalyticsBackend.kt) is the one place that names it, and review is what keeps it so. It reads source text
 * with a small lexer (comments and strings set apart, Kotlin and Swift block comments nested), not a parser, so a call
 * hidden by a construct it does not know is missed; a call it wrongly finds fails visibly and is fixed here.
 *
 * Usage: bun scripts/check-analytics-track-callers.ts [--self-test]
 */
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from "fs";
import { dirname, join } from "path";
import { tmpdir } from "os";

/**
 * OI-PRIV-05's two conditions for the first call to `track`. The change that meets one sets it to true and cites it; R1 lets a
 * call through only when both are.
 *   sealedRelayPath    (a) the sealed path: events sealed to the gateway's key and sent through a relay run by another
 *                      party (NP-APP-TELEMETRY-001 §4.1; the principal, 2026-11-19 and 2026-11-20).
 *   privacyLeadReview  (d) the Privacy Lead's review of the event names and error codes the policy lists (§3.3, §3.4), which
 *                      the policy asks for before a name, a property or a value is added.
 */
export const RELEASE = { sealedRelayPath: false, privacyLeadReview: false };
export type Release = typeof RELEASE;

/** Calls to `track` that send no event of their own. Each must match exactly one call in its file (R3). */
export const FORWARDERS: { path: string; call: string; why: string }[] = [
  {
    path: "common/core/src/commonMain/kotlin/life/neurone/core/analytics/ResearchAnalyticsGate.kt",
    call: "backend.track(event, properties)",
    why: "the consent gate passing an event it has already checked against the allowlist to its backend; every caller goes through the gate",
  },
];

export const POLICY = "common/npps/analytics-properties.json";
const TREES = ["app", "common"];
const SOURCE = /\.(kt|swift|ts|tsx|js|mjs|cjs)$/;
/** Directories that hold build output or vendored code, never the app's own source. */
const SKIP_DIRS = new Set([".git", ".gradle", ".kotlin", "build", "node_modules", "target", "DerivedData", "Pods", "generated", ".idea"]);

type Lang = "kotlin" | "swift" | "script";

function langOf(path: string): Lang {
  if (path.endsWith(".kt")) return "kotlin";
  if (path.endsWith(".swift")) return "swift";
  return "script";
}

export function isTestPath(rel: string): boolean {
  const parts = rel.split("/");
  const file = parts.pop() ?? "";
  if (/\.(test|spec)\.(m|c)?[jt]sx?$/.test(file)) return true;
  return parts.some((d) => /^[a-z][A-Za-z]*Test$/.test(d) || d === "test" || d === "tests" || d === "__tests__" || /^[A-Za-z]+Tests$/.test(d));
}

interface Literal {
  start: number;
  end: number;
  text: string;
}

/**
 * The source with comments blanked and the inside of every string literal blanked (newlines kept, so offsets and line numbers
 * hold), and the literals found. A string's interpolations (`${…}` in Kotlin and scripts, `\(…)` in Swift) are skipped over
 * as part of the string, nesting included, so a quote inside one does not end it.
 */
export function mask(src: string, lang: Lang): { code: string; literals: Literal[] } {
  const out = src.split("");
  const literals: Literal[] = [];
  const n = src.length;
  const blank = (a: number, b: number) => {
    for (let k = a; k < b && k < n; k++) if (out[k] !== "\n") out[k] = " ";
  };

  /** From just inside an interpolation opened by `open`, the index just past the `close` that ends it. */
  const skipInterpolation = (from: number, open: string, close: string): number => {
    let depth = 1;
    let j = from;
    while (j < n && depth > 0) {
      const ch = src[j];
      if (ch === '"' || ch === "'" || (ch === "`" && lang === "script")) {
        j = skipString(j).end;
        continue;
      }
      if (ch === open) depth++;
      else if (ch === close) depth--;
      j++;
    }
    return j;
  };

  /** A string literal opening at `i`: where it ends (past its closing quote) and its raw content. */
  const skipString = (i: number): { end: number; contentStart: number; contentEnd: number } => {
    if (lang !== "script" && src.startsWith('"""', i)) {
      let j = i + 3;
      while (j < n && !src.startsWith('"""', j)) {
        if (lang === "kotlin" && src.startsWith("${", j)) { j = skipInterpolation(j + 2, "{", "}"); continue; }
        if (lang === "swift" && src.startsWith("\\(", j)) { j = skipInterpolation(j + 2, "(", ")"); continue; }
        j++;
      }
      return { end: Math.min(j + 3, n), contentStart: i + 3, contentEnd: Math.min(j, n) };
    }
    const q = src[i];
    let j = i + 1;
    while (j < n && src[j] !== q) {
      if (src[j] === "\\") {
        if (lang === "swift" && src[j + 1] === "(") { j = skipInterpolation(j + 2, "(", ")"); continue; }
        j += 2;
        continue;
      }
      if ((lang === "kotlin" || (lang === "script" && q === "`")) && src.startsWith("${", j)) { j = skipInterpolation(j + 2, "{", "}"); continue; }
      if (src[j] === "\n" && q !== "`") break; // an unterminated line: stop rather than swallow the file
      j++;
    }
    return { end: Math.min(j + 1, n), contentStart: i + 1, contentEnd: Math.min(j, n) };
  };

  let i = 0;
  while (i < n) {
    const c = src[i];
    const d = src[i + 1];
    if (c === "/" && d === "/") {
      const e = src.indexOf("\n", i);
      const end = e === -1 ? n : e;
      blank(i, end);
      i = end;
      continue;
    }
    if (c === "/" && d === "*") {
      let depth = 1;
      let j = i + 2;
      while (j < n && depth > 0) {
        if (lang !== "script" && src[j] === "/" && src[j + 1] === "*") { depth++; j += 2; continue; }
        if (src[j] === "*" && src[j + 1] === "/") { depth--; j += 2; continue; }
        j++;
      }
      blank(i, j);
      i = j;
      continue;
    }
    if (c === '"' || (c === "'" && lang !== "swift") || (c === "`" && lang === "script")) {
      const s = skipString(i);
      literals.push({ start: i, end: s.end, text: src.slice(s.contentStart, s.contentEnd) });
      blank(s.contentStart, s.contentEnd);
      i = s.end;
      continue;
    }
    i++;
  }
  return { code: out.join(""), literals };
}

export interface Call {
  file: string;
  line: number;
  /** The call as written, from `track` (or the receiver before it) to its closing parenthesis, on one line. */
  text: string;
  test: boolean;
  /** The literals in the event name's and the property values' places. */
  checked: string[];
}

const lineOf = (src: string, at: number) => src.slice(0, at).split("\n").length;

/** Every call of, or reference to, `track` in one source; declarations are not calls. */
export function callsIn(rel: string, src: string, propertyNames: Set<string>): Call[] {
  const lang = langOf(rel);
  const { code, literals } = mask(src, lang);
  const test = isTestPath(rel);
  const calls: Call[] = [];
  const call = /(?<![A-Za-z0-9_$])track\s*\(/g;
  let m: RegExpExecArray | null;
  while ((m = call.exec(code))) {
    const before = code.slice(Math.max(0, m.index - 200), m.index);
    // `fun track(`, `override fun Foo.track(`, `fun <T> track(`, `func track(`, `function track(`.
    if (/(?:\bfun|\bfunc|\bfunction)\s+(?:<[^>]*>\s*)?(?:[A-Za-z0-9_.?<>]+\.)?$/.test(before)) continue;
    const open = m.index + m[0].length - 1;
    let depth = 0;
    let close = -1;
    for (let k = open; k < code.length; k++) {
      if (code[k] === "(") depth++;
      else if (code[k] === ")" && --depth === 0) { close = k; break; }
    }
    if (close === -1) close = code.length - 1;
    // A TypeScript or JavaScript method declaration: `track(e: string): void {`, `track(e) {`.
    if (lang === "script" && /^\s*(?::[^;{}=]*)?\{/.test(code.slice(close + 1, close + 200))) continue;
    const receiver = /[A-Za-z0-9_$.?!]*$/.exec(before)?.[0] ?? "";
    const text = (receiver + src.slice(m.index, close + 1)).replace(/\s+/g, " ");
    const checked = literals
      .filter((l) => l.start > open && l.end <= close + 1)
      .filter((l) => {
        const after = code.slice(l.end, l.end + 40);
        const key = /^\s*to\b/.test(after) || (lang !== "kotlin" && /^\s*:/.test(after)) || propertyNames.has(l.text);
        return !key;
      })
      .map((l) => l.text);
    calls.push({ file: rel, line: lineOf(src, m.index), text, test, checked });
  }
  const ref = /::\s*track\b/g;
  while ((m = ref.exec(code))) {
    const receiver = /[A-Za-z0-9_$.?!]*$/.exec(code.slice(Math.max(0, m.index - 200), m.index))?.[0] ?? "";
    calls.push({ file: rel, line: lineOf(src, m.index), text: (receiver + "::track").replace(/\s+/g, " "), test, checked: [] });
  }
  return calls;
}

function walk(root: string, dir: string, out: string[]): void {
  const abs = join(root, dir);
  if (!existsSync(abs)) return;
  for (const name of readdirSync(abs).sort()) {
    const rel = `${dir}/${name}`;
    const st = statSync(join(root, rel));
    if (st.isDirectory()) {
      if (!SKIP_DIRS.has(name)) walk(root, rel, out);
    } else if (SOURCE.test(name)) {
      out.push(rel);
    }
  }
}

export interface Result {
  violations: string[];
  scanned: number;
  calls: Call[];
}

export function audit(root: string, release: Release = RELEASE, forwarders = FORWARDERS): Result {
  const violations: string[] = [];
  let terms: string[] = [];
  let propertyNames = new Set<string>();
  try {
    const policy = JSON.parse(readFileSync(join(root, POLICY), "utf8"));
    terms = (policy.forbiddenTerms ?? []).filter((t: unknown): t is string => typeof t === "string" && t.length > 0).map((t: string) => t.toLowerCase());
    propertyNames = new Set(Object.keys(policy.properties ?? {}));
  } catch (e) {
    violations.push(`R4 ${POLICY} could not be read as JSON (${(e as Error).message}): there are no §7 terms to check call sites against`);
  }
  if (terms.length === 0 && violations.length === 0) violations.push(`R4 ${POLICY} lists no forbiddenTerms: there are no §7 terms to check call sites against`);

  const files: string[] = [];
  for (const t of TREES) walk(root, t, files);
  if (files.length === 0) violations.push(`R4 no source file under ${TREES.join("/ or ")}/ was scanned: the gate would pass on nothing`);

  const calls: Call[] = [];
  for (const rel of files) calls.push(...callsIn(rel, readFileSync(join(root, rel), "utf8"), propertyNames));

  const forwarded = new Set<Call>();
  for (const f of forwarders) {
    const matching = calls.filter((c) => !c.test && c.file === f.path && c.text === f.call);
    if (matching.length !== 1) {
      violations.push(
        `R3 the exemption for ${f.path} names \`${f.call}\`, which occurs ${matching.length} times there, not once: ` +
          `remove the entry or correct it in FORWARDERS`,
      );
    }
    matching.forEach((c) => forwarded.add(c));
  }

  const missing = [
    ...(release.sealedRelayPath ? [] : ["the sealed relay path (OI-PRIV-05 (a))"]),
    ...(release.privacyLeadReview ? [] : ["the Privacy Lead's review of the event names and error codes (OI-PRIV-05 (d))"]),
  ];
  for (const c of calls) {
    if (c.test || forwarded.has(c)) continue;
    if (missing.length) {
      violations.push(
        `R1 ${c.file}:${c.line}: \`${c.text}\` sends an analytics event, and none may ship before ${missing.join(" and ")} ` +
          `(the principal, 2026-11-20; NP-APP-TELEMETRY-001 §4.1). The change that meets a condition sets it in RELEASE.`,
      );
    }
    for (const lit of c.checked) {
      const term = terms.find((t) => lit.toLowerCase().includes(t));
      if (term) {
        violations.push(
          `R2 ${c.file}:${c.line}: \`${c.text}\` carries "${lit}", which contains the NP-APP-TELEMETRY-001 §7 term "${term}": ` +
            `the allowlist would drop it, and an event that needs it is a change to the policy for the Privacy Lead, not a call`,
        );
      }
    }
  }
  return { violations, scanned: files.length, calls };
}

// ── Self-test ────────────────────────────────────────────────────────────────────────────────────
// Hermetic: every case builds its own tree under the system temporary directory and reads nothing of the repository's.
if (process.argv.includes("--self-test")) {
  const box = mkdtempSync(join(tmpdir(), "np-trackcallers-"));
  const failures: string[] = [];
  const GATE = "common/core/src/commonMain/kotlin/life/neurone/core/analytics/ResearchAnalyticsGate.kt";
  const POLICY_JSON = JSON.stringify({
    forbiddenTerms: ["tdcs", "eeg", "name", "brain"],
    properties: { screen_name: [{ literal: ["protocol_library"] }], engagement_tier: [{ literal: ["new"] }] },
  });
  const GATE_KT = [
    "class ResearchAnalyticsGate(private val backend: AnalyticsBackend) {",
    "    /** Never call track( from here without checking. */",
    "    fun track(event: String, properties: Map<String, String>) {",
    "        if (!AnalyticsEventPolicy.permits(event, properties)) return",
    "        backend.track(event, properties)",
    "    }",
    "}",
  ].join("\n");
  const BACKEND_KT = "interface AnalyticsBackend {\n    fun track(event: String, properties: Map<String, String>)\n}\n";
  const base: Record<string, string> = {
    [POLICY]: POLICY_JSON,
    [GATE]: GATE_KT,
    "common/core/src/commonMain/kotlin/life/neurone/core/analytics/AnalyticsBackend.kt": BACKEND_KT,
    "common/core/src/jvmTest/kotlin/life/neurone/core/analytics/AnalyticsGateTests.kt":
      'class T { fun t() { gate.track("tdcs_started", mapOf("screen_name" to "eeg")) } }\n',
    "app/NeurOneUI/shared/src/desktopTest/kotlin/life/neurone/shared/FakeBackend.kt":
      "class Fake : AnalyticsBackend { override fun track(event: String, properties: Map<String, String>) {} }\n",
  };
  let serial = 0;
  const tree = (files: Record<string, string | null>): string => {
    const root = join(box, `t${serial++}`);
    for (const [rel, body] of Object.entries({ ...base, ...files })) {
      if (body === null) continue;
      mkdirSync(dirname(join(root, rel)), { recursive: true });
      writeFileSync(join(root, rel), body);
    }
    return root;
  };
  const OPEN: Release = { sealedRelayPath: true, privacyLeadReview: true };
  const expect = (label: string, r: Result, needles: string[]) => {
    for (const needle of needles) {
      if (!r.violations.some((v) => v.includes(needle))) failures.push(`${label}: no violation matching ${JSON.stringify(needle)} in ${JSON.stringify(r.violations)}`);
    }
    if (needles.length === 0 && r.violations.length) failures.push(`${label}: expected clean, got ${JSON.stringify(r.violations)}`);
  };
  const APP = "app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/Home.kt";

  // The tree as it stands: declarations, the gate's forwarding call and test calls only.
  const clean = audit(tree({}));
  expect("a tree with no caller passes", clean, []);
  if (clean.scanned < 3) failures.push(`the clean tree scanned ${clean.scanned} files, expected at least 3`);
  if (!clean.calls.some((c) => c.test)) failures.push("the test call was not found, so the test exemption proved nothing");

  // R1.
  expect("a call outside the tests fails while the relay is not built", audit(tree({ [APP]: 'fun f() { app.researchAnalyticsGate.track("app_opened", emptyMap()) }\n' })), [
    "R1 app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/Home.kt:1",
    "the sealed relay path (OI-PRIV-05 (a))",
    "OI-PRIV-05 (d)",
  ]);
  expect("both conditions met: the call passes", audit(tree({ [APP]: 'fun f() { gate.track("app_opened", emptyMap()) }\n' }), OPEN), []);
  const relayOnly = audit(tree({ [APP]: 'fun f() { gate.track("app_opened", emptyMap()) }\n' }), { sealedRelayPath: true, privacyLeadReview: false });
  expect("the relay alone is not enough", relayOnly, ["OI-PRIV-05 (d)"]);
  if (relayOnly.violations.some((v) => v.includes("OI-PRIV-05 (a)"))) failures.push("the relay alone: the met condition was still named as missing");
  expect("a reference to track is a caller", audit(tree({ [APP]: "val send = gate::track\n" })), ["R1", "gate::track"]);
  expect("a Swift call is a caller", audit(tree({ "app/NeurOneUI/iosApp/NeurOneUI/Host.swift": 'func f() { gate.track(event: "app_opened", properties: [:]) }\n' })), ["R1 app/NeurOneUI/iosApp/NeurOneUI/Host.swift:1"]);
  expect("a script call is a caller", audit(tree({ "common/lib/emit.ts": 'export function f() { analytics.track("app_opened", {}); }\n' })), ["R1 common/lib/emit.ts:1"]);
  expect("a call split over lines is found", audit(tree({ [APP]: 'fun f() {\n    gate\n        .track(\n            "app_opened",\n            emptyMap(),\n        )\n}\n' })), ["Home.kt:3"]);
  expect("a second forwarding call is one too many", audit(tree({ [GATE]: GATE_KT.replace("backend.track(event, properties)", "backend.track(event, properties); backend.track(event, properties)") })), ["R3", "occurs 2 times"]);

  // Not calls: comments, strings, declarations, tests.
  expect("track( in a comment, a string, a nested comment and an interpolation is no call", audit(tree({
    [APP]: [
      "// gate.track(\"app_opened\", emptyMap())",
      "/* outer /* gate.track(\"x\") */ still a comment: gate.track(\"y\") */",
      'val s = "call gate.track(\\"x\\") later"',
      'val t = "${if (a) "gate.track(" else "b"}"',
      'val r = """gate.track("raw")"""',
      "fun <T> T.track(x: Int) = x",
    ].join("\n") + "\n",
    "app/NeurOneUI/iosApp/NeurOneUI/Host.swift": 'let s = "\\(a ? "gate.track(" : "")"\nfunc track(event: String) {}\n',
    "common/lib/emit.ts": "class A { track(e: string): void { } }\nconst u = `gate.track(${x ? \"y\" : \"z\"})`;\n",
  })), []);
  const after = audit(tree({ [APP]: 'val t = "${if (a) "x" else "y"}"; fun f() { gate.track("app_opened", emptyMap()) }\n' }));
  expect("a call after a nested interpolation is still found", after, ["R1", "Home.kt:1"]);
  expect("test sources are set apart", audit(tree({
    "app/NeurOneUI/iosApp/NeurOneUITests/HostTests.swift": 'func testX() { gate.track(event: "eeg_ready", properties: [:]) }\n',
    "common/lib/emit.test.ts": 'it("x", () => analytics.track("brain_state", {}));\n',
    "app/android/app/src/test/kotlin/X.kt": 'fun t() { gate.track("tdcs_on", emptyMap()) }\n',
    "common/core/src/androidUnitTest/kotlin/Y.kt": 'fun t() { gate.track("tdcs_on", emptyMap()) }\n',
  })), []);

  // R2, with both conditions met so only R2 can fire.
  expect("a §7 term in the event name fails", audit(tree({ [APP]: 'fun f() { gate.track("eeg_ready", emptyMap()) }\n' }), OPEN), ['carries "eeg_ready"', 'term "eeg"']);
  expect("a §7 term in a property value fails, case ignored", audit(tree({ [APP]: 'fun f() { gate.track("screen_viewed", mapOf("screen_name" to "TDCS_setup")) }\n' }), OPEN), ['carries "TDCS_setup"']);
  const keyOnly = audit(tree({ [APP]: 'fun f() { gate.track("screen_viewed", mapOf("screen_name" to "protocol_library", Pair("screen_name", "protocol_library"))) }\n' }), OPEN);
  expect("a property name in a key's place is not a value, though it contains `name`", keyOnly, []);
  // A key the policy does not list is still a key: §7 reaches names and values, and the allowlist drops the unlisted key.
  expect("an unlisted key before `to` is not checked", audit(tree({ [APP]: 'fun f() { gate.track("app_opened", mapOf("eeg_band" to "new")) }\n' }), OPEN), []);
  expect("an unlisted key before `:` in Swift is not checked", audit(tree({ "app/NeurOneUI/iosApp/NeurOneUI/Host.swift": 'func f() { gate.track(event: "app_opened", properties: ["eeg_band": "new"]) }\n' }), OPEN), []);
  expect("a value written after an unlisted key is checked", audit(tree({ [APP]: 'fun f() { gate.track("app_opened", mapOf("eeg_band" to "eeg")) }\n' }), OPEN), ['carries "eeg"']);
  expect("a Swift dictionary value is checked and its key is not", audit(tree({ "app/NeurOneUI/iosApp/NeurOneUI/Host.swift": 'func f() { gate.track(event: "screen_viewed", properties: ["screen_name": "brain_map"]) }\n' }), OPEN), ['carries "brain_map"']);
  const both = audit(tree({ [APP]: 'fun f() { gate.track("eeg_ready", emptyMap()) }\n' }));
  expect("R2 is reported while R1 still holds", both, ["R1", "R2"]);

  // R3 and R4.
  expect("an exemption whose call has gone is stale", audit(tree({ [GATE]: GATE_KT.replace("backend.track(event, properties)", "backend.send(event, properties)") })), ["R3", "occurs 0 times"]);
  expect("an exempt call in another file is not exempt", audit(tree({ [APP]: "fun f() { backend.track(event, properties) }\n" })), ["R1 app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/Home.kt:1"]);
  expect("no policy file fails", audit(tree({ [POLICY]: null })), ["R4", "could not be read"]);
  expect("a policy with no terms fails", audit(tree({ [POLICY]: JSON.stringify({ forbiddenTerms: [], properties: {} }) })), ["R4", "lists no forbiddenTerms"]);
  const empty = join(box, "empty");
  mkdirSync(join(empty, "common/npps"), { recursive: true });
  writeFileSync(join(empty, POLICY), POLICY_JSON);
  expect("a tree with no source fails", audit(empty, RELEASE, []), ["R4 no source file"]);

  // The conditions ship closed, and the one exemption names the gate's call.
  if (RELEASE.sealedRelayPath || RELEASE.privacyLeadReview) failures.push("RELEASE ships with a condition met: only the change that meets it may set it");
  if (FORWARDERS.length !== 1 || FORWARDERS[0]!.path !== GATE) failures.push("FORWARDERS names more than the consent gate's one call");

  rmSync(box, { recursive: true, force: true });
  if (failures.length) {
    console.error(`check-analytics-track-callers self-test: ${failures.length} failure(s)`);
    for (const f of failures) console.error(`  ✗ ${f}`);
    process.exit(1);
  }
  console.log("check-analytics-track-callers self-test: all cases behave as expected");
  process.exit(0);
}

// ── Main ─────────────────────────────────────────────────────────────────────────────────────────
const ROOT = join(import.meta.dir, "..");
const r = audit(ROOT);
const inTests = r.calls.filter((c) => c.test).length;
const exempt = r.calls.filter((c) => !c.test && FORWARDERS.some((f) => f.path === c.file && f.call === c.text));
const others = r.calls.filter((c) => !c.test && !exempt.includes(c));
console.log(`scanned: ${r.scanned} source file(s) under ${TREES.map((t) => `${t}/`).join(" and ")}`);
console.log(
  `calls to track: ${r.calls.length} (${inTests} in tests, ${exempt.length} exempt: ${exempt.map((c) => `${c.file}:${c.line}`).join(", ") || "none"}; ` +
    `${others.length} other: ${others.map((c) => `${c.file}:${c.line}`).join(", ") || "none"})`,
);
if (r.violations.length) {
  for (const v of r.violations) console.error(`::error::${v}`);
  console.error(`check-analytics-track-callers: ${r.violations.length} violation(s)`);
  process.exit(1);
}
console.log("check-analytics-track-callers: no analytics event is sent outside the tests, and no call site names a §7 term");
