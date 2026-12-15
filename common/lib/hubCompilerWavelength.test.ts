// Hub compiler — one wavelength per PBM block, block start offsets, and
// parallel blocks sharing a tile (NP-NPPS-REF-001 §4.1a, §5).
//
// What is pinned here, and why each matters:
//   - A single wavelength drives ONE channel; the other is commanded to 0,
//     which the tile holds as gate-off (NP-FW-HEXTILE-001 §5.3).
//   - A wavelength no rule accepts is REFUSED. The compiler used to send any
//     value other than '660_808nm' to the smart encoder with all three
//     channels on; "808nm" would have lit 660, 808 and 1064 together.
//   - `start` shifts a block, so blocks can run in series.
//   - Two blocks on one tile at the same time are merged only when the tile can
//     deliver both exactly; anything else is refused, never reshaped.

import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import { parseNPPS, parseNPPSFile, buildNamespace } from './nppsParser';
import { compileProtocol } from './hubCompiler';
import { DEFAULT_WAVELENGTH_RULES, resolveWavelengthRules } from './wavelengthRules';
import type { NPProtocolDefinition, NPZoneDefinition } from '../types/protocol';

const DIR = path.resolve(__dirname, '../../protocols/predefined');
const zones: ReadonlyMap<string, NPZoneDefinition> = new Map(
  parseNPPSFile(fs.readFileSync(path.join(DIR, '00-zones.npps'), 'utf8')).zones.map(z => [z.name, z]),
);

const HEADER_LEN = 123;   // 68 bytes through the hardware version, the 39-byte wavelength-rules stamp, then the 16-byte upload challenge
const CMD_HDR_LEN = 14;
const NP_MOD_PBM_BASE = 0x01;
const NP_MOD_PBM_SMART = 0x02;

interface Cmd { modType: number; startMs: number; durationMs: number; params: number[]; sockets: number[] }

function commands(proto: NPProtocolDefinition, opts: Parameters<typeof compileProtocol>[1] = {}): Cmd[] {
  const { blob } = compileProtocol(proto, { zones, ...opts });
  const dv = new DataView(blob.buffer, blob.byteOffset, blob.byteLength);
  const out: Cmd[] = [];
  let off = HEADER_LEN;
  for (let i = 0; i < dv.getUint8(7); i++) {
    const modType = dv.getUint8(off);
    const startMs = dv.getUint32(off + 2, true);
    const durationMs = dv.getUint32(off + 6, true);
    const paramsLen = dv.getUint16(off + 10, true);
    const targetLen = dv.getUint8(off + 13);
    off += CMD_HDR_LEN;
    const mask = blob.slice(off, off + targetLen);
    off += targetLen;
    const params = [...blob.slice(off, off + paramsLen)];
    off += paramsLen;
    const sockets: number[] = [];
    for (let bit = 0; bit < mask.length * 8; bit++) if ((mask[bit >> 3] >> (bit & 7)) & 1) sockets.push(bit + 1);
    out.push({ modType, startMs, durationMs, params, sockets });
  }
  return out;
}

function protocol(body: string, duration = '10m'): NPProtocolDefinition {
  const [entry] = parseNPPS(`protocol "T" {\n    duration: ${duration}\n${body}\n}`);
  if (entry.kind !== 'single') throw new Error('expected a protocol');
  return entry.protocol;
}

const pbm = (fields: string, irradiance = '201.5mW_cm2') => `    pbm_transcranial {
        irradiance: ${irradiance}
        frequency: 40Hz
        duty_cycle: 25%
        zones: ["Frontal Left"]
${fields}
    }`;

// The 40 Hz / 25 % codes and the register 201.5 mW/cm² becomes on a 660/808
// channel, read back from a compile so these tests do not restate the encoder's
// arithmetic. 14 mW/cm² is half of CH_C's 28 at full drive.
const base = commands(protocol(pbm('        wavelength: "808nm"')))[0];
// params: freq_mhz (4 bytes, little-endian), duty, cur_a, cur_b[, cur_c, ch_mask] (OI-PBMTILE-01)
const FQ = base.params.slice(0, 4);
const [DUTY, CUR] = [base.params[4], base.params[6]];
const CUR_C = commands(protocol(pbm('        wavelength: "1064nm"', '14mW_cm2')))[0].params[7];

