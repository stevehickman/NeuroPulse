// A file the React app gives the person, sealed under a recovery code or a passphrase only they hold (REQ-SW03-18 (d),
// OI-PRIV-79: the principal, 2026-11-30, option A). The protocol backup and every limits download say something about the
// person (CLAUDE.md §5.1: when in doubt, UHDR), and a copy in a downloads folder, a synced folder or an email is read by
// anything that can read that place. The other apps seal their backups the same way (SWR-MG-02).
//
// Nothing here is cryptography (CLAUDE.md §22). The secret's rules and the Argon2id key are the shared core's, through
// common/lib/bundleKey.ts; the AES-256-GCM seal and open are the core's `sealBundle` and `openBundle`, the same bundle
// format the other apps' backups use. The key stays in the core as a handle and is released before this returns
// (SWR-MG-32 (b)); the secret is bytes the caller holds and overwrites when done (SWR-MG-32 (a)).
//
// The file is the bundle as lower-case hex text. It is the web's own file, opened by the web: one item (`protocols` or
// `limitsProfiles`) holding the .npps text under `npps`. The web keeps no record of what it has sealed, so every file is
// epoch 1 and opening one checks against epoch 0.

import { deriveBundleKey, newKdf, releaseBundleKey, systemRandom, type BundleKeyMethod, type RandomBytes } from '../../../../common/lib/bundleKey';
import { nppsMigration } from '../../../../common/lib/nppsCore';

/** Which item of the bundle the file carries: the protocol backup or a limits download. */
export type SealedItem = 'protocols' | 'limitsProfiles';

/** Why a sealed file did not open. A wrong code and an edited file are the same answer by design (SWR-MG-05). */
export type OpenFailure = 'authentication_failed' | 'malformed' | 'wrong_file' | 'newer_version';

const BUNDLE_MAGIC_HEX = '4e50424b'; // "NPBK", the core's bundle magic
const NONCE_BYTES = 12;
const hex = (bytes: Uint8Array): string => Array.from(bytes, (b) => b.toString(16).padStart(2, '0')).join('');

/**
 * Seal .npps text as a file. `secret` comes from `bundleKey.ts` for `method`, and stays the caller's to overwrite. `extra` is more of the
 * item's own content, sealed beside the text (the protocol backup carries the person's pulse shape state this way, protocolBackup.ts).
 */
export function sealFile(item: SealedItem, npps: string, secret: Uint8Array, method: BundleKeyMethod, random: RandomBytes = systemRandom, extra: Record<string, unknown> = {}): string {
  const kdf = newKdf(method, random);
  const nonce = random(NONCE_BYTES);
  if (nonce.length !== NONCE_BYTES) throw new Error(`The random source gave ${nonce.length} bytes, not ${NONCE_BYTES}`);
  const key = deriveBundleKey(secret, kdf);
  try {
    return nppsMigration({ op: 'sealBundle', kind: 'migrate', epoch: 1, key, nonce: hex(nonce), kdf, items: { [item]: { ...extra, npps } } }).bundle;
  } finally {
    releaseBundleKey(key);
  }
}

/**
 * Which secret a file asks for, read from its header with no key: `null` when the text is not a sealed file at all (a
 * plain .npps file, which opens as before). A sealed file whose header the core refuses reports that reason instead.
 */
export function sealedFileMethod(text: string): { method: BundleKeyMethod; kdf: Record<string, unknown> } | { refused: OpenFailure } | null {
  const body = text.trim().toLowerCase();
  if (!body.startsWith(BUNDLE_MAGIC_HEX) || !/^[0-9a-f]+$/.test(body)) return null;
  const h = nppsMigration({ op: 'readBundleHeader', bundle: body });
  if (h.ok !== true) return { refused: h.reason === 'newer_version' ? 'newer_version' : 'malformed' };
  return { method: h.method as BundleKeyMethod, kdf: h.kdf };
}

/** Open a sealed file with the person's secret. The .npps text comes back only when the file opened and carries `item`. */
export function openSealedFile(item: SealedItem, text: string, secret: Uint8Array): { ok: true; npps: string } | { ok: false; reason: OpenFailure } {
  const r = openSealedItem(item, text, secret);
  return r.ok ? { ok: true, npps: r.npps } : r;
}

/** `openSealedFile`, and the whole item as well: what was sealed beside the text (the protocol backup's pulse shape state, protocolBackup.ts). */
export function openSealedItem(item: SealedItem, text: string, secret: Uint8Array): { ok: true; npps: string; item: Record<string, unknown> } | { ok: false; reason: OpenFailure } {
  const header = sealedFileMethod(text);
  if (header === null) return { ok: false, reason: 'malformed' };
  if ('refused' in header) return { ok: false, reason: header.refused };
  const body = text.trim().toLowerCase();
  let key;
  try {
    key = deriveBundleKey(secret, header.kdf);
  } catch {
    return { ok: false, reason: 'malformed' };
  }
  try {
    const r = nppsMigration({ op: 'openBundle', seenEpoch: 0, bundle: body, key });
    if (r.ok !== true) return { ok: false, reason: r.reason === 'authentication_failed' ? 'authentication_failed' : r.reason === 'newer_version' ? 'newer_version' : 'malformed' };
    const npps = r.items?.[item]?.npps;
    if (typeof npps !== 'string') return { ok: false, reason: 'wrong_file' };
    return { ok: true, npps, item: r.items[item] };
  } finally {
    releaseBundleKey(key);
  }
}
