'use strict';
/**
 * Tests for the device API's session gate (OI-PRIV-43, NP-SIM-FW-001 REQ-SIMFW-29). Run: node --test server/
 * They need the shared core as WebAssembly (scripts/build-npps-wasm.sh): the signature is the core's, and a
 * missing module is a failure here, not a skip.
 */
const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');
const { canonicalJson, signedBytes, createVerifier, signDescriptorForTest, SessionGate, loadCore, DOMAIN, DEFAULT_TEST_SERIAL,
  testDeviceSerial } = require('./session-auth');

const PRIVATE = fs.readFileSync(path.join(__dirname, 'keys', 'test-private.pem'), 'utf8');
const core = loadCore(path.join(__dirname, '..', 'js', 'generated', 'neurone_npps.wasm'));
const verifier = createVerifier({ core });
const sign = (d) => signDescriptorForTest(d, PRIVATE, { core });

const SERIAL = DEFAULT_TEST_SERIAL;
const DESCRIPTOR = { protocolId: '13-focus-prime', deviceSerial: SERIAL,
  zones: [{ zoneId: 'Frontal Left', config: { installed: true, wavelengths: ['660nm', '1064nm'], frequency: 40 } }] };

// @verifies REQ-SIMFW-29#a
test('a SESSION_START with no signature, an empty one or a malformed one is refused', () => {
  const gate = new SessionGate(verifier);
  for (const d of [{ protocolId: '01-gamma-focus' }, { protocolId: '01-gamma-focus', signature: '' },
    { protocolId: '01-gamma-focus', signature: 42 }, { protocolId: '01-gamma-focus', signature: 'not base64' }]) {
    const v = gate.admitStart(d);
    assert.strictEqual(v.ok, false, JSON.stringify(d));
    assert.match(v.code, /^(UNSIGNED|INVALID_SIGNATURE)$/);
  }
  for (const d of [undefined, null, [], 'x']) {
    assert.strictEqual(gate.admitStart(d).code, 'INVALID_DESCRIPTOR');
  }
  assert.strictEqual(gate.running, false, 'nothing refused starts a session');
});

// @verifies REQ-SIMFW-29#a
test('a signature from another key, or over a changed descriptor, is refused; a TEST-key signature is accepted', () => {
  const signed = sign(DESCRIPTOR);
  assert.deepStrictEqual(verifier.verify(signed), { ok: true });

  const tampered = { ...signed, protocolId: '01-gamma-focus' };
  assert.strictEqual(verifier.verify(tampered).code, 'INVALID_SIGNATURE');

  const zonesTampered = JSON.parse(JSON.stringify(signed));
  zonesTampered.zones[0].config.frequency = 41;
  assert.strictEqual(verifier.verify(zonesTampered).code, 'INVALID_SIGNATURE');

  // Another Ed25519 key (seed of all 0x01), in PKCS#8 form.
  const other = '-----BEGIN PRIVATE KEY-----\n' +
    Buffer.concat([Buffer.from('302e020100300506032b657004220420', 'hex'), Buffer.alloc(32, 1)]).toString('base64') +
    '\n-----END PRIVATE KEY-----\n';
  const foreign = signDescriptorForTest(DESCRIPTOR, other, { core });
  const v = verifier.verify(foreign);
  assert.strictEqual(v.code, 'INVALID_SIGNATURE');
  assert.match(v.message, /TEST key/, 'the refusal says the key is a test key');
});

// @verifies REQ-SIMFW-29#a
test('without the shared core every SESSION_START is refused (fail closed)', () => {
  const none = createVerifier({ wasmPath: path.join(__dirname, 'no-such.wasm') });
  assert.strictEqual(none.available, false);
  const signed = sign(DESCRIPTOR);
  assert.strictEqual(new SessionGate(none).admitStart(signed).code, 'VERIFIER_UNAVAILABLE');
});

// @verifies REQ-SIMFW-29#b
test('the signed bytes are framed and canonical: key order does not change them', () => {
  const reordered = { zones: [{ config: { frequency: 40, wavelengths: ['660nm', '1064nm'], installed: true }, zoneId: 'Frontal Left' }],
    deviceSerial: SERIAL, protocolId: '13-focus-prime' };
  assert.deepStrictEqual(signedBytes(reordered), signedBytes(DESCRIPTOR));
  assert.deepStrictEqual(verifier.verify({ ...reordered, signature: sign(DESCRIPTOR).signature }), { ok: true });

  const bytes = signedBytes(DESCRIPTOR);
  assert.strictEqual(bytes.readUInt32LE(0), bytes.length - 4, 'a 4-byte little-endian length, then the blob');
  const blob = bytes.subarray(4);
  assert.strictEqual(blob.subarray(0, DOMAIN.length).toString('utf8'), DOMAIN);
  assert.strictEqual(blob[DOMAIN.length], 0);
  assert.strictEqual(blob.subarray(DOMAIN.length + 1).toString('utf8'), canonicalJson(DESCRIPTOR));
  assert.deepStrictEqual(signedBytes({ ...DESCRIPTOR, signature: 'ignored' }), bytes, 'the signature is not signed');

  assert.strictEqual(canonicalJson({ b: 1, a: [true, null, 'é'], c: { z: 1.5, y: -0 } }), '{"a":[true,null,"é"],"b":1,"c":{"y":0,"z":1.5}}');
  assert.throws(() => canonicalJson({ a: NaN }));
  assert.throws(() => canonicalJson({ a: Infinity }));
});

