# Checklist: device and test-account testers

**Who:** whoever holds the devices or the test accounts. No one is named; who opens test accounts is itself Q3 of
`oi-ui-kmp-11-cloud-storage-build-or-adopt.md`, which is open.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the results are recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (4)

- [ ] **`OI-PRES-06`**, the Android [presence gate](../../GLOSSARY.md#presence-gate): [oi-pres-06-android-device-run.md](../oi-pres-06-android-device-run.md). *DRAFT, not sent.*
  - **Asked of you:** run it on devices at [API](../../GLOSSARY.md#api) 29, 30 and 36 and report pass or fail per step.
- [ ] **`OI-PRES-07`**, the iOS presence gate: [oi-pres-07-ios-device-run.md](../oi-pres-07-ios-device-run.md). *DRAFT, not sent.*
  - **Asked of you:** run it on an iPhone, with the first device run of the shared iOS host (`OI-UI-KMP-06`), and report pass or fail per step, including 1k (added for `SWR-MG-36`, `OI-PRIV-78` Q2: leftover [Keychain](../../GLOSSARY.md#keychain) items after a reinstall, with the Console.app lines it names). [The principal](../../GLOSSARY.md#the-principal) waived this run as a gate for deleting the [SwiftUI](../../GLOSSARY.md#swiftui) app; the run itself is still owed.
- [ ] **`OI-UI-KMP-11`** (Drive test), a pre-generated Drive file ID as a claim: [oi-ui-kmp-11-google-drive-claim-experiment.md](../oi-ui-kmp-11-google-drive-claim-experiment.md). *DRAFT, not sent; not run.*
  - **Asked of you:** with a throwaway Google test account, two [OAuth](../../GLOSSARY.md#oauth) clients and the `drive.appdata` scope, run the eleven steps and send back the results table. Its result is what would reopen Q4 of the cloud-storage request.
- [ ] **`OI-ZONE-01`**, the safety zones: [oi-zone-01-safety-zones.md](../oi-zone-01-safety-zones.md). *DRAFT, ready to send.*
  - **Asked of you:** Part B, a device run of the acknowledgement screen: pass or fail for each box, with the device, OS version and any log line for a failure.
  - **Others:** Risk and Clinical (Part A).
