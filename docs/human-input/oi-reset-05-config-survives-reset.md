# Decision brief: OI-RESET-05: what of Config a factory reset must keep, and where the SHDR key comes from

**Status:** ANSWERED 2026-12-04 by [the principal](../GLOSSARY.md#the-principal): Q1 option 1; Q2 option 2, conditional on `OI-PRIV-32` Q1 choosing
the fused-key path. Recorded in `NP-FW-EMMC-002` §B.3 and the decisions log. Not a [controlled document](../GLOSSARY.md#controlled-document); see
`docs/human-input/README.md`.

**GitHub issue:** [#340](https://github.com/stevehickman/NeuroPulse/issues/340) ([eMMC](../GLOSSARY.md#emmc) data at rest and real [HAL](../GLOSSARY.md#hal)
backing, which the Config store on the target is part of). No new issue was opened.

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-RESET-05` in `docs/status/pending-decisions.md`)

**To:** the principal.

**Response received:** "recommendations accepted" (the principal, 2026-12-04), on the options as set out in §4 and §5.

## 1. Why this brief exists

R-10 of the factory reset (`NP-FW-EMMC-002` §B.3) "writes only: new [TRNG](../GLOSSARY.md#trng) salt, new [warranty token](../GLOSSARY.md#warranty-token), and factory firmware
defaults to Config partition", after R-7 zeroes the whole of Config. Building R-10 on the target (`OI-RESET-05`) showed
that Config also holds things that are not the previous owner's and cannot be rewritten from firmware defaults.
`NP-FW-NVRAM-001` §2's table lists Config as holding, among others: the device serial, **factory calibration**, and the
**[SHDR](../GLOSSARY.md#shdr) key under the [SNVS](../GLOSSARY.md#snvs) [OTPMK](../GLOSSARY.md#otpmk)**. `NP-FW-NVRAM-001` §3.2 adds that NeurOne "can re-derive the SHDR key for any device
using MRK + device serial number" (`NP-FW-EMMC-001` `EMMC-SHDR-05`). The device itself cannot re-derive the key, because
NeurOne holds the manufacturing root key. So, as written, every factory reset destroys the unit's calibration, its
serial and its SHDR key, and R-10 cannot put them back. No [open item](../GLOSSARY.md#open-item) covered this.

## 2. What the reset is for

§B.3 R-12: after the reset the "device presents as factory-new to the next owner". Its purpose is that nothing of
the previous owner's survives. By `CLAUDE.md` §5.1's test, calibration, the serial and the SHDR key describe the
**device**, not the person. Destroying them adds little to that purpose.

## 3. The trade-off

**For destroying them:**
- **The simplest reset.** A full Config wipe with no exceptions leaves no preserved region to get wrong. A "keep" list
  is a place where something person-related could later be stored by mistake and survive a reset.
- **A clean break from a tampered state.** If Config was corrupted or tampered with, nothing carries over. This helps
  only if a trusted copy can be put back, and nothing provides one today.
- **Little unlinkability.** A new SHDR key stops anyone who held the old one from reading the next owner's SHDR.
  Linkability across owners mostly survives anyway: SHDR is tied to the device ID, and only the warranty token is
  rotated, on purpose.

**Against:**
- **Calibration cannot be recreated on the device.** After a reset the helmet either runs uncalibrated or refuses to
  run. The documents do not itemise "factory calibration". If any of it feeds a safety function, such as [PBM](../GLOSSARY.md#pbm) dose
  metering or a temperature limit, running uncalibrated is not acceptable. An ownership transfer would then mean a
  service return, which the reset exists to avoid.
- **The device loses its SHDR key and its serial.** SHDR cannot be written under the specified key until the unit is
  re-provisioned. Re-provisioning means contacting NeurOne, which conflicts with "offline-capable permanently"
  (`CLAUDE.md` §1).
- **Fleet history breaks.** `CLAUDE.md` §5.2's [predictive maintenance](../GLOSSARY.md#predictive-maintenance) relies on a device's history. If the device's
  identity goes with Config, the post-reset unit looks new and its wear history is cut off.
- **The specification contradicts itself today.** Building R-10 as written would carry the contradiction into code.

## 4. Q1: where calibration, the serial and the wrapped SHDR key live

1. **A factory region the reset does not touch (recommended, chosen).** The serial, the factory calibration and the
   wrapped SHDR key move out of Config into a region written at manufacture and write-protected after it. Config then
   holds only owner and runtime data, and R-7 stays a full wipe. *Cost:* a change to the partition map
   (`firmware/bootloader/include/np_config.h`, `NP-FW-EMMC-001` §4) or use of an existing eMMC area. Also a write
   protection that survives the reset, a manufacturing step that writes the region, a boot path that reads it, and a
   rule, checked in CI, that nothing person-related is ever written there.
2. **Restore from a signed factory copy at R-10.** This works only if the copy is kept somewhere the reset does not
   touch, which is option 1 again. Fetching it from NeurOne instead breaks offline operation.
3. **Keep the specification as written.** Every reset destroys calibration, the serial and the SHDR key.

## 5. Q2: whether the SHDR key is stored at all

1. **Stored, wrapped, in the factory region of Q1.** This is the current design (NeurOne-re-derivable, wrapped under
   the SNVS OTPMK), moved out of Config.
2. **Never stored: derived on the device from fused material at every boot (chosen, conditionally).** There is then
   nothing to lose at a reset. The condition: `OI-PRIV-32`'s Q1 adopts the fused-key path for the [RPMB](../GLOSSARY.md#rpmb) key
   (`oi-priv-32-rpmb-key-source.md`, its recommended option A). If it does, the SHDR key is derived through the same
   kind of path and Q1's region stops holding it. Until then, option 1 holds.

**A consequence to confirm before option 2 is built.** `EMMC-SHDR-05` says NeurOne can re-derive any unit's SHDR key
from the manufacturing root key and the serial. A key derived on the device from a secret only the device holds is one
NeurOne cannot re-derive. Whatever relies on `EMMC-SHDR-05`, such as reading a returned unit's SHDR off its eMMC,
stops working. The principal's acceptance covers option 2 as conditional. This consequence is recorded with it in
`OI-RESET-08`, so it is decided knowingly when the condition is met.

## 6. What happens next

- `OI-RESET-07` specifies and builds the factory region: where it lives, its write protection, its exact contents,
  the manufacturing step and the boot path, and the CI rule that keeps person-related data out of it.
- `OI-RESET-08` holds Q2's conditional option.
- `OI-RESET-05` (R-10) waits on `OI-RESET-07`. It also waits on the Config store on the target: the block device and
  the [XTS](../GLOSSARY.md#xts) layer (#340).
- Everything else in Config stays there and is wiped at R-7, as now: the owner's settings, wireless credentials, the
  unlock-attempt state and `fleet_key`, which is destroyed on purpose (`NP-MOD-ID-001` MODID-3). Which of the device
  counters (the eMMC session counter, the bootloader version history) belong in the factory region is part of
  `OI-RESET-07`, decided item by item by §5.1's test.
