'use strict';
/**
 * The device API end to end: it binds a SESSION_START to this simulator's device serial (NP-SIM-FW-001 REQ-SIMFW-29 (d),
 * OI-PRIV-88), and it takes no ZONE_CONFIG or ACCESSORY_CONFIG, which the hub has no such command for (REQ-SIMFW-29 (e),
 * OI-PRIV-87).
 * Run: node --test server/. Starts index.js in its default mode on a free port; needs `ws` installed in simulator/server
 * (bun install) and the shared core as WebAssembly (scripts/build-npps-wasm.sh).
 */
const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const net = require('node:net');
const path = require('node:path');
const { spawn } = require('node:child_process');
const WebSocket = require('ws');
const { signDescriptorForTest, loadCore } = require('./session-auth');

const PRIVATE = fs.readFileSync(path.join(__dirname, 'keys', 'test-private.pem'), 'utf8');
const core = loadCore(path.join(__dirname, '..', 'js', 'generated', 'neurone_npps.wasm'));
const sign = (d) => signDescriptorForTest(d, PRIVATE, { core });

function freePort() {
  return new Promise((resolve, reject) => {
    const s = net.createServer();
    s.once('error', reject);
    s.listen(0, '127.0.0.1', () => { const { port } = s.address(); s.close(() => resolve(port)); });
  });
}

async function startServer(extraEnv = {}) {
  const port = await freePort();
  const env = { ...process.env, NP_SIM_PORT: String(port), ...extraEnv };
  delete env.NP_SIM_FW_BIN;
  const child = spawn(process.execPath, [path.join(__dirname, 'index.js')], { env, stdio: ['ignore', 'pipe', 'pipe'] });
  let out = '';
  const started = new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error(`server did not start:\n${out}`)), 10_000);
    const onData = (d) => { out += d; if (/listening on ws:/.test(out)) { clearTimeout(timer); resolve(); } };
    child.stdout.on('data', onData);
    child.stderr.on('data', onData);
    child.once('exit', (code) => { clearTimeout(timer); reject(Object.assign(new Error(`server exited ${code}:\n${out}`), { code })); });
  });
  await started;
  return { child, port };
}

function join(port, role) {
  return new Promise((resolve, reject) => {
    const ws = new WebSocket(`ws://127.0.0.1:${port}`);
    const inbox = [];
    ws.on('message', (raw) => inbox.push(JSON.parse(raw)));
    ws.once('error', reject);
    ws.once('open', () => {
      ws.send(JSON.stringify({ type: 'CLIENT_HELLO', role, version: 'test' }));
      resolve({ ws, inbox });
    });
  });
}

async function next(inbox, type, ms = 5_000) {
  const end = Date.now() + ms;
  while (Date.now() < end) {
    const i = inbox.findIndex((m) => m.type === type);
    if (i >= 0) return inbox.splice(i, 1)[0];
    await new Promise((r) => setTimeout(r, 20));
  }
  throw new Error(`no ${type} within ${ms} ms`);
}

// @verifies REQ-SIMFW-29#d
test('CONNECTED announces the serial; a descriptor signed for it is relayed, one for another serial is refused', async (t) => {
  const { child, port } = await startServer();
  t.after(() => child.kill());
  const display = await join(port, 'display');
  const controller = await join(port, 'controller');
  t.after(() => { display.ws.close(); controller.ws.close(); });

  const { deviceSerial } = await next(controller.inbox, 'CONNECTED');
  assert.strictEqual(deviceSerial, '5a'.repeat(32), 'the firmware twin\'s TEST serial by default');
  await new Promise((r) => setTimeout(r, 100));   // both hellos are handled before the controller speaks

  controller.ws.send(JSON.stringify({ type: 'SESSION_START', descriptor: sign({ protocolId: '01-gamma-focus', deviceSerial: 'ab'.repeat(32) }) }));
  const refused = await next(controller.inbox, 'ERROR');
  assert.strictEqual(refused.code, 'WRONG_DEVICE');
  await new Promise((r) => setTimeout(r, 200));
  assert.strictEqual(display.inbox.some((m) => m.type === 'SESSION_START'), false, 'nothing reached the display');

  controller.ws.send(JSON.stringify({ type: 'SESSION_START', descriptor: sign({ protocolId: '01-gamma-focus', deviceSerial }) }));
  const relayed = await next(display.inbox, 'SESSION_START');
  assert.strictEqual(relayed.descriptor.deviceSerial, deviceSerial);
});

// @verifies REQ-SIMFW-29#d
test('NP_SIM_DEVICE_SERIAL sets the serial, and a malformed one stops the server from starting', async (t) => {
  const { child, port } = await startServer({ NP_SIM_DEVICE_SERIAL: 'AB'.repeat(32) });
  t.after(() => child.kill());
  const controller = await join(port, 'controller');
  t.after(() => controller.ws.close());
  assert.strictEqual((await next(controller.inbox, 'CONNECTED')).deviceSerial, 'ab'.repeat(32));

  await assert.rejects(startServer({ NP_SIM_DEVICE_SERIAL: 'not-a-serial' }), (e) => e.code === 2 && /64 hex digits/.test(e.message));
});

// @verifies REQ-SIMFW-29#e
test('ZONE_CONFIG and ACCESSORY_CONFIG are refused by name, are not announced, and nothing reaches the display', async (t) => {
  const { child, port } = await startServer();
  t.after(() => child.kill());
  const display = await join(port, 'display');
  const controller = await join(port, 'controller');
  t.after(() => { display.ws.close(); controller.ws.close(); });

  const { capabilities } = await next(controller.inbox, 'CONNECTED');
  assert.deepStrictEqual(capabilities.filter((c) => /CONFIG/.test(c)), [], 'neither is a capability');
  await new Promise((r) => setTimeout(r, 100));   // both hellos are handled before the controller speaks

  // Between sessions, which is when the old server took both.
  controller.ws.send(JSON.stringify({ type: 'ZONE_CONFIG', zoneId: 'frontal', config: { type: 'pbm' } }));
  const zone = await next(controller.inbox, 'ERROR');
  assert.strictEqual(zone.code, 'NOT_A_HUB_COMMAND');
  assert.match(zone.message, /signed SESSION_START/);

  controller.ws.send(JSON.stringify({ type: 'ACCESSORY_CONFIG', name: 'intranasal', visible: true }));
  assert.strictEqual((await next(controller.inbox, 'ERROR')).code, 'NOT_A_HUB_COMMAND');

  // A display page is refused too: no client reaches another through either.
  display.ws.send(JSON.stringify({ type: 'ZONE_CONFIG', zoneId: 'frontal', config: { type: 'pbm' } }));
  assert.strictEqual((await next(display.inbox, 'ERROR')).code, 'NOT_A_HUB_COMMAND');

  await new Promise((r) => setTimeout(r, 200));
  assert.deepStrictEqual(display.inbox.filter((m) => /CONFIG/.test(m.type)), [], 'nothing reached the display');
  assert.deepStrictEqual(controller.inbox.filter((m) => /CONFIG/.test(m.type)), [], 'nor the controller');
});
