## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-SW-001 from → to}, {NP-SIM-FW-001 from → to}: the hub refuses a goggles command that asks for Invisible Retinal Light Therapy (IRLT) while IRLT is compiled out, at upload and at dispatch, with a status of its own, `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50, cause `irlt_not_cleared`); it used to ignore the flag. The shared core already refuses to compile IRLT (`NP-NPPS-REF-001` `REQ-NPPS-35`), so this is a second layer (the user, 2026-12-04).**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§8.6, §15 `REQ-FWHUB-22` gains (b) and (c), and `REQ-FWHUB-77` (a): while `NP_IRLT_REGULATORY_CLEARED` is 0, `np_runner_load()` refuses a protocol holding any goggles command whose `irlt_enable` is not zero, whole, and the goggles refuse the command at dispatch, with `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50). The flag used to be ignored and the command run as its other mode. The shared core never signs such a command (`NP-NPPS-REF-001` `REQ-NPPS-35`); this is the layer for a descriptor from any other source (the user, 2026-12-04).**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3 `SWR-UP-02`: the helmet's refusal of a protocol that asks for IRLT while the firmware has it switched off (reason 50) has a cause of its own, `irlt_not_cleared`, and a string in the Compose app (the user, 2026-12-04).**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§25: the reason table gains `NP_HUB_ERR_IRLT_NOT_CLEARED` (−50), the goggles' refusal of IRLT while it is compiled out (`NP-FW-HUB-001` `REQ-FWHUB-22`) (the user, 2026-12-04).**
## LOG
text: **{date} — IRLT: the hub refuses the IRLT flag while IRLT is compiled out, behind the compiler's refusal (the user).** The shared core refuses to compile an IRLT block (`NP-NPPS-REF-001` `REQ-NPPS-35` (a), the principal, 2026-11-30) and the validator gives it as an error, so the protocol menu shows it red and does not offer it (`REQ-NPPS-35` (c), `NP-SW-001` `SWR-TC-05` (a)). The hub ignored the `irlt_enable` byte and ran the command's other mode; it now refuses a descriptor that sets it, from any source, at upload and at dispatch, with `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50, cause `irlt_not_cleared`) (`NP-FW-HUB-001` `REQ-FWHUB-22` (b), (c)). Chosen over sending IRLT as retinal PBM with the flag for the hub to refuse (the user's choice of 2026-12-02, made before the compiler's refusal reached main) and over leaving the hub as it was. The user restated the rule `SWR-TC-05` already holds: the validator says whether a protocol is valid, and what the hardware as configured cannot run is shown grey with its reasons; IRLT is a validator error because no hardware can deliver it yet.
