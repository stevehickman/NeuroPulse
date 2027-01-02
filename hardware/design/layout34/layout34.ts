/**
 * DRAFT socket map for the 34 sockets of the one-shell large helmet: numbering, zones, protocol coverage, tile fits, tile mix, board groups, pads.
 * CALCULATED on modelled adults; nothing is measured. Presence of tiles only: power, heat, dose and signature rules are separate and still refuse.
 *   bun hardware/design/layout34/layout34.ts            write layout34.json, np_socket_map_layout34.draft.json and layout34-map.svg
 *   bun hardware/design/layout34/layout34.ts --check    write nothing; exit 1 if any differs or a check fails
 * Frame of the socket maps: mm, +x forward, +y right, +z DOWN, origin midway between the ear canals.
 */
import { join } from "path";
import { readdirSync, readFileSync, writeFileSync } from "fs";
import { ASSUME, Head, pooledHead, seat, type Pose } from "../checks/headfit";
import { hexDist, type Surf, type V3 } from "../checks/packing/pack-core";
import { flip, land, oldOnHead, scalp, toHead, zones as OLD } from "../checks/packing/pack-study";
import { sites21 } from "../checks/packing/two-size";
import { edgeZ, headOf, LARGE, shellOf } from "../cad/large/shape";

const HERE = import.meta.dir, ROOT = join(HERE, "../../.."), RAD = Math.PI / 180, W = 40, R = W / Math.sqrt(3);
const add = (a: V3, b: V3, k = 1): V3 => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k], sub = (a: V3, b: V3) => add(a, b, -1);
const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len = (a: V3) => Math.hypot(...a), unit = (a: V3): V3 => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const rd = (x: number, n = 1) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0);
const fail: string[] = [], must = (ok: boolean, what: string) => { if (!ok) fail.push(what); };

// ── 1. sockets and numbers ───────────────────────────────────────────────────
interface T { p: V3; n: V3; e: V3; mate: number; stored: number }
const RAW: T[] = JSON.parse(readFileSync(join(HERE, "../checks/weight/weight.json"), "utf8")).repacked.layout.sockets.map((s: any, i: number) => ({ p: s.p, n: s.n, e: s.e, mate: s.mate, stored: i + 1 }));
const H0 = headOf(LARGE), SH = shellOf(LARGE);
/** Nasion to inion fraction of a head point, over the vertex, on planes through both ears: the ruler of 00-zones.npps. And the left to right fraction along that plane, 0 and 1 at the ears. */
function rulers(h: Head) {
  const ray = (b: number, t: number): V3 => h.ray([Math.cos(b) * Math.cos(t), Math.sin(t), Math.sin(b) * Math.cos(t)], 0), nas = h.ray([1, 0, 0], ASSUME.sellionHeightFrac * h.H), b0 = Math.atan2(nas[2], nas[0]);
  const table = (f: (q: number) => V3, n = 240) => { const c = [0]; let a = f(0); for (let i = 1; i <= n; i++) { const b = f(i / n); c.push(c[i - 1]! + len(sub(b, a))); a = b; } return (q: number) => { const x = Math.max(0, Math.min(1, q)) * n, i = Math.min(n - 1, Math.floor(x)); return (c[i]! + (c[i + 1]! - c[i]!) * (x - i)) / c[n]!; }; };
  const sag = table((q) => ray(b0 + q * (Math.PI - b0), 0)), cor = new Map<number, (q: number) => number>();
  return (p: V3) => { const b = Math.atan2(p[2], p[0]), t = Math.atan2(p[1], Math.hypot(p[0], p[2])), k = Math.round(b / (3 * RAD)); let c = cor.get(k); if (!c) cor.set(k, (c = table((q) => ray(k * 3 * RAD, (q - 0.5) * Math.PI)))); return { ap: sag((b - b0) / (Math.PI - b0)), lr: c(t / Math.PI + 0.5) }; };
}
const seated = (q: number) => { const p = pooledHead(q), h = new Head(p.L, p.B, p.H, p.p); return { h, pose: seat(SH, h).tiles, q }; };
const MED = seated(0.5), HEADS = [seated(0.15), MED, seated(0.85)];
const footOf = (p: V3, s: { h: Head; pose: Pose }): V3 => s.h.nearest(toHead(flip(p), s.pose)).foot as V3;
const ruler = rulers(MED.h), place = (t: T) => ruler(footOf(t.p, MED));
/** Numbering rule: a mirror pair, or a midline socket, is one step. Steps are numbered front to back by their nasion-inion fraction on the median head; the left socket of a pair comes before the right. */
const S34 = (() => {
  const u = RAW.map(place), steps = RAW.map((_, i) => i).filter((i) => RAW[i]!.p[1] <= 1e-6).sort((a, b) => u[a]!.ap - u[b]!.ap), order = steps.flatMap((i) => (RAW[i]!.mate === i ? [i] : [i, RAW[i]!.mate]));
  return order.map((r, k) => ({ id: k + 1, ...RAW[r]!, mate: order.indexOf(RAW[r]!.mate) + 1, ap: u[r]!.ap, lr: u[r]!.lr }));
})();
type Sock = (typeof S34)[number];
const N = S34.length, by = (id: number) => S34[id - 1]!, mid = (s: Sock) => s.mate === s.id;
/** Distance between two centres along the shell. */
const along = (a: Sock, b: Sock) => { const c = len(sub(a.p, b.p)), t = Math.acos(Math.min(1, dot(a.n, b.n))) / 2; return t < 1e-4 ? c : (c * t) / Math.sin(t); };
/** Neighbours: tiles side by side, less than a tile and a quarter apart along the shell (as the packing study). */
const NEAR = 1.25 * W, adj: boolean[][] = S34.map((a) => S34.map((b) => a !== b && along(a, b) < NEAR));

