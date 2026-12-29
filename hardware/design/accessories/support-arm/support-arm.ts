/**
 * Support arm accessory: geometry, forces, tip-over, structure, cost. CALCULATED; nothing is built or measured.
 *   bun hardware/design/accessories/support-arm/support-arm.ts            write support-arm.json and support-arm.svg
 *   bun hardware/design/accessories/support-arm/support-arm.ts --check    write nothing; exit 1 if either differs or a design check fails
 * Units mm, N, kg unless named. Helmet frame: +x forward, +z up, origin midway between the ear canals.
 */
import { join } from "path";
const HERE = import.meta.dir, G0 = 9.81, RAD = Math.PI / 180;
const r = (x: number, n = 0) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; };
/** Mass and balance of the present helmet, 16 mm modules: the listed parts plus the small parts missing from the lists. Both from one run of
 *  module-shape/weight.ts, in the frame the hang point uses. The low end is lighter-2.json's. */
const NOW = (await Bun.file(join(HERE, "../../module-shape/neck.json")).json()).designs[0], LOW = (await Bun.file(join(HERE, "../../lighter-2/lighter-2.json")).json()).builds.find((b: any) => b.id === "now").low;
const W = { all: NOW.fits[0].grams, bare: NOW.fits[1].grams, low: LOW, balance: { x: NOW.fits[0].inShell.forwardMm, z: NOW.fits[0].inShell.aboveMm } };
const HANG = (await Bun.file(join(HERE, "../../structure/structure.json")).json()).hang;

// ── inputs. A = assumed, X = search extract only ─────────────────────────────────────────────────────────────────────
const I = {
  share: 0.6,                                   // weight-report option E
  loadRange: [2.0, 3.0],                        // the brief
  trimStep: 0.1, carrier: 1.2, trims: 6,        // A
  sitting: [803, 977], seat: [400, 480], slump: 60, // X (NCSU summary table; which column is which sex was inferred), A, A
  standing95: 1880,                             // A
  hangAboveVertex: HANG.at.z - 133,             // hang point z less an average canal-to-crown height of about 133 (A)
  desk: 730, tip: 2000, arm: 650, coupler: 60, park: 150, // A: chosen dimensions
  pole: { od: 35, id: 31 }, armTube: { od: 25, id: 22 }, E: 69000, yield6061: 240, // yield and E: general knowledge
  zinc: 6.6e-6, weightDia: 28,                  // kg/mm3
  breakaway: [28, 35, 42],                      // A: chosen, 35 N within 20 %
  friction: 0.08,                               // A: two pulleys
  clampSpan: 100, deskLever: 300, deskMass: 25, // A
  testFactor: 4,                                // A: chosen; not taken from a standard
};
const area = (t: { od: number; id: number }) => (Math.PI / 4) * (t.od ** 2 - t.id ** 2), inertia = (t: { od: number; id: number }) => (Math.PI / 64) * (t.od ** 4 - t.id ** 4), Z = (t: { od: number; id: number }) => inertia(t) / (t.od / 2);

function forces() {
  const set = (m: number) => Math.min(I.carrier + I.trims * I.trimStep, Math.max(I.carrier, Math.round((m * I.share) / I.trimStep) * I.trimStep));
  const row = (name: string, m: number, w = set(m)) => ({ name, helmetKg: m, counterweightKg: r(w, 1), supportN: r(w * G0, 1), neckKg: r(m - w, 2), sharePct: r((100 * w) / m) });
  const m = W.all / 1000, bare = W.bare / 1000;
  return { nominal: row("Helmet with goggles and ear cups", m), cases: [row("Helmet with goggles and ear cups", m), row("Same setting, goggles and cups taken off", bare, set(m)), row("Goggles and cups off, reset", bare), row("Lightest estimate, lowest setting", W.low / 1000), row("Load range, bottom", I.loadRange[0]!), row("Load range, top", I.loadRange[1]!)] };
}
const F = forces(), mH = F.nominal.helmetKg, wC = F.nominal.counterweightKg, FS = wC * G0, WH = mH * G0;

