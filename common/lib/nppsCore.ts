/**
 * The shared NPPS core (common/npps-core, OI-NPPS-CORE-01) as the web app and the simulator see it: one parser,
 * namespace builder and hub-descriptor compiler written once in Rust, built as WebAssembly by scripts/build-npps-wasm.sh from the C ABI of
 * common/npps-ffi (common/npps-ffi/include/neurone_npps.h). This file marshals and nothing else. What an
 * input means is decided in the core, so it means the same here as on every other runtime, and a refusal
 * carries the message the core gives.
 *
 * Loading. A browser cannot compile a module this size synchronously on the main thread, so the page
 * awaits `initNppsCore()` once before the first compile. Node can, so there the first call loads the
 * module itself and tests and scripts need no setup.
 */

import { NppsStatus } from './constants.generated';

/** The core refused the input. `message` is the refusal the core wrote. */
export class NppsRefusal extends Error {
  constructor(message: string) {
    super(message);
    this.name = 'NppsRefusal';
  }
}

export interface CoreExports {
  memory: WebAssembly.Memory;
  npps_alloc(len: number): number;
  npps_free(ptr: number, len: number): void;
  npps_parse_json(src: number, srcLen: number, out: number, outLen: number): number;
  npps_compile_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_namespace_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_serialize_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_validate_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_resolve_limits_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_content_hash_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_library_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_migration_json(req: number, reqLen: number, out: number, outLen: number): number;
  npps_migration_secret_json(req: number, reqLen: number, secrets: number, secretsLen: number, out: number, outLen: number, secretOut: number, secretOutLen: number): number;
}

// common/generated/ is a git-ignored build output directory (CLAUDE.md §20). In the simulator's bundle
// (simulator/js/vendor/npps-runtime.js) this resolves to simulator/js/generated/, where the build script
// also writes the module.
const WASM_URL = new URL('../generated/neurone_npps.wasm', import.meta.url);

let instance: CoreExports | null = null;

function instantiate(module: WebAssembly.Module): CoreExports {
  // The core imports nothing: it has no clock, no randomness and no I/O.
  return new WebAssembly.Instance(module, {}).exports as unknown as CoreExports;
}

let loading: Promise<void> | null = null;

/**
 * Load the core. Await this once at startup in a browser; Node loads it on first use without it. Callers
 * that arrive while it is loading share the one load; a load that fails is not remembered, so the next call
 * tries again.
 */
export function initNppsCore(): Promise<void> {
  if (instance) return Promise.resolve();
  loading ??= (async () => {
    const nodeFs = nodeFileSystem();
    const module = nodeFs
      ? new WebAssembly.Module(nodeFs.readFileSync(nodeFilePath()))
      : await WebAssembly.compileStreaming(fetch(WASM_URL));
    instance ??= instantiate(module);
  })().finally(() => { loading = null; });
  return loading;
}

function nodeFileSystem(): { readFileSync(path: string): Uint8Array<ArrayBuffer> } | null {
  const proc = (globalThis as { process?: { versions?: { node?: string }; getBuiltinModule?: (id: string) => unknown } }).process;
  if (!proc?.versions?.node || typeof proc.getBuiltinModule !== 'function') return null;
  return proc.getBuiltinModule('node:fs') as { readFileSync(path: string): Uint8Array<ArrayBuffer> };
}

function nodeFilePath(): string {
  const proc = (globalThis as { process: { getBuiltinModule(id: string): unknown } }).process;
  return (proc.getBuiltinModule('node:url') as { fileURLToPath(u: URL): string }).fileURLToPath(WASM_URL);
}

/**
 * For tests only: put `wrap(core)` in the core's place, so a test can see what a call does to the module's memory (the
 * exports of a WebAssembly instance cannot be patched). Returns a function that puts the real core back.
 */
