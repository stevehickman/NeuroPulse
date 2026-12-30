/**
 * Sizes of the 45 mm home light module: outline, key, heat post, contacts, catch, mass. CALCULATED, nothing measured. It changes no limit.
 * No command of its own: module.ts writes and checks the files. interface() makes interface.json, which the structure reads.
 *
 * FRAME. Origin on the module's middle line, on the outer face of the window. SEEN FROM THE HEAD: x to the right, through the cut corner; y up, toward the
 * contacts. r is depth, away from the head. So the contacts lie a quarter turn ANTICLOCKWISE from the cut corner, seen from the head.
 * METHODS come from ../../structure/structure.ts, key.ts and ../../lighter-2/lighter-2.ts, with 45 mm put in. must() below checks that they still give those
 * files' own figures at 40 mm. (J) marks a judgement. Units mm, N, g, K/W.
 */
export type P2 = [number, number];
export const RAD = Math.PI / 180, S3 = Math.sqrt(3), rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, sum = (v: number[]) => v.reduce((a, b) => a + b, 0), mean = (v: number[]) => sum(v) / v.length, rss = (v: number[]) => Math.hypot(...v), circ = (d: number) => (Math.PI * d * d) / 4;
export const must = (ok: boolean, what: string) => { if (!ok) throw new Error(`module: ${what}`); };
export const VERSION = "2, 2026-12-30";

/** Everything beside a flat moves out by the same 2.5 mm that the flat does; everything in depth is the 14 mm design of commit 6a8f15fa. */
export const G = {
  across: 45, border: 2.5, body: 14, windowProud: 0.75, back: 14.75, floor: 1.5, boards: 5.25, clear: 0.3, clearCatch: 0.15, wall: 0.7, keyDepth: 23.0940 - 20.6, tol: 0.1, cornerRound: 1.0,
  window: 0.5, ledGap: 0.25, ledHigh: 2.48, ledBase: 0.64, lightBoard: 0.4, plateHub: 1.7, plateRim: 0.4, driverAt: 8.5, driverT: 0.5, ribs: 11,
  skirtIn: 19.7, skirtOut: 20.2, boardEdge: 19.85, notchHalf: 7.45, plateAtCatch: 19.0, wallIn: 19.95, wallOutFoot: 20.7, wallOutTop: 20.8, driverEdge: 19.8, boardFlat: 21.0, driverFlat: 20.0, plateFlat: 21.0,
  post: 12, cap: 18, insert: 23, floorHole: 19.4, driverHole: 13, capIn: 1.4, capOut: 1.5, overlap: 4,
  pins: [7, 7, 6], rowPitch: 2.54, offset: 15, pinAbove: 2.16, pinBelow: 3.05, stroke: 1.27, padsProud: 0.25, seatStep: 0.15, seatStepTol: 0.05, play: 0.1,
  leafW: 12, leafTop: 0.5, leafRoot: 1.2, leafCap: -0.5, hookR: 3.5, leafRootR: 11.8, protrude: 0.65, leadDeg: 35, lipR: 13, mouth: 1.3, wallTop: 2.0,
};
export const HALF = G.across / 2, CORNER = HALF / Math.cos(30 * RAD), KEYCUT = rd(CORNER - G.keyDepth, 1), KEYPOCKET = rd(KEYCUT + G.clear, 1), FIELD_HALF = HALF - G.border, FIELD_CM2 = rd((2 * S3 * FIELD_HALF ** 2) / 100);
export const KEYBOARD = rd(KEYCUT - 0.9, 1), KEYDRIVER = rd(KEYCUT - 1.1, 1);
export const PADS: P2[] = G.pins.flatMap((n, q) => Array.from({ length: n }, (_, i) => [rd((i - (n - 1) / 2) * 2.54), rd(G.offset + (q - 1) * G.rowPitch)] as P2));
/** Hexagon with a flat at the top and bottom, corners left and right, the right one cut at `cut`. */
export const hexCut = (half: number, cut: number): P2[] => { const c = half / Math.cos(30 * RAD), v: P2[] = []; for (const a of [0, 60, 120, 180, 240, 300]) { if (a || cut >= c) v.push([c * Math.cos(a * RAD), c * Math.sin(a * RAD)]); else { const w = (c - cut) * Math.tan(60 * RAD); v.push([cut, -w], [cut, w]); } } return v; };
export const inHex = (p: P2, half: number) => [90, 30, 150].every((a) => Math.abs(p[0] * Math.cos(a * RAD) + p[1] * Math.sin(a * RAD)) <= half + 1e-9);

