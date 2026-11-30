## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-FW-NVRAM-001 from → to}: the hub tells the app that a helmet's characterisation window has ended (`OI-NVRAM-26` progress). New characteristic `CHAR_WINDOW` (0x0023), READ, 3 bytes, encrypted link only: the programme id and ended or not ended; new requirement `REQ-FWHUB-99`. The apps read it at every link and end the warranty owner's enrolment once, which makes prompt 1 due (`REQ-SHDR-12` (a)). The item stays open: nothing upstream (enrolment, the record write, the budget's caller) is built.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§2.5, §10.1: `CHAR_WINDOW` (0x0023) and `REQ-FWHUB-99` (`NP-FW-NVRAM-001` `OI-NVRAM-26`). The hub reports per helmet and per programme that the characterisation window has ended, from `np_accel_char_window_ended()` over the Config enrolment record (now in `firmware/shdr/src/np_accel_char_window.c` with the record CRC); every doubt reads not ended; 3 bytes, no epoch, no count, nothing of a user, no RAM kept; encrypted link only. Producer `np_char_window.c`; tests in `np_gatt_server_tests`. The session descriptor wire format (§4) is unchanged.**
## NP-FW-NVRAM-001
author: NeurOne Firmware Engineering
text: **§13 OI-NVRAM-26: the hub's signal that a window has ended is built (`NP-FW-HUB-001` `REQ-FWHUB-99`, `CHAR_WINDOW`), and the apps call `CharacterisationEnrolmentGate.endWindow` on it. Not closed: no enrolment screen, no write of the enrolment record to the helmet, no caller of the session-gap processing and no Config read seam, so prompt 1 cannot yet fire in the field.**
