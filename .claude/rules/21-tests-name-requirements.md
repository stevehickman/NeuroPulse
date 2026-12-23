---
paths:
  - "**/*Test.kt"
  - "**/*Tests.kt"
  - "**/*Test.swift"
  - "**/*Tests.swift"
  - "**/*Tests.cs"
  - "**/*.test.ts"
  - "**/*.test.tsx"
  - "**/*.spec.ts"
  - "**/*_test.c"
  - "**/*_tests.c"
  - "**/test/**"
  - "**/tests/**"
  - "**/*.rs"
  - "scripts/req-trace.ts"
  - "docs/status/requirement-parts.json"
---

# CLAUDE.md §21. TESTS NAME THE REQUIREMENT THEY VERIFY (locked) → `scripts/req-trace.ts`

> Path-scoped: Claude Code loads this file when a file matching the globs above is read. CLAUDE.md keeps the
> §21 heading and a one-line summary, so the section number and its citations stay valid
> (`scripts/check-section-refs.ts`). The text below is the full rule, moved verbatim from CLAUDE.md.

**Every test carries a tag naming the requirement it verifies**, a comment directly above the test
(`@verifies REQ-X-NN#a`). `@verifies-none <reason>` is for a harness self-check or a helper that only looks
like a test, never for a test that merely has no row yet. Tag syntax, test units and parts: the header of
`scripts/req-trace.ts`.

- **A test with no requirement to name means a requirement is missing.** Write the row first, to §18's standard:
  what fails if it is not met, and where it traces. A row restates a rule already binding somewhere; never invent
  a rule to give a test a home.
- **Tests are written for behaviour that exists.** A requirement for a feature that is not built stays untested.
  Its test is written with the code that meets it and tagged then.
- **Name the part, not the whole.** A test of one part of a multi-part requirement tags that part, so the
  report shows what is still untested.
- **Enforced** by `bun scripts/req-trace.ts --check` (CI job `req-trace`); `bun scripts/req-trace.ts` prints
  the requirements with no test.