function heights() {
  const low = I.sitting[0]! + I.seat[0]! - I.slump + I.hangAboveVertex, high = I.sitting[1]! + I.seat[1]! + I.hangAboveVertex, stand = I.standing95 + I.hangAboveVertex, travel = high + I.park - low, maxW = I.carrier + I.trims * I.trimStep;
  const stack = maxW / (I.zinc * (Math.PI / 4) * I.weightDia ** 2) , room = I.tip - I.desk - 60 - 30;
  return { hangSeated: [low, high], hangStanding95: stand, tip: I.tip, clearOverStandingMm: I.tip - stand - I.coupler, cordFree: [I.tip - high, I.tip - low], counterweightTravel: travel, zincStack: r(stack), tubeRoom: room, tubeSpare: r(room - travel - stack), cordLength: r(I.tip - low - I.coupler + I.arm + 60) };
}
const H = heights();

function movement() {
  const c = W.balance, h = HANG.at, at = (p: { x: number; z: number }, d: number) => p.x * Math.cos(d * RAD) + p.z * Math.sin(d * RAD);
  const pitch = [-20, 0, 20, 30].map((d) => ({ noseDownDeg: d, unsupportedNm: r((WH * at(c, d)) / 1000, 2), supportedNm: r((WH * at(c, d) - FS * at(h, d)) / 1000, 2) }));
  const side = [50, 100, 200].map((dx) => ({ offsetMm: dx, tallestN: r((FS * dx) / H.cordFree[0]!, 1), shortestN: r((FS * dx) / H.cordFree[1]!, 1) }));
  const net = { x: r((c.x * WH - h.x * FS) / (WH - FS)) };
  const hop = { accel: 1, unsupportedExtraN: r(mH, 1), supportedExtraN: r(mH + wC, 1) };
  return { neckStillN: r(WH - FS, 1), neckUnsupportedN: r(WH, 1), frictionN: r(I.friction * FS, 1), neckRangeN: [r(WH - FS * (1 + I.friction), 1), r(WH - FS * (1 - I.friction), 1)], balanceOfWhatIsLeftForwardMm: net.x, pitch, side, hop, liftOnFitAtReleaseN: { nominalHelmet: r(I.breakaway[2]! - WH, 1), lightestHelmet: r(I.breakaway[2]! - (W.low / 1000) * G0, 1) }, stepWhenSupportStopsN: r(FS, 1) };
}

/** Free weight falling in the tube after a release at the top of travel; the cord end moves at the same speed. No friction, so an upper bound. */
function release() { const maxTravel = (I.park + I.slump) / 1000, v = Math.sqrt(2 * G0 * maxTravel), end = 0.028; return { retractsMm: maxTravel * 1000, speedAtMost: r(v, 1), cordEndEnergyJ: r(0.5 * end * v * v, 2), springRetractorWouldGiveJ: r(FS * maxTravel, 1) }; }

