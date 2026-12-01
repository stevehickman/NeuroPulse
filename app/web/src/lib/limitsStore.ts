import {
  NPLimitsSet,
  NPLimitSourceMap,
  NPIndividualProfile,
  LimitLevel,
  profileNotesFit,
  storedProfile,
  resolveLimitsWithSources,
  UNLIMITED_LIMITS,
} from '../../../../common/types/limits';
import { parseNPPSLimits } from '../../../../common/lib/nppsParser';
import { serializeNPPSLimits, shareNPPSLimits } from '../../../../common/lib/nppsSerializer';
import { appStorage } from './appStorage';
import { sealFile } from './sealedFile';
import type { BundleKeyMethod } from '../../../../common/lib/bundleKey';

// ─── Storage keys ──────────────────────────────────────────────────────────────

const STORAGE_KEY_GLOBAL = 'np_global_limits';
const STORAGE_KEY_HELMET = 'np_helmet_limits';
const STORAGE_KEY_INDIVIDUAL = 'np_individual_limits';
const STORAGE_KEY_PROFILES = 'np_profiles';
const STORAGE_KEY_ACTIVE_PROFILE = 'np_active_profile_id';
const STORAGE_KEY_ACTIVE_HELMET = 'np_active_helmet_id';

/**
 * A new limits set is named for its level, never after the helmet it is for or the person it belongs to: the name is the
 * sender's own words in the share form (SWR-WO-07 (d)), so a default that held the serial or a person's name would
 * travel in every file given to someone else (SWR-WO-07 (g), NP-PRIV-ANALYSIS-006 F-07).
 */
const LEVEL_NAMES: Record<LimitLevel, string> = {
  global: 'Global Limits',
  helmet: 'Helmet Limits',
  individual: 'Individual Limits',
};

export function newLimitsSet(level: LimitLevel): NPLimitsSet {
  const now = new Date().toISOString();
  return { id: crypto.randomUUID(), name: LEVEL_NAMES[level], description: '', createdAt: now, modifiedAt: now, level };
}

/**
 * A downloaded limits file is named for its level, so the filename holds no serial or person whatever the set is called
 * (SWR-WO-07 (g)). It ends `.npbk`, not `.npps`, because the download is sealed (REQ-SW03-18 (d)).
 */
export function limitsFileName(limits: NPLimitsSet): string {
  return `${limits.level}-limits.npbk`;
}

function parseLimitsFromNPPS(text: string): NPLimitsSet | null {
  try {
    return parseNPPSLimits(text);
  } catch {
    return null;
  }
}

// ─── LimitsStore ───────────────────────────────────────────────────────────────

class LimitsStore extends EventTarget {
  private _globalLimits: NPLimitsSet | undefined = undefined;
  private _helmetLimits: Map<string, NPLimitsSet> = new Map();
  private _individualLimits: Map<string, NPLimitsSet> = new Map();
  private _profiles: NPIndividualProfile[] = [];
  private _activeProfileId: string | undefined = undefined;
  private _activeHelmetSerial: string | undefined = undefined;

  constructor() {
    super();
    this.load();
  }

  // ─── Getters ────────────────────────────────────────────────────────────────

  get globalLimits(): NPLimitsSet | undefined {
    return this._globalLimits;
  }

  get helmetLimits(): ReadonlyMap<string, NPLimitsSet> {
    return this._helmetLimits;
  }

  get individualLimits(): ReadonlyMap<string, NPLimitsSet> {
    return this._individualLimits;
  }

  get profiles(): readonly NPIndividualProfile[] {
    return this._profiles;
  }

  get activeProfileId(): string | undefined {
    return this._activeProfileId;
  }

  get activeHelmetSerial(): string | undefined {
    return this._activeHelmetSerial;
  }

  get activeProfile(): NPIndividualProfile | undefined {
    return this._profiles.find(p => p.id === this._activeProfileId);
  }

  get activeHelmetLimits(): NPLimitsSet | undefined {
    return this._activeHelmetSerial
      ? this._helmetLimits.get(this._activeHelmetSerial)
      : undefined;
  }

