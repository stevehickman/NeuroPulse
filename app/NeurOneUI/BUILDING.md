# Building an installable NeurOne app, per platform

**Audience: software developers.** How to produce an installable build of the shared app (Compose Multiplatform: `:shared`,
`:desktop`, `:web`, `iosApp`, and Android in `app/android`) without a store account. **Installing a build is a different job,
done by warranty owners and users, and is in `docs/external-facing/install-guide.md`**; this file does not tell anyone how to install.

**Every build here is a test build.** None is signed with a NeurOne identity, none is notarised, and none may be handed
to a person who is not testing (the install guide says the same to them). No signing key, certificate, provisioning profile or store credential is in this
repository, and none may be added: a human supplies each one at the step marked **(human supplies)**.

## At a glance

| Platform | CI artifact (Actions run → Artifacts) | One local command (from `app/android`) | Needs | Signed? |
|----------|----------------------------------------|----------------------------------------|-------|---------|
| Android | `neurone-android-debug-apk` (`android-ci.yml`) | `gradle :app:assembleDebug` | JDK 17, Android SDK 36, NDK 27.2.12479018, Rust + `cargo-ndk`, bun | Debug-signed by the Android toolchain's debug key only |
| macOS (Apple Silicon) | `neurone-desktop-macos-arm64` (`desktop-package.yml`) | `gradle :desktop:packageDmg` | a Mac, JDK 17+, Rust, bun | **No** |
| Windows x64 | `neurone-desktop-windows-x64` (`desktop-package.yml`) | `gradle :desktop:packageMsi` | a Windows PC, JDK 17+, WiX Toolset 3, Rust, bun | **No** |
| Linux x64 (development) | **none** (not built in CI, see Linux below) | `gradle :desktop:run`, or `gradle :desktop:packageDeb` | JDK 17+, Rust, bun, `libdbus-1-dev`, `pkg-config` | No |
| Browser | `neurone-web-wasm-dist` (`android-ci.yml`) | `gradle :web:wasmJsBrowserDistribution` | JDK 17, Rust (wasm32 target), bun, Node/yarn downloaded by Gradle | n/a (static files) |
| iOS simulator | `neurone-ios-simulator-app` (`kotlin-ios-ci.yml`) | `xcodegen generate` then `xcodebuild … -sdk iphonesimulator` (below) | a Mac, Xcode 16.4, XcodeGen | No (simulator builds need none) |
| iOS device | **none** | the same, with a Team ID | an Apple Developer team **and the App ID `life.neurone.app`** | **Blocked**: see iOS below |

Every Gradle command is run from `app/android` (the one Gradle build for all modules). Every one needs `bun` and `cargo`
on `PATH`: the build generates the locale resources (`bun scripts/sync-locales.ts`) and compiles the NPPS core
(`common/npps-core`, Rust, §22).

Output of a CI run is on the run's page, under **Artifacts**. A browser download of an artifact is a zip; unzip it first.
An artifact is kept for the repository's retention period (GitHub's default is 90 days) and then is gone: rebuild it from
the commit.

## What is the build id?

The device-run runbooks ask the tester to record a build id; say it when you hand a build over. Use the commit: `git rev-parse --short HEAD` for a local build, or the
**Head SHA** shown on the CI run's page for a downloaded artifact. The app's own version strings are `0.1.0` (Android and iOS)
and `1.0.0` (desktop packages) and do not change per commit, so they are not a build id.

## Android

**CI.** `android-ci.yml` builds `:app:assembleDebug` and checks the APK carries the NPPS core for all four ABIs
(`arm64-v8a`, `armeabi-v7a`, `x86_64`, `x86`). The same APK is uploaded as `neurone-android-debug-apk`.

**Local.**

```bash
cd app/android
export ANDROID_HOME=…            # SDK with platforms;android-36 and build-tools;35.0.0
sdkmanager "ndk;27.2.12479018"
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/27.2.12479018"
rustup target add aarch64-linux-android armv7-linux-androideabi x86_64-linux-android i686-linux-android
cargo install cargo-ndk --locked
gradle :app:assembleDebug
# → app/android/app/build/outputs/apk/debug/app-debug.apk
```

The APK is debug-signed with the SDK's debug key, which is generated on the machine that built it, so an APK built on one machine
cannot update one built on another. Installing it: `docs/external-facing/install-guide.md`.

