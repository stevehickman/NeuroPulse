#!/usr/bin/env bun
/**
 * check-relevance-reads.ts — each relevance list names exactly the tracked files its jobs read.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-relevance-reads.ts --self-test
 * CI-Self-Test-Reads-Tree: it imports the workflow model from check-ci-scope.ts and runs the real tracer in .github/actions/trace-reads on a scratch repository, so neither can be copied out alone
 * CI-Scans: every workflow with a relevance list, for the tracer wiring (default mode); on a traced run, every file each traced job read against the lists that gate it, and every tracked file a list matches against those reads
 * CI-Scan-Paths: .github/workflows/** .github/actions/trace-reads/**
 *
 * NP-SW-CI-001 §6.22.9, OI-SWCI-56. §6.22 says a workflow runs only when a file it reads has changed,
 * both ways: a file the jobs read must be in the list that starts them, or a change to it goes untested,
 * and a file they never read must not be, or a change to it rebuilds for nothing. §6.22.5 derived six
 * lists by hand from build files and two `strace` runs. A hand derivation is right the day it is made and
 * drifts after; this is the comparison that keeps it right.
 *
 * ── How the reads are observed ───────────────────────────────────────────────
 *
 * A traced workflow takes a `trace_reads` input on `workflow_dispatch`. With it set, every job that checks
 * the repository out runs .github/actions/trace-reads right after the checkout. That action watches every
 * directory holding a tracked file with inotify and records each file closed without having been written
 * (IN_CLOSE_NOWRITE), whichever process read it: a compiler, a container through a bind mount, the runner
 * loading a local action. Its post step prints the list into the job's log. The workflow's last job,
 * gated on the same input, runs this script, which reads the logs back through the API and compares.
 * build-all.yml dispatches every traced workflow that way each week (its NP_TRACE_WORKFLOWS list).
 *
 * ── The two findings ─────────────────────────────────────────────────────────
 *
 *   READ, NOT LISTED   a traced job read a tracked file that a list gating it does not match. A change to
 *                      that file would not start the job: a missed input. Judged for every traced job.
 *   LISTED, NOT READ   a list matches a tracked file that no job gated on it read. A change to that file
 *                      starts jobs that cannot be affected. Judged only for a list whose every gated job
 *                      ran to success with a complete trace on a Linux runner: a job that failed, was
 *                      skipped, ran on macOS or Windows, or overflowed the event queue may have read more.
 *
 * Exempt, and why:
 *   - the workflow file itself and scripts/ci-changed-scope.sh are read by GitHub and by the Relevance
 *     job, which is not traced; they are required in every list (§6.7, correspondence D) and need no read;
 *   - .github/actions/trace-reads/** is the tracer, which runs only on a traced run and is no build input;
 *   - a list entry carrying a `# not-read: <reason>` comment is exempt from LISTED, NOT READ for the files
 *     it matches. The reason is printed with every run, so the exemption stays visible;
 *   - a comment line in a list, `# copied: <pattern> (checked by <workflow>/<job>): <reason>`, exempts the
 *     files the pattern matches from READ, NOT LISTED. It is for a file the jobs read only to copy it
 *     unchanged into what they build (the user documents every package ships, scripts/stage-user-docs.ts):
 *     nothing the job tests or compiles depends on its content, so a change to it can break only the copy,
 *     and the named job checks the copy. The wiring check fails an entry whose pattern matches no tracked
 *     file, whose files also start another job in the same workflow, or whose named job does not exist or is not
 *     started by a change to every file the pattern matches. The reason is printed with every run.
 *
 * ── Default mode: the wiring ─────────────────────────────────────────────────
 *
 * With no arguments (the PR gate, run by tooling-ci's ci-scope job) it checks the wiring offline: every
 * workflow with a relevance list takes the input, traces every job that checks out, ends with this
 * script's job needing every other job, keeps traced runs out of the concurrency group of untraced ones,
 * and is in build-all.yml's NP_TRACE_WORKFLOWS. The exemptions are named in UNTRACED below, each with
 * its reason, and an exemption for want of a Linux job lapses the day the workflow gains one. It also checks
 * every `# copied:` entry, in every workflow with a relevance list, traced or not.
 *
 * Usage:
 *   bun scripts/check-relevance-reads.ts                                   wiring (offline)
 *   bun scripts/check-relevance-reads.ts --workflow <file> --run <id> --attempt <n>
 *                                                                          a traced run (needs GH_TOKEN, NP_NEEDS)
 *   bun scripts/check-relevance-reads.ts --workflow <file> --records <file> [--needs <json file>]
 *                                                                          a saved run (records = job-log lines)
 *   bun scripts/check-relevance-reads.ts --self-test
 */
import { readFileSync, readdirSync, writeFileSync, appendFileSync, mkdtempSync, mkdirSync, rmSync, existsSync } from "fs";
import { join, dirname } from "path";
import { tmpdir } from "os";
import { parseWorkflow, filtersFor, listCovers, type Workflow, type Job } from "./check-ci-scope";

const ROOT = join(import.meta.dir, "..");
const TRACER = ".github/actions/trace-reads";
const SELF = "scripts/check-relevance-reads.ts";

/** Workflows with a relevance list that are not traced, and why. `linux: false` means "while it has no Linux job". */
const UNTRACED: Record<string, { why: string; noLinux?: true }> = {
  "codeql.yml": {
    why: "a decided exception to §6.22 (§6.22.7 item 4, the principal 2026-12-02): it stays as it is, with no workflow_dispatch",
  },
  "desktop-package.yml": { why: "its package job runs only on macOS and Windows, which inotify cannot watch", noLinux: true },
  "kotlin-ios-ci.yml": { why: "its compile job runs only on macOS, which inotify cannot watch", noLinux: true },
};

/** Never required to be read: read by GitHub or by the untraced Relevance job. */
const unreadExempt = (wfFile: string, p: string): string | null =>
  p === `.github/workflows/${wfFile}` ? "the workflow file, read by GitHub"
  : p === "scripts/ci-changed-scope.sh" ? "read by the Relevance job, which is not traced"
  : null;