export function wrapNppsCoreForTest(wrap: (real: CoreExports) => CoreExports): () => void {
  const real = core();
  instance = wrap(real);
  return () => { instance = real; };
}

function core(): CoreExports {
  if (instance) return instance;
  const nodeFs = nodeFileSystem();
  if (!nodeFs) throw new Error('the NPPS core is not loaded: await initNppsCore() before compiling');
  try {
    instance = instantiate(new WebAssembly.Module(nodeFs.readFileSync(nodeFilePath())));
  } catch (e) {
    throw new Error(`the NPPS core could not be loaded (run scripts/build-npps-wasm.sh): ${(e as Error).message}`);
  }
  return instance;
}


function call(
  entry:
    | 'npps_parse_json' | 'npps_compile_json' | 'npps_namespace_json' | 'npps_serialize_json' | 'npps_validate_json'
    | 'npps_resolve_limits_json' | 'npps_content_hash_json' | 'npps_library_json' | 'npps_migration_json',
  input: string,
): Uint8Array {
  const wasm = core();
  const bytes = new TextEncoder().encode(input);
  // Never empty, so the pointer handed over is never null (an empty source is a valid input).
  const inPtr = wasm.npps_alloc(bytes.length + 1);
  const cells = wasm.npps_alloc(8);   // out pointer, out length
  try {
    new Uint8Array(wasm.memory.buffer, inPtr, bytes.length).set(bytes);
    let code: number;
    try {
      code = wasm[entry](inPtr, bytes.length, cells, cells + 4);
    } catch (e) {
      // A panic is a trap here (the module is built with panic=abort), and what it left behind
      // cannot be trusted: drop the instance so the next call starts clean.
      instance = null;
      throw new Error(`the NPPS core failed: ${(e as Error).message}`);
    }
    const view = new DataView(wasm.memory.buffer);
    const outPtr = view.getUint32(cells, true);
    const outLen = view.getUint32(cells + 4, true);
    const out = outPtr === 0 ? new Uint8Array(0) : new Uint8Array(wasm.memory.buffer, outPtr, outLen).slice();
    if (outPtr !== 0) wasm.npps_free(outPtr, outLen);
    switch (code) {
      case NppsStatus.OK: return out;
      case NppsStatus.REFUSED:
      case NppsStatus.INTERNAL_ERROR:
        throw new NppsRefusal(out.length > 0 ? new TextDecoder().decode(out) : 'the NPPS core refused the input');
      default:
        throw new NppsRefusal('the NPPS core was given an argument it cannot read');
    }
  } finally {
    // SWR-MG-28 (b): the request can hold a passphrase, a key or UHDR items, and WebAssembly linear memory is never given
    // back, so the copy made here is wiped here, before it is released, and not left to the callee. The memory may have
    // grown during the call, which detaches every earlier view: take a new one. `bytes`, the encoder's copy on the JS heap,
    // is wiped too; the string it was made from is the caller's and cannot be (OI-PRIV-12 stage 2).
    new Uint8Array(wasm.memory.buffer, inPtr, bytes.length + 1).fill(0);
    bytes.fill(0);
    // After a trap the instance was dropped above and is not called again; its memory goes with it.
    if (instance === wasm) {
      wasm.npps_free(inPtr, bytes.length + 1);
      wasm.npps_free(cells, 8);
    }
  }
}

/** Compile a request (see neurone_npps_core::api::compile_json) into the NP-FW-HUB-001 §4 descriptor. */
export function nppsCompile(request: object): Uint8Array {
  return call('npps_compile_json', JSON.stringify(request));
}

/**
 * Parse NPPS text into everything the file declares: `{entries, zones, conditions, wavelengthRules, limits}`
 * (neurone_npps_core::api::parse_json). Throws NppsRefusal carrying `Line N: …`.
 */
export function nppsParse(source: string): NppsParsed {
  return JSON.parse(new TextDecoder().decode(call('npps_parse_json', source)));
}

