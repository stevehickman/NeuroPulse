date: 2026-12-06
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to; NP-SOUP-RUST-001 from → to}: a creator's key is shown as a QR code made once in the core (`REQ-NPPS-42`, `OI-AUDIOHW-19`); `qrcodegen` joins the core's crates.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-42`: the core's `qrEncode` makes the QR code of a creator's key, and the shared UI draws the modules it is given.**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2, §5, §6.2, §7: `qrcodegen` 1.8.0 (MIT, no dependencies of its own) joins the core for the QR code of a creator's key; 62 crates (was 61). No RustSec scan was run for it; the OSV scan runs on the lock change.**
## LOG
text: **{date} — `OI-AUDIOHW-19`: a creator's key is shown as a QR code (`REQ-NPPS-42`).** Built: the core's `qrEncode` (the `qrcodegen` crate, error-correction level Medium, `UC-256`), `NPQrCode` and a `QrCodeView` on the pulse shapes screen under the person's own key, carrying the key's 64 hexadecimal digits and nothing else, which the trusted-keys field takes. Reading a code with the camera is not built: a person scans with the phone's own camera and pastes. The Kotlin changes were not compiled locally.
