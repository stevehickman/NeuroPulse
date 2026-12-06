import { t } from '../lib/i18n';

// ─── Modality type IDs ────────────────────────────────────────────────────────

export type NPModalityTypeId =
  | 'pbm_transcranial'
  | 'pbm_intranasal'
  | 'eeg_neurofeedback'
  | 'bes_tacs'
  | 'tdcs'
  | 'vns_hrv'
  | 'audio_entrainment'
  | 'visual_stimulation'
  | 'qeeg_21ch'
  | 'tms'
  | 'pbm_deep_1170nm'
  | 'clinical_tacs'
  | 'hd_tdcs'
  | 'cervical_vns'
  | 'vibrotactile_40hz';

// ─── Modality metadata ────────────────────────────────────────────────────────

/**
 * Display text is held as locale KEYS, not as strings: this table is a
 * module-level constant, so any English captured here would be frozen at import
 * time, before initI18n() has loaded the user's locale. Call t() on the *Key
 * fields at the point of render. `icon` is an emoji glyph and `tier` a fixed
 * product designation (T1/T2), so neither is translated.
 */
export interface NPModalityMeta {
  id: NPModalityTypeId;
  displayNameKey: string;
  tier: 'T1' | 'T2' | 'Accessory';
  icon: string;
  shortDescriptionKey: string;
}

export const MODALITY_META: Record<NPModalityTypeId, NPModalityMeta> = {
  pbm_transcranial: {
    id: 'pbm_transcranial',
    displayNameKey: 'MODALITY_PBM_TRANSCRANIAL_NAME',
    tier: 'T1',
    icon: '💡',
    shortDescriptionKey: 'MODALITY_PBM_TRANSCRANIAL_DESC',
  },
  pbm_intranasal: {
    id: 'pbm_intranasal',
    displayNameKey: 'MODALITY_PBM_INTRANASAL_NAME',
    tier: 'T1',
    icon: '👃',
    shortDescriptionKey: 'MODALITY_PBM_INTRANASAL_DESC',
  },
  eeg_neurofeedback: {
    id: 'eeg_neurofeedback',
    displayNameKey: 'MODALITY_EEG_NEUROFEEDBACK_NAME',
    tier: 'T1',
    icon: '🧠',
    shortDescriptionKey: 'MODALITY_EEG_NEUROFEEDBACK_DESC',
  },
  bes_tacs: {
    id: 'bes_tacs',
    displayNameKey: 'MODALITY_BES_TACS_NAME',
    tier: 'T1',
    icon: '⚡',
    shortDescriptionKey: 'MODALITY_BES_TACS_DESC',
  },
  tdcs: {
    id: 'tdcs',
    displayNameKey: 'MODALITY_TDCS_NAME',
    tier: 'T1',
    icon: '🔋',
    shortDescriptionKey: 'MODALITY_TDCS_DESC',
  },
  vns_hrv: {
    id: 'vns_hrv',
    displayNameKey: 'MODALITY_VNS_HRV_NAME',
    tier: 'T1',
    icon: '❤️',
    shortDescriptionKey: 'MODALITY_VNS_HRV_DESC',
  },
  audio_entrainment: {
    id: 'audio_entrainment',
    displayNameKey: 'MODALITY_AUDIO_ENTRAINMENT_NAME',
    tier: 'T1',
    icon: '🎵',
    shortDescriptionKey: 'MODALITY_AUDIO_ENTRAINMENT_DESC',
  },
  visual_stimulation: {
    id: 'visual_stimulation',
    displayNameKey: 'MODALITY_VISUAL_STIMULATION_NAME',
    tier: 'T1',
    icon: '👁️',
    shortDescriptionKey: 'MODALITY_VISUAL_STIMULATION_DESC',
  },
  qeeg_21ch: {
    id: 'qeeg_21ch',
    displayNameKey: 'MODALITY_QEEG_21CH_NAME',
    tier: 'T2',
    icon: '🔬',
    shortDescriptionKey: 'MODALITY_QEEG_21CH_DESC',
  },
  tms: {
    id: 'tms',
    displayNameKey: 'MODALITY_TMS_NAME',
    tier: 'T2',
    icon: '🧲',
    shortDescriptionKey: 'MODALITY_TMS_DESC',
  },
  pbm_deep_1170nm: {
    id: 'pbm_deep_1170nm',
    displayNameKey: 'MODALITY_PBM_DEEP_1170NM_NAME',
    tier: 'T2',
    icon: '🔴',
    shortDescriptionKey: 'MODALITY_PBM_DEEP_1170NM_DESC',
  },
  clinical_tacs: {
    id: 'clinical_tacs',
    displayNameKey: 'MODALITY_CLINICAL_TACS_NAME',
    tier: 'T2',
    icon: '⚡⚡',
    shortDescriptionKey: 'MODALITY_CLINICAL_TACS_DESC',
  },
  hd_tdcs: {
    id: 'hd_tdcs',
    displayNameKey: 'MODALITY_HD_TDCS_NAME',
    tier: 'T2',
    icon: '🎯',
    shortDescriptionKey: 'MODALITY_HD_TDCS_DESC',
  },
  cervical_vns: {
    id: 'cervical_vns',
    displayNameKey: 'MODALITY_CERVICAL_VNS_NAME',
    tier: 'T2',
    icon: '🫀',
    shortDescriptionKey: 'MODALITY_CERVICAL_VNS_DESC',
  },
  vibrotactile_40hz: {
    id: 'vibrotactile_40hz',
    displayNameKey: 'MODALITY_VIBROTACTILE_40HZ_NAME',
    tier: 'Accessory',
    icon: '📳',
    shortDescriptionKey: 'MODALITY_VIBROTACTILE_40HZ_DESC',
  },
};

