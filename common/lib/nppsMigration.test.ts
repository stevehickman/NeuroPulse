/**
 * The migration rules, through the TypeScript wrapper over the shared core (neurone_npps_core::migration, SWR-MG). The Rust
 * tests hold the rules and the claim race; this holds the WebAssembly path every web build calls.
 */
import { describe, expect, it } from 'vitest';
import { initNppsCore, nppsMigration, nppsMigrationSecret } from './nppsCore';

// A key goes to the core beside the request as bytes, never as text in it (SWR-MG-32).
const fromHex = (h: string) => Uint8Array.from(h.match(/../g) ?? [], (b) => parseInt(b, 16));
const toHex = (b: Uint8Array) => Array.from(b, (x) => x.toString(16).padStart(2, '0')).join('');
const text = (t: string) => new TextEncoder().encode(t);
const ref = { $secret: 0 };

describe('nppsMigration', () => {
  // @verifies SWR-MG-05
  it('refuses a bundle of a newer format version whole', async () => {
    await initNppsCore();
    const r = nppsMigration({ op: 'readHeader', header: { kind: 'migrate', formatVersion: 99 } });
    expect(r.ok).toBe(false);
    expect(r.reason).toBe('newer_version');
  });

  // @verifies SWR-MG-03
  it('names what the nightly kind leaves out', async () => {
    await initNppsCore();
    const r = nppsMigration({ op: 'inventory', kind: 'uhdr' });
    expect(r.omitted).toContain('protocols');
    expect(r.omitted).toContain('limitsProfiles');
    expect(r.carried).toContain('withdrawalState');
  });

  // @verifies SWR-MG-04
  it('keeps a withdrawal across a restore', async () => {
    await initNppsCore();
    const r = nppsMigration({
      op: 'mergeWithdrawal',
      local: {},
      incoming: { blanketConsentWithdrawnAt: '2026-03-01#000001' },
    });
    expect(r.blanketConsentWithdrawnAt).toBe('2026-03-01#000001');
  });

  // @verifies SWR-MG-02
  it('seals and opens a bundle through WebAssembly, and refuses a wrong key', async () => {
    await initNppsCore();
    const key = '000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f';
    const nonce = 'a0a1a2a3a4a5a6a7a8a9aaab';
    const items = { sessionHistory: [{ id: 1 }], withdrawalState: { blanketConsentWithdrawnAt: null } };
    const kdf = nppsMigration({ op: 'bundleKdf', method: 'passphrase', salt: '5a'.repeat(32) }).kdf;
    const sealed = nppsMigrationSecret({ op: 'sealBundle', kind: 'uhdr', epoch: 1, key: ref, nonce, items, kdf }, [fromHex(key)]).answer;
    expect(nppsMigrationSecret({ op: 'openBundle', seenEpoch: 0, bundle: sealed.bundle, key: ref }, [fromHex(key)]).answer.items).toEqual(items);
    const wrong = nppsMigrationSecret({ op: 'openBundle', seenEpoch: 0, bundle: sealed.bundle, key: ref }, [fromHex('ff'.repeat(32))]).answer;
    expect(wrong).toEqual({ ok: false, reason: 'authentication_failed' });
  });

  // @verifies SWR-MG-29#c
  it('refuses a bundle older than the caller has seen, through WebAssembly, and returns nothing from it', async () => {
    await initNppsCore();
    const key = '00'.repeat(32);
    const kdf = nppsMigration({ op: 'bundleKdf', method: 'passphrase', salt: '5a'.repeat(32) }).kdf;
    const k = [fromHex(key)];
    const sealed = nppsMigrationSecret({ op: 'sealBundle', kind: 'uhdr', epoch: 3, key: ref, nonce: '11'.repeat(12), items: { sessionHistory: [] }, kdf }, k).answer;
    expect(sealed.epoch).toBe(3);
    expect(nppsMigrationSecret({ op: 'openBundle', seenEpoch: 5, bundle: sealed.bundle, key: ref }, k).answer).toEqual({ ok: false, reason: 'older_bundle', epoch: 3, seenEpoch: 5 });
    expect(nppsMigrationSecret({ op: 'openBundle', seenEpoch: 3, bundle: sealed.bundle, key: ref }, k).answer).toMatchObject({ ok: true, epoch: 3 });
    // The check is not optional: a request that leaves the number out is refused, not opened.
    expect(() => nppsMigrationSecret({ op: 'openBundle', bundle: sealed.bundle, key: ref }, k)).toThrow();
    expect(() => nppsMigrationSecret({ op: 'sealBundle', kind: 'uhdr', key: ref, nonce: '11'.repeat(12), items: {}, kdf }, k)).toThrow();
  });

  // @verifies SWR-MG-05
  it('reads the kind and version of a bundle with no key', async () => {
    await initNppsCore();
    const key = '00'.repeat(32);
    const kdf = nppsMigration({ op: 'bundleKdf', method: 'recoveryCode', salt: '5a'.repeat(32) }).kdf;
    const sealed = nppsMigrationSecret({ op: 'sealBundle', kind: 'migrate', epoch: 1, key: ref, nonce: '11'.repeat(12), items: { protocols: [] }, kdf }, [fromHex(key)]).answer;
    const h = nppsMigration({ op: 'readBundleHeader', bundle: sealed.bundle });
    expect(h).toMatchObject({ ok: true, kind: 'migrate', formatVersion: 1, bundleHash: sealed.bundleHash, method: 'recoveryCode' });
  });

  // @verifies SWR-MG-02
  it('writes a recovery code a person can read back, and finds a typing error', async () => {
    await initNppsCore();
    const bytes = Array.from({ length: 32 }, (_, i) => (i * 37 + 11) & 255)
      .map((b) => b.toString(16).padStart(2, '0'))
      .join('');
    const { code } = nppsMigrationSecret({ op: 'encodeRecoveryCode', bytes: ref }, [fromHex(bytes)]).answer;
    expect(code).toMatch(/^([0-9A-Z]{4}-){13}[0-9A-Z]{4}$/);
    const parsed = nppsMigrationSecret({ op: 'parseRecoveryCode', code: ref }, [text(code.toLowerCase())]);
    expect(toHex(parsed.secrets[0])).toBe(bytes);
    const typo = (code[0] === '2' ? '3' : '2') + code.slice(1);
    expect(nppsMigrationSecret({ op: 'parseRecoveryCode', code: ref }, [text(typo)]).answer).toEqual({ ok: false, reason: 'bad_checksum' });
  });

  // @verifies SWR-MG-02
  it('normalises a passphrase and refuses a short one', async () => {
    await initNppsCore();
    const a = nppsMigrationSecret({ op: 'passphraseSecret', passphrase: ref }, [text('caf\u00e9 au lait noir')]);
    const b = nppsMigrationSecret({ op: 'passphraseSecret', passphrase: ref }, [text('cafe\u0301 au lait noir')]);
    expect(toHex(a.secrets[0])).toBe(toHex(b.secrets[0]));
    expect(nppsMigrationSecret({ op: 'passphraseSecret', passphrase: ref }, [text('too short')]).answer).toMatchObject({ ok: false, reason: 'too_short' });
  });

  // @verifies SWR-MG-05
  it('refuses a header that asks for a cheaper derivation', async () => {
    await initNppsCore();
    const kdf = nppsMigration({ op: 'bundleKdf', method: 'passphrase', salt: '5a'.repeat(32) }).kdf;
    expect(kdf).toMatchObject({ algorithm: 'argon2id', memoryKiB: 65536, iterations: 4, parallelism: 1, outputLength: 32 });
    expect(() =>
      nppsMigrationSecret({ op: 'sealBundle', kind: 'uhdr', epoch: 1, key: ref, nonce: '11'.repeat(12), items: {}, kdf: { ...kdf, memoryKiB: 8 } }, [new Uint8Array(32)]),
    ).toThrow();
  });

  // @verifies SWR-MG-32#h
  it('refuses a key, a seed and a passphrase given as text, by name, and takes the same as bytes', async () => {
    await initNppsCore();
    const refused = (request: { op: string; [field: string]: unknown }) => {
      try { return String(nppsMigration(request).reason ?? 'accepted'); } catch (e) { return (e as Error).message; }
    };
    expect(refused({ op: 'sealValue', key: '00'.repeat(32), nonce: '11'.repeat(12), name: 'np.n', value: 'v' })).toContain('hex_key_refused');
    expect(refused({ op: 'ed25519Sign', seed: '07'.repeat(32), message: '00' })).toContain('hex_key_refused');
    expect(refused({ op: 'passphraseSecret', passphrase: 'correct horse battery staple' })).toContain('hex_key_refused');
    const sealed = nppsMigrationSecret({ op: 'sealValue', key: ref, nonce: '11'.repeat(12), name: 'np.n', value: 'v' }, [new Uint8Array(32)]).answer;
    expect(typeof sealed.sealed).toBe('string');
  });
});
