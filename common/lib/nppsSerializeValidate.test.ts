/**
 * The TypeScript wrappers over the core's serializer and validator (OI-NPPS-CORE-01), against the web
 * implementations they replaced: app/NeurOneShared/TestData/npps-serialize-golden.json and
 * npps-validate-golden.json. The Rust tests hold the core to the same files; this holds the marshalling
 * (WebAssembly, JSON, `t()` resolution) to them.
 */
import { describe, expect, it } from 'vitest';
import { readFileSync } from 'node:fs';
import { nppsSerialize, nppsValidate } from './nppsCore';
import { NppsRefusal } from './nppsCore';
import { coreEntry, serializeNPPSLimits, serializeZone } from './nppsSerializer';
import { validateEntry } from './protocolValidator';
import { parseNPPSLimits } from './nppsParser';
import type { NPProtocolEntry } from '../types/protocol';
import type { NPLimitsSet } from '../types/limits';
import { NPHardwareProfiles } from './hardwareProfiles.generated';

const data = (name: string) =>
  JSON.parse(readFileSync(new URL(`../../app/NeurOneShared/TestData/${name}`, import.meta.url), 'utf8'));

/** A parse-shaped entry as the app's model: ids added, `{type, params}` folded under `modalityParams`. */
const toModel = (e: any): NPProtocolEntry =>
  e.kind === 'single'
    ? { kind: 'single', protocol: { ...e.protocol, modalities: e.protocol.modalities.map((m: any, i: number) => ({
        id: `m${i}`, modalityParams: { type: m.type, params: m.params }, interval: m.interval, enabled: m.enabled })) } }
    : { kind: 'composite', composite: { ...e.composite, layers: e.composite.layers.map((l: any) => ({ id: 'l', ...l })) } };

describe('serializer wrapper', () => {
  // @verifies REQ-NPPS-12
  it('writes every block of the shipped library as the web serializer did', () => {
    const g = data('npps-serialize-golden.json');
    let n = 0;
    for (const items of Object.values<any[]>(g.files)) {
      for (const { item, text } of items) {
        n++;
        // The frozen web output stated `hardware_version: N` on every protocol and composite; only a zone does now (SWR-HV-05).
        // It also stated `electrode_area_cm2: N` in every tdcs block; the pad area is the hardware profile's now and is never written.
        expect(nppsSerialize([item])).toBe(text.replace(/^ {4}hardware_version: \d+\n/gm, '').replace(/^ {8}electrode_area_cm2: [\d.]+\n/gm, ''));
      }
    }
    expect(n).toBeGreaterThan(100);
  });

  // @verifies REQ-NPPS-16
  it('refuses a zone it cannot write, with the message the web gave', () => {
    expect(() => serializeZone({ name: 'Z', sockets: [0, 4, 4, 999] } as any)).toThrow(NppsRefusal);
    expect(() => serializeZone({ name: 'Z', sockets: [0, 4, 4, 999] } as any)).toThrow(
      'cannot serialize zone "Z": 0, 999 are not sockets on this helmet — ids are whole numbers 1–80',
    );
  });

  // @verifies REQ-NPPS-11
  it('writes a limits set the parser reads back (the web writer wrote keys the parser dropped)', () => {
    const limits = {
      id: 'l', name: 'Clinic', description: '', createdAt: '', modifiedAt: '', level: 'global',
      pbmTranscranial: { maxIrradianceMWcm2: 300, maxFrequencyHz: 40 },
      tms: { maxIntensityPercentMT: 80, allowedTargets: ['dlpfc'] },
    } as NPLimitsSet;
    const back = parseNPPSLimits(serializeNPPSLimits(limits))!;
    expect(back.pbmTranscranial).toEqual(limits.pbmTranscranial);
    expect(back.tms).toEqual(limits.tms);
  });
});

/**
 * The checks the core adds to the web validator's (the iOS and Android ones the web lacked); the golden is the
 * web's output, so they are set aside. common/npps-core/tests/validate_union.rs holds each of them.
 */