/**
 * Localized display name for a modality, falling back to the raw type id when
 * the id is not in the table (a protocol file can name a modality this build
 * does not know). The fallback is an identifier, not prose, so it is not keyed.
 */
export function modalityName(id: NPModalityTypeId): string {
  const meta = MODALITY_META[id];
  return meta ? t(meta.displayNameKey) : id;
}

// ─── Modality parameter types ──────────────────────────────────────────────────

export interface PBMTranscranialParams {
  // Two ways to name a target and no third.
  //
  // 'named' pairs with zoneRefs — a zone is a named set of sockets authored in
  // 00-zones.npps (see NPZoneDefinition). 'clinician_selected' means the target
  // is patient-specific and CANNOT be predefined: the operator must choose the
  // sockets before the protocol can run (NP-CFG-UI-001), as where the evidence
  // targets a lesion or other individual anatomy — e.g. perilesional cortex in
  // post-stroke rehab (pbm_neuro_protocols.md §9).
  //
  // The retired five-slot selectors ('all'/'front'/'rear'/'custom' + numeric
  // customZones) are GONE, not retained-and-refused: there are no existing
  // users, so nothing needs to keep parsing them.
  zones: 'named' | 'clinician_selected';
  zoneRefs?: string[];   // names of NPZoneDefinition entries in the namespace
  // One wavelength per block, exactly as the protocol's source states it
  // ("810nm"). The combined channel names '660_808nm' and '660_808_1064nm' are
  // retired: each wavelength is its own block. Which emitter channel delivers it is
  // decided by the wavelength rules (wavelengthRules.ts), never by this field;
  // a value no rule accepts makes the protocol ineligible and uncompilable
  // (NP-NPPS-REF-001 §4.1a).
  wavelength: string;
  // Peak irradiance at the scalp in mW/cm², for THIS block's wavelength alone
  // (during the on-period; the time average is this × duty). Absolute, never a
  // percentage: a percentage is a fraction of a baseline that moves when the
  // emitter, driver or tile changes, so it does not state the stimulus
  // (NP-NPPS-REF-001 §4.1b). The conversion to a drive current is the
  // compiler's, per channel, and lives in one table (pbmDrive.ts).
  irradianceMWcm2: number;
  frequencyHz: number;
  dutyCyclePercent: number;
}

export interface PBMIntranasalParams {
  // One wavelength per block, as for pbm_transcranial; the probe carries the
  // 660 and 808 nm channels only.
  wavelength: string;
  irradianceMWcm2: number;
  frequencyHz: number;
  dutyCyclePercent: number;
}

