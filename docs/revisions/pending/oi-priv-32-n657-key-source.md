## DHF
author: NeurOne Firmware Engineering
text: **{NP-REG-UPG-001 from → to}, {NP-SOUP-RUST-001 from → to}: the RPMB key source for the STM32N657 (SAES under the DHUK, sealed by an HDPL raise) is written and host-tested, REQ-RPMBK-09 to -11; no image links it until the bootloader is ported, so the device still refuses every image (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).**
## NP-REG-UPG-001
author: NeurOne Firmware Engineering
text: **§7.10: REQ-RPMBK-09 to -11 added (the key derived in the STM32N657's SAES under the DHUK at one HDPL and sealed before the application; refusal of an unusable hardware key, with no fallback key; a key that no longer matches is never reprogrammed). REQ-RPMBK-07 generalised to a hidden hardware key; REQ-RPMBK-08 marked superseded, to be retired with the bootloader's port. The factory step burns no fuse for the key. Host-tested, in no image.**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2b: the RPMB key derivation's block operation is the STM32N657's SAES under its DHUK, in place of the RT1062's DCP. No crate changed (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).**
