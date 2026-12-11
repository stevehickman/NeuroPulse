## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-NVRAM-001 from → to}, {NP-FW-HUB-001 from → to}: the `OI-NVRAM-24` 5 °F temperature bands are described as built with their gate shut wherever the text still said "not built" (`NP-FW-NVRAM-001` §8.5 and §8.5.1, `NP-FW-HUB-001` §6.11.1). Text only: nothing changes in what the hub does.**
## NP-FW-NVRAM-001
author: NeurOne Firmware Engineering
text: **§8.5 and §8.5.1: the 5 °F bands read "built Rev 30 with its gate shut", as §8.1 already did. `np_work_env.c` runs on every hub, but no sensor is fitted and `NP_WENV_DEMONSTRATION_PASSED` is 0, so nothing is stored or reported (`NP-FW-HUB-001` `REQ-FWHUB-100`). The who-sees table is corrected; the Rev 21 amendment, the opening of §8.5.1 and the Rev 26 ruling bullet are annotated in place, keeping "no sensor may feed SHDR today" and leaving the ruling unchanged.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§6.11.1: the content table's Extended row says the 5 °F bands are built with the gate shut (`REQ-FWHUB-100`), where it said "not built"; the comment on `NP_SC_TEMP_BANDS` in `np_shdr_content.h` says the same.**
