## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: check-id-collisions reads every FAI item, hyphenated or not, and compares it across documents, so two open pull requests that each add the next `FAI-<GROUP><NN>` fail.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: the `check-id-collisions.ts` row reads "a requirement, risk or FAI item ID across documents". FAI items are numbered `FAI-<GROUP><NN>` (NP-FAI-001 §3), often with no hyphen before the number (`FAI-M01`, `FAI-TC04a`, `FAI-HD01`, `FAI-CV01`), and the gate's ID pattern needed one, so it saw none of the `FAI-M`, `FAI-TC`, `FAI-HD` or `FAI-CV` items: two pull requests that each added `FAI-HD05` passed. It now reads an FAI item in either form, from a table row or from a heading that opens with it and a dash (`### 12.1 FAI-HD01 — …`), and keys it by the ID: a group lives in its owning document and an item restated elsewhere keeps its ID (`FAI-IPX-02` in NP-FAI-001 and NP-QMS-DC-001).**