// ── 2. independent geometry check: own code, not pack-core's audit ───────────
const NOTCH = { z: 57, mid: -13, half: 20, ramp: 12 };
const shellEdge = (x: number) => { const e = edgeZ(H0, x), d = Math.abs(x - NOTCH.mid) - NOTCH.half; return d > NOTCH.ramp ? e : Math.max(e, NOTCH.z - (Math.max(0, d) / NOTCH.ramp) * (NOTCH.z - 30)); };
const ring = (t: { p: V3; n: V3; e: V3 }, h: number, n = 1): V3[] => { const b = cross(t.n, t.e), c = (k: number): V3 => { const a = (30 + 60 * k) * RAD; return add(add(t.p, t.e, R * Math.cos(a)), b, R * Math.sin(a)); }; return Array.from({ length: 6 * n }, (_, i) => { const k = Math.floor(i / n), f = (i % n) / n, p = add(c(k), sub(c(k + 1), c(k)), f), r = len(sub(p, t.p)), dome = h === 0 ? 87 - Math.sqrt(87 * 87 - r * r) : 0; return add(p, t.n, h - dome); }); };
function geometry() {
  const hull = S34.map((t) => [...ring(t, -4.13), ...ring(t, 17)]); let clear = Infinity, at = ""; // from the domed rim plus a 1 mm bezel in front, to 17 mm behind
  for (let i = 0; i < N; i++) for (let j = 0; j < i; j++) { if (len(sub(S34[i]!.p, S34[j]!.p)) > 60) continue; let best = -Infinity; // widest slab between the two bodies: a lower bound of the true distance
    const a = S34[i]!, b = S34[j]!, side = (t: Sock) => [0, 60, 120].map((k) => add(add([0, 0, 0], t.e, Math.cos(k * RAD)), cross(t.n, t.e), Math.sin(k * RAD))), ax: V3[] = [...side(a), ...side(b), a.n, b.n, sub(a.p, b.p)]; for (const x of side(a)) for (const y of side(b)) { const c = cross(cross(a.n, x), cross(b.n, y)); if (len(c) > 1e-3) ax.push(c); } for (const [t, o] of [[a, b], [b, a]] as const) for (const x of side(o)) ax.push(cross(t.n, cross(o.n, x))); const ed = (t: Sock) => side(t).map((x) => cross(t.n, x)); for (const [t, o] of [[a, b], [b, a]] as const) for (const x of ed(o)) ax.push(cross(t.n, x)); for (const x of ax) { if (len(x) < 1e-3) continue; const d = unit(x), A = hull[i]!.map((p) => dot(p, d)), B = hull[j]!.map((p) => dot(p, d)); best = Math.max(best, Math.min(...A) - Math.max(...B), Math.min(...B) - Math.max(...A)); }
    if (best < clear) { clear = best; at = `${b.id} and ${a.id}`; } }
  let vert = Infinity, close: number[] = [], rim = Infinity, off = 0, strip = 0, mirrorErr = 0; const over = (p: V3) => { let m = Infinity; for (let x = p[0] - 40; x <= p[0] + 40; x += 0.5) { const e = shellEdge(x); m = Math.min(m, Math.hypot(x - p[0], Math.max(0, -p[2] - e))); } return -p[2] < shellEdge(p[0]) ? -m : m; };
  for (const t of S34) { const f = H0.nearest(flip(t.p)), g = unit(H0.grad(...(f.foot as V3)) as V3); off = Math.max(off, Math.abs(f.d), Math.acos(Math.min(1, dot(g, flip(t.n)))) / RAD); const m = by(t.mate); mirrorErr = Math.max(mirrorErr, len(sub([m.p[0], -m.p[1], m.p[2]], t.p)));
    for (const q of ring(t, 0, 8)) { const d = over(q); rim = Math.min(rim, d); vert = Math.min(vert, -q[2] - shellEdge(q[0])); if (d < 4.9 && !close.includes(t.id)) close.push(t.id); if (Math.abs(q[1]) < 30 && Math.abs(q[0]) > 60 && -q[2] - shellEdge(q[0]) < 20) strip++; } }
  const cover = (s: { h: Head; pose: Pose }) => { let A = 0, c = 0; const surf = surfLike(); for (const q of scalp(s.h, 3000)) { A += q.w; const g = land(surf, s.h, q.p, s.pose); if (under(g.p) >= 0) c += q.w; } return rd((100 * c) / A); };
  const o = { bodyClearanceMmAtLeast: rd(clear, 2), tightestPair: at, lowestRimAboveEdgeStraightUpMm: rd(vert, 1), nearestRimToEdgeMm: rd(rim, 1), socketsNearerThan5Mm: close, rimPointsInsideFitStrips: strip, centreOffShellMmOrDeg: rd(off, 2), mirrorErrorMm: rd(mirrorErr, 3), scalpUnderTilePct: { small15th: cover(HEADS[0]!), median: cover(MED), large85th: cover(HEADS[2]!) } };
  must(N === 34 && clear > 0.95 && vert >= 4.9 && rim > 0 && strip === 0 && off < 0.3 && mirrorErr < 0.01, "geometry: " + JSON.stringify(o)); return o;
}
/** Just enough of a surface for pack-study's land(). */
function surfLike(): Surf { return { foot: (p: V3) => { const f = H0.nearest(flip(p)).foot as V3; return { p: flip(f), n: flip(unit(H0.grad(...f) as V3)) }; }, margin: (p: V3) => -p[2] - shellEdge(p[0]) } as unknown as Surf; }
const under = (p: V3): number => { for (const t of S34) if (len(sub(p, t.p)) < 32 && hexDist(t, W, p) <= 0) return t.id - 1; return -1; };