/** Fold parse results into one namespace and check its references (neurone_npps_core::api::namespace_json). */
export function nppsNamespace(files: readonly object[]): NppsNamespace {
  return JSON.parse(new TextDecoder().decode(call('npps_namespace_json', JSON.stringify({ files }))));
}

/**
 * Write models as `.npps` text (neurone_npps_core::api::serialize_json). Each item is one of the shapes
 * `nppsParse` returns: `{kind:'single',protocol}`, `{kind:'composite',composite}`, `{kind:'zone',zone}`,
 * `{kind:'condition',condition}`, `{kind:'wavelengthRules',wavelengthRules}` or `{kind:'limits',limits}`.
 * Items are separated by a blank line. Throws NppsRefusal for a model that cannot be written.
 */
export function nppsSerialize(items: readonly object[]): string {
  return new TextDecoder().decode(call('npps_serialize_json', JSON.stringify({ items })));
}

/**
 * As nppsSerialize, in the share form: the form of a file given to someone else (NP-SW-001 SWR-WO-07). The core strips the
 * used flag, the helmet serial and the individual id, and mints a new protocol id and family id from `random`, 32 bytes
 * from a secure source (crypto.getRandomValues by default). The rule is the core's; no caller decides what is stripped.
 */
export function nppsSerializeShare(items: readonly object[], random: Uint8Array = crypto.getRandomValues(new Uint8Array(32))): string {
  const randomHex = Array.from(random, (b) => b.toString(16).padStart(2, '0')).join('');
  return new TextDecoder().decode(call('npps_serialize_json', JSON.stringify({ items, share: { randomHex } })));
}

/** A localizable text from the validator: a plain string, or a locale key with positional arguments. */
export type NppsMessage = string | { key: string; args?: NppsMessage[] };

export interface NppsIssue {
  severity: 'error' | 'warning';
  modality?: string;
  parameterKey: string;
  parameterName: NppsMessage;
  actualValueDescription: NppsMessage;
  limitValueDescription: NppsMessage;
  limitSource: 'hardware' | 'global' | 'helmet' | 'individual';
  message: NppsMessage;
}

/** One axis of the zone model (docs/reference/safety-zones.md); `ackId` is set only for an axis in its caution band. */
export interface NppsZoneAxis {
  id: string; nameKey: string; unit: string; value: number; caution: number; danger: number | null;
  zone: 'safe' | 'caution' | 'danger'; ackId: string | null;
}
export interface NppsZoneBlock { index: number; modality: string; zone: 'safe' | 'caution' | 'danger'; axes: NppsZoneAxis[] }

export interface NppsValidation {
  issues: NppsIssue[]; isValid: boolean; hasWarnings: boolean;
  /** The protocol's worst zone, and the blocks behind it (empty for a composite). */
  zone: 'safe' | 'caution' | 'danger'; zones: NppsZoneBlock[];
}

/**
 * Validate an entry against the resolved limits (neurone_npps_core::api::validate_json). The core returns
 * locale keys and arguments, never text: resolve them with `t()`.
 */
export function nppsValidate(request: {
  entry: object;
  limits: object;
  allProtocols?: readonly object[] | null;
  /** Where each configured limit came from (`nppsResolveLimits(...).sources`); a limit with no entry takes the set's level. */
  limitSources?: object | null;
  /** The pulse shapes the protocol may name (the shipped ones and the person's): a shape it names that none of them defines is an error (`REQ-NPPS-36` (e)). */
  pulseShapes?: readonly object[] | null;
  /**
   * The hardware version of the helmet the entry is checked for (1 to 15, SWR-HV-08; 1 when absent, SWR-HV-07): its hardware
   * profile gives the pad areas the charge checks divide by (`REQ-NPPS-05`). A version this build has no profile for is one
   * error issue (`VALIDATE_MSG_NO_HARDWARE_PROFILE`), the entry invalid; one outside 1 to 15 throws.
   */
  hardwareVersion?: number;
}): NppsValidation {
  return JSON.parse(new TextDecoder().decode(call('npps_validate_json', JSON.stringify(request))));
}

