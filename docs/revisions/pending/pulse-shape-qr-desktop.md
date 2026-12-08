date: 2026-12-08
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to; NP-SOUP-KOTLIN-001 from → to}: the desktop app reads a colleague's creator key code with the computer's camera (`REQ-NPPS-44` (h); `OI-AUDIOHW-19`); openpnp-capture-java joins the app's libraries.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-44` (h): the desktop scanner opens the computer's camera only while the scan view is on screen, reads at most five frames a second as brightness through the core, keeps none, closes the camera when the view leaves and reports a missing or failing camera as unavailable.**
## NP-SOUP-KOTLIN-001
author: NeurOne Software Engineering
text: **§2, §6.2: `org.openpnp:openpnp-capture-java` 0.0.28-0 (MIT, with JNA 5.13.0) joins `:desktop` for the key-code scan. Its resolved set is not yet in §5 and the lock files are not regenerated (not resolvable in the sandbox).**
## LOG
text: **{date} — `OI-AUDIOHW-19`: the desktop app reads a creator key code with the computer's camera (`REQ-NPPS-44` (h)).** Built: `DesktopQrScanner` (openpnp-capture-java opens the first camera, a frame in about five is converted to brightness and read through `NPQrCode.decode`, the camera closed when the view leaves; no camera or a failing one is reported as unavailable), wired as `DesktopPlatformServices.qrScanner`, and `NSCameraUsageDescription` in the macOS installer's Info.plist. `UC-268` registers the read gap and the failure count. Not built: the iOS camera, a hardened-runtime camera entitlement (the installer signs nothing yet), and a refusal by the person cannot be told from a missing camera on this host. Not verified: the Kotlin was not compiled here (the compiler could not be fetched in the sandbox), the new library's resolved set and the lock files were not regenerated, and nothing was run with a camera on any system.
