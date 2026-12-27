/**
 * Two-size study, physical side. Everything here is a calculation on the modelled shells of ../headfit.ts; no part has been measured.
 *   geom  tile against shell (signed), neighbour steps and kinks, cluster shape by position and by size, socket contact sagitta,
 *         one outer shell over two inner bowls, exterior area, coil constant
 *   fit   who each size serves, how well simple size rules sort people, the wrong size, pod travel, three sizes
 * Run: bun hardware/design/checks/two-size/hardware-calc.ts [geom|fit]
 */
import { SHELLS, GROUPS, ASSUME, LIMITS, pooledHead, people, test, Head, headShell, seat, sites1020, type Shell, type Person } from "../headfit";
type V3 = [number, number, number];
const W = 40, A6 = W / Math.sqrt(3), STACK = 29.5, RMS = [87, 95, 100, 103];
const add = (a: V3, b: V3, k = 1): V3 => [a[0] + k * b[0], a[1] + k * b[1], a[2] + k * b[2]];
const dot = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const unit = (a: V3): V3 => { const m = Math.hypot(...a); return [a[0] / m, a[1] / m, a[2] / m]; };
const wq = (v: { x: number; w: number }[], q: number) => { const s = [...v].filter((e) => Number.isFinite(e.x)).sort((a, b) => a.x - b.x), T = s.reduce((a, b) => a + b.w, 0); let c = 0; for (const e of s) { c += e.w; if (c >= q * T) return e.x; } return s.at(-1)!.x; };
const uw = (v: number[]) => v.map((x) => ({ x, w: 1 }));
const f1 = (x: number) => x.toFixed(1), f2 = (x: number) => x.toFixed(2);
const make = (id: string) => SHELLS.find((s) => s.id === id)!.make();

