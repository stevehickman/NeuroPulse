#!/usr/bin/env bun
/**
 * check-hub-wire-format.ts — the hub session descriptor is diffed, not read.
 *
 * NP-FW-HUB-001 §4 specifies the wire format that the shared NPPS core
 * (`common/npps-core/src/compiler.rs`, run by the web app through `app/web/src/lib/hubCompiler.ts`)
 * writes and `firmware/hub_control/src/np_protocol.c` parses. Until this gate the
 * two implementations agreed only by inspection (OI-FWHUB-03) — the state that
 * made OI-DOC-01 expensive, and one NP-CONV-001 §8 forbids for a cross-artifact
 * interface: agreement is established by mechanical diff, never by review.
 *
 *   bun scripts/check-hub-wire-format.ts
 *   bun scripts/check-hub-wire-format.ts --self-test
 *
 * ── The three corners ────────────────────────────────────────────────────────
 *
 *  DOC       §4.1's constants, §4.3's target table, §4.5's current version and
 *            §4.6's per-modality parameter table.
 *  FIRMWARE  np_hub_config.h's defines, np_hub_types.h's enums, and the size
 *            and field offsets of every packed struct, computed from its
 *            declaration.
 *  COMPILER  what compileProtocol() WRITES, which is the Rust core's output (OI-NPPS-CORE-01).
 *            The compiler is run once per modality, through the web wrapper and the
 *            WebAssembly build (scripts/build-npps-wasm.sh), and its blob is decoded with the
 *            FIRMWARE's field offsets, so a header field written at the wrong offset, a
 *            parameter block of the wrong length or a mis-numbered slot is seen as the parser
 *            would see it. The core's constants (`const SLOT_TMS: u32 = 12;` in compiler.rs) are
 *            also read statically, because a constant no fixture reaches is still a wire value.
 *
 * ── What it checks ───────────────────────────────────────────────────────────
 *
 *  A. CONSTANTS at all three corners: magic, version, UUID/serial/signature
 *     lengths, command and params maxima, the socket mask width, the slot
 *     range and NP_HUB_SLOT_NONE.
 *  B. LAYOUT: header and command-header sizes; each compiled blob's header
 *     fields and command headers decoded at the firmware's offsets; the body
 *     consumed exactly (§4.4's last row).
 *  C. PER MODALITY: §4.6's code, struct and byte count against the enum and
 *     the packed struct; the compiler's params_len and target against both.
 *  D. COVERAGE: every firmware mod type but NONE is a §4.6 row and is emitted
 *     by the compiler; no row names a code the firmware lacks.
 *  E. LIMITS (REQ-FWHUB-78): the limits the hub refuses at (np_cmd_limits.h)
 *     that restate a value of common/npps/constants.json are that value, in
 *     the wire's unit. The hub does not take the JSON at build time, so
 *     without this a change to either side is silent.
 *  F. VISUAL MODES (REQ-FWHUB-08, REQ-NPPS-33 (f)): the MEANING of the goggles'
 *     mode byte, which A to E cannot see because every value has the same
 *     width. §4.6's visual mode table against np_visual_mode_t and
 *     NP_VISUAL_MODE_MAX; its "drives at freq_hz" column against the modes
 *     NP_VISUAL_PPX_ZONE tests (REQ-FWHUB-65, -66); its NPPS column against
 *     NP-NPPS-REF-001 §4.8's `mode` values; the core's VISUAL_MODE_* constants
 *     and MODE_F_REGULATORY_CLEARED against the enum and the firmware flag
 *     (REQ-FWHUB-22); and the compiler RUN once per NPPS mode, its mode and
 *     mode_f_enable bytes decoded at the firmware's offsets, or its refusal
 *     where the table says the hub cannot carry the mode. The core wrote
 *     `mode_f` as 3, which the hub runs as combined photic + EMDR, and this
 *     check passed: nothing compared what the byte means.
 *
 * ── Direction of authority ───────────────────────────────────────────────────
 *
 * §4 says "this section and np_protocol.c are the same artifact seen twice, and
 * the compiler is wrong" (REQ-FWHUB-08). A doc/firmware disagreement names both;
 * a compiler disagreement names the compiler.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-hub-wire-format.ts --self-test
 * CI-Scans: NP-FW-HUB-001 §4's wire format against np_hub_config.h, np_hub_types.h and the Rust NPPS core's compiled output
 * CI-Scan-Paths: docs/np_fw_hub_001.md docs/np_npps_ref_001.md firmware/hub_control/include/** common/npps-core/** common/npps/constants.json app/web/src/lib/** scripts/check-hub-wire-format.ts
 * CI-Self-Test-Reads-Tree: its fixtures are the real §4, headers and compiler source with one perturbation each, and the real compiler's output with one byte tampered — the compiler is RUN, and a hand-written fixture compiler would only test itself
 */

import { readFileSync, mkdtempSync, mkdirSync, writeFileSync, copyFileSync } from "fs";
import { join, resolve, dirname } from "path";
import { tmpdir } from "os";

const rootFlag = process.argv.indexOf("--root");
const ROOT =
  rootFlag >= 0 && process.argv[rootFlag + 1]
    ? resolve(process.argv[rootFlag + 1]!)
    : join(import.meta.dir, "..");

const DOC = "docs/np_fw_hub_001.md";
const CONFIG = "firmware/hub_control/include/np_hub_config.h";
const TYPES = "firmware/hub_control/include/np_hub_types.h";
/** Generated from common/npps/constants.json: the serial length is shared with the apps' GATT code, so it is defined there. */
const WIRE = "firmware/common/include/np_app_wire_constants.h";
/** The compiler: the Rust core, whose constants are read statically. */
const COMPILER = "common/npps-core/src/compiler.rs";
const LIMITS = "firmware/hub_control/include/np_cmd_limits.h";
const SHARED = "firmware/common/include/np_shared_constants.h";
const CONSTANTS = "common/npps/constants.json";
/** NPPS's own vocabulary: §4.8's `mode` values are the NPPS side of §4.6's visual mode table. */
const NPPS_REF = "docs/np_npps_ref_001.md";
/** A hub limit that restates a shared constant: the firmware macro, the JSON constant, and the factor from the JSON's unit to the wire's. */
const SHARED_LIMITS: [string, string, number, string?][] = [
  ["NP_BES_FREQ_MHZ_MIN", "BES_TACS_MIN_HZ", 1000],
  ["NP_BES_FREQ_MHZ_MAX", "BES_TACS_MAX_HZ", 1000],
  ["STIM_MAX_AMP_BES_UA", "BES_TACS_MAX_MILLIAMPS", 1000],
  ["STIM_MAX_AMP_TDCS_UA", "TDCS_MAX_MILLIAMPS", 1000],
  // The acoustic ceiling is in np_hub_config.h, not np_cmd_limits.h; the wire carries half-dB (OI-NPPS-ABS-02).
  ["NP_AUDIO_MAX_LEVEL_HALF_DB", "AUDIO_MAX_DB_SPL", 2, CONFIG],
  ["NP_AUDIO_MAX_TONE_HZ", "AUDIO_MAX_TONE_HZ", 1, CONFIG],
  // The tDCS ramp every ramp-derived bound rests on lives in the shared header (np_cmd_limits.h and np_hd_config.h read it).
  ["NP_TDCS_MIN_RAMP_S", "TDCS_RAMP_SECONDS", 1, SHARED],
];
/** What runs it: the web wrapper over the WebAssembly build. Always the real tree's, since the self-test cannot rebuild Rust. */
const RUNNER = "app/web/src/lib/hubCompiler.ts";
/** The names the gate speaks in, and the Rust constants that carry them. Null: not a constant in the core. */
const RUST_NAME: Record<string, string | null> = {
  PROTO_MAGIC: "MAGIC", PROTO_VERSION: "VERSION", PROTO_UUID_LEN: null, PROTO_SERIAL_LEN: null,
  PROTO_SIG_LEN: "SIG_LEN", PROTO_CMD_MAX: "CMD_MAX", SOCKET_MASK_BYTES: "SOCKET_MASK_BYTES",
  SLOT_NONE: "SLOT_NONE", SLOT_FIRST_VALID: "SLOT_FIRST_VALID", HEADER_LEN: "HEADER_LEN", CMD_HDR_LEN: "CMD_HDR_LEN",
};

