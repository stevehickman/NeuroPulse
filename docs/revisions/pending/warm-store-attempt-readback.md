## DHF
author: NeurOne Firmware Engineering
text: **{NP-SW-001 from → to}: REQ-SW02-28 (e): an OTA attempt counts only when the warm-reset store reads it back, and one it does not keep ends the trial; (d) covers R-3.**
## NP-SW-001
author: NeurOne Firmware Engineering
text: **§5.2.2: REQ-SW02-28 (e) added: each boot of the OTA candidate is counted only when the store reads back the new count with the trial pending; otherwise the trial ends, nothing is recorded against the candidate, and the normal boot's bank boots: not the candidate while the other bank holds a signed image, and the candidate only as the normal boot's last resort when it holds none. (d) states the R-3 case: before the durable marker, nothing was erased and nothing is resumed.**
