// The web app's pulse shapes (REQ-NPPS-43): the library asks the core for every rule, keeps its state in memory, and the sealed
// backup carries the person's shapes and keys. The rules themselves are tested in the core (common/npps-core).
import { beforeAll, describe, expect, it } from 'vitest';
import { initNppsCore } from '../../../../common/lib/nppsCore';
import { passphraseSecret } from '../../../../common/lib/bundleKey';
import { defaultParams, type NPPulseShape } from '../../../../common/types/protocol';
import type { NPProtocolDefinition, NPProtocolEntry } from '../../../../common/types/protocol';
import { validateEntry } from '../../../../common/lib/protocolValidator';
import { MemoryStorage } from './appStorage';
import { ShapeLibrary, type ShapeProtocolRow } from './shapeLibrary';
import { ShapeTrust, CREATOR_SEED_KEY, TRUSTED_KEYS_KEY, qrModules, qrRead, isKeyText } from './shapeTrust';
import { openSealedItem } from './sealedFile';
import { restoreShapeState, sealedBackup } from './protocolBackup';

beforeAll(async () => { await initNppsCore(); });

const filled = (b: number) => (n: number) => new Uint8Array(n).fill(b);

function library(fill: number, rows: () => ShapeProtocolRow[] = () => []) {
  const kv = new MemoryStorage();
  return { kv, lib: new ShapeLibrary(kv, rows, () => [], new ShapeTrust(kv, filled(fill))) };
}

// Duty 90, ramp 2 ms: renders at any pulse rate the tests use.
const shape = (name: string, duty = 90): NPPulseShape => ({ name, dutyPercent: duty, rampMs: 2, curve: 'raised_cosine' });

function secretOf(passphrase: string): Uint8Array {
  const r = passphraseSecret(passphrase);
  if (!r.ok) throw new Error(r.reason);
  return r.secret;
}

describe('a shape one library shares is judged by another with the core\'s rules', () => {
  // @verifies REQ-NPPS-43#a
  it('is shown as unverified until its creator is trusted, then shows the name the person gave', () => {
    const a = library(7).lib;
    const b = library(3).lib;
    expect(a.add(shape('Slow swell'))).toBe('saved');
    const script = a.shareScript('Slow swell')!;
    expect(script).toContain('pulse_shape');
    expect(script).toContain('signature');
    const [offer] = b.previewImport(script);
    expect(offer.check.accepted).toBe(true);
    expect(offer.check.trust).toBe('unverified');
    expect(offer.check.fingerprint).toBe(a.trust.creatorIdentity().fingerprint);
    expect(b.trust.trust(a.trust.creatorIdentity().publicKey, 'Dr A')).toBe(true);
    const [after] = b.previewImport(script);
    expect(after.check.trust).toBe('trusted');
    expect(after.check.trustedName).toBe('Dr A');
    expect(b.acceptImport(after.shape)).toBe('saved');
    // The imported shape keeps its creator's key and signature, so a forward still names the creator.
    expect(b.userShapes[0].creatorKey).toBe(a.trust.creatorIdentity().publicKey);
    expect(b.shareScript('Slow swell')).toContain(a.trust.creatorIdentity().publicKey);
  });

  // @verifies REQ-NPPS-43#a
  it('is refused when altered after it was signed, and when it is not signed at all', () => {
    const a = library(7).lib;
    const b = library(3).lib;
    a.add(shape('Slow swell'));
    const script = a.shareScript('Slow swell')!;
    const altered = script.replace(/duty:\s*90%/, 'duty: 85%');
    expect(altered).not.toBe(script);
    const [bad] = b.previewImport(altered);
    expect(bad.check.accepted).toBe(false);
    expect(bad.check.reason).toBe('bad_signature');
    expect(b.acceptImport(bad.shape)).toBe('refused');
    const [unsigned] = b.previewImport('pulse_shape "Plain" {\n  duty: 90%\n  ramp: 2ms\n  curve: linear\n}\n');
    expect(unsigned.check.accepted).toBe(false);
    expect(unsigned.check.reason).toBe('unsigned');
  });

  // @verifies REQ-NPPS-43#a
  it('makes the QR code of the creator key from the core, and none for an empty text', () => {
    const { lib } = library(7);
    const qr = qrModules(lib.trust.creatorIdentity().publicKey)!;
    expect(qr.size).toBeGreaterThanOrEqual(21);
    expect(qr.rows).toHaveLength(qr.size);
    expect(qr.rows.every((r) => r.length === qr.size)).toBe(true);
    expect(qrModules('')).toBeNull();
  });

  // @verifies REQ-NPPS-43#a
  it('refuses to delete a used shape, offers to inactivate it, and an edit clones it and leaves the original', () => {
    const kv = new MemoryStorage();
    const holder: { rows: ShapeProtocolRow[] } = { rows: [] };
    const lib = new ShapeLibrary(kv, () => holder.rows, () => [], new ShapeTrust(kv, filled(7)));
    lib.add(shape('Slow swell'));
    const hash = lib.hash(lib.userShapes[0])!;
    holder.rows = [{ id: 'p1', draft: false, used: true, shape: 'Slow swell', shapeHash: hash }];
    expect(lib.delete('Slow swell')).toEqual({ kind: 'in_use', alternative: 'inactivate' });
    expect(lib.setActive('Slow swell', false)).toBe(true);
    expect(lib.pickRefusal('Slow swell')).toBe('inactive');
    expect(lib.pickable.map((s) => s.name)).not.toContain('Slow swell');
    const cloned = lib.edit('Slow swell', shape('x', 70), 'Slower');
    expect(cloned.kind).toBe('cloned');
    expect(lib.userShapes.map((s) => s.name)).toEqual(['Slow swell', 'Slower']);
    expect(lib.userShapes[0].dutyPercent).toBe(90);
    expect(lib.userShapes[1].creatorKey).toBeUndefined();
    expect(lib.edit('Slow swell', shape('x', 90), 'Same').kind).toBe('refused');
    // An unused shape deletes.
    holder.rows = [];
    expect(lib.delete('Slower')).toEqual({ kind: 'deleted' });
  });
});

