/**
 * The 31 sockets for one 45 mm hexagon, taken from ../../two-shapes (case "new rim: hex45", sixth start), with the small moves in MOVED. No command of its own.
 * Numbering, zones, the part fit and the catch room are worked out as ../../two-shapes/recommend.ts does for its layouts; those functions are not exported there.
 * FRAME of every number here: mm, +x forward, +y right, +z DOWN (right-handed), origin midway between the ear canals. n points out of the head.
 */
import { join } from "path";
import { readFileSync } from "fs";
import { add, cross, dot, len, outlineDist, place, RAD, settle, sub, unit, type Mod, type Shape, type V3 } from "../../module-shape/geom";
import { PROT, stackOf, zonesOf } from "../../module-shape/analyse";
import { extended } from "../../brain-cover/core";
import { load } from "../../two-shapes/brain";
import { lowTemple, type Rim } from "../../two-shapes/goal";
import { all, rd } from "../../two-shapes/mix";
import { layoutOf, pairOf } from "../../two-shapes/pack";

export const HERE = import.meta.dir, read = (p: string) => JSON.parse(readFileSync(join(HERE, p), "utf8")), sum = (v: number[]) => v.reduce((a, b) => a + b, 0);
export const IF = read("../module/interface.json"), W = 45, CASE = "new rim: hex45", START = 6;
export { rd };
/** Writes the files, or with --check compares them. */
export async function finish(out: Record<string, string>) { let bad = 0; for (const [f, t] of Object.entries(out)) { const p = Bun.file(join(HERE, f)); if (process.argv.includes("--check")) { const same = (await p.exists()) && (await p.text()) === t; console.log(f, same ? "reproduces" : "DIFFERS"); if (!same) bad = 1; } else { await Bun.write(p, t); console.log("wrote", f); } } if (process.argv.includes("--check")) process.exit(bad); }

