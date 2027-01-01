// Protocol eligibility against the fitted helmet.
//
// Answers two questions a protocol menu has to ask:
//
//   1. Can this predefined protocol run on the helmet as currently fitted?
//   2. If not, WHICH sockets are wrong and WHAT module does each one need?
//
// (2) is the requirement that shapes everything here. A boolean "unavailable"
// is useless to someone holding a helmet and a box of modules, so every failure
// carries the socket ids and the candidate part numbers that would fix them.
//
// Nothing outside the tests calls this file. Its one caller, the React web app's
// helmet configuration screen, was retired with that app (OI-UI-KMP-05). The
// Compose app's menu checks socket presence only (NPProtocolLibrary, NP-SW-001
// SWR-TC-05 (c)). Whether this check is kept, ported or replaced is OI-HWFIT-01.
//
// Coverage policy: a protocol is eligible only when EVERY socket it names, or the
// clinician chose, is satisfied. With only some of them satisfied it is not offered, and its shortfalls list each socket that
// falls short and the modules that would fix it (NP-NPPS-REF-001 REQ-NPPS-19; the
// principal, 2026-12-21). The hub drives every named socket or none
// (NP-FW-HUB-001 REQ-FWHUB-32), so a partly covered protocol cannot run as
// authored. The zone itself stays in the zone list with its coverage figure:
// hiding a zone whose modules the user can plainly see fitted reads as a bug.
//
// A block with no `zones` parameter names no socket (every shipped electrode block
// is one). It is judged against every zone, and refused only when some zone has no
// usable socket at all: full coverage would ask for an electrode in every socket.
// Which electrodes such a block needs, and where, is not defined (OI-HWFIT-01).

import type {
  NPProtocolEntry,
  NPProtocolDefinition,
  NPProtocolModality,
  NPModalityTypeId,
  NPZoneDefinition,
} from '../types/protocol';
import {
  MODULE_TYPES,
  ELEMENT_TYPE_LABEL,
  modulesProviding,
  type NPElementType,
  type NPHelmetInventory,
  type NPModuleType,
} from './helmetInventory';
import { toSocketSet, unionSockets, unionZoneSockets } from './socketSet';
import { t, tPlural } from './i18n';
import {
  DEFAULT_WAVELENGTH_RULES,
  resolvePbmChannels,
  type NPWavelengthRules,
} from './wavelengthRules';

// ─── Modality requirements ─────────────────────────────────────────────────────

/**
 * What a modality needs from a helmet socket.
 *
 * `anyOf` groups are alternatives-within, AND-ed across: a modality needing
 * `[[led_660], [led_808]]` requires a socket providing 660 AND a socket
 * providing 808. A dual Ag/AgCl electrode appears in both the EEG and tES
 * groups because one part satisfies either need.
 *
 * `socketBased: false` marks modalities delivered by accessories rather than
 * helmet sockets (intranasal probe, auricular clip, goggles, audio cups, TMS
 * coil). They are never a reason to disable a protocol on socket grounds.
 */
export interface NPModalityRequirement {
  socketBased: boolean;
  requires: NPElementType[][];
}

export const MODALITY_REQUIREMENTS: Record<NPModalityTypeId, NPModalityRequirement> = {
  pbm_transcranial: { socketBased: true, requires: [['led_660'], ['led_808']] },
  pbm_deep_1170nm: { socketBased: true, requires: [['led_1170']] },
  eeg_neurofeedback: { socketBased: true, requires: [['eeg_electrode', 'dual_electrode']] },
  qeeg_21ch: { socketBased: true, requires: [['eeg_electrode', 'dual_electrode']] },
  bes_tacs: { socketBased: true, requires: [['tes_electrode', 'dual_electrode']] },
  tdcs: { socketBased: true, requires: [['tes_electrode', 'dual_electrode']] },
  clinical_tacs: { socketBased: true, requires: [['tes_electrode', 'dual_electrode']] },
  // HD-tDCS specifically needs the dual-rated Ag/AgCl part: the 4x1 ring records
  // and stimulates through the same electrode (CLAUDE.md §3, T2 additions).
  hd_tdcs: { socketBased: true, requires: [['dual_electrode']] },

  // Accessory-delivered — not fitted into helmet sockets.
  pbm_intranasal: { socketBased: false, requires: [] },
  vns_hrv: { socketBased: false, requires: [] },
  cervical_vns: { socketBased: false, requires: [] },
  audio_entrainment: { socketBased: false, requires: [] },
  visual_stimulation: { socketBased: false, requires: [] },
  tms: { socketBased: false, requires: [] },
  vibrotactile_40hz: { socketBased: false, requires: [] },
};

