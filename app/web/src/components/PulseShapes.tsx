import { useEffect, useMemo, useRef, useState } from 'react';
import { t } from '../../../../common/lib/i18n';
import type { NPPulseShape } from '../../../../common/types/protocol';
import { NppsRefusal } from '../../../../common/lib/nppsCore';
import { shapeLibrary, type ShapeImportOffer } from '../lib/shapeLibrary';
import { isKeyText, qrModules, qrRead, QR_MAX_PIXELS } from '../lib/shapeTrust';

// Pulse shapes: the person's shapes, sharing and importing them, and the keys the person trusts (`REQ-NPPS-41`, `REQ-NPPS-42`).
// What a shape may and may not do is the core's (shape rules and the import check); this screen asks and shows. Trust is shown and
// never blocks use. The owner's offering of a shape is a switch on each row.

/** One period of a shape's envelope, drawn from the core's samples so the picture is the sound's (`REQ-NPPS-38` (e)). */
export function WaveformPreview({ shape, rateHz }: { shape: NPPulseShape; rateHz: number }) {
  const samples = shapeLibrary.preview(shape, rateHz, 120)?.samples;
  if (!samples || samples.length < 2) return null;
  const w = 240;
  const h = 48;
  const pts = samples.map((v, i) => `${(i / (samples.length - 1)) * w},${h - 2 - Math.max(0, Math.min(1, v)) * (h - 4)}`).join(' ');
  return (
    <svg viewBox={`0 0 ${w} ${h}`} width="100%" height={h} role="img" aria-label={t('SHAPE_PREVIEW_LABEL', { 0: rateHz })} style={{ maxWidth: w }}>
      <polyline points={pts} fill="none" stroke="currentColor" strokeWidth="2" />
    </svg>
  );
}

/** A QR code for `text`, always dark on white with a four-module quiet zone, drawn from the core's modules (`REQ-NPPS-42`). */
export function QrCodeView({ text, description }: { text: string; description: string }) {
  const modules = useMemo(() => qrModules(text), [text]);
  if (!modules) return null;
  const quiet = 4;
  const span = modules.size + 2 * quiet;
  const cells: JSX.Element[] = [];
  modules.rows.forEach((row, y) => {
    for (let x = 0; x < row.length; x++) if (row[x] === '1') cells.push(<rect key={`${x}-${y}`} x={x + quiet} y={y + quiet} width="1" height="1" />);
  });
  return (
    <svg viewBox={`0 0 ${span} ${span}`} width="100%" role="img" aria-label={description} shapeRendering="crispEdges" style={{ maxWidth: 240, background: '#fff' }}>
      <g fill="#000">{cells}</g>
    </svg>
  );
}

function trustLine(shape: NPPulseShape): string | null {
  if (!shape.creatorKey || !shape.signature) return null;
  const c = shapeLibrary.trust.importCheck(shape);
  if (!c.accepted) return null;
  return c.trust === 'trusted' ? t('SHAPES_TRUST_TRUSTED', { 0: c.trustedName ?? '' }) : t('SHAPES_TRUST_UNVERIFIED', { 0: c.fingerprint ?? '' });
}

const REFUSAL_KEY: Record<string, string> = {
  unsigned: 'SHAPES_IMPORT_UNSIGNED',
  bad_signature: 'SHAPES_IMPORT_BAD_SIGNATURE',
  unrenderable: 'SHAPES_IMPORT_UNRENDERABLE',
};

// ─── Editor ──────────────────────────────────────────────────────────────────

