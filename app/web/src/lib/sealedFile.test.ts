// The React app's sealed files (REQ-SW03-18 (d), OI-PRIV-79): the protocol backup and the limits download are written only
// sealed, open only with the code or passphrase they were sealed under, and a plain file still opens as before.
import { beforeAll, describe, expect, it } from 'vitest';
import { initNppsCore } from '../../../../common/lib/nppsCore';
import { newRecoveryCode, passphraseSecret, recoveryCodeSecret } from '../../../../common/lib/bundleKey';
import { openSealedFile, sealFile, sealedFileMethod } from './sealedFile';
import { BACKUP_FILE_NAME, backupText, openBackup, sealedBackup } from './protocolBackup';
import { limitsFileName, limitsStore, newLimitsSet } from './limitsStore';
import { defaultParams, type NPProtocolDefinition, type NPProtocolEntry } from '../../../../common/types/protocol';
import { MemoryStorage } from './appStorage';
import { ProtocolLibrary } from './protocolLibrary';

beforeAll(async () => { await initNppsCore(); });

// Any .npps-shaped text: the seal does not read it.
const PROTOCOL = `
protocol "Sealed test" {
  version "1.0.0"
  modality pbm_transcranial
  duration 10min
  wavelength 810nm
  power_density 20mW/cm2
}
`;

function entry(id: string, name: string): NPProtocolEntry {
  return {
    kind: 'single',
    protocol: {
      id, name, description: '', author: 'test', version: '1', tags: [],
      createdAt: '2026-01-01', modifiedAt: '2026-01-01', isPredefined: false,
      timingMode: { type: 'duration', seconds: 600 },
      modalities: [{
        id: 'm1', enabled: true, interval: { intervalOnSeconds: 0, intervalOffSeconds: 0 },
        modalityParams: { type: 'bes_tacs', params: defaultParams('bes_tacs') },
      }],
    } as unknown as NPProtocolDefinition,
  };
}

function secretOf(passphrase: string): Uint8Array {
  const r = passphraseSecret(passphrase);
  if (!r.ok) throw new Error(r.reason);
  return r.secret;
}

describe('a sealed file opens only with its code or passphrase', () => {
  // @verifies REQ-SW03-18#d
  it('seals .npps text so the text is not in the file, and opens it with the same passphrase', () => {
    const secret = secretOf('correct horse battery staple');
    const file = sealFile('protocols', PROTOCOL, secret, 'passphrase');
    expect(file).not.toContain('Sealed test');
    expect(file).not.toContain('pbm_transcranial');
    expect(sealedFileMethod(file)).toMatchObject({ method: 'passphrase' });
    expect(openSealedFile('protocols', file, secret)).toEqual({ ok: true, npps: PROTOCOL });
    secret.fill(0);
  });

  // @verifies REQ-SW03-18#d
  it('opens nothing for a wrong passphrase, an edited file or a file of the other kind', () => {
    const secret = secretOf('correct horse battery staple');
    const file = sealFile('limitsProfiles', PROTOCOL, secret, 'passphrase');
    const wrong = secretOf('a different passphrase entirely');
    expect(openSealedFile('limitsProfiles', file, wrong)).toEqual({ ok: false, reason: 'authentication_failed' });
    const last = file.at(-1) === '0' ? '1' : '0';
    expect(openSealedFile('limitsProfiles', file.slice(0, -1) + last, secret)).toEqual({ ok: false, reason: 'authentication_failed' });
    expect(openSealedFile('protocols', file, secret)).toEqual({ ok: false, reason: 'wrong_file' });
    secret.fill(0);
    wrong.fill(0);
  });

  // @verifies REQ-SW03-18#d
  it('seals under a new recovery code, and asks for a code when the file is opened', () => {
    const code = newRecoveryCode();
    const file = sealFile('protocols', PROTOCOL, code.secret, 'recoveryCode');
    code.secret.fill(0);
    expect(sealedFileMethod(file)).toMatchObject({ method: 'recoveryCode' });
    const typed = recoveryCodeSecret(code.text);
    if (!typed.ok) throw new Error(typed.reason);
    expect(openSealedFile('protocols', file, typed.secret)).toEqual({ ok: true, npps: PROTOCOL });
    typed.secret.fill(0);
  });

  // @verifies REQ-SW03-18#d
  it('reads a plain .npps file as not sealed, so it opens with no code as before', () => {
    expect(sealedFileMethod(PROTOCOL)).toBeNull();
  });
});

describe('the backup and the limits download are written only sealed', () => {
  // @verifies REQ-SW03-18#d
  it('writes the protocol backup sealed, and it opens back into a fresh library', () => {
    const mine = new ProtocolLibrary(new MemoryStorage());
    mine.saveUserProtocol(entry('a', 'Alpha'));
    const secret = secretOf('correct horse battery staple');
    const file = sealedBackup(mine, secret, 'passphrase')!;
    expect(BACKUP_FILE_NAME.endsWith('.npps')).toBe(false);
    expect(file).not.toContain('Alpha');
    const opened = openSealedFile('protocols', file, secret);
    secret.fill(0);
    expect(opened).toEqual({ ok: true, npps: backupText(mine) });
    const fresh = new ProtocolLibrary(new MemoryStorage());
    expect(openBackup(fresh, (opened as { npps: string }).npps)).toEqual({ opened: 1, refused: 0, unreadable: false });
  });

  // @verifies REQ-SW03-18#d
  it('has nothing to seal when the person has no protocols', () => {
    const secret = secretOf('correct horse battery staple');
    expect(sealedBackup(new ProtocolLibrary(new MemoryStorage()), secret, 'passphrase')).toBeNull();
    secret.fill(0);
  });

  // @verifies REQ-SW03-18#d
  it('writes a limits download sealed, as the share form, and it reads back as the same limits', () => {
    const set = { ...newLimitsSet('individual'), name: 'Alex Example' };
    const secret = secretOf('correct horse battery staple');
    const file = limitsStore.sealedLimitsFile(set, secret, 'passphrase');
    expect(limitsFileName(set).endsWith('.npps')).toBe(false);
    expect(file).not.toContain('limits');
    const opened = openSealedFile('limitsProfiles', file, secret);
    secret.fill(0);
    expect(opened).toEqual({ ok: true, npps: limitsStore.shareLimitsAsNPPS(set) });
    expect(limitsStore.importLimitsFromNPPS((opened as { npps: string }).npps).level).toBe('individual');
  });
});
