# NeurOne codebase tutorial

An interactive, offline tour of this repository for new engineers and reviewers. It has three animated dataflow
diagrams, a safety-gate simulator modelled on `firmware/safety_mcu/src/np_safety_main.c`, and seven quiz modules:
code, architecture, multi-step how-to walkthroughs, code review, architectural tradeoffs, legal and regulatory
implications, and how design choices interact.

**Status:** a learning aid. It is not a controlled document, has no serial, and is not in the DHF index
(`docs/np_dhf_001.md`). When it disagrees with `CLAUDE.md`, an owning document or the code, those win and this
tutorial is the defect.

## Open it

From the repository root, generate the tutorial's strings once, then open `tutorial/index.html` in a browser:

```bash
bun scripts/sync-locales.ts --tutorial
```

After that it needs no server and no network: the page loads local scripts and fetches nothing. Run the command
again after you edit a locale file. Progress and the chosen language are kept in the browser's `localStorage` only.

The language menu offers the same eleven languages as the apps. `?lang=fr` in the address picks one directly;
otherwise the page follows the browser's languages and falls back to English.

## Files

| File | Holds |
|---|---|
| `index.html` | The page shell |
| `styles.css` | Light and dark styles |
| `app.js` | Rendering, grading, progress, the router, the diagram player, the simulator logic and the string lookup (`t()`, `tPlural()`) |
| `questions.js` | The question bank's structure: seven modules, their questions, answers and citations, as keys |
| `diagrams.js` | The three dataflow diagrams (node positions, the files behind each, the animated steps) and the simulator's channels and conditions, as keys |
| `locales/<bcp47>.json` | Every string a reader sees, one file per language. `en.json` is the source; the other ten are translations of it |
| `generated/locales.js` | Built from `locales/` by `bun scripts/sync-locales.ts --tutorial`. Git-ignored: never edit or commit it |

## Strings

The tutorial follows the rule of `CLAUDE.md` §17: code carries a key, and the text lives in a locale file. Its
locale files are its own, `tutorial/locales/`, not the apps' `locales/`. The tutorial is a learning aid that
changes whenever the architecture does. It is not a controlled document and needs no legal or regulatory review. It
never ships in an app. So its strings stay out of the apps' files, their translation ledger
(`locales/_translations.json`) and their bundles.

- **Adding or changing text:** edit `tutorial/locales/en.json` and reference the key from the code or data. Add the same
  key to the ten other files, so every file has the same keys in the same sorted order (2-space JSON with a trailing
  newline), and translate it there; a value left in English shows in English until it is translated. **Changing the
  English leaves the other ten stale:** no gate compares a translation with the English it was made from, so change
  them in the same commit. Then rerun `bun scripts/sync-locales.ts --tutorial`.
- **Translating:** the ten translations were machine-made (Claude, December 2026) and have not been read by native
  speakers, so a correction from one is welcome. Keep every placeholder (`{0}`, `{1}`), every `code` span, every
  identifier and § citation, and every inline mark, exactly as the English has them. `LOCALE_NAME_*` and `*_CODE`
  values are never translated. Translations need no ledger entry or reviewer record.
- **Placeholders** are `{0}`, `{1}`. A count that changes the noun uses a plural family (`REPO_FILES_ONE`,
  `REPO_FILES_OTHER`) and `tPlural()`, which picks the form by the language's CLDR rules.
- **Data tables hold keys.** A `cite`, `read` or `files` entry that is a bare repository path stays literal, because a
  path is an identifier. One that carries a note ("`np_safety_main.c` (tier-gate comment)") is a key.
- `index.html` has two English sentences of its own. Each one shows only when no string can be loaded: the instruction
  to run the generator, and the `<noscript>` note.

## Keeping it true

Every answer was checked against the file its `cite` names, on `origin/main` at `5693d066` (2026-12-06). On 2027-01-02, at
`9b868aff`, these were checked again and corrected: the main processor, the safety link's frames, protocol signing keys, the
presence gate, the SHDR link, the merge queue, the revision fragments and the folder counts. The rest was only read for
conflicts with `CLAUDE.md`. The tutorial goes stale the way any second copy of a fact does. When a change moves one of these, update the question in the same change:

- the safety MCU gate order, status bits or enable masks (`firmware/safety_mcu/`, `firmware/common/include/np_spi_wire_types.h`)
- the frames between the hub and the safety MCU, and their sizes (`firmware/common/include/np_spi_wire_types.h`)
- who signs a protocol and which keys the hub accepts (`docs/np_fw_hub_001.md` section 7.3, `REQ-SW03-73`)
- the main processor (`CLAUDE.md` §4.1)
- the heartbeat, watchdog or IWDG figures (`firmware/common/include/np_shared_constants.h`, `np_safety_config.h`)
- the consent admission order or withdrawal logic (`common/core/.../consent/`)
- the transfer-encryption table and the upload challenge (`docs/np_fw_hub_001.md` section 2.5, `REQ-FWHUB-97`)
- the photic refusal zone (`REQ-FWHUB-65`, `-66`; `VISUAL_HIGH_RISK_*_HZ` in `common/npps/constants.json`) and the shipped presets the quizzes quote
- the operating modes and what is built (`CLAUDE.md` §4.6)
- the revision-fragment process (`docs/revisions/README.md`)
- any locked decision in `CLAUDE.md` that a question quotes

Rules for editing the question bank:

- Quote no price, BOM, COGS or GM% figure (CLAUDE.md constraint 1).
- Do not describe an unbuilt item as built. Name its open item instead.
- Write CLAUDE.md citations as the section sign directly followed by a live section number. `bun scripts/check-section-refs.ts`
  scans `.js` and `.md` files in the whole tree and the tutorial's `locales/*.json`. Cite another document's sections as
  "section N" so they are not read as CLAUDE.md citations.
- Text supports three inline marks only: backticks for code, double asterisks for bold and single asterisks for
  italics. Everything else is escaped, and nothing inside a code span is read as a mark.
- Three gates read this folder:
  - `check-locale-strings.ts` (rule 6) fails on English in the tutorial's JavaScript, on a text field that names no key, on an unused key, and on a locale file whose keys or placeholders differ from `en.json`.
  - `check-section-refs.ts` checks the citations above.
  - `check-front-matter-lines.ts` reads every `.md` file. Keep any `**Field:**` line at the top of this README on its own line, after a blank line.