/** Never a missed input: the tracer itself. */
const readExempt = (p: string): boolean => p.startsWith(`${TRACER}/`);

// ── Workflow text helpers (the shapes parseWorkflow does not keep) ───────────

type JobText = { id: string; body: string[] };

function jobTexts(text: string): JobText[] {
  const lines = text.split("\n");
  const at = lines.findIndex((l) => /^jobs:\s*$/.test(l));
  if (at < 0) return [];
  const starts: { id: string; at: number }[] = [];
  let end = lines.length;
  for (let i = at + 1; i < lines.length; i++) {
    const l = lines[i]!;
    if (l.trim() === "") continue;
    if (l.search(/\S/) === 0) { end = i; break; }
    const m = /^  ([A-Za-z0-9_-]+):\s*$/.exec(l);
    if (m) starts.push({ id: m[1]!, at: i });
  }
  return starts.map((s, k) => ({ id: s.id, body: lines.slice(s.at + 1, k + 1 < starts.length ? starts[k + 1]!.at : end) }));
}

/** Steps as text blocks: each starts at a `- ` line indented one level under `steps:`. */
function steps(body: string[]): string[] {
  const at = body.findIndex((l) => /^ {4}steps:\s*$/.test(l));
  if (at < 0) return [];
  const out: string[] = [];
  for (let i = at + 1; i < body.length; i++) {
    const l = body[i]!;
    if (l.trim() !== "" && !/^\s*#/.test(l) && l.search(/\S/) <= 4) break;
    if (/^ {6}- /.test(l)) out.push(l);
    else if (out.length && !/^\s*#/.test(l)) out[out.length - 1] += "\n" + l;
  }
  return out;
}

const isCheckout = (s: string): boolean => /uses:\s*actions\/checkout@/.test(s);
const isTrace = (s: string): boolean => /uses:\s*\.\/\.github\/actions\/trace-reads\s*$/m.test(s); // TRACER, as a literal

function needsOf(body: string[]): string[] {
  const at = body.findIndex((l) => /^ {4}needs:/.test(l));
  if (at < 0) return [];
  const inline = /^ {4}needs:\s*\[(.*)\]\s*$/.exec(body[at]!);
  if (inline) return inline[1]!.split(",").map((s) => s.trim()).filter(Boolean);
  const single = /^ {4}needs:\s*([A-Za-z0-9_-]+)\s*$/.exec(body[at]!);
  if (single) return [single[1]!];
  const out: string[] = [];
  for (let i = at + 1; i < body.length; i++) {
    const m = /^ {6}-\s*([A-Za-z0-9_-]+)\s*$/.exec(body[i]!);
    if (!m) break;
    out.push(m[1]!);
  }
  return out;
}

const runsOn = (body: string[]): string => (body.find((l) => /^ {4}runs-on:/.test(l)) ?? "").replace(/^ {4}runs-on:\s*/, "").trim();
const isProducer = (j: Job): boolean => j.outputs.size > 0;
const AGGREGATOR = (file: string) => `bun ${SELF} --workflow .github/workflows/${file}`;

/** List entries carrying `# not-read: <reason>`, with the reason. */
function notReadEntries(text: string): Map<string, string> {
  const out = new Map<string, string>();
  for (const l of text.split("\n")) {
    const m = /^\s+(!?[^\s#]+)\s+#\s*not-read:\s*(\S.*?)\s*$/.exec(l);
    if (m) out.set(m[1]!, m[2]!);
  }
  return out;
}

/** `# copied: <pattern> (checked by <workflow>/<job>): <reason>` — read only to be copied unchanged into a package. */
type Copied = { pattern: string; wf: string; job: string; why: string };
const COPIED = /^\s+#\s*copied:\s*(\S+)\s+\(checked by ([A-Za-z0-9_.-]+\.ya?ml)\/([A-Za-z0-9_-]+)\):\s*(\S.*?)\s*$/;

function copiedEntries(text: string): { entries: Copied[]; malformed: string[] } {
  const entries: Copied[] = [];
  const malformed: string[] = [];
  for (const l of text.split("\n")) {
    if (!/^\s+#\s*copied:/.test(l)) continue;
    const m = COPIED.exec(l);
    if (m) entries.push({ pattern: m[1]!, wf: m[2]!, job: m[3]!, why: m[4]! });
    else malformed.push(l.trim());
  }
  return { entries, malformed };
}

/** W6: each `# copied:` entry names files that exist, are not also listed here, and start the job named to check them. */
function checkCopied(root: string, f: string, text: string, wf: Workflow, tracked: string[]): string[] {
  const v: string[] = [];
  const { entries, malformed } = copiedEntries(text);
  for (const l of malformed) v.push(`${f}: '${l}' is not of the form '# copied: <pattern> (checked by <workflow>/<job>): <reason>'`);
  for (const c of entries) {
    const at = `${f}: '# copied: ${c.pattern}'`;
    if (c.pattern.startsWith("!")) { v.push(`${at} is an exclusion; a copied entry names files`); continue; }
    const files = tracked.filter((p) => listCovers([c.pattern], p));
    if (files.length === 0) { v.push(`${at} matches no tracked file`); continue; }
    // Listed for a job here other than the checker, the file starts that job anyway: listed or copied, not both.
    for (const j of wf.jobs) {
      if (isProducer(j) || (c.wf === f && j.id === c.job)) continue;
      const fl = filtersFor(wf, j);
      const listed = fl.length ? files.filter((p) => fl.every((l) => listCovers(l, p))) : [];
      if (listed.length) v.push(`${at}: ${listed.join(", ")} is also in a relevance list here, which starts job '${j.id}'; a file is listed or copied, not both`);
    }
    const tf = join(root, ".github/workflows", c.wf);
    if (!existsSync(tf)) { v.push(`${at} names .github/workflows/${c.wf}, which does not exist`); continue; }
    const twf = c.wf === f ? wf : parseWorkflow(`.github/workflows/${c.wf}`, readFileSync(tf, "utf8"));
    const job = twf.jobs.find((j) => j.id === c.job);
    if (!job) { v.push(`${at} names job '${c.job}', which ${c.wf} does not have`); continue; }
    const filters = filtersFor(twf, job);
    const missed = files.filter((p) => !filters.every((l) => listCovers(l, p)));
    if (missed.length) v.push(`${at}: a change to ${missed.join(", ")} does not start ${c.wf}/${c.job}, the job named to check the copy`);
  }
  return v;
}

// ── Wiring (default mode) ────────────────────────────────────────────────────

function wiring(root: string, tracked: string[] = trackedFiles(root)): { violations: string[]; traced: string[]; scanned: number } {
  const v: string[] = [];
  const dir = join(root, ".github/workflows");
  const files = readdirSync(dir).filter((f) => /\.ya?ml$/.test(f)).sort();
  const traced: string[] = [];
  let scanned = 0;
  for (const f of files) {
    const text = readFileSync(join(dir, f), "utf8");
    // W0: the file parses. Every check here reads workflows line by line, as check-ci-scope.ts does, so a step
    // inserted inside another step's `with:` passes them all while GitHub cannot load the file: it runs no job
    // and reports a failed push run named by the file's path (PR #1210, tooling-ci.yml). Bun's own parser decides.
    try {
      Bun.YAML.parse(text);
    } catch (e) {
      v.push(`${f}: is not valid YAML (${(e as Error).message}); GitHub runs none of its jobs and reports a failed run named by its path`);
      continue;
    }
    const wf = parseWorkflow(`.github/workflows/${f}`, text);
    if (!wf.jobs.some(isProducer)) continue;
    scanned++;
    v.push(...checkCopied(root, f, text, wf, tracked));
    const jt = new Map(jobTexts(text).map((j) => [j.id, j.body]));
    const ex = UNTRACED[f];
    if (ex) {
      if (ex.noLinux) {
        for (const j of wf.jobs) {
          if (isProducer(j)) continue;
          if (/ubuntu/.test(runsOn(jt.get(j.id)!))) {
            v.push(`${f}: job '${j.id}' runs on Linux, so the exemption "${ex.why}" no longer holds — wire the tracer (§6.22.9)`);
          }
        }
      }
      if (/check-relevance-reads|trace-reads/.test(text)) v.push(`${f}: exempt from tracing (${ex.why}) but carries tracer wiring — remove one or the other`);
      continue;
    }
    traced.push(f);

    // W1: the input.
    const lines = text.split("\n");
    const wd = lines.findIndex((l) => /^  workflow_dispatch:/.test(l));
    let input = false;
    if (wd >= 0) {
      const block: string[] = [];
      for (let i = wd + 1; i < lines.length && (lines[i]!.trim() === "" || lines[i]!.search(/\S/) > 2); i++) block.push(lines[i]!);
      const ti = block.findIndex((l) => /^ {6}trace_reads:\s*$/.test(l));
      input = /^ {4}inputs:\s*$/.test(block.find((l) => /^ {4}\S/.test(l)) ?? "") && ti >= 0 &&
        block.slice(ti + 1).some((l) => /^ {8}type:\s*boolean\s*$/.test(l));
    }
    if (!input) v.push(`${f}: has a relevance list but no boolean 'trace_reads' input under workflow_dispatch (§6.22.9)`);

    // W5: traced runs never share a concurrency group with untraced ones.
    const group = lines.find((l) => /^  group:/.test(l)) ?? "";
    if (!/inputs\.trace_reads/.test(group)) {
      v.push(`${f}: the concurrency group does not include inputs.trace_reads, so a traced dispatch on main can cancel a pending push run there, or be cancelled by one`);
    }

    // W2: every job that checks out traces, directly after its first checkout. W3: one aggregator.
    const aggregators = wf.jobs.filter((j) => j.runs.some((r) => r.startsWith(AGGREGATOR(f))));
    if (aggregators.length !== 1) {
      v.push(`${f}: needs exactly one job running '${AGGREGATOR(f)} …', found ${aggregators.length}`);
    }
    for (const j of wf.jobs) {
      const st = steps(jt.get(j.id)!);
      const traceAt = st.map((s, k) => (isTrace(s) ? k : -1)).filter((k) => k >= 0);
      const co = st.findIndex(isCheckout);
      const exempt = isProducer(j) || aggregators.includes(j);
      if (exempt) {
        if (traceAt.length) v.push(`${f}: job '${j.id}' is ${isProducer(j) ? "the Relevance job" : "the comparison job"} and must not be traced`);
        continue;
      }
      if (co < 0) {
        if (traceAt.length) v.push(`${f}: job '${j.id}' traces reads but checks nothing out`);
        continue;
      }
      if (traceAt.length !== 1 || traceAt[0] !== co + 1) {
        v.push(`${f}: job '${j.id}' must run ./${TRACER} as the step right after its first checkout, once`);
      } else if (!/^\s+if:\s*\$\{\{\s*inputs\.trace_reads\s*\}\}\s*$/m.test(st[co + 1]!)) {
        v.push(`${f}: job '${j.id}' runs the tracer without 'if: \${{ inputs.trace_reads }}' — it would trace every run`);
      }
    }
    for (const a of aggregators) {
      const body = jt.get(a.id)!;
      const need = new Set(needsOf(body));
      const missing = wf.jobs.filter((j) => j !== a && !need.has(j.id)).map((j) => j.id);
      if (missing.length) v.push(`${f}: job '${a.id}' must need every other job, so it runs after their logs exist; missing: ${missing.join(", ")}`);
      if (!/inputs\.trace_reads/.test(a.ifExpr) || !/!cancelled\(\)/.test(a.ifExpr)) {
        v.push(`${f}: job '${a.id}' must run under 'if: \${{ !cancelled() && inputs.trace_reads }}'`);
      }
      if (!body.some((l) => /^\s+actions:\s*read\s*$/.test(l))) v.push(`${f}: job '${a.id}' needs 'actions: read' to fetch the job logs`);
    }
  }

  // W4: build-all.yml dispatches every traced workflow, and nothing else.
  const ba = join(dir, "build-all.yml");
  const listed = new Set<string>();
  if (existsSync(ba)) {
    const lines = readFileSync(ba, "utf8").split("\n");
    const at = lines.findIndex((l) => /^\s+NP_TRACE_WORKFLOWS:\s*\|\s*$/.test(l));
    if (at >= 0) {
      const ind = lines[at]!.search(/\S/);
      for (let i = at + 1; i < lines.length; i++) {
        const l = lines[i]!;
        if (l.trim() === "") continue;
        if (l.search(/\S/) <= ind) break;
        const t = l.replace(/#.*$/, "").trim();
        if (t) listed.add(t);
      }
    }
  }
  for (const f of traced) if (!listed.has(f)) v.push(`build-all.yml: NP_TRACE_WORKFLOWS does not list ${f}, so its trace never runs`);
  for (const f of listed) if (!traced.includes(f)) v.push(`build-all.yml: NP_TRACE_WORKFLOWS lists ${f}, which is not a traced workflow`);
  return { violations: v, traced, scanned };
}

// ── Records: the job-log lines the tracer prints ─────────────────────────────

type Records = { reads: Map<string, Set<string>>; statuses: Map<string, string[]> };

function parseRecords(text: string): Records {
  const reads = new Map<string, Set<string>>();
  const statuses = new Map<string, string[]>();
  for (const raw of text.split("\n")) {
    // A job log carries the build tools' terminal colour codes; the tracer's own lines carry none, but strip them
    // so a code a runner adds can never hide a record.
    const l = raw.replace(/\x1b\[[0-9;?]*[A-Za-z]/g, "").replace(/\r$/, "").replace(/^\d{4}-\d\d-\d\dT\S+Z /, "");
    const m = /^np-trace-(status|read) (\S+) (.+)$/.exec(l);
    if (!m) continue;
    if (m[1] === "status") statuses.set(m[2]!, [...(statuses.get(m[2]!) ?? []), m[3]!]);
    else {
      if (!reads.has(m[2]!)) reads.set(m[2]!, new Set());
      reads.get(m[2]!)!.add(m[3]!);
    }
  }
  return { reads, statuses };
}

function gh(args: string[]): string {
  const r = Bun.spawnSync(["gh", "api", ...args], { stdout: "pipe", stderr: "pipe" });
  if (r.exitCode !== 0) throw new Error(`gh api ${args.join(" ")}: ${new TextDecoder().decode(r.stderr)}`);
  return new TextDecoder().decode(r.stdout);
}

/**
 * A job's log. Build tools colour their output, and gh from some release on refuses to print a response holding
 * terminal escape sequences unless given --allow-escape-sequences (the first traced web-ci run failed here). An
 * older gh rejects that flag as unknown, so it is passed and, only on that refusal, dropped. The text goes to
 * parseRecords, never to a terminal.
 */
function jobLog(repo: string, id: number): string {
  const path = `repos/${repo}/actions/jobs/${id}/logs`;
  try {
    return gh(["--allow-escape-sequences", path]);
  } catch (e) {
    if (!/unknown flag/i.test((e as Error).message)) throw e;
    return gh([path]);
  }
}

function fetchRecords(repo: string, run: string, attempt: string): string {
  const out: string[] = [];
  for (let page = 1; ; page++) {
    const j = JSON.parse(gh([`repos/${repo}/actions/runs/${run}/attempts/${attempt}/jobs?per_page=100&page=${page}`]));
    for (const job of j.jobs as { id: number; name: string; status: string }[]) {
      if (job.status !== "completed") continue;
      out.push(jobLog(repo, job.id));
    }
    if ((j.jobs as unknown[]).length < 100) break;
  }
  return out.join("\n");
}

// ── Judging a traced run ─────────────────────────────────────────────────────

type Needs = Record<string, { result?: string }>;
type Verdict = { violations: string[]; notes: string[]; judged: string[]; notJudged: string[] };

function judge(wfFile: string, text: string, tracked: string[], rec: Records, needs: Needs): Verdict {
  const wf: Workflow = parseWorkflow(`.github/workflows/${wfFile}`, text);
  const jt = new Map(jobTexts(text).map((j) => [j.id, j.body]));
  const v: string[] = [];
  const notes: string[] = [];
  const judged: string[] = [];
  const notJudged: string[] = [];

  // Name each list: the producer job and output it comes from, or the workflow's `paths:`.
  const keyOf = new Map<string[], string>();
  if (wf.prPaths) keyOf.set(wf.prPaths, "on.pull_request.paths");
  for (const j of wf.jobs) for (const [o, l] of j.outputs) keyOf.set(l, `${j.id}.outputs.${o}`);

  const complete = [...rec.statuses.values()].flat().filter((s) => s.startsWith("complete")).length;
  if (complete === 0) {
    v.push(`no job produced a complete trace (statuses: ${JSON.stringify(Object.fromEntries(rec.statuses))}) — nothing was compared`);
    return { violations: v, notes, judged, notJudged };
  }

  const trackedSet = new Set(tracked);
  const copied = copiedEntries(text).entries;
  for (const c of copied) notes.push(`copied exemption: ${c.pattern} (checked by ${c.wf}/${c.job}) — ${c.why}`);
  const wired = (j: Job) => !isProducer(j) && steps(jt.get(j.id) ?? []).some(isTrace);
  const consumers = new Map<string[], Job[]>();
  for (const j of wf.jobs) {
    if (!wired(j)) continue;
    const filters = filtersFor(wf, j);
    for (const l of filters) consumers.set(l, [...(consumers.get(l) ?? []), j]);
    // READ, NOT LISTED — every traced job, whatever its result.
    for (const p of [...(rec.reads.get(j.id) ?? [])].sort()) {
      if (readExempt(p) || !trackedSet.has(p)) continue; // the tracer emits tracked paths only; a saved record may not
      if (copied.some((c) => listCovers([c.pattern], p))) continue;
      for (const l of filters) {
        if (!listCovers(l, p)) v.push(`READ, NOT LISTED: job '${j.id}' read ${p}, which ${keyOf.get(l)} does not match`);
      }
    }
  }

  // LISTED, NOT READ — only where every gated job ran to success with a complete Linux trace.
  const annotated = notReadEntries(text);
  for (const [r, why] of annotated) notes.push(`not-read exemption: ${r} — ${why}`);
  for (const [list, js] of consumers) {
    const key = keyOf.get(list)!;
    const why = js.flatMap((j) => {
      const st = rec.statuses.get(j.id) ?? [];
      const res = needs[j.id]?.result;
      if (res !== "success") return [`'${j.id}' ${res ?? "did not run"}`];
      if (st.length === 0) return [`'${j.id}' printed no trace`];
      const bad = st.filter((s) => !s.startsWith("complete"));
      return bad.length ? [`'${j.id}' ${bad.join(", ")}`] : [];
    });
    if (why.length) {
      notJudged.push(`${key}: ${why.join("; ")}`);
      continue;
    }
    judged.push(key);
    const lost = js.flatMap((j) => (rec.statuses.get(j.id) ?? []).flatMap((s) => (/lost=(\S+)/.exec(s)?.[1] ?? "").split(",").filter(Boolean)));
    const read = new Set(js.flatMap((j) => [...(rec.reads.get(j.id) ?? [])]));
    const exempt = [...annotated.keys()].filter((e) => list.includes(e));
    for (const p of tracked) {
      if (!listCovers(list, p) || read.has(p) || unreadExempt(wfFile, p)) continue;
      if (exempt.some((e) => listCovers([e], p))) continue;
      if (lost.some((d) => p.startsWith(d + "/"))) continue;
      v.push(`LISTED, NOT READ: ${key} matches ${p}, which no job gated on it read (${js.map((j) => j.id).join(", ")})`);
    }
  }
  return { violations: v, notes, judged, notJudged };
}

function report(wfFile: string, verdict: Verdict, rec: Records): number {
  const lines: string[] = [];
  lines.push(`## Relevance lists against the files read — ${wfFile}`, "");
  lines.push("| Job | Trace | Tracked files read |", "|---|---|---|");
  for (const [j, st] of [...rec.statuses].sort()) lines.push(`| ${j} | ${st.join("; ")} | ${rec.reads.get(j)?.size ?? 0} |`);
  lines.push("", `Judged both ways: ${verdict.judged.join(", ") || "none"}`, "");
  for (const n of verdict.notJudged) lines.push(`- Not judged for LISTED, NOT READ — ${n}`);
  for (const n of verdict.notes) lines.push(`- ${n}`);
  lines.push("", verdict.violations.length ? `**${verdict.violations.length} finding(s)**` : "**No finding.**", "");
  for (const x of verdict.violations) lines.push(`- ${x}`);
  const md = lines.join("\n") + "\n";
  console.log(md);
  if (process.env.GITHUB_STEP_SUMMARY) appendFileSync(process.env.GITHUB_STEP_SUMMARY, md);
  if (verdict.violations.length) {
    console.error(
      "NP-SW-CI-001 §6.22.9: add each READ, NOT LISTED file to the list (a missed input), and exclude each\n" +
        "LISTED, NOT READ file with `!` or narrow its entry (a needless rebuild). A file read only where the\n" +
        "tracer cannot see takes `# not-read: <reason>` on its list entry. A file read only to be copied unchanged into a\n" +
        "package takes `# copied: <pattern> (checked by <workflow>/<job>): <reason>` in the list instead of an entry.",
    );
    return 1;
  }
  return 0;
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

const arg = (k: string): string | undefined => flagValue(process.argv, k);

const trackedFiles = (root: string): string[] =>
  new TextDecoder().decode(Bun.spawnSync(["git", "-C", root, "ls-files", "-z"], { stdout: "pipe" }).stdout).split("\0").filter(Boolean);

// ── Self-test ────────────────────────────────────────────────────────────────

if (import.meta.main && process.argv.includes("--self-test")) {
  let failed = 0;
  const expect = (name: string, ok: boolean, detail = "") => {
    console.log(`${ok ? "ok  " : "FAIL"} ${name}${ok ? "" : ` — ${detail}`}`);
    if (!ok) failed++;
  };

  // A minimal traced workflow: one Relevance job with two lists, two jobs on `relevant`, one on `other`.
  const wfText = (o: { aggNeeds?: string; group?: string; input?: boolean; traceIf?: string; skipTrace?: string; traceLate?: true; extraEntry?: string; copied?: string } = {}) => `name: Demo
on:
  pull_request:
  workflow_dispatch:
${o.input === false ? "" : `    inputs:
      trace_reads:
        type: boolean
        default: false
`}concurrency:
  group: ${o.group ?? "${{ github.workflow }}-${{ github.ref }}${{ inputs.trace_reads && '-trace' || '' }}"}
jobs:
  changes:
    runs-on: ubuntu-latest
    env:
      NP_SCOPE_PATHS: |
        src/**
        !src/README.md
        tool.sh  # not-read: probed for existence only
        ${o.copied ?? "# copied: pkg/** (checked by demo.yml/lint): packaged byte for byte"}
        .github/workflows/demo.yml
        scripts/ci-changed-scope.sh${o.extraEntry ?? ""}
      NP_SCOPE_OTHER: |
        other/**
        pkg/**
        .github/workflows/demo.yml
    steps:
      - uses: actions/checkout@v4
      - run: printf '%s\\n' "$NP_SCOPE_PATHS" > scope.paths
      - run: printf '%s\\n' "$NP_SCOPE_OTHER" > scope.other.paths
      - run: relevant=$(scripts/ci-changed-scope.sh --relevant scope.paths changed.txt branch.txt)
      - run: other=$(scripts/ci-changed-scope.sh --relevant scope.other.paths changed.txt branch.txt)
  build:
    runs-on: ubuntu-latest
    needs: changes
    if: \${{ !cancelled() && needs.changes.outputs.relevant != 'false' }}
    steps:
      - uses: actions/checkout@v4
${o.skipTrace === "build" ? "" : `      - uses: ./.github/actions/trace-reads
        if: ${o.traceIf ?? "${{ inputs.trace_reads }}"}
`}      - run: make
${o.traceLate ? "      - uses: ./.github/actions/trace-reads\n        if: ${{ inputs.trace_reads }}\n" : ""}  test:
    runs-on: ubuntu-latest
    needs: changes
    if: \${{ !cancelled() && needs.changes.outputs.relevant != 'false' }}
    steps:
      - uses: actions/checkout@v4
      - uses: ./.github/actions/trace-reads
        if: \${{ inputs.trace_reads }}
      - run: make test
  lint:
    runs-on: ubuntu-latest
    needs: changes
    if: \${{ !cancelled() && needs.changes.outputs.other != 'false' }}
    steps:
      - uses: actions/checkout@v4
      - uses: ./.github/actions/trace-reads
        if: \${{ inputs.trace_reads }}
      - run: lint
  relevance-reads:
    runs-on: ubuntu-latest
    needs: ${o.aggNeeds ?? "[changes, build, test, lint]"}
    if: \${{ !cancelled() && inputs.trace_reads }}
    permissions:
      actions: read
    steps:
      - uses: actions/checkout@v4
      - run: bun scripts/check-relevance-reads.ts --workflow .github/workflows/demo.yml --run "$GITHUB_RUN_ID" --attempt 1
`;
  const tracked = ["src/a.c", "src/b.c", "src/README.md", "tool.sh", "other/x", "pkg/doc.md", "docs/y.md", ".github/workflows/demo.yml", "scripts/ci-changed-scope.sh", `${TRACER}/start.js`];
  const ok: Needs = { changes: { result: "success" }, build: { result: "success" }, test: { result: "success" }, lint: { result: "success" } };
  const log = (lines: string[]) => lines.map((l) => `2026-12-02T06:00:00.0000000Z ${l}`).join("\n");
  const clean = [
    "np-trace-status build complete", "np-trace-read build src/a.c", `np-trace-read build ${TRACER}/start.js`,
    "np-trace-status test complete", "np-trace-read test src/b.c",
    "np-trace-status lint complete", "np-trace-read lint other/x", "np-trace-read lint pkg/doc.md",
  ];
  const run = (lines: string[], needs: Needs = ok, text = wfText()) => judge("demo.yml", text, tracked, parseRecords(log(lines)), needs);
  const has = (vd: Verdict, re: RegExp) => vd.violations.some((x) => re.test(x));

  let r = run(clean);
  expect("a run whose reads equal its lists passes; the workflow file, ci-changed-scope.sh, the tracer and a not-read entry are exempt", r.violations.length === 0, r.violations.join("; "));
  expect("both lists are judged", r.judged.length === 2, r.judged.join(", "));
  r = run([...clean, "np-trace-read test docs/y.md"]);
  expect("a file read outside the job's list is READ, NOT LISTED", has(r, /READ, NOT LISTED: job 'test' read docs\/y\.md, which changes\.outputs\.relevant/), r.violations.join("; "));
  r = run([...clean, "np-trace-read build build/out.o"]);
  expect("a read of an untracked path is not a finding", r.violations.length === 0, r.violations.join("; "));
  r = run([...clean, "np-trace-read build src/README.md"]);
  expect("a file the list excludes with ! but a job reads is READ, NOT LISTED", has(r, /read src\/README\.md/), r.violations.join("; "));
  r = run(clean.filter((l) => !l.endsWith("src/b.c")));
  expect("a listed file no gated job read is LISTED, NOT READ", has(r, /LISTED, NOT READ: changes\.outputs\.relevant matches src\/b\.c/), r.violations.join("; "));
  r = run(clean.filter((l) => !l.endsWith("src/b.c")), { ...ok, test: { result: "failure" } });
  expect("a list with a failed gated job is not judged for LISTED, NOT READ", r.violations.length === 0 && r.notJudged.some((n) => /'test' failure/.test(n)), JSON.stringify(r));
  r = run([...clean.filter((l) => !l.endsWith("src/b.c")).map((l) => l.replace("test complete", "test untraced:darwin"))]);
  expect("a list with an untraced (macOS) gated job is not judged", r.violations.length === 0 && r.notJudged.some((n) => /untraced:darwin/.test(n)), JSON.stringify(r));
  r = run([...clean.filter((l) => !l.endsWith("src/b.c")).map((l) => l.replace("test complete", "test overflow"))]);
  expect("a list with an overflowed trace is not judged", r.notJudged.some((n) => /overflow/.test(n)) && r.violations.length === 0, JSON.stringify(r));
  r = run(clean.filter((l) => !l.endsWith("src/b.c")).map((l) => l.replace("test complete", "test complete lost=src")));
  expect("files under a directory whose watch was lost are not judged", r.violations.length === 0, r.violations.join("; "));
  r = run([...clean.filter((l) => !l.endsWith("src/b.c")), "np-trace-status test complete"]);
  expect("a second matrix leg's status does not hide an unread file", has(r, /matches src\/b\.c/), r.violations.join("; "));
  r = run(clean, ok, wfText({ extraEntry: "\n        docs/**" }));
  expect("an entry added with no reader is LISTED, NOT READ", has(r, /matches docs\/y\.md/), r.violations.join("; "));
  r = run([...clean, "np-trace-read build pkg/doc.md"]);
  expect("a file read only to be copied into a package (# copied:) is not READ, NOT LISTED, and the exemption is printed",
    r.violations.length === 0 && r.notes.some((n) => /copied exemption: pkg\/\*\* \(checked by demo\.yml\/lint\)/.test(n)), JSON.stringify(r));
  r = run([...clean, "np-trace-read build pkg/doc.md"], ok, wfText({ copied: "# a plain comment" }));
  expect("without the # copied: entry the same read is READ, NOT LISTED", has(r, /job 'build' read pkg\/doc\.md/), r.violations.join("; "));
  r = run(["np-trace-status build untraced:darwin", "np-trace-status test failed:timeout"]);
  expect("a run with no complete trace fails rather than passing over nothing", has(r, /no job produced a complete trace/), r.violations.join("; "));
  const recs = parseRecords("2026-12-02T06:00:00.1234567Z np-trace-read build a b/c d.txt\r\nnoise np-trace-read x y\nnp-trace-status build complete");
  const coloured = parseRecords("2026-12-02T06:00:00.1234567Z \x1b[36;1mnp-trace-read build src/a.c\x1b[0m\nnp-trace-status build \x1b[32mcomplete\x1b[0m");
  expect("terminal colour codes in a log line do not hide a record",
    coloured.reads.get("build")?.has("src/a.c") === true && coloured.statuses.get("build")?.[0] === "complete", JSON.stringify([...coloured.reads]));
  expect("log lines parse with their timestamp, a CR and a space in a path; text mid-line is ignored",
    recs.reads.get("build")?.has("a b/c d.txt") === true && !recs.reads.has("x") && recs.statuses.get("build")?.[0] === "complete", JSON.stringify([...recs.reads]));

  // Wiring.
  const box = mkdtempSync(join(tmpdir(), "np-relreads-"));
  const tree = (files: Record<string, string>): string => {
    const root = mkdtempSync(join(box, "t-"));
    for (const [rel, body] of Object.entries(files)) {
      mkdirSync(join(root, dirname(rel)), { recursive: true });
      writeFileSync(join(root, rel), body);
    }
    return root;
  };
  const buildAll = (list: string) => `name: Build All\non:\n  schedule:\n    - cron: '0 6 * * 1'\njobs:\n  traces:\n    runs-on: ubuntu-latest\n    env:\n      NP_TRACE_WORKFLOWS: |\n${list}\n    steps:\n      - run: true\n`;
  const noLinux = `name: Mac\non:\n  pull_request:\njobs:\n  changes:\n    runs-on: ubuntu-latest\n    env:\n      NP_SCOPE_PATHS: |\n        x/**\n    steps:\n      - run: printf '%s\\n' "$NP_SCOPE_PATHS" > scope.paths\n      - run: relevant=$(scripts/ci-changed-scope.sh --relevant scope.paths changed.txt branch.txt)\n  mac:\n    runs-on: RUNNER\n    needs: changes\n    if: \${{ !cancelled() && needs.changes.outputs.relevant != 'false' }}\n    steps:\n      - uses: actions/checkout@v4\n`;
  const wire = (files: Record<string, string>) => wiring(tree(files), tracked);
  const good = { ".github/workflows/demo.yml": wfText(), ".github/workflows/build-all.yml": buildAll("        demo.yml"), ".github/workflows/kotlin-ios-ci.yml": noLinux.replace("RUNNER", "macos-15") };
  let w = wire(good);
  expect("correct wiring passes, and a no-Linux exemption holds while there is no Linux job", w.violations.length === 0 && w.scanned === 2, w.violations.join("; "));
  const caught = (name: string, files: Record<string, string>, re: RegExp) => {
    const got = wire({ ...good, ...files }).violations;
    expect(name, got.some((x) => re.test(x)), got.join("; ") || "no violation");
  };
  caught("no trace_reads input is caught", { ".github/workflows/demo.yml": wfText({ input: false }) }, /no boolean 'trace_reads' input/);
  caught("a concurrency group shared with untraced runs is caught", { ".github/workflows/demo.yml": wfText({ group: "${{ github.workflow }}-${{ github.ref }}" }) }, /concurrency group/);
  caught("a job that checks out without tracing is caught", { ".github/workflows/demo.yml": wfText({ skipTrace: "build" }) }, /job 'build' must run/);
  caught("a tracer that starts after a build step is caught", { ".github/workflows/demo.yml": wfText({ skipTrace: "build", traceLate: true }) }, /job 'build' must run/);
  caught("a tracer that is not gated on the input is caught", { ".github/workflows/demo.yml": wfText({ traceIf: "${{ always() }}" }) }, /without 'if:/);
  caught("a comparison job that does not need every job is caught", { ".github/workflows/demo.yml": wfText({ aggNeeds: "[changes, build]" }) }, /missing: test, lint/);
  caught("a traced workflow build-all does not dispatch is caught", { ".github/workflows/build-all.yml": buildAll("        other.yml") }, /does not list demo\.yml/);
  caught("build-all dispatching an untraced workflow is caught", { ".github/workflows/build-all.yml": buildAll("        demo.yml\n        other.yml") }, /lists other\.yml/);
  caught("a workflow GitHub cannot parse is caught (a step inside the checkout's with:, PR #1210)",
    { ".github/workflows/demo.yml": wfText().replace("      - uses: actions/checkout@v4\n      - uses: ./.github/actions/trace-reads\n        if: ${{ inputs.trace_reads }}\n", "      - uses: actions/checkout@v4\n        with:\n      - uses: ./.github/actions/trace-reads\n        if: ${{ inputs.trace_reads }}\n          fetch-depth: 2\n") },
    /demo\.yml: is not valid YAML/);
  const cp = (line: string) => ({ ".github/workflows/demo.yml": wfText({ copied: line }) });
  caught("a malformed # copied: line is caught", cp("# copied: pkg/**"), /is not of the form/);
  caught("a # copied: pattern that matches no tracked file is caught", cp("# copied: nope/** (checked by demo.yml/lint): x"), /matches no tracked file/);
  caught("a # copied: file that a list here also matches is caught", cp("# copied: src/** (checked by demo.yml/lint): x"), /also in a relevance list here/);
  caught("a # copied: entry naming a missing workflow is caught", cp("# copied: pkg/** (checked by gone.yml/lint): x"), /gone\.yml, which does not exist/);
  caught("a # copied: entry naming a missing job is caught", cp("# copied: pkg/** (checked by demo.yml/nojob): x"), /names job 'nojob'/);
  caught("a # copied: entry whose checking job a change to the file does not start is caught", cp("# copied: pkg/** (checked by demo.yml/build): x"), /does not start demo\.yml\/build/);
  caught("a no-Linux exemption lapses when the workflow gains a Linux job", { ".github/workflows/kotlin-ios-ci.yml": noLinux.replace("RUNNER", "ubuntu-latest") }, /no longer holds/);

  // The tracer itself, on a scratch repository (Linux only: it is inotify).
  if (process.platform === "linux") {
    // Runs the real tracer around `act` in a fresh repository whose index is written in the same second as its
    // files, as a checkout's is, and returns the start step's output, the job's status and its sorted reads.
    const trace = (act: (ws: string, git: (...a: string[]) => unknown) => void) => {
      const ws = tree({ "a/r.txt": "r\n", "a/w.txt": "w\n", "top.txt": "t\n", "a/untracked": "u\n" });
      const tmp = mkdtempSync(join(box, "tmp-"));
      const git = (...a: string[]) => Bun.spawnSync(["git", "-C", ws, ...a], { stdout: "pipe", stderr: "pipe" });
      git("init", "-q");
      git("add", "a/r.txt", "a/w.txt", "top.txt");
      const state = join(tmp, "state");
      writeFileSync(state, "");
      const env = { ...process.env, GITHUB_WORKSPACE: ws, RUNNER_TEMP: tmp, GITHUB_STATE: state, GITHUB_JOB: "demo" };
      const start = Bun.spawnSync(["node", join(ROOT, TRACER, "start.js")], { env, stdout: "pipe", stderr: "pipe" });
      act(ws, git);
      const stEnv: Record<string, string> = { ...env };
      for (const l of readFileSync(state, "utf8").split("\n").filter(Boolean)) {
        const [k, ...rest] = l.split("=");
        stEnv[`STATE_${k}`] = rest.join("=");
      }
      const stop = Bun.spawnSync(["node", join(ROOT, TRACER, "stop.js")], { env: stEnv, stdout: "pipe", stderr: "pipe" });
      const got = parseRecords(new TextDecoder().decode(stop.stdout));
      const reads = [...(got.reads.get("demo") ?? [])].sort().join(",");
      const why = `start ${start.exitCode} ${new TextDecoder().decode(start.stdout)}${new TextDecoder().decode(start.stderr)}; status ${got.statuses.get("demo")}; reads ${reads}`;
      return { ok: start.exitCode === 0 && got.statuses.get("demo")?.[0] === "complete", reads, why };
    };
    const plain = trace((ws) => {
      readFileSync(join(ws, "a/r.txt"));
      appendFileSync(join(ws, "a/w.txt"), "more\n");
      readFileSync(join(ws, "a/untracked"));
      Bun.spawnSync(["cat", join(ws, "top.txt")], { stdout: "pipe" });
    });
    expect("the tracer records files read by this process and a child, not a file written or an untracked one",
      plain.ok && plain.reads === "a/r.txt,top.txt", plain.why);
    // A step rewrites a tracked file with the same content, then checks it with `git diff -- <path>`. git then
    // refreshes the whole index, and in a racily clean checkout that rehashes every tracked file: web-ci's first
    // traced run on 2026-12-03 read all 2085. Only the rewritten file is the step's read.
    const racy = trace((ws, git) => {
      writeFileSync(join(ws, "a/w.txt"), "w\n");
      git("diff", "--exit-code", "--", "a/w.txt");
    });
    expect("a git diff after a same-content rewrite does not read the rest of a fresh checkout",
      racy.ok && racy.reads === "a/w.txt", racy.why);
  } else {
    console.log(`skip the tracer case: inotify is Linux only (this is ${process.platform})`);
  }
  rmSync(box, { recursive: true, force: true });

  if (failed) {
    console.error(`SELF-TEST FAILED — ${failed} case(s)`);
    process.exit(1);
  }
  console.log("SELF-TEST PASS — every finding and every wiring rule can fail.");
  process.exit(0);
}

// ── Entry ────────────────────────────────────────────────────────────────────

if (import.meta.main) {
  const wfPath = arg("--workflow");
  if (!wfPath) {
    const { violations, traced, scanned } = wiring(ROOT);
    console.log(`scanned: ${scanned}`);
    console.log(`traced on dispatch (build-all.yml NP_TRACE_WORKFLOWS): ${traced.join(", ")}`);
    for (const [f, e] of Object.entries(UNTRACED)) console.log(`not traced: ${f} — ${e.why}`);
    if (violations.length) {
      console.error(`\n${violations.length} wiring violation(s):\n`);
      for (const x of violations) console.error("  " + x);
      console.error("\nNP-SW-CI-001 §6.22.9: a workflow with a relevance list is traced, or named in UNTRACED with its reason.");
      process.exit(1);
    }
    console.log("Every workflow with a relevance list is traced on dispatch or exempt with a reason. PASS");
    process.exit(0);
  }
  const wfFile = wfPath.replace(/^.*\.github\/workflows\//, "");
  const text = readFileSync(join(ROOT, ".github/workflows", wfFile), "utf8");
  let recText: string;
  let needs: Needs;
  if (arg("--records")) {
    recText = readFileSync(arg("--records")!, "utf8");
    needs = arg("--needs") ? JSON.parse(readFileSync(arg("--needs")!, "utf8")) : {};
  } else {
    const repo = process.env.GITHUB_REPOSITORY;
    const run = arg("--run");
    const attempt = arg("--attempt") ?? "1";
    if (!repo || !run) {
      console.error("usage: --workflow <file> --run <id> [--attempt <n>] (with GITHUB_REPOSITORY, GH_TOKEN and NP_NEEDS set), or --records <file>");
      process.exit(2);
    }
    recText = fetchRecords(repo, run, attempt);
    needs = JSON.parse(process.env.NP_NEEDS ?? "{}");
  }
  const rec = parseRecords(recText);
  process.exit(report(wfFile, judge(wfFile, text, trackedFiles(ROOT), rec, needs), rec));
}
