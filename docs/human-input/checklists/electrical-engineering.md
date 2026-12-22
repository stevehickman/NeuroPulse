# Checklist: Electrical engineering

**Who:** the EE lead (the hub schematic, the stimulation [DAC](../../GLOSSARY.md#dac) board, the impedance front end and its reference loads, the
goggles' electrical design). No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (10)

- [ ] **`OI-FWHUB-36`**, the device-only [electrode impedance](../../GLOSSARY.md#electrode-impedance) test: [oi-fwhub-36-device-only-impedance-test.md](../oi-fwhub-36-device-only-impedance-test.md). *DRAFT, not sent.*
  - **Asked of you (the impedance front end, the reference loads):** with Mechanical Engineering, an option for Q1 (who runs the test, and in what: the owner's dock, a service harness, or split), Q2 (whether the load connects at the electrode surface or at the port) and Q4 (whether the maintenance session's dock rule covers the test as it stands); and for Q5, the route by which the load values and the pass window will be derived (the figures wait on `OI-SWCI-34`).
  - **With:** Mechanical Engineering, and the [safety MCU](../../GLOSSARY.md#safety-mcu) owner for Q3.
- [ ] **`OI-HWFIT-01`**, two-stage protocol vetting: [oi-hwfit-01-two-stage-vetting.md](../oi-hwfit-01-two-stage-vetting.md). *DRAFT, not sent; recommends option A.* Added 2026-12-10, after the snapshot. **Hardware Engineering** (no checklist of its own; the module designs sit closest to this one).
  - **Asked of you:** (a)(iii), one mapping from the wire's four tile types to part numbers and element sets, and confirm that a tile type always means one element set (option A assumes it); (e), which modules count as available (fitted now, recommended).
  - **Lead:** Software Engineering, with Safety on (f).
- [ ] **`OI-PWRSRC-11`**, the hub's hold-up: [oi-pwrsrc-11-hub-hold-up.md](../oi-pwrsrc-11-hub-hold-up.md). *DRAFT, ready to send.*
  - **Asked of you:** with the Safety lead, what the outputs do when the last power source goes (the headset has no battery), the acceptance criterion, the bench measurement, and what `IFU-01` may say.
- [ ] **`OI-SIMFW-15`**, the stimulation seam's contract: [oi-simfw-15-stim-seam-contract.md](../oi-simfw-15-stim-seam-contract.md). *DRAFT, not sent.*
  - **Asked of you:** for the stimulation DAC board (which does not exist yet), with Firmware (lead): what the charge read totals and what sign the DC current read carries.
- [ ] **`OI-SIMFW-24`**, the thermal divider on the bench: [oi-simfw-24-thermal-divider-bench.md](../oi-simfw-24-thermal-divider-bench.md). *DRAFT, not sent.*
  - **Asked of you:** the hub schematic's side, with the bench owner (lead) and the safety MCU owner: is the [NTC](../../GLOSSARY.md#ntc) sense circuit as built the stated one, and its counts at the re-arm and cutoff temperatures, open and shorted. The table was regenerated from the stated circuit on 2026-11-29; the bench decides whether it stands.
- [ ] **`OI-FWHUB-42`**, the control that starts an [Autonomous session](../../GLOSSARY.md#autonomous): [oi-fwhub-42-run-control.md](../oi-fwhub-42-run-control.md). *DRAFT, not sent; recommends Q1 B, Q4 A (GitHub #1405).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** with ME, whether a new control is feasible and its actuation pattern (Q1), and with Firmware, power-up and stopping (Q4).
  - **With:** [the principal](../../GLOSSARY.md#the-principal) (Q1), ME and Firmware.
- [ ] **`OI-FWHUB-43`**, pairing and uploads over Wi-Fi: [oi-fwhub-43-wifi-pairing-and-uploads.md](../oi-fwhub-43-wifi-pairing-and-uploads.md). *DRAFT, not sent (GitHub #1406).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** Q9, which Wi-Fi part, and which processor runs its stack (`OI-SIMFW-46`); and Q8's [EMC](../../GLOSSARY.md#emc) point (may the radio stay on during stimulation or [EEG](../../GLOSSARY.md#eeg)), if the principal leaves it to you.
  - **With:** the principal (Q1 to Q8).
- [ ] **`OI-FWHUB-44`**, a wired network path through a [USB-C](../../GLOSSARY.md#usb-c) Ethernet adapter: [oi-fwhub-44-usb-ethernet-path.md](../oi-fwhub-44-usb-ethernet-path.md). *DRAFT, not sent; recommends Q5 A (GitHub #1407).* Added 2026-12-11, after the snapshot.
  - **Asked of you (lead, with Firmware):** Q1, the port arrangement (a dual-role port with PD pass-through, a second port, or none); Q4, the Layer 5 filter with a network cable attached, and isolation from a building's network (with Regulatory).
  - **With:** Firmware (Q1 to Q3), Regulatory (Q4), the principal (Q5).
- [ ] **`OI-ACC-05`**, measuring mesh fouling in the audio cup: [oi-acc-05-mesh-fouling-measurement.md](../oi-acc-05-mesh-fouling-measurement.md). *DRAFT, not sent; no recommendation until the bench answers exist (GitHub #1411).* Added 2026-12-11, after the snapshot.
  - **Asked of you (with the audio cup's acoustic owner):** Q1, a bench answer on whether driver impedance separates a clean, a fouled and a damaged mesh; Q2, whether the in-cup microphone can sit on the ear side of the mesh and tell fouling from a seal leak; Q3, say so if neither works.
  - **With:** the Privacy Lead (Q4). Product and Firmware decide the item once the facts are in.
- [ ] **`OI-SVC-09`**, the issue checklist for the three draft service procedures: [oi-svc-09-issue-checklist.md](../oi-svc-09-issue-checklist.md). *DRAFT, not sent (GitHub #1326).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** the rows of §2 and §3 that name Hardware.
  - **Lead:** the principal (service owner).

## Partly answered: what is left for you (1)

- [ ] **`OI-FWHUB-35`**, the zone mask and the cervical block: [oi-fwhub-35-zone-mask-and-cvns-duration.md](../oi-fwhub-35-zone-mask-and-cvns-duration.md). *PARTLY ANSWERED 2026-11-11; Q3 added 2026-11-29: its drive-channel count answered 2026-12-09 by the principal (option C, 24), the rest of Q3 still open.*
  - **Left for you:** Q3, how many drive channels the goggles have and what each switches (one per zone, per zone per lens, per zone per lens per wavelength, or another grouping): the driver part or topology, a table of its outputs against zone, lens and wavelength, and the bit-to-output map the firmware should use (or who fixes it). No goggles electrical specification exists.
  - **Then:** FW Hub and Software write the wire definition.