describe('what the web keeps stays in memory', () => {
  // @verifies REQ-NPPS-43#b
  it('keeps the seed, trusted keys, shapes and lists in the store it was given, and nowhere in the browser', () => {
    const writes: string[] = [];
    const g = globalThis as unknown as { localStorage?: unknown; sessionStorage?: unknown };
    const spy = { setItem: (k: string) => { writes.push(k); }, getItem: () => null, removeItem: () => {} };
    const before = { l: g.localStorage, s: g.sessionStorage };
    g.localStorage = spy;
    g.sessionStorage = spy;
    try {
      const { kv, lib } = library(7);
      lib.add(shape('One'));
      lib.trust.creatorIdentity();
      lib.setActive('One', false);
      lib.setOffered('One', false);
      lib.trust.trust(library(3).lib.trust.creatorIdentity().publicKey, 'Colleague');
      expect(writes).toEqual([]);
      expect(kv.getItem(CREATOR_SEED_KEY)).toHaveLength(64);
      expect(kv.getItem(TRUSTED_KEYS_KEY)).toContain('Colleague');
      expect(kv.getItem('np_user_shapes')).toContain('One');
    } finally {
      g.localStorage = before.l;
      g.sessionStorage = before.s;
    }
  });

  // @verifies REQ-NPPS-43#b
  it('refuses a trusted key that is not 64 hexadecimal digits and saves nothing', () => {
    const { kv, lib } = library(7);
    expect(lib.trust.trust('abc', 'x')).toBe(false);
    expect(lib.trust.trust('zz'.repeat(32), 'x')).toBe(false);
    expect(lib.trust.trust('ab'.repeat(32), '  ')).toBe(false);
    expect(kv.getItem(TRUSTED_KEYS_KEY)).toBeNull();
  });
});

describe('the sealed backup carries the person\'s shapes and keys', () => {
  const noProtocols = { userProtocols: [] as NPProtocolEntry[] };

  // @verifies REQ-NPPS-43#c
  it('puts back the same creator key, the shapes, the inactive list and the trusted keys', () => {
    const first = library(7);
    first.lib.add(shape('Slow swell'));
    first.lib.setActive('Slow swell', false);
    const colleague = library(3).lib.trust.creatorIdentity().publicKey;
    first.lib.trust.trust(colleague, 'Dr B');
    const key = first.lib.trust.creatorIdentity().publicKey;

    const secret = secretOf('correct horse battery staple');
    const file = sealedBackup(noProtocols, secret, 'passphrase', first.lib);
    // A backup of only shapes and keys is made, and it is sealed: the seed is not in the text.
    expect(file).not.toBeNull();
    expect(file).not.toContain(first.kv.getItem(CREATOR_SEED_KEY)!);

    // A fresh page, with a different random source: nothing but the file brings the key back.
    const second = library(9);
    const opened = openSealedItem('protocols', file!, secretOf('correct horse battery staple'));
    expect(opened.ok).toBe(true);
    if (!opened.ok) return;
    expect(restoreShapeState(opened.item, second.lib)).toBe(1);
    expect(second.lib.trust.creatorIdentity().publicKey).toBe(key);
    expect(second.lib.userShapes.map((s) => s.name)).toEqual(['Slow swell']);
    expect(second.lib.isActive('Slow swell')).toBe(false);
    expect(second.lib.trust.trustedKeys).toEqual([{ publicKey: colleague, name: 'Dr B' }]);
  });

  // @verifies REQ-NPPS-43#c
  it('makes no backup when there is no protocol, no shape and no trusted key', () => {
    expect(sealedBackup(noProtocols, secretOf('correct horse battery staple'), 'passphrase', library(7).lib)).toBeNull();
  });

  // @verifies REQ-NPPS-43#d
  it('never carries the owner\'s withdrawn list, and ignores one found in a file', () => {
    const first = library(7);
    first.lib.add(shape('Slow swell'));
    first.lib.setOffered('Slow swell', false);
    expect(first.lib.exportState()).not.toHaveProperty('withdrawn');
    const file = sealedBackup(noProtocols, secretOf('correct horse battery staple'), 'passphrase', first.lib)!;
    const opened = openSealedItem('protocols', file, secretOf('correct horse battery staple'));
    if (!opened.ok) throw new Error('did not open');
    expect(JSON.stringify(opened.item)).not.toContain('withdrawn');
    const second = library(9);
    restoreShapeState({ shapes: { ...(opened.item.shapes as object), withdrawn: ['Slow swell'] } }, second.lib);
    expect(second.lib.isOffered('Slow swell')).toBe(true);
  });
});

