/**
 * Geometry for the side modules and the back section: what each could cover of the brain-facing area of ../brain-cover. No command of its own; sides-back.ts writes the results.
 * FRAME (mm), as module-shape/geom.ts: +x forward, +y right, +z DOWN. "Height" is -z, above the shell's ear canals.
 * CALCULATED on the same three heads and the same inner face as brain-cover.md. Nothing is measured. Figures marked (J) are judgement.
 */
import { readFileSync } from "fs";
import { join } from "path";
import { CASES, extended, faces, H0, toHead, type V3 } from "../brain-cover/core";
import { bodyMargin, facesBrain, RIM } from "../brain-cover/target";
import { all, cross, dot, len, outlineDist, pack, place, RAD, rimOf, settle, shape, shellEdge, sub, type Mod, type Surf } from "../module-shape/geom";

export const S: Surf = extended(() => 1), HEX = shape("hexagon", 40), HEADS = ["small", "median", "large"] as const;
export type By = { small: number; median: number; large: number };
export const by = (f: (k: 0 | 1 | 2) => number): By => ({ small: f(0), median: f(1), large: f(2) });
export const MODS: Mod[] = JSON.parse(readFileSync(join(import.meta.dir, "../checks/weight/weight.json"), "utf8")).repacked.layout.sockets.map((k: any) => ({ p: k.p, n: k.n, e: k.e, b: cross(k.n, k.e) }));
export const RULES = {
  podWall: 5,          // side carrier: pocket wall, cover and air from the helmet's rim to the module's edge (J)
  joint: 12,           // from a module above the joint to one below it: 5 mm of rim on each side, as RULE.edge, and 2 mm of joint
  low: -15,            // lowest edge of a back section, from brain-cover.md section 4
  earBox: { back: -35, front: 7, top: 30, bottom: -34 }, // outer ear on the average head: brain-cover's box, with the ear 64 mm tall (headfit.ts)
};
/** Under one module's body, seen square to the face. */
export const under = (M: Mod[], p: V3, grow = 0) => M.some((m) => { const d = sub(p, m.p); return dot(d, d) < 900 && Math.abs(dot(d, m.n)) < 12 && outlineDist(HEX, dot(d, m.e), dot(d, m.b)) <= grow; });
export const area = (q: (i: number) => boolean) => S.samples.reduce((a, s, i) => a + (q(i) ? s.w : 0), 0);
/** For each head and sample: does the target rule hold, and is brain within 25 mm behind the outer ear? */
export const TARGET = HEADS.map((h) => S.samples.map((s) => facesBrain(s.p, h))), EAR = CASES.map((c) => S.samples.map((s) => faces(c, s.p, s.n) === "ear"));
export const targetCm2 = by((k) => area((i) => TARGET[k]![i]!)), now = S.samples.map((s) => under(MODS, s.p)), covered = by((k) => area((i) => TARGET[k]![i]! && now[i]!));

const lineDist = (L: V3[]) => (p: V3) => { const y = Math.abs(p[1]); let d = Infinity; for (let i = 1; i < L.length; i++) { const a = L[i - 1]!, e = sub(L[i]!, a), q = sub([p[0], y, p[2]], a), t = Math.max(0, Math.min(1, dot(q, e) / (dot(e, e) || 1))); d = Math.min(d, len([q[0] - t * e[0], q[1] - t * e[1], q[2] - t * e[2]])); } return d; };
/** Today's edge without the temple step, as a line, for the position in front of the ear. */
const OLD: V3[] = Array.from({ length: 181 }, (_, i) => { let e = 60; const at = (el: number) => S.foot([Math.cos(el * RAD) * Math.cos(i * RAD), Math.cos(el * RAD) * Math.sin(i * RAD), -H0.zg - Math.sin(el * RAD)]).p; while (e > -44 && -at(e)[2] >= shellEdge(at(e)[0])) e -= 0.25; return at(e); });
const dNew = lineDist(RIM), dOld = lineDist(OLD), inOld = (p: V3) => -p[2] >= shellEdge(p[0]);
/** mm outside the rim along the face; negative inside the helmet. */
const outside = { "new rim": (p: V3) => (bodyMargin(p) > 0 ? -1 : 1) * dNew(p), "today's edge": (p: V3) => (inOld(p) ? -1 : 1) * dOld(p) } as const;
export const inEar = (k: number, p: V3) => { const c = CASES[k]!, h = toHead(p, c.w.pose), x = h[0] / c.sx, z = h[2] / c.sz, E = RULES.earBox; return x > E.back && x < E.front && z < E.top && z > E.bottom; };
const EARMASK = HEADS.map((_, k) => S.samples.map((s) => inEar(k, s.p)));

