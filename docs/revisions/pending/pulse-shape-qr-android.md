date: 2026-12-08
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to; NP-SOUP-KOTLIN-001 from → to}: the Android app reads a colleague's creator key code with the camera (`REQ-NPPS-44` (f), (g); `OI-AUDIOHW-19`); CameraX joins the app's libraries.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-44` (f), (g): a camera frame is brought down to at most 640 samples wide before the core reads it, and the Android scanner asks for the camera only when the person taps Scan, keeps no frame and releases the camera when the view leaves.**
## NP-SOUP-KOTLIN-001
author: NeurOne Software Engineering
text: **§2, §6.2, §7: `androidx.camera` (camera-core, camera-camera2, camera-lifecycle, camera-view) 1.4.1 joins `:app` for the key-code scan. Its transitive set is not yet in §5 and the lock files are not regenerated (not resolvable in the sandbox).**
## LOG
text: **{date} — `OI-AUDIOHW-19`: the Android app reads a creator key code with the camera (`REQ-NPPS-44` (f), (g)).** Built: `QrScanner` in the shared UI and `PlatformServices.qrScanner`; `AndroidQrScanner` (CameraX preview and a brightness-plane analyser, the camera permission asked when the person taps Scan, the camera released when the view leaves); `NPQrCode.frameLuma` (a frame is brought down to 640 samples wide) and `NPQrCode.isKeyText`; on the pulse shapes screen a "Scan a key code" button, shown only where the host has a scanner, that fills the trusted-keys field with a text of 64 hexadecimal digits and trusts nothing. `UC-257` gains the 640-wide bound and `UC-258` registers the five-frames-a-second and 1,280-by-720 choices. Not built: the desktop and iOS camera. Not verified: the Kotlin and the Android module were not compiled here (the Kotlin compiler could not be fetched in the sandbox), CameraX's transitive set and the lock files were not regenerated, and nothing was run on a device or against a real screen.