// ── 3. zones ─────────────────────────────────────────────────────────────────
const LOBES = ["Frontal", "Temporal", "Parietal", "Occipital"] as const, MOTOR = 0.4;
interface Foot { p: V3; w: number; tile: number }
const footprint = (s: { h: Head; pose: Pose }): Foot[] => { const surf = surfLike(); return scalp(s.h, 9000).map((q) => ({ p: q.p, w: q.w, tile: under(land(surf, s.h, q.p, s.pose).p) })); };
const FP = HEADS.map(footprint);
/** Method A: each scalp point belongs to the present zone file's nearest socket, so the present zone borders are carried over. A tile takes the lobe holding most of the scalp under it, counted with its mirror partner. */
function methodA(k: number) {
  const old = oldOnHead(HEADS[k]!.h), lobe = new Map<number, number>(); LOBES.forEach((n, i) => { for (const z of [`${n} Left`, `${n} Right`]) for (const id of OLD[z]!) lobe.set(id, i); }); const motor = new Set(OLD["Motor / SMA"]!), A = S34.map(() => [0, 0, 0, 0]), M = S34.map(() => 0);
  for (const q of FP[k]!) if (q.tile >= 0) { let m = Infinity, id = 0; for (const o of old) { const d = len(sub(o.p, q.p)); if (d < m) { m = d; id = o.id; } } A[q.tile]![lobe.get(id)!]! += q.w; if (motor.has(id)) M[q.tile]! += q.w; }
  return S34.map((s, i) => { const a = A[i]!.map((v, j) => v + A[s.mate - 1]![j]!), t = sum(a) || 1, l = a.indexOf(Math.max(...a)); return { lobe: l, share: a[l]! / t, motor: (M[i]! + M[s.mate - 1]!) / t }; });
}
/** Method B, independent of the zone file's sockets: the nearest of the 21 sites of the 10-20 system names the region (F and Fp frontal, T temporal, P parietal, O occipital); the central sites are split at the 50 % line. */
const SITE = HEADS.map((s) => sites21(s.h));
function methodB(k: number) {
  const r = rulers(HEADS[k]!.h), lobeOf = (n: string, ap: number) => (/^F/.test(n) ? 0 : /^T|^P7|^P8/.test(n) ? 1 : /^O/.test(n) ? 3 : /^P/.test(n) ? 2 : ap < 0.5 ? 0 : 2), A = S34.map(() => [0, 0, 0, 0]);
  for (const q of FP[k]!) if (q.tile >= 0) { const n = Object.entries(SITE[k]!).map(([s, p]) => ({ s, d: len(sub(p, q.p)) })).sort((a, b) => a.d - b.d)[0]!.s; A[q.tile]![lobeOf(n, r(q.p).ap)]! += q.w; }
  return S34.map((s, i) => { const a = A[i]!.map((v, j) => v + A[s.mate - 1]![j]!), l = a.indexOf(Math.max(...a)); return { lobe: l, share: a[l]! / (sum(a) || 1) }; });
}
/**
 * The rule used, taken from 00-zones.npps itself and applied to the tile's centre on the median head: up to 50 % of the nasion-inion arc is frontal, 50 to 80 % parietal, beyond 80 % occipital;
 * temporal is the outermost tile of the 35 to 78.5 % band (the file writes T5/P5 as 78 %), here one less than TEMPORAL of the ear-to-ear arc from an ear. One lobe a tile, so that a front block and a back block never name the same socket.
 */
const TEMPORAL = 0.22;
const centreLobe = (ap: number, lr: number) => (Math.min(lr, 1 - lr) < TEMPORAL && ap >= 0.35 && ap <= 0.785 ? 1 : ap <= 0.5 ? 0 : ap <= 0.8 ? 2 : 3);
/** Motor / SMA: sockets whose footprint takes at least MOTOR of its scalp from the present zone, plus the frontal midline socket nearest to it, because the zone's own text asks for "a midline site". */
const ZA = HEADS.map((_, k) => methodA(k)), ZB = HEADS.map((_, k) => methodB(k)), ZC = HEADS.map((s) => { const r = rulers(s.h); return S34.map((t) => { const u = r(footOf(t.p, s)); return centreLobe(u.ap, u.lr); }); });
const midMotor = S34.filter((s) => mid(s) && ZC[1]![s.id - 1] === 0).sort((a, b) => ZA[1]![b.id - 1]!.motor - ZA[1]![a.id - 1]!.motor)[0]!.id;
const nearest = (s: Sock) => { const f = footOf(s.p, MED); return Object.entries(SITE[1]!).map(([k, p]) => ({ k, d: len(sub(p, f)) })).sort((a, b) => a.d - b.d)[0]!; };
const SOCK = S34.map((s, i) => {
  const l = ZC[1]![i]!, a = ZA[1]![i]!, side = mid(s) ? "midline" : s.p[1] < 0 ? "left" : "right", n = LOBES[l]!, z = (mid(s) ? ["Left", "Right"] : [side === "left" ? "Left" : "Right"]).map((x) => `${n} ${x}`); z.push("All");
  if (l === 0) z.push("Frontal"); if (l !== 3) z.push("Vault (excl. Occipital)"); if (l === 0 && !mid(s)) z.push(`Frontal ${side === "left" ? "Left" : "Right"} (excl. midline)`); if (a.motor >= MOTOR || s.id === midMotor) z.push("Motor / SMA"); if (l >= 2) z.push("Posterior");
  const votes = [ZA[1]![i]!.lobe, ZB[1]![i]!.lobe, ZC[0]![i]!, ZC[2]![i]!], q = nearest(s);
  return { s, side, lobe: n, zones: z, footprintLobe: LOBES[ZA[1]![i]!.lobe]!, sitesLobe: LOBES[ZB[1]![i]!.lobe]!, share: a.share, motor: a.motor, agree: votes.filter((v) => v === l).length, others: [...new Set(votes.filter((v) => v !== l))].map((v) => LOBES[v]!), nearest1020: q.k, siteMm: q.d };
});
const NAMES = [...readFileSync(join(ROOT, "protocols/predefined/00-zones.npps"), "utf8").matchAll(/^zone "([^"]+)"/gm)].map((m) => m[1]!), ZONE: Record<string, number[]> = Object.fromEntries(NAMES.map((z) => [z, SOCK.filter((q) => q.zones.includes(z)).map((q) => q.s.id)]));
must(ZONE.All!.length === N && NAMES.every((z) => ZONE[z]!.length > 0), "a zone is empty"); must(new Set([...ZONE.Frontal!, ...ZONE.Posterior!, ...ZONE["Temporal Left"]!, ...ZONE["Temporal Right"]!]).size === N, "zones do not cover");

