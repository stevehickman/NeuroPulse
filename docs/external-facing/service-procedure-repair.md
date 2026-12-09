# Procedures: repair (tier B)

**Status:** DRAFT, written on 2026-12-09 from the service network design and the documents named below, and **not yet reviewed by the service owner** (the principal, CEO). No partner has run it and no helmet hardware is committed, so every step describes the design, not a tested procedure. Where a figure, a tool or an acceptance limit is not defined anywhere, this document says so and sends the helmet on; it never supplies one. Until the service owner issues it, the *interim* routing in the tier document still applies.

**For:** electronics repair technicians after tier B training (6 hours, then a 2-hour practical each year). Read `service-tier-b-electronics-repair.md` and `service-network-overview.md` first.

**Rules that hold for every procedure here.** Work on an ESD-safe surface. Never read, copy, decrypt or ask for a person's data, backup, recovery code or passphrase. Never bypass a safety check, a placement check or a signature check. Never change or write the helmet's tier identity. Never force a part. **You do not tell a person a helmet is safe to use:** you report what you did and what you saw, and a helmet you cannot bring to a clean result goes to the Depot.

## R1. Zone module replacement

*Source: `zone-module-placement-guide.md`, `NP-HEX-ZM-001` §5.4a and §5.5 (the cluster clamp and the open-bowl swap). `docs/reference/durability-maintenance.md` §7.1 describes a per-module eject lever and a plug-in connector that the current design no longer has, so it is not used here.*

1. Ask for the module's position and type, in the person's words, and what the app says (Setup, Zone Modules: sockets filled, and whether a seated module could not be identified).
2. **Re-seat first.** Open the helmet's bowls (the four corner latches): the cluster clamps are reached only that way, and no session can run while they are open. Release the module's cluster clamp. This loosens the whole cluster (three to seven modules), and each module lifts on its own spring; lift out the one you want. **A module that does not come free once the clamp is released stops here: do not pry.** Look at the module's contact pads and its gasket for dirt or damage, and seat it again. A module fits **one way round**: if it will not seat, turn it, never push.
3. Close the module's cluster clamp. A module counts as seated only when its cluster's clamp is closed.
4. Wait for the app to report the module **identified**. If it is, go to step 7.
5. **Swap in a module of the same type** (the raised type mark on the outward face is designed and **not yet in tooling**: until it exists, take the type from the module you are replacing as NeurOne names it, and if you cannot establish the type, stop and send the helmet to the Depot). Seat it as above.
6. If the replacement is identified and the original is not, the original is faulty: tag it and keep it for NeurOne's findings report. If neither is identified in this socket, **stop: the fault is in the helmet, not the module.** Send it to the Depot.
7. **Check:** the app lists the module as identified, the sockets-filled count is right, and the placement check passes for a protocol the person owns (a blocked start that names a module you did not touch is not your fault; a blocked start that names this module is).
8. Do not run a session to prove it. Report the result.

**Stop and send to the Depot:** contact pads or a gasket that are damaged, a gasket that is torn, cut, flattened or lifting, a socket that does not accept any module, a module that is cracked or whose lens is damaged, or any unit that is Pro (T2) and not a plain re-seat.

**Not defined yet.** Each is undecided, and this procedure supplies none:
- **A release or extraction force.** The earlier per-module lever and its force limit were retired with that design, and the clamp that replaced it has no stated one-handed effort. Until NeurOne states one, the only rule is *stop, do not pry*.
- **How a worn gasket is judged.** The gasket is moulded onto the module and is not a separate part. You look; you do not measure; you do not clear a gasket as good.
- **Replacement part numbers and where modules come from.** No module part number exists yet. Ask NeurOne.

The module's connection to the helmet is a set of spring contact pads, not a connector, and its cycle rating has not yet been tested.

## R2. Recovery after a failed firmware update (USB recovery, "DFU")

*Source: `docs/np_fw_hub_001.md` §2.5, `CLAUDE.md` §23.*

**Read this first.** The recovery path accepts **only a signed firmware image from NeurOne**. Before any byte is written to a firmware bank it checks the image's signature and a version floor, and it refuses an older version than the helmet allows. The recovery path is not encrypted by a recorded exception, which is why it carries nothing else. **Today the device build refuses every recovery image** until its authenticated floor store is built, so this procedure cannot succeed on a real helmet yet; follow it as far as step 3 and route the helmet to the Depot.

1. Confirm the failure from what the person saw (the helmet does not start up after an update, or an update will not finish). Do not try it with your own equipment.
2. Get the recovery software and the image **only from NeurOne**. Never use an image from anywhere else, an edited image or an unsigned one.
3. Connect the helmet by USB-C and start the recovery software. If the helmet is refused, or the software reports a signature or version failure, **stop**. Do not try another image and do not try an older one.
4. If it is accepted, leave it undisturbed until the software reports done, then let the helmet start.
5. **Check:** the helmet starts, the app connects, and the firmware version it reports is the one you loaded.
6. If it does not start, or the version is not what you loaded, send it to the Depot.

**Not defined yet:** the name and commands of the recovery software, what the helmet shows during recovery, and how long it takes. Ask NeurOne.

## R3. Storage (eMMC) recovery

*Source: `service-tier-b-electronics-repair.md`, `CLAUDE.md` §5.1.*

**You cannot recover a person's data, and you do not try.** It is encrypted under a key only the person holds, and the system partitions that carry it are separate from those that describe the helmet. A failed storage chip is a hardware swap, and the person then restores from their own backup.

1. Say so to the person first, plainly, and ask whether they have their own backup and recovery code. **Do not ask to see either.** If they have neither, tell them the data cannot be recovered by anyone; the swap can still go ahead if they agree.
2. Confirm the fault from the helmet's own report. Do not read the chip to check it.
3. Replace the storage chip using the eMMC adapter. **Not defined yet:** which unit carries the chip, how to reach it without exposing other parts, and how the new chip receives its firmware and partitions. Until NeurOne issues this, **send the helmet to the Depot.**
4. Never image, copy or keep the old chip's contents. Return the old chip to the person or destroy it as NeurOne directs.
5. After the swap the helmet is an empty install for the person: they restore from their own backup in the app.

## R4. Impact inspection

*Source: `service-tier-b-electronics-repair.md`, `docs/reference/durability-maintenance.md` §7.2.*

An inspection by you **routes the helmet. It does not clear it for use.**

1. Ask what happened and when (equipment only: dropped from where, onto what, whether it was worn at the time need not be said).
2. Look, without opening anything beyond what the issued checklist allows, at: the shell and the lens rims for cracks, the lenses for scratches and chips, every module for seating, the hub and its ports, the cables and their strain relief at both ends, and the cases.
3. Power the helmet on only if nothing is cracked, loose or open. Check the app connects and reports no fault. Do not run a session.
4. Write what you saw in plain words, with the serial number.
5. **Send to the Depot** a cracked shell or lens, a loose or unseatable module, a damaged hub port, or any fault the helmet reports. Otherwise report "no visible damage and no reported fault" and return it with that wording, **not** "safe".

**Not defined yet:** the checklist, any pass or fail limit, and what may be opened.

## Records

Date, serial, task, parts replaced, and any deviation. Nothing about the person's health, sessions or data. Repair findings (failure modes) go to NeurOne on its regular cycle. A safety-relevant finding on a Pro (T2) unit goes to NeurOne within two business days.
