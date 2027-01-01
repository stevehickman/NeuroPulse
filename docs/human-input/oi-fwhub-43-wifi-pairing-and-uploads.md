# Question for the principal: OI-FWHUB-43, pairing and uploads over Wi-Fi

**Status:** DRAFT, not sent. Drafted 2026-12-10, recommending an answer to each of Q1 to Q8 (§5) and asking EE to name
the Wi-Fi part (Q9). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1406](https://github.com/stevehickman/NeuroPulse/issues/1406).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-FWHUB-43` in `docs/status/pending-decisions.md`; owning entry
`NP-FW-HUB-001` §13). Drafted from the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:**
- [the principal](../GLOSSARY.md#the-principal), on Q1 to Q8;
- EE, on Q9 (the module and its processor);
- the Privacy Lead, on Q2 and Q3, which decide what the hub tells a network and what it keeps about one;
- Firmware and the App Lead, who build it once ruled.

**Response needed:** an option or a yes/no for each question, a short rationale (`CLAUDE.md` §18), anything that would
reopen it, and a name, role and date for each answer.

## 1. The question

You asked on 2026-12-01 that pairing and uploads work over any connection, not [Bluetooth](../GLOSSARY.md#bluetooth) alone. The hub [PCB](../GLOSSARY.md#pcb) carries a
[Wi-Fi 6](../GLOSSARY.md#wi-fi-6) module (`docs/reference/hardware-detail.md` §4.1), but no firmware drives it, and the transport mailbox knows only
[Bluetooth LE](../GLOSSARY.md#ble) and [USB-C CDC](../GLOSSARY.md#usb-cdc) (`NP-FW-HUB-001` §2.3, §2.5). The `OI-SIMFW-71` pairing and sessions run over the upload's byte
stream, so a Wi-Fi stream would carry them unchanged once it exists.

Plain form: **if the helmet talks Wi-Fi, how does it join a network, what does it say there, what does it keep, and
what may cross it?**

## 2. What is known (read on `main`, 2026-12-10)

- **No processor is named for the radio.** `NP-SIM-FW-001` §28 lists "BT 5.3 and Wi-Fi 6 module on the hub PCB; no
  firmware directory, and no processor named" (`OI-SIMFW-46`).
- **No Wi-Fi path can be conformant yet.** `CLAUDE.md` §23 requires every transfer to be encrypted. As for [USB-C](../GLOSSARY.md#usb-c), the
  `OI-SIMFW-71` record layer would be the only protection, and it is not built.
- **What is refused today:** a descriptor delivered other than over the challenged upload is refused (`REQ-FWHUB-97`), and
  a reset blob needs the encrypted BLE link (`REQ-FWHUB-102` (c)).
- **NP-API-001's direct socket** (`ws://{device-ip}:9000`, §4.1) would ride on Wi-Fi or on the wired path of
  `OI-FWHUB-44`, carrying only the secure channel (`OI-PRIV-93`, option B). The cloud proxy is retired (`OI-PRIV-92`).
- **Wired first.** USB-C is the default and puts no RF at the scalp; the antennas are in the [control hub](../GLOSSARY.md#control-hub), not the headset
  (`CLAUDE.md` §1, §4.1). `OI-FWHUB-44` offers a wired network path that keeps that default.

## 3. Questions

**Q1. Station, access point, or both?**
- **A. Station only:** the hub joins an existing network. Needed for a clinic network (NP-API-001 §4.1). The hub must
  then keep the network's name and password (Q3).
- **B. Access point only:** the hub makes its own network and an app joins it. Nothing about the person's network is
  kept, but the hub announces a network name for as long as the access point is on, and the phone loses its own network
  while joined.
- **C. Both.** Two code paths to build, test and certify.

**Q2. How an app finds the hub, and what the hub announces.**
- **A. Nothing announced; the app learns the hub's address over a link it has already paired on** (Bluetooth or USB-C).
  Nothing about the helmet or its owner reaches the network.
- **B. A service announcement** (for example DNS-SD) **under a name that changes and carries no serial, model or person.**
  Discovery without a paired link, at the cost of announcing that a NeurOne helmet is present.
- **C. A fixed name or the serial.** Not recommended: it tracks a person across networks.

**Q3. Where the network's name and password are kept, who sets and erases them.**

They can locate a person, so they fail `CLAUDE.md` §5.1's defining test ("does this record tell us something about the
person?"). But a station must read them to join with nobody present, which [UHDR](../GLOSSARY.md#uhdr) forbids.
- **A. Keep them in the hub's device-readable store, set and erased only by the paired admin (the [warranty owner](../GLOSSARY.md#warranty-owner)), erased
  by a factory reset, and record why they are not UHDR.** The record must name the exception explicitly; a change that
  lowers UHDR protection is yours alone (`REQ-PRES-09`).
- **B. Treat them as UHDR, so the hub joins only while a person's presence opens them.** Wi-Fi then works only with that
  person present, which defeats a clinic's standing use.
- **C. Do not keep them: access point only (Q1 B).**

**Q4. Local network only, never the internet or NeurOne?** Recommended yes: the hub opens no outbound connection and
accepts only the secure channel on one port. This matches the retired cloud proxy (`OI-PRIV-92`) and §5.1.

**Q5. Encryption.** Confirm that no Wi-Fi path is enabled in any build until the `OI-SIMFW-71` channel carries it, with
no exception of the kind recovery [USB DFU](../GLOSSARY.md#dfu) has (`CLAUDE.md` §23).

**Q6. What Wi-Fi may carry before then.** Recommended: nothing. As built, a descriptor and a reset blob would be refused
anyway (§2), so this costs nothing that works today.

**Q7. How a Wi-Fi link sits beside the one Bluetooth central and the one-blob mailbox.** Recommended: one session holder
at a time, whatever the link. A second link is refused while a session holds the lease (`NP_HUB_ERR_SESSION_ACTIVE`), and
the mailbox stays single.

**Q8. Wi-Fi is RF from the hub, beside the wired-first default.**
- **A. Off by default, turned on by the owner for an install, and off when not in use (recommended).**
- **B. On by default.** Not recommended: it makes RF the default.
- Whether the radio may stay on during stimulation or [EEG](../GLOSSARY.md#eeg) is an [EMC](../GLOSSARY.md#emc) question for EE (`EMF-1` has never run, `CLAUDE.md`
  §4.3). The ruling may leave it to them.

**Q9. (EE) Which Wi-Fi part, and which processor runs its stack?** A module with its own processor keeps the Wi-Fi stack
off the RT1062 but adds its firmware as third-party software, and updating it is a firmware path (`CLAUDE.md` §23). A
module hosted by the RT1062 puts the stack on the [main processor](../GLOSSARY.md#main-processor). Either way, the record layer stays in the shared core
(`CLAUDE.md` §22).

## 4. Who is affected

| Case | Over Wi-Fi, once ruled |
|------|------------------------|
| A clinic network reaching a helmet in the room (NP-API-001 §4.1) | Station mode, the secure channel only, local network only |
| A home user with no cable to hand | Station or access point, per Q1; nothing crosses before the channel exists |
| Anyone else on the same network | Sees only what Q2 allows the hub to announce |

## 5. Recommendation

**Q1 A, Q2 A, Q3 A, Q4 yes, Q5 confirmed, Q6 nothing, Q7 one holder, Q8 A, and Q9 named by EE before any build.**
Decide Q8 with `OI-FWHUB-44`: if a wired network path is taken, Wi-Fi is needed only where a cable cannot reach.

## 6. What follows a ruling (not started)

1. **Requirement rows** in `NP-FW-HUB-001` (`CLAUDE.md` §18, §21) for each ruling, with what fails without it.
2. **EE:** the part and processor (Q9).
3. **Firmware and the app:** a transport source and byte-stream service feeding `np_transport_feed()`, a challenge path,
   the app's Wi-Fi transport, and the simulator's transport model (`OI-SIMFW-46`).
4. **Privacy:** Q3's classification recorded in `docs/reference/data-architecture-detail.md` §5.1.

## 7. What I need back

- An answer to each of Q1 to Q8, and the part for Q9.
- A sentence of rationale for each.
- Anything that would reopen it, for example a clinic that cannot use a wired port.
- Your name, role and the date.
