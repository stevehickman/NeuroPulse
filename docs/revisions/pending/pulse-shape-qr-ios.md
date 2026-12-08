date: 2026-12-08
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to; NP-SOUP-KOTLIN-001 from → to}: the iOS app reads a colleague's creator key code with the camera (`REQ-NPPS-44` (i); `OI-AUDIOHW-19`).**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-44` (i): the iOS scanner asks for the camera when the view appears and never at launch, reports a refusal as such with nothing opened, copies only the brightness plane (at most five frames a second), keeps nothing and stops the camera when the view leaves.**
## NP-SOUP-KOTLIN-001
author: NeurOne Software Engineering
text: **§6.2: the iOS scanner uses the system's AVFoundation, CoreMedia and CoreVideo through Kotlin/Native's bindings; no library is added.**
## LOG
text: **{date} — `OI-AUDIOHW-19`: the iOS app reads a creator key code with the camera (`REQ-NPPS-44` (i)).** Built: `IosQrScanner` (an AVFoundation capture session with a preview layer in the Compose view, the permission asked when the view appears, a refusal reported as denied, the brightness plane of about one frame in five read through `NPQrCode.decode`, the session stopped when the view leaves), wired as `IosPlatformServices.qrScanner`, and `NSCameraUsageDescription` in `Info.plist` and `project.yml`. `UC-262` now also covers the iOS read gap. Not verified: the Kotlin was not compiled here (no Kotlin compiler or Xcode in the sandbox), the Kotlin/Native signatures of the AVFoundation delegate and `UIKitView` were written from memory of the bindings, and nothing was run on a device or the simulator. With this, every host with a camera has a scan.
