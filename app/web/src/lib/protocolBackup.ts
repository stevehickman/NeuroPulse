// Save and open the person's protocols as one .npps file. The app keeps nothing in the browser (appStorage.ts), so this file is
// how a person keeps their work from one visit to the next (REQ-SW03-18 (b)). The file is sealed under a recovery code or
// passphrase only the person holds (REQ-SW03-18 (d), sealedFile.ts): their own protocols say something about them.
// A plain .npps file (a share copy, or a backup an earlier build wrote) still opens, with no code.
//
// What the file carries is the protocols and composites as the .npps format writes them. What it cannot carry is the library's
// bookkeeping, which is not in that format: which families have been used (SWR-WO-02), which the owner archived (SWR-WO-01) and
// which protocol was cloned from which (SWR-PL-06). A protocol opened from a file starts as unused and offered, so a family
// that was used and locked before the reload can be edited in place afterwards. That is the cost of keeping nothing in the browser.

import { serializeNPPS, shareNPPS } from '../../../../common/lib/nppsSerializer';
import { parseNPPS } from '../../../../common/lib/nppsParser';
import type { ProtocolLibrary } from './protocolLibrary';
import { sealFile } from './sealedFile';
import type { BundleKeyMethod } from '../../../../common/lib/bundleKey';

/** The sealed backup's name: not `.npps`, because what it holds is a sealed bundle, not .npps text. */
export const BACKUP_FILE_NAME = 'neurone-protocols.npbk';

/** The user's protocols as .npps text, or null when there are none to save. Throws if one cannot be written. */
export function backupText(library: Pick<ProtocolLibrary, 'userProtocols'>): string | null {
  const mine = library.userProtocols;
  return mine.length === 0 ? null : serializeNPPS(mine);
}

/**
 * The backup file: the user's protocols sealed under `secret` (from bundleKey.ts for `method`), or null when there are none.
 * The secret stays the caller's to overwrite. This is the only form *Save my protocols* writes (REQ-SW03-18 (d)).
 */
export function sealedBackup(library: Pick<ProtocolLibrary, 'userProtocols'>, secret: Uint8Array, method: BundleKeyMethod): string | null {
  const text = backupText(library);
  return text === null ? null : sealFile('protocols', text, secret, method);
}

export const SHARE_FILE_NAME = 'neurone-protocols-shared.npps';

/**
 * The user's protocols as a file for someone else (SWR-WO-07), or null when there are none: the share form, which carries no
 * used flag and whose ids are new, so a copy cannot be matched to this library or to another copy.
 */
export function shareText(library: Pick<ProtocolLibrary, 'userProtocols'>): string | null {
  const mine = library.userProtocols;
  return mine.length === 0 ? null : shareNPPS(mine);
}

export interface OpenResult {
  /** Protocols saved into the library. */
  opened: number;
  /** Protocols the library's rules refused (a read-only protocol, a used family, a variant that exists). */
  refused: number;
  /** The text was not a readable .npps file; nothing was changed. */
  unreadable: boolean;
}

/** Open protocols from .npps text. A file that does not parse changes nothing. */
export function openBackup(library: Pick<ProtocolLibrary, 'saveUserProtocol'>, text: string): OpenResult {
  let entries;
  try {
    entries = parseNPPS(text);
  } catch {
    return { opened: 0, refused: 0, unreadable: true };
  }
  let opened = 0;
  let refused = 0;
  for (const entry of entries) {
    if (library.saveUserProtocol(entry).kind === 'saved') opened++;
    else refused++;
  }
  return { opened, refused, unreadable: false };
}
