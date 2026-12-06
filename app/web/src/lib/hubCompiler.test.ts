// Hub protocol compiler — NP Hub Protocol v2 socket-addressed targets.
//
// The compiler is the boundary where the app's named, 1-based socket zones
// become the firmware's 0-based socket bitmap (np_module_map.h). These tests
// read the real zone definitions off disk rather than using fixtures, so a
// change to protocols/predefined/00-zones.npps that the compiler cannot express
// fails here rather than on a helmet.

import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import { parseNPPSFile } from '../../../../common/lib/nppsParser';
import { compileProtocol } from './hubCompiler';
import { DEFAULT_WAVELENGTH_RULES } from '../../../../common/lib/wavelengthRules';
import { NP_SOCKETS } from '../../../../common/lib/socketMap.generated';
import { NPHardwareLimits } from '../../../../common/lib/constants.generated';
import { NPHardwareProfiles } from '../../../../common/lib/hardwareProfiles.generated';
import { defaultParams, MODALITY_META } from '../../../../common/types/protocol';
import type {
  NPProtocolDefinition,
  NPZoneDefinition,
  PBMTranscranialParams,
} from '../../../../common/types/protocol';

// ─── Real zone namespace ───────────────────────────────────────────────────────

const ZONES_FILE = path.resolve(__dirname, '../../../../protocols/predefined/00-zones.npps');
const zones: ReadonlyMap<string, NPZoneDefinition> = new Map(
  parseNPPSFile(fs.readFileSync(ZONES_FILE, 'utf8')).zones.map(z => [z.name, z]),
);

// ─── Wire layout constants (mirror np_hub_config.h / np_hub_types.h) ───────────

const HEADER_LEN = 123;   // 68 bytes through the hardware version, the 39-byte wavelength-rules stamp, then the 16-byte upload challenge
const CMD_HDR_LEN = 14;
const SIG_LEN = 64;
const SOCKET_MASK_BYTES = 16;

const TARGET_SLOT = 0x00;
const TARGET_SOCKET_MASK = 0x01;
const SLOT_NONE = 0xff;

const NP_MOD_PBM_BASE = 0x01;
const NP_MOD_EEG = 0x04;

// ─── Blob reader ───────────────────────────────────────────────────────────────
//
// Walks the compiled blob the way np_protocol.c does, rather than trusting
// offsets the compiler also computed.

interface ParsedCmd {
  modType: number;
  slotId: number;
  startMs: number;
  durationMs: number;
  targetKind: number;
  socketMask: Uint8Array;   // empty unless targetKind is SOCKET_MASK
  params: Uint8Array;
}

function readBlob(blob: Uint8Array): { version: number; cmds: ParsedCmd[] } {
  const dv = new DataView(blob.buffer, blob.byteOffset, blob.byteLength);
  const version = dv.getUint16(4, true);
  const cmdCount = dv.getUint8(7);

  const cmds: ParsedCmd[] = [];
  let off = HEADER_LEN;
  for (let i = 0; i < cmdCount; i++) {
    const modType = dv.getUint8(off + 0);
    const slotId = dv.getUint8(off + 1);
    const startMs = dv.getUint32(off + 2, true);
    const durationMs = dv.getUint32(off + 6, true);
    const paramsLen = dv.getUint16(off + 10, true);
    const targetKind = dv.getUint8(off + 12);
    const targetLen = dv.getUint8(off + 13);
    off += CMD_HDR_LEN;

    const target = blob.slice(off, off + targetLen);
    off += targetLen;
    const params = blob.slice(off, off + paramsLen);
    off += paramsLen;

    cmds.push({
      modType, slotId, startMs, durationMs, targetKind,
      socketMask: targetKind === TARGET_SOCKET_MASK ? target : new Uint8Array(0),
      params,
    });
  }

  // Everything after the last command must be exactly the signature — proves the
  // per-command lengths add up.
  expect(blob.length - off).toBe(SIG_LEN);
  return { version, cmds };
}

/** The 1-based NPPS socket ids a bitmap selects. */
function socketsInMask(mask: Uint8Array): number[] {
  const out: number[] = [];
  for (let bit = 0; bit < mask.length * 8; bit++) {
    if ((mask[bit >> 3] >> (bit & 7)) & 1) out.push(bit + 1);
  }
  return out;
}

