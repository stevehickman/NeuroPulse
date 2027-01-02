/**
 * What the 50 mm trace rule gains if a module may stand in any of its six turns. Writes any-turn.json.   bun hardware/design/helmet45/tool-catch/any-turn.ts [--check]   about 30 seconds
 * CALCULATED. It runs the grouping and turns of ../structure/boards.ts as they stand, with the finger room beside every catch taken as ample. It changes no layout.
 */
import { join } from "path";
import { make } from "../structure/boards";
import { plan, read } from "../structure/plan";
const P = await plan(), now = read("boards45.json"), free = P.room.map(() => Array(6).fill(99)), Q = make({ ...P, room: free, hook: free }), pick = (w: any[]) => w.map(({ boards, longest }: any) => ({ boards, longestTraceMm: longest }));
const t = JSON.stringify({ _generator: "hardware/design/helmet45/tool-catch/any-turn.ts", _status: "Calculated, not laid out. Working draft.", ruleMm: now.rule.mostMm, withFingerRoom: pick(now.otherCounts), anyTurn: pick(Q.ways) }, null, 1) + "\n", f = join(import.meta.dir, "any-turn.json");
if (process.argv.includes("--check")) { const ok = (await Bun.file(f).text().catch(() => "")) === t; console.log(ok ? "any-turn.json reproduces" : "any-turn.json DIFFERS"); process.exit(ok ? 0 : 1); }
await Bun.write(f, t); console.log(t);
