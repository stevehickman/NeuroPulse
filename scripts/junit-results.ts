#!/usr/bin/env bun
/**
 * junit-results.ts — every test a run recorded, read from the JUnit XML Gradle writes, printed one per line.
 *
 *   bun scripts/junit-results.ts <dir>... [--summary <file>]
 *   bun scripts/junit-results.ts --self-test
 *
 * For each directory (a test task's `build/test-results/<task>/`), it prints every test case with its outcome (PASSED,
 * FAILED, SKIPPED), then each suite's tally and the run's total. With --summary it appends the suites' tallies and the failed
 * tests to that file as Markdown (in CI, $GITHUB_STEP_SUMMARY).
 *
 * Why (OI-UI-KMP-04): Gradle prints no per-test line for a Kotlin/Native run, so a green iOS simulator step showed only that
 * every test it ran had passed, not which tests ran. It reports and never judges: the test step's own result is the gate.
 * It exits 1 only when a directory holds no result file, because a list that is silently empty would show nothing ran.
 */
import { existsSync, readdirSync, readFileSync, appendFileSync, statSync } from "node:fs";
import { join } from "node:path";

export type Outcome = "PASSED" | "FAILED" | "SKIPPED";
export interface TestCase { suite: string; name: string; outcome: Outcome; message?: string }

