## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to}: `intensity` is refused on a tms block, where it was dropped and the block run at the default 110 % MT; §4.10 states the field the compiler reads and the descriptor carries (intensity_percent_mt, one byte).**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§4, §4.10, §12: `intensity` is refused on a tms block, at the line written and with the block's fields (REQ-NPPS-24), where it was mapped to intensity_milliamps, a field tms does not have, so the value was dropped and the block ran at the default 110 % MT. §4.10 gives intensity_percent_mt as the compiler reads it and the descriptor carries it, and its pulse_count row no longer says the frequency travels in 16 bits (it travels in 32, OI-UINT16-01).**
