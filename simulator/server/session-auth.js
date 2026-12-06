'use strict';
/**
 * The simulator device API's session gate (OI-PRIV-43, REQ-SIMFW-29).
 *
 * The server says it speaks "the same wire protocol the NeurOne hub uses", so it refuses what the hub
 * refuses (CLAUDE.md §4.2):
 *   - a SESSION_START whose descriptor carries no valid signature, or that arrives while a session runs
 *     (the hub's session lease, REQ-SIMFW-17 (e));
 *   - a ZONE_CONFIG while a session runs;
 *   - a SESSION_START signed for another device (OI-PRIV-88): the descriptor carries the device serial it was
 *     signed for (`deviceSerial`, 32 bytes as 64 hex digits, inside the signed bytes), and one that names another
 *     serial, or none, is refused as WRONG_DEVICE, as the hub's device-serial replay guard refuses a protocol for
 *     another helmet (NP_HUB_ERR_WRONG_DEVICE, REQ-SIMFW-17 (e); it fails closed on a missing serial, REQ-FWHUB-90).
 *     The simulator's own serial is a TEST serial, the firmware twin's by default (0x5a in every byte, UC-137), and
 *     it is announced in CONNECTED as the hub publishes DEVICE_SERIAL to the app at link. There is no nonce or
 *     expiry, because the hub checks none: a descriptor for this serial still replays while no session holds the
 *     lease, on the simulator as on the hub (OI-PRIV-31 (NP-PRIV-ANALYSIS-004) owns that).
 *
 * What is signed. The bytes are framed the way the hub's transport frames an upload (REQ-SIMFW-17 (a)):
 * a 4-byte little-endian length, then the blob. The blob is a domain tag, a 0x00 byte, then the descriptor
 * without its `signature` member as canonical JSON (RFC 8785, JCS: object members sorted by UTF-16 code
 * unit, no whitespace, numbers and strings written as ECMAScript JSON.stringify writes them). Two clients
 * that build the same descriptor in a different key order sign the same bytes. The descriptor here names a
 * protocol by slug; it is not the compiled protocol blob the hub verifies, which only the firmware-twin
 * path carries (REQ-SIMFW-17, NP-SIM-FW-001 §26).
 *
 * Who checks the signature. Ed25519 is the shared NPPS core's (`ed25519Verify`, common/npps-core
 * primitives.rs), reached as WebAssembly (CLAUDE.md §22): nothing here signs or verifies in JavaScript.
 * Without the module (scripts/build-npps-wasm.sh) every SESSION_START is refused: the gate fails closed.
 *
 * The key is a TEST key (simulator/server/keys/README.md, REQ-SIMFW-08); a signature it checks says
 * nothing about a production protocol.
 *
 * The link is plain ws:// and carries this in the clear: the CLAUDE.md §23 gap `OI-SIMFW-71`, not solved here.
 */

const fs = require('fs');
const path = require('path');

const DOMAIN = 'NP-SIM-SESSION-START/1';
const DEFAULT_WASM = path.join(__dirname, '..', 'js', 'generated', 'neurone_npps.wasm');
const DEFAULT_PUBLIC_KEY = path.join(__dirname, 'keys', 'test-public.pem');
const KEY_NOTE = 'checked against the simulator TEST key (simulator/server/keys/), never a production key';
// The TEST device serial: the firmware twin's (np_sim_proto.c NP_SIM_TEST_SERIAL_BYTE, UC-137), so one descriptor
// binds to both paths. NP_SIM_DEVICE_SERIAL overrides it, as the twin's `proto_serial` command does.
const DEFAULT_TEST_SERIAL = '5a'.repeat(32);
const SERIAL_HEX = /^[0-9a-fA-F]{64}$/;

// DER prefixes of an Ed25519 key in SPKI (public) and PKCS#8 (private) form, RFC 8410 §4, §7: the key's 32
// bytes follow them. Reading them is parsing, not cryptography.
const SPKI_ED25519 = Buffer.from('302a300506032b6570032100', 'hex');
const PKCS8_ED25519 = Buffer.from('302e020100300506032b657004220420', 'hex');

class GateError extends Error {}

/** RFC 8785 canonical JSON of a JSON value. Refuses what JSON cannot carry exactly. */
function canonicalJson(v) {
  if (v === null || typeof v === 'boolean') return JSON.stringify(v);
  if (typeof v === 'number') {
    if (!Number.isFinite(v)) throw new GateError('a descriptor number must be finite');
    return JSON.stringify(v);
  }
  if (typeof v === 'string') return JSON.stringify(v);
  if (Array.isArray(v)) return `[${v.map(canonicalJson).join(',')}]`;
  if (typeof v === 'object' && Object.getPrototypeOf(v) === Object.prototype) {
    const keys = Object.keys(v).sort();
    return `{${keys.map((k) => `${JSON.stringify(k)}:${canonicalJson(v[k])}`).join(',')}}`;
  }
  throw new GateError(`a descriptor cannot hold a ${typeof v}`);
}