describe('one wavelength per block', () => {
  // @verifies REQ-NPPS-03
  it('808 nm family drives only the 808 channel', () => {
    for (const w of ['808nm', '810nm', '820nm', '830nm']) {
      const [c] = commands(protocol(pbm(`        wavelength: "${w}"`)));
      expect(c.modType, w).toBe(NP_MOD_PBM_BASE);
      expect(c.params, w).toEqual([...FQ, DUTY, 0, CUR]);
    }
  });

  // @verifies REQ-NPPS-03
  it('660 nm drives only the 660 channel', () => {
    const [c] = commands(protocol(pbm('        wavelength: "660nm"')));
    expect(c.params).toEqual([...FQ, DUTY, CUR, 0]);
  });

  // @verifies REQ-NPPS-03
  it('1070 nm drives only CH_C on a smart command', () => {
    const [c] = commands(protocol(pbm('        wavelength: "1070nm"', '14mW_cm2')));
    expect(c.modType).toBe(NP_MOD_PBM_SMART);
    expect(c.params).toEqual([...FQ, DUTY, 0, 0, CUR_C, 0x04]);
  });

  // @verifies REQ-NPPS-03
  it('1064nm is a plain wavelength and drives CH_C alone', () => {
    const [c] = commands(protocol(pbm('        wavelength: "1064nm"', '14mW_cm2')));
    expect(c.params).toEqual([...FQ, DUTY, 0, 0, CUR_C, 0x04]);
  });

  // @verifies REQ-NPPS-03
  it('the retired combined names are refused, and say which blocks replace them', () => {
    for (const w of ['660_808nm', '660_808_1064nm']) {
      expect(() => commands(protocol(pbm(`        wavelength: "${w}"`))), w).toThrow(/retired|Line/);
    }
  });

  // @verifies REQ-NPPS-04
  it('drives each channel from its own full-scale table: the same irradiance is a different register', () => {
    // 28 mW/cm² is CH_C at full drive (255); on a 660/808 channel it is ~7 % of 403.
    const c1064 = commands(protocol(pbm('        wavelength: "1064nm"', '28mW_cm2')))[0];
    const c808 = commands(protocol(pbm('        wavelength: "808nm"', '28mW_cm2')))[0];
    expect(c1064.params[7]).toBe(255);
    expect(c808.params[6]).toBe(Math.round(28 / 403 * 255));
  });

  // @verifies REQ-NPPS-04
  it('REFUSES an irradiance the channel cannot reach, rather than clamping it', () => {
    expect(() => commands(protocol(pbm('        wavelength: "1064nm"', '250mW_cm2'))))
      .toThrow(/exceeds what led_1064 delivers at full drive \(28 mW\/cm²\).*refused, not reduced/);
    expect(() => commands(protocol(pbm('        wavelength: "808nm"', '404mW_cm2')))).toThrow(/exceeds what led_808/);
  });

  // @verifies REQ-NPPS-03#b
  it('refuses a wavelength no rule accepts — never the nearest channel, never all channels', () => {
    for (const w of ['850nm', '640nm', '633nm', '1080nm']) {
      expect(() => commands(protocol(pbm(`        wavelength: "${w}"`))), w)
        .toThrow(/No emitter channel delivers/);
    }
  });

  // @verifies REQ-NPPS-03
  it('refuses a value that is not a wavelength', () => {
    expect(() => commands(protocol(pbm('        wavelength: "red"')))).toThrow(/is not a wavelength/);
  });

  // @verifies REQ-NPPS-03
  it('compiles against the rules it is given', () => {
    const lab = resolveWavelengthRules(DEFAULT_WAVELENGTH_RULES, {
      name: 'Lab', level: 'user',
      channels: [{ element: 'led_808', nominalNm: 808, minNm: 798, maxNm: 860 }],
    });
    const [c] = commands(protocol(pbm('        wavelength: "850nm"')), { wavelengthRules: lab });
    expect(c.params).toEqual([...FQ, DUTY, 0, CUR]);
  });
});