export interface EEGNeurofeedbackParams {
  channels: 'all' | 'front' | 'central' | 'custom';
  customChannels?: string[];
  band: 'delta' | 'theta' | 'alpha' | 'beta' | 'gamma' | 'alpha_theta' | 'gamma_theta';
  closedLoopEnabled: boolean;
}

export interface BESTacsParams {
  frequencyHz: number;
  intensityMilliamps: number;
  waveform: 'sinusoidal' | 'square' | 'triangular';
}

export interface TDCSParams {
  intensityMilliamps: number;
  electrodePairs: [string, string][];
  rampSeconds: number;
  // OI-CHARGE-04: area of ONE electrode, cm². Authored per protocol because
  // electrodePairs names 10-20 SITES and implies nothing about pad size, and
  // the 40 µC/cm² ceiling is a per-electrode density. Travels in the signed
  // descriptor (np_mod_tdcs_params_t.electrode_area_mcm2) so this validator
  // and the safety MCU divide by the same number. 35 cm² is a standard sponge
  // pad, which is what the DHF Rev 11 record assumed; it is now declared and
  // enforced rather than assumed on one side only.
  electrodeAreaCm2: number;
}

export interface VNSHRVParams {
  frequencyHz: number;
  intensityMilliamps: number;
  hrvProtocol: 'standalone' | 'tavns_sync' | 'eeg_biofeedback' | 'combined_pbm';
  resonanceBreathingRate: number;
  // The parameters the taVNS studies state, all optional and absent from a block that does not author them
  // (NP-NPPS-REF-001 §4.6). `side` defaults to the left ear. `pulseWidthUs` absent means the firmware's 250 µs.
  // `trigger: 'movement_cue'` (with `burstSeconds`) parses and validates, but the compiler refuses it until the hub has
  // a trigger input (OI-NPPS-VNS-01). Intensity is absolute only: a threshold-relative basis was retired on 2026-10-30
  // because the system cannot know in advance how a person will perceive an intensity (NP-NPPS-REF-001 Rev 33).
  side?: 'left' | 'right' | 'bilateral';
  pulseWidthUs?: number;
  trigger?: 'continuous' | 'movement_cue';
  burstSeconds?: number;
}

export interface AudioEntrainmentParams {
  binauralBeatsHz?: number;
  isochronicTonesHz?: number;
  // The name of the pulse shape that gates an isochronic tone's carrier, and the hash of the shape the protocol was written
  // against (NP-NPPS-REF-001 §7b). An isochronic tone with no shape is refused (OI-AUDIOHW-19).
  shape?: string;
  shapeHash?: string;
  noiseType?: 'pink' | 'brown';
  carrierHz: number;
  // Sound pressure level at the ear in dB SPL. Absolute: a 0–100 volume scale
  // is a fraction of whatever the amplifier and driver can do (NP-NPPS-REF-001 §4.7).
  volumeDb: number;
  eegAdaptive: boolean;
  boneConductionPacer: boolean;
}

export interface VisualStimParams {
  frequencyHz: number;
  mode: 'binocular' | 'emdr' | 'retinal_pbm' | 'irlt';
  emdrCadenceHz: number;
  enableIrlt: boolean;
}

export interface QEEG21chParams {
  montage: 'standard_1020' | 'custom';
  sloretaEnabled: boolean;
  reference: 'linked_ear' | 'cz' | 'average';
}

export interface TMSParams {
  tmsProtocol: 'rTMS' | 'TBS' | 'iTBS';
  frequencyHz: number;
  intensityPercentMT: number;
  target: 'DLPFC_L' | 'DLPFC_R' | 'VLPFC_L' | 'ACC' | 'MPFC' | 'M1_L' | 'M1_R';
  pulseCount: number;
}

export interface DeepPBM1170Params {
  intensityMWcm2: number;
  frequencyHz: number;
  dutyCyclePercent: number;
}

export interface ClinicalTacsParams {
  frequencyHz: number;
  intensityMilliamps: number;
  channelCount: number;
  waveform: 'sinusoidal' | 'square' | 'triangular';
}

