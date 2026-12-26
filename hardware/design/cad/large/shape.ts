/**
 * Idealized large helmet: the inner (scalp-facing) face, from head-survey data only. No helmet scan is used anywhere in this file or in
 * the fit results made from it (headfit.ts loads the scan for its other shells; nothing here reads those).
 *
 *   bun hardware/design/cad/large/shape.ts --sweep      try sizes against the modelled adults (about 1 min)
 *   bun hardware/design/cad/large/shape.ts --refine     finer sweep round the leaders
 *
 * FRAME (mm), as in checks/headfit.ts: +x forward, +y right, +z UP, origin midway between the ear canals, z = 0 the eye-ear plane.
 * SHAPE: plan outline is a superellipse |x/a|^p + |y/b|^p = 1 at the widest level z = zg; above it a dome, below it a gentle taper.
 * It is the head model of checks/headfit.ts, so a head of exactly this size would touch it everywhere.
 */
import { ASSUME, GROUPS, Head, headShell, people, seat, sites1020, SITES, summarise, test, type Person, type Shell } from "../../checks/headfit";

export type V3 = [number, number, number];
/** Inside length and breadth at the widest level, inside height from the ear canals to the crown, and plan squareness. */
export interface Dims { L: number; B: number; H: number; p: number }

const ease = (t: number) => { const u = Math.max(0, Math.min(1, t)); return u * u * (3 - 2 * u); };
/**
 * Height of the shell's edge at a given x. Brow level in front, over the top of the ear at the side, down to the back of the skull.
 * The fit study's line jumps 11 mm at x = 25; this one rises over 20 mm behind that point, so it never goes lower than the study's.
 */
export function edgeZ(h: Head, x: number): number {
  const ear = ASSUME.earTop, rearX = -(h.a - ASSUME.rearInset);
  if (x >= 5) return ear + (h.zg - ear) * ease((x - 5) / 20);
  if (x >= -35) return ear;
  return Math.max(0, ear * (1 - (-35 - x) / Math.max(1, -35 - rearX)));
}
export const headOf = (d: Dims): Head => new Head(d.L, d.B, d.H, d.p);
/** The shape as a shell for the fit tests: no built-in clearance, because room for hair is part of the chosen size. */
export function shellOf(d: Dims, id = "large"): Shell {
  const h = headOf(d), s = headShell(id, id, h, 0), over = (q: V3) => q[2] - edgeZ(h, q[0]), nodes = s.nodes.filter((n) => over(n.s) >= 0);
  return { ...s, nodes, over, areaCm2: nodes.reduce((a, n) => a + n.w, 0) };
}

/** The chosen large size. Why these values: large-shape-report.md section 2. */
export const LARGE: Dims = { L: 216, B: 170, H: 146, p: 2.4 };

export const MAIN = GROUPS.filter((g) => g.main);
/** Changes to the head model, to see what the result depends on. The shell is always built first, with the normal values. */
export const SENS: Record<string, { label: string; set?: () => void; dH?: number; opt?: { txOffset?: number; tzOffset?: number; pitch?: [number, number] } }> = {
  base: { label: "Base case" }, low: { label: "Every head 6 mm lower", dH: -6 }, high: { label: "Every head 6 mm taller", dH: 6 },
  zgLow: { label: "Widest level lower on the head (0.24 of its height, not 0.29)", set: () => { ASSUME.girthHeightFrac = 0.24; } }, zgHigh: { label: "Widest level higher (0.34)", set: () => { ASSUME.girthHeightFrac = 0.34; } },
  dome: { label: "Squarer crown (exponent 2.3, not 2.05)", set: () => { ASSUME.domeExponent = 2.3; } },
  rho0: { label: "Head length, breadth and height unrelated", set: () => { ASSUME.rhoLB = 0; ASSUME.rhoH = 0; } }, rho5: { label: "Strongly related (0.5)", set: () => { ASSUME.rhoLB = 0.5; ASSUME.rhoH = 0.5; } },
  forward: { label: "Worn 5 mm forward of best and 3 mm high", opt: { txOffset: 5, tzOffset: -3 } }, tilt0: { label: "No tilt allowed", opt: { pitch: [0, 0] } },
};
export interface Job { d: Dims; group: string; n: number; hair: number; sens?: string; /** Room kept clear at the nine electrode sites, mm: test the EEG net instead of the four fits. */ net?: number }
const RAD = Math.PI / 180, POD = 5.7;
/** EEG net: raise the shell off the head until every site has `room` mm, then ask whether it still comes down past Fpz and Oz. */
export function netFit(sh: Shell, q: Person, room: number, hair: number) {
  const h = new Head(q.L, q.B, q.H, q.p), s = seat(sh, h, { hair }), { pts, zFpz } = sites1020(h), c = Math.cos(s.tiles.pitch * RAD), n = Math.sin(s.tiles.pitch * RAD), goes = s.reach >= POD;
  const toHead = (p: V3, tz: number): V3 => { const X = p[0] - s.tiles.tx, Z = p[2] - tz; return [c * X - n * Z, p[1], n * X + c * Z]; }, toShell = (p: V3, tz: number): V3 => [c * p[0] + n * p[2] + s.tiles.tx, p[1], -n * p[0] + c * p[2] + tz];
  const gapAt = (p: V3, tz: number) => { const g = h.grad(...p), m = Math.hypot(...g); let lo = -15, hi = 95; for (let i = 0; i < 16; i++) { const t = (lo + hi) / 2; if (sh.level(toShell([p[0] + g[0] / m * t, p[1] + g[1] / m * t, p[2] + g[2] / m * t], tz)) < 1) lo = t; else hi = t; } return lo; };
  let lift = 0; while (lift <= 25 && SITES.slice(0, 9).some((k) => gapAt(pts[k] as V3, s.tiles.tz - lift) < room)) lift++;
  const tz = s.tiles.tz - lift, covers = Math.min(zFpz - toHead(sh.front as V3, tz)[2], pts.Oz[2] - toHead(sh.rear as V3, tz)[2]) >= POD;
  let A = 0, G = 0; for (const k of sh.nodes) { const r = h.nearest(toHead(k.s as V3, tz)); if (h.onScalp(r.foot)) { A += k.w; G += k.w * r.d; } }
  return { ok: goes && covers && lift <= 25, goes: goes && lift <= 25 && q.C >= 520 && q.C <= 620, lift, gap: G / Math.max(A, 1e-9) };
}
export function runJob(j: Job): any[] {
  const sh = shellOf(j.d), keep = { ...ASSUME }, s = SENS[j.sens ?? "base"]!; s.set?.();
  const all = people(GROUPS.find((g) => g.id === j.group)!, j.n).map((q) => ({ ...q, H: q.H + (s.dH ?? 0) })), out = all.map((q) => (j.net ? netFit(sh, q, j.net, j.hair) : test(sh, q, { hair: j.hair, ...s.opt }))); Object.assign(ASSUME, keep); return out;
}

