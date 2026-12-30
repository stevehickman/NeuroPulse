/**
 * The migration flows through the TypeScript driver and WebAssembly, Argon2id included. The Rust tests hold the order of the
 * flow once for every app (neurone_npps_core::migration_flow); this holds the web path: the driver loop, the effects it
 * answers itself (the core's key, the key-value store) and the effect shapes the host sees.
 */
import { describe, expect, it } from 'vitest';
import { newRecoveryCode, newKdf, passphraseSecret, recoveryCodeSecret, deriveBundleKey, releaseBundleKey, type BundleKey } from './bundleKey';
import { type FlowEffect, type MigrationHost, type FileStore, type KeyValueStore, type Link, MigrationFlow, type ObjectStore, type StoredFile } from './migrationFlow';
import { initNppsCore, nppsMigration } from './nppsCore';

const toHex = (bytes: number[]) => bytes.map((b) => (b & 255).toString(16).padStart(2, '0')).join('');
const steps = (n: number) => Uint8Array.from({ length: n }, (_, i) => i % 251);

class Route {
  bundle: string | null = null;
  claim: unknown = null;
  confirmation: unknown = null;
}

class Store implements KeyValueStore {
  values = new Map<string, string>();
  getString = (k: string) => this.values.get(k);
  putString = (k: string, v: string) => void this.values.set(k, v);
  remove = (k: string) => void this.values.delete(k);
}

/** A route in memory: dumb storage that performs whatever effect the driver does not answer. */
class Host implements MigrationHost {
  seen: string[] = [];
  ran: string[] = [];
  constructor(private route: Route) {}

  perform(e: FlowEffect): Record<string, unknown> {
    this.seen.push(e.type);
    switch (e.type) {
      case 'getBundle':
        return { bundle: this.route.bundle };
      case 'putBundle':
        this.route.bundle = e.bundle as string;
        return { ok: true };
      case 'readClaim':
        return { claim: this.route.claim };
      case 'createClaim': {
        const created = this.route.claim === null;
        if (created) this.route.claim = e.claim;
        return { created };
      }
      case 'writeConfirmation':
        this.route.confirmation = e.confirmation;
        return { ok: true };
      case 'readConfirmation':
        return { confirmation: this.route.confirmation };
      case 'runClearStep':
        this.ran.push(e.step as string);
        return { ok: true };
      case 'listFiles':
        return { files: [] };
      default:
        throw new Error(`unknown effect ${e.type}`);
    }
  }
}

/** The app's files in memory, with every call recorded in order and one call that can be made to throw. */
class MemoryFiles implements FileStore {
  files = new Map<string, Uint8Array>();
  events: string[] = [];
  failOn: string | null = null;
  private check(call: string, path: string) {
    if (this.failOn === `${call}:${path}`) throw new Error(`${call} failed`);
  }
  async list(): Promise<StoredFile[]> {
    return [...this.files].map(([path, b]) => ({ path, size: b.length }));
  }
  async write(path: string, offset: number, data: string) {
    this.check('write', path);
    const bytes = Uint8Array.from(data.match(/../g) ?? [], (h) => parseInt(h, 16));
    this.files.get(path)!.set(bytes, offset);
    this.events.push(`write:${path}:${offset}:${bytes.length}`);
  }
  async sync(path: string) { this.check('sync', path); this.events.push(`sync:${path}`); }
  async delete(path: string) { this.check('delete', path); this.files.delete(path); this.events.push(`delete:${path}`); }
}