const read = (root: string, rel: string): string => readFileSync(join(root, rel), "utf8");
const stripComments = (s: string): string =>
  s.replace(/\/\*[\s\S]*?\*\//g, " ").replace(/\/\/[^\n]*/g, " ");

// ── Firmware side ────────────────────────────────────────────────────────────

/** `#define NAME <int>` or `#define NAME OTHER_NAME`, resolved. */
function parseDefines(src: string): Map<string, number> {
  const raw = new Map<string, string>();
  for (const m of stripComments(src).matchAll(/^[ \t]*#define[ \t]+(\w+)[ \t]+([^\n]+)$/gm)) {
    raw.set(m[1]!, m[2]!.trim());
  }
  const out = new Map<string, number>();
  const resolveOne = (name: string, depth = 0): number | undefined => {
    if (out.has(name)) return out.get(name);
    const v = raw.get(name);
    if (v === undefined || depth > 8) return undefined;
    const lit = /^\(?\s*(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\s*\)?$/.exec(v);
    let n: number | undefined;
    if (lit) n = Number(lit[1]);
    else if (/^\w+$/.test(v)) n = resolveOne(v, depth + 1);
    if (n !== undefined) out.set(name, n);
    return n;
  };
  for (const k of raw.keys()) resolveOne(k);
  return out;
}

/** Body of `typedef enum { ... } <name>;`, as name → value. */
function parseEnum(src: string, name: string): Map<string, number> | null {
  const re = new RegExp(`typedef\\s+enum\\s*\\{([^}]*)\\}\\s*${name}\\s*;`);
  const m = re.exec(stripComments(src));
  if (!m) return null;
  const out = new Map<string, number>();
  let next = 0;
  for (const part of m[1]!.split(",")) {
    const e = /^\s*(\w+)\s*(?:=\s*(0[xX][0-9a-fA-F]+|-?\d+)[uU]?)?\s*$/.exec(part);
    if (!e) continue;
    const v = e[2] !== undefined ? Number(e[2]) : next;
    out.set(e[1]!, v);
    next = v + 1;
  }
  return out;
}

type Field = { name: string; offset: number; size: number };
type Struct = { packed: boolean; fields: Field[]; size: number };

const TYPE_SIZE: Record<string, number> = {
  uint8_t: 1, int8_t: 1, char: 1, bool: 1,
  uint16_t: 2, int16_t: 2,
  uint32_t: 4, int32_t: 4, float: 4,
};

/**
 * `typedef struct [__attribute__((packed))] { ... } <name>;`. Only packed
 * structs are laid out — an unpacked one's offsets depend on the ABI, and a
 * wire struct that is not packed is itself the finding.
 */
function parseStruct(src: string, name: string, defs: Map<string, number>): Struct | string {
  const clean = stripComments(src);
  const re = new RegExp(`typedef\\s+struct\\s*(__attribute__\\s*\\(\\(\\s*packed\\s*\\)\\))?\\s*\\{([^}]*)\\}\\s*${name}\\s*;`);
  const m = re.exec(clean);
  if (!m) return `${name} not found`;
  const fields: Field[] = [];
  let off = 0;
  for (const decl of m[2]!.split(";")) {
    const d = decl.trim();
    if (!d) continue;
    const f = /^(\w+)\s+(\w+)\s*(?:\[\s*(\w+)\s*\])?$/.exec(d);
    if (!f) return `${name}: cannot read field "${d}"`;
    const base = TYPE_SIZE[f[1]!];
    if (base === undefined) return `${name}.${f[2]}: unknown type ${f[1]}`;
    let n = 1;
    if (f[3] !== undefined) {
      const k = /^\d+$/.test(f[3]) ? Number(f[3]) : defs.get(f[3]);
      if (k === undefined) return `${name}.${f[2]}: array bound ${f[3]} does not resolve`;
      n = k;
    }
    fields.push({ name: f[2]!, offset: off, size: base * n });
    off += base * n;
  }
  return { packed: m[1] !== undefined, fields, size: off };
}

// ── Specification side ───────────────────────────────────────────────────────

type DocRow = { code: number; modType: string; struct: string; bytes: number; slot: string | null };
type DocSpec = {
  magic?: number; version?: number; uuidLen?: number; serialLen?: number; sigLen?: number;
  cmdMax?: number; paramsMax?: number; targetMax?: number; maskBytes?: number;
  slotNone?: number; slotLo?: number; slotHi?: number; latestVersion?: number;
  rows: DocRow[];
};

function parseDoc(text: string): DocSpec {
  const start = text.search(/^## 4\. /m);
  const end = text.search(/^## 5\. /m);
  const s = start >= 0 ? text.slice(start, end > start ? end : undefined) : "";
  const num = (re: RegExp): number | undefined => {
    const m = re.exec(s);
    return m ? Number(m[1]) : undefined;
  };
  const spec: DocSpec = {
    magic: num(/`NP_HUB_PROTO_MAGIC`\s*=\s*`(0x[0-9A-Fa-f]+)`/),
    version: num(/`NP_HUB_PROTO_VERSION`\s*=\s*(\d+)/),
    uuidLen: num(/UUID\s+(\d+)\s*B/),
    serialLen: num(/serial\s+(\d+)\s*B/),
    sigLen: num(/signature\s+(\d+)\s*B/),
    cmdMax: num(/`NP_HUB_PROTO_CMD_MAX`\s*=\s*(\d+)/),
    paramsMax: num(/`NP_HUB_PROTO_PARAMS_MAX`\s*=\s*(\d+)/),
    targetMax: num(/`NP_HUB_PROTO_TARGET_MAX`\s*=\s*(\d+)/),
    maskBytes: num(/`NP_HUB_SOCKET_MASK_BYTES`\s*=\s*(\d+)/),
    slotNone: num(/`NP_HUB_SLOT_NONE`\s*\(`(0x[0-9A-Fa-f]+)`\)/),
    slotLo: num(/valid slot in `\[(\d+),\s*\d+\]`/),
    slotHi: num(/valid slot in `\[\d+,\s*(\d+)\]`/),
    rows: [],
  };
  // §4.5: the current version is the bold row.
  const v = /^\|\s*\*\*(\d+)\*\*\s*\|/m.exec(s);
  if (v) spec.latestVersion = Number(v[1]);
  // §4.6: anchored on the header row, not the heading.
  const lines = s.split("\n");
  const head = lines.findIndex((l) => /^\|\s*Code\s*\|\s*`mod_type`\s*\|/.test(l));
  if (head >= 0) {
    for (let i = head + 2; i < lines.length; i++) {
      const line = lines[i]!;
      if (!line.startsWith("|")) break;
      const c = line.split("|").slice(1, -1).map((x) => x.trim().replace(/`/g, ""));
      if (c.length < 5) break;
      const slot = /^(NP_HUB_SLOT_\w+)/.exec(c[4]!);
      spec.rows.push({
        code: Number(c[0]),
        modType: c[1]!,
        struct: c[2]!,
        bytes: Number(c[3]),
        slot: /socket mask/i.test(c[4]!) ? null : slot ? slot[1]! : "?",
      });
    }
  }
  return spec;
}

// ── Compiler side ────────────────────────────────────────────────────────────

/** Top-level `const NAME = <int>;` — the constants the compiler mirrors. */
function parseCompilerConsts(src: string): Map<string, number> {
  const out = new Map<string, number>();
  for (const m of stripComments(src).matchAll(/^(?:pub\s+)?const\s+(\w+)\s*:\s*\w+\s*=\s*(0[xX][0-9a-fA-F_]+|\d[\d_]*)\s*;/gm)) {
    out.set(m[1]!, Number(m[2]!.replace(/_/g, "")));
  }
  return out;
}

/**
 * One protocol per modality. Parameter values do not affect any length but
 * PBM's, whose wavelength selects base vs smart, so PBM appears twice.
 */
const FIXTURES: { label: string; type: string; params: object }[] = [
  { label: "pbm_transcranial (660/808)", type: "pbm_transcranial", params: { zones: "named", zoneRefs: ["All"], wavelength: "808nm", irradianceMWcm2: 200, frequencyHz: 40, dutyCyclePercent: 25 } },
  { label: "pbm_transcranial (1064)", type: "pbm_transcranial", params: { zones: "named", zoneRefs: ["All"], wavelength: "1064nm", irradianceMWcm2: 14, frequencyHz: 40, dutyCyclePercent: 25 } },
  { label: "pbm_intranasal", type: "pbm_intranasal", params: { wavelength: "660nm", irradianceMWcm2: 60, frequencyHz: 10, dutyCyclePercent: 25 } },
  { label: "eeg_neurofeedback", type: "eeg_neurofeedback", params: { channels: "all", band: "alpha", closedLoopEnabled: false } },
  { label: "bes_tacs", type: "bes_tacs", params: { frequencyHz: 10, intensityMilliamps: 0.8, waveform: "sinusoidal" } },
  { label: "tdcs", type: "tdcs", params: { intensityMilliamps: 1.5, electrodePairs: [["F3", "F4"]], rampSeconds: 30, electrodeAreaCm2: 35 } },
  { label: "vns_hrv", type: "vns_hrv", params: { frequencyHz: 20, intensityMilliamps: 1, hrvProtocol: "standalone" } },
  { label: "audio_entrainment", type: "audio_entrainment", params: { carrierHz: 200, binauralBeatsHz: 10, volumeDb: 65, boneConductionPacer: false, eegAdaptive: false } },
  { label: "visual_stimulation", type: "visual_stimulation", params: { mode: "binocular", frequencyHz: 10, emdrCadenceHz: 1, enableModeF: false } },
  { label: "qeeg_21ch", type: "qeeg_21ch", params: { montage: "standard_1020", reference: "linked_ear", sloretaEnabled: true } },
  { label: "tms", type: "tms", params: { tmsProtocol: "rTMS", target: "DLPFC_L", frequencyHz: 10, intensityPercentMT: 110, pulseCount: 3000 } },
  { label: "pbm_deep_1170nm", type: "pbm_deep_1170nm", params: { intensityMWcm2: 500, frequencyHz: 40, dutyCyclePercent: 25 } },
  { label: "clinical_tacs", type: "clinical_tacs", params: { frequencyHz: 10, intensityMilliamps: 2, waveform: "sinusoidal", channelCount: 21 } },
  { label: "hd_tdcs", type: "hd_tdcs", params: { target: "DLPFC_L", montage: "ring_4x1", intensityMilliamps: 2 } },
  { label: "cervical_vns", type: "cervical_vns", params: { frequencyHz: 25, intensityMilliamps: 1.5 } },
  { label: "vibrotactile_40hz", type: "vibrotactile_40hz", params: { intensityG: 0.9, syncToAudio: true, syncToVisual: false } },
];

const DURATION_S = 60;

function protocolFor(type: string, params: object): object {
  return {
    id: "wire-check", name: "wire-check", description: "", author: "check", version: "1",
    tags: [], createdAt: "2026-01-01", modifiedAt: "2026-01-01", isPredefined: false,
    timingMode: { type: "duration", seconds: DURATION_S },
    modalities: [{
      id: "m1", enabled: true,
      interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 },
      modalityParams: { type, params },
    }],
  };
}

type Compiled = { label: string; blob: Uint8Array } | { label: string; error: string };

/** The self-test's hook: a compiled blob with one thing wrong, as a miscompiling core would write it. */
type Tamper = (label: string, blob: Uint8Array) => Uint8Array;

async function runCompiler(tamper?: Tamper): Promise<Compiled[] | string> {
  let mod: { compileProtocol: (p: object, o: object) => { blob: Uint8Array } };
  try {
    mod = await import(join(ROOT, RUNNER));
  } catch (e) {
    return `${RUNNER} did not load — ${(e as Error).message}`;
  }
  // One zone naming sockets 1..3 is enough: the bitmap is fixed-width.
  const zones = new Map([["All", { name: "All", sockets: [1, 2, 3] }]]);
  return FIXTURES.map((f) => {
    try {
      const blob = mod.compileProtocol(protocolFor(f.type, f.params), { zones }).blob;
      return { label: f.label, blob: tamper ? tamper(f.label, blob.slice()) : blob };
    } catch (e) {
      return { label: f.label, error: (e as Error).message };
    }
  });
}

// ── F. Visual modes ──────────────────────────────────────────────────────────

type VisualRow = { value: number; name: string; npps: string[]; flag: Map<string, number>; drives: boolean };

/** §4.6's visual mode table, anchored on its header row. A `mode_f_enable` cell is one digit for every NPPS mode in the
 *  row, or "N for `x`" pairs. */
export function parseVisualModeTable(docText: string): VisualRow[] | string {
  const start = docText.search(/^## 4\. /m);
  const end = docText.search(/^## 5\. /m);
  const sec = start >= 0 ? docText.slice(start, end > start ? end : undefined) : "";
  const lines = sec.split("\n");
  const head = lines.findIndex((l) => /^\|\s*`mode`\s*\|\s*`np_visual_mode_t`\s*\|\s*NPPS `mode`\s*\|\s*`mode_f_enable`\s*\|\s*Drives at `freq_hz`\s*\|/.test(l));
  if (head < 0) return `${DOC} §4.6: the visual mode table did not parse (no header row "| \`mode\` | \`np_visual_mode_t\` | NPPS \`mode\` | \`mode_f_enable\` | Drives at \`freq_hz\` |")`;
  const rows: VisualRow[] = [];
  for (let i = head + 2; i < lines.length && lines[i]!.startsWith("|"); i++) {
    const c = lines[i]!.split("|").slice(1, -1).map((x) => x.trim());
    if (c.length !== 5) return `${DOC} §4.6 visual mode table: row "${lines[i]}" does not have five cells`;
    const npps = c[2] === "—" ? [] : [...c[2]!.matchAll(/`(\w+)`/g)].map((m) => m[1]!);
    const flag = new Map<string, number>();
    if (/^\d$/.test(c[3]!)) for (const n of npps) flag.set(n, Number(c[3]));
    else for (const m of c[3]!.matchAll(/(\d)\s+for\s+`(\w+)`/g)) flag.set(m[2]!, Number(m[1]));
    for (const n of npps) if (!flag.has(n)) return `${DOC} §4.6 visual mode table: no mode_f_enable value for \`${n}\``;
    if (!/^(yes|no)$/.test(c[4]!)) return `${DOC} §4.6 visual mode table: "Drives at freq_hz" is "${c[4]}", not yes or no`;
    rows.push({ value: Number(c[0]), name: c[1]!.replace(/`/g, ""), npps, flag, drives: c[4] === "yes" });
  }
  return rows.length ? rows : `${DOC} §4.6: the visual mode table has no rows`;
}

/** The modes `NP_VISUAL_PPX_ZONE` tests, as values: each `(mode) == X`, X an enum name or a literal. */
function zoneModes(config: string, visualEnum: Map<string, number>): number[] | string {
  const m = /#define\s+NP_VISUAL_PPX_ZONE\s*\(mode,\s*hz\)((?:[^\n]*\\\n)*[^\n]*)/.exec(config);
  if (!m) return `${CONFIG}: NP_VISUAL_PPX_ZONE did not parse`;
  const out: number[] = [];
  for (const t of m[1]!.matchAll(/\(mode\)\s*==\s*(\w+)/g)) {
    const lit = /^(\d+)[uU]?$/.exec(t[1]!);
    const v = lit ? Number(lit[1]) : visualEnum.get(t[1]!);
    if (v === undefined) return `${CONFIG}: NP_VISUAL_PPX_ZONE compares the mode with ${t[1]}, which is not an np_visual_mode_t value`;
    out.push(v);
  }
  return out.length ? out : `${CONFIG}: NP_VISUAL_PPX_ZONE tests no mode`;
}

/** NP-NPPS-REF-001 §4.8's `mode` row: its backticked values. */
function nppsModes(ref: string): string[] | string {
  const start = ref.search(/^### 4\.8 /m);
  if (start < 0) return `${NPPS_REF}: §4.8 not found`;
  const rest = ref.slice(start);
  const next = rest.slice(1).search(/^### /m);
  const sec = next >= 0 ? rest.slice(0, next + 1) : rest;
  const row = /^\|\s*`mode`\s*\|\s*`mode`\s*\|\s*string\s*\|([^\n]*)\|\s*$/m.exec(sec);
  if (!row) return `${NPPS_REF} §4.8: the \`mode\` row did not parse`;
  return [...row[1]!.matchAll(/`(\w+)`/g)].map((x) => x[1]!);
}

/** The NPPS modes no row carries: each must be refused by the compiler, never written as another mode. */
const UNCARRIED_MODES = ["combined", "photic", "retinalPBM", ""];

async function auditVisualModes(
  root: string, docText: string, types: string, config: string, compilerSrc: string,
  defs: Map<string, number>, tamper?: Tamper,
): Promise<string[]> {
  const v: string[] = [];
  const rows = parseVisualModeTable(docText);
  if (typeof rows === "string") return [rows];
  const visualEnum = parseEnum(types, "np_visual_mode_t");
  if (!visualEnum) return [`${TYPES}: np_visual_mode_t did not parse`];

  // Table against the enum, both ways, and against NP_VISUAL_MODE_MAX.
  for (const r of rows) {
    const e = visualEnum.get(r.name);
    if (e === undefined) v.push(`${DOC} §4.6 visual mode table: ${r.name} is not an np_visual_mode_t value`);
    else if (e !== r.value) v.push(`${DOC} §4.6 visual mode table: ${r.name} is mode ${r.value}, firmware np_visual_mode_t says ${e}`);
  }
  for (const [name, val] of visualEnum) {
    if (!rows.some((r) => r.name === name)) v.push(`${TYPES}: np_visual_mode_t ${name} (${val}) has no row in ${DOC} §4.6's visual mode table`);
  }
  const max = Math.max(...visualEnum.values());
  if (defs.get("NP_VISUAL_MODE_MAX") !== max) v.push(`${TYPES}: NP_VISUAL_MODE_MAX is ${defs.get("NP_VISUAL_MODE_MAX")}, the highest np_visual_mode_t value is ${max}: the hub would refuse a mode it has, or accept one it does not (REQ-FWHUB-78 (m))`);

  // "Drives at freq_hz" against the photic-zone predicate (REQ-FWHUB-65, -66).
  const zone = zoneModes(config, visualEnum);
  if (typeof zone === "string") v.push(zone);
  else {
    const want = rows.filter((r) => r.drives).map((r) => r.value).sort();
    const got = [...new Set(zone)].sort();
    if (want.join() !== got.join()) v.push(`NP_VISUAL_PPX_ZONE tests modes ${got.join(", ")}; ${DOC} §4.6 says modes ${want.join(", ")} drive at freq_hz: the photic refusal would miss a photic mode, or refuse one that is not`);
  }

  // The NPPS column against NPPS's own vocabulary.
  let ref = "";
  try { ref = read(root, NPPS_REF); } catch (e) { v.push(`cannot read ${NPPS_REF} — ${(e as Error).message}`); }
  const vocab = ref ? nppsModes(ref) : [];
  const carried = rows.flatMap((r) => r.npps);
  if (typeof vocab === "string") v.push(vocab);
  else if (ref) {
    for (const n of vocab) if (!carried.includes(n)) v.push(`NPPS mode \`${n}\` (${NPPS_REF} §4.8) has no row in ${DOC} §4.6's visual mode table`);
    for (const n of carried) if (!vocab.includes(n)) v.push(`${DOC} §4.6's visual mode table names NPPS mode \`${n}\`, which ${NPPS_REF} §4.8 does not have`);
  }
  for (const n of carried) if (carried.indexOf(n) !== carried.lastIndexOf(n)) v.push(`${DOC} §4.6's visual mode table names \`${n}\` twice`);

  // The core's constants, statically.
  const cc = parseCompilerConsts(compilerSrc);
  for (const [name, val] of cc) {
    if (!/^VISUAL_MODE_/.test(name)) continue;
    const e = visualEnum.get(`NP_${name}`);
    if (e === undefined) v.push(`${COMPILER}: ${name} is not a firmware np_visual_mode_t value (NP_${name})`);
    else if (e !== val) v.push(`${COMPILER}: ${name} = ${val}, firmware np_visual_mode_t says ${e} — the compiler is wrong (REQ-FWHUB-08)`);
  }
  const cleared = /^\s*(?:pub\s+)?const\s+MODE_F_REGULATORY_CLEARED\s*:\s*bool\s*=\s*(true|false)\s*;/m.exec(stripComments(compilerSrc));
  const fwCleared = parseDefines(config).get("NP_MODE_F_REGULATORY_CLEARED");
  if (!cleared) v.push(`${COMPILER}: const MODE_F_REGULATORY_CLEARED: bool not found`);
  if (fwCleared === undefined) v.push(`${CONFIG}: NP_MODE_F_REGULATORY_CLEARED did not parse`);
  else if (cleared && (cleared[1] === "true") !== (fwCleared !== 0)) {
    v.push(`${COMPILER}: MODE_F_REGULATORY_CLEARED is ${cleared[1]}, firmware NP_MODE_F_REGULATORY_CLEARED is ${fwCleared}: the core would refuse Mode F the hub runs, or write Mode F the hub ignores (REQ-FWHUB-22)`);
  }

  // The compiler's output, per NPPS mode, decoded at the firmware's offsets.
  const st = parseStruct(types, "np_mod_visual_params_t", defs);
  if (typeof st === "string") return [...v, `${TYPES}: ${st}`];
  const fMode = st.fields.find((x) => x.name === "mode");
  const fFlag = st.fields.find((x) => x.name === "mode_f_enable");
  if (!fMode || !fFlag) return [...v, `${TYPES}: np_mod_visual_params_t has no mode or mode_f_enable field`];
  let mod: { compileProtocol: (p: object, o: object) => { blob: Uint8Array } };
  try { mod = await import(join(ROOT, RUNNER)); } catch (e) { return [...v, `${RUNNER} did not load — ${(e as Error).message}`]; }
  const compileVisual = (label: string, mode: string, modeF: boolean): Uint8Array | string => {
    try {
      const blob = mod.compileProtocol(protocolFor("visual_stimulation", { mode, frequencyHz: 0, emdrCadenceHz: 1, enableModeF: modeF }), { zones: new Map() }).blob;
      return tamper ? tamper(label, blob.slice()) : blob;
    } catch (e) { return (e as Error).message; }
  };
  // Walk the commands as the parser would: the header, then cmd_hdr + target + params per command.
  const hdr = parseStruct(types, "np_proto_header_t", defs);
  const cmd = parseStruct(types, "np_proto_cmd_hdr_t", defs);
  if (typeof hdr === "string" || typeof cmd === "string") return [...v, `${TYPES}: the header structs did not parse`];
  const cf = (n: string) => cmd.fields.find((x) => x.name === n)!;
  const visualCode = parseEnum(types, "np_hub_mod_type_t")?.get("NP_MOD_VISUAL");
  const countAt = hdr.fields.find((x) => x.name === "cmd_count")!.offset;
  const visualParams = (blob: Uint8Array): Uint8Array | null => {
    const dv = new DataView(blob.buffer, blob.byteOffset, blob.byteLength);
    let at = hdr.size;
    for (let i = 0; i < blob[countAt]!; i++) {
      const plen = readField(dv, at, cf("params_len")), tlen = readField(dv, at, cf("target_len"));
      const body = at + cmd.size + tlen;
      if (readField(dv, at, cf("mod_type")) === visualCode && plen > 0) return blob.slice(body, body + plen);
      at = body + plen;
    }
    return null;
  };
  const modeFCleared = (fwCleared ?? 0) !== 0;
  for (const r of rows) for (const n of r.npps) {
    const flag = r.flag.get(n)!;
    const label = `visual mode ${n}`;
    const out = compileVisual(label, n, flag === 1);
    if (flag === 1 && !modeFCleared) {
      if (typeof out !== "string") v.push(`${label}: compiled, but the hub has Mode F compiled out (NP_MODE_F_REGULATORY_CLEARED = 0) and would run it as another session — the compiler must refuse it (REQ-FWHUB-22, REQ-NPPS-33 (f))`);
      else if (!/Mode F/.test(out)) v.push(`${label}: refused, but not for Mode F: ${out}`);
      continue;
    }
    if (typeof out === "string") { v.push(`${label}: refused (${out}); ${DOC} §4.6 says it is mode ${r.value}`); continue; }
    const pb = visualParams(out);
    if (!pb) { v.push(`${label}: the blob has no visual command`); continue; }
    if (pb[fMode.offset] !== r.value) v.push(`${label}: the compiler writes mode ${pb[fMode.offset]}; ${DOC} §4.6 says ${r.value} (${r.name}) — the compiler is wrong (REQ-FWHUB-08)`);
    if (pb[fFlag.offset] !== flag) v.push(`${label}: the compiler writes mode_f_enable ${pb[fFlag.offset]}; ${DOC} §4.6 says ${flag}`);
  }
  // A mode no row carries is refused, never written as another mode; and the Mode F flag on a mode that rides it is
  // refused while Mode F is compiled out.
  for (const n of UNCARRIED_MODES) {
    if (carried.includes(n)) continue;
    const out = compileVisual(`visual mode "${n}"`, n, false);
    if (typeof out !== "string") v.push(`visual mode "${n}": no row of ${DOC} §4.6 carries it, but the compiler wrote mode ${visualParams(out)?.[fMode.offset]} — it must refuse it (REQ-NPPS-33 (f))`);
  }
  if (!modeFCleared) {
    for (const r of rows) for (const n of r.npps) {
      if (r.flag.get(n) === 1) continue;
      const out = compileVisual(`visual mode ${n} + enable_mode_f`, n, true);
      if (typeof out !== "string") v.push(`visual mode ${n} with enable_mode_f: compiled, but the hub ignores mode_f_enable while Mode F is compiled out — the compiler must refuse it (REQ-FWHUB-22, REQ-NPPS-33 (f))`);
    }
  }
  return v;
}

// ── The audit ────────────────────────────────────────────────────────────────

function readField(dv: DataView, base: number, f: Field): number {
  if (f.size === 1) return dv.getUint8(base + f.offset);
  if (f.size === 2) return dv.getUint16(base + f.offset, true);
  return dv.getUint32(base + f.offset, true);
}

export async function audit(root: string, tamper?: Tamper): Promise<{ violations: string[]; scanned: number }> {
  const v: string[] = [];
  let doc: string, config: string, types: string, wire: string, compilerSrc: string;
  try {
    doc = read(root, DOC);
    config = read(root, CONFIG);
    types = read(root, TYPES);
    wire = read(root, WIRE);
    compilerSrc = read(root, COMPILER);
  } catch (e) {
    return { violations: [`cannot read a required file — ${(e as Error).message}`], scanned: 0 };
  }

  const spec = parseDoc(doc);
  if (spec.rows.length === 0) {
    return { violations: [`${DOC}: §4.6's parameter table did not parse — no rows found under its header`], scanned: 0 };
  }
  const defs = parseDefines(config);
  for (const [k, val] of parseDefines(types)) defs.set(k, val);
  for (const [k, val] of parseDefines(wire)) defs.set(k, val);
  const modEnum = parseEnum(types, "np_hub_mod_type_t");
  const kindEnum = parseEnum(types, "np_proto_target_kind_t");
  if (!modEnum) v.push(`${TYPES}: np_hub_mod_type_t did not parse`);
  if (!kindEnum) v.push(`${TYPES}: np_proto_target_kind_t did not parse`);
  const hdr = parseStruct(types, "np_proto_header_t", defs);
  const cmd = parseStruct(types, "np_proto_cmd_hdr_t", defs);
  for (const [n, s] of [["np_proto_header_t", hdr], ["np_proto_cmd_hdr_t", cmd]] as const) {
    if (typeof s === "string") v.push(`${TYPES}: ${s}`);
    else if (!s.packed) v.push(`${TYPES}: ${n} is not packed — its wire offsets would depend on the ABI`);
  }
  if (v.length) return { violations: v, scanned: spec.rows.length };
  const H = hdr as Struct;
  const C = cmd as Struct;
  const hf = (n: string) => H.fields.find((f) => f.name === n);
  const cf = (n: string) => C.fields.find((f) => f.name === n);
  for (const n of ["magic", "version", "cmd_count", "session_duration_ms", "hardware_version", "rules_stamp"]) {
    if (!hf(n)) v.push(`${TYPES}: np_proto_header_t has no field ${n}`);
  }
  for (const n of ["mod_type", "slot_id", "start_ms", "duration_ms", "params_len", "target_kind", "target_len"]) {
    if (!cf(n)) v.push(`${TYPES}: np_proto_cmd_hdr_t has no field ${n}`);
  }
  if (v.length) return { violations: v, scanned: spec.rows.length };

  const cc = parseCompilerConsts(compilerSrc);

  // A — constants, three corners. [doc, firmware define, compiler const].
  const fw = (n: string) => defs.get(n);
  const triples: [string, number | undefined, number | undefined, string | null][] = [
    ["magic", spec.magic, fw("NP_HUB_PROTO_MAGIC"), "PROTO_MAGIC"],
    ["version (§4.1)", spec.version, fw("NP_HUB_PROTO_VERSION"), "PROTO_VERSION"],
    ["version (§4.5 current row)", spec.latestVersion, fw("NP_HUB_PROTO_VERSION"), null],
    ["UUID length", spec.uuidLen, fw("NP_HUB_PROTO_UUID_LEN"), "PROTO_UUID_LEN"],
    ["serial length", spec.serialLen, fw("NP_GATT_DEVICE_SERIAL_LEN"), "PROTO_SERIAL_LEN"],
    ["signature length", spec.sigLen, fw("NP_HUB_PROTO_SIG_LEN"), "PROTO_SIG_LEN"],
    ["command maximum", spec.cmdMax, fw("NP_HUB_PROTO_CMD_MAX"), "PROTO_CMD_MAX"],
    ["params maximum", spec.paramsMax, fw("NP_HUB_PROTO_PARAMS_MAX"), null],
    ["target block maximum", spec.targetMax, fw("NP_HUB_PROTO_TARGET_MAX"), null],
    ["socket mask bytes", spec.maskBytes, fw("NP_HUB_SOCKET_MASK_BYTES"), "SOCKET_MASK_BYTES"],
    ["NP_HUB_SLOT_NONE", spec.slotNone, fw("NP_HUB_SLOT_NONE"), "SLOT_NONE"],
    ["first valid slot", spec.slotLo, fw("NP_HUB_SLOT_FIRST_VALID"), "SLOT_FIRST_VALID"],
    ["last valid slot", spec.slotHi, (fw("NP_HUB_SLOT_MAX") ?? NaN) - 1, null],
    ["header length", undefined, H.size, "HEADER_LEN"],
    ["command header length", undefined, C.size, "CMD_HDR_LEN"],
  ];
  for (const [label, d, f, cname] of triples) {
    if (f === undefined || Number.isNaN(f)) { v.push(`firmware: ${label} did not parse`); continue; }
    if (d !== undefined && d !== f) {
      v.push(`${label}: ${DOC} §4 says ${d}, firmware says ${f} — §4 and np_protocol.c must be the same artifact`);
    }
    const rust = cname === null ? null : RUST_NAME[cname];
    if (rust === undefined) v.push(`this check has no Rust name for ${cname}`);
    else if (rust !== null) {
      const c = cc.get(rust);
      if (c === undefined) v.push(`${COMPILER}: const ${rust} (${label}) not found`);
      else if (c !== f) v.push(`${label}: ${COMPILER} ${rust} = ${c}, firmware says ${f} — the compiler is wrong (REQ-FWHUB-08)`);
    }
  }
  if (spec.magic === undefined) v.push(`${DOC} §4.1: magic did not parse`);
  if (spec.version === undefined) v.push(`${DOC} §4.1: version did not parse`);
  if (spec.latestVersion === undefined) v.push(`${DOC} §4.5: no bold current-version row`);
  if (spec.slotLo === undefined || spec.slotHi === undefined) v.push(`${DOC} §4.3: slot range did not parse`);

  // Compiler's mirrored slot and mod-type constants, statically.
  for (const [name, val] of cc) {
    if (/^SLOT_/.test(name) && !["SLOT_NONE", "SLOT_FIRST_VALID", "SLOT_MAX"].includes(name)) {
      const f = fw(`NP_HUB_${name}`);
      if (f === undefined) v.push(`${COMPILER}: ${name} has no firmware NP_HUB_${name}`);
      else if (f !== val) v.push(`${COMPILER}: ${name} = ${val}, firmware NP_HUB_${name} = ${f}`);
    }
    if (name === "SLOT_MAX" && val !== fw("NP_HUB_SLOT_MAX")) {
      v.push(`${COMPILER}: SLOT_MAX = ${val}, firmware NP_HUB_SLOT_MAX = ${fw("NP_HUB_SLOT_MAX")}`);
    }
    if (/^MOD_/.test(name)) {
      const f = modEnum!.get(`NP_${name}`);
      if (f === undefined) v.push(`${COMPILER}: ${name} is not a firmware np_hub_mod_type_t value (NP_${name})`);
      else if (f !== val) v.push(`${COMPILER}: ${name} = ${val}, firmware says ${f}`);
    }
  }
  for (const [name, fv] of [["TARGET_SLOT", "NP_PROTO_TARGET_SLOT"], ["TARGET_SOCKET_MASK", "NP_PROTO_TARGET_SOCKET_MASK"]] as const) {
    const c = cc.get(name);
    const f = kindEnum!.get(fv);
    if (c === undefined || f === undefined) v.push(`target kind ${fv}: missing on ${c === undefined ? "compiler" : "firmware"} side`);
    else if (c !== f) v.push(`${COMPILER}: ${name} = ${c}, firmware ${fv} = ${f}`);
  }

  // C — §4.6 against firmware.
  const byCode = new Map<number, DocRow>();
  for (const r of spec.rows) {
    const e = modEnum!.get(r.modType);
    if (e === undefined) v.push(`${DOC} §4.6: ${r.modType} is not a firmware np_hub_mod_type_t value`);
    else if (e !== r.code) v.push(`${DOC} §4.6: ${r.modType} is code ${r.code}, firmware says ${e}`);
    if (byCode.has(r.code)) v.push(`${DOC} §4.6: code ${r.code} appears twice`);
    byCode.set(r.code, r);
    const st = parseStruct(types, r.struct, defs);
    if (typeof st === "string") v.push(`${TYPES}: ${st} (named by §4.6 for ${r.modType})`);
    else {
      if (!st.packed) v.push(`${TYPES}: ${r.struct} is not packed — its length depends on the ABI`);
      if (st.size !== r.bytes) {
        v.push(`${r.modType}: ${DOC} §4.6 says ${r.bytes} bytes, ${r.struct} is ${st.size} — REQ-FWHUB-10: a length change bumps the version`);
      }
      const pmax = fw("NP_HUB_PROTO_PARAMS_MAX");
      if (pmax !== undefined && st.size > pmax) v.push(`${r.struct} (${st.size} B) exceeds NP_HUB_PROTO_PARAMS_MAX (${pmax})`);
    }
    if (r.slot === "?") v.push(`${DOC} §4.6: ${r.modType}'s target is neither "socket mask" nor an NP_HUB_SLOT_* name`);
    else if (r.slot !== null) {
      const s = fw(r.slot);
      if (s === undefined) v.push(`${DOC} §4.6: ${r.modType} targets ${r.slot}, which firmware does not define`);
      else if (s < (fw("NP_HUB_SLOT_FIRST_VALID") ?? 0) || s >= (fw("NP_HUB_SLOT_MAX") ?? 0)) {
        v.push(`${DOC} §4.6: ${r.modType} targets ${r.slot} = ${s}, outside the valid slot range`);
      }
    }
  }
  // D — coverage, firmware → doc.
  for (const [name, code] of modEnum!) {
    if (name === "NP_MOD_NONE" || name === "NP_MOD_TYPE_COUNT") continue;
    if (!byCode.has(code)) v.push(`${name} (${code}) has no ${DOC} §4.6 row`);
  }

  // B + C — the compiler's actual output, decoded at firmware offsets.
  const compiled = await runCompiler(tamper);
  if (typeof compiled === "string") {
    v.push(compiled);
    return { violations: v, scanned: spec.rows.length };
  }
  const emitted = new Set<number>();
  const sigLen = fw("NP_HUB_PROTO_SIG_LEN") ?? 64;
  for (const c of compiled) {
    if ("error" in c) { v.push(`${COMPILER}: ${c.label} did not compile — ${c.error}`); continue; }
    const blob = c.blob;
    const dv = new DataView(blob.buffer, blob.byteOffset, blob.byteLength);
    const at = `${c.label}:`;
    if (blob.length < H.size + sigLen) { v.push(`${at} blob of ${blob.length} B is shorter than header + signature`); continue; }
    const magic = readField(dv, 0, hf("magic")!);
    const version = readField(dv, 0, hf("version")!);
    const count = readField(dv, 0, hf("cmd_count")!);
    const dur = readField(dv, 0, hf("session_duration_ms")!);
    if (magic !== fw("NP_HUB_PROTO_MAGIC")) v.push(`${at} header magic reads 0x${magic.toString(16)} at the firmware's offset`);
    if (version !== fw("NP_HUB_PROTO_VERSION")) v.push(`${at} header version reads ${version}, firmware expects ${fw("NP_HUB_PROTO_VERSION")}`);
    // SWR-HV-08: the stamp is a helmet version (1..15; the golden protocols carry the default, 1), and the bytes
    // after it, to the end of the header, are reserved and zero.
    const hw = readField(dv, 0, hf("hardware_version")!);
    if (hw !== 1) v.push(`${at} hardware_version reads ${hw} at the firmware's offset, expected 1 (the default, SWR-HV-07)`);
    // The reserved bytes run from just after it to the wavelength-rules stamp (SWR-HV-03), which is the rest of the header.
    const stampField = hf("rules_stamp")!;
    for (let i = hf("hardware_version")!.offset + 1; i < stampField.offset; i++) {
      if (blob[i] !== 0) v.push(`${at} reserved header byte ${i} is ${blob[i]}, expected 0`);
    }
    // The stamp: its field is the wire constant's length, it ends the header, and its origin is 0, 1 or 2. The golden
    // protocols compile under the shipped rules, which are a NeurOne release (origin 1); origin 0 states nothing and so
    // must be followed by zeros (np_protocol.c refuses anything else).
    const wireStamp = fw("NP_HUB_PROTO_RULES_STAMP_LEN");
    if (stampField.size !== wireStamp) v.push(`${TYPES}: rules_stamp is ${stampField.size} B, NP_HUB_PROTO_RULES_STAMP_LEN is ${wireStamp}`);
    if (stampField.offset + stampField.size !== H.size) v.push(`${TYPES}: rules_stamp does not end the header`);
    const origin = blob[stampField.offset]!;
    if (origin > 2) v.push(`${at} rules stamp origin is ${origin}, expected 0, 1 or 2`);
    else if (origin === 0 && blob.slice(stampField.offset + 1, stampField.offset + stampField.size).some((x) => x !== 0)) v.push(`${at} rules stamp states nothing (origin 0) but is not zero`);
    else if (origin !== 1) v.push(`${at} rules stamp origin is ${origin}; the golden protocols compile under the shipped rules, a NeurOne release (origin 1)`);
    if (dur !== DURATION_S * 1000) v.push(`${at} session_duration_ms reads ${dur} at the firmware's offset, expected ${DURATION_S * 1000}`);
    if (count < 1) { v.push(`${at} cmd_count reads ${count}`); continue; }
    let p = H.size;
    const end = blob.length - sigLen;
    for (let i = 0; i < count; i++) {
      if (p + C.size > end) { v.push(`${at} command ${i} header overruns the body`); break; }
      const modType = readField(dv, p, cf("mod_type")!);
      const slotId = readField(dv, p, cf("slot_id")!);
      const plen = readField(dv, p, cf("params_len")!);
      const kind = readField(dv, p, cf("target_kind")!);
      const tlen = readField(dv, p, cf("target_len")!);
      p += C.size + tlen + plen;
      if (plen === 0) continue;   // a stop command carries no params
      emitted.add(modType);
      const row = byCode.get(modType);
      if (!row) { v.push(`${at} emits mod_type ${modType}, which §4.6 has no row for`); continue; }
      if (plen !== row.bytes) {
        v.push(`${at} ${row.modType} params_len is ${plen}; ${DOC} §4.6 and ${row.struct} say ${row.bytes} — the compiler is wrong (REQ-FWHUB-08)`);
      }
      if (row.slot === null) {
        if (kind !== kindEnum!.get("NP_PROTO_TARGET_SOCKET_MASK")) v.push(`${at} ${row.modType} target_kind is ${kind}; §4.6 says socket mask`);
        if (tlen !== fw("NP_HUB_SOCKET_MASK_BYTES")) v.push(`${at} ${row.modType} target_len is ${tlen}; a socket mask is ${fw("NP_HUB_SOCKET_MASK_BYTES")}`);
        if (slotId !== fw("NP_HUB_SLOT_NONE")) v.push(`${at} ${row.modType} slot_id is ${slotId} on a socket target; §4.4 requires NP_HUB_SLOT_NONE`);
      } else {
        if (kind !== kindEnum!.get("NP_PROTO_TARGET_SLOT")) v.push(`${at} ${row.modType} target_kind is ${kind}; §4.6 says slot`);
        if (tlen !== 0) v.push(`${at} ${row.modType} target_len is ${tlen} on a slot target; §4.3 says 0`);
        if (slotId !== fw(row.slot)) v.push(`${at} ${row.modType} slot_id is ${slotId}; §4.6 says ${row.slot} = ${fw(row.slot)}`);
      }
    }
    if (p !== end) v.push(`${at} the command body is ${end - H.size} B but its ${count} command(s) consume ${p - H.size} — §4.4 refuses a body not exactly consumed`);
  }
  for (const r of spec.rows) {
    if (!emitted.has(r.code)) v.push(`${r.modType}: no compiled fixture emitted it — the compiler has no encoder for a §4.6 modality, or this check's fixtures are short`);
  }

  // E. The limits the hub restates from the shared constants.
  try {
    const limitDefs = parseDefines(read(root, LIMITS));
    const groups = (JSON.parse(read(root, CONSTANTS)) as { groups: { constants: { name: string; value: unknown }[] }[] }).groups;
    const shared = new Map<string, unknown>();
    for (const g of groups) for (const k of g.constants ?? []) shared.set(k.name, k.value);
    const configDefs = parseDefines(read(root, CONFIG));
    const sharedDefs = parseDefines(read(root, SHARED));
    for (const [macro, name, factor, file] of SHARED_LIMITS) {
      const fwVal = (file === CONFIG ? configDefs : file === SHARED ? sharedDefs : limitDefs).get(macro);
      const json = shared.get(name);
      if (fwVal === undefined) { v.push(`${file ?? LIMITS}: ${macro} did not parse`); continue; }
      if (typeof json !== "number") { v.push(`${CONSTANTS}: ${name} is not a number`); continue; }
      if (fwVal !== Math.round(json * factor)) {
        v.push(`${file ?? LIMITS}: ${macro} is ${fwVal}, but ${CONSTANTS} ${name} is ${json} (x ${factor} = ${Math.round(json * factor)}): the hub would refuse at a different limit from the one the validator holds (REQ-FWHUB-78)`);
      }
    }
  } catch (e) {
    v.push(`cannot read the hub limits or the shared constants: ${(e as Error).message}`);
  }

  // F. The meaning of the visual mode byte.
  v.push(...(await auditVisualModes(root, doc, types, config, compilerSrc, defs, tamper)));

  return { violations: v, scanned: spec.rows.length };
}

// ── Self-test ────────────────────────────────────────────────────────────────
// NP-CONV-001 §8: falsified before it is trusted. Each fixture copies the real
// tree and perturbs exactly one thing at one corner; the check must fail on
// each, and must pass on the unperturbed copy.
if (process.argv.includes("--self-test")) {
  const box = mkdtempSync(join(tmpdir(), "np-wirefmt-"));
  const FILES = [DOC, CONFIG, TYPES, WIRE, COMPILER, LIMITS, SHARED, CONSTANTS, NPPS_REF];
  let n = 0;
  const build = (edit?: { file: string; from: string | RegExp; to: string }): string => {
    const root = join(box, `t${n++}`);
    for (const f of FILES) {
      mkdirSync(dirname(join(root, f)), { recursive: true });
      copyFileSync(join(ROOT, f), join(root, f));
    }
    if (edit) {
      const p = join(root, edit.file);
      const before = readFileSync(p, "utf8");
      const after = before.replace(edit.from, edit.to);
      if (after === before) throw new Error(`self-test fixture did not apply: ${edit.from} in ${edit.file}`);
      writeFileSync(p, after);
    }
    return root;
  };

  const failures: string[] = [];
  const expect = async (label: string, root: string, needle: string | null, tamper?: Tamper) => {
    const { violations } = await audit(root, tamper);
    if (needle === null) {
      if (violations.length) failures.push(`${label} — expected clean, got: ${violations[0]}`);
    } else if (!violations.some((x) => x.includes(needle))) {
      failures.push(`${label} — no violation matching ${JSON.stringify(needle)}; got ${violations.length ? JSON.stringify(violations[0]) : "nothing"}`);
    }
  };

  const cases: [string, Parameters<typeof build>[0], string | null][] = [
    // Vacuity first: an agreeing tree must pass, or every failure proves nothing.
    ["the real tree, copied, passes", undefined, null],
    // DOC corner.
    ["doc: §4.1 version changed", { file: DOC, from: "`NP_HUB_PROTO_VERSION` = 3", to: "`NP_HUB_PROTO_VERSION` = 4" }, "version (§4.1)"],
    ["doc: §4.6 byte count changed", { file: DOC, from: "| `np_mod_tdcs_params_t` | 8 |", to: "| `np_mod_tdcs_params_t` | 6 |" }, "§4.6 says 6 bytes"],
    ["doc: §4.6 row dropped", { file: DOC, from: /\n\| `0x10` \| `NP_MOD_VIBROTACTILE`[^\n]*/, to: "" }, "NP_MOD_VIBROTACTILE (16) has no"],
    ["doc: §4.6 slot changed", { file: DOC, from: "`NP_HUB_SLOT_TMS` (12)", to: "`NP_HUB_SLOT_PBM_1170NM` (13)" }, "slot_id is 12"],
    ["doc: §4.6 table unparseable", { file: DOC, from: "| Code | `mod_type` |", to: "| Kode | `mod_type` |" }, "did not parse"],
    // FIRMWARE corner.
    ["firmware: magic changed", { file: CONFIG, from: "0x4E504850UL", to: "0x4E504851UL" }, "magic"],
    ["firmware: a params struct grew", { file: TYPES, from: "    uint16_t electrode_area_mcm2;\n} np_mod_tdcs_params_t;", to: "    uint16_t electrode_area_mcm2;\n    uint8_t  spare;\n} np_mod_tdcs_params_t;" }, "np_mod_tdcs_params_t is 9"],
    ["firmware: a mod type renumbered", { file: TYPES, from: "NP_MOD_TMS          = 0x0C", to: "NP_MOD_TMS          = 0x1C" }, "NP_MOD_TMS"],
    ["firmware: header fields reordered", { file: TYPES, from: /(uint8_t\s+flags;[^\n]*\n)(\s+uint8_t\s+cmd_count;[^\n]*\n)/, to: "$2$1" }, "cmd_count reads"],
    ["firmware: a params struct unpacked", { file: TYPES, from: /typedef struct __attribute__\(\(packed\)\) \{(\s+uint8_t  gain_reg)/, to: "typedef struct {$1" }, "is not packed"],
    // LIMITS: a hub limit and the shared constant it restates.
    ["limits: the hub's BES floor moved", { file: LIMITS, from: "#define NP_BES_FREQ_MHZ_MIN   500U", to: "#define NP_BES_FREQ_MHZ_MIN   250U" }, "NP_BES_FREQ_MHZ_MIN is 250"],
    ["limits: the shared BES ceiling moved", { file: CONSTANTS, from: /("name": "BES_TACS_MAX_HZ",\s*"value": )40\.0/, to: "$1" + "45.0" }, "NP_BES_FREQ_MHZ_MAX is 40000"],
    ["limits: the shared audio ceiling moved", { file: CONSTANTS, from: /("name": "AUDIO_MAX_DB_SPL",\s*"value": )85\.0/, to: "$1" + "90.0" }, "NP_AUDIO_MAX_LEVEL_HALF_DB is 170"],
    ["limits: the shared audio tone bound moved", { file: CONSTANTS, from: /("name": "AUDIO_MAX_TONE_HZ",\s*"value": )1000\.0/, to: "$1" + "1200.0" }, "NP_AUDIO_MAX_TONE_HZ is 1000"],
    ["limits: the shared tDCS ramp moved", { file: CONSTANTS, from: /("name": "TDCS_RAMP_SECONDS",\s*"value": )30/, to: "$1" + "45" }, "NP_TDCS_MIN_RAMP_S is 30"],
    ["limits: the hub's tDCS ceiling moved", { file: LIMITS, from: "#define STIM_MAX_AMP_TDCS_UA  2000U", to: "#define STIM_MAX_AMP_TDCS_UA  2500U" }, "STIM_MAX_AMP_TDCS_UA is 2500"],
    // COMPILER corner, the Rust source, read statically.
    ["compiler: version constant stale", { file: COMPILER, from: "const VERSION: u16 = 3;", to: "const VERSION: u16 = 4;" }, "VERSION = 4"],
    ["compiler: a slot constant wrong", { file: COMPILER, from: "const SLOT_TMS: u32 = 12;", to: "const SLOT_TMS: u32 = 13;" }, "SLOT_TMS = 13"],
    ["compiler: target kinds swapped", { file: COMPILER, from: "const TARGET_SOCKET_MASK: u8 = 0x01;", to: "const TARGET_SOCKET_MASK: u8 = 0x02;" }, "TARGET_SOCKET_MASK = 2"],
    // F. VISUAL MODES, every corner.
    ["visual doc: a row's NPPS mode changed", { file: DOC, from: "| 1 | `NP_VISUAL_MODE_EMDR` | `emdr` |", to: "| 1 | `NP_VISUAL_MODE_EMDR` | `binocular` |" }, "names `binocular` twice"],
    ["visual doc: an NPPS mode moved to another value", { file: DOC, from: "| 1 | `NP_VISUAL_MODE_EMDR` | `emdr` |", to: "| 1 | `NP_VISUAL_MODE_EMDR` | — |" }, "NPPS mode `emdr`"],
    ["visual doc: combined said not to drive at freq_hz", { file: DOC, from: "| 3 | `NP_VISUAL_MODE_COMBINED` | — | — | yes |", to: "| 3 | `NP_VISUAL_MODE_COMBINED` | — | — | no |" }, "NP_VISUAL_PPX_ZONE tests modes 0, 3"],
    ["visual doc: a row dropped", { file: DOC, from: /\n\| 3 \| `NP_VISUAL_MODE_COMBINED`[^\n]*/, to: "" }, "NP_VISUAL_MODE_COMBINED (3) has no row"],
    ["visual doc: mode_f said to be mode 0", { file: DOC, from: "| `retinal_pbm`, `mode_f` | 0 for `retinal_pbm`, 1 for `mode_f` |", to: "| `retinal_pbm` | 0 |" }, "NPPS mode `mode_f`"],
    ["visual doc: table unparseable", { file: DOC, from: "| `mode` | `np_visual_mode_t` |", to: "| `mod` | `np_visual_mode_t` |" }, "visual mode table did not parse"],
    ["visual firmware: a mode renumbered", { file: TYPES, from: "NP_VISUAL_MODE_COMBINED    = 3,", to: "NP_VISUAL_MODE_COMBINED    = 4," }, "NP_VISUAL_MODE_COMBINED is mode 3, firmware np_visual_mode_t says 4"],
    ["visual firmware: the maximum moved", { file: TYPES, from: "#define NP_VISUAL_MODE_MAX  3U", to: "#define NP_VISUAL_MODE_MAX  4U" }, "NP_VISUAL_MODE_MAX is 4"],
    ["visual firmware: the zone forgets combined", { file: CONFIG, from: " || ((mode) == NP_VISUAL_MODE_COMBINED)", to: "" }, "NP_VISUAL_PPX_ZONE tests modes 0;"],
    ["visual firmware: Mode F cleared on one side", { file: CONFIG, from: "#define NP_MODE_F_REGULATORY_CLEARED  0", to: "#define NP_MODE_F_REGULATORY_CLEARED  1" }, "MODE_F_REGULATORY_CLEARED is false"],
    ["visual NPPS: a mode with no row", { file: NPPS_REF, from: "| `mode` | `mode` | string | `binocular` `emdr` `retinal_pbm` `mode_f` |", to: "| `mode` | `mode` | string | `binocular` `emdr` `retinal_pbm` `mode_f` `mode_g` |" }, "NPPS mode `mode_g`"],
    ["visual compiler: a mode constant wrong", { file: COMPILER, from: "const VISUAL_MODE_EMDR: u8 = 1;", to: "const VISUAL_MODE_EMDR: u8 = 3;" }, "VISUAL_MODE_EMDR = 3"],
    ["visual compiler: Mode F cleared in the core only", { file: COMPILER, from: "const MODE_F_REGULATORY_CLEARED: bool = false;", to: "const MODE_F_REGULATORY_CLEARED: bool = true;" }, "MODE_F_REGULATORY_CLEARED is true"],
  ];
  for (const [label, edit, needle] of cases) await expect(label, build(edit), needle);

  // COMPILER corner, the bytes it writes. Rust cannot be rebuilt per fixture, so the real core's
  // output is tampered the way a miscompiling core would write it, and the decode must catch it.
  const cmdHeaderAt = (blob: Uint8Array, modType: number): number => {
    const dv = new DataView(blob.buffer, blob.byteOffset, blob.byteLength);
    let p = 107;   // the header: 68 bytes, then the 39-byte rules stamp
    for (let i = 0; i < blob[7]!; i++) {
      if (blob[p] === modType && dv.getUint16(p + 10, true) > 0) return p;
      p += 14 + blob[p + 13]! + dv.getUint16(p + 10, true);
    }
    throw new Error(`self-test fixture did not apply: no command of mod_type ${modType}`);
  };
  const visualAt = (b: Uint8Array): number => { const p = cmdHeaderAt(b, 0x09); return p + 14 + b[p + 13]!; };
  const tampered: [string, Tamper, string][] = [
    // F. The bug this corner was added for: a mode written as 3, combined photic + EMDR.
    ["visual compiler: retinal_pbm written as combined",
      (l, b) => { if (l === "visual mode retinal_pbm") b[visualAt(b)] = 3; return b; },
      "visual mode retinal_pbm: the compiler writes mode 3"],
    ["visual compiler: the Mode F flag set on emdr",
      (l, b) => { if (l === "visual mode emdr") b[visualAt(b) + 7] = 1; return b; },
      "visual mode emdr: the compiler writes mode_f_enable 1"],
    ["compiler: tDCS block one byte long",
      (l, b) => { if (l === "tdcs") new DataView(b.buffer).setUint16(cmdHeaderAt(b, 0x06) + 10, 9, true); return b; },
      "tdcs: NP_MOD_TDCS params_len is 9"],
    ["compiler: header field at the wrong offset",
      (_l, b) => { b[4] = 0; b[5] = 1; return b; },
      "header version reads"],
    ["compiler: hardware version stamped at the wrong offset",
      (_l, b) => { b[64] = 0; b[65] = 1; return b; },
      "hardware_version reads"],
    ["compiler: a reserved header byte not zero",
      (_l, b) => { b[67] = 9; return b; },
      "reserved header byte 67"],
    ["compiler: an unknown rules stamp origin",
      (_l, b) => { b[68] = 3; return b; },
      "rules stamp origin is 3"],
    ["compiler: a stamp that states nothing but is not zero",
      (_l, b) => { b[68] = 0; b[70] = 1; return b; },
      "states nothing"],
  ];
  for (const [label, tamper, needle] of tampered) await expect(label, build(), needle, tamper);

  if (failures.length) {
    console.error("check-hub-wire-format self-test FAILED:");
    for (const f of failures) console.error(`  - ${f}`);
    process.exit(1);
  }
  console.log(`check-hub-wire-format self-test PASS (${cases.length + tampered.length} fixtures)`);
  process.exit(0);
}

const { violations, scanned } = await audit(ROOT);
console.log(
  `scanned: ${scanned} §4.6 modality row(s), §4.1/§4.3/§4.5 constants, np_hub_config.h, np_hub_types.h, ` +
    `and ${FIXTURES.length} compiled protocols decoded at firmware offsets`,
);
if (violations.length) {
  console.error("\nNP-FW-HUB-001 §4, the firmware and the Rust NPPS core disagree:");
  for (const x of violations) console.error(`  - ${x}`);
  console.error("\n§4 and np_protocol.c are one artifact; where the compiler differs, it is wrong (REQ-FWHUB-08).");
  process.exit(1);
}
console.log("PASS — §4, the firmware wire structs and the compiler's output agree.");