**A release bundle is not buildable, on purpose.** `:app:bundleRelease` and `:app:assembleRelease` depend on
`checkReleaseFleetPins` (`scripts/check-release-pins.ts --release`, `REQ-SHDR-04`), which refuses the placeholder fleet
certificate pins and an empty gateway key. A release built with them would look fine and upload no SHDR record, ever. Do
not bypass it for a test build: use the debug APK. The release build also has no signing configuration in the repository,
so a signed bundle needs the upload key **(human supplies: the Play Console account holder, outside the repository)**, and
the real fleet pins, which do not exist yet (`REQ-SHDR-04`, `scripts/check-release-pins.ts`). Blocker owner: the principal.

## macOS

**CI.** `desktop-package.yml`, leg `macOS arm64`, runs `gradle :desktop:packageDmg`, checks that
`libneurone_npps_jni.dylib` and `libneurone_btle_jni.dylib` are staged for `macos-arm64`, and uploads
`app/NeurOneUI/desktop/build/compose/binaries/main/dmg/NeurOne-1.0.0.dmg` as `neurone-desktop-macos-arm64`.
Intel Macs are not built (retired, `OI-UI-KMP-02`).

**Local.** `cd app/android && gradle :desktop:packageDmg` on an Apple Silicon Mac.

The DMG is neither Developer-ID-signed nor notarised (installing it: `docs/external-facing/install-guide.md`). Signing and notarisation need an Apple Developer ID and a notary credential **(human supplies: the Apple
Developer account holder)** and are not set up (`OI-UI-KMP-12`).

## Windows

**CI.** `desktop-package.yml`, leg `Windows x64`, runs `gradle :desktop:packageMsi`, checks `neurone_npps_jni.dll` and
`neurone_btle_jni.dll` are staged for `windows-x64`, and uploads `…/binaries/main/msi/NeurOne-1.0.0.msi` as
`neurone-desktop-windows-x64`.

**Local.** On Windows 10 or 11 x64, with WiX Toolset 3 on `PATH` (jpackage needs it for an MSI): `cd app\android` then
`gradle :desktop:packageMsi`.

The MSI is not Authenticode-signed (installing it: `docs/external-facing/install-guide.md`). Signing needs a code-signing certificate **(human supplies)** and is not set up.

## Linux (development only)

The desktop module runs on Linux for development, and the same `:desktop` code is what is packaged elsewhere.
`sudo apt-get install libdbus-1-dev pkg-config` (btleplug talks to BlueZ), then `gradle :desktop:run`, or
`gradle :desktop:packageDeb` for a `.deb`. Linux is not a shipping platform and **no CI job packages it**: `android-ci.yml` already builds and tests `:desktop` on
Ubuntu, and a `.deb` leg would be a new unverified job (`packageDeb` was not run where this was written either: that machine
had no `libdbus-1-dev`). Nothing here is a release commitment, and a Linux run does not stand in for a macOS or Windows run (`NP-APP-PRESENCE-001` §5: Linux uses the passphrase fallback, the
same as macOS and Windows).

## Browser

**Build.**

```bash
cd app/android
gradle :web:wasmJsBrowserDistribution
# → app/NeurOneUI/web/build/dist/wasmJs/productionExecutable/   (index.html, neurone-web.js, the .wasm files, neurone-web.css)
```

CI uploads that folder as `neurone-web-wasm-dist` from `android-ci.yml`. Gradle downloads Node and yarn itself on first use,
so the build host needs network access to GitHub's release assets. **Not run on the machine that wrote this document**
(that network refused the yarn download). CI's step was soft-fail until its first green run was seen; it is strict since 2026-12-08,
after all 14 runs on `main` that reached it had passed.

This is the shared `:web` build, the only browser app (the React app that was in `app/web` is retired, OI-UI-KMP-05).

**Hosting requirements (what whoever serves the bundle must provide; Web Bluetooth sets them).**

- **A secure context.** Web Bluetooth exists only on `https://` pages and on `http://localhost` / `http://127.0.0.1`. Opening
  `index.html` from `file://` does not work. For a local check, `python3 -m http.server 8080` in the dist folder and
  `http://localhost:8080`. Anything reachable from another device needs real HTTPS with a certificate the browser trusts
  **(human supplies the host and certificate)**; `http://<lan-ip>:8080` is not a secure context and has no Bluetooth and no camera.
- **The camera and Bluetooth left on**, if the host sends a `Permissions-Policy` header: `camera=(self), bluetooth=(self)`. The camera reads a
  colleague's key code (`REQ-NPPS-44` (j)); without it the key is typed.
- **A supported browser** is the reader's concern: see the install guide.
- **`.wasm` served as `application/wasm`.** Python's `http.server`, `serve` and every common host do. A host that serves it
  as `text/plain` fails to compile the module.
