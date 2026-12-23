# Purchase list: converter noise test, first stage

> **ON HOLD: buy nothing on this list** (the principal, 2026-12-23). It is kept for when the hold is lifted.

For [`NP-EMC-SMPS-001`](../../../docs/np_emc_smps_001.md) §4. Laboratory equipment, not product parts. **Prices are from search
listings on 2026-12-23** and have not been checked on the sellers' pages. Nothing has been ordered.

## A. First, when the hold is lifted

| Item | Qty | Price each | Why |
|---|---:|---:|---|
| ST **NUCLEO-N657X0-Q** | 2 | about $75 | One on the chip's internal converter, one on an external supply. They are also the first real STM32N657s for the firmware port |
| Raspberry Pi **Pico H** (headers fitted) | 2 | about $5 | Runs the reader. One is a spare |
| USB-C and micro-USB cables | 2 + 1 | — | Boards and Pico |

About **$160** before shipping, tax and any import tariff.

**Before first power-on of the Nucleo boards.** ST warns that the external-supply setting, which is how the board ships, can
damage the board, because the board lacks a connection ST recommends (UM3417 p. 20). Electrical settles this first
(`NP-EMC-SMPS-001` §4.1). Record the revision marked on each processor: it may not be X (`OI-FWHUB-56`).

**What this part answers alone:** the converter's real switching frequency, its spread and its light-load behaviour (§4.4 steps 1
and 2). ST does not publish these, and they do not depend on the EEG chip.

## B. Then, after the EEG chip decision (`OI-EEGNET-29`)

| Item | Qty | Note |
|---|---:|---|
| **A small test board of our own** carrying the chosen EEG converter and our intended input and supply filters | 2 | **Recommended.** It tests our filters, not TI's. Electrical designs it; not priced |
| TI **ADS1299EEGFE-PDK** | 0 | **Not recommended.** About $240 to $265. Its software is for Windows XP and 7. Only its front-end board would be used, with `reader.py` |

## C. Laboratory equipment: check what Electrical has

| Item | Needed for |
|---|---|
| Fine-tip soldering station | The Nucleo supply links |
| Multimeter | The checks before power-on |
| Oscilloscope with a short ground-spring probe, and a current probe | Core voltage, ripple and coil current |
| Spectrum analyser with a near-field probe | The switching frequency |
| Signal generator, 1.5 to 2.25 MHz in 1 Hz steps | The EEG converter's clock (part B) |
| Battery supply for the EEG board | Low noise (part B) |
| Thermocouple or thermal camera | Temperatures |

If these have to be bought, they may cost far more than parts A and B.
