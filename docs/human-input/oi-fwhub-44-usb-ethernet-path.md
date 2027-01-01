# Question for EE and Firmware, and the principal on Q5: OI-FWHUB-44, a wired network path through a USB-C Ethernet adapter

**Status:** DRAFT, not sent. Drafted 2026-12-10, recommending Q5 A. Q1 to Q4 are for EE and Firmware to decide, with the
options and costs below. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1407](https://github.com/stevehickman/NeuroPulse/issues/1407).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-FWHUB-44` in `docs/status/pending-decisions.md`; owning entry
`NP-FW-HUB-001` §13). Drafted from the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:**
- EE and Firmware, on Q1 to Q4;
- [the principal](../GLOSSARY.md#the-principal), on Q5;
- Regulatory, on the isolation point in Q4.

**Response needed:** an option for each question, a short rationale (`CLAUDE.md` §18), anything that would reopen it,
and a name, role and date for each answer.

## 1. The question

[USB-C](../GLOSSARY.md#usb-c) to Ethernet adapters are common. A clinic could reach a helmet on its wired network by plugging one into the hub's
USB-C port, with no RF at the scalp, which suits the wired-first default (`CLAUDE.md` §1, §4.1) better than Wi-Fi.
NP-API-001's direct session socket (`ws://{device-ip}:9000`, §4.1) would ride on it, carrying only the `OI-SIMFW-71`
secure channel (`OI-PRIV-93`, option B).

Plain form: **can the hub's USB-C port host a network adapter while still taking power, and what does that cost?**

## 2. What is known (read on `main`, 2026-12-10)

- **The hub has one USB-C port.** It is a [USB](../GLOSSARY.md#usb) device to the app (CDC) and a [USB PD](../GLOSSARY.md#usb-pd) power sink. An adapter needs the hub to
  be the USB host.
- **The RT1062's USB-HS controller is [OTG](../GLOSSARY.md#otg)** (`docs/reference/hardware-detail.md` §4.1), so host mode is possible in
  silicon. Nothing in the firmware is a USB host today.
- **A second inlet has been studied for power** (`NP-PWR-BUDGET-001` §4.4, `OI-PWR-11`), and `NP-TOOL-HUB-001` HUB-MDR-04
  already specifies two hub port openings with tethered covers.
- **The port's Layer 5 filter** (`docs/reference/hardware-detail.md` §4.3) was specified for a charger cable and a data
  cable, not a network cable.
- **NP-API-001 §4.1 leaves the [API](../GLOSSARY.md#api) key on the direct endpoint to this item:** "what the API key adds there, and how a
  helmet checks it with no NeurOne server, is settled with the channel's build".
- **[T2](../GLOSSARY.md#t2) software features already unlock only against the signed [tier identity](../GLOSSARY.md#tier-identity)**, the scripting API among them
  (`REQ-UPG-01`), with no server involved.

## 3. Questions

**Q1. (EE + Firmware) How the hub becomes a USB host while still taking power.**
- **A. A dual-role port with an adapter that passes PD power through.** The hub is the data host and the power sink, as a
  laptop is with a dock. Needs a PD controller that does data-role swap, and a host stack. While the adapter is in, the
  app cannot use the [USB-C CDC](../GLOSSARY.md#usb-cdc) link at the same time.
- **B. A second port, network only or network and power.** Costs a connector, an opening, its own Layer 5 filter
  qualification and ingress sealing, and it falls under `OI-PWR-12`'s bench [EMF](../GLOSSARY.md#emf) check. The existing CDC link is
  untouched.
- **C. Do not build it; Wi-Fi only (`OI-FWHUB-43`).**

**Q2. (Firmware) Which adapter class, and which IP stack.**
- The adapter classes are CDC-NCM and CDC-ECM. Many adapters use vendor chips that speak one of them, but not all do, so
  the supported list is a test matter.
- The IP stack is new third-party software ([SOUP](../GLOSSARY.md#soup)), and its licence must not be copyleft (`CLAUDE.md` §22). Anything
  cryptographic stays in the shared core (`CLAUDE.md` §22); the stack carries only channel records.

**Q3. (Firmware) The questions `OI-FWHUB-43` asks of Wi-Fi, answered the same way.**
- what the hub announces;
- local network only;
- one session holder at a time beside [Bluetooth](../GLOSSARY.md#bluetooth) and USB-C;
- nothing crosses before the channel exists (`CLAUDE.md` §23).

Recommended: follow whatever the principal rules there, so the two network paths behave alike.

**Q4. (EE, with Regulatory) The filter and the cable.**
- Does the Layer 5 filter qualify with a network cable attached? A long cable to a building's network is a different
  aggressor and antenna from a charger lead (`OI-PWR-12`'s reasoning applies).
- **Isolation.** The cable joins a worn device with conductive applied parts ([tDCS](../GLOSSARY.md#tdcs), [tACS](../GLOSSARY.md#tacs), [VNS](../GLOSSARY.md#vns)) to mains-referenced
  network equipment. Ethernet's transformer isolation is specified by [IEEE 802.3](../GLOSSARY.md#ieee-8023), not by [IEC 60601-1](../GLOSSARY.md#iec-60601-1). Whether an
  adapter's isolation is enough, or the hub needs a barrier of its own, is not known. It is EE's and Regulatory's
  question, beside `OI-PWRSRC-10`.

**Q5. (The principal) What NP-API-001's API key adds on the direct endpoint, and how a helmet checks it with no NeurOne
server.**
- **A. Nothing on the direct endpoint (recommended).** The channel's pairing (a printed code, a physical action)
  authenticates the client to the helmet, and T2 features unlock against the signed tier identity (`REQ-UPG-01`). The API
  key's prerequisites (a [BAA](../GLOSSARY.md#baa), Privacy Lead approval, a clinical tier, NP-API-001 §2.1) stay on NeurOne's own services,
  where a NeurOne server checks it. NP-API-001 §4.1 then says that the direct socket takes no API key.
- **B. The helmet checks a secret given at pairing.** This repeats the pairing and adds a secret to keep and rotate.
- **C. NeurOne issues a signed credential that the helmet checks offline against a NeurOne public key.** It would tie the
  socket to a BAA and a tier, but it adds a NeurOne root of trust on the helmet for a check the tier identity already
  makes. Revocation would then need the helmet to learn of it, which it cannot do with no server.

## 4. Who is affected

| Case | Today | Once built |
|------|-------|-----------|
| A clinic that wants no RF in the treatment room | No network path | A cable to the hub, the secure channel only |
| A clinic using NP-API-001 | The direct socket does not exist (NP-API-001 §4.1) | It runs on this path or on Wi-Fi |

## 5. Recommendation

**Q5 A.** For Q1 to Q4, no recommendation is made here. Q1 is a board-level trade the owners can price, and Q4's
isolation question decides whether this path is cheap at all, so answer Q4 first.

## 6. What follows a ruling (not started)

1. **Requirement rows** in `NP-FW-HUB-001` and `NP-API-001` §4.1 (`CLAUDE.md` §18, §21).
2. **EE:** the port arrangement, PD controller, filter and isolation.
3. **Firmware:** the host stack, adapter class drivers and IP stack (SOUP records), feeding `np_transport_feed()`.
4. **The simulator's transport model** (`OI-SIMFW-46`).

## 7. What I need back

- An option for Q1 and Q2, the answers to Q3 and Q4, and the principal's option for Q5.
- A sentence of rationale for each.
- Anything that would reopen it.
- Your name, role and the date.
