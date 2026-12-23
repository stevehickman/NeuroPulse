# Question for the principal: OI-SWCI-54, which token may the weekly `main-ruleset-live` job use to read the bypass list?

**Status:** Q1 ANSWERED 2026-12-11 ([the principal](../GLOSSARY.md#the-principal): run the one-off trial, §7); its result is not in yet. Q2 DRAFT, not
sent, waits on that result. Drafted 2026-12-10, recommending a trial first (Q1), then Q2 B if a read-only permission
suffices and Q2 D if it does not. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`. The item's earlier questions
are in `oi-swci-54-main-ruleset.md`, answered 2026-11-24.

**GitHub issue:** [#446](https://github.com/stevehickman/NeuroPulse/issues/446), which raised `OI-SWCI-54`.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-SWCI-54` in `NP-SW-CI-001` §7, its last open point; §6.21.5). Drafted from the
2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:** the principal, as the repository's administrator. This is a security decision, and `NP-SW-CI-001` §6.21.5 leaves
it unmade for that reason.

**Response needed:** whether to run the trial (Q1), an option for Q2, a short rationale (`CLAUDE.md` §18), anything that
would reopen it, and your name, role and date.

## 1. The question

The weekly job `main-ruleset-live` (`.github/workflows/build-all.yml`) compares the `main` ruleset on GitHub with
`ci/main-ruleset.json`, in both directions. It runs `bun scripts/check-main-ruleset.ts --live` with the job's own token
(`GH_TOKEN: ${{ github.token }}`).

On its first run, 2026-11-26, its log said the bypass list is not visible to that token (the principal read it). So the
weekly job compares the contexts and rule types but not the bypass entries. **A bypass actor added in GitHub's settings
would not turn it red.** The entries were last compared by hand on 2026-11-25, by a person who can see them, with
`--live --require-bypass`.

Plain form: **should a scheduled job hold a credential strong enough to see who may bypass `main`'s protection?**

## 2. What is known (2026-12-10)

- **GitHub returns the list only to some callers.** Its REST documentation for the ruleset endpoint says: "the
  bypass_actors property is only returned if the user making the [API](../GLOSSARY.md#api) request has write access to the ruleset."
- **The job's own token cannot be given that access.** Its permission keys include no administration permission, and
  GitHub's guidance for permissions it lacks is a GitHub App or a personal access token.
- **Whether a read-only permission is enough is not documented.** GitHub does not say whether an App or fine-grained token
  with Administration *read-only* sees the list, or only one with *read and write*. If only write works, any token that
  makes the job complete is one that **can edit or delete the ruleset protecting `main`**: the very protection the job
  watches.
- **Where a secret would be exposed.** `build-all.yml` runs on a schedule or by hand, on `main` only, never on a pull
  request (`OI-SWCI-23`). Code from a [pull request](../GLOSSARY.md#pull-request) does not run with its secrets until it has merged through review.
- **The revision App `RevNumberFixer`** is on the ruleset's bypass list, for
  `assign-revisions.yml`.

## 3. Questions

**Q1. Run a one-off trial first?** Recommended yes. A person creates a fine-grained token for this repository with
Administration read-only, runs `bun scripts/check-main-ruleset.ts --live --require-bypass` with it once, and discards it.
If the script prints `OK`, read-only suffices; if it reports the list not visible, only write does. This takes minutes,
and it decides which options in Q2 are safe.

**Q2. Which credential?**
- **A. A fine-grained personal access token**, scoped to this repository with the least Administration permission that
  works, stored as a repository secret that only `main-ruleset-live` reads. It is tied to a person's account, it expires,
  and it must be renewed.
- **B. A dedicated GitHub App** with only Administration (at the level Q1 finds) and Metadata, installed on this
  repository. Its key is a secret, and the job mints a short-lived token each run. It is tied to no person and its
  permissions are visible in one place.
- **C. Add the permission to `RevNumberFixer`.** Not recommended. It would give an actor that already bypasses `main` the
  power to read, and perhaps edit, the rules it bypasses.
- **D. No token: keep the weekly job as it is, and keep the manual comparison on a stated cadence.** For example, after
  any change in GitHub's settings and once a month, by a person who can see the list. Nothing new to hold, but the gap
  in §1 stays and depends on someone remembering.

## 4. Recommendation

**Q1 yes. Then Q2 B if read-only suffices, and Q2 D if only write does.** Under read-only, B adds a narrow, inspectable
credential that cannot change the protection. Under write, every option but D hands a scheduled job a credential that can
remove the protection it exists to watch. That inverts the control, and a monthly manual check is the smaller risk.

## 5. What follows a ruling (not started)

1. **Under B (or A):** the secret, `main-ruleset-live` reading it, and `--require-bypass` added to the job so a hidden
   list fails it (`NP-SW-CI-001` §6.21.5). A record of the credential and its renewal in §6.21.
2. **Under D:** the cadence written into `NP-SW-CI-001` §6.21.5 as the control, and `OI-SWCI-54` closed on it.

## 6. What I need back

- Q1 (and, if run, its result).
- An option for Q2.
- A sentence of rationale.
- Anything that would reopen it, for example GitHub documenting the permission.
- Your name, role and the date.

## 7. Answers

| Question | Answer | Recorded in |
|---|---|---|
| Q1, run the trial | **Yes** (the principal, 2026-12-11: "do the one-off trial") | Here |
| Q2, which credential | Not answered: it waits on the trial's result | — |

**The trial, as it must be run.** A token is a credential of the principal's account, so the principal creates and holds
it; it never passes through a session's tools.
1. Create a fine-grained token for `stevehickman/NeuroPulse` only, with **Administration: Read-only** (Metadata read-only is
   added with it) and the shortest expiry offered.
2. From a checkout of `main`, run `bun scripts/check-main-ruleset.ts --live --require-bypass` with the token in `GH_TOKEN`
   (which `gh api` takes ahead of the stored login), entered without echo so it reaches neither the screen nor the shell
   history.
3. Delete the token.

`OK` means read-only suffices (Q2 B becomes available). `L7: the bypass list is not visible to this token …` means only
write access does (the brief recommends Q2 D). `'gh api …' failed … Nothing was compared.` (exit 2) means the token could
not read the ruleset at all: it was not set up as step 1 says, and the run says nothing about Q2. A failure of any other
check means `main`'s protection has drifted from `ci/main-ruleset.json`, which is a finding of its own, apart from this
question. The result is recorded here, with its date, when it is in.
