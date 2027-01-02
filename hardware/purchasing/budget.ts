#!/usr/bin/env bun
/**
 * Purchases only. Builds the "auto" tables in BUDGET.md from budget.csv, and gives the same figures to
 * outside-costs.ts, which adds people and other costs and builds the "total" tables and the chart.
 *
 *   bun hardware/purchasing/budget.ts           rewrite the tables
 *   bun hardware/purchasing/budget.ts --check   exit 1 if BUDGET.md differs from the csv,
 *                                               a shopping-list id is missing or counted twice,
 *                                               a copied price differs from shopping-list.csv,
 *                                               or a fitted T1 part has no budget line
 *
 * After a change to budget.csv, run this file and then outside-costs.ts.
 *
 * A "fixed" row is a quantity times a price. A "percent" row is worked out here for each stage, in this order:
 * duty on its own kind of goods, sales tax on goods with their duty, then contingency on everything.
 */
import { readFileSync, writeFileSync } from "fs";
import { join } from "path";

const DIR = import.meta.dir;
const DESIGN = join(DIR, "../design");
export type Row = Record<string, string>;
export type Three = [number, number, number];

export function parseCsv(file: string): Row[] {
  const text = readFileSync(file, "utf8");
  const rows: string[][] = [[]];
  let cell = "", quoted = false;
  for (let i = 0; i < text.length; i++) {
    const c = text[i];
    if (quoted) {
      if (c === '"' && text[i + 1] === '"') { cell += '"'; i++; }
      else if (c === '"') quoted = false;
      else cell += c;
    } else if (c === '"') quoted = true;
    else if (c === "," || c === "\n") {
      rows[rows.length - 1].push(cell);
      cell = "";
      if (c === "\n") rows.push([]);
    } else if (c !== "\r") cell += c;
  }
  const [head, ...body] = rows.filter((r) => r.length);
  return body.map((r) => {
    if (r.length !== head.length) throw new Error(`${file}: row ${r[0]} has ${r.length} cells, not ${head.length}`);
    return Object.fromEntries(head.map((h, i) => [h, r[i]]));
  });
}

export const rows = parseCsv(join(DIR, "budget.csv"));
const shopping = parseCsv(join(DIR, "shopping-list.csv"));
const register = parseCsv(join(DESIGN, "parts/parts-register.csv"));
const bench = parseCsv(join(DESIGN, "test/bench-matrix.csv")).filter((r) => r.Tier.startsWith("T1"));

/** Stage code: name, and the question it answers. */
export const STAGES: Record<string, [string, string]> = {
  "1A": ["Advice first", "May any of this be shown, sold or tested on people, and what can still be patented?"],
  "1B": ["Weight test", "Can people wear 2 kg?"],
  "1C": ["LED lab result", "Is the near-infrared LED efficient enough to need no fan?"],
  "1D": ["Three-socket test piece", "Do the catch, seal and heat path work?"],
  "2": ["EEG demonstrator", "Can our own board and net show a live EEG signal on the app?"],
  "3A": ["Lit tiles on the bench", "Do six tiles light, cool and cut off safely, away from people?"],
  "3B": ["Main boards on the bench", "Do the boards and every safety cut-off work?"],
  "3C": ["Helmet 1 built", "Does it go together, and do all parts work at once?"],
  "4": ["Helmet 2 built", "Can it be built twice?"],
  "5": ["Both helmets tested", "Is it safe and good enough to go on?"],
};
const CATS = ["Components and LEDs", "Circuit boards", "Helmet parts", "Accessories", "Lab gear", "Development tools", "Fixtures and tester", "Outside labs", "Shipping, duty and tax", "Contingency"];

