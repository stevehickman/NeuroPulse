# NeurOne UI — one codebase for every platform

The app's screens and flow logic, written once in Compose Multiplatform and compiled for Android, iOS,
macOS, Windows and the web. The goal is that a behaviour difference between platforms can only come from
the few lines that talk to the operating system, never from a screen.

```
app/NeurOneUI/
  shared/    :shared   commonMain = every screen, the composition root (AppServices), the PlatformServices seam
  desktop/   :desktop  macOS + Windows (+ Linux) host: a window, file storage        (JVM)
  web/       :web      browser host: a canvas, localStorage                           (wasmJs)
  iosApp/              iOS host: a SwiftUI shell around one Kotlin view controller   (XcodeGen)
```

Android's host is `app/android/app` (an activity and the Android services); it depends on `:shared`. All five
modules are in the one Gradle build rooted at `app/android` (`settings.gradle.kts`), which is why the build
lives under `android/` while the code does not. `:core` (`common/core`) is the rules and stores, also
multiplatform, and `:shared` depends on it.

## Where a platform may differ

| What | Where | Why it cannot be common |
|------|-------|-------------------------|
| Storage, Bluetooth (btleplug on desktop), camera, runtime permissions, analytics vendor | `PlatformServices` (`shared/.../PlatformServices.kt`), one implementation per host | each is an operating-system API |
| Secure random, Ed25519 verify | `expect`/`actual` in `:core` (`life.neurone.core.platform`) | each is a platform crypto API |
| The NPPS core binding | `NppsBackend` in `:core` | the Rust core is reached by JNI, the C ABI or WebAssembly |
| Look and feel | Material 3 renders per platform | allowed by the brief; not a functional difference |

Anything else that differs between platforms is a defect. To add a platform capability, add a member to
`PlatformServices` only when no common implementation exists, and add its implementation to every host in the
same change. The build holds you to that (`REQ-SW03-88`): hosts implement `HostPlatformServices`, which has no
defaults, so a host that says nothing about a member does not compile. One that has nothing to supply says `null`
with the reason beside it, and has a row in the next table.

### What each host has, where they differ

Everything not in this table works the same everywhere.

| What the person can do | Android | iOS | macOS, Windows | Browser | Why it differs |
|---|---|---|---|---|---|
| Keep their data between runs, sealed; recordings, history, erase of the device | yes | yes | yes | no: a reload is a fresh start | the browser has no keystore, and any script on the page reads its storage (`REQ-SW03-18` (b), `OI-PRES-08`) |
| Update the hub's firmware | built; no release carries an image yet | as Android | **not yet** | **not yet** | how an image reaches a computer or a page is not decided (`OI-OTA-01`) |
| Back up to a folder they choose | yes | one fixed folder, shown in Files | yes | a file they download | iOS has no folder chooser built; a page has no folder |
| Back up automatically | yes | yes | yes, while the app is in the tray | no | a closed page does not run |
| Back up to a cloud account | yes | yes | yes | no | the browser has no network transport (`REQ-SW03-25` (e)); a provider also needs its registration in the build |
| Move straight to another device over Wi-Fi | yes | yes | yes | no | a page has no sockets |
| Get consumable reminders as notifications | yes | yes | yes, while the app is in the tray | no: the Consumables screen lists them | a closed page does not run |
| Send helmet reports and analytics, with consent | yes | yes | yes | no | a page cannot pin a certificate (`REQ-SHDR-04`) |
| Go back to the last helmet when several are near, and forget it | no: the first one found | no: the first one found | yes | the person picks it in the browser's chooser | only `DesktopBleCentral` keeps the last helmet's ID (`OI-UI-KMP-03`) |
| Start the app at sign-in | no | no | yes | no | a computer's convention |
| Keep the screen on while a direct move, a clear or an erase runs | yes | yes | no | no | a phone that goes dark drops the link, or stands still in the middle of an overwrite; a computer whose display goes dark does neither, though one that sleeps still does; the browser has no direct move and no files to overwrite (`SWR-MG-06`, `SWR-MG-10`, `SWR-MG-17`) |
| Keep private screens out of screenshots | yes | the app switcher only | no | no | only Android gives an app the switch (`REQ-SW03-36`) |

## Run it

```bash
cd app/android
gradle :desktop:run                              # desktop window (builds the NPPS native library first)
gradle :web:wasmJsBrowserDevelopmentRun          # browser
gradle :shared:desktopTest                       # the cross-platform flow, headless
gradle :shared:desktopTest --tests "*EegLiveScreen*" -PeegScreenshots=/some/folder   # and pictures of the live EEG screen, over a pretend kit
gradle :core:wasmJsNodeTest                      # the NPPS core through the WebAssembly binding, under Node
gradle :core:jvmTest                             # the rules
gradle :app:assembleDebug                        # Android (SDK + NDK)
xcodegen generate --spec app/NeurOneUI/iosApp/project.yml   # iOS (Xcode)
```

## Install it and run it on a device