const ENTITIES: Record<string, string> = { "&lt;": "<", "&gt;": ">", "&quot;": '"', "&apos;": "'", "&amp;": "&" };
const decode = (s: string) => s.replace(/&(lt|gt|quot|apos|amp);/g, (e) => ENTITIES[e]!).replace(/&#(\d+);/g, (_, n) => String.fromCodePoint(Number(n)));
const attr = (tag: string, name: string): string | undefined => {
  const m = new RegExp(`\\s${name}="([^"]*)"`).exec(tag);
  return m ? decode(m[1]!) : undefined;
};

const count = (n: number, noun: string) => `${n} ${noun}${n === 1 ? "" : "s"}`;

/** The test cases of one JUnit XML document: a self-closing case passed; a case holding a failure or error failed. */
export function parseJUnit(xml: string): TestCase[] {
  const out: TestCase[] = [];
  const suite = attr(/<testsuite\b[^>]*>/.exec(xml)?.[0] ?? "", "name") ?? "";
  for (const m of xml.matchAll(/<testcase\b([^>]*?)(\/>|>([\s\S]*?)<\/testcase>)/g)) {
    const head = m[1]!;
    const body = m[3] ?? "";
    const failure = /<(failure|error)\b[^>]*>/.exec(body);
    const outcome: Outcome = failure ? "FAILED" : /<skipped\b/.test(body) ? "SKIPPED" : "PASSED";
    const message = failure ? attr(failure[0], "message") : undefined;
    out.push({ suite: attr(head, "classname") ?? suite, name: attr(head, "name") ?? "", outcome, ...(message ? { message } : {}) });
  }
  return out;
}

/** The result files of one test task's directory, in name order. */
function resultFiles(dir: string): string[] {
  if (!existsSync(dir) || !statSync(dir).isDirectory()) return [];
  return readdirSync(dir).filter((f) => f.endsWith(".xml")).sort().map((f) => join(dir, f));
}

function tally(cases: TestCase[]): { passed: number; failed: number; skipped: number } {
  return {
    passed: cases.filter((c) => c.outcome === "PASSED").length,
    failed: cases.filter((c) => c.outcome === "FAILED").length,
    skipped: cases.filter((c) => c.outcome === "SKIPPED").length,
  };
}

function report(dirs: string[], summary?: string): number {
  let missing = 0;
  for (const dir of dirs) {
    const files = resultFiles(dir);
    if (!files.length) {
      console.log(`${dir}: no result files`);
      summary && appendFileSync(summary, `### ${dir}\n\nNo result files: the tests did not run, or wrote their results elsewhere.\n\n`);
      missing++;
      continue;
    }
    const cases = files.flatMap((f) => parseJUnit(readFileSync(f, "utf8")));
    console.log(`${dir}: ${count(cases.length, "test")} in ${count(files.length, "suite")}`);
    for (const c of cases) console.log(`  ${c.outcome.padEnd(7)} ${c.suite} > ${c.name}${c.message ? ` — ${c.message.split("\n")[0]}` : ""}`);
    const bySuite = new Map<string, TestCase[]>();
    for (const c of cases) (bySuite.get(c.suite) ?? bySuite.set(c.suite, []).get(c.suite)!).push(c);
    for (const [suite, sc] of bySuite) {
      const t = tally(sc);
      console.log(`  ${suite}: ${count(sc.length, "test")}, ${t.passed} passed, ${t.failed} failed, ${t.skipped} skipped`);
    }
    const t = tally(cases);
    console.log(`${dir}: ${count(cases.length, "test")}, ${t.passed} passed, ${t.failed} failed, ${t.skipped} skipped`);
    if (summary) {
      const rows = [...bySuite].map(([s, sc]) => { const x = tally(sc); return `| \`${s}\` | ${sc.length} | ${x.passed} | ${x.failed} | ${x.skipped} |`; });
      const failed = cases.filter((c) => c.outcome === "FAILED").map((c) => `- \`${c.suite}\` > \`${c.name}\``);
      appendFileSync(summary, [`### ${dir}`, "", `${count(cases.length, "test")}, ${t.passed} passed, ${t.failed} failed, ${t.skipped} skipped.`, "",
        "| Suite | Tests | Passed | Failed | Skipped |", "|---|---|---|---|---|", ...rows, "",
        ...(failed.length ? ["Failed:", "", ...failed, ""] : []), ""].join("\n"));
    }
  }
  return missing ? 1 : 0;
}

function selfTest(): void {
  const xml = `<?xml version="1.0" encoding="UTF-8"?>
<testsuite name="life.neurone.X" tests="3" skipped="1" failures="1" errors="0" time="0.1">
  <properties/>
  <testcase name="good[iosSimulatorArm64]" classname="life.neurone.X" time="0.0"/>
  <testcase name="bad &quot;one&quot;[iosSimulatorArm64]" classname="life.neurone.X" time="0.1">
    <failure message="kotlin.AssertionError: Expected &lt;[a]&gt;, actual &lt;[]&gt;." type="kotlin.AssertionError">trace</failure>
  </testcase>
  <testcase name="later" classname="life.neurone.X" time="0.0">
    <skipped/>
  </testcase>
  <system-out><![CDATA[]]></system-out>
</testsuite>`;
  const got = parseJUnit(xml);
  const want: TestCase[] = [
    { suite: "life.neurone.X", name: "good[iosSimulatorArm64]", outcome: "PASSED" },
    { suite: "life.neurone.X", name: 'bad "one"[iosSimulatorArm64]', outcome: "FAILED", message: "kotlin.AssertionError: Expected <[a]>, actual <[]>." },
    { suite: "life.neurone.X", name: "later", outcome: "SKIPPED" },
  ];
  if (JSON.stringify(got) !== JSON.stringify(want)) {
    console.error(`junit-results self-test: FAIL\n  got  ${JSON.stringify(got)}\n  want ${JSON.stringify(want)}`);
    process.exit(1);
  }
  console.log("junit-results self-test: PASS");
}

function main(): void {
  const args = process.argv.slice(2);
  if (args.length === 1 && args[0] === "--self-test") return selfTest();
  const dirs: string[] = [];
  let summary: string | undefined;
  for (let i = 0; i < args.length; i++) {
    const a = args[i]!;
    if (a === "--summary" && i + 1 < args.length) { summary = args[++i]; continue; }
    if (a.startsWith("-")) { console.error(`unknown argument ${a}; this script takes <dir>..., --summary <file> and --self-test`); process.exit(2); }
    dirs.push(a);
  }
  if (!dirs.length) { console.error("name at least one test-results directory"); process.exit(2); }
  process.exit(report(dirs, summary));
}

if (import.meta.main) main();
