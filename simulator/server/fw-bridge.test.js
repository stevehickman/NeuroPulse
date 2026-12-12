'use strict';
/**
 * Tests for the firmware bridge (NP-SIM-FW-001).  Run: node --test server/
 * The end-to-end test runs the real np_sim_pbm_spike when NP_SIM_FW_BIN names it,
 * and is skipped otherwise.
 */
const test = require('node:test');
const assert = require('node:assert');
const { FwBridge, BridgeError, messageToLines, eventToMessage, SAFETY_LINES } = require('./fw-bridge');
const { EventEmitter } = require('node:events');

// Site codes: a site's place in hardware version 1's tES site list (TES_SITES), as the firmware reads it (np_hw_profiles.h).
const TES_SITES = require('../../hardware/profiles/hw-v1.json').constants.find((e) => e.name === 'TES_SITES').value;
const SITE = Object.fromEntries(TES_SITES.map((names, code) => [names[0], code]));

// @verifies REQ-SIMFW-12
test('a client string is never placed in a command line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', socket: 1, op: 'socket_pwm_set\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', socket: '1\nquit', op: 'socket_pwm_set', code: -17, times: 1 },
    { type: 'MODULE_FAIL', socket: 1, op: 'socket_pwm_set', code: '-17 1\nquit', times: 1 },
    { type: 'MODULE_SET', socket: 1, patch: { reading: { op: 'socket_ntc_read\nquit', value: 70 } } },
    { type: 'MODULE_SET', socket: 1, patch: { add: '34\nquit' } },
    { type: 'FW_COMMAND', cmd: 'drive\nquit', sockets: [1] },
    { type: 'FW_COMMAND', cmd: 'drive', sockets: ['1\nquit'] },
    { type: 'FW_COMMAND', cmd: 'drive', sockets: [1.5] },
    { type: 'FW_COMMAND', cmd: 'drive', sockets: [] },
    { type: 'FW_COMMAND', cmd: 'report', version: '1\nquit' },
    { type: 'FW_COMMAND', cmd: 'report', version: 256 },
    { type: 'FW_COMMAND', cmd: 'report', version: 1.5 },
    { type: 'FW_COMMAND', cmd: 'report' },
    { type: 'MODULE_CLEAR', socket: 128 },
    { type: 'MODULE_CLEAR', socket: -1 },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in a stimulation command line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'stim_pair', pair: 0, op: 'stim_dac_set\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'stim_pair', pair: 0, op: 'socket_pwm_set', code: -17, times: 1 },   // another kind's op
    { type: 'MODULE_FAIL', kind: 'stim_pair', pair: '0\nquit', op: 'stim_dac_set', code: -17, times: 1 },
    { type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { add: '5\nquit', sites: [SITE.F3, SITE.F4] } },
    { type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { add: 5 } },                             // no sites
    { type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { add: 5, sites: [SITE.F3] } },
    { type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { add: 5, sites: ['3\nquit', SITE.F4] } },
    { type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { reading: { op: 'stim_read_current\nquit', value: 5 } } },
    { type: 'MODULE_CLEAR', kind: 'stim_pair', pair: 128 },
    { type: 'FW_COMMAND', cmd: 'bes', sites: [SITE.F3, SITE.F4], waveform: 0, freq_mhz: 10000, amp_ua: '500\nquit' },
    { type: 'FW_COMMAND', cmd: 'bes', sites: [SITE.F3, SITE.F4], waveform: 0, freq_mhz: 70000, amp_ua: 500 },
    { type: 'FW_COMMAND', cmd: 'bes', sites: [SITE.F3, SITE.F4, SITE.Fz], waveform: 0, freq_mhz: 10000, amp_ua: 500 },
    { type: 'FW_COMMAND', cmd: 'bes', sites: '3 5', waveform: 0, freq_mhz: 10000, amp_ua: 500 },
    { type: 'FW_COMMAND', cmd: 'tdcs', anode: SITE.F3, cathode: SITE.F4, current_ua: 1000, ramp_s: 30 },          // area missing
    { type: 'FW_COMMAND', cmd: 'tdcs', anode: SITE.F3, cathode: SITE.F4, current_ua: 1.5, ramp_s: 30, area_mcm2: 1 },
    { type: 'FW_COMMAND', cmd: 'tdcs', anode: '3\nquit', cathode: SITE.F4, current_ua: 1000, ramp_s: 30, area_mcm2: 25000 },
    { type: 'FW_COMMAND', cmd: 'tdcs', anode: SITE.F3, current_ua: 1000, ramp_s: 30, area_mcm2: 25000 },          // cathode missing
    { type: 'FW_COMMAND', cmd: 'stim_stop', channel: 'bes\nquit' },
    { type: 'FW_COMMAND', cmd: 'stim_stop', channel: 'vns' },
    { type: 'FW_COMMAND', cmd: 'advance', ms: -1 },
    { type: 'FW_COMMAND', cmd: 'advance', ms: '10\nquit' },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
});

// @verifies REQ-SIMFW-12
test('a valid stimulation message becomes exactly one well-formed line', () => {
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'stim_pair', pair: 1, patch: { add: 5, sites: [SITE.P3, SITE.P4] } }),
    [`stim_add 1 ${SITE.P3} ${SITE.P4} 5`]);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_FAIL', kind: 'stim_pair', pair: 1, op: 'stim_dc_ramp', code: -17, times: 2 }),
    ['fail 1 stim_dc_ramp -17 2']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'stim_pair', pair: 1, patch: { reading: { op: 'stim_read_current', value: 900 } } }),
    ['reading 1 stim_read_current 900']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_CLEAR', kind: 'stim_pair', pair: 1 }), ['stim_clear 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'bes', sites: [SITE.F3, SITE.F4], waveform: 0, freq_mhz: 10000, amp_ua: 500 }),
    [`bes ${SITE.F3} ${SITE.F4} 0 10000 500`]);
  // The order is the polarity: F4 named first is the anode (NP-FW-HUB-001 REQ-FWHUB-133), and the line keeps it.
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'tdcs', anode: SITE.F4, cathode: SITE.F3, current_ua: 1000, ramp_s: 30, area_mcm2: 25000 }),
    [`tdcs ${SITE.F4} ${SITE.F3} 1000 30 25000`]);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'stim_stop', channel: 'tdcs' }), ['stim_stop tdcs']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'advance', ms: 15000 }), ['advance 15000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'sample', channel: 'bes' }), ['sample bes']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'tdcs_pause' }), ['tdcs_pause']);
  // the tile messages are unchanged: no kind means a tile
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_CLEAR', socket: 3 }), ['clear 3']);
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in an EEG command line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'eeg', op: 'eeg_start\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'eeg', op: 'stim_dac_set', code: -17, times: 1 },
    { type: 'MODULE_SET', kind: 'eeg', patch: { add: { id: '62\nquit' } } },
    { type: 'MODULE_SET', kind: 'eeg', patch: { impedance: { channel: 8, kohm: 5 } } },
    { type: 'MODULE_SET', kind: 'eeg', patch: { impedance: { channel: 1, kohm: '5\nquit' } } },
    { type: 'MODULE_SET', kind: 'eeg', patch: { band: { band: 5, db: 1 } } },
    { type: 'MODULE_SET', kind: 'eeg', patch: { reading: { op: 'eeg_read_impedance\nquit', value: 5 } } },
    { type: 'FW_COMMAND', cmd: 'eeg', channel_mask: 256, gain: 6, notch: 0, ref_mode: 0, adaptive_out: 0 },
    { type: 'FW_COMMAND', cmd: 'eeg', channel_mask: '255\nquit', gain: 6, notch: 0, ref_mode: 0, adaptive_out: 0 },
    { type: 'FW_COMMAND', cmd: 'eeg', channel_mask: 255, gain: 6 },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
});

// @verifies REQ-SIMFW-12
test('a valid EEG message becomes exactly one well-formed line', () => {
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'eeg', patch: { add: {} } }), ['eeg_add']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'eeg', patch: { add: { id: 62 } } }), ['eeg_add 62']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'eeg', patch: { impedance: { channel: 2, kohm: 12.5 } } }), ['eeg_impedance 2 12.5']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'eeg', patch: { band: { band: 2, db: 4 } } }), ['eeg_band 2 4']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_FAIL', kind: 'eeg', op: 'eeg_stop', code: -17, times: 1 }), ['fail 0 eeg_stop -17 1']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_CLEAR', kind: 'eeg' }), ['eeg_clear']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'eeg', channel_mask: 15, gain: 6, notch: 1, ref_mode: 0, adaptive_out: 0 }),
    ['eeg 15 6 1 0 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'eeg_sample' }), ['eeg_sample']);
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in a VNS command line, and a valid one is one well-formed line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'vns', op: 'vns_stim_set\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'vns', op: 'eeg_start', code: -17, times: 1 },
    { type: 'MODULE_SET', kind: 'vns', patch: { add: '1500\nquit' } },
    { type: 'MODULE_SET', kind: 'vns', patch: { readouts: { rmssd_ms: 40, coherence: 101, hr_bpm: 60 } } },
    { type: 'FW_COMMAND', cmd: 'vns', side: 0, freq_mhz: 25000, amp_ua: 2000, pw_us: 250, ppg: 1, eeg_ref: 1 },
    { type: 'FW_COMMAND', cmd: 'vns', side: 0, freq_mhz: 25000, amp_ua: '2000\nquit', pw_us: 250, ppg: 1, eeg_ref: 1, hrv_proto: 0 },
    { type: 'FW_COMMAND', cmd: 'vns', side: 0, freq_mhz: 4294967296, amp_ua: 2000, pw_us: 250, ppg: 1, eeg_ref: 1, hrv_proto: 0 },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'vns', patch: { add: 1500 } }), ['vns_add 1500']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'vns', patch: { readouts: { rmssd_ms: 42.5, coherence: 6.5, hr_bpm: 64 } } }),
    ['vns_readouts 42.5 6.5 64']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_FAIL', kind: 'vns', op: 'vns_stim_stop', code: -17, times: 1 }), ['fail 0 vns_stim_stop -17 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'vns', side: 2, freq_mhz: 25000, amp_ua: 2000, pw_us: 250, ppg: 1, eeg_ref: 0, hrv_proto: 1 }),
    ['vns 2 25000 2000 250 1 0 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'vns_stop' }), ['vns_stop']);
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in an audio command line, and a valid one is one well-formed line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'audio', op: 'audio_binaural\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'audio', op: 'vns_stim_set', code: -17, times: 1 },
    { type: 'MODULE_SET', kind: 'audio', patch: { add: '8\nquit' } },
    { type: 'FW_COMMAND', cmd: 'audio', mode: 0, carrier_hz: 70000, beat_mhz: 1, level_half_db: 1, bone: 0, adaptive: 0 },
    { type: 'FW_COMMAND', cmd: 'audio', mode: 0, carrier_hz: 200, beat_mhz: 1, level_half_db: '40\nquit', bone: 0, adaptive: 0 },
    { type: 'FW_COMMAND', cmd: 'audio_eeg_freq', freq_mhz: -1 },
    { type: 'FW_COMMAND', cmd: 'audio_eeg_freq', freq_mhz: 4294967296 },
    { type: 'FW_COMMAND', cmd: 'audio', mode: 0, carrier_hz: 200 },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'audio', patch: { add: 8 } }), ['audio_add 8']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_FAIL', kind: 'audio', op: 'audio_bone_stop', code: -17, times: 1 }), ['fail 0 audio_bone_stop -17 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'audio', mode: 0, carrier_hz: 200, beat_mhz: 10000, level_half_db: 40, bone: 1, adaptive: 0 }),
    ['audio 0 200 10000 40 1 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'audio_eeg_freq', freq_mhz: 10000 }), ['audio_eeg_freq 10000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'audio_stop' }), ['audio_stop']);
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in a goggle command line, and a valid one is one well-formed line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'visual', op: 'vis_led_set\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'visual', op: 'audio_binaural', code: -17, times: 1 },
    { type: 'MODULE_SET', kind: 'visual', patch: { add: { seated: 1, eye_open: true, mpe_ok: true } } },
    { type: 'MODULE_SET', kind: 'visual', patch: { sensor: { name: 'seated\nquit', value: true } } },
    { type: 'MODULE_SET', kind: 'visual', patch: { sensor: { name: 'mpe', value: 'true' } } },
    { type: 'FW_COMMAND', cmd: 'vis', mode: 0, freq_hz: 10, duty_pct: 50, wl: 0, zone_lo: 63, zone_hi: 0, emdr_mhz: 0, irlt: 0 },
    { type: 'FW_COMMAND', cmd: 'vis', mode: 0, freq_hz: 256, duty_pct: 50, wl: 0, zone_lo: 63, zone_hi: 0, emdr_mhz: 0, irlt: 0, shade: 0 },
    { type: 'FW_COMMAND', cmd: 'vis_lift\nquit' },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'visual', patch: { add: { seated: true, eye_open: true, mpe_ok: true } } }), ['vis_add 1 1 1']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'visual', patch: { sensor: { name: 'mpe', value: false } } }), ['vis_sensor mpe 0']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_FAIL', kind: 'visual', op: 'vis_led_stop', code: -17, times: 1 }), ['fail 0 vis_led_stop -17 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'vis', mode: 0, freq_hz: 10, duty_pct: 50, wl: 0, zone_lo: 63, zone_hi: 0, emdr_mhz: 0, irlt: 0, shade: 0 }),
    ['vis 0 10 50 0 63 0 0 0 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'vis_lift' }), ['vis_lift']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'vis_ppx' }), ['vis_ppx']);
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in an intranasal or stub command line, and a valid one is one well-formed line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'intranasal', op: 'ins_pwm_set\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'intranasal', op: 'vis_led_set', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'intranasal', op: 'ins_pwm_set', code: -17, times: 1, after: '1\nquit' },
    { type: 'MODULE_SET', kind: 'intranasal', patch: { sensor: { name: 'auth\nquit', value: true } } },
    { type: 'MODULE_SET', kind: 'intranasal', patch: { pd: { side: 2, wl: 0, counts: 5 } } },
    { type: 'FW_COMMAND', cmd: 'ins', side: 0, freq_code: 40, duty: 300, cur_660: 1, cur_808: 1 },
    { type: 'FW_COMMAND', cmd: 'stub', name: 'tms\nquit', op: 'detect' },
    { type: 'FW_COMMAND', cmd: 'stub', name: 'tms', op: 'detect\nquit' },
    { type: 'FW_COMMAND', cmd: 'stub', name: 'vns', op: 'detect' },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'intranasal', patch: { add: { auth: true, contact: true } } }), ['ins_add 1 1']);
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_FAIL', kind: 'intranasal', op: 'ins_pwm_set', code: -17, times: 1, after: 1 }), ['fail 0 ins_pwm_set -17 1 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'ins', side: 0, freq_code: 40, duty: 20, cur_660: 60, cur_808: 70 }), ['ins 0 40 20 60 70']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'stub', name: 'tms', op: 'control' }), ['stub tms control']);
});

