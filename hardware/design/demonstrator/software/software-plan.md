# EEG demonstrator: software plan

**Status:** Working draft, 2026-12-27. Plan only: no code has been changed. Not a controlled document.

**Scope:** The firmware and app for the round 1 demonstrator ([BUDGET.md](../../../purchasing/BUDGET.md) §2, choice (a)): our electrode net, our amplifier board and our app, on maker's processor kits, on battery. It reads only. It gives no light and no stimulation.

**Budget assumption:** Claude writes the firmware and the app work. People do the bench work and the checks.

**Companion:** [demo-script.md](demo-script.md). The hardware choice belongs to the demonstrator's own design file (`hardware/design/demonstrator/demonstrator.md`, not yet present when this was written). This file states what the software needs from it.

## 1. One-page summary

EEG is electroencephalography: reading the brain's electrical signals from the scalp.

- **The app shell is well along. The EEG signal path does not exist.** Today no code moves one EEG sample from the amplifier to a screen.
- **What we have:** the amplifier's set-up code, the consent screens, sealed storage for recordings, the Bluetooth code for each system, and the first half of the encrypted link.
- **What is missing:** code that reads the samples, the second half of the encrypted link, the contact check, the filters, the live picture and the writing of a full recording file.
- **Show it on a Mac laptop first.** The iPhone is second.
- **Use the radio kit alone.** The big processor's firmware cannot run yet, and nine channels of EEG do not need it.
- **The radio has room to spare.** The signal needs about 0.13 Mbit/s, about a sixth of the air time at Bluetooth's basic speed (section 4).
- **Seven of the nine work packages can start now,** without any hardware, and be tested here. The other two need the kit.
- **A recorded or made-up signal must never be shown as live.** The app will label it on every frame (section 6).
- **All EEG belongs to the wearer.** None reaches the company, by any route.

**The risk to watch:** the link's encryption is prototype grade. That was accepted for a prototype only. An outside review must come before anything is sold (`OI-SIMFW-84`), and for this kit before anyone wears it (the principal, 2026-12-28).

## 2. What exists and what must be written

"Tested" means the tests pass on a computer. **Nothing here has run on real hardware.**

Paths starting `U/` are under `app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/`.