// ── the key: how deep a wrongly turned module can go. Method of ../../structure/key.ts ────────────────────────────────────────────
type Sides = [number, number][];
const flats = (d: number): Sides => [30, 90, 150, 210, 270, 330].map((a) => [a, d]);
const polygon = (sides: Sides): P2[] => { let p: P2[] = [[-99, -99], [99, -99], [99, 99], [-99, 99]]; for (const [a, d] of sides) { const c = Math.cos(a * RAD), s = Math.sin(a * RAD), f = (q: P2) => q[0] * c + q[1] * s - d; p = p.flatMap((q, i) => { const r = p[(i + 1) % p.length]!, u = f(q), v = f(r), cut: P2 = [q[0] + ((r[0] - q[0]) * u) / (u - v), q[1] + ((r[1] - q[1]) * u) / (u - v)]; return u <= 0 ? (v <= 0 ? [q] : [q, cut]) : v <= 0 ? [cut] : []; }); } return p; };
export interface KeyIn { half: number; cut: number; mouth: number; back: number; pinTip: number; padsProud: number; capOut: number; pads: P2[]; capRadius: number }
export const keyIn = (half: number, cut: number, body: number, offset: number, cap: number): KeyIn => ({ half, cut, mouth: G.mouth, back: 0.75 + body, pinTip: 0.75 + body + 0.1 + G.floor - G.pinAbove - 0.1, padsProud: G.padsProud, capOut: G.floor + G.boards + G.capOut, capRadius: cap / 2, pads: G.pins.flatMap((n, q) => Array.from({ length: n }, (_, i) => [(i - (n - 1) / 2) * 2.54, offset + (q - 1) * 2.54] as P2)) });
/** The post and hooks are left out. Tried with the post: it stays inside its hole and does not stop the module sooner. */
export function wrongTurn(turn: number, o: KeyIn) {
  const corner = o.half / Math.cos(30 * RAD), tip = corner - G.cornerRound * (1 / Math.cos(30 * RAD) - 1), rot = (p: P2, w: number): P2 => [p[0] * Math.cos(w) - p[1] * Math.sin(w), p[0] * Math.sin(w) + p[1] * Math.cos(w)], side = o.half + G.clear + 0.075;
  const pocket: Sides = [...flats(side), [0, o.cut + G.clear + 2 * G.tol]], base = polygon([...flats(o.half), ...[0, 60, 120, 180, 240, 300].map((a): [number, number] => [a, a ? tip : o.cut])]).map((p) => rot(p, turn * RAD)), pads = o.pads.map((p) => rot(p, turn * RAD)); let seed = 7 + turn; const rnd = () => ((seed = (seed * 48271) % 2147483647) / 2147483647) * 2 - 1;
  const depth = (v: number[]) => {
    const [tx, ty, w, sx, sy] = v as [number, number, number, number, number], th = Math.hypot(tx, ty); if (th > 20 * RAD) return null; const k: P2 = th ? [tx / th, ty / th] : [1, 0], c = Math.cos(th), s = Math.sin(th);
    const lean = (x: number, y: number, z: number): [number, number, number] => { const d = x * k[0] + y * k[1]; return [x * c + k[1] * z * s + k[0] * d * (1 - c), y * c - k[0] * z * s + k[1] * d * (1 - c), z * c + (k[0] * y - k[1] * x) * s]; };
    const pts = base.map((p) => lean(...rot(p, w), 0)), up = lean(0, 0, -1), inn = (x: number, y: number) => pocket.every(([a, d]) => (x + sx) * Math.cos(a * RAD) + (y + sy) * Math.sin(a * RAD) <= d + 1e-9);
    const fits = (D: number) => { for (let i = 0; i < pts.length; i++) { const p = pts[i]!, q = pts[(i + 1) % pts.length]!, rp = p[2] + D, rq = q[2] + D; if (rp >= o.mouth) { if (!inn(p[0], p[1])) return false; const t = (rp - o.mouth) / -up[2]; if (!inn(p[0] + up[0] * t, p[1] + up[1] * t)) return false; } if (rp >= o.mouth !== rq >= o.mouth) { const t = (o.mouth - rp) / (rq - rp); if (!inn(p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)) return false; } } return true; };
    let lo = o.mouth - 12, hi = o.back; if (!fits(lo)) return null; for (let i = 0; i < 24; i++) { const m = (lo + hi) / 2; if (fits(m)) lo = m; else hi = m; }
    return { pins: Math.max(...pads.map((p) => lean(...rot(p, w), o.padsProud)[2] + lo)), low: Math.max(...pts.map((p) => p[2] + lo)), cap: lean(0, 0, o.capOut)[2] + lo + o.capRadius * s, body: Math.max(...o.pads.map(([X, Y]) => lo - (up[0] * (X - sx) + up[1] * (Y - sy)) / up[2])) };
  };
  const best = { pins: -99, low: -99, cap: -99, body: -99 }, scale = [0.25, 0.25, 0.06, 1.5, 1.5];
  for (let g = 0; g < 36; g++) { const aim = g < 24 ? "pins" : "body"; let v = scale.map((q) => q * rnd()), h = depth(v), step = 1; for (let i = 0; i < 700; i++) { const u = v.map((x, j) => x + scale[j]! * step * rnd() * 0.5), e = depth(u); if (e && (!h || e[aim] > h[aim])) { h = e; v = u; } else step = Math.max(0.002, step * 0.99); } if (h) for (const k of ["pins", "low", "cap", "body"] as const) best[k] = Math.max(best[k], h[k]); }
  return { turnDeg: turn, deepestPointAt: rd(best.low, 1), padsReachAtMost: rd(best.pins, 1), capReaches: rd(best.cap, 1), leftToPinTips: rd(o.pinTip - best.pins, 1), plasticBackToPinTips: rd(o.pinTip - best.body, 1) };
}
/** Pressed square, with every play in its favour: the turns, to half a degree, at which the outline goes into the pocket. */
export function squareTurns(half: number, cut: number, halfPocket = half, cutPocket = cut) { const tip = half / Math.cos(30 * RAD) - G.cornerRound * (1 / Math.cos(30 * RAD) - 1), base = polygon([...flats(half), ...[0, 60, 120, 180, 240, 300].map((a): [number, number] => [a, a ? tip : cut])]), walls: Sides = [...flats(halfPocket + G.clear + 0.075), [0, cutPocket + G.clear + 2 * G.tol]], ok: number[] = []; for (let t = -180; t < 180; t += 0.5) { let good = false; for (let x = -2.4; x <= 2.4 && !good; x += 0.15) for (let y = -2.4; y <= 2.4 && !good; y += 0.15) good = base.every((p) => walls.every(([a, d]) => (p[0] * Math.cos(t * RAD) - p[1] * Math.sin(t * RAD) + x) * Math.cos(a * RAD) + (p[0] * Math.sin(t * RAD) + p[1] * Math.cos(t * RAD) + y) * Math.sin(a * RAD) <= d + 1e-9)); if (good) ok.push(t); } return ok; }

