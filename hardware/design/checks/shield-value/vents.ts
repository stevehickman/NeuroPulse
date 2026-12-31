/**
 * Shapes for air openings in the shell that pass air and stop light. Writes vents.json and vents.svg.
 *   bun hardware/design/checks/shield-value/vents.ts [--check]
 * CALCULATED, nothing measured. Light: rays through a long slot, 3-D directions, entry spread evenly over all angles (Lambert). Air: laminar slot flow plus bend losses (J), pushed by a room breeze as in shield-value.ts.
 */
import { join } from "path";
type Shape = { id: string; name: string; s: number; H: number; f: (z: number) => number; n: number; K: number; path: number };
// s: slot width along the shell, mm. H: depth, mm. f: sideways shift of both walls at depth z. K: loss of ends and bends (J). path: length along the slot
const zig = (A: number, legs: number, H: number) => (z: number) => { const u = (z / H) * legs, k = Math.min(legs - 1, Math.floor(u)), t = u - k; return k % 2 ? A * (1 - t) : A * t; }, SH = 2.9;
const curve = (A: number, H: number) => (z: number) => (A * (1 - Math.cos((2 * Math.PI * z) / H))) / 2, SHAPES: Shape[] = [
  { id: "straight", name: "Straight hole through the shell", s: 2, H: SH, f: () => 0, n: 1, K: 1.5, path: SH },
  { id: "slant", name: "Straight, slanted 45°", s: 2.83, H: SH, f: (z) => z, n: 1, K: 1.7, path: SH * Math.SQRT2 },
  { id: "chevron", name: "One bend, sharp", s: 2.83, H: 6, f: zig(3.2, 2, 6), n: 2, K: 2.7, path: 8.8 },
  { id: "curve", name: "One bend, smooth curve", s: 2.83, H: 6, f: curve(3.2, 6), n: 24, K: 1.9, path: 8.8 },
  { id: "double", name: "Two bends, smooth curve", s: 2.83, H: 9, f: (z) => (3.2 * (1 - Math.cos((3 * Math.PI * z) / 9))) / 2, n: 36, K: 2.3, path: 13.2 },
];
let seed = 45; const rnd = () => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
/** Share of entering light that leaves the far side. rho: share a wall sends back. mirror: share of that which goes on as from a glossy wall. */
function light(S: Shape, rho: number, mirror: number, N: number) {
  const walls = Array.from({ length: S.n }, (_, i) => { const a = (S.H * i) / S.n, b = (S.H * (i + 1)) / S.n; return [0, S.s].map((o, side) => { const x0 = S.f(a) + o, x1 = S.f(Math.min(b, S.H - 1e-9)) + o, L = Math.hypot(x1 - x0, b - a); return { a, b, x0, m: (x1 - x0) / (b - a), nx: ((side ? -1 : 1) * (b - a)) / L, nz: ((side ? 1 : -1) * (x1 - x0)) / L }; }); }).flat();
  let out = 0, direct = 0;
  for (let i = 0; i < N; i++) { let x = S.f(0) + rnd() * S.s, z = 0, w = 1; const u = Math.sqrt(rnd()), ph = 2 * Math.PI * rnd(); let dx = u * Math.cos(ph), dz = Math.sqrt(1 - u * u), dy = u * Math.sin(ph);
    for (let b = 0; b < 60 && w > 1e-9; b++) { let t = Infinity, hit: any = null; for (const q of walls) { const den = dx - q.m * dz; if (dx * q.nx + dz * q.nz >= 0) continue; const tt = (q.x0 + q.m * (z - q.a) - x) / den; if (tt > 1e-9 && tt < t) { const zz = z + tt * dz; if (zz >= q.a - 1e-9 && zz <= q.b + 1e-9) { t = tt; hit = q; } } }
      if (!hit) { if (dz > 0) { out += w; if (!b) direct++; } break; }
      x += t * dx; z += t * dz; w *= rho; const { nx, nz } = hit; x += 1e-7 * nx; z += 1e-7 * nz;
      if (rnd() < mirror) { const d = dx * nx + dz * nz; dx -= 2 * d * nx; dz -= 2 * d * nz; } else { const v = Math.sqrt(rnd()), p = 2 * Math.PI * rnd(), c = Math.sqrt(1 - v * v), k = v * Math.cos(p); dx = c * nx + k * -nz; dz = c * nz + k * nx; dy = v * Math.sin(p); } } }
  return { through: out / N, direct: direct / N };
}
const N = 400000, sci = (x: number) => +x.toPrecision(2), rd = (x: number, d = 2) => +x.toFixed(d);
// air: cm² of open slot on the windward side and the same on the lee side; the slot's own width across the flow, then the 3 mm space behind the modules as in shield-value.ts
const wide = (S: Shape) => (S.id === "straight" ? S.s : 2), drop = (S: Shape, lps: number, cm2: number) => { const v = lps / 1000 / (cm2 / 1e4), Dh = (2 * wide(S)) / 1000, Re = (v * Dh) / 1.6e-5; return 2 * ((96 / Re) * (S.path / 1000 / Dh) + S.K) * 0.5 * 1.16 * v * v; }, space = (lps: number) => { const u = lps / 1000 / (0.5 * 0.003), Re = (u * 0.006) / 1.6e-5; return ((96 / Re) * (0.2 / 0.006) + 2.5) * 0.5 * 1.16 * u * u; };
const flow = (S: Shape | null, air: number, cm2: number) => { const push = 0.8 * 0.5 * 1.16 * air * air; let lo = 1e-4, hi = 8; for (let i = 0; i < 60; i++) { const m = (lo + hi) / 2; if (space(m) + (S ? drop(S, m, cm2) : 0) < push) lo = m; else hi = m; } return lo; };
const AREAS = [10, 20], BREEZE = [0.8, 1.5, 2.5];
const shapes = SHAPES.map((S) => { const a = light(S, 0.05, 0, N), g = light(S, 0.05, 1, N), b = light(S, 0.5, 0, N); return { id: S.id, name: S.name, depthMm: S.H, seenStraightThroughPct: rd(100 * a.direct), lightThroughBlack: sci(a.through), lightThroughGlossyBlack: sci(g.through), lightThroughBlackThatShinesInInfrared: sci(b.through), air: AREAS.flatMap((c) => BREEZE.map((v) => ({ cm2EachSide: c, breezeMs: v, lps: rd(flow(S, v, c)), shareOfFreeFlow: rd(flow(S, v, c) / flow(null, v, c)) }))) }; });
const js = { _generator: "hardware/design/checks/shield-value/vents.ts", _status: "Calculated, not measured. A sketch, not a drawing. The shell is not changed.", walls: { black: 0.05, blackThatShinesInInfrared: 0.5 }, shapes, radio: { cellMm: [2, 8], pathMm: 8.8, dBAsAShortPipe: rd((27.3 * 8.8) / 8, 0) } };
const draw = () => { const k = 26; let o = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 330" font-family="sans-serif" font-size="14"><rect width="900" height="330" fill="#fff"/><text x="20" y="26" font-size="17" font-weight="bold">Air openings seen in section: room above, modules below</text>`;
  SHAPES.filter((s) => s.id !== "chevron").forEach((S, i) => { const X = 40 + i * 220, Y = 60, pts = (off: number) => Array.from({ length: 41 }, (_, q) => { const z = (S.H * q) / 40; return `${(X + 20 + (S.f(Math.min(z, S.H - 1e-9)) + off) * k * 0.8).toFixed(1)},${(Y + z * k * 0.8).toFixed(1)}`; }); const bot = Y + S.H * k * 0.8; o += `<path d="M${X - 10},${Y} L${pts(0).join(" L")} L${X - 10},${bot} Z" fill="#333"/><path d="M${X + 185},${Y} L${pts(S.s).join(" L")} L${X + 185},${bot} Z" fill="#333"/>`; const q = shapes.find((x) => x.id === S.id)!; o += `<text x="${X - 10}" y="275">${S.name}</text><text x="${X - 10}" y="296" fill="#555">Light through: ${rd(100 * q.lightThroughBlack, 3)} %</text><text x="${X - 10}" y="316" fill="#555">Deep: ${S.H} mm</text>`; }); return o + "</svg>\n"; };
const out: Record<string, string> = { "vents.json": JSON.stringify(js, null, 1) + "\n", "vents.svg": draw() }; let bad = 0;
for (const [f, t] of Object.entries(out)) { const p = join(import.meta.dir, f); if (process.argv[2] === "--check") { const ok = (await Bun.file(p).exists()) && (await Bun.file(p).text()) === t; console.log(ok ? `${f} reproduces` : `${f} DIFFERS`); if (!ok) bad = 1; } else await Bun.write(p, t); }
if (process.argv[2] !== "--check") { for (const s of shapes) console.log(s.name, s.seenStraightThroughPct, s.lightThroughBlack, s.lightThroughGlossyBlack, s.lightThroughBlackThatShinesInInfrared, s.air.map((a) => `${a.lps}(${a.shareOfFreeFlow})`).join(" ")); console.log(js.radio); }
process.exit(bad);