| Piece | State | Evidence | Least needed for a demonstration | Can wait |
|---|---|---|---|---|
| Amplifier driver (ADS1299) | **Exists, tested on a simulated chip, not wired up** | `firmware/hub_control/modules/np_mod_eeg.c:43-62` sets 500 samples a second and gain 24. Every pin-level function halts: `firmware/platform/src/np_platform_stub.c:348` | Real pin-level code for the kit | Changing gain in use |
| Two amplifier chips for nine channels | **Missing** | The channel count is fixed at 8: `firmware/common/include/np_shared_constants.h:65`. Oz has no channel: `firmware/hub_control/include/np_ppx_roles.h:16` | Two chips, one clock, nine channels | Other channel counts |
| Bias electrode drive | **Off in the driver** | `np_mod_eeg.c:58-60`; `OI-FWHUB-73`. Nothing sets the common reference input either | Turn both on, to match our board | Drive tuning |
| Reading samples | **Missing in the product. Bench version exists** | The start function is a halt (`np_platform_stub.c:361`). A MicroPython reader for a Raspberry Pi Pico streams samples: `hardware/bench/ads1299/reader.py:98-136` | Interrupt, sample count, buffer | - |
| Time stamps | **Bench version only** | `reader.py:111-136` gives each sample a number and a time, lost ones included. The product stamps blocks in milliseconds only: `firmware/hub_control/src/np_session_log.c:719-726` | A sample number from the amplifier's own beat, and one start time | Matching other sensors |
| Contact check | **Screen exists. Measurement missing** | Hub: `np_platform_stub.c:371` halts. App: `U/setup/SetupCoordinator.kt:118`. The app judges 8 electrodes and passes 6: `common/core/.../setup/SetupFlow.kt:41` | All nine and the reference, before recording | Checking during a recording |
| Filters for display | **Missing** | No filter for EEG found. The driver stores the mains-filter choice and does nothing with it: `np_mod_eeg.c`, `s_notch` | Remove slow drift and 60 Hz hum, on screen only | Artefact removal |
| Loose, flat or overloaded channel | **Exists, tested, not fed by anything** | `firmware/hub_control/src/np_ppx_detect.c`, `np_ppx_channel_trusted()`. Its limits are provisional | Re-use the idea, on nine channels | Validated limits |
| Lost data | **Bench version only** | `hardware/bench/ads1299/frames.py:35-60` | Show a gap as a gap | Refilling a gap |
| Bluetooth, kit side | **Written for this kit with ST's library, and it links. Never run on a chip** (`firmware/eeg_kit/radio/`). In the hub: rules exist, tested, no radio code | `firmware/hub_control/src/np_gatt_server.c` refuses reads on an unencrypted link. The radio functions halt: `np_platform_stub.c:747-754`. Largest message is 84 bytes: `np_gatt_server.h:81` | A radio kit's Bluetooth stack and two new data channels | Everything else in the hub's table |
| Bluetooth, app side | **Exists, never tried with a real device** | `U/ble/BleCentral.kt`; "None has been run on a device yet": `app/NeurOneUI/README.md:57` | One platform working | The rest |
| Pairing with a printed code | **Exists, tested, called by nothing** | `common/npps-core/src/hub_pairing.rs:40-45`; 12 public tests and 7 internal ones pass | Wire it to both ends | Owner and user roles |
| Encrypted session and messages | **Missing** | Same lines: "Nothing on any wire runs this yet"; `OI-SIMFW-71` | All of it | Changing keys during a session |
| Live display | **Missing** | No EEG drawing in the app. A drawn line exists for light pulses: `U/ui/PulseShapePicker.kt:90-98` | Nine traces, scale, clock, contact marks, live label | Frequency charts |
| Recording | **Missing** | Nothing in the app takes samples. The hub's logger can store blocks, but nothing calls it: `np_session_log.c:698` | Keep one session in memory, seal it at stop | Recording with no app |
| Recording file (EDF+) | **Only the first 256 bytes** | `firmware/edf/src/np_edf_writer.c:247`. No channel headers, samples or gap marks. No firmware outside its tests calls it | A full file that an independent reader opens | Research files |
| Storage of the person's data | **Exists, tested** | `U/session/SealedRecordings.kt:108`; deletion in `U/session/RecordingDeletion.kt`; export in `U/session/EdfDownload.kt:147` | Use as it is | Backup |
| Asking for the person's presence | **Exists, switched off** | `OFFER_PRESENCE_GATE = false` on every host; `OI-PRES-06`, `OI-PRES-07` | Computer's own login, and say so | Turning it on |
| Consent to record EEG | **Exists, tested** | `U/ui/OnboardingScreens.kt:106`; withdrawal in Settings | Tie the live screen to it | - |
| Label for simulated data | **Exists in the browser app only** | `U/ui/NeurOneApp.kt:145`; key `SIMULATED_HUB_NOTICE` | Extend to recorded data on every host | - |

EDF+ is a common file format for EEG. UHDR is the User Health Data Record: the wearer's own data.

### 2.1 What was run for this plan