export interface HDTdcsParams {
  target: TMSParams['target'];
  // Spelled as NP-NPPS-REF-001 §4.13 and NPProtocolDefinition.swift's Montage
  // rawValue spell it. This union said 'standard_2el' up to 2026-08, which no
  // other component used: a protocol authored from .npps carried
  // 'standard_2_electrode' and was silently rejected by any limits list built
  // in the web UI, which wrote 'standard_2el'.
  montage: 'ring_4x1' | 'bilateral_4x1' | 'standard_2_electrode';
  intensityMilliamps: number;
}

export interface CervicalVnsParams {
  frequencyHz: number;
  intensityMilliamps: number;
}

export interface VibrotactileParams {
  intensityG: number;
  syncToAudio: boolean;
  syncToVisual: boolean;
}

// ─── Params map and discriminated union ───────────────────────────────────────

export type ModalityParamsMap = {
  pbm_transcranial: PBMTranscranialParams;
  pbm_intranasal: PBMIntranasalParams;
  eeg_neurofeedback: EEGNeurofeedbackParams;
  bes_tacs: BESTacsParams;
  tdcs: TDCSParams;
  vns_hrv: VNSHRVParams;
  audio_entrainment: AudioEntrainmentParams;
  visual_stimulation: VisualStimParams;
  qeeg_21ch: QEEG21chParams;
  tms: TMSParams;
  pbm_deep_1170nm: DeepPBM1170Params;
  clinical_tacs: ClinicalTacsParams;
  hd_tdcs: HDTdcsParams;
  cervical_vns: CervicalVnsParams;
  vibrotactile_40hz: VibrotactileParams;
};

export type NPModalityParams = {
  [K in NPModalityTypeId]: { type: K; params: ModalityParamsMap[K] };
}[NPModalityTypeId];

// ─── Default params ────────────────────────────────────────────────────────────

export function defaultParams<T extends NPModalityTypeId>(type: T): ModalityParamsMap[T] {
  const defaults: ModalityParamsMap = {
    pbm_transcranial: {
      // "All" is the whole-helmet zone in 00-zones.npps — every socket, which is
      // broader than the retired `all` selector ever was (it had no temporal
      // coverage at all).
      zones: 'named',
      zoneRefs: ['All'],
      wavelength: '808nm',
      irradianceMWcm2: 300,
      frequencyHz: 40,
      dutyCyclePercent: 25,
    },
    pbm_intranasal: {
      wavelength: '660nm',
      irradianceMWcm2: 60,
      frequencyHz: 10,
      dutyCyclePercent: 50,
    },
    eeg_neurofeedback: {
      channels: 'all',
      band: 'alpha',
      closedLoopEnabled: true,
    },
    bes_tacs: {
      frequencyHz: 40,
      intensityMilliamps: 0.5,
      waveform: 'sinusoidal',
    },
    tdcs: {
      intensityMilliamps: 1.0,
      electrodePairs: [['Fp1', 'Fp2']],
      rampSeconds: 30,
      electrodeAreaCm2: 35,
    },
    vns_hrv: {
      frequencyHz: 25,
      intensityMilliamps: 0.5,
      hrvProtocol: 'standalone',
      resonanceBreathingRate: 6,
    },
    audio_entrainment: {
      binauralBeatsHz: 40,
      carrierHz: 200,
      volumeDb: 75,
      eegAdaptive: true,
      boneConductionPacer: false,
    },
    visual_stimulation: {
      frequencyHz: 40,
      mode: 'binocular',
      emdrCadenceHz: 1,
      enableIrlt: false,
    },
    qeeg_21ch: {
      montage: 'standard_1020',
      sloretaEnabled: true,
      reference: 'linked_ear',
    },
    tms: {
      tmsProtocol: 'rTMS',
      frequencyHz: 10,
      intensityPercentMT: 110,
      target: 'DLPFC_L',
      pulseCount: 3000,
    },
    pbm_deep_1170nm: {
      intensityMWcm2: 500,
      frequencyHz: 10,
      dutyCyclePercent: 50,
    },
    clinical_tacs: {
      frequencyHz: 40,
      intensityMilliamps: 2.0,
      channelCount: 8,
      waveform: 'sinusoidal',
    },
    hd_tdcs: {
      target: 'DLPFC_L',
      montage: 'ring_4x1',
      intensityMilliamps: 1.5,
    },
    cervical_vns: {
      frequencyHz: 25,
      intensityMilliamps: 1.0,
    },
    vibrotactile_40hz: {
      intensityG: 0.9,
      syncToAudio: true,
      syncToVisual: true,
    },
  };
  return defaults[type] as ModalityParamsMap[T];
}

