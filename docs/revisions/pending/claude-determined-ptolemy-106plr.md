## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: a new gate, check-id-collisions, fails a pull request that defines anew a requirement or register ID another open pull request defines anew.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: the gate table adds `scripts/check-id-collisions.ts` (`tooling-ci.yml` `doc-naming`, `--open-prs` on a pull request, population `docs/**`). req-trace files a second definition of a requirement ID as a verification note of the first, so two pull requests that each took the next `REQ-X-NN` both merged green; the gate compares the IDs this pull request defines anew with those every other open pull request's diff defines anew (a requirement ID across documents, a `RISK-NN` or other ID within its document), and fails rather than passes when GitHub cannot be read.**
