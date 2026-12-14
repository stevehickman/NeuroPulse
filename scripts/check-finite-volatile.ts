#!/usr/bin/env bun
/**
 * check-finite-volatile.ts — np_float_is_finite still reads the float's bits through a volatile (OI-SIMFW-31).
 *
 * The hub, PBM and HRV firmware is built with -ffast-math, which implies -ffinite-math-only: the compiler may assume
 * that no float is NaN or infinite. np_float_is_finite (firmware/common/include/np_float_class.h) is the finiteness
 * test those libraries use. It stands in front of:
 *   - the stimulation cross-check (REQ-FWHUB-41);
 *   - the auricular VNS contact check (REQ-VNSC-07);
 *   - the cervical pad mask and the module map's calibration check;
 *   - PBM's EEG frequency map and the HRV pacer's rate checks.
 * It copies the float's bits into a `volatile` object and tests the exponent field of what it reads back. The volatile
 * is what keeps the test: with a plain copy, a compiler that has assumed the float finite may fold the test to `true`.
 *
 * ── Which compilers fold the plain test (measured 2026-12-13) ────────────────────────────────────────────────────
 *
 * np_stim_xcheck_nonfinite_tests was built with the volatile removed and its CMake target's flags (-O2 -ffast-math
 * -fno-math-errno -ffreestanding), then run:
 *   - LLVM 22 and later fold the plain test: all five non-finite cases fail under upstream clang 22.1.8 and 23.1.7,
 *     and under Apple clang 21 (macOS arm64).
 *   - Ubuntu clang 18 to 20 and gcc 13 keep it, so the test passes even without the volatile: clang 18.1.3 (Ubuntu
 *     24.04's default), 19.1.1 and 20.1.2, and gcc 13.3, in an Ubuntu 24.04 aarch64 container. LLVM 21 and x86_64
 *     were not tried.
 * CI runs the host tests with the runner's gcc, and the runner's default clang is 18, so no CI run can show a fold.
 * This gate is what CI checks instead: the principal chose it over installing a newer LLVM in CI (2026-12-13).
 *
 * ── What it checks, and what it does not ─────────────────────────────────────────────────────────────────────────
 *
 * It checks the SOURCE TEXT, not what any compiler does. Comments and string literals are blanked first. It then
 * finds every definition of np_float_is_finite and requires, in each:
 *   (a) an object declared `volatile`;
 *   (b) an `& 0x7F800000` test of the exponent bits, every one of which reads that object or a value copied from it;
 *   (c) every `return` to read it too, so no path skips the test.
 * So these fail: a volatile the test does not read, a volatile written only in a comment or a string, a test on the
 * plain copy, an early return, isfinite(), and a header with no definition (a macro, or a changed signature).
 * The mask must be written as a literal; a named mask fails (b), on purpose, until this gate learns the name.
 *
 * It cannot tell that the compiled code performs the read. Only np_stim_xcheck_nonfinite_tests, built by a compiler
 * that folds, can show that. It reads no other file.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-finite-volatile.ts --self-test
 * CI-Scans: every definition of np_float_is_finite in firmware/common/include/np_float_class.h, for a volatile read that the exponent test and every return use
 * CI-Scan-Paths: firmware/common/include/np_float_class.h scripts/check-finite-volatile.ts
 */
import { readFileSync } from "fs";
import { join } from "path";

const FILE = "firmware/common/include/np_float_class.h";
const FN = "np_float_is_finite";

/** C source with comments and string and character literals blanked. Line breaks are kept, so offsets still map to lines. */
export function stripComments(src: string): string {
  let out = "";
  let i = 0;
  while (i < src.length) {
    const c = src[i]!;
    const n = src[i + 1];
    if (c === "/" && n === "*") {
      const end = src.indexOf("*/", i + 2);
      const stop = end < 0 ? src.length : end + 2;
      out += src.slice(i, stop).replace(/[^\n]/g, " ");
      i = stop;
    } else if (c === "/" && n === "/") {
      const end = src.indexOf("\n", i);
      const stop = end < 0 ? src.length : end;
      out += " ".repeat(stop - i);
      i = stop;
    } else if (c === '"' || c === "'") {
      // To the closing quote, or to the end of the line for an unterminated one (an apostrophe in an #error line),
      // whose line break is left for the next pass so the line count holds.
      let j = i + 1;
      while (j < src.length && src[j] !== c && src[j] !== "\n") j += src[j] === "\\" ? 2 : 1;
      const stop = Math.min(j < src.length && src[j] === c ? j + 1 : j, src.length);
      out += src.slice(i, stop).replace(/[^\n]/g, " ");
      i = stop;
    } else {
      out += c;
      i++;
    }
  }
  return out;
}

const lineOf = (src: string, at: number): number => src.slice(0, at).split("\n").length;

