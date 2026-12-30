#!/usr/bin/env bun
/**
 * The whole plan: purchases (read straight from budget.ts, never copied), people and other costs.
 * Builds the "total" tables in BUDGET.md, outside-costs.md and cash-plan.md, and the chart budget-by-stage.svg.
 *
 *   bun hardware/purchasing/outside-costs.ts           rewrite the tables and the chart
 *   bun hardware/purchasing/outside-costs.ts --check   exit 1 if any of them is out of date
 *   ... --json [--seed N]                              write nothing; print each stage and round as numbers, for
 *                                                      budget-change.ts. Another seed shows the noise of the simulation
 *
 * Two ways to staff the work are worked out from outside-costs.csv:
 *   "M" Claude does the most, minimum safe outside help (columns qty_*)
 *   "P" professional engineers check everything (columns pro_*)
 *
 * The 80 % figure comes from a seeded simulation, so every run gives the same answer. Each line is drawn from a
 * triangle between its low, likely and high figures. A shared draw makes hours run over together, and another makes
 * prices rise together. The ranges and the strength of the links are judgement, so the result is judgement too.
 */
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { REC, STAGES as DETAIL, cell, contingency, parseCsv, rows as budgetRows, total, type Row, type Three } from "./budget.ts";

const dir = import.meta.dir, check = process.argv.includes("--check");
const rows = parseCsv(join(dir, "outside-costs.csv"));
type Opt = "M" | "P";
const OPTS: Record<Opt, string> = { M: "Claude does the most, minimum safe outside help", P: "Professional engineers check everything" };

// Stages as the reader sees them. Months are judgement: how long the stage takes by itself.
type Stage = { id: string; name: string; parts: string[]; months: Three; prove: string; exists: string };
const STAGES: Stage[] = [
  { id: "1", name: "Early tests", parts: ["1A", "1B", "1C", "1D"], months: [4, 5, 10], prove: "Counsel says what may be shown. The weight limit, LED and test piece give no reason to stop", exists: "Written advice, a patent application, a weight result, a lab LED result, a three-socket test piece" },
  { id: "2", name: "Demonstrator, EEG only", parts: ["2"], months: [5, 7, 12], prove: "A live, clean EEG signal from our own board and net on the app, checked by a specialist", exists: "A kit that works and can be shown" },
  { id: "3A-3B", name: "Helmet 1, on the bench", parts: ["3A", "3B"], months: [6, 9, 16], prove: "Six tiles light, cool and cut off. The boards run. Safety accepts every cut-off", exists: "A working bench system: lit tiles in a closed box, all main boards" },
  { id: "3C", name: "Helmet 1, built", parts: ["3C"], months: [4, 6, 10], prove: "It goes together, and all parts work at once", exists: "One complete helmet, not yet cleared for wear" },
  { id: "4", name: "Helmet 2", parts: ["4"], months: [2, 3, 5], prove: "The second one behaves like the first", exists: "Two complete helmets" },
  { id: "5", name: "Testing", parts: ["5"], months: [3, 5, 9], prove: "Lab results pass, and Safety and the ethics board agree to wear", exists: "Two tested helmets, a safety file, measured results" },
];
type Round = { name: string; ids: string[]; months: string; proves: string; from: string };
const ROUNDS: Round[] = [
  { name: "Round 1", ids: ["1", "2"], months: "6 / 9 / 15", proves: "A working EEG kit, on show. The weight, LED and test-piece results. A written legal position", from: "Your own money, family and friends, one or two angels. Not Kickstarter: it needs the working hardware first" },
  { name: "Round 2", ids: ["3A-3B"], months: "6 / 9 / 16", proves: "Every board and safety cut-off of helmet 1, working on a bench, with six lit tiles", from: "One federal research grant, up to $305,000 for a first award; or angels" },
  { name: "Round 3", ids: ["3C", "4", "5"], months: "8 / 12 / 20", proves: "Two complete, tested helmets and a safety file", from: "A second-phase grant, a research partner, or investors" },
];
const partsOf = (ids: string[]) => STAGES.filter((s) => ids.includes(s.id)).flatMap((s) => s.parts);
const ALL = STAGES.flatMap((s) => s.parts);
if (ALL.slice().sort().join() !== Object.keys(DETAIL).sort().join()) throw new Error("a budget step belongs to no stage");
const PLAN: Opt = "M";