/** The bytes a SESSION_START descriptor's signature covers: u32le(length) || DOMAIN || 0x00 || JCS(descriptor − signature). */
function signedBytes(descriptor) {
  if (descriptor === null || typeof descriptor !== 'object' || Array.isArray(descriptor)) {
    throw new GateError('a SESSION_START needs a descriptor object');
  }
  const { signature: _omit, ...payload } = descriptor;
  const blob = Buffer.concat([Buffer.from(DOMAIN, 'utf8'), Buffer.from([0]), Buffer.from(canonicalJson(payload), 'utf8')]);
  const frame = Buffer.alloc(4);
  frame.writeUInt32LE(blob.length, 0);
  return Buffer.concat([frame, blob]);
}

function rawKey(pem, prefix, what) {
  const der = Buffer.from(pem.replace(/-----[^-]+-----/g, '').replace(/\s+/g, ''), 'base64');
  if (der.length !== prefix.length + 32 || !der.subarray(0, prefix.length).equals(prefix)) {
    throw new GateError(`not an Ed25519 ${what} key`);
  }
  return der.subarray(prefix.length);
}

/**
 * The shared core's npps_migration_secret_json, from the WebAssembly module (the C ABI of common/npps-ffi). A key goes beside
 * the request as bytes (`secrets`: each named `{"$secret": n}` in the request) and is overwritten in the module's memory when the
 * call returns; the core refuses one given as hex text (SWR-MG-32 (h)).
 */
function loadCore(wasmPath) {
  const wasm = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(wasmPath)), {}).exports;
  return function migration(request, secrets = []) {
    const bytes = Buffer.from(JSON.stringify(request), 'utf8');
    const framedLen = secrets.reduce((n, secret) => n + 4 + secret.length, 0);
    const inPtr = wasm.npps_alloc(bytes.length + 1);
    const secPtr = wasm.npps_alloc(framedLen + 1);
    const cells = wasm.npps_alloc(16);   // out pointer, out length, secret-out pointer, secret-out length
    try {
      new Uint8Array(wasm.memory.buffer, inPtr, bytes.length).set(bytes);
      let at = 0;
      for (const secret of secrets) {
        new DataView(wasm.memory.buffer).setUint32(secPtr + at, secret.length, false);
        new Uint8Array(wasm.memory.buffer, secPtr + at + 4, secret.length).set(secret);
        at += 4 + secret.length;
      }
      const code = wasm.npps_migration_secret_json(inPtr, bytes.length, secPtr, framedLen, cells, cells + 4, cells + 8, cells + 12);
      const view = new DataView(wasm.memory.buffer);
      const outPtr = view.getUint32(cells, true);
      const outLen = view.getUint32(cells + 4, true);
      const besidePtr = view.getUint32(cells + 8, true);
      const besideLen = view.getUint32(cells + 12, true);
      const out = outPtr === 0 ? '' : Buffer.from(new Uint8Array(wasm.memory.buffer, outPtr, outLen)).toString('utf8');
      if (outPtr !== 0) wasm.npps_free(outPtr, outLen);
      if (besidePtr !== 0) wasm.npps_free(besidePtr, besideLen);   // wiped by the core; this caller asks for no secret back
      if (code !== 0) throw new GateError(`the NPPS core refused: ${out}`);
      return JSON.parse(out);
    } finally {
      new Uint8Array(wasm.memory.buffer, secPtr, framedLen).fill(0);
      wasm.npps_free(secPtr, framedLen + 1);
      wasm.npps_free(inPtr, bytes.length + 1);
      wasm.npps_free(cells, 16);
    }
  };
}

const STRICT_BASE64 = /^[A-Za-z0-9+/]{86}==$/;   // 64 bytes, padded

/**
 * The signature check. `core` may be injected (tests); otherwise the WebAssembly module is loaded, and if it
 * cannot be, `available` is false and every descriptor is refused.
 */
/** The serial this simulator answers to: NP_SIM_DEVICE_SERIAL (64 hex digits) if set, else the TEST serial. */
function testDeviceSerial(env = process.env) {
  const set = env.NP_SIM_DEVICE_SERIAL;
  if (set === undefined || set === '') return DEFAULT_TEST_SERIAL;
  if (!SERIAL_HEX.test(set)) throw new GateError('NP_SIM_DEVICE_SERIAL must be 32 bytes as 64 hex digits');
  return set.toLowerCase();
}