/**
 * Why a PBM block's wavelength cannot be delivered by ANY module, whatever is
 * fitted: the value is not a wavelength, or no wavelength rule accepts it.
 * Swapping modules cannot fix either; editing the rules can fix the second.
 */
export interface NPWavelengthProblem {
  value: string;
  reason: 'invalid' | 'retired' | 'unmapped';
  rulesName: string;
}

/**
 * What ONE modality block needs from each socket it targets.
 *
 * For transcranial PBM this depends on the block, not the modality type: each
 * block names one wavelength (NP-NPPS-REF-001 §4.1a), and the wavelength rules
 * say which emitter element delivers it. So an 810 nm block needs a socket
 * providing led_808 and nothing else; a 660 nm block led_660 alone. Every other modality uses MODALITY_REQUIREMENTS unchanged.
 */
export function requirementForModality(
  modality: NPProtocolModality,
  rules: NPWavelengthRules = DEFAULT_WAVELENGTH_RULES,
): { requirement: NPModalityRequirement; wavelengthProblem?: NPWavelengthProblem } {
  const mp = modality.modalityParams;
  const base = MODALITY_REQUIREMENTS[mp.type];
  if (mp.type !== 'pbm_transcranial') return { requirement: base };
  const r = resolvePbmChannels(mp.params.wavelength, rules);
  if (!r.ok) {
    return {
      requirement: { socketBased: true, requires: [] },
      wavelengthProblem: { value: mp.params.wavelength, reason: r.reason, rulesName: rules.name },
    };
  }
  return { requirement: { socketBased: true, requires: r.elements.map(e => [e as NPElementType]) } };
}

// ─── Coverage ──────────────────────────────────────────────────────────────────

export interface NPZoneCoverage {
  zoneName: string;
  /** Sockets in the zone that satisfy every requirement group. */
  satisfied: number[];
  /** Sockets in the zone that do not. */
  missing: number[];
  /** Sockets referenced by the zone that are not valid on this helmet. */
  invalid: number[];
  /** satisfied + missing. Excludes `invalid` — an unaddressable socket is not
   *  coverage the user can do anything about. */
  total: number;
}

function makeCoverage(
  zoneName: string,
  satisfied: number[],
  missing: number[],
  invalid: number[],
): NPZoneCoverage {
  return { zoneName, satisfied, missing, invalid, total: satisfied.length + missing.length };
}

export function coverageFraction(c: NPZoneCoverage): number {
  return c.total === 0 ? 0 : c.satisfied.length / c.total;
}

/** `7/11 sockets` — the string the zone dropdown shows beside a partial zone. */
export function coverageLabel(c: NPZoneCoverage): string {
  return t('WEB_COVERAGE_SOCKETS', { 0: c.satisfied.length, 1: c.total });
}

/**
 * How well `zone` supports `modality` given the fitted inventory.
 *
 * Zones name sockets; sockets hold modules; modules provide elements. A socket
 * counts as satisfied only when it covers EVERY requirement group, because a
 * PBM zone needs both wavelengths at the same site, not 660 here and 808 there.
 */
export function zoneCoverageFor(
  zone: NPZoneDefinition,
  modality: NPModalityTypeId,
  inventory: NPHelmetInventory,
  requirement: NPModalityRequirement = MODALITY_REQUIREMENTS[modality],
): NPZoneCoverage {
  const satisfied: number[] = [];
  const missing: number[] = [];

  // Zones parsed from .npps are already canonical, but a zone can also be built
  // in memory (the config UI, tests, migrations), so canonicalise here rather
  // than trusting the caller — a repeated socket would otherwise count twice
  // against `total`. Ids that name no socket on this helmet are REPORTED as
  // invalid, never dropped: an unaddressable id is exactly what the operator
  // needs told about.
  const canonical = toSocketSet(zone.sockets);
  const invalid = canonical.invalid
    .map(e => Number(e.raw))
    .filter(n => Number.isFinite(n));

  for (const socketId of canonical.sockets) {
    // Distinct from the above: this id IS a socket, but this helmet's inventory
    // does not list it (an empty socket is listed, and counts as missing). Both
    // end up in `invalid`, and either one makes the protocol ineligible.
    if (inventory.at(socketId) === undefined) {
      invalid.push(socketId);
      continue;
    }
    const ok = requirement.requires.every(group => inventory.satisfies(socketId, group));
    (ok ? satisfied : missing).push(socketId);
  }

  return makeCoverage(zone.name, satisfied, missing, invalid);
}

