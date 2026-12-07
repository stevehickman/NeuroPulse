/*
 * The creator's key and the keys a person trusts, for the web app (`REQ-NPPS-39`, `OI-AUDIOHW-19` (p) to (r)). The same two values
 * the Kotlin apps keep (`NPShapeTrust`), kept the same way: the seed is 32 random bytes made on first use, handed to the core as a
 * secret beside the request and never inside it, and never shown; a screen is given the public key and its fingerprint. Every
 * signature, check and fingerprint is the core's (`shape_trust.rs`), so this file decides nothing (`CLAUDE.md` §22).
 *
 * Where the values live. This app keeps nothing in the browser (appStorage.ts, `REQ-SW03-18` (b)), so they live in the page's
 * memory and a reload makes a new creator key. The person keeps them through the sealed protocol backup, which carries them in
 * its `protocols` item (protocolBackup.ts); a key restored from it is the key as before.
 */

import { NppsRefusal, nppsMigration, nppsMigrationSecret } from '../../../../common/lib/nppsCore';
import type { NPPulseShape } from '../../../../common/types/protocol';
import type { KeyValueStorage } from './protocolLibrary';

export const CREATOR_SEED_KEY = "np.shapes.creator-seed";
export const TRUSTED_KEYS_KEY = "np.shapes.trusted-keys";

const SEED_BYTES = 32;
const KEY_HEX_LENGTH = 64;

export interface TrustedKey { publicKey: string; name: string }

/** What importing a shape would do, as the core answers (`shapeImportCheck`). */
export interface ImportCheck {
  accepted: boolean;
  reason?: string;
  hash?: string;
  creatorKey?: string;
  fingerprint?: string;
  trust?: 'trusted' | 'unverified';
  trustedName?: string;
  keyChanged: boolean;
}

const hex = (b: Uint8Array): string => Array.from(b, (x) => x.toString(16).padStart(2, '0')).join('');
const fromHex = (s: string): Uint8Array => Uint8Array.from(s.match(/../g) ?? [], (h) => parseInt(h, 16));

export type RandomBytes = (n: number) => Uint8Array;
const systemRandom: RandomBytes = (n) => crypto.getRandomValues(new Uint8Array(n));

export class ShapeTrust {
  constructor(private readonly kv: KeyValueStorage, private readonly random: RandomBytes = systemRandom) {}

  /** The seed as a fresh copy for one call, made and kept on first use. The caller overwrites it. */
  private seedBytes(): Uint8Array {
    const kept = this.kv.getItem(CREATOR_SEED_KEY);
    if (kept !== null && kept.length === SEED_BYTES * 2) return fromHex(kept);
    const fresh = this.random(SEED_BYTES);
    this.kv.setItem(CREATOR_SEED_KEY, hex(fresh));
    return fresh;
  }

  /** The creator's public key (64 hex digits) and its fingerprint (eight groups of four). Makes the key on first use. */
  creatorIdentity(): { publicKey: string; fingerprint: string } {
    const seed = this.seedBytes();
    try {
      const r = nppsMigrationSecret({ op: 'shapePublicKey', seed: { $secret: 0 } }, [seed]);
      r.secrets.forEach((s) => s.fill(0));
      return { publicKey: r.answer.publicKey, fingerprint: r.answer.fingerprint };
    } finally {
      seed.fill(0);
    }
  }

  /** `shape` with this person's key and a signature over its content hash. Signing again replaces an earlier signature. */
  sign(shape: NPPulseShape): NPPulseShape {
    const seed = this.seedBytes();
    try {
      const r = nppsMigrationSecret({ op: 'shapeSign', seed: { $secret: 0 }, shape }, [seed]);
      r.secrets.forEach((s) => s.fill(0));
      return { ...shape, creatorKey: r.answer.shape.creatorKey, signature: r.answer.shape.signature };
    } finally {
      seed.fill(0);
    }
  }

  /** What the core says of a shape arriving from outside, against the keys this person trusts. */
  importCheck(shape: NPPulseShape): ImportCheck {
    const a = nppsMigration({ op: 'shapeImportCheck', shape, trustedKeys: this.trustedKeys });
    return {
      accepted: a.accepted === true, reason: a.reason, hash: a.hash, creatorKey: a.creatorKey, fingerprint: a.fingerprint,
      trust: a.trust, trustedName: a.trustedName ?? undefined, keyChanged: a.keyChanged === true,
    };
  }

