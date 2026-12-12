## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to}: the 30 s tDCS ramp minimum is no longer called hardware-enforced, and §4.5 names the DC charge ceiling the safety MCU enforces, 150 mC/cm² per session, where it named the retired 40 µC/cm². The validator, the compiler and the hub enforce the ramp minimum; the safety MCU slope check of OI-SIMFW-27 Q6 B is not built. The same wording is corrected in np_shared_constants.h, np_hd_config.h and the constants and bounds sources. No requirement or behaviour changes.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§4.5 and §12: the tDCS ramp_seconds row, the note under the tdcs example and the ramp keyword no longer call the 30 s minimum hardware-enforced; the validator, the compiler and the hub enforce it, and the safety MCU slope check of OI-SIMFW-27 Q6 B is not built (NP-DT-001 DI-SAFE-07). §4.5 names the DC ceiling the safety MCU enforces, 150 mC/cm² per session per electrode, where it named the retired 40 µC/cm² (OI-CHARGE-05).**
