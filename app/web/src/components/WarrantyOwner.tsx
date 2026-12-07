import { useEffect, useMemo, useState } from 'react';
import { t } from '../../../../common/lib/i18n';
import { entryName, type NPProtocolEntry } from '../../../../common/types/protocol';
import { familyKey } from '../lib/libraryRules';
import { protocolLibrary } from '../lib/protocolLibrary';
import { shapeLibrary } from '../lib/shapeLibrary';

// The helmet owner's page (`REQ-NPPS-45`, `OI-PRIV-20` (3)): the choices that apply to everyone who uses the helmet, as opposed to
// a person's own (`CLAUDE.md` §6.0). It holds nothing about a person and never shows which protocols have been run (`OI-PRIV-60`).
// The two lists are the owner's, kept apart from the person's sealed backup (`REQ-SHDR-10`); the screen only reads and flips them.

/** One family of protocols as the owner sees it: a name, how many versions it has, and whether the owner offers it. */
export interface FamilyRow { key: string; name: string; versions: number; offered: boolean }

/** The families of `entries`, by name, with how many versions each has and whether it is offered (not archived). */
export function familyRows(entries: NPProtocolEntry[], isArchived: (e: NPProtocolEntry) => boolean): FamilyRow[] {
  const byKey = new Map<string, NPProtocolEntry[]>();
  for (const e of entries) {
    const k = familyKey(e);
    byKey.set(k, [...(byKey.get(k) ?? []), e]);
  }
  return [...byKey.entries()]
    .map(([key, members]) => ({ key, name: entryName(members[0]), versions: members.length, offered: !isArchived(members[0]) }))
    .sort((a, b) => a.name.toLowerCase().localeCompare(b.name.toLowerCase()));
}

export function WarrantyOwner() {
  const [version, setVersion] = useState(0);
  const bump = () => setVersion((v) => v + 1);
  useEffect(() => shapeLibrary.subscribe(bump), []);
  useEffect(() => protocolLibrary.subscribe(bump), []);

  const families = useMemo(
    () => familyRows(protocolLibrary.allProtocols, (e) => protocolLibrary.isArchived(e)),
    [version],
  );
  const shapes = useMemo(() => shapeLibrary.shapes, [version]);

  const toggleFamily = (row: FamilyRow) => {
    const entry = protocolLibrary.allProtocols.find((e) => familyKey(e) === row.key);
    if (!entry) return;
    if (row.offered) protocolLibrary.archiveFamily(entry); else protocolLibrary.unarchiveFamily(entry);
    bump();
  };

  return (
    <div className="warranty-owner">
      <h2>{t('WARRANTY_OWNER_TITLE')}</h2>
      <p>{t('WARRANTY_OWNER_INTRO')}</p>
      <p style={{ fontSize: 12 }}>{t('WARRANTY_OWNER_WEB_NOTE')}</p>

      <section>
        <h3>{t('WARRANTY_OWNER_OFFERED_TITLE')}</h3>
        <p>{t('WARRANTY_OWNER_OFFERED_BODY')}</p>
        {families.length === 0 && <p>{t('WARRANTY_OWNER_NO_PROTOCOLS')}</p>}
        {families.map((row) => (
          <label key={row.key} style={{ display: 'flex', justifyContent: 'space-between', gap: 8, padding: '4px 0' }}>
            <span>
              {row.name}
              {row.versions > 1 && <span style={{ fontSize: 12 }}> · {t('WARRANTY_OWNER_VARIANTS', { 0: row.versions })}</span>}
            </span>
            <input type="checkbox" checked={row.offered} aria-label={`${row.name}: ${t('WARRANTY_OWNER_OFFERED_SWITCH')}`} onChange={() => toggleFamily(row)} />
          </label>
        ))}
      </section>

      <section>
        <h3>{t('WARRANTY_OWNER_SHAPES_TITLE')}</h3>
        <p>{t('WARRANTY_OWNER_SHAPES_BODY')}</p>
        {shapes.map((s) => (
          <label key={s.name} style={{ display: 'flex', justifyContent: 'space-between', gap: 8, padding: '4px 0' }}>
            <span>{s.name}</span>
            <input type="checkbox" checked={shapeLibrary.isOffered(s.name)} aria-label={`${s.name}: ${t('WARRANTY_OWNER_OFFERED_SWITCH')}`}
              onChange={(e) => { shapeLibrary.setOffered(s.name, e.target.checked); bump(); }} />
          </label>
        ))}
      </section>
    </div>
  );
}
