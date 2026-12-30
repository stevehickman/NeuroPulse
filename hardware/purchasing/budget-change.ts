#!/usr/bin/env bun
/**
 * Old budget against new: builds the "change" tables in budget-change.md and the chart budget-change.svg.
 * The old figures are worked out afresh, with today's scripts, from the frozen csv files in before-45mm/ (commit cc29b2f0).
 *
 *   bun hardware/purchasing/budget-change.ts           rewrite them
 *   bun hardware/purchasing/budget-change.ts --check   exit 1 if either is out of date
 *
 * Run it after budget.ts and outside-costs.ts. It takes about 20 seconds.
 */
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { parseCsv, type Row, type Three } from "./budget.ts";

const SEEDS = [20261226, 1, 2, 3, 4, 5]; // the first is the one that the budget uses
const dir = import.meta.dir, check = process.argv.includes("--check");
type Part = { name: string; point: Three; p80: number; p80Rounded: number };
type Plan = { stages: Part[]; rounds: Part[]; total: Part; purchases: Three };

/** Lines that changed for one reason. Every line that is not named lands in "Smaller changes". */
const GROUPS: [string, string[], string][] = [
  ["Controller boards, bare", ["B505", "B605"], "Outlines grew: the seven boxes hold 56 % more area. Scaled from guide prices by the square inch"],
  ["Demonstrator parts", ["B252", "B519", "B257", "B258", "B259", "B260", "B261"], "Its own design is now counted: a ready-made cap at $1,000, net plugs and a lid board, less cheaper converters and no adapter board"],
  ["LEDs", ["B503", "B603", "B803"], "35 and 36 a module, was 28 and 24; but 45 sets, was 53. Price each unchanged"],
  ["Screws, trim, soft edges, foil discs", ["B629", "B829"], "Soft temple edges, foil under the heat inserts and board screws are new"],
  ["Finish, labels, insulating film", ["B621", "B821", "B642", "B842"], "Two parts of the old design that had no line. Not a result of the redesign"],
  ["Module and blank moulds", ["B627"], "45 mm, and a forming block for blanks"],
  ["Module boards and fitting, bench lots", ["B501", "B502"], "Larger boards, 71 LEDs, and the contact board now counted"],
  ["Test piece and trial shell", ["B104", "B301"], "Allowance for 45 mm, drawing pending. Soft edges and pads for the shell"],
  ["Small electronic parts for modules", ["B504", "B604", "B804"], "Eight strings and transistor pairs on each, but fewer modules"],
  ["Heat posts and inserts", ["B566", "B623", "B823", "B624", "B824"], "18 sets for a helmet, was 22; 33 inserts, was 36"],
  ["Module housings and blanks", ["B568", "B625", "B825", "B626", "B826"], "18 housings for a helmet, was 22, each 11 % dearer; one more blank"],
];

const tmp = mkdtempSync(join(tmpdir(), "budget-"));
const old = (path: string) => readFileSync(join(dir, "before-45mm", path), "utf8");
for (const f of ["purchasing/budget.csv", "purchasing/outside-costs.csv", "purchasing/shopping-list.csv", "design/parts/parts-register.csv", "design/test/bench-matrix.csv"]) {
  mkdirSync(dirname(join(tmp, f)), { recursive: true });
  writeFileSync(join(tmp, f), old(f));
}
for (const f of ["budget.ts", "outside-costs.ts"]) writeFileSync(join(tmp, "purchasing", f), readFileSync(join(dir, f)));
const run = async (at: string, seed: number): Promise<Plan> => {
  const p = Bun.spawn(["bun", join(at, "outside-costs.ts"), "--json", "--seed", String(seed)], { stdout: "pipe" });
  const text = await new Response(p.stdout).text();
  if (await p.exited) throw new Error(`outside-costs.ts failed in ${at}`);
  return JSON.parse(text);
};
const was: Plan[] = [], now: Plan[] = [];
for (const s of SEEDS) { const [a, b] = await Promise.all([run(join(tmp, "purchasing"), s), run(dir, s)]); was.push(a); now.push(b); }
const oldRows = parseCsv(join(tmp, "purchasing/budget.csv")), newRows = parseCsv(join(dir, "budget.csv"));
rmSync(tmp, { recursive: true });