- **The page's own Content-Security-Policy** (a `<meta>` in `index.html`) allows only same-origin script, WebAssembly and
  fonts, and `connect-src 'self'`: serve everything from one origin, with no CDN or inline script. A host that sends its own
  CSP header must not be stricter than that or the page will not start. Also send `frame-ancestors 'none'` as a header (the
  meta cannot), as the comment in `index.html` asks.
- The chooser must be opened from a click, so the first scan is a button press, not automatic.

The browser keeps nothing at rest (`holdsStateInMemoryOnly`, `OI-PRES-08`): a reload is a fresh start. That is by design, and
the runbook treats it so.

## iOS

**Without an Apple account: the simulator.** `kotlin-ios-ci.yml` builds `iosApp` for the simulator with code signing off,
and launches it once as a smoke test. It also uploads the built app as `neurone-ios-simulator-app` (a zip of
`NeurOneUI.app`, arm64 simulator; GitHub wraps it in a second zip). Running it: `docs/external-facing/install-guide.md`.

To build it yourself: `brew install xcodegen`, then

```bash
cd app/NeurOneUI/iosApp
xcodegen generate --spec project.yml
xcodebuild build -project NeurOneUI.xcodeproj -scheme NeurOneUI -sdk iphonesimulator \
  -destination 'generic/platform=iOS Simulator' -derivedDataPath build/dd \
  ARCHS=arm64 ONLY_ACTIVE_ARCH=NO CODE_SIGNING_ALLOWED=NO
```

(Apple Silicon Macs only: the Kotlin framework has no x86_64 simulator target.) The simulator has no Secure Enclave, no real
Face ID, no background scheduler and no radio, so it proves launch and layout and nothing about the presence gate or the hub.

**On a real iPhone: blocked.** What is missing, and who supplies it:

| Missing | Why it matters | Owner |
|---------|----------------|-------|
| The **App ID `life.neurone.app`** registered in an Apple Developer team, with HealthKit left off | The bundle id is pinned in `project.yml`. Without the ID a device build cannot be provisioned under that id | the Apple Developer account holder; question 5 of `docs/human-input/oi-ui-kmp-05-swift-app-retirement-plan.md`, still open |
| A **provisioning profile** and a **Team ID** | Xcode signs with them. The repository holds neither (`Signing.xcconfig` only includes the git-ignored `Signing.local.xcconfig`) | the same person; **(human supplies)** the Team ID in `Signing.local.xcconfig` (copy `Signing.local.xcconfig.example`) |
| An **App Store Connect record**, an upload and a TestFlight group | TestFlight and any install by a person who does not hold the Mac | the same person |

Until those exist, a device test is possible only by a person who edits the bundle id in `project.yml` **for their own test
build** to one their own Apple team can register, and sets their own Team ID. That is what the OI-PRES-07 runbook already
allows. It is not a build to pass on. A free personal team can usually sign for a device, with a short profile lifetime and
some capabilities unavailable; this is general knowledge, **not checked here**, and the runbook records what the tester sees.

**An unsigned device archive is deliberately not built.** `xcodebuild archive -sdk iphoneos CODE_SIGNING_ALLOWED=NO` would
need the Kotlin `iosArm64` framework through `embedAndSignAppleFrameworkForXcode`, which no CI job builds today (CI links the
simulator arm64 framework only). Adding it to `kotlin-ios-ci.yml` would be an unverified step in a required check, and the
archive could not be installed anyway without re-signing by someone who holds a certificate. The first attempt is a local
Mac command by the person with the Team ID.

## The user documents ship in every package

Every package carries the user documents (`docs/external-facing/` and the controlled documents its README links, whatever their status):
`scripts/stage-user-docs.ts` collects them, the root Gradle task `stageUserDocs` runs it, and each target ships the result as a
`user-docs` folder: Android `assets/user-docs/` (`:app`), desktop `<app resources>/common/user-docs/` (`:desktop:stageUserDocsForPackage`),
the browser's site root (`:web`), and iOS a folder reference in `iosApp/project.yml` fed by a pre-build script. **A new platform target must
ship it too**, and CI checks it per platform (`android-ci.yml`, `desktop-package.yml`, `kotlin-ios-ci.yml`). The iOS part could not be run
where this was written (no macOS), so its first CI run is the first check of it.

## Related

Installing: `docs/external-facing/install-guide.md`. Device-run runbooks (testers): `docs/external-facing/README.md`.
