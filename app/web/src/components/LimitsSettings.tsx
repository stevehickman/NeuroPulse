import { useState, useEffect } from 'react';
import { t } from '../../../../common/lib/i18n';
import {
  NPLimitsSet,
  NPIndividualProfile,
} from '../../../../common/types/limits';
import { shareNPPSLimits } from '../../../../common/lib/nppsSerializer';
import { parseNPPSLimits } from '../../../../common/lib/nppsParser';
import { limitsStore, newLimitsSet } from '../lib/limitsStore';
import { NPHardwareLimits, ProfileLimits } from '../../../../common/lib/constants.generated';
import { LIMIT_BOUNDS, limitsOutOfRange } from '../lib/paramBounds';
import type { ParamBound } from '../lib/paramBounds';
import { RangeEditor } from './ParamInputs';
import { SealDialog } from './SealDialog';
import { openSealedFile, sealedFileMethod } from '../lib/sealedFile';
import type { BundleKeyMethod } from '../../../../common/lib/bundleKey';

// ─── Props ─────────────────────────────────────────────────────────────────────

interface LimitsSettingsProps {
  onClose: () => void;
}

// ─── Tabs ─────────────────────────────────────────────────────────────────────

type SettingsTab = 'global' | 'helmet' | 'individual';

// ─── Main Component ───────────────────────────────────────────────────────────

export function LimitsSettings({ onClose }: LimitsSettingsProps) {
  const [tab, setTab] = useState<SettingsTab>('global');
  const [, setVersion] = useState(0);

  // Subscribe to store changes
  useEffect(() => {
    const handler = () => setVersion(v => v + 1);
    limitsStore.addEventListener('change', handler);
    return () => limitsStore.removeEventListener('change', handler);
  }, []);

  // Editor modal state
  const [editingLimits, setEditingLimits] = useState<NPLimitsSet | null>(null);
  const [editingContext, setEditingContext] = useState<
    | { type: 'global' }
    | { type: 'helmet'; helmetId: string }
    | { type: 'individual'; profileId: string }
    | null
  >(null);

  // Profile modal state
  const [showNewProfile, setShowNewProfile] = useState(false);
  const [profileName, setProfileName] = useState('');
  const [profileNotes, setProfileNotes] = useState('');

  // New helmet state
  const [showNewHelmet, setShowNewHelmet] = useState(false);
  const [newHelmetSerial, setNewHelmetSerial] = useState('');

  // A limits download is sealed under a code or passphrase, and a sealed file asks for it when opened (REQ-SW03-18 (d)).
  const [sealingLimits, setSealingLimits] = useState<NPLimitsSet | null>(null);
  const [openingLimits, setOpeningLimits] = useState<{ text: string; method: BundleKeyMethod } | null>(null);

  // Delete confirmation
  const [confirmDelete, setConfirmDelete] = useState<{
    message: string;
    onConfirm: () => void;
  } | null>(null);

  function openGlobalEditor() {
    setEditingLimits(limitsStore.globalLimits ?? newLimitsSet('global'));
    setEditingContext({ type: 'global' });
  }

  function openHelmetEditor(helmetId: string) {
    const existing = limitsStore.helmetLimits.get(helmetId);
    setEditingLimits(existing ?? newLimitsSet('helmet'));
    setEditingContext({ type: 'helmet', helmetId });
  }

  function openIndividualEditor(profileId: string) {
    const existing = limitsStore.individualLimits.get(profileId);
    setEditingLimits(existing ?? newLimitsSet('individual'));
    setEditingContext({ type: 'individual', profileId });
  }

  function saveEditing(updated: NPLimitsSet) {
    if (!editingContext) return;
    if (editingContext.type === 'global') {
      limitsStore.saveGlobalLimits(updated);
    } else if (editingContext.type === 'helmet') {
      limitsStore.saveHelmetLimits(updated, editingContext.helmetId);
    } else if (editingContext.type === 'individual') {
      limitsStore.saveIndividualLimits(updated, editingContext.profileId);
    }
    setEditingLimits(null);
    setEditingContext(null);
  }

  function handleSaveProfile() {
    if (!profileName.trim()) return;
    const profile: NPIndividualProfile = {
      id: crypto.randomUUID(),
      name: profileName.trim(),
      notes: profileNotes.trim(),
    };
    if (!limitsStore.saveProfile(profile)) return;
    setShowNewProfile(false);
    setProfileName('');
    setProfileNotes('');
  }

  function handleAddHelmet() {
    const serial = newHelmetSerial.trim();
    if (!serial) return;
    limitsStore.saveHelmetLimits(newLimitsSet('helmet'), serial);
    setShowNewHelmet(false);
    setNewHelmetSerial('');
  }

  function handleDeleteProfile(id: string, name: string) {
    setConfirmDelete({
      message: `Delete profile "${name}"? This will also remove their individual limits. This cannot be undone.`,
      onConfirm: () => {
        limitsStore.deleteProfile(id);
        setConfirmDelete(null);
      },
    });
  }

  function handleDeleteHelmet(helmetId: string) {
    setConfirmDelete({
      message: `Remove limits configuration for helmet "${helmetId}"?`,
      onConfirm: () => {
        limitsStore.deleteHelmetLimits(helmetId);
        setConfirmDelete(null);
      },
    });
  }

  const chain = limitsStore.resolutionChainDescription;

  // An imported limits set replaces the global limits, once its values are inside the hardware bounds.
  function importGlobal(npps: string) {
    try {
      const imported = limitsStore.importLimitsFromNPPS(npps);
      const bad = limitsOutOfRange(imported);
      if (bad.length > 0) {
        alert(t('WEB_IMPORT_FAILED', { 0: t('WEB_LIMITS_OUT_OF_RANGE_LIST', { 0: bad.join(', ') }) }));
        return;
      }
      limitsStore.saveGlobalLimits(imported);
    } catch (e) {
      alert(t('WEB_IMPORT_FAILED', { 0: (e as Error).message }));
    }
  }

  const sealDialogs = (
    <>
      {sealingLimits && (
        <SealDialog
          mode="seal"
          onSeal={(secret, method) => limitsStore.downloadSealedLimitsFile(sealingLimits, secret, method)}
          onClose={() => setSealingLimits(null)}
        />
      )}
      {openingLimits && (
        <SealDialog
          mode="open"
          method={openingLimits.method}
          onOpen={(secret) => {
            const r = openSealedFile('limitsProfiles', openingLimits.text, secret);
            if (!r.ok) return r.reason;
            importGlobal(r.npps);
            return null;
          }}
          onClose={() => setOpeningLimits(null)}
        />
      )}
    </>
  );

  // If editing, show the editor
  if (editingLimits && editingContext) {
    return (
      <div className="modal-overlay">
        <div
          className="modal"
          style={{ width: '90vw', maxWidth: 820, maxHeight: '90vh', overflow: 'hidden', display: 'flex', flexDirection: 'column' }}
          onClick={e => e.stopPropagation()}
        >
          <div className="modal-header">
            <span className="modal-title">Edit Limits — {editingLimits.name}</span>
            <button className="modal-close" onClick={() => { setEditingLimits(null); setEditingContext(null); }}>×</button>
          </div>
          <LimitsEditor
            initial={editingLimits}
            onSave={saveEditing}
            onCancel={() => { setEditingLimits(null); setEditingContext(null); }}
            onExport={l => setSealingLimits(l)}
          />
        </div>
        {sealDialogs}
      </div>
    );
  }

  return (
    <div className="modal-overlay" onClick={onClose}>
      <div
        className="modal"
        style={{ width: '80vw', maxWidth: 700, maxHeight: '85vh', overflow: 'hidden', display: 'flex', flexDirection: 'column' }}
        onClick={e => e.stopPropagation()}
      >
        <div className="modal-header">
          <span className="modal-title">{t('UI_LIMITS_TITLE')}</span>
          <button className="modal-close" onClick={onClose}>×</button>
        </div>

        {/* Active resolution chain banner */}
        <div style={{
          padding: '8px 20px',
          background: 'var(--bg-secondary)',
          borderBottom: '1px solid var(--border)',
          fontSize: 12,
          color: 'var(--text-secondary)',
        }}>
          <span style={{ color: 'var(--text-muted)' }}>{t('WEB_LIMITS_ACTIVE_PREFIX')}</span>
          <span style={{ color: 'var(--accent)' }}>{chain}</span>
        </div>

        {/* Tab bar */}
        <div style={{ display: 'flex', borderBottom: '1px solid var(--border)', background: 'var(--bg-secondary)' }}>
          {(['global', 'helmet', 'individual'] as SettingsTab[]).map(id => (
            <button
              key={id}
              onClick={() => setTab(id)}
              style={{
                padding: '10px 20px',
                background: 'none',
                border: 'none',
                borderBottom: tab === id ? '2px solid var(--accent)' : '2px solid transparent',
                color: tab === id ? 'var(--accent)' : 'var(--text-secondary)',
                cursor: 'pointer',
                fontSize: 13,
                fontWeight: tab === id ? 600 : 400,
                textTransform: 'capitalize',
              }}
            >
              {id === 'global'
                ? t('WEB_TAB_GLOBAL')
                : id === 'helmet'
                  ? t('WEB_TAB_HELMET')
                  : t('WEB_TAB_INDIVIDUAL')}
            </button>
          ))}
        </div>

        {/* Tab content */}
        <div style={{ flex: 1, overflow: 'auto', padding: 20 }}>
          {tab === 'global' && (
            <GlobalTab
              onEdit={openGlobalEditor}
              onImport={() => {
                const input = document.createElement('input');
                input.type = 'file';
                input.accept = '.npbk,.npps,.txt';
                input.onchange = async () => {
                  const file = input.files?.[0];
                  if (!file) return;
                  const text = await file.text();
                  const sealed = sealedFileMethod(text);
                  // A plain .npps file (one written by hand, or an earlier build's download) opens as before.
                  if (sealed === null) importGlobal(text);
                  else if ('refused' in sealed) alert(t(sealed.refused === 'newer_version' ? 'WEB_SEALED_NEWER_VERSION' : 'WEB_SEALED_UNREADABLE'));
                  else setOpeningLimits({ text, method: sealed.method });
                };
                input.click();
              }}
              onExport={() => {
                const g = limitsStore.globalLimits;
                if (g) setSealingLimits(g);
              }}
              onClear={() => limitsStore.clearGlobalLimits()}
            />
          )}

          {tab === 'helmet' && (
            <HelmetTab
              helmetLimits={limitsStore.helmetLimits}
              activeHelmet={limitsStore.activeHelmetSerial}
              showNewHelmet={showNewHelmet}
              newHelmetSerial={newHelmetSerial}
              onSetActive={s => limitsStore.setActiveHelmet(s === limitsStore.activeHelmetSerial ? undefined : s)}
              onEdit={openHelmetEditor}
              onDelete={handleDeleteHelmet}
              onShowNew={() => setShowNewHelmet(true)}
              onCancelNew={() => { setShowNewHelmet(false); setNewHelmetSerial(''); }}
              onSerialChange={setNewHelmetSerial}
              onAddHelmet={handleAddHelmet}
            />
          )}

          {tab === 'individual' && (
            <IndividualTab
              profiles={limitsStore.profiles}
              individualLimits={limitsStore.individualLimits}
              activeProfileId={limitsStore.activeProfileId}
              showNewProfile={showNewProfile}
              profileName={profileName}
              profileNotes={profileNotes}
              onSetActive={id => limitsStore.setActiveProfile(id === limitsStore.activeProfileId ? undefined : id)}
              onEditLimits={openIndividualEditor}
              onDelete={handleDeleteProfile}
              onShowNew={() => setShowNewProfile(true)}
              onCancelNew={() => { setShowNewProfile(false); setProfileName(''); setProfileNotes(''); }}
              onNameChange={setProfileName}
              onNotesChange={setProfileNotes}
              onSaveProfile={handleSaveProfile}
            />
          )}
        </div>

        {sealDialogs}

        {confirmDelete && (
          <div className="modal-overlay" onClick={() => setConfirmDelete(null)}>
            <div className="modal confirm-dialog" onClick={e => e.stopPropagation()}>
              <div className="modal-header">
                <span className="modal-title">{t('WEB_CONFIRM_TITLE')}</span>
                <button className="modal-close" onClick={() => setConfirmDelete(null)}>×</button>
              </div>
              <div className="modal-body">{confirmDelete.message}</div>
              <div className="modal-footer">
                <button className="btn btn-secondary" onClick={() => setConfirmDelete(null)}>
                  {t('COMMON_CANCEL')}
                </button>
                <button className="btn btn-danger" onClick={confirmDelete.onConfirm}>
                  {t('UI_DELETE')}
                </button>
              </div>
            </div>
          </div>
        )}
      </div>
    </div>
  );
}