const problems: string[] = [];
const ids = new Set<string>();
const list = (s: string) => s.split(";").map((x) => x.trim()).filter(Boolean);
const unit = (r: Row): Three => [Number(r.unit_low), Number(r.unit_likely), Number(r.unit_high)];
for (const r of rows) {
  if (ids.has(r.id)) problems.push(`duplicate id ${r.id}`);
  ids.add(r.id);
  const [a, b, c] = unit(r);
  if (!(a <= b && b <= c)) problems.push(`${r.id}: low, likely and high are out of order`);
  if (r.kind !== "none" && !CATS.includes(r.category)) problems.push(`${r.id}: unknown category ${r.category}`);
  if (r.kind === "fixed" && !["shared", "first", "second"].includes(r.for)) problems.push(`${r.id}: unknown "for" ${r.for}`);
  if (r.kind === "fixed" && !STAGES[r.stage]) problems.push(`${r.id}: unknown stage ${r.stage}`);
}

// Each shopping-list id appears once, and copied prices still agree with that list.
const listed = new Map(shopping.map((r) => [r.id, r]));
const usedBy = new Map<string, string>();
for (const r of rows) {
  const refs = list(r.shopping_ids);
  for (const s of refs) {
    if (!listed.has(s)) problems.push(`${r.id}: no shopping-list row ${s}`);
    if (usedBy.has(s)) problems.push(`shopping-list ${s} is counted twice: ${usedBy.get(s)} and ${r.id}`);
    usedBy.set(s, r.id);
  }
  if (r.kind === "fixed" && r.basis === "Shopping list" && refs.length) {
    const items = refs.map((s) => listed.get(s)!).filter(Boolean);
    const sum = (k: string) => items.reduce((t, i) => t + Number(i[k]) * Number(i.qty_buy), 0);
    if (Math.abs(sum("unit_usd_low") - Number(r.unit_low)) > 0.01 || Math.abs(sum("unit_usd_high") - Number(r.unit_high)) > 0.01)
      problems.push(`${r.id}: price differs from the shopping list, which gives ${sum("unit_usd_low").toFixed(2)} to ${sum("unit_usd_high").toFixed(2)}`);
  }
}
for (const s of listed.keys()) if (!usedBy.has(s)) problems.push(`shopping-list ${s} has no budget line`);

// Every part fitted to a T1 helmet is in at least one line.
const covered = new Set<string>();
for (const r of rows)
  for (const p of list(r.parts_ids)) {
    const [a, b] = p.split("..").map((x) => Number(x.replace("PR-", "")));
    for (let i = a; i <= (b ?? a); i++) covered.add(`PR-${String(i).padStart(4, "0")}`);
  }
const partIds = new Set(register.map((r) => r.part_id));
for (const p of covered) if (!partIds.has(p)) problems.push(`no parts-register row ${p}`);
const fitted = register.filter((r) => r.tier === "T1" && r.qty_per_helmet !== "0");
for (const p of fitted) if (!covered.has(p.part_id)) problems.push(`fitted part ${p.part_id} (${p.item}) has no budget line`);

// Work out every line, percent rows included.
export type Line = { row: Row; stage: string; qty: number; total: Three };
export const add = (a: Three, b: Three): Three => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
export const total = (ls: Line[]) => ls.reduce((t, l) => add(t, l.total), [0, 0, 0] as Three);
export const inStage = (spec: string, s: string) => spec === "*" || list(spec).includes(s);
/** The three contingency rates of a stage, in percent. */
export const contingency = (s: string): Three => {
  const found = rows.filter((r) => r.kind === "percent" && r.goods === "all" && inStage(r.stage, s));
  if (found.length !== 1) throw new Error(`stage ${s} has ${found.length} contingency rows`);
  return unit(found[0]);
};
function lines(): Line[] {
  const out: Line[] = [];
  for (const stage of Object.keys(STAGES)) {
    const here: Line[] = rows.filter((r) => r.kind === "fixed" && r.stage === stage).map((row) => {
      const qty = Number(row.qty);
      return { row, stage, qty, total: unit(row).map((u) => u * qty) as Three };
    });
    const pct = (test: (r: Row) => boolean, base: Line[]) =>
      rows.filter((r) => r.kind === "percent" && test(r) && inStage(r.stage, stage)).map((row) => {
        const on = total(base.filter((l) => ["all", "taxable", l.row.goods].includes(row.goods)));
        return { row, stage, qty: 1, total: on.map((v, i) => (v * unit(row)[i]) / 100) as Three };
      });
    here.push(...pct((r) => r.goods !== "all" && r.goods !== "taxable", [...here]));
    here.push(...pct((r) => r.goods === "taxable", here.filter((l) => l.row.goods !== "lab")));
    here.push(...pct((r) => r.goods === "all", [...here]));
    out.push(...here);
  }
  return out;
}
export const REC = lines();

