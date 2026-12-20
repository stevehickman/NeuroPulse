## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: check-open-item-ids also reads the open pull requests on a pull request (--open-prs).**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: `scripts/check-open-item-ids.ts` runs with `--open-prs` on a pull request in `tooling-ci.yml` `doc-naming`, which now has `pull-requests: read`: it also fails when another open pull request's fragment raises an open-item ID this one raises (#1477 and #1478 each raised `OI-FWHUB-53`; #1484 and #1481 each took `OI-FWHUB-54`), and fails rather than passes when GitHub cannot be read.**
