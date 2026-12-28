## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-SOUP-RUST-001 from → to}: the program of the demonstrator's EEG kit (`firmware/eeg_kit/`, `REQ-FWEEG-03` to `REQ-FWEEG-08`), tested against simulated converters and never run on a chip; its open points are `OI-FWHUB-74`.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **New §8.2a and `REQ-FWEEG-03` to `REQ-FWEEG-08`: the demonstrator's EEG kit program, a crate apart from the helmet's firmware: set-up of the two converters, sample numbers, refusal and stop, the contact check, pairing and sealed messages, and its state. Tested on a computer only. No helmet requirement changes.**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **New §4a: the EEG kit program has a lock file of its own and adds, for its chip only, `cortex-m` 0.7.10, `cortex-m-rt` 0.7.7 and the crates they bring. No other entry changes.**
## OPEN OI-FWHUB-74
after: 407a9e794f85576b 1
before: 84cd96443dfe8e0d 1
text: - [ ] **`OI-FWHUB-74` (raised 2026-12-28, from the demonstrator's EEG kit program; `NP-FW-HUB-001` §8.2a; `REQ-FWEEG-03` to `REQ-FWEEG-08`; `firmware/eeg_kit/`; `hardware/design/demonstrator/software/software-plan.md` packages 4 and 8) — the EEG kit's program has no radio and has never run on a chip.** **Open:** (a) *The principal:* whether to accept ST's licence SLA0044 (Rev 6 read) for its Bluetooth library. It comes only as compiled files, for ST's own processors only, forbids putting open-source terms on it, and is accepted by downloading it. It has not been downloaded. (b) *Firmware, after (a):* the C file behind `firmware/eeg_kit/include/np_kit_radio.h`, the whole program inside 128 KB of RAM, and flash writes that do not disturb the radio. (c) *Bench:* write the printed code, then lock the chip's debug port (read-out protection level 1 or more). Until it is locked, anyone with a programmer can reach the kit's key. (d) *Electrical:* the converter's reading of its own supply may be 2 % off, so a stop at 4.80 V can be 4.70 V in truth, under TI's 4.75 V. About 4.85 V would be needed; the hardware documents say 4.8 V and the program follows them. (e) *Bench:* the ADS1299-4's frame length (15 bytes assumed), the crystal's trim, the contact check's zeros and accuracy, the battery reading and noise. (f) *The app:* it cannot yet send the kit a request, and does not read the kit's state, stop reasons or contact figures (`OI-SIMFW-89`). Owner: Firmware. Blocks: a working kit.
