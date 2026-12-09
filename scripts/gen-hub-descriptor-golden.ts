#!/usr/bin/env bun
/**
 * gen-hub-descriptor-golden.ts — the web compiler's own descriptors, as the Android
 * compiler's golden vectors (OI-AND-WIRE-01).
 *
 *   bun scripts/gen-hub-descriptor-golden.ts           # rewrites both outputs below
 *   bun scripts/gen-hub-descriptor-golden.ts --check   # fails if either committed file is stale
 *   bun scripts/gen-hub-descriptor-golden.ts <path>    # writes the descriptor golden to <path> instead
 *
 * Outputs: common/testdata/hub-descriptor-golden.json (the hex descriptors) and
 * app/NeurOneShared/TestData/hub-descriptor-cases.json (the same cases in the shared core's
 * shape, with the refusals). An argument starting with `-` is never taken as the path: any
 * flag other than `--check` is a usage error (a run with `--check` once wrote a file named
 * `--check` at the repository root, before this mode existed).
 *
 * The session UUID and compile time are pinned (0xAB x16, 1700000000) so the bytes are
 * reproducible. Run it when hubCompiler.ts changes, then update HubDescriptorCompilerTests.
 * Needs `bun scripts/sync-locales.ts` first (hubCompiler.ts reaches i18n).
 */