// @verifies REQ-SIMFW-29#c
test('a second SESSION_START and a ZONE_CONFIG are refused while a session runs, paused or not', () => {
  const gate = new SessionGate(verifier);
  assert.deepStrictEqual(gate.admitZoneConfig(), { ok: true }, 'zones change while nothing runs');
  assert.deepStrictEqual(gate.admitStart(sign(DESCRIPTOR)), { ok: true });
  assert.strictEqual(gate.admitStart(sign({ protocolId: '01-gamma-focus', deviceSerial: SERIAL })).code, 'SESSION_ACTIVE');
  assert.strictEqual(gate.admitZoneConfig().code, 'SESSION_ACTIVE');

  gate.noteTelemetry({ phase: 'paused' });
  assert.strictEqual(gate.admitZoneConfig().code, 'SESSION_ACTIVE', 'a paused session still runs');

  gate.noteStop();
  assert.deepStrictEqual(gate.admitZoneConfig(), { ok: true });

  // A session the page started from its own controls, reported in TELEMETRY.
  gate.noteTelemetry({ phase: 'running' });
  assert.strictEqual(gate.admitZoneConfig().code, 'SESSION_ACTIVE');
  assert.strictEqual(gate.admitStart(sign(DESCRIPTOR)).code, 'SESSION_ACTIVE');
  gate.noteComplete();
  assert.deepStrictEqual(gate.admitZoneConfig(), { ok: true });

  // A relayed session stays running though a TELEMETRY says otherwise (the display may not have taken it yet).
  assert.deepStrictEqual(gate.admitStart(sign(DESCRIPTOR)), { ok: true });
  gate.noteTelemetry({ phase: 'stopped' });
  assert.strictEqual(gate.admitZoneConfig().code, 'SESSION_ACTIVE');

  // With no display left, nothing runs.
  gate.noteDisplays(1);
  assert.strictEqual(gate.running, true);
  gate.noteDisplays(0);
  assert.strictEqual(gate.running, false);
});

// @verifies SWR-MG-32#h
test('the shared core refuses a signing seed given as hex text, and the test aid gives it as bytes', () => {
  assert.throws(() => core({ op: 'ed25519Sign', seed: '01'.repeat(32), message: '00' }), /hex_key_refused/);
  const bytes = core({ op: 'ed25519Sign', seed: { $secret: 0 }, message: '00' }, [Buffer.alloc(32, 1)]);
  assert.strictEqual(typeof bytes.signature, 'string');
});

// OI-PRIV-88: the hub refuses a protocol signed for another helmet (NP_HUB_ERR_WRONG_DEVICE, REQ-SIMFW-17 (e)).
// @verifies REQ-SIMFW-29#d
test('a descriptor signed for another device serial, or for none, is refused as WRONG_DEVICE and starts nothing', () => {
  const gate = new SessionGate(verifier);
  const other = sign({ ...DESCRIPTOR, deviceSerial: 'ab'.repeat(32) });
  const v = gate.admitStart(other);
  assert.strictEqual(v.code, 'WRONG_DEVICE');
  assert.match(v.message, /another device serial/);
  const { deviceSerial: _none, ...unbound } = DESCRIPTOR;
  assert.strictEqual(gate.admitStart(sign(unbound)).code, 'WRONG_DEVICE', 'a missing serial fails closed, as the hub does');
  assert.strictEqual(gate.running, false, 'nothing refused starts a session');

  // The serial is inside the signed bytes: changing it after signing breaks the signature, so the refusal is not a gap.
  assert.strictEqual(gate.admitStart({ ...sign(DESCRIPTOR), deviceSerial: 'ab'.repeat(32) }).code, 'INVALID_SIGNATURE');
  // A serial that is not 32 bytes of hex is not a serial.
  for (const bad of ['5a', SERIAL + '00', 'zz'.repeat(32), 42]) {
    assert.strictEqual(gate.admitStart(sign({ ...DESCRIPTOR, deviceSerial: bad })).code, 'INVALID_DESCRIPTOR', String(bad));
  }
  // The same bytes in capitals name the same device.
  assert.deepStrictEqual(gate.admitStart(sign({ ...DESCRIPTOR, deviceSerial: SERIAL.toUpperCase() })), { ok: true });
});

// @verifies REQ-SIMFW-29#d
test('the simulator answers to the firmware twin\'s TEST serial, or to NP_SIM_DEVICE_SERIAL', () => {
  assert.strictEqual(DEFAULT_TEST_SERIAL, '5a'.repeat(32), 'np_sim_proto.c NP_SIM_TEST_SERIAL_BYTE 0x5a, UC-137');
  assert.strictEqual(testDeviceSerial({}), DEFAULT_TEST_SERIAL);
  assert.strictEqual(testDeviceSerial({ NP_SIM_DEVICE_SERIAL: 'AB'.repeat(32) }), 'ab'.repeat(32));
  assert.throws(() => testDeviceSerial({ NP_SIM_DEVICE_SERIAL: '1234' }), /64 hex digits/);

  const elsewhere = createVerifier({ core, deviceSerial: 'ab'.repeat(32) });
  assert.strictEqual(elsewhere.deviceSerial, 'ab'.repeat(32));
  assert.deepStrictEqual(elsewhere.verify(sign({ ...DESCRIPTOR, deviceSerial: 'ab'.repeat(32) })), { ok: true });
  assert.strictEqual(elsewhere.verify(sign(DESCRIPTOR)).code, 'WRONG_DEVICE', 'a descriptor for the default serial is another helmet here');
});