/** The effective limits of three tiers and the tier each value came from (neurone_npps_core::api::resolve_limits_json). */
export interface NppsResolvedLimits {
  /** `{level: 'global', <modality blocks>}`; the caller adds the id, name and timestamps. */
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  limits: Record<string, any>;
  /** `{<modalityProperty>: {<limitField>: 'individual' | 'helmet' | 'global'}}`: the validator's `limitSources`. */
  sources: Record<string, Record<string, 'individual' | 'helmet' | 'global'>>;
}

/** Resolve global, helmet and individual limits, most specific first, field by field. */
export function nppsResolveLimits(tiers: { global?: object | null; helmet?: object | null; individual?: object | null }): NppsResolvedLimits {
  const request = { global: tiers.global ?? null, helmet: tiers.helmet ?? null, individual: tiers.individual ?? null };
  return JSON.parse(new TextDecoder().decode(call('npps_resolve_limits_json', JSON.stringify(request))));
}

/**
 * A protocol's identity (neurone_npps_core::api::content_hash_json, SWR-HV-01): 64 lowercase hex digits. The request is
 * `{def, hardwareVersion, zonesByVersion, clinicianSockets}` (or `zones` for one layout), the same zone and socket
 * inputs as a compile; the serial, rules, Autonomous flag and cautions are not inputs.
 */
export function nppsContentHash(request: object): string {
  return new TextDecoder().decode(call('npps_content_hash_json', JSON.stringify(request)));
}

/**
 * The protocol library's rules, decided once in the core for every app (neurone_npps_core::library, SWR-PL, SWR-UP,
 * SWR-WO, SWR-FM, SWR-HV-04): `{op: …, …}` in, the answer out. A request the core cannot read throws NppsRefusal; a
 * rule that says no is an ordinary answer (`allowed: false`).
 */
// eslint-disable-next-line @typescript-eslint/no-explicit-any
export function nppsLibrary(request: { op: string; [field: string]: unknown }): any {
  return JSON.parse(new TextDecoder().decode(call('npps_library_json', JSON.stringify(request))));
}

/** What the core's parse returns. Models are built from it by common/lib/nppsParser.ts. */
export interface NppsParsed {
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  entries: Array<{ kind: 'single'; protocol: any } | { kind: 'composite'; composite: any }>;
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  zones: any[]; conditions: any[]; wavelengthRules: any[]; limits: any[]; pulseShapes: any[];
}

export interface NppsNamespace {
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  entries: any[]; zones: any[]; conditions: any[]; pulseShapes: any[]; errors: string[]; referenceErrors: string[];
}

/**
 * The device-replacement migration and UHDR backup rules, decided once in the core for every app
 * (neurone_npps_core::migration, SWR-MG): `{op: …, …}` in, the answer out. The core is given item names and ids, except by
 * sealBundle and openBundle, which are handed a key and the items for one call and keep nothing. A request it cannot read throws NppsRefusal; a rule that says no is an ordinary answer.
 */
// eslint-disable-next-line @typescript-eslint/no-explicit-any
export function nppsMigration(request: { op: string; [field: string]: unknown }): any {
  return JSON.parse(new TextDecoder().decode(call('npps_migration_json', JSON.stringify(request))));
}

/** What `nppsMigrationSecret` answers: the JSON, and the secrets it names as `{"$secret": n}`, as bytes the caller clears. */
// eslint-disable-next-line @typescript-eslint/no-explicit-any
export interface NppsSecretAnswer { answer: any; secrets: Uint8Array[] }