describe('start offsets', () => {
  // @verifies REQ-FWHUB-08
  it('blocks run in series: F3 side 0–4 min, then F4 side 4–8 min', () => {
    const block = (zone: string, start: string) => `    pbm_transcranial {
        wavelength: "810nm"
        irradiance: 201.5mW_cm2
        frequency: 40Hz
        duty_cycle: 25%
        zones: ["${zone}"]
        ${start}
        interval_on: 4m
        interval_off: 0s
        repeat: 1
    }`;
    const cmds = commands(protocol(`${block('Frontal Left', '')}\n${block('Frontal Right', 'start: 4m')}`, '8m'));
    const on = cmds.filter(c => c.params.length > 0);
    const stops = cmds.filter(c => c.params.length === 0);
    expect(on.map(c => [c.startMs, c.durationMs])).toEqual([[0, 240000], [240000, 240000]]);
    expect(stops.map(c => c.startMs)).toEqual([240000]);   // the second block's stop is at session end, not emitted
    const left = new Set(zones.get('Frontal Left')!.sockets);
    const right = new Set(zones.get('Frontal Right')!.sockets);
    expect(on[0].sockets.every(s => left.has(s))).toBe(true);
    expect(on[1].sockets.every(s => right.has(s))).toBe(true);
  });

  // @verifies REQ-FWHUB-08
  it('a continuous block with a start begins at its offset', () => {
    const [c] = commands(protocol(pbm('        wavelength: "810nm"\n        start: 90s')));
    expect([c.startMs, c.durationMs]).toEqual([90000, 0]);
  });

  // @verifies REQ-NPPS-09
  it('refuses a block that starts at or after the session end', () => {
    expect(() => commands(protocol(pbm('        wavelength: "810nm"\n        start: 10m')))).toThrow(/never run/);
  });
});

describe('parallel blocks on the same tiles', () => {
  const two = (a: string, b: string) => protocol(`${pbm(a)}\n${pbm(b)}`);

  // @verifies REQ-NPPS-03#c
  it('660 nm and 810 nm with identical timing merge into one command driving both channels', () => {
    const cmds = commands(two('        wavelength: "660nm"', '        wavelength: "810nm"'));
    expect(cmds).toHaveLength(1);
    expect(cmds[0].params).toEqual([...FQ, DUTY, CUR, CUR]);
  });

  // @verifies REQ-NPPS-03#c
  it('refuses the same pair at different frequencies', () => {
    const p = protocol(`${pbm('        wavelength: "660nm"')}\n${pbm('        wavelength: "810nm"').replace('frequency: 40Hz', 'frequency: 10Hz')}`);
    expect(() => commands(p)).toThrow(/overlap on socket/);
  });

  // @verifies REQ-NPPS-03#c
  it('refuses two blocks on the same channel', () => {
    expect(() => commands(two('        wavelength: "808nm"', '        wavelength: "820nm"'))).toThrow(/overlap on socket/);
  });

  // @verifies REQ-NPPS-03#c
  it('refuses a partial socket overlap even with matching timing', () => {
    const p = protocol(`${pbm('        wavelength: "660nm"')}\n${pbm('        wavelength: "810nm"').replace('Frontal Left', 'Frontal')}`);
    expect(() => commands(p)).toThrow(/overlap on socket/);
  });

  // @verifies REQ-FWHUB-08
  it('blocks on disjoint tiles never interact', () => {
    const p = protocol(`${pbm('        wavelength: "660nm"')}\n${pbm('        wavelength: "810nm"').replace('Frontal Left', 'Posterior')}`);
    expect(commands(p)).toHaveLength(2);
  });
});

describe('intranasal probe blocks', () => {
  const NP_MOD_INTRANASAL = 0x03;
  const nasal = (wl: string, irr = '50mW_cm2', extra = '') => `    pbm_intranasal {
        wavelength: "${wl}"
        irradiance: ${irr}
        frequency: 40Hz
        duty_cycle: 25%
${extra}    }`;

  // @verifies REQ-NPPS-03
  it('one wavelength drives its probe channel only', () => {
    const [c] = commands(protocol(nasal('660nm')));
    expect(c.modType).toBe(NP_MOD_INTRANASAL);
    expect(c.params[3]).toBeGreaterThan(0);
    expect(c.params[4]).toBe(0);
    const [d] = commands(protocol(nasal('808nm')));
    expect([d.params[3], d.params[4] > 0]).toEqual([0, true]);
  });

  // @verifies REQ-FWHUB-08
  it('660 nm and 808 nm blocks with identical timing merge into one probe command', () => {
    const cmds = commands(protocol(`${nasal('660nm')}\n${nasal('808nm')}`));
    expect(cmds).toHaveLength(1);
    expect(cmds[0].params[3]).toBeGreaterThan(0);
    expect(cmds[0].params[4]).toBeGreaterThan(0);
  });

  // @verifies REQ-NPPS-04
  it('refuses two blocks on one channel and a wavelength the probe does not carry', () => {
    expect(() => commands(protocol(`${nasal('660nm')}\n${nasal('660nm')}`))).toThrow(/overlap/);
    expect(() => commands(protocol(nasal('1064nm')))).toThrow(/cannot be delivered on led_1064/);
  });

  // @verifies REQ-NPPS-04
  it('refuses an irradiance above the probe full scale', () => {
    expect(() => commands(protocol(nasal('660nm', '150mW_cm2')))).toThrow(/exceeds what the intranasal probe delivers/);
  });
});

