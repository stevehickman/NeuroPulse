## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: check-wavelength-register gains rule C, run on every pull request: no other open pull request releases one of its new wavelength-rules versions with a different set, or its new set under another version.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: the `check-wavelength-register.ts` row adds its `--open-prs` run on a pull request. Rules A and B see one tree, so two pull requests in flight that each appended `1.1` to `common/npps/wavelength-rules-register.json` both passed, and the second met the first's row only after it merged; renumbering a release changes the shipped set's stated version and its test as well as the row. Rule C reads every other open pull request's register at its head and compares the releases neither base has: one version with two sets, or one set under two versions, fails; one row in both (a stacked pull request) and two different new releases are noted. It fails rather than passes when GitHub cannot be read.**