/**
 * `nppsMigration` for an operation that takes or returns a key (neurone_npps_core::secret_io, SWR-MG-32). The request
 * names a secret as `{"$secret": n}` and `secrets[n]` holds its bytes; a secret in the answer comes back the same way.
 * A key is never text here: not in the request string, not in the answer. The caller owns `secrets` and the arrays
 * returned, and overwrites them (`fill(0)`) when it is done; every copy this function makes is overwritten before it
 * returns. A key the core keeps is named `{"$handle": n}` and needs no bytes at all.
 */
export function nppsMigrationSecret(request: { op: string; [field: string]: unknown }, secrets: readonly Uint8Array[]): NppsSecretAnswer {
  const wasm = core();
  const req = new TextEncoder().encode(JSON.stringify(request));
  const framedLen = secrets.reduce((n, s) => n + 4 + s.length, 0);
  // Never empty, so no pointer handed over is null.
  const reqPtr = wasm.npps_alloc(req.length + 1);
  const secPtr = wasm.npps_alloc(framedLen + 1);
  const cells = wasm.npps_alloc(16);   // out pointer, out length, secret-out pointer, secret-out length
  try {
    new Uint8Array(wasm.memory.buffer, reqPtr, req.length).set(req);
    // Each secret is written straight into the module's memory: a 4-byte big-endian length, then the bytes.
    const framed = new DataView(wasm.memory.buffer, secPtr, framedLen + 1);
    let at = 0;
    for (const s of secrets) {
      framed.setUint32(at, s.length, false);
      new Uint8Array(wasm.memory.buffer, secPtr + at + 4, s.length).set(s);
      at += 4 + s.length;
    }
    let code: number;
    try {
      code = wasm.npps_migration_secret_json(reqPtr, req.length, secPtr, framedLen, cells, cells + 4, cells + 8, cells + 12);
    } catch (e) {
      instance = null;
      throw new Error(`the NPPS core failed: ${(e as Error).message}`);
    }
    const view = new DataView(wasm.memory.buffer);
    const [outPtr, outLen, besidePtr, besideLen] = [view.getUint32(cells, true), view.getUint32(cells + 4, true), view.getUint32(cells + 8, true), view.getUint32(cells + 12, true)];
    const out = outPtr === 0 ? new Uint8Array(0) : new Uint8Array(wasm.memory.buffer, outPtr, outLen).slice();
    if (outPtr !== 0) wasm.npps_free(outPtr, outLen);
    const answered: Uint8Array[] = [];
    if (besidePtr !== 0) {
      const beside = new DataView(wasm.memory.buffer, besidePtr, besideLen);
      for (let i = 0; i < besideLen;) {
        const n = beside.getUint32(i, false);
        answered.push(new Uint8Array(wasm.memory.buffer, besidePtr + i + 4, n).slice());
        i += 4 + n;
      }
      wasm.npps_free(besidePtr, besideLen);   // wipes it (SWR-MG-28 (a))
    }
    switch (code) {
      case NppsStatus.OK: return { answer: JSON.parse(new TextDecoder().decode(out)), secrets: answered };
      case NppsStatus.REFUSED:
      case NppsStatus.INTERNAL_ERROR:
        throw new NppsRefusal(out.length > 0 ? new TextDecoder().decode(out) : 'the NPPS core refused the input');
      default:
        throw new NppsRefusal('the NPPS core was given an argument it cannot read');
    }
  } finally {
    // As in `call`: every copy made here is overwritten here, on success, refusal and trap alike (SWR-MG-28 (b)).
    new Uint8Array(wasm.memory.buffer, reqPtr, req.length + 1).fill(0);
    new Uint8Array(wasm.memory.buffer, secPtr, framedLen + 1).fill(0);
    new Uint8Array(wasm.memory.buffer, cells, 16).fill(0);
    req.fill(0);
    if (instance === wasm) {
      wasm.npps_free(reqPtr, req.length + 1);
      wasm.npps_free(secPtr, framedLen + 1);
      wasm.npps_free(cells, 16);
    }
  }
}
