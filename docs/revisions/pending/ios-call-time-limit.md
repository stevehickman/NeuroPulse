## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}, {NP-SW-CLOUDSTORE-001 from → to}: a network call's time limit covers the whole call on iOS too (`SWR-MG-21` (f)). A server that kept sending a little could hold a call open there for as long as it liked, and with it an erase or a clear.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.7: `SWR-MG-21` (f) names the answer that is still coming when the limit has passed, and holds on iOS since 2026-12-31 (`IosHttpTransportTest`; the same check added for Android and the computer, which already held it). `SWR-MG-30`: `IosHttpTransportTest` also covers (f), for the tests' variant iOS now has. `SWR-MG-06` and `SWR-MG-17` no longer say that an answer that trickles in can hold an iPhone's screen on past the call's limit.**
## NP-SW-CLOUDSTORE-001
author: NeurOne Software Engineering
text: **§4c.9: what was wrong with the call's time limit on iOS, as measured, and what the limit costs there now: a call that takes longer than 120 s ends, a slow download included. §4c.20: iOS's transport has a tests' variant.**
