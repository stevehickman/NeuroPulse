## DHF
author: NeurOne Firmware Engineering
text: **{NP-REG-UPG-001 from → to}: OI-PRIV-32 (NP-PRIV-ANALYSIS-004), GitHub #960: the i.MX RT1062 DCP driver for the RPMB key is built (REQ-RPMBK-08, np_dcp.c): one AES-128 block under the OTP key, the key mux moved to SW_GP2 and locked back to the SNVS master key, with a host test against a register model. Not called yet: np_rpmb_key_get() stays the failing stub.**
## NP-REG-UPG-001
author: NeurOne Firmware Engineering
text: **§7.10: new REQ-RPMBK-08, the DCP primitive under the RPMB key derivation (one block under the OTP key; refuses and wipes on any fault, resetting the engine on a timeout; selects SW_GP2 only on an unlocked mux; locks back to the SNVS master key and reads it back); the not-built list now names only the OCOTP side. Built and host-tested, not called; the mux lock's persistence, the DCP's reach into OCRAM2 and SW_GP2's bit order are unchecked on silicon.**