`BUILDING.md` (for developers) says how to produce an installable build per platform: the CI artifact name or one Gradle or Xcode
command, the hosting requirements of the browser build, and what iOS needs from an Apple account. **Installing** a build is a
different job, for warranty owners and users: `docs/external-facing/install-guide.md` (the unsigned-installer steps for Gatekeeper and
SmartScreen are there). The device-run runbooks (`OI-UI-KMP-06`, for testers) are in `docs/external-facing/`:
[shared steps](../../docs/external-facing/oi-ui-kmp-06-device-run-common.md) ·
[Android](../../docs/external-facing/oi-ui-kmp-06-device-run-android.md) ·
[iOS](../../docs/external-facing/oi-ui-kmp-06-device-run-ios.md) ·
[macOS](../../docs/external-facing/oi-ui-kmp-06-device-run-macos.md) ·
[Windows](../../docs/external-facing/oi-ui-kmp-06-device-run-windows.md) ·
[browser](../../docs/external-facing/oi-ui-kmp-06-device-run-web.md). None has been run on a device yet.

## What is shared today, and what is not

**Every screen is shared, and identical on every platform:** the onboarding gates (age gate → biometric release →
research consent), the five tabs (Session with the protocol menu and editors, History, Consumables, Privacy with the
consent dashboard and research portal, Settings with firmware, device setup, profiles and dosage limits), the
composition root, the hub link (`BleCentral`, `NeurOneGattManager`), and every string. There is no per-host
override: a host differs only through `PlatformServices` and the `expect`/`actual` set in `:core`. The Android
activity, the desktop window, the browser page and the iOS view controller each only host `NeurOneApp`.

What is left is not screens but wiring on some targets, below, and retiring the old platform UIs (`OI-UI-KMP-05`).

**Not yet wired on every target** (open items in `docs/status/pending-decisions.md`):

- `OI-UI-KMP-01` — the NPPS core binding. Done for the browser (WebAssembly, loaded by `:web` before it
  composes; parity-tested under Node; the protocol menu lists the library in a real browser) and written for Apple
  (cinterop over `common/npps-ffi`; its parity run needs macOS). The validator's locale keys resolve through
  `InstallValidationText` on every host.
- `OI-UI-KMP-07` — protocol signing. Every host signs: Android and desktop with the JDK's Ed25519, iOS and the browser
  with the common `Ed25519ProtocolSigner` (pinned to RFC 8032 and, on the JVM, to the JDK). Android, iOS and
  the desktop keep one key per installation (`REQ-SW03-73`, built 2026-12-11; this was `OI-AND-SIGN-01`). The browser has
  no keystore and still signs with a key drawn for that run.
- `OI-UI-KMP-08` — plurals. Compose Multiplatform 1.7 has no plural resources, so `sync-locales --compose-res`
  writes each family as flat `_one` / `_other` strings and `pluralString` picks one. That is right while every
  locale's text is English; real Arabic or Russian plural forms need a category rule there.
- `OI-UI-KMP-02` — closed: an installed app loads both native libraries on macOS arm64 and Windows x64. `:desktop:stageNativeLibs` copies the host build of the NPPS
  and Bluetooth JNI libraries into the app resources for its OS and architecture, and `NativeLibrary` loads them from there;
  `desktop-package.yml` builds the installers on macOS arm64 (Apple Silicon) and Windows x64 runners, installs each and runs the
  installed launcher with `--check-native` (`NativeSelfCheck.kt`). The installed app's protocol menu and hub link, checked by a person,
  are `OI-UI-KMP-06`; signing and notarisation are `OI-UI-KMP-12`.
- `OI-UI-KMP-03` — Bluetooth. Android is wired. The browser uses Web Bluetooth (`WebBleCentral`, verified against a
  mocked `navigator.bluetooth`, not a real hub), iOS uses CoreBluetooth (`IosBleCentral`, unbuilt), and macOS /
  Windows use btleplug through JNI (`DesktopBleCentral` over `common/btle-jni`; built and tested on Linux only,
  no radio run). Desktop remembers the last hub and raises `pairingRequired` on a refused serial read; whether Windows pairs on its own is unverified, and the SOUP anomaly evaluation (`NP-SOUP-BTLE-001`) is open; see the open item.
- `OI-UI-KMP-04` — Ed25519 study-descriptor verification exists on the JVM only; other targets answer
  "cannot check", so every study descriptor is refused there (the shipped default everywhere, `OI-CONSENT-07`).
- `OI-UI-KMP-05` — the platform UIs are retired: the SwiftUI app (`app/ios`), the Windows project (`app/windows`) and the React app's UI
  (`app/web`) are deleted, and `:shared` is the only UI. The shared TypeScript the React app also held (the hub-descriptor wrapper
  and its tests) lives in `common/lib`, run from the repository root. macOS and Windows are the desktop app; the browser is `:web`.
- `OI-UI-KMP-06` — iOS and desktop packaging are unbuilt here (no Xcode, DMG/MSI
  tooling or browser); `android-ci.yml` and a macOS runner are the first real builds.
  `kotlin-ios-ci.yml` compiles the Kotlin iOS targets, links the framework, runs the iOS simulator tests of `:core` and
  `:shared` and builds `iosApp`; a smoke step then launches the app on a simulator (launch only, first CI run pending), and nothing has run on a device.