// @verifies REQ-SIMFW-12
test('a client string is never placed in a cervical VNS command line, and a valid one is one well-formed line', () => {
  const hostile = [
    { type: 'MODULE_FAIL', kind: 'cvns', op: 'cvns_accessory\nquit', code: -17, times: 1 },
    { type: 'MODULE_FAIL', kind: 'cvns', op: 'ins_auth', code: -17, times: 1 },
    { type: 'MODULE_SET', kind: 'cvns', patch: { add: { left_kohm: 2.5, right_kohm: '2.5\nquit', unix_base_s: 1 } } },
    { type: 'MODULE_SET', kind: 'cvns', patch: { add: { left_kohm: 2.5, right_kohm: 2.5 } } },
    { type: 'FW_COMMAND', cmd: 'cvns_run', ms: 1000, bpm: '70\nquit' },
    { type: 'FW_COMMAND', cmd: 'cvns_run', ms: 1000, bpm: 301 },
    { type: 'FW_COMMAND', cmd: 'cvns_mcu', granted_mask: 65536, status: 0 },
    { type: 'FW_COMMAND', cmd: 'cvns', side: 2, freq_mhz: 10000, amp_ua: 1000, pw_us: 250, ramp_s: 10 },
    { type: 'FW_COMMAND', cmd: 'cvns_stop\nquit' },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
  assert.deepStrictEqual(messageToLines({ type: 'MODULE_SET', kind: 'cvns', patch: { add: { left_kohm: 2.5, right_kohm: 2.5, unix_base_s: 1700000000 } } }),
    ['cvns_add 2.5 2.5 1700000000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'cvns', side: 2, freq_mhz: 10000, amp_ua: 1000, pw_us: 250, ramp_s: 10, baseline_req: 1 }),
    ['cvns 2 10000 1000 250 10 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'cvns_mcu', granted_mask: 1024, status: 0 }), ['cvns_mcu 1024 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'cvns_run', ms: 7600, bpm: 70 }), ['cvns_run 7600 70']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'cvns_run', ms: 1000, bpm: -1 }), ['cvns_run 1000 -1']);
});

// @verifies REQ-SIMFW-12
test('a valid message becomes exactly one well-formed line per command', () => {
  assert.deepStrictEqual(
    messageToLines({ type: 'MODULE_FAIL', socket: 1, op: 'socket_pwm_set', code: -17, times: 1 }),
    ['fail 1 socket_pwm_set -17 1']);
  assert.deepStrictEqual(
    messageToLines({ type: 'FW_COMMAND', cmd: 'drive', sockets: [0, 1, 2] }), ['drive 0,1,2']);
  assert.deepStrictEqual(
    messageToLines({ type: 'MODULE_SET', socket: 2, patch: { reading: { op: 'socket_ntc_read', value: 70 } } }),
    ['reading 2 socket_ntc_read 70']);
  for (const l of messageToLines({ type: 'MODULE_SET', socket: 3, patch: { add: 34, present: true } })) {
    assert.ok(!/[\r\n]/.test(l), 'no embedded newline');
  }
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'report', version: 2 }), ['report 2']);
  assert.deepStrictEqual(messageToLines({ type: 'SESSION_START' }), [], 'not the bridge\'s message');
});

test('events are routed: identity and state to MODULE_STATE, the rest to FW_LOG', () => {
  assert.strictEqual(eventToMessage({ ev: 'module', id: 'pbm_base:1' }).type, 'MODULE_STATE');
  assert.strictEqual(eventToMessage({ ev: 'module_state' }).type, 'MODULE_STATE');
  assert.strictEqual(eventToMessage({ ev: 'inject' }).type, 'MODULE_STATE');
  assert.strictEqual(eventToMessage({ ev: 'hal' }).type, 'FW_LOG');
  assert.strictEqual(eventToMessage({ ev: 'fw_log' }).type, 'FW_LOG');
  assert.strictEqual(eventToMessage({ ev: 'unrouted' }).type, 'FW_LOG');
});

// ── the safety MCU in the loop (NP-SIM-FW-001 §23, REQ-SIMFW-15) ───────────────────────────────────────────────────────────────

// @verifies REQ-SIMFW-12 REQ-SIMFW-15#a
test('a client string is never placed in a safety MCU command line', () => {
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'safety_attach', seed: '7\nquit', tier: 1, uid: 9, hw_version: 1 },
    { type: 'FW_COMMAND', cmd: 'safety_attach', seed: 256, tier: 1, uid: 9, hw_version: 1 },
    { type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 3, uid: 9, hw_version: 1 },
    { type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 16 },
    { type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, hw_version: 1 },                       // uid missing
    { type: 'FW_COMMAND', cmd: 'safety_attach', tier: 0 },                                              // seed missing
    { type: 'FW_COMMAND', cmd: 'safety_beat', state: 8 },
    { type: 'FW_COMMAND', cmd: 'safety_beat', state: '3\nquit' },
    { type: 'FW_COMMAND', cmd: 'safety_run', ms: 0, state: 3 },
    { type: 'FW_COMMAND', cmd: 'safety_run', ms: 60001, state: 3 },
    { type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3, bpm: '70\nquit' },
    { type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3, bpm: 301 },
    { type: 'FW_COMMAND', cmd: 'safety_run', ms: 1.5, state: 3 },
    { type: 'FW_COMMAND', cmd: 'safety_sig', which: 'good\nquit' },
    { type: 'FW_COMMAND', cmd: 'safety_sig', which: 'ugly' },
    { type: 'FW_COMMAND', cmd: 'safety_sig' },
    { type: 'FW_COMMAND', cmd: 'safety_limits', channel: 14, area_mcm2: 100 },
    { type: 'FW_COMMAND', cmd: 'safety_limits', channel: 5, area_mcm2: 65536 },
    { type: 'FW_COMMAND', cmd: 'safety_wave', channel: 5, class: 256, phase_us: 0 },
    { type: 'FW_COMMAND', cmd: 'safety_wave', channel: 5, class: 2, phase_us: '1\nquit' },
    { type: 'FW_COMMAND', cmd: 'safety_enable', lines: ['bes\nquit'] },
    { type: 'FW_COMMAND', cmd: 'safety_enable', lines: ['constructor'] },                                 // not a line, though an Object key
    { type: 'FW_COMMAND', cmd: 'safety_enable', lines: [32] },                                           // a client mask is never accepted
    { type: 'FW_COMMAND', cmd: 'safety_enable', lines: [] },
    { type: 'FW_COMMAND', cmd: 'safety_enable', mask: 32 },
    { type: 'FW_COMMAND', cmd: 'safety_disable', lines: 'bes' },
    { type: 'FW_COMMAND', cmd: 'safety_current', channel: 5, ua: 65536 },
    { type: 'FW_COMMAND', cmd: 'safety_adc', channel: 6, counts: 100 },
    { type: 'FW_COMMAND', cmd: 'safety_adc', channel: 0, counts: 4096 },
    { type: 'FW_COMMAND', cmd: 'safety_imp', channel: 4, ohm: 5000 },
    { type: 'FW_COMMAND', cmd: 'safety_imp', channel: 2, ohm: '5000\nquit' },
    { type: 'FW_COMMAND', cmd: 'safety_imp', channel: 2, ohm: -1 },
    { type: 'FW_COMMAND', cmd: 'safety_cvns_el', electrode: 2, ohm: 2000 },
    { type: 'FW_COMMAND', cmd: 'safety_hr', valid: 1, hr_x10: 700, age_ms: 0 },                         // a number, not a boolean
    { type: 'FW_COMMAND', cmd: 'safety_hr', valid: true, hr_x10: 70000, age_ms: 0 },
    { type: 'FW_COMMAND', cmd: 'safety_user', tag: 4294967296 },
    { type: 'FW_COMMAND', cmd: 'safety_reenable', on: 'true' },
    { type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'stall\nquit', n: 1 },
    { type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'reboot', n: 1 },
    { type: 'FW_COMMAND', cmd: 'safety_geom', channel: 'tdcs\nquit', on: true },
    { type: 'FW_COMMAND', cmd: 'safety_geom', channel: 'constructor', on: true },
    { type: 'FW_COMMAND', cmd: 'safety_geom', channel: 'tdcs', on: 1 },                                  // a number, not a boolean
    { type: 'FW_COMMAND', cmd: 'safety_geom', on: true },
    { type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'cmd_flip\nquit', n: 3 },
    { type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'stall', n: 1.5 },
  ];
  for (const m of hostile) {
    assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
  }
  // a command name is looked up, never forwarded: one that is not in the whitelist is refused
  for (const cmd of ['safety_rpeak\nquit', 'safety_anything', 'safety_status\nquit', 'safety_attach\nquit']) {
    assert.throws(() => messageToLines({ type: 'FW_COMMAND', cmd }), BridgeError, JSON.stringify(cmd));
  }
});

// @verifies REQ-SIMFW-12 REQ-SIMFW-15#a
test('a valid safety MCU message becomes exactly the well-formed lines the harness takes', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 }),
    ['safety_root 7', 'safety_uid 9', 'safety_tier 1 1', 'safety_attach']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 0 }), ['safety_root 7', 'safety_attach'], 'tier 0: no tier record');
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_beat', state: 3 }), ['safety_beat 3']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3 }), ['safety_run 1000 3']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3, bpm: 70 }), ['safety_run 1000 3 70']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_sig', which: 'bad' }), ['safety_sig bad']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_limits', channel: 5, area_mcm2: 1000 }), ['safety_limits 5 1000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_wave', channel: 5, class: 2, phase_us: 20000 }), ['safety_wave 5 2 20000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_enable', lines: ['bes'] }), ['safety_enable 32'], 'the mask is built here, from a name');
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_enable', lines: ['pbm_cranial', 'cvns'] }), ['safety_enable 1025']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_disable', lines: ['tdcs'] }), ['safety_disable 64']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_current', channel: 10, ua: 1000 }), ['safety_current 10 1000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_adc', channel: 0, counts: 600 }), ['safety_adc 0 600']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_imp', channel: 2, ohm: 5000 }), ['safety_imp 2 5000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_cvns_el', electrode: 1, ohm: 2000 }), ['safety_cvns_el 1 2000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_hr', valid: true, hr_x10: 700, age_ms: 0 }), ['safety_hr 1 700 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_user', tag: 1 }), ['safety_user 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_reenable', on: true }), ['safety_reenable 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_geom', channel: 'tdcs', on: true }), ['safety_geom tdcs 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'cmd_flip', n: 3 }), ['safety_fault cmd_flip 3 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'nv_program', n: 1, arg: 3 }), ['safety_fault nv_program 1 3']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'stall', n: 1 }), ['safety_fault stall 1 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_fault', kind: 'spi_flip', n: 3, arg: 4 }), ['safety_fault spi_flip 3 4']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_rpeak' }), ['safety_rpeak']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_status' }), ['safety_status']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'safety_root_corrupt' }), ['safety_root_corrupt']);
  assert.deepStrictEqual(Object.keys(SAFETY_LINES), ['pbm_cranial', 'bes', 'tdcs', 'vns', 'visual', 'intranasal', 'cvns', 'tms', 'pbm_1170', 'clin_stim'],
    'ten lines, in the MCU\'s order');
});