// ── heat path: the layer sum of ../../structure/structure.ts §8, with the foil of ../../lighter-2 ───────────────────────────────────
const slab = (mm: number, k: number, a: number) => (mm / k / a) * 1000, bes = (m: number, x: number, k: boolean) => { let s = 0; const N = 4000, U = k ? 12 : Math.PI; for (let i = 0; i < N; i++) { const u = ((i + 0.5) * U) / N; s += k ? Math.exp(-x * Math.cosh(u)) * Math.cosh(m * u) : (Math.exp(x * Math.cos(u)) * Math.cos(m * u)) / Math.PI; } return (s * U) / N; };
const disc = (r: number) => { const h = 7.8, x = r * Math.sqrt(h / 0.291); return (1 - 2 * bes(1, x, true) * bes(1, x, false)) / (Math.PI * r * r * h); };
export function plate(across: number, d: number, hub: number, rim = G.plateRim) { const PA = 2 * S3 * (across / 2 - 1.5) ** 2, a = d / 2, R = Math.sqrt(PA / Math.PI), n = 4000; let k = 0, v = Math.PI * a * a * hub; for (let i = 0; i < n; i++) { const x = a + ((i + 0.5) / n) * (R - a), q = (R * R - x * x) / (R * R), t = hub + ((rim - hub) * (x - a)) / (R - a); k += (q * q * (R - a)) / n / (2 * Math.PI * x * 0.167 * t); v += (2 * Math.PI * x * t * (R - a)) / n; } return { KperW: k, g: (v * 2.7) / 1000, mm2: PA }; }
export function heatPath(o: { across?: number; post: number; cap: number; insert: number; hub: number; foil: boolean; worse?: number; overlap?: number }) {
  const W = o.across ?? G.across, g = o.worse ?? 1, over = o.overlap ?? G.overlap, L3 = 0.75 + G.body + G.floor + G.boards, at = G.window + G.ledGap + G.ledHigh + G.lightBoard + o.hub, len = L3 - 1.5 - G.capIn - at, P = plate(W, o.post, o.hub), b = o.cap / Math.max(15, o.post + 2), flare = b > 1 ? (1000 * (Math.log(b) - 0.75 + 1 / b ** 2 - 1 / (4 * b ** 4))) / (2 * Math.PI * 167) : 0, hot = disc(o.insert / 2000) - disc(Math.sqrt(((S3 / 2) * W * W) / Math.PI) / 1000);
  const layers: [string, number, boolean][] = [["Glue and insulation under the light board", slab(0.05, 0.2, P.mm2), false], ["Plate, sideways to the post", P.KperW, false], ["Joint to the post", 0.1, false], ["Post", slab(len - over / 2, 167, circ(o.post)), false], ["Greased sliding cap", slab(0.1, 3, Math.PI * o.post * over), false], ["End of the cap", 0.1 + flare, false], ["Soft pad, 0.5 thick", slab(0.5, 6, circ(o.cap)), false], o.foil ? ["Glue under the plated foil", g * slab(0.05, 1.5, circ(o.cap)), true] : ["Palladium cloth", g * slab(0.1, 1, circ(o.cap)), true], ["Mu-metal, not cut", slab(0.2, 20, circ(o.cap)), false], ["Filler beside the mu-metal", g * slab(0.3, 3, circ(o.insert)), true], ["Aluminium insert in the shell", slab(1.5, 167, circ(9)) + 0.12, false], ["Glue to the graphite", g * slab(0.1, 1, circ(o.insert)), true], ["Crowding round the insert", hot, false]];
  const total = sum(layers.map((l) => l[1])), grams = (circ(o.post) * len * 2.7 + (circ(o.cap) + (circ(o.post + 2) - circ(o.post)) * 5.4) * 2.7 + (circ(o.post + 2) - circ(o.post + 0.1)) * 0.8 * 2.7 + circ(1.2) * (o.post + 1.8) * 7.85) / 1000 + 0.3;
  return { layers, total, withoutCrowding: total - hot, crowding: hot, plate: P, postG: grams, length: len };
}
export const TARGET = 4.29 * (10.61 / FIELD_CM2);
must(Math.abs(heatPath({ across: 40, post: 13, cap: 15, insert: 20, hub: 1.3, foil: false }).total - 3.95) < 0.01, "the 40 mm post still gives structure.md's 3.95 K/W");
export const HEAT = heatPath({ post: G.post, cap: G.cap, insert: G.insert, hub: G.plateHub, foil: true }), HEAT_WORSE = heatPath({ post: G.post, cap: G.cap, insert: G.insert, hub: G.plateHub, foil: true, worse: 1.5 });