const STD34 = (read("../../layout34/layout34.json").standard20.sockets as number[]).map((i) => i - 1), MAP34 = read("../../layout34/np_socket_map_layout34.draft.json").sockets as any[];
const NEED34 = PROT.map((p) => MAP34.flatMap((s, i) => (s.zones.some((z: string) => p.zones.includes(z)) ? [i] : [])));
/** The protocols that today's 20 standard modules hold. */
export const SERVED = PROT.filter((_, i) => NEED34[i]!.every((k) => STD34.includes(k))).map((p) => p.file);
/** room: the tool blade's clearance beside each of the six flats; hook: the room at the hook there. */
export interface Plan { s: Shape; M: Mod[]; zones: string[][]; part: number[]; served: string[]; mate: number[]; room: number[][]; hook: number[][]; stack: number; low: boolean[] }
export const mates = (M: Mod[]) => M.map((m) => M.findIndex((q) => len(sub(q.p, [m.p[0], -m.p[1], m.p[2]])) < 0.5));
/** Frame floor, from the back of the module outward: the module hangs 0.1 short of it. */
export const FLOOR = IF.depth.floor as [number, number], DEEP = IF.depth.socketDepthName as number, HOOK = IF.catches.hookFaceAtR as number, FACE = IF.depth.faceOfBorderAtR as number;
/** The tool catch, from interface.json version 4. Hook face and ledge end at one depth; two ledges a side stand beside an open middle for the slot; behind them the wall is thicker, with a recess for the hooks. */
const PK = IF.pocket, KT = IF.catches, SL = IF.slots, TL = IF.tool;
export const CATCH = { hookR: KT.hookFaceAtR as number, ledgeFrom: PK.ledge.r[0] as number, ledgeAt: PK.ledge.atY as number, open: PK.ledge.openInTheMiddle as number, leafWide: KT.leafWide as number, wallAt: PK.ledge.wallInTheOpeningAtY as number, thicker: PK.wallThickerAtHooksBy as number, thickTo: PK.wallThickerAtHooksR[1] as number, thinFrom: PK.thickeningEndsAtR as number, recessAt: PK.hookRecess.atY as number, recessTo: PK.hookRecess.r[1] as number, recessEnd: PK.hookRecess.slopesBackToWallAtR as number, recessWide: PK.hookRecess.wide as number, slotWide: SL.wide as number, slotTo: SL.floorAtY as number, slotEnd: SL.r[1] as number, tipR: KT.leafFrontAtR as number, rootR: KT.leafFootAtR as number, hookTip: IF.outline.acrossFlats / 2 + KT.hookStandsOut, leafOut: 22.4 };
/** The release tool's blade while it goes in: its width, how far its outer side stands from the module's middle, and the depths checked, from 14 in front of the window inward. */
export const BLADE = { wide: TL.bladeWide as number, at: TL.outerFacesApart / 2, from: -14, to: -0.8 };
/** The module's outline as the interface allows it: corners rounded by 1, where the packing took 2. */
const real = (s: Shape): Shape => { const k = (s.across / 2 - IF.outline.otherCornersRoundedAtMost) / (s.across / 2 - s.r); return { ...s, r: IF.outline.otherCornersRoundedAtMost, core: s.core.map(([x, y]) => [x * k, y * k]) } as Shape; };
/** True distance from a point to a module's body, border face to back. */
const toBody = (s: Shape, o: Mod, q: V3) => { const x = sub(q, o.p), w = dot(x, o.n), d = outlineDist(s, dot(x, o.e), dot(x, o.b)), z = Math.max(0, FACE - w, w - IF.depth.back); return z > 0 ? Math.hypot(Math.max(0, d), z) : d; };
/** Least distance to any other module from points at `h` from the middle toward the flat facing `a` degrees, `wide` along the flat, at each depth. */
export function room(s0: Shape, M: Mod[], i: number, a: number, h: number, wide: number, depths: number[]) { const s = real(s0), m = M[i]!, c = Math.cos(a * RAD), n = Math.sin(a * RAD), near = M.filter((o, k) => k !== i && len(sub(o.p, m.p)) < 95); let least = 99; for (const r of depths) for (let j = -5; j <= 5; j++) { const t = (j / 10) * wide, q = place(m, h * c - t * n, h * n + t * c, r); for (const o of near) least = Math.min(least, toBody(s, o, q)); } return least; }
const SIX = [0, 1, 2, 3, 4, 5], INWARD = Array.from({ length: 34 }, (_, k) => BLADE.to - 0.4 * k);
export const dir = (m: Mod, a: number): V3 => add(add([0, 0, 0], m.e, Math.cos(a * RAD)), m.b, Math.sin(a * RAD));
/** Small moves of left-hand sockets from the study's places, so that every module comes straight out past its neighbours (way.ts): mm along e and b, degrees about the normal. Twins mirror them. Found by a search for the least total move that leaves 0.3 mm on every way out. */
export const MOVED: Record<number, [number, number, number]> = { 20: [-0.1, -0.2, -0.27], 25: [0.06, -0.02, 0.22], 30: [0.18, 0.04, 3.12] };
function shift(M: Mod[]) { const S = extended(() => 1), f = (a: V3): V3 => [a[0], -a[1], a[2]], twin = mates(M); for (const [id, [u, v, t]] of Object.entries(MOVED)) { const i = +id - 1, m = M[i]!, q = settle(S, place(m, u, v), dir(m, t)), n = f(q.n), e = f(q.e); M[twin[i]!] = { p: f(q.p), n, e, b: cross(n, e) }; M[i] = q; } }
export async function plan(name = CASE, start = START, moved = true): Promise<Plan> {
  const q = (await load())[name]!, s = pairOf(q.a, null)[0], M0 = all(layoutOf(q.lead[start - 1]!)) as Mod[], ang = (m: Mod) => Math.atan2(-m.p[2] - 20, m.p[0]);
  const M = M0.slice().sort((a, b) => { const d = rd(ang(a), 3) - rd(ang(b), 3); return Math.abs(d) > 0.002 ? d : a.p[1] - b.p[1]; }), { Z } = (moved && shift(M), zonesOf(s, M)), zones = M.map((_, i) => Object.entries(Z).filter(([, v]) => v.includes(i)).map(([n]) => n));
  const part = [...new Set(PROT.filter((p) => SERVED.includes(p.file)).flatMap((p) => zones.flatMap((z, i) => (z.some((k) => p.zones.includes(k)) ? [i] : []))))].sort((a, b) => a - b);
  void (q.rim as Rim); return { s, M, zones, part, served: PROT.filter((p) => zones.every((z, i) => !z.some((k) => p.zones.includes(k)) || part.includes(i))).map((p) => p.file), mate: mates(M), room: M.map((_, i) => SIX.map((k) => room(s, M, i, 60 * k, BLADE.at, BLADE.wide, INWARD))), hook: M.map((_, i) => SIX.map((k) => room(s, M, i, 60 * k, W / 2, 14, [CATCH.hookR]))), stack: stackOf(s, M), low: M.map((m) => lowTemple(s, m)) };
}
/** Cut corner from the contact side: contacts = cutCorner x normal in this frame, so cutCorner = normal x contacts. */
export const cutOf = (n: V3, c: V3) => unit(cross(n, c));
