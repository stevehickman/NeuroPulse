# Module ID: which parts have one, how it is read, and how a prediction becomes a place

**Date:** 2026-12-26

**Status:** Draft design input for the schematic sessions. Not a controlled document. Nothing here is built or measured.

**Brief:** [scope.md](scope.md), requirement 1 and gaps G1 to G3, G5 and G6

**Companions:** [module-tester.md](module-tester.md), [bench-matrix.md](bench-matrix.md)

## 0. How to read this

- **Decided** means a controlled document or the principal settled it. **Recommend** marks a proposal of this file. **(inference)** marks a conclusion drawn here. **(general knowledge)** marks a fact not read in a file here; confirm it before use.
- UHDR is the User Health Data Record. SHDR is the System Health Data Record.
- The governing ruling is `OI-PRIV-82`: Q5 A (a per-helmet key), Q8 A (a prediction never says how much or when) and Q10 A (predictions return to the helmet and show in the app). This file works inside it and does not reopen it.
- `NP-MOD-ID-001` §4.2 and §4.3 still describe one key per owner's group. They are out of date. §5 of that document, the wear totals inside the tile, stands.

## 1. The answer in brief

1. **Every tile has an ID by specification.** Each separable accessory with electronics or a wearing sensor should have one too. Passive, purchased and disposable parts should not.
2. **The fleet never learns that a module moved.** The link between a prediction and a module that has left its helmet is made only in the warranty owner's sealed store, on the owner's own device.
3. **That link needs one new thing: a short random module code.** It is stored in the tile, printed on it, and unrelated to the unique ID. The raw ID then never leaves the helmet or the tester, as `NP-MOD-ID-001` §4.1 requires.
4. **The app shows a condition and a place, never a count or a date of use.**

## 2. The names used here

| Name | What it is | Who can see it | Status |
|---|---|---|---|
| Unique ID (UID) | 8 bytes in the tile's identity block, read over I2C from register `0x40` | The tile, the I2C bus, the helmet's hub, the tester. Never an app, never the fleet | Specified (`NP-HEX-ZM-001` §4.1). The hub's reader is built and not yet called (`OI-HEXMAP-03`) |
| `module_ref` | A scrambled form of the UID, made with a key one helmet holds, 16 bytes | The helmet, the app that carries the report, the fleet | Decided (`OI-PRIV-82` Q5 A) |
| **Module code** | Random, six characters and a check character, for example `7K2Q-M4X`. Stored in the tile and printed on it | Anyone holding the module; the owner's app. **Never** the fleet, the warranty registry or any upload | **Recommend. New** |
| Wear totals | The 36-byte record in the tile's own memory, registers `0xDC` to `0xFF` | The helmet, the tester, the owner's app as a verdict only | Specified (`NP-MOD-ID-001` §5.2) |

### 2.1 Why a code, and not the UID

- The UID stays inside the helmet and tester. Showing or printing it would break `MODID-1` as written.
- The code must be **random and not computed from the UID.** Someone who held a list of UIDs could otherwise test each one against a printed code.
- Six characters from a 32-character alphabet give about 1.07 × 10⁹ values. Among 100 modules of one owner, the chance that any two match is about 5 in a million (inference: 100² / 2 / 1.07 × 10⁹). The app flags a duplicate. Across a whole fleet some codes will repeat, which makes the code a weaker identifier than the UID. That is a benefit.
- The code is **not proof that a module is genuine.** It can be copied.
- It must look different from the helmet's 8-digit pairing code (`docs/human-input/oi-simfw-71-secure-channel-design.md` §4.1). That one is a secret, and this one is not.

### 2.2 Where the code is stored in a tile

- The tile's 128-byte EEPROM is full: the wear totals take all of it (`NP-MOD-ID-001` §5.2).
- The identity block sits in protected flash outside the application image (`NP-FW-HEXTILE-001` §7). **Recommend** writing the code at manufacture in the same protected area, with its own CRC, and serving it from register `0x1E`. Registers `0x1E` to `0x3F` are free, 34 bytes.
- `0xCE` to `0xDB` is also free, but it is the only room the wear record has to grow. Leave it alone.
- This costs no part, pin or contact. It changes the tile's register map and the hub's reader, so it must land on both tiers (`REQ-UPG-03`).

### 2.3 Two conflicts to settle first