/** Other posts, tried on the helmet as well, so that weight and heat can be compared. */
export const POSTS = ([[11, 15, 20, 1.3], [12, 18, 23, 1.7], [13, 18, 23, 1.5], [14, 20, 23, 1.5], [15, 20, 23, 2.0]] as const).map(([post, cap, insert, hub]) => { const o = { post, cap, insert, hub, foil: true }, h = heatPath(o), w = heatPath({ ...o, worse: 1.5 }); return { ...o, h, w, g: h.postG + h.plate.g }; });

// ── contacts ─────────────────────────────────────────────────────────────────────────────────────────────────────────
const spring = (d: number) => (d <= 0 ? 0 : 0.147 + ((0.441 - 0.147) / 0.7) * d);
export function contacts(across = G.across, offset = G.offset) {
  const tol = [0.1, 0.1, 0.1, 0.05], bottomed = G.pinAbove - G.floor + G.padsProud, nominal = bottomed - G.play, load = 20 * spring(bottomed + sum(tol)), span = 23.6;
  const board = (5 * load * span ** 3) / (384 * 22000 * ((0.5 * 9.2 * 1.8 ** 3) / 12)), A1 = 24, A2 = 4, y = (A1 * 0.5 + A2 * 2.25) / 28, I = 2 + A1 * (y - 0.5) ** 2 + (1.6 * 2.5 ** 3) / 12 + A2 * (2.25 - y) ** 2, back = (5 * load * 11 ** 3) / (384 * 2400 * I), sag = board + back;
  const lo = nominal - sum(tol) - 0.1 - sag, hi = bottomed + sum(tol), r = rss([...tol, 0.1]), seatR = rss([...tol, 0.1, G.seatStepTol]), worst = 20 * (spring(hi) + 0.196), near = (across / 2 + offset) / across;
  return { sag, nominal, rssLow: nominal - r - sag, rssHigh: nominal + r, worstLow: lo, worstHigh: hi, seat: { nominal: nominal - G.seatStep, rssLow: nominal - G.seatStep - seatR - sag, worstLow: lo - G.seatStep - G.seatStepTol, leadNominal: G.seatStep, leadRss: G.seatStep - rss([0.1, 0.1, G.seatStepTol]), leadWorst: G.seatStep - G.seatStepTol - 0.2 }, forceEach: spring(nominal), forceAll: 20 * spring(nominal), forceWorst: worst, nearHookNominal: 20 * spring(nominal) * near + 1.5, nearHookWorst: worst * near + 3.7 / 2 };
}
export const CONTACT = contacts(); must(Math.abs(CONTACT.worstLow - 0.306) < 0.002 && Math.abs(CONTACT.worstHigh - 1.26) < 0.001, "contact travel is that of the 40 mm socket"); must(CONTACT.worstLow >= 0.3 && CONTACT.worstHigh <= G.stroke && CONTACT.seat.worstLow > 0, "contacts hold at worst case");

