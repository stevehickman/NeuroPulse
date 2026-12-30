/**
 * The key of the 45 mm module: how near a wrongly turned module can come to the contact pins, at every lean the pocket allows. CALCULATED, nothing measured.
 * No command of its own: module.ts writes and checks the files.
 *
 * The module is a solid prism, 15.75 mm from border to back, with one cut corner. It may lean to any angle up to 75 degrees, twist and shift. It may not pass through the pocket's
 * walls, the filled corner, the frame floor or the 1.0 mm spacer behind the floor. Leaves, seal, post and neighbours are left out, which can only let it go further. All plays favour the
 * wrong move. The search climbs from many starts, so it samples; it is no proof. Gold: true distance from a pad 1.8 across to a pin tip 1.0 across (J). Plastic: depth, on the line of a pin.
 */
import { G, HALF, KEYCUT, PADS, type P2, RAD, rd } from "./geometry";
export const TURNS = [60, 120, 180, 240, 300], MOST = 75, PIN_TIP = 0.75 + G.body + G.play + G.floor - G.pinAbove - G.tol, SPACER_AT = 0.75 + G.body + G.play + G.floor - 1.0;
export interface Reach { gold: number; goldAtLean: number; plastic: number; plasticAtLean: number }
/** `rib` is a list of posts on the frame floor, for trying a guard. */
export function reach(turn: number, maxLean: number, rib: { x: number; y: number; h: number }[] = [], starts = 30): Reach {
  const floor = 0.75 + G.body + G.play, H = G.body + 1.75, tip = HALF / Math.cos(30 * RAD) - G.cornerRound * (1 / Math.cos(30 * RAD) - 1), dirs = (a: number, d: number) => [Math.cos(a * RAD), Math.sin(a * RAD), d] as const;
  const pocket = [...[30, 90, 150, 210, 270, 330].map((a) => dirs(a, HALF + G.clear + 0.075)), dirs(0, KEYCUT + G.clear + 2 * G.tol)], S = [...[30, 90, 150, 210, 270, 330].map((a) => dirs(a, HALF)), ...[0, 60, 120, 180, 240, 300].map((a) => dirs(a, a ? tip : KEYCUT))];
  let poly: P2[] = [[-99, -99], [99, -99], [99, 99], [-99, 99]]; for (const [c, s, d] of S) { const f = (q: P2) => q[0] * c + q[1] * s - d; poly = poly.flatMap((q, i) => { const r = poly[(i + 1) % poly.length]!, u = f(q), v = f(r), k: P2 = [q[0] + ((r[0] - q[0]) * u) / (u - v), q[1] + ((r[1] - q[1]) * u) / (u - v)]; return u <= 0 ? (v <= 0 ? [q] : [q, k]) : v <= 0 ? [k] : []; }); }
  const N = poly.length; let seed = 11 + turn; const rnd = () => ((seed = (seed * 48271) % 2147483647) / 2147483647) * 2 - 1;
  const inn = (x: number, y: number) => pocket.every((p) => x * p[0] + y * p[1] <= p[2] + 1e-9), stops = (x: number, y: number, r: number) => r > floor && Math.hypot(x, y) >= G.floorHole / 2 && !(Math.abs(x) < 9.4 && y > 10.7 && y < 19.9 && r < SPACER_AT);
  const pose = (v: number[]) => {
    const [tx, ty, w, sx, sy] = v as [number, number, number, number, number], th = Math.hypot(tx, ty); if (th > maxLean * RAD || Math.abs(w) > 0.6) return null; const kx = th ? tx / th : 1, ky = th ? ty / th : 0, c = Math.cos(th), s = Math.sin(th), ca = Math.cos(turn * RAD + w), sa = Math.sin(turn * RAD + w);
    const R = [[c + kx * kx * (1 - c), kx * ky * (1 - c), ky * s], [kx * ky * (1 - c), c + ky * ky * (1 - c), -kx * s], [-ky * s, kx * s, c]].map((r) => [r[0]! * ca + r[1]! * sa, -r[0]! * sa + r[1]! * ca, r[2]!] as const), [A, B, C] = R as [readonly [number, number, number], readonly [number, number, number], readonly [number, number, number]];
    const to = (x: number, y: number, z: number): [number, number, number] => [A[0] * x + A[1] * y + A[2] * z + sx, B[0] * x + B[1] * y + B[2] * z + sy, C[0] * x + C[1] * y + C[2] * z], inv = (X: number, Y: number, Z: number) => [0, 1, 2].map((i) => A[i]! * (X - sx) + B[i]! * (Y - sy) + C[i]! * Z) as [number, number, number];
    const back = poly.map((p) => to(p[0], p[1], 0)), front = poly.map((p) => to(p[0], p[1], -H)), all = [...back, ...front], edges = back.flatMap((p, i) => [[p, back[(i + 1) % N]!], [front[i]!, front[(i + 1) % N]!], [p, front[i]!]] as const);
    const fits = (D: number) => {
      for (const p of all) { const r = p[2] + D; if ((r >= G.mouth && !inn(p[0], p[1])) || stops(p[0], p[1], r)) return false; }
      for (const [p, q] of edges) { const u = p[2] + D, w2 = q[2] + D; if (u >= G.mouth !== w2 >= G.mouth) { const t = (G.mouth - u) / (w2 - u); if (!inn(p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)) return false; } if (Math.max(u, w2) > floor) for (let i = 1; i < 16; i++) { const t = i / 16; if (stops(p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, u + (w2 - u) * t)) return false; } }
      for (const g of rib) for (let h = g.h; h > 0; h -= 1) { const l = inv(g.x, g.y, floor - h - D); if (l[2] < 0 && l[2] > -H && S.every((q) => l[0] * q[0] + l[1] * q[1] <= q[2])) return false; } return true;
    };
    let lo = -40, hi = 0; for (let D = floor + 0.5; D > -40; D -= 0.6) if (fits(D)) { lo = D; hi = D + 0.6; break; } if (lo === -40) return null; for (let i = 0; i < 12; i++) { const m = (lo + hi) / 2; if (fits(m)) lo = m; else hi = m; }
    let plastic = -99; for (const [X, Y] of PADS) { const o = inv(X, Y, 0); let a0 = -99, a1 = 99; const cut = (n: number, d: number) => { if (Math.abs(d) < 1e-9) { if (n > 0) a1 = -999; } else if (d > 0) a1 = Math.min(a1, -n / d); else a0 = Math.max(a0, -n / d); }; for (const q of S) cut(o[0] * q[0] + o[1] * q[1] - q[2], C[0] * q[0] + C[1] * q[1]); cut(o[2], C[2]); cut(-H - o[2], -C[2]); if (a1 >= a0) plastic = Math.max(plastic, a1 + lo); }
    let gold = 99; for (const p of PADS) { const g = to(p[0], p[1], G.padsProud); for (const q of PADS) gold = Math.min(gold, Math.hypot(Math.max(0, Math.hypot(g[0] - q[0], g[1] - q[1]) - 1.4), Math.max(0, PIN_TIP - g[2] - lo))); }
    return { gold: -gold, plastic, lean: th / RAD };
  };
  const out: Reach = { gold: -99, goldAtLean: 0, plastic: -99, plasticAtLean: 0 }, scale = [0.35, 0.35, 0.08, 2, 2];
  for (let g = 0; g < starts; g++) { const aim = g % 2 ? "plastic" : "gold"; let v = scale.map((q, i) => q * rnd() * (i < 2 ? maxLean / 20 : 1)), h = pose(v), step = 1; for (let i = 0; i < 450; i++) { const u = v.map((x, k) => x + scale[k]! * step * rnd() * 0.5), e = pose(u); if (e && (!h || e[aim] > h[aim])) { h = e; v = u; } else step = Math.max(0.002, step * 0.987); } if (h && h[aim] > out[aim]) { out[aim] = h[aim]; out[`${aim}AtLean`] = rd(h.lean, 0); } }
  return { ...out, gold: rd(-out.gold, 1), plastic: rd(PIN_TIP - out.plastic, 1) };
}
/** A guard wall of height h on the floor, on the three sides of the contact field that are free. */
export const guard = (h: number) => [...[1, -1].flatMap((q) => [11, 13, 15, 17, 19, 20.4].map((y) => ({ x: q * 10.4, y, h }))), ...[-9, -6, -3, 0, 3, 6, 9].map((x) => ({ x, y: 20.5, h }))];
