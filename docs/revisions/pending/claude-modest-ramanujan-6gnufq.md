## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-NPPS-REF-001 from → to}, {NP-SW-001 from → to}, {NP-SIM-FW-001 from → to}: an `irlt` goggles block is sent as retinal PBM (hub visual mode 2) with the IRLT flag set, not as mode 3 (combined photic and EMDR), and the hub refuses any command that asks for IRLT while IRLT is compiled out, at upload and at dispatch, with a status of its own, `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50, cause `irlt_not_cleared`) (the user, 2026-12-02).**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§8.6, §15 `REQ-FWHUB-22` gains (b) and (c), and `REQ-FWHUB-77` (a): while `NP_IRLT_REGULATORY_CLEARED` is 0, `np_runner_load()` refuses a protocol holding any goggles command whose `irlt_enable` is not zero, whole, and the goggles refuse the command at dispatch, with `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50). The flag used to be ignored and the command run as its other mode. The shipped `09-retinal-health` protocol is refused until IRLT is cleared (the user, 2026-12-02).**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§4.8, §14: new `REQ-NPPS-35`: `binocular`, `emdr`, `retinal_pbm` and `irlt` are sent as hub visual modes 0, 1, 2 and 2, `irlt` always with the IRLT flag set, and no NPPS mode is sent as mode 3 (combined photic and EMDR), which `irlt` used to be. `REQ-NPPS-14` (g) and `REQ-NPPS-18` check the photic zone on `binocular` only, as `irlt` no longer flashes (the user, 2026-12-02).**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3 `SWR-UP-02`: the helmet's refusal of a protocol that asks for IRLT while the firmware has it switched off (reason 50) has a cause of its own, `irlt_not_cleared`, and a string in the Compose app (the user, 2026-12-02).**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§25: the reason table gains `NP_HUB_ERR_IRLT_NOT_CLEARED` (−50), the goggles' refusal of IRLT while it is compiled out (`NP-FW-HUB-001` `REQ-FWHUB-22`) (the user, 2026-12-02).**
## LOG
text: **{date} — IRLT wire encoding DECIDED (the user): an `irlt` goggles block is sent as retinal PBM (hub visual mode 2) with the IRLT flag set, and the hub refuses the flag while IRLT is compiled out.** The compiler sent `irlt` as mode 3 (combined photic and EMDR), so an IRLT session would have driven visible flashing and EMDR alternation, and the hub ignored the flag while `NP_IRLT_REGULATORY_CLEARED` is 0. Chosen over sending mode 2 with the flag and nothing more (the hub would run plain retinal PBM where IRLT was asked) and over the compiler refusing the `irlt` token (a refusal in English before signing, where the helmet's has a worded cause). The hub refuses at upload and at dispatch with `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50, cause `irlt_not_cleared`) (`NP-FW-HUB-001` `REQ-FWHUB-22` (b), (c); `NP-NPPS-REF-001` `REQ-NPPS-35`). Consequence: the shipped `09-retinal-health` protocol is refused whole until IRLT is cleared; the validator does not report it.