// ── mass of one module, from the 40 mm lines of ../../checks/lighter/lighter.json (T1), /20 ────────────────────────────────────────
export function mass(leds: number) {
  const k = (G.across / 40) ** 2, edge = G.across / 40, lines: [string, number, number, number][] = [["Side walls, 0.8 thick", (31.4 / 20) * edge, 0.8, 1.35], ["Back, 1.0 thick, with ribs", (38.7 / 20) * k, 0.8, 1.35], ["Window and its skirt", (14.3 / 20) * k + 0.25 * edge, 0.8, 1.35], [`Heat plate, ${G.plateHub} at the post to ${G.plateRim} at the rim`, HEAT.plate.g, 0.9, 1.2], ["Heat post, cap, collar and pin", HEAT.postG, 0.9, 1.2], ["Light board, bare", 0.7 * k, 0.8, 1.35], [`${leds} LEDs at 0.04`, leds * 0.04, 0.7, 1.5], ["Driver board, 0.5 thick, with parts", 1.3 * 1.2, 0.8, 1.35], ["Seal, glue, screws", (18 / 20) * edge, 0.7, 1.5], ["Two catch leaves", 0.44, 0.8, 1.6]];
  return { lines: lines.map(([part, g, a, b]) => ({ part, g: rd(g), low: rd(g * a), high: rd(g * b) })), nominal: sum(lines.map((l) => l[1])), low: sum(lines.map((l) => l[1] * l[2])), high: sum(lines.map((l) => l[1] * l[3])) };
}
export const LEDS_TOTAL = 71, MASS = mass(LEDS_TOTAL);

