# Purchase list: converter noise test, complete set

> The combined list of everything to buy is at [`hardware/purchasing/SHOPPING-LIST.md`](../../purchasing/SHOPPING-LIST.md).

> **ON HOLD until after Christmas 2026** (the principal, 2026-12-23), to buy everything together and ask for a volume price.
> Nothing has been ordered.

For [`NP-EMC-SMPS-001`](../../../docs/np_emc_smps_001.md) §4. Laboratory equipment, not product parts. **Prices are from search
listings on 2026-12-23** and have not been checked on the sellers' pages. "—" means not priced.

**Before asking for quotes:** Electrical fills in the "Have it?" column, so that only what is missing is bought.

## A. Boards and reader

| Item | Qty | Price each | Why |
|---|---:|---:|---|
| ST **NUCLEO-N657X0-Q** | 3 | about $75 | One on the internal converter, one on an external supply, one spare. The spare is there because a wrong supply set-up can destroy a board. They are also the first real STM32N657s for the firmware port |
| Raspberry Pi **Pico H** (headers fitted) | 2 | about $5 | Runs the reader. One is a spare |

About **$235** before shipping, tax and any import tariff.

**Before first power-on of the Nucleo boards.** ST warns that the external-supply setting, which is how the board ships, can
damage the board, because the board lacks a connection ST recommends (UM3417 p. 20). Electrical settles this first
(`NP-EMC-SMPS-001` §4.1). Ask the seller which silicon revision the boards carry, and record the marking on each processor: it may
not be X (`OI-FWHUB-56`).

## B. Cables and small parts

| Item | Qty | For | Have it? |
|---|---:|---|---|
| USB-C data cable | 3 | Nucleo boards | |
| Micro-USB data cable | 2 | Picos | |
| Solderless breadboard and jumper wires, male and female | 1 set | Pico to EEG board | |
| Coaxial cable for the signal generator, with a clip or header end | 2 | EEG converter clock | |
| Solder, flux, desoldering braid, fine insulated wire | 1 set | Nucleo supply links, and a wire loop in series with the coil for the current probe | |
| Zero-ohm links and a resistor assortment | 1 set | Nucleo supply links; the network that stands in for electrodes | |

## C. Laboratory equipment

The figures are what the test needs, not a model to buy.

| Item | Enough for this test | Used in | Have it? |
|---|---|---|---|
| Fine-tip soldering station and magnifier | Surface-mount links | Set-up | |
| Multimeter | Any with a continuity range | Checks before power-on | |
| Bench supply | 5 V, one for all boards | Every step | |
| Oscilloscope and probe with a short ground spring | 100 MHz or more, with a 20 MHz limit setting | Core voltage and ripple | |
| Current probe | DC to at least 25 MHz (about ten harmonics of 2.4 MHz), 3 A or more | Coil current | |
| Spectrum analyser and near-field probe set | 1 to 100 MHz for the first stage. The hub's radio test needs up to 6 GHz | Switching frequency; later the radios | |
| Signal generator | 1.5 to 2.25 MHz in 1 Hz steps, square wave at 3.3 V logic level | EEG converter clock | |
| Thermocouple meter or thermal camera | Any | Coil and processor temperature | |
| Laptop that runs on its battery | Python 3 | Recording without mains hum | |

If most of part C has to be bought, it may cost far more than the rest together. Renting is worth a quote, because each item is needed
for a few days.

## D. EEG test board: cannot be listed yet

It waits for the EEG chip decision (`OI-EEGNET-29`).

| Item | Qty | State |
|---|---:|---|
| A small test board of our own with the chosen EEG converter and our intended filters | 2 | **Recommended.** Electrical designs it. Its parts list comes with the design |
| Battery supply for that board | 1 | Its voltage depends on the design |
| TI ADS1299EEGFE-PDK | 0 | **Not recommended.** About $240 to $265. Its software is for Windows XP and 7 |

**What can run without it:** the converter's real switching frequency, its spread, and its behaviour at light load (§4.4 steps 1 and
2). ST does not publish these.

## Asking for quotes

- Parts A and B can go to one electronics distributor as a single order. Ask for the price at these quantities and at ten boards.
- Part C goes to test-equipment sellers and rental companies.
- Ask each for the price before tax, the import tariff, the delivery time and how long the quote holds.
