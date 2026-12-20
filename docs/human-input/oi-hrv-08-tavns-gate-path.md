# Question for Firmware: OI-HRV-08, does the taVNS gate drive the hub's stimulator, or a second path?

**Status:** DRAFT, not sent. Drafted 2026-12-10, recommending Q1 A and Q2 A. Not a [controlled document](../GLOSSARY.md#controlled-document); see
`docs/human-input/README.md`.

**GitHub issue:** [#1410](https://github.com/stevehickman/NeuroPulse/issues/1410).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-HRV-08` in `docs/status/pending-decisions.md`; owning entry `NP-FW-HRV-001`
§11). Drafted from the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:** Firmware, the item's decision owner. The [safety MCU](../GLOSSARY.md#safety-mcu) firmware owner is copied, because option B needs an enable
line the [MCU](../GLOSSARY.md#mcu) owns.

**Response needed:** an option for each question, a short rationale (`CLAUDE.md` §18), anything that would reopen it,
and a name, role and date.

## 1. The question

In a `tavns_sync` session the [HRV](../GLOSSARY.md#hrv) library opens a stimulation gate during each inspiration it detects from the pulse
signal. The library is configured from its own defaults, never from the protocol:
- the hub creates the session with the [taVNS](../GLOSSARY.md#tavns) frequency and current left at zero;
- so the gate arms at 25 Hz and 0.5 mA (`NP_TAVNS_DEFAULT_*`), whatever the `vns_hrv` block authored;
- meanwhile the hub's own stimulator runs the authored values.

No stimulus follows today, because the gate's enable and disable are empty (`OI-HRV-01`) and nothing ticks the session
(`OI-HRV-07`). The session is reachable since the compiler fix of 2026-12-09 (`REQ-NPPS-47`). The choice has to be made
before the taVNS [HAL](../GLOSSARY.md#hal) is built.

Plain form: **when the gate opens, what delivers the stimulus, and with whose numbers?**

## 2. What is known (read in the code on `main`, 2026-12-10)

| Where | What it does |
|-------|--------------|
| `firmware/hrv_biofeedback/include/np_hrv_types.h:162-163` | `np_hrv_session_config_t` has `tavns_freq_mhz` and `tavns_current_ua` |
| `firmware/hrv_biofeedback/include/np_hrv_config.h:55-56` | The defaults: `NP_TAVNS_DEFAULT_FREQ_MHZ` 25000 (marked "not a bound", `OI-VNSCLIP-08`) and `NP_TAVNS_DEFAULT_CURRENT_UA` 500. A pulse width of its own, `NP_TAVNS_PULSE_WIDTH_US` (250), sits beside them |
| `firmware/hub_control/modules/np_mod_vns.c`, `vns_hrv_session_start()` | Zeroes the config, sets `protocol` and `duration_s`, and never sets the two taVNS fields |
| `firmware/hrv_biofeedback/src/np_hrv_session.c:150-152` | A zero field selects the default |
| `np_mod_vns.c`, the block's stimulus | `np_mod_vns_hal_stim_set(side, freq_mhz, amp_ua, pw_us)` with the authored values, after the impedance check, and refused above the 40 mA stop-gap rather than clamped (`REQ-FWHUB-78`) |
| `np_hrv_tavns_sync.c` | The gate calls an enable and a disable callback (`np_platform_tavns_enable`, `np_platform_tavns_disable`, empty, `OI-HRV-01`) and tracks `safety_mcu_granted` |

So one session can name two stimuli: the hub's, with the authored frequency, current and pulse width, and the library's,
with its defaults.

## 3. Questions

**Q1. What the gate drives.**
- **A. The hub's own stimulator (recommended).** Gate-on calls `np_mod_vns_hal_stim_set()` with the block's authored
  values, and gate-off calls `np_mod_vns_hal_stim_stop()`. The stimulus then passes through every control a [VNS](../GLOSSARY.md#vns) session
  already has:
  - the safety MCU's enable line and its waveform-aware [charge ceiling](../GLOSSARY.md#charge-ceiling), 40 µC/cm² per phase (`CLAUDE.md` §4.2);
  - the contact confirmation;
  - the 40 mA refusal.
- **B. A second path through the library's callbacks.** `np_platform_tavns_enable` drives a separate enable. That is a
  second stimulation enable, which `CLAUDE.md` §4.2 puts under the safety MCU. It would need its own Class C line, its own
  charge accounting and its own contact check. And the stimulus would be specified twice, once by the hub and once by the
  library.

**Q2. How the authored values reach the gate.**
- **A. One source: the block (recommended).**
  - Under Q1 A, the library's gate only times the stimulus, and its frequency, current and pulse-width fields are retired
    or set from the block at `vns_hrv_session_start()`.
  - The library's current window (100 µA to 40 mA in the header comment) and the hub's 40 mA refusal become one rule, kept
    in one place.
  - A zero then means "not authored" and refuses the session; it does not select a default (`OI-HRV-05` already refuses
    an out-of-window current).
- **B. Copy the block's values into the library's config and keep both paths.** Fixes the 25 Hz and 0.5 mA, but leaves
  two definitions of one stimulus to drift apart. The pulse width stays the library's.

## 4. Recommendation

**Q1 A, Q2 A.** One stimulator and one set of numbers. The gate decides only when, and every existing control decides
whether and how much. B would build a second stimulation path that `CLAUDE.md` §4.2 would then require to be made as safe
as the first.

## 5. What follows a ruling (not started)

1. **A requirement row** in `NP-FW-HRV-001` (`CLAUDE.md` §18, §21): the gate runs the authored values. *What fails
   without it:* the stimulus the person receives is not the one the protocol states.
2. **Firmware:** the gate's callbacks bound to the hub's stimulator (`OI-HRV-01`), a task that feeds and ticks the session
   (`OI-HRV-07`), and the library's own stimulus constants retired or set from the block.
3. **The test the item names:** a `tavns_sync` session gates the authored frequency, current and pulse width
   (`@verifies`).

## 6. What I need back

- An option for Q1 and Q2.
- A sentence of rationale for each.
- Anything that would reopen it, for example a hardware reason the gate cannot switch the hub's stimulator fast enough
  for one inspiration.
- Your name, role and the date.