function ShapeEditor({ editing, onClose }: { editing?: NPPulseShape; onClose: () => void }) {
  // The name starts empty: a new shape and an edit both need a name no other shape has.
  const [name, setName] = useState('');
  const [duty, setDuty] = useState(editing?.dutyPercent ?? 50);
  const [byPercent, setByPercent] = useState(editing?.rampPercent !== undefined);
  const [ramp, setRamp] = useState(editing?.rampPercent ?? editing?.rampMs ?? 2);
  const [curve, setCurve] = useState<NPPulseShape['curve']>(editing?.curve ?? 'raised_cosine');
  const [problem, setProblem] = useState<string | null>(null);

  const draft: NPPulseShape = {
    name: name.trim(),
    dutyPercent: duty,
    ...(byPercent ? { rampPercent: ramp } : { rampMs: ramp }),
    curve,
  };

  function save() {
    if (editing) {
      const r = shapeLibrary.edit(editing.name, { ...draft, ...(editing.description ? { description: editing.description } : {}) }, draft.name);
      if (r.kind === 'cloned') onClose();
      else setProblem(t('SHAPES_EDIT_REFUSED'));
    } else {
      const r = shapeLibrary.add(draft);
      if (r === 'saved') onClose();
      else setProblem(r === 'name_taken' ? t('SHAPE_NAME_TAKEN', { 0: draft.name }) : t('SHAPES_IMPORT_UNRENDERABLE'));
    }
  }

  return (
    <div className="modal-overlay" onClick={onClose}>
      <div className="modal confirm-dialog" role="dialog" aria-modal="true" onClick={(e) => e.stopPropagation()}>
        <div className="modal-header">
          <span className="modal-title">{editing ? t('SHAPES_EDIT_TITLE') : t('SHAPE_NEW')}</span>
          <button className="modal-close" onClick={onClose}>×</button>
        </div>
        <div className="modal-body">
          {editing && <p>{t('SHAPES_EDIT_NOTE')}</p>}
          <label className="form-label">{t('SHAPE_EDITOR_NAME')}
            <input className="form-input" value={name} onChange={(e) => { setName(e.target.value); setProblem(null); }} />
          </label>
          <label className="form-label">{t('SHAPE_EDITOR_DUTY')}
            <input className="form-input" type="number" value={duty} onChange={(e) => { setDuty(Number(e.target.value)); setProblem(null); }} />
          </label>
          <label className="form-label">{byPercent ? t('SHAPE_EDITOR_RAMP_PERCENT') : t('SHAPE_EDITOR_RAMP_MS')}
            <input className="form-input" type="number" value={ramp} onChange={(e) => { setRamp(Number(e.target.value)); setProblem(null); }} />
          </label>
          <button className="btn btn-ghost btn-sm" onClick={() => setByPercent(!byPercent)}>{t('SHAPE_EDITOR_RAMP_UNIT')}</button>
          <label className="form-label">
            <select className="form-input" value={curve} onChange={(e) => setCurve(e.target.value as NPPulseShape['curve'])}>
              <option value="raised_cosine">{t('SHAPE_CURVE_RAISED_COSINE')}</option>
              <option value="linear">{t('SHAPE_CURVE_LINEAR')}</option>
            </select>
          </label>
          <WaveformPreview shape={draft} rateHz={10} />
          {problem && <p role="alert" style={{ color: 'var(--danger, #c0392b)' }}>{problem}</p>}
        </div>
        <div className="modal-footer">
          <button className="btn btn-secondary" onClick={onClose}>{t('SHAPE_EDITOR_CANCEL')}</button>
          <button className="btn btn-primary" disabled={draft.name === ''} onClick={save}>{t('SHAPE_EDITOR_SAVE')}</button>
        </div>
      </div>
    </div>
  );
}

// ─── Import ──────────────────────────────────────────────────────────────────

function ShapeImport({ onChanged }: { onChanged: () => void }) {
  const [text, setText] = useState('');
  const [offers, setOffers] = useState<ShapeImportOffer[] | null>(null);
  const [message, setMessage] = useState<string | null>(null);

  function check() {
    setMessage(null);
    try {
      const found = shapeLibrary.previewImport(text);
      setOffers(found);
      if (found.length === 0) setMessage(t('SHAPES_IMPORT_NONE'));
    } catch (e) {
      if (!(e instanceof NppsRefusal)) throw e;
      setOffers(null);
      setMessage(t('SHAPES_IMPORT_UNREADABLE'));
    }
  }

  return (
    <section>
      <h3>{t('SHAPES_IMPORT_TITLE')}</h3>
      <textarea className="form-input" rows={5} placeholder={t('SHAPES_IMPORT_HINT')} value={text} onChange={(e) => { setText(e.target.value); setOffers(null); }} style={{ width: '100%' }} />
      <button className="btn btn-secondary btn-sm" disabled={text.trim() === ''} onClick={check}>{t('SHAPES_IMPORT_CHECK')}</button>
      {message && <p role="status">{message}</p>}
      {offers?.map((o) => (
        <div className="card" key={o.shape.name} style={{ padding: 8, margin: '8px 0' }}>
          <strong>{o.shape.name}</strong>
          {o.check.accepted ? (
            <>
              <div>{o.check.trust === 'trusted' ? t('SHAPES_TRUST_TRUSTED', { 0: o.check.trustedName ?? '' }) : t('SHAPES_TRUST_UNVERIFIED', { 0: o.check.fingerprint ?? '' })}</div>
              {o.check.keyChanged && <div role="alert">{t('SHAPES_KEY_CHANGED')}</div>}
              <WaveformPreview shape={o.shape} rateHz={10} />
              {o.nameTaken
                ? <div role="alert">{t('SHAPES_IMPORT_NAME_TAKEN', { 0: o.shape.name })}</div>
                : <button className="btn btn-primary btn-sm" onClick={() => {
                    if (shapeLibrary.acceptImport(o.shape) === 'saved') { setOffers(offers.filter((x) => x !== o)); onChanged(); }
                  }}>{t('SHAPES_IMPORT_ACCEPT')}</button>}
            </>
          ) : (
            <div role="alert">{t(REFUSAL_KEY[o.check.reason ?? ''] ?? 'SHAPES_IMPORT_UNRENDERABLE')}</div>
          )}
        </div>
      ))}
    </section>
  );
}