const ADDED = new Set([
  // Invisible Retinal Light Therapy is a hardware error until RISK-03 Q-13 clears it (REQ-NPPS-35 (c); common/npps-core/tests/photic_zone.rs).
  'VALIDATE_MSG_VISUAL_STIMULATION_IRLT',
  // A tdcs pair is checked against the helmet's tES sites since OI-NPPS-CLAMP-01 (d) (REQ-NPPS-65, -66, -68); the web
  // validator never read the labels. common/npps-core/tests/tdcs_sites.rs holds them.
  'VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SITE',
  'VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SAME_SITE',
  'VALIDATE_MSG_TDCS_ELECTRODEPAIRS_DRIVEN',
  'VALIDATE_MSG_TDCS_ELECTRODEPAIRS_NONE',
  'VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SHAPE',
  'VALIDATE_MSG_TDCS_ELECTRODEPAIRS_LIST',
  // The auricular VNS frequency check is a floor only now (OI-VNSCLIP-08); the old range issue is set aside below.
  'VALIDATE_MSG_VNS_HRV_FREQUENCYHZ',
  'VALIDATE_MSG_GENERAL_DURATION_3', 'VALIDATE_MSG_PBM_CW_DUTY', 'VALIDATE_MSG_PBM_SESSION_DOSE',
  'VALIDATE_MSG_GENERAL_SESSIONDURATION', ...[2, 3, 4, 5, 6, 7, 8].map(n => `VALIDATE_MSG_GENERAL_SESSIONDURATION_${n}`),
  'VALIDATE_MSG_GENERAL_INTENSITYPERCENTMT', 'VALIDATE_MSG_GENERAL_CARDIACINTERLOCK', 'VALIDATE_MSG_GENERAL_FREQUENCYHZ',
  'VALIDATE_MSG_GENERAL_FREQUENCYHZ_2', 'VALIDATE_MSG_GENERAL_INTENSITYMWCM2_2',
  // The zone model (docs/reference/safety-zones.md) is new to the core; common/npps-core/tests/zones.rs holds it.
  'VALIDATE_MSG_ZONE_CAUTION', 'VALIDATE_MSG_ZONE_DANGER',
  // SWR-SS-02: a session past the long-session level is a caution to acknowledge (the session-length axis).
  'VALIDATE_MSG_LONG_SESSION_CAUTION',
  // REQ-NPPS-23 (a): the authorable ranges of NP-NPPS-REF-001 section 4 the web validator did not check.
  'VALIDATE_MSG_VNS_HRV_BREATHINGRATE', 'VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS_NEGATIVE',
  // REQ-NPPS-70: an rTMS block's pulses against the time it runs, which the web validator never compared (the golden's
  // clinical-15 has none). common/npps-core/tests/tms_pulses_fit.rs holds it.
  'VALIDATE_MSG_TMS_PULSES_TIME',
  // REQ-NPPS-71: a length a composite sets that differs from one its contents set is a warning naming which holds
  // (OI-NPPS-COMP-02); the web validator never compared a layer with its protocol (the golden's composites are shorter than
  // theirs). common/npps-core/tests/composite_length.rs holds them.
  'VALIDATE_MSG_LAYER_SHORTER', 'VALIDATE_MSG_LAYER_LONGER', 'VALIDATE_MSG_LAYER_TAKES_OVER', 'VALIDATE_MSG_LAYER_TAKES_OVER_BEFORE_START',
]);

/** True when an entry has an enabled block that is not audio, anywhere in it (as tests/validate.rs `has_non_audio_block`). */
function hasNonAudioBlock(v: unknown): boolean {
  if (Array.isArray(v)) return v.some(hasNonAudioBlock);
  if (v === null || typeof v !== 'object') return false;
  const o = v as Record<string, unknown>;
  const mods = o.modalities;
  if (Array.isArray(mods) && mods.some((m: any) => m?.enabled !== false && typeof m?.type === 'string' && m.type !== 'audio_entrainment')) return true;
  return Object.values(o).some(hasNonAudioBlock);
}