import fs from 'node:fs';
const USAGE = 'usage: bun scripts/gen-hub-descriptor-golden.ts [--check | <output path>]';
const argv = process.argv.slice(2);
const CHECK = argv.includes('--check');
const unknownFlags = argv.filter(a => a.startsWith('-') && a !== '--check');
const paths = argv.filter(a => !a.startsWith('-'));
if (unknownFlags.length || paths.length > 1 || (CHECK && paths.length)) {
  console.error(unknownFlags.length ? `unknown option ${unknownFlags.join(', ')}\n${USAGE}` : USAGE);
  process.exit(2);
}
const GOLDEN = paths[0] ?? new URL('../common/testdata/hub-descriptor-golden.json', import.meta.url).pathname;
const CASES = new URL('../app/NeurOneShared/TestData/hub-descriptor-cases.json', import.meta.url).pathname;
// Loaded by computed specifier: the compiler wrapper reaches generated locales (git-ignored), which
// the scripts/ type-check (tsconfig.scripts.json) has not built, so it must not follow them.
const LIB = new URL('../common/lib/', import.meta.url).pathname;
const { compileProtocol } = (await import(LIB + 'hubCompiler.ts')) as any;
const { parseNPPSFile } = (await import(new URL('../common/lib/', import.meta.url).pathname + 'nppsParser.ts')) as any;
const zones = new Map(parseNPPSFile(fs.readFileSync(new URL('../protocols/predefined/00-zones.npps', import.meta.url).pathname,'utf8')).zones.map((z:any)=>[z.name,z]));
Date.now = () => 1_700_000_000_000;
(globalThis.crypto as any).getRandomValues = (a: Uint8Array) => { a.fill(0xAB); return a; };
const C = { intervalOnSeconds: 0, intervalOffSeconds: 0 };
const mod = (type: string, params: any, interval: any = C) => ({ enabled: true, modalityParams: { type, params }, interval });
const def = (secs: number, ...mods: any[]) => ({ name: 'g', timingMode: { type: 'duration', seconds: secs }, modalities: mods }) as any;
const pbm = (wl: string, irr: number, extra: any = {}) => mod('pbm_transcranial', { zones: 'named', zoneRefs: ['Frontal'], wavelength: wl, irradianceMWcm2: irr, frequencyHz: 40, dutyCyclePercent: 25, ...extra });
const cases: Record<string, any> = {
  pbm660: def(1200, pbm('660nm', 200)),
  pbm808: def(1200, pbm('808nm', 322)),
  pbm1064: def(1200, pbm('1064nm', 28)),
  pbmMerged: def(600, pbm('660nm', 100), pbm('808nm', 200)),
  // Pulsed at the 25 % duty limit. This case was continuous wave until the core stopped encoding a CW block's 100 % duty
  // as 25 % (REQ-NPPS-33); a CW block is refused now, and is `cwTranscranial` among the refusals below.
  pbmClin: def(600, mod('pbm_transcranial', { zones: 'clinician_selected', wavelength: '808nm', irradianceMWcm2: 100, frequencyHz: 10, dutyCyclePercent: 25 })),
  nasal: def(600, mod('pbm_intranasal', { wavelength: '808nm', irradianceMWcm2: 60, frequencyHz: 40, dutyCyclePercent: 25 })),
  eegAll: def(600, mod('eeg_neurofeedback', { channels: 'all', band: 'alpha', closedLoopEnabled: true })),
  eegCustom: def(600, mod('eeg_neurofeedback', { channels: 'custom', customChannels: ['Fp1','P4'], band: 'alpha', closedLoopEnabled: false })),
  // REQ-NPPS-50: the groups follow the 10-20 region letters, front Fp1 Fp2 F3 F4 (mask 0x0F) and central C3 C4 (0x30).
  eegFront: def(600, mod('eeg_neurofeedback', { channels: 'front', band: 'alpha', closedLoopEnabled: true })),
  eegCentral: def(600, mod('eeg_neurofeedback', { channels: 'central', band: 'alpha', closedLoopEnabled: true })),
  bes: def(600, mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'sinusoidal' })),
  tdcs: def(600, mod('tdcs', { intensityMilliamps: 1, electrodePairs: [['P3','P4']], rampSeconds: 30 })),
  vns: def(600, mod('vns_hrv', { frequencyHz: 25, intensityMilliamps: 1.5, hrvProtocol: 'tavns_sync', resonanceBreathingRate: 6 })),
  audioBin: def(600, mod('audio_entrainment', { binauralBeatsHz: 20, carrierHz: 440, volumeDb: 75, eegAdaptive: true, boneConductionPacer: false })),
  audioPink: def(600, mod('audio_entrainment', { noiseType: 'pink', carrierHz: 440, volumeDb: 60, eegAdaptive: false, boneConductionPacer: true })),
  // 70 Hz, outside the 1-65 Hz photic zone the hub refuses (OI-FWHUB-37, -40); it was 40 Hz, which the hub now refuses at load.
  visual: def(600, mod('visual_stimulation', { frequencyHz: 70, mode: 'binocular', emdrCadenceHz: 1.5, enableIrlt: false })),
  qeeg: def(600, mod('qeeg_21ch', { montage: 'standard_1020', sloretaEnabled: true, reference: 'average' })),
  tms: def(600, mod('tms', { tmsProtocol: 'iTBS', frequencyHz: 10, intensityPercentMT: 80, target: 'M1_R', pulseCount: 600 })),
  deep: def(600, mod('pbm_deep_1170nm', { intensityMWcm2: 500, frequencyHz: 40, dutyCyclePercent: 25 })),
  ctacs: def(600, mod('clinical_tacs', { frequencyHz: 40, intensityMilliamps: 2, channelCount: 21, waveform: 'square' })),
  hdtdcs: def(600, mod('hd_tdcs', { target: 'DLPFC_R', montage: 'bilateral_4x1', intensityMilliamps: 1.5 })),
  cvns: def(600, mod('cervical_vns', { frequencyHz: 25, intensityMilliamps: 1.5 })),
  vibro: def(600, mod('vibrotactile_40hz', { frequencyHz: 40, intensityG: 0.9, syncToAudio: true, syncToVisual: false })),
  interval: def(100, mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'square' }, { intervalOnSeconds: 20, intervalOffSeconds: 10 }),
                     mod('tdcs', { intensityMilliamps: 1, electrodePairs: [['F3','F4']], rampSeconds: 45 }, { intervalOnSeconds: 0, intervalOffSeconds: 0, startOffsetSeconds: 30 })),
};
const out: Record<string,string> = {};
for (const [k, d] of Object.entries(cases)) {
  const r = compileProtocol(d, { zones, clinicianSockets: [7, 3] });
  out[k] = Buffer.from(r.blob).toString('hex');
}
const goldenText = JSON.stringify(out, null, 1);

