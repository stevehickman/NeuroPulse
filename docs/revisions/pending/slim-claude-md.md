## DHF
author: NeurOne Quality
text: **CLAUDE.md Rev {CLAUDE.md from → to}, {NP-CONV-001 from → to}, {NP-FW-HUB-001 from → to}: the always-loaded core is shortened from about 42 KB to about 34 KB. Detail and rationale that an owning file holds are removed from the core; three passages the owning files did not yet hold are moved into them first. No rule, limit or section number changes.**

## NP-CONV-001
author: NeurOne Quality
text: **§7.1: the rule that a derived bound is computed from its foundational value, with the ranking of reasons and the worked cases, is now stated in full here. It was stated in full only in `CLAUDE.md` §18, which keeps the rule in short form. No requirement changes.**

## NP-FW-HUB-001
author: NeurOne Quality
text: **§2.5: "What binds every path" states here that signing and encryption are separate, that transfer protection only goes up, and that the two ends hold the keys. These were stated only in `CLAUDE.md` §23, which keeps them in short form. No requirement changes.**

## CLAUDE.md
text: **Rev {CLAUDE.md to} ({date}) — document map, §1, §3, §4.2, §4.3, §4.6, §5.1, §6.0, §6.2, §6.3, §6.4, §16, §18, §19, §23: the core is shortened by about a fifth; every rule stays, here or in the file that owns it. No locked decision changed.**
text: **What changed.** Detail, rationale and history already held by an owning file are removed from the core, and the document map lists only files that no section names. Three passages had no other home and moved first: the full derived-bound rule to NP-CONV-001 §7.1, the rules that bind every transfer path to NP-FW-HUB-001 §2.5, and how the register is kept to `docs/status/unjustified-choices.md`. Section and subsection numbers are unchanged.
text: **Why.** This file is loaded into every session, so each line in it costs context whether or not the task needs it. The test applied is the one Rev 43 set: what cannot be used from the core without first opening another file belongs in that file.
