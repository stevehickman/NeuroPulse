import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import {
  parseNPPSFile,
  buildNamespace,
  validateNamespaceReferences,
} from './nppsParser';
import { validateProtocol } from './protocolValidator';
import type { NPLimitsSet } from '../types/limits';
import { NPHardwareLimits as hw } from './constants.generated';

// Load the predefined library straight off disk and prove the whole set parses
// and cross-references cleanly.
//
// This reads the canonical `protocols/` tree — the single source of truth. The
// app fetches the same files at runtime: in dev the Vite plugin in
// vite.config.ts streams them from here, and at build time it copies them into
// the bundle. There is deliberately no second copy under public/.
const DIR = path.resolve(__dirname, '../../protocols/predefined');

interface Manifest {
  zones?: string[];
  conditions?: string[];
  pulse_shapes?: string[];
  protocols: string[];
  composites: string[];
}

const manifest = JSON.parse(fs.readFileSync(path.join(DIR, 'manifest.json'), 'utf8')) as Manifest;
const allFiles = [
  ...(manifest.zones ?? []),
  ...(manifest.conditions ?? []),
  ...(manifest.pulse_shapes ?? []),
  ...manifest.protocols,
  ...manifest.composites,
];

describe('predefined NPPS library', () => {
  // @verifies REQ-NPPS-18
  it('every manifest file exists and parses without throwing', () => {
    for (const f of allFiles) {
      const fp = path.join(DIR, f);
      expect(fs.existsSync(fp), `missing ${f}`).toBe(true);
      expect(() => parseNPPSFile(fs.readFileSync(fp, 'utf8')), `parse ${f}`).not.toThrow();
    }
  });

  const parsed = allFiles.map(f => parseNPPSFile(fs.readFileSync(path.join(DIR, f), 'utf8')));
  const { namespace, errors: namespaceErrors } = buildNamespace(parsed);

  // @verifies REQ-NPPS-18
  it('has no duplicate zone/condition name collisions', () => {
    // A collision is an error, not a warning, and leaves the name unbound —
    // so the shipped library having one would also break reference resolution.
    expect(namespaceErrors).toEqual([]);
  });

  /**
   * Zones are defined ONLY in 00-zones.npps, so this asserts the shape every
   * zone must have rather than a list of expected names — naming them here would
   * just be a second copy of the file, and would quietly reject the user-defined
   * and research zones the .npps tree is designed to accept (SMART-1).
   */
  // @verifies REQ-NPPS-18
  it('every declared zone carries a non-empty, deduplicated socket set', () => {
    expect(namespace.zones.size).toBeGreaterThan(0);

    for (const [name, zone] of namespace.zones) {
      expect(zone.sockets.length, `zone ${name} is empty`).toBeGreaterThan(0);
      expect(
        new Set(zone.sockets).size,
        `zone ${name} lists a socket more than once`,
      ).toBe(zone.sockets.length);
    }
  });

  // @verifies REQ-NPPS-18
  it('every protocol/composite zone and condition reference resolves', () => {
    const errors = validateNamespaceReferences(namespace);
    expect(errors).toEqual([]);
  });

  // @verifies REQ-NPPS-18
  it('every protocol condition names a defined condition with a link', () => {
    for (const [, c] of namespace.conditions) {
      expect(c.link, `condition ${c.name} link`).toMatch(/^https?:\/\//);
    }
  });

  // ─── The shipped library must be RUNNABLE, not merely parseable (OI-CHARGE-05) ──
  //
  // This suite proved for a long time that every predefined protocol parses and
  // cross-references, and never that any of them would survive hardware
  // validation. It would not have: as of 2026-09-09, thirteen of the fourteen
  // shipped tDCS protocols exceeded the charge-density ceiling then in force,
  // and nothing in CI said so. (They were not being truncated on device either,
  // because the interlock was inert — which is how a whole unrunnable library
  // went unnoticed from both ends at once.)
  //
  // The ceiling that made them fail was a per-PHASE pulsed figure applied to a
  // DC session dose; OI-CHARGE-05 split it, and NP-DT-001 §3.2.1 derived each
  // half. This test is what stops the shipped library and the enforcer drifting
  // apart again in either direction — a ceiling that rejects the library, or a
  // protocol authored past the ceiling.
  // @verifies REQ-NPPS-18
  it('every shipped protocol passes hardware validation', () => {
    const hardwareOnly: NPLimitsSet = {
      id: 'predefined-hw-check',
      name: 'Hardware only',
      description: 'No dosage limits — hardware ceilings alone.',
      createdAt: '2026-09-15T00:00:00Z',
      modifiedAt: '2026-09-15T00:00:00Z',
      level: 'global',
    };

    // Known, documented exceptions, waived by NAME so a waiver cannot
    // outlive its defect: if a protocol is fixed, or if another protocol
    // starts failing, this list stops matching and the test fails. (Same
    // discipline as the consent-reachability waivers.)
    //
    // The taVNS stroke protocol's 30 Hz waiver (OI-NPPS-LIMITS-01) was removed on 2026-10-29: the 25 Hz auricular
    // ceiling it failed against was an equivalence bound and is gone (OI-VNSCLIP-08, the principal). The protocol still
    // cites Dawson 2021 VNS-REHAB, an IMPLANTED Vivistim trial, for an auricular parameter; that citation problem is
    // not a hardware-validation failure and OI-NPPS-LIMITS-01 stays open on it.
    //
    // Schiffer 2009 ran CW (100% duty) at 250 mW/cm², 4 min at F3 then 4 min
    // at F4. The protocol states exactly that and is refused: a PBM ceiling
    // refuses a protocol and never reshapes one (CLAUDE.md §3). The 25% duty
    // cap is still enforced until OI-HEXTILE-31. 250 mW/cm² is inside the
    // time average at 808 nm (≈329) since OI-HEXTILE-32 adopted the reference
    // skin limit, so in the validator the duty cap is the only refusal. One
    // entry per block. Wang 2023 is the same case: CW at 310 mW/cm² at 820nm
    // (≈348 allowed), one block. (The validator cannot see the 250 or the 310:
    // `intensity` is not irradiance yet, which OI-HEXTILE-31's pre-signing
    // refusal also has to fix.)
    // OI-SESPWR-03 (2026-10-04): the parser refuses `frequency: 0` with a duty
    // other than 100 %, and reads a CW block as 100 % duty, written or not. The
    // library's CW blocks therefore state CW and are refused by the 25 % duty
    // cap until OI-HEXTILE-31, as Schiffer and Wang already were: Cassano 2018
    // (36 mW/cm² CW), Maiello, Memory Boost (Yao 2022), Alzheimer's 1064 nm, Naeser TBI transcranial + intranasal, stroke rehab
    // transcranial + intranasal, and Vascular Baseline. Before this, each of
    // them parsed as 25 % duty and passed, which was a pulsed stimulus
    // standing in for the CW its own source used. Vascular Baseline is also
    // far over R-4's CW ceiling (OI-SESPWR-02).
    // Rev 18 (absolute intensity): one entry per CW BLOCK, and a wavelength is its own block,
    // so Vascular Baseline (660 + 808 nm) lists twice and TBI and stroke list once per block
    // (scalp + two intranasal channels).
    const WAIVED = [
      'PBM — Anxiety (Wang 2023, high-irradiance): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — Depression (Schiffer 2009, high-irradiance): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — Depression (Schiffer 2009, high-irradiance): dutyCyclePercent = 100% (limit 25% (hardware))',
      'Memory Boost: dutyCyclePercent = 100% (limit 25% (hardware))',
      "PBM — Alzheimer's 1064nm (deep-cortical channel): dutyCyclePercent = 100% (limit 25% (hardware))",
      'PBM — Anxiety (Maiello 2019, low-irradiance CW): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — Depression (Cassano 2018, low-irradiance CW): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — Stroke (chronic rehab): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — Stroke (chronic rehab): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — Stroke (chronic rehab): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — TBI (chronic) + Intranasal (Naeser 2011/2014): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — TBI (chronic) + Intranasal (Naeser 2011/2014): dutyCyclePercent = 100% (limit 25% (hardware))',
      'PBM — TBI (chronic) + Intranasal (Naeser 2011/2014): dutyCyclePercent = 100% (limit 25% (hardware))',
      'Vascular Baseline: dutyCyclePercent = 100% (limit 25% (hardware))',
      'Vascular Baseline: dutyCyclePercent = 100% (limit 25% (hardware))',
      // Invisible Retinal Light Therapy is refused until RISK-03 Q-13 clears it (REQ-NPPS-35 (c)); Retinal Health stays in
      // the library meanwhile, shown red (OI-NPPS-IRLT-01 (3), decided 2026-12-04).
      'Retinal Health: mode = irlt (limit RISK-03 Q-13 (hardware))',
      // EMDR's alternation is refused across the field until the Oz detector is validated (REQ-NPPS-14 (h), NP-FW-HUB-001
      // REQ-FWHUB-65 (b)); its 1 Hz cadence is two flashes a second. The principal left the protocol as authored and refused,
      // shown red, over removing its visual block or lowering its cadence (2026-12-07, OI-FWHUB-41).
      'PTSD EMDR Support: emdrCadenceHz = 1 Hz (limit Under 0.5 Hz (hardware))',
      // TP3 is not one of hardware version 1's tES sites, so the pair is refused by name and never placed elsewhere
      // (REQ-NPPS-65). The protocol stays as authored until Clinical settles its montage (OI-NPPS-TES-02).
      'tDCS — Schizophrenia (hallucinations): electrodePairs = TP3 (limit Fp1, Fp2, F7, F3, Fz, F4, F8, T7, C3, Cz, C4, T8, P7, P3, Pz, P4, P8, O1, O2 (hardware))',
      // 1,200 pulses at 1 Hz take 20 minutes and the session is 15, so the pulses do not fit and the protocol is refused,
      // never cut short (REQ-NPPS-70). Its source gives 300-1200 pulses and no session length, so which figure is wrong is
      // Clinical's to say; the protocol stays as authored, shown red, until then (OI-NPPS-TMS-01).
      'TMS — Stroke Motor (contralesional M1): pulseCount = 1200 (limit 900 (hardware))',
    ];

    const failures: string[] = [];
    for (const entry of namespace.entries) {
      if (entry.kind !== 'single') continue;
      const result = validateProtocol(entry.protocol, hardwareOnly);
      const hardwareErrors = result.issues.filter(
        i => i.severity === 'error' && i.limitSource === 'hardware',
      );
      for (const e of hardwareErrors) {
        failures.push(
          `${entry.protocol.name}: ${e.parameterKey} = ${e.actualValueDescription} (limit ${e.limitValueDescription})`,
        );
      }
    }

    expect(failures.sort(), `shipped protocols failing hardware validation:\n  ${failures.join('\n  ')}`)
      .toEqual([...WAIVED].sort());
  });

  // The charge ceilings specifically carry no waiver — OI-CHARGE-05 exists to
  // make the shipped library admissible under them, so a single failure here
  // means either the library or the ceiling has moved and they no longer agree.
  // @verifies REQ-NPPS-14
  it('no shipped protocol exceeds either charge ceiling', () => {
    const hardwareOnly: NPLimitsSet = {
      id: 'predefined-charge-check',
      name: 'Hardware only',
      description: 'No dosage limits — hardware ceilings alone.',
      createdAt: '2026-09-15T00:00:00Z',
      modifiedAt: '2026-09-15T00:00:00Z',
      level: 'global',
    };

    const failures: string[] = [];
    for (const entry of namespace.entries) {
      if (entry.kind !== 'single') continue;
      for (const i of validateProtocol(entry.protocol, hardwareOnly).issues) {
        if (i.severity !== 'error') continue;
        if (i.parameterKey !== 'chargeDensityMCcm2' &&
            i.parameterKey !== 'phaseChargeDensityUCcm2') continue;
        failures.push(
          `${entry.protocol.name}: ${i.parameterKey} = ${i.actualValueDescription}`,
        );
      }
    }

    expect(failures, `protocols over a charge ceiling:\n  ${failures.join('\n  ')}`)
      .toEqual([]);
  });

  // The hub refuses the WHOLE protocol at upload when any block drives the goggles photically inside the zone
  // (REQ-FWHUB-66, reason 30). Four predefined protocols (01, 13, 14, 15) and the two composites that layer them were
  // offered as runnable and refused by the helmet until their visual blocks were removed (the principal, 2026-11-26,
  // OI-NPPS-LIMITS-01), because the validator then gave the zone as a warning. It is a hardware error now (REQ-NPPS-14 (g),
  // OI-NPPS-PHOTIC-01), so the hardware-validation test above also catches it; this one states the hub's rule on its own,
  // from the shared constants, so the library is held to the helmet even if the validator drifts: `binocular` (photic
  // driving) and `irlt` (counted though the compiler refuses it), the frequency rounded to whole hertz as the compiler encodes it. Composites need no check of their
  // own: a layer names a single protocol checked here.
  // @verifies REQ-NPPS-18
  it('no shipped protocol drives the goggles photically inside the zone the helmet refuses', () => {
    const PHOTIC_MODES = new Set(['binocular', 'irlt']);   // the modes that drive photically (compiler.rs encode_visual)
    const inZone = (hz: number) => {
      const whole = Math.round(hz);
      return whole >= hw.VISUAL_HIGH_RISK_MIN_HZ && whole <= hw.VISUAL_HIGH_RISK_MAX_HZ;
    };
    let visualBlocks = 0;
    const refused: string[] = [];
    for (const entry of namespace.entries) {
      if (entry.kind !== 'single') continue;
      for (const m of entry.protocol.modalities) {
        if (!m.enabled || m.modalityParams.type !== 'visual_stimulation') continue;
        visualBlocks++;
        const v = m.modalityParams.params;
        if (PHOTIC_MODES.has(v.mode) && inZone(v.frequencyHz)) {
          refused.push(`${entry.protocol.name}: ${v.mode} at ${v.frequencyHz} Hz`);
        }
      }
    }
    // The library still has visual blocks outside the zone (EMDR at 1 Hz, IRLT at 0 Hz), so the check is not vacuous.
    expect(visualBlocks).toBeGreaterThan(0);
    expect(refused, `shipped protocols the helmet refuses at upload:\n  ${refused.join('\n  ')}`).toEqual([]);
  });

  // @verifies REQ-NPPS-18
  it('includes the expected clinical protocol coverage (53 clinical presets)', () => {
    const clinical = manifest.protocols.filter(f => f.startsWith('clinical-'));
    // 50 → 53: three sections whose evidence is two trials an order of
    // magnitude apart are now one protocol per trial rather than one per
    // section — anxiety §5 (Maiello 2019 / Wang 2023), depression §4
    // (Cassano 2018 / Schiffer 2009) and Alzheimer's §1 (Woźniak-Mitał 2026 /
    // Chun 2026). See those files' own notes.
    expect(clinical.length).toBe(53);
  });

  // @verifies REQ-NPPS-18
  it('every clinical protocol carries at least one condition and one reference', () => {
    for (const entry of namespace.entries) {
      if (entry.kind !== 'single') continue;
      if (!entry.protocol.id.startsWith('30000')) continue; // clinical id band
      expect(entry.protocol.conditions?.length, `${entry.protocol.name} conditions`).toBeGreaterThan(0);
      expect(entry.protocol.references?.length, `${entry.protocol.name} references`).toBeGreaterThan(0);
    }
  });

  // The former 'mirrors identical content to protocols/predefined' test is gone
  // with the duplicate it policed: public/protocols/ was a byte-identical copy
  // of protocols/, so every edit had to be made twice. The React app that served the
  // canonical tree is retired (OI-UI-KMP-05); this keeps the old copy from coming back.
  // @verifies REQ-NPPS-13
  it('has no second copy of the protocol tree where the web app kept one', () => {
    const publicCopy = path.resolve(__dirname, '../../app/web/public/protocols');
    expect(
      fs.existsSync(publicCopy),
      'app/web/public/protocols/ has reappeared — protocols/ is the single source of truth',
    ).toBe(false);
  });
});
