/**
 * Light board of the 45 mm home module: where the LEDs sit, which string each is on, and the light at the skin. CALCULATED, nothing measured.
 * No command of its own: module.ts writes and checks the files. The light model is that of ../../tile/tile.ts: each LED is a point with intensity cos^m,
 * 2.59 mm behind the window's outer face; refraction, hair and reflections are left out. "Rated" is all the light divided by the 13.86 cm² light field.
 */
import { FIELD_HALF, G, inHex, KEYBOARD, mean, must, type P2, rd, S3, sum } from "./geometry";
export const Z_LED = G.window + G.ledGap + G.ledHigh - G.ledBase, BODY = 3.45, BODY_MAX = 3.58, PITCH = 4.39, REACH = FIELD_HALF - 17.5 + 16.97 - BODY / 2;
/** 0.5 = cos^m(half angle): 65° for the near-infrared part, 62.5° for the red one, both read from the datasheets by tile.md. */
export const M = { n: Math.log(0.5) / Math.log(Math.cos((65 * Math.PI) / 180)), r: Math.log(0.5) / Math.log(Math.cos((62.5 * Math.PI) / 180)) };
/** Rows run from left to right. The module's middle lies between three sites, which gives ten rows and 75 sites; with a site in the middle only 61 fit. */
export const SITES: P2[] = (() => { const v: P2[] = []; for (let j = -8; j <= 8; j++) for (let i = -12; i <= 12; i++) { const p: P2 = [(i + j / 2 + 0.5) * PITCH, ((j + 1 / 3) * PITCH * S3) / 2]; if (inHex(p, REACH + 0.002)) v.push(p); } return v.sort((a, b) => Math.hypot(...a) - Math.hypot(...b) || a[1] - b[1] || a[0] - b[0]); })();
must(SITES.length === 75, `75 sites, found ${SITES.length}`);
const near = (d: number, x: number) => Math.abs(d - x) < 0.01; must(near(Math.hypot(...SITES[0]!), PITCH / S3) && near(Math.hypot(...SITES[2]!), PITCH / S3), "the middle lies between three sites");