// ─── Global Tab ───────────────────────────────────────────────────────────────

function GlobalTab({
  onEdit,
  onImport,
  onExport,
  onClear,
}: {
  onEdit: () => void;
  onImport: () => void;
  onExport: () => void;
  onClear: () => void;
}) {
  const g = limitsStore.globalLimits;

  return (
    <div>
      <div style={{ marginBottom: 16 }}>
        <div style={{ fontSize: 13, color: 'var(--text-secondary)', marginBottom: 12 }}>
          {t('WEB_GLOBAL_LIMITS_DESC')}
        </div>
        <div style={{ display: 'flex', gap: 8, flexWrap: 'wrap' }}>
          <button className="btn btn-primary" onClick={onEdit}>{t('UI_EDIT_GLOBAL_LIMITS')}</button>
          <button className="btn btn-secondary" onClick={onImport}>{t('WEB_IMPORT_NPPS')}</button>
          {g && (
            <>
              <button className="btn btn-secondary" onClick={onExport}>{t('WEB_EXPORT_NPPS')}</button>
              <button className="btn btn-danger" onClick={onClear}>{t('WEB_CLEAR')}</button>
            </>
          )}
        </div>
      </div>

      {!g ? (
        <div style={{
          padding: '24px',
          textAlign: 'center',
          color: 'var(--text-muted)',
          border: '1px dashed var(--border)',
          borderRadius: 8,
        }}>
          {t('WEB_NO_GLOBAL_LIMITS')}
        </div>
      ) : (
        <div>
          <div style={{ fontWeight: 600, marginBottom: 8, fontSize: 13 }}>{g.name}</div>
          {g.description && (
            <div style={{ fontSize: 12, color: 'var(--text-secondary)', marginBottom: 8 }}>{g.description}</div>
          )}
          <LimitsSummary limits={g} />
        </div>
      )}
    </div>
  );
}

// ─── Helmet Tab ───────────────────────────────────────────────────────────────