const three = (r: Row, p: "qty" | "pro" | "unit"): Three => [+r[`${p}_low`], +r[`${p}_likely`], +r[`${p}_high`]];
const mul = (a: Three, b: Three): Three => [a[0] * b[0], a[1] * b[1], a[2] * b[2]];
const sum = (xs: Three[]): Three => xs.reduce((s, x) => [s[0] + x[0], s[1] + x[1], s[2] + x[2]], [0, 0, 0] as Three);
const of = (k: string) => rows.filter((r) => r.kind === k);
const problems: string[] = [];
const rate = new Map(of("rate").map((r) => [r.id, three(r, "unit")]));
const rateName = (id: string) => rows.find((r) => r.kind === "rate" && r.id === id)!.item;
const col = (o: Opt) => (o === "M" ? "qty" : "pro") as "qty" | "pro";
for (const r of rows) {
  for (const p of ["qty", "pro", "unit"] as const) { const t = three(r, p); if (t[0] > t[1] || t[1] > t[2]) problems.push(`${r.id}: ${p} not in order`); }
  if (["hours", "cost", "yours", "claude"].includes(r.kind) && !DETAIL[r.stage]) problems.push(`${r.id}: unknown stage ${r.stage}`);
  if (r.kind === "hours") {
    if (!rate.has(r.ref)) problems.push(`${r.id}: no rate ${r.ref}`);
    if (!r.fails) problems.push(`${r.id}: says nothing about what fails without it`);
    // A safety review, legal or study task is never made smaller to save money.
    if (["SAFE", "LAW", "REG", "SEC"].includes(r.ref) && three(r, "qty").join() !== three(r, "pro").join()) problems.push(`${r.id}: safety, security, legal and study hours must be the same in both columns`);
    if (three(r, "qty").some((v, i) => v > three(r, "pro")[i])) problems.push(`${r.id}: more hours in the first column than in the second`);
  }
}

// Point figures: all low, all likely, all high.
const inP = (r: Row, ps: string[]) => ps.includes(r.stage);
const buyLines = (ps: string[]) => REC.filter((l) => ps.includes(l.stage) && l.row.goods !== "all");
const buy = (ps: string[]) => total(buyLines(ps));
const people = (o: Opt, ps: string[]) => sum(of("hours").filter((r) => inP(r, ps)).map((r) => mul(three(r, col(o)), rate.get(r.ref)!)));
const taxRate = (ref: string) => sum(of("pct").filter((t) => t.ref === ref).map((t) => mul(three(t, "qty"), three(t, "unit"))));
const tax = (o: Opt, ps: string[]) => sum(of("hours").filter((r) => inP(r, ps)).map((r) => mul(mul(three(r, col(o)), rate.get(r.ref)!), taxRate(r.ref))));
const costs = (ps: string[]) => sum(of("cost").filter((r) => inP(r, ps)).map((r) => mul(three(r, "qty"), three(r, "unit"))));
const other = (o: Opt, ps: string[]) => sum([costs(ps), tax(o, ps)]);
const spare = (o: Opt, ps: string[]) => sum(ps.map((p) => { const k = contingency(p); return mul(sum([buy([p]), people(o, [p]), other(o, [p])]), [k[0] / 100, k[1] / 100, k[2] / 100]); }));
const all = (o: Opt, ps: string[]) => sum([buy(ps), people(o, ps), other(o, ps), spare(o, ps)]);
const hours = (o: Opt, ps: string[], ref?: string) => sum(of("hours").filter((r) => inP(r, ps) && (!ref || r.ref === ref)).map((r) => three(r, col(o))));
const yours = (ps: string[], f = (_: Row) => true) => sum(of("yours").filter((r) => inP(r, ps) && f(r)).map((r) => three(r, "qty")));