/** A provider with named objects and a create-if-absent the store itself arbitrates. */
class MemoryStore implements ObjectStore {
  objects = new Map<string, string>();
  constructor(
    private opts: { conditional?: boolean; space?: number | null; failOn?: string } = {},
  ) {}
  private check(call: string) {
    if (this.opts.failOn === call) throw new Error(`${call} failed`);
  }
  async get(name: string) { this.check('get'); return this.objects.get(name) ?? null; }
  async put(name: string, data: string) { this.check('put'); this.objects.set(name, data); }
  async createIfAbsent(name: string, data: string) {
    this.check('create');
    if (this.opts.conditional !== false && this.objects.has(name)) return false;
    this.objects.set(name, data);
    return true;
  }
  async delete(name: string) { this.check('delete'); this.objects.delete(name); }
  async list(prefix: string) { this.check('list'); return [...this.objects.keys()].filter((k) => k.startsWith(prefix)); }
  async freeSpace() { this.check('space'); return this.opts.space === undefined ? 1 << 30 : this.opts.space; }
}

/** One end of an in-memory pipe that delivers a few bytes at a time (hex), so a frame always arrives in pieces. */
class PipeEnd implements Link {
  broken = false;
  peer!: PipeEnd;
  private inbox: string[] = [];
  private waiting: ((v: string | null) => void) | null = null;
  private closed = false;
  constructor(private piece = 14) {}
  async send(data: string) {
    if (this.broken) throw new Error('the link is broken');
    for (let i = 0; i < data.length; i += this.piece) this.peer.push(data.slice(i, i + this.piece));
  }
  push(chunk: string) {
    if (this.waiting) { const w = this.waiting; this.waiting = null; w(chunk); } else this.inbox.push(chunk);
  }
  async receive() {
    if (this.broken) throw new Error('the link is broken');
    const next = this.inbox.shift();
    if (next !== undefined) return next;
    if (this.peer.closed) return null;
    return new Promise<string | null>((resolve) => { this.waiting = resolve; });
  }
  close() {
    this.closed = true;
    if (this.peer.waiting) { const w = this.peer.waiting; this.peer.waiting = null; w(null); }
  }
}

function pipe(): [PipeEnd, PipeEnd] {
  const a = new PipeEnd();
  const b = new PipeEnd();
  a.peer = b;
  b.peer = a;
  return [a, b];
}

const ROUTE = { id: 'memory', atomicClaim: true, direct: false, authenticatedPairing: true };

function filled(): Store {
  const store = new Store();
  const carried = nppsMigration({ op: 'itemKeys' }).carried as Record<string, string[]>;
  for (const k of Object.values(carried).flat()) store.putString(k, `value-of-${k}`);
  return store;
}

/**
 * A key the core keeps cannot be read, so two keys are compared by what only the same key can make: the confirmation tag
 * (HMAC-SHA-256 under a key derived from it, SWR-MG-08) over a fixed text. The key is released once marked.
 */
const markOf = (key: BundleKey): string => {
  try { return nppsMigration({ op: 'confirmationTag', key, bundleHash: 'a fixed text' }).tag; } finally { releaseBundleKey(key); }
};

const secretOf = (text: string): Uint8Array => {
  const r = passphraseSecret(text);
  if (!r.ok) throw new Error(r.reason);
  return r.secret;
};

