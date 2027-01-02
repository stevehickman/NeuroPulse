/**
 * A temperature sensor on the inside of the module's window: what it reads, where its cut-off can sit, and which protocols that leaves.
 *   bun hardware/design/helmet45/module/face-sensor/face-sensor.ts [--check]     writes face-sensor.json and face-sensor.svg; under a second
 * CALCULATED; nothing is built or measured. It copies the 42 °C limit and changes none. (J) marks a judgement.
 */
import { join } from "path";
const at = (f: string) => join(import.meta.dir, f), rd = (x: number, n = 2) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; };
const M: any = await Bun.file(at("../module.json")).json(), V: any = await Bun.file(at("../../../checks/shield-value/shield-value.json")).json(), BO: any = await Bun.file(at("../../structure/boards45.json")).json();
const must = (ok: boolean, w: string) => { if (!ok) throw new Error(`face-sensor: ${w}`); };
const LIMIT = 42, CORE = 37, R_HEAD = 0.039 + 0.066; // m²K/W, face to core, ../../../checks/thermal/thermal.ts
const site = M.lightBoard.sites.find((s: any) => s.use === "-" || s.use === "FACE"); must(!!site, "a free place on the light board");

// 1. The window round the sensor: a disc of clear plastic, warmed from behind, cooled by the head, with the sensor glued to its inner face.
const W = { t: 0.5e-3, k: 0.2, absorbed: 0.1, airK: 0.027, overLed: 0.25e-3, overGap: 2.73e-3, ledShare: 71 * 3.45 ** 2 / 1386 };   // absorbed: the tenth of the light the window is assumed to take
const LEAD = { wide: 0.075e-3, thick: 12e-6, long: 12e-3, count: 2, k: 390 }, SENSOR = { side: 1.5e-3, glue: 0.1e-3, glueK: 0.2, takesLight: 0.3 };   // all (J)
const rLed = W.overLed / W.airK, rOpen = W.overGap / W.airK, rMean = 1 / (W.ledShare / rLed + (1 - W.ledShare) / rOpen);
/** light in W/m² at the window, time average; face = mean temperature of the outer face from the helmet model. */
function patch(face: number, light: number) {
  const soak = light * W.absorbed, toHead = (face - CORE) / R_HEAD, fromBoard = toHead - soak, board = face + fromBoard * (rMean + W.t / W.k);
  const n = 400, dr = 20e-3 / n, a = SENSOR.side / Math.sqrt(Math.PI), hole = 2.2e-3, gGlue = (SENSOR.glueK * SENSOR.side ** 2) / SENSOR.glue, gLead = (LEAD.k * LEAD.wide * LEAD.thick * LEAD.count) / LEAD.long, in2 = (i: number) => (i + 0.5) * dr;
  // unknowns: n rings of window; the sensor node is folded in
  const T = new Float64Array(n).fill(face); let s = face; const lo = new Float64Array(n), di = new Float64Array(n), up = new Float64Array(n), b = new Float64Array(n);
  for (let it = 0; it < 400; it++) {
    let near = 0, area = 0; for (let i = 0; in2(i) < a; i++) { near += T[i]! * in2(i); area += in2(i); } near /= area;
    const s2 = (gGlue * near + gLead * board + SENSOR.takesLight * light * SENSOR.side ** 2) / (gGlue + gLead), was = s; s = s2;
    for (let i = 0; i < n; i++) { const r = in2(i), A = r * dr, rIn = r < hole ? rOpen : rLed / W.ledShare / (1 + (rLed / rOpen) * (1 / W.ledShare - 1)), under = r < a, g = under ? 0 : 1 / rIn; di[i] = A * (g + 1 / R_HEAD); b[i] = A * (g * board + CORE / R_HEAD + soak * (under ? 0 : 1)); if (under) { const q = gGlue / (Math.PI * a * a); di[i]! += A * q; b[i]! += A * q * s; } lo[i] = up[i] = 0; if (i) { const c = (W.k * W.t * i * dr) / dr; lo[i] = -c; di[i]! += c; } if (i < n - 1) { const c = (W.k * W.t * (i + 1) * dr) / dr; up[i] = -c; di[i]! += c; } }
    for (let i = 1; i < n; i++) { const m = lo[i]! / di[i - 1]!; di[i]! -= m * up[i - 1]!; b[i]! -= m * b[i - 1]!; } T[n - 1] = b[n - 1]! / di[n - 1]!; for (let i = n - 2; i >= 0; i--) T[i] = (b[i]! - up[i]! * T[i + 1]!) / di[i]!;
    if (it > 5 && Math.abs(s - was) < 1e-7) break;
  }
  // glue gone, the sensor hanging in the air behind the window
  const loose = (() => { const g = (W.airK * SENSOR.side ** 2) / 0.5e-3, b2 = (W.airK * SENSOR.side ** 2) / 1.7e-3; return (g * T[0]! + (b2 + gLead) * board + SENSOR.takesLight * light * SENSOR.side ** 2) / (g + b2 + gLead); })();
  return { board, sensor: s, far: T[n - 1]!, loose, capacitySeconds: ((2e-6 * 700 + SENSOR.side ** 2 * SENSOR.glue * 1.2e6 * 1500 / 1000)) / (gGlue * 0.25 + gLead) };
}
const FIELD = 13.86e-4, five = (M.heat.protocols as any[]).filter((p) => p.face25 < 41).map((p) => { const light = (p.electricalInModuleW - p.heatW) / FIELD, q = patch(p.face30, light); return { name: p.name, lightWm2: rd(light, 0), face30: p.face30, lightBoard: rd(q.board, 1), sensorReads: rd(q.sensor, 1), sensorMinusHottestFace: rd(q.sensor - q.far, 1), looseMinusHottestFace: rd(q.loose - q.far, 1) }; });