function fakeProc() {
  const proc = new EventEmitter();
  proc.written = [];
  proc.stdin = { write: (l) => { proc.written.push(l); return true; } };
  proc.stdout = Object.assign(new EventEmitter(), { setEncoding() {} });
  proc.kill = () => {};
  return proc;
}

// @verifies REQ-SIMFW-15#a
test('the OTP is programmed once, before the safety MCU is attached, and never again from a client', () => {
  const proc = fakeProc();
  const bridge = new FwBridge({ bin: 'x', spawnFn: () => proc }).start();
  const attach = { type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 };
  assert.ok(bridge.handle(attach));
  assert.deepStrictEqual(proc.written, ['safety_root 7\n', 'safety_uid 9\n', 'safety_tier 1 1\n', 'safety_attach\n']);
  assert.throws(() => bridge.handle(attach), BridgeError, 'a second attach would reprogram the OTP under a running MCU');
  assert.throws(() => bridge.handle({ type: 'FW_COMMAND', cmd: 'safety_root_corrupt' }), BridgeError);
  assert.strictEqual(proc.written.length, 4, 'and nothing was written for either');
  assert.ok(bridge.handle({ type: 'FW_COMMAND', cmd: 'safety_beat', state: 3 }), 'the other commands still go');
});

// @verifies REQ-SIMFW-15#b
test('the safety MCU\'s events are routed to the page: state, independent-watchdog reset, unknown pin', () => {
  assert.strictEqual(eventToMessage({ ev: 'safety_state', attached: true }).type, 'SAFETY_STATE');
  assert.strictEqual(eventToMessage({ ev: 'safety_iwdg_reset', t: 1, resets: 1 }).type, 'SAFETY_EVENT');
  assert.strictEqual(eventToMessage({ ev: 'safety_pin_unknown', t: 1, pin: 3 }).type, 'SAFETY_EVENT');
  assert.strictEqual(eventToMessage({ ev: 'unrouted', symbol: 'np_safety_hal_spi_transfer' }).type, 'FW_LOG', 'the absence of the link stays a log line');
  assert.strictEqual(eventToMessage({ ev: 'safety_state', attached: true }).event.attached, true, 'and the event is carried whole');
});

// @verifies REQ-SIMFW-15#b
test('a page that connects late is sent the last safety state, and none before an attach', () => {
  const proc = fakeProc();
  const bridge = new FwBridge({ bin: 'x', spawnFn: () => proc }).start();
  assert.strictEqual(bridge.list().safety, null, 'no safety MCU: no state');
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const ev = { ev: 'safety_state', cmd: 'status', attached: true, lines: 32, safety_mcu: 'in_loop' };
  proc.stdout.emit('data', JSON.stringify(ev) + '\n' + JSON.stringify({ ev: 'safety_iwdg_reset', t: 5, resets: 1 }) + '\n');
  assert.deepStrictEqual(seen.map((m) => m.type), ['SAFETY_STATE', 'SAFETY_EVENT']);
  assert.deepStrictEqual(bridge.list().safety, ev);
});

const BIN = process.env.NP_SIM_FW_BIN;

// @verifies REQ-SIMFW-11
test('end to end: the simulator refuses a PBM drive as the device does, so an armed fault is never reached', { skip: !BIN }, async () => {
  // OI-SIMFW-11: the production power governor refuses every load (OI-FWHUB-09) and the simulator keeps it.
  // The driver, rollback and injection paths behind it are covered by np_sim_pbm_tests, which open the governor
  // from C; the bridge has no way to.
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  for (const s of [0, 1, 2]) bridge.handle({ type: 'MODULE_SET', socket: s, patch: { add: 34 } });
  bridge.handle({ type: 'MODULE_FAIL', socket: 1, op: 'socket_pwm_set', code: -17, times: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'drive', sockets: [0, 1, 2] });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'status' });
  await wait(400);
  bridge.stop();

  const result = seen.find((m) => m.type === 'FW_LOG' && m.event.ev === 'result' && m.event.cmd === 'drive');
  assert.strictEqual(result.event.code, -18, 'the firmware refuses with NP_HUB_ERR_POWER_BUDGET');
  assert.strictEqual(result.event.active, 0, 'and no socket is active');
  const hal = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'hal');
  assert.strictEqual(hal.filter((m) => m.event.source === 'injected').length, 0, 'no write reached a tile, so the armed fault never fired');
  const states = seen.filter((m) => m.type === 'MODULE_STATE' && m.event.ev === 'module_state');
  assert.ok(states.every((m) => m.event.driven === false), 'every tile is dark');
  assert.ok(!seen.some((m) => m.type === 'FW_LOG' && m.event.ev === 'sim_policy'), 'and no policy override is announced');
  assert.strictEqual(bridge.list().modules.length, 3, 'MODULE_LIST holds the three tiles');
});

// @verifies REQ-SIMFW-11
test('end to end: a tDCS ramp runs the real driver and an over-delivery on one pair is flagged', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  for (const [p, sites] of [[0, [SITE.F3, SITE.F4]], [1, [SITE.P3, SITE.P4]]]) {
    bridge.handle({ type: 'MODULE_SET', kind: 'stim_pair', pair: p, patch: { add: 5, sites } });
  }
  bridge.handle({ type: 'FW_COMMAND', cmd: 'tdcs', anode: SITE.F3, cathode: SITE.F4, current_ua: 1000, ramp_s: 30, area_mcm2: 25000 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'advance', ms: 15000 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'sample', channel: 'tdcs' });
  bridge.handle({ type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { reading: { op: 'stim_read_current', value: 1900 } } });
  for (let i = 0; i < 4; i++) bridge.handle({ type: 'FW_COMMAND', cmd: 'sample', channel: 'tdcs' });
  await wait(500);
  bridge.stop();

  const samples = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'stim_sample').map((m) => m.event);
  assert.strictEqual(samples[0].current_ua, 500, 'halfway up the 30 s ramp the DAC delivers half the target');
  assert.strictEqual(samples.filter((s) => s.divergence_flagged).length, 1, 'the pinned over-delivery is flagged exactly once');
  const result = seen.find((m) => m.type === 'FW_LOG' && m.event.ev === 'result' && m.event.cmd === 'tdcs');
  assert.strictEqual(result.event.code, 0);
  assert.strictEqual(result.event.safety_mcu, 'not_in_loop', 'and the result says the safety MCU is not in the loop');
  assert.strictEqual(bridge.list().modules.length, 2, 'MODULE_LIST holds the two pairs');
});

// @verifies REQ-SIMFW-11
test('end to end: the real EEG driver configures the sim front end, reports a lost stop, and a second stop retries it (OI-SIMFW-16, closed)', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'MODULE_SET', kind: 'eeg', patch: { add: {} } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'eeg_init' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'eeg', channel_mask: 15, gain: 6, notch: 0, ref_mode: 0, adaptive_out: 0 });
  bridge.handle({ type: 'MODULE_FAIL', kind: 'eeg', op: 'eeg_stop', code: -17, times: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'eeg_stop' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'status' });
  await wait(300);
  const states = () => seen.filter((m) => m.type === 'MODULE_STATE' && m.event.id === 'eeg:0');
  const stops = () => seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'result' && m.event.cmd === 'eeg_stop');
  assert.strictEqual(stops()[0].event.code, -17, 'the driver reports the lost stop');
  assert.strictEqual(stops()[0].event.eeg_running, true, 'while the converter still runs');
  assert.strictEqual(states().pop().event.driven, true, 'and the module state says so');
  bridge.handle({ type: 'FW_COMMAND', cmd: 'eeg_stop' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'status' });
  await wait(300);
  bridge.stop();
  assert.strictEqual(stops()[1].event.code, 0, 'a second stop retries and lands');
  assert.strictEqual(stops()[1].event.eeg_running, false, 'the converter has stopped');
  assert.strictEqual(states().pop().event.driven, false, 'and the module state says so');
});

// @verifies REQ-SIMFW-11
test('end to end: the real VNS driver and HRV library run, and a clip out of contact is refused', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'MODULE_SET', kind: 'vns', patch: { add: 1500 } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'vns', side: 0, freq_mhz: 25000, amp_ua: 2000, pw_us: 250, ppg: 1, eeg_ref: 0, hrv_proto: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'vns_stop' });
  bridge.handle({ type: 'MODULE_SET', kind: 'vns', patch: { reading: { op: 'vns_impedance', value: 100 } } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'vns', side: 0, freq_mhz: 25000, amp_ua: 2000, pw_us: 250, ppg: 0, eeg_ref: 0, hrv_proto: 0 });
  await wait(500);
  bridge.stop();
  const results = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'result' && m.event.cmd === 'vns').map((m) => m.event);
  assert.strictEqual(results[0].code, 0);
  assert.strictEqual(results[0].stimulating, true, 'in contact the clip stimulates');
  assert.notStrictEqual(results[1].code, 0, 'out of contact the command is refused');
  assert.strictEqual(results[1].stimulating, false);
  const hrv = seen.filter((m) => m.type === 'FW_LOG' && m.event.fn === 'np_log_hrv_session');
  assert.strictEqual(hrv.length, 1, 'the real HRV session ended once, with the stop');
});

// @verifies REQ-SIMFW-11
test('end to end: the real audio driver plays, adapts to an EEG band, and a lost stop is visible', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'MODULE_SET', kind: 'audio', patch: { add: 8 } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'audio', mode: 0, carrier_hz: 200, beat_mhz: 6000, level_half_db: 40, bone: 0, adaptive: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'audio_eeg_freq', freq_mhz: 10000 });
  bridge.handle({ type: 'MODULE_FAIL', kind: 'audio', op: 'audio_stop_planar', code: -17, times: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'audio_stop' });
  await wait(500);
  bridge.stop();
  const results = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'result').map((m) => m.event);
  assert.strictEqual(results.find((r) => r.cmd === 'audio_eeg_freq').beat_mhz, 10000, 'the beat follows the dominant frequency');
  const stop = results.find((r) => r.cmd === 'audio_stop');
  assert.strictEqual(stop.code, 0, 'the driver reports the stop done');
  assert.strictEqual(stop.mode, 'binaural', 'while the planar drivers still play');   // the simulator reports the mode by name (NP-CONV-001 §6.1)
});

// @verifies REQ-SIMFW-11
test('end to end: the real goggle driver emits, and the Hall edge cuts it through the driver\'s own handler', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'MODULE_SET', kind: 'visual', patch: { add: { seated: true, eye_open: true, mpe_ok: true } } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'vis_init' });
  // 66 Hz: outside the 1 to 65 Hz photic refusal (REQ-FWHUB-65; it was 2 Hz until the lower edge moved to 1, OI-FWHUB-38,
  // and 61 Hz until the upper edge moved to 65, OI-FWHUB-40).
  bridge.handle({ type: 'FW_COMMAND', cmd: 'vis', mode: 0, freq_hz: 66, duty_pct: 50, wl: 0, zone_lo: 63, zone_hi: 0, emdr_mhz: 0, irlt: 0, shade: 0 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'vis_lift' });
  await wait(500);
  bridge.stop();
  const results = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'result').map((m) => m.event);
  assert.strictEqual(results.find((r) => r.cmd === 'vis').emitting, true, 'the goggles emit');
  const lift = results.find((r) => r.cmd === 'vis_lift');
  assert.strictEqual(lift.emitting, false, 'and the lift edge turned them off');
  assert.strictEqual(lift.edges_delivered, 1);
  assert.ok(seen.some((m) => m.type === 'FW_LOG' && m.event.ev === 'hall_edge' && m.event.handler_registered === true), 'through a handler the driver registered');
});