/**
 * The sockets a modality actually addresses: the DEDUPLICATED union of every
 * zone it targets.
 *
 * Per-zone coverage is reported separately because the operator needs to see
 * which zone is short. But the set of sockets that will be driven is a union,
 * and it must not repeat: "Frontal Left" + "Frontal Right" share midline socket
 * 2, and any left/right zone pair that spans the centre column shares its
 * midline sockets the same way. Dosing, socket counts and per-socket iteration
 * all read this, never a concatenation.
 */
export function targetSocketsFor(
  modality: NPProtocolModality,
  namespace: ReadonlyMap<string, NPZoneDefinition>,
): number[] {
  return unionZoneSockets(targetZones(modality, namespace).zones);
}

/**
 * Zones offerable for `modality`, each with its coverage.
 *
 * Per the coverage policy, a zone appears whenever at least one socket supports
 * the modality. Zones with zero support are excluded — offering "Occipital Left
 * (0/10)" for PBM when no LED is fitted there is noise, not information.
 */
export function zonesForModality(
  zones: Iterable<NPZoneDefinition>,
  modality: NPModalityTypeId,
  inventory: NPHelmetInventory,
): NPZoneCoverage[] {
  const out: NPZoneCoverage[] = [];
  for (const zone of zones) {
    const coverage = zoneCoverageFor(zone, modality, inventory);
    if (coverage.satisfied.length > 0) out.push(coverage);
  }
  return out.sort(
    (a, b) => coverageFraction(b) - coverageFraction(a) || a.zoneName.localeCompare(b.zoneName),
  );
}

// ─── Eligibility ───────────────────────────────────────────────────────────────

/** One socket that blocks a protocol, and what would unblock it. */
export interface NPSocketShortfall {
  socketId: number;
  /** Part number currently fitted, or undefined when the socket is empty. */
  fitted?: string;
  /** Element groups this socket fails to provide. */
  missingElements: NPElementType[][];
  /** Modules that would satisfy every missing group at once, if any single one can. */
  candidateModules: string[];
}

export interface NPModalityShortfall {
  modality: NPModalityTypeId;
  /** Index of the block in protocol.modalities. A protocol may hold several PBM blocks. */
  blockIndex: number;
  /** Set when no module can deliver this block's wavelength (see NPWavelengthProblem). */
  wavelengthProblem?: NPWavelengthProblem;
  /** Zones the protocol asked for that have no usable socket at all. */
  unsupportedZones: string[];
  /** Zone references that name a zone absent from the NPPS namespace. */
  unresolvedZones: string[];
  /** Per-socket detail, capped by the caller for display. */
  sockets: NPSocketShortfall[];
  /** Requested sockets this helmet does not list. Kept apart from `sockets`:
   *  no module fixes one, so it has no fitted part and no candidates. */
  unlistedSockets: number[];
  /** Coverage per requested zone, including partially-covered ones. */
  coverage: NPZoneCoverage[];
}

export interface NPEligibility {
  eligible: boolean;
  /**
   * Modalities whose target is patient-specific and still UNCHOSEN. Non-empty
   * means the protocol is blocked pending targeting — a different state from
   * "the hardware is wrong", which is what `shortfalls` describes.
   */
  requiresTargeting: NPModalityTypeId[];
  /**
   * Modalities that use clinician-selected targeting at all, whether or not a
   * selection has been made yet. The UI keeps the target visible and editable
   * once chosen — a perilesional site is a clinical decision the operator must
   * be able to review, not a one-way gate that disappears on first click.
   */
  clinicianTargeted: NPModalityTypeId[];
  shortfalls: NPModalityShortfall[];
  /** One-line reason for the disabled state, or '' when eligible. */
  summary: string;
}