function structure() {
  const h = I.tip - I.desk, top = I.loadRange[1]! * G0, armKg = area(I.armTube) * I.arm * 2.7e-6 + 0.1, down = (I.carrier + I.trims * I.trimStep) * G0;
  const mStatic = (down * I.arm + armKg * G0 * I.arm * 0.55) / 1000, mPull = (I.breakaway[2]! * h) / 1000, proof = I.testFactor * top, mProof = (proof * I.arm) / 1000;
  const desk = (m: number) => m * G0 * (I.deskLever / 1000), out = (down * 150) / 1000;
  return {
    momentOnClampNm: { still: r(mStatic, 1), sidePullAtBreakaway: r(mPull, 1), proof: r(mProof, 1) }, clampForceN: { still: r((mStatic * 1000) / I.clampSpan), atBreakaway: r((mPull * 1000) / I.clampSpan) },
    desk: { holdsNmAt25kg: r(desk(I.deskMass), 1), margin: r(desk(I.deskMass) / (mPull + out), 2), leastDeskKg: r((mPull + out) / (G0 * I.deskLever / 1000)), sidePullThatTips25kgN: r(((desk(I.deskMass) - out) * 1000) / h) },
    proofLoadN: r(proof), armStressAtProofMPa: r((mProof * 1000) / Z(I.armTube)), poleStressAtProofMPa: r((mProof * 1000) / Z(I.pole)), poleStressAtBreakawayMPa: r((mPull * 1000) / Z(I.pole)), poleBendAtBreakawayMm: r((I.breakaway[2]! * h ** 3) / (3 * I.E * inertia(I.pole))), armTipDropMm: r((down * I.arm ** 3) / (3 * I.E * inertia(I.armTube)), 1),
    hangPoint: { atBreakawayN: I.breakaway[2]!, askForN: I.testFactor * I.breakaway[2]!, frameSessionUsesN: HANG.designLoadN, skinPunchThereMPa: r((HANG.skinPunchMPa * I.testFactor * I.breakaway[2]!) / HANG.designLoadN, 1), threadThereMPa: r((HANG.threadShearMPa * I.testFactor * I.breakaway[2]!) / HANG.designLoadN) },
    // Floor stand for comparison: base radius 350, same side pull at full height. A chair is lighter than either.
    floorStand: { baseRadius: 350, baseKgToHoldBreakaway: r((I.breakaway[2]! * I.tip) / (G0 * 350)) },
  };
}

