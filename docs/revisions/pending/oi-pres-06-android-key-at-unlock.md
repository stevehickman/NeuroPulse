## DHF
author: NeurOne Software Engineering
text: **{NP-APP-PRESENCE-001 from → to}: §6 increment 3, the Android binding makes the data key at the unlock, inside the Keystore window (`OI-PRES-06`).**
## NP-APP-PRESENCE-001
author: NeurOne Software Engineering
text: **§6 increment 3: the Android binding makes and wraps the data key at the unlock when there is none to unwrap (`OI-PRES-06`, found reading the code for the device run, 2026-12-06).** The Keystore window bounds encrypting as well as decrypting, so leaving the key to the first write meant a write more than 15 s after the prompt could not keep it, and a restore after the key was lost could not be written. A Keystore key Android has permanently invalidated is removed so a new one can be made. Not yet run on a device.
