/*
 * NeurOne Hub Protocol Compiler — the web app's entry to the shared NPPS core.
 * Document: NP-FW-HUB-001 Rev 1 §4 (docs/np_fw_hub_001.md), the wire format of record. Where the
 *           compiler and §4 disagree, §4 and np_protocol.c are the same artifact seen twice and the
 *           compiler is wrong (REQ-FWHUB-08). scripts/check-hub-wire-format.ts (OI-FWHUB-03, §4.6)
 *           runs `compileProtocol` below and decodes its output at the firmware's struct offsets, so a
 *           constant, length or offset changed in the core without §4 and np_hub_types.h fails CI.
 *
 * There is ONE writer of the descriptor: the shared NPPS core (common/npps-core, OI-NPPS-CORE-01),
 * loaded here as WebAssembly (nppsCore.ts). This file used to be a 1,000-line TypeScript compiler, one
 * of four hand-written ports that drifted; it now hands the core the protocol, the zone namespace, the
 * clock and the session UUID, and takes the descriptor back. What a protocol compiles to, and what
 * refuses it, is decided in the core and is the same on every runtime.
 *
 * Binary layout (NP-FW-HUB-001 §4; little-endian, packed):
 *   [123] header   magic u32 | version u16 (4) | flags u8 (bit0 T2 tier, bit1 autonomous) | cmd_count u8 |
 *                  session_uuid[16] | compiled_at_unix u32 | device_serial[32] | session_duration_ms u32 |
 *                  hardware_version u8 (1..15) | reserved[3] (zero) |
 *                  rules_stamp[39] (the wavelength rules it was compiled under: origin, release major and minor, 36 B of windows) |
 *                  upload_challenge[16] (the one-time challenge read from the hub right before this compile, REQ-FWHUB-97)
 *   [N]   commands cmd_hdr(14) + target[target_len] + params[params_len]
 *   [64]  Ed25519 signature slot, zeroed: signing is the caller's
 *
 * The wire constants live in the core now; the only ones this file reads back are the two header
 * bytes below.
 */

import type { NPProtocolDefinition, NPZoneDefinition } from '../../../../common/types/protocol';
import type { NPWavelengthRules } from '../../../../common/lib/wavelengthRules';
import { nppsCompile } from '../../../../common/lib/nppsCore';

const PROTO_UUID_LEN = 16;
const PROTO_SERIAL_LEN = 32;
const HEADER_FLAGS_OFFSET = 6;
const HEADER_CMD_COUNT_OFFSET = 7;
const HEADER_UUID_OFFSET = 8;
const FLAG_T2_TIER = 1 << 0;   // NP_PROTO_FLAG_T2_TIER (app-computed, carries no authority)

// ─── Compiled protocol output ─────────────────────────────────────────────────

export interface CompiledProtocol {
  /** Full protocol blob: header + commands + 64-byte zeroed signature placeholder. */
  blob: Uint8Array;
  /** Session UUID embedded in the blob (for UHDR key association). */
  sessionUuid: Uint8Array;
  /** True if any T2 modality is present (NP_PROTO_FLAG_T2_TIER was set). */
  isT2: boolean;
  /** Total command count including interval stop commands. */
  cmdCount: number;
}

/** The protocol in the shape the core's compile, hash and library calls take: its timing and its modalities. */
export function protocolCoreDef(proto: NPProtocolDefinition): object {
  return {
    timingMode: proto.timingMode,
    modalities: proto.modalities.map(m => ({
      type: m.modalityParams.type,
      enabled: m.enabled,
      params: m.modalityParams.params,
      interval: m.interval,
    })),
  };
}

// ─── Public API ───────────────────────────────────────────────────────────────

