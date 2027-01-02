/**
 * Other ways to keep mains hum out of the EEG, from free habits to a Faraday cage. Writes alternatives.json.
 *   bun hardware/design/checks/shield-value/alternatives.ts [--check]
 * ESTIMATED, nothing measured. p50 and p95 are the author's own (J). Start point: helmet without mu-metal and coils, with carbon shell, cloth and guarded leads; inputs from shield-value.json.
 */
import { join } from "path";
const SV = JSON.parse(await Bun.file(join(import.meta.dir, "shield-value.json")).text()), I = SV.eeg.ranges?.inputsP50P95orDbMeanSd ?? SV.ranges.inputsP50P95orDbMeanSd, W = 2 * Math.PI * 60, PP = 2 * Math.SQRT2, N = 100000, rd = (x: number, d = 2) => +x.toFixed(d);
let seed = 45; const rnd = () => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }, gauss = () => Math.sqrt(-2 * Math.log(1 - rnd())) * Math.cos(2 * Math.PI * rnd());
type P = [number, number]; const by = ([a, b]: P) => a * Math.exp((Math.log(b / a) / 1.645) * gauss()), dB = ([m, s]: P) => 10 ** (-Math.max(0, m + s * gauss()) / 20);
// charger: leakage current through the wearer, microamps; what the right-leg drive leaves of it; the amplifier's input, ohms (low is worse)
const CH = { leakUA: [5, 50] as P, legDriveOhm: 50e3, legDriveGain: 100, inputOhm: [100e6, 20e6] as P };
const base = Array.from({ length: N }, () => { const ohm = by(I.contactOhm); return { m: W * by(I.fieldUT) * by(I.loopCm2) * 1e-4 * PP, e: W * 8.854e-12 * by(I.fieldVperM) * by(I.crowdingAtHead) * 0.2 * 0.02 * ohm * 1e6 * PP * dB(I.leadGuardDb) * dB(I.shellAndClothDb), c: ((by(CH.leakUA) * CH.legDriveOhm) / CH.legDriveGain) * (ohm / by(CH.inputOhm)) * PP }; });
// share of each kind of hum that is LEFT, [p50, p95]; 1 = no change. m magnetic, e electric, c through the charger
interface O { name: string; cost: string; m?: P; e?: P; c?: P }
const ONE: P = [1, 1], O: Record<string, O> = {
  battery: { name: "Run from a power bank, phone unplugged", cost: "Free if owned; $40 to $90, 65 W", c: [0.01, 0.05] },
  distance: { name: "Sit 5 ft from walls and appliances", cost: "Free", m: [0.4, 0.9], e: [0.3, 0.8] },
  lights: { name: "Fluorescent, dimmed and nearby plug-in lamps unplugged", cost: "Free", m: [0.8, 1], e: [0.5, 0.95] },
  turn: { name: "Turn the chair to the quietest direction", cost: "Free, with a hum meter", m: [0.5, 0.9] },
  contact: { name: "Damp the contacts well, part the hair", cost: "Free", e: [0.4, 0.8], c: [0.4, 0.8] },
  breaker: { name: "Switch off that room's breaker", cost: "Free", m: [0.5, 1], e: [0.15, 0.6], c: [0.01, 0.05] },
  outside: { name: "Sit outdoors, away from power lines, on battery", cost: "Free", m: [0.1, 0.5], e: [0.03, 0.2], c: [0.01, 0.05] },
  car: { name: "Sit in a parked car, engine off, on battery", cost: "Free", m: [0.3, 0.9], e: [0.05, 0.3], c: [0.01, 0.05] },
  throwIt: { name: "Conductive throw over the chair back", cost: "$60 to $200", e: [0.5, 0.95] },
  canopy: { name: "Silver-mesh canopy round the chair", cost: "$275 to $930", e: [0.05, 0.3] },
  cage: { name: "Copper Faraday cage or room", cost: "$8,000 to $40,000", e: [0.003, 0.03], c: [0.05, 0.3] },
  room: { name: "Magnetically shielded room", cost: "$150,000 to $1,000,000", m: [0.003, 0.03], e: [0.003, 0.03], c: [0.05, 0.3] },
  notch: { name: "Mains filter in the helmet (planned, not built)", cost: "Software", m: [0.02, 0.1], e: [0.02, 0.1], c: [0.02, 0.1] },
};
const SETS: [string, string, string[]][] = [["Nothing: ordinary seat, wall charger", "", []], ...Object.entries(O).map(([k, o]): [string, string, string[]] => [o.name, o.cost, [k]]), ["Free habits: power bank, 5 ft, lights off, damp contacts", "Free if a power bank is owned", ["battery", "distance", "lights", "contact"]], ["Free habits and the filter", "Same", ["battery", "distance", "lights", "contact", "notch"]]];
const stat = (v: number[]) => { v.sort((a, b) => a - b); return { p50: rd(v[N / 2]!), p95: rd(v[0.95 * N]!), over1uV: rd(v.filter((x) => x > 1).length / N), over5uV: rd(v.filter((x) => x > 5).length / N) }; };
const left = (keys: string[], k: "m" | "e" | "c") => keys.reduce((a, q) => a * Math.min(1, by(O[q]![k] ?? ONE)), 1), run = (keys: string[], mu = false) => { const S = base.map((b) => { const a = [b.m * left(keys, "m") * (mu ? dB(I.muMetalAndCoilsDb) : 1), b.e * left(keys, "e"), b.c * left(keys, "c")]; return Math.hypot(...a); }); return stat(S); };
// a room fan's own hum on an ordinary mains fan, by distance. Motor field falls with the cube of distance, the field of its cord and motor winding with the square (J)
const FAN_IN = { motorUTat30cm: [0.5, 5] as P, electricVperMat1m: [3, 15] as P };
const fan = [0.5, 1, 1.5, 2.5].map((m) => ({ metres: m, ...stat(Array.from({ length: N }, () => { const mag = W * by(FAN_IN.motorUTat30cm) * (0.3 / m) ** 3 * by(I.loopCm2) * 1e-4 * PP, e = W * 8.854e-12 * by(FAN_IN.electricVperMat1m) / m ** 2 * by(I.crowdingAtHead) * 0.2 * 0.02 * by(I.contactOhm) * 1e6 * PP * dB(I.leadGuardDb) * dB(I.shellAndClothDb); return Math.hypot(mag, e); })) }));
const js = { _generator: "hardware/design/checks/shield-value/alternatives.ts", _status: "Author's estimates, not measurements. Microvolts peak to peak at 60 Hz reaching the EEG chip, except the filter rows, which are after filtering.", charger: CH, startByKind: { magnetic: stat(base.map((b) => b.m)), electric: stat(base.map((b) => b.e)), charger: stat(base.map((b) => b.c)) }, options: [...SETS.map(([name, cost, k]) => ({ name, cost, wallCharger: run(k), powerBank: run([...new Set(["battery", ...k])]) })), { name: "For comparison: mu-metal and coils", cost: "276 g and about $4,600 for two prototypes", wallCharger: run([], true), powerBank: run(["battery"], true) }], assumedShareLeft: O, roomFanHum: { inputs: FAN_IN, byDistance: fan } };
const file = join(import.meta.dir, "alternatives.json"), t = JSON.stringify(js, null, 1) + "\n"; if (process.argv[2] === "--check") { const ok = (await Bun.file(file).exists()) && (await Bun.file(file).text()) === t; console.log(ok ? "alternatives.json reproduces" : "alternatives.json DIFFERS"); process.exit(ok ? 0 : 1); }
await Bun.write(file, t); console.log(js.startByKind); console.table(fan); console.table(js.options.map((o) => ({ name: o.name.slice(0, 50), w50: o.wallCharger.p50, w95: o.wallCharger.p95, b50: o.powerBank.p50, b95: o.powerBank.p95, b1: o.powerBank.over1uV })));
