/**
 * The key that sets a module's turn, the flatness its seat needs, and what fits in a 16 mm module. Used by structure.ts. CALCULATED, nothing measured.
 * The key is one corner of the hexagon cut flat, over the whole depth, on every module type and in every socket. Angles and "r" are those of structure.ts;
 * the first catch flat is at 0 degrees, the contacts are beside it, and the cut corner is at 90 degrees, midway between the two catches.
 * Values marked (A) are judgement and are listed in structure.md section 12.
 */
type P = [number, number];
const RAD = Math.PI / 180, hyp = Math.hypot, S3 = Math.sqrt(3), rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; };
export const KEY = { cutAt: 20.6, angleDeg: 90, clear: 0.3, tol: 0.1, cornerRadiusMost: 1.0, boardEdge: 19.7, driverEdge: 19.5, pip: { d: 2, at: 22.5, top: 0.3 } }; // (A)

/** Corners of the polygon { x . n(a) <= d } given as [angle, distance], by clipping a large square. */
export function polygon(sides: [number, number][]): P[] {
  let p: P[] = [[-99, -99], [99, -99], [99, 99], [-99, 99]];
  for (const [a, d] of sides) { const c = Math.cos(a * RAD), s = Math.sin(a * RAD), f = (q: P) => q[0] * c + q[1] * s - d; p = p.flatMap((q, i) => { const r = p[(i + 1) % p.length]!, u = f(q), v = f(r), cut: P = [q[0] + ((r[0] - q[0]) * u) / (u - v), q[1] + ((r[1] - q[1]) * u) / (u - v)]; return u <= 0 ? (v <= 0 ? [q] : [q, cut]) : v <= 0 ? [cut] : []; }); }
  return p;
}
const flats = (d: number): [number, number][] => [0, 60, 120, 180, 240, 300].map((a) => [a, d]);
/** Outline of a module, its flats at 20 mm, its key corner cut, its other corners at most rounded by cornerRadiusMost (taken as a small cut). */
const tip = 20 / Math.cos(30 * RAD) - KEY.cornerRadiusMost * (1 / Math.cos(30 * RAD) - 1);
const moduleOutline = (turn: number) => polygon([...flats(20), ...[30, 90, 150, 210, 270, 330].map((a): [number, number] => [a, a === 90 ? KEY.cutAt : tip])]).map(([x, y]): P => [x * Math.cos(turn * RAD) - y * Math.sin(turn * RAD), x * Math.sin(turn * RAD) + y * Math.cos(turn * RAD)]);
export const cutWidth = (d = KEY.cutAt) => 2 * (40 / S3 - d) * Math.tan(60 * RAD);

/**
 * How far a module put in at a wrong turn can go, with every play in its favour. The module may lean, twist and shift. What lies outward of the pocket's mouth must lie
 * inside the pocket; both are convex, so testing the corners of that part is exact. The post and hooks are left out, which lets it go deeper than a real one.
 * The lean is held to 20 degrees: a module pressed in by its face. One stood on its edge in an empty pocket is not stopped by any key.
 */