/**
 * Which zones a modality targets.
 *
 * `named` + `zoneRefs` is the only real zone reference. A modality with no
 * `zones` field at all targets the whole helmet implicitly, which is most of
 * them. Anything else is reported as unresolved rather than silently treated as
 * full coverage — every zone reference must resolve to an NPPS-defined zone
 * (NP-CFG-UI-001).
 */
function targetZones(
  modality: NPProtocolModality,
  namespace: ReadonlyMap<string, NPZoneDefinition>,
): { zones: NPZoneDefinition[]; unresolved: string[]; namesSockets: boolean } {
  // Only some modality param shapes carry zone selection; the rest target the
  // whole helmet implicitly.
  const params = modality.modalityParams.params as {
    zones?: string;
    zoneRefs?: string[];
  };
  const selection = params.zones;

  if (selection === 'named') {
    const zones: NPZoneDefinition[] = [];
    const unresolved: string[] = [];
    for (const name of params.zoneRefs ?? []) {
      const zone = namespace.get(name);
      if (zone) zones.push(zone);
      else unresolved.push(name);
    }
    return { zones, unresolved, namesSockets: true };
  }

  if (selection === undefined) {
    return { zones: [...namespace.values()], unresolved: [], namesSockets: false };
  }

  return { zones: [], unresolved: [t('WEB_ZONE_NOT_A_REFERENCE', { 0: selection })], namesSockets: true };
}

function shortfallFor(
  socketId: number,
  requirement: NPModalityRequirement,
  inventory: NPHelmetInventory,
): NPSocketShortfall {
  const fitted = inventory.at(socketId);
  const missingElements = requirement.requires.filter(
    group => !inventory.satisfies(socketId, group),
  );

  // A candidate is a module that covers EVERY missing group — swapping one
  // module is the actionable fix; listing parts that each fix half the problem
  // would send someone to buy two modules for one socket.
  const candidateModules = Object.values(MODULE_TYPES)
    .filter((m: NPModuleType) =>
      missingElements.every(group => group.some(e => m.elements.includes(e))),
    )
    .map(m => m.partNumber);

  return {
    socketId,
    fitted: fitted?.present ? fitted.partNumber : undefined,
    missingElements,
    candidateModules,
  };
}

/**
 * Evaluate one protocol against the fitted helmet.
 *
 * Accessory-delivered modalities are skipped: a missing goggle set is a real
 * problem but not a socket problem, and the existing tier-based availability
 * check already covers it.
 */