| Test | Result, 2026-12-27 |
|---|---|
| `hardware/bench/ads1299/test_reader.py` | 7 of 7 pass, on Python. Not under MicroPython |
| `np_mod_eeg_tests`, `np_edf_tests`, `np_ppx_tests`, `np_gatt_server_tests`, `np_pairing_table_tests`, `np_sim_eeg_tests`, `np_clock_n657_tests` | All pass |
| `cargo test`, the pairing tests in `npps-core` | 12 public and 7 internal pass |
| **Trial build of the pairing for a small radio processor** (`thumbv8m.main-none-eabihf`, the STM32WBA55's core type) with the `clatter` handshake library | **Builds.** Done outside the repository. It proves that it compiles, not that it runs or fits |
| App tests (`:shared:desktopTest`) | **Not run.** The download server refused (error 429). The app rows above rest on reading the code |

## 3. The shortest honest path

### 3.1 Which app first

All five apps share one set of screens. The choice is only about radio, storage and the room.

| | Mac or Windows laptop | iPhone | Android phone |
|---|---|---|---|
| Bluetooth code | Exists. Built and tested on Linux with no radio | Exists. Built in the cloud, simulator only | Exists. Oldest of the three |
| Run with a real device | No | No | No |
| Pairing | macOS pairs by itself. **On Windows this is not known** (`OI-UI-KMP-03`) | The phone pairs by itself | The phone pairs by itself |
| Getting it onto the device | Installers built in the cloud. Unsigned, so a warning shows | Needs an Apple account and signing | A file can be installed directly |
| Fast tests here | **Yes, once the downloads work** | No. Needs a Mac | Partly |
| Recordings sealed | Yes | Yes | Yes |
| Seen by a room | **Best: large screen, easy to project** | Small | Small |

**Recommendation: a Mac laptop, on its own battery.** It has the shortest test loop and the best screen. Then the iPhone, with the same screens.

**First job with any kit:** a one-hour radio trial on the Mac, because no app has ever spoken to a real device.

### 3.2 Which processor soonest

| | Radio kit alone (budget: NUCLEO-WBA55CG) | Main processor kit alone (STM32N657) | Both |
|---|---|---|---|
| Our firmware today | None for this chip | Builds, but "IT IS NOT RUNNABLE": `firmware/application/src/np_app_main.c:11`. **120 hardware functions still halt**: `firmware/platform/include/np_sw02_platform_hal.h:210` | Both problems |
| Still open | Memory fit | `OI-FWHUB-55`, start-up header (`OI-FWHUB-60`), core supply (`OI-FWHUB-58`), storage pins (`OI-FWHUB-62`) | All of these, plus a link between the kits |
| Radio | Built in | None found in ST's product summary. To check in the manual | Yes |
| Enough speed for nine channels | Yes, by the sums in section 4 | Far more than needed | Yes |

**Recommendation: the radio kit alone.**

- The demonstrator needs no light, stimulation, storage or safety firmware. So it needs a small program of its own, not the whole hub.
- The amplifier code, the pairing and the encrypted link carry over to the helmet. The kit's own pin and radio code does not.
- **It does not move `OI-FWHUB-55` forward.** The main processor port stays a round 2 cost. Do not present this kit as progress on it.
- **Do not buy the second kit for the demonstrator.** The budget has two STM32N6570-DK boards, about $370. Buy them when the port starts.
- If the hardware design uses both kits, encryption should happen before the radio kit, so that the wire between them carries nothing readable.

### 3.3 What the software needs from the hardware

| Need | Why |
|---|---|
| Two ADS1299 chips, or one part with at least nine inputs | Nine sites. A second chip also leaves seven inputs spare |
| One clock and one start line shared by both chips | Otherwise channel nine drifts against the other eight |
| A separate select line for each chip | Settings differ: one runs the clock and bias, and spare inputs are switched off |
| A crystal clock, if it fits | The chip's own clock may be 0.5 % off at 25 °C (TI SBAS499C, p. 10). That is up to 3 seconds in a 10-minute recording |
| Bias and reference wiring stated on the drawing | `OI-FWHUB-73`. Software must match it |
| Bluetooth 5 with long packets, 2 Mbit/s if possible, and messages of 182 bytes or more | Section 4 |
| Radio chip: hardware random numbers, a direct-memory SPI port, a few settings kept without power | Encryption keys, steady sampling, the pairing record |
| At least 27 KB of free memory **after** the radio code is loaded | Two seconds of samples. The STM32WBA55CG has 128 KB in all ([board page](https://docs.zephyrproject.org/latest/boards/st/nucleo_wba55cg/doc/nucleo_wba55cg.html)). **The linked program leaves about 67 KB, samples already counted. Not measured on a chip** |
| A pairing button, a status light, and a label with an 8-digit code | The code proves that the app has reached the right kit |
| **No USB cable while anyone wears the net** | It could join the wearer to the mains. Data goes by radio only. A case that covers the USB socket makes this certain |
| Battery level readable by the chip | To warn before it stops |

## 4. The link

### 4.1 How it is protected

`CLAUDE.md` §23 says that nothing crosses in the clear, not even in a test. §22 says that this code is written once, in Rust.

1. **Bluetooth's own encryption is not used in this kit** (the principal, 2026-12-28, on the condition that an outside reviewer checks our own encryption **before any person's signals are sent**). It needs a stored key by which a phone would recognise the kit, and it is not proof of who is at the other end. The sealed channel below protects everything that is sent.
2. **Pairing:** the person types the code from the label. This part is written (`hub_pairing.rs`).
3. **Session start:** both ends prove their keys and make new ones. To write. Two libraries passed the project's checks on 2026-12-11 (NP-SIM-FW-001 §38.4). `clatter` needs less memory and is the first to try.
4. **Messages:** each one is sealed and numbered. A changed, repeated or old message is refused. A missing number is a gap. The number is sent openly, so that one lost message does not end the session.
5. **Commands** (start, stop, contact check) travel inside the same sealed channel.
6. **Keys** stay on the kit and the laptop. The company never has them.

**Known limits, to be stated plainly:**

- The kit's keys sit in a development board. Someone holding it could read them. That is acceptable for our own kit, not for a product.
- The libraries have had no outside review. That is allowed for a prototype only (`OI-SIMFW-84`), and only with test signals until the review is done.
- Ten wrong codes lock pairing for good (`OI-SIMFW-81`). For this kit, reloading the firmware clears it.
- Not every secret is wiped from memory (`OI-SIMFW-86`).

**Until steps 3 and 4 work, no person's EEG goes over the link.** Bring-up uses the amplifier's built-in test signal or a resistor network.

### 4.2 Data rate

| Step | Sum | Result |
|---|---|---|
| Nine channels | 9 × 3 bytes × 500 a second | 13,500 bytes/s, 108 kbit/s |
| Chip to processor (two chips, all 16 inputs and status) | 2 × 27 bytes × 500 a second | 27,000 bytes/s, 216 kbit/s |
| Time on that wire at 2 MHz | 54 × 8 bits / 2 MHz, every 2 ms | 0.216 ms, 11 % |
| Added to each message | 10 open (type, version, number) + 8 sealed (sample number, count, flags, contact) + 16 seal | 34 bytes |

| Room in one Bluetooth message | Samples in it | Message size | Messages a second | Rate | Time to fill |
|---|---|---|---|---|---|
| 182 bytes | 5 | 169 bytes | 100 | 135 kbit/s | 10 ms |
| 244 bytes | 7 | 223 bytes | 71.4 | 127 kbit/s | 14 ms |
| 512 bytes | 17 | 493 bytes | 29.4 | 116 kbit/s | 34 ms |
| 20 bytes (oldest standard) | None fits | - | - | **Refuse, and say why** | - |

**Air time:** at 1 Mbit/s, a 223-byte message takes about 2.3 ms with its reply and pauses. At 71.4 a second that is **about 17 % of the time**. The real figure in a crowded room must be measured.

**Storage:** ten minutes is 8.1 MB raw, or 5.4 MB in a 16-bit file.

### 4.3 Delay from scalp to screen

| Part | Estimate | Basis |
|---|---|---|
| Amplifier's own filter | 3 ms | Worked out: one and a half samples |
| Filling a message | 10 to 34 ms | Table above |
| Waiting for a radio slot | 15 to 45 ms | Judgement. The laptop or phone decides |
| Smoothing buffer in the app | 100 ms | Judgement. Hides uneven arrival |
| Display filter and screen | 20 to 40 ms | Judgement |
| **Total** | **About 0.15 to 0.25 s** | To be measured |

**No limit is needed.** Nothing acts on the signal. This delay must not be quoted for closed-loop use.

### 4.4 Two signal facts that shape the work

- **A 16-bit file cannot hold the raw signal well.** The amplifier's range is ±187.5 mV (4.5 V / 24). Split into 65,536 steps, each is 5.7 µV, which is too coarse for EEG. So the EDF+ file needs slow drift removed first, and must say so in its header. The full 24-bit samples should be kept as well, sealed.
- **The contact check can use the amplifier itself.** It can send 6 nA, alternating at 7.8 Hz or 31.2 Hz (SBAS499C, p. 10 and p. 49). **The kit uses 7.8 Hz:** at 31.2 Hz the body's own capacitance spoils the reading. Across 50 kΩ that gives 300 µV, which is easy to read. Its current is accurate to only ±20 %, so the kit measures that current each time. The app then shows a word and an upper figure in kΩ. It sits inside the EEG band, so it runs **before** recording. The safety reviewer must accept this current before anyone wears the net.

## 5. Data rules

| Rule | What it means here | Source |
|---|---|---|
| Everything read from the wearer is theirs | Samples, contact results, filters' output, notes and pictures of the screen are all UHDR | `CLAUDE.md` §5.1 |
| The company never gets it | No upload, crash report, analytics event, support file or test file holds any. The demonstrator builds with analytics off | §5.1; `REQ-SW03-07` |
| Consent comes first | No live view and no recording until the wearer accepts the EEG release in the app. Withdrawing stops both at once and deletes nothing | `REQ-ONBOARD-04`; `REQ-SW03-37` |
| Each wearer has their own profile | No profile open, no recording | `REQ-SW03-47` |
| Recordings are sealed | Written to disk only after sealing. A crash loses the recording and never leaves a readable copy | `REQ-SW03-87` |
| Export is the wearer's act | The app says that the exported copy is not protected | `REQ-SW03-87` |
| Memory is cleared | The kit wipes its buffers at stop and when the link drops | `REQ-FWHUB-84` |
| No wearer's recording enters the repository | Test signals are made by a formula | §5.1 |

**You are both the wearer and the company's principal.** Showing your own EEG is your choice as the wearer. It must not become a company file by habit. Keep it on your own profile and laptop.

**On a public screen:**

- **May show:** live traces, contact marks, the clock, lost-data count, the labels, and a short statement of what the kit is.
- **Must not show:** the wearer's name, profile, past sessions, any score, any reading of mood, sleep, health or ability, and any picture of a finished helmet beside the trace.
- **The wearer decides each time,** and can blank the screen with one key.
- **Say no to viewers who ask what a trace means about the wearer.**
- **Filming is separate.** A video of the trace cannot be taken back. The app's EEG release covers collecting the signal, not publishing it. Ask counsel for a short written release for each film or photograph.
- **Nobody but you wears it** until the adviser answers ([BUDGET.md](../../../purchasing/BUDGET.md) §2).
- **Screen capture:** the app blocks capture on private screens on Android, which would also blank some projectors (`REQ-SW03-36`). A Mac has no such block.

## 6. Recorded and simulated signals

They are for finding faults. **They may never be:**

- shown as live, or shown without a label, even for a moment;
- used if the live demonstration fails, unless the presenter says so first and the label is on screen;
- used in a campaign video, a grant or an investor paper as evidence that the kit works;
- used as proof of noise, contact quality, delay or safety. No simulator output is verification evidence (`REQ-SIMFW-06`).

**How the software enforces it:**

- The word **LIVE** appears only while sealed messages from a paired kit are arriving. The kit marks each message as "electrodes", "test signal" or "contact check". Only "electrodes" may be live.
- Anything else has a full-width band on every frame: "Recorded signal, not live" or "Simulated signal, no person".
- If data stops for one second, LIVE goes and the trace stops. It never loops. One second is a choice, to be justified when the row is written.
- The recording file carries the same source word.
- The public build leaves out the simulated source altogether.

## 7. Work packages, in order

**Size** is new code with its tests: S is under 500 lines, M is 500 to 1,500, L is 1,500 to 3,000. These are judgements. Claude's writing time is minutes to an hour or so for each; builds, tests and fixes take longer. **The calendar is set by the kit, the board and people's checks, not by the code.**

| No. | Package | Files to change or add | Size | Here, without hardware | Needs the kit |
|---|---|---|---|---|---|
| 1 | **Requirements first.** Write the missing rows of section 8 | `docs/np_sw_001.md`, `docs/np_fw_hub_001.md` and a fragment in `docs/revisions/` | S | All | - |
| 2 | **Shared link in Rust.** Move the pairing to a crate that small chips can use. Add session start, sealed messages and the EEG message layout | New crate under `common/` (name to choose); `common/npps-core/src/hub_pairing.rs`; `common/Cargo.toml`; `docs/np_soup_rust_001.md` | L | All: both ends talk in one test, with loss, repeats, changes and wrong codes. Build for the chip | Speed and memory |
| 3 | **Signal code in Rust.** Drift and hum filters, gap finder, contact arithmetic, flat and overloaded checks | Same crate; `common/npps-core/src/api.rs` for the apps | M | All: made-up signals with known answers | Agreement with resistors |
| 4 | **Amplifier for two chips.** Nine channels, bias, reference, contact current, test signal, sample count | `firmware/hub_control/modules/np_mod_eeg.c`; `np_shared_constants.h`; `np_sw02_platform_hal.h`; `firmware/platform_sim/src/np_sim_eeg.c` and tests | M | Register settings, frames and faults on a simulated pair | Everything about real signals |
| 5 | **App: receive and draw.** New data channels, key storage, pairing screen, live screen, labels, blank key | `common/npps/constants.json` then `bun scripts/sync-constants.ts`; `U/ble/NeurOneGattManager.kt`; new `U/eeg/`; `common/btle-jni` if speed needs it; all eleven `locales/*.json` | L | Drawing, gaps, labels, consent and pairing with a pretend kit | Radio speed and pairing |
| 6 | **App: record and export.** Keep raw samples, write full EDF+, seal, delete | New EDF+ body writer beside the header rules; `U/session/EdfDownload.kt`; `U/session/SealedRecordings.kt` | M | All: open the file with an independent EDF+ reader and compare | One real recording |
| 7 | **Pretend kit.** A program that runs packages 2 to 4 on a computer and feeds the app | `firmware/platform_sim/`; test code in `:shared` and `:desktop` | M | All | - |
| 8 | **Kit program.** Start-up, sampling, radio, button, light, battery, buffer wipe | New folder `firmware/eeg_kit/`; its build in CI | M | It builds. Logic tests on a computer | **Nearly all testing** |
| 9 | **Joining up and measuring.** Radio trial, test signal, resistors, one-hour run, walk-away, then you as wearer | Fixes; results in `hardware/design/demonstrator/` | M | - | All |

**Order:** 1, then 2 and 3, then 4 to 7, then 8. **Start 8's radio trial as soon as one kit arrives,** with made-up data and package 2's sealing.

**A useful early step:** the maker's amplifier kit (B251, about $240) has one 8-channel chip. It proves reading on eight channels before our board exists. The ninth channel waits for our board.

**The old bench reader** stays a bench tool. No person is ever connected to it.

### 7.1 Tests and the requirements they name

These requirements exist today. A test may name only the parts that its code meets.

| Package | Existing requirements |
|---|---|
| 2 | `REQ-SIMFW-40`, `REQ-SIMFW-41`, `REQ-SIMFW-42` (pairing only); `REQ-FWHUB-94` to `REQ-FWHUB-96` if the kit keeps the hub's pairing table |
| 3 | `REQ-FWHUB-69` (when a channel is not trusted), for that idea only |
| 4 | `REQ-FWEEG-01` (a lost stop), `REQ-FWEEG-02` (500 a second), `REQ-FWHUB-78` and `REQ-FWHUB-120` (refuse bad settings), `REQ-SIMFW-13` |
| 5 | `REQ-FWHUB-81` (encrypted link), `REQ-SW03-15`, `REQ-SW03-31`, `REQ-SW03-85` (Bluetooth), `REQ-ONBOARD-04`, `REQ-SW03-37`, `REQ-SW03-47` (consent and profiles) |
| 6 | `REQ-SW02-02` (no name, birth date or sex), `REQ-SW03-27`, `REQ-SW03-87`, `REQ-SW03-37` |
| 7 | `REQ-SIMFW-06`, `REQ-SIMFW-19` |
| 8 | `REQ-FWEEG-01`, `REQ-FWEEG-02`, `REQ-FWHUB-81`, `REQ-FWHUB-84` |

### 7.2 What the bench must show before a public showing

- The amplifier's test signal arrives with the right size and speed.
- Resistors of known value give the right contact result.
- One hour with every sample counted, and every loss shown.
- A captured radio trace shows nothing readable. A wrong code is refused.
- The noise figure, with inputs shorted, read by the EEG specialist.
- The label tests of section 6, on the real kit.
- The safety check of the board, battery and net. **This comes before any wearer.**

## 8. Requirements that are missing

No numbers are proposed. Each row must first say what fails without it and where that comes from (`CLAUDE.md` §18).

| Missing requirement | Needed by |
|---|---|
| Session start and sealed messages: order, repeats, loss, end of session | 2, 5, 8 |
| Live EEG message: contents, sample number, source mark, refusal of a link too small to carry it | 2, 5, 8 |
| Both chips sample together, on nine channels | 4 |
| Bias and reference settings match the board | 4 |
| Every lost sample is shown as lost, on screen and in the file. None is filled in | 3, 5, 6 |
| How exact the sample times are | 4, 6 |
| Contact check by the amplifier: method, current, words shown, not run while recording | 3, 4, 5 |
| Display filters change only the picture, and the screen names them | 3, 5 |
| LIVE, recorded and simulated labels in the app, on every host | 5, 6, 7 |
| Live EEG needs the EEG release, and stops when it is withdrawn. `REQ-SW03-37` covers the withdrawal, not the live screen | 5 |
| The body of the EDF+ file: scale, filter text, gaps, source | 6 |
| **The app may make a recording itself.** `REQ-SW03-27` says that the app keeps the file "as the hub made it". Here the kit makes no file | 6 |
| The kit says that it is an EEG kit, not a helmet, and holds no stimulation code | 5, 8 |

## 9. Decisions for you

| No. | Question | Recommendation |
|---|---|---|
| 1 | Which app first? | Mac laptop, then iPhone |
| 2 | One kit or two? | The radio kit alone. Leave the main processor kits for round 2 |
| 3 | May the app make the recording file? | Yes, for this kit, with the same privacy header rules |
| 4 | Must the full encrypted link work before any person's EEG crosses it? | Yes. `CLAUDE.md` §23 allows no test exception |
| 5 | May your live EEG be shown and filmed? | Live: your choice each time. Film: only with counsel's release |
| 6 | Computer login only, or our own presence check too? | Login for the demonstrator, stated on screen. The check stays off until its device runs pass |

## 10. Not known

- Whether the radio code, encryption and sample buffer fit together in the radio chip's memory.
- Whether Bluetooth keeps up in a crowded room.
- What the Bluetooth maker's licence allows, and whether it meets the project's library rules.
- How much hum and movement the net picks up. Software can hide hum on a screen. It cannot make a bad signal good.
- Whether alpha waves will be visible on the day.
