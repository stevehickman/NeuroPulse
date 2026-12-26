/**
 * Two-size study: watts per light protocol using the packing study's real zone lists (packing.json `twoSize`), instead of assuming that
 * each zone keeps its share of the sockets as energy.ts does. Watts per tile come from the live audit, scripts/check-pbm-power.ts.
 * The zone set is recognised by its socket count on the 80-socket map, which the script checks is unambiguous.
 * Run from the repository root: bun hardware/design/checks/two-size/zones-power.ts
 */
import { join } from "path";
const root = join(import.meta.dir, "../../../..");
const out = await new Response(Bun.spawn(["bun", "scripts/check-pbm-power.ts"], { cwd: root, stderr: "ignore" }).stdout).text();
const T = JSON.parse(await Bun.file(join(import.meta.dir, "../packing/packing.json")).text()).twoSize.layouts;
const Z: Record<string, string[]> = { 80: ["All"], 71: ["Vault (excl. Occipital)"], 70: ["Frontal", "Posterior"], 37: ["Frontal"], 33: ["Posterior"], 20: ["Frontal Left"], 17: ["Frontal Right (excl. midline)"], 7: ["Motor / SMA"] };
const cases = [["small60", "allowances"], ["small60", "none"], ["one99", "allowances"], ["one99", "none"]] as const;
const count = (s: string, a: string, names: string[]) => new Set(names.flatMap((n) => T[s][a].zones.find((z: any) => (z.zone ?? z.name) === n).socketIds)).size;
console.log("protocol".padEnd(40), "W/tile", cases.map(([s, a]) => `${s === "small60" ? "small" : "large"}${a === "none" ? " full" : " real"}`.padStart(16)).join(""));
const fit = cases.map(() => [0, 0]); let n = 0;
for (const l of out.split("\n")) {
  const m = l.match(/^(.{38})\s*(\d+)\s+([\d.]+)\s+(\d+)\s+(\d+)\s/); if (!m) continue;
  const names = Z[m[2]!]; if (!names) throw new Error("no zone for " + l); n++;
  const w = Number(m[4]) / Number(m[2]);
  console.log(m[1]!.padEnd(40), w.toFixed(2).padStart(6), cases.map(([s, a], i) => { const k = count(s, a, names), W = k * w; if (W <= 40) fit[i]![0]!++; if (W <= 28) fit[i]![1]!++; return `${k} / ${W.toFixed(0)} W${W <= 40 ? " *" : "  "}`.padStart(16); }).join(""));
}
console.log(`${n} protocols. Within 40 W:`, fit.map((f) => f[0]).join(", "), "| within 28 W:", fit.map((f) => f[1]).join(", "), " (* = within 40 W)");