export function evaluateProtocol(
  protocol: NPProtocolDefinition,
  inventory: NPHelmetInventory,
  namespace: ReadonlyMap<string, NPZoneDefinition>,
  /**
   * Operator-chosen sockets, per modality, for `clinician_selected` targets.
   * A modality only clears targeting once a non-empty selection is supplied.
   */
  targeting?: ReadonlyMap<NPModalityTypeId, readonly number[]>,
  /** The wavelength rules in force: the shipped defaults merged with the user's. */
  rules: NPWavelengthRules = DEFAULT_WAVELENGTH_RULES,
): NPEligibility {
  const shortfalls: NPModalityShortfall[] = [];
  const requiresTargeting: NPModalityTypeId[] = [];
  const clinicianTargeted: NPModalityTypeId[] = [];

  for (const [blockIndex, modality] of protocol.modalities.entries()) {
    const type = modality.modalityParams.type;
    if (!MODALITY_REQUIREMENTS[type]?.socketBased) continue;
    if (!modality.enabled) continue;
    const { requirement, wavelengthProblem } = requirementForModality(modality, rules);

    // No module delivers this wavelength under these rules. Coverage is moot —
    // every socket would read as "missing" with no candidate module, which
    // would send the operator hunting for a part that does not exist.
    if (wavelengthProblem) {
      shortfalls.push({
        modality: type, blockIndex, wavelengthProblem,
        unsupportedZones: [], unresolvedZones: [], sockets: [], unlistedSockets: [], coverage: [],
      });
      continue;
    }

    // Patient-specific target: no predefined zone can be correct, so the
    // protocol stays blocked until an operator supplies sockets.
    if (isClinicianSelected(modality)) {
      clinicianTargeted.push(type);
      const chosen = targeting?.get(type) ?? [];
      if (chosen.length === 0) {
        requiresTargeting.push(type);
        continue;
      }
      const coverage = coverageForSockets(`Clinician selection`, chosen, requirement, inventory);
      if (!isFullyCovered(coverage)) {
        shortfalls.push({
          modality: type,
          blockIndex,
          unsupportedZones: coverage.satisfied.length === 0 ? [coverage.zoneName] : [],
          unresolvedZones: [],
          coverage: [coverage],
          sockets: coverage.missing.map(id => shortfallFor(id, requirement, inventory)),
          unlistedSockets: coverage.invalid,
        });
      }
      continue;
    }

    const { zones, unresolved, namesSockets } = targetZones(modality, namespace);
    const coverage = zones.map(z => zoneCoverageFor(z, type, inventory, requirement));

    const unsupportedZones = coverage.filter(c => c.satisfied.length === 0).map(c => c.zoneName);

    const covered = namesSockets ? coverage.every(isFullyCovered) : unsupportedZones.length === 0;
    if (unresolved.length === 0 && covered) {
      continue;
    }

    // Report sockets from the zones that fail outright, plus the gaps in
    // partially-covered zones — those are exactly the sockets to re-fit.
    const blockingSockets = coverage.flatMap(c => c.missing);

    shortfalls.push({
      modality: type,
      blockIndex,
      unsupportedZones,
      unresolvedZones: unresolved,
      coverage,
      sockets: unionSockets(blockingSockets).map(id =>
        shortfallFor(id, requirement, inventory),
      ),
      unlistedSockets: namesSockets ? [...new Set(coverage.flatMap(c => c.invalid))] : [],
    });
  }

  // Every shortfall blocks: one is recorded only for a block that cannot run.
  const eligible = shortfalls.length === 0 && requiresTargeting.length === 0;

  return {
    eligible,
    requiresTargeting,
    clinicianTargeted,
    shortfalls,
    summary:
      requiresTargeting.length > 0
        ? targetingSummary(requiresTargeting)
        : eligible ? '' : summarize(shortfalls),
  };
}

/** True when every socket asked for is on this helmet and satisfied, and there is at least one. */
function isFullyCovered(c: NPZoneCoverage): boolean {
  return c.satisfied.length > 0 && c.missing.length === 0 && c.invalid.length === 0;
}

/** True when this modality defers its target to the operator. */
function isClinicianSelected(modality: NPProtocolModality): boolean {
  return (modality.modalityParams.params as { zones?: string }).zones === 'clinician_selected';
}

/** Coverage over an explicit socket list rather than a named zone. */
function coverageForSockets(
  label: string,
  sockets: readonly number[],
  requirement: NPModalityRequirement,
  inventory: NPHelmetInventory,
): NPZoneCoverage {
  const satisfied: number[] = [];
  const missing: number[] = [];

  // Operator selections arrive straight from the picker and may repeat a socket;
  // canonicalising first keeps the coverage denominator honest (a site chosen
  // twice is one site) and routes bad ids to `invalid` the same way zone parsing
  // does.
  const canonical = toSocketSet(sockets);
  const invalid = canonical.invalid
    .map(e => Number(e.raw))
    .filter(n => Number.isFinite(n));

  for (const socketId of canonical.sockets) {
    if (inventory.at(socketId) === undefined) {
      invalid.push(socketId);
      continue;
    }
    const ok = requirement.requires.every(group => inventory.satisfies(socketId, group));
    (ok ? satisfied : missing).push(socketId);
  }
  return makeCoverage(label, satisfied, missing, invalid);
}

function targetingSummary(modalities: NPModalityTypeId[]): string {
  const names = modalities.join(', ');
  return t('WEB_ELIG_TARGETING_REQUIRED', { 0: names });
}

