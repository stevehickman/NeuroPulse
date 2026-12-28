date: 2026-12-27
## DHF
author: NeurOne Software Engineering
text: **{NP-APP-ROADMAP-001 from → to}, {NP-PRIV-AUDIT-001 from → to}, {NP-PRIV-REM-001 from → to}: the app's minimum age is 18, not 16 (the principal, 2026-12-27).**
## NP-APP-ROADMAP-001
author: NeurOne Software Engineering
text: **§9.2, `REQ-ONBOARD-01` (a), `OI-PA-01`: the age declaration asks for 18, not 16 (the principal, 2026-12-27), to match the intended users and the treatment consent screen. `OI-PA-01` stays open for counsel to confirm 18.**
## NP-PRIV-AUDIT-001
author: NeurOne Software Engineering
text: **Age-gate finding: an update records that the minimum age is 18 (the principal, 2026-12-27). `OI-PA-01` stays open.**
## NP-PRIV-REM-001
author: NeurOne Software Engineering
text: **STEP-36: the declaration text and the privacy-notice line say 18, not 16 (the principal, 2026-12-27).**
## LOG
text: **{date} — The app's minimum age is 18, not 16 (the principal).** The age page asked for 16 while the treatment consent screen, the instructions for use and the risk file's intended users all say adults 18 and over. The declaration, the page for anyone younger and `REQ-ONBOARD-01` (a) now say 18 in all eleven locales. `OI-PA-01` stays open: counsel still confirms the threshold.
## OPEN OI-PA-01
was: a63d5d373bb365c5 1
text: - [x] **Minimum age declaration in app consent flow** — `AgeGateView.swift` implemented (Issue #51, PR #106, 2026-06-04). "I confirm I am 16 years of age or older." unchecked checkbox; Continue disabled until checked; persisted to `np.onboarding.age-confirmed` in UserDefaults; presented before all consent layers; `Under16View.swift` explains feature availability for under-16 users. **The threshold is 18 since 2026-12-27 (the principal; it was 16)**, to match the treatment consent screen and the intended users. OI-PA-01 (legal counsel confirms the threshold) still open. See NP-PRIV-001 Rev 2 MEDIUM-03.
