## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-FW-NVRAM-001 from → to}: OI-NVRAM-28 (1), (3) and OI-NVRAM-30 progressed. The hub's general-SHDR content gate is built as a stateless decision (np_shdr_content.c, REQ-FWHUB-98, NP-FW-HUB-001 §6.11.1): never fields refused, baseline under general consent, the extended content only inside the characterisation window or once a content set the owner agreed to names it. The fleet schema's per-channel totals table is specified and its on-time column is admitted past DOSE-01 only by the CHAN-01 exemption, which lapses with the window (REQ-SHDR-13, D-42). Which opt-in and window decide is put to the principal (docs/human-input/oi-nvram-30-map3-char-window.md).**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§6.11.1 added and REQ-FWHUB-98 added: the general-SHDR content gate, which decides per field whether an SHDR record may carry it for the warranty owner's agreed content level and the characterisation window (np_shdr_content.c, no state, tests np_shdr_content_tests). Not called yet: the hub builds no fleet record (§2.5). The stored record of the owner's level and the source of the window state are not built.**
## NP-FW-NVRAM-001
author: NeurOne Firmware Engineering
text: **D-42 added; §8.5 notes the content gate and the schema gate; §13 rows for OI-NVRAM-28 and OI-NVRAM-30 updated. The helmet keeps every field above the owner's agreed content level out of an SHDR record (NP-FW-HUB-001 REQ-FWHUB-98), and the per-channel totals' table (shdr_module_channel_totals) is specified with a CHAR-01-style exemption, CHAN-01, that lapses with the window (REQ-SHDR-13). Both items stay open.**