describe('audio level', () => {
  const audio = (v: string) => protocol(`    audio_entrainment {\n        carrier_hz: 440Hz\n        isochronic_hz: 10Hz\n        shape: "Sine wave"\n        volume: ${v}\n    }`);
  // @verifies REQ-AUDIO-20#a
  it('writes the absolute level, 2 x dB SPL', () => {
    expect(commands(audio('65dB'))[0].params[7]).toBe(130);
    expect(commands(audio('85dB'))[0].params[7]).toBe(170);
  });
  // @verifies REQ-AUDIO-19#a
  it('refuses a level above the 85 dB SPL ceiling', () => {
    expect(() => commands(audio('85.5dB'))).toThrow(/acoustic output ceiling/);
    expect(() => commands(audio('95dB'))).toThrow(/acoustic output ceiling/);
  });
});

describe('the shipped library', () => {
  // Protocols the hardware or the default wavelength rules cannot deliver are
  // REFUSED with the reason, not reshaped to fit (CLAUDE.md §3). Each one is
  // named here so a new refusal is a deliberate act, not a drift.
  const CW_REFUSED = /duty cycle 100% exceeds firmware maximum of 25%/;
  const REFUSED: Record<string, RegExp> = {
    'PBM — Autism (pediatric, 40Hz)': /No emitter channel delivers 850nm/,  // §7 says 850 nm; the 808 window ends at 840
    // Invisible Retinal Light Therapy (IRLT) is refused until RISK-03 Q-13 clears it (REQ-NPPS-35; the principal, 2026-11-30). It used to compile to
    // the combined photic and EMDR mode, which the helmet ran as steady visible red and 808 nm light with the alternation.
    'Retinal Health': /IRLT.* is refused until the RISK-03 Q-13 regulatory opinion clears it/,
    // Continuous wave: 100 % duty, above the 25 % duty limit (interim, OI-HEXTILE-31). Until REQ-NPPS-33 the compiler
    // wrote each of these with duty register 0x32 (25 %) and signed it; the validator already refused them
    // (npps-predefined.test.ts). They are refused here now and NOT re-authored: whether a CW protocol is rewritten,
    // waits for OI-HEXTILE-31, or is withdrawn is the principal's (docs/human-input/oi-npps-clamp-01-refused-library-and-resolution.md).
    // The two 1064 nm protocols were refused before as well, for an irradiance CH_C cannot deliver (250 and 100 vs 28
    // mW/cm²); the duty is checked first, so that is the refusal they report now.
    'Memory Boost': CW_REFUSED,
    "PBM — Alzheimer's 1064nm (deep-cortical channel)": CW_REFUSED,
    'Vascular Baseline': CW_REFUSED,
    'PBM — Depression (Cassano 2018, low-irradiance CW)': CW_REFUSED,
    'PBM — Depression (Schiffer 2009, high-irradiance)': CW_REFUSED,
    'PBM — Anxiety (Maiello 2019, low-irradiance CW)': CW_REFUSED,
    'PBM — Anxiety (Wang 2023, high-irradiance)': CW_REFUSED,
    'PBM — TBI (chronic) + Intranasal (Naeser 2011/2014)': CW_REFUSED,
    'PBM — Stroke (chronic rehab)': CW_REFUSED,
    // TP3 is a 10-10 position, not one of hardware version 1's tES sites (TES_SITES). The three-pair code wrote this pair
    // as F3-F4; it is refused by name now, never placed at another site, and the montage is Clinical's to settle
    // (REQ-NPPS-65, OI-NPPS-TES-02).
    'tDCS — Schizophrenia (hallucinations)': /'TP3' is not a tES site of hardware version 1/,
    // 1,200 pulses at 1 Hz take 1,200 s, and the session is 900 s. The compiler refuses an rTMS block whose pulses do not
    // fit the time it runs (REQ-NPPS-70), as the validator does (npps-predefined.test.ts); whether the session or the count
    // changes is Clinical's (OI-NPPS-TMS-01, proposed in #1443).
    'TMS — Stroke Motor (contralesional M1)': /1200 pulses at 1 Hz take 1200 s, but the block runs for 900 s: at most 900 fit/,
  };

  // Shipped protocols that sit in the zone model's caution band (docs/reference/safety-zones.md, placeholder
  // boundaries UC-073..UC-077). Each needs its acknowledgement to compile, and is named here with the id it carries so a
  // new caution, or a changed dose, is a deliberate act and not a drift.
  const CAUTIONS: Record<string, string[]> = {
    'ADHD Focus': ['1:tdcs:sessionChargeDensity=144.000'],
    // 2 mA × 25 min on hardware version 1's 25 cm² pad (hardware/profiles/hw-v1.json) is 120 mC/cm²: in the caution band since the
    // pad area became the profile's. It read 85.7 against the 35 cm² the protocol used to declare.
    'tDCS — Depression (F3/F4)': ['0:tdcs:sessionChargeDensity=120.000'],
    'tACS — Sleep / Memory Consolidation (SO 0.75Hz)': ['0:bes_tacs:phaseChargeDensity=12.732'],
  };

  // @verifies REQ-NPPS-18
  it('every predefined protocol compiles, except the ones refused for a stated reason', () => {
    const manifest = JSON.parse(fs.readFileSync(path.join(DIR, 'manifest.json'), 'utf8'));
    const files = [...manifest.zones, ...manifest.conditions, ...(manifest.pulse_shapes ?? []), ...manifest.protocols]
      .map((f: string) => parseNPPSFile(fs.readFileSync(path.join(DIR, f), 'utf8')));
    const { namespace } = buildNamespace(files);
    let compiled = 0;
    const refused: string[] = [];
    for (const entry of namespace.entries) {
      if (entry.kind !== 'single') continue;
      const clinician = entry.protocol.modalities.some(m =>
        (m.modalityParams.params as { zones?: string }).zones === 'clinician_selected');
      try {
        compileProtocol(entry.protocol, { zones: namespace.zones, clinicianSockets: clinician ? [1] : undefined, acknowledgedCautions: CAUTIONS[entry.protocol.name] });
        compiled++;
      } catch (e) {
        const why = REFUSED[entry.protocol.name];
        expect(why, `${entry.protocol.name}: ${(e as Error).message}`).toBeDefined();
        expect((e as Error).message).toMatch(why);
        refused.push(entry.protocol.name);
      }
    }
    expect(compiled).toBeGreaterThan(50);
    expect(refused.sort()).toEqual(Object.keys(REFUSED).sort());
  });
});

