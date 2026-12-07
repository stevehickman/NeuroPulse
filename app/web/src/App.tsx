import { createContext, useContext, useEffect, useState, useCallback } from 'react';
import { NPProtocolEntry, NPCompositeProtocol } from '../../../common/types/protocol';
import { protocolLibrary, DeviceTier } from './lib/protocolLibrary';
import { limitsStore } from './lib/limitsStore';
import { NPLimitsSet } from '../../../common/types/limits';
import { ProtocolMenu } from './components/ProtocolMenu';
import { ProtocolEditor } from './components/ProtocolEditor';
import { ProtocolComposer } from './components/ProtocolComposer';
import { HelmetConfig } from './components/HelmetConfig';
import { WarrantyOwner } from './components/WarrantyOwner';
import { PulseShapes } from './components/PulseShapes';
import { t } from '../../../common/lib/i18n';

// ─── Protocol Context ─────────────────────────────────────────────────────────

interface ProtocolContextValue {
  version: number;
  refresh: () => void;
}

export const ProtocolContext = createContext<ProtocolContextValue>({
  version: 0,
  refresh: () => {},
});

export function useProtocolContext() {
  return useContext(ProtocolContext);
}

// ─── Limits Context ───────────────────────────────────────────────────────────

interface LimitsContextValue {
  resolvedLimits: NPLimitsSet;
  limitsVersion: number;
}

// The default is read lazily: resolving the limits runs the NPPS core, which a browser has not loaded
// when this module is evaluated (main.tsx awaits initNppsCore() before rendering). Read eagerly, it threw
// at load and the built page never started. The provider below always supplies the value in use.
export const LimitsContext = createContext<LimitsContextValue>({
  get resolvedLimits() { return limitsStore.resolvedLimits; },
  limitsVersion: 0,
});

export function useLimitsContext() {
  return useContext(LimitsContext);
}

// ─── App View State ────────────────────────────────────────────────────────────

type AppView =
  | { view: 'menu' }
  | { view: 'configure' }
  | { view: 'shapes' }
  | { view: 'owner' }
  | { view: 'editor'; entry?: NPProtocolEntry }
  | { view: 'composer'; composite?: NPCompositeProtocol };

// ─── App ──────────────────────────────────────────────────────────────────────

