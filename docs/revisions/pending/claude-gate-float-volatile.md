## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: a gate keeps the `volatile` read in `np_float_is_finite` (`scripts/check-finite-volatile.ts`, run by `tooling-ci.yml` `finite-volatile`; `OI-SIMFW-31`). It checks the source text, because no compiler on the CI runner folds the plain bit test.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§5.0.2: the declaration table gains `scripts/check-finite-volatile.ts`, run by `tooling-ci.yml` `finite-volatile` (sixty-three gates): `np_float_is_finite` still reads the float's bits through a `volatile`. It reads the source text, not the compiled code: LLVM 22 and later fold the plain bit test under `-ffast-math`, and the runner's clang 18 and gcc 13 do not, so no CI build can show the fold (`OI-SIMFW-31`).**