// ─── Protocol builders ─────────────────────────────────────────────────────────

function pbmProtocol(params: Partial<PBMTranscranialParams>): NPProtocolDefinition {
  return {
    id: 'test-pbm',
    name: 'Test PBM',
    description: '',
    author: 'test',
    version: '1',
    tags: [],
    createdAt: '2026-01-01',
    modifiedAt: '2026-01-01',
    isPredefined: false,
    timingMode: { type: 'duration', seconds: 600 },
    modalities: [{
      id: 'm1',
      enabled: true,
      interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 },
      modalityParams: {
        type: 'pbm_transcranial',
        params: {
          zones: 'named',
          wavelength: '808nm',
          irradianceMWcm2: 322,
          frequencyHz: 40,
          dutyCyclePercent: 25,
          ...params,
        } as PBMTranscranialParams,
      },
    }],
  } as NPProtocolDefinition;
}

function eegProtocol(): NPProtocolDefinition {
  const p = pbmProtocol({ zoneRefs: ['All'] });
  p.modalities = [{
    id: 'm1',
    enabled: true,
    interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 },
    modalityParams: {
      type: 'eeg_neurofeedback',
      params: { channels: 'all', band: 'alpha', closedLoopEnabled: true },
    },
  }] as NPProtocolDefinition['modalities'];
  return p;
}

// ─── Tests ─────────────────────────────────────────────────────────────────────

describe('hub protocol v4 wire format', () => {
  // @verifies REQ-FWHUB-10
  it('emits protocol version 4', () => {
    // v4 added the one-time upload challenge, v3 the wavelength-rules stamp, v2 the hardware version (NP-FW-HUB-001 §4.5). Must match NP_HUB_PROTO_VERSION in
    // firmware/hub_control/include/np_hub_config.h, which np_protocol_tests.c
    // pins from the other side — the hub rejects anything else as
    // NP_HUB_ERR_BAD_VERSION before it reads a single command.
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['Frontal Left'] }), { zones });
    expect(readBlob(blob).version).toBe(4);
  });

  // @verifies REQ-FWHUB-97#f
  it('writes the one-time upload challenge it is given as the header\'s last 16 bytes, zeros without one, and refuses another length', () => {
    const p = pbmProtocol({ zoneRefs: ['Frontal Left'] });
    const challenge = Uint8Array.from({ length: 16 }, (_, i) => 0xc3 + i);
    const withIt = compileProtocol(p, { zones, uploadChallenge: challenge }).blob;
    expect([...withIt.slice(107, 123)]).toEqual([...challenge]);
    expect([...compileProtocol(p, { zones }).blob.slice(107, 123)]).toEqual(new Array(16).fill(0));
    expect(() => compileProtocol(p, { zones, uploadChallenge: new Uint8Array(15) })).toThrow(/16 bytes/);
  });

  // @verifies SWR-HV-08
  it('stamps the hardware version after the session length, and states 1 when none is given', () => {
    const p = pbmProtocol({ zoneRefs: ['Frontal Left'] });
    const dflt = compileProtocol(p, { zones }).blob;
    expect([...dflt.slice(64, 68)]).toEqual([1, 0, 0, 0]);
    // The stamp names the hardware profile the descriptor was built from (hardware/profiles/hw-v<N>.json), so a
    // version with no profile is refused rather than stamped onto another layout's figures.
    for (let v = 2; v <= 15; v++) {
      if (NPHardwareProfiles[v]) {
        const b = compileProtocol(p, { zones, hardwareVersion: v }).blob;
        expect([...b.slice(64, 68)]).toEqual([v, 0, 0, 0]);
        // Nothing else in the header moves with it (uuid and clock are random and the time moves, so compare the rest).
        expect([...b.slice(68)]).toEqual([...dflt.slice(68)]);
      } else {
        expect(() => compileProtocol(p, { zones, hardwareVersion: v })).toThrow(new RegExp(`no hardware profile for hardware version ${v}`));
      }
    }
  });

  // @verifies SWR-HV-03#a
  it('states the wavelength rules it was compiled under in the header: the shipped release by default, an owner set otherwise', () => {
    const p = pbmProtocol({ zoneRefs: ['Frontal Left'] });
    const stampOf = (b: Uint8Array) => b.slice(68, 68 + 39);
    const dflt = stampOf(compileProtocol(p, { zones }).blob);
    expect([dflt[0], dflt[1], dflt[2]]).toEqual([1, 1, 0]);                                // origin 1 (a release), release 1.0
    expect(dflt.slice(3).some(x => x !== 0)).toBe(true);                                   // the windows are carried
    const lab = { ...DEFAULT_WAVELENGTH_RULES, level: 'user' as const, version: undefined,
      channels: DEFAULT_WAVELENGTH_RULES.channels.map(c => c.element === 'led_808' ? { ...c, maxNm: 860 } : c) };
    const owner = stampOf(compileProtocol(p, { zones, wavelengthRules: lab }).blob);
    expect([owner[0], owner[1], owner[2]]).toEqual([2, 1, 0]);                             // origin 2 (an owner set), over 1.0
    expect([...owner.slice(3)]).not.toEqual([...dflt.slice(3)]);
  });

  // @verifies SWR-HV-08
  it('refuses a hardware version a helmet cannot have', () => {
    const p = pbmProtocol({ zoneRefs: ['Frontal Left'] });
    for (const v of [0, 16, -1, 1.5]) {
      expect(() => compileProtocol(p, { zones, hardwareVersion: v })).toThrow(/hardware version/);
    }
  });

  // @verifies REQ-FWHUB-08
  it('emits a 14-byte command header with a target block', () => {
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['Frontal Left'] }), { zones });
    // 1 continuous command: header + cmdhdr + 16-byte mask + 7 params (32-bit millihertz frequency) + sig.
    expect(blob.length).toBe(HEADER_LEN + CMD_HDR_LEN + SOCKET_MASK_BYTES + 7 + SIG_LEN);
  });
});

