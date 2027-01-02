#!/usr/bin/env bun
/**
 * Builds the tables and totals in SHOPPING-LIST.md, and the cart files, from shopping-list.csv.
 *
 *   bun hardware/purchasing/totals.ts           rewrite them
 *   bun hardware/purchasing/totals.ts --check   exit 1 if anything differs from the csv
 *
 * Edit prices in shopping-list.csv only. Text between "<!-- auto:NAME -->" and "<!-- /auto -->" is generated.
 */
import { existsSync, readdirSync, readFileSync, writeFileSync } from "fs";
import { join } from "path";

const DIR = import.meta.dir;
const MD = join(DIR, "SHOPPING-LIST.md");
type Row = Record<string, string>;

function parseCsv(text: string): Row[] {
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
    } else cell += c;
  }
  const [head, ...body] = rows.filter((r) => r.length);
  return body.map((r) => {
    if (r.length !== head.length) throw new Error(`row ${r[0]} has ${r.length} cells, not ${head.length}`);
    return Object.fromEntries(head.map((h, i) => [h, r[i]]));
  });
}

const rows = parseCsv(readFileSync(join(DIR, "shopping-list.csv"), "utf8"));
const seen = new Set<string>();
for (const r of rows) {
  if (seen.has(r.id)) throw new Error(`duplicate id ${r.id}`);
  seen.add(r.id);
  if (r.in_total === "y" && !(Number(r.unit_usd_low) <= Number(r.unit_usd_high) && r.unit_usd_low !== ""))
    throw new Error(`${r.id}: bad price range`);
}

const NAMES: Record<string, string> = {
  "1": "Digi-Key, electronic parts",
  "2": "Luminus near-infrared LED, by quote",
  "3": "JLCPCB group, coupon boards and trial shell",
  "4": "Local shops and one meter",
  "5": "JLCPCB group, three-socket test piece",
  "6": "Small parts for the test piece",
  "7": "Reduced LED light-measurement kit",
  "8": "Other lab equipment",
  "9": "EEG items",
};
const money = (n: number) => `$${Math.round(n).toLocaleString("en-US")}`;
const range = (a: number, b: number) => `${money(a)} to ${money(b)}`;
const sum = (rs: Row[]) =>
  rs.filter((r) => r.in_total === "y").reduce(
    ([a, b], r) => [a + Number(r.unit_usd_low) * Number(r.qty_buy), b + Number(r.unit_usd_high) * Number(r.qty_buy)],
    [0, 0],
  ) as [number, number];
const cell = (s: string) => s.replace(/[\\|]/g, "\\$&") || "-";
const price = (s: string) => (s === "" ? "" : `$${Number(s).toFixed(2)}`);
const dates = [...new Set(rows.map((r) => r.evidence_date))].join(", ");

function itemTable(rs: Row[]): string {
  const out = [
    "| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |",
    "|---|---|---|---|---|---|---|---|---|",
  ];
  for (const r of rs) {
    const [a, b] = sum([{ ...r, in_total: r.unit_usd_low === "" ? "n" : "y" }]);
    const name = r.link ? `[${cell(r.item)}](${r.link})` : cell(r.item);
    const part = [r.manufacturer, r.mpn && `**${r.mpn}**`, r.vendor_part && `(${r.vendor_part})`, r.specs].filter(Boolean).join(" ");
    const notes = [r.buying_note, r.substitute && `Substitute: ${r.substitute}`].filter(Boolean).join(". ").replace(/\.\. /g, ". ");
    const each = r.unit_usd_low === "" ? "Quote" : r.unit_usd_low === r.unit_usd_high ? price(r.unit_usd_low) : `${price(r.unit_usd_low)} to ${price(r.unit_usd_high)}`;
    const total = r.unit_usd_low === "" || r.qty_buy === "0" ? "-" : range(a, b);
    out.push(`| ${r.id} | ${name} | ${cell(part)} | ${r.qty_needed} / ${r.qty_buy} | ${each} | ${total} | ${cell([r.evidence, r.stock_and_lead_time].filter(Boolean).join(". "))} | ${cell(notes)} | ${r.status}${r.wait_for ? `: ${cell(r.wait_for)}` : ""} |`);
  }
  return out.join("\n");
}

