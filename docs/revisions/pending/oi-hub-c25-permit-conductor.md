date: 2026-12-26
## DHF
author: NeurOne Quality
text: **{NP-DRV-SHELL-002 from → to}, {NP-HW-HUB-001 from → to}, {NP-HW-HEXTILE-001 from → to}, {NP-EMC-CAV-001 from → to}, {NP-FW-NVRAM-001 from → to}, {NP-THERM-COOL-001 from → to}: OI-HUB-C25 decided (the principal). A 13th cluster-tail conductor carries PBM_CRANIAL_PERMIT to every cluster; the hub interface is 234 pins, 260 at 20 positions. The 12 to 11 conductor reduction is closed, not taken.**
## NP-DRV-SHELL-002
author: NeurOne Systems Engineering + principal
text: **OI-HUB-C25 decided (the principal): §5.2 gains conductor 13, PBM_CRANIAL_PERMIT; §3, §4.3, §5.3, §7.1, §7.3 and SH2-DRC-13 follow (13 pins per tail, 234 populated, 260 at 20 positions). SAFE_EN[n]'s source is corrected to the hub (HUB-REQ-C05). §7.1a: the 12 to 11 reduction is closed, not taken. Not re-costed.**
## NP-HW-HUB-001
author: NeurOne Systems Engineering + principal
text: **§11: OI-HUB-C25 closed (the principal): a 13th tail conductor carries PBM_CRANIAL_PERMIT. §7.2.4, §7.2.5 (a), §7.4, §7.5.7, §8.5 and OI-HUB-C22 follow (13 pins per connector, 234 populated, 260 at 20 positions). HUB-REQ-C05 unchanged; HUB-REQ-C06 (a) names the conductor.**
## NP-HW-HEXTILE-001
author: NeurOne Systems Engineering + principal
text: **§8.2.2: option 4's conductor reduction is closed, not taken (the principal, OI-HUB-C25); the cluster tail is 13 conductors. No tile or socket change.**
## NP-EMC-CAV-001
author: NeurOne Systems Engineering + principal
text: **§8.6.2, §8.6.3: the blind-mate boss carries 234 interface pins, 260 at 20 positions, not 216 (OI-HUB-C25). No finding changed.**
## NP-FW-NVRAM-001
author: NeurOne Systems Engineering + principal
text: **The hub interface contract is cited at 234/260 pins, not 216/240 (NP-HW-HUB-001 §7.4, OI-HUB-C25). No decision changed.**
## NP-THERM-COOL-001
author: NeurOne Systems Engineering + principal
text: **OI-THCOOL-06: the boss carries 234 interconnect pins, 260 at 20 positions, not 216 (OI-HUB-C25). The item is otherwise unchanged.**
## LOG
text: **{date} — `OI-HUB-C25` CLOSED: `PBM_CRANIAL_PERMIT` reaches every cluster on a 13th tail conductor (the principal; recorded in `NP-DRV-SHELL-002` Rev {NP-DRV-SHELL-002 to} §5.2 and `NP-HW-HUB-001` Rev {NP-HW-HUB-001 to} §7.4, §11).** HUB-REQ-C06 needs the safety MCU's permit at each cluster's 24 V load switch beside the hub's `SAFE_EN[n]`, and the 12-conductor tail carried only the second. The hub interface goes from 216 to 234 pins (240 to 260 at 20 positions). No requirement changes. Not taken: a broadcast permit trunk outside the tails, the permit on conductor 11 with `SAFE_EN[n]` sent another way, and the AND formed on the hub PCB. The 12 → 11 conductor reduction left over from `OI-HEXTILE-14` is closed with it, not taken: it assumed one enable net where two are needed. Open in their own items: the schematics (`OI-HUB-C22`), the boss contact layout before MECH-1 (`OI-SHELL2-02`) and the cost (`OI-SHELL2-05`).
## OPEN OI-SHELL2-02
was: 5fe53c397d26c1df 1
text: - [x] **`OI-HUB-C25` — ✅ CLOSED 2026-12-26, DECIDED (the principal): a 13th tail conductor carries `PBM_CRANIAL_PERMIT` to every cluster (option A).** 13 pins per tail, 234 populated, 260 at 20 positions; `SAFE_EN[n]` stays on conductor 11, commanded by the hub; no requirement changes; the 12 → 11 reduction is closed, not taken. Recorded in `NP-HW-HUB-001` §7.2.5, §7.4, §8.5, §11 and `NP-DRV-SHELL-002` §3, §5.2, §7.1. Left to their own items: schematics (`OI-HUB-C22`), boss contact layout (`OI-SHELL2-02`), cost (`OI-SHELL2-05`). *Was:* **(raised 2026-12-25, from the hardware program's document review; owning entry `NP-HW-HUB-001` §11; HUB-REQ-C05 and HUB-REQ-C06, `NP-HW-HUB-001` §7.2; `NP-DRV-SHELL-002` §3.2, §5.2, §6, §7.1a, SH2-DRC-13 — decision owner: EE Lead + Safety; the principal for any change to either requirement) — `PBM_CRANIAL_PERMIT` has no conductor to the clusters.** Each cluster's 24 V load switch must conduct only on the safety MCU's `PBM_CRANIAL_PERMIT` AND the hub's `SAFE_EN[n]`, but the 12-conductor cluster tail carries only `SAFE_EN[n]` (conductor 11), and no other route exists: not the N4 bundle, not N5, not the boss contact groups, not the hub's 216-pin count. **Built as drawn, no cluster ever powers (fail-safe). The hazard is a workaround** that ties the permit HIGH or drops it from the gate: the Class C cut then no longer reaches the lattice, and the `VAULT_FEED_EN` read-back, which senses the hub's buffer, would not see it. **The 12 → 11 conductor reduction depends on this:** `OI-HEXTILE-14` closed without taking it and left it with no numbered item; it assumes one enable net where HUB-REQ-C06 needs two. Options recorded, none chosen: a 13th conductor (234 pins, not 216); a broadcast permit trunk; the permit on conductor 11 with `SAFE_EN[n]` sent from the hub another way; the AND formed on the hub PCB. **Blocks:** Hub PCB Rev C and cluster controller schematics, and the boss contact layout (`OI-SHELL2-02`) before MECH-1. **Closes when:** the route is decided, both documents' pinouts and counts show it, the 12 → 11 question is answered with it, and SH2-DRC-13 can name the conductor.