// @verifies REQ-SIMFW-11
test('end to end: a bilateral intranasal command that fails on its second side stops the first, so nothing is driven (OI-SIMFW-21, fixed), and a T2 stub refuses', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'MODULE_SET', kind: 'intranasal', patch: { add: { auth: true, contact: true } } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'ins_init' });
  bridge.handle({ type: 'MODULE_FAIL', kind: 'intranasal', op: 'ins_pwm_set', code: -17, times: 1, after: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'ins', side: 0, freq_code: 40, duty: 20, cur_660: 60, cur_808: 70 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'stub', name: 'tms', op: 'control' });
  await wait(500);
  bridge.stop();
  const r = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'result' && m.event.cmd === 'ins').map((m) => m.event)[0];
  assert.notStrictEqual(r.code, 0, 'the command fails');
  assert.strictEqual(r.left_on, false, 'the left side that was written is stopped again, not left driven');
  assert.strictEqual(r.right_on, false, 'and the right side never started');
  const stub = seen.find((m) => m.type === 'FW_LOG' && m.event.ev === 'stub').event;
  assert.ok(stub.code < 0, 'the TMS stub refuses');
  assert.strictEqual(stub.requested_enables & 0x800, 0, 'and requests no TMS enable');
});

// @verifies REQ-SIMFW-11
test('end to end: the real cervical VNS flow gets from the baseline through the grant to steady delivery (OI-SIMFW-22, fixed)', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'MODULE_SET', kind: 'cvns', patch: { add: { left_kohm: 2.5, right_kohm: 2.5, unix_base_s: 1700000000 } } });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'cvns_init' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'cvns', side: 2, freq_mhz: 10000, amp_ua: 1000, pw_us: 250, ramp_s: 10, baseline_req: 1 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'cvns_mcu', granted_mask: 1024, status: 0 });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'cvns_run', ms: 22000, bpm: 70 });
  await wait(800);
  bridge.stop();
  const st = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'cvns_state').map((m) => m.event).pop();
  assert.strictEqual(st.baseline_valid, true, 'the real detector found the 70 BPM baseline');
  assert.strictEqual(st.stage, 4, 'and the session is in steady delivery (ACTIVE)');
  assert.strictEqual(st.abort_reason, 0, 'with no abort reason');
  assert.strictEqual(st.enable_requested, true);
  assert.strictEqual(st.safety_mcu, 'scenario', 'the state says the safety MCU is the scenario');
});

// @verifies REQ-SIMFW-15#a REQ-SIMFW-15#b
test('end to end: through the bridge the safety MCU grants a BES line, then the heartbeat is lost and it cuts it', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  const send = (m) => bridge.handle(m);
  send({ type: 'FW_COMMAND', cmd: 'status' });
  await wait(100);
  assert.strictEqual(seen.filter((m) => m.type === 'SAFETY_STATE').length, 0, 'no safety state before an attach');
  send({ type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 });
  send({ type: 'FW_COMMAND', cmd: 'safety_imp', channel: 2, ohm: 5000 });
  send({ type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { add: 5, sites: [SITE.F3, SITE.F4] } });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3 });
  send({ type: 'FW_COMMAND', cmd: 'safety_sig', which: 'good' });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 400, state: 3 });
  // the declarations come after the session has started: the session-start reset wipes an earlier one (np_sim_safety_tests.c)
  send({ type: 'FW_COMMAND', cmd: 'safety_wave', channel: 5, class: 2, phase_us: 20000 });
  send({ type: 'FW_COMMAND', cmd: 'safety_limits', channel: 5, area_mcm2: 1000 });
  send({ type: 'FW_COMMAND', cmd: 'bes', sites: [SITE.F3, SITE.F4], waveform: 0, freq_mhz: 10000, amp_ua: 500 });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3 });
  await wait(300);
  const states = () => seen.filter((m) => m.type === 'SAFETY_STATE').map((m) => m.event);
  const granted = states().pop();
  assert.strictEqual(granted.attached, true);
  assert.strictEqual(granted.safety_mcu, 'in_loop');
  assert.strictEqual((granted.lines >> 1) & 1, 1, 'the BES line (index 1) is enabled');
  assert.strictEqual((granted.granted >> 5) & 1, 1, 'and granted (bit 5)');
  send({ type: 'FW_COMMAND', cmd: 'advance', ms: 2500 });
  send({ type: 'FW_COMMAND', cmd: 'status' });
  await wait(300);
  bridge.stop();
  const cut = states().pop();
  assert.strictEqual((cut.lines >> 1) & 1, 0, 'with no heartbeat the MCU cuts the BES line');
  assert.strictEqual((cut.requested >> 5) & 1, 1, 'while the hub still requests it');
  assert.strictEqual(bridge.list().safety.lines, cut.lines, 'and MODULE_LIST carries that state');
});

// @verifies REQ-FWHUB-82#d
test('end to end: the withhold report says the BES line is held for its undeclared waveform class, and drops it once declared', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  const send = (m) => bridge.handle(m);
  const states = () => seen.filter((m) => m.type === 'SAFETY_STATE').map((m) => m.event);
  send({ type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 });
  send({ type: 'FW_COMMAND', cmd: 'safety_imp', channel: 2, ohm: 5000 });
  send({ type: 'MODULE_SET', kind: 'stim_pair', pair: 0, patch: { add: 5, sites: [SITE.F3, SITE.F4] } });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3 });
  send({ type: 'FW_COMMAND', cmd: 'safety_sig', which: 'good' });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 400, state: 3 });
  send({ type: 'FW_COMMAND', cmd: 'bes', sites: [SITE.F3, SITE.F4], waveform: 0, freq_mhz: 10000, amp_ua: 500 });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3 });
  await wait(300);
  const held = states().pop();
  assert.strictEqual((held.requested >> 5) & 1, 1, 'the hub requests the BES line');
  assert.strictEqual((held.lines >> 1) & 1, 0, 'and the MCU does not enable it (status OK, no fault slot)');
  assert.strictEqual(held.status, 0, 'with status OK');
  assert.strictEqual(held.withhold_valid, true, 'the reply carries a valid withhold report');
  assert.strictEqual((held.withhold_decl >> 5) & 1, 1, 'which names the BES line (bit 5) as held by the waveform-declaration gate');
  assert.strictEqual(held.withhold_geom, 0, 'and nothing as held by the geometry gate');
  assert.strictEqual((held.withhold_decl_decided >> 5) & 1, 1, 'and the declaration gate DECIDES it: nothing else holds the line (signed, in contact)');
  assert.strictEqual(held.withhold_geom_decided, 0, 'the geometry gate decides nothing');
  send({ type: 'FW_COMMAND', cmd: 'safety_wave', channel: 5, class: 2, phase_us: 20000 });
  send({ type: 'FW_COMMAND', cmd: 'safety_limits', channel: 5, area_mcm2: 1000 });
  send({ type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 3 });
  await wait(300);
  bridge.stop();
  const driven = states().pop();
  assert.strictEqual((driven.lines >> 1) & 1, 1, 'declared, the line is enabled');
  assert.strictEqual((driven.withhold_decl >> 5) & 1, 0, 'and the report no longer names it');
  assert.strictEqual((driven.withhold_decl_decided >> 5) & 1, 0, 'in the decided mask either');
});

// ── the app's protocol upload, over the hub's own transport (NP-SIM-FW-001 §26, REQ-SIMFW-17) ──────────────────────────────────

const nodeCrypto = require('node:crypto');
const GOLDEN_UNSTAMPED = require('../../common/testdata/hub-descriptor-golden.json');   // the app compiler's own output: header, commands, zeroed signature slot, no device serial
// The TEST device serial the twin reports (np_sim_proto.c, UC-137): 0x5a in every byte.  The app reads DEVICE_SERIAL at link and stamps it into
// the header (bytes 28 to 59) before signing; the goldens are compiled with none, so they are stamped here as the app would.  The hub's guard
// fails closed (REQ-FWHUB-90): a serial-less (all-zero) descriptor is refused by any helmet.
const TEST_SERIAL = '5a'.repeat(32);
const forDevice = (hex) => hex.slice(0, 56) + TEST_SERIAL + hex.slice(120);
const GOLDEN = Object.fromEntries(Object.entries(GOLDEN_UNSTAMPED).map(([k, v]) => [k, forDevice(v)]));
const framed = (blob) => Buffer.concat([Buffer.from(new Uint32Array([blob.length]).buffer), blob]);   // a 4-byte little-endian length, then the blob
// The one-time upload challenge (REQ-FWHUB-97): the app reads UPLOAD_CHALLENGE (0x0024, 36) on the link right before it signs each upload and
// stamps it into the header's last 16 bytes (107 to 122).  The goldens are compiled with none (zeros), so a test stamps the one the twin issued.
const UPLOAD_CHALLENGE_ID = 36;
const withChallenge = (hex, challengeHex) => hex.slice(0, 214) + challengeHex + hex.slice(246);
/** The challenge the twin answered to the latest UPLOAD_CHALLENGE read in `seen`, as hex (32 characters), or undefined. */
const lastChallenge = (seen) => (seen.filter((m) => m.type === 'GATT_EVENT' && m.event.ev === 'gatt_read' && m.event.id === UPLOAD_CHALLENGE_ID && m.event.att === 0).pop() || {}).event?.hex;

// @verifies REQ-SIMFW-17#a
test('the bridge relays a protocol upload as validated hex and nothing else', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'proto_feed', hex: '0a0B' }), ['proto_feed 0a0B']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'proto_sign', hex: 'ff'.repeat(100) }), [`proto_sign ${'ff'.repeat(100)}`]);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'proto_pump' }), ['proto_pump']);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'proto_feed', hex: '0a\nquit' },
    { type: 'FW_COMMAND', cmd: 'proto_feed', hex: '0a0' },                       // odd length
    { type: 'FW_COMMAND', cmd: 'proto_feed', hex: 'zz' },
    { type: 'FW_COMMAND', cmd: 'proto_feed', hex: '' },
    { type: 'FW_COMMAND', cmd: 'proto_feed', hex: 12 },
    { type: 'FW_COMMAND', cmd: 'proto_feed' },
    { type: 'FW_COMMAND', cmd: 'proto_feed', hex: '00'.repeat(6208) },           // more than one whole frame
    { type: 'FW_COMMAND', cmd: 'proto_sign', hex: '00'.repeat(6204) },           // more than one whole blob
    { type: 'FW_COMMAND', cmd: 'proto_sign', hex: ['00'] },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m).slice(0, 80));
});

/** Runs one upload through the real firmware process: sign, feed in `chunk`-byte writes, pump; returns what the firmware reported. */
async function upload(blobHex, { chunk = 20, mutate = (b) => b, extra = [], before = [], challenge = true } = {}) {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  for (const e of before) bridge.handle(e);
  await wait(before.length ? 400 : 0);
  // The GATT service up, so the upload check can be notified: UPLOAD_CHECK requires an encrypted link (REQ-FWHUB-81) and the twin's bonded link is
  // reported encrypted at gatt_init.  Without it the notification is dropped, as it is on a hub with nobody entitled to receive it.
  bridge.handle({ type: 'FW_COMMAND', cmd: 'gatt_init' });
  await wait(300);
  // As the app does: read the one-time upload challenge, and stamp it into the header before the signing service signs (REQ-FWHUB-97 (f)).
  if (challenge) {
    bridge.handle({ type: 'FW_COMMAND', cmd: 'gatt_read', id: UPLOAD_CHALLENGE_ID });
    await wait(200);
    blobHex = withChallenge(blobHex, lastChallenge(seen));
  }
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_sign', hex: blobHex });
  await wait(300);
  const signed = seen.find((m) => m.type === 'FW_LOG' && m.event.ev === 'proto_signed').event;
  const blob = mutate(Buffer.from(signed.hex, 'hex'));
  const bytes = framed(blob);
  for (let i = 0; i < bytes.length; i += chunk) bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_feed', hex: bytes.subarray(i, i + chunk).toString('hex') });
  for (const e of extra) bridge.handle(e);
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_pump' });
  await wait(500);
  bridge.stop();
  const ev = seen.filter((m) => m.type === 'FW_LOG').map((m) => m.event);
  return {
    blob,
    feeds: ev.filter((e) => e.ev === 'result' && e.cmd === 'proto_feed'),
    pump: ev.find((e) => e.ev === 'result' && e.cmd === 'proto_pump'),
    frame: (seen.filter((m) => m.type === 'GATT_EVENT').map((m) => m.event).find((e) => e.ev === 'gatt_notify') || {}).hex,   // the hub's GATT notification, routed as the app would receive it
  };
}