describe('socket-addressed cranial targets', () => {
  // @verifies REQ-FWHUB-08
  it('compiles a named zone to that zone\'s exact sockets', () => {
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['Frontal Left'] }), { zones });
    const [cmd] = readBlob(blob).cmds;

    expect(cmd.targetKind).toBe(TARGET_SOCKET_MASK);
    expect(cmd.socketMask.length).toBe(SOCKET_MASK_BYTES);
    expect(socketsInMask(cmd.socketMask)).toEqual(zones.get('Frontal Left')!.sockets);
  });

  // @verifies REQ-FWHUB-08
  it('carries no slot id on a socket-addressed command', () => {
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['Frontal Left'] }), { zones });
    expect(readBlob(blob).cmds[0].slotId).toBe(SLOT_NONE);
  });

  // @verifies REQ-FWHUB-08
  it('converts 1-based NPPS ids to 0-based firmware bits', () => {
    // NPPS socket id N sets bit N-1. Derived from the zone's own sockets so the
    // conversion — not a lattice coincidence — is what's under test.
    const fl = zones.get('Frontal Left')!.sockets;
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['Frontal Left'] }), { zones });
    const mask = readBlob(blob).cmds[0].socketMask;

    const bitSet = (n: number) => (mask[(n - 1) >> 3] >> ((n - 1) & 7)) & 1;
    for (const id of fl) expect(bitSet(id)).toBe(1);               // every zone socket → its bit
    const notInZone = NP_SOCKETS.map(s => s.id).find(id => !fl.includes(id))!;
    expect(bitSet(notInZone)).toBe(0);                             // a non-member stays clear
  });

  // @verifies REQ-FWHUB-08
  it('reaches the highest wired socket', () => {
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['All'] }), { zones });
    const selected = socketsInMask(readBlob(blob).cmds[0].socketMask);
    // Derived from the shipped lattice, not a literal, so a lattice re-cut moves
    // it automatically (the socket count has grown 78 -> 80 already).
    const highest = Math.max(...NP_SOCKETS.map(s => s.id));
    expect(selected).toHaveLength(NP_SOCKETS.length);
    expect(selected[selected.length - 1]).toBe(highest);
  });

  // @verifies REQ-FWHUB-08
  it('sizes the mask to the firmware socket domain, not the shell socket count', () => {
    // 16 bytes = 128 bits = NP_HEXMAP_MAX_SOCKETS, though far fewer are wired.
    const { blob } = compileProtocol(pbmProtocol({ zoneRefs: ['All'] }), { zones });
    expect(readBlob(blob).cmds[0].socketMask.length).toBe(16);
    expect(NP_SOCKETS.length).toBeLessThan(16 * 8);
  });

  // @verifies REQ-FWHUB-32
  it('unions multiple zoneRefs', () => {
    const { blob } = compileProtocol(
      pbmProtocol({ zoneRefs: ['Temporal Left', 'Temporal Right'] }), { zones });
    const expected = [...new Set([
      ...zones.get('Temporal Left')!.sockets,
      ...zones.get('Temporal Right')!.sockets,
    ])].sort((a, b) => a - b);
    expect(socketsInMask(readBlob(blob).cmds[0].socketMask)).toEqual(expected);
  });

  // The reason the wire carries a bitmap rather than a socket list: midline
  // sockets belong to both hemisphere zones, so a union names them twice, and a
  // list would drive those modules twice — double J/cm² on a real PBM protocol.
  // @verifies REQ-FWHUB-32
  it('delivers overlapping zones once per socket', () => {
    const fl = zones.get('Frontal Left')!.sockets;
    const fr = zones.get('Frontal Right')!.sockets;
    const overlap = fl.filter(s => fr.includes(s));
    // The frontal midline sockets — derived from the two zones, not a literal
    // (they are 2, 13, 29 on the current lattice). The test's point is that a
    // real overlap exists and is collapsed, whatever the lattice numbers it.
    expect(overlap.length).toBeGreaterThan(0);

    const { blob } = compileProtocol(
      pbmProtocol({ zoneRefs: ['Frontal Left', 'Frontal Right'] }), { zones });
    const selected = socketsInMask(readBlob(blob).cmds[0].socketMask);
    const distinct = [...new Set([...fl, ...fr])].sort((a, b) => a - b);

    expect(fl.length + fr.length).toBe(distinct.length + overlap.length); // list double-counts
    expect(selected).toHaveLength(distinct.length);                        // bitmap does not
    expect(selected).toEqual(distinct);
  });

  // @verifies REQ-FWHUB-08
  it('gives an interval protocol\'s stop commands the same target as the on', () => {
    const proto = pbmProtocol({ zoneRefs: ['Frontal Left'] });
    proto.modalities[0].interval =
      { intervalOnSeconds: 60, intervalOffSeconds: 60, repeatCount: 2 };

    const { cmds } = readBlob(compileProtocol(proto, { zones }).blob);
    expect(cmds.length).toBeGreaterThan(1);
    const first = cmds[0].socketMask;
    for (const c of cmds) {
      expect(c.targetKind).toBe(TARGET_SOCKET_MASK);
      expect(Array.from(c.socketMask)).toEqual(Array.from(first));
    }
  });
});