// ── 4. predefined protocols against the map ──────────────────────────────────
interface Prot { file: string; name: string; zones: string[]; need: number[]; clinician: boolean; smart: boolean; nm: number[]; peak: number; pads: string[]; padWhy: string; layers: string[]; eeg: boolean }
const DIR = join(ROOT, "protocols/predefined"), files = readdirSync(DIR).filter((f) => f.endsWith(".npps") && !f.startsWith("00-")).sort();
const PROT: Prot[] = files.map((f) => {
  const src = readFileSync(join(DIR, f), "utf8").split("\n").map((l) => l.replace(/#.*$/, "")).join("\n"), block = (k: string) => [...src.matchAll(new RegExp(`^    ${k} \\{([\\s\\S]*?)^    \\}`, "gm"))].map((m) => m[1]!), pbm = block("pbm_transcranial"), list = (b: string) => [...(b.match(/^\s*zones: \[([^\]]*)\]/m)?.[1] ?? "").matchAll(/"([^"]+)"/g)].map((m) => m[1]!);
  const zones = [...new Set(pbm.flatMap(list))]; for (const z of zones) must(!!ZONE[z], `${f}: unknown zone ${z}`); for (const b of pbm) must(list(b).length > 0 || /clinician_selected/.test(b), `${f}: a light block with no zone read`);
  const nm = [...new Set(pbm.map((b) => +(b.match(/wavelength: "(\d+)nm"/)?.[1] ?? 0)))], pairs = block("tdcs").flatMap((b) => [...b.matchAll(/\["(\w+)", "(\w+)"\]/g)].flatMap((m) => [m[1]!, m[2]!])), bes = block("bes_tacs").length > 0;
  return { file: f.replace(".npps", ""), name: src.match(/^(?:protocol|composite) "([^"]+)"/m)![1]!, zones, need: [...new Set(zones.flatMap((z) => ZONE[z]!))].sort((a, b) => a - b), clinician: pbm.some((b) => /clinician_selected/.test(b)), smart: nm.includes(1064), nm, peak: Math.max(0, ...pbm.map((b) => +(b.match(/irradiance: ([\d.]+)mW/)?.[1] ?? 0))), pads: [...new Set([...pairs, ...(bes ? ["F3", "F4"] : [])])], padWhy: [pairs.length ? "tDCS" : "", bes ? "BES" : ""].filter(Boolean).join(" and "), layers: [...src.matchAll(/^    layer "([^"]+)"/gm)].map((m) => m[1]!), eeg: block("eeg_neurofeedback").length > 0 };
});
for (const c of PROT.filter((p) => p.layers.length)) for (const l of c.layers) { const m = PROT.find((p) => p.name === l); if (!m) { must(false, `${c.file}: layer ${l} not found`); continue; } c.need = [...new Set([...c.need, ...m.need])].sort((a, b) => a - b); c.zones = [...new Set([...c.zones, ...m.zones])]; c.smart ||= m.smart; c.pads = [...new Set([...c.pads, ...m.pads])]; c.padWhy ||= m.padWhy; c.peak = Math.max(c.peak, m.peak); c.eeg ||= m.eeg; }
const LIGHT = PROT.filter((p) => p.need.length || p.clinician), SINGLE = LIGHT.filter((p) => !p.layers.length), COMP = LIGHT.filter((p) => p.layers.length), WHOLE = SINGLE.filter((p) => p.zones.some((z) => z === "All" || z.startsWith("Vault")));
/** The project's own rule: every named socket holds a tile with that light, or nothing is lit (REQ-FWHUB-32, SWR-TC-05 (c)). */
const runs = (p: Prot, fit: Set<number>) => p.need.every((i) => fit.has(i));

// ── 5. which sockets to fill ─────────────────────────────────────────────────
const UNITS = S34.filter((s) => s.id <= s.mate).map((s) => (mid(s) ? [s.id] : [s.id, s.mate])), POP = (x: number) => { let n = 0; while (x) { x &= x - 1; n++; } return n; };
const maskOf = (ids: number[]) => UNITS.reduce((m, u, k) => (u.some((i) => ids.includes(i)) ? m | (1 << k) : m), 0), idsOf = (m: number) => UNITS.flatMap((u, k) => (m & (1 << k) ? u : [])).sort((a, b) => a - b);
/** Largest set of sockets no two of which are neighbours: how many tiles can be lit without two side by side. */
function apart(ids: number[]): number[] { let best: number[] = []; const go = (left: number[], got: number[]) => { if (got.length + left.length <= best.length) return; if (!left.length) { best = got; return; } const deg = (i: number) => left.filter((j) => adj[i - 1]![j - 1]).length, v = [...left].sort((a, b) => deg(b) - deg(a))[0]!; go(left.filter((j) => j !== v && !adj[v - 1]![j - 1]), [...got, v]); if (deg(v)) go(left.filter((j) => j !== v), got); }; go(ids, []); return best.sort((a, b) => a - b); }
/** Farthest any empty socket is from a filled one, along the shell. */
const farthest = (fit: number[]) => Math.max(0, ...S34.filter((s) => !fit.includes(s.id)).map((s) => Math.min(...fit.map((i) => along(s, by(i))))));
const wants = SINGLE.filter((p) => !p.clinician), wantMask = wants.map((p) => maskOf(p.need)), midMask = maskOf(S34.filter(mid).map((s) => s.id)), size = UNITS.map((u) => u.length);
/** Every left-right even fit of n tiles, scored: protocols runnable without a move, then midline sockets filled, then tiles that can be lit with no two side by side. */
function bestFits(n: number) {
  let top: number[] = [], key = -1, seen = 0; for (let m = 0; m < 1 << UNITS.length; m++) { let c = 0; for (let k = 0; k < size.length; k++) if (m & (1 << k)) c += size[k]!; if (c !== n) continue; seen++; let r = 0; for (const w of wantMask) if ((w & ~m) === 0) r++; const v = r * 10 + POP(m & midMask); if (v > key) { key = v; top = [m]; } else if (v === key) top.push(m); }
  const l = top.map((m) => ({ ids: idsOf(m), a: apart(idsOf(m)).length })).sort((a, b) => b.a - a.a || farthest(a.ids) - farthest(b.ids)); return { tried: seen, tied: top.length, ids: l[0]!.ids };
}
const B20 = bestFits(20), FIT20 = B20.ids;
const evenFit = (n: number) => { // most even spread: remove, one step at a time, the pair or midline socket whose loss leaves the smallest hole
  let f = S34.map((s) => s.id); while (f.length > n) { const u = UNITS.filter((x) => x.every((i) => f.includes(i)) && f.length - x.length >= n && (f.length - x.length !== n + 1 || UNITS.some((y) => y.length === 1 && y !== x && f.includes(y[0]!)))).map((x) => { const g = f.filter((i) => !x.includes(i)); return { g, v: farthest(g) * 100 + sum(S34.filter((s) => !g.includes(s.id)).map((s) => Math.min(...g.map((i) => along(s, by(i)))))) }; }).sort((a, b) => a.v - b.v)[0]!; f = u.g; } return f; };
const POST20 = [...new Set([...ZONE.Posterior!, ...ZONE["Temporal Left"]!, ...ZONE["Temporal Right"]!])].sort((a, b) => a - b);
const report = (name: string, ids: number[]) => { const f = new Set(ids), ok = wants.filter((p) => runs(p, f)); return { name, tiles: ids.length, sockets: ids, midline: ids.filter((i) => mid(by(i))).length, runsNow: ok.map((p) => p.file), runsAfterMoving: wants.filter((p) => !ok.includes(p) && p.need.length <= ids.length).map((p) => p.file), cannotRun: [...wants, ...COMP].filter((p) => p.need.length > ids.length).map((p) => p.file), litApart: apart(ids).length, largestStepToAFilledSocketMm: rd(farthest(ids), 0) }; };
const FITS = [report("Recommended 20: front, sides, crown and back midline", FIT20), report("Back 20: posterior and sides", POST20), report("Even 20: spread over the whole head", evenFit(20))], SENS = [report("18", bestFits(18).ids), report("24", bestFits(24).ids)];
const F20 = new Set(FIT20), REFUSED = [...wants, ...COMP].filter((p) => !runs(p, F20)).map((p) => ({ file: p.file, name: p.name, zones: p.zones, need: p.need.length, missing: p.need.filter((i) => !F20.has(i)), extraIfNothingMoves: p.need.filter((i) => !F20.has(i)).length, extraIfTilesMove: Math.max(0, p.need.length - 20) })).sort((a, b) => a.extraIfTilesMove - b.extraIfTilesMove || a.extraIfNothingMoves - b.extraIfNothingMoves);
/** Steps: extra tiles bought and moved freely, and what each step adds. */
const STEPS = [...new Set(REFUSED.map((r) => r.extraIfTilesMove))].map((x) => ({ extra: x, total: 20 + x, adds: REFUSED.filter((r) => r.extraIfTilesMove === x).map((r) => r.file) }));

// ── 6. tile mix ──────────────────────────────────────────────────────────────
/** Full-drive light of a T1-C tile's 660 and 808 nm channels, 30 emitters against 45 on T1-A: NP-HW-HEXTILE-001 §4.3.2. Design target. */
const T1C_660 = 269, MIX = { smartProtocols: SINGLE.filter((p) => p.smart).map((p) => ({ file: p.file, sockets: p.need, asksMwCm2: p.peak, tileGivesMwCm2: 28 })), tooBrightForT1C: SINGLE.filter((p) => !p.smart && p.peak > T1C_660).map((p) => ({ file: p.file, asksMwCm2: p.peak })), okOnT1C: SINGLE.filter((p) => !p.smart && p.peak <= T1C_660).map((p) => p.file) };

// ── 7. controller boards ─────────────────────────────────────────────────────
type P2 = [number, number]; const MAIN: P2 = [30, 18], SMALL: P2 = [14, 10], BACK = 17, POST = 8.5, FIELD_GAP = 13, FOFF = 12, FW = 24, FH = 8;
const rot = (a: V3, b: V3) => (v: V3): V3 => { const c = dot(a, b), k = cross(a, b), s = len(k); if (s < 1e-9) return v; const u = unit(k); return add(add([v[0] * c, v[1] * c, v[2] * c], cross(u, v), s), u, dot(u, v) * (1 - c)); };
/** The group laid flat on the surface 17 mm behind the light face: centres, and the direction of a flat side. */
function flat(g: number[]) { const T = g.map(by), q = T.map((t) => add(t.p, t.n, BACK)), n = unit(T.reduce((a, t) => add(a, t.n), [0, 0, 0] as V3)), m = q.reduce((a, p) => add(a, p, 1 / q.length), [0, 0, 0] as V3), ux = unit(add([0, 0, 1], n, -n[2])), uy = cross(n, ux); return T.map((t, k) => { const v = sub(q[k]!, m), h = Math.acos(Math.min(1, dot(n, t.n))) / 2, a = dot(v, ux), w = dot(v, uy), l = Math.hypot(a, w) || 1, arc = len(v) * (h < 1e-4 ? 1 : h / Math.sin(h)), e = rot(t.n, n)(t.e); return { c: [(a / l) * arc, (w / l) * arc] as P2, a: Math.atan2(dot(e, uy), dot(e, ux)) }; }); }
/** Smallest circle radius holding all the socket centres: no board position can do better. */
function circle(c: P2[]) { let x = 0, y = 0; for (let i = 0; i < 400; i++) { const f = c.reduce((a, b) => (Math.hypot(a[0] - x, a[1] - y) > Math.hypot(b[0] - x, b[1] - y) ? a : b)), k = 0.5 / (i / 4 + 1); x += (f[0] - x) * k; y += (f[1] - y) * k; } return Math.max(...c.map((p) => Math.hypot(p[0] - x, p[1] - y))); }
const inside = (p: P2, c: P2, a: number) => { let m = -Infinity; for (let k = 0; k < 6; k++) m = Math.max(m, (p[0] - c[0]) * Math.cos(a + 60 * k * RAD) + (p[1] - c[1]) * Math.sin(a + 60 * k * RAD)); return m - W / 2; };
const PLACED = new Map<string, any>();
/** Parts area w x h placed clear of the posts and contact fields, each field turned to the best of its six directions, so that the farthest contact is as near as it can be. Straight lines on the flat layout, from the middle of the parts area. */
function placeParts(g: number[], w: number, h: number) {
  const key = g.join() + `:${w}x${h}`, hit = PLACED.get(key); if (hit) return hit; const f = flat(g), ext = Math.max(...f.map((s) => Math.hypot(...s.c))) + 5; let best = { reach: Infinity, centre: Infinity };
  const fields = f.map((s) => [0, 1, 2, 3, 4, 5].map((k) => { const a = s.a + k * 60 * RAD, c = Math.cos(a), n = Math.sin(a), at = (u: number, v: number): P2 => [s.c[0] + c * u - n * v, s.c[1] + n * u + c * v]; return { box: [-12, -6, 0, 6, 12].flatMap((v) => [at(FOFF - FH / 2, v), at(FOFF + FH / 2, v)]), ends: [at(FOFF - FH / 2, -FW / 2), at(FOFF - FH / 2, FW / 2), at(FOFF + FH / 2, -FW / 2), at(FOFF + FH / 2, FW / 2)] }; }));
  const spots: { x: number; y: number; r: number }[] = []; for (let x = -ext; x <= ext; x += 1) for (let y = -ext; y <= ext; y += 1) spots.push({ x, y, r: Math.max(...f.map((s) => Math.hypot(s.c[0] - x, s.c[1] - y))) }); spots.sort((a, b) => a.r - b.r);
  for (const { x, y, r } of spots) { if (r - 4 > best.reach) break; for (let a = 0; a < 180; a += 15) { const c = Math.cos(a * RAD), n = Math.sin(a * RAD), dist = (p: P2) => { const u = c * (p[0] - x) + n * (p[1] - y), v = -n * (p[0] - x) + c * (p[1] - y); return Math.hypot(Math.max(0, Math.abs(u) - w / 2), Math.max(0, Math.abs(v) - h / 2)); };
    if (f.some((s) => dist(s.c) < POST)) continue; const own = [[1, 1], [1, -1], [-1, 1], [-1, -1], [1, 0], [-1, 0], [0, 1], [0, -1]].map(([u, v]) => [x + (c * u! * w) / 2 - (n * v! * h) / 2, y + (n * u! * w) / 2 + (c * v! * h) / 2] as P2); if (!own.every((p) => f.some((s) => inside(p, s.c, s.a) <= 5))) continue;
    let far = 0; for (const fs of fields) { let m = Infinity; for (const q of fs) { const e = Math.max(...q.ends.map((p) => Math.hypot(p[0] - x, p[1] - y))); if (e < m && q.box.every((p) => dist(p) >= FIELD_GAP)) m = e; } far = Math.max(far, m); if (far >= best.reach) break; } if (far < best.reach) best = { reach: far, centre: r }; } }
  PLACED.set(key, best); return best;
}
/** Connected groups of 3 to 7 neighbours. */
const GROUPS = (() => { const o = new Map<string, { g: number[]; r: number }>(); let lvl = new Map<string, number[]>(S34.map((s) => [String(s.id), [s.id]])); for (let n = 2; n <= 7; n++) { const nx = new Map<string, number[]>(); for (const g of lvl.values()) { const N1 = new Set<number>(); for (const i of g) adj[i - 1]!.forEach((x, j) => { if (x && !g.includes(j + 1)) N1.add(j + 1); }); for (const j of N1) { const h = [...g, j].sort((a, b) => a - b), k = h.join(); if (!nx.has(k)) nx.set(k, h); } } for (const [k, g] of nx) { const r = circle(flat(g).map((s) => s.c)); if (r > 56) { nx.delete(k); continue; } if (n >= 3) o.set(k, { g, r }); } lvl = nx; } return [...o.values()]; })();
/** Searches stopped before they were complete: a "no" there is not proven. */
const CUT: string[] = [];
/** Ways to share the sockets among at most `cap` boards on which the farthest contact is at most `lim` from the parts area; left-right even, or free. */
function partitions(cap: number, lim: number, stop: number, even = true, area: P2 = MAIN) {
  const twin = (g: number[]) => g.map((i) => by(i).mate).sort((a, b) => a - b), big = (g: number[]) => g.reduce((m, i) => m | (1n << BigInt(i)), 0n), opts = GROUPS.map((x) => ({ g: x.g, r: placeParts(x.g, ...area).reach })).filter((x) => x.r <= lim).flatMap((x) => { if (!even) return [{ gs: [x.g], m: big(x.g), r: x.r }]; const t = twin(x.g), a = big(x.g), b = big(t); return a === b ? [{ gs: [x.g], m: a, r: x.r }] : a & b ? [] : a < b ? [{ gs: [x.g, t], m: a | b, r: x.r }] : []; }), at = S34.map((s) => opts.filter((o) => o.m & (1n << BigInt(s.id))).sort((a, b) => a.r - b.r)), all = S34.reduce((m, s) => m | (1n << BigInt(s.id)), 0n), out: number[][][] = []; let steps = 0;
  const go = (m: bigint, gs: number[][]) => { if (out.length >= stop || steps > 3e5) return; steps++; if (m === all) { out.push(gs); return; } let left = 0; for (const s of S34) if (!(m & (1n << BigInt(s.id)))) left++; if (left > (cap - gs.length) * 7) return; let pick = -1, few = Infinity; for (const s of S34) if (!(m & (1n << BigInt(s.id)))) { let c = 0; for (const o of at[s.id - 1]!) if (!(o.m & m) && gs.length + o.gs.length <= cap) c++; if (c < few) { few = c; pick = s.id; } } if (!few) return; for (const o of at[pick - 1]!) if (!(o.m & m) && gs.length + o.gs.length <= cap) go(m | o.m, [...gs, ...o.gs]); }; go(0n, []); if (!out.length && steps > 3e5) CUT.push(`${cap} boards, ${lim} mm, ${even ? "even" : "free"}`); return out;
}
function boards() {
  const idOf = new Map(S34.map((s) => [s.stored, s.id])), stored: number[][] = JSON.parse(readFileSync(join(HERE, "../checks/weight/weight.json"), "utf8")).repacked.layout.boards.map((b: number[]) => b.map((i) => idOf.get(i + 1)!).sort((a: number, c: number) => a - c));
  const row = (g: number[]) => { const a = placeParts(g, ...MAIN), b = placeParts(g, ...SMALL); return { sockets: g, tiles: g.length, bestToSocketCentreMm: rd(circle(flat(g).map((s) => s.c)), 0), partsAreaToFarthestContactMm: a.reach < 1e9 ? rd(a.reach, 0) : null, smallAnalogueAreaMm: b.reach < 1e9 ? rd(b.reach, 0) : null }; };
  const least = (cap: number, even: boolean, area: P2) => { for (let l = 40; l <= 64; l += 1) if (partitions(cap, l, 1, even, area).length) return l; return null; }, wide = (even: boolean, area: P2) => Object.fromEntries([6, 7, 8, 9, 10].map((c) => [c, least(c, even, area)]));
  const L = { evenMainArea: wide(true, MAIN), freeMainArea: wide(false, MAIN), evenSmallArea: wide(true, SMALL) }, found = partitions(7, L.evenMainArea[7]!, 4000), cost = (gs: number[][]) => sum(gs.map((g) => placeParts(g, ...MAIN).reach ** 2)), best = found.sort((x, y) => cost(x) - cost(y))[0]!;
  const order = [...best].sort((a, b) => Math.min(...a) - Math.min(...b)); must(order.flat().length === N && new Set(order.flat()).size === N && order.length <= 7, "boards do not cover"); return { ruleMm: 50, leastWorstReachMmByBoardCount: L, tried: found.length, present: stored.map(row), proposed: order.map(row) };
}

// ── 8. pads and electrode sites ──────────────────────────────────────────────
/** 25 cm2 is TES_PAD_AREA_CM2 of hardware/profiles/hw-v1.json. No document sets the outline, so a round pad of that area is assumed. */
const PAD_R = Math.sqrt(2500 / Math.PI), alias = (s: string) => ({ T3: "T7", T4: "T8" })[s] ?? s, SITES9 = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"], LS = surfLike();
const tileArea = HEADS.map((_, k) => S34.map((s) => sum(FP[k]!.filter((q) => q.tile === s.id - 1).map((q) => q.w))));
const covered = (site: string, k: number) => { const c = SITE[k]![alias(site)]!, a = S34.map(() => 0); for (const q of FP[k]!) if (q.tile >= 0 && len(sub(q.p, c)) <= PAD_R) a[q.tile]! += q.w; return a.map((v, i) => (100 * v) / tileArea[k]![i]!); };
/** Share of a tile's scalp a pad covers, worst of the three heads; under 2 % is grid noise. */
const blocks = (site: string) => { const c = HEADS.map((_, k) => covered(site, k)); return S34.map((s, i) => ({ id: s.id, pct: rd(Math.max(...c.map((v) => v[i]!)), 0) })).filter((x) => x.pct >= 2).sort((a, b) => b.pct - a.pct); };
const siteOnShell = (site: string, k = 1) => land(LS, HEADS[k]!.h, SITE[k]![alias(site)]!, HEADS[k]!.pose).p, toEdge = (p: V3) => S34.filter((s) => len(sub(p, s.p)) < 60).map((s) => ({ id: s.id, d: hexDist(s, W, p) })).sort((a, b) => a.d - b.d)[0]!;
const ELECTRODES = SITES9.map((s) => { const d = HEADS.map((_, k) => toEdge(siteOnShell(s, k))); return { site: s, nearestTile: d[1]!.id, mmFromTileEdge: d.map((x) => rd(x.d, 0)), tileOver: d[1]!.d < 0 }; });
const PADSITES = [...new Set(PROT.flatMap((p) => p.pads))].sort(), PADS = PADSITES.map((s) => ({ site: s, known: !!SITE[1]![alias(s)], tiles: SITE[1]![alias(s)] ? blocks(s) : [] })), TOGETHER = PROT.filter((p) => p.pads.length && (p.need.length || p.clinician)).map((p) => ({ file: p.file, pads: p.pads, kind: p.padWhy, blocked: [...new Set(p.pads.flatMap((s) => PADS.find((x) => x.site === s)!.tiles.map((t) => t.id)))].filter((i) => p.need.includes(i)).sort((a, b) => a - b), needs: p.need.length }));

// ── 9. outputs ───────────────────────────────────────────────────────────────
const G = geometry(), BD = boards(), boardOf = (id: number) => "ABCDEFG"[BD.proposed.findIndex((b) => b.sockets.includes(id))]!; must(!CUT.length, "a board search was cut short: " + CUT.join("; "));
const map = {
  _generator: "hardware/design/layout34/layout34.ts",
  _note: "DRAFT for review. Not registered with any app, compiler or firmware; no protocol may be compiled against it. Positions are calculated for the one-shell large helmet and unmeasured. Tile ids are NOT those of np_socket_map_v1.json.",
  _basis: "Positions: hardware/design/checks/weight/weight.json, field repacked. Zones: the borders written in protocols/predefined/00-zones.npps applied to each tile centre on the median modelled adult.",
  _coordinateBasis: "Centre of the light face on the shell's inner face, mm, +x forward, +y right, +z DOWN, origin midway between the ear canals. x and y are the same divided by the shell's half length and half width.",
  socketCount: N, numberingBase: 1, socketIdMin: 1, socketIdMax: N, numberingRule: "Front to back by nasion-inion fraction on the median head; a mirror pair is one step, left before right.",
  geometry: { moduleWidthMm: W, interTileGapMm: 1, rimToEdgeStraightUpMm: 5, earNotch: { heightAboveDatumMm: 57, widthMm: 40, centreXMm: -13, rampMm: 12 } }, shellSemiAxesMm: { a: rd(H0.a), b: rd(H0.b), cUp: rd(H0.zg) }, coordinateFrame: "hardware/np_socket_map_v1.json", standardFit: FIT20,
  zones: ZONE,
  sockets: SOCK.map((q) => ({ id: q.s.id, side: q.side, mirrorOf: q.s.mate, x: rd(q.s.p[0] / H0.a, 4), y: rd(q.s.p[1] / H0.b, 4), xMm: rd(q.s.p[0], 2), yMm: rd(q.s.p[1], 2), zMm: rd(q.s.p[2], 2), normal: q.s.n.map((v) => rd(v, 5)), flatDirection: q.s.e.map((v) => rd(v, 5)), frontToBackPct: rd(100 * q.s.ap, 1), leftToRightPct: rd(100 * q.s.lr, 1), nearest1020: q.nearest1020, siteDistanceMm: rd(q.siteMm, 0), lobe: q.lobe, zones: q.zones, checksAgreeing: `${q.agree} of 4`, alsoRead: q.others, motorSharePct: rd(100 * q.motor, 0), board: boardOf(q.s.id), standardFit: F20.has(q.s.id) })),
};
const json = { _generator: "hardware/design/layout34/layout34.ts", status: "Calculated on modelled adults; nothing measured. Tile presence only.", geometry: G, zoneCounts: Object.fromEntries(NAMES.map((z) => [z, ZONE[z]!.length])), zoneRule: { temporalWithinOfEar: TEMPORAL, motorFootprintShare: MOTOR }, protocols: PROT.filter((p) => p.need.length || p.clinician).map((p) => ({ file: p.file, zones: p.zones, sockets: p.need.length, clinicianPicksSites: p.clinician, nm: p.nm, at34: p.clinician ? "depends on sites picked" : "tiles present", at20: p.clinician ? "depends on sites picked" : runs(p, F20) ? "tiles present" : p.need.length <= 20 ? "move tiles" : "refused" })), wholeHeadFiles: WHOLE.map((p) => p.file), standard20: { sockets: FIT20, evenFitsTried: B20.tried, equalBest: B20.tied, litApart: apart(FIT20) }, alternatives: FITS, sensitivity: SENS, refusedAt20: REFUSED, steps: STEPS, tileMix: MIX, boards: BD, electrodes: ELECTRODES, pads: PADS, padsWithLight: TOGETHER };

function svg() {
  const HUE: Record<string, [string, string]> = { Frontal: ["#2f6fb3", "#dbe8f5"], Temporal: ["#b3541e", "#f8e3d6"], Parietal: ["#2d7d46", "#dcefe2"], Occipital: ["#7a3f98", "#eee0f4"] }, K = 1.9, o: string[] = [], T = (x: number, y: number, s: string, z = 13, extra = "") => o.push(`<text x="${rd(x)}" y="${rd(y)}" font-size="${z}" ${extra}>${s}</text>`);
  const VIEWS: { name: string; cx: number; cy: number; f: (p: V3) => P2; dir: V3; min: number; sites: string[] }[] = [
    { name: "Top (front of the head at the top)", cx: 340, cy: 345, f: (p) => [p[1], -p[0]], dir: [0, 0, -1], min: 0.3, sites: ["F3", "F4", "C3", "C4", "P3", "P4"] },
    { name: "Left side (front to the left)", cx: 930, cy: 400, f: (p) => [-p[0], p[2]], dir: [0, -1, 0], min: 0.2, sites: ["Fp1", "F3", "C3", "P3", "F7", "T7"] },
    { name: "Right side (front to the right)", cx: 1500, cy: 400, f: (p) => [p[0], p[2]], dir: [0, 1, 0], min: 0.2, sites: ["Fp2", "F4", "C4", "P4", "F8", "T8"] }];
  for (const v of VIEWS) {
    const X = (p: V3): P2 => { const [a, b] = v.f(p); return [v.cx + a * K, v.cy + b * K]; }, path = (q: V3[]) => q.map((p) => X(p).map((n) => rd(n)).join(",")).join(" "); T(v.cx, 92, v.name, 17, 'text-anchor="middle" font-weight="600"');
    if (v.dir[2]) { const e: V3[] = []; for (let a = 0; a < 360; a += 4) { const c = Math.cos(a * RAD), s = Math.sin(a * RAD); let far: V3 = [0, 0, 0]; for (let el = -30; el < 90; el += 3) { const p = H0.ray([c * Math.cos(el * RAD), s * Math.cos(el * RAD), Math.sin(el * RAD)], 0) as V3; if (p[2] >= shellEdge(p[0]) && Math.hypot(p[0], p[1]) > Math.hypot(far[0], far[1])) far = p; } e.push(flip(far)); } o.push(`<polygon points="${path(e)}" fill="#fafafa" stroke="#888" stroke-width="1.5"/>`); T(v.cx, v.cy - 118 * K - 12, "FRONT", 12, 'text-anchor="middle" fill="#555"'); }
    else { const top: V3[] = [], low: V3[] = []; for (let b = -60; b <= 240; b += 1) { const p = H0.ray([Math.cos(b * RAD), 0, Math.sin(b * RAD)], 0) as V3; if (p[2] >= shellEdge(p[0])) top.push(flip(p)); } for (let x = top[0]![0]; x >= top[top.length - 1]![0]; x -= 1) low.push([x, 0, -shellEdge(x)]); o.push(`<polygon points="${path([...top, ...low.reverse()])}" fill="#fafafa" stroke="#888" stroke-width="1.5"/>`); T(...(X([NOTCH.mid, 0, -30]) as [number, number]), "ear notch", 12, 'text-anchor="middle" fill="#555"'); }
    for (const q of [...SOCK].sort((a, b) => dot(a.s.n, v.dir) - dot(b.s.n, v.dir))) { const facing = dot(q.s.n, v.dir); if (facing < v.min) continue; const on = F20.has(q.s.id), [dark, pale] = HUE[q.lobe]!, [x, y] = X(q.s.p); o.push(`<polygon points="${path(ring(q.s, 0))}" fill="${on ? dark : pale}" stroke="${dark}" stroke-width="${on ? 1.5 : 1.8}"${on ? "" : ' stroke-dasharray="5 3"'}/>`); const c = on ? "#fff" : "#222", thin = facing < 0.45; T(x, y + (thin ? 4 : 3), String(q.s.id), thin ? 12 : 17, `text-anchor="middle" font-weight="700" fill="${c}"`); if (!thin) T(x, y + 17, boardOf(q.s.id), 11, `text-anchor="middle" fill="${c}"`); }
    for (const s of v.sites) { const [x, y] = X(siteOnShell(s)); o.push(`<circle cx="${rd(x)}" cy="${rd(y)}" r="4" fill="#ffd23f" stroke="#222" stroke-width="1.2"/>`); const back = v.dir[2] ? /[48]$/.test(s) : v.dir[1] < 0 ? s === "C3" : s !== "C4"; T(back ? x - 6 : x + 6, y - 5, s, 12, (back ? 'text-anchor="end" ' : "") + 'font-weight="700" fill="#111" stroke="#fff" stroke-width="3" paint-order="stroke"'); }
  }
  let x = 40; const y = 590; for (const [l, [d]] of Object.entries(HUE)) { o.push(`<rect x="${x}" y="${y}" width="18" height="18" fill="${d}"/>`); T(x + 25, y + 14, l, 14); x += 120; }
  o.push(`<rect x="${x}" y="${y}" width="18" height="18" fill="#555"/>`); T(x + 25, y + 14, "filled: tile in the standard 20", 14); x += 255; o.push(`<rect x="${x}" y="${y}" width="18" height="18" fill="#eee" stroke="#555" stroke-width="1.8" stroke-dasharray="5 3"/>`); T(x + 25, y + 14, "pale, dashed: empty in the standard 20", 14); x += 310; o.push(`<circle cx="${x + 9}" cy="${y + 9}" r="4" fill="#ffd23f" stroke="#222"/>`); T(x + 20, y + 14, "10-20 site on a median modelled head, seen on the shell", 14);
  T(40, 40, "Draft map of the 34 tile sockets, one-shell large helmet", 23, 'font-weight="700"'); T(40, 63, "Number = socket. Letter = controller board, proposed. Calculated on modelled adults; not measured; not in use by any app.", 14, 'fill="#444"');
  T(40, 635, "Tiles are drawn as seen, so a tile that faces away looks narrow. Light spreads about 26 mm at the brain surface, so colours mark tiles and not borders on the brain.", 13, 'fill="#444"');
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1800 655" font-family="Arial, Helvetica, sans-serif" fill="#111"><rect width="1800" height="655" fill="#fff"/>\n${o.join("\n")}\n</svg>\n`;
}
const OUT: Record<string, string> = { "layout34.json": JSON.stringify(json, null, 1) + "\n", "np_socket_map_layout34.draft.json": JSON.stringify(map, null, 1) + "\n", "layout34-map.svg": svg() };
if (fail.length) { console.error("FAILED:\n" + fail.join("\n")); process.exit(1); }
let bad = 0; for (const [n, t] of Object.entries(OUT)) { const p = join(HERE, n); if (process.argv.includes("--check")) { let was = ""; try { was = readFileSync(p, "utf8"); } catch {} if (was !== t) { bad++; console.error(`${n} differs: run without --check`); } } else writeFileSync(p, t); }
if (bad) process.exit(1); console.log(`layout34: ${N} sockets, ${wants.filter((p) => runs(p, F20)).length} of ${wants.length} light protocols have their tiles at 20; ok`);