/** Outward unit normal of the inner face (away from the head). */
function normal(sh: Shell, p: V3): V3 { const d = 0.05; return unit([0, 1, 2].map((i) => { const a = [...p] as V3, b = [...p] as V3; a[i]! += d; b[i]! -= d; return sh.level(a) - sh.level(b); }) as V3); }
/** Height of the face above (outward +) the point p, along n. */
function along(sh: Shell, p: V3, n: V3, lo = -45, hi = 45): number { for (let k = 0; k < 34; k++) { const m = (lo + hi) / 2; sh.level(add(p, n, m)) < 1 ? (lo = m) : (hi = m); } return (lo + hi) / 2; }
const frame = (n: V3): [V3, V3] => { const u = unit(cross(n, Math.abs(n[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0])); return [u, cross(n, u)]; };
const sample = (sh: Shell, n = 350) => { const st = Math.max(1, Math.floor(sh.nodes.length / n)); return sh.nodes.filter((_, i) => i % st === 0).map((k) => ({ s: k.s as V3, w: k.w })); };
/** Tile sphere (radius R, concave towards the head) tangent to the shell at c: its height along the outward normal n at offset vector t in the tangent plane. The head is on the -n side. */
const cap = (R: number, r2: number) => -(R - Math.sqrt(R * R - r2));

/** A half-sphere shell, for checking the tile and step arithmetic against exact answers. */
function sphere(R: number): Shell { const nodes = Array.from({ length: 200 }, (_, i) => { const z = 1 - (i + 0.5) / 400 * 1.6, c = Math.sqrt(1 - z * z), a = i * 2.399963; return { s: [R * c * Math.cos(a), R * c * Math.sin(a), R * z] as V3, w: 1 }; }); return { id: "sphere", label: "", nodes, sockets: [], level: (s) => Math.hypot(...s) / R, over: () => 9, front: [R, 0, 0], rear: [-R, 0, 0], pitch: [0, 0], areaCm2: 200 }; }
const shellOf = (id: string): Shell => (id.startsWith("sphere") ? sphere(+id.slice(6)) : make(id));

function geom() {
  console.log("A. TILE FACE AGAINST THE SHELL, signed. + = tile corner stands proud towards the head, - = tile corner set back from the shell surface (mm)");
  for (const id of ["sphere100", "present", "small60", "one99"]) { // sphere100 at R_m 100 must give 0, at 87 +0.42
    const sh = shellOf(id), P = sample(sh);
    for (const R of RMS) {
      const cor: { x: number; w: number }[] = [], worst: { x: number; w: number }[] = [];
      for (const { s, w } of P) { const n = normal(sh, s), [u, v] = frame(n); const e = [0, 1, 2, 3, 4, 5].map((k) => { const a = k * Math.PI / 3, t = add([0, 0, 0], add([u[0] * Math.cos(a), u[1] * Math.cos(a), u[2] * Math.cos(a)], v, Math.sin(a)), A6); return along(sh, add(s, t), n) - cap(R, A6 * A6); }); e.forEach((x) => cor.push({ x, w })); worst.push({ x: Math.max(...e.map(Math.abs)), w }); }
      console.log(`  ${id.padEnd(8)} R_m ${String(R).padStart(3)}: corners p5 ${f2(wq(cor, 0.05))}  median ${f2(wq(cor, 0.5))}  p95 ${f2(wq(cor, 0.95))}  max ${f2(wq(cor, 1))} | worst corner of a tile: median ${f2(wq(worst, 0.5))} p95 ${f2(wq(worst, 0.95))}`);
    }
  }
  console.log("\nB. TWO TILES SIDE BY SIDE, centres 40 mm apart, each tangent to the shell at its centre, R_m 87: height step at the shared edge (mm) and angle between the faces there (deg, + = ridge towards the head)");
  for (const id of ["sphere100", "present", "small60", "one99"]) for (const R of [87, 100]) { // on a sphere the step must be 0 and the angle 40 mm x (1/R_m - 1/R)
    const sh = shellOf(id), st: { x: number; w: number }[] = [], ang: { x: number; w: number }[] = [], back: { x: number; w: number }[] = [];
    for (const { s, w } of sample(sh, 200)) { const n = normal(sh, s), [u, v] = frame(n); for (let k = 0; k < 6; k++) {
      const a = k * Math.PI / 3 + Math.PI / 6, d = add([u[0] * Math.cos(a), u[1] * Math.cos(a), u[2] * Math.cos(a)], v, Math.sin(a)) as V3; let t = 38; let c2: V3 = s;
      for (let i = 0; i < 12; i++) { const q = add(s, d, t); c2 = add(q, n, along(sh, q, n)); const m = Math.hypot(...add(c2, s, -1)); t *= 39.6 / m; } // 39.6 mm chord is about 40 mm on the surface
      if (sh.over(c2) < 0) continue;
      const n2 = normal(sh, c2), mid = add(s, add(c2, s, -1), 0.5), nm = unit(add(n, n2)), side = unit(cross(nm, add(c2, s, -1)));
      const hit = (c: V3, nn: V3, p: V3) => { const o = add(c, nn, -R); let lo = -20, hi = 20; for (let i = 0; i < 30; i++) { const m = (lo + hi) / 2; Math.hypot(...add(add(p, nm, m), o, -1)) < R ? (lo = m) : (hi = m); } return (lo + hi) / 2; };
      let g = 0; for (const y of [-A6 / 2, 0, A6 / 2]) { const p = add(mid, side, y); g = Math.max(g, Math.abs(hit(s, n, p) - hit(c2, n2, p))); } st.push({ x: g, w });
      const p = add(mid, nm, hit(s, n, mid)), r1 = unit(add(p, add(s, n, -R), -1)), r2 = unit(add(p, add(c2, n2, -R), -1)); // the tiles' own outward normals at the edge
      const e = unit(add(c2, s, -1)); ang.push({ x: (Math.atan2(dot(r1, e), dot(r1, nm)) - Math.atan2(dot(r2, e), dot(r2, nm))) * 180 / Math.PI, w });
      const b1 = add(s, n, 14), b2 = add(c2, n2, 14); back.push({ x: Math.hypot(...add(b2, b1, -1)) - 39.6, w });
    } }
    console.log(`  ${id.padEnd(8)} R_m ${R}: step median ${f2(wq(st, 0.5))} p95 ${f2(wq(st, 0.95))} max ${f2(wq(st, 1))} | angle p5 ${f1(wq(ang, 0.05))} median ${f1(wq(ang, 0.5))} p95 ${f1(wq(ang, 0.95))} | extra gap between tile backs, 14 mm deep: p5 ${f1(wq(back, 0.05))} median ${f1(wq(back, 0.5))} p95 ${f1(wq(back, 0.95))}`);
  }
  console.log("\nC. CLUSTER SHAPE: depth of a neighbour's centre below the centre tile's tangent plane, 40 mm away (mm). One plate must follow this.");
  const S = make("small60"), L = make("one99"), diff: { x: number; w: number }[] = [], sd: { x: number; w: number }[] = [], ld: { x: number; w: number }[] = [];
  const surf = (sh: Shell, d: V3): V3 => { const o: V3 = [0, 0, sh.front[2]]; let lo = 0, hi = 200; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2; sh.level(add(o, d, m)) < 1 ? (lo = m) : (hi = m); } return add(o, d, lo); };
  const drops = (sh: Shell, p: V3, ref: V3): number[] => { const n = normal(sh, p), u = unit(add(ref, n, -dot(ref, n))), v = cross(n, u); return Array.from({ length: 12 }, (_, k) => { const a = k * Math.PI / 6; return -along(sh, add(p, add([u[0] * Math.cos(a), u[1] * Math.cos(a), u[2] * Math.cos(a)], v, Math.sin(a)) as V3, 38.5), n); }); };
  for (const { s, w } of sample(S, 300)) { const d = unit(add(s, [0, 0, S.front[2]], -1)), pl = surf(L, d); if (L.over(pl) < 0) continue; const ref: V3 = Math.abs(d[2]) > 0.95 ? [1, 0, 0] : [0, 0, 1], a = drops(S, s, ref), b = drops(L, pl, ref); a.forEach((x, i) => { sd.push({ x, w }); ld.push({ x: b[i]!, w }); diff.push({ x: x - b[i]!, w }); }); }
  console.log(`  small60 p5 ${f1(wq(sd, 0.05))} median ${f1(wq(sd, 0.5))} p95 ${f1(wq(sd, 0.95))} | one99 p5 ${f1(wq(ld, 0.05))} median ${f1(wq(ld, 0.5))} p95 ${f1(wq(ld, 0.95))} | same place, small minus large: p5 ${f2(wq(diff, 0.05))} median ${f2(wq(diff, 0.5))} p95 ${f2(wq(diff, 0.95))}`);
  console.log("\nD. SOCKET CONTACT ARRAY: sagitta over the 18 and 20 mm spans, against 0.30 mm wipe (SH2-DRC-08). Tile and socket share R_m, so this does not involve the helmet size.");
  const sag = (R: number, s: number) => R - Math.sqrt(R * R - s * s / 4);
  for (const R of RMS) console.log(`  R_m ${R}: 18 mm ${sag(R, 18).toFixed(3)}  20 mm ${sag(R, 20).toFixed(3)} | an R 87 tile in an R ${R} socket: contact error over 20 mm ${(sag(87, 20) - sag(R, 20)).toFixed(3)}, at the tile corner ${(sag(87, 2 * A6) - sag(R, 2 * A6)).toFixed(2)}`);
  console.log("\nE. ONE OUTER SHELL, TWO INNER BOWLS: extra radial space behind the small bowl when it sits in the large outer shell (mm)");
  let best = { m: 1e9, x: 0, z: 0, d: [] as { x: number; w: number }[] }; const SP = sample(S, 250), SN = SP.map((p) => normal(S, p.s));
  const zf = L.front[2] - S.front[2];
  for (let x = -6; x <= 6; x += 1) for (let z = zf - 12; z <= zf + 4; z += 1) { const d = SP.map((p, i) => ({ x: along(L, add(p.s, [x, 0, z]), SN[i]!, -30, 60), w: p.w })); const lo = wq(d, 0.01), hi = wq(d, 0.99); if (lo < 0) continue; if (hi < best.m) best = { m: hi, x, z, d }; }
  console.log(`  evenest placing (small bowl moved ${best.x} fore-aft, ${f1(best.z - zf)} vertical against level brow edges): p1 ${f1(wq(best.d, 0.01))} median ${f1(wq(best.d, 0.5))} mean ${f1(best.d.reduce((a, b) => a + b.x * b.w, 0) / best.d.reduce((a, b) => a + b.w, 0))} p95 ${f1(wq(best.d, 0.95))} p99 ${f1(wq(best.d, 0.99))}`);
  const lev = SP.map((p, i) => ({ x: along(L, add(p.s, [0, 0, zf]), SN[i]!, -30, 60), w: p.w })); console.log(`  brow edges level and centred: p1 ${f1(wq(lev, 0.01))} median ${f1(wq(lev, 0.5))} p95 ${f1(wq(lev, 0.95))} p99 ${f1(wq(lev, 0.99))}`);
  const mg = best.d.reduce((a, b) => a + b.x * b.w, 0) / best.d.reduce((a, b) => a + b.w, 0); console.log(`  outward thermal path 0.335 m2K/W (NP-HELMET-GEOM-001 s2) with that much more still air at 0.0385 per mm: ${(0.335 + 0.0385 * mg).toFixed(2)} mean, ${(0.335 + 0.0385 * wq(best.d, 0.95)).toFixed(2)} at p95`);
  console.log("\nF. OUTSIDE SIZE AND EXTERIOR AREA for a constant 29.5 mm stack");
  const dims = (sh: Shell) => { const mx = (d: V3) => { let b = 0; for (let e = -30; e < 60; e += 1) { const r = e * Math.PI / 180, q = surf(sh, unit([d[0] * Math.cos(r), d[1] * Math.cos(r), Math.sin(r)])); b = Math.max(b, Math.abs(dot(q, d))); } return b; }; return { L: mx([1, 0, 0]) + mx([-1, 0, 0]), B: 2 * mx([0, 1, 0]), H: surf(sh, [0, 0, 1])[2] - Math.min(sh.front[2], sh.rear[2]) }; };
  const ext = (sh: Shell) => { let A = 0; for (const { s, w } of sample(sh, 400)) { const n = normal(sh, s), [u, v] = frame(n), e = 1.5, N = (d: V3, k: number) => { const q = add(s, d, k * e); return normal(sh, add(q, n, along(sh, q, n))); }; const du = add(N(u, 1), N(u, -1), -1), dv = add(N(v, 1), N(v, -1), -1), a11 = dot(du, u) / (2 * e), a22 = dot(dv, v) / (2 * e), a12 = (dot(du, v) + dot(dv, u)) / (4 * e); A += w * (1 + STACK * (a11 + a22) + STACK * STACK * (a11 * a22 - a12 * a12)); } const T = sample(sh, 400).reduce((a, b) => a + b.w, 0); return A * sh.areaCm2 / T; };
  const res = (["small60", "one99", "present"] as const).map((id) => { const sh = make(id), d = dims(sh), A = ext(sh); console.log(`  ${id.padEnd(8)} inside ${d.L.toFixed(0)} x ${d.B.toFixed(0)} | outside about ${(d.L + 2 * STACK).toFixed(0)} x ${(d.B + 2 * STACK).toFixed(0)} | inner face ${sh.areaCm2.toFixed(0)} cm2, exterior of the same region ${A.toFixed(0)} cm2`); return { d, A }; });
  const [s, l] = res as [typeof res[0], typeof res[0]]; console.log(`  exterior small/large ${(s!.A / l!.A).toFixed(3)}; area-limited sink resistance therefore ${(l!.A / s!.A).toFixed(2)} x`);
  const kL = (l!.d.L + 2 * STACK) / (s!.d.L + 2 * STACK), kB = (l!.d.B + 2 * STACK) / (s!.d.B + 2 * STACK), kg = Math.sqrt(kL * kB);
  console.log(`\nG. COILS built to the same pattern on both outer shells: field per ampere goes as 1/size, so the small is stronger by ${((kB - 1) * 100).toFixed(1)} to ${((kL - 1) * 100).toFixed(1)} % (mean ${((kg - 1) * 100).toFixed(1)} %), before the mu-metal. Wrong table loaded, open loop: cancellation capped at ${(-20 * Math.log10(kL - 1)).toFixed(0)} to ${(-20 * Math.log10(kB - 1)).toFixed(0)} dB`);
}