describe('clinician-selected targets', () => {
  // @verifies REQ-FWHUB-31
  it('refuses to compile without an operator socket selection', () => {
    expect(() => compileProtocol(pbmProtocol({ zones: 'clinician_selected' }), { zones }))
      .toThrow(/operator must choose the sockets/);
  });

  // @verifies REQ-FWHUB-31
  it('compiles the operator\'s sockets when given', () => {
    const { blob } = compileProtocol(
      pbmProtocol({ zones: 'clinician_selected' }),
      { zones, clinicianSockets: [30, 31, 32] });
    expect(socketsInMask(readBlob(blob).cmds[0].socketMask)).toEqual([30, 31, 32]);
  });
});

describe('retired five-slot selectors', () => {
  // The five-slot selectors are gone from the type, so `zones` has exactly two
  // members and the compiler's resolver has no branch that could accept one.
  // These assert the removal from the outside: a hand-built object carrying an
  // old selector is not silently treated as coverage.
  // @verifies REQ-NPPS-08
  it.each(['all', 'front', 'rear', 'custom'])('does not compile zones: %s', (selector) => {
    expect(() => compileProtocol(
      pbmProtocol({ zones: selector as unknown as PBMTranscranialParams['zones'] }), { zones }))
      .toThrow();
  });

  // @verifies REQ-NPPS-08
  it('does not resolve a numeric zone list', () => {
    expect(() => compileProtocol(
      pbmProtocol({ zones: [1, 2] as unknown as PBMTranscranialParams['zones'] }), { zones }))
      .toThrow();
  });
});

