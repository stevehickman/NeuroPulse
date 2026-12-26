#!/usr/bin/env bun
// Builds the tables in outside-costs.md and cash-plan.md from outside-costs.csv.
//   bun hardware/purchasing/outside-costs.ts          rewrite the tables
//   bun hardware/purchasing/outside-costs.ts --check  fail if a table is out of date
// It also warns, without failing, when the copied purchase figures no longer match BUDGET.md.
import { readFileSync, writeFileSync } from "node:fs";
const dir = import.meta.dir, check = process.argv.includes("--check");
type T3 = [number, number, number];
type Row = Record<string, string>;
const split = (l: string) => [...l.matchAll(/(?:^|,)(?:"((?:[^"]|"")*)"|([^,]*))/g)].map((m) => (m[1] ?? m[2] ?? "").replaceAll('""', '"'));
const [head, ...body] = readFileSync(`${dir}/outside-costs.csv`, "utf8").trim().split("\n").map(split);
const rows: Row[] = body.map((c) => { if (c.length !== head!.length) throw new Error(`bad row ${c[0]}`); return Object.fromEntries(head!.map((h, i) => [h, c[i]!])); });
const three = (r: Row, p: "qty" | "unit"): T3 => [+r[`${p}_low`]!, +r[`${p}_likely`]!, +r[`${p}_high`]!];
const mul = (a: T3, b: T3): T3 => [a[0] * b[0], a[1] * b[1], a[2] * b[2]];
const sum = (xs: T3[]): T3 => xs.reduce((s, x) => [s[0] + x[0], s[1] + x[1], s[2] + x[2]], [0, 0, 0] as T3);
const of = (k: string) => rows.filter((r) => r.kind === k);
const STAGES: [string, string][] = [["1", "1. Weight test"], ["2", "2. LED lab result"], ["3", "3. Three-socket test piece"], ["4", "4. Electronics start"], ["5A", "5A. Board design and review"], ["5B", "5B. Boards made and tested"], ["6", "6. First full helmet built"], ["7", "7. Helmet tested"]];
const rate = new Map(of("rate").map((r) => [r.id!, three(r, "unit")]));
const K = three(of("contingency")[0]!, "unit");
for (const r of rows) for (const p of ["qty", "unit"] as const) { const t = three(r, p); if (t[0] > t[1] || t[1] > t[2]) throw new Error(`${r.id}: ${p} not in order`); }
const pay = (r: Row): T3 => mul(three(r, "qty"), rate.get(r.ref!)!);
const taxOf = (ref: string): T3 => sum(of("pct").filter((t) => t.ref === ref).map((t) => mul(three(t, "qty"), three(t, "unit"))));
const people = (s?: string) => sum(of("hours").filter((r) => !s || r.stage === s).map(pay));
const tax = (s?: string) => sum(of("hours").filter((r) => !s || r.stage === s).map((r) => mul(pay(r), taxOf(r.ref!))));
const costs = (s?: string) => sum(of("cost").filter((r) => !s || r.stage === s).map((r) => mul(three(r, "qty"), three(r, "unit"))));
const other = (s?: string) => sum([costs(s), tax(s)]);
const buy = (s?: string) => sum(of("purchase").filter((r) => !s || r.stage === s).map((r) => three(r, "unit")));
const cont = (s?: string) => mul(sum([people(s), other(s)]), K);
const all = (s?: string) => sum([buy(s), people(s), other(s), cont(s)]);
const hrs = (k: string, s?: string, d?: string) => sum(of(k).filter((r) => (!s || r.stage === s) && (!d || r.ref === d)).map((r) => three(r, "qty")));
const usd = (n: number, step = 100) => `$${(Math.round(n / step) * step).toLocaleString("en-US")}`;
const n = (x: number) => Math.round(x).toLocaleString("en-US");
const lohi = (t: T3) => `${usd(t[0])} to ${usd(t[2])}`;
const table = (h: string[], b: string[][]) => [h, h.map(() => "---"), ...b].map((r) => `| ${r.join(" | ")} |`).join("\n");