type Field = { pts: P2[]; inner: boolean[]; half: number }; const grid = (half: number, step = 1.25): Field => { const pts: P2[] = [], n = Math.ceil(half / 0.866 / step); for (let i = -n; i <= n; i++) for (let j = -n; j <= n; j++) { const p: P2 = [i * step, j * step]; if (inHex(p, half)) pts.push(p); } return { pts, inner: pts.map((p) => inHex(p, half - 3.5)), half }; };
const F45 = grid(FIELD_HALF), F40 = grid(17.5), SPOT: P2[] = [[0, 0], ...[0, 60, 120, 180, 240, 300].flatMap((d) => [0.75, 1.45].map((r) => [r * Math.cos((d * Math.PI) / 180), r * Math.sin((d * Math.PI) / 180)] as P2))]; // 3.5 mm circle
/** mW/cm² for each mW, from a source z mm away. */
const kern = (d2: number, z: number, m: number) => (((m + 1) / (2 * Math.PI)) * Math.pow(z / Math.sqrt(z * z + d2), m + 3) * 100) / (z * z);
export const GAPS = [1.0, 3.7, 7.9, 11.2]; // window face to skin: border touching, then least, average and greatest of ../../interfaces/radial-stack.md §2
/** Shares of the rated level. Even is least over most, 3.5 mm or more inside the edge of the light field. The spot is also tried right under every LED. */
export function light(sites: P2[], gap: number, m: number, small = false) { const f = small ? F40 : F45, area = (2 * S3 * f.half ** 2) / 100, k = area / sites.length, z = Z_LED + gap, at = (p: P2) => k * sum(sites.map((s) => mean(SPOT.map((a) => kern((p[0] + a[0] - s[0]) ** 2 + (p[1] + a[1] - s[1]) ** 2, z, m))))), E = f.pts.map(at), inn = E.filter((_, i) => f.inner[i]); return { gapMm: gap, average: rd(mean(E)), evenPct: rd((100 * Math.min(...inn)) / Math.max(...inn), 0), spot: rd(Math.max(...E, ...sites.map(at)), 3) }; }
export interface Plan { nir: number; red: number; perNir: number; perRed: number }
export const CHOSEN: Plan = { nir: 35, red: 36, perNir: 7, perRed: 12 };
/** Names each site: "n0".."n4" and "r0".."r2" are strings; PD the light sensors, NTC, CUT, "-" free. Swaps raise least over most of each colour at 1.0, 3.7 and 7.9 mm, and keep each string spread out, at a tenth of the weight. The start number is the best of 60 tried. */
export function assign(p: Plan, turns = 80000, seed0 = 395950): string[] {
  const n = SITES.length, lab: string[] = ["PD"]; for (let i = 0; i < p.nir; i++) lab.push(`n${Math.floor(i / p.perNir)}`); for (let i = 0; i < p.red; i++) lab.push(`r${Math.floor(i / p.perRed)}`); while (lab.length < n) lab.push("-");
  const pts = F45.pts.filter((_, i) => F45.inner[i] && i % 2 === 0), Q = pts.length, K = [1.0, 3.7, 7.9].map((g) => SITES.map((s) => Float64Array.from(pts, (q) => mean(SPOT.map((a) => kern((q[0] + a[0] - s[0]) ** 2 + (q[1] + a[1] - s[1]) ** 2, Z_LED + g, 0.85)))))), W = [0.4, 1, 0.8]; let seed = seed0; const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
  for (let i = n - 1; i > 1; i--) { const j = 1 + Math.floor(rnd() * i); [lab[i], lab[j]] = [lab[j]!, lab[i]!]; }
  // two free sites must lie within 9 mm of the middle, over the thick part of the plate, for the temperature sensor and the cutoff
  const inner = SITES.map((s, i) => (i && Math.hypot(...s) < 9 ? i : -1)).filter((i) => i > 0); for (let k = 0; k < 2; k++) if (inner.filter((i) => lab[i] === "-").length < 2) { const a = lab.findIndex((l, i) => l === "-" && !inner.includes(i)), b = inner.find((i) => lab[i] !== "-")!; if (a > 0) [lab[a], lab[b]] = [lab[b]!, lab[a]!]; }
  const names = [...new Set(lab)].filter((q) => /[nr]\d/.test(q)), keys = [...names, "n", "r"], F = new Map(keys.map((k) => [k, W.map(() => new Float64Array(Q))])), put = (l: string, i: number, s: number) => { if (F.has(l)) for (const k of [l, l[0]!]) F.get(k)!.forEach((f, w) => { const g = K[w]![i]!; for (let q = 0; q < Q; q++) f[q]! += s * g[q]!; }); }; lab.forEach((l, i) => put(l, i, 1));
  const un = (f: Float64Array) => { let a = 0, b = 0; for (let q = 0; q < Q; q++) { const x = f[q]!; a += x; b += x * x; } a /= Q; return b / Q / (a * a) - 1; }, ratio = (f: Float64Array) => { let a = 1e9, b = 0; for (let q = 0; q < Q; q++) { const x = f[q]!; if (x < a) a = x; if (x > b) b = x; } return Math.log(b / a); }, part = (k: string) => { const f = F.get(k)!; return k.length === 1 ? sum(W.map((w, i) => w * ratio(f[i]!))) : (0.1 / names.filter((q) => q[0] === k[0]).length) * un(f[1]!); }, C = new Map(keys.map((k) => [k, part(k)])); let c = sum([...C.values()]);
  for (let t = 0; t < turns; t++) { const i = 1 + Math.floor(rnd() * (n - 1)), j = 1 + Math.floor(rnd() * (n - 1)), a = lab[i]!, b = lab[j]!; if (a === b) continue; if (a === "-" || b === "-") { const free = inner.filter((q) => (q === i ? b : q === j ? a : lab[q]) === "-").length; if (free < 2) continue; }
    const swap = (x: string, y: string) => { put(x, i, -1); put(y, i, 1); put(y, j, -1); put(x, j, 1); }; swap(a, b); const ks = [...new Set([a, b].filter((l) => l !== "-").flatMap((l) => [l, l[0]!]))], was = ks.map((k) => C.get(k)!); ks.forEach((k) => C.set(k, part(k))); const d = sum([...C.values()]);
    if (d < c || rnd() < Math.exp((c - d) / (0.06 * (1 - t / turns) ** 2 + 1e-6))) { c = d; lab[i] = b; lab[j] = a; } else { swap(b, a); ks.forEach((k, q) => C.set(k, was[q]!)); } }
  const free = inner.filter((i) => lab[i] === "-"); lab[free[0]!] = "NTC"; lab[free[1]!] = "CUT"; return lab;
}
export const of = (lab: string[], c: "n" | "r", without = "") => SITES.filter((_, i) => new RegExp(`^${c}\\d`).test(lab[i]!) && lab[i] !== without);
/** Clearances of the pattern, mm. */
export const fit = { rowGapNominal: rd((PITCH * S3) / 2 - BODY), rowGapLargestBody: rd((PITCH * S3) / 2 - BODY_MAX), boardLeftAtCatch: rd(G.boardEdge - Math.max(...SITES.map((s) => Math.abs(s[1]))) - BODY / 2), boardLeftAtKey: rd(KEYBOARD - Math.max(...SITES.map((s) => s[0])) - BODY / 2) };
must(fit.rowGapLargestBody > 0.2 && fit.boardLeftAtCatch > 0.3 && fit.boardLeftAtKey > 0.3, "the LEDs fit");