describe('newly-created protocols', () => {
  // defaultParams() seeds the UI's "add a modality" flow. It used to seed the
  // retired `zones: 'all'` selector, which no longer exists — so a freshly-created
  // protocol would not have compiled at all.
  // @verifies REQ-FWHUB-08
  it('compiles a protocol built from defaultParams', () => {
    const proto = pbmProtocol({});
    proto.modalities[0].modalityParams = {
      type: 'pbm_transcranial',
      params: defaultParams('pbm_transcranial'),
    };
    const { blob } = compileProtocol(proto, { zones });
    const selected = socketsInMask(readBlob(blob).cmds[0].socketMask);
    expect(selected).toHaveLength(NP_SOCKETS.length);
  });
});

describe('zone resolution failures', () => {
  // @verifies REQ-NPPS-08#c
  it('refuses a named target with no zone namespace', () => {
    expect(() => compileProtocol(pbmProtocol({ zoneRefs: ['Frontal Left'] }), {}))
      .toThrow(/no zone namespace/);
  });

  // @verifies REQ-NPPS-08#c
  it('refuses an unknown zone name', () => {
    expect(() => compileProtocol(pbmProtocol({ zoneRefs: ['Nonexistent'] }), { zones }))
      .toThrow(/not in the zone namespace/);
  });

  // @verifies REQ-NPPS-17
  it('refuses a zone naming a socket this helmet does not have', () => {
    // One past the highest wired socket — derived, so a lattice re-cut keeps it
    // genuinely out of range (it was 78 sockets, now 80).
    const offHelmet = Math.max(...NP_SOCKETS.map(s => s.id)) + 1;
    const bad = new Map(zones);
    bad.set('Bad', { name: 'Bad', sockets: [offHelmet] });
    expect(() => compileProtocol(pbmProtocol({ zoneRefs: ['Bad'] }), { zones: bad }))
      .toThrow(new RegExp(`Socket ${offHelmet} is not a socket on this helmet`));
  });

  // @verifies REQ-NPPS-08#c
  it('refuses a zone that resolves to no sockets', () => {
    const empty = new Map(zones);
    empty.set('Empty', { name: 'Empty', sockets: [] });
    expect(() => compileProtocol(pbmProtocol({ zoneRefs: ['Empty'] }), { zones: empty }))
      .toThrow(/targets no sockets/);
  });
});

describe('slot-addressed fixed devices', () => {
  // v1 emitted slot_mask 0x01 for every non-PBM modality. Bit 0 is zone slot 0,
  // whose registry entry is the PBM driver — so an EEG command was addressed to
  // the PBM module. Every fixed device now names itself.
  // @verifies REQ-FWHUB-08
  it('addresses EEG to the ADS1299 slot, not slot 0', () => {
    const { blob } = compileProtocol(eegProtocol(), { zones });
    const [cmd] = readBlob(blob).cmds;
    expect(cmd.modType).toBe(NP_MOD_EEG);
    expect(cmd.targetKind).toBe(TARGET_SLOT);
    expect(cmd.slotId).toBe(5);               // NP_HUB_SLOT_EEG
  });

  // @verifies REQ-FWHUB-08
  it('carries no target block on a slot-addressed command', () => {
    const { blob } = compileProtocol(eegProtocol(), { zones });
    expect(readBlob(blob).cmds[0].socketMask).toHaveLength(0);
    expect(blob.length).toBe(HEADER_LEN + CMD_HDR_LEN + 5 + SIG_LEN);
  });

  // @verifies REQ-FWHUB-07
  it('never emits a retired zone slot', () => {
    const { blob } = compileProtocol(eegProtocol(), { zones });
    for (const cmd of readBlob(blob).cmds) {
      if (cmd.targetKind === TARGET_SLOT) expect(cmd.slotId).toBeGreaterThanOrEqual(5);
    }
  });
});

