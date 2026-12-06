# NeurOne codebase tutorial

An interactive, offline tour of this repository for new engineers and reviewers. It has three animated dataflow
diagrams, a safety-gate simulator modelled on `firmware/safety_mcu/src/np_safety_main.c`, and seven quiz modules:
code, architecture, multi-step how-to walkthroughs, code review, architectural tradeoffs, legal and regulatory
implications, and how design choices interact.

**Status:** a learning aid. It is not a controlled document, has no serial, and is not in the DHF index
(`docs/np_dhf_001.md`). When it disagrees with `CLAUDE.md`, an owning document or the code, those win and this
tutorial is the defect.

## Open it

Open `tutorial/index.html` in a browser. It needs no build, no server and no network: the page loads three local
scripts and fetches nothing. Progress is kept in the browser's `localStorage` only.

## Files

| File | Holds |
|---|---|
| `index.html` | The page shell |
| `styles.css` | Light and dark styles |
| `app.js` | Rendering, grading, progress, the router, the diagram player and the simulator logic |
| `questions.js` | The question bank: seven modules, each with a "why this matters" paragraph and its reading list |
| `diagrams.js` | The three dataflow diagrams (nodes, the files behind each, the animated steps) and the simulator's channels and conditions |

## Keeping it true

Every answer was checked against the file its `cite` names, on `origin/main` at `5693d066` (2026-12-06). The tutorial goes stale the way any
second copy of a fact does. When a change moves one of these, update the question in the same change:

- the safety MCU gate order, status bits or enable masks (`firmware/safety_mcu/`, `firmware/common/include/np_spi_wire_types.h`)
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
  scans `.js` and `.md` files in the whole tree, including this folder. Cite another document's sections as
  "section N" so they are not read as CLAUDE.md citations.
- Text fields support three inline marks only: backticks for code, double asterisks for bold and single asterisks for
  italics. Everything else is escaped, and nothing inside a code span is read as a mark.
- Two gates read this folder: `check-section-refs.ts` (the citations above) and `check-front-matter-lines.ts` (every `.md`
  file). Keep any `**Field:**` line at the top of this README on its own line, after a blank line.