/** The frozen inputs without the tdcs `electrodeAreaCm2` every one carried: the pad area is a hardware design constant now
 *  (hardware/profiles/hw-v<N>.json), and a definition that states one is refused, which is not what these cases are about. */
const withoutArea = (v: any): any =>
  Array.isArray(v) ? v.map(withoutArea)
    : v && typeof v === 'object' ? Object.fromEntries(Object.entries(v).filter(([k]) => k !== 'electrodeAreaCm2').map(([k, x]) => [k, withoutArea(x)]))
    : v;
/** A tDCS finding that depends on the pad area. The golden divided by the area each case authored; the core divides by the
 *  hardware profile's, so these are set aside on both sides, as in common/npps-core/tests/validate.rs. */
const AREA_DEPENDENT = new Set(['electrodeAreaCm2', 'chargeDensityMCcm2', 'sessionChargeDensity']);
/** Messages the frozen golden holds in a wording since corrected, as in common/npps-core/tests/validate.rs: the issue is
 *  still compared field by field, its message read in the current wording. The tDCS ramp error called the 30 s minimum
 *  "hardware-enforced", but the safety MCU does not enforce it (OI-SIMFW-27 Q6 B, not built; NP-DT-001 DI-SAFE-07). */
const REWORDED = new Map<string, string>([
  ['tDCS ramp 5s is below the hardware-enforced minimum of 30s.', 'tDCS ramp 5s is below the 30s minimum.'],
]);

describe('validator wrapper', () => {
  // @verifies REQ-NPPS-12
  it('reports what the web validator reported, in English, over the whole corpus', () => {
    const g = data('npps-validate-golden.json');
    expect(g.cases.length).toBeGreaterThan(500);
    for (const c of g.cases) {
      // `limits` names a set in the file's `limits`; `allProtocols` is null, a list, or "library".
      const limits = g.limits[c.limits];
      const entry = toModel(withoutArea(c.entry));
      const all = withoutArea(c.allProtocols === 'library' ? g.library : c.allProtocols)?.map(toModel);
      const r = validateEntry(entry, limits, all);
      // The same call, unresolved, says which issues are the added checks (same order).
      const raw = nppsValidate({
        entry: coreEntry(entry), limits, allProtocols: all ? all.map(coreEntry) : null,
      }).issues;
      const kept = r.issues.filter((_, i) => {
        const m = raw[i]!.message;
        return !ADDED.has(typeof m === 'string' ? m : m.key) && !isZoneMessage(m);
      });
      const got = kept.map(({ id, ...rest }) => rest).filter(i => !AREA_DEPENDENT.has(i.parameterKey));
      // undefined `modality` is absent in the golden.
      // The frozen golden still holds the 2 mA auricular VNS hardware ceiling, replaced by the 40 mA one on the principal's
      // instruction (OI-VNSCLIP-09, issues #554 and #559); it is set aside here as in common/npps-core/tests/validate.rs.
      // The web's "Session is very long (> 2 hours)" advisory is also set aside where the core gives the session-length caution
      // of SWR-SS-02 instead (a session with a block that is not audio); an audio-only session keeps it.
      const covered = hasNonAudioBlock(c.entry);
      const want = c.expected.filter((i: { modality?: string; parameterKey?: string; limitSource?: string; message: string }) =>
        !AREA_DEPENDENT.has(i.parameterKey ?? '')
        && !(covered && i.message === 'Session is very long (> 2 hours). Verify this is intentional.')
        && !(i.modality === 'vns_hrv' && i.parameterKey === 'intensityMilliamps' && i.limitSource === 'hardware'
          && i.message.startsWith('VNS intensity'))
        // ...and "PBM frequency cannot be negative.", which the PBM range check now states with its range (REQ-NPPS-23).
        && i.message !== 'PBM frequency cannot be negative.'
        // ...and the auricular VNS "outside hardware range 1–25 Hz" error: the ceiling is removed (OI-VNSCLIP-08, 2026-10-29).
        && !(i.modality === 'vns_hrv' && i.parameterKey === 'frequencyHz' && i.limitSource === 'hardware'
          && i.message.startsWith('VNS frequency') && i.message.includes('outside hardware range'))
        // ...and the photoparoxysmal zone: a hardware error for photic modes at 1–65 Hz now (REQ-NPPS-14 (g),
        // OI-NPPS-PHOTIC-01), a warning for every mode at 3–30 Hz in the frozen golden. Set aside on both sides, as in
        // validate.rs; common/npps-core/tests/photic_zone.rs holds the zone.
        && !i.message.includes('is in the photoparoxysmal high-risk zone'))
        .map((i: { message: string }) => (REWORDED.has(i.message) ? { ...i, message: REWORDED.get(i.message) } : i));
      expect(JSON.parse(JSON.stringify(got)), c.name).toEqual(want);
    }
  });

  // @verifies REQ-NPPS-12
  it('resolves a nested message: a layer prefix wraps the issue it prefixes', () => {
    const r = validateEntry(
      { kind: 'composite', composite: { id: 'c', name: 'C', description: '', author: 'a', version: '1', tags: [],
        conflictResolution: 'merge', layers: [{ id: 'l', protocolName: 'Bad', startOffsetSeconds: 0, intensityScale: 1 }] } as any },
      { id: 'n', name: 'n', description: '', createdAt: '', modifiedAt: '', level: 'global' },
      [toModel({ kind: 'single', protocol: { id: 'b', name: 'Bad', description: '', author: 'a', version: '1', tags: [],
        timingMode: { type: 'duration', seconds: 600 },
        modalities: [{ type: 'bes_tacs', enabled: true, interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 },
          params: { frequencyHz: 10, intensityMilliamps: 2, waveform: 'square' } }] } })],
    );
    expect(r.errors[0]!.message.startsWith('[Bad] ')).toBe(true);
  });
});

