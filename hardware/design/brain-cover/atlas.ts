/**
 * Makes brain.json: where the brain and the skin lie in an average adult head, turned into the project's head frame.
 *
 *   bun hardware/design/brain-cover/atlas.ts <folder>            write brain.json
 *   bun hardware/design/brain-cover/atlas.ts <folder> --check    exit 1 if it differs
 *
 * The source files are not kept in this repository. <folder> holds the unpacked files of two public Python packages, read as plain data (no Python is run):
 *   nilearn 0.14.1  nilearn/datasets/data/mni_icbm152_{gm,wm}_tal_nlin_sym_09a_converted.nii.gz   average of 152 adults, grey and white matter, 1 mm
 *   mne 1.13.2      mne/data/fsaverage/fsaverage-head.fif, fsaverage-fiducials.fif               average of 40 adults, outer skin with face, landmarks
 *
 * OUTPUT FRAME (mm, z UP): +x forward, +y right, origin midway between the ear canals (tragion height), z = 0 the eye-ear plane; x = 0 midway between brow and
 * the back of the head, as the head model of checks/headfit.ts has it. The two averages are in MNI152 and MNI305 space, taken as one: they differ by a few mm.
 */
import { readFileSync, writeFileSync } from "fs";
import { join } from "path";
import { gunzipSync } from "zlib";

