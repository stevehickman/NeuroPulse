# OI-UI-KMP-05 — retire the SwiftUI iOS app: the plan, and the decisions it needs

**Status:** PARTLY ANSWERED 2026-11-04 (questions 1 to 4; question 5 open).

**From:** Software (Claude Code session, 2026-11-03).

**To:** [the principal](../GLOSSARY.md#the-principal).

**GitHub issue:** [#824](https://github.com/stevehickman/NeuroPulse/issues/824)

**What is asked.** Whether to delete `app/ios` (the [SwiftUI](../GLOSSARY.md#swiftui) app), when, and the five rulings in §6. Nothing here is a decision, and nothing in the repo may act as if the app is retired: `OI-UI-KMP-05` stays open and every Swift file stays until you answer. The inventory below was taken from the tree on 2026-11-03 (`main` at `0e9c0141`); counts are what a search found, not a guarantee.

**What is known and what is assumed.** Known: every Swift test group has been compared with Kotlin and ported, ruled out or retired (`OI-UI-KMP-05` in `docs/status/pending-decisions.md`). Assumed: your 2026-10-20 statement that nobody outside the team runs the Swift app still holds, so there is no user data to migrate when the shared host takes the same bundle id (`life.neurone.app`).

## 1. What stands between the Swift app and its deletion

| # | Gate | State |
|---|------|-------|
| 1 | Every Swift test is ported, ruled out or retired | **Done** (#681, #759, #766, #772) |
| 2 | Every requirement the Swift tests verify is verified elsewhere, or retired in place (§3) | **Seven parts left, all rulings to retire in place** (the other three were retagged 2026-11-03) |
| 3 | The shared iOS host has run on a device: `OI-UI-KMP-06`, `OI-PRES-07` (`docs/human-input/oi-pres-07-ios-device-run.md`) | **Open**: it has only compiled and run on the simulator in CI |
| 4 | Your five rulings (§6) | **Open** |

Gates 2 and 3 can proceed now; gate 4 is yours.

## 2. What goes

| Item | Size or place | Note |
|------|---------------|------|
| `app/ios` | 174 files, 166 Swift; `ISA.md` has 86 ISCs | The app, its tests (`NeurOneTests`), `project.yml` (XcodeGen), `SupportingFiles` |
| Swift package `app/NeurOneShared/Sources` and `Package.swift` | `SupportedLocales.swift`, `SessionState.swift` | Used by the Swift app only (the Compose host does not link it). The [JSON](../GLOSSARY.md#json) resources in `app/NeurOneShared/Resources` and `TestData` **stay**: Kotlin and the web read them |
| Generated Swift outputs of six sync scripts | `sync-constants`, `sync-use-cases`, `sync-clinician-tiers`, `sync-uhdr-elements`, `sync-socket-map`, `sync-locales` (the String Catalog) | The scripts keep their Kotlin and web outputs; the Swift writers and their `--check` paths go |
| `scripts/build-npps-xcframework.sh` | used only by `app/ios/project.yml` and `ios-ci.yml` | The Compose host builds the [Rust](../GLOSSARY.md#rust) core through Gradle cinterop |
| `.github/workflows/ios-ci.yml` | `xcodebuild test` and SwiftLint | `kotlin-ios-ci.yml` (compile, link, simulator tests, `iosApp` build) stays |
| [CodeQL](../GLOSSARY.md#codeql) Swift scope, relevance globs | `codeql.yml`, `tooling-ci.yml`, `web-ci.yml` | Several self-check `assert scope… app/ios/…` lines name Swift files and must be re-pointed to Kotlin files, not just deleted |
| `.gitignore` lines for `app/ios/*.xcodeproj`, `Frameworks`, `build` | | |
| `ModelsParityTests` | reads `app/ios/NeurOne/Models/OTAModels.swift` | Retire; the enum tables are pinned by the Kotlin tests added in #759 |
| "Port of iOS …" comments | about 15 Kotlin files, 4 C# files | Comments only. Leave (they are history) or reword in one sweep |

**What stays and must not be touched:** `app/NeurOneUI` (including `iosApp`), `common/`, `app/android`, `app/web`, `app/windows` (see §7).

## 3. Requirements that would lose their only test

Found by comparing every `@verifies` tag in `app/ios/NeurOneTests` with the tags in every other test file, down to the part, with a throwaway comparison script that is not committed (`bun scripts/req-trace.ts` reports untested requirements, not which tests are Swift-only).

| Requirement part | Swift test | Proposed |
|------------------|------------|----------|
| `DI-SAFE-09`, `REQ-CVNS-09#f` | cervical gate in `SessionProtocolUploaderTests`, `ProtocolUploadScreenTests` | **Retagged 2026-11-03.** The Kotlin tests in `UploadRefusalTest` (cervical refused while a cutoff is unread, another person's cutoff needs one confirmation, Autonomous too) verify them; they are tagged `REQ-SW03-03` only |
| `DI-SAFE-06` | `testSignAndUpload` | **Retagged 2026-11-03** (`UploadRefusalTest` and the signature case of `HubDescriptorCompilerTests`). `UploadRefusalTest` signs with [Ed25519](../GLOSSARY.md#ed25519) and writes the chunks |
| `REQ-SW03-08` | `UHDRKeyManagerTests` (7) | **Retire in place with the app** (your ruling, `OI-PRES-05`): the Swift key manager's `authenticate()` has no caller, so the requirement describes code that never ran; the [presence gate](../GLOSSARY.md#presence-gate) (`REQ-PRES-01` to `-09`) replaces it |
| `REQ-SW03-18#a` | `ProtectedDefaultsTests` | **Retire in place with the app** (your ruling, 2026-10-21) |
| `REQ-UHDRBK-01#a` to `#e` | `UHDRBackupFormatTests` | **Retire the row with the app** (your ruling, 2026-10-21): (a) to (c) are met by `REQ-SW03-29`, (d) is `REQ-SW03-29` (f), (e) is moot |

`REQ-UHDRFP-01` is not in the list: the shared iOS code is tested since #680.

Retiring a requirement is done in place (`CLAUDE.md` §18: mark retired, never delete), in the same change as the code that carried it.

## 4. Documents

| Document | Change |
|----------|--------|
| `NP-APP-ISA-001` (`app/ios/ISA.md`, [DHF index](../GLOSSARY.md#dhf-index) row) | Controlled and ACTIVE. Mark retired in place when `app/ios` goes; it cannot stay at a path that no longer exists, so it moves to `docs/superseded/` with the [DHF](../GLOSSARY.md#dhf) row pointing there. The 86 ISCs have no `REQ-` cross references to rehome |
| `NP-DHF-001` §software items (rows naming `app/ios/NeurOne/…` for [BLE](../GLOSSARY.md#ble), Session, Protocol upload, History, …) | Re-point each to its Kotlin path (`app/NeurOneUI/shared`, `common/core`); a change-control entry |
| `NP-APP-ROADMAP-001`, `NP-SOUP-NATIVE-001` | The Swift half of the [SOUP](../GLOSSARY.md#soup) inventory is retired; the roadmap says the shared host is the iOS app |
| `NP-SW-001` | Retired rows above; a history entry |
| `NP-APP-PRESENCE-001` | `OI-PRES-05` closes ("the iOS app that ships does not meet `REQ-PRES-01` until the Swift app is retired") |
| `docs/status/unjustified-choices.md` (7 mentions), `pending-decisions`, `completed-decisions` | Update the paths; log the decision |
| Privacy analyses (`np_priv_analysis_002`, `np_priv_keysplit_001`) and other history | Leave: they describe what was reviewed |

All of this goes through the assign-at-merge [revision fragments](../GLOSSARY.md#revision-fragment) (`docs/revisions/README.md`).

## 5. Order

1. ~~Retag the Kotlin tests for `DI-SAFE-06`, `DI-SAFE-09`, `REQ-CVNS-09#f` (§3).~~ **Done 2026-11-03.**
2. **Device runs** of the shared iOS host and the presence gate (gate 3).
3. **Your rulings** (§6).
4. **PR A, plumbing, `app/ios` still present:** stop the sync scripts writing Swift; remove the Swift entries from the relevance globs and re-point the `assert scope…` self-checks; drop the SwiftLint and xcodebuild jobs from the required checks. CI stays green because nothing reads the Swift outputs any more.
5. **PR B, the deletion:** `app/ios`, the Swift package, `build-npps-xcframework.sh`, `ios-ci.yml`, `ModelsParityTests`, the `.gitignore` lines; retire the requirement rows; move `NP-APP-ISA-001`; DHF software-item rows; close `OI-PRES-05`; one decision log entry. A revert of PR B restores the app in one step.
6. **Follow-ups:** the "Port of iOS" comments; the same exercise for `app/windows` and the React `app/web` (§7).

## 6. What I need back

1. **Delete `app/ios`: yes, no, or after which date?** (My recommendation: yes, after the device runs.)
2. **May PR A land before the deletion** (it changes CI and generators but removes no Swift)? (Recommendation: yes; it makes the deletion a pure removal.)
3. **`NP-APP-ISA-001`: move to `docs/superseded/` (recommended) or keep a stub at the old path?**
4. **Required checks:** which GitHub status checks does the `main` ruleset require by name? Removing the iOS CI jobs while a ruleset still requires them blocks every PR; I cannot see the ruleset from here.
5. **Signing and the bundle id:** the shared host takes `life.neurone.app` (your 2026-10-21 ruling). Is the provisioning profile and App ID for that id in place, with HealthKit left off (the HealthKit read is retired)? I cannot check from here.

## 7. Not in scope, same pattern

`app/windows` (build-only, seals nothing, `SWR-MG-06`) and the React `app/web` (memory-only) are retired the same way when the shared desktop and browser apps cover them (`OI-UI-KMP-05`). Each needs its own pass of §3 and §4; neither is touched here. Do not include health data from any device when answering (`CLAUDE.md` §5).

## 8. Answers (the principal, 2026-11-04)

1. **Delete `app/ios`:** yes, in the order of §5 (so after the device runs).
2. **The plumbing PR may land before the deletion:** yes.
3. **`NP-APP-ISA-001`:** move it to `docs/superseded/`.
4. **Required checks on `main`** (all firmware; none is an iOS job): Class B scope; [CMake](../GLOSSARY.md#cmake) host tests (Class B); Bootloader ([i.MX RT1062](../GLOSSARY.md#imx-rt1062)); Main firmware (i.MX RT1062, Class B); Class C scope; [Safety MCU](../GLOSSARY.md#safety-mcu) host tests (Class C); CMake host tests (Class B, [ASan](../GLOSSARY.md#asan) + [UBSan](../GLOSSARY.md#ubsan)); Cross-build and link ([STM32G071](../GLOSSARY.md#stm32g071), Cortex-M0+, Class C). So removing `ios-ci.yml` cannot block a PR.
5. **Signing and the App ID:** open. The repo holds neither: `app/ios/project.yml` has `DEVELOPMENT_TEAM: ""`, the shared host sets no team, and CI builds with code signing off. They are in the Apple Developer account (Certificates, Identifiers & Profiles: Identifiers for the App ID, Profiles for the provisioning profile), or in App Store Connect under the app record. It only blocks a signed device build and any TestFlight upload, not the deletion.

## 9. PR A progress (2026-11-21)

Done: `sync-constants.ts` no longer writes `NppsBounds.generated.swift` (the other four sync scripts already wrote Kotlin and web only), and `web-ci.yml` no longer watches the Swift generated files. The committed Swift generated files stay until PR B and will not follow later edits to the JSON.
Not done, on purpose: `sync-locales.ts` still writes `Localizable.xcstrings`, because the `app/ios` Xcode build phase and `ios-ci.yml` run it and the Swift app cannot build without the catalog; it goes with PR B. The `assert scope` self-checks and the other globs still name Swift files that exist, so they change in PR B. `OI-UI-KMP-05` stays open.

## 10. PR B done (2026-11-21)

PR B (the deletion) is made. The principal's explicit instruction "Do PR B now" on 2026-11-21 **waived the device-run gate (§1 gate 3, `OI-UI-KMP-06`, `OI-PRES-07`)**: the gate was not met and both items stay open, as does question 5 (signing and the App ID).

Done: `app/ios`, the Swift package, `scripts/build-npps-xcframework.sh`, `ios-ci.yml` and `ModelsParityTests` deleted; `sync-locales.ts` no longer writes the String Catalog; the CodeQL Swift leg and the `app/ios/**` relevance globs removed, the `assert scope` self-checks re-pointed to Kotlin files; `REQ-SW03-18` (a), `REQ-UHDRBK-01` and the Swift key-manager clauses of `REQ-SW03-08` retired in place (the core's derivation, split and destroyed-key refusal stay required, because `UhdrKeyDerivationTests` and `bundle_key.rs` verify them); `NP-APP-ISA-001` moved to `docs/superseded/np_app_isa_001.md`; NP-DHF-001 row and §6b re-pointed; `OI-PRES-05` closed; one decision log entry. A revert of the PR restores the app.
Not done: the "Port of iOS …" comments (left as history); `app/windows` and `app/web` (§7).

## 11. The Windows project, same pattern (2026-11-24)

The principal said "Retire the Windows project the same way" on 2026-11-24. §7 had named `app/windows` as needing its own pass of §3 and §4; this is that pass.

**What it was.** 27 tracked files: a C# port of the protocol and migration logic (`NeurOne/Protocol`, `NeurOne/Session`), its P/Invoke binding to the Rust C [ABI](../GLOSSARY.md#abi) (`NppsCore.cs`), generated C# outputs of `sync-constants.ts` and `sync-socket-map.ts`, and the `NeurOne.Tests` xunit project run by `windows-ci.yml`. It had no [UI](../GLOSSARY.md#ui) and no hub link.

**§3, the requirements that would lose their only test.** Compared every `@verifies` tag in `app/windows/NeurOne.Tests` (26 distinct tags: `DI-SAFE-06`, `REQ-FWHUB-08`, `REQ-FWHUB-31`, `REQ-NPPS-02`, `-03`, `-04`, `-12`, `-15`, `-16`, `REQ-UPG-01`, `SWR-HV-08`, `SWR-MG-01` to `-12`, `SWR-PL-02`, `-04`, `SWR-UP-02`) with the tags in every other test file. **None is Windows-only**: every one is also carried by a Kotlin, TypeScript, Rust or C test. So no requirement row is retired; rows that named a Windows library, compiler, wrapper or driver (`np_sw_001.md` §6.3) now say it is deleted.

**§4, the documents.** `NP-SW-001` rows reworded; `NP-SOUP-NATIVE-001` (the .NET half retired in place, with a note that the Swift half has had the same standing since #946, so the record now lists no live dependency); `NP-SOUP-RUST-001` §4; `NP-SW-CI-001` (the lists of path-filtered workflows); `unjustified-choices.md` (two deleted paths annotated, no row deleted, `CLAUDE.md` §19); `pending-decisions.md` (`OI-UI-KMP-05`, `OI-PRIV-12`, `OI-UI-KMP-10`, `OI-AND-WIRE-01`, through `## OPEN` hunks). The DHF index names no `app/windows` path, so it changes only through the fragment. Privacy analyses, the feasibility study `NP-FEAS-PBMCH-001` (which cites `app/windows/.../SessionProtocolCompiler.cs` as a file it reviewed) and the history rows are left alone: they describe what was reviewed.

**The gate that was not met.** The Windows app people run is the shared Compose desktop app (`app/NeurOneUI/desktop`), packaged for Windows x64 by `desktop-package.yml` (`OI-UI-KMP-02`), and `OI-UI-KMP-02` records that no installed desktop app has been launched on any machine. So there has been **no device run of the replacement on Windows**; the principal's instruction waived that gate, as "Do PR B now" waived the iOS one. Whether Windows pairs the encrypted hub link is open (`OI-UI-KMP-03`).

**One consequence worth stating.** `SWR-MG-32` (h) said the `refuse-hex-keys` feature stays off until `OI-UI-KMP-05` deletes the Swift and Windows apps, the two senders of hex keys. Both are now deleted, so that blocker is gone; turning the feature on is a separate step (its comments in `common/npps-core/Cargo.toml` and `secret_io.rs` still name this item) and is not done here.

**Still open under `OI-UI-KMP-05`:** the React app (`app/web`), done in §12 below.

## 12. The React app, same pattern with one difference (2026-12-06)

**The ask.** The principal said "Retire the React app the same way" and, asked how, chose **"Retire the UI, keep the shared TS"** (2026-12-06). `app/web` was 59 files, but it was not only an app: the scripts `gen-hub-descriptor-golden.ts` and `check-hub-wire-format.ts` run the hub compiler through `app/web/src/lib/hubCompiler.ts`, `check-pbm-power.ts` imports its `pbmDrive.ts`, `sync-socket-map.ts` mirrors its `protocolEligibility.ts`, and its vitest setup ran the `common/lib` tests. Deleting it outright would have broken the golden generator, the hub wire-format gate, the [PBM](../GLOSSARY.md#pbm) power check and the shared tests.

**What goes.** The React UI (`App.tsx`, `main.tsx`, `index.html`, the twelve components and three tests, Vite and React and their lockfiles) and the React-only libraries (storage, library, backup, limits store and the like) with their tests.

**What moves, and why.** `hubCompiler`, `pbmDrive` and `protocolEligibility` and the tests that stand on them (the hub compiler, the PBM and wavelength tests, the [NPPS](../GLOSSARY.md#npps) parser tests, `appBounds.test.ts`, the charge-density tests) are in `common/lib`; the simulator's runtime test is in `simulator/src`; the test runner is the repository root's `vitest.config.mts`. `web-ci.yml`'s job is now `TypeScript type-check + Vitest` (the Vite build is gone). The compiler is still a thin wrapper over the Rust core.

**§3, the requirements that would lose their only test.** Each `@verifies` and `@verifies-file` tag in a test under `app/web` was compared, to the part, with every test elsewhere (Kotlin, Rust, C, Python and the TypeScript that stays), against what is left in the tree after the move. 17 parts have no verifier now:

| Requirement part | Verifier deleted with the React app | Treatment |
|---|---|---|
| `REQ-NPPS-34` (a) | `predefinedProtocols.test.ts` | Not React-only (the library must load whole on every host). ~~**Untested now.** A gap~~ **Tested again (`OI-UI-KMP-05` (5)) on the loader every Compose app uses: `NPBundledProtocolsLoadTests`** |
| `REQ-NPPS-34` (b) | `predefinedProtocols.test.ts` | Not React-only (the library must load whole on every host). ~~**Untested now.** A gap~~ **Tested again: `NPBundledProtocolsLoadTests`. Not met until then: the Kotlin loader read a file the core could not parse as one that defines nothing** |
| `REQ-NPPS-34` (c) | `predefinedProtocols.test.ts` | Not React-only (the library must load whole on every host). ~~**Untested now.** A gap~~ **Tested again: `NPBundledProtocolsLoadTests`, and the protocol menu's message, `ShippedLibraryMenuTest`. Not met until then: the library was offered with the failed file left out, and the menu said nothing** |
| `REQ-NPPS-34` (d) | `predefinedProtocols.test.ts` | Not React-only (the library must load whole on every host). ~~**Untested now.** A gap~~ **Tested again: `NPBundledProtocolsLoadTests`, and the menu's *Try again*, `ShippedLibraryMenuTest`** |
| `REQ-NPPS-43` (a) | `shapeLibrary.test.ts` | Not React-only (the Compose `PulseShapesScreen` is the successor). ~~**Untested now.** A gap~~ **Tested again (`OI-UI-KMP-05` (5)): `PulseShapesScreenTest`** |
| `REQ-NPPS-43` (b) | `shapeLibrary.test.ts` | Not React-only (the Compose `PulseShapesScreen` is the successor). ~~**Untested now.** A gap~~ **Tested again: `PulseShapesScreenTest`, `MemoryOnlyKeysKeyValueStoreTests`. Not met from 2026-12-02 (#1196) until then: the browser wrote the [warranty owner](../GLOSSARY.md#warranty-owner)'s records, the withdrawn shapes among them, to `localStorage`** |
| `REQ-NPPS-43` (c) | `shapeLibrary.test.ts` | Not React-only (the Compose `PulseShapesScreen` is the successor). ~~**Untested now.** A gap~~ **Not met by the browser app, so untested: no sealed backup in the browser carries the protocols, and each reload makes a new creator key. Waits on gap (3)** |
| `REQ-NPPS-43` (d) | `shapeLibrary.test.ts` | Not React-only (the Compose `PulseShapesScreen` is the successor). ~~**Untested now.** A gap~~ **Tested again: `PulseShapeBackupTest`** |
| `REQ-NPPS-43` (e) | `shapeLibrary.test.ts` | Not React-only (the Compose `PulseShapesScreen` is the successor). ~~**Untested now.** A gap~~ **Tested again: `PulseShapePickerTest`. Not met until then: the apps validated a protocol without the shapes, so one naming a shape defined nowhere passed** |
| `REQ-SW03-18` (d) | `sealedFile.test.ts` | Not React-only in intent: the principal's 2026-11-30 ruling on sealed files. **Untested now, and the Compose apps write plain `.npps`.** A decision for the principal |
| `REQ-SW03-39` (a) | `pageHardening.test.ts` | Kept and rescoped to the Compose page. ~~**Untested now.** A gap~~ **Checked again from 2026-12-10, on every page of the built distribution, by `scripts/check-web-page-policy.ts` in android-ci** |
| `REQ-SW03-39` (b) | `pageHardening.test.ts` | Kept and rescoped to the Compose page. ~~**Untested now.** A gap~~ **Not met from 2026-12-06: the Compose page carried no referrer rule. Restored 2026-12-10, and checked as (a) is** |
| `REQ-SW03-39` (c) | `pageHardening.test.ts` | Retired in place (the Vite dev server is deleted) |
| `SWR-UI-01` (b) | `ParamInputs.test.ts`, `paramBounds.test.ts` | Retired in place (the React `ParamInputs` controls are deleted); the Compose editors keep no such rule, a gap |
| `SWR-UI-01` (c) | `ParamInputs.test.ts` | Retired in place (the React `ParamInputs` controls are deleted); the Compose editors keep no such rule, a gap |
| `SWR-UI-01` (d) | `ParamInputs.test.ts`, `paramBounds.test.ts` | Retired in place (the React `ParamInputs` controls are deleted); the Compose editors keep no such rule, a gap |
| `SWR-UI-01` (e) | `ParamInputs.test.ts` | Retired in place (the React `ParamInputs` controls are deleted); the Compose editors keep no such rule, a gap |

Everything else the React tests verified is still verified: `REQ-AUDIO-19` (a), `REQ-AUDIO-20` (a), `SWR-UI-01` (a) and (f) and `SWR-UI-02` (a) and (b) by the moved `common/lib/appBounds.test.ts`, and the rest by Kotlin, Rust or C tests or by tests that moved.

**§4, the documents.** `NP-SW-001` (the rows above), `NP-NPPS-REF-001` (the two rows that lost their test, and the test paths that moved), `NP-SW-CI-001` (the renamed job), `NP-FW-HUB-001`, `NP-COND-LINK-001`, `NP-SES-PWR-001`, `NP-REG-UPG-001` and `NP-FW-MMSOCK-001` (paths of the moved compiler), `docs/reference/engineering-rules.md` and `docs/reference/localization.md` (the test runner and the locale plugin), the handbook and the browser device-run runbook. Studies and analyses that quote `app/web` paths (`NP-HW-HEXTILE-001`, `NP-PWRSRC-001`, `NP-FEAS-PBMCH-001`, the privacy analyses) record what was reviewed and are left alone.

**The gate that was not met.** The browser app is the Compose build for [WebAssembly](../GLOSSARY.md#webassembly) (`app/NeurOneUI/web`). Its Web [Bluetooth](../GLOSSARY.md#bluetooth) path has only been checked against a mocked `navigator.bluetooth` (`OI-UI-KMP-03`), and no installed browser run against a real hub has been done (`OI-UI-KMP-06`). The instruction waived the device-run gate; it was not met.

**The gaps the retirement leaves** (also in `OI-UI-KMP-05`): (1) the protocol menu shows no 'unsupported' lines with reasons; (2) which module is fitted in each socket, and zone coverage by modality; (3) **a decision for the principal:** the Compose apps' *Save my protocols* writes plain `.npps` text, so the sealed file of `OI-PRIV-79` option A (`REQ-SW03-18` (d)) does not reach them; (4) ~~the Compose page's [Content-Security-Policy](../GLOSSARY.md#csp) and no-referrer rule have no test~~ done: a CI gate checks them on the built pages; (5) ~~`REQ-NPPS-34` and `REQ-NPPS-43` have no test against the Compose app~~ done, except `REQ-NPPS-43` (c), which the browser app does not meet and which waits on (3); (6) `SWR-UI-01` (b) to (e) are retired and the Compose editors keep no such rule. (7) Reading a creator's key code from a camera picture (`REQ-NPPS-44` (d) and (e), `OI-AUDIOHW-19`, merged to the React app on 2026-12-06, one day before its deletion) is gone with the React screen; the core's `qrDecode` stays and no Compose screen calls it.

**Still open under `OI-UI-KMP-05`:** the gaps above. All three platform UIs are retired.