// ---- Simulation ----
const RUNS = 20000, LINK = { hours: 0.6, price: 0.5, rate: 0.3, spare: 0.7 };
let state = process.argv.includes("--seed") ? +process.argv[process.argv.indexOf("--seed") + 1] : 20261226;
const rnd = () => { state = (state + 0x6d2b79f5) | 0; let t = Math.imul(state ^ (state >>> 15), 1 | state); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return (((t ^ (t >>> 14)) >>> 0) + 0.5) / 4294967296; };
const normal = () => Math.sqrt(-2 * Math.log(rnd())) * Math.cos(2 * Math.PI * rnd());
const phi = (z: number) => { const t = 1 / (1 + 0.2316419 * Math.abs(z)), d = 0.3989422804 * Math.exp((-z * z) / 2), p = d * t * (0.31938153 + t * (-0.356563782 + t * (1.781477937 + t * (-1.821255978 + t * 1.330274429)))); return z > 0 ? 1 - p : p; };
const tri = ([a, m, b]: Three, u: number) => (b === a ? a : u < (m - a) / (b - a) ? a + Math.sqrt(u * (b - a) * (m - a)) : b - Math.sqrt((1 - u) * (b - a) * (b - m)));
const SIM: Record<Opt, Map<string, Float64Array>> = { M: new Map(), P: new Map() };
for (const o of ["M", "P"] as Opt[]) for (const p of ALL) SIM[o].set(p, new Float64Array(RUNS));
{
  const fixed = REC.filter((l) => l.row.kind === "fixed").map((l) => ({ stage: l.stage, goods: l.row.goods, key: l.row.swing_group || l.row.id, t: l.total }));
  const keys = [...new Set(fixed.map((l) => l.key))];
  const duty = budgetRows.filter((r) => r.kind === "percent" && r.goods !== "all" && r.goods !== "taxable");
  const sales = +budgetRows.find((r) => r.goods === "taxable" && r.kind === "percent")!.unit_likely / 100;
  const link = (shared: number, r: number) => phi(Math.sqrt(r) * shared + Math.sqrt(1 - r) * normal());
  for (let i = 0; i < RUNS; i++) {
    const zh = normal(), zp = normal(), zr = normal(), zc = normal();
    const u = new Map(keys.map((k) => [k, link(zp, LINK.price)]));
    const d = new Map(duty.map((r) => [r.goods, tri(three(r, "unit"), rnd()) / 100]));
    const pay = new Map([...rate].map(([k, t]) => [k, tri(t, link(zr, LINK.rate))]));
    const taxed = new Map([...rate.keys()].map((k) => { const t = of("pct").filter((x) => x.ref === k); return [k, t.reduce((s, x) => s + tri(three(x, "qty"), rnd()) * three(x, "unit")[1], 0)]; }));
    const base = { M: new Map<string, number>(), P: new Map<string, number>() };
    const put = (o: Opt, s: string, v: number) => base[o].set(s, (base[o].get(s) ?? 0) + v);
    for (const l of fixed) {
      const v = tri(l.t, u.get(l.key)!) * (1 + (d.get(l.goods) ?? 0)) * (l.goods === "lab" ? 1 : 1 + sales);
      put("M", l.stage, v); put("P", l.stage, v);
    }
    for (const r of of("cost")) { const w = link(zp, LINK.price), v = tri(three(r, "qty"), w) * tri(three(r, "unit"), w); put("M", r.stage, v); put("P", r.stage, v); }
    for (const r of of("hours")) { const w = link(zh, LINK.hours); for (const o of ["M", "P"] as Opt[]) put(o, r.stage, tri(three(r, col(o)), w) * pay.get(r.ref)! * (1 + taxed.get(r.ref)!)); }
    for (const p of ALL) { const k = tri(contingency(p), link(zc, LINK.spare)) / 100; for (const o of ["M", "P"] as Opt[]) SIM[o].get(p)![i] = (base[o].get(p) ?? 0) * (1 + k); }
  }
}
const memo = new Map<string, Float64Array>();
function at(o: Opt, ps: string[], share: number): number {
  const key = `${o}:${ps.join()}`;
  if (!memo.has(key)) {
    const t = new Float64Array(RUNS);
    for (const p of ps) { const v = SIM[o].get(p)!; for (let i = 0; i < RUNS; i++) t[i] += v[i]; }
    memo.set(key, t.sort());
  }
  return memo.get(key)![Math.floor(share * RUNS)];
}
/** Share of runs that cost no more than the sum of the likely figures. */
const underLikely = (o: Opt) => { const t = all(o, ALL)[1]; at(o, ALL, 0); return memo.get(`${o}:${ALL.join()}`)!.filter((v) => v <= t).length / RUNS; };
const p80 = (o: Opt, ps: string[]) => Math.ceil(at(o, ps, 0.8) / 1000) * 1000;