describe('MigrationFlow.run', () => {
  // @verifies SWR-MG-02
  // @verifies SWR-MG-08
  it('moves a phone to another through the shared flow and ends with a confirmation of the bundle hash', async () => {
    await initNppsCore();
    const route = new Route();
    const oldStore = filled();
    const done = await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(route), {
      secret: secretOf('a long enough passphrase'),
      keys: oldStore,
    });
    expect(done.ok).toBe(true);
    expect(route.bundle).not.toContain(toHex([...'value-of-np.session.history'].map((c) => c.charCodeAt(0))));

    const fresh = new Store();
    const r = await MigrationFlow.run('restore', { route: ROUTE }, new Host(route), { secret: secretOf('a long enough passphrase'), keys: fresh });
    expect(r).toMatchObject({ ok: true, kind: 'migrate', confirmed: true });
    // The old phone also holds its own record of the bundle it sealed, which never moves (SWR-MG-08).
    const record = JSON.parse(oldStore.values.get('np.migration.pending-clear')!);
    expect([...fresh.values.entries()].sort()).toEqual([...oldStore.values.entries()].filter(([k]) => k !== 'np.migration.pending-clear').sort());
    expect(route.confirmation).toEqual({ bundleHash: done.bundleHash, tag: record.tag });
    expect(record.tag).toMatch(/^[0-9a-f]{64}$/);
  }, 60_000);

  // @verifies SWR-MG-01
  it('never moves a key that belongs to the install', async () => {
    await initNppsCore();
    const route = new Route();
    const oldStore = filled();
    const installKeys = ['np.research.device-token', 'np.warranty.consent-granted', 'ble.last-hub-id', 'np.consumable.snooze-counts'];
    for (const k of installKeys) oldStore.putString(k, 'belongs-to-this-phone');
    await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(route), {
      secret: secretOf('a long enough passphrase'),
      keys: oldStore,
    });
    const fresh = new Store();
    await MigrationFlow.run('restore', { route: ROUTE }, new Host(route), { secret: secretOf('a long enough passphrase'), keys: fresh });
    for (const k of installKeys) expect(fresh.getString(k)).toBeUndefined();
    expect(fresh.getString('np.session.history')).toBe('value-of-np.session.history');
  }, 60_000);

  // @verifies SWR-MG-08
  // @verifies SWR-MG-09
  it('clears the old phone through the shared flow: the host does only its own steps and the core forgets the keys', async () => {
    await initNppsCore();
    const route = new Route();
    const oldStore = filled();
    oldStore.putString('ble.last-hub-id', 'hub-1');
    const done = await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(route), {
      secret: secretOf('a long enough passphrase'),
      keys: oldStore,
    });
    const before = await MigrationFlow.run('clear', { bundleHash: done.bundleHash, canRemoveOsBond: false }, new Host(route), { keys: oldStore });
    expect(before).toEqual({ ok: false, reason: 'no_confirmation' });

    await MigrationFlow.run('restore', { route: ROUTE }, new Host(route), { secret: secretOf('a long enough passphrase'), keys: new Store() });
    const host = new Host(route);
    const after = await MigrationFlow.run('clear', { bundleHash: done.bundleHash, canRemoveOsBond: false }, host, { keys: oldStore });
    expect(after).toMatchObject({ ok: true, removeOsBond: true });
    expect(host.ran).toEqual(['destroyEncryptionKey', 'forgetPairingRecord']);
    expect([...oldStore.values.keys()]).toEqual(['np.migration.cleared']);
  }, 60_000);

  // @verifies SWR-MG-06
  // @verifies SWR-MG-08
  it('overwrites every byte of the files, syncs and deletes them after the key, and is finished from its first step after a failed call', async () => {
    await initNppsCore();
    const route = new Route();
    const oldStore = filled();
    const done = await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(route), {
      secret: secretOf('a long enough passphrase'),
      keys: oldStore,
    });
    await MigrationFlow.run('restore', { route: ROUTE }, new Host(route), { secret: secretOf('a long enough passphrase'), keys: new Store() });

    const files = new MemoryFiles();
    files.files.set('a-big.db', new Uint8Array(2_500_000).fill(0x11));
    files.files.set('b-empty.db', new Uint8Array(0));
    files.files.set('c-small.db', new Uint8Array(100).fill(0x22));
    files.failOn = 'delete:c-small.db';
    const host = new Host(route);
    const r1 = await MigrationFlow.run('clear', { bundleHash: done.bundleHash, canRemoveOsBond: true }, host, { keys: oldStore, files });
    expect(r1).toEqual({ ok: false, reason: 'step_failed', step: 'overwriteAndDeleteFiles' });
    expect([...files.files.keys()]).toEqual(['c-small.db']);
    expect(host.ran).toEqual(['destroyEncryptionKey']);

    const writes = files.events.filter((e) => e.startsWith('write:a-big.db:')).map((e) => e.split(':').map(Number));
    expect(writes.reduce((n, w) => n + w[3], 0)).toBe(2_500_000);
    expect(files.events.indexOf('sync:a-big.db')).toBeLessThan(files.events.indexOf('delete:a-big.db'));
    expect(files.events.filter((e) => e.includes('b-empty.db'))).toEqual(['delete:b-empty.db']);

    files.failOn = null;
    const second = new Host(new Route());
    const r2 = await MigrationFlow.run('clear', { resume: true, canRemoveOsBond: true }, second, { keys: oldStore, files });
    expect(r2).toMatchObject({ ok: true });
    expect(files.files.size).toBe(0);
    expect(second.ran).toEqual(['destroyEncryptionKey', 'forgetPairingRecord']);
  }, 60_000);

  // @verifies SWR-MG-08
  it('is not done while the record that it has begun cannot be removed, and puts back what the store could not write', async () => {
    await initNppsCore();
    const record = 'np.migration.clear-progress';
    const store = new Store();
    store.putString(record, 'clear');
    const full = { ...store, remove: (k: string) => { store.remove(k); if (k === record) throw new Error('the disk is full'); } };
    const finish = (keys: KeyValueStore) => MigrationFlow.run('clear', { resume: true, canRemoveOsBond: true }, new Host(new Route()), { keys });

    expect(await finish(full)).toEqual({ ok: false, reason: 'step_failed', step: 'record' });
    expect(store.getString(record)).toBeTruthy();
    expect(await finish(store)).toMatchObject({ ok: true });
    expect(store.getString(record)).toBeUndefined();
  });

  // @verifies SWR-MG-06
  it('overwrites every run to its end with random bytes of its own, in as many file calls as the files take', async () => {
    await initNppsCore();
    const made: Uint8Array[] = [];
    const random = (n: number) => {
      const bytes = Uint8Array.from({ length: n }, () => Math.floor(Math.random() * 256));
      made.push(bytes);
      return bytes;
    };
    const erase = { erase: true, canRemoveOsBond: true };
    const files = new MemoryFiles();
    for (let i = 0; i < 40; i++) files.files.set(`a${i}`, new Uint8Array(10));
    files.files.set('long', new Uint8Array(2_500_000));
    files.failOn = 'delete:long'; // so what the overwrite left in it can be read
    const r = await MigrationFlow.run('clear', erase, new Host(new Route()), { keys: new Store(), files, random, maxTurns: 40 });
    expect(r).toEqual({ ok: false, reason: 'step_failed', step: 'overwriteAndDeleteFiles' });
    expect([...files.files.keys()]).toEqual(['long']);

    const runs = files.events.filter((e) => e.startsWith('write:long:')).map((e) => e.split(':').map(Number));
    expect(runs.length).toBeGreaterThan(1);
    const fresh = made.slice(-runs.length);
    const content = files.files.get('long')!;
    runs.forEach(([, , offset, length], i) => {
      expect(fresh[i].length).toBeGreaterThanOrEqual(16 * 1024);
      expect(content.subarray(offset, offset + length).every((b, at) => b === fresh[i][at % fresh[i].length])).toBe(true);
    });

    // Every other turn counts towards the end of a flow that never ends.
    await expect(MigrationFlow.run('clear', erase, new Host(new Route()), { keys: new Store(), files: new MemoryFiles(), maxTurns: 3 }))
      .rejects.toThrow('The clear flow did not end in 3 turns');
  }, 60_000);

  // @verifies SWR-MG-10
  // @verifies SWR-MG-11
  // @verifies SWR-MG-07
  it('runs a migration over an object store the app only has to provide, and refuses a second restore', async () => {
    await initNppsCore();
    const store = new MemoryStore();
    const oldStore = filled();
    const done = await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: oldStore,
      store,
    });
    expect(done.ok).toBe(true);
    expect([...store.objects.keys()]).toEqual([MigrationFlow.objectNames().bundle]);

    const fresh = new Store();
    const host = new Host(new Route());
    const r = await MigrationFlow.run('restore', { route: ROUTE }, host, { secret: secretOf('a long enough passphrase'), keys: fresh, store });
    expect(r).toMatchObject({ ok: true, confirmed: true });
    expect([...fresh.values.entries()].sort()).toEqual([...oldStore.values.entries()].filter(([k]) => k !== 'np.migration.pending-clear').sort());
    expect(host.seen.filter((t) => ['getBundle', 'putBundle', 'readClaim', 'createClaim'].includes(t))).toEqual([]);

    const second = await MigrationFlow.run('restore', { route: ROUTE }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: new Store(),
      store,
    });
    expect(second).toEqual({ ok: false, reason: 'claimed' });
  }, 60_000);

  // @verifies SWR-MG-10
  // @verifies SWR-MG-11
  // @verifies SWR-MG-07
  it('runs a migration over a direct link in small pieces, and refuses a second restore', async () => {
    await initNppsCore();
    const store = new MemoryStore();
    const oldStore = filled();
    const done = await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: oldStore,
      store,
    });
    expect(done.ok).toBe(true);

    const restoreOver = async (keys: Store) => {
      const [client, server] = pipe();
      const serving = MigrationFlow.serve(server, store, offer());
      const r = await MigrationFlow.run('restore', { route: ROUTE, pairing: { code: '12345678' } }, new Host(new Route()), {
        secret: secretOf('a long enough passphrase'),
        keys,
        link: client,
      });
      client.close();
      expect(await serving).toEqual({ ok: true, reason: 'closed', paired: true, triesLeft: 2 });
      return r;
    };
    const fresh = new Store();
    expect(await restoreOver(fresh)).toMatchObject({ ok: true, confirmed: true });
    expect([...fresh.values.entries()].sort()).toEqual([...oldStore.values.entries()].filter(([k]) => k !== 'np.migration.pending-clear').sort());
    const names = MigrationFlow.objectNames();
    expect(store.objects.has(names.claim) && store.objects.has(names.confirmation)).toBe(true);
    expect(await restoreOver(new Store())).toEqual({ ok: false, reason: 'claimed' });
  }, 60_000);

  const offer = () => ({ code: '12345678', expiresAt: Math.floor(Date.now() / 1000) + 120, triesLeft: 3 });

  // @verifies SWR-MG-10
  it('serves nothing without a valid offer', async () => {
    await initNppsCore();
    const [, server] = pipe();
    expect(await MigrationFlow.serve(server, new MemoryStore(), { code: '1234', expiresAt: 9e9, triesLeft: 3 })).toEqual({
      ok: false,
      reason: 'not_authenticated',
    });
  });

  // @verifies SWR-MG-10
  it('refuses a wrong code on the restoring phone and counts the session against the offer', async () => {
    await initNppsCore();
    const store = new MemoryStore();
    await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: filled(),
      store,
    });
    const [client, server] = pipe();
    const first = offer();
    const serving = MigrationFlow.serve(server, store, first);
    const fresh = new Store();
    const r = await MigrationFlow.run('restore', { route: ROUTE, pairing: { code: '87654321' } }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: fresh,
      link: client,
    });
    client.close();
    expect(r).toEqual({ ok: false, reason: 'wrong_code' });
    expect(fresh.values.size).toBe(0);
    const served = await serving;
    expect(served.paired).toBe(false);
    expect(MigrationFlow.offerAfter(first, served)?.triesLeft).toBe(2);
    expect(MigrationFlow.offerAfter(first, { paired: true })).toBeNull();
  }, 60_000);

  // @verifies SWR-MG-10
  it('makes and reads the code in the core and shows it in two groups', async () => {
    await initNppsCore();
    const made = MigrationFlow.newPairingOffer();
    expect(made.code).toMatch(/^\d{8}$/);
    expect(MigrationFlow.parsePairingCode(MigrationFlow.displayPairingCode(made.code))).toBe(made.code);
    expect(MigrationFlow.displayPairingCode('12345678')).toBe('1234 5678');
    expect(MigrationFlow.parsePairingCode('1234 567')).toBeNull();
  });

  // @verifies SWR-MG-32#f
  it('keeps a link\'s channel keys in the core while it runs, and leaves none when it ends or its driver stops part-way', async () => {
    await initNppsCore();
    const held = (): number => nppsMigration({ op: 'keyCount' }).count;
    const store = new MemoryStore();
    await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'), keys: filled(), store,
    });
    const before = held();

    // A flow that ends by itself. While it runs, each phone has two keys in the core and none in its state.
    let most = 0;
    {
      const [client, server] = pipe();
      const send = client.send.bind(client);
      client.send = async (data: string) => { most = Math.max(most, held()); return send(data); };
      const serving = MigrationFlow.serve(server, store, offer());
      const r = await MigrationFlow.run('restore', { route: ROUTE, pairing: { code: '12345678' } }, new Host(new Route()), {
        secret: secretOf('a long enough passphrase'), keys: new Store(), link: client,
      });
      expect(r).toMatchObject({ ok: true });
      client.close();
      expect(await serving).toMatchObject({ paired: true });
    }
    expect(most).toBeGreaterThanOrEqual(before + 4);
    expect(held()).toBe(before);

    // A driver that stops part-way: no secret was given, so the driver throws once the phones are paired and the bundle's
    // header has come over the link. The restoring phone's keys are wiped all the same.
    {
      const [client, server] = pipe();
      const serving = MigrationFlow.serve(server, store, offer());
      await expect(MigrationFlow.run('restore', { route: ROUTE, pairing: { code: '12345678' } }, new Host(new Route()), {
        keys: new Store(), link: client,
      })).rejects.toThrow('no secret');
      client.close();
      expect(await serving).toMatchObject({ paired: true });
    }
    expect(held()).toBe(before);
  }, 60_000);

  // @verifies SWR-MG-11
  it('ends a restore with the route unavailable when the link breaks', async () => {
    await initNppsCore();
    const [client] = pipe();
    client.broken = true;
    const r = await MigrationFlow.run('restore', { route: ROUTE, pairing: { code: '12345678' } }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: new Store(),
      link: client,
    });
    expect(r).toEqual({ ok: false, reason: 'link_failed' });
  }, 60_000);

  // @verifies SWR-MG-03
  it('takes the locale key of every reason and item from the core', async () => {
    await initNppsCore();
    const keys = MigrationFlow.messageKeys();
    expect(keys.reasons.claimed).toBe('MIGRATION_REASON_CLAIMED');
    expect(keys.reasons.claim_unauthentic).toBe('MIGRATION_REASON_CLAIM_UNAUTHENTIC');
    expect(keys.secret.bad_checksum).toBe('MIGRATION_SECRET_BAD_CHECKSUM');
    expect(keys.probe.backup_only).toBe('MIGRATION_PROBE_BACKUP_ONLY');
    expect(keys.items.sessionHistory).toBe('MIGRATION_ITEM_SESSION_HISTORY');
  });

  // @verifies SWR-MG-11
  it('ends the flow with the route unavailable when an object call rejects', async () => {
    await initNppsCore();
    const r = await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(new Route()), {
      secret: secretOf('a long enough passphrase'),
      keys: filled(),
      store: new MemoryStore({ failOn: 'put' }),
    });
    expect(r).toEqual({ ok: false, reason: 'route_unavailable' });
  }, 60_000);

  // @verifies SWR-MG-12
  it('probes an account on throwaway objects, says what it can do and leaves nothing behind', async () => {
    await initNppsCore();
    const host = () => new Host(new Route());
    const good = new MemoryStore();
    good.objects.set('users-file', '01');
    expect(await MigrationFlow.probe(good, 1000, host())).toMatchObject({ result: 'sufficient' });
    expect([...good.objects.keys()]).toEqual(['users-file']);

    const noConditional = new MemoryStore({ conditional: false });
    expect(await MigrationFlow.probe(noConditional, 1000, host())).toMatchObject({ result: 'backup_only', failedOperation: 'createIfAbsentSecondRefused' });
    expect(noConditional.objects.size).toBe(0);

    expect(await MigrationFlow.probe(new MemoryStore({ space: 10 }), 1000, host())).toMatchObject({ result: 'insufficient', failedOperation: 'space' });
    // A store that cannot say how much room it has is not failed for it (the principal, 2026-11-13, OI-UI-KMP-11 M12 space): the result says the room was not confirmed.
    expect(await MigrationFlow.probe(new MemoryStore({ space: null }), 1000, host())).toMatchObject({ result: 'sufficient', spaceConfirmed: false });
    expect(await MigrationFlow.probe(new MemoryStore(), 1000, host())).toMatchObject({ result: 'sufficient', spaceConfirmed: true });
  }, 60_000);

  // @verifies SWR-MG-07
  it('opens the bundle before it takes the claim, so a wrong secret leaves no claim behind', async () => {
    await initNppsCore();
    const route = new Route();
    await MigrationFlow.run('backup', { kind: 'migrate', method: 'passphrase', route: ROUTE }, new Host(route), {
      secret: secretOf('a long enough passphrase'),
      keys: filled(),
    });
    const wrong = new Host(route);
    const r = await MigrationFlow.run('restore', { route: ROUTE }, wrong, { secret: secretOf('a different passphrase'), keys: new Store() });
    expect(r).toEqual({ ok: false, reason: 'authentication_failed' });
    expect(route.claim).toBeNull();
    expect(wrong.seen).not.toContain('createClaim');
  }, 60_000);
});

