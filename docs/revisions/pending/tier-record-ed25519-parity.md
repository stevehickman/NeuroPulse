## DHF
author: NeurOne Software Engineering
text: **{NP-SOUP-RUST-001 from → to} and {NP-REG-UPG-001 from → to}: the Rust tier-record check is no longer said to give the safety MCU's verdict in every case.** `common/npps-core/src/tier_record.rs` now refuses every small-order authority key, as the MCU does. Its signature check stays stricter than the MCU's cofactored one, in two cases that no genuine record is in. `OI-UPG-10` raised. No firmware changed.

## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **The ed25519-dalek row corrected; no new crate and no version change.** It said that `tier_record.rs` uses the plain `verify` to give the verdict the safety MCU's Monocypher check gives. That was false twice: the plain `verify` accepts a small-order public key, which the MCU refuses, and it is not cofactored, which Monocypher's check is. The code now refuses a small-order key before it verifies. The difference left is on the refusing side and is `OI-UPG-10` (NP-REG-UPG-001).

## NP-REG-UPG-001
author: NeurOne Software Engineering
text: **§7.9: what the host verifier's verdict is, corrected, and `OI-UPG-10` raised.** The section said that `tier_record.rs` gives the safety MCU's verdict. It gives it on every genuine record, and is stricter on two kinds of signature that no genuine record carries. It now refuses every small-order authority key the MCU refuses. No requirement changed, and no firmware changed.
## OPEN OI-UPG-10
after: 1cb6d337a9af0be6 1
before: fa54ce310dab356f 1
text: - [ ] **`OI-UPG-10` (raised 2026-12-26, found 2026-12-12 while checking the "cofactorless" wording; `NP-REG-UPG-001` §7.9; Firmware and Security) — the Rust tier-record check is stricter than the safety MCU's.** The MCU's Monocypher check is cofactored; `verify_record` in `common/npps-core/src/tier_record.rs` is not. The MCU accepts, and Rust refuses, a record whose R carries a small-order component or a non-canonical encoding. No genuine record is in either case, and making one takes the authority's private key or an authority key with a small-order component. It fails closed: Rust never accepts what the MCU refuses, and the MCU's own check gates the T2 lines. **To decide:** accept the difference as permanent, or make the two checks the same (a hand-written cofactored check in Rust, or a stricter check in the Class C firmware). Decide before `OI-UPG-08` puts an authority key in force.
