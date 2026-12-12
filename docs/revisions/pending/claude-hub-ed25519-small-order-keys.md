## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-FMEA-001 from → to}: every Ed25519 public key of small order is refused, not only the all-zero one. np_ed25519_pubkey_is_small_order() (np_crypto) lists the eight points of order dividing 8 in the fourteen encodings Monocypher's decoder accepts; np_ed25519_verify (the safety MCU's session and tier-record checks: a change to the Class C image, approved by the user on 2026-12-11), the hub's protocol verifier and its pairing table call it. Under such a key Monocypher 4.0.2's cofactored check accepts R = [1]B, S = 1 as a signature of every message.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§2.6, §4.7.3, §4.7.4, §4.8.4; REQ-FWHUB-76 (now (a) and (b)), REQ-FWHUB-94 (f), REQ-FWHUB-96 (d), REQ-FWHUB-102 (o): np_proto_verify_signature() refuses a public key of small order before anything else, and the pairing table refuses one as the admin's signing key at add and at load and never matches one, so a factory reset or a new token forged under the identity 01 00…00, or any of the thirteen other encodings, is refused.**
## NP-FMEA-001
author: NeurOne Systems Engineering
text: **FMEA-M07-02: np_ed25519_verify() refuses every public key of small order, not only the all-zero one, under which Monocypher's check accepts a forged signature of any message (the user approved the change to the Class C image on 2026-12-11); host-tested in np_crypto_tests against Monocypher itself.**