// ─── Trusted keys ────────────────────────────────────────────────────────────

/** A camera view that reads a colleague's key code and hands back its text. Nothing is trusted by it (`REQ-NPPS-44`). */
function QrScanner({ onKey, onClose }: { onKey: (key: string) => void; onClose: () => void }) {
  const video = useRef<HTMLVideoElement>(null);
  const [problem, setProblem] = useState<string | null>(null);
  useEffect(() => {
    let stop = false;
    let stream: MediaStream | null = null;
    let timer = 0;
    if (!navigator.mediaDevices?.getUserMedia) { setProblem('SHAPES_KEYS_SCAN_UNSUPPORTED'); return; }
    navigator.mediaDevices.getUserMedia({ video: { facingMode: 'environment' } }).then((s) => {
      if (stop) { s.getTracks().forEach((x) => x.stop()); return; }
      stream = s;
      const v = video.current!;
      v.srcObject = s;
      void v.play();
      const canvas = document.createElement('canvas');
      const tick = () => {
        if (stop) return;
        if (v.videoWidth > 0) {
          const scale = Math.min(1, Math.sqrt(QR_MAX_PIXELS / (v.videoWidth * v.videoHeight)), 640 / v.videoWidth);
          canvas.width = Math.floor(v.videoWidth * scale);
          canvas.height = Math.floor(v.videoHeight * scale);
          const g = canvas.getContext('2d', { willReadFrequently: true })!;
          g.drawImage(v, 0, 0, canvas.width, canvas.height);
          const text = qrRead(canvas.width, canvas.height, g.getImageData(0, 0, canvas.width, canvas.height).data);
          if (text !== null) {
            if (isKeyText(text)) { onKey(text.trim().toLowerCase()); return; }
            setProblem('SHAPES_KEYS_SCAN_NOT_KEY');
          }
        }
        timer = window.setTimeout(tick, 200);
      };
      tick();
    }).catch(() => setProblem('SHAPES_KEYS_SCAN_DENIED'));
    return () => { stop = true; window.clearTimeout(timer); stream?.getTracks().forEach((x) => x.stop()); };
  }, [onKey]);
  return (
    <div>
      <video ref={video} playsInline muted style={{ maxWidth: '100%' }} />
      {problem && <p role="alert">{t(problem)}</p>}
      <button className="btn btn-ghost btn-sm" onClick={onClose}>{t('SHAPES_KEYS_SCAN_STOP')}</button>
    </div>
  );
}

function TrustedKeys({ version, changed }: { version: number; changed: () => void }) {
  const trust = shapeLibrary.trust;
  const identity = useMemo(() => trust.creatorIdentity(), [trust, version]);
  const keys = useMemo(() => trust.trustedKeys, [trust, version]);
  const [key, setKey] = useState('');
  const [name, setName] = useState('');
  const [invalid, setInvalid] = useState(false);
  const [scanning, setScanning] = useState(false);
  const typedFingerprint = useMemo(() => {
    try { return trust.fingerprint(key.trim().toLowerCase()); } catch (e) { if (e instanceof NppsRefusal) return null; throw e; }
  }, [trust, key]);

  return (
    <section>
      <h3>{t('SHAPES_KEYS_TITLE')}</h3>
      <p>{t('SHAPES_KEYS_NOTE')}</p>
      <h4>{t('SHAPES_KEYS_YOURS')}</h4>
      <div>{t('SHAPES_KEYS_FINGERPRINT', { 0: identity.fingerprint })}</div>
      <code style={{ wordBreak: 'break-all', fontSize: 12 }}>{identity.publicKey}</code>
      {/* The key as the trusted-keys field takes it (64 hexadecimal digits), so a colleague's scan fills that field. */}
      <QrCodeView text={identity.publicKey} description={t('SHAPES_KEYS_QR_NOTE')} />
      <p style={{ fontSize: 12 }}>{t('SHAPES_KEYS_QR_NOTE')}</p>
      {keys.length === 0 && <p>{t('SHAPES_KEYS_NONE')}</p>}
      {keys.map((k) => (
        <div key={k.publicKey} style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', gap: 8 }}>
          <div>
            <div>{k.name}</div>
            <div style={{ fontSize: 12 }}>{t('SHAPES_KEYS_FINGERPRINT', { 0: trust.fingerprint(k.publicKey) })}</div>
          </div>
          <button className="btn btn-ghost btn-sm" onClick={() => { trust.untrust(k.publicKey); changed(); }}>{t('SHAPES_KEYS_REMOVE')}</button>
        </div>
      ))}
      <button className="btn btn-ghost btn-sm" onClick={() => setScanning(true)} disabled={scanning}>{t('SHAPES_KEYS_SCAN')}</button>
      {scanning && <QrScanner onKey={(k) => { setKey(k); setInvalid(false); setScanning(false); }} onClose={() => setScanning(false)} />}
      <label className="form-label">{t('SHAPES_KEYS_ADD_PUBLIC')}
        <input className="form-input" value={key} onChange={(e) => { setKey(e.target.value); setInvalid(false); }} />
      </label>
      {/* The fingerprint of what was typed, so the person can compare it with what the creator read out before trusting it. */}
      {typedFingerprint && <div style={{ fontSize: 12 }}>{t('SHAPES_KEYS_FINGERPRINT', { 0: typedFingerprint })}</div>}
      <label className="form-label">{t('SHAPES_KEYS_ADD_NAME')}
        <input className="form-input" value={name} onChange={(e) => setName(e.target.value)} />
      </label>
      {invalid && <p role="alert">{t('SHAPES_KEYS_INVALID')}</p>}
      <button className="btn btn-primary btn-sm" disabled={key.trim() === '' || name.trim() === ''} onClick={() => {
        if (trust.trust(key, name)) { setKey(''); setName(''); setInvalid(false); changed(); } else setInvalid(true);
      }}>{t('SHAPES_KEYS_ADD')}</button>
    </section>
  );
}

