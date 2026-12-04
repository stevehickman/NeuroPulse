import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import { buildLibrary } from '../../../../simulator/src/npps-runtime';

/**
 * The simulator's library transform moved out of scripts/generate-simulator-data.ts
 * and into simulator/src/npps-runtime.ts when the simulator stopped shipping a
 * build-time cache of the protocol library (NP-NPPS-REF-001 §1.6). It runs in
 * the browser now, so it is covered here against the real shipped files rather
 * than by whatever the generator happened to emit.
 */
const DIR = path.join(__dirname, '../../../../protocols/predefined');

function shippedFiles() {
  const manifest = JSON.parse(fs.readFileSync(path.join(DIR, 'manifest.json'), 'utf8'));
  const names: string[] = [
    ...(manifest.zones ?? []),
    ...(manifest.conditions ?? []),
    ...(manifest.pulse_shapes ?? []),
    ...(manifest.protocols ?? []),
    ...(manifest.composites ?? []),
  ];
  return names.map(filename => ({
    filename,
    text: fs.readFileSync(path.join(DIR, filename), 'utf8'),
  }));
}

describe('simulator runtime library', () => {
  const { protocols, zones, report } = buildLibrary(shippedFiles());

  // @verifies REQ-NPPS-18
  it('builds the shipped library with no namespace problems', () => {
    expect(report.duplicateDefinitions).toEqual([]);
    expect(report.unresolvedReferences).toEqual([]);
  });

  // @verifies REQ-NPPS-18
  it('runs the shared validator over every loaded protocol and reports its findings as keys', () => {
    // Against the hardware ceilings alone. The findings on the shipped CW blocks (a 100 % duty against the
    // 25 % ceiling) are the ones npps-predefined.test.ts waives by name; this only holds the report's shape.
    expect(report.validationIssues.length).toBeGreaterThan(0);
    for (const i of report.validationIssues) {
      expect(i.messageKey).toMatch(/^VALIDATE_/);
      expect(Object.keys(protocols)).toContain(i.protocol);
    }
  });

  // @verifies REQ-NPPS-18
  it('reads every zone from the .npps files', () => {
    expect(zones.length).toBeGreaterThan(0);
    for (const zone of zones) {
      expect(zone.sockets.length, `zone ${zone.name} is empty`).toBeGreaterThan(0);
      expect(new Set(zone.sockets).size, `zone ${zone.name} repeats a socket`)
        .toBe(zone.sockets.length);
    }
  });

  // @verifies REQ-NPPS-13
  it('zone membership matches the file, not a transcription', () => {
    // Read straight out of 00-zones.npps so this asserts against the source and
    // not against a second copy that could drift with it.
    const source = fs.readFileSync(path.join(DIR, '00-zones.npps'), 'utf8');
    const block = /zone\s+"((?:[^"\\]|\\.)*)"\s*\{([\s\S]*?)\n\}/g;
    let declared = 0;
    for (const m of source.matchAll(block)) {
      const ids = [...(m[2].match(/sockets\s*:\s*\[([^\]]*)\]/)?.[1] ?? '')
        .matchAll(/\d+/g)].map(n => Number(n[0]));
      if (ids.length === 0) continue;
      declared++;
      const zone = zones.find(z => z.name === m[1]);
      expect(zone, `zone ${m[1]} is declared but missing`).toBeDefined();
      expect([...zone!.sockets].sort((a, b) => a - b))
        .toEqual([...new Set(ids)].sort((a, b) => a - b));
    }
    expect(declared).toBeGreaterThan(0);
    expect(zones.length).toBe(declared);
  });

  // @verifies REQ-NPPS-18
  it('builds a runnable protocol view for every non-composite file', () => {
    expect(Object.keys(protocols).length).toBeGreaterThan(0);
    for (const [id, p] of Object.entries(protocols)) {
      expect(p.id, `${id} id mismatch`).toBe(id);
      expect(p.name.length, `${id} has no name`).toBeGreaterThan(0);
      expect(['T1', 'T2']).toContain(p.tier);
      expect(p.duration, `${id} has no duration`).toBeGreaterThan(0);
      expect(p.phases.length, `${id} has no phases`).toBeGreaterThan(0);
      // Phases must tile the session exactly — the timeline draws them end to end.
      expect(p.phases[0].start).toBe(0);
      expect(p.phases[p.phases.length - 1].end).toBe(p.duration);
      for (let i = 1; i < p.phases.length; i++) {
        expect(p.phases[i].start, `${id} phase ${i} does not abut`).toBe(p.phases[i - 1].end);
      }
    }
  });

  // @verifies REQ-NPPS-18
  it('resolves PBM zone targets to zones the library defines', () => {
    let checked = 0;
    for (const [id, p] of Object.entries(protocols)) {
      for (const name of p.modalities.pbm?.zones ?? []) {
        expect(zones.some(z => z.name === name), `${id} targets unknown zone '${name}'`).toBe(true);
        checked++;
      }
    }
    expect(checked).toBeGreaterThan(0);
  });

  // The intranasal Y-probe and the cervical VNS pads are accessories with a window of their own on the simulator page (NP-SIM-FW-001 §21):
  // a protocol that uses one must say so, or the standalone page cannot show it in use.
  // @verifies-none Simulator display derivation, not a stored requirement; the simulator's own page test checks what is drawn from it.
  it('reads the intranasal probe and the cervical VNS pads from the protocols that use them', () => {
    const t1 = protocols['15-full-t1-immersive'];
    expect(t1.modalities.intranasal?.active).toBe(true);
    expect(t1.modalities.intranasal.wavelengths.sort()).toEqual(['660nm', '808nm']);
    expect(t1.modalities.intranasal.frequency).toBeGreaterThan(0);
    const cvns = protocols['clinical-26-tcvns-migraine'];
    expect(cvns.modalities.cvns?.active).toBe(true);
    expect(cvns.modalities.cvns.intensity_ma).toBeGreaterThan(0);
    // and a protocol that uses neither does not say it does
    expect(protocols['01-gamma-focus'].modalities.intranasal).toBeUndefined();
    expect(protocols['01-gamma-focus'].modalities.cvns).toBeUndefined();
  });
});
