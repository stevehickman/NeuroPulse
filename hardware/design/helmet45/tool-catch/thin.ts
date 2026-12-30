/**
 * Loads ../module with a thinner border, in memory only. No command of its own: tool-catch.ts passes it to `bun --preload`, with BORDER and PITCH set.
 * Changed: the border, the edge of the light board at the catches (moves out with the border) and the LED pitch.
 * Everything else of geometry.ts, light.ts and heat.ts stands as it is written. The heat plate is not changed: that model already takes it to 21.0 from the middle.
 */
const border = Number(process.env.BORDER), pitch = Number(process.env.PITCH);
if (!(border >= 1.5 && border <= 2.5 && pitch > 4.3)) throw new Error("thin.ts needs BORDER and PITCH");
const swap = (t: string, a: string, b: string) => { if (t.split(a).length !== 2) throw new Error(`thin: "${a}" is not there once`); return t.replace(a, b); };
Bun.plugin({ name: "thin-border", setup(b) {
  b.onLoad({ filter: /module[\\/]geometry\.ts$/ }, async (a) => ({ loader: "ts", contents: swap(swap(await Bun.file(a.path).text(), "border: 2.5,", `border: ${border},`), "boardEdge: 19.85,", `boardEdge: ${19.85 + 2.5 - border},`) }));
  b.onLoad({ filter: /module[\\/]light\.ts$/ }, async (a) => ({ loader: "ts", contents: swap(await Bun.file(a.path).text(), "PITCH = 4.39,", `PITCH = ${pitch},`) }));
} });
export {};