/** Run jobs in child processes (headfit.ts answers messages on any worker thread that loads it, so threads cannot be used here). Results in the order given. */
export async function runAll(jobs: Job[], procs = 7): Promise<any[][]> {
  const parts = Array.from({ length: procs }, (_, k) => jobs.map((_, i) => i).filter((i) => i % procs === k)).filter((x) => x.length), out: any[] = Array(jobs.length);
  await Promise.all(parts.map(async (ids) => {
    const c = Bun.spawn(["bun", import.meta.path, "--jobs"], { stdin: "pipe", stdout: "pipe", stderr: "inherit" }); c.stdin.write(JSON.stringify(ids.map((i) => jobs[i]))); c.stdin.end();
    const r = JSON.parse(await new Response(c.stdout).text()); if (await c.exited) throw new Error("a job failed"); ids.forEach((i, k) => (out[i] = r[k]));
  }));
  return out;
}
export async function sweep(list: Dims[], n: number, hairs = [1.3, 3]) {
  const jobs = list.flatMap((d) => hairs.flatMap((hair) => MAIN.map((g) => ({ d, group: g.id, n, hair })))), res = await runAll(jobs);
  return list.map((d, i) => ({ d, by: hairs.map((hair, k) => {
    const rows = MAIN.map((_, g) => res[(i * hairs.length + k) * MAIN.length + g]!), all = summarise(rows.flat()), worst = rows.map((r, g) => ({ g: MAIN[g]!.id, t1: summarise(r).pass[0]! })).sort((a, b) => a.t1 - b.t1)[0]!;
    return { hair, all, worst };
  }) }));
}

if (import.meta.main && process.argv.includes("--jobs")) await Bun.write(Bun.stdout, JSON.stringify((JSON.parse(await Bun.stdin.text()) as Job[]).map(runJob)));
else if (import.meta.main) {
  const fine = process.argv.includes("--refine"), list: Dims[] = [];
  const P = 2.55; // 80th percentile of the modelled adults: squarer than most, so corners do not bind first
  if (!fine) for (const L of [212, 216, 220, 224]) for (const B of [166, 170, 174]) for (const H of [140, 146]) list.push({ L, B, H, p: P });
  else for (const s of (process.argv[process.argv.indexOf("--refine") + 1] ?? "").split(";")) { const [L, B, H, p] = s.split(",").map(Number) as [number, number, number, number]; list.push({ L, B, H, p: p || P }); }
  const t = performance.now(), out = await sweep(list, fine ? 80 : 30);
  console.log("L × B × H, p | area | hair | goes in: all, worst group | slack taken up | nine sites 12 mm | tiles close | mean gap");
  for (const o of out) for (const k of o.by) console.log(`${o.d.L} × ${o.d.B} × ${o.d.H}, ${o.d.p} | ${shellOf(o.d).areaCm2.toFixed(0)} | ${k.hair} | ${k.all.pass[0]!.toFixed(0)}, ${k.worst.t1.toFixed(0)} ${k.worst.g} | ${k.all.pass[2]!.toFixed(0)} | ${k.all.pass[3]!.toFixed(0)} | ${k.all.pass[4]!.toFixed(0)} | ${k.all.meanGap}`);
  console.log(`${((performance.now() - t) / 1000).toFixed(0)} s`);
}
