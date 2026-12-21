## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: check-unjustified-register also reads the open pull requests on a pull request (--open-prs).**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: `scripts/check-unjustified-register.ts` runs with `--open-prs` on a pull request in `tooling-ci.yml` `unjustified-register`, which now has `pull-requests: read`: it also fails when another open pull request adds a `UC-nnn` row ID to `docs/status/unjustified-choices.md` that this one adds (#1495 and #1499 each added `UC-418`, 2026-12-20), and fails rather than passes when GitHub cannot be read.**