// ─── Screen ──────────────────────────────────────────────────────────────────

export function PulseShapes() {
  const [version, setVersion] = useState(0);
  const bump = () => setVersion((v) => v + 1);
  useEffect(() => shapeLibrary.subscribe(bump), []);
  const [editor, setEditor] = useState<{ editing?: NPPulseShape } | null>(null);
  const [shared, setShared] = useState<{ name: string; script: string } | null>(null);
  const [notice, setNotice] = useState<string | null>(null);
  const mine = useMemo(() => shapeLibrary.userShapes, [version]);

  return (
    <div className="pulse-shapes">
      <h2>{t('SHAPES_SCREEN_TITLE')}</h2>
      <h3>{t('SHAPES_YOUR_SHAPES')}</h3>
      <button className="btn btn-primary btn-sm" onClick={() => setEditor({})}>{t('SHAPE_NEW')}</button>
      {notice && <p role="alert">{notice}</p>}
      {mine.map((s) => (
        <div className="card" key={s.name} style={{ padding: 8, margin: '8px 0' }}>
          <strong>{s.name}</strong>
          {trustLine(s) && <div style={{ fontSize: 12 }}>{trustLine(s)}</div>}
          <WaveformPreview shape={s} rateHz={10} />
          <label style={{ display: 'block' }}>
            <input type="checkbox" checked={shapeLibrary.isActive(s.name)} onChange={(e) => shapeLibrary.setActive(s.name, e.target.checked)} /> {t('SHAPES_ACTIVE')}
          </label>
          <label style={{ display: 'block' }} title={t('WARRANTY_OWNER_SHAPES_BODY')}>
            <input type="checkbox" checked={shapeLibrary.isOffered(s.name)} onChange={(e) => { shapeLibrary.setOffered(s.name, e.target.checked); bump(); }} /> {t('WARRANTY_OWNER_SHAPES_TITLE')}
          </label>
          <div style={{ display: 'flex', gap: 8, marginTop: 4 }}>
            <button className="btn btn-secondary btn-sm" onClick={() => setEditor({ editing: s })}>{t('SHAPES_EDIT')}</button>
            <button className="btn btn-secondary btn-sm" onClick={() => {
              const script = shapeLibrary.shareScript(s.name);
              if (script !== null) setShared({ name: s.name, script });
            }}>{t('SHAPES_SHARE')}</button>
            <button className="btn btn-danger btn-sm" onClick={() => {
              const r = shapeLibrary.delete(s.name);
              setNotice(r.kind === 'in_use' ? t('SHAPES_DELETE_USED', { 0: s.name }) : null);
            }}>{t('SHAPES_DELETE')}</button>
          </div>
        </div>
      ))}
      {shared && (
        <div className="card" style={{ padding: 8 }}>
          <strong>{t('SHAPES_SHARE_TITLE', { 0: shared.name })}</strong>
          <p>{t('SHAPES_SHARE_NOTE')}</p>
          <textarea className="form-input" readOnly rows={6} value={shared.script} style={{ width: '100%' }} />
          <button className="btn btn-secondary btn-sm" onClick={() => setShared(null)}>{t('SHAPES_CLOSE')}</button>
        </div>
      )}
      <ShapeImport onChanged={bump} />
      <TrustedKeys version={version} changed={bump} />
      {editor && <ShapeEditor editing={editor.editing} onClose={() => { setEditor(null); bump(); }} />}
    </div>
  );
}
