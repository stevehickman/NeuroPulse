# Service tier B: electronics repair

**Status:** DRAFT, written from the service network design on 2026-12-01 and awaiting review by the service owner, who is [the principal](../GLOSSARY.md#the-principal) (CEO). The scope, training and equipment are the design's; anything marked *interim* is routing guidance, not an approved procedure. Partners should not rely on it until that review is done.

**For:** electronics repair shops and technicians. Read `service-network-overview.md` first for the rules every tier follows.

## What you do

| Task | Notes |
|------|-------|
| [Zone module](../GLOSSARY.md#zone-module) replacement | The module is held by its cluster clamp and connects through spring contact pads, not a connector. It is reached with the helmet's bowls open. **Since 2026-12-30** the design has one shell and no cluster clamp: a tool releases each module's own catch (designed, not built). Replacement modules come from [NeurOne](../GLOSSARY.md#neurone) through the Depot |
| Recovery after a failed firmware update ([USB](../GLOSSARY.md#usb) recovery, "[DFU](../GLOSSARY.md#dfu)") | The helmet has two firmware banks and a USB recovery path |
| Storage ([eMMC](../GLOSSARY.md#emmc)) recovery | **Without ever reading user data.** You route the helmet to the Depot; you do not swap the chip. See below |
| Impact (record and route) | After a drop or knock: tier B does not inspect for clearance |
| Magnetometer ([fluxgate](../GLOSSARY.md#fluxgate-magnetometer)) calibration | **Depot only, for now** (ruled 2026-12-22, `OI-SVC-05`). A calendar-denominated service interval of three to five years, because the helmet cannot detect the drift itself; uses a test coil, which a tier B shop is not issued |

## What you do **not** do

- You do not read, decrypt, copy or ask for user data, a backup, a recovery code or a passphrase.
- You do not change the helmet's tier or write its [tier identity](../GLOSSARY.md#tier-identity), and you do not convert a Home ([T1](../GLOSSARY.md#t1)) helmet to Pro. If anyone asks, say it is
  not done at any service point.
- You do not bypass a safety check, a placement check or a signature check. You do not load firmware that is not a signed image from NeurOne.
- You do not make a design change. A helmet that does not meet its specification goes to the Depot.

## Before you start

- **Training:** 6 hours initially and a 2-hour practical every year.
- **Equipment:** an anti-static ([ESD](../GLOSSARY.md#esd)) workstation, a storage-chip (eMMC) adapter, and the recovery software, which you download from NeurOne.
  Work only on an ESD-safe surface; the electronics are static-sensitive.

## Procedures

| Task | Written procedure available? | Rules that already bind it |
|------|------------------------------|----------------------------|
| Zone module replacement | **Not yet** (for owners, the swap itself is in `zone-module-placement-guide.md`) | A replacement module must be the same type; after the swap the helmet must identify it and the placement check must pass. A module that will not seat is turned the wrong way: do not force it |
| Failed-update recovery (USB) | **Not yet** | The recovery path accepts **only a signed firmware image**, checked for signature and for a version floor before anything is written. It carries nothing else. Never use an unsigned or modified image, and never try to go to an older firmware than the helmet allows |
| Storage recovery | **Not yet** | The user's health data is encrypted under the user's own key, which nobody at NeurOne or any partner holds, so **it cannot be recovered by a partner**. A failed storage chip means a hardware swap, **done at the Depot, not by you**: a replacement chip has to be provisioned at a NeurOne fixture (ruled 2026-12-20, `OI-SVC-03`). The user then restores from their own backup. Never ask for the key or the backup |
| Impact | **Record and route only** (ruled 2026-12-22, `OI-SVC-04`) | Record what you see on the helmet's outside and the module seating, and open nothing that is not tool-free by design. **Send only what is actually broken** to the Depot: a damaged module or other detachable part is sent alone, not the helmet. A cracked shell, a damaged hub port or anything that does not detach sends the helmet. You do not measure, you do not power on a knocked helmet to check it, and you never say it is safe |
| Magnetometer calibration | **Not yet** | Needs the test coil. Without it, send the helmet to the Depot, which does precision calibration |

Draft step-by-step procedures are in `service-procedure-repair.md` and `service-procedure-calibration.md`. They are not issued: until the service owner issues them, do not improvise one; route the helmet to the Depot. *(Interim routing guidance.)*

## When to hand on

- A Pro ([T2](../GLOSSARY.md#t2)) unit, or anything that is not on this page: **the Depot**.
- A safety-relevant finding, or a report that someone was hurt or felt unwell, on a Home (T1) or a Pro (T2) unit: **to NeurOne support on the same business day**, separately from the helmet; do not give the helmet back to the person (`service-network-overview.md` rule 5).
- An optical or prescription task: **tier A.**

## Records

For each visit, record the date, helmet serial number, the task, parts replaced and any deviation. Your repair findings (failure modes seen
at service visits) are reported to NeurOne on a regular cycle so the design can be improved. Do **not** record anything about the person's
health or sessions.