// ── catch ────────────────────────────────────────────────────────────────────────────────────────────────────────────
export function catches(W = G.leafW, massG = MASS.nominal) {
  const E = 2600, L = G.leafRootR - G.leafCap, h = G.leafRootR - G.hookR, t = (s: number) => G.leafRoot + ((G.leafTop - G.leafRoot) * s) / L, I = (s: number) => (W * t(s) ** 3) / 12, n = 4000, flex = (load: number, read: number) => { let v = 0; for (let i = 0; i < n; i++) { const s = ((i + 0.5) / n) * Math.min(load, read); v += ((load - s) * (read - s)) / (E * I(s)); } return (v * Math.min(load, read)) / n; };
  const F = (G.protrude + 0.05) / flex(L, h), snap = (G.protrude - G.clearCatch) / flex(h, h), mu = 0.2, a = Math.tan(G.leadDeg * RAD), axial = (snap * (a + mu)) / (1 - mu * a), buckle = (Math.PI ** 2 * 1800 * I(h / 2)) / (4 * h * h), drop = (massG / 1000) * 200 * 9.81, near = CONTACT.nearHookWorst;
  const inside = (r: number, root = G.leafRoot) => { const tt = (s: number) => root + ((G.leafTop - root) * s) / L, fl = (b: number) => { const m = Math.min(L, b); let v = 0; for (let i = 0; i < 2000; i++) { const s = ((i + 0.5) / 2000) * m; v += ((L - s) * (b - s)) / tt(s) ** 3; } return (v * m) / 2000; }, s = Math.max(0, Math.min(L, G.leafRootR - r)); return HALF - 0.1 - tt(s) - ((G.protrude + 0.05) * fl(s)) / fl(h); };
  return { squeezeN: F, capMove: F * flex(L, L), engageNominal: G.protrude - G.clearCatch, engageWorst: G.protrude - 2 * G.clearCatch - 0.1, engageRss: G.protrude - G.clearCatch - rss([G.clearCatch, 0.1]), buckleN: buckle, worstN: near, hairN: near + 10, dropN: near + drop / 2, marginHair: buckle / (near + 10), marginDrop: buckle / (near + drop / 2), insertN: 2 * axial + CONTACT.forceAll + 3, insertWorstN: 2 * axial + CONTACT.forceWorst + 3.7, squeezedLeafInside: Object.fromEntries([0, 0.4, 2, 2.6, 3.2, 3.6, 5, 8.6].map((r) => [`r${r}`, rd(inside(r))])), inside };
}
export const CATCH = catches();