export function wrongTurn(turn: number, o: { mouth: number; back: number; pins: P[]; pinTip: number; padsProud: number; capOut: number }) {
  const pads = o.pins.map(([x, y]): P => [x * Math.cos(turn * RAD) - y * Math.sin(turn * RAD), x * Math.sin(turn * RAD) + y * Math.cos(turn * RAD)]);
  const side = 20 + KEY.clear + 0.075, pocket: [number, number][] = [...flats(side), [KEY.angleDeg, KEY.cutAt + KEY.clear + 2 * KEY.tol]], base = moduleOutline(turn);
  let seed = 7 + turn; const rnd = () => ((seed = (seed * 48271) % 2147483647) / 2147483647) * 2 - 1;
  /** Deepest the module's middle can stand for a lean (tx, ty), twist w and shift; and the r reached at the pins and at its lowest point. */
  const depth = (v: number[]) => {
    const [tx, ty, w, sx, sy] = v as [number, number, number, number, number], th = hyp(tx, ty); if (th > 20 * RAD) return null; const k: P = th ? [tx / th, ty / th] : [1, 0], c = Math.cos(th), s = Math.sin(th), cw = Math.cos(w), sw = Math.sin(w);
    const turnIt = (x: number, y: number, z: number): [number, number, number] => { const dotk = x * k[0] + y * k[1], cx = k[1] * z, cy = -k[0] * z, cz = k[0] * y - k[1] * x; return [x * c + cx * s + k[0] * dotk * (1 - c), y * c + cy * s + k[1] * dotk * (1 - c), z * c + cz * s]; };
    const pts = base.map(([x, y]) => turnIt(x * cw - y * sw, x * sw + y * cw, 0)), up = turnIt(0, 0, -1);
    const fits = (D: number) => { const inn = (x: number, y: number) => pocket.every(([a, d]) => (x + sx) * Math.cos(a * RAD) + (y + sy) * Math.sin(a * RAD) <= d + 1e-9); for (let i = 0; i < pts.length; i++) { const p = pts[i]!, q = pts[(i + 1) % pts.length]!, rp = p[2] + D, rq = q[2] + D; if (rp >= o.mouth) { if (!inn(p[0], p[1])) return false; const t = (rp - o.mouth) / -up[2]; if (!inn(p[0] + up[0] * t, p[1] + up[1] * t)) return false; } if (rp >= o.mouth !== rq >= o.mouth) { const t = (o.mouth - rp) / (rq - rp); if (!inn(p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)) return false; } } return true; };
    let lo = o.mouth - 12, hi = o.back; if (!fits(lo)) return null; for (let i = 0; i < 24; i++) { const m = (lo + hi) / 2; if (fits(m)) lo = m; else hi = m; }
    return { pins: Math.max(...pads.map(([x, y]) => turnIt(x * cw - y * sw, x * sw + y * cw, o.padsProud)[2] + lo)), low: Math.max(...pts.map((p) => p[2] + lo)), cap: turnIt(0, 0, o.capOut)[2] + lo + 7.5 * s };
  };
  let best = { pins: -99, low: -99, cap: -99 }; const scale = [0.25, 0.25, 0.06, 1.5, 1.5];
  for (let g = 0; g < 24; g++) { let v = scale.map((q) => q * rnd()), h = depth(v), step = 1; for (let i = 0; i < 700; i++) { const u = v.map((x, j) => x + scale[j]! * step * rnd() * 0.5), e = depth(u); if (e && (!h || e.pins > h.pins)) { h = e; v = u; } else step = Math.max(0.002, step * 0.99); } if (h) best = { pins: Math.max(best.pins, h.pins), low: Math.max(best.low, h.low), cap: Math.max(best.cap, h.cap) }; }
  return { turnDeg: turn, deepestPointAt: rd(best.low, 1), padsReachAtMost: rd(best.pins, 1), capReaches: rd(best.cap, 1), leftToPinTips: rd(o.pinTip - best.pins, 1) };
}

