date: 2026-12-31
## DHF
author: NeurOne Systems Engineering
text: **{NP-SW-001 from → to}, {NP-ENV-OPRANGE-001 from → to}, {NP-FW-POE-001 from → to}, {NP-HW-NASAL-001 from → to}: the app asks for the room temperature and the warmer of the sensor and the entry is used; no module or nasal-probe light runs above +30 °C, which ends the +30 to +35 °C derate band. Specified, not built. Safety has not reviewed it, and the Class C gate follows under `OI-POE-10`. No other limit changed.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.12: new section on room temperature, `SWR-RT-01` to `SWR-RT-04`. Specified, not built; not a safety control.**
## NP-ENV-OPRANGE-001
author: NeurOne Systems Engineering
text: **§2, with §4 and §5: every PBM row is full dose to +30 °C and blocked above it (the principal, 2026-12-31). The +30 to +35 °C derate band ends; its text is kept as the record. The low bounds and the other rows are unchanged.**
## NP-FW-POE-001
author: NeurOne Firmware Engineering
text: **§3 and §11: a note that the derate band has ended, and `OI-POE-10` raised to encode the +30 °C block with Safety and to set each protocol's room limit. No field or enforcement step changed.**
## NP-HW-NASAL-001
author: NeurOne Hardware Engineering
text: **`REQ-NASAL-12`: the probe is blocked above +30 °C, with no derate band (the principal, 2026-12-31).**
## LOG
text: **{date} — ROOM TEMPERATURE: SENSOR PLUS ENTRY, AND NO LIGHT ABOVE 30 °C (the principal, in chat, 2026-12-31; `NP-SW-001` §6.3.12, `NP-ENV-OPRANGE-001` §2, `OI-POE-10`).** (1) The app asks for the room temperature when it starts and remembers it, and the helmet reads it with the sensor approved under `OI-NVRAM-24`; the warmer of the two is used, and with no reading the room is taken as 30 °C or warmer. (2) A light protocol that does not fit the room is refused before it starts and never dimmed. (3) No protocol that lights a PBM module or the intranasal probe runs above +30 °C, which ends the +30 to +35 °C derate band. The usual room is taken as 72 to 76 °F, and 30 °C is the hottest room designed for. This is not the safety gate: `OI-ENV-05` stays open, and Safety has not reviewed the new block. Nothing is built.
## OPEN OI-POE-10
after: 459573c38d34ddf0 1
before: 9b790a2f2ec09b49 1
text: - [ ] **`OI-POE-10` (raised 2026-12-31, by the principal's rulings "no light above 30 deg C" and "Use sensor plus entry"; owning entry `NP-FW-POE-001` §11; `NP-ENV-OPRANGE-001` §2; `NP-SW-001` §6.3.12; owners: Safety, Firmware and Thermal) — encode the +30 °C block that replaces the +30 to +35 °C derate band, and set the warmest room for each protocol.** Safety has not reviewed the block. The encoding still describes a ramp, no protocol has a room limit yet, and the thermal studies and their scripts still state the old band. **Closes when** Safety has reviewed it, the encoding holds a step, each light protocol has its room limit, and those documents agree.
