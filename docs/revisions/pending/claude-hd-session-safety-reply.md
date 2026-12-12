## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HD-001 from → to}: an HD-tDCS session's safety MCU replies reach its stimulation once, and an aborted session's record carries its charge. np_hd_session_safety_mcu_response() and the callback the session installs called each other without end, so the first impedance or enable reply to a session overflowed the stack (OI-HD-08, closed), and np_hd_session_abort() left total_charge_ua_s at zero. REQ-FWHD-01 (d) is tested on a whole session; REQ-FWHD-02 written.**
## NP-FW-HD-001
author: NeurOne Firmware Engineering
text: **§7.3, §7.4, §8.2, §10: a session hands each safety MCU reply to the stim module once, and the callback the session installs records the session's part and returns (OI-HD-08 closed: the callback had handed each reply back, and the first reply overflowed the stack). REQ-FWHD-01 (d), the session aborting on a charge trip, is tested on a whole session whose replies are delivered to it. REQ-FWHD-02 (new): the UHDR record carries the anode's charge (a) when the session completes and (b) when it aborts, where it had recorded zero.**