function createVerifier({ wasmPath = DEFAULT_WASM, publicKeyPem, core, deviceSerial = testDeviceSerial() } = {}) {
  if (!SERIAL_HEX.test(deviceSerial)) throw new GateError('the device serial must be 32 bytes as 64 hex digits');
  const serial = deviceSerial.toLowerCase();
  const publicKey = rawKey(publicKeyPem ?? fs.readFileSync(DEFAULT_PUBLIC_KEY, 'utf8'), SPKI_ED25519, 'public').toString('hex');
  let migration = core ?? null;
  let loadError = null;
  if (!migration) {
    try { migration = loadCore(wasmPath); } catch (e) { loadError = e.message; }
  }
  return {
    available: migration !== null,
    loadError,
    deviceSerial: serial,
    verify(descriptor) {
      if (!migration) {
        return { ok: false, code: 'VERIFIER_UNAVAILABLE',
          message: 'The NPPS core is not built, so no signature can be checked: run scripts/build-npps-wasm.sh' };
      }
      let message;
      try { message = signedBytes(descriptor); } catch (e) {
        if (!(e instanceof GateError)) throw e;
        return { ok: false, code: 'INVALID_DESCRIPTOR', message: e.message };
      }
      if (descriptor.deviceSerial !== undefined
          && (typeof descriptor.deviceSerial !== 'string' || !SERIAL_HEX.test(descriptor.deviceSerial))) {
        return { ok: false, code: 'INVALID_DESCRIPTOR', message: 'deviceSerial must be 32 bytes as 64 hex digits' };
      }
      if (typeof descriptor.signature !== 'string' || descriptor.signature === '') {
        return { ok: false, code: 'UNSIGNED', message: `A SESSION_START must carry a signature; the hub refuses an unsigned protocol (${KEY_NOTE})` };
      }
      if (!STRICT_BASE64.test(descriptor.signature)) {
        return { ok: false, code: 'INVALID_SIGNATURE', message: 'The signature must be 64 bytes, base64 with padding' };
      }
      const answer = migration({ op: 'ed25519Verify', publicKey, message: message.toString('hex'),
        signature: Buffer.from(descriptor.signature, 'base64').toString('hex') });
      if (answer.ok !== true) {
        return { ok: false, code: 'INVALID_SIGNATURE', message: `Ed25519 signature failed (${KEY_NOTE})` };
      }
      // The device-serial replay guard, after the signature, as the hub's np_protocol_verify_and_parse orders them.
      if (typeof descriptor.deviceSerial !== 'string') {
        return { ok: false, code: 'WRONG_DEVICE',
          message: 'The descriptor names no device serial; sign it for this simulator\'s serial (CONNECTED.deviceSerial), as the hub refuses a protocol not bound to it' };
      }
      if (descriptor.deviceSerial.toLowerCase() !== serial) {
        return { ok: false, code: 'WRONG_DEVICE',
          message: 'The descriptor was signed for another device serial; the hub refuses a protocol for another helmet' };
      }
      return { ok: true };
    },
  };
}

/**
 * SIMULATOR TEST AID: signs a descriptor with the TEST private key, through the shared core. It exists for
 * the tests and the examples in simulator/HOWTO.md §17.4, and a signature it makes is a TEST signature.
 */
function signDescriptorForTest(descriptor, privateKeyPem, { wasmPath = DEFAULT_WASM, core } = {}) {
  const migration = core ?? loadCore(wasmPath);
  // The seed goes to the core as bytes beside the request, never as hex text in it (SWR-MG-32), and is overwritten after.
  const seed = Buffer.from(rawKey(privateKeyPem, PKCS8_ED25519, 'private'));
  let signature;
  try {
    ({ signature } = migration({ op: 'ed25519Sign', seed: { $secret: 0 }, message: signedBytes(descriptor).toString('hex') }, [seed]));
  } finally {
    seed.fill(0);
  }
  const { signature: _old, ...payload } = descriptor;
  return { ...payload, signature: Buffer.from(signature, 'hex').toString('base64') };
}

/**
 * Whether a session runs, as the server can know it: one it relayed and has not seen stopped or completed,
 * or one a display reports in its TELEMETRY (the page can start a session from its own controls). A paused
 * session still runs. With no display connected, nothing runs.
 */
class SessionGate {
  constructor(verifier) {
    this.verifier = verifier;
    this.started = false;           // relayed by this server, not yet stopped or completed
    this.displayRunning = false;    // the last TELEMETRY from a display said running or paused
  }

  get running() { return this.started || this.displayRunning; }

  admitStart(descriptor) {
    if (this.running) {
      return { ok: false, code: 'SESSION_ACTIVE', message: 'A session is running; the hub refuses a second protocol while one holds the session (stop it first)' };
    }
    const verdict = this.verifier.verify(descriptor);
    if (verdict.ok) this.started = true;
    return verdict;
  }

  admitZoneConfig() {
    return this.running
      ? { ok: false, code: 'SESSION_ACTIVE', message: 'Zones cannot change while a session runs (stop it first)' }
      : { ok: true };
  }

  noteStop() { this.started = false; this.displayRunning = false; }
  noteComplete() { this.noteStop(); }
  // A display's TELEMETRY states the session's phase (REQ-SIMFW-31): running or paused holds the session, stopped frees it.
  noteTelemetry(t) { if (typeof t?.phase === 'string') this.displayRunning = t.phase === 'running' || t.phase === 'paused'; }
  noteDisplays(count) { if (count === 0) this.noteStop(); }
}

module.exports = { DOMAIN, DEFAULT_TEST_SERIAL, GateError, canonicalJson, signedBytes, createVerifier, testDeviceSerial,
  signDescriptorForTest, SessionGate, loadCore };
