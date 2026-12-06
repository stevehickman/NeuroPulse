date: 2026-12-06
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to; NP-SOUP-RUST-001 from → to}: a creator's key code is read from a camera picture in the core (`REQ-NPPS-44`, `OI-AUDIOHW-19`); `rqrr` and six crates join the core's crates.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-44`: the core's `qrDecode` reads a creator's key code from one camera picture, and a scan only fills the trusted-keys field (64 hexadecimal digits only; nothing is trusted by it).**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2, §5, §6.2, §7: `rqrr` 0.11.0 (MIT OR Apache-2.0) and its six crates join the core for reading a creator's key code; 69 crates (was 62). `cargo audit` (1,617 advisories) reports no advisory for any of them.**
## LOG
text: **{date} — `OI-AUDIOHW-19`: a creator's key code is read with a camera (`REQ-NPPS-44`).** Built: the core's `qrDecode` (the `rqrr` crate; a picture of at most 2,000,000 pixels, `UC-257`) and `NPQrCode.decode`; on the web, a "Scan a key code" button on the trusted-keys section that opens the camera, reads frames about five times a second, and on a text of 64 hexadecimal digits fills the key field and stops the camera. A scan trusts nothing: the fingerprint is shown and the person still names and adds the key. Not built: the camera on Android and desktop (Compose Multiplatform has no camera; `NPQrCode.decode` is ready for one). The Kotlin changes were not compiled locally, and the web camera view was not run in a browser or against a real screen; the core's reading was tested only on pictures of its own codes.