function summarize(blocking: NPModalityShortfall[]): string {
  // A wavelength nothing can deliver outranks a socket shortfall: re-fitting
  // modules cannot fix it, so leading with "N sockets need re-fitting" would
  // send the operator to the parts drawer for nothing.
  const wl = blocking.find(s => s.wavelengthProblem)?.wavelengthProblem;
  if (wl) {
    return wl.reason !== 'unmapped'
      ? t('WEB_ELIG_WAVELENGTH_INVALID', { 0: wl.value })
      : t('WEB_ELIG_WAVELENGTH_UNMAPPED', { 0: wl.value, 1: wl.rulesName });
  }

  const first = blocking[0];

  if (first.unresolvedZones.length > 0) {
    return t('WEB_ELIG_ZONE_UNDEFINED', { 0: first.unresolvedZones[0] });
  }

  // Like a wavelength nothing delivers, a socket this helmet does not list cannot
  // be fixed by re-fitting, so it is stated ahead of the sockets that can be.
  const unlisted = [...new Set(blocking.flatMap(s => s.unlistedSockets))];
  if (unlisted.length > 0) {
    const shown = unlisted.slice(0, 4).join(', ');
    const rest = unlisted.length > 4 ? t('WEB_ELIG_MORE_ZONES', { 0: unlisted.length - 4 }) : '';
    return tPlural('WEB_ELIG_SOCKET_UNLISTED', unlisted.length, { 1: shown, 2: rest });
  }

  const socketCount = unionSockets(
    ...blocking.map(s => s.sockets.map(x => x.socketId)),
  ).length;
  // A zone with no compatible module at all is named ahead of a partly covered
  // one, and each has its own wording: "no compatible module" is untrue of a zone
  // where some sockets are satisfied.
  const partlyCovered = first.unsupportedZones.length === 0;
  const zones = partlyCovered
    ? first.coverage.filter(c => c.missing.length > 0).map(c => c.zoneName)
    : first.unsupportedZones;
  const zoneList = zones.slice(0, 2).join(', ');
  const more = zones.length > 2
    ? t('WEB_ELIG_MORE_ZONES', { 0: zones.length - 2 })
    : '';

  // tPlural supplies {0} = the count; the generators map {0} to the plural
  // argument (%lld on Apple, %d on Android), so the count must be {0} here.
  return partlyCovered
    ? tPlural('WEB_ELIG_PARTLY_COVERED', socketCount, { 1: zoneList, 2: more })
    : tPlural('WEB_ELIG_NO_MODULE', socketCount, { 1: zoneList, 2: more });
}

/** Convenience wrapper for a library entry of either kind. */
export function evaluateEntry(
  entry: NPProtocolEntry,
  inventory: NPHelmetInventory | null,
  namespace: ReadonlyMap<string, NPZoneDefinition>,
  rules: NPWavelengthRules = DEFAULT_WAVELENGTH_RULES,
): NPEligibility {
  if (!inventory) {
    return {
      eligible: false, requiresTargeting: [], clinicianTargeted: [],
      shortfalls: [], summary: t('WEB_PRESET_NONE'),
    };
  }
  if (entry.kind === 'single') {
    return evaluateProtocol(entry.protocol, inventory, namespace, undefined, rules);
  }

  // A composite is eligible when every layer it references is eligible. Layers
  // name protocols, so this is resolved by the caller passing single protocols;
  // with no resolver available here the composite is treated as eligible and the
  // per-layer check happens when the layer is expanded.
  return {
    eligible: true, requiresTargeting: [], clinicianTargeted: [],
    shortfalls: [], summary: '',
  };
}

/** Human-readable "Socket 34: fitted ZM-EEG, needs 660nm LED + 808nm LED — fit ZM-PBM-DUAL". */
export function describeShortfall(s: NPSocketShortfall): string {
  const needs = s.missingElements
    .map(group => group.map(e => (ELEMENT_TYPE_LABEL[e] ? t(ELEMENT_TYPE_LABEL[e]) : e)).join(t('WEB_JOIN_OR')))
    .join(t('WEB_JOIN_AND'));
  const fitted = s.fitted
    ? t('WEB_SHORTFALL_FITTED', { 0: s.fitted })
    : t('WEB_SHORTFALL_EMPTY');
  const fix = s.candidateModules.length > 0
    ? t('WEB_SHORTFALL_FIX', { 0: s.candidateModules.join(t('WEB_JOIN_OR')) })
    : '';
  return t('WEB_SHORTFALL_LINE', { 0: s.socketId, 1: fitted, 2: needs, 3: fix });
}

export { modulesProviding };
