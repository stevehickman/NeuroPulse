date: 2026-12-06
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to}: editing a pulse shape clones it, and a draft whose shape no longer fits is flagged on the protocol menu (`REQ-NPPS-38`, `OI-AUDIOHW-19`).**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-38`: the verification column names the Kotlin edit tests (`NPShapeEditTests`) for (c) and (d).**
## LOG
text: **{date} — `OI-AUDIOHW-19`: editing a pulse shape clones it, and the protocol menu flags a draft whose shape is missing, inactive, not offered or edited (`REQ-NPPS-38`).** Built: an Edit button and dialog on the shape list that clone through the core's `shapeEditClone` (the clone has a fresh name, no creator key and no signature, and the original is untouched; an edit that changes no figure clones nothing); `NPProtocolLibrary.editPulseShape` and `ProtocolStatus.shapeError`; the shape-error reasons on the protocol menu, red with the reason, for a draft only. Eight locale keys in all eleven locales. The Kotlin changes were not compiled locally; CI is the check.
