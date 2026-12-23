# Checklist: Systems engineering

**Who:** the Systems owner. No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (3)

- [ ] **`OI-RISK2-02`**, commissioning the hazard analysis: [oi-risk2-02-hazard-analysis-commission.md](../oi-risk2-02-hazard-analysis-commission.md). *DRAFT, not sent.*
  - **Asked of you:** with Quality, the owners, register location, scope, order and DRAFT-spec handling for the hazard analysis of A11, A12, A13 and A15.
- [ ] **`OI-HWPROF-01`** (3), where the vibrotactile figures live: [oi-hwprof-01-vibrotactile-profile.md](../oi-hwprof-01-vibrotactile-profile.md). *DRAFT, not sent; recommends A (GitHub #1409).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** with Software and Firmware, the helmet profile (A, recommended), an accessory profile keyed to the pad (B), or `constants.json` until `OI-ACC-11` (C).
- [ ] **`OI-HLIM-15`**, the limits proposed for the 40 Hz vibrotactile pad: [oi-hlim-15-vibrotactile-pad-limits.md](../oi-hlim-15-vibrotactile-pad-limits.md). *SENT 2026-12-20 to Systems on GitHub #563 (Q2, Q3); the Systems owner is not named yet. Recommends Q3 A.* Added 2026-12-20, after the snapshot.
  - **Asked of you:** Q2 (with Clinical), each of the ten proposed limits L1 to L10 and where each is enforced, yes or no; Q3 (with Firmware and EE; [the principal](../../GLOSSARY.md#the-principal) decides), a safety-MCU enable line for the pad (A, a new bit 14, a Class C wire change) or none (B, the audio precedent).
  - **With:** Clinical on Q1, Q2 and Q5; the principal on Q4. Adopted figures live where `OI-HWPROF-01` (3) settles.