  get activeIndividualLimits(): NPLimitsSet | undefined {
    return this._activeProfileId
      ? this._individualLimits.get(this._activeProfileId)
      : undefined;
  }

  /**
   * The fully resolved limits for the current active context.
   * Applies: individual ?? helmet ?? global for each field.
   */
  get resolvedLimits(): NPLimitsSet {
    return this.resolve().limits;
  }

  /** The resolved limits and which tier each came from (the validator attributes each configured limit by it). */
  resolve(): { limits: NPLimitsSet; sources: NPLimitSourceMap } {
    return resolveLimitsWithSources(
      this._globalLimits,
      this.activeHelmetLimits,
      this.activeIndividualLimits
    );
  }

  // ─── Mutation ────────────────────────────────────────────────────────────────

  saveGlobalLimits(limits: NPLimitsSet): void {
    this._globalLimits = { ...limits, level: 'global', modifiedAt: new Date().toISOString() };
    this.persist();
    this.emit();
  }

  clearGlobalLimits(): void {
    this._globalLimits = undefined;
    this.persist();
    this.emit();
  }

  saveHelmetLimits(limits: NPLimitsSet, helmetId: string): void {
    this._helmetLimits.set(helmetId, {
      ...limits,
      level: 'helmet',
      helmetId,
      modifiedAt: new Date().toISOString(),
    });
    this.persist();
    this.emit();
  }

  deleteHelmetLimits(helmetId: string): void {
    this._helmetLimits.delete(helmetId);
    if (this._activeHelmetSerial === helmetId) this._activeHelmetSerial = undefined;
    this.persist();
    this.emit();
  }

  saveIndividualLimits(limits: NPLimitsSet, profileId: string): void {
    this._individualLimits.set(profileId, {
      ...limits,
      level: 'individual',
      individualId: profileId,
      modifiedAt: new Date().toISOString(),
    });
    this.persist();
    this.emit();
  }

  /**
   * Keep `profile`. A note over the bound is refused (false) and nothing changes; a field a profile does not have is not
   * kept (REQ-SW03-32).
   */
  saveProfile(input: NPIndividualProfile): boolean {
    if (!profileNotesFit(input.notes)) return false;
    const profile = storedProfile(input);
    if (!profile) return false;
    const idx = this._profiles.findIndex(p => p.id === profile.id);
    // The tag state is never set by an edit: the profile keeps the one it has (REQ-FAULTMSG-01).
    const { activeUserTag: _ignored, ...edited } = profile;
    if (idx >= 0) {
      const kept = this._profiles[idx].activeUserTag;
      this._profiles[idx] = kept ? { ...edited, activeUserTag: kept } : edited;
    } else {
      this._profiles.push(edited);
    }
    this.persist();
    this.emit();
    return true;
  }

  deleteProfile(id: string): void {
    this._profiles = this._profiles.filter(p => p.id !== id);
    this._individualLimits.delete(id);
    if (this._activeProfileId === id) this._activeProfileId = undefined;
    this.persist();
    this.emit();
  }

  setActiveProfile(id: string | undefined): void {
    this._activeProfileId = id;
    this.persist();
    this.emit();
  }

  setActiveHelmet(serial: string | undefined): void {
    this._activeHelmetSerial = serial;
    this.persist();
    this.emit();
  }

  // ─── NPPS import/export ──────────────────────────────────────────────────────

  exportLimitsAsNPPS(limits: NPLimitsSet): string {
    return serializeNPPSLimits(limits);
  }

  importLimitsFromNPPS(text: string): NPLimitsSet {
    const result = parseLimitsFromNPPS(text);
    if (!result) throw new Error('No limits block found in script');
    return result;
  }

  /** `limits` as a file for someone else (SWR-WO-07): its level, with no helmet serial or individual id. */
  shareLimitsAsNPPS(limits: NPLimitsSet): string {
    return shareNPPSLimits(limits);
  }