// ---- Raising money by a crowd campaign. Fees from hardware/funding/campaign-feasibility.md section 5. ----
const FEE = 0.081;      // 5 % platform, 3 % plus $0.30 a pledge
const DROPPED = 0.05;   // pledges whose card fails, judged there
const TAXED = 0.11;     // judged: half of the money still unspent at the year's end, taxed at 21 %, and 0.5 % state business tax
const crowd = (need: number) => { const got = need / (1 - FEE - TAXED); return { fee: got * FEE, tax: got * TAXED, pledged: got / (1 - DROPPED) }; };

const usd = (n: number, step = 100) => `$${(Math.round(n / step) * step).toLocaleString("en-US")}`;
const K = (n: number) => usd(n, 1000);
const n = (x: number) => Math.round(x).toLocaleString("en-US");
const table = (h: string[], b: string[][]) => [h, h.map(() => "---"), ...b].map((r) => `| ${r.join(" | ")} |`).join("\n");
const bold = (xs: string[]) => xs.map((x) => (x ? `**${x}**` : x));
const label = (p: string) => `${p}. ${DETAIL[p][0]}`;
const note = (r: Row) => [r.basis, r.note].filter(Boolean).join(". ");

// Share of the likely cost that has a source, before duty, tax and contingency.
type Item = { id: string; name: string; cost: number; sourced: boolean; basis: string };
const items: Item[] = [
  ...REC.filter((l) => l.row.kind === "fixed" && l.qty > 0).map((l) => ({ id: l.row.id, name: l.row.item, cost: l.total[1], sourced: l.row.basis !== "Judgement", basis: note({ basis: l.row.basis, note: l.row.basis_note }) })),
  ...of("rate").map((r) => ({ id: r.id, name: `${r.item}, ${n(hours(PLAN, ALL, r.id)[1])} hours`, cost: hours(PLAN, ALL, r.id)[1] * three(r, "unit")[1], sourced: r.basis !== "Judgement", basis: `Rate: ${note(r)}. Hours: judgement` })),
  ...of("cost").map((r) => ({ id: r.id, name: r.item, cost: three(r, "qty")[1] * three(r, "unit")[1], sourced: r.basis !== "Judgement", basis: note(r) })),
];
// Before: the one-helmet plan of commit b2d5ea99, worked out in the same way.
const SOURCED_BEFORE = { rates: 46, strict: 12 };
const share = (f: (i: Item) => boolean) => Math.round((100 * items.filter(f).reduce((s, i) => s + i.cost, 0)) / items.reduce((s, i) => s + i.cost, 0));
const sourcedNow = { rates: share((i) => i.sourced), strict: share((i) => i.sourced && !rate.has(i.id)) };

