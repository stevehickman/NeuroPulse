---
paths:
  - "app/**"
  - "common/**"
  - "simulator/**"
  - "firmware/**"
  - "scripts/check-shared-placement.ts"
---

# CLAUDE.md §20. SHARED FILES — ONE HOME EACH: `app/NeurOneShared/` and `common/` (locked) → `scripts/check-shared-placement.ts`

> Path-scoped: Claude Code loads this file when a file matching the globs above is read. CLAUDE.md keeps the
> §20 heading and a one-line summary, so the section number and its citations stay valid
> (`scripts/check-section-refs.ts`). The text below is the full rule, moved verbatim from CLAUDE.md.

**A file whose content is common to more than one app (iOS, Android, Windows, web) lives in
`app/NeurOneShared/` and is never stored in one app's directory for the others to reach into.** A file
shared by an app and a build artifact that is not an app (the simulator bundle, firmware) lives in
`common/` at the repository root, never in an app's tree and never in `app/NeurOneShared/`.

- **Decide at creation, and move rather than copy.** Two copies of one file is a violation.
- **`common/` is the lowest layer.** It imports nothing outside `common/` (packages aside), and nothing
  under `simulator/` or `firmware/` names a path under `app/`.
- **The UI is written once, in `app/NeurOneUI/` (Compose Multiplatform).** A screen written for one
  platform only is a defect to be moved, not a feature.
- **Enforced** by `bun scripts/check-shared-placement.ts` (CI job `shared-placement`).

Layout, scope, generated files, test placement and the UI hosts: `docs/reference/engineering-rules.md`.
