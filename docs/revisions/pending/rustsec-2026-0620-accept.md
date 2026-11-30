## DHF
author: NeurOne Software Engineering
text: **{NP-SOUP-RUST-001 from → to}: new §6.1b, RUSTSEC-2026-0620 on `curve25519-dalek` 4.1.3 accepted with a recorded reason and an expiry (`common/osv-scanner.toml`, `UC-239`).**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§6.1b: RUSTSEC-2026-0620 (an AVX-512 backend defect in `curve25519-dalek` 1.1.0 to 5.0.0, patched in 5.1.0) is accepted until 2027-02-28 (`UC-239`), because in 4.1.3 that backend compiles only on a nightly compiler and every build here uses the pinned stable toolchain. The acceptance holds only while no build uses nightly or overrides the backend. Not upgraded: 5.x needs `spake2` past 0.4.0, the §6.1a blocker (GitHub #689).**
## LOG
text: **{date} — RUSTSEC-2026-0620 on `curve25519-dalek` 4.1.3 accepted until 2027-02-28 (the principal; `NP-SOUP-RUST-001` §6.1b, `common/osv-scanner.toml`, `UC-239`).** The defect is in the AVX-512 backend, which 4.1.3 compiles only on a nightly compiler; every build here uses the exact stable toolchain in `.github/toolchain.json`. The acceptance holds only while that stays true. The upgrade to 5.1.0 waits on a stable `spake2` past 0.4.0 (GitHub #689).