// Range if hours miss together, and rates, other lines and purchases miss separately.
// The purchase part is BUDGET.md's own narrower range, read 2026-12-26.
const PURCHASE_RANGE: [number, number] = [91000, 132000];
function range(): [number, number] {
  const up: number[] = [], down: number[] = [], add = (t: T3, k = 1 + K[1]) => { down.push((t[1] - t[0]) * k); up.push((t[2] - t[1]) * k); };
  add(sum(of("hours").map((r) => { const h = three(r, "qty"), p = rate.get(r.ref!)![1]; return [h[0] * p, h[1] * p, h[2] * p] as T3; })));
  for (const [id, p] of rate) { const h = hrs("hours", undefined, id)[1]; add([h * p[0], h * p[1], h * p[2]]); }
  for (const r of of("cost")) add(mul(three(r, "qty"), three(r, "unit")));
  add(tax());
  const base = people()[1] + other()[1];
  add([base * K[0], base * K[1], base * K[2]], 1);
  down.push(buy()[1] - PURCHASE_RANGE[0]); up.push(PURCHASE_RANGE[1] - buy()[1]);
  const rss = (x: number[]) => Math.sqrt(x.reduce((s, v) => s + v * v, 0)), t = all()[1];
  return [t - rss(down), t + rss(up)];
}
const [ra, rb] = range(), tot = all();
const block: Record<string, string> = {
  headline: `**Full amount to plan: about ${usd(tot[1], 10000)}.** If the main guesses miss separately, expect about ${usd(ra, 10000)} to ${usd(rb, 10000)}.`,
  parts: table(["Part", "Low", "Likely", "High", "Share of likely"], ([["Purchases, from BUDGET.md", buy()], ["People, paid by the hour", people()], ["Other: insurance, ethics review, standards, legal, workspace, tax", other()], ["Contingency on people and other", cont()], ["**Total**", tot]] as [string, T3][]).map(([l, t]) => [l, ...t.map((x) => usd(x)), `${n((100 * t[1]) / tot[1])} %`])),
  stages: table(["Stage", "Purchases", "People", "Other", "Contingency", "**Likely total**", "All low to all high", "Likely, all stages so far"], (() => { let run = 0; return [...STAGES.map(([s, l]) => { const t = all(s); run += t[1]; return [l, usd(buy(s)[1]), usd(people(s)[1]), usd(other(s)[1]), usd(cont(s)[1]), `**${usd(t[1])}**`, lohi(t), usd(run)]; }), ["**Total**", usd(buy()[1]), usd(people()[1]), usd(other()[1]), usd(cont()[1]), `**${usd(tot[1])}**`, lohi(tot), usd(tot[1])]]; })()),
  hours: table(["Who", ...STAGES.map(([s]) => s), "Likely hours", "Low to high"], [...of("rate").map((r) => [r.item!, ...STAGES.map(([s]) => n(hrs("hours", s, r.id)[1])), n(hrs("hours", undefined, r.id)[1]), `${n(hrs("hours", undefined, r.id)[0])} to ${n(hrs("hours", undefined, r.id)[2])}`]), ["**Paid hours**", ...STAGES.map(([s]) => n(hrs("hours", s)[1])), `**${n(hrs("hours")[1])}**`, `${n(hrs("hours")[0])} to ${n(hrs("hours")[2])}`], ["Your own hours, not priced", ...STAGES.map(([s]) => n(hrs("yours", s)[1])), n(hrs("yours")[1]), `${n(hrs("yours")[0])} to ${n(hrs("yours")[2])}`]]),
  rates: table(["Who", "Low", "Likely", "High", "Likely cost", "Basis"], of("rate").map((r) => { const p = three(r, "unit"); return [r.item!, `$${p[0]}`, `$${p[1]}`, `$${p[2]}`, usd(p[1] * hrs("hours", undefined, r.id)[1]), `${r.basis}. ${r.note}`]; })),
  tasks: table(["Line", "Stage", "Work", "Who", "Hours: low / likely / high", "Basis"], of("hours").map((r) => [r.id!, r.stage!, r.item!, rows.find((x) => x.kind === "rate" && x.id === r.ref)!.item!, three(r, "qty").map(n).join(" / "), r.note ? `${r.basis}. ${r.note}` : r.basis!])),
  other: table(["Line", "Stage", "Item", "Low", "Likely", "High", "Basis"], [...of("cost").map((r) => { const t = mul(three(r, "qty"), three(r, "unit")); return [r.id!, r.stage!, r.item!, ...t.map((x) => usd(x, 10)), `${r.basis}. ${r.note}`.replace(/\. $/, "")]; }), ...of("pct").map((t) => { const x = mul(sum(of("hours").filter((r) => r.ref === t.ref).map(pay)), mul(three(t, "qty"), three(t, "unit"))); return [t.id!, "All", t.item!, ...x.map((v) => usd(v, 10)), `${t.basis}. ${t.note}`]; }), ["**Total**", "", "", ...other().map((v) => usd(v, 10)), ""]]),
  levers: (() => {
    const k = 1 + K[1], h = hrs("hours"), P = people()[1], fwTax = (f: number) => tax()[1] * f;
    const L: [string, number][] = [
      ["Paid hours at the high figure, rates unchanged", (sum(of("hours").map((r) => mul(three(r, "qty"), [0, 0, rate.get(r.ref!)![1]])))[2] - P) * k + fwTax(hrs("hours", undefined, "FW")[2] / hrs("hours", undefined, "FW")[1] - 1) * k],
      ["Paid hours at the low figure, rates unchanged", (of("hours").reduce((s, r) => s + three(r, "qty")[0] * rate.get(r.ref!)![1], 0) - P) * k + fwTax(hrs("hours", undefined, "FW")[0] / hrs("hours", undefined, "FW")[1] - 1) * k],
      ["Every rate at its high figure", (of("hours").reduce((s, r) => s + three(r, "qty")[1] * rate.get(r.ref!)![2], 0) - P) * k + fwTax(rate.get("FW")![2] / rate.get("FW")![1] - 1) * k],
      ["Every rate at its low figure", (of("hours").reduce((s, r) => s + three(r, "qty")[1] * rate.get(r.ref!)![0], 0) - P) * k + fwTax(rate.get("FW")![0] / rate.get("FW")![1] - 1) * k],
      ["Purchases at the high figure", buy()[2] - buy()[1]],
      [`You do all ${n(hrs("hours", undefined, "TECH")[1])} bench technician hours`, -hrs("hours", undefined, "TECH")[1] * rate.get("TECH")![1] * k],
      ["Firmware hours halve because sessions here write and debug more of it", -0.5 * hrs("hours", undefined, "FW")[1] * rate.get("FW")![1] * (1 + taxOf("FW")[1]) * k],
    ];
    if (h[1] <= 0) throw new Error("no hours");
    return table(["If this happens", "Change to the likely total", "New total"], L.map(([l, d]) => [l, `${d < 0 ? "−" : "+"}${usd(Math.abs(d), 1000)}`, usd(tot[1] + d, 1000)]));
  })(),
  release: (() => { let run = 0; return table(["Stage", "Release, likely", "Of which purchases", "Lost if you stop at the end of it, likely", "All low to all high for the stage"], STAGES.map(([s, l]) => { const t = all(s); run += t[1]; return [l, usd(t[1]), usd(buy(s)[1]), usd(run), lohi(t)]; })); })(),
};
let bad = 0;
for (const f of ["outside-costs.md", "cash-plan.md"]) {
  let old: string;
  try { old = readFileSync(`${dir}/${f}`, "utf8"); } catch { console.log(`${f}: not written yet`); continue; }
  const now = old.replace(/<!-- auto:(\w+) -->[\s\S]*?<!-- \/auto -->/g, (_, k: string) => { if (!block[k]) throw new Error(`${f}: no block ${k}`); return `<!-- auto:${k} -->\n${block[k]}\n<!-- /auto -->`; });
  if (now === old) console.log(`${f}: tables agree`);
  else if (check) { console.log(`${f}: out of date, run without --check`); bad = 1; } else { writeFileSync(`${dir}/${f}`, now); console.log(`${f}: tables written`); }
}
const budget = readFileSync(`${dir}/BUDGET.md`, "utf8");
for (const r of of("purchase")) {
  const s = r.stage![0]!, m = budget.match(new RegExp(`^\\| ${s}\\. [^|]+\\|[^|]+\\| ([$0-9,.]+) \\| ([$0-9,.]+) \\| ([$0-9,.]+) \\|`, "m"));
  if (!m || m.slice(1, 4).map((x) => +x.replace(/[$,]/g, "")).join() !== three(r, "unit").join()) console.log(`WARNING: ${r.id} differs from BUDGET.md now: ${m?.slice(1, 4).join(" / ") ?? "not found"}. Update outside-costs.csv.`);
}
if (process.argv.includes("--print")) for (const [k, v] of Object.entries(block)) console.log(`\n== ${k}\n${v}`);
process.exit(bad);
