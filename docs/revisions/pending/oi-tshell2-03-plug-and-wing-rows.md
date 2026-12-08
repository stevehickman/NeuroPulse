date: 2026-12-08
## DHF
author: NeurOne Systems Engineering
text: **{NP-ART-001 from → to}, {NP-TOOL-SHELL-002 from → to}: OI-TSHELL2-03 closed (the principal). The blanking plug and the temporal stability wing get artifact rows of their own (A26, A27), with what exists and every absence named; no specification is written for either. A removed plug is stowed in the hard case (A23). OI-TSHELL2-10 raised: FMEA-G03-02's de-energised socket contacts have no requirement.**
## NP-ART-001
author: NeurOne Systems Engineering
text: **§2.5: A26 blanking plug and A27 temporal stability wing added for NP-TOOL-SHELL-002 OI-TSHELL2-03, each with every absence named (the wing's only tooling content is the S2-F01 boss; it has no dock in NP-TOOL-HUB-001). A23 hard case: stowage for removed blanking plugs recorded as an input for when the case is specified.**
## NP-TOOL-SHELL-002
author: NeurOne Systems Engineering
text: **§1.2: the wing is NP-ART-001 A27. §4.2 (3) and (4): a removed blanking plug is stowed in the hard case, no tether; the plug is A26. §11: OI-TSHELL2-03 closed; OI-TSHELL2-10 raised (FMEA-G03-02's de-energised-contacts mitigation is stated in no requirement).**
## LOG
text: **{date} — `OI-TSHELL2-03` (NP-TOOL-SHELL-002) CLOSED: the blanking plug and the temporal stability wing are `NP-ART-001` A26 and A27, rows of their own, and a removed plug is stowed in the hard case (the principal; recorded in `NP-ART-001` Rev {NP-ART-001 to} §2.5 and `NP-TOOL-SHELL-002` Rev {NP-TOOL-SHELL-002 to} §4.2, §11).** Each row records what exists (the plug's constraints in `NP-HELMET-GEOM-001` §3.1; the wing's S2-F01 anchor boss) and names every absence; no specification is written for either. Folding them into parent rows was rejected: the plug is a PC/LSR overmould, not the A1 tile-shell mould, and the wing has its own mould. For the plug's loss while out of its socket, a stowage place in the hard case (A23) is recorded as an input for when the case is specified; accepting the loss and a tether were rejected, the tether because per-socket anchors on the scalp face would sit on the clamp-boss and seal lands (`NP-TOOL-SHELL-002` §4.2 (2)). Found on the way and raised as `OI-TSHELL2-10`: FMEA-G03-02's residual leans on socket contacts being de-energised until a module authenticates, which no requirement states.
## OPEN OI-TSHELL2-10
after: a8cc5c8ba8745968 1
before: 12945a97b430d20d 1
text: | **OI-TSHELL2-10: FMEA-G03-02's de-energised socket contacts have no requirement** | **OPEN — raised {date} by the closure of `OI-TSHELL2-03` (the principal); owning entry `NP-TOOL-SHELL-002` §11 (decision owner: EE + Firmware + Safety).** FMEA-G03-02 (an empty socket left unplugged) takes its residual from 6 to 2 partly because socket contacts are de-energised until a module authenticates. Only the FMEA and `NP-TOOL-SHELL-002` §4.1 say so: no hub, socket or firmware document requires it and no test verifies it. The inventory poll flags an unplugged socket but does not de-energise it. Needs a requirement in the document that owns socket power, or the residual recomputed without it (an ISO 14971 decision, CLAUDE.md §18) |
