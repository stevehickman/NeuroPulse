# Revision numbers: assigned when a change merges

Decision: `docs/human-input/np-qms-dc-001-revision-assignment.md` (option A, the principal, 2026-11-02). The mode in
force is `docs/revisions/policy.json`.

## Why

Authors used to hand-assign the next integer to a document's `**Revision:**`, its history row, its `Rev` cell in the
`NP-DHF-001` index and the DHF's own revision. Two sessions working in parallel took the same integer, and the second
to merge had to renumber (125 commits touched the DHF in two weeks).

## Mode `assign-at-merge`

A PR **writes no revision number**. It adds one fragment, `docs/revisions/pending/<slug>.md`:

```
date: 2026-11-02                      (optional; default: the merge date, UTC)
## DHF
author: NeurOne Firmware Engineering
text: **{NP-SW-001 from → to}, {NP-FW-HUB-001 from → to}: what changed, for the DHF history.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3: what changed in this document, for its own history.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **…**
```

- One `## <serial>` section per controlled document the PR changes, and a `## DHF` section (the DHF is bumped once per
  PR). Each `text:` is one line and holds no `|`.
- `{X from}`, `{X to}` and `{X from → to}` (X is a serial, or `DHF`) become the numbers assigned. They work in every
  `text:` of the fragment (a history row, a `## LOG` or `## CLAUDE.md` entry, an `## OPEN` hunk's lines) and anywhere in
  a bumped document, for example a callout `> **Rev {NP-FW-HUB-001 to} (2026-11-02) — …**`. X must have a section in
  the same fragment, or the fragment is refused.
- **A token in a document's own text belongs to the PR that wrote it.** While another pending fragment also bumps the
  document, the assigner fills in only the token lines (and `{date}`) that this fragment's own PR added: the lines its
  squash or merge commit adds against that commit's first parent. The other PR's tokens look the same and are left for
  its own fragment. With no other fragment pending for the document, every token in it is this fragment's. If the
  commit that added the fragment cannot be found while another fragment is pending for the document, the run stops
  with nothing changed rather than guess.
  *Why:* on 2026-11-21, with some 50 fragments queued, #861's assignment (`aca664ff`) resolved every
  `{NP-NPPS-REF-001 to}` in the document, so the callouts #876 and #925 had merged (`dd639516`, `33ca029b`) were
  numbered Rev 38 instead of 39 and 42 (repaired by hand in #1109; the assigner fixed in #1165). The PR's own diff was
  chosen over the alternatives because it asks nothing of the author: a token carrying the fragment's slug would make
  every callout longer and depend on the slug being right, and refusing a PR whose document already holds another
  pending fragment's token would block parallel work on a busy document, which is the case the scheme exists for.
  The self-test case is "with a second fragment pending for the same document" in `assign-revisions.ts --self-test`;
  `check-rev-callouts.ts` rule A catches two callouts with one number whatever produced them.
- `{date}` becomes the date assigned (the fragment's `date:`, else the merge date) in the same places: every `text:` of
  the fragment and anywhere in a bumped document, so a callout can be written `> **Rev {NP-FW-HUB-001 to} ({date}) — …**`
  and take the date its revision gets.
- **Nowhere else.** A placeholder in any other file (a status log, a register, a reference page that is not the
  document's own history) is never filled and stays literal: `UC-136` in `docs/status/unjustified-choices.md` read
  "since `OI-FWHUB-48` ({date})" from #1297 (`8543a83b`) until it was found by reading. Write the date or the number
  itself there. `check-revision-fragments` rule Q fails a PR that adds a placeholder, outside inline code and fenced
  code, to a `docs/**.md` file its fragment does not bump (a token quoted in backticks describes the syntax and passes),
  and one that adds, to a document it does bump, a revision token naming a document the fragment has no section for
  (the assigner would stop at merge). The in-place pages are rule M's, where the edit goes in the fragment and is filled.
- The PR does not edit a `**Revision:**` line, a history row, or a `Rev` cell in the DHF index. `check-revision-fragments`
  fails it if it does, or if a controlled document changes with no section naming it.
- A new revision callout is written with a token, never a number (`check-revision-fragments` rule O): a number written by
  hand guesses what the merge will assign. Four edits name a revision already assigned, so they are not guesses and pass:
  - renumbering an existing callout in place (the removed line identical but for its number, the #1109 correction);
  - correcting an existing callout's text (same number and date);
  - **a note copying a history row:** number, date and text all repeat a row the base already has, in the document's
    own table or in `docs/reference/<serial>-revision-history.md`, written
    `> **Rev 35 (2026-11-09) — <the row's description, less its leading **>`. The text has to match, not only the
    number and date, because a document often takes several revisions in one day (NP-NPPS-REF-001 took 57 to 62 on
    2026-12-06): a hand-written next number dated today could otherwise match another change's row. To write a longer
    note for an old revision, copy the row and add the rest as a following `>` paragraph;
  - **a letter relabel:** a callout `**Rev B (` changed in place to its integer under NP-CONV-001 §4.1 (A=1 … Z=26,
    AA=27), with nothing else on the line changed.

  A revision older than a document's first history row is not exempt, even though git history may show it in the front
  matter (NP-NPPS-REF-001's first issue, `Revision: A`, `Date: 2026-05-17`). The CI job checks out two commits, so the
  gate cannot see that evidence and would have to take the callout on trust. A first issue changes nothing a note could
  mark, so such a document's notes start at its second revision.
- **A document listed in `docs/revisions/policy.json` `notePerRevision` carries one note per revision** (NP-NPPS-REF-001,
  since 2026-12-08). A PR whose fragment bumps it adds the new revision's note, written with the token,
  `> **Rev {NP-NPPS-REF-001 to} ({date}) — …**`, beside the change or at the end of the document's revision notes
  (`check-revision-fragments` rule P). `check-rev-callouts` rule C holds every revision from 2 to the document's
  `**Revision:**` to a note, so a gap fails wherever it came from; fill one with a copy of the row, as above.
  *Why:* the notes of NP-NPPS-REF-001 were backfilled to one per revision in #1266, and within a day Rev 65, 67 and 68
  merged without one (backfilled in #1295). The list is opt-in because most documents note only some revisions, and
  holding all of them to a note per revision would fail nearly every one. Add a document to the list once its notes are
  complete, in the same PR, so rule C passes.
- A **new** document starts at its first revision by hand, with its DHF index row.

### The decision log entry: `## LOG`

A PR that records a decision does not append to `docs/status/completed-decisions.md`. It adds the entry to its fragment:

```
## LOG
text: **{date} — `OI-X-01` CLOSED: what was decided (who; where it is recorded).** The rest of the entry, on one line.
```

- One `text:` line per entry, written as the log's `- ` item would be, without the `- ` (a leading `- ` is dropped). An
  entry may hold a `|`. `{date}` becomes the date assigned (the fragment's `date:`, else the merge date), and the
  revision tokens above work here too.
- The section takes no `author:` (git records the PR's author on the commit that appends it).
- A fragment may hold **only** a `## LOG` section, for a decision that changes no controlled document. It then bumps
  nothing, not even the DHF.
- `check-revision-fragments` rule K fails a PR that adds a `- ` entry to the log by hand. The log's header (the lines
  that are not entries) may still be edited in the PR.

Why: the log is append-only and every entry goes at its end, so any two PRs in flight both changed its last line and the
second to merge conflicted there.

### CLAUDE.md: `## CLAUDE.md`

CLAUDE.md has no `**Document:**` serial, but its `**Revision:** N (current)`, its row in the `NP-DHF-001` index and its
history (`docs/reference/claude-md-revision-history.md`, newest first) collided the same way. A PR that changes CLAUDE.md
leaves all three alone and adds the history entry to its fragment:

```
## DHF
author: NeurOne Quality
text: **CLAUDE.md Rev {CLAUDE.md from → to}: what changed, for the DHF history.**
## CLAUDE.md
text: **Rev {CLAUDE.md to} ({date}) — §N: the change in one sentence. No other locked decision changed.**
text: **What changed.** One paragraph per `text:` line.
text: **Why.** …
```

- The first `text:` must start `**Rev {CLAUDE.md to} ({date}) — `. Each `text:` is one paragraph and may hold a `|`. No
  `author:`.
- A `## DHF` section is required with it, because CLAUDE.md's DHF index row changes.
- At merge the workflow sets CLAUDE.md's revision to the next number, sets its DHF row and inserts the entry at the top of
  the history's "Current revision" section. `{CLAUDE.md to}` works in any `text:` of the fragment, the LOG included.
- `check-revision-fragments` rule L fails a PR that changes CLAUDE.md with no `## CLAUDE.md` section, or that sets the
  revision line, the DHF row or a `**Rev N (date)` history entry by hand.

### Open items: `## OPEN` (`docs/status/pending-decisions.md`)

The open-items page is edited in place, one item per line, and git refuses two branches' changes to adjacent lines, so
PRs that closed neighbouring items conflicted. A PR leaves the page as it found it and carries its edit in the fragment:

```
# edit docs/status/pending-decisions.md as usual, then:
bun scripts/assign-revisions.ts --convert-open     # moves the edit into the fragment and puts the page back
bun scripts/assign-revisions.ts --expand-open      # the reverse, to edit again (then --convert-open again)
```

`--convert-open` writes one `## OPEN <item>` section per changed run of lines. Nobody writes these by hand:

```
## OPEN OI-PRIV-22
was: 3fa2c19e0b7d4a61 1          (replace the 1 line whose text hashes to this)
text: - [x] **`OI-PRIV-22`** … the line as it should read
## OPEN OI-PRIV-42
after: 9c0d…  1                  (insert after this line; if another PR changed it,
before: 51ab… 2                   before these 2 lines instead)
text: - [ ] **`OI-PRIV-42`** …
```

- A hunk is found by the text of the lines it replaces, never by line number or by its neighbours, so a PR that changes
  the next item does not disturb it. A hunk's lines are widened only when they would not occur exactly once.
- At merge the workflow applies the hunks in place. `check-revision-fragments` rule M fails a PR that edits the page
  directly, and rule N dry-runs every pending fragment's hunks (other PRs' first, this one's last; a queued fragment this PR edits, such as a
  repair to a stuck one, keeps its place in the queue): a hunk written
  against an older page, because another PR changed the same item, fails on the PR, which then merges `main`, runs
  `--expand-open`, redoes the edit and converts again. With `main` requiring a branch to be up to date, N runs again
  whenever another PR's edit lands first. N also fails a hunk that applies but leaves a table row on its page with the
  wrong cell count (`check-md-tables`), so a row short a `|` fails on the PR, not in `assign-revisions` on `main`.
  In the merge queue (`NP-SW-CI-001` §6.19) N also runs on the merge-group commit, after the fragments of the pull
  requests queued ahead, provided the queue merges by `MERGE`. With `strict` off (`NP-SW-CI-001` §6.20) N does not re-run when another PR lands first: two PRs that edit the same item can both
  merge, the second's hunk then fails in `assign-revisions` on `main`, which emails the owner, and it is fixed by hand.
- A revision token in a hunk's `text:` lines (`Rev {NP-FW-EMMC-002 to}`) is resolved at merge, after the hunk's
  `was:` / `after:` / `before:` lines are matched, so the page gets the number and the hash still matches. Before
  2026-11-26 OPEN text was applied as written, and one token reached the page literally (`OI-PRIV-27`). `{date}` in a
  hunk's `text:` lines becomes the date assigned, as in a LOG entry; before 2026-11-30 it was left as written and
  reached the page literally (`OI-PRIV-43`).
- A fragment may hold only `## OPEN` sections. The page is not a controlled document, so they bump nothing.

### The human-input index: `## INPUT` (`docs/human-input/README.md`)

The index of human-input requests is a table, one request per row, and nearly every PR that raises, sends or answers a
request adds or changes a row, most often at the end of the table, which ends the file. Two PRs in flight conflicted
there the same way. It travels exactly as the open-items page does, under its own heading:

```
## INPUT OI-PRIV-11
was: 3fa2c19e0b7d4a61 1
text: | `OI-PRIV-11` (2) | `oi-priv-11-share-export.md` | … | ANSWERED 2026-11-16 |
## INPUT OI-PRIV-42
after: 9c0d…  1
before: end 1                    (the end of the file, ahead of its 1 trailing blank line)
text: | `OI-PRIV-42` | `oi-priv-42-….md` | … | DRAFT |
```

- `--convert-open` and `--expand-open` handle both pages: edit either or both, run it once, and each page's edit goes
  under its own heading. Rules M and N hold both. The request files (`docs/human-input/*.md` other than the README) are
  edited as usual; only the index moves.
- `before: end <n>` is written for an insertion at the very end of a page (on either page): if another PR changed the
  line above it, the insertion still lands at the end instead of failing. Two PRs that both append both land, the one
  merged second above the first.

When the PR merges, the `assign-revisions` workflow, on `main`, takes each fragment oldest first and sets each named
document's `**Revision:**` and `**Date:**` (current + 1), its DHF index row, appends its history row (in the linked
`docs/reference/*-revision-history.md` if there is one) appends any `## LOG` entries to the end of
`docs/status/completed-decisions.md`, applies any `## CLAUDE.md` section, applies any `## OPEN` edits to
`docs/status/pending-decisions.md` and any `## INPUT` edits to `docs/human-input/README.md`; it deletes the fragment and commits, authored by the PR's author
and committed by the App `RevNumberFixer`.

A document with **no history table** (no `docs/reference/<serial>-revision-history.md` and no table in the document) is
numbered from its `**Revision:**` line, and the assigner starts a `## Revision history` section at the end of the
document, with a line saying earlier revisions were not recorded in a table, and the row. Later changes append to it. A
document that has the heading but no row is refused (the run stops with nothing changed): fix the table by hand.

## Bringing a hand-numbered branch across

```
git merge origin/main
bun scripts/assign-revisions.ts --convert      # undoes this branch's hand-assigned numbers and writes the fragment
bun scripts/check-revision-fragments.ts --base origin/main
git add -A && git commit
```

`--convert` turns `NP-X Rev a → b` in the history text into tokens. A callout in a document that names a revision by
hand (`> **Rev 30 (…)**`) it does not touch: replace the number with `{NP-X to}` yourself.

## Mode `hand`

The mode the repository shipped in, and the one to return to if the workflow cannot run. Authors write the numbers, append their own entries to
`completed-decisions.md`, number CLAUDE.md and edit `pending-decisions.md` and the human-input index by hand, and after a `git merge origin/main` that collides,
`bun scripts/renumber-revisions.ts` moves this branch's numbers past main's.

## Turning it on (once) — done 2026-11-02

1. The GitHub App `RevNumberFixer` is installed on this repository with Contents and Pull requests read and write, and is on
   the `main` ruleset's bypass list.
2. Repository secrets `REVBOT_APP_ID` (the App's numeric ID) and `REVBOT_PRIVATE_KEY` (the whole `.pem`).
3. PRs in flight are converted (above), or merged first.
4. Change `"mode"` in `docs/revisions/policy.json` to `"assign-at-merge"` in its own PR. That PR is the last to be
   hand-numbered, and the workflow runs when it lands to catch up anything pending.

Turning it off is the reverse edit; fragments already on `main` are still assigned.

## What can go wrong

- **The workflow fails** (the App token, a push refused): the fragment stays on `main` and the workflow is red. Fix the
  cause and run it again (Actions → Assign revisions → Run workflow, or any change to the workflow file or the policy);
  nothing is lost. A "Re-run" of the failed run uses the workflow file as it was then, so it cannot pick up a fix. `main` shows new content under the old revision until then.
- **`check-dhf-index` or `check-md-tables` fails after an assignment:** the script stops before committing, so nothing is
  pushed, the fragment stays, and the log shows the failure. Every fragment behind it waits too. Fix the fragment's
  text on `main` by a PR (a pull request that changes the fragment or the workflow's scripts starts the workflow
  again). The 2026-12-09 case: an `## INPUT` row one `|` short of the table, which rule N now refuses before merge.
- **A fragment names a document that does not exist:** the run stops with nothing changed.
- **A document's `**Revision:**` is behind its own history** (two hand-numbered changes once set the same line and each added a
  row): the assigner takes the newest history row as the current revision, so the next number is never one the history
  already has, and the `**Revision:**` line jumps to it. Without that the run would stop ("its history already reaches …").
- **An `## OPEN` or `## INPUT` hunk does not apply on `main`** (rule N passed, but something changed the page between the check and
  the merge): the run stops with nothing changed. Expand that edit by hand from the fragment on `main`, or revert the
  fragment, and run it again.
- **A fragment comes back after it was applied** (a PR stacked on another's branch squash-merges, and its diff still
  holds the first PR's fragment, which the workflow has already applied and deleted): its `was:` hunks fail on their
  own, but its insertions still find their anchors and would add their items a second time. So an insertion (`after:` /
  `before:`) one of whose lines is already on the page is refused, by rule N on every pull request and by the workflow
  on `main`; lines with no letter or digit (blank, `>`, `|---|`) are layout and may repeat. Delete the fragment.
  *Why:* #1341, stacked on #1338, brought back #1338's fragment raising `OI-SVC-01` to `OI-SVC-09` (applied and
  deleted in `6bae6b70`) in its squash merge `748f5af4`, and nothing caught it; the CI job checks out two commits,
  so the check reads the page, not git history.

  That guard covers only the insertions. A brought-back fragment's other sections would apply a second time too: its
  documents bumped again, its `## LOG` entries appended to the decision log again, its `## CLAUDE.md` entry numbered
  again. So on `main`, where the workflow has the whole history, `assign-revisions.ts --peek` and `--next` refuse a
  fragment whose text, at that path, an earlier commit already deleted, name that commit, and change nothing; the
  workflow goes red. Delete the fragment on `main` (`git rm docs/revisions/pending/<slug>.md` in a PR) and run the
  workflow again. *Why the text and not the path:* a worktree branch names its fragment after itself and opens one PR
  after another, so the same path is added, assigned and added again with new text (35 times across 11 paths by
  2026-12-10; one path 9 times). Only `748f5af4` ever re-added text a commit had deleted, and the workflow applied it
  (`5595c4fd`) 71 s before #1357's guard merged. A brought-back fragment whose text was edited after the stacked branch
  was cut does not match and is not refused here; its insertions are still caught by the guard above. Self-test: "a
  whole fragment applied, deleted, and brought back" in `assign-revisions.ts --self-test`.
- **Two open items carry one ID** (two PRs in flight each raised the next free number, as #1340 and #1342 each raised a
  different `OI-SVC-10`): two insertions anchored on different lines both apply, so rule N passes both.
  `scripts/check-open-item-ids.ts` reads `pending-decisions.md` with every pending fragment's hunks applied and fails
  when two items carry one ID, on the PR that adds the second and on `main` (with `strict` off both can merge, and then
  every run is red until it is fixed). On a pull request it also reads, through GitHub's API, the fragments every other
  open pull request adds, and fails when one raises an ID this one raises (`--open-prs`): the page cannot see a PR that
  has not merged. #1477 and #1478 each raised `OI-FWHUB-53` and merged 51 s apart (2026-12-15), and when that was
  mended the next number free on `main` was already taken by open #1481. So before choosing a number, check `main`
  and every open pull request: `bun scripts/check-open-item-ids.ts --open-prs` after `--convert-open` and a commit
  does it from a branch. An item is a line that opens with the ID (a checklist item or a table row). A
  group label that opens with several IDs defines every one of them (`` `OI-PRES-01` to `OI-PRES-05` ``,
  `` `OI-UPG-01`, `-02`, `-04`…`-08` ``, `OI-FAULTMSG-02…04`), so `OI-PRES-03` raised again on a line of its own
  fails; an ID the label cites later in its text is not one of them. A word after the ID is not part of the key
  (`OI-CHARGE-01 CLOSED: …` is `OI-CHARGE-01`, `` `OI-HEXTILE-09` scoping `` is `OI-HEXTILE-09`), so a new item that
  reuses a closed item's ID fails too. The exception is a part of an item kept on a line of its own, which the
  script's `PARTS` list names with the reason (`` `OI-UI-KMP-11` M12 space ``, the only one): it is a key apart from
  its item, and a new part is added to that list. The gate does not pick which item keeps the number: the items'
  owner decides, and one is renumbered through a PR's `## OPEN` edit (`--convert-open`), with its citations elsewhere.
- **A second PR edited the first's token line before either fragment was assigned:** the line as it now reads was
  added by the second PR, so it takes the second PR's revision and date (an edit to a token line is an edit by that
  PR). If the callout should keep the first PR's number, the second PR leaves the token line alone or writes the
  number by hand after the first is assigned.
- **One fragment that cannot be assigned stops the ones behind it** (the numbers are a counter and the order matters): fix
  the cause and run it again.
- **A PR that repairs a fragment already on `main`** edits it, and needs no fragment of its own for that edit. The
  fragment stays the other PR's: the workflow takes it by the commit that added it, `check-revision-fragments` rule N
  dry-runs it in that place and not last (#1363), and rule G counts only the fragments a PR adds, so one PR can repair
  several, or repair one and carry its own. A document the repairing PR changes is named by a fragment it adds (rule J),
  never by the one it edits. *Why:* counted as the repairing PR's own, a repair to #1340's fragment that carried a
  second repair failed G (2026-12-10). In the CI job's two-commit checkout the commits that added the fragments on
  `main` are not fetched, so N takes those fragments in name order, the workflow's order only while their names sort in
  the order they were added.