// ── interface.json ───────────────────────────────────────────────────────────────────────────────────────────────────
export function keyCheck() {
  const o = keyIn(HALF, KEYCUT, G.body, G.offset, G.cap), turns = [60, 120, 180, 240, 300].map((t) => wrongTurn(t, o)), small = wrongTurn(60, keyIn(20, 20.6, 16, 12.5, 15)); must(small.leftToPinTips > 4.5 && small.leftToPinTips < 5.8, "the method gives about key.ts's 5.1 mm at 40 mm");
  const nominal = CORNER - G.cornerRound * (1 / Math.cos(30 * RAD) - 1) - KEYPOCKET, least = nominal - (G.clear + 0.075) / Math.cos(30 * RAD) - 2 * G.tol, sq = squareTurns(HALF, KEYCUT), old = squareTurns(20, 20.6, HALF, KEYCUT); must(sq.every((t) => Math.abs(t) < 3), "pressed square, only the right turn goes in"); must(turns.every((t) => t.leftToPinTips > 1.5), "no wrong turn reaches the pins");
  return { overlapAtWrongTurn: { nominal: rd(nominal), least: rd(least) }, wrongTurns: turns, leastLeftToPinTips: Math.min(...turns.map((t) => t.leftToPinTips)), turnsThatEnterPressedSquareDeg: [Math.min(...sq), Math.max(...sq)], old40mmModuleEntersThisPocketAtTurnsDeg: old.length ? `${old.length / 2} degrees of 360, in ${old.filter((t, i) => i === 0 || t - old[i - 1]! > 0.6).length} bands` : "none" };
}
export function interfaceJson(key: ReturnType<typeof keyCheck>) {
  const pts = (v: P2[]) => v.map((p) => [rd(p[0]), rd(p[1])]), row = 12.46, hole = row - 1.78 / 2;
  return {
    _generator: "hardware/design/helmet45/module/module.ts", _status: "Working draft, calculated, not measured. Not a controlled document.", version: VERSION,
    changes: ["1, 2026-12-30: first issue, with a 14 mm post, a 20 mm cap and a 21.4 mm hole.", "2, 2026-12-30: post 12, cap 18, hole in the floor and controller board 19.4, plate 1.7 at the post. It is 1.6 g lighter and costs 0.1 °C. The insert stays 23. Nothing else moved."],
    frame: { origin: "module's middle line, outer face of the window", seenFromTheHead: "x to the right through the cut corner, y up toward the contacts, r is depth away from the head", handedness: "x, y and r in that order are a LEFT-handed set. The right-handed set is x, y and minus r (toward the head)", contactsFromCutCorner: "a quarter turn anticlockwise, seen from the head", asVectors: { n: "unit vector out of the head", k: "from the module's middle to the cut corner", c: "from the module's middle to the contacts", rightHandedCoordinates: "c = k x n, for example +x forward, +y right, +z DOWN, or +x forward, +y left, +z up", leftHandedCoordinates: "c = n x k, for example +x forward, +y right, +z UP, which structure.ts uses", example: "At the crown with the cut corner to the front, the contacts are toward the wearer's right" }, oldFault: "structure.ts and board-envelopes.ts of the 40 mm design use c = k x n in +x forward, +y right, +z up, which is the mirror image. Do not copy that line" },
    outline: { shape: "hexagon with a flat at the top and bottom (y), corners left and right (x)", acrossFlats: G.across, acrossCorners: rd(2 * CORNER), tolerance: 0.1, points: pts(hexCut(HALF, KEYCUT)), otherCornersRoundedAtMost: G.cornerRound, border: G.border, lightFieldCm2: FIELD_CM2 },
    key: { corner: "at +x", cutFromMiddle: KEYCUT, cutWidth: rd(2 * (CORNER - KEYCUT) * Math.tan(60 * RAD), 1), pocketFromMiddle: KEYPOCKET, toleranceEach: G.tol, overWholeDepth: true, dotForTheFinger: { onFrameSkinAtX: 25.4, across: 2, high: 0.3 }, checks: key },
    pocket: { insideAcrossFlats: rd(2 * (HALF + G.clear)), points: pts(hexCut(HALF + G.clear, KEYPOCKET)), clearEachSide: G.clear, clearAtHooks: G.clearCatch, wall: G.wall, wallThickerAtHooksBy: 0.8, wallFromR: G.wallTop, wallToR: rd(G.back + G.floor), outsideAcrossFlats: rd(2 * (HALF + G.clear + G.wall)), mouthAtR: G.mouth },
    depth: { faceOfBorderAtR: -1.0, windowAtR: 0, back: G.back, socketDepthName: 14, floor: [G.back, G.back + G.floor], playOnHooks: G.play, faceToOutside: 25, stack: "0.75 + 14 + floor 1.5 + boards 5.25 + L3 0.1 + L2 0.5 + L1 2.5 + spreader 0.4" },
    backFloor: { thick: G.floor, moduleStopsOnIt: "yes, only when pressed; the springs hold it on its hooks", holeForPostAndCap: G.floorHole, openingOverContacts: { x: [-9.4, 9.4], y: [10.7, 19.9] }, webBetweenOpeningAndHole: 1.0, flatWithinUnderContacts: 0.05, openShareAtMost: 0.5 },
    heatPost: { post: G.post, cap: G.cap, postLength: rd(HEAT.length), startsAtR: rd(G.window + G.ledGap + G.ledHigh + G.lightBoard + G.plateHub), capTopAtR: 21.0, capPad: 0.5, pressesOnShellInsideAtR: 21.5, capTravelIn: G.capIn, capTravelOut: G.capOut, springN: 3, springWorstN: 3.7, holeInFrameAndControllerBoard: G.floorHole, insertInShellAcross: G.insert, landing: "plated copper foil 0.05 bonded with 0.05 of glue in place of the palladium cloth under the cap", largestRoundCapThatFits: rd(2 * (hole - 0.5 - 0.6), 1), KperW: { target: rd(TARGET), total: rd(HEAT.total), withoutCrowdingRoundTheInsert: rd(HEAT.withoutCrowding), ifThreeUncertainLayersHalfAsBadAgain: rd(HEAT_WORSE.total) } },
    contacts: { count: 20, rows: "7 + 7 + 6 at 2.54, the row of six outermost", middleOfFieldAtY: G.offset, fieldXY: { x: [-9.4, 9.4], y: [10.7, 19.9] }, pads: PADS.map(([x, y]) => ({ x, y })), seat: { contact: 19, x: 6.35, y: 17.54, padSetBack: G.seatStep, tolerance: G.seatStepTol }, seatReturn: { contact: 6, x: -6.35, y: 17.54 }, whichEndIsWhich: "my reading of structure.md: 6 and 19 end the row of six. The left and right given here are a choice, to be agreed with the electrical drawing", padsProudOfBack: G.padsProud, part: "Mill-Max 0921-1, spring 72, on the controller board behind the frame floor", pinHeightAboveBoard: G.pinAbove, spacer: { thick: 1.0, x: [-9.1, 9.1], y: [11.0, 19.6] }, springForceAllN: rd(CONTACT.forceAll, 1), springForceAllWorstN: rd(CONTACT.forceWorst, 1) },
    catches: { where: "the flats at +y (beside the contacts) and -y", leafWide: G.leafW, middleOfFlat: true, hookFaceAtR: G.hookR, hookStandsOut: G.protrude, holdsOn: { nominal: rd(CATCH.engageNominal), worst: rd(CATCH.engageWorst) }, capFrom: -0.5, capWideForFinger: 14, fingerRoomToNextModuleAtR3p5: { wanted: 2.5, over: 14 }, squeezeEachSideN: rd(CATCH.squeezeN, 1), capMoves: rd(CATCH.capMove, 1), pressHomeN: rd(CATCH.insertN, 0), pressHomeWorstN: rd(CATCH.insertWorstN, 0) },
    seal: { lipAtR: G.lipR, reach: 1.0, wallStraightWithin: 0.15 },
    massG: { module: rd(MASS.nominal, 1), low: rd(MASS.low, 0), high: rd(MASS.high, 0), includes: "post, cap and leaves; not the insert, foil, contacts, frame or board", insertAndFoilInShellG: rd(((2 * circ(G.insert) * 0.5 + circ(9) * 1.5) * 2.7 - circ(G.insert) * 1.6 * 1.55 + circ(G.insert) * 0.05 * 8.96) / 1000) },
  };
}