function fit() {
  const MAIN = GROUPS.filter((g) => g.main), N = 80, S = make("small60"), L = make("one99");
  const sized = (Q: number, QL = Q) => { const q = pooledHead(Q), p = pooledHead(0.8).p; return headShell("x", "", new Head(pooledHead(QL).L, q.B, q.H, p), ASSUME.hairCompressed); };
  type R = ReturnType<typeof test>; const P = MAIN.flatMap((g) => people(g, N).map((q) => ({ q, g: g.id }))), W1 = 100 / P.length;
  const rs = P.map((p) => test(S, p.q)), rl = P.map((p) => test(L, p.q)), gs = rs.map((r) => r.t[0]!), gl = rl.map((r) => r.t[0]!);
  const pct = (b: boolean[]) => f1(W1 * b.filter(Boolean).length), rng = (k: keyof Person, sel: boolean[], a = 0.05, b = 0.95) => { const v = uw(P.filter((_, i) => sel[i]).map((p) => p.q[k])); return `${wq(v, a).toFixed(0)}-${wq(v, b).toFixed(0)}`; };
  console.log(`${P.length} calculated adults, six main groups equally. Goes in: small ${pct(gs)} %, large ${pct(gl)} %, either ${pct(gs.map((x, i) => x || gl[i]!))} %, neither ${pct(gs.map((x, i) => !x && !gl[i]))} %, small only ${pct(gs.map((x, i) => x && !gl[i]))} %`);
  const onlyL = gs.map((x, i) => !x && gl[i]!);
  for (const [n, sel] of [["fits the small", gs], ["needs the large", onlyL]] as const) console.log(`  ${n.padEnd(16)} 5th-95th percentile: length ${rng("L", sel)}, breadth ${rng("B", sel)}, height ${rng("H", sel)}, circumference ${rng("C", sel)} mm; full range of circumference ${rng("C", sel, 0, 1)}`);
  for (const g of MAIN) { const I = P.map((p, i) => (p.g === g.id ? i : -1)).filter((i) => i >= 0); console.log(`  ${g.id.padEnd(20)} small ${(100 * I.filter((i) => gs[i]).length / I.length).toFixed(0)} %, large only ${(100 * I.filter((i) => onlyL[i]).length / I.length).toFixed(0)} %, neither ${(100 * I.filter((i) => !gs[i] && !gl[i]).length / I.length).toFixed(0)} %`); }
  console.log("\nSIZE RULES. too small = told small, does not go in (must exchange). too big = told large although the small would go in (looser). Percent of all adults.");
  const cost = (told: boolean[]) => ({ bad: W1 * told.filter((t, i) => t && !gs[i]).length, loose: W1 * told.filter((t, i) => !t && gs[i]).length });
  const search = (name: string, rule: (q: Person, a: number, b: number) => boolean, A: number[], B: number[]) => { for (const cap of [2, 1e9]) { let b: any = null; for (const x of A) for (const y of B) { const c = cost(P.map((p) => rule(p.q, x, y))); if (c.bad > cap) continue; if (!b || c.bad + c.loose < b.t) b = { t: c.bad + c.loose, x, y, ...c }; } if (b) console.log(`  ${name.padEnd(34)} ${cap < 9 ? "at most 2 % too small" : "fewest errors       "}: limits ${b.x}${B.length > 1 ? " / " + b.y : ""} mm -> too small ${f1(b.bad)} %, too big ${f1(b.loose)} %`); } };
  const seq = (a: number, b: number, s: number) => Array.from({ length: Math.round((b - a) / s) + 1 }, (_, i) => a + i * s);
  search("circumference only", (q, a) => q.C <= a, seq(520, 600, 2), [0]); search("length only", (q, a) => q.L <= a, seq(170, 205, 1), [0]); search("length and breadth", (q, a, b) => q.L <= a && q.B <= b, seq(180, 205, 1), seq(140, 170, 1));
  const mean = (r: R[], f: (x: R) => number) => r.reduce((a, b) => a + f(b), 0) / Math.max(1, r.length), pick = (r: R[], sel: boolean[]) => r.filter((_, i) => sel[i]);
  const line = (n: string, r: R[]) => console.log(`  ${n.padEnd(44)} mean gap ${f1(mean(r, (x) => x.mean))} | side gap ${f1(mean(r, (x) => x.gaps[2]!))} | front+rear ${f1(mean(r, (x) => x.gaps[0]! + x.gaps[1]!))} | face within 12 mm ${mean(r, (x) => 100 * x.within[3]! / x.area).toFixed(0)} % | Oz in reach ${mean(r, (x) => (x.siteGap[8]! <= 12 ? 100 : 0)).toFixed(0)} % | nine sites ${mean(r, (x) => (x.t[3] ? 100 : 0)).toFixed(0)} %`);
  console.log("\nTHE WRONG SIZE"); const both = gs.map((x, i) => x && gl[i]!);
  line("fits the small, wears the small", pick(rs, both)); line("the same people wearing the large", pick(rl, both)); line("needs the large, wears the large", pick(rl, onlyL));
  const near = P.map((p, i) => onlyL[i]! && rs[i]!.t[0] === false), rch = P.map((p, i) => (onlyL[i] ? seat(S, new Head(p.q.L, p.q.B, p.q.H, p.q.p)).reach : NaN)).filter(Number.isFinite); console.log(`  needs the large, tries the small: lower edge stops short of a full pod at Fpz or Oz by a median ${f1(5.7 - wq(uw(rch), 0.5))} mm (5th-95th ${f1(5.7 - wq(uw(rch), 0.95))} to ${f1(5.7 - wq(uw(rch), 0.05))})`); void near;
  console.log("\nHAIR (mm between scalp and shell). Share whose size changes or who fit neither"); for (const h of [3, 5, 8]) { const a = P.map((p) => test(S, p.q, { hair: h }).t[0]!), b = P.map((p) => test(L, p.q, { hair: h }).t[0]!); console.log(`  ${h} mm: small ${pct(a)} %, large only ${pct(a.map((x, i) => !x && b[i]!))} %, neither ${pct(a.map((x, i) => !x && !b[i]))} %; moved from small to large ${pct(gs.map((x, i) => x && !a[i] && b[i]!))} %`); }
  const show = (n: string, r: R[]) => { const ok = r.filter((x) => x.t[0]); const all = (t: number) => f1(W1 * ok.filter((x) => x.siteGap.every((g) => g <= t)).length); console.log(`  ${n.padEnd(34)} T1 ${pct(r.map((x) => x.t[0]!))} T2b ${pct(r.map((x) => x.t[2]!))} T3 ${pct(r.map((x) => x.t[3]!))} T4 ${pct(r.map((x) => x.t[4]!))} | mean gap ${f1(mean(ok, (x) => x.mean))} | nine sites with travel 12/15/18/21 mm: ${all(12)} / ${all(15)} / ${all(18)} / ${all(21)} | Oz ${W1 && f1(W1 * ok.filter((x) => x.siteGap[8]! <= 12).length)} at 12, gap p95 ${f1(wq(uw(ok.map((x) => x.siteGap[8]!)), 0.95))} | tile travel for 95 % of face: 90th-percentile person's ${tile(ok)}`); };
  const TH = [5, 8, 10, 12, 15, 20, 25, 30], tile = (r: R[]) => { const need = r.map((x) => { const i = x.within.findIndex((w) => w >= 0.95 * x.area); return i < 0 ? 35 : TH[i]!; }); return `<= ${wq(uw(need), 0.9)} mm`; };
  console.log("\nONE, TWO AND THREE SIZES (percent of adults; each person gets the smallest that goes on)");
  const first = (...sets: R[][]) => P.map((_, i) => sets.find((s) => s[i]!.t[0])?.[i] ?? sets.at(-1)![i]!);
  const run = (sh: Shell) => P.map((p) => test(sh, p.q)); show("present shell", run(make("present"))); show("one head-shaped (one99)", rl); show("two (small60 + one99)", first(rs, rl));
  const a = sized(0.4), b = sized(0.75); show("three (40th, 75th, one99)", first(run(a), run(b), rl)); console.log(`  three-size faces: ${a.areaCm2.toFixed(0)}, ${b.areaCm2.toFixed(0)}, ${L.areaCm2.toFixed(0)} cm2`); void LIMITS; void sites1020;
}
const m = process.argv[2]; if (m !== "fit") geom(); if (m !== "geom") fit();