export interface Spot { x: number; height: number; m: Mod; besideCm2: number; underEarCm2: number; earOverlapPct: number }
/** Best place for one side module of the given kind on one head: right side, whole body outside the rim, `touch` false: at most 2 % of it over the outer ear. */
export function spot(k: number, rim: keyof typeof outside, x: [number, number], touch: boolean, slack = 0): Spot | null {
  let best: Spot | null = null; const out = outside[rim], edge = rimOf(HEX, 5), near = S.samples.map((s, i) => ({ s, i })).filter(({ s }) => s.p[1] > 20 && -s.p[2] < 75 && s.p[0] > -110 && s.p[0] < 75);
  for (const { s } of near) { if (s.p[0] < x[0] || s.p[0] > x[1] || out(s.p) < 17 + slack || Math.round(s.p[0]) % 2 || Math.round(s.p[2]) % 2) continue;
    for (let a = 0; a < 60; a += 15) { const m = settle(S, s.p, [Math.cos(a * RAD), 0, Math.sin(a * RAD)]); if (edge.some(([u, v]) => out(place(m, u, v)) < RULES.podWall - 0.3)) continue;
      let b = 0, e = 0, o = 0; for (const q of near) { if (!under([m], q.s.p)) continue; if (EARMASK[k]![q.i]) o += q.s.w; if (TARGET[k]![q.i] && !now[q.i]) b += q.s.w; else if (EAR[k]![q.i]) e += q.s.w; }
      const pct = (100 * o) / HEX.cm2; if (!touch && pct > 2) continue; const v = b + (touch ? e : 0), w = best ? best.besideCm2 + (touch ? best.underEarCm2 : 0) : 0.05; if (v > w) best = { x: s.p[0], height: -s.p[2], m, besideCm2: b, underEarCm2: e, earOverlapPct: pct }; } }
  return best;
}
/** What a module fixed at one place covers on each head. */
export const fixedAt = (m: Mod) => by((k) => { let a = 0; S.samples.forEach((s, i) => { if (TARGET[k]![i] && !now[i] && under([m], s.p)) a += s.w; }); return a; });

// ── back section ─────────────────────────────────────────────────────────────────────────────────────────────────────
/** Sockets of today's layout that a joint across the back takes out. "low": the two lowest pairs. "high": also the two pairs above them, for a joint that runs higher. "none": all 34 stay and the section hangs below them. */
export const CUT = { none: [] as number[], low: MODS.map((_, i) => i).filter((i) => MODS[i]!.p[0] < -70 && -MODS[i]!.p[2] < 60), high: MODS.map((_, i) => i).filter((i) => MODS[i]!.p[0] < -45 && -MODS[i]!.p[2] < 90) };
export type Cut = keyof typeof CUT;
/** The joint, right side, from the ear notch to the middle of the back: 6 mm below the modules that stay, and never lower than today's rim. */
export const jointLine = (cut: Cut): V3[] => { const stay = MODS.filter((_, i) => !CUT[cut].includes(i)), raw = Array.from({ length: 31 }, (_, i) => { const a = (120 + 2 * i) * RAD; let h = 95, p: V3 = [0, 0, 0]; const at = (el: number) => S.foot([Math.cos(el) * Math.cos(a), Math.cos(el) * Math.sin(a), -H0.zg - Math.sin(el)]).p; for (let el = -44; el < 40; el += 0.5) { p = at(el * RAD); if (stay.some((m) => { const q = sub(p, m.p); return dot(q, q) < 1600 && outlineDist(HEX, dot(q, m.e), dot(q, m.b)) < 6; })) { h = -p[2]; break; } } return { a, h }; });
  return raw.map((r, i) => { const h = Math.min(...raw.slice(Math.max(0, i - 4), i + 5).map((q) => q.h)); let lo = -45 * RAD, hi = 85 * RAD; const at = (el: number) => S.foot([Math.cos(el) * Math.cos(r.a), Math.cos(el) * Math.sin(r.a), -H0.zg - Math.sin(el)]).p; for (let k = 0; k < 30; k++) { const m = (lo + hi) / 2; if (-at(m)[2] > h) hi = m; else lo = m; } return at(lo); }); };