const STATUSES = ["BUY NOW", "WAIT", "CHECK IF YOU HAVE IT", "RENT/OUTSOURCE"];
const block: Record<string, () => string> = {
  summary: () => {
    const now = sum(rows.filter((r) => r.status === "BUY NOW"));
    const all = sum(rows);
    const line = ["| Status | Total, US dollars |", "|---|---|"];
    for (const s of STATUSES) line.push(`| ${s} | ${range(...sum(rows.filter((r) => r.status === s)))} |`);
    line.push(`| **Everything, if you own none of it** | **${range(...all)}** |`);
    return `**Buy now: ${range(...now)}, delivered. Everything on the list: ${range(...all)}.**\n\n${line.join("\n")}`;
  },
  orders: () => {
    const out = ["| Order | With | Total, US dollars | Of which buy now |", "|---|---|---|---|"];
    for (const [k, n] of Object.entries(NAMES)) {
      const rs = rows.filter((r) => r.order === k);
      const now = sum(rs.filter((r) => r.status === "BUY NOW"));
      out.push(`| ${k} | ${n} | ${range(...sum(rs))} | ${now[1] ? range(...now) : "Nothing"} |`);
    }
    return out.join("\n");
  },
  plans: () => {
    const goods = sum(rows.filter((r) => ["1", "2"].includes(r.order) && r.status === "BUY NOW" && !/^S\d/.test(r.id)));
    const nir = rows.find((r) => r.id === "L1")!;
    const [ga, gb] = goods;
    const tariff = gb * 0.15; // same assumed ceiling as row S2
    const plan = (name: string, extraLow: number, shipHigh: number, note: string) =>
      `| ${name} | ${range(ga, gb)} | ${range(extraLow, shipHigh)} | ${range(ga + extraLow, gb + shipHigh + tariff)} | ${note} |`;
    return [
      "Buy-now parts only. The last column adds a tariff of up to 15 %, assumed.",
      "",
      "| Plan | Parts | Shipping | Delivered | Comment |",
      "|---|---|---|---|---|",
      plan("**Everything at Digi-Key**", 0, 7, `**Cheapest and one parcel**, if it can supply the ${nir.mpn}`),
      plan("Digi-Key, and the Luminus LED elsewhere", 0, 25, "What orders 1 and 2 assume"),
      plan("Everything at Mouser", 0, 12, "No Mouser price was found for most of these parts, so prices are assumed equal"),
      plan("Split between Digi-Key, Mouser and Avnet", 10, 45, "Three parcels. Avnet's $68.85 Nucleo saves less than its shipping"),
    ].join("\n");
  },
  made: () => {
    const [a3, b3] = sum(rows.filter((r) => r.order === "3"));
    const [a5, b5] = sum(rows.filter((r) => r.order === "5"));
    return [
      "| Plan | Order 3 | Order 5 | Parcels | Comment |",
      "|---|---|---|---|---|",
      `| **JLCPCB, JLC3DP and JLCCNC together** | ${range(a3, b3)} | ${range(a5, b5)} | 1 each | **Recommended.** Their pages say orders can share one parcel. Tariff included |`,
      "| PCBWay, everything | $200 to $550 | $950 to $3,000 | 1 each | Same tariffs. A $25 minimum applies to small parts |",
      "| Xometry or Protolabs, with boards from a US maker | $450 to $1,200 | $2,000 to $6,000 | 2 each | No import tariff if made here. Faster. Confirm where the parts are made |",
      "| Craftcloud for prints, others elsewhere | $250 to $600 | $1,000 to $3,300 | 2 to 3 each | Good for one print, weak for a mixed set |",
      "| Local printer for the shell, JLCPCB for boards | $200 to $520 | Not suitable | 2 | Best if you or a friend has a large printer: about $6 of plastic |",
    ].join("\n");
  },
  firm: () => {
    const out = ["| Evidence for the price | Lines | High figure, US dollars |", "|---|---|---|"];
    const kinds = { "Page read": "Seller's page opened and read", "Search extract": "Seen in a search result only", Estimate: "Estimate, or a quote is needed" };
    for (const [k, n] of Object.entries(kinds)) {
      const rs = rows.filter((r) => r.in_total === "y" && r.evidence === k);
      out.push(`| ${n} | ${rs.length} | ${money(sum(rs)[1])} |`);
    }
    return out.join("\n");
  },
  notcounted: () => itemTable(rows.filter((r) => r.order === "-")),
};
for (const k of Object.keys(NAMES))
  block[`order${k}`] = () => {
    const rs = rows.filter((r) => r.order === k);
    return `**Order total: ${range(...sum(rs))}.**\n\n${itemTable(rs)}`;
  };

const files = new Map<string, string>();
const used = new Set<string>();
const md = readFileSync(MD, "utf8").replace(/<!-- auto:(\w+) -->[\s\S]*?<!-- \/auto -->/g, (_, name) => {
  if (!block[name]) throw new Error(`no generated block called ${name}`);
  used.add(name);
  return `<!-- auto:${name} -->\n${block[name]()}\n<!-- /auto -->`;
});
for (const b of Object.keys(block)) if (!used.has(b)) throw new Error(`SHOPPING-LIST.md has no ${b} block`);
files.set(MD, md);
const csvCell = (s: string) => (/[",]/.test(s) ? `"${s.replace(/"/g, '""')}"` : s);
for (const cart of [...new Set(rows.map((r) => r.cart).filter(Boolean))]) {
  const body = rows.filter((r) => r.cart === cart).map((r) => [r.qty_buy, r.mpn, r.id].map(csvCell).join(","));
  files.set(join(DIR, `cart-${cart}.csv`), ["Quantity,Manufacturer Part Number,Reference", ...body].join("\n") + "\n");
}

let bad = 0;
if (process.argv.includes("--check")) {
  for (const [f, want] of files)
    if (!existsSync(f) || readFileSync(f, "utf8") !== want) { console.error(`differs from shopping-list.csv: ${f}`); bad++; }
  for (const f of readdirSync(DIR))
    if (f.startsWith("cart-") && !files.has(join(DIR, f))) { console.error(`no rows use ${f}`); bad++; }
} else for (const [f, want] of files) writeFileSync(f, want);
console.log(`${rows.length} rows, prices dated ${dates}. Buy now ${range(...sum(rows.filter((r) => r.status === "BUY NOW")))}; all ${range(...sum(rows))}. ${bad ? "FAILED" : "OK"}`);
process.exit(bad ? 1 : 0);
