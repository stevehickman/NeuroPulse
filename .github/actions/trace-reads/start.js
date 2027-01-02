// Starts watch.py in the background and waits until every tracked directory is watched (NP-SW-CI-001 §6.22.9).
// No dependencies: node's own modules only, so the action needs no install step.
"use strict";
const { spawn, spawnSync } = require("child_process");
const fs = require("fs");
const path = require("path");

const ws = process.env.GITHUB_WORKSPACE;
const tmp = process.env.RUNNER_TEMP;
const state = (k, v) => fs.appendFileSync(process.env.GITHUB_STATE, `${k}=${v}\n`);

if (process.platform !== "linux") {
  console.log(`::notice::reads not traced: the tracer uses inotify, and this runner is ${process.platform}`);
  state("untraced", process.platform);
  process.exit(0);
}

// The default queue (16384 events) can overflow while a build hashes thousands of files. Best effort:
// an overflow is still detected and reported, it only makes the job's trace a lower bound.
spawnSync("sudo", ["-n", "sysctl", "-q", "-w", "fs.inotify.max_queued_events=1048576"], { stdio: "inherit" });

// A fresh checkout is "racily clean": its files carry the same second as the index, so git cannot trust their
// stat data. The first git command that refreshes the whole index then rehashes every tracked file, and that
// reads as the job reading the whole tree. `git diff -- <path>` does so whenever a step has rewritten a tracked
// file with the same content, as a "generated files are current" check does. Refreshing once here, in a later
// second than the checkout, before anything is watched, leaves git nothing to rehash but the files a step
// rewrites.
const t0 = Date.now();
const later = (Math.floor(t0 / 1000) + 1) * 1000 + 50;
Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, Math.max(0, later - t0));
spawnSync("git", ["-C", ws, "update-index", "-q", "--refresh"], { stdio: "inherit" });

const out = path.join(tmp, "np-trace-reads.txt");
const ready = path.join(tmp, "np-trace-ready.txt");
const log = fs.openSync(path.join(tmp, "np-trace-watch.log"), "w");
const child = spawn("python3", [path.join(__dirname, "watch.py"), ws, out, ready], {
  detached: true,
  stdio: ["ignore", log, log],
});
child.unref();
state("pid", child.pid);
state("out", out);

const deadline = Date.now() + 60_000;
const wait = () => {
  if (fs.existsSync(ready)) {
    console.log(`tracing reads: ${fs.readFileSync(ready, "utf8").trim()} watched (pid ${child.pid})`);
    process.exit(0);
  }
  let alive = true;
  try { process.kill(child.pid, 0); } catch { alive = false; }
  if (!alive || Date.now() > deadline) {
    console.log(fs.readFileSync(path.join(tmp, "np-trace-watch.log"), "utf8"));
    console.log("::error::the read tracer did not start");
    process.exit(1);
  }
  setTimeout(wait, 100);
};
wait();