1. **Some text still says a base tile has no processor.** `NP-HW-HEXTILE-001` D-3 fits one to every tile type and deleted the separate ID chip because of it. `NP-FW-HEXTILE-001` §5.2a says T1-A tiles have none, and `NP-HW-HUB-001` §9.5 calls them "dumb tiles". If that text were right, the most common tile would have no ID and no wear totals. **Recommend** confirming D-3 and correcting the other passages before the tile schematic. No open item was found; one is needed.
2. **A spare tile's light calibration does not travel with it.** `NP-FW-PBM1064-001` §6.6 writes each tile's factory calibration into a helmet's storage. A tile sold loose, or moved to another helmet, falls back to default calibration there (inference). `NP-HW-HUB-001` §9.5 prefers storing it in the module. **Recommend** the same protected flash. Nine 4-byte values are 36 bytes, which does not fit the 34 free registers, so the encoding has to be chosen. `OI-HUB-C06` covers keying to the UID, not this. A new item is needed.

## 3. Part by part

### 3.1 T1 parts

"Has an ID" means a per-unit identity in the documents today, not a pass or fail check of type.

| Part | Has an ID? (source) | Should it? | Why, or why not | Cheapest store and reader |
|---|---|---|---|---|
| Tile T1-A, base light | Yes, 8 bytes (`NP-HEX-ZM-001` §4.1). See §2.3 | **Yes** | It wears, moves between sockets and helmets, and is the main subject of predictions | Existing tile processor, contacts 9 and 10 |
| Tile T1-B, EEG and light | Yes, same | **Yes**, if it is ever built | Not a T1 part once EEG is in the net. The socket stays common to both tiers | Same |
| Tile T1-C, 1064 nm | Yes, same | **Yes** | As T1-A, and it carries three calibrations | Same |
| Blanking plug | No. It joins `SEAT#` to `PGND` through 1 kΩ (`NP-ART-001` A26) | **No** | A record could predict nothing about it. `SEAT#` closed with no I2C answer means a plug or a dead tile, and supply current tells them apart | None |
| Nasal probe | No (`OI-FWHUB-39`) | **Yes** | It holds LEDs and photodiodes that age, and dose needs its own calibration | One-wire memory in the hub-side plug, one new contact. No RF (`REQ-NASAL-07`) |
| Nasal sleeve | Type only, by optical code and resistance (`REQ-NASAL-07`) | **No unit ID** | A per-sleeve serial is a trace of one person's use (`NP-HW-NASAL-001` §6.2). Whether to add a "used" mark is `OI-NASAL-04` | Existing type check |
| Audio cup, each side | No (`OI-AUDIOHW-07`) | **Yes** | The loudness calibration is bound to one hub and one cup (`REQ-AUDIO-24`). Without an ID a swapped cup plays on the wrong table, and the 85 dB limit rests on that table | One-wire memory in each cup's plug, one contact per side |
| Cup foam and mesh | No | **No** | Consumables, judged by measurement | None |
| Goggles | No (`OI-FWHUB-39`) | **Yes** | 24 light channels that age, and factory brightness data | Memory on the goggles' control link if the drivers sit there; else one-wire memory in the plug |
| Shades S1 and S2, lens guards | No | **No** | Passive | None |
| Prescription insert S3 | No | **No, and it must not** | A unit ID tied to a prescription is health data about a person (UHDR) | None |
| Ear clip and cable | No (`OI-FWHUB-39`) | **Yes** | Cable, light sensor and contacts wear. An ID chip in the hub-side plug is also one listed answer to the plug-present question (`OI-VNSCLIP-06`) | One-wire memory in the plug. **The ID wire stops in the plug and never runs to the ear** |
| Ear-clip gel pads | No | **No** | Disposable. Contact impedance judges them | None |
| Stimulation lead and pads | No. `STIM_ID` is named for type and area, not designed (`electrical.md` §13) | **Lead: type and unit. Pads: type only** | The unsafe case is a pad smaller than declared. A chip in the lead cannot see which pad is stuck on it, so the pad itself needs a type feature (`OI-ART-11`). An ID may block a session. **It may never raise a limit** | `STIM_ID` contact |
| EEG net | No. `NET_ID` is reserved (`electrical.md` §4.1); no place in the identity model (`OI-EEGNET-11`) | **Yes: size and unit** | A wrong-size net puts electrodes in the wrong place. Leads and electrodes wear | One-wire memory in the net plug, contact 15. Read before a session only, so that no clock runs beside the leads |
| Vibration pad | No. `VIB_ID` or `VIB_TEMP` shares one spare pin (`electrical.md` §14) | **Yes: type, and unit as a bonus** | The hub must know a pad is there before it drives 40 Hz. The same chip gives a unit ID | One-wire memory, if the pin is not needed for temperature |
| Cluster controllers, seven | None in the documents. The processor has a factory-written unique number (general knowledge) | **Yes, no new part** | Laminated into the shell, so its record is a service record of the shell | Hub reads it over the tail's I2C |
| Wiring node (PAN) | No, and it has no specification | **Yes, as the identity of the shell** | The shell holds the magnetic-sensor calibration and seven boards. A replacement hub must know which shell it is on | Small ID memory on its I2C, or its processor if one is fitted |
| Hub | Yes: helmet serial, and a tier record bound to the unit's processor (`REQ-UPG-02`) | **Yes** | Decided. It also holds the `module_ref` key | Existing |
| Hub fan and air filter | No | **No** | Fan speed is measured (`FAI-HUB-25`) | None |
| USB-C cable and charger | No | **No** | Purchased, and any PD charger must work (CLAUDE.md §2.2) | None |
| Cables that belong to an accessory | No | **Covered by the accessory's ID** | They are replaced with it | The plug chip |
| Shell, socket frame, catches, blanks, fit frame, wings, covers, case | No | **No electronic ID** | Mechanical. A lot mark serves recalls | Marking only |