// @verifies REQ-SIMFW-17#b,c
test('end to end: a protocol split into 20-byte writes is reassembled by the hub\'s transport, hashed as received, and given a verdict frame', { skip: !BIN }, async () => {
  const r = await upload(GOLDEN.pbm660, { chunk: 20 });
  assert.ok(r.feeds.length > 1 && r.feeds.every((f) => f.code === 0), 'every fragment is accepted');
  assert.strictEqual(r.pump.blob, true, 'and a whole blob came out of the mailbox');
  assert.strictEqual(r.pump.len, r.blob.length, 'with every byte of it');
  assert.strictEqual(r.pump.session_started, false, 'the runner is not in the loop, and the pump says no session started');
  const f = Buffer.from(r.frame, 'hex');
  assert.strictEqual(f.length, 34, 'the frame is the 34 bytes np_upload_check.c sends');
  assert.strictEqual(f.subarray(2).toString('hex'), nodeCrypto.createHash('sha256').update(r.blob).digest('hex'), 'its hash is the SHA-256 of the bytes as they arrived');
  assert.strictEqual(f[0], 2, 'a verdict (REFUSED), not still PENDING');
});

// @verifies REQ-SIMFW-17#c
test('end to end: the hub\'s own parser runs before its signature check, so a bad magic word is refused as one (OI-SIMFW-42)', { skip: !BIN }, async () => {
  const r = await upload(GOLDEN.pbm660, { mutate: (b) => { b[0] ^= 0xff; return b; } });   // the magic word, after the TEST signature was made
  assert.notStrictEqual(r.pump.code, -6, 'not as a bad signature');
  assert.strictEqual(r.pump.code, -4, 'but as NP_HUB_ERR_BAD_MAGIC');
  assert.strictEqual(Buffer.from(r.frame, 'hex')[1], 4, 'and the frame names that reason');
});

// @verifies REQ-SIMFW-17#c
test('end to end: a protocol the TEST key signed is accepted by the hub\'s own verifier, and a flipped bit in it is refused as a bad signature (OI-SIMFW-42)', { skip: !BIN }, async () => {
  // OI-SIMFW-42 was a call in the wrong argument order and a 256-byte cap in the shared library: np_protocol.c now calls
  // np_proto_verify_signature, which takes a message up to NP_HUB_PROTO_BLOB_MAX.  The golden protocols are 300 to 560 bytes.
  // The admissions after the signature (tier, hardware version) read what the safety MCU reported, so the MCU is attached with a T1 record for
  // hardware version 1 and runs one second of heartbeats first, as it does before a session (REQ-FWHUB-61, SWR-HV-08).
  const mcu = [{ type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 }, { type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 0 }];
  const r = await upload(GOLDEN.pbm660, { before: mcu });
  assert.strictEqual(r.pump.code, 0, 'NP_HUB_OK');
  const f = Buffer.from(r.frame, 'hex');
  assert.deepStrictEqual([f[0], f[1]], [1, 0], 'ACCEPTED, no reason');
  const bad = await upload(GOLDEN.pbm660, { before: mcu, mutate: (b) => { b[100] ^= 0x01; return b; } });   // a command byte, after the TEST signature was made
  assert.strictEqual(bad.pump.code, -6, 'NP_HUB_ERR_BAD_SIGNATURE');
  const bf = Buffer.from(bad.frame, 'hex');
  assert.deepStrictEqual([bf[0], bf[1]], [2, 6], 'REFUSED, reason 6');
});

// @verifies REQ-SIMFW-17#a,e
test('the bridge relays the TEST device serial as whole hex and the boot decision as a whitelisted name', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'proto_serial', hex: '11'.repeat(32) }), [`proto_serial ${'11'.repeat(32)}`]);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'proto_boot', mode: 'refuse' }), ['proto_boot refuse']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'proto_boot', mode: 'admit' }), ['proto_boot admit']);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'proto_serial', hex: '11'.repeat(31) },            // not the whole serial
    { type: 'FW_COMMAND', cmd: 'proto_serial', hex: '11'.repeat(33) },
    { type: 'FW_COMMAND', cmd: 'proto_serial', hex: '1\nquit' + '1'.repeat(61) },
    { type: 'FW_COMMAND', cmd: 'proto_serial' },
    { type: 'FW_COMMAND', cmd: 'proto_boot', mode: 'admit\nquit' },
    { type: 'FW_COMMAND', cmd: 'proto_boot', mode: 'maybe' },
    { type: 'FW_COMMAND', cmd: 'proto_boot' },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m).slice(0, 80));
});

const MCU = [{ type: 'FW_COMMAND', cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 }, { type: 'FW_COMMAND', cmd: 'safety_run', ms: 1000, state: 0 }];

// @verifies REQ-SIMFW-17#e
test('end to end: the device-serial replay guard is live: a protocol for another serial is refused as the wrong device, and a loaded one says so', { skip: !BIN }, async () => {
  const ok = await upload(GOLDEN.pbm660, { before: MCU });
  assert.strictEqual(ok.pump.code, 0);
  assert.strictEqual(ok.pump.loaded, true, 'np_runner_load took it');
  assert.strictEqual(ok.pump.session_started, false, 'and no session started: np_runner_run is not modelled (OI-SIMFW-45)');
  const other = await upload(GOLDEN.pbm660, { before: [{ type: 'FW_COMMAND', cmd: 'proto_serial', hex: '11'.repeat(32) }, ...MCU] });
  assert.strictEqual(other.pump.code, -7, 'NP_HUB_ERR_WRONG_DEVICE');
  assert.strictEqual(other.pump.loaded, false);
  assert.deepStrictEqual([Buffer.from(other.frame, 'hex')[0], Buffer.from(other.frame, 'hex')[1]], [2, 7], 'REFUSED, reason 7');
});

// @verifies REQ-FWHUB-90#c
test('end to end: the replay guard fails closed: a helmet whose serial is all zero refuses even a serial-less protocol as serial unknown, and a serial-less protocol is refused by a provisioned one', { skip: !BIN }, async () => {
  const blank = await upload(GOLDEN_UNSTAMPED.pbm660, { before: [{ type: 'FW_COMMAND', cmd: 'proto_serial', hex: '00'.repeat(32) }, ...MCU] });
  assert.strictEqual(blank.pump.code, -44, 'an unprovisioned (all-zero) helmet is NP_HUB_ERR_SERIAL_UNKNOWN, not a match for an all-zero header');
  assert.strictEqual(blank.pump.loaded, false);
  assert.deepStrictEqual([Buffer.from(blank.frame, 'hex')[0], Buffer.from(blank.frame, 'hex')[1]], [2, 44], 'REFUSED, reason 44');
  const serialLess = await upload(GOLDEN_UNSTAMPED.pbm660, { before: MCU });
  assert.strictEqual(serialLess.pump.code, -7, 'a protocol compiled without the device serial is refused by the TEST device');
  assert.strictEqual(serialLess.pump.loaded, false);
});

// @verifies REQ-FWHUB-97#c,d
test('end to end: the one-time upload challenge is used up by the take, so the same signed bytes sent again are refused as reason 45, and a fresh challenge is accepted', { skip: !BIN }, async () => {
  // Without a read, no challenge is outstanding and the hub refuses the descriptor (NP_HUB_ERR_CHALLENGE, reason 45), after the signature and the serial.
  const none = await upload(GOLDEN.pbm660, { before: MCU, challenge: false });
  assert.strictEqual(none.pump.code, -45, 'no challenge read: NP_HUB_ERR_CHALLENGE');
  assert.strictEqual(none.pump.loaded, false);
  assert.deepStrictEqual([Buffer.from(none.frame, 'hex')[0], Buffer.from(none.frame, 'hex')[1]], [2, 45], 'REFUSED, reason 45');
  // One process: the first upload carries the challenge and is refused for another reason (the boot admits no session); the take used the
  // challenge all the same, so the same bytes sent again are refused for the challenge; a new read and a new signature are accepted.
  const r = await gattPhases([
    () => [...UPLOAD_MCU, { cmd: 'proto_boot', mode: 'refuse' }, { cmd: 'gatt_init' }, { cmd: 'gatt_read', id: UPLOAD_CHALLENGE_ID }],
    (log, seen) => [{ cmd: 'proto_sign', hex: withChallenge(GOLDEN.pbm660, lastChallenge(seen)) }],
    (log) => {
      const bytes = framed(Buffer.from(log.filter((e) => e.ev === 'proto_signed').pop().hex, 'hex')).toString('hex');
      return [{ cmd: 'proto_feed', hex: bytes }, { cmd: 'proto_pump' }, { cmd: 'proto_boot', mode: 'admit' }, { cmd: 'proto_feed', hex: bytes }, { cmd: 'proto_pump' },
        { cmd: 'gatt_read', id: UPLOAD_CHALLENGE_ID }];
    },
    (log, seen) => [{ cmd: 'proto_sign', hex: withChallenge(GOLDEN.pbm660, lastChallenge(seen)) }],
    (log) => [{ cmd: 'proto_feed', hex: framed(Buffer.from(log.filter((e) => e.ev === 'proto_signed').pop().hex, 'hex')).toString('hex') }, { cmd: 'proto_pump' }],
  ]);
  const pumps = r.log.filter((e) => e.ev === 'result' && e.cmd === 'proto_pump').map((e) => e.code);
  assert.deepStrictEqual(pumps, [-25, -45, 0], 'BOOT_REFUSED (the challenge was used at the take), then CHALLENGE for the same bytes again, then OK with a fresh challenge');
});

// @verifies REQ-SIMFW-17#e
test('end to end: a boot that did not admit sessions refuses every protocol, as the device does today (OI-NVRAM-19)', { skip: !BIN }, async () => {
  const r = await upload(GOLDEN.pbm660, { before: [{ type: 'FW_COMMAND', cmd: 'proto_boot', mode: 'refuse' }, ...MCU] });
  assert.strictEqual(r.pump.code, -25, 'NP_HUB_ERR_BOOT_REFUSED');
  assert.strictEqual(r.pump.loaded, false);
});

// @verifies REQ-SIMFW-17#e
test('end to end: a protocol that was loaded holds the session lease, so a second is refused while it is held', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  for (const e of MCU) bridge.handle(e);
  await wait(400);
  bridge.handle({ type: 'FW_COMMAND', cmd: 'gatt_init' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'gatt_read', id: UPLOAD_CHALLENGE_ID });
  await wait(300);
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_sign', hex: withChallenge(GOLDEN.pbm660, lastChallenge(seen)) });
  await wait(300);
  const signed = seen.find((m) => m.type === 'FW_LOG' && m.event.ev === 'proto_signed').event;
  const bytes = framed(Buffer.from(signed.hex, 'hex')).toString('hex');
  // The second is the same bytes: the session lease refuses it before its (now used) challenge is looked at.
  for (let i = 0; i < 2; i++) {
    bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_feed', hex: bytes });
    bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_pump' });
    await wait(300);
  }
  bridge.stop();
  const pumps = seen.filter((m) => m.type === 'FW_LOG' && m.event.ev === 'result' && m.event.cmd === 'proto_pump').map((m) => m.event);
  assert.deepStrictEqual(pumps.map((p) => p.code), [0, -13], 'loaded, then NP_HUB_ERR_SESSION_ACTIVE: np_lease_claim refuses while the first is held');
});

// @verifies REQ-SIMFW-17#b
test('end to end: a zero length prefix is refused by the hub\'s transport, and a second blob is refused until the first is taken', { skip: !BIN }, async () => {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_feed', hex: '00000000' });
  const small = Buffer.alloc(200, 7);
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_feed', hex: framed(small).toString('hex') });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_feed', hex: framed(small).toString('hex') });   // the first is still in the mailbox
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_pump' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'proto_pump' });
  await wait(500);
  bridge.stop();
  const ev = seen.filter((m) => m.type === 'FW_LOG').map((m) => m.event);
  const feeds = ev.filter((e) => e.ev === 'result' && e.cmd === 'proto_feed').map((e) => e.code);
  assert.deepStrictEqual(feeds, [-2, 0, -13], 'INVALID_ARG, accepted, then SESSION_ACTIVE: the device\'s own transport answers');
  const pumps = ev.filter((e) => e.ev === 'result' && e.cmd === 'proto_pump');
  assert.strictEqual(pumps[0].blob, true, 'the first blob is taken');
  assert.strictEqual(pumps[1].blob, false, 'and there is no second');
});


// ── the hub's GATT service, answered by np_gatt_server.c (NP-SIM-FW-001 §27, REQ-SIMFW-19) ──────────────────────

