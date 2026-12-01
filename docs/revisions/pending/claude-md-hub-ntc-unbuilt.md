## DHF
author: NeurOne Quality
text: **CLAUDE.md Rev {CLAUDE.md from → to}: §4.5 says the hub NTC ageing estimate logged in SHDR is specified, not built (`OI-HUB-C24`).**
## CLAUDE.md
text: **Rev {CLAUDE.md to} ({date}) — §4.5: the hub NTC ageing estimate logged in SHDR is marked specified, not built (`OI-HUB-C24`). No other locked decision changed.**
text: **What changed.** §4.5 said "NTC aging estimate logged in SHDR" as if built. It now says a hub NTC ageing estimate logged in SHDR is specified, not built, and names the open item that tracks building it.
text: **Why.** PR #1138 (`OI-SIMFW-24`) verified that the main processor has no reading of the hub NTC: only the safety MCU reads it (`np_thermal_interlock.c`, the hub cutoff), no SPI frame carries a temperature, and no supercapacitor ageing model or SHDR record exists. It raised `OI-HUB-C24` (`NP-HW-HUB-001` §11) and corrected `docs/reference/hardware-detail.md` §4.5 to "specified, not built"; CLAUDE.md is changed only through this section, so the core file is brought into line here, on the principal's instruction (2026-12-01).
