# EEG demonstrator: choices and alternatives

**Status:** Working draft D, 2026-12-27. Not a controlled document.

**Scope:** What was chosen for the [demonstrator](demonstrator.md), what else was looked at, and why. Decisions, taken and open, are in its §7.

## 1. Amplifier chip

Needed: nine sites, sampled together, a reference, and a way to hold the body at mid-supply.

| Choice | For | Against |
|---|---|---|
| **ADS1299 plus ADS1299-4 (chosen)** | Twelve channels: nine sites, the reference, the bias electrode, and one that measures the contact-check current. Noise 0.20 µV RMS (SBAS499C). Our driver is written for it. Its bias drive is not used | One maker. **Accepted for these six boards on 2026-12-27.** `OI-EEGNET-29` stays open for the helmet. TI's table is silent on pins 1 to 8. The board is safe either way |
| Two ADS1299 | Same pads, so it is the fallback | About $41 more a board, four more unused channels |
| One ADS1299 | Cheapest | Eight sites only. Oz, the best place to see the eyes-closed rhythm, or another site would go |
| Three Analog Devices MAX30011, four channels each | Newer part | New driver. Noisier figure in `OI-EEGNET-29`. No history with it |

**The reference is buffered.** One small amplifier drives every negative input. So the converters' own currents do not flow through the reference electrode, and a loose site cannot disturb the others.

## 2. Processor kit

| Choice | For | Against |
|---|---|---|
| **NUCLEO-WBA55CG alone (chosen)** | Bluetooth built in, about $65, low power, joins our board by a ribbon, runs from our 3.3 V | 128 KB of memory is tight. Fit is not measured |
| STM32N6570-DK alone | The helmet's processor | Our program for it cannot run yet. No radio was found on it. Needs far more power |
| Both | Closest to the helmet | Both problems, and an extra link to encrypt |
| Nordic nRF52840 kit | Widely used, 256 KB of memory. **The fallback if memory runs out** | Not the helmet's radio family. New pin code. Its voltage range must be checked first. From general knowledge, no page read |

## 3. Link to the app

| Choice | For | Against |
|---|---|---|
| **Bluetooth, encrypted (chosen)** | No conductor between the wearer and the mains | Can drop. Drops are shown |
| USB cable | Faster and steady | **A shock path:** a laptop on its charger is joined to the mains, and a fault there reaches wet electrodes |
| USB through an isolator | Breaks the path | Safety then rests on one bought part, and on nobody leaving it out |

The link carries two layers: Bluetooth's own, and our sealed messages. No clear path exists, tests included (`CLAUDE.md` §23).

## 4. Battery

| Choice | For | Against |
|---|---|---|
| **Four alkaline AA cells (chosen)** | At most 7.3 V, so less current in any fault. No fire-prone lithium on a body. Sold everywhere. Nothing to charge | Run down to about 1.27 V each, so half of their charge is left. No nickel cells |
| Six AA cells (draft B) | Runs the kit from its VIN pin. Nickel cells work | 11 V, and 25 V with lithium-ion cells by mistake |
| Three cells and a step-up converter | Uses the cells to the end | Switching noise. If its feedback fails, its output has no top of its own |
| Lithium pack with a protection circuit | Small | Needs a charger, a protection circuit and shipping papers. Charging while worn must then be blocked |
| USB power bank | Easy | Has a USB socket that someone can plug into a charger |

**Protection:** a fuse in the lead, a resettable fuse, a reversed-battery switch, a panel switch, a clamp that makes lithium-ion cells blow the fuse, and a hardware cut-off that opens above 7.4 to 7.85 V and turns the box off without its lid. Firmware must stop when the converters read their supply under 4.85 V. **No switching converter** is on our board. The kit has its own, which the noise test will show.

## 5. Storage

**None in the box.** It holds about two seconds of samples in memory and wipes them at stop. The app seals each recording on the laptop. So a lost box holds no brain signal.

## 6. Differences from the helmet's interface sheet

| Subject | Helmet ([electrical.md](../interfaces/electrical.md)) | Here |
|---|---|---|
| Guard wire | Driven by the bias output | Driven by the reference buffer through 100 kΩ. On the board and at the socket only. **It does not enter the net,** so it cannot carry a fault to the skin |
| Series resistors | 1 kΩ in each holder | 600 kΩ, in two sealed places in the net lead |
| Body bias | Driven by an amplifier in a loop | Two resistors hold mid-supply. No loop |
| Net identity pin 15 | Under a privacy question (`OI-EEGNET-11`) | Used for the bias monitor. It carries no identity |
| Bias electrode | Open | Behind the right ear |

## 7. Where the safety resistors sit

| Choice | For | Against |
|---|---|---|
| **600 kΩ, half in a bead in each lead, half in a block (chosen)** | Under 50 µA by the bound after a hidden short, and with one place flooded | 1.4 µV of noise, and more hum. More work by hand |
| 300 kΩ in one block (draft B) | 1.0 µV of noise | One spill or crack bridges all of it. One hidden short takes it over the limit |
| Three resistors inside each electrode holder | Short tail | Stiff lump on the head, wet every session. The long lead then runs at high resistance and picks up hum |
| 150 kΩ on the board | 0.61 µV | A wet socket or battery line goes round it. The reference stayed too low |
| 150 kΩ and a trip circuit | Less noise | Safety would rest on a circuit working |
| Isolated supply for the inputs | Less noise | Does not limit battery or converter faults on the same side |
