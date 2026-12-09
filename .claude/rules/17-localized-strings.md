---
paths:
  - "app/**"
  - "common/**"
  - "simulator/**"
  - "locales/**"
  - "tutorial/**"
  - "scripts/sync-locales.ts"
  - "scripts/check-locale-strings.ts"
---

# CLAUDE.md §17. LOCALIZED STRINGS — CODE GENERATION RULE (locked) → `docs/reference/localization.md`

> Path-scoped: Claude Code loads this file when a file matching the globs above is read. CLAUDE.md keeps the
> §17 heading and a one-line summary, so the section number and its citations stay valid
> (`scripts/check-section-refs.ts`). The text below is the full rule, moved verbatim from CLAUDE.md.

**Non-firmware code carries only a key. User-facing text goes in `locales/<bcp47>.json`**, the only
committed copy. There are 11 locales, flat and sorted. The web, Apple and Android files are
**git-ignored build outputs** of `bun scripts/sync-locales.ts`, so never edit or commit them.

- **Add the key to all eleven locales, then reference it** (`t('KEY')` web · `String(localized:)`
  Apple · `stringResource(R.string.key)` Android). **Read `localization.md` §17.1–§17.3 before
  adding a key**, because a malformed placeholder or plural family fails the build.
- **Module-level tables hold keys, not text**, and each modality has exactly one name and one
  description (`MODALITY_<ID>_NAME`, `MODALITY_<ID>_DESC`; conventions in `localization.md` §17.3).
- **Firmware renders no text and references no locale file.** If one appears under `firmware/`,
  that is a design decision, not a detail.
- **One recorded exception: the codebase tutorial** (the principal, 2026-12-06). Its code carries
  only keys, as above, but its text lives in its own files, `tutorial/locales/<bcp47>.json`, in the
  apps' eleven locales, never in `locales/`. It changes whenever the architecture does, is not
  controlled like the apps' text and needs no legal or regulatory review. Its page reads the
  git-ignored `tutorial/generated/locales.js` that `bun scripts/sync-locales.ts --tutorial` builds
  (detail: `localization.md` §17.4). No other target is excepted.

Gates: `bun scripts/check-locale-strings.ts` · `bun scripts/sync-locales.ts --verify-untracked`.
