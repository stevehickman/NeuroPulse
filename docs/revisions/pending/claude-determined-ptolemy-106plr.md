## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: check-id-collisions compares a risk ID across documents, as it does a requirement ID, so two open pull requests that each add the next `RISK-NN` to different documents fail.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: the `check-id-collisions.ts` row reads "a requirement or risk ID across documents". `RISK-NN` and `RISK-<AREA>-NN` are one register: NP-RISK-002 carried NP-RISK-001's `RISK-01` to `RISK-26` into NP-RISK-003 and NP-RISK-004 under the same IDs, and `RISK-25`'s register entry is in NP-FW-CVNS-001. The gate keyed a risk ID by its document, so `RISK-27` added to NP-RISK-003 by one pull request and to NP-RISK-004 by another passed; it now keys it by the ID, and also reads a risk defined by a heading that opens with the ID and a dash, or ends with a dash and the ID (`## 13. Risk Register Entry — RISK-25`).**
