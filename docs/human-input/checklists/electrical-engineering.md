# Checklist: Electrical engineering

**Who:** the EE lead (the hub schematic, the stimulation DAC board, the impedance front end and its reference loads, the
goggles' electrical design). No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`, from each request's status line and the rulings recorded in it. Not a
controlled document; see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (5)

- [ ] **`OI-FWHUB-36`**, the device-only electrode impedance test: [oi-fwhub-36-device-only-impedance-test.md](../oi-fwhub-36-device-only-impedance-test.md). *DRAFT, not sent.*
  - **Asked of you (the impedance front end, the reference loads):** with Mechanical Engineering, an option for Q1 (who runs the test, and in what: the owner's dock, a service harness, or split), Q2 (whether the load connects at the electrode surface or at the port) and Q4 (whether the maintenance session's dock rule covers the test as it stands); and for Q5, the route by which the load values and the pass window will be derived (the figures wait on `OI-SWCI-34`).
  - **With:** Mechanical Engineering, and the safety MCU owner for Q3.
- [ ] **`OI-HWFIT-01`**, two-stage protocol vetting: [oi-hwfit-01-two-stage-vetting.md](../oi-hwfit-01-two-stage-vetting.md). *DRAFT, not sent; recommends option A.* Added 2026-12-10, after the snapshot. **Hardware Engineering** (no checklist of its own; the module designs sit closest to this one).
  - **Asked of you:** (a)(iii), one mapping from the wire's four tile types to part numbers and element sets, and confirm that a tile type always means one element set (option A assumes it); (e), which modules count as available (fitted now, recommended).
  - **Lead:** Software Engineering, with Safety on (f).
- [ ] **`OI-PWRSRC-11`**, the hub's hold-up: [oi-pwrsrc-11-hub-hold-up.md](../oi-pwrsrc-11-hub-hold-up.md). *DRAFT, ready to send.*
  - **Asked of you:** with the Safety lead, what the outputs do when the last power source goes (the headset has no battery), the acceptance criterion, the bench measurement, and what `IFU-01` may say.
- [ ] **`OI-SIMFW-15`**, the stimulation seam's contract: [oi-simfw-15-stim-seam-contract.md](../oi-simfw-15-stim-seam-contract.md). *DRAFT, not sent.*
  - **Asked of you:** for the stimulation DAC board (which does not exist yet), with Firmware (lead): what the charge read totals and what sign the DC current read carries.
- [ ] **`OI-SIMFW-24`**, the thermal divider on the bench: [oi-simfw-24-thermal-divider-bench.md](../oi-simfw-24-thermal-divider-bench.md). *DRAFT, not sent.*
  - **Asked of you:** the hub schematic's side, with the bench owner (lead) and the safety MCU owner: is the NTC sense circuit as built the stated one, and its counts at the re-arm and cutoff temperatures, open and shorted. The table was regenerated from the stated circuit on 2026-11-29; the bench decides whether it stands.

## Partly answered: what is left for you (1)

- [ ] **`OI-FWHUB-35`**, the zone mask and the cervical block: [oi-fwhub-35-zone-mask-and-cvns-duration.md](../oi-fwhub-35-zone-mask-and-cvns-duration.md). *PARTLY ANSWERED 2026-11-11; Q3 added 2026-11-29, DRAFT, not sent.*
  - **Left for you:** Q3, how many drive channels the goggles have and what each switches (one per zone, per zone per lens, per zone per lens per wavelength, or another grouping): the driver part or topology, a table of its outputs against zone, lens and wavelength, and the bit-to-output map the firmware should use (or who fixes it). No goggles electrical specification exists.
  - **Then:** FW Hub and Software write the wire definition.