describe('CW with a duty cycle (OI-SESPWR-03)', () => {
  const BODIES: Record<string, string> = {
    pbm_transcranial: '    pbm_transcranial {\n        wavelength: "808nm"\n        irradiance: 100mW_cm2\n        frequency: 40Hz\n    }',
    pbm_intranasal: '    pbm_intranasal {\n        wavelength: "660nm"\n        irradiance: 30mW_cm2\n        frequency: 40Hz\n    }',
    pbm_deep_1170nm: '    pbm_deep_1170nm {\n        intensity_mw_cm2: 500\n        frequency: 40Hz\n    }',
  };
  // The parser would refuse CW with a duty, so build the pulsed block and make it CW afterwards,
  // as the editor does.
  const cw = (kind: string, duty: number): NPProtocolDefinition => {
    const def = protocol(BODIES[kind]);
    const params = def.modalities[0].modalityParams.params as { frequencyHz: number; dutyCyclePercent: number };
    params.frequencyHz = 0;
    params.dutyCyclePercent = duty;
    return def;
  };
  for (const kind of Object.keys(BODIES)) {
    // @verifies REQ-NPPS-02
    it(`${kind}: refuses a definition built outside the parser with CW and a duty other than 100 %`, () => {
      expect(() => commands(cw(kind, 25))).toThrow(/continuous wave, which has no duty cycle/);
    });
  }
  for (const kind of Object.keys(BODIES)) {
    // CW at 100 % used to compile with the duty register at 0x32, which is 25 %: a pulsed-looking register for a
    // stimulus authored as continuous. It is refused while the 25 % duty limit stands (interim, OI-HEXTILE-31).
    // @verifies REQ-NPPS-33#a
    it(`${kind}: refuses CW at 100 % and never encodes it as 25 %`, () => {
      expect(() => commands(cw(kind, 100))).toThrow(/duty cycle 100% exceeds firmware maximum of 25%.*Continuous wave/);
    });
  }
});