export default function App() {
  const [version, setVersion] = useState(0);
  const [refused, setRefused] = useState<{ entry: NPProtocolEntry; variantExists: boolean } | null>(null);
  const [appView, setAppView] = useState<AppView>({ view: 'menu' });
  const [deviceTier, setDeviceTierState] = useState<DeviceTier>('t1');
  const [has1064, setHas1064] = useState(false);
  const [limitsVersion, setLimitsVersion] = useState(0);
  const [resolvedLimits, setResolvedLimits] = useState<NPLimitsSet>(() => limitsStore.resolvedLimits);

  const refresh = useCallback(() => setVersion(v => v + 1), []);

  // Subscribe to library changes
  useEffect(() => {
    const unsub = protocolLibrary.subscribe(refresh);
    return unsub;
  }, [refresh]);

  // Subscribe to limits store changes
  useEffect(() => {
    const handler = () => {
      setLimitsVersion(v => v + 1);
      setResolvedLimits(limitsStore.resolvedLimits);
    };
    limitsStore.addEventListener('change', handler);
    return () => limitsStore.removeEventListener('change', handler);
  }, []);

  // Init device tier
  useEffect(() => {
    protocolLibrary.updateDeviceTier(deviceTier, has1064);
  }, [deviceTier, has1064]);

  function handleDeviceTierChange(tier: DeviceTier) {
    setDeviceTierState(tier);
    protocolLibrary.updateDeviceTier(tier, has1064);
    refresh();
  }

  function handleHas1064Change(val: boolean) {
    setHas1064(val);
    protocolLibrary.updateDeviceTier(deviceTier, val);
    refresh();
  }

  // A save into a used family is refused (SWR-FM-03): say so, keep the editor open, offer the copy (SWR-PL-04).
  function copyName(base: string): string {
    return t('WEB_PROTOCOL_COPY_SUFFIX', { 0: base });
  }

  function handleSaveEntry(entry: NPProtocolEntry) {
    // If it's predefined, duplicate it first
    const predefined = (entry.kind === 'single' && entry.protocol.isPredefined)
      || (entry.kind === 'composite' && entry.composite.isPredefined);
    const toSave = predefined
      ? protocolLibrary.duplicateProtocol(
          entry, copyName(entry.kind === 'single' ? entry.protocol.name : entry.composite.name))
      : entry;
    const result = protocolLibrary.saveUserProtocol(toSave);
    if (result.kind === 'family_used' || result.kind === 'variant_exists') {
      setRefused({ entry: toSave, variantExists: result.kind === 'variant_exists' });
      return;
    }
    setAppView({ view: 'menu' });
  }

  function handleSaveComposite(composite: NPCompositeProtocol) {
    const entry: NPProtocolEntry = { kind: 'composite', composite };
    const result = protocolLibrary.saveUserProtocol(entry);
    if (result.kind === 'family_used' || result.kind === 'variant_exists') {
      setRefused({ entry, variantExists: result.kind === 'variant_exists' });
      return;
    }
    setAppView({ view: 'menu' });
  }

  function handleEditEntry(entry: NPProtocolEntry) {
    if (entry.kind === 'composite') {
      setAppView({ view: 'composer', composite: entry.composite });
    } else {
      setAppView({ view: 'editor', entry });
    }
  }

  function handleNewProtocol() {
    setAppView({ view: 'editor', entry: undefined });
  }

  function handleOpenComposer() {
    setAppView({ view: 'composer', composite: undefined });
  }

  const sidebarItems = [
    { id: 'menu', label: t('WEB_NAV_LIBRARY'), icon: '📋' },
    { id: 'configure', label: 'Configure Helmet', icon: '🪖' },
    { id: 'editor', label: t('WEB_NAV_EDITOR'), icon: '✏️' },
    { id: 'composer', label: t('WEB_NAV_COMPOSER'), icon: '🎛️' },
    { id: 'shapes', label: t('SHAPES_SCREEN_TITLE'), icon: '〰️' },
    { id: 'owner', label: t('WARRANTY_OWNER_TITLE'), icon: '🔑' },
  ] as const;

  const activeNavId =
    appView.view === 'menu' ? 'menu' :
    appView.view === 'configure' ? 'configure' :
    appView.view === 'shapes' ? 'shapes' :
    appView.view === 'owner' ? 'owner' :
    appView.view === 'editor' ? 'editor' : 'composer';

  return (
    <LimitsContext.Provider value={{ resolvedLimits, limitsVersion }}>
    <ProtocolContext.Provider value={{ version, refresh }}>
      <div className="app-header">
        <span className="app-header-logo">{t('UI_APP_TITLE')}</span>
        <span className="app-header-subtitle">{t('WEB_NAV_LIBRARY')}</span>
        <div className="app-header-device">
          <DeviceTierControl
            tier={deviceTier}
            has1064={has1064}
            onChangeTier={handleDeviceTierChange}
            onChangeHas1064={handleHas1064Change}
          />
        </div>
      </div>

      <div className="memory-only-notice" role="note">{t('STORAGE_MEMORY_ONLY_NOTICE')}</div>

      <div className="app-body">
        <nav className="sidebar">
          <div className="sidebar-section">{t('WEB_NAV_SECTION')}</div>
          <div className="sidebar-nav">
            {sidebarItems.map(item => (
              <button
                key={item.id}
                className={`sidebar-item${activeNavId === item.id ? ' active' : ''}`}
                onClick={() => {
                  if (item.id === 'menu') setAppView({ view: 'menu' });
                  else if (item.id === 'configure') setAppView({ view: 'configure' });
                  else if (item.id === 'shapes') setAppView({ view: 'shapes' });
                  else if (item.id === 'owner') setAppView({ view: 'owner' });
                  else if (item.id === 'editor') setAppView({ view: 'editor' });
                  else setAppView({ view: 'composer' });
                }}
              >
                <span className="sidebar-item-icon">{item.icon}</span>
                {item.label}
              </button>
            ))}
          </div>
        </nav>

        {refused && (
          <div className="modal-overlay" onClick={() => setRefused(null)}>
            <div className="modal confirm-dialog" onClick={e => e.stopPropagation()}>
              <div className="modal-header">
                <span className="modal-title">
                  {refused.variantExists ? t('PROTOCOL_LIBRARY_VARIANT_EXISTS_TITLE') : t('PROTOCOL_LIBRARY_USED_TITLE')}
                </span>
              </div>
              <div className="modal-body">
                {refused.variantExists ? t('PROTOCOL_LIBRARY_VARIANT_EXISTS_BODY') : t('PROTOCOL_LIBRARY_USED_BODY')}
              </div>
              <div className="modal-footer">
                <button className="btn btn-secondary" onClick={() => setRefused(null)}>{t('COMMON_CANCEL')}</button>
                <button
                  className="btn btn-primary"
                  onClick={() => {
                    protocolLibrary.saveAsClone(refused.entry, copyName);
                    setRefused(null);
                    setAppView({ view: 'menu' });
                  }}
                >
                  {t('PROTOCOL_LIBRARY_CLONE_ACTION')}
                </button>
              </div>
            </div>
          </div>
        )}

        <main className="main-content">
          {appView.view === 'menu' && (
            <ProtocolMenu
              onEdit={handleEditEntry}
              onNewProtocol={handleNewProtocol}
              onOpenComposer={handleOpenComposer}
            />
          )}
          {appView.view === 'configure' && (
            <HelmetConfig entries={protocolLibrary.allProtocols} />
          )}
          {appView.view === 'shapes' && <PulseShapes />}
          {appView.view === 'owner' && <WarrantyOwner />}
          {appView.view === 'editor' && (
            <ProtocolEditor
              existing={appView.entry}
              onSave={handleSaveEntry}
              onCancel={() => setAppView({ view: 'menu' })}
            />
          )}
          {appView.view === 'composer' && (
            <ProtocolComposer
              existing={appView.composite}
              onSave={handleSaveComposite}
              onCancel={() => setAppView({ view: 'menu' })}
            />
          )}
        </main>
      </div>
    </ProtocolContext.Provider>
    </LimitsContext.Provider>
  );
}