function HelmetTab({
  helmetLimits,
  activeHelmet,
  showNewHelmet,
  newHelmetSerial,
  onSetActive,
  onEdit,
  onDelete,
  onShowNew,
  onCancelNew,
  onSerialChange,
  onAddHelmet,
}: {
  helmetLimits: ReadonlyMap<string, NPLimitsSet>;
  activeHelmet: string | undefined;
  showNewHelmet: boolean;
  newHelmetSerial: string;
  onSetActive: (s: string) => void;
  onEdit: (s: string) => void;
  onDelete: (s: string) => void;
  onShowNew: () => void;
  onCancelNew: () => void;
  onSerialChange: (s: string) => void;
  onAddHelmet: () => void;
}) {
  const helmets = Array.from(helmetLimits.entries());

  return (
    <div>
      <div style={{ fontSize: 13, color: 'var(--text-secondary)', marginBottom: 12 }}>
        {t('WEB_HELMET_LIMITS_DESC')}
      </div>
      <button className="btn btn-primary" style={{ marginBottom: 16 }} onClick={onShowNew}>
        {t('WEB_ADD_HELMET')}
      </button>

      {showNewHelmet && (
        <div style={{
          padding: 12,
          background: 'var(--bg-secondary)',
          border: '1px solid var(--border)',
          borderRadius: 6,
          marginBottom: 16,
          display: 'flex',
          gap: 8,
          alignItems: 'center',
        }}>
          <input
            type="text"
            placeholder={t('WEB_HELMET_SERIAL_PLACEHOLDER')}
            value={newHelmetSerial}
            onChange={e => onSerialChange(e.target.value)}
            onKeyDown={e => { if (e.key === 'Enter') onAddHelmet(); if (e.key === 'Escape') onCancelNew(); }}
            style={{
              flex: 1,
              background: 'var(--bg-input)',
              border: '1px solid var(--border)',
              borderRadius: 4,
              color: 'var(--text-primary)',
              padding: '6px 10px',
              fontSize: 13,
              outline: 'none',
            }}
            autoFocus
          />
          <button className="btn btn-primary btn-sm" onClick={onAddHelmet}>{t('UI_ADD')}</button>
          <button className="btn btn-secondary btn-sm" onClick={onCancelNew}>{t('COMMON_CANCEL')}</button>
        </div>
      )}

      {helmets.length === 0 && !showNewHelmet && (
        <div style={{
          padding: '24px',
          textAlign: 'center',
          color: 'var(--text-muted)',
          border: '1px dashed var(--border)',
          borderRadius: 8,
        }}>
          {t('WEB_NO_HELMET_LIMITS')}
        </div>
      )}

      {helmets.map(([serial, limits]) => (
        <div
          key={serial}
          style={{
            padding: 12,
            background: activeHelmet === serial ? 'var(--bg-hover)' : 'var(--bg-secondary)',
            border: `1px solid ${activeHelmet === serial ? 'var(--accent)' : 'var(--border)'}`,
            borderRadius: 6,
            marginBottom: 8,
          }}
        >
          <div style={{ display: 'flex', alignItems: 'center', gap: 8, marginBottom: 8 }}>
            <span style={{ fontWeight: 600, fontSize: 13 }}>{serial}</span>
            {activeHelmet === serial && (
              <span style={{
                fontSize: 10,
                padding: '2px 6px',
                background: 'var(--accent)',
                color: '#000',
                borderRadius: 10,
                fontWeight: 700,
              }}>{t('WEB_ACTIVE')}</span>
            )}
            <div style={{ marginLeft: 'auto', display: 'flex', gap: 6 }}>
              <button
                className="btn btn-secondary btn-sm"
                onClick={() => onSetActive(serial)}
              >
                {activeHelmet === serial ? t('WEB_DEACTIVATE') : t('WEB_SET_ACTIVE')}
              </button>
              <button className="btn btn-secondary btn-sm" onClick={() => onEdit(serial)}>{t('UI_EDIT')}</button>
              <button className="btn btn-danger btn-sm" onClick={() => onDelete(serial)}>{t('WEB_REMOVE')}</button>
            </div>
          </div>
          <LimitsSummary limits={limits} />
        </div>
      ))}
    </div>
  );
}

// ─── Individual Tab ───────────────────────────────────────────────────────────

function IndividualTab({
  profiles,
  individualLimits,
  activeProfileId,
  showNewProfile,
  profileName,
  profileNotes,
  onSetActive,
  onEditLimits,
  onDelete,
  onShowNew,
  onCancelNew,
  onNameChange,
  onNotesChange,
  onSaveProfile,
}: {
  profiles: readonly NPIndividualProfile[];
  individualLimits: ReadonlyMap<string, NPLimitsSet>;
  activeProfileId: string | undefined;
  showNewProfile: boolean;
  profileName: string;
  profileNotes: string;
  onSetActive: (id: string) => void;
  onEditLimits: (profileId: string) => void;
  onDelete: (id: string, name: string) => void;
  onShowNew: () => void;
  onCancelNew: () => void;
  onNameChange: (s: string) => void;
  onNotesChange: (s: string) => void;
  onSaveProfile: () => void;
}) {
  // Active profile first
  const sorted = [...profiles].sort((a, b) => {
    if (a.id === activeProfileId) return -1;
    if (b.id === activeProfileId) return 1;
    return a.name.localeCompare(b.name);
  });

  return (
    <div>
      <div style={{ fontSize: 13, color: 'var(--text-secondary)', marginBottom: 12 }}>
        {t('WEB_INDIVIDUAL_LIMITS_DESC')}
      </div>
      <button className="btn btn-primary" style={{ marginBottom: 16 }} onClick={onShowNew}>
        {t('WEB_NEW_PROFILE_BUTTON')}
      </button>

      {showNewProfile && (
        <div style={{
          padding: 14,
          background: 'var(--bg-secondary)',
          border: '1px solid var(--border)',
          borderRadius: 6,
          marginBottom: 16,
        }}>
          <div style={{ fontWeight: 600, fontSize: 13, marginBottom: 10 }}>{t('WEB_NEW_PROFILE_TITLE')}</div>
          <div style={{ display: 'flex', flexDirection: 'column', gap: 8 }}>
            <input
              type="text"
              placeholder={t('WEB_PROFILE_NAME_PLACEHOLDER')}
              value={profileName}
              onChange={e => onNameChange(e.target.value)}
              style={INPUT_STYLE}
              autoFocus
            />
            <textarea
              placeholder={t('WEB_PROFILE_NOTES_PLACEHOLDER')}
              value={profileNotes}
              onChange={e => onNotesChange(e.target.value)}
              maxLength={ProfileLimits.PROFILE_NOTES_MAX_CHARS}
              rows={2}
              style={{ ...INPUT_STYLE, resize: 'vertical' }}
            />
            <div style={{ display: 'flex', gap: 8 }}>
              <button className="btn btn-primary btn-sm" onClick={onSaveProfile} disabled={!profileName.trim()}>
                {t('WEB_CREATE_PROFILE')}
              </button>
              <button className="btn btn-secondary btn-sm" onClick={onCancelNew}>{t('COMMON_CANCEL')}</button>
            </div>
          </div>
        </div>
      )}

      {profiles.length === 0 && !showNewProfile && (
        <div style={{
          padding: '24px',
          textAlign: 'center',
          color: 'var(--text-muted)',
          border: '1px dashed var(--border)',
          borderRadius: 8,
        }}>
          {t('WEB_NO_PROFILES')}
        </div>
      )}

      {sorted.map(profile => {
        const isActive = profile.id === activeProfileId;
        const hasLimits = individualLimits.has(profile.id);
        return (
          <div
            key={profile.id}
            style={{
              padding: 12,
              background: isActive ? 'var(--bg-hover)' : 'var(--bg-secondary)',
              border: `1px solid ${isActive ? 'var(--accent)' : 'var(--border)'}`,
              borderRadius: 6,
              marginBottom: 8,
            }}
          >
            <div style={{ display: 'flex', alignItems: 'center', gap: 8 }}>
              <span style={{ fontWeight: 600, fontSize: 13 }}>{profile.name}</span>
              {isActive && (
                <span style={{
                  fontSize: 10,
                  padding: '2px 6px',
                  background: 'var(--accent)',
                  color: '#000',
                  borderRadius: 10,
                  fontWeight: 700,
                }}>{t('WEB_ACTIVE')}</span>
              )}
              <div style={{ marginLeft: 'auto', display: 'flex', gap: 6 }}>
                <button className="btn btn-secondary btn-sm" onClick={() => onSetActive(profile.id)}>
                  {isActive ? t('WEB_DEACTIVATE') : t('WEB_SET_ACTIVE')}
                </button>
                <button className="btn btn-secondary btn-sm" onClick={() => onEditLimits(profile.id)}>
                  {hasLimits ? t('UI_EDIT_LIMITS') : t('WEB_ADD_LIMITS')}
                </button>
                <button className="btn btn-danger btn-sm" onClick={() => onDelete(profile.id, profile.name)}>
                  {t('UI_DELETE')}
                </button>
              </div>
            </div>
            {profile.notes && (
              <div style={{ fontSize: 11, color: 'var(--text-muted)', marginTop: 4 }}>{profile.notes}</div>
            )}
            {hasLimits && individualLimits.get(profile.id) && (
              <div style={{ marginTop: 8 }}>
                <LimitsSummary limits={individualLimits.get(profile.id)!} compact />
              </div>
            )}
          </div>
        );
      })}
    </div>
  );
}