// @verifies REQ-SIMFW-19#a
test('the bridge relays GATT reads and writes as validated ids and hex and nothing else', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_init' }), ['gatt_init']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_table' }), ['gatt_table']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_disconnect' }), ['gatt_disconnect']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_link', encrypted: true }), ['gatt_link 1']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_link', encrypted: false }), ['gatt_link 0']);
  for (const bad of [{}, { encrypted: 1 }, { encrypted: 'true' }, { encrypted: null }]) {
    assert.throws(() => messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_link', ...bad }), BridgeError, JSON.stringify(bad));
  }
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_read', id: 24 }), ['gatt_read 24 0']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_read', id: 24, offset: 20 }), ['gatt_read 24 20']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'gatt_write', id: 15, hex: '01' }), ['gatt_write 15 01']);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'gatt_read', id: '24\nquit' },
    { type: 'FW_COMMAND', cmd: 'gatt_read', id: -1 },
    { type: 'FW_COMMAND', cmd: 'gatt_read', id: 65536 },
    { type: 'FW_COMMAND', cmd: 'gatt_read', id: 24, offset: '0; quit' },
    { type: 'FW_COMMAND', cmd: 'gatt_read' },
    { type: 'FW_COMMAND', cmd: 'gatt_write', id: 8, hex: '01\nquit' },
    { type: 'FW_COMMAND', cmd: 'gatt_write', id: 8, hex: '0' },
    { type: 'FW_COMMAND', cmd: 'gatt_write', id: 8, hex: '00'.repeat(513) },       // more than one ATT write
    { type: 'FW_COMMAND', cmd: 'gatt_write', id: 8 },
    { type: 'FW_COMMAND', cmd: 'gatt_init; quit' },
  ];
  for (const m of hostile) {
    // a hostile value is refused; an unknown cmd is not the bridge's and yields no command line at all
    let lines = null;
    try { lines = messageToLines(m); } catch (e) { assert.ok(e instanceof BridgeError); continue; }
    assert.deepStrictEqual(lines, [], JSON.stringify(m));
  }
});

/** Runs GATT messages against the real firmware process; returns the GATT_EVENTs and the logged events in order. */
async function gatt(messages) {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  await wait(300);                                         // the firmware process is up before the first command
  for (const m of messages) bridge.handle({ type: 'FW_COMMAND', ...m });
  await wait(600);
  bridge.stop();
  return { events: seen.filter((m) => m.type === 'GATT_EVENT').map((m) => m.event), log: seen.filter((m) => m.type === 'FW_LOG').map((m) => m.event) };
}

// @verifies REQ-SIMFW-19#b
test('end to end: the device\'s own GATT server answers; what the hub does not publish is not found', { skip: !BIN }, async () => {
  const r = await gatt([
    { cmd: 'gatt_read', id: 24 },                          // before gatt_init: the service is not up
    { cmd: 'gatt_init' }, { cmd: 'gatt_table' },
    { cmd: 'gatt_read', id: 24 },                          // UPLOAD_CHECK: 34 bytes, status none
    { cmd: 'gatt_read', id: 16 }, { cmd: 'gatt_read', id: 16 },   // WARRANTY_TOKEN: drawn once, kept
    { cmd: 'gatt_read', id: 17 },                          // FIRMWARE_VERSION: not published
    { cmd: 'gatt_write', id: 8, hex: '00000000' },         // PROTOCOL_UPLOAD: published; a length of 0 is refused by the transport
    { cmd: 'gatt_read', id: 22 },                          // ACTIVE_USER is write-only
    { cmd: 'gatt_write', id: 15, hex: '0102' },            // SESSION_STOP takes exactly one byte
  ]);
  assert.ok(r.log.some((e) => e.ev === 'error' && /not up/.test(e.what)), 'a read before gatt_init is refused');
  const table = r.events.filter((e) => e.ev === 'gatt_char');
  assert.ok(table.length > 10 && table.every((c) => c.count === table.length), 'every characteristic is reported, in order');
  const ids = table.map((c) => c.id);
  assert.ok(ids.includes(24) && ids.includes(16) && ids.includes(23), 'the hub publishes the upload check, the warranty token and the serial');
  assert.ok(ids.includes(8) && !ids.includes(17), 'and publishes the protocol upload (OI-SIMFW-49) but not the firmware version');
  const reads = r.events.filter((e) => e.ev === 'gatt_read');
  const byId = (id) => reads.filter((e) => e.id === id);
  assert.strictEqual(byId(24)[0].att, 0);
  assert.strictEqual(byId(24)[0].hex.length, 68, 'UPLOAD_CHECK is 34 bytes');
  assert.strictEqual(byId(24)[0].hex.slice(0, 2), '00', 'status: none yet');
  assert.strictEqual(byId(16)[0].hex.length, 64, 'the warranty token is 32 bytes');
  assert.strictEqual(byId(16)[0].hex, byId(16)[1].hex, 'drawn once and kept');
  assert.strictEqual(byId(17)[0].att, 0x0a, 'FIRMWARE_VERSION: attribute not found');
  assert.strictEqual(byId(22)[0].att, 0x02, 'a write-only characteristic is not readable');
  const writes = r.events.filter((e) => e.ev === 'gatt_write');
  assert.strictEqual(writes.find((e) => e.id === 8).att, 0x80, 'the protocol upload is published: a length of 0 reaches the transport and is refused (NP_ATT_APP_REFUSED), not not-found');
  assert.strictEqual(writes.find((e) => e.id === 15).att, 0x0d, 'a write of the wrong length is refused before the handler sees it');
});

// ── the app's protocol upload over GATT: the transport's framing is the wire (OI-SIMFW-49, REQ-FWHUB-80) ──────────────────────

const UPLOAD_STREAM = require('../../common/testdata/upload-stream-golden.json');   // the exact writes the apps' chunkers make; the Kotlin and Swift tests pin them

/** Two phases against one firmware process, so the second can use what the first reported (a signed blob). Returns the GATT_EVENTs and the logged events. */
async function gattTwoPhase(phase1, build) {
  return gattPhases([() => phase1, build]);
}