// ─── Device Tier Control ───────────────────────────────────────────────────────

function DeviceTierControl({
  tier,
  has1064,
  onChangeTier,
  onChangeHas1064,
}: {
  tier: DeviceTier;
  has1064: boolean;
  onChangeTier: (t: DeviceTier) => void;
  onChangeHas1064: (v: boolean) => void;
}) {
  return (
    <div className="device-tier-select">
      <span style={{ color: 'var(--text-muted)', fontSize: 12 }}>{t('WEB_SIMULATE')}</span>
      <select
        value={tier}
        onChange={e => onChangeTier(e.target.value as DeviceTier)}
        style={{
          background: 'var(--bg-input)',
          border: '1px solid var(--border)',
          borderRadius: 'var(--radius-sm)',
          color: 'var(--text-primary)',
          fontSize: 12,
          padding: '4px 8px',
          cursor: 'pointer',
          outline: 'none',
        }}
      >
        <option value="none">{t('WEB_NO_DEVICE')}</option>
        <option value="t1">{t('WEB_T1_DEVICE')}</option>
        <option value="t2">{t('WEB_T2_DEVICE')}</option>
      </select>
      <span
        className={`tier-badge ${tier}`}
        title={tier === 'none' ? 'No device' : tier === 't1' ? 'Home tier' : 'Pro tier'}
      >
        {tier === 'none' ? t('WEB_OFFLINE') : tier === 't1' ? 'T1' : 'T2'}
      </span>
      {tier !== 'none' && (
        <label style={{ display: 'flex', alignItems: 'center', gap: 4, fontSize: 12, color: 'var(--text-secondary)', cursor: 'pointer' }}>
          <input
            type="checkbox"
            checked={has1064}
            onChange={e => onChangeHas1064(e.target.checked)}
            style={{ accentColor: 'var(--accent)' }}
          />
          1064nm
        </label>
      )}
    </div>
  );
}
