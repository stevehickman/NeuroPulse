## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: §4.15.2 says Monocypher 4.0.2's crypto_ed25519_check() is cofactored, not cofactorless, so under a public key of order dividing 8 one forged signature verifies every message under each of the fourteen small-order encodings, not only under the identity. The bootloader's refusal of those keys is unchanged.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§4.15.2: crypto_ed25519_check() checks the cofactored equation [8](S·B − H·A − R) = identity (Monocypher 4.0.2, crypto_eddsa_check_equation), so under a key A of order dividing 8 R = S·B verifies every message, under each of the fourteen encodings and not only the identity; it said cofactorless. Checked against the vendored source and by a host run (R the identity, S = 0: 256 random messages verified under each encoding, and a real key refused it). np_signature_key_is_small_order() and its seven entries are unchanged; the same wording is corrected in np_signature.h, np_signature.c and the T11 comment of np_bootloader_app_image_tests.c.**