describe('a protocol is checked against the shapes the person has', () => {
  function toneProtocol(shapeName: string | undefined, shapeHash?: string): NPProtocolEntry {
    const params = { ...defaultParams('audio_entrainment'), isochronicTonesHz: 10, binauralBeatsHz: undefined, ...(shapeName ? { shape: shapeName, shapeHash } : {}) };
    return {
      kind: 'single',
      protocol: {
        id: 'p', name: 'Tone', description: '', author: 'test', version: '1', tags: [],
        createdAt: '2026-01-01', modifiedAt: '2026-01-01', isPredefined: false,
        timingMode: { type: 'duration', seconds: 600 },
        modalities: [{ id: 'm', enabled: true, interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 }, modalityParams: { type: 'audio_entrainment', params } }],
      } as unknown as NPProtocolDefinition,
    };
  }
  const limits = { level: 'global' } as never;

  // @verifies REQ-NPPS-43#e
  it('accepts a protocol that names the person\'s own shape and refuses one that names a shape nobody defines', () => {
    const { lib } = library(7);
    lib.add(shape('Mine'));
    const hash = lib.hash(lib.userShapes[0])!;
    const errors = (name: string | undefined, h: string | undefined, shapes: readonly NPPulseShape[]) =>
      validateEntry(toneProtocol(name, h), limits, undefined, undefined, shapes).issues.filter((i) => i.severity === 'error').map((i) => i.parameterKey);
    expect(errors('Mine', hash, lib.shapes)).toEqual([]);
    expect(errors('Mine', hash, [])).not.toEqual([]);
    expect(errors(undefined, undefined, lib.shapes)).not.toEqual([]);
  });

  // @verifies REQ-NPPS-43#e
  it('flags a draft whose shape was inactivated, and never re-points it', () => {
    const kv = new MemoryStorage();
    const holder: { rows: ShapeProtocolRow[] } = { rows: [] };
    const lib = new ShapeLibrary(kv, () => holder.rows, () => [], new ShapeTrust(kv, filled(7)));
    lib.add(shape('Mine'));
    holder.rows = [{ id: 'd1', draft: true, used: false, shape: 'Mine', shapeHash: lib.hash(lib.userShapes[0])! }];
    expect(lib.draftErrors()).toEqual([]);
    lib.setActive('Mine', false);
    expect(lib.draftErrors()).toEqual([{ protocolId: 'd1', shape: 'Mine', error: 'shape_inactive' }]);
    lib.setActive('Mine', true);
    lib.setOffered('Mine', false);
    expect(lib.draftErrors()[0].error).toBe('shape_not_offered');
  });
});

describe('reading a key code (REQ-NPPS-44)', () => {
  beforeAll(async () => { await initNppsCore(); });

  const picture = (text: string, scale: number) => {
    const m = qrModules(text)!;
    const w = (m.size + 8) * scale;
    const px = new Uint8ClampedArray(w * w * 4).fill(255);
    for (let y = 0; y < m.size; y++) for (let x = 0; x < m.size; x++) if (m.rows[y][x] === '1') {
      for (let dy = 0; dy < scale; dy++) for (let dx = 0; dx < scale; dx++) {
        const i = (((y + 4) * scale + dy) * w + (x + 4) * scale + dx) * 4;
        px[i] = px[i + 1] = px[i + 2] = 0;
      }
    }
    return { w, px };
  };

  // @verifies REQ-NPPS-44#a
  it('reads back the key a code was made from', () => {
    const key = '3c'.repeat(32);
    const { w, px } = picture(key, 4);
    expect(qrRead(w, w, px)).toBe(key);
  });

  // @verifies REQ-NPPS-44#b
  it('finds nothing in a blank picture and refuses a wrong-sized one', () => {
    expect(qrRead(30, 30, new Uint8ClampedArray(30 * 30 * 4).fill(255))).toBeNull();
    expect(qrRead(3000, 3000, new Uint8ClampedArray(4))).toBeNull();
  });

  // @verifies REQ-NPPS-44#d
  it('accepts only 64 hexadecimal digits as a key', () => {
    expect(isKeyText('ab'.repeat(32))).toBe(true);
    expect(isKeyText('https://example.com/' + 'ab'.repeat(32))).toBe(false);
    expect(isKeyText('ab'.repeat(31))).toBe(false);
  });
});
