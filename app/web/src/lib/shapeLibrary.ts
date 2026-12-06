/*
 * The pulse shapes the web app keeps and the rules it asks the core about them (`REQ-NPPS-38`, `REQ-NPPS-40`, `REQ-NPPS-41`,
 * `OI-AUDIOHW-19`). What a shape may and may not do is decided once, in the core's library entry (`shape_library.rs`), so the
 * apps cannot disagree: a used shape is not deleted, an inactive or not-offered one is not picked, an edit clones. This file keeps
 * the state, builds the rows the core is given, and calls. It mirrors `NPProtocolLibrary`'s shape functions, Kotlin's.
 *
 * Like the protocol library (appStorage.ts), nothing here is written to the browser: the shapes, the inactive list and the owner's
 * withdrawn list are the page's memory. The sealed backup carries the person's shapes, inactive list and keys (protocolBackup.ts);
 * the owner's withdrawn list is never in it (`REQ-SHDR-10`).
 */

import type { NPPulseShape } from '../../../../common/types/protocol';
import { entryId } from '../../../../common/types/protocol';
import { NppsRefusal, nppsLibrary, nppsSerialize } from '../../../../common/lib/nppsCore';
import { parseNPPSFile } from '../../../../common/lib/nppsParser';
import { appStorage } from './appStorage';
import { getPredefinedNamespace } from './predefinedProtocols';
import { protocolLibrary } from './protocolLibrary';
import type { KeyValueStorage } from './protocolLibrary';
import { ShapeTrust, type ImportCheck } from './shapeTrust';

const USER_SHAPES_KEY = 'np_user_shapes';
export const INACTIVE_SHAPES_KEY = "np.shapes.inactive";
/** The shapes the warranty owner does not offer on this helmet, by name. */
const WITHDRAWN_SHAPES_KEY = 'np_withdrawn_shapes';

/** A protocol as the core's shape rules are given it: `{id, draft, used, shape?, shapeHash?}`. */
export interface ShapeProtocolRow { id: string; draft: boolean; used: boolean; shape?: string; shapeHash?: string }

/** Why a shape was not saved. */
export type ShapeSave = 'saved' | 'name_taken' | 'refused';
export type ShapeDelete = { kind: 'deleted' } | { kind: 'not_found' } | { kind: 'in_use'; alternative: 'inactivate' };
export type ShapeEdit = { kind: 'cloned'; shape: NPPulseShape } | { kind: 'not_found' } | { kind: 'refused'; message: string };

/** A draft protocol and why its shape no longer fits (`shape_missing`, `shape_inactive`, `shape_not_offered`, `shape_edited`). */
export interface ShapeDraftError { protocolId: string; shape: string; error: string }

/** One shape in a file being imported, with what the core says of it. Nothing is saved until `acceptImport`. */
export interface ShapeImportOffer { shape: NPPulseShape; check: ImportCheck; nameTaken: boolean }

function protocolRowsOfLibrary(): ShapeProtocolRow[] {
  const rows: ShapeProtocolRow[] = [];
  for (const e of protocolLibrary.allProtocols) {
    if (e.kind !== 'single') continue;
    const audio = e.protocol.modalities.find((m) => m.modalityParams.type === 'audio_entrainment')?.modalityParams.params as
      | { shape?: string; shapeHash?: string }
      | undefined;
    const used = protocolLibrary.isUsed(e);
    rows.push({ id: entryId(e), draft: !used, used, ...(audio?.shape ? { shape: audio.shape } : {}), ...(audio?.shapeHash ? { shapeHash: audio.shapeHash } : {}) });
  }
  return rows;
}

export class ShapeLibrary {
  readonly trust: ShapeTrust;
  private _user: NPPulseShape[] = [];
  private _listeners: Array<() => void> = [];

  constructor(
    private readonly kv: KeyValueStorage = appStorage,
    private readonly protocolRows: () => ShapeProtocolRow[] = protocolRowsOfLibrary,
    private readonly shipped: () => NPPulseShape[] = () => [...(getPredefinedNamespace()?.pulseShapes.values() ?? [])],
    trust?: ShapeTrust,
  ) {
    this.trust = trust ?? new ShapeTrust(kv);
    try {
      const parsed = JSON.parse(kv.getItem(USER_SHAPES_KEY) ?? '[]');
      if (Array.isArray(parsed)) this._user = parsed;
    } catch {
      this._user = [];
    }
  }

  // ── What there is ──────────────────────────────────────────────────────────

  get userShapes(): NPPulseShape[] { return [...this._user]; }

  /** Every shape a protocol may name: the shipped ones, then the person's own. */
  get shapes(): NPPulseShape[] { return [...this.shipped(), ...this._user]; }