// 2. The circuit's error. Sensor 100 kΩ ±0.5 %, B 4250 ±0.5 % (Murata's announcement of 2025-03-19), pulled up on the module by 100 kΩ, 0.1 %.
const K = 273.15, B = 4250, R = (c: number) => 1e5 * Math.exp(B * (1 / (c + K) - 1 / (25 + K))), slope = B / (LIMIT + K) ** 2, half = R(LIMIT), v = 3.3 * half / (half + 1e5), mvPerC = 1000 * v * (1 - v / 3.3) * slope;
const err = [["Sensor resistance, 0.5 %", 0.005 / slope], ["Sensor curve, 0.5 %", (0.005 * Math.log(1e5 / half)) / slope], ["Pull-up and trip divider, 0.1 % each", 0.003 / slope], ["Comparator offset, 8 mV", 8 / mvPerC], ["Leakage at the contact (J)", 0.05], ["The hottest point of the face is elsewhere (J)", 0.5]].map(([what, c]) => ({ what, c: rd(c as number) }));
const worst = err.reduce((s, e) => s + e.c, 0), likely = Math.hypot(...err.map((e) => e.c)), trip = Math.floor((LIMIT - worst) * 10) / 10, earliest = trip - worst;

// 3. What still runs, with typical LEDs. The place on the face is already in the reading, so only the circuit's own errors count here.
const circuitOnly = worst - 0.5, runsTo = trip - circuitOnly, verdict = (read: number, face: number) => (face > LIMIT ? "refused before it starts" : read - circuitOnly > trip ? "stopped by the cut-off" : read + circuitOnly > trip ? "may be stopped" : "runs");
const planned = (V.protocols as any[]).find((x) => x.name.startsWith("Planned")), runs = five.map((p) => { const one = (face: number | undefined) => { if (face === undefined) return null; const r = patch(face, p.lightWm2).sensor; return { face, reads: rd(r, 1), what: verdict(r, face) }; }, f24 = planned.room24.which.find((w: any) => w.name === p.name)?.face, b = (V.breezeStopsAt30C as any[]).find((x) => x.name === p.name)?.faceWithBreeze; return { name: p.name, still24: one(f24), still30: one(p.face30), breeze30: one(b) }; });
// the present cut-off, 62 °C on the light board: the face it allows
let f62 = 42; while (patch(f62, 200).board < 62) f62 += 0.1;
// 4. The air stops, 30 °C: rise from the face with a breeze to the settled face, one time constant set by the time to 42 °C.
const stop = (V.breezeStopsAt30C as any[]).map((s) => { const tau = s.minutesTo42 / Math.log((s.faceSettledWithout - s.faceWithBreeze) / (s.faceSettledWithout - LIMIT)), t = (x: number) => rd(x <= s.faceWithBreeze ? 0 : tau * Math.log((s.faceSettledWithout - s.faceWithBreeze) / (s.faceSettledWithout - x)), 1); return { name: s.name, minutesToTrip: t(trip), minutesToTripAtWorst: t(LIMIT), risesCperMinuteAtFirst: rd((s.faceSettledWithout - s.faceWithBreeze) / tau, 1) }; });
// 5. Room on the controller boards: eight more channels on each, whatever the number of sockets.
const add = [["4 quad comparators, 3 x 3", 4 * 13], ["2 quad amplifiers, 2 x 2", 2 * 6], ["Multiplexer", 10], ["Test transistor, 2 resistors and a capacitor, 8 sets", 8 * 6], ["Trip divider", 10]] as [string, number][], more = add.reduce((s, a) => s + a[1], 0), boards = (BO.boards as any[]).map((b) => ({ board: b.board, sockets: b.sockets.length, fillPct: b.partsFillPct, withFaceSensorsPct: rd(b.partsFillPct * (1 + more / BO.plate.partsMm2), 0) }));
must(five.every((p) => p.looseMinusHottestFace > 0), "a sensor that comes loose reads hot"); must(five.every((p) => p.sensorMinusHottestFace >= -0.5), "the place allowance covers the reading"); must(boards.every((b) => b.withFaceSensorsPct <= 55), "the controller boards have room");
const out = { _generator: "hardware/design/helmet45/module/face-sensor/face-sensor.ts", _status: "Calculated, not built or measured. Working draft. It changes no limit.", limitC: LIMIT, site: { x: site.x, y: site.y }, assumed: { window: W, lead: LEAD, sensor: SENSOR }, contact: 20, voltsAt42: rd(v, 2), mvPerC: rd(mvPerC, 1), errors: err, worstC: rd(worst), likelyC: rd(likely), tripC: trip, runsForCertainToReadingC: rd(runsTo, 1), faceAllowedByTodays62C: rd(f62, 0), sensorSettlesInSeconds: rd(patch(41, 200).capacitySeconds, 0), readingAt30C: five, protocols: runs, airStopsAt30C: stop, addedPerBoardMm2: more, boards };
// 6. Drawing: a cut through the free place, 40 times size.
const k = 40, X = (x: number) => 430 + x * k, Y = (r: number) => 110 + r * k, box = (x: number, r: number, w: number, h: number, f: string, st = "#333") => `<rect x="${rd(X(x), 1)}" y="${rd(Y(r), 1)}" width="${rd(w * k, 1)}" height="${rd(h * k, 1)}" fill="${f}" stroke="${st}"/>`, tx = (x: number, y: number, t: string, a = "") => `<text x="${x}" y="${y}" ${a}>${t}</text>`, ln = (x1: number, y1: number, x2: number, y2: number) => `<path d="M${x1} ${y1} L${x2} ${y2}" stroke="#666" fill="none"/>`;
const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 470" font-family="Helvetica, Arial, sans-serif" font-size="15" fill="#222"><rect width="1000" height="470" fill="#fff"/>
${tx(24, 34, "The face sensor, glued behind the window on the free LED place", 'font-size="20" font-weight="bold"')}${tx(24, 58, "Cut, 40 times size. The head is above. Calculated, not built.", 'fill="#555"')}
${box(-6.2, 0, 12.4, 0.5, "#d9ecf7")}${box(-6.2, 3.23, 12.4, 0.4, "#68af88")}${box(-6.2, 3.63, 12.4, 1.1, "#c9ced6")}
${[-4.39, 4.39].map((x) => box(x - 1.725, 2.59, 3.45, 0.64, "#f0c14b") + `<path d="M${X(x - 1.7)} ${Y(2.59)} A${1.7 * k} ${1.84 * k} 0 0 1 ${X(x + 1.7)} ${Y(2.59)} Z" fill="#f7dc94" stroke="#333"/>`).join("")}
${box(-0.75, 0.5, 1.5, 0.1, "#bbb")}${box(-0.5, 0.6, 1.0, 0.5, "#c0392b")}<path d="M${X(-0.5)} ${Y(1.16)} L${X(1.1)} ${Y(1.16)} C${X(2)} ${Y(1.2)} ${X(1.9)} ${Y(1.9)} ${X(0.6)} ${Y(1.9)} S${X(-1.6)} ${Y(2.7)} ${X(0)} ${Y(3.2)}" fill="none" stroke="#b9770e" stroke-width="4"/>
${ln(X(-0.5), Y(0.85), 150, 250)}${tx(24, 270, "Sensor, 100 kΩ,")}${tx(24, 290, "white coat against light")}
${ln(X(1.6), Y(1.7), 750, 200)}${tx(756, 196, "Flexible strip, folded to give")}${tx(756, 216, "spring and a long, thin path,")}${tx(756, 236, "so the hot board does not warm it")}
${tx(756, 126, "Window, 0.5 mm")}${ln(X(6.2), Y(0.25), 750, 121)}${tx(756, 276, "Light board and heat plate")}${ln(X(6.2), Y(3.45), 750, 272)}${tx(24, 126, "Head side")}
${tx(24, 350, `Reads the hottest part of the face to within ${rd(-Math.min(...five.map((p) => p.sensorMinusHottestFace)), 1)} °C low and ${rd(Math.max(...five.map((p) => p.sensorMinusHottestFace)), 1)} °C high. If the glue lets go, it reads ${rd(Math.min(...five.map((p) => p.looseMinusHottestFace)), 1)} to ${rd(Math.max(...five.map((p) => p.looseMinusHottestFace)), 1)} °C hot: the safe direction.`)}
${tx(24, 384, `Path of the signal: sensor &gt; contact ${out.contact} &gt; comparators on the controller board &gt; the board's own OT_OK line &gt; safety processor &gt; light off.`)}
${tx(24, 418, `Cut-off set at ${trip} °C, so that with every error at its worst the face still stops at 42.0 °C.`)}
</svg>
`;
const files: [string, string][] = [["face-sensor.json", JSON.stringify(out, null, 1) + "\n"], ["face-sensor.svg", svg]];
if (process.argv.includes("--check")) { let ok = true; for (const [f, t] of files) { const same = (await Bun.file(at(f)).text().catch(() => "")) === t; console.log(`${f} ${same ? "reproduces" : "DIFFERS"}`); ok &&= same; } process.exit(ok ? 0 : 1); }
for (const [f, t] of files) await Bun.write(at(f), t);
console.log(JSON.stringify(runs, null, 0), { trip, worst, circuitOnly, runsTo, f62 }, stop);
