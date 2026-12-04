date: 2026-12-04
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to}: the pulse shape's creator signature, trusted-keys import check, library rules and waveform preview are built in the core (`REQ-NPPS-37`, `REQ-NPPS-38`, `OI-AUDIOHW-19`); the Kotlin models carry a shape.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§7b, §15: a pulse shape may carry `creator_key` and `signature`, and the core signs, verifies and import-checks them (`REQ-NPPS-37`); the library rules (used, delete check, pick check, draft errors, edit clone) and the waveform preview are core operations (`REQ-NPPS-38`).**
## LOG
text: **{date} — `OI-AUDIOHW-19` pulse shape signing, trust and library rules built in the core (`REQ-NPPS-37`, `REQ-NPPS-38`); the Kotlin app models, library store and namespace carry shapes.** Built: Ed25519 creator signature over the figures' hash, fingerprint, import check (unsigned, bad signature and unrenderable refused; trusted or unverified label; key-changed flag), the library rules and the preview samples, in `common/npps-core`; the Kotlin `NPPulseShapeDefinition`, parser and serializer mapping, namespace and a user shape store. Not built: the Compose screens (picker, editor, trusted keys, share and import), the creator key in the platform keystore, the trusted-keys list store, the owner's offering of shapes, the web equivalents of the store, and the audio codec path (`OI-AUDIOHW-14` chooses no codec). The Kotlin changes were not compiled locally.