const demoA = ["2"], demoB = ["2", "3A"];
const row4 = (o: Opt, ps: string[]) => { const t = all(o, ps); return [K(t[0]), K(t[1]), K(t[2]), `**${K(p80(o, ps))}**`]; };
const block: Record<string, () => string> = {
  rounds: () => table(["Round", "Stages", "Likely cost", "**Amount to raise** (80 % figure)", "Months: low / likely / high", "What it proves", "Plausible sources"], [
    ...ROUNDS.map((r) => { const ps = partsOf(r.ids); return [`**${r.name}**`, STAGES.filter((s) => r.ids.includes(s.id)).map((s) => s.name).join("; "), K(all(PLAN, ps)[1]), `**${K(p80(PLAN, ps))}**`, r.months, r.proves, r.from]; }),
    ["**All three**", "Two tested helmets", K(all(PLAN, ALL)[1]), `**${K(p80(PLAN, ALL))}** together`, "20 / 30 / 51", "", ""],
    ["Round 4", "Delivery to backers", "Not priced", "Not priced", "-", "That it can be made, approved and sent", "Investors; a campaign only once counsel clears it"],
  ]),
  crowd: () => table(["If this round were raised by a crowd campaign", "Needed for the work", "Platform and card fees", "Set aside for tax", "Pledges needed"], ROUNDS.map((r) => { const need = p80(PLAN, partsOf(r.ids)), c = crowd(need); return [r.name, K(need), K(c.fee), K(c.tax), `**${K(c.pledged)}**`]; })),
  splits: () => {
    const g = (name: string, sets: string[][], why: string) => [name, String(sets.length), sets.map((s) => K(p80(PLAN, s))).join(" + "), why];
    const e = partsOf(["1"]), d = partsOf(["2"]), b = partsOf(["3A-3B"]), h = partsOf(["3C", "4", "5"]);
    return table(["Way to group the stages", "Rounds before delivery", "80 % figure of each", "When it fits"], [
      g("Early tests with the demonstrator, then everything else", [[...e, ...d], [...b, ...h]], "**The fewest that ends in something to show.** Needs one funder to risk the whole of the second round on an EEG kit"),
      g("**Recommended**", [[...e, ...d], b, h], "The second round fits inside one first-phase grant, and proves the safety cut-offs before a mould is paid for"),
      g("Early tests alone, then the demonstrator", [e, d, b, h], "You can pay only for the first tests now. Adds a round and about 5 months"),
    ]);
  },
  stages: () => {
    let run = 0;
    return table(["Stage", "Low", "Likely", "80 % figure", "Months alone: low / likely / high", "What must be proven to go on", "What exists at the end", "Lost if stopped then, likely"], [
      ...STAGES.map((s) => { const t = all(PLAN, s.parts); run += t[1]; return [`**${s.id}. ${s.name}**`, K(t[0]), K(t[1]), `**${K(p80(PLAN, s.parts))}**`, s.months.join(" / "), s.prove, s.exists, K(run)]; }),
      ["**Total**", ...bold([K(all(PLAN, ALL)[0]), K(all(PLAN, ALL)[1]), K(p80(PLAN, ALL))]), "20 / 30 / 51, with overlap", "", "", ""],
      ["6. Delivery to backers", "Not priced", "Not priced", "Not priced", "-", "[BUDGET.md](BUDGET.md) section 9", "A first batch", "-"],
    ]);
  },
  options: () => table(["Way to staff it", "Low", "Likely", "High", "80 % figure", "Paid hours, likely"], (["M", "P"] as Opt[]).map((o) => [o === PLAN ? `**${OPTS[o]}** (recommended)` : OPTS[o], ...row4(o, ALL), n(hours(o, ALL)[1])])),
  optionstages: () => table(["Stage", "Claude does the most: low / likely / high", "80 % figure", "Professionals check everything: low / likely / high", "80 % figure"], [...STAGES.map((s) => [`${s.id}. ${s.name}`, ...(["M", "P"] as Opt[]).flatMap((o) => [all(o, s.parts).map(K).join(" / "), K(p80(o, s.parts))])]), bold(["Total", ...(["M", "P"] as Opt[]).flatMap((o) => [all(o, ALL).map(K).join(" / "), K(p80(o, ALL))])])]),
  parts: () => { const t = all(PLAN, ALL); return table(["Part of the cost", "Low", "Likely", "High", "Share of likely"], ([["Purchases, with duty and sales tax", buy(ALL)], ["People, paid by the hour", people(PLAN, ALL)], ["Other: insurance, ethics board, patent, standards, workspace, tax", other(PLAN, ALL)], ["Contingency", spare(PLAN, ALL)], ["**Total**", t]] as [string, Three][]).map(([l, x]) => [l, ...x.map((v) => K(v)), `${n((100 * x[1]) / t[1])} %`])); },
  detail: () => { let run = 0; return table(["Step", "Purchases", "People", "Other", "Contingency", "**Likely**", "80 % figure", "Likely, all steps so far"], [...ALL.map((p) => { const t = all(PLAN, [p]); run += t[1]; return [label(p), usd(buy([p])[1]), usd(people(PLAN, [p])[1]), usd(other(PLAN, [p])[1]), usd(spare(PLAN, [p])[1]), `**${usd(t[1])}**`, K(p80(PLAN, [p])), usd(run)]; }), bold(["Total", usd(buy(ALL)[1]), usd(people(PLAN, ALL)[1]), usd(other(PLAN, ALL)[1]), usd(spare(PLAN, ALL)[1]), usd(all(PLAN, ALL)[1]), K(p80(PLAN, ALL)), usd(all(PLAN, ALL)[1])])]); },
  demos: () => table(["Demonstrator", "Low", "Likely", "High", "80 % figure"], [["**(a) EEG net, our board and the app.** No stimulation, no light", ...row4(PLAN, demoA)], ["(b) The same, with three to six lit tiles in a closed box on a bench", ...row4(PLAN, demoB)], ["Either one also needs step 1A first: legal, patent and tax advice, insurance", ...row4(PLAN, ["1A"])]]),
  sim: () => `**The likely figures added up, ${K(all(PLAN, ALL)[1])}, are not a safe budget.** Only about ${n(100 * underLikely(PLAN))} runs in 100 came in at or below that sum, because work runs over far more often than under. The middle result is ${K(at(PLAN, ALL, 0.5))}.\n\n` + table(["Chance that the real cost is no higher", ...(["M", "P"] as Opt[]).map((o) => OPTS[o])], [[0.1, "10 %"], [0.5, "50 %"], [0.8, "**80 %, the planning figure**"], [0.9, "90 %"]].map(([q, l]) => [l as string, ...(["M", "P"] as Opt[]).map((o) => K(q === 0.8 ? p80(o, ALL) : at(o, ALL, q as number)))])),
  maturity: () => table(["Step", "Contingency: low / likely / high", "Why"], budgetRows.filter((r) => r.kind === "percent" && r.goods === "all").map((r) => [r.stage.replaceAll(";", ", "), `${three(r, "unit").join(" / ")} %`, r.basis_note])),
  heat: () => {
    const fb = REC.filter((l) => l.row.swing_group === "Heat fallback"), hr = of("hours").filter((r) => r.item.startsWith("Heat fallback"));
    if (!fb.length || !hr.length) throw new Error("no heat fallback lines");
    const b = sum(fb.map((l) => l.total)), h = sum(hr.map((r) => mul(three(r, col(PLAN)), rate.get(r.ref)!)));
    return table(["Heat fallback, before duty, tax and contingency", "Low: the LED is a clear go", "Likely", "High: a full redesign of the cooling"], [
      ["Purchases: second lab visit, fans, covers, larger caps", ...b.map((v) => usd(v))], ["People: fan path, EEG noise, what happens when a fan stops", ...h.map((v) => usd(v))], bold(["Total", ...sum([b, h]).map((v) => usd(v))])]);
  },
  sourced: () => table(["Share of the likely cost with a source", "Before", "Now"], [
    ["Counting people as sourced when their hourly rate has a source", `${SOURCED_BEFORE.rates} %`, `**${sourcedNow.rates} %**`],
    ["The strict count: people never count, because every number of hours is judged", `${SOURCED_BEFORE.strict} %`, `**${sourcedNow.strict} %**`]]),
  largest: () => table(["Line", "What", "Likely cost", "Basis"], [...items].sort((a, b) => b.cost - a.cost).slice(0, 15).map((i) => [i.id, cell(i.name), usd(i.cost), cell(i.basis)])),
  claude: () => table(["Step", "Work", "Note"], of("claude").map((r) => [r.stage, cell(r.item), r.note || "-"])),
  tasks: () => table(["Line", "Class", "Work", "Who", "Hours, Claude does the most: low / likely / high", "Hours, professionals check everything", "What fails without it"], of("hours").map((r) => [r.id.slice(1), r.class, cell(r.item) + (r.note ? `. *${cell(r.note)}*` : ""), rateName(r.ref), three(r, "qty").map(n).join(" / "), three(r, "pro").map(n).join(" / "), cell(r.fails)])),
  hours: () => table(["Who", ...STAGES.map((s) => s.id), "Likely hours", "Low to high", "Likely cost", "Hours if professionals check everything"], [
    ...of("rate").map((r) => { const h = hours(PLAN, ALL, r.id); return [r.item, ...STAGES.map((s) => n(hours(PLAN, s.parts, r.id)[1])), n(h[1]), `${n(h[0])} to ${n(h[2])}`, usd(h[1] * three(r, "unit")[1]), n(hours("P", ALL, r.id)[1])]; }),
    bold(["All paid hours", ...STAGES.map((s) => n(hours(PLAN, s.parts)[1])), n(hours(PLAN, ALL)[1]), `${n(hours(PLAN, ALL)[0])} to ${n(hours(PLAN, ALL)[2])}`, usd(people(PLAN, ALL)[1]), n(hours("P", ALL)[1])])]),
  yours: () => {
    const b = of("yours").map((r) => { const q = three(r, "qty"), u = r.ref ? rate.get(r.ref)! : null; return [r.id, r.stage, r.item, q.map(n).join(" / "), r.note, u ? usd(q[1] * u[1]) : "Only you"]; });
    const h = yours(ALL), swap = of("yours").filter((r) => r.ref).reduce((s, r) => s + three(r, "qty")[1] * rate.get(r.ref)![1], 0);
    return table(["Line", "Step", "Your work", "Hours: low / likely / high", "Skill or training assumed", "Price if someone else does it, likely"], [...b, bold(["Total", "", "", h.map(n).join(" / "), "", usd(swap)])]);
  },
  yourstages: () => table(["", ...STAGES.map((s) => `${s.id}. ${s.name}`), "Total"], [["Your hours, likely", ...STAGES.map((s) => n(yours(s.parts)[1])), n(yours(ALL)[1])]]),
  rates: () => table(["Who", "Low", "Likely", "High", "Basis"], of("rate").map((r) => [r.item, ...three(r, "unit").map((v) => `$${v}`), note(r)])),
  other: () => table(["Line", "Step", "Item", "Low", "Likely", "High", "Basis"], [
    ...of("cost").map((r) => [r.id, r.stage, r.item, ...mul(three(r, "qty"), three(r, "unit")).map((x) => usd(x, 10)), note(r)]),
    ...of("pct").map((t) => [t.id, "All", t.item, ...mul(sum(of("hours").filter((r) => r.ref === t.ref).map((r) => mul(three(r, "qty"), rate.get(r.ref)!))), mul(three(t, "qty"), three(t, "unit"))).map((v) => usd(v, 10)), note(t)]),
    bold(["Total", "", "", ...other(PLAN, ALL).map((v) => usd(v, 10)), ""])]),
  levers: () => {
    const T = all(PLAN, ALL)[1];
    const swap = (f: (r: Row) => number) => ALL.reduce((s, p) => s + of("hours").filter((r) => r.stage === p).reduce((x, r) => x + f(r) * (1 + taxRate(r.ref)[1]), 0) * (1 + contingency(p)[1] / 100), 0);
    const base = swap((r) => three(r, "qty")[1] * rate.get(r.ref)![1]);
    const L: [string, number][] = [
      ["Every paid task takes its high hours", swap((r) => three(r, "qty")[2] * rate.get(r.ref)![1]) - base],
      ["Professionals must check everything", all("P", ALL)[1] - T],
      ["Every hourly rate is at its high figure", swap((r) => three(r, "qty")[1] * rate.get(r.ref)![2]) - base],
      ["Every purchase is at its high price", ALL.reduce((s, p) => s + (buy([p])[2] - buy([p])[1]) * (1 + contingency(p)[1] / 100), 0)],
      ["You can do none of the hands-on work, and a technician does it", ALL.reduce((s, p) => s + of("yours").filter((r) => r.stage === p && r.ref).reduce((x, r) => x + three(r, "qty")[1] * rate.get(r.ref)![1], 0) * (1 + contingency(p)[1] / 100), 0)],
      ["Every paid task takes its low hours", swap((r) => three(r, "qty")[0] * rate.get(r.ref)![1]) - base],
    ];
    return table(["If this happens", "Change to the likely total", "New likely total"], L.map(([l, d]) => [l, `${d < 0 ? "−" : "+"}${K(Math.abs(d))}`, K(T + d)]));
  },
};