/** Everything about the key that structure.md, the drawings and the test piece use. */
export function keyCalc(o: { mouth: number; back: number; pins: P[]; pinTip: number; padsProud: number; capOut: number; wall: number; oneTile45: number; insertWorst: number }) {
  const shift = (KEY.clear + 0.075) / Math.cos(30 * RAD), nominal = tip - KEY.cutAt - KEY.clear, least = nominal - shift - 2 * KEY.tol, turns = [60, 120, 180, 240, 300].map((t) => wrongTurn(t, o));
  // the module's corner bears on the top of the key wall, `wall` thick, and on the skin behind it; only the wall is counted
  const strip = (h: number) => { const w = Math.min(o.wall, h), a = 2 * h * Math.tan(60 * RAD), b = 2 * (h - w) * Math.tan(60 * RAD); return ((a + b) / 2) * w; }, A = strip(least), mpa = (F: number) => rd(F / A, 0), E = 9000, b = cutWidth(KEY.cutAt + KEY.clear);
  const area = (cut: number, d: number) => { const h = d / Math.cos(30 * RAD) - cut; return h * h * Math.tan(60 * RAD); };
  return { form: "one corner cut flat, over the whole depth of module and pocket", atDeg: KEY.angleDeg, cutAt: KEY.cutAt, cutOff: rd(40 / S3 - KEY.cutAt), cutWidth: rd(cutWidth(), 1), pocketAt: rd(KEY.cutAt + KEY.clear), clearance: KEY.clear, toleranceEach: KEY.tol, otherCornersRoundedAtMost: KEY.cornerRadiusMost, socketMark: KEY.pip, boards: { lightBoardAndWindowEndAt: KEY.boardEdge, driverBoardEndsAt: KEY.driverEdge, nearestLedReaches: 19.33, emittingFieldLostMm2: rd(area(KEY.boardEdge, 17.5), 2) },
    overlapAtWrongTurn: { nominal: rd(nominal), least: rd(least) }, wrongTurns: turns, leastLeftToPins: Math.min(...turns.map((t) => t.leftToPinTips)), force: { bearingAreaLeastMm2: rd(A), at45N: { keyWallMPa: mpa(45), frameMPa: o.oneTile45 }, at100N: { keyWallMPa: mpa(100), frameMPa: rd((o.oneTile45 * 100) / 45, 0) }, moduleCornerYieldsAtN: rd(50 * A, 0), keyWallBreaksAtN: rd(130 * A, 0), keyWallBucklesAtMPa: rd(((4 * Math.PI ** 2 * E) / (12 * (1 - 0.38 ** 2))) * (o.wall / b) ** 2, 0), pressHomeWorstN: o.insertWorst } };
}

/** How flat module and seat must be, from what the contact sum and the lip have left. */
export function flatness(c: { nominal: number; sag: number; tolSeat: number[]; tolPlay: number; boardFlat: number; seatRecess: number; tolStep: number; stroke: number; bottomed: number; lipReach: number; gapHi: number; lipLeast: number }) {
  const dome = (span: number, R = 87) => R - Math.sqrt(R * R - (span / 2) ** 2), others = [...c.tolSeat.filter((_, i) => i !== 3), c.tolPlay], worstRoom = c.nominal - c.sag - others.reduce((a, b) => a + b, 0) - 0.3, rssRoom = Math.sqrt((c.nominal - c.sag - 0.3) ** 2 - others.reduce((a, b) => a + b * b, 0)), topRoom = c.stroke - c.bottomed - others.slice(0, 3).reduce((a, b) => a + b, 0);
  return { seatUnderContacts: { inTheSum: c.boardFlat, worstCaseAllows: rd(Math.min(worstRoom, topRoom), 3), rssAllows: rd(rssRoom), over: "18.8 x 9.2 at the contact opening" }, seatContactStillClosesIfSeatIsOff: rd(c.nominal - c.sag - others.reduce((a, b) => a + b, 0) - c.seatRecess - c.tolStep), domeOnFlat: { over18: rd(dome(18), 3), acrossContactField: rd(dome(18), 2), acrossFlats40: rd(dome(40), 2), acrossCorners46: rd(dome(80 / S3), 2) }, wallForLip: { bowInTheSum: 0.15, spareAtWidestGap: rd(c.lipReach - c.gapHi - c.lipLeast) }, note: "the lip presses sideways, so the seat's flatness does not load it; the walls' straightness does" };
}

/** Depth inside a module, from the emitting face to its back, that no module type can use for its own light source or cooler. Parts heights are those of the T1-A module. */
export function depthBudget(body: number, window: number, driverParts: number, driverBoard: number) {
  const back = window + body, needs = { windowAndAir: 0.75, driverPartsAndBoard: driverParts + driverBoard, contactRibsBackAndPads: 3.75 }, used = Object.values(needs).reduce((a, b) => a + b, 0);
  return { body, back, needs, leftForSourcePlateAndCooler: rd(back - used), t1aUses: rd(2.48 + 0.4 + 1.7) };
}