const EARSIDE = -46; // the joint's upright ends run down just behind the ear notch, where the edge of today's rim starts
/** Room for modules in a section with this lower edge. `strip`: also keep the 60 mm wide place of the dial, plug and cable clear up to the given height. `keepRim`: leave today's rear rim where it is, 5 mm of section rim and 2 of joint below it. */
export function sectionSurf(low: number, cut: Cut, joint: number = RULES.joint, strip = 0, keepRim = false): Surf {
  const s = { ...S } as Surf, stay = MODS.filter((_, i) => !CUT[cut].includes(i));
  const gap = (p: V3) => { let d = 60; for (const m of stay) { const q = sub(p, m.p); if (dot(q, q) > 6400) continue; d = Math.min(d, outlineDist(HEX, dot(q, m.e), dot(q, m.b))); } return d; };
  s.margin = (p) => Math.min(-p[2] - low, gap(p) - joint + 5, (EARSIDE - p[0]) * 1.05, strip ? Math.max(Math.abs(p[1]) - 30, -p[2] - strip) + 5 : 99, keepRim ? 5 - 7 - bodyMargin(p) : 99);
  s.samples = S.samples.filter((q) => s.margin(q.p) > 0); s.areaCm2 = s.samples.reduce((a, q) => a + q.w, 0); return s;
}
/** Whole modules in the section: the best of several seeded packings, by the brain-facing area covered on the median and large heads together. */
export function section(low: number, cut: Cut, joint: number = RULES.joint, strip = 0, seeds = 3, keepRim = false) {
  const s = sectionSurf(low, cut, joint, strip, keepRim), stay = MODS.filter((_, i) => !CUT[cut].includes(i)), base = S.samples.map((q) => under(stay, q.p)); let best: { M: Mod[]; cov: By; v: number } | null = null;
  for (let seed = 1; seed <= seeds; seed++) { const M = all(pack(s, HEX, { seed, starts: 10, moves: 30 })), U = S.samples.map((q, i) => base[i]! || under(M, q.p)), cov = by((k) => area((i) => TARGET[k]![i]! && U[i]!)), v = cov.median + cov.large; if (!best || v > best.v) best = { M, cov, v }; }
  const { M, cov } = best!; return { low, cut, joint, strip, out: CUT[cut].length, modules: M.length, M, covered: cov, gain: by((k) => cov[HEADS[k]] - covered[HEADS[k]]), lowestBody: Math.min(...M.flatMap((m) => rimOf(HEX, 4).map(([u, v]) => -place(m, u, v)[2]))) };
}
/** A removable section with no thought of whole modules or of a joint: every point 5 mm above its lower edge that today's modules leave free, outside today's usable edge. */
export const sectionIdeal = (low: number) => by((k) => area((i) => { const p = S.samples[i]!.p; return TARGET[k]![i]! && p[0] < EARSIDE - 5 && -p[2] >= low + 5 && bodyMargin(p) < 5; }));