function chart(): string {
  const W = 940, left = 210, right = 190, top = 118, step = 56, gap = 34, plot = W - left - right;
  const data = STAGES.map((s) => { const parts = buy(s.parts)[1], t = all(PLAN, s.parts)[1], share = parts / (parts + people(PLAN, s.parts)[1] + other(PLAN, s.parts)[1]); return { s, t, parts: t * share, hi: p80(PLAN, s.parts), round: ROUNDS.findIndex((r) => r.ids.includes(s.id)) }; });
  const max = Math.ceil(Math.max(...data.map((d) => d.hi)) / 50000) * 50000;
  const x = (v: number) => +(left + (plot * v) / max).toFixed(1);
  const base = top + step * data.length + gap * (ROUNDS.length - 1), H = base + 40;
  const o = [`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#191919">`,
    `<title>Cost of each stage, two helmets</title>`, `<rect width="${W}" height="${H}" fill="#ffffff"/>`,
    `<text x="24" y="30" font-size="18" font-weight="bold">Cost of each stage, two helmets</text>`,
    `<text x="24" y="51" fill="#666666">US dollars, with duty, sales tax and contingency. Claude does the most, minimum safe outside help.</text>`,
    `<rect x="24" y="66" width="12" height="12" fill="#174f8c"/><text x="42" y="77">People and other, likely</text>`,
    `<rect x="200" y="66" width="12" height="12" fill="#8fbdf0"/><text x="218" y="77">Purchases, likely</text>`,
    `<path d="M340 64 V80" stroke="#191919" stroke-width="3"/><text x="350" y="77">Planning figure, about 80 % sure</text>`];
  const tick = max > 200000 ? 50000 : 25000;
  for (let v = 0; v <= max; v += tick) o.push(`<path d="M${x(v)} ${top - 6} V${base}" stroke="${v ? "#e6e6e6" : "#9c9c9c"}"/>`, `<text x="${x(v)}" y="${base + 20}" text-anchor="middle" fill="#666666">$${v / 1000}k</text>`);
  data.forEach((d, i) => {
    const y = top + step * i + gap * d.round + 10, h = 24, split = x(d.t - d.parts);
    if (i === 0 || data[i - 1].round !== d.round) o.push(`<text x="24" y="${y - 8}" font-weight="bold" fill="#174f8c">${ROUNDS[d.round].name}: raise ${K(p80(PLAN, partsOf(ROUNDS[d.round].ids)))}</text>`);
    o.push(`<text x="${left - 12}" y="${y + 17}" text-anchor="end">${d.s.id}. ${d.s.name}</text>`,
      `<rect x="${left}" y="${y}" width="${+(split - left).toFixed(1)}" height="${h}" fill="#174f8c"/>`,
      `<rect x="${split + 1}" y="${y}" width="${+(x(d.t) - split - 1).toFixed(1)}" height="${h}" fill="#8fbdf0"/>`,
      `<path d="M${x(d.hi)} ${y - 4} V${y + h + 4}" stroke="#191919" stroke-width="3"/>`,
      `<text x="${x(d.hi) + 9}" y="${y + 17}" stroke="#ffffff" stroke-width="4" paint-order="stroke">${K(d.t)}, plan <tspan font-weight="bold">${K(d.hi)}</tspan></text>`);
  });
  o.push("</svg>");
  return o.join("\n") + "\n";
}

