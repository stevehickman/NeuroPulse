import { describe, it, expect } from 'vitest';
import { validateProtocol } from '../../../../common/lib/protocolValidator';
import { defaultParams } from '../../../../common/types/protocol';
import { hardwareProfile } from '../../../../common/lib/hardwareProfiles.generated';
import type { NPProtocolDefinition, TDCSParams } from '../../../../common/types/protocol';
import type { NPLimitsSet } from '../../../../common/types/limits';

// OI-CHARGE-04 (closed 2026-09-09).
//
// The defect these tests pin was NOT that the app used the wrong number. It was
// that the app and the safety MCU used DIFFERENT numbers, and nothing in the
// codebase tied them together. iOS and Android divided by 35 cm² × the count of
// every electrode in the montage; the MCU divided by NP_ELECTRODE_AREA_CM2 = 25
// per electrode. For one pair that is 70 cm² against 25 cm² — a pre-flight
// 2.8× more permissive than the enforcer, so the app accepted protocols the MCU
// terminated partway through, presenting as an unexplained mid-session stop.
//
// The resolution is one transmitted number. The pad is a part of the product, so
// its area is a hardware design constant: TES_PAD_AREA_CM2 in the hardware
// profile of each helmet hardware version (hardware/profiles/hw-v<N>.json, 25 cm²
// on version 1). The compiler writes it into the signed descriptor and both sides
// divide by it. From OI-CHARGE-04 until the profiles it was authored per protocol
// (35 cm² in every shipped one); a protocol states none now. What these tests
// guard is the MODEL: per electrode, never summed, on the profile's pad.
//
// UNITS — read before changing any number below (OI-CHARGE-05, resolved 2026-09-15).
// `I(mA) × t(s) / A(cm²)` is **mC/cm²**, because mA × s = mC. The constant this
// was compared against was named `...UCcm2` and set to 40, so the app enforced
// 40 mC/cm² while the safety MCU enforced 40 µC/cm² — 1000× apart, with the
// mislabel hiding it.
//
// OI-CHARGE-05 did not resolve that by picking one. They are ceilings on
// DIFFERENT QUANTITIES: 40 µC/cm² is a per-PHASE pulsed limit (Shannon /
// McCreery) and belongs to the charge-balanced modalities, which is where it
// now lives (see pulsedPhaseCharge.test.ts). This file covers the DC
// per-session dose, whose ceiling is 150 mC/cm² — derived from the
// conventional-tDCS envelope in docs/tdcs_database_full.csv and checked against
// Liebetanz 2009's measured lesion threshold, where the old 40 had no source in
// the tree at all. The constant is now named for its unit AND its period.
//
// The MODEL these tests pin — per electrode, never summed — is unchanged by
// any of that, which is why only the boundary numbers moved.

const HW_ONLY_LIMITS: NPLimitsSet = {
  id: 'test-hw-only',
  name: 'Hardware only',
  description: 'No dosage limits — hardware ceilings alone.',
  createdAt: '2026-09-09T00:00:00Z',
  modifiedAt: '2026-09-09T00:00:00Z',
  level: 'global',
};

function tdcsProtocol(params: Partial<TDCSParams>, durationSeconds: number): NPProtocolDefinition {
  return {
    id: '20000001-0000-0000-0000-000000000000',
    name: 'tDCS charge density fixture',
    description: '',
    author: 'test',
    version: '1.0',
    tags: [],
    createdAt: '2026-09-09T00:00:00Z',
    modifiedAt: '2026-09-09T00:00:00Z',
    isPredefined: false,
    timingMode: { type: 'duration', seconds: durationSeconds },
    modalities: [{
      id: 'm1',
      modalityParams: { type: 'tdcs', params: { ...defaultParams('tdcs'), ...params } },
      interval: { intervalOnSeconds: durationSeconds, intervalOffSeconds: 0 },
      enabled: true,
    }],
  };
}

const chargeErrors = (d: NPProtocolDefinition) =>
  validateProtocol(d, HW_ONLY_LIMITS).issues.filter(
    i => i.severity === 'error' && i.parameterKey === 'chargeDensityMCcm2');

// Hardware version 1's pad, the profile a validation that names no version is checked against.
const A = hardwareProfile(1).TES_PAD_AREA_CM2;