// The same definitions, in the normalised shape the shared NPPS core takes (common/npps-core),
// with the zone namespace they were compiled against and the refusals the compiler writes.
// Every compile uses clinician sockets [7, 3], the clock at 1700000000 and the UUID 0xAB x16.
const flat = (d: any) => ({
  timingMode: d.timingMode,
  modalities: d.modalities.map((m: any) => ({ type: m.modalityParams.type, enabled: m.enabled, params: m.modalityParams.params, interval: m.interval })),
});
const cw = (kind: string, duty: number) => def(600, mod(kind,
  kind === 'pbm_transcranial' ? { zones: 'clinician_selected', wavelength: '808nm', irradianceMWcm2: 100, frequencyHz: 0, dutyCyclePercent: duty }
    : kind === 'pbm_intranasal' ? { wavelength: '660nm', irradianceMWcm2: 30, frequencyHz: 0, dutyCyclePercent: duty }
      : { intensityMWcm2: 500, frequencyHz: 0, dutyCyclePercent: duty }));
const errorDefs: Record<string, any> = {
  cwTranscranialWithDuty: cw('pbm_transcranial', 25),
  cwIntranasalWithDuty: cw('pbm_intranasal', 25),
  cwDeepWithDuty: cw('pbm_deep_1170nm', 25),
  // REQ-NPPS-33: what the compiler used to clamp, wrap or cut, and now refuses.
  cwTranscranial: cw('pbm_transcranial', 100),
  cwIntranasal: cw('pbm_intranasal', 100),
  cwDeep: cw('pbm_deep_1170nm', 100),
  dutyAboveLimit: def(600, pbm('808nm', 100, { dutyCyclePercent: 25.5 })),
  pbmFrequencyWraps: def(600, pbm('808nm', 100, { frequencyHz: 300 })),
  pbmFrequencyRoundsToCw: def(600, pbm('808nm', 100, { frequencyHz: 0.4 })),
  irradianceBelowOneStep: def(600, pbm('808nm', 0.5)),
  tdcsRampShort: def(600, mod('tdcs', { intensityMilliamps: 1, electrodePairs: [['P3','P4']], rampSeconds: 29 })),
  tdcsRampMissing: def(600, mod('tdcs', { intensityMilliamps: 1, electrodePairs: [['P3','P4']] })),
  tmsFrequencyTooHigh: def(600, mod('tms', { tmsProtocol: 'rTMS', frequencyHz: 66, intensityPercentMT: 80, target: 'M1_R', pulseCount: 600 })),
  tmsPulseCountTooHigh: def(600, mod('tms', { tmsProtocol: 'rTMS', frequencyHz: 10, intensityPercentMT: 80, target: 'M1_R', pulseCount: 4294967296 })),
  tmsIntervalTooLong: def(600, mod('tms', { tmsProtocol: 'rTMS', frequencyHz: 0.01, intensityPercentMT: 80, target: 'M1_R', pulseCount: 600 })),
  audioBeatTooHigh: def(600, mod('audio_entrainment', { binauralBeatsHz: 66, carrierHz: 440, volumeDb: 60, eegAdaptive: true, boneConductionPacer: false })),
  audioCarrierTooHigh: def(600, mod('audio_entrainment', { noiseType: 'pink', carrierHz: 65536, volumeDb: 60, eegAdaptive: false, boneConductionPacer: false })),
  audioLevelBelowOneStep: def(600, mod('audio_entrainment', { noiseType: 'pink', carrierHz: 440, volumeDb: 0.2, eegAdaptive: false, boneConductionPacer: false })),
  visualFrequencyTooHigh: def(600, mod('visual_stimulation', { frequencyHz: 101, mode: 'binocular', emdrCadenceHz: 1.5, enableIrlt: false })),
  visualCadenceTooHigh: def(600, mod('visual_stimulation', { frequencyHz: 40, mode: 'emdr', emdrCadenceHz: 25.6, enableIrlt: false })),
  negativeStartOffset: def(600, mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'sinusoidal' }, { intervalOnSeconds: 0, intervalOffSeconds: 0, startOffsetSeconds: -5 })),
  irradianceAboveFullScale: def(600, pbm('808nm', 500)),
  irradianceAbove1064Wall: def(600, pbm('1064nm', 100)),
  wavelengthNoRuleAccepts: def(600, pbm('850nm', 100)),
  wavelengthRetired: def(600, pbm('660_808nm', 100)),
  wavelengthInvalid: def(600, pbm('red', 100)),
  intranasal1064: def(600, mod('pbm_intranasal', { wavelength: '1064nm', irradianceMWcm2: 20, frequencyHz: 40, dutyCyclePercent: 25 })),
  unknownZone: def(600, mod('pbm_transcranial', { zones: 'named', zoneRefs: ['Nowhere'], wavelength: '808nm', irradianceMWcm2: 100, frequencyHz: 40, dutyCyclePercent: 25 })),
  audioOutOfRange: def(600, mod('audio_entrainment', { binauralBeatsHz: 40, carrierHz: 440, volumeDb: 95, eegAdaptive: true, boneConductionPacer: false })),
  overlapMismatch: def(600, pbm('660nm', 100), pbm('808nm', 100, { frequencyHz: 10 })),
  blockAfterEnd: def(60, mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'sinusoidal' }, { intervalOnSeconds: 0, intervalOffSeconds: 0, startOffsetSeconds: 120 })),
  nothingEnabled: def(600, { ...mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'sinusoidal' }), enabled: false }),
  tooManyCommands: def(6000, mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'sinusoidal' }, { intervalOnSeconds: 10, intervalOffSeconds: 10 })),
  // REQ-NPPS-49: an enumerated value the hub cannot deliver, or that the table does not list, is refused, never defaulted.
  besTriangular: def(600, mod('bes_tacs', { frequencyHz: 10, intensityMilliamps: 0.8, waveform: 'triangular' })),
  eegCustomChannelUnknown: def(600, mod('eeg_neurofeedback', { channels: 'custom', customChannels: ['Fp1', 'Cz'], band: 'alpha', closedLoopEnabled: true })),
  eegCustomNoChannels: def(600, mod('eeg_neurofeedback', { channels: 'custom', band: 'alpha', closedLoopEnabled: true })),
  tmsTargetUnknown: def(600, mod('tms', { tmsProtocol: 'rTMS', frequencyHz: 10, intensityPercentMT: 80, target: 'V1', pulseCount: 600 })),
  hdMontageUnknown: def(600, mod('hd_tdcs', { target: 'DLPFC_L', montage: 'ring_8x1', intensityMilliamps: 1.5 })),
  clinicianSelectedWithoutSockets: def(600, mod('pbm_transcranial', { zones: 'clinician_selected', wavelength: '808nm', irradianceMWcm2: 100, frequencyHz: 40, dutyCyclePercent: 25 })),
};
const errors: Record<string, any> = {};
for (const [k, d] of Object.entries(errorDefs)) {
  const noSockets = k === 'clinicianSelectedWithoutSockets';
  try {
    compileProtocol(d, { zones, ...(noSockets ? {} : { clinicianSockets: [7, 3] }) });
    errors[k] = { def: flat(d), noClinicianSockets: noSockets, message: null };
  } catch (e: any) {
    errors[k] = { def: flat(d), noClinicianSockets: noSockets, message: e.message };
  }
}
const zonesOut: Record<string, number[]> = {};
for (const [n, z] of zones as Map<string, any>) zonesOut[n] = z.sockets;
const casesOut = {
  compiledAt: 1_700_000_000, sessionUuidByte: 0xAB, clinicianSockets: [7, 3],
  zones: zonesOut,
  cases: Object.fromEntries(Object.entries(cases).map(([k, d]) => [k, { def: flat(d), hex: out[k] }])),
  errors,
};
const casesText = JSON.stringify(casesOut, null, 1) + '\n';

if (CHECK) {
  const stale = [[GOLDEN, goldenText], [CASES, casesText]]
    .filter(([p, text]) => (fs.existsSync(p) ? fs.readFileSync(p, 'utf8') : '') !== text)
    .map(([p]) => p);
  if (stale.length) {
    for (const p of stale) console.error(`${p} is stale: run \`bun scripts/gen-hub-descriptor-golden.ts\` and commit it.`);
    process.exit(1);
  }
  console.log(`hub-descriptor goldens are current (${Object.keys(out).length} descriptors, ${Object.keys(errors).length} refusals)`);
} else {
  fs.writeFileSync(GOLDEN, goldenText);
  fs.writeFileSync(CASES, casesText);
  console.log(Object.keys(out).length);
}