  subscribe(listener: () => void): () => void {
    this._listeners.push(listener);
    return () => { this._listeners = this._listeners.filter((l) => l !== listener); };
  }

  private changed(): void {
    this.kv.setItem(USER_SHAPES_KEY, JSON.stringify(this._user));
    for (const l of this._listeners) l();
  }

  /** The shape's content hash, or null when its figures cannot be rendered. */
  hash(shape: NPPulseShape): string | null {
    try {
      return nppsLibrary({ op: 'shapeHash', shape }).hash;
    } catch (e) {
      if (e instanceof NppsRefusal) return null;
      throw e;
    }
  }

  /** `points` samples of one period of the envelope at `rateHz`, the curve the hub's synthesis renders (`REQ-NPPS-38` (e)). Null when it cannot be rendered. */
  preview(shape: NPPulseShape, rateHz: number, points: number): { samples: number[]; periodMs: number } | null {
    try {
      const a = nppsLibrary({ op: 'shapePreview', shape, rateHz, points });
      return { samples: a.samples, periodMs: a.periodMs };
    } catch (e) {
      if (e instanceof NppsRefusal) return null;
      throw e;
    }
  }

  // ── Saving ─────────────────────────────────────────────────────────────────

  /** Add a shape of the person's own. A name any shape already has is refused; a shape that cannot be rendered is refused. */
  add(shape: NPPulseShape): ShapeSave {
    const name = shape.name.trim();
    if (name === '' || this.shapes.some((s) => s.name === name)) return 'name_taken';
    if (this.hash(shape) === null) return 'refused';
    this._user.push({ ...shape, name });
    this.changed();
    return 'saved';
  }

  // ── Active, and the owner's offering ───────────────────────────────────────

  private list(key: string): Set<string> {
    try {
      const p = JSON.parse(this.kv.getItem(key) ?? '[]');
      return new Set(Array.isArray(p) ? p.filter((x) => typeof x === 'string') : []);
    } catch {
      return new Set();
    }
  }

  private setList(key: string, names: Set<string>): void {
    this.kv.setItem(key, JSON.stringify([...names].sort()));
    for (const l of this._listeners) l();
  }

  isActive(name: string): boolean { return !this.list(INACTIVE_SHAPES_KEY).has(name); }

  /** Inactivate or re-enable a shape. Inactive, it cannot be named by a protocol newly defined; one that already names it keeps working. */
  setActive(name: string, active: boolean): boolean {
    if (!this.shapes.some((s) => s.name === name)) return false;
    const next = this.list(INACTIVE_SHAPES_KEY);
    if (active) next.delete(name); else next.add(name);
    this.setList(INACTIVE_SHAPES_KEY, next);
    return true;
  }

  isOffered(name: string): boolean { return !this.list(WITHDRAWN_SHAPES_KEY).has(name); }

  /** The warranty owner's offering (`REQ-NPPS-40`): a shape not offered acts as inactive on this helmet. */
  setOffered(name: string, offered: boolean): void {
    const next = this.list(WITHDRAWN_SHAPES_KEY);
    if (offered) next.delete(name); else next.add(name);
    this.setList(WITHDRAWN_SHAPES_KEY, next);
  }

  // ── The core's rules ───────────────────────────────────────────────────────

  private shapeRows(): object[] {
    const inactive = this.list(INACTIVE_SHAPES_KEY);
    const rows: object[] = [];
    for (const s of this.shapes) {
      const hash = this.hash(s);
      if (hash !== null) rows.push({ name: s.name, hash, active: !inactive.has(s.name) });
    }
    return rows;
  }

  private withdrawn(): string[] { return [...this.list(WITHDRAWN_SHAPES_KEY)]; }

  /** Why a shape may not be named by a protocol being defined now (`missing`, `inactive`, `not_offered`), or null when it may. */
  pickRefusal(name: string): string | null {
    const a = nppsLibrary({ op: 'shapePickCheck', name, shapes: this.shapeRows(), ownerWithdrawn: this.withdrawn() });
    return a.allowed === true ? null : (a.reason ?? 'missing');
  }

  /** The shapes a new protocol may name now: they exist, are active, and are offered. */
  get pickable(): NPPulseShape[] { return this.shapes.filter((s) => this.pickRefusal(s.name) === null); }

  /** The user protocols that name a shape, by id. */
  draftErrors(): ShapeDraftError[] {
    const a = nppsLibrary({ op: 'shapeDraftErrors', shapes: this.shapeRows(), protocols: this.protocolRows(), ownerWithdrawn: this.withdrawn() });
    return (a.errors as Array<{ protocolId: string; shape: string; error: string }>).map((e) => ({ protocolId: e.protocolId, shape: e.shape, error: e.error }));
  }