/** Phases against one firmware process: each is given the logged events and every message so far, and returns the next messages. */
async function gattPhases(phases) {
  const bridge = new FwBridge({ bin: BIN }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  await wait(300);
  for (const phase of phases) {
    const log = seen.filter((m) => m.type === 'FW_LOG').map((m) => m.event);
    for (const m of phase(log, seen)) bridge.handle({ type: 'FW_COMMAND', ...m });
    await wait(900);
  }
  bridge.stop();
  const events = seen.filter((m) => m.type === 'GATT_EVENT').map((m) => m.event);
  const log = seen.filter((m) => m.type === 'FW_LOG').map((m) => m.event);
  return {
    events, log,
    writes: events.filter((e) => e.ev === 'gatt_write' && e.id === 8),
    pump: log.find((e) => e.ev === 'result' && e.cmd === 'proto_pump'),
    frame: (events.filter((e) => e.ev === 'gatt_notify' && e.id === 24).pop() || {}).hex,   // UPLOAD_CHECK, as the app is notified of it
  };
}

const chunkCase = (name) => UPLOAD_STREAM.cases.find((c) => c.name === name);
const UPLOAD_MCU = [{ cmd: 'safety_attach', seed: 7, tier: 1, uid: 9, hw_version: 1 }, { cmd: 'safety_run', ms: 1000, state: 0 }];

// @verifies REQ-FWHUB-80#a
test('end to end: the exact writes the apps\' chunkers make, at every write size, are taken by the hub\'s GATT server and reassembled by its transport (OI-SIMFW-49, OI-SIMFW-63)', { skip: !BIN }, async () => {
  const c = chunkCase('golden_pbm660');
  for (const size of UPLOAD_STREAM.write_sizes) {
    const chunks = size === 512 ? c.chunks : c.chunks_by_write_size[String(size)];
    const r = await gattTwoPhase([{ cmd: 'gatt_init' }], () => [
      ...chunks.map((hex) => ({ cmd: 'gatt_write', id: 8, hex })), { cmd: 'proto_pump' },
    ]);
    assert.strictEqual(r.writes.length, chunks.length, `one answer a write at ${size}`);
    assert.ok(r.writes.every((w) => w.att === 0), `every write is accepted (ATT success) at ${size}`);
    assert.strictEqual(r.pump.blob, true, `a whole blob came out of the transport at ${size}`);
    assert.strictEqual(r.pump.len, c.blob.length / 2, `with every byte of it at ${size}`);
    // The golden descriptor carries a zeroed signature slot: the hub takes it in, parses it and refuses only the signature.
    assert.strictEqual(r.pump.code, -6, `refused as NP_HUB_ERR_BAD_SIGNATURE, after the hub's parser accepted the descriptor, at ${size}`);
    const f = Buffer.from(r.frame, 'hex');
    assert.strictEqual(f.subarray(2).toString('hex'), nodeCrypto.createHash('sha256').update(Buffer.from(c.blob, 'hex')).digest('hex'),
      `its hash is the SHA-256 of the blob the app's chunks made, at ${size}`);
  }
});

// @verifies REQ-FWHUB-80#a
test('end to end: a protocol the TEST key signed, written to 0x0008 at the chunker\'s write boundaries for each MTU, is accepted by the hub (OI-SIMFW-49, OI-SIMFW-64, OI-SIMFW-63)', { skip: !BIN }, async () => {
  const c = chunkCase('golden_pbm660');
  // ATT_MTU 23 (the default: 20-byte writes), 188 (185), 247 (244) and 515 (the 512 ceiling): the writes the app makes at each (UploadThroughCentralTest).
  for (const size of UPLOAD_STREAM.write_sizes) {
    const chunks = size === 512 ? c.chunks : c.chunks_by_write_size[String(size)];
    const sizes = chunks.map((h) => h.length / 2);
    const r = await gattPhases([
      () => [...UPLOAD_MCU, { cmd: 'gatt_init' }, { cmd: 'gatt_read', id: UPLOAD_CHALLENGE_ID }],
      (log, seen) => [{ cmd: 'proto_sign', hex: withChallenge(GOLDEN.pbm660, lastChallenge(seen)) }],
      (log) => {
      const signed = Buffer.from(log.find((e) => e.ev === 'proto_signed').hex, 'hex');
      assert.strictEqual(signed.length, c.blob.length / 2, 'signing fills the signature slot and changes no length, so the write boundaries are the chunker\'s');
      const stream = framed(signed);
      let off = 0;
      const writes = sizes.map((n) => { const hex = stream.subarray(off, off + n).toString('hex'); off += n; return { cmd: 'gatt_write', id: 8, hex }; });
      return [...writes, { cmd: 'proto_pump' }];
    }]);
    assert.ok(r.writes.length === chunks.length && r.writes.every((w) => w.att === 0), `every write is accepted at a write size of ${size}`);
    assert.strictEqual(r.pump.code, 0, `NP_HUB_OK at ${size}: the upload through GATT is accepted as the one through the transport directly was`);
    assert.deepStrictEqual([Buffer.from(r.frame, 'hex')[0], Buffer.from(r.frame, 'hex')[1]], [1, 0], `ACCEPTED, no reason, at ${size}`);
  }
});

// @verifies REQ-FWHUB-80#b,c
test('end to end: a second blob while the first waits is BUSY, a malformed length is refused, and a dropped link discards a half-written blob (OI-SIMFW-49)', { skip: !BIN }, async () => {
  const c = chunkCase('golden_pbm660');
  const half = c.chunks[0].slice(0, 100);                  // 50 of the stream's bytes: the length and part of the blob
  const r = await gattTwoPhase([{ cmd: 'gatt_init' }], () => [
    { cmd: 'gatt_write', id: 8, hex: 'ffffffff' },         // a length above the blob maximum: refused
    { cmd: 'gatt_write', id: 8, hex: c.chunks[0] },        // a whole blob: accepted, and now waiting to be taken
    { cmd: 'gatt_write', id: 8, hex: c.chunks[0] },        // the next one while it waits: BUSY
    { cmd: 'proto_pump' },                                 // the hub takes the first
    { cmd: 'gatt_write', id: 8, hex: half },               // half of a blob arrives
    { cmd: 'gatt_disconnect' },                            // and the link drops, taking its encryption with it
    { cmd: 'gatt_link', encrypted: true },                 // the next link is bonded again
    { cmd: 'gatt_write', id: 8, hex: c.chunks[0] },        // the next link's blob is read from its start
    { cmd: 'proto_pump' },
  ]);
  assert.deepStrictEqual(r.writes.map((w) => w.att), [0x80, 0, 0x83, 0, 0], 'refused, accepted, BUSY (0x83), the half accepted, the whole one accepted');
  const pumps = r.log.filter((e) => e.ev === 'result' && e.cmd === 'proto_pump' && e.blob === true);
  assert.strictEqual(pumps.length, 2, 'two blobs were taken, one after each pump');
  assert.ok(pumps.every((p) => p.len === c.blob.length / 2), 'each whole, and the second with nothing of the half before it');
});

// ── every upload and download is encrypted: the link's security through the twin (CLAUDE.md §23, REQ-FWHUB-81) ─────────────

// @verifies REQ-FWHUB-81#a,b,c
test('end to end: with the link not encrypted the hub refuses to carry data (ATT 0x0F) and still takes a stop; encrypted, it carries it (REQ-FWHUB-81)', { skip: !BIN }, async () => {
  const c = chunkCase('golden_pbm660');
  const r = await gattTwoPhase([{ cmd: 'gatt_init' }], () => [
    { cmd: 'gatt_link', encrypted: false },
    { cmd: 'gatt_write', id: 8, hex: c.chunks[0] },        // the protocol upload
    { cmd: 'gatt_read', id: 24 },                          // UPLOAD_CHECK: the hash of what was loaded
    { cmd: 'gatt_read', id: 16 },                          // WARRANTY_TOKEN
    { cmd: 'gatt_read', id: 23 },                          // DEVICE_SERIAL
    { cmd: 'gatt_write', id: 15, hex: '01' },              // SESSION_STOP: not encrypted, on purpose
    { cmd: 'gatt_link', encrypted: true },
    { cmd: 'gatt_write', id: 8, hex: c.chunks[0] },
    { cmd: 'gatt_read', id: 24 },
    { cmd: 'gatt_disconnect' },                            // the link goes down and takes its encryption with it
    { cmd: 'gatt_read', id: 24 },
  ]);
  const w = r.events.filter((e) => e.ev === 'gatt_write');
  const rd = r.events.filter((e) => e.ev === 'gatt_read');
  assert.strictEqual(w[0].att, 0x0f, 'an upload on an unencrypted link is refused: insufficient encryption');
  assert.deepStrictEqual(rd.slice(0, 3).map((e) => e.att), [0x0f, 0x0f, 0x0f], 'and so is every read of data: the upload check, the warranty token, the serial');
  assert.notStrictEqual(w[1].att, 0x0f, 'a stop is not refused for want of encryption');
  assert.strictEqual(w[2].att, 0, 'the same upload on an encrypted link is accepted');
  assert.strictEqual(rd[3].att, 0, 'and the upload check is read');
  assert.strictEqual(rd[4].att, 0x0f, 'after a disconnect the link is unencrypted again until the stack says otherwise');
});

// @verifies REQ-FWHUB-81#f
test('end to end: unencrypted, a stop or panic with no session answers OK, as it would with one, and a pause needs the key; encrypted, the stop is refused (OI-PRIV-72)', { skip: !BIN }, async () => {
  const r = await gattTwoPhase([{ cmd: 'gatt_init' }], () => [
    { cmd: 'gatt_link', encrypted: false },
    { cmd: 'gatt_write', id: 15, hex: '01' },              // SESSION_STOP, no session running
    { cmd: 'gatt_write', id: 26, hex: '01' },              // pause: needs an encrypted link, like its resume
    { cmd: 'gatt_write', id: 26, hex: '03' },              // panic
    { cmd: 'gatt_write', id: 15, hex: '00' },              // malformed: refused, the same in every state
    { cmd: 'gatt_link', encrypted: true },
    { cmd: 'gatt_write', id: 15, hex: '01' },              // the paired app gets the exact answer
  ]);
  const w = r.events.filter((e) => e.ev === 'gatt_write');
  assert.deepStrictEqual(w.slice(0, 3).map((e) => e.att), [0, 0x0f, 0], 'unencrypted: stop and panic answer OK with no session to act on; a pause is refused for want of encryption');
  assert.strictEqual(w[3].att, 0x80, 'a malformed stop is refused');
  assert.strictEqual(w[4].att, 0x80, 'encrypted: a stop with no session is refused, so the paired app is not told it worked');
});

// @verifies REQ-FWHUB-81#e
test('end to end: a pause or a resume on a link that is not encrypted is refused (ATT 0x0F) while a panic is not; encrypted, neither is refused for encryption (OI-PRIV-24 (NP-PRIV-ANALYSIS-004))', { skip: !BIN }, async () => {
  const r = await gattTwoPhase([{ cmd: 'gatt_init' }], () => [
    { cmd: 'gatt_link', encrypted: false },
    { cmd: 'gatt_write', id: 26, hex: '02' },              // SESSION_PAUSE resume: restarts stimulation, so it needs the key
    { cmd: 'gatt_write', id: 26, hex: '01' },              // pause: the pair of resume, so it needs the key too
    { cmd: 'gatt_write', id: 26, hex: '03' },              // panic: open, on purpose
    { cmd: 'gatt_link', encrypted: true },
    { cmd: 'gatt_write', id: 26, hex: '02' },
    { cmd: 'gatt_write', id: 26, hex: '01' },
  ]);
  const w = r.events.filter((e) => e.ev === 'gatt_write');
  assert.strictEqual(w[0].att, 0x0f, 'a resume on an unencrypted link is refused: insufficient encryption');
  assert.strictEqual(w[1].att, 0x0f, 'so is a pause, its pair');
  assert.notStrictEqual(w[2].att, 0x0f, 'nor is a panic');
  assert.notStrictEqual(w[3].att, 0x0f, 'on an encrypted link a resume is not refused for encryption');
  assert.notStrictEqual(w[4].att, 0x0f, 'nor a pause');
});

// ── the hub's own tasks running a session (NP-SIM-FW-001 §31, REQ-SIMFW-23) ─────────────────────────────────────────────────────────

// @verifies REQ-SIMFW-12
test('the hub commands take validated integers and a whitelisted boot mode, and no client string reaches a command line', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'hub_boot' }), ['hub_boot admit']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'hub_boot', mode: 'refuse' }), ['hub_boot refuse']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'hub_run', ms: 250 }), ['hub_run 250']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'hub_run', ms: 60000 }), ['hub_run 60000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'hub_status' }), ['hub_status']);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'hub_boot', mode: 'admit\nquit' },
    { type: 'FW_COMMAND', cmd: 'hub_boot', mode: 'maybe' },
    { type: 'FW_COMMAND', cmd: 'hub_run', ms: '250\nquit' },
    { type: 'FW_COMMAND', cmd: 'hub_run', ms: 60001 },
    { type: 'FW_COMMAND', cmd: 'hub_run', ms: -1 },
    { type: 'FW_COMMAND', cmd: 'hub_run', ms: 1.5 },
    { type: 'FW_COMMAND', cmd: 'hub_run' },
    { type: 'FW_COMMAND', cmd: 'hub_start' },                 // no command starts, paces or names a driver for a session
    { type: 'FW_COMMAND', cmd: 'hub_stop' },
    { type: 'FW_COMMAND', cmd: 'hub_session' },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
});

// @verifies REQ-SIMFW-12
test('the key scheme takes a whitelisted operation and a synthetic credential number, and no client bytes reach a command line', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'provision', credential: 3 }), ['uhdr_key provision 3']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'change', credential: 15 }), ['uhdr_key change 15']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'background', credential: 9 }), ['uhdr_key background']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'status' }), ['uhdr_key status']);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'uhdr_key' },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'unlock' },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'unlock', credential: 16 },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'unlock', credential: -1 },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'unlock', credential: '3\nquit' },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'unlock', credential: 'hunter2' },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'export', credential: 1 },
    { type: 'FW_COMMAND', cmd: 'uhdr_key', op: 'status\nquit' },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m));
});

// @verifies REQ-SIMFW-23#g
test('the hub\'s state reaches the page as HUB_STATE, and a late-joining page is given the last one', () => {
  for (const ev of ['hub_state', 'hub_status', 'hub_task', 'hub_led']) assert.strictEqual(eventToMessage({ ev }).type, 'HUB_STATE', ev);
  const proc = new EventEmitter();
  proc.stdout = new EventEmitter();
  proc.stdout.setEncoding = () => {};
  proc.stdin = { write() {} };
  proc.kill = () => {};
  const bridge = new FwBridge({ bin: 'x', spawnFn: () => proc }).start();
  assert.strictEqual(bridge.list().hub, null, 'null before the hub has run');
  proc.stdout.emit('data', '{"ev":"hub_state","t":5,"runner":"running","elapsed_ms":250}\n');
  assert.strictEqual(bridge.list().hub.runner, 'running');
});

/** One firmware process, the hub booted, a signed protocol written to 0x0008 in the chunker's 20-byte writes, then `steps` (each a message or a number of virtual ms to run). */
async function hubSession(unsignedHex, steps, { modules = [], boot = { cmd: 'hub_boot' } } = {}) {
  const bridge = new FwBridge({ bin: BIN }).start();
  try {
  const seen = [];
  bridge.on('message', (m) => seen.push(m));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  const send = (m) => bridge.handle({ type: 'FW_COMMAND', ...m });
  await wait(300);
  // The MCU's root is the TEST protocol key (seed 0xC0), so it accepts the signature the hub's runner hands it (REQ-FWHUB-18; OI-FWHUB-48 part 3).
  send({ cmd: 'safety_attach', seed: 0xC0, tier: 1, uid: 9, hw_version: 1 });
  for (let ch = 0; ch < 4; ch++) send({ cmd: 'safety_imp', channel: ch, ohm: 5000 });
  for (const m of modules) bridge.handle(m);
  send(boot);
  await wait(500);
  // The app reads the one-time upload challenge on the link and stamps it before the signing service signs (REQ-FWHUB-97 (f)).
  send({ cmd: 'gatt_read', id: UPLOAD_CHALLENGE_ID });
  await wait(200);
  send({ cmd: 'proto_sign', hex: withChallenge(unsignedHex, lastChallenge(seen)) });
  await wait(300);
  const signed = seen.find((m) => m.type === 'FW_LOG' && m.event.ev === 'proto_signed').event;
  const bytes = framed(Buffer.from(signed.hex, 'hex'));
  for (let i = 0; i < bytes.length; i += 20) send({ cmd: 'gatt_write', id: 8, hex: bytes.subarray(i, i + 20).toString('hex') });
  for (const s of steps) {
    if (typeof s === 'number') send({ cmd: 'hub_run', ms: s }); else send(s);
    await wait(typeof s === 'number' ? Math.max(300, s / 8) : 150);
  }
  await wait(300);
  return {
    seen,
    hub: seen.filter((m) => m.type === 'HUB_STATE' && m.event.ev === 'hub_state').map((m) => m.event),
    gatt: seen.filter((m) => m.type === 'GATT_EVENT').map((m) => m.event),
    log: seen.filter((m) => m.type === 'FW_LOG').map((m) => m.event),
    safety: seen.filter((m) => m.type === 'SAFETY_STATE').map((m) => m.event),
  };
  } finally {
    bridge.stop();   // a failed step must not leave the firmware process holding the test open
  }
}

const VISUAL_MODULE = { type: 'MODULE_SET', kind: 'visual', patch: { add: { seated: true, eye_open: true, mpe_ok: true } } };