type V3 = [number, number, number];
const dir = process.argv[2], OUT = join(import.meta.dir, "brain.json");
if (!dir) { console.error("give the folder that holds the unpacked source files"); process.exit(2); }
/** Smallest NIfTI-1 reader that covers these two files: bytes, 1 mm, one volume, an affine. */
function nifti(f: string) {
  const b = gunzipSync(readFileSync(f)), d = [1, 2, 3].map((i) => b.readInt16LE(40 + 2 * i)) as V3, t = b.readInt16LE(70), o = b.readFloatLE(108), A = [0, 1, 2].map((r) => b.readFloatLE(280 + 16 * r + 12)) as V3, n = d[0] * d[1] * d[2];
  if (t !== 2 || [0, 1, 2].some((r) => b.readFloatLE(280 + 16 * r + 4 * r) !== 1)) throw new Error("not the file expected"); return { d, A, v: b.subarray(o, o + n) };
}
/** Point lists and landmarks of a FIFF file (big-endian tags). */
function fiff(f: string) {
  const b = readFileSync(f), pts: V3[][] = [], marks: Record<number, V3> = {};
  for (let o = 0; o < b.length - 16; ) { const kind = b.readInt32BE(o), size = b.readInt32BE(o + 8), next = b.readInt32BE(o + 12), at = (q: number) => b.readFloatBE(o + 16 + q) * 1000; if (kind === 3105) pts.push(Array.from({ length: (size - 12) / 12 }, (_, i) => [at(12 * i), at(12 * i + 4), at(12 * i + 8)] as V3)); if (kind === 213) marks[b.readInt32BE(o + 20)] = [at(8), at(12), at(16)]; if (next < 0) break; o = next > 0 ? next : o + 16 + size; }
  return { pts, marks };
}
const D = join(dir, "nilearn/datasets/data/mni_icbm152_"), gm = nifti(D + "gm_tal_nlin_sym_09a_converted.nii.gz"), wm = nifti(D + "wm_tal_nlin_sym_09a_converted.nii.gz");
const skin = fiff(join(dir, "mne/data/fsaverage/fsaverage-head.fif")).pts[0]!, m = fiff(join(dir, "mne/data/fsaverage/fsaverage-fiducials.fif")).marks, ear: V3 = [0, (m[1]![1] + m[3]![1]) / 2, (m[1]![2] + m[3]![2]) / 2], nas = m[2]!;
/** The eye-ear plane is set through the root of the nose: it lies 0.13 of the head's height above the tragions (headfit.ts, Korean survey). Solved by turning. */
const turn = (p: V3, a: number): V3 => { const y = p[1] - ear[1], z = p[2] - ear[2], c = Math.cos(a), s = Math.sin(a); return [c * y - s * z, p[0], s * y + c * z]; };
let a = 0; for (let i = 0; i < 40; i++) { const H = Math.max(...skin.map((p) => turn(p, a)[2])), z = turn(nas, a)[2]; a += (0.13 * H - z) / 115; }
const S0 = skin.map((p) => turn(p, a)), H = Math.max(...S0.map((p) => p[2])), up = S0.filter((p) => p[2] > 0.25 * H), front = Math.max(...up.map((p) => p[0])), back = Math.min(...S0.filter((p) => p[2] > 0.1 * H).map((p) => p[0])), B = Math.max(...up.map((p) => p[1])) - Math.min(...up.map((p) => p[1])), mid = (front + back) / 2, L = front - back;
const r1 = (x: number, n = 1) => { const v = Math.round(x * 10 ** n) / 10 ** n; return v === 0 ? 0 : v; }, move = (p: V3): V3 => { const q = turn(p, a); return [q[0] - mid, q[1], q[2]]; };
/** Brain cells of 3 mm: filled if at least a third of the 1 mm samples inside are more than half grey or white matter. Left and right are made alike by taking either. */
const C = 3, lo: V3 = [-99, -78, -48], N: V3 = [66, 53, 62], cnt = N[0] * N[1] * N[2], id = (i: number, j: number, k: number) => (k * N[1] + j) * N[0] + i;
const val = (x: number, y: number, z: number) => { const i = Math.round(x - gm.A[0]), j = Math.round(y - gm.A[1]), k = Math.round(z - gm.A[2]); if (i < 0 || j < 0 || k < 0 || i >= gm.d[0] || j >= gm.d[1] || k >= gm.d[2]) return 0; const q = (k * gm.d[1] + j) * gm.d[0] + i; return gm.v[q]! + wm.v[q]!; };
const ca = Math.cos(a), sa = Math.sin(a), bits = new Uint8Array(Math.ceil(cnt / 8)); let cells = 0;
for (let k = 0; k < N[2]; k++) for (let j = 0; j < N[1]; j++) for (let i = 0; i < N[0]; i++) {
  let n = 0; for (let w = 0; w < 27; w++) { const X = lo[0] + i * C + (w % 3) - 1 + mid, Y = lo[1] + j * C + (Math.floor(w / 3) % 3) - 1, Z = lo[2] + k * C + Math.floor(w / 9) - 1, y = ca * X + sa * Z + ear[1], z = -sa * X + ca * Z + ear[2]; if (Math.max(val(Y, y, z), val(-Y, y, z)) > 127) n++; }
  if (n >= 9) { const q = id(i, j, k); bits[q >> 3]! |= 1 << (q & 7); cells++; }
}
const out = {
  _status: "CALCULATED from two published averages of adult heads. Not a person, not a scan by this project. Regenerate with atlas.ts.",
  _source: ["Brain: ICBM 2009a nonlinear symmetric average of 152 adults, as shipped in nilearn 0.14.1. Copyright (C) 1993-2009 Louis Collins, McConnell Brain Imaging Centre, Montreal Neurological Institute, McGill University. Licence wording to be checked before anything ships.", "Skin and landmarks: FreeSurfer fsaverage, 40 adults, as shipped in mne 1.13.2."],
  frame: "mm, z up, x forward, y right; origin at tragion height, x = 0 midway between brow and back of head", turnDeg: r1((a * 180) / Math.PI), head: { L: r1(L), B: r1(B), H: r1(H) },
  marks: { nasion: move(nas).map((x) => r1(x)), ear: move([m[3]![0], ear[1], ear[2]]).map((x) => r1(x)), inionOfEegTable: move([0, -117.4, -39.9]).map((x) => r1(x)) },
  brain: { cell: C, lo, n: N, filled: cells, bits: Buffer.from(bits).toString("base64") }, skin: S0.map((p) => [r1(p[0] - mid, 0), r1(p[1], 0), r1(p[2], 0)]).filter((p) => p[2]! > -70),
};
const text = JSON.stringify(out).replace(/,"(_source|frame|turnDeg|head|marks|brain|skin)":/g, ',\n"$1":') + "\n";
if (process.argv.includes("--check")) { if (readFileSync(OUT, "utf8") !== text) { console.error("brain.json differs"); process.exit(1); } console.log("brain.json reproduces"); }
else { writeFileSync(OUT, text); console.log(out.turnDeg, out.head, out.marks, cells, text.length); }