/** Each definition's body (between its braces, exclusive) and the line it starts on. */
function definitions(code: string): { body: string; line: number }[] {
  const out: { body: string; line: number }[] = [];
  const re = new RegExp(`\\b${FN}\\s*\\(\\s*(?:const\\s+)?float\\s+\\w+\\s*\\)\\s*\\{`, "g");
  for (const m of code.matchAll(re)) {
    const open = m.index! + m[0].length - 1;
    let depth = 0;
    let close = -1;
    for (let k = open; k < code.length; k++) {
      if (code[k] === "{") depth++;
      else if (code[k] === "}" && --depth === 0) {
        close = k;
        break;
      }
    }
    out.push({ body: close < 0 ? code.slice(open + 1) : code.slice(open + 1, close), line: lineOf(code, m.index!) });
  }
  return out;
}

const IDENT = /[A-Za-z_]\w*/g;
const KEYWORDS = new Set(["const", "volatile", "static", "register", "unsigned", "signed", "return", "sizeof", "void"]);

/** The identifier a declaration or assignment statement writes: the last identifier before `=`, or before the end. */
function declared(stmt: string): string | null {
  const eq = stmt.search(/(?<![=!<>])=(?!=)/);
  const lhs = (eq < 0 ? stmt : stmt.slice(0, eq)).replace(/\[[^\]]*\]/g, "");
  const ids = (lhs.match(IDENT) ?? []).filter((t) => !KEYWORDS.has(t));
  return ids.length ? ids[ids.length - 1]! : null;
}

const mentions = (text: string, names: Set<string>): boolean =>
  (text.match(IDENT) ?? []).some((t) => names.has(t));

/** The problems in one definition's body; empty when it reads the float through a volatile. */
export function problems(body: string): string[] {
  const stmts = body.split(/[;{}]/).map((s) => s.trim()).filter(Boolean);
  // (a) The objects declared volatile.
  const tainted = new Set<string>();
  for (const s of stmts) {
    if (!/\bvolatile\b/.test(s)) continue;
    const name = declared(s);
    if (name) tainted.add(name);
  }
  if (tainted.size === 0) {
    return ["declares no volatile object: the bits are read from a plain copy, which -ffast-math may fold (LLVM 22 and later do)"];
  }
  // A value copied from a volatile object is read from it, so it counts. Taint spreads until nothing changes.
  for (let grew = true; grew; ) {
    grew = false;
    for (const s of stmts) {
      if (/^return\b/.test(s)) continue;
      const eq = s.search(/(?<![=!<>])=(?!=)/);
      if (eq < 0) continue;
      const name = declared(s);
      if (name && !tainted.has(name) && mentions(s.slice(eq + 1), tainted)) {
        tainted.add(name);
        grew = true;
      }
    }
  }
  const out: string[] = [];
  // (b) Every test against the exponent mask reads the volatile object, on either side of the `&`.
  const tests = [...body.matchAll(/([A-Za-z_]\w*)\s*\)?\s*&\s*\(?\s*0x7[fF]800000[uUlL]*|0x7[fF]800000[uUlL]*\s*\)?\s*&\s*\(?\s*\*?\s*([A-Za-z_]\w*)/g)];
  if (tests.length === 0) {
    out.push("has no `& 0x7F800000` test of the exponent bits");
  }
  for (const t of tests) {
    const operand = t[1] ?? t[2]!;
    if (!tainted.has(operand)) {
      out.push(`tests the exponent mask on \`${operand}\`, which is not read through a volatile (volatile: ${[...tainted].join(", ")})`);
    }
  }
  // (c) Every return reads the volatile object, so no path answers without performing the test.
  const returns = stmts.filter((s) => /^return\b/.test(s));
  if (returns.length === 0) out.push("has no return statement");
  for (const r of returns) {
    if (!mentions(r.replace(/^return\b/, ""), tainted)) {
      out.push(`has a return that does not read the volatile object: \`${r.replace(/\s+/g, " ")}\``);
    }
  }
  return out;
}

/** Every problem in a whole header's text, each prefixed with the definition's line. */
export function audit(src: string): { problems: string[]; definitions: number } {
  const code = stripComments(src);
  const defs = definitions(code);
  if (defs.length === 0) {
    return { problems: [`no definition of ${FN}(float) found`], definitions: 0 };
  }
  const out: string[] = [];
  for (const d of defs) for (const p of problems(d.body)) out.push(`${FILE}:${d.line}: ${FN} ${p}`);
  return { problems: out, definitions: defs.length };
}

// ── Self-test: hermetic, from embedded fixtures (check-gate-coverage.ts runs it outside the repository) ──────────

