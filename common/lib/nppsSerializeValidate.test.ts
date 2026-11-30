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
        expect(nppsSerialize([item])).toBe(text.replace(/^ {4}hardware_version: \d+\n/gm, ''));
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

describe('validator wrapper', () => {
  // @verifies REQ-NPPS-12
  it('reports what the web validator reported, in English, over the whole corpus', () => {
    const g = data('npps-validate-golden.json');
    expect(g.cases.length).toBeGreaterThan(500);
    for (const c of g.cases) {
      // `limits` names a set in the file's `limits`; `allProtocols` is null, a list, or "library".
      const limits = g.limits[c.limits];
      const entry = toModel(c.entry);
      const all = (c.allProtocols === 'library' ? g.library : c.allProtocols)?.map(toModel);
      const r = validateEntry(entry, limits, all);
      // The same call, unresolved, says which issues are the added checks (same order).
      const raw = nppsValidate({
        entry: coreEntry(entry), limits, allProtocols: all ? all.map(coreEntry) : null,
      }).issues;
      const kept = r.issues.filter((_, i) => {
        const m = raw[i]!.message;
        return !ADDED.has(typeof m === 'string' ? m : m.key) && !zoneOutsideGolden(m);
      });
      const got = kept.map(({ id, ...rest }) => rest);
      // undefined `modality` is absent in the golden.
      // The frozen golden still holds the 2 mA auricular VNS hardware ceiling, replaced by the 40 mA one on the principal's
      // instruction (OI-VNSCLIP-09, issues #554 and #559); it is set aside here as in common/npps-core/tests/validate.rs.
      // The web's "Session is very long (> 2 hours)" advisory is also set aside where the core gives the session-length caution
      // of SWR-SS-02 instead (a session with a block that is not audio); an audio-only session keeps it.
      const covered = hasNonAudioBlock(c.entry);
      const want = c.expected.filter((i: { modality?: string; parameterKey?: string; limitSource?: string; message: string }) =>
        !(covered && i.message === 'Session is very long (> 2 hours). Verify this is intentional.')
        && !(i.modality === 'vns_hrv' && i.parameterKey === 'intensityMilliamps' && i.limitSource === 'hardware'
          && i.message.startsWith('VNS intensity'))
        // ...and "PBM frequency cannot be negative.", which the PBM range check now states with its range (REQ-NPPS-23).
        && i.message !== 'PBM frequency cannot be negative.'
        // ...and the auricular VNS "outside hardware range 1–25 Hz" error: the ceiling is removed (OI-VNSCLIP-08, 2026-10-29).
        && !(i.modality === 'vns_hrv' && i.parameterKey === 'frequencyHz' && i.limitSource === 'hardware'
          && i.message.startsWith('VNS frequency') && i.message.includes('outside hardware range')));
      // The photoparoxysmal zone's upper edge moved from 30 to 60 Hz (OI-FWHUB-37, 2026-11-25) and its lower edge from 3 to
      // 1 Hz (OI-FWHUB-38, 2026-11-29): the golden's zone text is read with the new edges, and a zone issue outside 3–30 Hz,
      // which the golden cannot hold, is set aside above, as in validate.rs.
      expect(JSON.parse(JSON.stringify(got)), c.name).toEqual(want.map(widenZoneText));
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

/** A zone message outside the golden's 3–30 Hz, inside a layer's prefix message too (OI-FWHUB-37, OI-FWHUB-38; common/npps-core/tests/validate.rs). */
function zoneOutsideGolden(m: unknown): boolean {
  if (!m || typeof m !== 'object') return false;
  const { key, args } = m as { key?: string; args?: unknown[] };
  const zone = key === 'VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_2' || key === 'VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_3';
  return (zone && (Number(args?.[0]) > 30 || Number(args?.[0]) < 3)) || (Array.isArray(args) && args.some(zoneOutsideGolden));
}

/** The golden's zone issue, worded with the zone's new edges. */
function widenZoneText<T extends { modality?: string; parameterKey?: string; message: string; limitValueDescription?: string }>(i: T): T {
  if (i.modality !== 'visual_stimulation' || i.parameterKey !== 'frequencyHz') return i;
  return {
    ...i,
    message: i.message.replace('3–30 Hz', '1–60 Hz'),
    ...(i.limitValueDescription === undefined ? {} : { limitValueDescription: i.limitValueDescription.replace('3–30 Hz', '1–60 Hz') }),
  };
}