// ─── Interval config ───────────────────────────────────────────────────────────

export interface NPIntervalConfig {
  intervalOnSeconds: number;   // 0 = continuous
  intervalOffSeconds: number;
  repeatCount?: number;        // undefined = until_end
  // Offset of this block's first on-period from the start of the session.
  // Blocks with overlapping windows run in parallel; a block whose `start` is
  // at or after another's end runs after it (NP-NPPS-REF-001 §5). Default 0.
  startOffsetSeconds?: number;
}

// ─── Protocol modality block ───────────────────────────────────────────────────

export interface NPProtocolModality {
  id: string;
  modalityParams: NPModalityParams;
  interval: NPIntervalConfig;
  enabled: boolean;
}

// ─── Timing ───────────────────────────────────────────────────────────────────

export type NPTimingMode =
  | { type: 'duration'; seconds: number }
  | { type: 'interval_count'; count: number };

// ─── Protocol definition ───────────────────────────────────────────────────────

export interface NPProtocolDefinition {
  id: string;
  name: string;
  description: string;
  author: string;
  version: string;
  tags: string[];
  createdAt: string;
  modifiedAt: string;
  isPredefined: boolean;
  isReadOnly?: boolean;
  timingMode: NPTimingMode;
  modalities: NPProtocolModality[];
  // Rev 2: clinical context. `conditions` lists condition names that MUST each
  // resolve to an NPConditionDefinition in the namespace. `references` links to
  // documents describing the protocol / its evidence (openable in a browser).
  conditions?: string[];
  references?: NPProtocolReference[];
  // The course the protocol is delivered over, as the studies state it (`sessions_per_week`, `course_weeks`).
  // Metadata: neither reaches the hub.
  sessionsPerWeek?: number;
  courseWeeks?: number;
  // Identity metadata (`family_id`; SWR-FM-01). The family id is a 128-bit id as UUID text: one authored protocol,
  // across its variants for each hardware version. It is not part of the content hash and is not sent to the helmet.
  // A protocol states no hardware version: only a zone does (SWR-HV-05).
  familyId?: string;
  // The used flag (`used: true`; SWR-WO-03): this protocol has run in a session. Carried in export, merged by OR on
  // import, advisory, and not part of the content hash. Written only when true.
  isUsed?: boolean;
}

// ─── Reference links ───────────────────────────────────────────────────────────

// A reference is either a bare URL/path string, or a [label, url] pair.
export type NPProtocolReference = string | { label: string; url: string };

export function referenceUrl(r: NPProtocolReference): string {
  return typeof r === 'string' ? r : r.url;
}

export function referenceLabel(r: NPProtocolReference): string {
  return typeof r === 'string' ? r : r.label;
}

// ─── Zone definition (named set of modules) ────────────────────────────────────

// Element-type names mirror firmware np_elem_type_t (np_module_map.h).
export type NPElementType =
  | 'led_660' | 'led_808' | 'led_1064' | 'led_1170'
  | 'eeg_electrode' | 'tes_electrode' | 'vns_contact' | 'ntc'
  | 'pd_forward' | 'pd_back' | 'ir_prox' | 'hall' | 'dual_electrode';

// A zone is a named SET OF MODULES, defined as an explicit list of socket
// (major) addresses — the first half of the firmware two-level
// (socket:element) scheme (np_module_map.h). Listing sockets directly makes
// arbitrary, non-contiguous zones definable. An optional element-type filter
// restricts which elements within those modules the zone selects.
export interface NPZoneDefinition {
  name: string;
  id?: string;
  description?: string;
  sockets: number[];        // socket (major) addresses — the modules in this zone on hardware version 1
  // The socket list for each hardware version the zone supports, keyed by version (SWR-HV-05). `sockets` is the
  // version 1 entry; a reader of another version takes this.
  socketsByVersion?: Record<string, number[]>;
  types?: NPElementType[];  // optional element-type filter within those modules
  excludeTypes?: boolean;   // false: include only `types`; true: exclude them
  isPredefined?: boolean;
}