export interface CompileOptions {
  /** 32-byte device serial (replay guard); omit for dev/test (zeros). See hubSerial.ts (OI-AND-WIRE-02). */
  deviceSerial?: Uint8Array;
  /**
   * The zone namespace — `NPNamespace.zones`, loaded from every .npps file in
   * the protocol tree. Required whenever a modality targets named zones, which
   * is every shipped PBM transcranial protocol.
   */
  zones?: ReadonlyMap<string, NPZoneDefinition>;
  /**
   * Operator-chosen sockets for `zones: 'clinician_selected'` targets — the
   * patient-specific case (perilesional cortex and similar) that by definition
   * cannot be predefined. Absent, such a protocol does not compile.
   */
  clinicianSockets?: readonly number[];
  /**
   * The wavelength rules in force (NP-NPPS-REF-001 §7a) — the same resolved set
   * the eligibility check used, so what the operator was shown as runnable is
   * what compiles. Defaults to the shipped rules.
   */
  wavelengthRules?: NPWavelengthRules;
  /**
   * The ids of the zone-model cautions the author has acknowledged (`zones[].axes[].ackId` of the validator's reply,
   * docs/reference/safety-zones.md). A protocol in the caution zone compiles only when every one of its cautions is
   * here, an id names its dose so a changed dose needs a fresh acknowledgement, and a protocol in the danger zone
   * never compiles.
   */
  acknowledgedCautions?: readonly string[];
  /**
   * The hardware version of the helmet the descriptor is compiled for (1 to 15), stamped in the signed header; the
   * helmet compares it with its own and refuses a mismatch (SWR-HV-08). The version the helmet reported at link
   * (SWR-HV-04). Absent is 1, the default until a hardware version 2 exists (SWR-HV-07).
   */
  hardwareVersion?: number;
  /**
   * The one-time upload challenge (16 bytes) read from the hub's UPLOAD_CHALLENGE characteristic on this link right before
   * this compile (NP-FW-HUB-001 §4.2, REQ-FWHUB-97, OI-PRIV-31). It is written into the signed header, and the hub refuses
   * a descriptor that does not carry the challenge it issued for this upload, so a descriptor is compiled and signed afresh
   * for each upload. Absent writes zeros, which no hub accepts (tests and golden files only). Another length is refused by
   * the core.
   */
  uploadChallenge?: Uint8Array;
  /**
   * The pulse shapes the person has made, beside the shipped ones the core already knows (`REQ-NPPS-36` (h)). An isochronic tone
   * naming a shape defined in neither is refused, and so is one whose shape was edited since the protocol pinned its hash.
   */
  pulseShapes?: readonly object[];
}

const hex = (bytes: Uint8Array): string => Array.from(bytes, b => b.toString(16).padStart(2, '0')).join('');

/**
 * Compile an NPProtocolDefinition into a binary hub protocol blob.
 *
 * In a browser, `await initNppsCore()` (nppsCore.ts) once before the first call; Node needs nothing.
 * A request the descriptor cannot express or the hardware cannot reach throws the core's refusal and
 * is never reshaped to fit.
 *
 * @param proto  Protocol definition from the app's protocol library.
 * @param opts   Device serial, zone namespace, operator socket selection.
 * @returns      CompiledProtocol with the complete blob ready for transmission.
 *               The Ed25519 signature (last 64 bytes) is zeroed — attach real
 *               signature from signing service before sending to hub.
 */
export function compileProtocol(
  proto: NPProtocolDefinition,
  opts: CompileOptions = {},
): CompiledProtocol {
  const sessionUuid = new Uint8Array(PROTO_UUID_LEN);
  crypto.getRandomValues(sessionUuid);

  // Device serial — 32 bytes: zeros if absent, and passed whole otherwise. The core zero-fills a shorter one and
  // REFUSES a longer one; it is not cut to length here, because a serial cut to 32 bytes names a different device
  // (NP-NPPS-REF-001 REQ-NPPS-33 (d)).
  const serial = opts.deviceSerial ?? new Uint8Array(PROTO_SERIAL_LEN);

  let zones: Record<string, number[]> | null = null;
  if (opts.zones) {
    zones = {};
    for (const [name, zone] of opts.zones) zones[name] = [...zone.sockets];
  }

  const blob = nppsCompile({
    def: protocolCoreDef(proto),
    zones,
    clinicianSockets: opts.clinicianSockets ? [...opts.clinicianSockets] : null,
    deviceSerialHex: hex(serial),
    nowUnix: Math.floor(Date.now() / 1000),
    sessionUuidHex: hex(sessionUuid),
    wavelengthRules: opts.wavelengthRules
      ? { name: opts.wavelengthRules.name, channels: opts.wavelengthRules.channels }
      : null,
    acknowledgedCautions: opts.acknowledgedCautions ? [...opts.acknowledgedCautions] : [],
    ...(opts.pulseShapes === undefined ? {} : { pulseShapes: [...opts.pulseShapes] }),
    ...(opts.hardwareVersion === undefined ? {} : { hardwareVersion: opts.hardwareVersion }),
    ...(opts.uploadChallenge === undefined ? {} : { uploadChallengeHex: hex(opts.uploadChallenge) }),
  });

  return {
    blob,
    sessionUuid: blob.slice(HEADER_UUID_OFFSET, HEADER_UUID_OFFSET + PROTO_UUID_LEN),
    isT2: (blob[HEADER_FLAGS_OFFSET] & FLAG_T2_TIER) !== 0,
    cmdCount: blob[HEADER_CMD_COUNT_OFFSET],
  };
}