const step = (n: number, to: number) => `$${(Math.round(Math.abs(n) / to) * to).toLocaleString("en-US")}`;
const K = (n: number) => step(n, 1000);
const diff = (n: number, to = 100) => (Math.round(Math.abs(n) / to) === 0 ? "0" : `${n < 0 ? "−" : "+"}${step(n, to)}`);
const table = (h: string[], b: string[][]) => [h, h.map(() => "---"), ...b].map((r) => `| ${r.join(" | ")} |`).join("\n");
const mean = (f: (p: Plan) => number, of: Plan[]) => of.reduce((s, p) => s + f(p), 0) / of.length;
/** Change of the 80 % point, averaged over all the seeds. */
const moved = (f: (p: Plan) => number) => mean(f, now) - mean(f, was);
const A = was[0], B = now[0];

const cost = (rs: Row[], id: string): Three => { const r = rs.find((x) => x.id === id && x.kind === "fixed"); return r ? [r.unit_low, r.unit_likely, r.unit_high].map((u) => +u * +r.qty) as Three : [0, 0, 0]; };
const ids = [...new Set([...oldRows, ...newRows].filter((r) => r.kind === "fixed").map((r) => r.id))];
const delta = (xs: string[]) => xs.reduce((s, id) => { const a = cost(oldRows, id), b = cost(newRows, id); return s.map((v, i) => v + b[i] - a[i]) as Three; }, [0, 0, 0] as Three);

const block: Record<string, () => string> = {
  total: () => table(["Two helmets", "Low", "Likely", "High", "80 % planning figure"], [
    ["Old", ...A.total.point.map(K), K(A.total.p80Rounded)], ["**New**", ...B.total.point.map((v) => `**${K(v)}**`), `**${K(B.total.p80Rounded)}**`],
    ["Change", ...B.total.point.map((v, i) => diff(v - A.total.point[i])), `${diff(B.total.p80Rounded - A.total.p80Rounded, 1000)}; ${diff(moved((p) => p.total.p80), 1000)} on average over ${SEEDS.length} simulations`],
    ["Purchases only, change", ...B.purchases.map((v, i) => diff(v - A.purchases[i])), ""]]),
  stages: () => table(["Stage", "Old: low / likely / high", "New: low / likely / high", "Change, likely", "80 % figure, old and new"], B.stages.map((s, i) => { const o = A.stages[i]; return [s.name, o.point.map(K).join(" / "), s.point.map(K).join(" / "), diff(s.point[1] - o.point[1]), `${K(o.p80Rounded)}, ${K(s.p80Rounded)}`]; })),
  rounds: () => table(["Round", "Likely, old and new", "Amount to raise, old", "80 % figure, new", "Change", "The same, averaged"], [...B.rounds, B.total].map((r, i) => { const f = (p: Plan) => p.rounds[i] ?? p.total, o = f(A); return [r.name, `${K(o.point[1])}, ${K(r.point[1])}`, K(o.p80Rounded), `**${K(r.p80Rounded)}**`, diff(r.p80Rounded - o.p80Rounded, 1000), `${diff(moved((p) => f(p).p80), 100)}`]; })),
  lines: () => {
    const named = new Set(GROUPS.flatMap((g) => g[1])), rest = ids.filter((i) => !named.has(i) && i !== "B411");
    const rows = GROUPS.map(([n, xs, why]) => ({ n, xs, why, d: delta(xs) })).sort((a, b) => Math.abs(b.d[1]) - Math.abs(a.d[1]));
    rows.push({ n: "Smaller changes", xs: rest.filter((i) => delta([i]).some(Boolean)), why: "Controller parts, printed frame sample", d: delta(rest) });
    return table(["What", "Lines", "Change: low / likely / high", "Why"], [...rows.map((r) => [r.n, r.xs.join(", "), r.d.map((v) => diff(v, 10)).join(" / "), r.why]), ["**All**", "", delta(ids).map((v) => `**${diff(v, 10)}**`).join(" / "), "Before duty, tax and contingency"]]);
  },
};