function selfTest(): void {
  const header = (body: string, extra = ""): string =>
    `/* np_float_class.h fixture */\n#include <stdint.h>\n#include <string.h>\n${extra}` +
    `static inline bool np_float_is_finite(float v)\n{\n${body}\n}\n`;
  const COPY = "    uint32_t bits;\n    (void)memcpy(&bits, &v, sizeof bits);\n";
  // `line`: the line the first problem must cite, where a wrong count is the failure being tested. `says`: words the
  // first problem must contain, where the rule that fires is what is being tested.
  const cases: { name: string; src: string; pass: boolean; line?: number; says?: string }[] = [
    {
      name: "the shipped shape passes",
      src: header(`${COPY}    volatile uint32_t opaque = bits;    /* not foldable */\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`),
      pass: true,
    },
    {
      name: "const volatile passes",
      src: header(`${COPY}    const volatile uint32_t opaque = bits;\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`),
      pass: true,
    },
    {
      name: "the qualifier after the type passes",
      src: header(`${COPY}    uint32_t volatile opaque = bits;\n    return (0x7F800000U & opaque) != 0x7F800000U;`),
      pass: true,
    },
    {
      name: "a value copied from the volatile passes",
      src: header(`${COPY}    volatile uint32_t held = bits;\n    const uint32_t b = held;\n    return (b & 0x7f800000u) != 0x7f800000u;`),
      pass: true,
    },
    {
      name: "the memcpy destination itself volatile passes",
      src: header("    volatile uint32_t bits;\n    (void)memcpy((void *)&bits, &v, sizeof bits);\n    return (bits & 0x7F800000UL) != 0x7F800000UL;"),
      pass: true,
    },
    {
      name: "the volatile dropped fails",
      src: header(`${COPY}    uint32_t opaque = bits;\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`),
      pass: false,
      says: "declares no volatile object",
    },
    {
      name: "a volatile only in a comment fails",
      src: header(`${COPY}    uint32_t opaque = bits;   /* volatile uint32_t opaque */\n    // volatile\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`),
      pass: false,
    },
    {
      name: "a volatile only in a string fails",
      src: header(`${COPY}    static const char *why = "volatile uint32_t opaque";\n    (void)why;\n    return (bits & 0x7F800000UL) != 0x7F800000UL;`),
      pass: false,
    },
    {
      name: "a volatile the test does not read fails",
      src: header(`${COPY}    volatile uint32_t opaque = bits;\n    (void)opaque;\n    return (bits & 0x7F800000UL) != 0x7F800000UL;`),
      pass: false,
    },
    {
      name: "a mask test on the plain copy fails though the return reads the volatile",
      src: header(`${COPY}    volatile uint32_t opaque = bits;\n    const bool fin = (bits & 0x7F800000UL) != 0x7F800000UL;\n    return fin && (opaque == opaque);`),
      pass: false,
    },
    {
      name: "isfinite() fails",
      src: header("    return isfinite(v);", "#include <math.h>\n"),
      pass: false,
    },
    {
      name: "a return that skips the test fails",
      src: header(`${COPY}    volatile uint32_t opaque = bits;\n    if (v != v) { return false; }\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`),
      pass: false,
    },
    {
      name: "a second, plain definition fails",
      src:
        header(`${COPY}    volatile uint32_t opaque = bits;\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`, "#if NP_FAST\n") +
        "#else\n" +
        `static inline bool np_float_is_finite(float v)\n{\n${COPY}    return (bits & 0x7F800000UL) != 0x7F800000UL;\n}\n#endif\n`,
      pass: false,
    },
    {
      name: "a missing definition fails",
      src: "/* np_float_class.h fixture */\n#include <stdbool.h>\n",
      pass: false,
    },
    {
      name: "a named mask fails until the gate knows the name",
      src: header(`${COPY}    volatile uint32_t opaque = bits;\n    return (opaque & NP_EXP_MASK) != NP_EXP_MASK;`, "#define NP_EXP_MASK 0x7F800000UL\n"),
      pass: false,
    },
    {
      name: "an unterminated apostrophe above the definition does not shift its line",
      src: header(`${COPY}    uint32_t opaque = bits;\n    return (opaque & 0x7F800000UL) != 0x7F800000UL;`, "#if 0\n#error don't\n#endif\n"),
      pass: false,
      line: 7,
    },
  ];
  let wrong = 0;
  for (const c of cases) {
    const r = audit(c.src);
    const passed = r.problems.length === 0;
    const first = r.problems[0] ?? "";
    const ok =
      passed === c.pass &&
      (c.line === undefined || first.includes(`:${c.line}:`)) &&
      (c.says === undefined || first.includes(c.says));
    if (!ok) wrong++;
    console.log(`  ${ok ? "ok  " : "FAIL"} ${c.name}${passed ? "" : ` — ${r.problems[0]}`}`);
  }
  if (wrong > 0) {
    console.error(`check-finite-volatile self-test: ${wrong} of ${cases.length} case(s) wrong`);
    process.exit(1);
  }
  console.log(`check-finite-volatile self-test: ${cases.length} cases, all correct.`);
}

// ── Entry ──────────────────────────────────────────────────────────────────────────────────────────────────────────

if (import.meta.main) {
  if (process.argv.includes("--self-test")) {
    selfTest();
  } else {
    const root = join(import.meta.dir, "..");
    const r = audit(readFileSync(join(root, FILE), "utf8"));
    console.log(`scanned: ${r.definitions} definition(s) of ${FN} in ${FILE}`);
    if (r.problems.length > 0) {
      for (const p of r.problems) console.error(`::error::${p}`);
      console.error(
        "The finiteness test must read the float's bits through a volatile: -ffast-math lets a compiler fold a plain " +
          "bit test to `true` (LLVM 22 and later do). See this script's header and OI-SIMFW-31. FAIL",
      );
      process.exit(1);
    }
    console.log(`${FN} reads the float's bits through a volatile in every definition, and every return uses it. PASS`);
  }
}