export const round = (n: number, to = 10) => Math.round(n / to) * to;
export const money = (n: number, to = 10) => `$${round(n, to).toLocaleString("en-US")}`;
export const three = (t: Three, to = 10) => t.map((v) => money(v, to)).join(" | ");
export const cell = (s: string) => s.replace(/[\\|]/g, "\\$&") || "-";

const ENQUIRY: Record<string, string> = {
  "Carbon shell": "Send a sketch to two or three composite shops in western Washington and ask for one shell, mould included",
  "Mu-metal layer": "Ask Magnetic Shield and MuShield for one formed, annealed bowl",
  "Controller boards": "Ask two board makers for a 4-layer rigid-flex board of 191 × 148 mm, five pieces, and for all seven on one panel",
  "Tile LEDs": "The Luminus question in the shopping list, with prices at 20, 700, 1,000 and 1,600. Ask Digi-Key for the red LED at 1,700",
  "Accessories": "Ask one maker each for a flat headphone driver pair and for goggle LEDs. No part exists on paper yet",
  "Head board": "Ask for an assembly price for one board with a 264-ball processor, two sides, five pieces",
  "Outside labs": "Ask Element or CKC in Bothell for a day rate, and two light labs for IEC 62471 on a prototype",
  "Test piece": "Question 8 of the shopping list, to JLCPCB",
  "LED lab": "Message 8 of quote-requests.md, to three labs",
  "Heat fallback": "None yet. The LED lab result (step 1C) decides whether any of it is needed",
  "EEG net": "Ask EasyCap or g.tec for 25 rings and lead wire",
  "Tile housings": "Ask one print shop for 20 small bodies in three materials",
};

const USES: [string, RegExp, string, string][] = [
  ["Oscilloscope", /oscilloscope/i, "Buy", "Used at every stage from the demonstrator on"],
  ["Light sensor, sphere or photodiode", /sphere|reference detector|photodiode|radiometer|photometer/i, "Buy a small kit; lab makes the references", "Too many uses to send out. Not needed for the LED test itself"],
  ["Force gauge", /force gauge/i, "Buy", "First needed for the test piece"],
  ["Thermocouples", /thermocouple/i, "Buy", "Cheap"],
  ["Current logger", /precision (current )?logger/i, "Buy one bench meter", "Rental saves about $500 only if all stimulation tests fit in one week"],
  ["Logic analyser or programmer", /logic (analyser|source)|pattern source|programmer/i, "Buy", "Also finds faults in bring-up, which the matrix does not count"],
  ["Break-out boards", /break-out/i, "Make", "Own design"],
  ["Precision or current source", /precision source|current source/i, "Buy a signal generator and make a divider", ""],
  ["Electronic load", /electronic load|, load|and load/i, "Buy", "Four uses, and the 24 V converter needs many trials"],
  ["Reference magnetometer, field coil", /magnetometer|field coil/i, "Buy a small sensor; lab for shielding", ""],
  ["Micro-ohmmeter", /micro-ohm/i, "Rent", "Do all uses in one week"],
  ["Insulation or high-ohm meter", /insulation|high-ohm/i, "Rent", "$28 a day seen; buying a 5 kV one is $1,400 or more"],
  ["Current probe", /current probe/i, "Rent if quoted under about $200, else buy", "Also used in the converter noise test"],
  ["Thermal camera", /thermal camera/i, "Buy a phone one", "Finds board faults too"],
  ["Temperature chamber", /chamber/i, "Leave out", "Factory test, not needed for two prototypes"],
  ["Spectrometer, radio tester, measuring machine, drop camera", /spectro|radio tester|RF source|coordinate|high-speed/i, "Outside lab, or leave out", "One or two uses each"],
];

