# Procedures: repair (tier B)

**Status:** DRAFT, written on 2026-12-09 from the service network design and the documents named below, and **not yet reviewed by the service owner** ([the principal](../GLOSSARY.md#the-principal), CEO). No partner has run it and no helmet hardware is committed, so every step describes the design, not a tested procedure. Where a figure, a tool or an acceptance limit is not defined anywhere, this document says so and sends the helmet on; it never supplies one. Until the service owner issues it, the *interim* routing in the tier document still applies.

**For:** electronics repair technicians after tier B training (6 hours, then a 2-hour practical each year). Read `service-tier-b-electronics-repair.md` and `service-network-overview.md` first.

**Rules that hold for every procedure here.** Work on an ESD-safe surface. Never read, copy, decrypt or ask for a person's data, backup, recovery code or passphrase. Never bypass a safety check, a placement check or a signature check. Never change or write the helmet's [tier identity](../GLOSSARY.md#tier-identity). Never force a part. **Use the person's own app only on their say-so and in their hands:** they open and unlock it, you look at the module and connection screens and nothing else, and you never ask for their passcode, recovery code or backup. **Technicians use the owner's app for now** (ruled 2026-12-24); a technician's own app is under consideration, and which diagnostics it would offer, and whether some are withheld from owners, is not decided (`OI-SVC-16`). **A person who tells you someone was hurt or felt unwell:** write nothing about it beyond the serial number, send the helmet to the Depot and report it to [NeurOne](../GLOSSARY.md#neurone) on the same business day, for a Home ([T1](../GLOSSARY.md#t1)) or a Pro ([T2](../GLOSSARY.md#t2)) unit alike, and do not give the helmet back to the person (`service-network-overview.md` rule 5). **You do not tell a person a helmet is safe to use:** you report what you did and what you saw, and a helmet you cannot bring to a clean result goes to the Depot.

## R1. Zone module replacement

*Source: `zone-module-placement-guide.md`, `NP-HEX-ZM-001` §5.4a and §5.5 (the cluster clamp and the open-bowl swap). `docs/reference/durability-maintenance.md` §7.1 describes a per-module eject lever and a plug-in connector that the current design no longer has, so it is not used here.*

**Changed 2026-12-30: steps 2 and 3 describe the earlier helmet.** The current design has one shell, so there are no bowls to open, and no cluster clamps: a tool releases each module's own catch, and a module is pressed in by hand until its catch holds. Nothing of it is built, and no helmet has shipped, so the steps are rewritten when the parts exist. What does not change: a module fits one way round, and **a module that does not come free once released stops here: do not pry, and send it to the Depot.**

1. Ask for the module's position and type, in the person's words, and what the app says (Setup, Zone Modules: sockets filled, and whether a seated module could not be identified).
2. **Re-seat first.** Open the helmet's bowls (the four corner latches): the cluster clamps are reached only that way, and no session can run while they are open. Release the module's cluster clamp. This loosens the whole cluster (three to seven modules), and each module lifts on its own spring; lift out the one you want. **A module that does not come free once the clamp is released stops here: do not pry, and send it to the Depot.** Look at the module's contact pads and its gasket for dirt or damage, and seat it again. A module fits **one way round**: if it will not seat, turn it, never push.
3. Close the module's cluster clamp. A module counts as seated only when its cluster's clamp is closed.
4. Wait for the app to report the module **identified**. If it is, go to step 7.
5. **Swap in a module of the same type**, as the person's protocol or the app names it. (The raised type marks, one bar base, two bars electrode, open U 1064 nm, closed square 1170 nm Pro only, are **designed and not built or in tooling** (`zone-module-placement-guide.md`), so do not rely on them; **since 2026-12-30** no module carries the closed square, because a separate applicator delivers 1170 nm, and the 1064 nm module is on hold and not offered for now; if you cannot tell the type, stop and send the helmet to the Depot.) Seat it as above. A replacement module comes **from NeurOne**, in the same type as the one removed (the service owner, 2026-12-10): **through the Depot, or from your own stock if you choose to hold spare modules for faster turnaround** (ruled 2026-12-24). The warranty service is to send you a replacement for any spare you use on a warranty repair; the terms are not defined yet (`OI-SVC-01`). Whether the helmet accepts a module it has not met is not defined.
6. If the replacement is identified and the original is not, the original is faulty: tag it with the helmet's serial number and **send it to NeurOne, unless NeurOne instructs otherwise** (a replaced field-replaceable part always goes to NeurOne, ruled 2026-12-22, `OI-SVC-04`). If neither is identified in this socket, **stop: the fault is not shown to be in the module.** Send it to the Depot.
7. **Check:** the app lists the module as identified and the sockets-filled count is right, **and the person's protocol can be selected.** The helmet offers a protocol for selection only when its modules are properly placed (ruled 2026-12-24), so a protocol that can be selected shows the placement check has run. **Select it; never start it:** a start delivers stimulation. A protocol that cannot be selected, naming this module, means the module is not properly placed: go back to step 2. (Whether the present app gates selection this way, or only the start, is not confirmed: `OI-SVC-17`.)
8. Report what you did and saw. Do not say the helmet is safe to use.

**Stop and send to the Depot:** contact pads or a gasket that are damaged, a gasket that is torn, cut, flattened or lifting, a socket that does not accept any module, a module that is cracked or whose lens is damaged, a module that does not come free once its clamp is released, or **any Pro (T2) unit** (`service-tier-b-electronics-repair.md` and the intake procedure route every Pro unit to the Depot, so a Pro unit should not reach you).

**Decided by the service owner (2026-12-10):**
- **No release or extraction force is stated.** The earlier per-module lever and its force limit were retired with that design. The rule is *release the clamp, lift the module, and stop without prying if it does not come free*.
- **A gasket is judged by looking only.** The gasket is moulded onto the module and is not a separate part, so a worn gasket means a new module. You do not measure it and you never clear a gasket as good: any tear, cut, embedded debris, flattening or lifted edge sends the helmet to the Depot.
- **Replacement modules come from NeurOne**, in the same type as the one removed: through the Depot, or from a partner's own stock of spares if the partner chooses to hold one (amended 2026-12-24).

**Not defined yet:** the replacement part numbers. None exists until the module tooling is committed. Ask NeurOne.

The module's connection to the helmet is a set of spring contact pads, not a connector, and its cycle rating has not yet been tested.

## R2. Recovery after a failed firmware update (USB recovery, "DFU")

*Source: `docs/np_fw_hub_001.md` §2.5, `CLAUDE.md` §23.*

**Read this first.** The recovery path accepts **only a signed firmware image from NeurOne**. Before any byte is written to a firmware bank it checks the image's signature and a version floor, and it refuses an older version than the helmet allows. The recovery path is the one recorded exception to encrypted transfer (`CLAUDE.md` §23), granted on condition that it carries nothing but a signed firmware image. **This procedure cannot be run on a real helmet today, and you do not run it.** The device build refuses every recovery image until its authenticated floor store has its key (the [RPMB](../GLOSSARY.md#rpmb) key source, `OI-PRIV-32`), and **no recovery tool, no way to put a helmet that still starts into recovery, and no indication of recovery exist yet** (`OI-SVC-02`, ruled 2026-12-22). Recovery is reachable only when no firmware bank verifies. **Send the helmet to the Depot.**

When NeurOne issues the recovery tool ([USB DFU](../GLOSSARY.md#dfu) 1.1, download only, signed image only), the steps will be:

1. Confirm the failure from what the person saw: the helmet does not start up after an update. Do not try it with your own equipment.
2. Get the recovery tool and the image **only from NeurOne**. Never use an image from anywhere else, an edited image or an unsigned one.
3. Connect the helmet by [USB-C](../GLOSSARY.md#usb-c) and start the tool. If the helmet is refused, or the tool reports a signature or version failure, **stop**. Do not try another image and do not try an older one.
4. If it is accepted, leave it undisturbed until the tool reports done, then let the helmet start.
5. **Check:** the helmet starts, the app connects, and the firmware version it reports is the one you loaded.
6. If it does not start, or the version is not what you loaded, send it to the Depot.

**Not defined yet:** the tool's name, its commands and its distribution, what the helmet shows during recovery, and how long recovery takes. NeurOne states none of these until they are built and measured. Ask NeurOne.

## R3. Storage (eMMC) recovery

*Source: `service-tier-b-electronics-repair.md`, `CLAUDE.md` §5.1.*

**You cannot recover a person's data, and you do not try.** It is encrypted under a key only the person holds, and the system partitions that carry it are separate from those that describe the helmet. A failed storage chip is a hardware swap, and the person then restores from their own backup.

1. Say so to the person first, plainly, and ask whether they have their own backup and recovery code. **Do not ask to see either.** If they have neither, tell them the data cannot be recovered by anyone; the swap can still go ahead if they agree.
2. Confirm the fault from the helmet's own report. Do not read the chip to check it.
3. **Do not replace the storage chip. Send the helmet to the Depot.** A replacement chip has to be provisioned at a NeurOne fixture, and only the Depot has one, so a chip swapped in a shop would leave a helmet that refuses every firmware image. (NeurOne ruled this on 2026-12-20, `OI-SVC-03`.) How the Depot reaches the chip and what it provisions are not yet defined; they are not yours to do. The helmet's rollback floor is kept in the chip's protected area (`np_fw_hub_001.md` §2.5), and no one may reset it (`OI-SVC-09` review).
4. Never image, copy or keep the old chip's contents, and do not remove the chip: the Depot takes it, and it is never returned to the person or kept.
5. After the Depot's swap the helmet is an empty install for the person: they restore from their own backup in the app. The helmet's [warranty registration](../GLOSSARY.md#warranty-registration) is intended to continue across the swap; this is ruled but not built, so tell the person the Depot will confirm it.

## R4. Impact: record and route

*Source: `service-tier-b-electronics-repair.md`, `docs/reference/durability-maintenance.md` §7.2.*

**You do not inspect a knocked helmet for clearance, and you never clear it for use.** Some impact damage cannot be seen from outside (the shielding, the goggle interlock, the sensors), and no test for it exists yet, so a look cannot support a return. You record and route (ruled 2026-12-22, `OI-SVC-04`).

1. Ask what happened and when, about the equipment only: dropped from where, onto what. **Do not ask whether it was being worn or whether anyone was hurt**; if the person says someone was hurt or felt unwell, follow the rule at the top of this document.
2. Look at the outside only, and open nothing that is not tool-free by design (a module, by opening the helmet's bowls at their four corner latches and releasing its cluster clamp, as in R1 and its 2026-12-30 note; an [accessory port](../GLOSSARY.md#accessory-port) cover, the [snap-on shade](../GLOSSARY.md#shade-system), the hub fan's quarter-turn fastener). Note every crack, chip, tear, gap, loose part or exposed part, in plain words. There is no cosmetic class: any such mark is recorded. **Do not power the helmet on to test it, and take no measurement.**
3. Write what you saw, with the serial number.
4. **Send to NeurOne only what is actually broken.** A damaged module, lens, cable or other detachable part is sent **alone**, not the helmet. A cracked shell, a damaged hub port or any broken part that does not detach sends the helmet. **A field-replaceable part you replace is sent to NeurOne too, unless NeurOne instructs otherwise.** **A consumable is a detachable part, but a replaced consumable is not returned to NeurOne unless a manufacturing defect is suspected** (ruled 2026-12-22; how a suspected defect is reported and shipped is not defined yet). **A Pro (T2) unit with any reported impact goes to the Depot, unseen.** (How this meets the rule to send only the broken part is not decided yet, `OI-SVC-04`.)
5. If nothing is visibly broken, **the rest of the inspection, including power-up and diagnostics, still has to be run** (ruled 2026-12-22, `OI-SVC-04`). **Who runs it, what the diagnostics are and what passes are not defined yet, so do not power the helmet on yourself.** Say "no visible damage" with **not** "safe". Tell the person you cannot see inside the helmet and that this is not a clearance to use it. Ask NeurOne what to do with the helmet.

**A detachable part is one that is user-swappable (a module, for example), optional, or connected through an interface such as [USB](../GLOSSARY.md#usb)** (ruled 2026-12-22, `OI-SVC-04`).

**Not defined yet:** who runs the rest of the inspection on a knocked helmet with nothing visibly broken, its diagnostics and what passes; how a suspected manufacturing defect is reported; and how a Pro unit is handled.

## Records

Date, serial, task, parts replaced, and any deviation. Nothing about the person's health, sessions or data. Repair findings (failure modes) go to NeurOne on its regular cycle. A safety-relevant finding on a Home (T1) or a Pro (T2) unit, or a report that someone was hurt, goes to NeurOne support on the same business day, separately from the helmet, and the helmet is not given back to the person.
