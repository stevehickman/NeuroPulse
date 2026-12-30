/**
 * The 31 sockets for one 45 mm hexagon, taken from ../../two-shapes (case "new rim: hex45", sixth start). No command of its own.
 * Numbering, zones, the part fit and the catch room are worked out as ../../two-shapes/recommend.ts does for its layouts; those functions are not exported there.
 * FRAME of every number here: mm, +x forward, +y right, +z DOWN (right-handed), origin midway between the ear canals. n points out of the head.
 */
import { join } from "path";
import { readFileSync } from "fs";
import { add, cross, dot, len, outlineDist, place, RAD, sub, unit, type Mod, type Shape, type V3 } from "../../module-shape/geom";
import { PROT, stackOf, zonesOf } from "../../module-shape/analyse";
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
export interface Plan { s: Shape; M: Mod[]; zones: string[][]; part: number[]; served: string[]; mate: number[]; room: number[][]; hook: number[][]; stack: number; low: boolean[] }
export const mates = (M: Mod[]) => M.map((m) => M.findIndex((q) => len(sub(q.p, [m.p[0], -m.p[1], m.p[2]])) < 0.5));
/** Frame floor, from the back of the module outward: the module hangs 0.1 short of it. */
export const FLOOR = IF.depth.floor as [number, number], DEEP = IF.depth.socketDepthName as number, HOOK = IF.catches.hookFaceAtR as number, FACE = IF.depth.faceOfBorderAtR as number;
/** True distance from a point to a module's body, border face to back. */
const toBody = (s: Shape, o: Mod, q: V3) => { const x = sub(q, o.p), w = dot(x, o.n), d = outlineDist(s, dot(x, o.e), dot(x, o.b)), z = Math.max(0, FACE - w, w - DEEP); return z > 0 ? Math.hypot(Math.max(0, d), z) : d; };
/** The finger's room at a catch: least distance from the middle 14 mm of the flat facing `a` degrees, at depth r, to any other module. */
export function room(s: Shape, M: Mod[], i: number, a: number, r: number) { const m = M[i]!, c = Math.cos(a * RAD), n = Math.sin(a * RAD), h = s.across / 2; let least = 99; for (let j = -14; j <= 14; j++) { const t = j / 2, q = place(m, h * c - t * n, h * n + t * c, r); M.forEach((o, k) => { if (k !== i && len(sub(o.p, m.p)) < 90) least = Math.min(least, toBody(s, o, q)); }); } return least; }
export const dir = (m: Mod, a: number): V3 => add(add([0, 0, 0], m.e, Math.cos(a * RAD)), m.b, Math.sin(a * RAD));
export async function plan(name = CASE, start = START): Promise<Plan> {
  const q = (await load())[name]!, s = pairOf(q.a, null)[0], M0 = all(layoutOf(q.lead[start - 1]!)) as Mod[], ang = (m: Mod) => Math.atan2(-m.p[2] - 20, m.p[0]);
  const M = M0.slice().sort((a, b) => { const d = rd(ang(a), 3) - rd(ang(b), 3); return Math.abs(d) > 0.002 ? d : a.p[1] - b.p[1]; }), { Z } = zonesOf(s, M), zones = M.map((_, i) => Object.entries(Z).filter(([, v]) => v.includes(i)).map(([n]) => n));
  const part = [...new Set(PROT.filter((p) => SERVED.includes(p.file)).flatMap((p) => zones.flatMap((z, i) => (z.some((k) => p.zones.includes(k)) ? [i] : []))))].sort((a, b) => a - b);
  void (q.rim as Rim); return { s, M, zones, part, served: PROT.filter((p) => zones.every((z, i) => !z.some((k) => p.zones.includes(k)) || part.includes(i))).map((p) => p.file), mate: mates(M), room: M.map((_, i) => [0, 1, 2, 3, 4, 5].map((k) => room(s, M, i, 60 * k, FACE))), hook: M.map((_, i) => [0, 1, 2, 3, 4, 5].map((k) => room(s, M, i, 60 * k, HOOK))), stack: stackOf(s, M), low: M.map((m) => lowTemple(s, m)) };
}
/** Cut corner from the contact side: contacts = cutCorner x normal in this frame, so cutCorner = normal x contacts. */
export const cutOf = (n: V3, c: V3) => unit(cross(n, c));
