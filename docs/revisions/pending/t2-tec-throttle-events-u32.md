## DHF
author: NeurOne Firmware Engineering
text: **{NP-SES-1064-001 from → to}, {NP-SW-001 from → to}: the T2 combined SHDR summary's tec_throttle_events is 32 bits, copied whole from the UHDR record's throttle_events_1170; it was 8 bits and held at 255 (the principal's 2026-11-13 rule against saturating counters, OI-UINT16-01). New REQ-SW02-22, tested at 255, 256, 70,000 and 2³² − 1.**
## NP-SES-1064-001
author: NeurOne Firmware Engineering
text: **§6.7: tec_throttle_events in np_t2_combined_shdr_summary_t is uint32_t, the UHDR count copied whole and never held at a ceiling (NP-SW-001 REQ-SW02-22; OI-UINT16-01); it was uint8_t and held at 255. The SHDR table's abort_reason row is struck: the struct lost it on 2026-11-23 (OI-PRIV-40) and the table had not. The summary is still not written (OI-FWHUB-21).**
## NP-SW-001
author: NeurOne Software Engineering
text: **§5.2.2: new REQ-SW02-22, the T2 combined SHDR summary carries the session's TEC throttle count whole (32 bits, as wide as the UHDR count it copies), restating the principal's 2026-11-13 rule that a counter may saturate only for a reason written beside it (OI-UINT16-01). Tested by np_pbm_session_desc_tests.**
