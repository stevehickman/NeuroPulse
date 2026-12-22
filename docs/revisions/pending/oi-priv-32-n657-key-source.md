## DHF
author: NeurOne Firmware Engineering
text: **{NP-REG-UPG-001 from → to}, {NP-SOUP-RUST-001 from → to}: the RPMB key source is written for the STM32N657 (SAES under the DHUK, sealed by an HDPL raise) and host-tested; REQ-RPMBK-09 to -12 added, REQ-RPMBK-08 retired with the RT1062's DCP driver; not bound to the device, which still refuses every image (OI-PRIV-32 (NP-PRIV-ANALYSIS-004), OI-PRIV-117).**
## NP-REG-UPG-001
author: NeurOne Firmware Engineering
text: **§7.10: REQ-RPMBK-09 to -12 added (the key derived in the STM32N657's SAES under the DHUK at one HDPL and sealed before the application; refusal of an unusable hardware key; the development key path; a key that no longer matches is never reprogrammed). REQ-RPMBK-08 retired in place, its DCP driver removed. REQ-RPMBK-01 and -07 updated. The factory step burns no fuse for the key and needs the part BSEC-closed first. Host-tested, not bound to the device.**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2b: the RPMB key derivation's block operation is the STM32N657's SAES under its DHUK, in place of the RT1062's DCP. No crate changed (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).**
