## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: check-id-collisions compares an HFE requirement (`HFE-R-<NN>`) across documents, so two open pull requests that each add the next one in different documents fail.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: the `check-id-collisions.ts` row reads "a requirement, risk, FAI item or HFE-R ID across documents". NP-HFE-002 §8 defines `HFE-R-01` to `HFE-R-17`, and other documents cite them bare (NP-HFE-001 names "HFE-R-01..15", NP-HW-EEGNET-001 `HFE-R-05`), so an `HFE-R` number is one ID wherever it is written. The gate compared it within its document only: `HFE-R-18` added to NP-HFE-001 by one pull request and to NP-HFE-002 by another passed. It now keys it by the ID, as it does a requirement, risk or FAI item.**