### 3.2 T2 parts

| Part | Has an ID? (source) | Should it? | Cheapest store and reader |
|---|---|---|---|
| Tile T2-D, 1170 nm laser | Yes, as every tile | **Yes.** A T1 helmet must also refuse it by type (`REQ-UPG-01`) | Tile processor |
| 21-channel cap | None found | **Yes: size, type and unit** | Memory in the cap plug |
| Cervical collar | None (note F) | **Yes** | Memory in the plug, not run to the neck |
| Cervical gel pads | None | **No** | None |
| TMS coil | None | **Yes.** Its heating and pulse limits belong to one coil | Memory in the coil plug, protected from the pulse. Blocked with the coil itself (`OI-PWR-02`, `OI-PWRTH-01`) |

### 3.3 One method for all accessories

**Recommend** one small one-wire memory with a factory-set unique number, in the hub-side plug of every accessory that gets an ID. It needs one contact and a ground. `STIM_ID`, `NET_ID` and `VIB_ID` already reserve that contact. The nasal probe, each audio cup and the ear clip each need one more, so this belongs in the common accessory connector decision (`electrical.md` §25). The chip holds the unique number, type, size, module code, factory calibration and a CRC. No part is selected here.

- The hub reads it when a plug goes in and before any enable, then leaves the line quiet.
- An ID that cannot be read means "unknown accessory". The hub refuses it and never guesses a type.
- **An ID is never a safety control by itself.** Contact checks, presence loops and the safety processor's limits stay as they are.
- `OI-FWHUB-39` is the existing item for all of this.

### 3.4 Four parts that may be personal

A net, a nasal probe, an ear clip or a set of pads may belong to one person on a shared helmet. Its ID then says **who** was wearing the helmet, not only which part it was.

- **Recommend:** its ID never appears in a session record, plugging it in is never reported as an event, and only a latest-state condition may leave the helmet, keyed by `module_ref`.
- Rule 1 of CLAUDE.md §5.1 applies until Privacy has ruled: when in doubt, UHDR. This needs an item, or a widening of `OI-EEGNET-11` and `OI-FWHUB-39`.

### 3.5 What the ID and the printed code must survive

| Condition | Applies to | Source |
|---|---|---|
| Years beside an emitter board that throttles at 62 °C | Tile memory. Retention is given at 55 °C and has not been checked at real temperatures | `OI-MODID-03` |
| Loss of power during a write | Wear totals. Two copies, the newest valid one wins | `NP-MOD-ID-001` §5.3 |
| A tile firmware fault | Identity and code sit outside the application image, write-protected | `NP-FW-HEXTILE-001` §7 |
| Insertion and removal with 24 V present | The tile's state without its processor running must be off | `OI-FWTILE-04` |
| Contact life | Two figures conflict: at least 500 and at least 1,000 cycles | `NP-HW-HEXTILE-001` §7.1; `SH2-DRC-08` |
| Factory reset of the helmet | The part's ID, code and totals are unaffected; the helmet's key is destroyed | `NP-MOD-ID-001` §4.3 |
| Hair oil, sweat, cleaning wipes, abrasion | Printed code. **No test or limit is stated anywhere** | None |

**Where to print the code:** on the tile's rear or side, readable when the tile is out. Never on the scalp face, the window, the contact pads or the gasket land. The raised type mark has the same unresolved question of which face (`OI-HFE2-06`), so settle both together. **Recommend** laser marking in the body, because a label can come off inside a head-worn part (inference).