// ─── LimitsSummary — compact read-only view ────────────────────────────────────

function LimitsSummary({ limits }: { limits: NPLimitsSet; compact?: boolean }) {
  const chips: string[] = [];

  if (limits.pbmTranscranial) {
    const l = limits.pbmTranscranial;
    if (l.maxIrradianceMWcm2 != null) chips.push(t('WEB_CHIP_PBM_IRRADIANCE', { 0: l.maxIrradianceMWcm2 }));
    if (l.maxFrequencyHz != null) chips.push(t('WEB_CHIP_PBM_FREQUENCY', { 0: l.maxFrequencyHz }));
    if (l.maxDutyCyclePercent != null) chips.push(t('WEB_CHIP_PBM_DUTY', { 0: l.maxDutyCyclePercent }));
  }
  if (limits.besTacs) {
    const l = limits.besTacs;
    if (l.maxIntensityMilliamps != null) chips.push(t('WEB_CHIP_BES_INTENSITY', { 0: l.maxIntensityMilliamps }));
    if (l.maxFrequencyHz != null) chips.push(t('WEB_CHIP_BES_FREQUENCY', { 0: l.maxFrequencyHz }));
  }
  if (limits.tdcs) {
    const l = limits.tdcs;
    if (l.maxIntensityMilliamps != null) chips.push(t('WEB_CHIP_TDCS_INTENSITY', { 0: l.maxIntensityMilliamps }));
  }
  if (limits.vnsHrv) {
    const l = limits.vnsHrv;
    if (l.maxIntensityMilliamps != null) chips.push(t('WEB_CHIP_VNS_INTENSITY', { 0: l.maxIntensityMilliamps }));
  }
  if (limits.visualStimulation) {
    const l = limits.visualStimulation;
    if (l.maxFrequencyHz != null) chips.push(t('WEB_CHIP_VISUAL_FREQUENCY', { 0: l.maxFrequencyHz }));
    if (l.blockHighRiskRange) chips.push(t('WEB_CHIP_BLOCK_HIGH_RISK'));
  }
  if (limits.tms) {
    const l = limits.tms;
    if (l.maxIntensityPercentMT != null) chips.push(t('WEB_CHIP_TMS_INTENSITY', { 0: l.maxIntensityPercentMT }));
    if (l.maxPulsesPerSession != null) chips.push(t('WEB_CHIP_TMS_PULSES', { 0: l.maxPulsesPerSession }));
  }
  if (limits.audioEntrainment) {
    const l = limits.audioEntrainment;
    if (l.maxVolumeDb != null) chips.push(t('WEB_CHIP_AUDIO_VOLUME_DB', { 0: l.maxVolumeDb }));
  }
  if (limits.clinicalTacs) {
    const l = limits.clinicalTacs;
    if (l.maxIntensityMilliamps != null) chips.push(t('WEB_CHIP_CTACS_INTENSITY', { 0: l.maxIntensityMilliamps }));
  }
  if (limits.hdTdcs) {
    const l = limits.hdTdcs;
    if (l.maxIntensityMilliamps != null) chips.push(t('WEB_CHIP_HDTDCS_INTENSITY', { 0: l.maxIntensityMilliamps }));
  }
  if (limits.cervicalVns) {
    const l = limits.cervicalVns;
    if (l.maxIntensityMilliamps != null) chips.push(t('WEB_CHIP_CVNS_INTENSITY', { 0: l.maxIntensityMilliamps }));
  }
  if (limits.eegNeurofeedback) {
    const l = limits.eegNeurofeedback;
    if (l.requireClosedLoop) chips.push(t('WEB_CHIP_EEG_CLOSED_LOOP'));
    if (l.allowedBands?.length) chips.push(t('WEB_CHIP_EEG_BANDS', { 0: l.allowedBands.join(', ') }));
  }

  if (chips.length === 0) {
    return (
      <div style={{ fontSize: 11, color: 'var(--text-muted)', fontStyle: 'italic' }}>
        {t('WEB_NO_MODALITY_LIMITS')}
      </div>
    );
  }

  return (
    <div style={{ display: 'flex', flexWrap: 'wrap', gap: 4 }}>
      {chips.map((c, i) => (
        <span key={i} style={{
          fontSize: 10,
          padding: '2px 6px',
          background: 'var(--bg-primary)',
          border: '1px solid var(--border)',
          borderRadius: 10,
          color: 'var(--text-secondary)',
        }}>
          {c}
        </span>
      ))}
    </div>
  );
}

// ─── LimitsEditor ─────────────────────────────────────────────────────────────

type EditorTab = 'visual' | 'script';

interface LimitsEditorProps {
  initial: NPLimitsSet;
  onSave: (limits: NPLimitsSet) => void;
  onCancel: () => void;
  onExport: (limits: NPLimitsSet) => void;
}