describe('validate wrapper: the helmet hardware version', () => {
  const tdcs = { kind: 'single', protocol: { name: 'T', timingMode: { type: 'duration', seconds: 600 },
    modalities: [{ type: 'tdcs', enabled: true, interval: { intervalOnSeconds: 0 },
      params: { intensityMilliamps: 1, electrodePairs: [['F3', 'F4']], rampSeconds: 30 } }] } };

  // @verifies REQ-NPPS-05
  it('carries the version to the core: one with no profile is one error naming it, one outside 1 to 15 is refused', () => {
    const missing = Array.from({ length: 15 }, (_, i) => i + 1).find(v => !(v in NPHardwareProfiles));
    expect(nppsValidate({ entry: tdcs, limits: {}, hardwareVersion: 1 }).isValid).toBe(true);
    if (missing !== undefined) {
      const r = nppsValidate({ entry: tdcs, limits: {}, hardwareVersion: missing });
      expect(r.isValid).toBe(false);
      expect(r.zone).toBe('danger');
      expect(r.issues.map(i => i.parameterKey)).toEqual(['hardwareVersion']);
      expect(r.issues[0]!.message).toEqual({ key: 'VALIDATE_MSG_NO_HARDWARE_PROFILE', args: [String(missing)] });
    }
    expect(() => nppsValidate({ entry: tdcs, limits: {}, hardwareVersion: 16 })).toThrow(/1 to 15/);
  });
});

/** A zone message, inside a layer's prefix message too (REQ-NPPS-14 (g); common/npps-core/tests/validate.rs). */
function isZoneMessage(m: unknown): boolean {
  if (!m || typeof m !== 'object') return false;
  const { key, args } = m as { key?: string; args?: unknown[] };
  // The EMDR alternation's zone issue is new since 2026-12-07 (REQ-NPPS-14 (h), OI-FWHUB-41); the frozen golden has none.
  const zone = key === 'VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_2' || key === 'VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_3'
    || key === 'VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE';
  return zone || (Array.isArray(args) && args.some(isZoneMessage));
}