// Every modality's params[] must be EXACTLY its firmware struct. The drivers
// check the length, and a mismatch either rejects the command or — worse, if the
// struct later grows — reinterprets a stray byte as a real field. The sizes below
// are the packed sizeof() values from np_hub_types.h; nothing but a deliberate
// wire change should move them.
describe('parameter block sizes match the firmware structs', () => {
  const EXPECTED: Record<string, { size: number; slot: number | null; params: object }> = {
    pbm_transcranial:   { size: 7,  slot: null, params: { zones: 'named', zoneRefs: ['All'], wavelength: '808nm', irradianceMWcm2: 202, frequencyHz: 40, dutyCyclePercent: 25 } },
    pbm_intranasal:     { size: 5,  slot: 9,    params: { wavelength: '660nm', irradianceMWcm2: 60, frequencyHz: 10, dutyCyclePercent: 25 } },
    eeg_neurofeedback:  { size: 5,  slot: 5,    params: { channels: 'all', band: 'alpha', closedLoopEnabled: false } },
    bes_tacs:           { size: 7,  slot: 17,   params: { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'sinusoidal' } },
    tdcs:               { size: 8,  slot: 18,   params: { intensityMilliamps: 1.5, electrodePairs: [['F3', 'F4']], rampSeconds: 30 } },
    vns_hrv:            { size: 14, slot: 8,    params: { frequencyHz: 20, intensityMilliamps: 1, hrvProtocol: 'standalone' } },
    audio_entrainment:  { size: 20, slot: 6,    params: { carrierHz: 200, binauralBeatsHz: 10, volumeDb: 65, boneConductionPacer: false, eegAdaptive: false } },
    visual_stimulation: { size: 9,  slot: 7,    params: { mode: 'binocular', frequencyHz: 10, emdrCadenceHz: 1, enableIrlt: false } },
    qeeg_21ch:          { size: 8,  slot: 11,   params: { montage: 'standard_1020', reference: 'linked_ear', sloretaEnabled: true } },
    tms:                { size: 14, slot: 12,   params: { tmsProtocol: 'rTMS', target: 'DLPFC_L', frequencyHz: 10, intensityPercentMT: 110, pulseCount: 3000 } },
    pbm_deep_1170nm:    { size: 5,  slot: 13,   params: { intensityMWcm2: 500, frequencyHz: 40, dutyCyclePercent: 25 } },
    clinical_tacs:      { size: 10, slot: 14,   params: { frequencyHz: 10, intensityMilliamps: 2, waveform: 'sinusoidal', channelCount: 21 } },
    hd_tdcs:            { size: 6,  slot: 15,   params: { target: 'DLPFC_L', montage: 'ring_4x1', intensityMilliamps: 2 } },
    cervical_vns:       { size: 10, slot: 10,   params: { frequencyHz: 25, intensityMilliamps: 1.5 } },
    vibrotactile_40hz:  { size: 4,  slot: 16,   params: { intensityG: 0.9, syncToAudio: true, syncToVisual: false } },
  };

  // @verifies REQ-FWHUB-08
  it.each(Object.entries(EXPECTED))('%s encodes %o', (type, spec) => {
    const proto = pbmProtocol({});
    proto.modalities[0].modalityParams =
      { type, params: spec.params } as NPProtocolDefinition['modalities'][number]['modalityParams'];

    const [cmd] = readBlob(compileProtocol(proto, { zones }).blob).cmds;
    expect(cmd.params).toHaveLength(spec.size);
    if (spec.slot === null) {
      expect(cmd.targetKind).toBe(TARGET_SOCKET_MASK);
    } else {
      expect(cmd.targetKind).toBe(TARGET_SLOT);
      expect(cmd.slotId).toBe(spec.slot);
    }
  });

  // @verifies REQ-FWHUB-08
  it('covers every modality type', () => {
    // A new modality must appear above, not slip through untested.
    expect(Object.keys(EXPECTED).sort()).toEqual(Object.keys(MODALITY_META).sort());
  });
});