  /**
   * A downloaded limits file: the share form (SWR-WO-07), sealed under `secret` (from bundleKey.ts for `method`) so a copy
   * in a downloads folder, a synced folder or an email says nothing about the person (REQ-SW03-18 (d), OI-PRIV-79). The
   * editor's text stays the full form. The secret stays the caller's to overwrite.
   */
  sealedLimitsFile(limits: NPLimitsSet, secret: Uint8Array, method: BundleKeyMethod): string {
    return sealFile('limitsProfiles', this.shareLimitsAsNPPS(limits), secret, method);
  }

  downloadSealedLimitsFile(limits: NPLimitsSet, secret: Uint8Array, method: BundleKeyMethod): void {
    const blob = new Blob([this.sealedLimitsFile(limits, secret, method)], { type: 'text/plain' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = limitsFileName(limits);
    a.click();
    URL.revokeObjectURL(url);
  }

  /**
   * Returns a human-readable description of the current active resolution chain.
   * e.g. "Individual (Alice) → Helmet (NP-001) → Global"
   */
  get resolutionChainDescription(): string {
    const parts: string[] = [];
    if (this.activeProfile) parts.push(`Individual (${this.activeProfile.name})`);
    if (this._activeHelmetSerial) parts.push(`Helmet (${this._activeHelmetSerial})`);
    if (this._globalLimits) parts.push('Global');
    if (parts.length === 0) return 'No limits configured — hardware limits only';
    return parts.join(' → ');
  }

  // ─── Private ─────────────────────────────────────────────────────────────────

  private emit(): void {
    this.dispatchEvent(new Event('change'));
  }

  private persist(): void {
    try {
      if (this._globalLimits) {
        appStorage.setItem(STORAGE_KEY_GLOBAL, JSON.stringify(this._globalLimits));
      } else {
        appStorage.removeItem(STORAGE_KEY_GLOBAL);
      }

      appStorage.setItem(
        STORAGE_KEY_HELMET,
        JSON.stringify(Object.fromEntries(this._helmetLimits))
      );
      appStorage.setItem(
        STORAGE_KEY_INDIVIDUAL,
        JSON.stringify(Object.fromEntries(this._individualLimits))
      );
      appStorage.setItem(STORAGE_KEY_PROFILES, JSON.stringify(this._profiles));

      if (this._activeProfileId) {
        appStorage.setItem(STORAGE_KEY_ACTIVE_PROFILE, this._activeProfileId);
      } else {
        appStorage.removeItem(STORAGE_KEY_ACTIVE_PROFILE);
      }

      if (this._activeHelmetSerial) {
        appStorage.setItem(STORAGE_KEY_ACTIVE_HELMET, this._activeHelmetSerial);
      } else {
        appStorage.removeItem(STORAGE_KEY_ACTIVE_HELMET);
      }
    } catch (e) {
      console.warn('LimitsStore persist failed:', e);
    }
  }

  private load(): void {
    try {
      const g = appStorage.getItem(STORAGE_KEY_GLOBAL);
      if (g) this._globalLimits = JSON.parse(g) as NPLimitsSet;

      const h = appStorage.getItem(STORAGE_KEY_HELMET);
      if (h) {
        const obj = JSON.parse(h) as Record<string, NPLimitsSet>;
        this._helmetLimits = new Map(Object.entries(obj));
      }

      const ind = appStorage.getItem(STORAGE_KEY_INDIVIDUAL);
      if (ind) {
        const obj = JSON.parse(ind) as Record<string, NPLimitsSet>;
        this._individualLimits = new Map(Object.entries(obj));
      }

      const p = appStorage.getItem(STORAGE_KEY_PROFILES);
      if (p) this._profiles = (JSON.parse(p) as unknown[]).map(storedProfile).filter((x): x is NPIndividualProfile => x !== null);

      const ap = appStorage.getItem(STORAGE_KEY_ACTIVE_PROFILE);
      this._activeProfileId = ap ?? undefined;

      const ah = appStorage.getItem(STORAGE_KEY_ACTIVE_HELMET);
      this._activeHelmetSerial = ah ?? undefined;
    } catch (e) {
      console.warn('LimitsStore load failed:', e);
    }
  }
}

// ─── Singleton export ──────────────────────────────────────────────────────────

export const limitsStore = new LimitsStore();

// Re-export for convenience
export { UNLIMITED_LIMITS };
