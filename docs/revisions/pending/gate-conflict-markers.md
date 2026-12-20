date: 2026-12-20
## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: a new gate, `scripts/check-conflict-markers.ts`, fails any tracked file holding a merge-conflict marker; it runs in `tooling-ci.yml` `section-refs` after its self-test. Raised by #1482, which merged an unresolved conflict block that no other gate saw.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **The gate table adds `scripts/check-conflict-markers.ts` (`tooling-ci.yml` `section-refs`, population `<tree>`): no tracked file holds a merge-conflict marker. A line starting with exactly seven of the same marker character (`<`, `>`, or the diff3 vertical bar) and then a space or the line's end fails, except inside a Markdown code fence or a binary file. Raised by #1482, whose unresolved conflict block in `NP-ACC-PRIORITY-001` §8 passed every other gate (#1490 removed it).**
