date: 2026-12-09
## DHF
author: NeurOne Systems Engineering
text: **{NP-HW-HEXTILE-001 from → to}, {NP-DRV-SHELL-002 from → to}, {NP-ART-001 from → to}, {NP-FW-NVRAM-001 from → to}: OI-HEXTILE-28 narrowed (the principal). The module-to-socket joint is a compression contact, so a pad-length stagger orders nothing in Z: the mating order is now set by the socket spring pins' free heights, which every flat-pad part inherits. Group 2 is retired into group 3, because VLED is unpowered until SEAT# reads seated (NP-DRV-SHELL-002 REQ-SKT-02); numbers kept. The gap is a derived bound (each gap above Δz_max; both gaps plus the contact's compression within the usable deflection), its value waiting on OI-SHELL2-12. NP-HELMET-GEOM-001 §3.1 updated in place.**
## NP-HW-HEXTILE-001
author: NeurOne Systems Engineering
text: **§7.3 corrected (the principal, OI-HEXTILE-28): the mating order is set by three spring-pin free heights on the socket, not by pad length; group 2 retired into group 3 (VLED is unpowered until SEAT# reads seated), numbers kept; the gap stated as a derived bound, g > Δz_max and g₁ + g₃ + c_min ≤ d_usable, value waiting on OI-SHELL2-12. §11: OI-HEXTILE-28 narrowed; it now blocks socket pin selection, not pad artwork.**
## NP-DRV-SHELL-002
author: NeurOne Systems Engineering
text: **§3.2: socket contacts in three free heights. §5.1.6a: NP-HW-HEXTILE-001 §7.3 orders mating by pin height, not pad length. §6.2: the blanking plug inherits the last-to-mate order from the socket's pin heights. §11: SH2-DRC-05a also checks each pin's free height against §7.3's bound (NP-HW-HEXTILE-001 OI-HEXTILE-28).**
## NP-ART-001
author: NeurOne Systems Engineering
text: **§2.5 A26: the blanking plug inherits the last-to-mate order from the socket's spring-pin heights (NP-HW-HEXTILE-001 §7.3, corrected), not from a pad stagger of its own.**
## NP-FW-NVRAM-001
author: NeurOne Systems Engineering
text: **§4.3.1: "pad-length stagger" corrected to "stagger"; NP-HW-HEXTILE-001 §7.3 now sets the order by spring-pin height (OI-HEXTILE-28). Group 3 keeps its meaning; nothing in this document changes.**
## LOG
text: **{date} — `OI-HEXTILE-28` (NP-HW-HEXTILE-001) NARROWED: the socket's spring-pin heights set the mating order, in three groups, and the gap is a derived bound (the principal; recorded in `NP-HW-HEXTILE-001` Rev {NP-HW-HEXTILE-001 to} §7.3, §11 and `NP-DRV-SHELL-002` Rev {NP-DRV-SHELL-002 to} §3.2, §5.1.6a, §6.2, §11).** §7.3 said mating order came from staggered pad lengths, but the module-to-socket joint is a compression contact (spring pins pressing straight onto flat pads), so a pad's length orders nothing in Z. The order is now delivered by the spring pins' free heights on the socket, so tiles, other modules and the blanking plug's insert inherit it with flat pads. Group 2 (`VLED`, `AGND`, `ELEC_SHLD`) is retired into group 3, because since REQ-SKT-02 `VLED` is unpowered until `SEAT#` reads seated and is cut at once when it does not; the numbers are kept so every "group 3" elsewhere still holds. Each gap must exceed `Δz_max` (tilt, residual curvature after `CURV-1`, pin height tolerance) and the two gaps plus the contact's compression must fit the usable deflection, so three groups need `d_usable ≥ 2·Δz_max + c_min`; each group dropped frees one `Δz_max`. No value is set: it waits on `OI-SHELL2-12`'s bench measurement and on the array topology and pin part. The item now blocks socket pin selection, not pad artwork.
