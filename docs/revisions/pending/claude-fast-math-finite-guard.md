## DHF
author: NeurOne Firmware Engineering
text: **{NP-SIM-FW-001 from → to}, {NP-FW-HUB-001 from → to}: `OI-SIMFW-31` follow-up: the finiteness test is one function that `-ffast-math` cannot fold (`np_float_is_finite`, a `volatile` read of the float's bits), used by the hub, PBM and HRV code; Apple clang had folded the plain bit test.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§7 `OI-SIMFW-31` (closed): the follow-ups are done. Apple clang `-O2 -ffast-math` folds the plain bit test to `true`. The test is now `np_float_is_finite` (`firmware/common/include/np_float_class.h`), which reads the bits back through a `volatile`. The cross-check, the auricular VNS contact check, the cervical pad mask, the module map's calibration check, PBM's EEG frequency map and the HRV pacer's rate checks call it. `sloreta_hdtdcs` has none of these comparisons, and the safety MCU uses no floating point. `np_stim_xcheck_nonfinite_tests` now tests the function itself and fails where a compiler folds it. No bound, tolerance or timing changed.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§8.3.1, §8.4: the finiteness test of the cross-check and of the VNS contact check is `np_float_is_finite`, a `volatile` read of the float's exponent bits that `-ffast-math` cannot fold; a plain bit test can be folded (Apple clang does) (`OI-SIMFW-31`). No requirement or behaviour changes.**