if (process.argv.includes("--json")) {
  const row = (name: string, ps: string[]) => ({ name, point: all(PLAN, ps), p80: at(PLAN, ps, 0.8), p80Rounded: p80(PLAN, ps) });
  console.log(JSON.stringify({ stages: STAGES.map((s) => row(`${s.id}. ${s.name}`, s.parts)), rounds: ROUNDS.map((r) => row(r.name, partsOf(r.ids))), total: row("Total", ALL), purchases: total(REC) }));
  process.exit(0);
}

const used = new Set<string>();
const files: [string, string][] = ["BUDGET.md", "outside-costs.md", "cash-plan.md"].map((f) => {
  const old = readFileSync(join(dir, f), "utf8");
  return [f, old.replace(/<!-- total:(\w+) -->[\s\S]*?<!-- \/total -->/g, (_, k: string) => { if (!block[k]) throw new Error(`${f}: no block ${k}`); used.add(k); return `<!-- total:${k} -->\n${block[k]()}\n<!-- /total -->`; })];
});
files.push(["budget-by-stage.svg", chart()]);
for (const [f, want] of files) {
  const path = join(dir, f), same = existsSync(path) && readFileSync(path, "utf8") === want;
  if (!same && check) problems.push(`${f}: out of date, run without --check`);
  else if (!same) writeFileSync(path, want);
}
for (const k of Object.keys(block)) if (!used.has(k)) problems.push(`no document uses the block ${k}`);
if (process.argv.includes("--print")) for (const [k, f] of Object.entries(block)) console.log(`\n== ${k}\n${f()}`);
for (const p of problems) console.error(p);
for (const o of ["M", "P"] as Opt[]) console.log(`${OPTS[o]}: ${all(o, ALL).map(K).join(" / ")}, 80 % ${K(p80(o, ALL))}`);
console.log(problems.length ? `FAILED: ${problems.length} problems` : "tables, chart and hours OK");
process.exit(problems.length ? 1 : 0);