function parse(text: string) { const [head, ...rows] = text.trim().split("\n").map((l) => [...l.matchAll(/("([^"]*)"|[^,]*)(,|$)/g)].map((m) => m[2] ?? m[1]!)); return rows.map((c) => Object.fromEntries(head!.map((k, i) => [k, c[i] ?? ""]))) as Record<string, string>[]; }
async function cost() {
  const b = parse(await Bun.file(join(HERE, "bom.csv")).text()), n = (x: Record<string, string>, k: string) => { const v = Number(x[k]); if (!Number.isFinite(v)) throw new Error(`bom.csv item ${x.item}: ${k}`); return v; };
  const s = (k: string, f = (_: Record<string, string>) => true) => b.filter(f).reduce((a, x) => a + n(x, "qty") * n(x, k), 0), t = (k: string) => b.reduce((a, x) => a + n(x, k), 0);
  for (const x of b) for (const q of ["at100", "at1000", "tooling"]) if (n(x, q + "_low") > n(x, q + "_high")) throw new Error(`bom.csv item ${x.item}: ${q}`);
  const tool = [t("tooling_low"), t("tooling_high")], fixture = b.filter((x) => x.item === "20"), fx = [n(fixture[0]!, "tooling_low"), n(fixture[0]!, "tooling_high")], ext = (x: Record<string, string>) => x.evidence!.startsWith("search");
  const k = [s("at1000_low"), s("at1000_high")];
  return { lines: b.length, at100: [r(s("at100_low")), r(s("at100_high"))], at1000: [r(k[0]!), r(k[1]!)], tooling: tool, fixtureOnly: fx, toolingPerUnitOver1000: [r(tool[0]! / 1000), r(tool[1]! / 1000)], at1000WithTooling: [r(k[0]! + tool[0]! / 1000), r(k[1]! + tool[1]! / 1000)], linesWithAnyPriceSeen: b.filter(ext).length, sharePctOfHighAt100WithAnyPriceSeen: r((100 * s("at100_high", ext)) / s("at100_high")), massKg: { arm: r(s("mass_g_each", (x) => x.item !== "19") / 1000, 1), shipped: r(s("mass_g_each") / 1000, 1), nominalSetting: r((s("mass_g_each", (x) => x.item !== "19") / 1000) - (I.trims * I.trimStep + I.carrier - wC), 1) } };
}

const M = movement(), S = structure(), R = release(), C = await cost();
const checks: [string, boolean][] = [
  ["Counterweight and its travel fit in the pole", H.tubeSpare > 0], ["Arm clears a 95th percentile standing man", H.clearOverStandingMm > 0], ["Break-away stays shut at the heaviest setting with friction", I.breakaway[0]! > (I.carrier + I.trims * I.trimStep) * G0 * (1 + I.friction)],
  ["Support never lifts the lightest helmet", F.cases.every((c) => c.neckKg > 0)], ["A 25 kg desk does not tip before the coupler lets go", S.desk.margin > 1], ["Arm and pole below yield at proof load", Math.max(S.armStressAtProofMPa, S.poleStressAtProofMPa) < I.yield6061], ["What is left on the neck balances within 20 mm of the ear canals", Math.abs(M.balanceOfWhatIsLeftForwardMm) <= 20],
];
const json = JSON.stringify({ _generator: "hardware/design/accessories/support-arm/support-arm.ts", _status: "Calculated on assumed parts and modelled mass. Nothing built or measured. Costs are estimates, not quotes", helmet: W, inputs: I, forces: F, heights: H, movement: M, release: R, structure: S, cost: C, checks: Object.fromEntries(checks) }, null, 1) + "\n";

// ── drawing ──────────────────────────────────────────────────────────────────────────────────────────────────────────
function draw() {
  const k = 0.3, X0 = 330, Y0 = 740, x = (v: number) => r(X0 + v * k, 1), y = (v: number) => r(Y0 - v * k, 1), o: string[] = [];
  const line = (a: number[], c = "#333", w = 1.5, d = "") => o.push(`<line x1="${a[0]}" y1="${a[1]}" x2="${a[2]}" y2="${a[3]}" stroke="${c}" stroke-width="${w}"${d ? ` stroke-dasharray="${d}"` : ""}/>`);
  const text = (px: number, py: number, s: string, a = "start", z = 13, c = "#222", b = false) => o.push(`<text x="${px}" y="${py}" font-size="${z}" text-anchor="${a}" fill="${c}"${b ? ` font-weight="700"` : ""}>${s}</text>`);
  const rect = (a: number, b: number, w: number, h: number, f: string, s = "#333") => o.push(`<rect x="${r(a, 1)}" y="${r(b, 1)}" width="${r(w, 1)}" height="${r(h, 1)}" fill="${f}" stroke="${s}"/>`);
  const dim = (px: number, a: number, b: number, s: string, left = true) => { line([px, y(a), px, y(b)], "#1f5fa8", 1); for (const q of [a, b]) line([px - 5, y(q), px + 5, y(q)], "#1f5fa8", 1); text(px + (left ? -8 : 8), (y(a) + y(b)) / 2 + 4, s, left ? "end" : "start", 12, "#1f5fa8"); };
  const seatHang = 1335, px = 190, hx = HANG.at.x, canal = seatHang - HANG.at.z;
  text(20, 28, "Support arm: desk-clamp pole with a counterweight inside", "start", 18, "#222", true); text(20, 48, "Concept only, not to be built before there is demand. Millimetres. Calculated, nothing measured.");
  text(20, 84, "Side view", "start", 15, "#222", true);
  line([60, y(0), 640, y(0)], "#333", 2); text(66, y(0) + 17, "Floor", "start", 12);
  // desk, pole, arm, cord
  rect(x(150), y(I.desk), 230, 9, "#d9c7a6"); rect(x(700), y(I.desk) + 9, 10, I.desk * k - 9, "#d9c7a6"); text(x(480), y(I.desk) - 8, "Desk, 25 kg or more", "start", 12);
  rect(x(px) - 14, y(I.desk) - 8, 28, 8, "#888"); rect(x(px) - 14, y(I.desk) + 9, 28, 8, "#888");
  rect(x(px) - 5.5, y(I.tip + 30), 11, (I.tip + 30 - I.desk) * k, "#eef1f4"); rect(x(px) - 4, y(1500), 8, 120, "#b08a3c"); rect(x(px) - 8, y(1400), 16, 14, "#9aa4ad");
  line([x(px), y(I.tip + 12), x(px), y(1500)], "#c0392b", 1.2);
  rect(x(hx) - 6, y(I.tip + 30), (px - hx) * k, 8, "#dfe4e8"); o.push(`<circle cx="${x(hx)}" cy="${y(I.tip + 12)}" r="6" fill="#fff" stroke="#333"/>`);
  line([x(hx), y(I.tip), x(hx), y(seatHang + 60)], "#c0392b", 1.6); rect(x(hx) - 4, y(seatHang + 62), 8, 15, "#c0392b"); o.push(`<circle cx="${x(hx)}" cy="${y(seatHang + 210)}" r="4" fill="#c0392b"/>`);
  // helmet and seated person
  o.push(`<path d="M${x(-125)} ${y(canal + 25)} C${x(-150)} ${y(canal + 215)} ${x(150)} ${y(canal + 235)} ${x(133)} ${y(canal + 45)} Z" fill="#cfd8dc" stroke="#333"/>`);
  o.push(`<path d="M${x(-75)} ${y(canal - 100)} L${x(-80)} ${y(canal + 25)} L${x(105)} ${y(canal + 40)} L${x(95)} ${y(canal - 70)} L${x(25)} ${y(canal - 105)} L${x(25)} ${y(canal - 150)} L${x(60)} ${y(canal - 230)} L${x(70)} ${y(560)} L${x(420)} ${y(560)} L${x(420)} ${y(20)} L${x(300)} ${y(20)} L${x(300)} ${y(430)} L${x(-130)} ${y(430)} L${x(-150)} ${y(canal - 230)} L${x(-75)} ${y(canal - 150)} Z" fill="#f3e9e1" stroke="#8a7a70"/>`);
  rect(x(-190), y(430), 135, 10, "#b9c0c6"); rect(x(-200), y(1000), 9, 181, "#b9c0c6"); rect(x(20), y(400), 8, 120, "#b9c0c6");
  text(x(-240), y(400) - 4, "Seat", "end", 12);
  dim(95, 0, I.tip, "2,000"); dim(610, I.desk, I.tip, "1,270", false); dim(270, seatHang + 60, I.tip, "Free cord");
  text(410, 180, "The pole stands 611 to one side", "start", 12); text(410, 195, "of the user, not in front", "start", 12); line([404, 185, x(px) + 6, y(1830)], "#777", 0.8);
  text(410, 250, "Counterweight in the pole,", "start", 12); text(410, 265, "1.2 to 1.8 kg in 0.1 kg steps", "start", 12); line([404, 250, x(px) + 5, y(1450)], "#777", 0.8);
  text(110, 270, "Park stop,", "start", 12); text(110, 285, "150 above the", "start", 12); text(110, 300, "seated position", "start", 12); line([172, 266, x(hx) - 6, y(seatHang + 210)], "#777", 0.8);
  text(110, 340, "Break-away coupler", "start", 12); text(110, 355, "35 N; also the", "start", 12); text(110, 370, "one-hand release", "start", 12); line([222, 336, x(hx) - 5, y(seatHang + 40)], "#777", 0.8);
  text(410, y(1400) + 8, "Pole joint: two 635 lengths", "start", 12); line([404, y(1400) + 4, x(px) + 9, y(1400) + 7], "#777", 0.8);
  // top view
  const TX = 1000, TY = 300, tx = (v: number) => r(TX - v * k, 1), ty = (v: number) => r(TY - v * k, 1); // user faces up the page: page x = -y, page y = -x
  text(720, 84, "Top view (user faces up the page)", "start", 15, "#222", true);
  rect(tx(700), ty(150) - 165, 420, 165, "#efe3cd"); text(tx(-690), ty(150) - 145, "Desk, 1,400 wide", "end", 12);
  const py = Math.sqrt(I.arm ** 2 - (px - hx) ** 2); o.push(`<ellipse cx="${TX}" cy="${TY}" rx="33" ry="40" fill="#cfd8dc" stroke="#333"/>`);
  const P = [tx(py), ty(px)], Q = [TX, ty(hx)]; o.push(`<circle cx="${P[0]}" cy="${P[1]}" r="${I.arm * k}" fill="none" stroke="#1f5fa8" stroke-dasharray="4 4" clip-path="url(#c)"/>`);
  line([P[0]!, P[1]!, Q[0]!, Q[1]!], "#333", 7); line([P[0]!, P[1]!, Q[0]!, Q[1]!], "#dfe4e8", 5); o.push(`<circle cx="${P[0]}" cy="${P[1]}" r="6" fill="#eef1f4" stroke="#333"/><circle cx="${Q[0]}" cy="${Q[1]}" r="4" fill="#c0392b"/>`);
  text(P[0]! - 4, P[1]! + 40, "Pole", "end", 12); text(880, 318, "Arm 650", "middle", 12, "#1f5fa8"); text(1040, 330, "Hang point, 31 behind", "start", 12); text(1040, 345, "the ear canals", "start", 12); line([1037, 326, Q[0]! + 5, Q[1]! + 1], "#777", 0.8);
  line([P[0]!, 372, TX, 372], "#1f5fa8", 1); line([P[0]!, 367, P[0]!, 377], "#1f5fa8", 1); line([TX, 367, TX, 377], "#1f5fa8", 1); text((P[0]! + TX) / 2, 388, `${r(py)}`, "middle", 12, "#1f5fa8");
  text(720, 412, "Dashed: the arm turns freely and follows the head along this arc.", "start", 12);
  // coupler detail
  text(720, 452, "Coupler at the helmet (not to scale)", "start", 15, "#222", true);
  line([800, 465, 800, 490], "#c0392b", 2.5); rect(782, 490, 36, 18, "#f0d9d5"); rect(776, 512, 48, 40, "#f0d9d5"); o.push(`<circle cx="800" cy="548" r="10" fill="#9aa4ad" stroke="#333"/>`); rect(796, 557, 8, 22, "#9aa4ad"); rect(730, 576, 140, 8, "#cfd8dc"); rect(772, 584, 56, 5, "#9aa4ad"); rect(740, 598, 120, 4, "#777");
  for (const [ly, s, tx0] of [[496, "Swivel, so turning the head does not twist the cord", 818], [530, "Acetal socket: opens at 28 to 42 N, or by squeezing", 824], [551, "Titanium M4 ball stud, non-magnetic, screws in", 811], [580, "Outer shell with a bonded insert, 24 mm flange", 870], [604, "Mu-metal and frame below: no hole through them", 860]] as [number, string, number][]) { line([tx0, ly - 1, 885, ly - 1], "#777", 0.8); text(890, ly + 3, s, "start", 12); }
  text(720, 640, `Support ${F.nominal.supportN} N on a ${mH} kg helmet: ${F.nominal.neckKg} kg stays on the neck.`, "start", 13, "#222", true);
  text(720, 660, `Seated hang-point height ${H.hangSeated[0]} to ${H.hangSeated[1]}. Arm clears a standing hang point of ${H.hangStanding95}.`, "start", 12); text(720, 678, "The cord and coupler insulate, so the shell is not earthed through the arm.", "start", 12); text(720, 696, "The helmet's own cable stays on the clothing clip, never on the cord.", "start", 12);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1230 775" font-family="Helvetica, Arial, sans-serif"><defs><clipPath id="c"><rect x="712" y="95" width="500" height="265"/></clipPath></defs><rect width="1230" height="775" fill="#fff"/>\n${o.join("\n")}\n</svg>\n`;
}
const svg = draw(), out: [string, string][] = [["support-arm.json", json], ["support-arm.svg", svg]];
let bad = 0; for (const [n, ok] of checks) if (!ok) { console.error("FAILS:", n); bad++; }
if (process.argv.includes("--check")) { for (const [f, s] of out) if ((await Bun.file(join(HERE, f)).text().catch(() => "")) !== s) { console.error("differs:", f); bad++; } console.log(bad ? "FAIL" : "OK"); }
else { for (const [f, s] of out) await Bun.write(join(HERE, f), s); console.log(json.slice(json.indexOf('"forces"'))); }
if (bad) process.exit(1);
