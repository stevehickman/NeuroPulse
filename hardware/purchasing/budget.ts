#!/usr/bin/env bun
/**
 * Builds the tables in BUDGET.md and the chart budget-by-stage.svg from budget.csv.
 *
 *   bun hardware/purchasing/budget.ts           rewrite them
 *   bun hardware/purchasing/budget.ts --check   exit 1 if BUDGET.md or the chart differs from the csv,
 *                                               a shopping-list id is missing or counted twice,
 *                                               a copied price differs from shopping-list.csv,
 *                                               or a fitted T1 part has no budget line
 *
 * A "fixed" row is a quantity times a price. A "percent" row is worked out here for each stage, in this order:
 * duty on its own kind of goods, sales tax on goods with their duty, then contingency on everything.
 * Text between "<!-- auto:NAME -->" and "<!-- /auto -->" is generated.
 */
import { existsSync, readFileSync, writeFileSync } from "fs";
import { join } from "path";

const DIR = import.meta.dir;
const DESIGN = join(DIR, "../design");
type Row = Record<string, string>;
type Three = [number, number, number];

function parseCsv(file: string): Row[] {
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

const rows = parseCsv(join(DIR, "budget.csv"));
const shopping = parseCsv(join(DIR, "shopping-list.csv"));
const register = parseCsv(join(DESIGN, "parts/parts-register.csv"));
const bench = parseCsv(join(DESIGN, "test/bench-matrix.csv")).filter((r) => r.Tier.startsWith("T1"));

const STAGES: Record<string, [string, string]> = {
  "1": ["Weight test", "Can people wear 2 kg?"],
  "2": ["LED lab result", "Is the near-infrared LED efficient enough to need no fan?"],
  "3": ["Three-socket test piece", "One shell, or back to two bowls?"],
  "4": ["Electronics start", "Can the main processor's converter be used near the EEG?"],
  "5": ["Board bring-up", "Do the boards, the safety cut-offs and six lit tiles work on the bench?"],
  "6": ["First full helmet built", "Does it go together, and do all parts work at once?"],
  "7": ["Helmet tested", "Is it safe and good enough to go on?"],
};
const PATHS = ["cheapest", "recommended", "full"] as const;
type Path = (typeof PATHS)[number];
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

// Work out every line for one path, percent rows included.
type Line = { row: Row; stage: string; qty: number; total: Three };
const add = (a: Three, b: Three): Three => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const total = (ls: Line[]) => ls.reduce((t, l) => add(t, l.total), [0, 0, 0] as Three);
const inStage = (spec: string, s: string) => {
  if (spec === "*") return true;
  const [a, b] = spec.split("-");
  return Number(s) >= Number(a) && Number(s) <= Number(b ?? a);
};
function lines(path: Path): Line[] {
  const out: Line[] = [];
  for (const stage of Object.keys(STAGES)) {
    const here: Line[] = rows.filter((r) => r.kind === "fixed" && r.stage === stage).map((row) => {
      const qty = Number(row[`qty_${path}`]);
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
const byPath = Object.fromEntries(PATHS.map((p) => [p, lines(p)])) as Record<Path, Line[]>;
const REC = byPath.recommended;

// Range if the lines miss separately, not all together. Lines in one swing group move as one.
function band(ls: Line[]): [number, number] {
  const fixed = ls.filter((l) => l.row.kind === "fixed");
  const groups = new Map<string, Three>();
  for (const l of fixed) {
    const k = l.row.swing_group || l.row.id;
    groups.set(k, add(groups.get(k) ?? [0, 0, 0], l.total));
  }
  const scale = total(ls)[1] / total(fixed)[1];
  let down = 0, up = 0;
  for (const [a, b, c] of groups.values()) { down += (b - a) ** 2; up += (c - b) ** 2; }
  return [total(ls)[1] - scale * Math.sqrt(down), total(ls)[1] + scale * Math.sqrt(up)];
}

const round = (n: number, to = 10) => Math.round(n / to) * to;
const money = (n: number, to = 10) => `$${round(n, to).toLocaleString("en-US")}`;
const three = (t: Three, to = 10) => t.map((v) => money(v, to)).join(" | ");
const cap = (s: string) => s[0].toUpperCase() + s.slice(1);
const cell = (s: string) => s.replace(/\|/g, "\\|") || "-";
const upTo = (ls: Line[], s: string) => ls.filter((l) => Number(l.stage) <= Number(s));

const ENQUIRY: Record<string, string> = {
  "Carbon shell": "Send a sketch to two or three composite shops in western Washington and ask for one shell, mould included",
  "Mu-metal layer": "Ask Magnetic Shield and MuShield for one formed, annealed bowl",
  "Controller boards": "Ask two board makers for a 4-layer rigid-flex board of 118 × 131 mm, five pieces, and for all seven on one panel",
  "Tile LEDs": "The Luminus question in the shopping list, with prices at 15, 700 and 1,000",
  "Accessories": "Ask one maker each for a flat headphone driver pair and for goggle LEDs. No part exists on paper yet",
  "Head board": "Ask for an assembly price for one board with a 264-ball processor, two sides, five pieces",
  "Outside labs": "Ask Element or CKC in Bothell for a day rate, and two light labs for IEC 62471 on a prototype",
  "Test piece": "Question 8 of the shopping list, to JLCPCB",
  "LED lab": "Question 11 of the shopping list, to three labs",
  "EEG net": "Ask EasyCap or g.tec for 25 rings and lead wire",
  "Tile housings": "Ask one print shop for 24 small bodies in three materials",
};

const USES: [string, RegExp, string, string][] = [
  ["Oscilloscope", /oscilloscope/i, "Buy", "Used at every stage from 4 on"],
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
  ["Temperature chamber", /chamber/i, "Leave out", "Factory test, not needed for one prototype"],
  ["Spectrometer, radio tester, measuring machine, drop camera", /spectro|radio tester|RF source|coordinate|high-speed/i, "Outside lab, or leave out", "One or two uses each"],
];

const block: Record<string, () => string> = {
  headline: () => {
    const t = total(REC), [a, b] = band(REC);
    const s7 = (p: Path) => `**${money(total(byPath[p])[1], 100)}**`;
    return `**Recommended budget: ${money(t[1], 100)}, from ${money(t[0], 100)} to ${money(t[2], 100)}.** ` +
      `Every price being low, or every price being high, at once is unlikely. If prices miss separately, expect about ${money(a, 1000)} to ${money(b, 1000)}.\n\n` +
      `Likely cost of the cheapest path: ${s7("cheapest")}. Of the full path: ${s7("full")}.`;
  },
  paths: () => {
    const what: Record<Path, string> = {
      cheapest: "Bench system: printed shell, six lit tiles, main boards, one EEG net. **Not a complete helmet**",
      recommended: "One complete helmet with 20 tiles, spares, and a printed second shell for rough tests",
      full: "Two complete helmets, one more spin of the hard boards, more owned gear",
    };
    return ["| Path | What you get | Low | Likely | High |", "|---|---|---|---|---|",
      ...PATHS.map((p) => `| ${cap(p)} | ${what[p]} | ${three(total(byPath[p]), 100)} |`)].join("\n");
  },
  gates: () => {
    const out = ["| Stage | Decision it pays for | Low | Likely | High | Likely, all stages so far |", "|---|---|---|---|---|---|"];
    for (const [s, [n, q]] of Object.entries(STAGES))
      out.push(`| ${s}. ${n} | ${q} | ${three(total(REC.filter((l) => l.stage === s)))} | ${money(total(upTo(REC, s))[1])} |`);
    out.push(`| **Total** | | ${three(total(REC))} | ${money(total(REC)[1])} |`);
    return out.join("\n");
  },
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
  compare: () => {
    const out = ["| Stage | Cheapest: low to high | Cheapest, likely | Recommended, likely | Full, likely | Full: low to high |", "|---|---|---|---|---|---|"];
    const r = (t: Three) => `${money(t[0])} to ${money(t[2])}`;
    for (const [s, [n]] of Object.entries(STAGES)) {
      const [c, m, f] = PATHS.map((p) => total(byPath[p].filter((l) => l.stage === s)));
      out.push(`| ${s}. ${n} | ${r(c)} | ${money(c[1])} | ${money(m[1])} | ${money(f[1])} | ${r(f)} |`);
    }
    const [c, m, f] = PATHS.map((p) => total(byPath[p]));
    out.push(`| **Total** | ${r(c)} | ${money(c[1])} | ${money(m[1])} | ${money(f[1])} | ${r(f)} |`);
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
    const names: Record<string, string> = {
      "Shopping list": "Copied from the shopping list, where most are search extracts or estimates",
      "Search extract": "A price or range for the same thing, seen in a search result",
      Comparable: "Worked out from a similar thing with a price",
      Judgement: "No price found. A guess with a wide range",
    };
    const out = ["| Basis | Meaning | Lines | Likely | Share |", "|---|---|---|---|---|"];
    for (const [k, n] of Object.entries(names)) {
      const ls = fixed.filter((l) => l.row.basis === k);
      const t = total(ls)[1];
      out.push(`| ${k} | ${n} | ${ls.length} | ${money(t)} | ${Math.round((100 * t) / all)} % |`);
    }
    if (fixed.some((l) => !names[l.row.basis])) problems.push("a line has an unknown basis");
    return `Before duty, tax and contingency.\n\n${out.join("\n")}`;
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
    const out = ["| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |", "|---|---|---|---|---|---|---|"];
    for (const l of ls) {
      const r = l.row, u = unit(r);
      if (r.kind === "percent" && total([l])[2] === 0) continue;
      const each = r.kind === "percent" ? `${u.join(" / ")} %` : u.map((v) => (v < 10 ? `$${v.toFixed(2)}` : money(v, 1))).join(" / ");
      const qty = r.kind === "percent" ? "-" : PATHS.map((p) => r[`qty_${p}`]).join(" / ");
      const why = [r.basis, r.basis_note].filter(Boolean).join(". ");
      out.push(`| ${r.id} | ${cell(r.item.replace(/, percent$/, ""))} | ${qty} | ${each} | ${money(l.total[1])} | ${cell(why)} | ${list(r.shopping_ids).join(", ") || "-"} |`);
    }
    return `**Stage total: ${three(total(ls)).replace(/ \| /g, " / ")} (low / likely / high).**\n\n${out.join("\n")}`;
  };

function chart(): string {
  const W = 920, left = 230, right = 200, top = 92, step = 46, plot = W - left - right;
  const data = Object.entries(STAGES).map(([s, [n]]) => ({ s, n, t: total(REC.filter((l) => l.stage === s)), c: total(upTo(REC, s))[1] }));
  const max = Math.ceil(Math.max(...data.map((d) => d.t[2])) / 10000) * 10000;
  const x = (v: number) => +(left + (plot * v) / max).toFixed(1);
  const H = top + step * data.length + 52, base = top + step * data.length;
  const o = [`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#191919">`,
    `<title>Prototype spending by stage, recommended path</title>`, `<rect width="${W}" height="${H}" fill="#ffffff"/>`,
    `<text x="24" y="32" font-size="18" font-weight="bold">Prototype spending by stage, recommended path</text>`,
    `<text x="24" y="54" fill="#666666">Bar: likely cost. Thin line: low to high. US dollars, with duty, sales tax and contingency.</text>`,
    `<text x="${W - 24}" y="${top - 12}" text-anchor="end" fill="#666666">Likely total so far</text>`];
  const tick = max > 60000 ? 20000 : 10000;
  for (let v = 0; v <= max; v += tick) {
    o.push(`<path d="M${x(v)} ${top - 4} V${base}" stroke="${v ? "#e6e6e6" : "#9c9c9c"}"/>`);
    o.push(`<text x="${x(v)}" y="${base + 20}" text-anchor="middle" fill="#666666">$${v / 1000}k</text>`);
  }
  data.forEach((d, i) => {
    const y = top + step * i + 8, w = Math.max(3, x(d.t[1]) - left), r = Math.min(4, w / 2), h = 18;
    o.push(`<text x="${left - 12}" y="${y + 14}" text-anchor="end">${d.s}. ${d.n}</text>`);
    o.push(`<path d="M${left} ${y} H${left + w - r} Q${left + w} ${y} ${left + w} ${y + r} V${y + h - r} Q${left + w} ${y + h} ${left + w - r} ${y + h} H${left} Z" fill="#257de0"/>`);
    o.push(`<path d="M${x(d.t[0])} ${y + h + 6} H${x(d.t[2])}" stroke="#666666" stroke-width="2"/>`);
    o.push(`<text x="${+(left + w + 8).toFixed(1)}" y="${y + 14}" font-weight="bold" stroke="#ffffff" stroke-width="4" paint-order="stroke">${money(d.t[1], 100)}</text>`);
    o.push(`<text x="${W - 24}" y="${y + 14}" text-anchor="end">${money(d.c, 100)}</text>`);
  });
  o.push("</svg>");
  return o.join("\n") + "\n";
}

const MD = join(DIR, "BUDGET.md");
const used = new Set<string>();
const md = readFileSync(MD, "utf8").replace(/<!-- auto:(\w+) -->[\s\S]*?<!-- \/auto -->/g, (_, name) => {
  if (!block[name]) throw new Error(`no generated block called ${name}`);
  used.add(name);
  return `<!-- auto:${name} -->\n${block[name]()}\n<!-- /auto -->`;
});
for (const b of Object.keys(block)) if (!used.has(b)) problems.push(`BUDGET.md has no ${b} block`);
for (const [f, want] of [[MD, md], [join(DIR, "budget-by-stage.svg"), chart()]]) {
  if (!process.argv.includes("--check")) writeFileSync(f, want);
  else if (!existsSync(f) || readFileSync(f, "utf8") !== want) problems.push(`differs from budget.csv: ${f}`);
}
for (const p of problems) console.error(p);
for (const p of PATHS) console.log(`${p}: ${three(total(byPath[p]), 100).replace(/ \| /g, " / ")}`);
console.log(problems.length ? `FAILED: ${problems.length} problems` : `${rows.length} rows OK`);
process.exit(problems.length ? 1 : 0);