describe('tDCS charge-density pre-flight (OI-CHARGE-04)', () => {
  // @verifies REQ-NPPS-14#a
  it('divides by ONE electrode area, not the sum across the montage', () => {
    // 1 mA × 1000 s = 1000 mC. On the 25 cm² pad that is 40 mC/cm² — well under
    // the 150 mC/cm² ceiling.
    expect(A).toBe(25);
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 1, electrodePairs: [['F3', 'F4']] }, 1000,
    ))).toHaveLength(0);

    // 1 mA × 6000 s = 6000 mC → 240 mC/cm² on one 25 cm² pad: over.
    // A summed model would divide by the pair's two pads (50 cm²), get 120
    // mC/cm², and accept this. That difference IS the defect.
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 1, electrodePairs: [['F3', 'F4']] }, 6000,
    ))).toHaveLength(1);
  });

  // @verifies REQ-NPPS-14#a
  it('does not get more permissive as electrodes are added', () => {
    // A summed model divides by area × electrodeCount, so adding a pair makes
    // the SAME current and duration pass — density per electrode is unchanged
    // by how many electrodes exist.
    const overOnePair = tdcsProtocol(
      { intensityMilliamps: 1, electrodePairs: [['F3', 'F4']] }, 6000);
    const overThreePairs = tdcsProtocol(
      {
        intensityMilliamps: 1,
        electrodePairs: [['F3', 'F4'], ['P3', 'P4'], ['Fz', 'Pz']],
      }, 6000);
    expect(chargeErrors(overOnePair)).toHaveLength(1);
    expect(chargeErrors(overThreePairs)).toHaveLength(1);
  });

  // @verifies REQ-NPPS-05
  it('divides by the hardware profile pad area, which no protocol states', () => {
    // 1 mA × 4000 s = 4000 mC: 160 mC/cm² on the 25 cm² profile pad, rejected.
    // On the 35 cm² every shipped protocol used to declare it read 114.3 and
    // was accepted, though BES on the same pads was held to 25.
    expect(chargeErrors(tdcsProtocol({ intensityMilliamps: 1 }, 4000))).toHaveLength(1);
  });

  // @verifies REQ-NPPS-14#a
  it('rejects the ceiling exactly, because the enforcer does', () => {
    // 1 mA × 3750 s / 25 cm² = 150.0 mC/cm².
    //
    // This used to assert the opposite — that landing exactly ON the ceiling
    // was accepted. The safety MCU trips at >= (np_charge_monitor.c), so a
    // protocol at exactly the ceiling was one the app signed and the device
    // then cut: the OI-CHARGE-04 fidelity defect in its smallest form, found
    // while adding the per-phase check whose boundary made it visible.
    // Corrected with OI-CHARGE-05; the comparators now match on both checks.
    expect(chargeErrors(tdcsProtocol({ intensityMilliamps: 1 }, 3750))).toHaveLength(1);
    // Just under it passes.
    expect(chargeErrors(tdcsProtocol({ intensityMilliamps: 1 }, 3749))).toHaveLength(0);
  });

  // The mislabel is what let a 1000× divergence sit unnoticed between a pre-flight
  // and its enforcer, so pin the dimension itself rather than only the outcomes.
  // If someone "fixes" the ceiling by moving the constant instead of resolving
  // OI-CHARGE-05, this fails and says why.
  // @verifies REQ-NPPS-14#a
  it('computes mC/cm², not µC/cm² — the dimension the label got wrong', () => {
    // 0.1 mA through a 25 cm² electrode for 25 s delivers 2.5 mC ⇒ 0.1 mC/cm².
    // Under the retired "µC/cm²" reading the same protocol would read 100.
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 0.1, electrodePairs: [['F3', 'F4']] }, 25))).toHaveLength(0);

    // 1 mA for 3776 s is 151 mC/cm² — just over. If the constant were ever
    // reinterpreted as µC/cm² without re-deriving it, this would fail at 3.776 s.
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 1, electrodePairs: [['F3', 'F4']] }, 3776),
    )).toHaveLength(1);
  });

  // The clinical consequence OI-CHARGE-05 (d) named, pinned so a later change
  // to the ceiling cannot quietly take it away again. At the retired 40 the
  // routine protocol was unavailable; 13 of the 14 shipped predefined tDCS
  // protocols exceeded it.
  // @verifies REQ-NPPS-14#a
  it('leaves the routine 2 mA × 20 min protocol available', () => {
    // 2 mA × 1200 s / 25 cm² = 96 mC/cm² — the single most common protocol
    // in the literature and the median of docs/tdcs_database_full.csv.
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 2, electrodePairs: [['F3', 'F4']] }, 1200,
    ))).toHaveLength(0);

    // And the longest shipped protocol: 1.5 mA × 40 min / 25 cm² = 144.
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 1.5, electrodePairs: [['F3', 'F4']] }, 2400,
    ))).toHaveLength(0);

    // The ceiling is still a ceiling: 2 mA × 45 min / 25 cm² = 216, over.
    expect(chargeErrors(tdcsProtocol(
      { intensityMilliamps: 2, electrodePairs: [['F3', 'F4']] }, 2700,
    ))).toHaveLength(1);
  });
});
