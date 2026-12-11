## DHF
author: NeurOne Software Engineering
text: **{NP-SIM-FW-001 from → to}, {NP-SOUP-RUST-001 from → to}: stages 1 and 2 of the `OI-SIMFW-71` secure channel are built in the shared core, prototype grade (`hub_pairing.rs`; `REQ-SIMFW-40` to `REQ-SIMFW-42`, `UC-349`), and the Noise crates for stage 3 are checked against the SOUP rules (design question 6: `snow` and `clatter` pass).**
## NP-SIM-FW-001
author: NeurOne Software Engineering
text: **§5 `REQ-SIMFW-40` to `REQ-SIMFW-42`; §7 `OI-SIMFW-71`; new §38: the hub pairing (SPAKE2 on the printed code, 8 digits with trivial codes refused, the app checking the hub's proof first, the hub counting every attempt it answers and refusing at ten, `UC-349`) and the key exchange that hands the hub's table the app's entry and the app the hub's key and the table's answer, built in `common/npps-core` only and prototype grade (design question 4); the module checked to build `no_std` for the hub's target; the Noise crates checked for stage 3 (question 6: `snow` 0.10.3 and `clatter` 2.3.0 pass, `noise-protocol` fails), so the question does not return to the principal. No hub build, app flow or wire path runs it, and no payload is encrypted yet.**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2, §7: `spake2`, `hkdf`, `hmac`, `sha2`, `aes-gcm`, `zeroize` and `rand_core` gain a use in the hub pairing (`hub_pairing.rs`, `OI-SIMFW-71`), with no new crate and no version change; the hub pairing is marked prototype grade (the principal, 2026-11-13, design question 4), and `spake2`'s key schedule (draft-10, not RFC 9382) and its unwiped password are recorded.**