// @verifies REQ-SIMFW-23#b,d
test('end to end: a signed golden protocol written to the hub over GATT starts a session in the hub\'s own tasks, which pause, stop and release', { skip: !BIN }, async () => {
  const r = await hubSession(GOLDEN.visual, [1500, { cmd: 'gatt_write', id: 26, hex: '01' }, 1000, { cmd: 'gatt_write', id: 26, hex: '02' }, 1000,
    { cmd: 'gatt_write', id: 15, hex: '01' }, 7000], { modules: [VISUAL_MODULE] });
  const frame = r.gatt.filter((e) => e.ev === 'gatt_notify' && e.id === 24).pop();
  assert.ok(frame && frame.hex.slice(0, 2) === '01', 'the hub accepted the protocol: UPLOAD_CHECK says ACCEPTED');
  const states = r.hub.map((h) => h.runner);
  const order = states.filter((s, i) => i === 0 || s !== states[i - 1]);
  assert.deepStrictEqual(order, ['idle', 'running', 'paused', 'running', 'stopping', 'fault'].filter((s) => order.includes(s)),
    `the runner's states are the device's, in order: ${order.join(', ')}`);
  assert.ok(order.includes('running') && order.includes('paused') && order.includes('stopping'), 'it ran, paused and stopped');
  const running = r.hub.filter((h) => h.runner === 'running');
  assert.ok(running.some((h) => h.elapsed_ms > 1000 && h.led === 'session' && (h.active_mask & 512) !== 0), 'the progress frame names the visual command, and the LED says session');
  const paused = r.hub.filter((h) => h.runner === 'paused');
  assert.ok(paused.length >= 2 && paused.every((h) => h.elapsed_ms === paused[0].elapsed_ms), 'session time stood still while paused');
  assert.ok(r.log.some((e) => e.ev === 'hal' && e.id === 'visual:0' && e.op === 'vis_led_set'), 'the hub\'s own visual driver commanded the goggles');
  assert.ok(r.gatt.filter((e) => e.ev === 'gatt_notify' && e.id === 25).length >= 2, 'the runner notified SESSION_PROGRESS on GATT, as to the app');
  assert.strictEqual(r.hub[r.hub.length - 1].runner, 'fault', 'a stop ends in the state the device\'s runner gives any abort');
  assert.ok(r.hub[r.hub.length - 1].led === 'idle' && !r.hub.some((h) => h.led === 'fault'),
    'but a stop is not a fault: the LED goes back to idle and never shows red (REQ-FWHUB-85, OI-PRIV-37)');
  assert.ok(r.safety.length > 0 && r.safety[r.safety.length - 1].safety_mcu === 'in_loop', 'the safety MCU is in the loop for the run');
});

// @verifies REQ-SIMFW-23#d
test('end to end: a protocol that reaches its length completes', { skip: !BIN }, async () => {
  const b = Buffer.from(GOLDEN.visual, 'hex');
  b.writeUInt32LE(3000, 60);                                  // the session length: the one header field this test changes before signing
  const r = await hubSession(b.toString('hex'), [1500, 8000], { modules: [VISUAL_MODULE] });
  assert.strictEqual(r.hub[r.hub.length - 1].runner, 'complete', 'the runner reports complete');
  assert.strictEqual(r.hub[r.hub.length - 1].led, 'idle');
  assert.ok(r.hub[r.hub.length - 1].elapsed_ms >= 2990 && r.hub[r.hub.length - 1].elapsed_ms <= 3010, 'with the length it ran');
});

// @verifies REQ-SIMFW-23#e
test('end to end: a boot that refused data refuses a protocol the key signed, and no session starts', { skip: !BIN }, async () => {
  const r = await hubSession(GOLDEN.visual, [1500], { modules: [VISUAL_MODULE], boot: { cmd: 'hub_boot', mode: 'refuse' } });
  const frame = r.gatt.filter((e) => e.ev === 'gatt_notify' && e.id === 24).pop();
  assert.ok(frame && frame.hex.slice(0, 2) === '02' && parseInt(frame.hex.slice(2, 4), 16) === 25, 'REFUSED, reason 25 (BOOT_REFUSED)');
  assert.ok(r.hub.length > 0 && r.hub.every((h) => h.runner === 'idle'), 'the runner never left idle');
});

// @verifies REQ-SIMFW-25#a,b
test('end to end: after a session the hub\'s status reports each partition as a file nobody can name, and the logs hold the session', { skip: !BIN }, async () => {
  const b = Buffer.from(GOLDEN.visual, 'hex');
  b.writeUInt32LE(3000, 60);
  const r = await hubSession(b.toString('hex'), [1500, 8000, { cmd: 'hub_status' }], { modules: [VISUAL_MODULE] });
  const parts = new Map(r.seen.filter((m) => m.type === 'HUB_STATE' && m.event.ev === 'hub_storage').map((m) => [m.event.part, m.event]));
  assert.deepStrictEqual([...parts.keys()].sort(), ['config', 'shdr', 'uhdr'], 'all three partitions are reported');
  for (const [name, p] of parts) {
    assert.ok(p.up && p.unlinked && p.mode === 0o600, `${name}: a mounted partition in a file with no name, readable by its owner only`);
    assert.ok(p.allocated_bytes < 64 * 1024 * 1024 && p.apparent_bytes >= 16 * 1024 * 1024, `${name}: sparse`);
  }
  assert.strictEqual(parts.get('uhdr').files, 1, 'the session left one UHDR file');
  assert.ok(parts.get('shdr').shdr_bytes > 0, 'and bytes in the SHDR log');
});

// @verifies REQ-SIMFW-12 REQ-SIMFW-22#d
test('a clock scenario is a whitelisted name and a rate the client gives; none has a figure of its own', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 9, den: 10 }), ['clock_scenario lsi_spread 9 10']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'hub_drift', num: 1000050, den: 1000000 }), ['clock_scenario hub_drift 1000050 1000000']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'clock_exact' }), ['clock_exact']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'clock_status' }), ['clock_status']);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread' },                       // no figure: none is built in
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 9 },
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 0, den: 10 },      // a stopped clock is not a rate
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 9, den: 0 },
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 9.5, den: 10 },
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 4294967296, den: 1 },
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread\nquit', num: 9, den: 10 },
    { type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'tim2_drift', num: 9, den: 10 },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m).slice(0, 80));
});

// @verifies REQ-SIMFW-12 REQ-SIMFW-21#j,m
test('a save is asked for by command; the id goes as checked hex, a delete by index, and no command names a directory', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save_id', id: 'bench-7' }), ['save_id 62656e63682d37']);
  for (const cmd of ['save', 'save_as', 'save_incremental', 'save_status', 'saved_list']) {
    assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd }), [cmd]);
  }
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'saved_delete', index: 3 }), ['saved_delete 3']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save_id', id: 'x'.repeat(224) }), [`save_id ${'78'.repeat(224)}`]);
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'save_id', id: '' },
    { type: 'FW_COMMAND', cmd: 'save_id', id: 'x'.repeat(225) },                  // no room for it, the time and a counter in a file name
    { type: 'FW_COMMAND', cmd: 'save_id', id: '../up' },
    { type: 'FW_COMMAND', cmd: 'save_id', id: 'a/b' },
    { type: 'FW_COMMAND', cmd: 'save_id', id: 'bench\nquit' },
    { type: 'FW_COMMAND', cmd: 'save_id', id: 'café' },
    { type: 'FW_COMMAND', cmd: 'save_id', id: 7 },
    { type: 'FW_COMMAND', cmd: 'save_id' },
    { type: 'FW_COMMAND', cmd: 'saved_delete', index: -1 },
    { type: 'FW_COMMAND', cmd: 'saved_delete', index: 'notes.npsim' },          // a copy is named by its place in the listing, never by a name
    { type: 'FW_COMMAND', cmd: 'saved_delete' },
    { type: 'FW_COMMAND', cmd: 'save_dir', dir: '/tmp' },                         // there is no such command
    { type: 'FW_COMMAND', cmd: 'save_retention', retention: '1d' },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m).slice(0, 80));
});

// @verifies REQ-SIMFW-12 REQ-SIMFW-21#j,q
test('a save, a save as or a save incremental may give its file a name, which goes as checked hex; nothing else of the name is passed', () => {
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save', name: 'ABC' }), ['save 414243']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save_as', name: 'XYZ-007' }), ['save_as 58595a2d303037']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save_incremental', name: 'Run.npsim' }), ['save_incremental 52756e2e6e7073696d']);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save_as', name: 'x'.repeat(249) }), [`save_as ${'78'.repeat(249)}`]);
  assert.deepStrictEqual(messageToLines({ type: 'FW_COMMAND', cmd: 'save_as', name: `${'x'.repeat(249)}.npsim` }),
    [`save_as ${'78'.repeat(249)}2e6e7073696d`], 'the extension a person types is not counted against the name');
  const hostile = [
    { type: 'FW_COMMAND', cmd: 'save', name: '' },
    { type: 'FW_COMMAND', cmd: 'save_as', name: 'x'.repeat(250) },                // no room for it and the extension in a file name
    { type: 'FW_COMMAND', cmd: 'save_as', name: '.hidden' },
    { type: 'FW_COMMAND', cmd: 'save_as', name: '-dash' },
    { type: 'FW_COMMAND', cmd: 'save_as', name: '.npsim' },
    { type: 'FW_COMMAND', cmd: 'save_incremental', name: '../up' },
    { type: 'FW_COMMAND', cmd: 'save_incremental', name: 'a/b' },
    { type: 'FW_COMMAND', cmd: 'save_incremental', name: 'with space' },
    { type: 'FW_COMMAND', cmd: 'save_incremental', name: 'run\nquit' },
    { type: 'FW_COMMAND', cmd: 'save_incremental', name: 'café' },
    { type: 'FW_COMMAND', cmd: 'save', name: 7 },
    { type: 'FW_COMMAND', cmd: 'save', name: null },
  ];
  for (const m of hostile) assert.throws(() => messageToLines(m), BridgeError, JSON.stringify(m).slice(0, 80));
});

// @verifies REQ-SIMFW-21#p,q
test('end to end: a save names its file, a save as and a save incremental count on from it, and the list marks the increment', { skip: !BIN }, async () => {
  const fs = require('node:fs');
  const os = require('node:os');
  const path = require('node:path');
  const { spawn } = require('node:child_process');
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'np-sim-save-'));
  const spawnFn = (bin, args, opts) => spawn(bin, args, { ...opts, env: { ...process.env, NP_SIM_SAVE_DIR: dir } });
  const bridge = new FwBridge({ bin: BIN, spawnFn }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m.event));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'FW_COMMAND', cmd: 'save_id', id: 'bench-7' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'save', name: 'ABC' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'save_as' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'save_incremental' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'saved_list' });
  await wait(400);
  bridge.stop();
  await wait(100);
  const wrote = seen.filter((e) => e.ev === 'save_state' && e.code === 0 && e.wrote).map((e) => [e.cmd, e.wrote]);
  assert.deepStrictEqual(wrote, [['save', 'ABC.npsim'], ['save_as', 'ABC-001.npsim'], ['save_incremental', 'ABC-002.npsim']]);
  assert.deepStrictEqual(fs.readdirSync(dir).sort(), ['ABC-001.npsim', 'ABC-002.npsim', 'ABC.npsim']);
  const last = seen.filter((e) => e.ev === 'save_state').pop();
  assert.deepStrictEqual([last.open_name, last.next_name], ['ABC-001.npsim', 'ABC-003.npsim'], 'the save as file stays open; the next default counts on');
  const listed = seen.filter((e) => e.ev === 'saved_copy').map((e) => [e.name, e.incremental]);
  assert.deepStrictEqual(listed, [['ABC-001.npsim', false], ['ABC-002.npsim', true], ['ABC.npsim', false]], 'the list marks the increment');
  fs.rmSync(dir, { recursive: true, force: true });
});

// @verifies REQ-SIMFW-21#j REQ-SIMFW-22#b
test('end to end: a save by command writes a copy named by the id to the directory set at launch, and a scenario moves one clock', { skip: !BIN }, async () => {
  const fs = require('node:fs');
  const os = require('node:os');
  const path = require('node:path');
  const { spawn } = require('node:child_process');
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'np-sim-save-'));
  const spawnFn = (bin, args, opts) => spawn(bin, args, { ...opts, env: { ...process.env, NP_SIM_SAVE_DIR: dir } });
  const bridge = new FwBridge({ bin: BIN, spawnFn }).start();
  const seen = [];
  bridge.on('message', (m) => seen.push(m.event));
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  bridge.handle({ type: 'FW_COMMAND', cmd: 'save_id', id: 'bench-7' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'save' });
  bridge.handle({ type: 'FW_COMMAND', cmd: 'clock_scenario', name: 'lsi_spread', num: 9, den: 10 });
  await wait(400);
  bridge.stop();
  await wait(100);
  const saved = seen.filter((e) => e.ev === 'save_state' && e.cmd === 'save');
  assert.strictEqual(saved.length, 1);
  assert.strictEqual(saved[0].code, 0, 'the save was made');
  const files = fs.readdirSync(dir);
  assert.strictEqual(files.length, 1, 'one file in the directory set at launch');
  assert.match(files[0], /^bench-7-\d{8}T\d{6}\.\d{3}Z\.npsim$/, 'named by the id and the time');
  const clock = seen.find((e) => e.ev === 'clock_state' && e.cmd === 'clock_scenario');
  const lsi = clock.domains.find((d) => d.name === 'lsi');
  assert.deepStrictEqual([lsi.scenario, lsi.num, lsi.den, lsi.exact], ['lsi_spread', 9, 10, false], 'the LSI runs at the rate given');
  assert.ok(clock.domains.filter((d) => d.name !== 'lsi').every((d) => d.exact), 'and every other clock is exact');
  fs.rmSync(dir, { recursive: true, force: true });
});