// OI-TACS-01. The driver has had one channel per T2 cap electrode since
// 2026-08-05 (NP_HD_DRIVER_CHANNELS = 21), but np_mod_clin_tacs_params_t stopped
// at channel_mask_hi, so this encoder clamped every protocol to 16 and the five
// highest electrodes were unreachable. channel_mask_ext carries them. These
// assertions pin the byte layout the firmware will decode.
describe('clinical tACS channel mask (OI-TACS-01)', () => {
  function tacsParams(channelCount: number) {
    const proto = pbmProtocol({});
    proto.modalities[0].modalityParams = {
      type: 'clinical_tacs',
      params: { frequencyHz: 10, intensityMilliamps: 2, waveform: 'sinusoidal', channelCount },
    } as NPProtocolDefinition['modalities'][number]['modalityParams'];
    return readBlob(compileProtocol(proto, { zones }).blob).cmds[0].params;
  }

  // @verifies REQ-FWHUB-08
  it('spans all 21 driver channels across three mask bytes', () => {
    const params = tacsParams(NPHardwareLimits.CLINICAL_TACS_MAX_CHANNELS);
    expect(params).toHaveLength(10);
    // channel_mask_lo / _hi / _ext at offsets 6, 7, 8 (the frequency is 32 bits, OI-UINT16-01).
    expect(params[6]).toBe(0xFF);
    expect(params[7]).toBe(0xFF);
    expect(params[8]).toBe(0x1F);   // channels 16–20, bits 0–4
    expect(params[9]).toBe(0);      // waveform
  });

  // @verifies REQ-FWHUB-08
  it('leaves the reserved top three bits of channel_mask_ext clear', () => {
    for (let n = 1; n <= NPHardwareLimits.CLINICAL_TACS_MAX_CHANNELS; n++) {
      expect(tacsParams(n)[8] & 0xE0).toBe(0);
    }
  });

  // @verifies REQ-FWHUB-08
  it('enables exactly the first N channels', () => {
    for (const n of [1, 8, 15, 16, 17, 21]) {
      const params = tacsParams(n);
      const mask = params[6] | (params[7] << 8) | (params[8] << 16);
      expect(mask).toBe(2 ** n - 1);
    }
  });

  // @verifies REQ-NPPS-06
  it('refuses an over-range count rather than clamping it', () => {
    // protocolValidator rejects this before compile; a caller that reaches the compiler anyway is refused,
    // not given a different channel set from the one authored (CLAUDE.md §3).
    expect(() => tacsParams(40)).toThrow(/channelCount 40 is outside 1–21/);
    expect(() => tacsParams(0)).toThrow(/channelCount 0 is outside 1–21/);
  });
});

describe('mixed-target protocols', () => {
  // @verifies REQ-FWHUB-08
  it('interleaves socket and slot targets without disturbing either', () => {
    const proto = pbmProtocol({ zoneRefs: ['Occipital Left'] });
    proto.modalities.push({
      id: 'm2',
      enabled: true,
      interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 },
      modalityParams: {
        type: 'eeg_neurofeedback',
        params: { channels: 'all', band: 'alpha', closedLoopEnabled: false },
      },
    } as NPProtocolDefinition['modalities'][number]);

    const { cmds } = readBlob(compileProtocol(proto, { zones }).blob);
    expect(cmds).toHaveLength(2);

    const pbm = cmds.find(c => c.modType === NP_MOD_PBM_BASE)!;
    const eeg = cmds.find(c => c.modType === NP_MOD_EEG)!;

    expect(socketsInMask(pbm.socketMask)).toEqual(zones.get('Occipital Left')!.sockets);
    expect(pbm.params).toHaveLength(7);
    expect(eeg.slotId).toBe(5);
    expect(eeg.params).toHaveLength(5);
  });
});

// The web entry hands the serial to the core whole. It used to cut one to 32 bytes before the core saw it, and the core
// cut it again; a serial cut to fit names a different device (NP-NPPS-REF-001 REQ-NPPS-33 (d)).
describe('device serial', () => {
  // @verifies REQ-NPPS-33#d
  it('refuses a serial longer than the 32-byte field and writes a 32-byte one whole', () => {
    const proto = pbmProtocol({ zoneRefs: ['Frontal Left'] });
    const full = new Uint8Array(32).fill(0x5a);
    expect(Array.from(compileProtocol(proto, { zones, deviceSerial: full }).blob.slice(28, 60))).toEqual(Array.from(full));
    expect(() => compileProtocol(proto, { zones, deviceSerial: new Uint8Array(33).fill(0x5a) }))
      .toThrow(/device serial is 33 bytes and the descriptor carries at most 32/);
  });
});