function LimitsEditor({ initial, onSave, onCancel, onExport }: LimitsEditorProps) {
  const [limits, setLimits] = useState<NPLimitsSet>({ ...initial });
  const [editorTab, setEditorTab] = useState<EditorTab>('visual');
  const [scriptText, setScriptText] = useState('');
  const [scriptError, setScriptError] = useState<string | null>(null);
  // A limit outside its range is marked where it is typed and the set cannot be saved until it is corrected.
  const outOfRange = limitsOutOfRange(limits);

  // Generate script text from current limits whenever switching to script tab
  function handleSwitchToScript() {
    // The script a person sees and can copy is the share form: no helmet serial, no individual id (SWR-WO-07 (f)).
    // Saving it back stamps the tier's own id (limitsStore.saveHelmetLimits, saveIndividualLimits).
    setScriptText(shareNPPSLimits(limits));
    setScriptError(null);
    setEditorTab('script');
  }

  function handleScriptChange(text: string) {
    setScriptText(text);
    try {
      const parsed = parseNPPSLimits(text);
      if (parsed) {
        setLimits({ ...parsed, id: limits.id, createdAt: limits.createdAt });
        setScriptError(null);
      } else {
        setScriptError(t('WEB_NO_LIMITS_BLOCK'));
      }
    } catch (e) {
      setScriptError((e as Error).message);
    }
  }

  function patch(partial: Partial<NPLimitsSet>) {
    setLimits(l => ({ ...l, ...partial, modifiedAt: new Date().toISOString() }));
  }

  return (
    <>
      {/* Name + description */}
      <div style={{ padding: '12px 20px', borderBottom: '1px solid var(--border)', display: 'flex', gap: 12 }}>
        <input
          type="text"
          value={limits.name}
          onChange={e => patch({ name: e.target.value })}
          placeholder={t('UI_LIMITS_NAME_PLACEHOLDER')}
          style={{ ...INPUT_STYLE, flex: 1 }}
        />
        <input
          type="text"
          value={limits.description}
          onChange={e => patch({ description: e.target.value })}
          placeholder={t('UI_LIMITS_DESC_PLACEHOLDER')}
          style={{ ...INPUT_STYLE, flex: 2 }}
        />
      </div>

      {/* Sub-tabs */}
      <div style={{ display: 'flex', borderBottom: '1px solid var(--border)', background: 'var(--bg-secondary)' }}>
        <button
          style={subTabStyle(editorTab === 'visual')}
          onClick={() => setEditorTab('visual')}
        >
          {t('WEB_VISUAL_EDITOR')}
        </button>
        <button
          style={subTabStyle(editorTab === 'script')}
          onClick={handleSwitchToScript}
        >
          {t('WEB_SCRIPT_NPPS')}
        </button>
      </div>

      {/* Content */}
      <div style={{ flex: 1, overflow: 'auto', padding: 20 }}>
        {editorTab === 'visual' ? (
          <VisualLimitsEditor limits={limits} onChange={updated => setLimits(updated)} />
        ) : (
          <div style={{ display: 'flex', flexDirection: 'column', gap: 8, height: '100%' }}>
            {scriptError && (
              <div style={{ color: 'var(--error)', fontSize: 12, padding: '4px 8px', background: 'rgba(239,68,68,0.1)', borderRadius: 4 }}>
                {scriptError}
              </div>
            )}
            <textarea
              value={scriptText}
              onChange={e => handleScriptChange(e.target.value)}
              style={{
                flex: 1,
                minHeight: 400,
                background: 'var(--bg-secondary)',
                border: '1px solid var(--border)',
                borderRadius: 4,
                color: 'var(--text-primary)',
                fontFamily: 'monospace',
                fontSize: 12,
                padding: 12,
                resize: 'vertical',
                outline: 'none',
              }}
              spellCheck={false}
            />
          </div>
        )}
      </div>

      {/* Footer */}
      <div style={{
        padding: '12px 20px',
        borderTop: '1px solid var(--border)',
        display: 'flex',
        gap: 8,
        justifyContent: 'flex-end',
        alignItems: 'center',
      }}>
        {outOfRange.length > 0 && (
          <span role="alert" style={{ marginRight: 'auto', fontSize: 12, color: 'var(--error)' }}>{t('WEB_LIMITS_OUT_OF_RANGE')}</span>
        )}
        <button className="btn btn-secondary btn-sm" onClick={() => onExport(limits)}>
          {t('WEB_EXPORT_NPPS')}
        </button>
        <button className="btn btn-secondary" onClick={onCancel}>{t('COMMON_CANCEL')}</button>
        <button className="btn btn-primary" disabled={outOfRange.length > 0} onClick={() => onSave(limits)}>{t('WEB_SAVE_LIMITS')}</button>
      </div>
    </>
  );
}

// ─── Visual Limits Editor ─────────────────────────────────────────────────────