  /** Delete a shape the person has, unless a used protocol names it: the core's rule, and the answer then is to inactivate it (`REQ-NPPS-38` (m)). */
  delete(name: string): ShapeDelete {
    const i = this._user.findIndex((s) => s.name === name);
    if (i < 0) return { kind: 'not_found' };
    const check = nppsLibrary({ op: 'shapeDeleteCheck', name, shapes: this.shapeRows(), protocols: this.protocolRows() });
    if (check.allowed !== true) return { kind: 'in_use', alternative: 'inactivate' };
    this._user.splice(i, 1);
    this.changed();
    return { kind: 'deleted' };
  }

  /**
   * Edit a shape by cloning it: `edited` carries the new figures and labels. The original stays as it was and the clone gets a name no
   * other shape has (`newName`, or the original's with " (edited)"), no creator key and no signature (`REQ-NPPS-38` (d)). An edit that
   * changes no figure is refused.
   */
  edit(name: string, edited: NPPulseShape, newName?: string): ShapeEdit {
    if (!this.shapes.some((s) => s.name === name)) return { kind: 'not_found' };
    let a;
    try {
      a = nppsLibrary({ op: 'shapeEditClone', name, shape: edited, shapes: this.shapeRows(), ...(newName === undefined ? {} : { newName }) });
    } catch (e) {
      if (e instanceof NppsRefusal) return { kind: 'refused', message: e.message };
      throw e;
    }
    const { creatorKey: _k, signature: _s, id: _i, ...rest } = edited;
    const cloned: NPPulseShape = { ...rest, name: a.shape.name };
    this._user.push(cloned);
    this.changed();
    return { kind: 'cloned', shape: cloned };
  }

  // ── Sharing and importing ──────────────────────────────────────────────────

  /**
   * A shape as a file for someone else (`REQ-NPPS-41`): an `.npps` pulse shape block, signed. A shape this person made is signed now with
   * their own key; one imported keeps its creator's signature. No id goes. Null when no such shape is the person's.
   */
  shareScript(name: string): string | null {
    const shape = this._user.find((s) => s.name === name);
    if (!shape) return null;
    const signed = shape.signature && shape.creatorKey ? shape : this.trust.sign(shape);
    const { id: _id, ...noId } = signed;
    return nppsSerialize([{ kind: 'pulseShape', pulseShape: noId }]);
  }

  /** What the pulse shapes in `text` would do if imported. Other blocks are ignored; an unreadable file throws the core's refusal. */
  previewImport(text: string): ShapeImportOffer[] {
    return parseNPPSFile(text).pulseShapes.map((shape) => ({
      shape,
      check: this.trust.importCheck(shape),
      nameTaken: this.shapes.some((s) => s.name === shape.name.trim()),
    }));
  }

  /** Save an imported shape, only if the core accepts it and the name is free. The shape keeps its creator's key and signature. */
  acceptImport(shape: NPPulseShape): ShapeSave {
    if (!this.trust.importCheck(shape).accepted) return 'refused';
    const { id: _id, ...noId } = shape;
    return this.add(noId);
  }

  // ── The backup ─────────────────────────────────────────────────────────────

  /** What the sealed backup carries beside the protocols (protocolBackup.ts): the person's shapes as `.npps` text, the inactive list and the keys. The owner's withdrawn list is not among them (`REQ-SHDR-10`). */
  exportState(): { shapesNpps: string; inactive: string[]; creatorSeed: string; trustedKeys: Array<{ publicKey: string; name: string }> } {
    return {
      shapesNpps: this._user.length === 0 ? '' : nppsSerialize(this._user.map((s) => ({ kind: 'pulseShape', pulseShape: s }))),
      inactive: [...this.list(INACTIVE_SHAPES_KEY)].sort(),
      ...this.trust.exportKeys(),
    };
  }

  /** Put back what `exportState` wrote. Shapes whose name the library has are left as they are. */
  importState(kept: Partial<ReturnType<ShapeLibrary['exportState']>>): number {
    this.trust.importKeys({ creatorSeed: kept.creatorSeed, trustedKeys: kept.trustedKeys });
    let restored = 0;
    if (typeof kept.shapesNpps === 'string' && kept.shapesNpps !== '') {
      for (const s of parseNPPSFile(kept.shapesNpps).pulseShapes) if (this.add(s) === 'saved') restored++;
    }
    // The owner's withdrawn list is the owner's, never a person's, so it is neither written nor read here (`REQ-SHDR-10`).
    if (Array.isArray(kept.inactive)) {
      this.setList(INACTIVE_SHAPES_KEY, new Set([...this.list(INACTIVE_SHAPES_KEY), ...kept.inactive.filter((n): n is string => typeof n === 'string')]));
    }
    return restored;
  }
}

/** The one library of shapes the app uses. */
export const shapeLibrary = new ShapeLibrary();