// ─── Condition definition (name → external reference) ──────────────────────────

export interface NPConditionDefinition {
  name: string;
  id?: string;
  link: string;             // external definition (e.g. Wikipedia / MeSH)
  description?: string;
  code?: string;            // optional ICD-11 / SNOMED / MeSH code
}

// ─── Composite ────────────────────────────────────────────────────────────────

export interface NPCompositeLayer {
  id: string;
  protocolName: string;
  startOffsetSeconds: number;
  durationSeconds?: number;
  intensityScale: number;
}

export interface NPCompositeProtocol {
  id: string;
  name: string;
  description: string;
  author: string;
  version: string;
  tags: string[];
  createdAt: string;
  modifiedAt: string;
  isPredefined: boolean;
  isReadOnly?: boolean;
  layers: NPCompositeLayer[];
  conflictResolution: 'merge' | 'sequential' | 'override';
  conditions?: string[];
  references?: NPProtocolReference[];
  // Identity metadata (`family_id`; SWR-FM-01). The family id is a 128-bit id as UUID text: one authored protocol,
  // across its variants for each hardware version. It is not part of the content hash and is not sent to the helmet.
  // A protocol states no hardware version: only a zone does (SWR-HV-05).
  familyId?: string;
  // The used flag (`used: true`; SWR-WO-03): this protocol has run in a session. Carried in export, merged by OR on
  // import, advisory, and not part of the content hash. Written only when true.
  isUsed?: boolean;
}

// ─── Entry union ───────────────────────────────────────────────────────────────

export type NPProtocolEntry =
  | { kind: 'single'; protocol: NPProtocolDefinition }
  | { kind: 'composite'; composite: NPCompositeProtocol };

// ─── Namespace ─────────────────────────────────────────────────────────────────
//
// All .npps files under the protocol directory tree load into ONE namespace.
// Zones and conditions are cross-referenceable by name across files; protocol
// `zoneRefs` and `conditions` are validated against this namespace after all
// files are loaded (see NP-NPPS-REF-001 §1.6).

/** A pulse shape, as the core parses it (NP-NPPS-REF-001 §7b): how an isochronic tone's carrier is gated. */
export interface NPPulseShape {
  name: string;
  dutyPercent: number;
  /** Exactly one of `rampMs` and `rampPercent` is set. */
  rampMs?: number;
  rampPercent?: number;
  curve: 'raised_cosine' | 'linear';
  id?: string;
  description?: string;
  author?: string;
  source?: string;
  /** The creator's Ed25519 public key (64 hex digits) and the signature over the shape's content hash (128), NP-NPPS-REF-001 §7b, `REQ-NPPS-37`. */
  creatorKey?: string;
  signature?: string;
}

export interface NPNamespace {
  entries: NPProtocolEntry[];
  zones: Map<string, NPZoneDefinition>;
  conditions: Map<string, NPConditionDefinition>;
  pulseShapes: Map<string, NPPulseShape>;
}

export function entryId(e: NPProtocolEntry): string {
  return e.kind === 'single' ? e.protocol.id : e.composite.id;
}

export function entryName(e: NPProtocolEntry): string {
  return e.kind === 'single' ? e.protocol.name : e.composite.name;
}

export function entryDescription(e: NPProtocolEntry): string {
  return e.kind === 'single' ? e.protocol.description : e.composite.description;
}

export function entryTags(e: NPProtocolEntry): string[] {
  return e.kind === 'single' ? e.protocol.tags : e.composite.tags;
}

export function entryIsPredefined(e: NPProtocolEntry): boolean {
  return e.kind === 'single' ? e.protocol.isPredefined : e.composite.isPredefined;
}

export function entryIsReadOnly(e: NPProtocolEntry): boolean {
  return e.kind === 'single' ? (e.protocol.isReadOnly ?? false) : (e.composite.isReadOnly ?? false);
}

export function requiredModalities(e: NPProtocolEntry): Set<NPModalityTypeId> {
  if (e.kind === 'composite') return new Set<NPModalityTypeId>();
  return new Set(e.protocol.modalities.filter(m => m.enabled).map(m => m.modalityParams.type));
}