  /** The fingerprint a person reads out or compares for a public key (hex). Throws the core's refusal for a value that is not a key. */
  fingerprint(publicKey: string): string {
    return nppsMigration({ op: 'shapeFingerprint', publicKey }).fingerprint;
  }

  get trustedKeys(): TrustedKey[] {
    try {
      const parsed = JSON.parse(this.kv.getItem(TRUSTED_KEYS_KEY) ?? '[]');
      return Array.isArray(parsed) ? parsed.filter((k) => typeof k?.publicKey === 'string' && typeof k?.name === 'string') : [];
    } catch {
      return [];
    }
  }

  /**
   * Add a key the person chose to trust, under a name. A value that is not a 32-byte public key in hex, or an empty name, is
   * refused (false) and nothing is saved; trusting a key already listed renames it.
   */
  trust(publicKey: string, name: string): boolean {
    const key = publicKey.trim().toLowerCase();
    const label = name.trim();
    if (label === '' || key.length !== KEY_HEX_LENGTH || !/^[0-9a-f]+$/.test(key)) return false;
    this.save([...this.trustedKeys.filter((k) => k.publicKey !== key), { publicKey: key, name: label }]);
    return true;
  }

  /** Stop trusting a key. Shapes already imported stay as they are: trust is shown when a shape arrives, never rewrites one. */
  untrust(publicKey: string): void {
    this.save(this.trustedKeys.filter((k) => k.publicKey !== publicKey.trim().toLowerCase()));
  }

  private save(keys: TrustedKey[]): void {
    this.kv.setItem(TRUSTED_KEYS_KEY, JSON.stringify(keys));
  }

  /** What the sealed backup carries for the person (see protocolBackup.ts): the seed, made if need be, and the trusted keys. */
  exportKeys(): { creatorSeed: string; trustedKeys: TrustedKey[] } {
    const seed = this.seedBytes();
    try {
      return { creatorSeed: hex(seed), trustedKeys: this.trustedKeys };
    } finally {
      seed.fill(0);
    }
  }

  /** Put back what `exportKeys` wrote. A seed that is not 64 hex digits is ignored, and so is a trusted key that is not a key. */
  importKeys(kept: { creatorSeed?: unknown; trustedKeys?: unknown }): void {
    if (typeof kept.creatorSeed === 'string' && kept.creatorSeed.length === SEED_BYTES * 2 && /^[0-9a-f]+$/.test(kept.creatorSeed)) {
      this.kv.setItem(CREATOR_SEED_KEY, kept.creatorSeed);
    }
    if (Array.isArray(kept.trustedKeys)) {
      for (const k of kept.trustedKeys) if (typeof k?.publicKey === 'string' && typeof k?.name === 'string') this.trust(k.publicKey, k.name);
    }
  }
}

/** The modules of the QR code for `text`: `rows` is `size` strings of `size` characters, `1` for a dark module (`REQ-NPPS-42`). Null when it cannot be made. */
export function qrModules(text: string): { size: number; rows: string[] } | null {
  try {
    const a = nppsMigration({ op: 'qrEncode', text });
    return { size: a.size, rows: a.rows };
  } catch (e) {
    if (e instanceof NppsRefusal) return null;
    throw e;
  }
}

/** The most pixels of a picture the core reads (`MAX_PIXELS` in `qr.rs`, `UC-257`). */
export const QR_MAX_PIXELS = 2_000_000;

/**
 * The text of the first QR code in a picture, or null when there is none (`REQ-NPPS-44`). `rgba` is a canvas's pixels; the
 * brightness the core reads is made here, as the plain average of red, green and blue. A picture over `QR_MAX_PIXELS` is the
 * caller's to scale down first.
 */
export function qrRead(width: number, height: number, rgba: Uint8ClampedArray): string | null {
  const hex = '0123456789abcdef';
  let luma = '';
  for (let i = 0; i < width * height; i++) {
    const v = Math.round((rgba[i * 4] + rgba[i * 4 + 1] + rgba[i * 4 + 2]) / 3);
    luma += hex[v >> 4] + hex[v & 15];
  }
  try {
    const a = nppsMigration({ op: 'qrDecode', width, height, luma });
    return a.found ? (a.text as string) : null;
  } catch (e) {
    if (e instanceof NppsRefusal) return null;
    throw e;
  }
}

/** True when `text` is what a creator's key code carries: 64 hexadecimal digits, which the trusted-keys field takes. */
export function isKeyText(text: string): boolean {
  return /^[0-9a-fA-F]{64}$/.test(text.trim());
}