const block: Record<string, () => string> = {
  categories: () => {
    const all = total(REC)[1];
    const out = ["| Category | Low | Likely | High | Share of likely |", "|---|---|---|---|---|"];
    for (const c of CATS) {
      const t = total(REC.filter((l) => l.row.category === c));
      out.push(`| ${c} | ${three(t)} | ${Math.round((100 * t[1]) / all)} % |`);
    }
    out.push(`| **Total** | ${three(total(REC))} | 100 % |`);
    return out.join("\n");
  },
  second: () => {
    const of = (f: string) => REC.filter((l) => l.row.kind === "fixed" && l.row.for === f && ["3C", "4"].includes(l.stage));
    const out = ["| Kind of cost, stages 3C and 4, before duty and tax | Low | Likely | High |", "|---|---|---|---|"];
    for (const [f, n] of [["first", "Only for helmet 1"], ["shared", "Once for both: moulds, set-up, bare boards in fives, second tries"], ["second", "Only for helmet 2"]])
      out.push(`| ${n} | ${three(total(of(f)))} |`);
    return out.join("\n");
  },
  swing: () => {
    const g = new Map<string, Three>();
    for (const l of REC) if (l.row.swing_group) g.set(l.row.swing_group, add(g.get(l.row.swing_group) ?? [0, 0, 0], l.total));
    const top = [...g].sort((a, b) => b[1][2] - b[1][0] - (a[1][2] - a[1][0])).slice(0, 8);
    const out = ["| Rank | Item | Low | Likely | High | Spread | Free enquiry that would firm it |", "|---|---|---|---|---|---|---|"];
    top.forEach(([k, t], i) => {
      if (!ENQUIRY[k]) problems.push(`no enquiry text for ${k}`);
      out.push(`| ${i + 1} | ${i < 5 ? `**${k}**` : k} | ${three(t)} | ${money(t[2] - t[0])} | ${ENQUIRY[k]} |`);
    });
    return out.join("\n");
  },
  basis: () => {
    const fixed = REC.filter((l) => l.row.kind === "fixed" && l.qty > 0);
    const all = total(fixed)[1];
    // Share of the likely purchase cost in the one-helmet budget of commit b2d5ea99, before this rebuild.
    const names: Record<string, [string, number]> = {
      "Shopping list": ["Copied from the shopping list, where most are search extracts or estimates", 17],
      "Search extract": ["A price or range for the same thing, seen in a search result", 15],
      Comparable: ["Worked out from a similar thing with a price", 26],
      Judgement: ["No price found. A guess with a wide range", 41],
    };
    const out = ["| Basis | Meaning | Lines | Likely | Share | Share before the rebuild |", "|---|---|---|---|---|---|"];
    for (const [k, [n, was]] of Object.entries(names)) {
      const ls = fixed.filter((l) => l.row.basis === k);
      const t = total(ls)[1];
      out.push(`| ${k} | ${n} | ${ls.length} | ${money(t)} | ${Math.round((100 * t) / all)} % | ${was} % |`);
    }
    if (fixed.some((l) => !names[l.row.basis])) problems.push("a line has an unknown basis");
    return `Purchases only, before duty, tax and contingency.\n\n${out.join("\n")}`;
  },
  uses: () => {
    const out = [`Counted from the ${bench.length} T1 rows of [bench-matrix.csv](../design/test/bench-matrix.csv).`, "", "| Gear | Rows that need it | Choice | Why |", "|---|---|---|---|"];
    for (const [n, re, choice, why] of USES) out.push(`| ${n} | ${bench.filter((r) => re.test(r.Instrument)).length} | ${choice} | ${cell(why)} |`);
    return out.join("\n");
  },
  gaps: () => {
    const none = fitted.filter((r) => r.status === "no candidate"), und = fitted.filter((r) => r.status === "undesigned");
    const out = [
      `Of the ${fitted.length} kinds of part fitted to a T1 helmet, **${und.length} have no design and ${none.length} have no part chosen or suggested**: ${Math.round((100 * (none.length + und.length)) / fitted.length)} % in all.`,
      "", "| Assembly | Kinds of part | No design | No candidate | Those with no candidate |", "|---|---|---|---|---|"];
    for (const a of [...new Set(fitted.map((r) => r.assembly))]) {
      const f = (rs: Row[]) => rs.filter((r) => r.assembly === a);
      if (f(none).length + f(und).length) out.push(`| ${a} | ${f(fitted).length} | ${f(und).length} | ${f(none).length} | ${cell(f(none).map((r) => r.item.split(",")[0]).join("; "))} |`);
    }
    return out.join("\n");
  },
  notbought: () => ["| Shopping-list rows | Item | Why it is not counted |", "|---|---|---|",
    ...rows.filter((r) => r.kind === "none").map((r) => `| ${list(r.shopping_ids).join(", ") || "-"} | ${cell(r.item)} | ${cell(r.basis_note)} |`)].join("\n"),
};
for (const s of Object.keys(STAGES))
  block[`stage${s}`] = () => {
    const ls = REC.filter((l) => l.stage === s);
    if (!ls.some((l) => l.row.kind === "fixed")) return "Nothing is bought in this stage.";
    const out = ["| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |", "|---|---|---|---|---|---|---|"];
    for (const l of ls) {
      const r = l.row, u = unit(r);
      if (r.kind === "percent" && l.total[2] === 0) continue;
      const each = r.kind === "percent" ? `${u.join(" / ")} %` : u.map((v) => (v < 10 ? `$${v.toFixed(2)}` : money(v, 1))).join(" / ");
      const why = [r.basis, r.basis_note].filter(Boolean).join(". ");
      out.push(`| ${r.id} | ${cell(r.item.replace(/, percent$/, ""))} | ${r.kind === "percent" ? "-" : l.qty} | ${each} | ${money(l.total[1])} | ${cell(why)} | ${list(r.shopping_ids).join(", ") || "-"} |`);
    }
    return `**Purchases: ${three(total(ls)).replace(/ \| /g, " / ")} (low / likely / high).** People are not in this table.\n\n${out.join("\n")}`;
  };

function main() {
  const file = join(DIR, "BUDGET.md");
  const used = new Set<string>();
  const old = readFileSync(file, "utf8");
  const md = old.replace(/<!-- auto:(\w+) -->[\s\S]*?<!-- \/auto -->/g, (_, name) => {
    if (!block[name]) throw new Error(`no generated block called ${name}`);
    used.add(name);
    return `<!-- auto:${name} -->\n${block[name]()}\n<!-- /auto -->`;
  });
  for (const b of Object.keys(block)) if (!used.has(b)) problems.push(`BUDGET.md has no ${b} block`);
  if (!process.argv.includes("--check")) writeFileSync(file, md);
  else if (old !== md) problems.push("BUDGET.md differs from budget.csv");
  for (const p of problems) console.error(p);
  console.log(`purchases, two helmets: ${three(total(REC), 100).replace(/ \| /g, " / ")}`);
  console.log(problems.length ? `FAILED: ${problems.length} problems` : `${rows.length} rows OK`);
  process.exit(problems.length ? 1 : 0);
}
if (import.meta.main) main();
