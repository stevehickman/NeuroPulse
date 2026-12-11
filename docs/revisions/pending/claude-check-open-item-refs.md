## DHF
author: NeurOne Systems Engineering
text: **{NP-CONV-001 from → to}: a cited open-item ID must be defined somewhere, and `scripts/check-open-item-refs.ts` now holds it (§6); `OI-CONV-11` raised for the twenty-six IDs cited and defined nowhere when the gate was added, listed in `ci/open-item-refs-baseline.txt` (§9).**
## NP-CONV-001
author: NeurOne Systems Engineering
text: **§6: a cited open item is defined somewhere, held by `scripts/check-open-item-refs.ts` in the `section-refs` job; §9: `OI-CONV-11` raised for the twenty-six IDs cited and defined nowhere, listed in `ci/open-item-refs-baseline.txt`, which only shrinks (the principal accepted the recommendation, 2026-12-11).** The case that made it a gate: Rev 6 of `NP-HW-HEXTILE-001` dropped the rows of `OI-HEXTILE-18` and `OI-HEXTILE-19`, both stayed cited for four months, and #1373 restored them.
## LOG
text: **{date} — A cited open-item ID must be defined: `scripts/check-open-item-refs.ts` added (the principal accepted the recommendation, 2026-12-11; `NP-CONV-001` Rev {NP-CONV-001 to} §6, `OI-CONV-11` raised).** It runs in `tooling-ci.yml`'s `section-refs` job on every change, reads the whole tree, and counts as a definition a row, checklist item or heading in Markdown (superseded documents and pending fragments included), a paragraph in a `.docx` or `.xlsx` under `docs/`, and a firmware comment label. The twenty-six IDs undefined when it was added are listed in `ci/open-item-refs-baseline.txt`; the list only shrinks, so a lost row is restored, never listed.
