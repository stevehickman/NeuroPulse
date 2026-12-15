// The browser central's Web Bluetooth script, run (OI-PRIV-17). WebBleCentral (app/NeurOneUI/web) keeps its whole Web Bluetooth
// side as JavaScript in @JsFun strings, and a refused read or write reaches it only as a rejected promise, which the script turns
// into the 'readFailed' or 'writeFailed' callback. This test takes those strings out of the Kotlin source and runs them against a
// fake characteristic whose promise rejects as Chromium's does. The Kotlin side of the callback (WebBleCentral.dispatch handing every
// kind but 'found' to onWebBleEvent) is tested on the JVM by BleLinkResultsTest. No browser runs here: no Web Bluetooth device
// exists in CI, so the script runs in Node, and its glue to the compiled WebAssembly is read, not run.
import { describe, it, expect, beforeEach } from 'vitest';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const SOURCE = 'app/NeurOneUI/web/src/wasmJsMain/kotlin/life/neurone/web/WebBleCentral.kt';
const kotlin = readFileSync(join(import.meta.dirname, '..', '..', SOURCE), 'utf8');

type Callback = (kind: string, a: string, b: string) => void;

/** The JavaScript of `@JsFun("""…""") private external fun <name>(…)`, as the Kotlin compiler hands it to the browser. */
function script<F>(name: string): F {
  // The body may not run past its own closing quotes, or the first script in the file would swallow the ones after it.
  const m = new RegExp(String.raw`@JsFun\(\s*"""((?:(?!""")[\s\S])*)""",?\s*\)\s*private external fun ${name}\(`).exec(kotlin);
  if (!m) throw new Error(`${SOURCE} has no @JsFun script for ${name}: this test reads it from there`);
  return new Function(`return (${m[1]});`)() as F;
}

const bleInit = script<(cb: Callback) => void>('bleInit');
const bleRead = script<(uuid: string) => void>('bleRead');
const bleWrite = script<(uuid: string, hex: string) => void>('bleWrite');

interface Ble { chars: Map<string, unknown>; queue: Promise<unknown> }
const ble = () => (globalThis as unknown as { __neuroneBle: Ble }).__neuroneBle;

/** Every operation the script has queued so far has run: each job is chained on the one before it. */
const settled = () => ble().queue;

// What Chromium rejects a GATT operation with when the hub refuses it (an unpaired link, ATT 0x05 or 0x0F) or the link fails.
const refusals = [
  new DOMException('GATT operation not authorized.', 'SecurityError'),
  new DOMException('GATT operation failed for unknown reason.', 'NotSupportedError'),
  new DOMException('GATT Server is disconnected. Cannot perform GATT operations.', 'NetworkError'),
];

const SERIAL = '4e455550-0017-1000-8000-00805f9b34fb';
const UPLOAD = '4e455550-0008-1000-8000-00805f9b34fb';

describe("the browser central's script", () => {
  let events: string[][];
  beforeEach(() => {
    events = [];
    bleInit((kind, a, b) => { events.push([kind, a, b]); });
  });

  // @verifies REQ-SW03-31#a
  it('turns a rejected read into readFailed with the characteristic only, and never into a value', async () => {
    for (const refusal of refusals) {
      events = [];
      ble().chars.set(SERIAL, { readValue: () => Promise.reject(refusal) });
      bleRead(SERIAL);
      await settled();
      expect(events, refusal.name).toEqual([['readFailed', SERIAL, '']]);
    }
  });

  // @verifies REQ-SW03-31#a
  it('turns a rejected write into writeFailed with the characteristic only, on either write call', async () => {
    for (const refusal of refusals) {
      events = [];
      // The script looks the characteristic up when the job runs, so each fake stays in place until its write has run.
      ble().chars.set(UPLOAD, { writeValueWithResponse: () => Promise.reject(refusal) });
      bleWrite(UPLOAD, '0aff');
      await settled();
      // A browser without writeValueWithResponse falls back to writeValue; its rejection is reported the same way.
      ble().chars.set(UPLOAD, { writeValue: () => Promise.reject(refusal) });
      bleWrite(UPLOAD, '0aff');
      await settled();
      expect(events, refusal.name).toEqual([['writeFailed', UPLOAD, ''], ['writeFailed', UPLOAD, '']]);
    }
  });

  // @verifies REQ-SW03-31#a
  it('passes a good read on as its bytes, says nothing for a good write, and keeps running after a refusal', async () => {
    const written: number[][] = [];
    let refuse = true;
    ble().chars.set(SERIAL, {
      readValue: () => (refuse ? Promise.reject(refusals[0]) : Promise.resolve(new DataView(Uint8Array.from([0x0a, 0xff, 0x10]).buffer))),
    });
    ble().chars.set(UPLOAD, { writeValueWithResponse: (bytes: Uint8Array) => { written.push([...bytes]); return Promise.resolve(); } });
    bleRead(SERIAL);
    await settled();
    refuse = false;
    bleRead(SERIAL);
    bleWrite(UPLOAD, '0aff');
    await settled();
    expect(events).toEqual([['readFailed', SERIAL, ''], ['read', SERIAL, '0aff10']]);
    expect(written).toEqual([[0x0a, 0xff]]);
  });
});