function chart(): string {
  const W = 940, left = 230, right = 200, top = 100, rowH = 62, plot = W - left - right, base = top + rowH * B.stages.length, H = base + 40;
  const max = Math.ceil(Math.max(...[...A.stages, ...B.stages].map((s) => s.p80Rounded)) / 50000) * 50000, x = (v: number) => +(left + (plot * v) / max).toFixed(1);
  const o = [`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#191919">`,
    `<title>Cost of each stage, old budget and new</title>`, `<rect width="${W}" height="${H}" fill="#ffffff"/>`,
    `<text x="24" y="30" font-size="18" font-weight="bold">Cost of each stage: the redesign changes little</text>`,
    `<text x="24" y="51" fill="#555555">Two helmets, US dollars, with duty, sales tax and contingency</text>`,
    `<rect x="24" y="66" width="12" height="12" fill="#a9b4c0"/><text x="42" y="77">Old, likely</text>`,
    `<rect x="130" y="66" width="12" height="12" fill="#174f8c"/><text x="148" y="77">New, likely</text>`,
    `<path d="M240 64 V80" stroke="#191919" stroke-width="3"/><text x="250" y="77">Planning figure, about 80 % sure</text>`];
  for (let v = 0; v <= max; v += 50000) o.push(`<path d="M${x(v)} ${top - 4} V${base}" stroke="${v ? "#e6e6e6" : "#9c9c9c"}"/>`, `<text x="${x(v)}" y="${base + 20}" text-anchor="middle" fill="#555555">$${v / 1000}k</text>`);
  B.stages.forEach((s, i) => {
    const y = top + rowH * i + 8;
    o.push(`<text x="${left - 12}" y="${y + 26}" text-anchor="end">${s.name}</text>`);
    [[A.stages[i], 0, "#a9b4c0"], [s, 23, "#174f8c"]].forEach(([p, dy, fill]) => {
      const q = p as Part, yy = y + (dy as number);
      o.push(`<rect x="${left}" y="${yy}" width="${+(x(q.point[1]) - left).toFixed(1)}" height="19" fill="${fill}"/>`, `<path d="M${x(q.p80Rounded)} ${yy - 1} v21" stroke="#191919" stroke-width="3"/>`,
        `<text x="${x(q.p80Rounded) + 9}" y="${yy + 14}" stroke="#ffffff" stroke-width="4" paint-order="stroke">${K(q.point[1])}, plan ${K(q.p80Rounded)}</text>`);
    });
  });
  return [...o, "</svg>"].join("\n") + "\n";
}

const md = join(dir, "budget-change.md"), text = readFileSync(md, "utf8"), used = new Set<string>();
const want: [string, string][] = [[md, text.replace(/<!-- change:(\w+) -->[\s\S]*?<!-- \/change -->/g, (_, k: string) => { if (!block[k]) throw new Error(`no block ${k}`); used.add(k); return `<!-- change:${k} -->\n${block[k]()}\n<!-- /change -->`; })], [join(dir, "budget-change.svg"), chart()]];
let bad = Object.keys(block).filter((k) => !used.has(k)).length;
for (const [f, t] of want) if (!existsSync(f) || readFileSync(f, "utf8") !== t) { if (check) { console.error(`out of date: ${f}`); bad++; } else writeFileSync(f, t); }
console.log(`old ${A.total.point.map(K).join(" / ")}, 80 % ${K(A.total.p80Rounded)}; new ${B.total.point.map(K).join(" / ")}, 80 % ${K(B.total.p80Rounded)}. ${bad ? "FAILED" : "OK"}`);
process.exit(bad ? 1 : 0);