## 4. From reading to "helmet 2, socket 14"

### 4.1 The normal path

| Step | What happens | Where | State |
|---|---|---|---|
| 1 | The hub polls each socket and reads UID, health and wear totals | Helmet | Reader built, poll not called (`OI-HEXMAP-03`) |
| 2 | It makes `module_ref` from the UID and its own key | Helmet | Decided; not found built |
| 3 | It builds the latest-state report. Counts are coarsened. No raw UID, no module code | Helmet | The transfer to the app does not exist yet (`NP-FW-HUB-001` §2.5) |
| 4 | It also gives the owner's app a **module list**: socket, `module_ref`, module code, type | Encrypted link, owner's role only | **New** |
| 5 | The app keeps the list in the warranty owner's sealed store and overwrites the older one | Owner's device | **New**, in the `REQ-SHDR-10` store |
| 6 | The app uploads the report. The fleet returns its predictions for that helmet: part, predicted fault, model version | Same encrypted exchange | Decided, not built (`OI-PRIV-118`) |
| 7 | The app looks up `module_ref` in that helmet's list, finds the code, and **stores the prediction under the code** | Owner's device | **New** |
| 8 | It finds where that code was last read, in any of the owner's helmets or the tester | Owner's device | **New** |
| 9 | It shows: "Helmet 2, socket 14, module 7K2Q-M4X. Light output is falling. Plan to replace this module." with a picture of the socket's place | Owner's login | **New** |

**Step 7 is what makes moves work.** Once a prediction is stored under the code, it no longer depends on any helmet's key.

### 4.2 The six cases

| Case | What the app can say | How it knows | What is lost or uncertain |
|---|---|---|---|
| **1. Still in the reporting helmet** | "Helmet 2, socket 14" | Steps 1 to 9 | Nothing |
| **2. Moved to the owner's other helmet** | "Now in helmet 3, socket 5" once helmet 3 has connected. Before that: "No longer in helmet 2. Connect your other helmets, or read your spares" | Helmet 3's list carries the same code | Helmet 3 reports it to the fleet as a new module, with a coarsened starting wear figure from the tile (`MODID-6`). Two predictions may then exist. **Recommend** showing the more cautious one |
| **3. Loose spare that was once fitted** | With the tester: "7K2Q-M4X. Helmet 2 reported that its light output is falling" | The tester reads the code and the app finds the stored prediction | The prediction does not update while the module is loose |
| **4. Spare never fitted** | "Passes the checks this tester can make. Light output not tested" | Fresh totals, valid ID | **No fleet prediction can exist.** Only a rule applied on the owner's device could say more, and no shelf-life limit is stated anywhere |
| **5. Sold to someone else** | Seller: marks it "no longer mine", and the app deletes its entry. Buyer: as case 4, plus whatever wear the part itself records | The buyer's helmet has another key, and the buyer's app has an empty list | The buyer gets no earlier prediction. The seller's app learns nothing after the sale |
| **6. Helmet factory-reset** | Same owner: older predictions stay valid, because they are stored under the code. The app then reads a list with new `module_ref` values | The reset destroys the helmet's key; the parts keep their codes | A prediction still in transit under the old `module_ref` resolves only if the app kept the last list. **Recommend** keeping it until the first report after the reset. If the helmet changes owner, the old owner's list for it is deleted with the registration |

Three more cases follow from these:

- **The owner's phone is lost.** The owner's backup, once built, restores the store. Without one, connecting each helmet and testing each spare rebuilds it, and predictions come back with the next upload.
- **The hub is replaced.** Same as case 6, because the key is in the hub.
- **A T1 tile moves to the owner's T2.** The app links them on the owner's device only. The fleet sees two unrelated modules, which is the concern behind `OI-UPG-07`.

### 4.3 Is the wear record in the tile enough? (scope gap G6)

| Question | Answer |
|---|---|
| After a move, can the new helmet's reports support a prediction? | **Mostly.** Sessions, insertions, light-on time, time over temperature, peak temperature, throttle events, last light reading and manufacture day all travel. The **trend** does not: only the last light reading is kept |
| For a spare never fitted? | **Only a pass or fail on condition.** There is no wear to predict from |
| Does the tile say why it was flagged? | Only through three flag bits: derate, retire and insertion limit. The insertion limit has no value (`NP-MOD-ID-001` §5.3.1) |
| What would help most? | The tile's factory light calibration stored in the tile (§2.3), so that a later reading can be compared with its own first one |

