# Offline Fault Explanation

**Project:** NeurOne

**Document:** NP-SW-FAULTMSG-001

**Revision:** 9

**Date:** 2026-12-15

**Status:** DRAFT — **decided by the principal (§9); implemented in the safety MCU, the hub and both apps, not yet verified on hardware.** The hub now builds and publishes CVNS_FAULT_STATUS (§9.6), and since 2026-09-25 the hub's GATT server carries it (`np_gatt_server.c`, GitHub #381); what is still missing is the BLE host stack under that server (two platform seams) and the UHDR storage glue (OI-LOG-05..07 — its littlefs parameters, OI-LFS-05, were decided 2026-09-24 by NP-SOUP-LFS-001 Rev 4 §13.1)

**Effective Date:** —

**Author:** NeurOne Systems Engineering

**Approved By:** Principal (decisions §9.1, 2026-09-22) — document approval pending

**References:** [CLAUDE.md](../CLAUDE.md) §4.2 (safety MCU owns the enable lines; cervical VNS cardiac interlock), §4.5 (USB-C power only, no battery), §4.6 (Autonomous), §4.7 (status LED), §5.1 (UHDR/SHDR; redaction shape), §17 (firmware renders no text); [NP-FW-CVNS-001](np_fw_cvns_001.md) §3.5, §5.4, §5.5; [NP-HW-CVNS-001](np_hw_cvns_001.md) `REQ-CVNS-09`; [NP-REG-CVNS-001](np_reg_cvns_001.md) §7.3, §7.4 (added in PR [#370](https://github.com/stevehickman/NeuroPulse/issues/370), merged 2026-09-22); [NP-RISK-002](np_risk_002.md) RISK-25; `OI-ACC-07` ([`docs/status/pending-decisions.md`](status/pending-decisions.md)); [`firmware/safety_mcu/src/np_cardiac_interlock.c`](../firmware/safety_mcu/src/np_cardiac_interlock.c), `np_fault_latch.c`, `np_safety_main.c`; [`firmware/cervical_vns/src/np_cvns_session.c`](../firmware/cervical_vns/src/np_cvns_session.c), `include/np_cvns_types.h`; [`firmware/hub_control/include/np_hub_types.h`](../firmware/hub_control/include/np_hub_types.h); `app/ios/NeurOne/Session/EDFDownloader.swift`

**Related Issues:** PR #370, merged (cervical gel pad alert and the user-doc Autonomous route this proposal completes)

**Gate:** N/A

**IEC 62304 Class:** Touches SW-01 Class C (safety MCU, §4.3), SW-02 Class B (hub, cervical library) and the apps

**Supersedes:** None — new document.

**Change Summary:** Rev 3 (2026-09-23) — **the hub side of P3 is built (§9.6).** A Class B module keeps each user's recent cervical faults across power loss, builds the `CVNS_FAULT_STATUS` frame byte-for-byte as the apps parse it, publishes it on change, and handles the `CVNS_REENABLE_CONFIRM` and `ACTIVE_USER` writes. The BLE GATT server and the UHDR storage glue remain platform seams. Rev 2 (2026-09-23) — records the principal's decisions (§9.1): P1 chosen, P2–P4 accepted, a cardiac cutoff withholds cervical VNS only, and it is held per user with a blanket warning to every user of the device. Adds §9 (what was built, the per-user model, the NV log, the wire formats, what is not verified) and updates §6 for the two bits that now cross to the app. Rev 1 (2026-09-22) — first draft, at the principal's request: explain faults that happened while no phone was connected, from the device's own logs, when a phone next connects. Records three findings the design depends on (§3), the first of which is a safety gap in the cardiac lockout.

**Review Cadence:** On principal decision; again when any §7 item closes.

---

## 1. The problem

In Autonomous the headset runs a pre-programmed protocol from a [USB-C](GLOSSARY.md#usb-c) power bank, with no phone
(CLAUDE.md §4.6). It has no text of its own (CLAUDE.md §17). Its only fault signal is one [LED](GLOSSARY.md#led) state
that is the same for every fault: a red blink on the power LED (CLAUDE.md §4.7;
`np_led_state_t` has three values: idle, session, fault). So the wearer learns *that* something
failed, but not *what* failed or *what to do*.

The user doc now routes this to the phone. The proposed [IFU](GLOSSARY.md#ifu) text (`NP-REG-CVNS-001` §7.4, merged in PR #370)
says: if the red light blinks without the app, stop, connect your phone and start again from the
app. That works for a gel pad fault, because starting again re-runs the pad check and the app names
the side. It does not work for a **cardiac cutoff**. §7.3 says not to restart after one without
medical advice, but the wearer cannot tell the red blink was cardiac, and the app is not told about a
fault that happened while it was not connected.

[The principal](GLOSSARY.md#the-principal)'s question (2026-09-22): the device logs its faults — why not use the log when the
phone connects? **This proposal does that.** Writing it up turned up a more basic problem first
(§3, F1).

## 2. What already exists

| Piece | Where | What it gives us |
|---|---|---|
| Cervical session record, written at the end of every session including a fault | `np_cvns_session_record_t` (`np_cvns_types.h`); written by `session_advance_to_fault()` (`np_cvns_session.c`) to the [UHDR](GLOSSARY.md#uhdr) partition | Montage, stimulation parameters, `cutoff_occurred`, [HR](GLOSSARY.md#heart-rate) baseline, time of cutoff, left/right impedance, `abort_reason` |
| [SHDR](GLOSSARY.md#shdr) fault summary | `shdr_summary.fault_reason` (same function) | The fault kind (`np_cvns_fault_reason_t`: HR change, R-peak data loss, [watchdog](GLOSSARY.md#watchdog), [safety MCU](GLOSSARY.md#safety-mcu)), with no timing |
| Both on [eMMC](GLOSSARY.md#emmc) | UHDR and SHDR partitions (CLAUDE.md §4.1) | **Survives power loss**, unlike anything held in RAM |
| Download on reconnect | `EDFDownloader.swift` (Download) | Fetches a session's [EDF+](GLOSSARY.md#edf) file and parameter log over USB-C, per session ID, when asked |
| Safety MCU [fault latch](GLOSSARY.md#fault-latch) | `np_fault_latch.c` | Last fault status and slot. Survives a warm reset and is reported on the first heartbeat after it. **Cleared by a power-on reset** |

What is missing is the other half: **nothing reads these records to tell the wearer what
happened**, and nothing runs at connect, before a session can start.

## 3. Findings the design depends on (verified against the code, 2026-09-22)

### F1 — Unplugging the power bank clears the cardiac lockout (safety gap)

After a cardiac cutoff, the safety MCU refuses re-enable for 30 s, then requires app confirmation
and a repeat impedance check (NP-FW-CVNS-001 §5.4 step 2c; `REQ-CVNS-09`; CLAUDE.md §4.2).
**That state is held in RAM and does not survive a power cycle:**

- `s_lockout_active` in `np_cardiac_interlock.c` is a plain static, reset to `false` by
  `np_cardiac_interlock_init()`, which `np_safety_main.c` calls on **every** boot.
- The fault latch lives in a [SRAM](GLOSSARY.md#sram) section that a warm reset keeps and **a power-on reset clears**
  (`np_fault_latch.c` header).
- The headset has **no battery** (CLAUDE.md §4.5), so unplugging the power bank *is* a power-on reset.

**Consequence.** In Autonomous, a wearer who has a cardiac cutoff and then unplugs and re-plugs the power
bank gets a device with no memory of it. A new session can arm the baseline and enable cervical
stimulation again, **with no app confirmation at all**. `REQ-CVNS-09`'s confirmation step holds only
while the device stays powered.

Nothing else stops it. `NP_PROTO_FLAG_AUTONOMOUS` is defined in `np_hub_types.h` and **read
nowhere**, so nothing keeps [cervical VNS](GLOSSARY.md#tcvns) out of an autonomous protocol.

This is not recorded in NP-RISK-002 RISK-25, NP-FW-CVNS-001 or NP-HW-CVNS-001. Deciding what to do
about it is an [ISO 14971](GLOSSARY.md#iso-14971) decision, and it is the most important item here (`OI-FAULTMSG-01`).

### F2 — The session record cannot tell a cardiac cutoff from other interlock faults

`np_cvns_session_tick()` maps **every** interlock fault to `NP_CVNS_ERR_CARDIAC_CUTOFF`, so
`cutoff_occurred = 1` for a heart-rate change **and** for R-peak data loss, a watchdog expiry or a
safety-MCU refusal. The interlock's real `fault_reason` goes only to the SHDR summary. And
`cutoff_hr_at_event_x10` is never written anywhere. So the one record the user owns cannot say
which fault happened. An app reading it would call a lost R-peak signal a cardiac cutoff. (This is
the "residual" `np_mod_cvns.c` already records, and it is wider than that note says.)

### F3 — The download path is history, not a gate

`EDFDownloader` fetches one session at a time, on request, over USB-C. It is built for session
history. Nothing on connect asks "did anything go wrong since you last saw me?" before the app offers
a session.

## 4. Proposal

Four parts, each owned by the layer that already owns the behaviour.

### P1 — Close F1 where the interlock lives (safety MCU, Class C) — recommended

Make the cardiac lockout survive power loss. On a cardiac cutoff, the safety MCU also writes a
**"cutoff not yet acknowledged"** flag to its own flash (the [STM32G071](GLOSSARY.md#stm32g071) has 128 KB, and cutoffs are
rare, so wear is negligible). At boot it reads the flag, and while it is set it **refuses the CVNS
enable** until the app confirmation that `REQ-CVNS-09` already requires arrives, together with the
repeat impedance check. Clearing the flag is the existing re-enable path, not a new one.

Why here: CLAUDE.md §4.2 puts every stimulation enable line under the safety MCU, and says no app-side
path may bypass it. Only the safety MCU can make the lockout hold in every mode, including one with
no phone.

**Alternative (P1b), weaker:** keep cervical VNS out of autonomous protocols. The app and web
compilers reject a cervical block when the autonomous flag is set, and the hub refuses one at load.
That is Class B enforcement of a Class C property. It also removes Autonomous cervical use entirely,
which is a product decision. It could be added *as well as* P1, but not instead of it.

Either way, the flag carries no timing and is never reported to SHDR. Whether it is set is itself
cardiac information, so it stays device-internal like the fault latch's `tick_ms` (CLAUDE.md §5.1).

### P2 — Record the fault kind in the user's own record (cervical library, Class B)

- Carry `np_cvns_fault_reason_t` in `np_cvns_session_record_t`, using one of its three reserved bytes.
- Set `cutoff_occurred` **only** for `NP_CVNS_FAULT_HR_CHANGE`.
- Write `cutoff_hr_at_event_x10`.

The record stays UHDR and its size is unchanged. The SHDR summary does not change.

### P3 — A fault summary on connect (hub + app)

When the app connects, it asks the hub for the cervical session records the user has not yet
acknowledged. Each record names its session by the session's random UHDR ID, which carries no
timestamp and joins to nothing; the app numbers the user's sessions itself, across every helmet,
and keeps which faults were read session by session (`NP-SW-001` `REQ-SW03-83`; `OI-PRIV-41` Q1;
the device session counter until Rev 8).
Those records are the user's own UHDR, read by the user's own phone. Nothing goes to [NeurOne](GLOSSARY.md#neurone). The
transport can reuse the existing parameter-log download over USB-C. Over [Bluetooth](GLOSSARY.md#bluetooth) it needs a small
request/response pair. Choosing between them is `OI-FAULTMSG-03`.

**The summary runs before the app offers any session.** It is a gate, not a history screen.

### P4 — Explain, then gate (apps)

For each unacknowledged fault, the app shows what happened and what to do, **before** it offers a
cervical session:

| Logged fault (after P2) | What the app says | Before cervical stimulation can start again |
|---|---|---|
| HR change (cardiac cutoff) | Stimulation stopped because the heart rate changed. §7.3's text: do not use cervical stimulation again without medical advice | Acknowledgement, **and** P1's safety-MCU confirmation path |
| R-peak data loss | Stimulation stopped because the heart-rate signal from the ear clip was lost. Check the ear clip is on and its pads are in contact | Acknowledgement |
| Pad contact (pre-enable or mid-session) | Which side of the neck, from the record's impedance and montage fields, like the live alert in PR #370 | None beyond the live pad check |
| Watchdog / safety MCU | Stimulation stopped for a device fault; contact support if it repeats | Acknowledgement |

All text goes in `locales/*.json` (CLAUDE.md §17). The wording in the table is only the intent.

### P5 — Then change the user doc

Once P1–P4 exist, `NP-REG-CVNS-001` §7.4's no-app paragraph becomes "connect your phone and open
the NeurOne app; it will tell you what happened before you use the device again", and §7.3's
cardiac warning gains the same route. Until then, the PR #370 text stands.

## 5. Scope

**In:** cervical VNS, because it is the only modality whose restart rule depends on knowing which
fault happened. **Not in, yet:** the other modalities' faults. P3 and P4 are built to extend to them;
listing them is a follow-on once this shape is accepted. **Not proposed:** tone or LED fault codes.
The user doc already routes Autonomous faults to the phone (principal, 2026-09-22), and this proposal
makes that route tell the truth.

## 6. Privacy

Everything the app shows comes from UHDR records on the user's own device, read by the user's own
phone. No new SHDR field is added. The app's "last acknowledged session" pointer is a session
counter with no timestamps, held on the phone, one per profile.

**Rev 2 — two bits now leave the safety MCU, to the app only (§9.3).** P1's flag is still never
reported to SHDR, never timed and never logged by the hub. But the per-user decision (§9.1) needs the
app to know (a) whether the *active* user's cervical VNS is withheld and (b) whether *anyone* on the
device has an outstanding cutoff. Bit (b) is shown to every profile as the blanket warning. **That
is a disclosure, chosen by the principal:** anyone who connects to a shared device learns that
*someone* who uses it had a cardiac cutoff. It never says who. The alternative was letting a person
switch profiles to get round their own block without any prompt. The per-user identity sent to the
device is an opaque tag derived from a random profile UUID, with no name (§9.2).

## 7. Open items raised

| ID | Item | Owner |
|---|---|---|
| **OI-FAULTMSG-01** | *(Rev 2: **decided — P1**, implemented §9.4; open until hardware-verified and RISK-25 is re-scored.)* **The cardiac lockout does not survive a power cycle (F1)**, so in [Autonomous operation](GLOSSARY.md#autonomous) an unplug and re-plug restarts cervical stimulation with no app confirmation, and nothing keeps cervical VNS out of autonomous protocols. Decide P1, P1b or both. Record the hazard under RISK-25 (NP-RISK-002 §4) and in NP-FW-CVNS-001 §5.4. **Must close before cervical VNS ships** | Safety + FW + Quality (ISO 14971) |
| **OI-FAULTMSG-02** | *(Rev 2: **implemented**, commit "Cervical VNS: record the real fault kind", §9.4.)* The UHDR session record cannot tell a cardiac cutoff from other interlock faults, and `cutoff_hr_at_event_x10` is never written (F2). P2 | FW |
| **OI-FAULTMSG-03** | *(Rev 3: **the hub builds, persists and publishes the frame and handles both writes, §9.6**; the [GATT](GLOSSARY.md#gatt) server's table and dispatch exist since 2026-09-25 (#381), so what remains is the platform: the [BLE](GLOSSARY.md#ble) host stack under it (`np_gatt_hal_register`/`_notify`) and the UHDR blob store (OI-LOG-05..07; the UHDR instance's parameters, OI-LFS-05, are decided — NP-SOUP-LFS-001 Rev 4 §13.1 — so what remains is the file glue, not a decision). Rev 2: transport chosen — Bluetooth GATT 0x0014/0x0015/0x0016, §9.3.)* Choose the connect-time transport for the fault summary: USB-C parameter-log download, a Bluetooth request/response pair, or both (P3) | FW + App |
| **OI-FAULTMSG-04** | *(Rev 2: **apps implemented** on iOS and Android, §9.4; P5, the user-doc change, waits until the hub publishes the summary.)* App gate and fault text on iOS and Android (P4), then the user-doc change (P5) | App + Regulatory |

## 8. Decisions requested

1. **F1:** P1 (persist the lockout in the safety MCU), P1b (no cervical VNS in Autonomous operation), or both.
   This is the decision that matters most, and it stands on its own whatever happens to the rest.
2. Accept P2–P4 as the shape of the offline-fault explanation, cervical first.

## 9. Decisions and implementation (Rev 2)

### 9.1 Decisions (principal, 2026-09-22)

1. **P1** — the safety MCU persists the cardiac cutoff. P1b is not taken; cervical VNS stays
   available in Autonomous operation.
2. **P2–P4 accepted**, cervical first.
3. **A cardiac cutoff withholds only what it was meant to withhold.** It stops cervical VNS
   (`NP_CARDIAC_BLOCK_MASK` = `NP_SAFETY_EN_CVNS`). Every other modality stays available. Before
   Rev 2, CARDIAC was in the all-channel cutoff mask.
4. **Per user.** The cutoff is held for the person who triggered it, and nobody else. The device
   assumes the same person is using it until the app names someone else.
5. **Blanket warning.** If anyone on the device has an outstanding cutoff, every user sees a
   warning at connect and confirms it. A user who is not blocked must confirm before a cervical
   protocol is sent, so that switching profiles cannot quietly get round a block.
6. The user's identity is the app's **individual profile**. Enforcement is in the **safety MCU**,
   with per-user records. The warning is **at connect, with a confirmation**.

### 9.2 The per-user model

- **Active user.** An opaque 32-bit tag, worked out per helmet (`REQ-FAULTMSG-01`, `OI-PRIV-29`
  (NP-PRIV-ANALYSIS-004)). It is HMAC-SHA-256 of the helmet's serial under the profile's own secret,
  computed by the shared [Rust](GLOSSARY.md#rust) core (`common/npps-core/src/active_user_tag.rs`) and named by the shared
  GATT manager once the helmet's serial has been read (`ActiveUserTag`, `NeurOneGattManager`). 0 means
  *unspecified* and `0xFFFFFFFF` means *any*; both are reserved and never produced. A profile made before
  this change (`ProfileTagState.legacy`) may be known to a helmet by its old tag, the first four
  bytes of the profile's random [UUID](GLOSSARY.md#uuid), read little-endian. That tag is the same on every helmet, joins to
  the profile id in exported files and is UHDR-class (`data-architecture-detail.md` §5.1). Such a
  profile keeps its old tag on a helmet until that helmet reports, from a valid report, that nobody on
  it has an outstanding cutoff; then the move is recorded and the per-helmet tag named for good. The
  migration rule was accepted by the principal on 2026-11-23 (Q2 of
  `docs/human-input/oi-priv-29-active-user-tag-safety.md`); whether any central naming any tag defeats
  hazard 25-c's control (Q1) is still open.
  The hub forwards the tag in a 10-byte [SPI](GLOSSARY.md#spi) frame
  (`np_safety_user_cmd_t`, `NP_SAFETY_CMD_ACTIVE_USER`) only while no session is running. The
  safety MCU accepts it only when nothing is granted and no NV write is owed.

> **`REQ-FAULTMSG-01`** — The active-user tag an app names to a helmet: (a) is HMAC-SHA-256, keyed with a
> 32-byte secret held with the individual profile, over a domain string and the helmet's serial, so it
> differs per (profile, helmet) and cannot be computed from the profile id; (b) never takes the reserved
> values 0 or `0xFFFFFFFF`; (c) moves a (profile, helmet) pair from its previous tag to the new one only on a reading that nobody on
> the helmet has an outstanding cutoff (`NP_SAFETY_NV_FLAG_OUTSTANDING` clear) from a valid report, records the move
> before naming the new tag, and never names the previous tag to that helmet again, so a change of derivation never
> releases a hold. The helmet does not report which tag is current, so a per-user reading cannot be tied to
> the previous tag; (d) the `CVNS_FAULT_STATUS` frame says whether its flags come from a safety-MCU report the hub
> validated (byte 3 bit 7, `CvfsWire.FLAG_REPORT_VALID`), so "no valid report" never reads as "nothing outstanding";
> (e) a profile's tag state (its secret, whether it predates the per-helmet tag, and the helmets it has moved on) is
> assigned by the profile store, kept across every edit and read, and travels with the profile. *Fails if not met:* (a) one
> person is linkable across helmets and to exported files by a UHDR-class value (CLAUDE.md §5.1); (b) the
> safety MCU refuses the frame and the person is never named (`np_safety_main.c`); (c) and (d) a person's cardiac
> cutoff is released without the re-enable sequence, the hazard control of `REQ-CVNS-09`; (e) a person gets a new tag
> on a helmet that holds their cutoff under the old one, with the same effect. *Traces to:*
> CLAUDE.md §5.1; [RFC 2104](GLOSSARY.md#rfc-2104) §3 (key length); `REQ-CVNS-09`; this section's blocking rule.

- **Blocking rule.** `blocked(u)` holds if any of these is true:
  - an unattributable cutoff is outstanding: one recorded before any user was named, or read back
    from a torn record;
  - `u` has an outstanding cutoff;
  - `u` is unspecified and any cutoff is outstanding.

  The rule fails closed throughout.
- **Clearing.** A completed re-enable (`REQ-CVNS-09`: app confirmation and repeat impedance) clears
  the confirming user's own entry and every unattributable one. The person who ran the
  confirmation owns those.
- **At boot.** The safety MCU replays the log. If the current user is blocked, it arms the cutoff
  *latently*: cervical VNS is withheld at the first cervical request, and nothing else is affected.

### 9.3 Wire formats

| Link | Frame | Contents |
|---|---|---|
| Hub → safety MCU | `np_safety_user_cmd_t`, 10 B | Command 0x04 + tag + checksum |
| Safety MCU → hub | `np_safety_nv_report_t`, 4 B at MISO offset 16 of every reply | Magic 0x6C. Flags: bit 0 = the active user is blocked, bit 1 = a cutoff is outstanding for someone. Checksum |
| Hub → app | GATT 0x0014 CVNS_FAULT_STATUS, READ/NOTIFY, 4 + 20n B | Version (3), hub re-enable state, n, the flags byte above with bit 7 set when it comes from a report the hub validated (`REQ-FAULTMSG-01` (d); version 1, without the bit, was never deployed and is refused), then up to four records (the session's 16-byte random UHDR ID, fault kind, pad-side mask; `NP-FW-HUB-001` `REQ-FWHUB-122`). Version 2, whose records carried the device session counter, is refused (`NP-SW-001` `REQ-SW03-84`). Records are the active user's own |
| App → hub | GATT 0x0015, WRITE 1 B | 0x01: the wearer confirms resuming (`REQ-CVNS-09`) |
| App → hub | GATT 0x0016, WRITE 4 B | Active-user tag, little-endian |

None of the three GATT characteristics is in the required set. A [T1](GLOSSARY.md#t1) hub has no cervical accessory,
and no hub publishes them yet.

### 9.4 What was built

- **Safety MCU (Class C).**
  - `np_nv_state.c`: an append-only record log on flash pages 62–63, each record a 64-bit double
    word. Record types are SET, CLR, USER, RESET and COMMIT. The log compacts to a committed
    snapshot, and at most 8 users can be pending before it overflows to "any".
  - Every failure mode reads back as blocked: an uncommitted snapshot merges additively, a torn
    record counts as SET(any), and an erase or program failure becomes a FAULT after 3 attempts.
  - NV writes stall the core, so they happen only while no channel is granted.
  - The CARDIAC mask is narrowed to cervical VNS, and user changes are scoped.
  - Tests: `np_nv_state_tests` (12, on a NOR-flash double with tear, stop and erase-fail
    injection) and the cardiac interlock tests (`test_cardiac_blocks_only_cvns`,
    `test_user_change_scopes_the_cutoff`).
- **Cervical library (Class B), P2.**
  - `fault_reason` is now in the UHDR session record.
  - `cutoff_occurred` is set only for a heart-rate change.
  - `cutoff_hr_at_event_x10` is now written.
- **Hub (Class B).**
  - Parses the NV report.
  - Forwards the active-user tag while idle (`np_hub_set_active_user`).
- **Apps (iOS and Android).**
  - Parse 0x0014 and keep a per-profile acknowledgement ledger.
  - An offline-fault summary that must be acknowledged.
  - An unread cardiac cutoff blocks the upload of a cervical protocol.
  - The resume card sends 0x0015 while the hub awaits confirmation.
  - The blanket warning is shown once per connection.
  - A one-shot "is this your profile?" confirmation before a cervical upload while someone else's
    cutoff is outstanding.
  - The active-profile tag is written to 0x0016.
  - All text is in `locales/*.json` (CLAUDE.md §17).

### 9.5 Not done, not verified

- ~~**The hub does not build the 0x0014 frame.**~~ *Built 2026-09-23, §9.6.* ~~**The hub still has no
  BLE GATT server** (OI-WA-03)~~ *The server's table and dispatch exist since 2026-09-25
  (`np_gatt_server.c`, #381); the BLE host stack under it is two platform traps.* The UHDR partition
  has no littlefs file glue (OI-LOG-05..07 — its parameters, OI-LFS-05, were decided 2026-09-24), so
  the load/save seams §9.6 names are traps on target. Until they exist the path is complete and tested
  on the host but unreachable on hardware, and P5 waits.
- **Not verified:** [ARM](GLOSSARY.md#arm) cross-build and silicon for the NV driver; Swift compilation (no toolchain
  here); the Android `:app` module (the AGP build was not reachable here). The Android `:core` tests
  pass.
- ~~**Android has no profile picker yet.**~~ *Added 2026-09-23.* Settings → *Who is using the
  device* (`ProfilesScreen.kt`) adds, activates, deactivates and deletes profiles. Profiles and the
  active profile now persist across restarts, so a relaunch does not become "nobody named".
  Until a profile is chosen, or after one is deactivated, nothing is sent and the device keeps
  assuming its last user, as §9.1(4) requires. That is the same as iOS.
- **Flash hazards.**
  - A double-bit ECC error on reading a torn flash word raises an [NMI](GLOSSARY.md#nmi).
  - Any future safety-MCU update path must never erase NV pages 62–63.

  Both must be recorded against RISK-25.
- **[Auricular VNS](GLOSSARY.md#tavns) is not in the CARDIAC mask.** Whether it belongs there is a hazard-analysis
  question, not an implementation one.
- ~~**One path skips the app's check.**~~ *Fixed 2026-09-23.* The wire-level
  `upload(_ proto: NPSessionProtocol)` and `programAutonomous(_ proto: NPSessionProtocol)` on iOS
  were public, and they skipped the checks the definition path runs. Both are now private. Every
  upload, Programming or Autonomous, enters through a protocol definition, passes the same cervical check
  and shows the same message and "is this your profile?" confirmation in the protocol menu. The
  wire format has no cervical VNS case, so the old path could not actually send cervical
  stimulation; the gap was the unchecked entry point, not a cervical session that went unchecked.

### 9.6 The hub side of P3 (Rev 3, 2026-09-23)

`firmware/hub_control/src/np_cvns_fault_summary.c` (Class B, [SW-02](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04)) is what the app reads at
connect.

**What it keeps.** The last 8 cervical fault stops across all users. Each carries:
- the session's random UHDR ID (`NP-FW-HUB-001` `REQ-FWHUB-122`; the device session counter until Rev 8), never the count;
- the fault kind;
- for a pad fault, which side of the neck failed;
- the user named when it happened.

It also keeps the hub's copy of the last-named user, so an Autonomous fault after a power cycle is still
attributed to someone. It stores no heart-rate value and no timestamp.

**Where it comes from.** When a cervical session ends on a fault, `np_mod_cvns`'s session-end
callback records it with its real `fault_reason` (the P2 field).
- **Pad side.** For a pad fault, the side comes from the session record's per-side impedances. A
  side out of window, or not a finite positive number, is named. If neither is out of window, both
  are named rather than neither.
- **Caveat.** Which physical pad is "left" is still `OI-CVNSHW-01`'s wiring question.

**Who sees what.** A frame carries the active user's records and the unattributed ones, and never
another named user's. That mirrors the safety MCU's rule (§9.2). Attribution changes when the
heartbeat forwards a new user to the safety MCU, which happens between sessions. So the hub and the
safety MCU always name the same person for a given session's fault. It does not change when the app
writes `ACTIVE_USER`, which can happen mid-session.

**The frame.** The frame is exactly §9.3's layout:
- the four newest matching records, oldest first;
- the hub re-enable state;
- the safety MCU's two flags, sent as 0 until the first valid report arrives.

A host test byte-compares it against the frame the iOS and Android parser tests use, so the three
cannot drift apart silently.

**Publishing.** `np_cvfs_poll()` runs on every heartbeat. It rebuilds the frame, notifies only when
the frame changed, and persists a pending change outside the critical section. A failed save is
retried on the next poll. `np_cvfs_read()` serves an [ATT](GLOSSARY.md#att) read.

**Writes.**
- **0x0016** (`ACTIVE_USER`) accepts exactly 4 bytes, not 0 and not `0xFFFFFFFF`, and posts to
  `np_hub_set_active_user()`.
- **0x0015** (`CVNS_REENABLE_CONFIRM`) accepts exactly `0x01` and forwards to
  `np_hub_cvns_reenable_confirm()`.

A refusal returns an error, so the app's write-with-response fails, as its [UI](GLOSSARY.md#ui) expects.

**Persistence.** The store is a 90-byte-maximum blob with a version byte and a [CRC-32](GLOSSARY.md#crc). A missing,
short, wrong-version, CRC-failing or out-of-range blob loads as empty with no user named. That is
the right failure for information: the safety MCU holds the cutoff regardless (C4 in `NP-RISK-002`
§4.3.2).

**Platform seams.** There were three: `np_cvfs_hal_load`, `np_cvfs_hal_save` and
`np_cvfs_hal_notify`. *(2026-09-25, #381: `np_cvfs_hal_notify` is no longer a seam. It is defined in
`np_gatt_server.c` as a notification of row 0x0014, and the census counts the BLE stack's
`np_gatt_hal_notify` instead.)*
- They are declared once, in `np_cvns_fault_summary.h`, and trap-defined in
  `firmware/platform/src/np_platform_stub.c`.
- The SW-02 platform census rises from 94 to 97.
- They wait on the UHDR partition's littlefs file glue (`OI-LOG-05..07`; its parameters, `OI-LFS-05`, were decided 2026-09-24) and the BLE GATT server
  (`OI-WA-03`). This is the same shape as `np_transport.h`'s producer seam.

**Tests.** `np_cvns_fault_summary_tests` covers:
- the golden frame, flags and state;
- per-user scope;
- the newest-four window, eviction and record validation;
- pad sides;
- persistence round trip, corrupt blobs and save retry;
- notify-on-change and read;
- both write handlers.

`np_mod_cvns_tests` gains the check that a fault reaches the summary once, with its kind and
counter.

Three mutations were each caught: dropping the user filter, reversing the order, and losing the save
retry. Host ctest is 38 of 38 (8 Class C, 30 Class B).

**Not verified, and a known cost.**
- The ARM cross-build runs in CI only.
- The save runs in the 200 ms heartbeat task. It is rare (a fault or a user change), and a slow
  eMMC write delays one beat, well inside the safety MCU's 1.5 s watchdog, but its worst-case
  duration is not measured.
- A power loss between a fault and the next poll (≤ 200 ms) loses that record's explanation, not
  its cutoff.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 4 | 2026-11-22 | NeurOne Software Engineering | **§9.2: adds REQ-FAULTMSG-01 (a per-(profile, helmet) HMAC-SHA-256 active-user tag, keyed by a per-profile secret; reserved values never produced; a pair moves from its old tag only when nothing is outstanding on the helmet, so no cardiac hold is released). States that today's tag is a profile-UUID prefix and UHDR-class. Core built in common/npps-core/src/active_user_tag.rs; app wiring and a Safety ruling on hazard 25-c are open (OI-PRIV-29, NP-PRIV-ANALYSIS-004).** |
| 5 | 2026-11-24 | NeurOne Software Engineering | **§9.2, §9.3: REQ-FAULTMSG-01 gains (d) CVNS_FAULT_STATUS byte 3 bit 7 marks a validated safety-MCU report (frame version 2; version 1 refused) and (e) a profile's tag state is assigned by the store, kept across edits and reads, and travels with the profile; (c) now also records the move before naming the new tag. The per-helmet tag is named by the shared GATT manager once the helmet's serial is read. The migration rule was accepted by the principal on 2026-11-23 (brief Q2); Q1 (hazard 25-c) stays open.** |
| 6 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 7 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 8 | 2026-12-14 | NeurOne Software Engineering | **P3, §9.3 and §9.6: each record names its session by the session's random UHDR ID, not the device session counter, and the app numbers the user's sessions itself (`CVNS_FAULT_STATUS` version 3, 4 + 20n bytes; `OI-PRIV-41` Q1; `NP-FW-HUB-001` `REQ-FWHUB-122`, `NP-SW-001` `REQ-SW03-83`).** |
| 9 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
