// Stops watch.py and prints what the job read, one `np-trace-read <job> <path>` line per file, under a
// `np-trace-status <job> <status>` line. check-relevance-reads.ts reads them back from the job's log
// (NP-SW-CI-001 §6.22.9). A post step cannot upload an artifact without a dependency, and the log needs none.
"use strict";
const fs = require("fs");

const job = process.env.GITHUB_JOB;
const untraced = process.env.STATE_untraced;
const pid = Number(process.env.STATE_pid);
const out = process.env.STATE_out;

console.log("::group::Files this job read (relevance-list trace, NP-SW-CI-001 §6.22.9)");
const finish = (status, paths) => {
  console.log(`np-trace-status ${job} ${status}`);
  for (const p of paths) console.log(`np-trace-read ${job} ${p}`);
  console.log("::endgroup::");
  console.log(`${paths.length} tracked files read; status ${status}`);
};

if (untraced) {
  finish(`untraced:${untraced}`, []);
  process.exit(0);
}
if (!pid || !out) {
  finish("failed:no-tracer", []);
  process.exit(0);
}
try { process.kill(pid, "SIGTERM"); } catch { /* reported below if no list appears */ }

const deadline = Date.now() + 60_000;
const wait = () => {
  if (fs.existsSync(out)) {
    const [head, ...rest] = fs.readFileSync(out, "utf8").split("\n").filter(Boolean);
    const m = /^# np-trace v1 (complete|overflow) lost=(.*)$/.exec(head ?? "");
    if (!m) return finish("failed:unreadable", []);
    return finish(m[2] ? `${m[1]} lost=${m[2]}` : m[1], rest);
  }
  if (Date.now() > deadline) return finish("failed:timeout", []);
  setTimeout(wait, 100);
};
wait();