describe('bundleKey', () => {
  // @verifies SWR-MG-02
  it('derives the same key from a recovery code shown and the same code typed back', async () => {
    await initNppsCore();
    const made = newRecoveryCode(steps);
    const kdf = newKdf('recoveryCode', steps);
    const typed = recoveryCodeSecret(made.text.toLowerCase().replace(/-/g, ' '));
    expect(typed.ok).toBe(true);
    if (typed.ok) expect(markOf(deriveBundleKey(typed.secret, kdf))).toBe(markOf(deriveBundleKey(made.secret, kdf)));
    const flipped = (made.text[0] === '2' ? '3' : '2') + made.text.slice(1);
    expect(recoveryCodeSecret(flipped)).toEqual({ ok: false, reason: 'bad_checksum' });
  }, 60_000);

  // @verifies SWR-MG-05
  it('refuses a header that asks for a cheaper derivation', async () => {
    await initNppsCore();
    const kdf = newKdf('passphrase', steps);
    expect(kdf).toMatchObject({ algorithm: 'argon2id', memoryKiB: 65536, iterations: 4, parallelism: 1, outputLength: 32 });
    expect(() => deriveBundleKey(secretOf('a long enough passphrase'), { ...kdf, memoryKiB: 8 })).toThrow();
  });

  // @verifies SWR-MG-32#b
  it('gives a handle for the key and never the key, and the core holds none of them once the flows and these tests are done', async () => {
    await initNppsCore();
    const kdf = newKdf('passphrase', steps);
    const key = deriveBundleKey(secretOf('a long enough passphrase'), kdf);
    expect(Object.keys(key)).toEqual(['$handle']);
    expect(nppsMigration({ op: 'keyCount' }).count).toBe(1);
    releaseBundleKey(key);
    releaseBundleKey(key);   // twice is safe
    // Every flow above derived a key for a turn and released it: nothing is left behind.
    expect(nppsMigration({ op: 'keyCount' }).count).toBe(0);
    expect(() => nppsMigration({ op: 'confirmationTag', key, bundleHash: 'x' })).toThrow('unknown_key');
  }, 60_000);

  // @verifies SWR-MG-02
  it('normalises a passphrase and refuses a short one', async () => {
    await initNppsCore();
    expect(passphraseSecret('café au lait noir')).toEqual(passphraseSecret('café au lait noir'));
    expect(passphraseSecret('too short')).toMatchObject({ ok: false, reason: 'too_short' });
  });
});