function VisualLimitsEditor({
  limits,
  onChange,
}: {
  limits: NPLimitsSet;
  onChange: (updated: NPLimitsSet) => void;
}) {
  function patchModality<K extends keyof NPLimitsSet>(
    key: K,
    partial: Partial<NonNullable<NPLimitsSet[K]>>
  ) {
    const existing = (limits[key] ?? {}) as object;
    onChange({
      ...limits,
      [key]: { ...existing, ...partial },
      modifiedAt: new Date().toISOString(),
    });
  }

  function clearModality(key: keyof NPLimitsSet) {
    const updated = { ...limits, modifiedAt: new Date().toISOString() };
    delete (updated as Record<string, unknown>)[key];
    onChange(updated);
  }

  function toggleModality(key: keyof NPLimitsSet, defaultVal: object) {
    if (limits[key] != null) {
      clearModality(key);
    } else {
      onChange({ ...limits, [key]: defaultVal, modifiedAt: new Date().toISOString() });
    }
  }

  const hw = NPHardwareLimits;

  return (
    <div style={{ display: 'flex', flexDirection: 'column', gap: 4 }}>

      {/* PBM Transcranial */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_PBM_TRANSCRANIAL')}
        enabled={limits.pbmTranscranial != null}
        onToggle={() => toggleModality('pbmTranscranial', {})}
      >
        {limits.pbmTranscranial && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_IRRADIANCE')}
              value={limits.pbmTranscranial.maxIrradianceMWcm2}
              unit="mW/cm²"
              bound={LIMIT_BOUNDS.pbmTranscranial.maxIrradianceMWcm2}
              onChange={v => patchModality('pbmTranscranial', { maxIrradianceMWcm2: v })}
              onClear={() => patchModality('pbmTranscranial', { maxIrradianceMWcm2: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_FREQUENCY')}
              value={limits.pbmTranscranial.maxFrequencyHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.pbmTranscranial.maxFrequencyHz}
              hint="0 = CW"
              onChange={v => patchModality('pbmTranscranial', { maxFrequencyHz: v })}
              onClear={() => patchModality('pbmTranscranial', { maxFrequencyHz: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_DUTY_CYCLE')}
              value={limits.pbmTranscranial.maxDutyCyclePercent}
              unit="%"
              bound={LIMIT_BOUNDS.pbmTranscranial.maxDutyCyclePercent}
              hint={`≤${hw.PBM_DUTY_CYCLE_MAX_PERCENT}% hardware cap`}
              onChange={v => patchModality('pbmTranscranial', { maxDutyCyclePercent: v })}
              onClear={() => patchModality('pbmTranscranial', { maxDutyCyclePercent: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSION_DOSE')}
              value={limits.pbmTranscranial.maxSessionDoseJCm2}
              unit="J/cm²"
              bound={LIMIT_BOUNDS.pbmTranscranial.maxSessionDoseJCm2}
              onChange={v => patchModality('pbmTranscranial', { maxSessionDoseJCm2: v })}
              onClear={() => patchModality('pbmTranscranial', { maxSessionDoseJCm2: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_DAILY_DOSE')}
              value={limits.pbmTranscranial.maxDailyDoseJCm2}
              unit="J/cm²"
              bound={LIMIT_BOUNDS.pbmTranscranial.maxDailyDoseJCm2}
              onChange={v => patchModality('pbmTranscranial', { maxDailyDoseJCm2: v })}
              onClear={() => patchModality('pbmTranscranial', { maxDailyDoseJCm2: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* PBM Intranasal */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_PBM_INTRANASAL')}
        enabled={limits.pbmIntranasal != null}
        onToggle={() => toggleModality('pbmIntranasal', {})}
      >
        {limits.pbmIntranasal && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_IRRADIANCE')}
              value={limits.pbmIntranasal.maxIrradianceMWcm2}
              unit="mW/cm²"
              bound={LIMIT_BOUNDS.pbmIntranasal.maxIrradianceMWcm2}
              onChange={v => patchModality('pbmIntranasal', { maxIrradianceMWcm2: v })}
              onClear={() => patchModality('pbmIntranasal', { maxIrradianceMWcm2: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSION_DURATION')}
              value={limits.pbmIntranasal.maxSessionDurationSeconds}
              unit="sec"
              bound={LIMIT_BOUNDS.pbmIntranasal.maxSessionDurationSeconds}
              onChange={v => patchModality('pbmIntranasal', { maxSessionDurationSeconds: v })}
              onClear={() => patchModality('pbmIntranasal', { maxSessionDurationSeconds: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* EEG Neurofeedback */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_EEG')}
        enabled={limits.eegNeurofeedback != null}
        onToggle={() => toggleModality('eegNeurofeedback', {})}
      >
        {limits.eegNeurofeedback && (
          <>
            <LimitBoolField
              label={t('WEB_LIM_REQUIRE_CLOSED_LOOP')}
              value={limits.eegNeurofeedback.requireClosedLoop ?? false}
              hint="Protocol must have closed-loop EEG adaptation enabled"
              onChange={v => patchModality('eegNeurofeedback', { requireClosedLoop: v })}
            />
            <LimitWhitelistField
              label={t('WEB_LIM_ALLOWED_BANDS')}
              options={['delta', 'theta', 'alpha', 'beta', 'gamma', 'alpha_theta', 'gamma_theta']}
              value={limits.eegNeurofeedback.allowedBands}
              onChange={v => patchModality('eegNeurofeedback', { allowedBands: v })}
              onClear={() => patchModality('eegNeurofeedback', { allowedBands: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* BES / tACS */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_BES_TACS')}
        enabled={limits.besTacs != null}
        onToggle={() => toggleModality('besTacs', {})}
      >
        {limits.besTacs && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.besTacs.maxIntensityMilliamps}
              unit="mA"
              bound={LIMIT_BOUNDS.besTacs.maxIntensityMilliamps}
              hint={`Hardware max: ${hw.BES_TACS_MAX_MILLIAMPS} mA`}
              onChange={v => patchModality('besTacs', { maxIntensityMilliamps: v })}
              onClear={() => patchModality('besTacs', { maxIntensityMilliamps: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MIN_FREQUENCY')}
              value={limits.besTacs.minFrequencyHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.besTacs.minFrequencyHz}
              hint={`Hardware min: ${hw.BES_TACS_MIN_HZ} Hz`}
              onChange={v => patchModality('besTacs', { minFrequencyHz: v })}
              onClear={() => patchModality('besTacs', { minFrequencyHz: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_FREQUENCY')}
              value={limits.besTacs.maxFrequencyHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.besTacs.maxFrequencyHz}
              hint={`Hardware max: ${hw.BES_TACS_MAX_HZ} Hz`}
              onChange={v => patchModality('besTacs', { maxFrequencyHz: v })}
              onClear={() => patchModality('besTacs', { maxFrequencyHz: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSION_DURATION')}
              value={limits.besTacs.maxSessionDurationSeconds}
              unit="sec"
              bound={LIMIT_BOUNDS.besTacs.maxSessionDurationSeconds}
              onChange={v => patchModality('besTacs', { maxSessionDurationSeconds: v })}
              onClear={() => patchModality('besTacs', { maxSessionDurationSeconds: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSIONS_DAY')}
              value={limits.besTacs.maxSessionsPerDay}
              unit=""
              bound={LIMIT_BOUNDS.besTacs.maxSessionsPerDay}
              onChange={v => patchModality('besTacs', { maxSessionsPerDay: v })}
              onClear={() => patchModality('besTacs', { maxSessionsPerDay: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* tDCS */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_TDCS')}
        enabled={limits.tdcs != null}
        onToggle={() => toggleModality('tdcs', {})}
      >
        {limits.tdcs && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.tdcs.maxIntensityMilliamps}
              unit="mA"
              bound={LIMIT_BOUNDS.tdcs.maxIntensityMilliamps}
              hint={`Hardware: ${hw.TDCS_MIN_MILLIAMPS}–${hw.TDCS_MAX_MILLIAMPS} mA`}
              onChange={v => patchModality('tdcs', { maxIntensityMilliamps: v })}
              onClear={() => patchModality('tdcs', { maxIntensityMilliamps: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSION_DURATION')}
              value={limits.tdcs.maxSessionDurationSeconds}
              unit="sec"
              bound={LIMIT_BOUNDS.tdcs.maxSessionDurationSeconds}
              onChange={v => patchModality('tdcs', { maxSessionDurationSeconds: v })}
              onClear={() => patchModality('tdcs', { maxSessionDurationSeconds: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSIONS_DAY')}
              value={limits.tdcs.maxSessionsPerDay}
              unit=""
              bound={LIMIT_BOUNDS.tdcs.maxSessionsPerDay}
              onChange={v => patchModality('tdcs', { maxSessionsPerDay: v })}
              onClear={() => patchModality('tdcs', { maxSessionsPerDay: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* VNS + HRV */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_VNS_HRV')}
        enabled={limits.vnsHrv != null}
        onToggle={() => toggleModality('vnsHrv', {})}
      >
        {limits.vnsHrv && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.vnsHrv.maxIntensityMilliamps}
              unit="mA"
              bound={LIMIT_BOUNDS.vnsHrv.maxIntensityMilliamps}
              hint={`Hardware max: ${hw.VNS_MAX_MILLIAMPS} mA`}
              onChange={v => patchModality('vnsHrv', { maxIntensityMilliamps: v })}
              onClear={() => patchModality('vnsHrv', { maxIntensityMilliamps: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_FREQUENCY')}
              value={limits.vnsHrv.maxFrequencyHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.vnsHrv.maxFrequencyHz}
              hint={`Any frequency above 0 Hz; no hardware minimum or maximum`}
              onChange={v => patchModality('vnsHrv', { maxFrequencyHz: v })}
              onClear={() => patchModality('vnsHrv', { maxFrequencyHz: undefined })}
            />
            <LimitWhitelistField
              label={t('UI_LIM_ALLOWED_HRV')}
              options={['standalone', 'tavns_sync', 'eeg_biofeedback', 'combined_pbm']}
              value={limits.vnsHrv.allowedProtocols}
              onChange={v => patchModality('vnsHrv', { allowedProtocols: v })}
              onClear={() => patchModality('vnsHrv', { allowedProtocols: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* Audio Entrainment */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_AUDIO')}
        enabled={limits.audioEntrainment != null}
        onToggle={() => toggleModality('audioEntrainment', {})}
      >
        {limits.audioEntrainment && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_VOLUME')}
              value={limits.audioEntrainment.maxVolumeDb}
              unit="dB SPL"
              bound={LIMIT_BOUNDS.audioEntrainment.maxVolumeDb}
              onChange={v => patchModality('audioEntrainment', { maxVolumeDb: v })}
              onClear={() => patchModality('audioEntrainment', { maxVolumeDb: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_BINAURAL')}
              value={limits.audioEntrainment.maxBinauralBeatsHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.audioEntrainment.maxBinauralBeatsHz}
              onChange={v => patchModality('audioEntrainment', { maxBinauralBeatsHz: v })}
              onClear={() => patchModality('audioEntrainment', { maxBinauralBeatsHz: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_ISOCHRONIC')}
              value={limits.audioEntrainment.maxIsochronicTonesHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.audioEntrainment.maxIsochronicTonesHz}
              onChange={v => patchModality('audioEntrainment', { maxIsochronicTonesHz: v })}
              onClear={() => patchModality('audioEntrainment', { maxIsochronicTonesHz: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* Visual Stimulation */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_VISUAL')}
        enabled={limits.visualStimulation != null}
        onToggle={() => toggleModality('visualStimulation', {})}
      >
        {limits.visualStimulation && (
          <>
            <LimitField
              label={t('WEB_LIM_MIN_FREQUENCY')}
              value={limits.visualStimulation.minFrequencyHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.visualStimulation.minFrequencyHz}
              onChange={v => patchModality('visualStimulation', { minFrequencyHz: v })}
              onClear={() => patchModality('visualStimulation', { minFrequencyHz: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_FREQUENCY')}
              value={limits.visualStimulation.maxFrequencyHz}
              unit="Hz"
              bound={LIMIT_BOUNDS.visualStimulation.maxFrequencyHz}
              hint={`Hardware max: ${hw.VISUAL_MAX_HZ} Hz`}
              onChange={v => patchModality('visualStimulation', { maxFrequencyHz: v })}
              onClear={() => patchModality('visualStimulation', { maxFrequencyHz: undefined })}
            />
            <LimitBoolField
              label={t('WEB_LIM_BLOCK_HIGH_RISK')}
              value={limits.visualStimulation.blockHighRiskRange ?? false}
              hint={`Treat ${hw.VISUAL_HIGH_RISK_MIN_HZ}–${hw.VISUAL_HIGH_RISK_MAX_HZ} Hz as an error instead of a warning (photoparoxysmal zone)`}
              onChange={v => patchModality('visualStimulation', { blockHighRiskRange: v })}
            />
            <LimitWhitelistField
              label={t('WEB_LIM_ALLOWED_MODES')}
              options={['binocular', 'emdr', 'retinal_pbm', 'mode_f']}
              value={limits.visualStimulation.allowedModes}
              onChange={v => patchModality('visualStimulation', { allowedModes: v })}
              onClear={() => patchModality('visualStimulation', { allowedModes: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* TMS */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_TMS')}
        enabled={limits.tms != null}
        onToggle={() => toggleModality('tms', {})}
      >
        {limits.tms && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.tms.maxIntensityPercentMT}
              unit="% MT"
              bound={LIMIT_BOUNDS.tms.maxIntensityPercentMT}
              onChange={v => patchModality('tms', { maxIntensityPercentMT: v })}
              onClear={() => patchModality('tms', { maxIntensityPercentMT: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_PULSES_SESSION')}
              value={limits.tms.maxPulsesPerSession}
              unit="pulses"
              bound={LIMIT_BOUNDS.tms.maxPulsesPerSession}
              onChange={v => patchModality('tms', { maxPulsesPerSession: v })}
              onClear={() => patchModality('tms', { maxPulsesPerSession: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_PULSES_DAY')}
              value={limits.tms.maxPulsesPerDay}
              unit="pulses"
              bound={LIMIT_BOUNDS.tms.maxPulsesPerDay}
              onChange={v => patchModality('tms', { maxPulsesPerDay: v })}
              onClear={() => patchModality('tms', { maxPulsesPerDay: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSIONS_WEEK')}
              value={limits.tms.maxSessionsPerWeek}
              unit=""
              bound={LIMIT_BOUNDS.tms.maxSessionsPerWeek}
              onChange={v => patchModality('tms', { maxSessionsPerWeek: v })}
              onClear={() => patchModality('tms', { maxSessionsPerWeek: undefined })}
            />
            <LimitWhitelistField
              label={t('WEB_LIM_ALLOWED_PROTOCOLS')}
              options={['rTMS', 'TBS', 'iTBS']}
              value={limits.tms.allowedProtocols}
              onChange={v => patchModality('tms', { allowedProtocols: v })}
              onClear={() => patchModality('tms', { allowedProtocols: undefined })}
            />
            <LimitWhitelistField
              label={t('WEB_LIM_ALLOWED_TARGETS')}
              options={['DLPFC_L', 'DLPFC_R', 'VLPFC_L', 'ACC', 'MPFC', 'M1_L', 'M1_R']}
              value={limits.tms.allowedTargets}
              onChange={v => patchModality('tms', { allowedTargets: v })}
              onClear={() => patchModality('tms', { allowedTargets: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* Clinical tACS */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_CLINICAL_TACS')}
        enabled={limits.clinicalTacs != null}
        onToggle={() => toggleModality('clinicalTacs', {})}
      >
        {limits.clinicalTacs && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.clinicalTacs.maxIntensityMilliamps}
              unit="mA"
              bound={LIMIT_BOUNDS.clinicalTacs.maxIntensityMilliamps}
              hint={`Hardware max: ${hw.CLINICAL_TACS_MAX_MILLIAMPS} mA`}
              onChange={v => patchModality('clinicalTacs', { maxIntensityMilliamps: v })}
              onClear={() => patchModality('clinicalTacs', { maxIntensityMilliamps: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* HD-tDCS */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_HD_TDCS')}
        enabled={limits.hdTdcs != null}
        onToggle={() => toggleModality('hdTdcs', {})}
      >
        {limits.hdTdcs && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY_ELECTRODE')}
              value={limits.hdTdcs.maxIntensityMilliamps}
              unit="mA"
              bound={LIMIT_BOUNDS.hdTdcs.maxIntensityMilliamps}
              hint={`Hardware max: ${hw.HD_TDCS_MAX_MILLIAMPS_PER_ELECTRODE} mA/electrode`}
              onChange={v => patchModality('hdTdcs', { maxIntensityMilliamps: v })}
              onClear={() => patchModality('hdTdcs', { maxIntensityMilliamps: undefined })}
            />
            <LimitWhitelistField
              label={t('UI_LIM_ALLOWED_MONTAGES')}
              options={['ring_4x1', 'bilateral_4x1', 'standard_2_electrode']}
              value={limits.hdTdcs.allowedMontages}
              onChange={v => patchModality('hdTdcs', { allowedMontages: v })}
              onClear={() => patchModality('hdTdcs', { allowedMontages: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* Cervical VNS */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_CERVICAL_VNS')}
        enabled={limits.cervicalVns != null}
        onToggle={() => toggleModality('cervicalVns', {})}
      >
        {limits.cervicalVns && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.cervicalVns.maxIntensityMilliamps}
              unit="mA"
              bound={LIMIT_BOUNDS.cervicalVns.maxIntensityMilliamps}
              hint={`Hardware max: ${hw.CERVICAL_VNS_MAX_MILLIAMPS} mA. Cardiac interlock always active.`}
              onChange={v => patchModality('cervicalVns', { maxIntensityMilliamps: v })}
              onClear={() => patchModality('cervicalVns', { maxIntensityMilliamps: undefined })}
            />
            <LimitField
              label={t('WEB_LIM_MAX_SESSION_DURATION')}
              value={limits.cervicalVns.maxSessionDurationSeconds}
              unit="sec"
              bound={LIMIT_BOUNDS.cervicalVns.maxSessionDurationSeconds}
              onChange={v => patchModality('cervicalVns', { maxSessionDurationSeconds: v })}
              onClear={() => patchModality('cervicalVns', { maxSessionDurationSeconds: undefined })}
            />
          </>
        )}
      </ModalitySection>

      {/* 40Hz Vibrotactile */}
      <ModalitySection
        title={t('WEB_LIM_SECTION_VIBROTACTILE')}
        enabled={limits.vibrotactile40hz != null}
        onToggle={() => toggleModality('vibrotactile40hz', {})}
      >
        {limits.vibrotactile40hz && (
          <>
            <LimitField
              label={t('WEB_LIM_MAX_INTENSITY')}
              value={limits.vibrotactile40hz.maxIntensityG}
              unit="G"
              bound={LIMIT_BOUNDS.vibrotactile40hz.maxIntensityG}
              hint={`Hardware: ${hw.VIBROTACTILE_MIN_G}–${hw.VIBROTACTILE_MAX_G} G`}
              onChange={v => patchModality('vibrotactile40hz', { maxIntensityG: v })}
              onClear={() => patchModality('vibrotactile40hz', { maxIntensityG: undefined })}
            />
          </>
        )}
      </ModalitySection>
    </div>
  );
}

// ─── Collapsible modality section ─────────────────────────────────────────────

function ModalitySection({
  title,
  enabled,
  onToggle,
  children,
}: {
  title: string;
  enabled: boolean;
  onToggle: () => void;
  children: React.ReactNode;
}) {
  const [open, setOpen] = useState(enabled);

  useEffect(() => {
    if (enabled) setOpen(true);
  }, [enabled]);

  return (
    <div style={{
      border: '1px solid var(--border)',
      borderRadius: 6,
      marginBottom: 4,
      overflow: 'hidden',
    }}>
      <div
        style={{
          display: 'flex',
          alignItems: 'center',
          padding: '8px 12px',
          background: enabled ? 'var(--bg-hover)' : 'var(--bg-secondary)',
          cursor: 'pointer',
          userSelect: 'none',
        }}
        onClick={() => enabled && setOpen(o => !o)}
      >
        <label
          style={{ display: 'flex', alignItems: 'center', gap: 8, cursor: 'pointer' }}
          onClick={e => e.stopPropagation()}
        >
          <input
            type="checkbox"
            checked={enabled}
            onChange={onToggle}
            style={{ accentColor: 'var(--accent)' }}
          />
          <span style={{ fontWeight: 600, fontSize: 12 }}>{title}</span>
        </label>
        {enabled && (
          <span style={{ marginLeft: 'auto', fontSize: 10, color: 'var(--text-muted)' }}>
            {open ? '▲' : '▼'}
          </span>
        )}
      </div>
      {enabled && open && (
        <div style={{ padding: '10px 14px', display: 'flex', flexDirection: 'column', gap: 8 }}>
          {children}
        </div>
      )}
    </div>
  );
}

// ─── Limit field components ───────────────────────────────────────────────────

function LimitField({
  label,
  value,
  unit,
  bound,
  hint,
  onChange,
  onClear,
}: {
  label: string;
  value: number | undefined;
  unit: string;
  /** The range, from common/npps/bounds.json. A bound with no maximum (auricular VNS frequency, OI-VNSCLIP-08) gets a typed
   *  field and no slider, and a newly ticked limit starts at the minimum. */
  bound: ParamBound;
  hint?: string;
  onChange: (v: number) => void;
  onClear: () => void;
}) {
  const min = bound.min!.value;
  const max = bound.max?.value;
  const isSet = value !== undefined;
  const displayVal = isSet ? value : min;

  return (
    <div style={{ display: 'flex', alignItems: 'center', gap: 10 }}>
      <input
        type="checkbox"
        checked={isSet}
        onChange={() => isSet ? onClear() : onChange(max ?? min)}
        style={{ accentColor: 'var(--accent)', flexShrink: 0 }}
      />
      <span style={{ fontSize: 12, color: 'var(--text-secondary)', width: 150, flexShrink: 0 }}>{label}</span>
      {isSet ? (
        <div style={{ flex: 1 }}>
          <RangeEditor value={displayVal} bound={bound} unit={unit} ariaLabel={label} onChange={v => v !== undefined && onChange(v)} />
        </div>
      ) : (
        <span style={{ fontSize: 11, color: 'var(--text-muted)', fontStyle: 'italic' }}>
          No limit {hint ? `— ${hint}` : ''}
        </span>
      )}
    </div>
  );
}

function LimitBoolField({
  label,
  value,
  hint,
  onChange,
}: {
  label: string;
  value: boolean;
  hint?: string;
  onChange: (v: boolean) => void;
}) {
  return (
    <div style={{ display: 'flex', alignItems: 'center', gap: 10 }}>
      <input
        type="checkbox"
        checked={value}
        onChange={e => onChange(e.target.checked)}
        style={{ accentColor: 'var(--accent)', flexShrink: 0 }}
      />
      <span style={{ fontSize: 12, color: 'var(--text-secondary)' }}>{label}</span>
      {hint && <span style={{ fontSize: 11, color: 'var(--text-muted)' }}>{hint}</span>}
    </div>
  );
}

function LimitWhitelistField({
  label,
  options,
  value,
  onChange,
  onClear,
}: {
  label: string;
  options: string[];
  value: string[] | undefined;
  onChange: (v: string[]) => void;
  onClear: () => void;
}) {
  const isSet = value !== undefined;
  const selected = value ?? [];

  function toggle(opt: string) {
    if (selected.includes(opt)) {
      const next = selected.filter(s => s !== opt);
      if (next.length === 0) onClear();
      else onChange(next);
    } else {
      onChange([...selected, opt]);
    }
  }

  return (
    <div>
      <div style={{ display: 'flex', alignItems: 'center', gap: 10, marginBottom: 6 }}>
        <input
          type="checkbox"
          checked={isSet}
          onChange={() => isSet ? onClear() : onChange([...options])}
          style={{ accentColor: 'var(--accent)', flexShrink: 0 }}
        />
        <span style={{ fontSize: 12, color: 'var(--text-secondary)' }}>{label}</span>
        {!isSet && (
          <span style={{ fontSize: 11, color: 'var(--text-muted)', fontStyle: 'italic' }}>
            {t('WEB_NO_RESTRICTION')}
          </span>
        )}
      </div>
      {isSet && (
        <div style={{ display: 'flex', flexWrap: 'wrap', gap: 6, marginLeft: 24 }}>
          {options.map(opt => (
            <label key={opt} style={{ display: 'flex', alignItems: 'center', gap: 4, cursor: 'pointer' }}>
              <input
                type="checkbox"
                checked={selected.includes(opt)}
                onChange={() => toggle(opt)}
                style={{ accentColor: 'var(--accent)' }}
              />
              <span style={{ fontSize: 11, color: 'var(--text-secondary)' }}>{opt}</span>
            </label>
          ))}
        </div>
      )}
    </div>
  );
}

// ─── Shared styles ────────────────────────────────────────────────────────────

const INPUT_STYLE: React.CSSProperties = {
  background: 'var(--bg-input)',
  border: '1px solid var(--border)',
  borderRadius: 4,
  color: 'var(--text-primary)',
  fontSize: 13,
  padding: '6px 10px',
  outline: 'none',
};

function subTabStyle(active: boolean): React.CSSProperties {
  return {
    padding: '8px 16px',
    background: 'none',
    border: 'none',
    borderBottom: active ? '2px solid var(--accent)' : '2px solid transparent',
    color: active ? 'var(--accent)' : 'var(--text-secondary)',
    cursor: 'pointer',
    fontSize: 12,
    fontWeight: active ? 600 : 400,
  };
}
