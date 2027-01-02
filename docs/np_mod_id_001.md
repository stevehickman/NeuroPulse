# Module Identity, History Portability, and Fleet Characterisation Data Programme

**Project:** NeurOne

**Document:** NP-MOD-ID-001

**Revision:** 13

**Date:** 2027-01-02

**Status:** DRAFT

**Effective Date:** TBD — pending principal approval and the two BLOCKING open items in §9

**Author:** NeurOne Firmware + Data Architecture

**Approved By:** Pending

**References:** [NP-FW-EMMC-002](np_fw_emmc_002.md) Rev 1 (§A warranty token, §B factory reset, §C UKMD), [NP-HEX-ZM-001](np_hex_zm_001.md) Rev 2 (§4 UID inventory, §4a SMART-1), [NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 2 (§6.2 on-module driver, D-3/D-4/D-7), [NP-THERM-CFD-001](np_therm_cfd_001.md) (§4 zone power map), [NP-HW-HUB-001](np_hw_hub_001.md) Rev 3 (OI-HUB-C06), [CLAUDE.md](../CLAUDE.md) §5.1 (UHDR/SHDR boundary), §5.2 (predictive maintenance), §6.0 (two consent subjects), [`firmware/hub_control/include/np_module_map.h`](../firmware/hub_control/include/np_module_map.h)

**Related Issues:** PR #268 (SHDR schema Rev 4), OI-EMMC2-08

**Gate:** NP-COORD-001 — new gate MOD-ID-1 proposed (§10)

**IEC 62304 Class:** SW-02 Class B (hub control + on-module firmware); no Class C surface

**Supersedes:** None

**Parent Document:** NP-FW-EMMC-002 Rev 1

---

## 1. Purpose

[SHDR](GLOSSARY.md#shdr) schema Rev 4 (PR #268) re-keyed [PBM](GLOSSARY.md#pbm) and thermal fleet telemetry on
`(socket_number, module_uid)` so that a module's degradation history follows the
part rather than the position. That change opened **OI-EMMC2-08**, recorded as
BLOCKING: a persistent per-module hardware [UID](GLOSSARY.md#uid) stored fleet-wide defeats the
factory-reset de-linking that `devices.device_transferred` exists to provide.

This document specifies the resolution, and in doing so replaces the binary the
[open item](GLOSSARY.md#open-item) was framed as. OI-EMMC2-08 offered two options — keep the raw UID and
accept a standing cross-device correlator, or store a per-device [HMAC](GLOSSARY.md#hmac) and lose
cross-device part history entirely. Both are wrong, because **cross-device part
history is not a continuous requirement.** It is required only at enumerable
custodial events, each of which has a legitimate authorising act attached. The
resolution is therefore to make linkage an *event* rather than a *state*.

This document also specifies the **fleet characterisation data programme** — a
time-boxed relaxation of the Rev 4 `DOSE-01` invariant, adopted so that the
question "does socket position drive module aging?" can be answered empirically
rather than assumed.

## 2. Scope

In scope: module identifier derivation and lifecycle; on-module non-volatile
history storage; history portability across devices and owners; the extended
SHDR field set collected during characterisation, its expiry, and its review
gate.

Out of scope: the SHDR schema DDL itself (a Rev 5 change, specified here but
implemented separately); the rotation optimiser algorithm; fleet-key transport
[UX](GLOSSARY.md#ux) in the app; the statistical model implementation.

---

## 3. Decision summary

| ID | Decision | §  |
|---|---|---|
| **MODID-1** | SHDR stores `module_ref = HMAC-SHA256(fleet_key, module_uid)`, never the raw UID | §4 |
| **MODID-2** | `fleet_key` is scoped to a **[warranty owner](GLOSSARY.md#warranty-owner)'s enrolled device group**, not to a single device | §4.2 |
| **MODID-3** | `fleet_key` lives in the Config partition and is destroyed by factory reset, which rotates every ref on that device | §4.3 |
| **MODID-4** | Every module carries its own **net-history odometer** in the U1 [MCU](GLOSSARY.md#mcu)'s [EEPROM](GLOSSARY.md#eeprom) | §5 |
| **MODID-5** | History portability across owners is achieved by the odometer travelling **in the part** — no server hand-off, no linkage record, no transfer protocol | §6 |
| **MODID-6** | Carried-in baselines are **coarsened** before reaching SHDR, to break the counter-value join | §6.3 |
| **CHAR-1** | `DOSE-01` is relaxed for a time-boxed characterisation window to admit per-socket optical duty | §7 |
| **CHAR-2** | Expiry is **fail-closed in firmware**, not a server-side flag | §7.3 |
| **CHAR-3** | The extended set is **opt-in**, cohort-scoped; participants receive [predictive maintenance](GLOSSARY.md#predictive-maintenance) first | §7.5 |
| **CHAR-4** | Non-participation must never degrade a **safety-critical** function — participation buys earlier and better maintenance, never baseline safety | §7.5.2 |

---

## 4. Fleet-scoped module reference (MODID-1 … MODID-3)

### 4.1 Derivation

```
module_ref = HMAC-SHA256(fleet_key, module_uid) truncated to 16 bytes
```

`module_uid` is the 8-byte (`NP_HEXMAP_UID_LEN`) UID each tile self-reports over
[I2C](GLOSSARY.md#i2c) — the identifier `np_module_map` already depends on for auto-inventory
(NP-HEX-ZM-001 §4, R-12) and for UID-derived dynamic I2C addressing
(NP-HW-HEXTILE-001 D-7). No new identity concept is introduced on the hardware
side; only what leaves the device changes.

Truncation to 16 bytes is a storage economy, not a security parameter: the
security property required is *unlinkability across fleets*, which rests on the
secrecy of `fleet_key`, not on digest length. 128 bits leaves collision
probability negligible at any plausible fleet-database size.

**The raw `module_uid` never leaves the device.** It exists on the module, on the
I2C bus inside the Faraday envelope, and in hub RAM. It is not written to the
SHDR partition and is not uploaded.

### 4.2 Why the scope is the owner's device group, not the device

A per-*device* key would make the same module produce a different ref on each of
one owner's devices, defeating the legitimate case where a multi-device owner
moves modules among their own helmets and expects accumulated history to keep
accumulating. That case involves no privacy boundary crossing at all: the
devices share a warranty owner, who is the consent subject for SHDR
(CLAUDE.md §6.0).

Scoping the key to the enrolled group therefore aligns the cryptographic
boundary with the **consent** boundary, which is the correct place for it:

| Boundary | Refs comparable? | Correct? |
|---|---|---|
| Within one owner's enrolled devices | Yes | Yes — one consent subject, history should accumulate |
| Across two owners (clinic ↔ home, resale) | **No** | Yes — this is the linkage OI-EMMC2-08 objects to |
| Before vs after factory reset | **No** | Yes — restores `device_transferred` de-linking |

### 4.3 Provisioning, enrolment, and rotation

- **Generation.** The first device of a fleet generates a 256-bit `fleet_key`
  from the [STM32N657](GLOSSARY.md#stm32n657) [TRNG](GLOSSARY.md#trng) with [NIST SP 800-90B](GLOSSARY.md#nist-sp-800-90b) health tests, on the same path
  already specified for the [warranty token](GLOSSARY.md#warranty-token) (NP-FW-EMMC-002 §A.2).
- **Storage.** Config partition, under the AES-256-XTS SHDR key — alongside the
  warranty token, and with the same properties.
- **Enrolment of an additional device.** App-mediated, both devices
  authenticated and present, owner-authorised. The key is copied to the joining
  device. This is the *only* mechanism by which a `fleet_key` propagates.
- **Rotation.** Factory reset step **R-7 zeroes the Config partition**
  (NP-FW-EMMC-002 §B.2), which destroys `fleet_key` along with the warranty
  token. R-9's new token is joined by a newly generated `fleet_key`. Every
  `module_ref` the device subsequently reports is therefore unrelated to any it
  reported before — **the ~80-way re-identification join that OI-EMMC2-08
  describes cannot be constructed.** No new reset step is required; the existing
  sequence already has the right shape.
- **Leaving a fleet.** A factory reset removes one device from its group. Its
  modules' refs change; the fleet's other devices are unaffected. This matches
  the existing `device_transferred` archive semantics exactly.

### 4.4 Residual: fleet size is itself a weak signal

A fleet whose devices share a key produces refs that co-occur across those
devices' rows, which reveals *that* those devices belong to one owner and how
many modules they share. This is a disclosure about an **organisation**, not a
person, and the warranty owner is the consenting party for it. It is materially
weaker than the cross-owner linkage it replaces. Recorded, not mitigated.

---

## 5. On-module odometer (MODID-4)

### 5.1 The enabling fact

NP-HW-HEXTILE-001 **D-3** fits the on-module driver to **every tile type**, not
only [T1-C](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d): `U1` is a tinyAVR 2-series MCU (ATtiny426/427-class) on every tile in
the [BOM](GLOSSARY.md#bom) (§6.2). Tile identity is "UID self-report over I2C" (R-2), so every
module already contains an addressable microcontroller with non-volatile
storage.

The module can therefore keep its own odometer. This is not a new component, a
new pin, or a BOM change — it is unused capability in a part already specified.

### 5.2 Storage budget

ATtiny424/426/427 provides **128 bytes of EEPROM**, rated **100,000
write/erase cycles** with **40-year retention at 55 °C**
([datasheet DS40002311A](https://ww1.microchip.com/downloads/en/DeviceDoc/ATtiny424-426-427-824-826-827-DataSheet-DS40002311A.pdf)).

128 bytes is the binding constraint, and it is the reason the odometer holds
**net totals only, never history**. That constraint and the requirement agree:
what must travel with a part is its odometer reading, not its logbook.

Layout: **two 64-byte slots**, written alternately. Each holds one 36-byte record at its start; its last
28 bytes are outside the record and its [CRC](GLOSSARY.md#crc), and nothing reads them. *(Rev 9, 2026-12-12,
`OI-MODID-10`, [the principal](GLOSSARY.md#the-principal), 2026-12-11: four 32-byte slots until then, which left no room for
`mate_cycles_observed` and `throttle_events` at 32 bits. §5.3 says why two slots are enough. The record can grow
into the unused bytes only as far as the tile's register window reaches: 50 bytes in one transaction,
`NP-FW-HEXTILE-001` §5.2.)*

| Field | Bytes | Notes |
|---|---|---|
| `magic` | 2 | record identification |
| `version` | 1 | format version |
| `seq` | 1 | monotonic; newest valid slot wins |
| `session_count` | 4 | uint32 |
| `mate_cycles_observed` | 4 | uint32 (the principal, 2026-12-11; Rev 9: it was uint16, which held the ≥500 rating with headroom); a lower bound, incremented per §5.3.1 |
| `emitter_on_seconds` | 4 | uint32 — see §7, characterisation-window field |
| `thermal_seconds_over_threshold` | 4 | uint32 |
| `peak_ntc_celsius_ever` | 1 | uint8, offset-encoded |
| `throttle_events` | 4 | uint32 (the principal, 2026-12-11; Rev 9: it was uint16) |
| `manufacture_day` | 2 | uint16, days since 2026-01-01 |
| `pd_ratio_last` | 2 | uint16 fixed-point |
| `flags` | 1 | derate / retirement / mate-limit |
| `distinct_socket_count` | 1 | uint8 |
| `reserved` | 1 | must be zero |
| `crc32` | 4 | over UID ‖ payload — binds the record to its module |
| **Total** | **36** | the record, in a 64-byte slot; ×2 slots = 128 B exactly |

The CRC covers the module's own UID as well as the payload, so a record
physically transplanted between modules fails validation rather than silently
transferring one part's history to another.

> **Rev 11 (2026-12-31) — the module's light calibration needs room too; decided, not built.** Each module is to store its own
> light calibration, 36 bytes and a check code (the principal, the helmet design-basis entry in the
> [decision log](status/completed-decisions.md); `NP-FW-PBM1064-001` §6.6). **It does not fit this layout.** Each slot has 28 bytes
> after its record. Taking it as one block with a 4-byte check code like the odometer's, 40 of the 128 bytes would go to
> it, which leaves 44 for each slot: enough for today's 36-byte record, and less than the 50 it may grow to. The choice between
> that and the processor's flash, where the identity block is (`NP-FW-HEXTILE-001` §7), is not made here, and this
> layout does not change. The values are a factory fact about the part and stay in the SHDR class
> (`NP-FW-NVRAM-001` §8.1). Nothing about what leaves the device changes.

### 5.3 Write-endurance budget

Cadence is one update per session end, plus at most one mate write per `U1`
power-up (§5.3.1).

| Case | Sessions/yr | Writes/slot/yr | Years to 100,000 |
|---|---|---|---|
| Home, 1/day | 365 | 182.5 | **548** |
| Home heavy, 3/day | 1,095 | 547.5 | **183** |
| Clinic, 12/day | 4,380 | 2,190 | **46** |

*Rev 9: two slots halve these figures. With four slots they were 1,096, 365 and 91 years.*

Even without slot rotation the clinic case reaches 22.8 years. **The two-slot
rotation is therefore not an endurance measure — endurance is a non-issue — it
is a crash-safety measure.** A write interrupted by power loss corrupts at most
one slot, and `newest valid CRC wins` recovers the previous good record. Two
slots give all of that protection: a write goes to the slot that does not hold
the newest valid record, so the other slot always holds the last good one. The
four slots used before Rev 9 added only older copies. Stating
this plainly matters, because a future reviewer who reads the rotation as an
endurance workaround may "optimise" it away and remove the power-loss
protection with it.

#### 5.3.1 When `mate_cycles_observed` is incremented (added 2026-09-28, NP-FW-NVRAM-001 Rev 10, closes OI-NVRAM-18)

§5.2 carried the field and nothing said when it moves. Under the session-end
cadence alone, a module seated and removed without a completed session never
records that mate. That insert-and-remove handling is what the ≥500-cycle
contact rating counts.

**Neither side can count a mate alone.**

- **`U1` sees every mate but cannot tell one from a power-up.** `VCC_3V3` is in
  contact group 3 (NP-HW-HEXTILE-001 §7.3), so every extraction removes the
  tile's supply and every insertion is a `U1` power-up. But the hub's own power
  cycles, including every [USB-C](GLOSSARY.md#usb-c) disconnect, power up every seated tile as well.
  A count of power-ups would add a "mate" to all ~80 tiles each time the device
  is unplugged. That is an overcount by the device's power-cycle rate, not a
  mate count.
- **The hub can tell a mate from a power-up, but only for what it saw.** The
  poll behind `np_module_map_apply_poll()` already distinguishes a module new to
  a socket from one that was there before (NP-HEX-ZM-001 §4). The hub cannot see
  a module lifted and re-seated in the same socket while it was off.

**Rule (MODID-4a).** The hub decides that a mate happened. `U1` applies the
increment, at most once per power-up.

1. **The hub counts a mate** for socket *s* when a poll returns a non-zero UID
   *u* and the hub's previous observation of *s* was **either an empty poll or a
   different UID**. The previous observation is the last poll in this power-on.
   At boot, it is the socket's record in the persisted inventory cache
   (NP-FW-NVRAM-001 §4, §7.2). So a tile swapped into a socket while the hub was off
   is counted, and a tile seated while the hub ran is counted.
2. **No mate is counted without a valid previous observation.** If the
   inventory cache is absent or invalid (first boot, factory reset, blob version
   change), the first poll of every socket is a first observation, not a mate. A
   re-poll after a failed inventory is not a mate either, because no empty poll
   intervened. Both cases would otherwise add a false mate to every tile, or
   repeat one.
3. **The hub sends `U1` one mate-increment command** after that module's UID and
   odometer read succeed (§8.3). `U1` increments `mate_cycles_observed` and writes
   the full record to the next slot at once, through the same two-slot rotation
   and CRC. It does not wait for session end, because waiting is the gap this
   rule closes.
4. **`U1` honours the command at most once per power-up** and replies with
   success to any repeat without writing. A genuine mate always power-cycles
   `U1` (group 3 carries its supply), so the latch loses no real mate. It makes a
   retried or duplicated command idempotent, and it bounds the mate writes to one
   per power-up. The endurance of §5.3's table is unchanged in any realistic
   case. At the 500-cycle rating, the mate writes add 250 writes per slot over
   the part's life (125 with the four slots used before Rev 9).
5. **The hub keeps nothing about the event.** It sends the command and writes no
   log row, no Map 3 field and no timestamp (NP-FW-NVRAM-001 **D-20**). The count
   exists only as `U1`'s running total. What reaches SHDR, and whether
   `*_mate_cycles_observed` should reach it at all, stays the live judgment that
   §8.4 leaves to OI-EMMC2-08. This rule adds no field and no upload.
   *(Rev 3, 2026-11-25: the principal's ruling recorded in
   NP-FW-NVRAM-001 §8.5 (2026-11-23) puts a mate-cycle running total in the
   helmet's per-module Map 3 row, and sends that total to the fleet. That is a
   total, not an event record, so D-20 holds; the "no Map 3 field" above is
   superseded for the total only. The helmet counts an [accessory port](GLOSSARY.md#accessory-port)'s mates
   today; a tile's, decided by this rule, wait for the inventory poll.)*

**What the count cannot see.** It is a lower bound, as the field's name says,
and any consumer must treat it as one.

- **A tile lifted and re-seated in the same socket while the hub is off** is not
  counted. The cache shows the same UID, so there is no evidence of a mate.
- **A clamp release that unloads a neighbour's contacts without breaking them.**
  Releasing a cluster loosens 3–7 tiles (NP-HEX-ZM-001 §5.4a). A tile that stays
  powered through it has not re-mated as far as anything can observe, although
  its spring pins went through a compression cycle.
- **A contact break too short to reset `U1`**, if the decoupling holds it up
  through the break. It is not counted, and it is not a completed extraction
  either.
- **A mate write interrupted by a second extraction** loses that one increment.
  Newest-valid-CRC recovers the previous record, as for any interrupted write.

**What this does not decide.** It defines the count and no consumer of it. The
`flags` mate-limit bit has no threshold, and no prompt is specified. A
maintenance prompt driven by this count is an **exposure count** under CLAUDE.md
§2.3 and §5.2. It must name its mechanism (contact plating wear and spring-pin
fatigue) and carry the blind spots above. It needs design work of its own, not
a threshold copied from the 500-cycle rating. The count is also not a dose or
seating control. A marginally seated tile is caught by `SEAT#` and the PD1/PD2
ratio (RISK-SHELL-01), whatever its mate count says.

### 5.4 Retention derating — OPEN

The 40-year retention figure is specified at 55 °C. EEPROM retention derates
with temperature, and a module's cell sits behind an emitter plane whose
junction throttles at 62 °C (CLAUDE.md §4.2). The module's actual
time-at-temperature distribution has not been checked against Microchip's
retention derating curve. **OI-MODID-03** (§9).

---

## 6. History portability (MODID-5, MODID-6)

### 6.1 The four cases

| Case | Mechanism | Linkage record created? |
|---|---|---|
| 1. Owner buys a new device, moves modules | New device reads the odometer on first insertion, seeds its local baseline | **None** |
| 2. Owner transfers modules to a different party | Identical to case 1 — the odometer is in the part | **None** |
| 3. Multi-device owner, one warranty owner | Shared `fleet_key` ⇒ same ref on every device; accumulation is automatic | **None** |
| 4. Data sufficiency for predictive maintenance | §7 characterisation programme | — |

**There is no transfer protocol, because none is needed.** Cases 1 and 2 were
originally framed as needing a "port" operation. They do not: the part carries
its own reading, so the receiving device learns the net history by reading the
module it is physically holding. No server mediation, no authorisation
handshake, and — critically — **no moment at which a value joinable to the
previous owner's records exists anywhere.**

What the receiving party learns is total sessions, total mate cycles, and a
degradation summary: device-condition data, disclosed to the new custodian of
the device, revealing nothing about the previous user's biology. This is the
used-part disclosure an odometer provides, and it is a feature.

### 6.2 SHDR representation

`module_life` gains carried-in baseline columns. The fleet-wide figure for a
module becomes `carried_in + Σ(per-device partials)`, which remains
order-free — the property §5 of the Rev 4 schema header depends on.

### 6.3 The counter-value join, and its mitigation (MODID-6)

**A residual the odometer introduces, which must not be missed.** If fleet A's
last reported partial for a module is 4,317 sessions and a new ref in fleet B
appears with `carried_in_session_count = 4,317`, those two rows can be joined on
the value itself. The cryptographic separation of refs is bypassed by the
arithmetic.

Mitigation: **carried-in baselines are coarsened before they reach SHDR.**
Proposed initial buckets — round down to the nearest 250 sessions and nearest 25
mate cycles. The device retains the exact value locally for its own reminder
logic; only the uploaded baseline is bucketed.

The cost is bounded: on a part with an expected life of several thousand
sessions, a 250-session bucket is a few percent of baseline error, applied once
at transfer and never compounding. The benefit is that the anonymity set for any
given bucket value grows with fleet size instead of being a near-unique
fingerprint.

Exact bucket widths are left open pending real fleet-size figures — a bucket
that is large relative to the fleet is wasted precision, and one that is small
is no mitigation. **OI-MODID-02** (§9).

> **Rev 12 (2026-12-31) — the bucket widths above are withdrawn; the coarsening is the rated-life bucket of
> `OI-PRIV-125`.** The user ruled on 2026-12-25 (`OI-PRIV-82` Q4 A) that every count of use is coarsened on the helmet into
> a few buckets of the part's rated life. A module's carried-in use is such a count, so the 250-session and 25-mate widths
> proposed above, which had no derivation, are replaced. A module's use leaves the helmet only as that bucket. It is taken
> from the module's own odometer for the figures it keeps (`session_count`, `mate_cycles_observed`, `emitter_on_seconds`,
> §5.2), so a worn module does not look new on its next helmet, and no separate carried-in baseline is sent: §6.2's
> columns are not added (the fleet schema has none). The exact counts a helmet in the
> characterisation window sends (`REQ-SHDR-25`) are that helmet's own totals, never the odometer's, because an exact
> total in two helmets' rows is the join this section exists to break. The edges are
> 50%, 80% and 100% of the rated life, provisional (`UC-469`; the user, 2026-12-31), and a helmet sends no bucket until
> the part's rated life has a source. Nothing is built.

---

## 7. Fleet characterisation data programme (CHAR-1, CHAR-2)

### 7.1 Why the relaxation was adopted

Rev D added `DOSE-01`, prohibiting any per-socket dose, energy, [irradiance](GLOSSARY.md#irradiance),
on-time or duty column in SHDR, on the reasoning that at 80-socket resolution
such a figure reconstructs a user's treatment geography, and treatment geography
implies indication.

That invariant also blocks the question it is now necessary to answer. Module
degradation cannot be attributed to socket position without an **exposure
denominator**: without one, "this socket is thermally punishing" and "this
socket simply gets driven more" are indistinguishable, and a rotation optimiser
trained on the difference is fitting noise.

The prior favours position mattering. Four mechanisms in the thermal work make
socket position load-bearing, and in every case the [CFD](GLOSSARY.md#cfd) **designs to worst case
rather than resolving per position** — correct for a safety limit, and precisely
why it cannot answer an aging question:

1. **Zone power map.** NP-THERM-CFD-001 §4 distributes heat per the zone power
   map and designs the worst-case (highest-flux) zone: 0.10–0.15 W/cm² at [T1](GLOSSARY.md#t1)
   standard, 0.25–0.35 W/cm² at the [T2](GLOSSARY.md#t2) 1170 zone.
2. **Perfusion.** Pennes blood perfusion is the heat sink and varies by scalp
   region; the CFD sweeps it as a `{low, mid, high}` band, not a per-socket map.
3. **Bezel standoff.** Optical modules stand 0.6–1.0 mm off the scalp; electrode
   modules protrude *past* the bezel, `s = 0` by design (NP-THERM-BEZEL-001) —
   a different thermal boundary condition, and module-kind-dependent.
4. **Fan convection.** Swept as a scalar `h = 25–100 W/m²·K`, not a
   per-position field; airflow over a curved bowl is not uniform.

### 7.2 Extended field set

Admitted to SHDR **for opted-in devices only** (§7.5), for the characterisation
window only, per socket per session:

- `emitter_on_seconds` — optical duty, the exposure denominator
- `thermal_seconds_over_threshold`
- `throttle_event_count`
- `peak_ntc_celsius` (already present in Rev 4)

`DOSE-01` is **narrowed, not removed**: delivered *dose* in J/cm² and raw
irradiance remain prohibited, being direct readouts of the therapeutic quantity
rather than of drive time. The CI check is amended to allow the enumerated
fields above and continue rejecting everything else.

Because collection is opt-in (§7.5), the relaxation is **cohort-scoped**:
`DOSE-01` continues to hold in its Rev 4 form for every device that has not
opted in, which will be the large majority of the fleet. The narrowed invariant
describes what the schema *may* carry, not what any given device *does* carry.

> **Rev 4 (2026-11-26), the principal's ruling on the Map 3 row (`NP-FW-NVRAM-001` §8.5, D-38).**
> Delivered dose does not matter for SHDR: the helmet's dose totals never reach the fleet, opted in or not, so this
> section and `DOSE-01` stand unchanged. Dose is kept per wavelength for the person's own app, as UHDR. The principal
> asked SHDR instead for how much each emitter is used, as totals per emitter, and for session counts per emitter as a
> measure of on/off switching, with consent for SHDR data coming from the warranty owner and never from individual
> users. That is already this opt-in's subject (§7.5.1). `NP-FW-NVRAM-001` §8.5 records the totals per emitter
> channel in the module's Map 3 row, as drive time of the class of `emitter_on_seconds` above, in Map 3's narrower
> shape: running totals per module, never per socket per session (`NP-FW-NVRAM-001` D-18). Specified, not built
> (`OI-NVRAM-23`). **Rev 5: they flow under this opt-in, within its window, with the Map 3 `throttle_count` and the
> list above** (the principal, 2026-11-26, `NP-FW-NVRAM-001` D-39). General SHDR consent has no time limit and covers
> what predictive maintenance needs on an ongoing basis. The §7.4 review gate sets that from this programme's data, and
> until it rules general consent covers the baseline only. The gate decides for the list above too, and nothing
> changes before it rules (`OI-NVRAM-27`, closed). They are Map 3 totals, not additions to the list above, which is
> unchanged. *(The Rev 4 reading the same day, that they ride on either consent, is replaced: the principal said general
> consent covers only what predictive maintenance needs, which is not known until this programme's data is analysed.)*

### 7.3 Time-box and fail-closed expiry (CHAR-2)

**Window:** ends at the earlier of (a) N devices × M sessions sufficient for the
§7.4 model, or (b) 24 months from first fleet upload.

**Expiry is enforced in firmware by a build-time constant**, after which the
extended fields are not populated. It is deliberately *not* a server-side
collection flag: a flag that must be actively flipped off is a flag that stays
on. The device stops producing the data; the [fleet DB](GLOSSARY.md#fleet-database) does not merely stop
asking for it.

**Nothing is retroactive.** Data already collected cannot be un-collected. This
asymmetry is the reason the window is bounded at adoption rather than reviewed
"when convenient".

> **Rev 4 (2026-11-26), the principal's ruling (`NP-FW-NVRAM-001` §8.5, D-39).** The characterisation opt-in is
> "just a time limited version of consent that, once the characterisation period ends, changes consent from 'yes' to
> 'no'". The window's end is therefore a transition from yes to no, and it prompts the warranty owner for general SHDR
> consent, because they may have changed their mind (`REQ-SHDR-12`, `docs/reference/data-architecture-detail.md` §5.4;
> app build `OI-NVRAM-26`). The default is no change, an unanswered prompt keeps the consent at its current content level, and it never re-enrols
> characterisation (`REQ-SHDR-09`). **Rev 5: the firmware stop above stands** for the whole extended content: §7.2's list,
> Map 3's per-emitter-channel totals and temperature bands, and `throttle_count`. General SHDR consent has no time limit,
> but until the §7.4 review gate rules it covers the baseline only; the gate then sets its ongoing content, and the
> owner is asked again, with what is added named in plain words, when an app update, broadcast alike to all warranty owners, carries the gate's result. Silence at
> either prompt keeps the consent at its current content level, and general consent grows only by asking
> (`NP-FW-NVRAM-001` D-39, `OI-NVRAM-28`). *(Replaced the same day: the Rev 4 form of this note said these Map 3 fields
> flowed past the window's end under either consent; the principal said general consent covers only what predictive
> maintenance needs, which this programme's data has to show.)*
>
> **Rev 6 (2026-12-01), the principal's ruling on `OI-NVRAM-30`: one opt-in and one window for everything
> (`NP-FW-NVRAM-001` D-43; `docs/human-input/oi-nvram-30-map3-char-window.md` §5).** The window above, N devices × M
> sessions or 24 months, is **replaced**. This programme has no window of its own: the extended content of §7.2 and of
> Map 3 is collected inside the accelerometer programme's window (`NP-FW-EMMC-002` §H.3.2, §H.3.4): the build gate
> `NP_ACCEL_CHAR_WINDOW_ENABLED` and programme `NP_ACCEL_CHAR_PROGRAMME_ID` bound the programme, and
> `NP_ACCEL_CHAR_RECORD_BUDGET` (512 records per helmet, one per session gap) bounds each helmet. Collection of every
> extended field opens with `np_accel_char_window_open()` and stops with it; the end the app is told of is
> `np_accel_char_window_ended()`. The firmware stop above stands, and is that window's. §H.3.1 had already shown that
> the calendar bound in (b) cannot be enforced on a helmet with no clock. Whether 512 records per helmet is enough for
> the §7.4 model is not derived (`OI-MODID-05`, UC-242).

### 7.4 The review gate and its decision rule

At window close, fit degradation rate as a function of exposure, socket, and
module kind — socket as a random effect, exposure as a covariate:

```
degradation_rate ~ exposure + module_kind + (1 | socket)
```

| Outcome | Action |
|---|---|
| Socket variance component is a material fraction of total after controlling exposure | **Keep** socket, keep a duty denominator, size the retained precision to the effect |
| Socket variance component negligible | **Collapse** `socket_number` to don't-care or drop it, and drop the duty fields — this is the outcome the programme exists to license |
| Effect present but explained entirely by module kind | Keep `socket_part_type_wear`, drop socket-level duty |

The second outcome is the goal, not a disappointment: it would license reverting
to the strictest data set with evidence rather than assumption.

**Idle aging must be in the fit (added 2026-09-28, NP-FW-NVRAM-001 Rev 8
§5.3.1, D-30).** A module in a rarely-driven socket ages by the calendar and
gains exposure slowly. If idle aging contributes anything, that module shows
more degradation per unit exposure, and the model above attributes it to the
socket. That is a false positive on the outcome the table turns on. The fit
therefore carries two more covariates beside exposure. **Presence** is
`module_session_count`, the sessions the module sat in the helmet whether
driven or not. **Calendar age** is `last_seen_month` minus
`module_manufacture_date`, in months. Both come from the same `module_life`
row and are already in SHDR, so no field and no clock finer than `TIME-01`'s
month is added. The one axis missing is sub-month cadence, and it stays
missing (§7.5.1.1). The gate states the assumption it cannot test: cadence
acts on the part only through the measured thermal fields (§7.2). A mechanism
that needs sub-month spacing and leaves no thermal trace is characterised on
the bench, never by adding a clock to SHDR.

### 7.5 Consent: opt-in, with reciprocity (CHAR-3)

The extended set is collected **only from devices whose operator has
affirmatively opted in**, and participants receive predictive maintenance first
— earlier access to the Phase 2/3 personalised models their data trains
(CLAUDE.md §5.2).

This is the right structure, and not merely a softer one. The extended set is a
materially new category of SHDR content: an 80-socket duty map is
treatment-geography data, and the programme's own precedent classes far weaker
signals as health-adjacent — CLAUDE.md §5.1 holds that *a per-device count of
anonymisation validate-failures* is health-adjacent under WA [MHMD](GLOSSARY.md#mhmd) / [GDPR](GLOSSARY.md#gdpr) Art. 9
because it weakly signals something about the wearer. A duty map is a much
stronger signal than a failure count. Folding that into [warranty registration](GLOSSARY.md#warranty-registration)
would have been bundled consent for a purpose the registrant never contemplated.
A separate, affirmative, granular, revocable opt-in with a stated benefit is what
the same reasoning asks for.

> **Rev 5 (2026-11-26) — the argument above stands (`NP-FW-NVRAM-001` §8.5, D-39).** It covers Map 3's
> per-emitter-channel totals, temperature bands and `throttle_count` as well as §7.2's list: they flow only under this
> opt-in, within its window. General SHDR consent, given at registration, has no time limit and covers what predictive
> maintenance needs on an ongoing basis. The §7.4 review gate sets that, and the owner is asked before it grows
> (the principal, 2026-11-26). *(Replaced the same day: the Rev 4 form of this note recorded this argument as superseded
> for those Map 3 fields, on a reading that either consent admitted them; the principal's refinement restored it.)*
>
> **Rev 6 (2026-12-01) — the argument above is SUPERSEDED IN PART (the principal, 2026-12-01, `OI-NVRAM-30`;
> `NP-FW-NVRAM-001` D-43; `docs/human-input/oi-nvram-30-map3-char-window.md` §5).** The principal: *"There should be
> aingle [a single] SHDR optin and it should be for everything (accelerometer and all the other fields). Anything else will be
> too complex for warranty owners (who likely aren't technically oriented)."* Read as one *characterisation* opt-in:
> one enrolment, one window and one consent screen cover the accelerometer programme (`NP-FW-EMMC-002` §H), §7.2's
> list, Map 3's per-channel totals and temperature bands, and `throttle_count`. **What is superseded:** that this
> programme's content needs an opt-in of its own, granular against the accelerometer programme's, and that folding the
> duty map into that other grant would be bundled consent. The principal judged one choice clearer for warranty owners
> than two. **What stands:** the opt-in is still separate from warranty registration and from general SHDR consent
> (`REQ-SHDR-08`), affirmative and revocable, so the bundled-consent concern about registration above still holds; and
> the one screen must name everything the opt-in covers, duty map included, in plain words (`NP-FW-EMMC-002`
> `OI-EMMC2-12`, Appendix A.3 note).

The reciprocity is genuine rather than decorative, and it should be described as
the honest exchange it is: the fleet model cannot personalise for a device whose
exposure it cannot see, so participants get better predictions *because* of what
they contributed, not as an inducement bolted on afterwards.

#### 7.5.1 Registrant-scoped consent is sufficient in every configuration

The opt-in binds to the **warranty owner**, consistent with the existing SHDR
consent subject (CLAUDE.md §6.0). It does not need to bind to the wearer in any
device configuration, and the reason is structural rather than incidental.

**The operative distinction is between describing a person and being
attributable to one.** On a device with a single wearer the duty map *describes*
that person — it is a coherent profile of one human. It is nonetheless not
*attributable* to them, because **no record anywhere in the system states who
the wearer is.** SHDR holds no user identifier; the warranty database, which
SHDR cannot join, names the **registrant**; and nothing in either store records
the relationship between registrant and wearer. A device bought by a parent for
a child reaches, at most, the parent's registration record — there is no field,
in any store, that says the child is the user.

Consent is owed to an identifiable subject. There is no identifiable subject
here, in any configuration, so the registrant may consent in all of them. The
full taxonomy is in §A.2.

What remains is an *informational* interest rather than a legal one: a sole
wearer may reasonably want to know a profile of their usage leaves the device,
even one nobody can tie to them. That is served by telling them, which §A.3
does, not by requiring their consent.

**Why the mixture argument still matters.** It is not load-bearing for who may
consent — the paragraph above settles that — but it is what makes the disclosure
*weaker still* on a shared device, and it is the part that can be verified
against the schema rather than argued. §6.0 rightly holds
that a clinic has not consented on any patient's behalf, but that principle
bites on data *about a patient*, and for a mixed-use device the extended set is
not that. SHDR carries **no per-session subject identifier and no clock**,
verified against the live catalog of the Rev 4 schema:

| Probe | Result |
|---|---|
| Columns matching `user\|patient\|subject\|person\|tag\|session_id\|episode\|visit\|operator\|wearer` | **none** |
| Columns of type `timestamp`/`time`/`interval` | **none** |
| `date`-typed columns | `ingest_month`, `last_seen_month` (month-truncated retention anchors) and `manufacture_date`, `module_manufacture_date` (factory facts, month-truncated since SHDR schema Rev G, `OI-PRIV-58`; calendar age is counted in months) |

A duty row is therefore `(warranty_token, session_index, socket_number,
module_ref, duty)` — a device, an **ordinal**, a position, and a number. On any
shared device — a clinic's, or a household's — the duty stream is a **mixture
over everyone who used it**, with nothing marking where one person's sessions end
and another's begin. Attributing a socket pattern to an individual would require
aligning session ordinals against an appointment book or a household routine, and
the timestamp that alignment needs does not exist: `ingest_month` is
month-granular by construction (Rev B timestamp minimisation), and
`session_index` is a counter, not a clock.

So the registrant of a shared device is not disclosing data about any wearer.
They are disclosing **device utilisation**, which for a clinic sits downstream of
clinical decisions the clinic already owns as its own record. That is a
disclosure the registrant is entitled to authorise.

Note the limit of this particular argument: it depends on the mixture, so it
lapses on a sole-wearer device, where the duty map does resolve to one person.
That is why it is not the argument the consent model rests on. The load-bearing
one is the absence of any wearer identifier (above), which holds in every
configuration; the mixture merely adds a second, independent layer wherever a
device is shared.

#### 7.5.1.1 INVARIANT — the two absences the consent model depends on

Owner-scoped consent is sufficient **because of** those two absences, which
makes them load-bearing rather than hygiene. Either one returning reopens the
question and would force a user-bound opt-in:

- **No sub-month clock in SHDR.** Enforced by CI check `TIME-01`.
- **No per-session subject identifier in SHDR.** Partially enforced by `PII-01`
  (`\buser_id\b`, `\bpatient_id\b`, `\bcustomer_id\b`).

Anyone removing or narrowing those checks must understand they are not tightening
data hygiene — they are removing the foundation of this consent model.

**A live gap in the second one.** CLAUDE.md §3 (T2 additions) already defines an
*"anonymized session tag: random session identifier for clinical multi-patient
environments — clinic holds patient-to-tag mapping"*. That is precisely the
column that would restore per-patient attribution on a shared device, and a
column named `session_tag` or `anon_session_tag` would **not** be caught by
`PII-01`'s current patterns. It is correctly absent from the schema today
(verified), but nothing stops it being added. **OI-MODID-07** proposes extending
the pattern list to close that. Note the tag is designed so *[NeurOne](GLOSSARY.md#neurone)* cannot
cross-reference it — but the *clinic* holds the mapping, and the clinic is the
party whose consent is standing in for the patient's here, so the tag's presence
would matter even though NeurOne could not resolve it alone.

#### 7.5.2 Non-coercion invariant (CHAR-4)

Participation may buy **earlier and better** maintenance prediction. It must
never buy **baseline safety**. Every safety-critical reminder and every
interlock in CLAUDE.md §4.2 and §5.2 applies identically to non-participants;
what they forgo is Phase 2/3 personalisation and early access, not protection.
A choice whose refusal degrades safety is not a free choice, and would make the
opt-in coercive in exactly the way the structure is meant to avoid.

#### 7.5.3 Withdrawal

Opting out stops extended-field collection from the next session. It does not
retroactively remove data already in the fleet model, and the enrolment text
must say so plainly — the same irreversibility notice the research-consent flow
already gives (CLAUDE.md §6.2 L3).

### 7.6 Selection bias — the methodological cost of opt-in

Opt-in buys consent legitimacy and costs statistical generalisability, and the
review gate must account for it rather than discover it afterwards.

The [characterisation cohort](GLOSSARY.md#characterisation-cohort) is **self-selected**. Opted-in devices plausibly
differ systematically from the fleet: more engaged owners, heavier users, a
different clinic-to-home mix, possibly a different protocol mix. Any of those
correlates with socket duty, which is the exact covariate the §7.4 model
controls for.

Consequences for §7.4:

- The socket-position conclusion is estimated **on the cohort**, and its
  generalisation to the whole fleet is an assumption, not a result.
- Cohort composition must be compared against the fleet on the variables SHDR
  *does* hold for everyone — device model, session count, config tier,
  clinic-vs-individual registration — so the direction and rough size of any
  skew is known.
- A **negative** result (socket does not matter) is the more robust one under
  selection bias: if position fails to explain variance even in a cohort skewed
  toward heavy use, that conclusion travels to lighter users comfortably. A
  positive result sized on heavy users should not be extrapolated to the fleet
  without stating the assumption.

**OI-MODID-01 (BLOCKING)** — §9.

---

## 8. Impact

### 8.1 SHDR schema (a Rev 5 change, not made here)

| Change | Tables |
|---|---|
| `module_uid BYTEA(8)` → `module_ref BYTEA(16)` | `module_inventory`, `module_placement_events`, `module_life`, `pbm_module_telemetry`, `module_thermal_telemetry`, `module_rotation_advice` |
| Add `carried_in_*` baseline columns (coarsened) | `module_life` |
| Add extended exposure fields | `pbm_module_telemetry`, `module_thermal_telemetry` |
| Degenerate-value CHECKs re-derived for the ref domain | all of the above |

`socket_number` is **unchanged and retained** — that is the point of §7.

### 8.2 CI gates

- `MODUID-01` → **`MODREF-01`**: ref is `BYTEA`, length-checked to 16, degenerate
  values rejected; and a new assertion that **no `module_uid` column exists
  anywhere**, so the raw UID cannot reappear by a later edit.
- `DOSE-01`: amended to the §7.2 allow-list; continues to reject J/cm² and
  irradiance.
- New `CHAR-01`: the extended fields carry the characterisation-window marker,
  so they cannot outlive the programme unnoticed.
- Live constraint suite (`ci/shdr/shdr_schema_constraint_tests.sql`) extended to
  cover the new constraints, with reject- and accept-cases as established.

### 8.3 Firmware

| Area | Work |
|---|---|
| On-module (U1) | Odometer record, 2-slot rotation, CRC over UID ‖ payload, I2C read/write commands; mate-increment command honoured at most once per power-up (§5.3.1) |
| `hub_control` | Odometer read at inventory, baseline seeding, coarsening before SHDR write; mate detection from the previous observation of each socket, never from a first observation (§5.3.1) |
| Config partition | `fleet_key` record; enrolment import/export |
| Factory reset | No new step — R-7 already destroys the key (§4.3). Add a **test** asserting it does |

### 8.4 What this closes

**OI-EMMC2-08 is resolved** by §4 + §6, and can move from BLOCKING to closed once
§9's open items land. The mate-cycle concern recorded alongside it in that open
item is unaffected and remains a live judgment.

---

## 9. Open items

| OI | Description | Blocking for |
|---|---|---|
| **OI-MODID-01** | Opt-in enrolment and withdrawal text. **DRAFTED — Appendix A.** One ungated enrolment screen for all registrants, withdrawal, and programme-close copy. Remaining to close: legal review, and OI-MODID-08 first (consent text cannot contradict the standing privacy notice). **Rev 6 (the principal, 2026-12-01, `NP-FW-NVRAM-001` D-43):** one characterisation opt-in covers this programme and `NP-FW-EMMC-002` §H, so the enrolment, withdrawal and close copy is one set, written under `NP-FW-EMMC-002` `OI-EMMC2-12`, naming everything the opt-in covers in plain words; Appendix A is input to it | **BLOCKING — before any characterisation-window collection** |
| **OI-MODID-08** | **NP-PRIV-NOTICE-001 Rev 3 §2 conflict.** The notice states SHDR *"contains no user biology and cannot identify you — it describes your device's condition only."* True of the standard set; **false for an opted-in single-user device**, where per-socket drive time is a record of which areas of that user's head are treated. Scope the §2 claim to non-participating devices and cross-reference the enrolment disclosure | **BLOCKING — must land BEFORE enrolment copy ships** |
| **OI-MODID-07** | **ELEVATED — now the sole guarantor of the consent model.** Extend `PII-01` to reject a per-session subject tag (`session_tag`, `anon_session_tag`, and the T2 anonymized-session-tag concept generally). §7.5.1 rests entirely on no wearer identifier ever entering SHDR; this check is what enforces it, and the T2 tag is designed with the *clinic* holding the mapping. Without it the registrant-scoped consent argument fails in every configuration, not just some | **BLOCKING for schema Rev 5** |
| **OI-MODID-06** | Cohort-vs-fleet skew analysis plan (§7.6) — which comparison variables, and the statement of assumption required before generalising a positive socket result beyond the cohort | Review gate (§7.4) |
| ~~**OI-MODID-02**~~ | **Folded into `OI-PRIV-125` (2026-12-31):** a carried-in baseline is coarsened into the rated-life buckets of `OI-PRIV-82` Q4 A, so its widths are chosen there and nowhere else (§6.3, the callout). Original text: ~~Coarsening bucket widths for carried-in baselines (§6.3), sized against real fleet figures~~ | — (was: schema Rev 5) |
| **OI-MODID-03** | EEPROM retention derating at the module's actual time-at-temperature distribution vs the 55 °C / 40-year figure (§5.4) | Module firmware release |
| **OI-MODID-04** | `fleet_key` enrolment UX and its authentication requirements; behaviour when an owner sells one device out of a group | App + firmware |
| **OI-MODID-05** | N and M for the §7.3 window, and the effect-size threshold for the §7.4 decision rule. **Rev 6:** the §7.3 window is replaced by `NP-FW-EMMC-002` §H's (512 records per helmet, `NP_ACCEL_CHAR_RECORD_BUDGET`; the principal, 2026-12-01, `NP-FW-NVRAM-001` D-43), so N and M are no longer this programme's to set. What stays open: whether that budget gives the §7.4 model enough sessions per helmet (UC-242), and the effect-size threshold | Programme start |
| ~~**OI-MODID-10**~~ | ✅ **CLOSED 2026-12-12 (Rev 9; the principal, 2026-12-11): two 64-byte slots, and `mate_cycles_observed` and `throttle_events` are 32 bits (§5.2).** The record is 36 bytes, so the tile's odometer window grows from 32 bytes to 36, and one transaction still reads or writes it (`NP-FW-HEXTILE-001` §5.2, §8.1). Two slots keep all of the power-loss protection, and endurance halves, to 46 years in the clinic case (§5.3). Original text: ~~*(added 2026-12-12, Rev 8, the principal's ruling of 2026-12-11)* **`mate_cycles_observed` is to be 32 bits, and §5.2's slot has no room for it.** Widening it takes two bytes, and the 32-byte slot has one reserved byte. `throttle_events`, the slot's other 16-bit counter, is the same case. The four-slot rotation is a power-loss measure, not an endurance one (§5.3), and two slots give the same protection, so the slot can grow at the cost of copies (two of 64 bytes, or three of 40), or keep 32 bytes by giving up bytes elsewhere (a CRC-16 for the CRC-32 that binds the record to its module, a one-byte magic), or the tile's MCU can change to one with more EEPROM. Not chosen~~ | — |
| **OI-MODID-09** | *(added 2026-09-28, found while closing NP-FW-NVRAM-001 OI-NVRAM-18)* **`distinct_socket_count` has no specified computation.** §5.2 carries it as a uint8, but the odometer holds net totals only, never history. So `U1` has no socket list to tell a new socket from a revisited one, and it cannot see its socket number at all unless the hub tells it. Specify who computes the count and from what, or retire the field under CLAUDE.md §18 if nothing requires it. Keep D-20 in view: a per-socket list would be a placement history | Module firmware release |

## 10. Verification

Proposed gate **MOD-ID-1** (NP-COORD-001):

| Check | Method |
|---|---|
| Raw `module_uid` never appears in an SHDR upload | Firmware test + `MODREF-01` CI assertion |
| Refs incomparable across fleets | Unit test: two keys, one UID, distinct refs |
| Factory reset rotates every ref | Integration test over the R-1…R-12 sequence |
| Odometer survives power loss mid-write | Injected power-fail at each slot offset; newest-valid-CRC recovery asserted |
| Odometer rejects a transplanted record | CRC-over-UID negative test |
| Mate counted from the hub's previous observation only (§5.3.1) | Hub test: an empty→present or UID-change poll sends one increment; a first observation after an absent or invalid cache sends none; a re-poll after a failed inventory sends none |
| `U1` honours one mate increment per power-up (§5.3.1) | Module test: a repeated command in one power-up writes once, and a power-cycle re-arms it |
| Carried-in baselines are coarsened on upload | Assert uploaded value ≡ 0 mod bucket width |
| Extended fields stop at window expiry | Build-time expiry test with a clock past the boundary |
| Extended fields absent without opt-in | Upload from a non-opted-in device asserted to carry none of §7.2 |
| **No per-session subject identifier in SHDR** | Catalog assertion over `information_schema.columns` — the §7.5.1.1 invariant, checked against the live schema, not the DDL text |
| **No sub-month clock in SHDR** | `TIME-01` plus the month-truncation CHECKs already in Rev 4 |
| Non-participation does not degrade safety | Assert every §4.2 interlock and safety-critical reminder fires identically with opt-in off |

---

## Appendix A — Enrolment and withdrawal copy (addresses OI-MODID-01)

Draft product copy for the §7.5 opt-in. Voice and structure follow
NP-PRIV-NOTICE-001. **One gated flow, not per-audience variants** — the
disclosure branches on how many people use the device, which is not knowable
from whether it was bought by a person or an institution (§A.2).

### A.1 Prerequisite — a conflict with the live privacy notice

**NP-PRIV-NOTICE-001 Rev 3 §2 currently states, of SHDR:**

> *"Your SHDR contains data about the device's condition, not about you"* … *"SHDR
> contains no user biology and cannot identify you — it describes your device's
> condition only."*

For the standard SHDR set that is accurate. **For an opted-in single-user
device it would no longer be**, because per-socket drive time on a device with
one user is a record of which areas of that user's head are treated and how
often. The notice would be making a promise the programme breaks.

This must be fixed **before**, not alongside, enrolment: consent text that
contradicts the standing privacy notice is not informed consent. See
**OI-MODID-08** (§9). The minimum change is to scope the §2 claim to
non-participating devices and cross-reference the enrolment disclosure.

### A.2 Describing a person is not the same as being attributable to one

Two earlier drafts of this appendix got this wrong in two different ways, so the
distinction is stated here rather than assumed.

The first draft split the copy by audience — individual owner versus clinic — on
the assumption that a home device has one user. False: households contain
several people and any subset may use the headset.

The second draft fixed that by gating on *how many* people use the device, and
routed the "one wearer who is not the registrant" case to the wearer for
consent. **That was also wrong**, for a subtler reason. It rested on the claim
that a sole-wearer duty map is *attributable* to that wearer. It is not:

> **No record anywhere in the system states who the wearer is.**
>
> SHDR holds `warranty_token → duty map` and no user identifier (§7.5.1). The
> warranty database — which SHDR cannot join — names the **registrant**, not the
> wearer. Nothing in either system records the relationship between them. A
> device bought by a parent for a child yields a duty map reachable, at most, to
> *the parent's* registration record. There is no field, in any store, that says
> the child is the user.

So on a sole-wearer device the data **describes** one person — it is a coherent
profile of a single human — while remaining **un-attributable** to them. Those
are different properties, and only the second creates an obligation to obtain
that person's consent. Consent is owed to an identifiable subject; there is no
identifiable subject here, in any configuration.

| Configuration | Describes one person? | Attributable to them? | Who may consent |
|---|---|---|---|
| One user, who registered the device | Yes | No | **Registrant** |
| One user, who did not register it | Yes | **No** — nothing names them | **Registrant** |
| Several users | No — mixture | No | **Registrant** |

**The registrant may consent in every configuration.** The gating question of the
previous draft therefore has no consent function and is removed. What survives is
an *informational* interest, not a legal one: a sole wearer may reasonably want
to know that a profile of their usage leaves the device, even one nobody can tie
to them. That is served by telling them, not by asking them — §A.3.

**This makes OI-MODID-07 the sole guarantor of the whole argument.** Everything
above depends on no wearer identifier ever entering SHDR. The T2 anonymized
session tag is precisely such an identifier, is designed with the *clinic*
holding the mapping, and is not currently caught by `PII-01`. Its exclusion is
now load-bearing for the consent model, not merely tidy.

### A.3 Enrolment — one screen, all registrants

> **Rev 6 (2026-12-01) — this is no longer a screen of its own (the principal, 2026-12-01, `OI-NVRAM-30`;
> `NP-FW-NVRAM-001` D-43).** One characterisation opt-in covers everything, so there is one enrolment screen, the one
> `NP-FW-EMMC-002` §H's enrolment copy needs (`OI-EMMC2-12`). It must name, in plain words, everything the opt-in
> covers: the drop and impact histogram, how long each emitter channel was driven and in how many sessions, time in
> temperature bands, how often the heat limiter engaged, and §7.2's per-socket fields. The draft below stays as input
> to that one screen, and its "Maintenance study" setting becomes that opt-in's. No copy is written here.

> **Help us learn what actually wears your modules out**
>
> We want to find out whether *where* a module sits in the headset affects how
> fast it wears out. We genuinely don't know yet. Answering it needs detail we
> don't normally collect, so we're asking rather than assuming.
>
> **What we'd collect, per module, per session**
>
> - how many seconds each module's emitters were driven
> - how long each module spent above its warm threshold
> - how often the heat limiter engaged
> - the peak temperature each module reached
>
> **What it never includes**
>
> No brainwave or heart-rate data. No treatment dose. No names, email, or
> address. **No record of who was wearing it** — the device does not report who
> is using it, and we have no way to tell one user's sessions from another's.
> **No clock** — we record which session number something happened in, never the
> date or time of day, so this cannot show *when* the headset is used or build a
> picture of anyone's routine.
>
> **What it can show**
>
> Which areas of the head this headset treats, and how much.
>
> - **If one person uses this headset,** that is a picture of *their* treatment
>   pattern — though one we cannot connect to them, or to anyone, by name.
> - **If several people use it,** the sessions arrive mixed together with nothing
>   marking where one person's end and another's begin.
>
> Either way it tells us about the *device*. We'd rather set that out plainly
> than describe this as anonymous and leave you to work out what it means.
>
> **If someone else uses this headset, please tell them** this is being
> collected. They can't be picked out of it — but they should hear it from you
> rather than from a settings screen.
>
> **What you get**
>
> Your device joins the group we can build personalised maintenance predictions
> for first. We can only predict wear for a device whose workload we can see — so
> this follows from taking part rather than being a reward for it. If too few
> people take part the personalised models may not arrive, and we will tell you
> either way.
>
> **What does not change**
>
> Every safety feature works identically whether you take part or not, and every
> safety-critical alert arrives the same way. Taking part buys earlier and better
> *maintenance* predictions. It never buys safety.
>
> **This ends by itself.** Collection stops automatically at the end of the study
> window — you don't have to remember to turn it off.
>
> **You can stop at any time** — Settings → Device data → Maintenance study.
>
> ☐ **Yes, include my device**  ☐ **No thanks**
>
> "No thanks" changes nothing about how your device works.

Institutional registrants see the same screen with "someone else" phrased as
"your patients", plus **per-device control** — enrol a whole fleet or select
individual devices. There is no separate clinic flow and no single-patient
branch: a clinic device used by one patient and a home device used by one person
are the same case, and §A.2 resolves both the same way.

### A.4 Enrolment does not survive a change of custody

Removing the gating question (§A.2) removes the need to re-confirm household
composition, since nothing in the flow now depends on it. One requirement
survives, and it is about custody rather than composition:

**Enrolment must not persist across a factory reset.** Reset already marks a
change of custody (`device_transferred`, NP-FW-EMMC-002 §A.6) and already
rotates `fleet_key` (§4.3). A consent decision made by a previous registrant
must not silently continue to authorise collection for a new one. A device
coming out of reset starts **un-enrolled** and asks again.

The setting must also stay reachable and editable throughout — enrolment is a
standing choice in Settings, not a one-time onboarding question that cannot be
revisited (§A.5).

### A.5 Withdrawal

> **You've left the maintenance study**
>
> Your device stops sending the extra detail from your next session onward.
>
> **What we cannot undo:** detail already contributed remains in the models it
> has already trained. We cannot remove one device's contribution from a model
> that has already learned from it. This is the same limitation that applies to
> research data, and it is why we mention it here rather than at the point you
> try to leave.
>
> **What returns to normal:** your device goes back to standard maintenance
> predictions — the same ones every non-participating device receives.
>
> **What never changed:** every safety feature and safety-critical alert. Those
> were never part of this.

### A.6 Programme close notice

> **The maintenance study has ended — thank you**
>
> Your device has stopped sending the extra detail. Nothing is required from you.
>
> **What we learned:** [result summary, including a null result if that is the
> finding.]

Publishing the outcome to participants — including a null result — mirrors the
research-consent L4 commitment (CLAUDE.md §6.2) and is the point at which a
"collect more now, prune later" programme demonstrates it meant the second half.

---

*NP-MOD-ID-001 Rev 1 is a DRAFT for principal review. It specifies no code and
changes no schema; implementation follows approval, OI-MODID-08 (privacy-notice
correction), and legal review of Appendix A.*

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 2 | 2026-11-22 | NeurOne Software Engineering | **The date-typed columns row: `manufacture_date` and `module_manufacture_date` are month-truncated since SHDR schema Rev G (`OI-PRIV-58`).** |
| 3 | 2026-11-26 | NeurOne Firmware Engineering | **§5.3.1 item 5: a note that the principal's ruling in NP-FW-NVRAM-001 §8.5 puts a mate-cycle running total in the helmet's Map 3 row and in the fleet upload; the total, not an event, so D-20 holds.** |
| 4 | 2026-11-26 | NeurOne Firmware Engineering | **§7.2: a note recording the principal's 2026-11-26 ruling: the dose never reaches the fleet, so §7.2 and DOSE-01 stand; SHDR consent is the warranty owner's, as §7.5.1 already binds this opt-in; the per-emitter-channel totals of NP-FW-NVRAM-001 §8.5 are drive time, and whether they ride on this time-boxed opt-in or on the warranty owner's SHDR consent at registration is put to the principal (OI-NVRAM-25 (b)); no field added to the list §7.2 note updated: the totals ride on either consent (OI-NVRAM-25 (b)). §7.3: the window's end is a transition from yes to no that prompts for general SHDR consent, and the stop is superseded in part for Map 3's totals. §7.5: the bundled-consent argument kept, superseded in part for those totals (OI-NVRAM-27 (a)).** |
| 5 | 2026-11-26 | NeurOne Firmware Engineering | **§7.3's firmware stop and §7.5's bundled-consent argument stand for the whole extended content, Map 3's totals included; the §7.4 review gate sets general SHDR consent's ongoing content, and the owner is asked again when an app update carries its result; the Rev 4 notes that recorded them as superseded in part are marked replaced. §7.2's note corrected to match.** |
| 6 | 2026-12-01 | NeurOne Firmware Engineering | **§7.3's own window replaced by NP-FW-EMMC-002 §H's; §7.5's argument for a granular opt-in of its own marked superseded in part, with the principal's ruling and reason (2026-12-01, NP-FW-NVRAM-001 D-43); Appendix A.3 becomes input to the one enrolment screen (OI-EMMC2-12); OI-MODID-01 and OI-MODID-05 notes.** |
| 7 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 8 | 2026-12-12 | NeurOne Systems Engineering | **§5.2 and §9: `mate_cycles_observed` is to be 32 bits (the principal, 2026-12-11), and the 32-byte slot has one spare byte; new `OI-MODID-10` holds the layout choice, with `throttle_events` the same case.** |
| 9 | 2026-12-12 | NeurOne Systems Engineering | **§5.2, §5.3, §5.3.1, §8.3 and §9: two 64-byte slots in place of four of 32, each holding one 36-byte record, and `mate_cycles_observed` and `throttle_events` are uint32 (the principal, 2026-12-11). Two slots keep all of the power-loss protection; §5.3's endurance figures halve (46 years in the clinic case), and the mate writes add 250 per slot over the part's life. `OI-MODID-10` closed.** |
| 10 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 11 | 2026-12-31 | NeurOne Systems Engineering | **§5.2: a note that the module's light calibration does not fit the odometer's memory layout as it stands, with the arithmetic. The layout does not change.** |
| 12 | 2026-12-31 | NeurOne Software Engineering | **§6.3, §9: the proposed coarsening widths (250 sessions, 25 mating cycles) are withdrawn; a module's carried-in use is coarsened into the rated-life buckets of OI-PRIV-82 Q4 A, taken from its own odometer, and no separate baseline is sent. Exact counts sent in the characterisation window are the helmet's own. OI-MODID-02 folded into OI-PRIV-125.** |
| 13 | 2027-01-02 | NeurOne Software Engineering | **§4.3: the main processor is the STM32N657 (2026-12-22).** |