`distinct_socket_count` in the record has no defined computation (`OI-MODID-09`). Do not use it in a verdict.

## 5. Who holds what

| Data | Tile | Helmet | Tester | Owner's app, owner store | Fleet | Warranty registry |
|---|---|---|---|---|---|---|
| Raw UID | Yes | Yes | In memory while seated | **No** | **No** | **No** |
| Helmet's `module_ref` key | No | Yes | **No** | **No** | **No** | **No** |
| `module_ref` | No | Yes | No | Yes, per helmet | Yes | **No** |
| Module code | Yes | Yes | In memory while seated | Yes | **No** | **No** |
| Last known place | No | Current sockets | No | Yes, **latest only, no date** | Only what is already ruled | **No** |
| Exact wear totals | Yes | Yes | In memory while seated | **Used for a verdict, then dropped** | Coarsened | **No** |
| Prediction | No | No | No | Yes | Yes | No. At a claim, the handler reads the fault and prediction only |

None of the owner store's rows is ever placed in a user's data or bundle (`REQ-SHDR-10`).

The factory keeps a record of each tile (`NP-FW-PBM1064-001` §6.6 step 8). If it holds UID and module code side by side, it must stay apart from the fleet database.

## 6. Privacy check

### 6.1 The owner-side lookup

| Risk | Judgement | Rule recommended |
|---|---|---|
| The owner's table joins two helmets that the fleet must not join | True, and it exists only in the owner's own sealed store. The owner already knows which helmets are theirs | The list, the codes and the last places are **never uploaded**, never added to a claim automatically, and never in a user's bundle |
| A record of where each module was over time shows how the helmet is handled | The hub keeps no such event record on purpose (`NP-MOD-ID-001` §5.3.1 rule 5) | Keep the latest place only. No date, no order, no history |
| The owner may not be the person who wears the helmet | **The main risk.** The totals in the tile say how much it was used | The app shows a condition: good, wear noted, replace, cannot tell. **Never a count, an hour figure, a percentage, a date, or "since last time"** (`OI-PRIV-82` Q8 A) |
| An owner could test a module often and watch the verdict change | Weak, because a verdict changes rarely. Finer steps would make it stronger | At most four verdicts. No gauge or progress bar |
| A prediction names a part and so hints at a modality | Accepted by the principal (Q6 A) | None |
| Another person's app reads the list from the helmet | Any app that has encrypted the link can read owner-class values today (`OI-PRIV-33`) | The list needs the owner's role inside the `OI-SIMFW-71` channel. Until that exists, do not build step 4 |

`NP-MOD-ID-001` §6.1 says a new custodian learns the total sessions and insertions of a used part. That is older than Q8 A. **The part still carries the totals, and anyone who builds a reader can read them.** The app and tester must not show them. That passage should be aligned.

### 6.2 The printed code

| Question | Answer |
|---|---|
| Does it undo the scrambling in `MODID-1`? | **No, on four conditions:** it is random; it never enters the fleet or the registry; no NeurOne lookup from code to helmet exists; and the factory list stays separate |
| What if NeurOne learns a code beside a name, for example in a support chat? | The fleet has no code to match it with. Support should still ask for the part type and what the app says, not the code |
| What if a helmet comes to the Depot? | Its key is then in NeurOne's hands. With the key and the factory list, that helmet's `module_ref` values could be worked out. **Depot tools must not read out or copy the key.** This is true with or without a printed code |
| Can a seller and a buyer show each other it is the same part? | Yes. They could by holding it. No use data follows |
| Can a stranger learn anything from a photo of the code? | No. It leads nowhere outside the owner's app |

### 6.3 What this needs from the documents

- `OI-UPG-07` still reads open, though Q5 A picked one of its listed answers. Close it, or say what is left.
- `NP-MOD-ID-001` §4.2, §4.3, §6.1 case 3 and `OI-MODID-04` need rewriting for the per-helmet key.
- The Module UID row in `data-architecture-detail.md` §5.1 needs a row beside it for the module code: owner-only, never uploaded.
- **New open items are needed for:** the module code (store, print, format); the module list from helmet to app; tile calibration carried in the tile; whether every tile has a processor; and personal accessories (§3.4).

## 7. What was not checked

- No part datasheet was opened. Free registers and memory sizes come from `NP-FW-HEXTILE-001` and `NP-MOD-ID-001`.
- Whether the code format suits people with poor sight or tremor was not studied. The app should read it from the tester so that nobody has to type it.
