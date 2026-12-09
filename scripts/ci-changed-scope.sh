#!/usr/bin/env bash
#
# ci-changed-scope.sh — decide whether a change is in scope for a workflow.
#
# CI-Kind: gate
# CI-Self-Test: scripts/ci-changed-scope.sh --self-test
# CI-Scan-Probe: external — the matcher runs against relevance lists a CI job generates
# CI-Scans: workflow relevance lists against the changed-file set
# CI-Scan-Paths: .github/workflows/**
#
# NP-SW-CI-001 §6.7 (phase 6).  This exists so a workflow can stop using a
# workflow-level `paths:` filter and still build only what the change could have
# affected.  The distinction matters for exactly one reason:
#
#   A workflow suppressed by `paths:` never reports a check at all, and a
#   REQUIRED check that never reports renders as "Expected — waiting for status"
#   and blocks the pull request forever.  A job suppressed by a job-level `if:`
#   reports `conclusion: skipped`, which satisfies a required check.
#
# So the relevance lists move out of `on: { push, pull_request }: paths:` and
# into a `changes` job that calls this script.  §5.0 is unchanged — nothing
# irrelevant is compiled or tested — only the reporting surface moves.
#
# Deliberately NOT a third-party action (dorny/paths-filter and friends).  This
# repository has just completed a Class C SOUP exercise (NP-SW-CI-001 §9,
# NP-SOUP-CMSIS-001); importing new supply-chain surface for something `git diff`
# does in a few lines is a bad trade, and unlike an action this file is reviewed,
# diffed and unit-tested in the same PR as the code it gates.
#
# ── Pattern shapes ────────────────────────────────────────────────────────────
# EXACTLY TWO shapes are supported, which is all the retired `paths:` lists ever
# used:
#
#   prefix/**        every file at or below prefix/
#   some/exact/path  that one path, byte for byte
#
# Either may be written with a leading `!` to EXCLUDE (NP-SW-CI-001 §6.22): a file
# is in scope when a plain entry matches it and no `!` entry does, whatever the
# order.  `app/NeurOneUI/**` with `!app/NeurOneUI/iosApp/**` is every file under
# app/NeurOneUI except the Xcode project.  A new directory is then in scope by
# default, which is the safe direction; listing subdirectories instead would let
# one added later fall out of scope.  A list of exclusions only is an ERROR.
#
# Anything else — `firmware/*.c`, `**/x`, a bare `**` — is a hard ERROR (exit 2)
# rather than a silent non-match.  That direction is deliberate: a pattern shape
# this script does not understand must be loud, because the failure mode of
# quietly matching nothing is a gate that reports green while building nothing.
# If a future list needs a third shape, teach it here and add a self-test.
#
# ── Fail-safe direction ───────────────────────────────────────────────────────
# Callers must treat ANY error, empty output, or unknown base revision as
# "relevant" and build.  `--relevant` only ever prints `false` on a definite,
# successful negative.  See the `if:` conditions in the calling workflows, which
# are written `!= 'false'` rather than `== 'true'` for this reason.
#
# ── Usage ─────────────────────────────────────────────────────────────────────
#   ci-changed-scope.sh --self-test
#       Run the built-in unit assertions.  Non-zero on any failure.  Every
#       `changes` job runs this before trusting the matcher, so a broken matcher
#       fails CI loudly instead of skipping every build silently.
#
#   ci-changed-scope.sh --match    <patterns-file> <files-file>
#       Print the subset of <files-file> matched by <patterns-file>.
#
#   ci-changed-scope.sh --relevant <patterns-file> <files-file> [<branch-files>]
#       `true` if any file matched (and, given, any branch file), else `false`.
#   ci-changed-scope.sh --branch-files <event> <merge-base> <base> <head>
#       The branch's own files, for --relevant.  See np_branch_files.
#
#   ci-changed-scope.sh --diff-base <event> <event-base> <head> <default-branch> <ref>
#       Print the revision to diff <head> against, or NOTHING when the scope of
#       the change is unknown (the caller then builds).  See np_diff_base.
#
#   ci-changed-scope.sh --resolve-base <workflow-file> <merge-base> <event> <head> <head-branch> <default-branch> <head-repo> <repo>
#       What the `changes` jobs call: the merge base, or the last green head
#       when the API names one.  Needs gh + GH_TOKEN (actions: read).
#
#   ci-changed-scope.sh --last-green-base <head> <candidates-file>
#       Print the nearest commit in <candidates-file> (one sha per line: heads
#       whose run of THIS workflow concluded `success`) that is a proper
#       ancestor of <head>, or NOTHING.  The caller diffs from it instead of the
#       merge base, so a job that already passed is not re-run for files it has
#       already verified.  See np_last_green_base.
#
# Pattern files may contain blank lines and `#` comments, so the relevance list
# can carry its reasoning inline next to the entries it explains.

set -euo pipefail

np_die() { printf 'ci-changed-scope: %s\n' "$*" >&2; exit 2; }

# np_match_one <pattern> <path>
# 0 = match, 1 = no match, exit 2 = unsupported pattern shape.
np_match_one() {
  pattern=$1
  path=$2

  case $pattern in
    '') np_die "empty pattern" ;;
    '!'*) np_die "np_match_one takes the pattern without its '!': '$pattern'" ;;
    */'**')
      # Keep the trailing slash: `firmware/bootloader/` must not match
      # `firmware/bootloader_notes.md`.  This is the boundary bug that a naive
      # `${pattern%\*\*}` plus prefix test gets right only by accident, so it is
      # asserted in --self-test.
      prefix=${pattern%'**'}
      case $path in
        "$prefix"*) return 0 ;;
        *)          return 1 ;;
      esac
      ;;
    *'*'*|*'?'*|*'['*|*']'*|*'!'*)
      np_die "unsupported pattern shape: '$pattern' (only 'prefix/**' and exact paths)" ;;
    *)
      # Exact match.  Note this is a string comparison, not a regex: a literal
      # `.` in `firmware/CMakeLists.txt` must not act as a wildcard.  Asserted.
      [ "$path" = "$pattern" ]
      ;;
  esac
}

# np_read_patterns <file> — echoes one cleaned pattern per line; errors if empty.
np_read_patterns() {
  file=$1
  [ -f "$file" ] || np_die "pattern file not found: $file"
  count=0 includes=0
  while IFS= read -r line || [ -n "$line" ]; do
    line=${line%%#*}
    # strip surrounding whitespace (bash 3.2 compatible)
    while case $line in ' '*|"$(printf '\t')"*) true ;; *) false ;; esac; do line=${line# }; line=${line#	}; done
    while case $line in *' '|*"$(printf '\t')") true ;; *) false ;; esac; do line=${line% }; line=${line%	}; done
    [ -n "$line" ] || continue
    case $line in
      '!'|'!!'*) np_die "malformed exclusion: '$line'" ;;
      '!'*) ;;
      *) includes=$((includes + 1)) ;;
    esac
    printf '%s\n' "$line"
    count=$((count + 1))
  done < "$file"
  # An empty relevance list must never mean "nothing is relevant" — that would
  # skip every build while every check went green.  Nor may a list of exclusions
  # only, which matches nothing for the same reason.
  [ "$count" -gt 0 ] || np_die "pattern file has no patterns: $file"
  [ "$includes" -gt 0 ] || np_die "pattern file has only '!' exclusions: $file"
}

np_match() {
  patterns_file=$1
  files_file=$2
  [ -f "$files_file" ] || np_die "file list not found: $files_file"

  # `|| exit 2`: an assignment's failure must stop the match even where the caller
  # has turned `set -e` off, or a bad list would read as "nothing matched".
  patterns=$(np_read_patterns "$patterns_file") || exit 2

  # A file is in scope when a plain entry matches it and no `!` entry does.  Every
  # pattern is still checked for shape, so a malformed one is loud even when an
  # earlier entry has already decided the file.
  while IFS= read -r path || [ -n "$path" ]; do
    [ -n "$path" ] || continue
    printf '%s\n' "$patterns" | {
      hit=0 excluded=0
      while IFS= read -r pattern || [ -n "$pattern" ]; do
        [ -n "$pattern" ] || continue
        case $pattern in
          '!'*) if np_match_one "${pattern#!}" "$path"; then excluded=1; fi ;;
          *)    if np_match_one "$pattern" "$path"; then hit=1; fi ;;
        esac
      done
      if [ "$hit" -eq 1 ] && [ "$excluded" -eq 0 ]; then printf '%s\n' "$path"; fi
    }
  done < "$files_file"
}

# np_diff_base <event> <event-base> <head> <default-branch> <ref>
# Print the merge base to diff <head> against; print nothing when it is unknown.
#
# Every `changes` job used to carry this inline, and every copy compared a push
# against `github.event.before`.  That is right for an ordinary commit and wrong
# for a "merge main into branch" commit: the diff from the branch's previous tip
# to the merge is everything main gained in the meantime, so a docs-only branch
# ran the web build because main had touched scripts/sync-locales.ts (run
# 35930198671, PR #408).  The pull_request event for the same head scoped it
# correctly, because it diffs against the base.  A push to a feature branch now
# asks the same question the pull request does — what does this branch change
# relative to the default branch — so the two events can no longer disagree.
#
#   pull_request                 <event-base> (the PR's base sha)
#   merge_group                  <event-base> (`merge_group.base_sha`, the commit
#                                the queue built this group on).  The group's
#                                head is that commit plus the queued pull
#                                requests, so the diff is what the queue adds to
#                                the `main` it will land on (NP-SW-CI-001 §6.19)
#   push to the default branch   <event-base> (`before`): main has no base but
#                                itself, and diffing it against origin/main would
#                                find nothing and skip every job
#   push to any other branch     origin/<default-branch>; <event-base> only if
#                                that ref is missing.  Also covers a branch's
#                                FIRST push, whose `before` is all zeros
#   anything else                unknown — workflow_dispatch is a human asking
#                                for a build, and gets one
#
# The consequence for a push is deliberate: the diff is the WHOLE branch, not the
# commits in this push, so a later docs-only commit on a branch that touched
# common/lib earlier still runs the web tests.  That is the pull request's answer
# too, and it errs toward building.
np_diff_base() {
  event=$1 event_base=$2 head=$3 default_branch=$4 ref=$5
  zero=0000000000000000000000000000000000000000
  git cat-file -e "${head}^{commit}" 2>/dev/null || return 0

  candidates=""
  case $event in
    pull_request|merge_group) candidates=$event_base ;;
    push)
      if [ -n "$default_branch" ] && [ "$ref" = "refs/heads/$default_branch" ]; then
        candidates=$event_base
      else
        candidates="origin/$default_branch $event_base"
      fi
      ;;
  esac

  for candidate in $candidates; do
    case $candidate in ''|"$zero"|origin/) continue ;; esac
    git cat-file -e "${candidate}^{commit}" 2>/dev/null || continue
    if merge_base=$(git merge-base "$candidate" "$head" 2>/dev/null); then
      printf '%s\n' "$merge_base"
      return 0
    fi
  done
  return 0
}

# np_last_green_base <head> <candidates-file>
# Print the candidate whose tree differs from <head>'s in the fewest files.
#
# <candidates-file> lists commits whose run of the calling workflow concluded
# `success` — the CALLER fetches them (the API is not this script's business).
# This function only decides which of them may be trusted as a diff base, and
# every refusal is the safe direction (print nothing, the caller diffs from the
# merge base and builds everything the PR touches):
#
#   * not a commit in this clone      a force-pushed-away head never fetched, or garbage
#   * <head> itself                   a re-run; nothing was verified before it
#
# The base is compared by CONTENT, not by ancestry (NP-SW-CI-001 §6.22).  `git
# diff <green> <head>` lists every file whose content differs between the two
# trees, whatever history joins them, so a file it does not list is byte for
# byte one a passing run had.  Until §6.22 a candidate also had to be an ancestor
# of <head>; after a rebase or a force-push none is, and the run fell back to the
# merge base and rebuilt everything the pull request touches, though not one
# file a job reads had changed.  A force-push back to an older commit is the same
# case: its diff to the newer green head lists what differs, and only that.
#
# "Nearest" is the fewest files in that diff, the smallest changed list.  Any
# candidate would be sound; the nearest is the cheapest.  On a tie the earlier
# line in <candidates-file> wins (the API lists newest first).
#
# Why a skipped run is a valid base: it concluded `success` having built nothing
# because nothing in scope differed from a base that was itself verified, or the
# branch changed nothing in scope (np_relevant).  A run that FAILED is never a
# candidate, so the files it examined stay in the next diff until a run passes.
np_last_green_base() {
  head=$1 candidates=$2
  [ -f "$candidates" ] || np_die "candidates file not found: $candidates"
  head_sha=$(git rev-parse --verify -q "${head}^{commit}" 2>/dev/null) || return 0

  best="" best_n=""
  while IFS= read -r c || [ -n "$c" ]; do
    [ -n "$c" ] || continue
    sha=$(git rev-parse --verify -q "${c}^{commit}" 2>/dev/null) || continue
    [ "$sha" != "$head_sha" ] || continue
    n=$(git diff --name-only "$sha" "$head_sha" 2>/dev/null | wc -l | tr -d ' ') || continue
    if [ -z "$best" ] || [ "$n" -lt "$best_n" ]; then best=$sha; best_n=$n; fi
  done < "$candidates"
  [ -z "$best" ] || printf '%s\n' "$best"
  return 0
}

# np_resolve_base <workflow-file> <merge-base> <event> <head> <head-branch> <default-branch> <head-repo> <repo>
# Print the revision the calling `changes` job should diff <head> against.
#
# The merge base unless an earlier head of THIS branch has a successful run of
# <workflow-file>, in which case the nearest such ancestor (np_last_green_base).
# That includes a push to the default branch (NP-SW-CI-001 §6.20): `main` is red
# until a run proves it green, not until a commit arrives whose own diff
# touches nothing in scope.  Diffed from `before`, the revision App's docs-only
# commit that follows most merges skipped every job and reported green over a
# red `main`.  Diffed from the last green head, a red run's files stay in every
# later run's diff, so the failing job runs again on each push until it passes.
# When the run at `before` succeeded, `before` is the nearest green ancestor and
# nothing changes; an older one only widens the diff.
# One implementation, called by every scoped workflow, so the rule cannot drift
# between them.  Needs `gh` and GH_TOKEN with `actions: read`; notices go to
# stderr, the answer to stdout.  Every non-answer prints the merge base: no
# API access, no earlier success, a force-push, a pull request whose head
# branch has the default branch's name (a fork's `main`), a manual dispatch, a
# merge group.
#
# A merge group never takes a last-green base (NP-SW-CI-001 §6.19).  The queue
# exists to test the pull request on the `main` it will land on, which is the
# re-test against a moved base that a last-green diff skips (§6.15.3 item 2).
# Its branch, gh-readonly-queue/<base>/pr-<n>-<sha>, is new for every group, so
# the API would find nothing anyway; refusing by event says why, and does not
# depend on GitHub's branch naming.
np_resolve_base() {
  workflow=$1 merge_base=$2 event=$3 head=$4 branch=$5 default_branch=$6 head_repo=$7 repo=$8
  if [ "$event" = "workflow_dispatch" ] || [ "$event" = "merge_group" ] || [ -z "$branch" ] \
     || { [ "$branch" = "$default_branch" ] && [ "$event" != "push" ]; }; then
    printf '%s\n' "$merge_base"; return 0
  fi
  tmp=$(mktemp -d)
  if gh api -X GET "repos/${repo}/actions/workflows/${workflow}/runs" \
       -f branch="$branch" -f status=success -F per_page=100 \
       --jq ".workflow_runs[] | select(.head_repository.full_name == \"${head_repo}\") | .head_sha" \
       > "$tmp/cands" 2> "$tmp/err"; then
    green=$(np_last_green_base "$head" "$tmp/cands" || true)
    if [ -n "$green" ]; then
      printf '::notice::diffing from green head %s (merge base %s); files it already built are not rebuilt\n' "$green" "$merge_base" >&2
      rm -rf "$tmp"; printf '%s\n' "$green"; return 0
    fi
    printf '::notice::no earlier green head — diffing from the merge base\n' >&2
  else
    printf '::warning::could not list earlier runs (%s) — diffing from the merge base\n' "$(head -c 200 "$tmp/err")" >&2
  fi
  rm -rf "$tmp"
  printf '%s\n' "$merge_base"
}

# np_branch_files <event> <merge-base> <base> <head>
# Print the files the pull request's branch itself changes: <merge-base>..<head>.
#
# Why (NP-SW-CI-001 §6.22, PR #1185): from a last-green base, a branch that has
# merged `main` since its green run counts every file `main` brought in as
# changed.  #1185 changed three files under docs/, merged `main`, and its next
# run built the desktop installers, the Android and iOS apps and both firmware
# images, because `main` had touched app/, common/ and locales/ in between.
# This list is what np_relevant checks those files against.
#
# For any event but pull_request it prints <base>..<head>, the changed list
# itself, so np_relevant gives the answer it gave before this function existed.
# That is deliberate for a push to the default branch: its rule (§6.20) is that a
# red run's files stay in scope until a run passes, and filtering by the push's
# own diff would let the revision App's docs-only commit report green over a red
# `main` again.  A merge group's base is its merge base, so the two lists agree.
np_branch_files() {
  event=$1 merge_base=$2 base=$3 head=$4
  case $event in
    pull_request) git diff --name-only "$merge_base" "$head" ;;
    *)            git diff --name-only "$base" "$head" ;;
  esac
}

# np_relevant <patterns-file> <files-file> [<branch-files-file>]
# Print `true` if <files-file> has a file in scope and, when given, so does
# <branch-files-file>; else `false`.
#
# Why the second condition is sound: when the branch's own diff touches nothing
# in scope, every in-scope file at the head is byte-identical to the merge base,
# a commit on the default branch.  That commit's push run tests it, and a red
# `main` holds merging until it is green (§6.20), so there is no in-scope tree
# here that `main` has not already built.  When the branch does touch the scope,
# the combined tree is new and §6.15.3 item 3 holds unchanged: everything changed
# since the last green head is in scope, `main`'s files included.
np_relevant() {
  patterns_file=$1 files_file=$2 branch_file=${3:-}
  if [ -z "$(np_match "$patterns_file" "$files_file")" ]; then
    printf 'false\n'; return 0
  fi
  if [ -n "$branch_file" ] && [ -z "$(np_match "$patterns_file" "$branch_file")" ]; then
    printf '%s: in-scope changes came only from the base branch; the branch itself changes nothing in scope\n' \
      "$patterns_file" >&2
    printf 'false\n'; return 0
  fi
  printf 'true\n'
}

# ── Self-test ─────────────────────────────────────────────────────────────────
# These assert the matcher's semantics, not that it "ran".  The prefix-boundary
# and the literal-dot cases are the two that a plausible-looking implementation
# gets wrong, and both would fail OPEN (matching too much) or CLOSED (matching
# nothing) without ever erroring.

np_st_fail=0
np_st_expect() { # <expected 0|1> <pattern> <path> <label>
  set +e
  np_match_one "$2" "$3"
  got=$?
  set -e
  if [ "$got" -ne "$1" ]; then
    printf 'FAIL %s: pattern=%s path=%s expected=%s got=%s\n' "$4" "$2" "$3" "$1" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  fi
}
np_st_expect_die() { # <pattern> <path> <label>
  set +e
  ( np_match_one "$1" "$2" ) 2>/dev/null
  got=$?
  set -e
  if [ "$got" -ne 2 ]; then
    printf 'FAIL %s: pattern=%s should be rejected (exit 2), got=%s\n' "$3" "$1" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  fi
}

# np_st_diff <label> <expected changed files, space-separated | UNKNOWN> <np_diff_base args...>
np_st_diff() {
  label=$1 want=$2
  shift 2
  base=$(np_diff_base "$@")
  if [ -z "$base" ]; then
    got=UNKNOWN
  else
    got=$(git diff --name-only "$base" "$3" | tr '\n' ' ')
    got=${got% }
  fi
  if [ "$got" != "$want" ]; then
    printf 'FAIL diff-base-%s: expected [%s], got [%s]\n' "$label" "$want" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  fi
}


# np_st_green <label> <expected sha | NONE> <head> <candidate shas...>
np_st_green() {
  label=$1 want=$2 head=$3
  shift 3
  : > green.cands
  for c in "$@"; do printf '%s\n' "$c" >> green.cands; done
  got=$(np_last_green_base "$head" green.cands)
  [ -n "$got" ] || got=NONE
  if [ "$got" != "$want" ]; then
    printf 'FAIL last-green-%s: expected [%s], got [%s]\n' "$label" "$want" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  fi
}

# np_st_resolve <label> <expected sha> <expect-call yes|no> <mode ok|fail> <runs "repo sha" lines> <np_resolve_base args...>
#
# The `gh api` half of np_resolve_base (OI-SWCI-52), against a stub `gh` first on
# PATH.  The stub does what the real one is asked to: it reads the head
# repository out of the --jq filter and prints the head shas of the runs in
# that repository, or fails.  It also records its arguments, so a case can say
# whether the API was asked at all and what it was asked.
np_st_resolve() {
  label=$1 want=$2 call=$3 mode=$4 runs=$5
  shift 5
  printf '%s' "$runs" > "$np_st_stub/runs"
  : > "$np_st_stub/calls"
  got=$(NP_STUB_GH_MODE=$mode PATH="$np_st_stub:$PATH" np_resolve_base "$@" 2> "$np_st_stub/stderr")
  if [ "$got" != "$want" ]; then
    printf 'FAIL resolve-base-%s: expected [%s], got [%s]\n' "$label" "$want" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  fi
  if [ -s "$np_st_stub/calls" ]; then made=yes; else made=no; fi
  if [ "$made" != "$call" ]; then
    printf 'FAIL resolve-base-%s: expected the API to be asked: %s, got: %s\n' "$label" "$call" "$made" >&2
    np_st_fail=$((np_st_fail + 1))
  fi
}

np_st_stub_gh() { # <dir>: write the stub `gh` there
  np_st_stub=$1
  mkdir -p "$np_st_stub"
  cat > "$np_st_stub/gh" <<'STUB'
#!/usr/bin/env bash
# Stub `gh` for ci-changed-scope.sh --self-test.  Only `gh api ... --jq <filter>`.
dir=$(cd "$(dirname "$0")" && pwd)
printf '%s\n' "$*" >> "$dir/calls"
if [ "${NP_STUB_GH_MODE:-ok}" = fail ]; then
  printf 'gh: Resource not accessible by integration (HTTP 403)\n' >&2
  exit 1
fi
want=""
while [ "$#" -gt 0 ]; do
  if [ "$1" = "--jq" ]; then want=$(printf '%s' "$2" | sed -n 's/.*full_name == "\([^"]*\)".*/\1/p'); fi
  shift
done
# No head-repository filter in the query means every run is returned, as the API would.
while read -r repo sha; do
  [ -n "$repo" ] || continue
  if [ -z "$want" ] || [ "$repo" = "$want" ]; then printf '%s\n' "$sha"; fi
done < "$dir/runs"
STUB
  chmod +x "$np_st_stub/gh"
}

np_st_branch() { # <label> <expected, space-separated> <np_branch_files args...>
  label=$1 want=$2; shift 2
  got=$(np_branch_files "$@" | tr '\n' ' ' | sed 's/ $//')
  [ "$got" = "$want" ] || {
    printf 'FAIL branch-files-%s: expected [%s], got [%s]\n' "$label" "$want" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  }
}

np_st_rel() { # <label> <expected true|false> <np_relevant args...>
  label=$1 want=$2; shift 2
  got=$(np_relevant "$@" 2>/dev/null)
  [ "$got" = "$want" ] || {
    printf 'FAIL relevant-%s: expected %s, got %s\n' "$label" "$want" "$got" >&2
    np_st_fail=$((np_st_fail + 1))
  }
}

# A real history, because the defect was in which revision gets diffed, and no
# string fixture can show that.  main advances a web-relevant script while the
# branch edits only a doc, then the branch merges main in.
np_self_test_diff_base() {
  repo=$1
  (
    export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1
    export GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t@t GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t@t
    mkdir -p "$repo" && cd "$repo"
    git init -q -b main .
    mkdir docs scripts
    echo 0 > docs/a.md; echo 0 > scripts/s.ts
    git add -A && git commit -qm root
    git checkout -qb feature
    echo 1 > docs/a.md && git commit -qam 'branch: doc only'
    git checkout -q main
    echo 1 > scripts/s.ts && git commit -qam 'main: script'
    git update-ref refs/remotes/origin/main main
    git checkout -q feature
    git merge -q --no-edit main
  ) >/dev/null 2>&1 || { printf 'FAIL diff-base: could not build fixture repo\n' >&2; np_st_fail=$((np_st_fail + 1)); return; }

  root=$(git -C "$repo" rev-parse main~1)
  before=$(git -C "$repo" rev-parse feature^1)
  merge=$(git -C "$repo" rev-parse feature)
  main=$(git -C "$repo" rev-parse main)
  zero=0000000000000000000000000000000000000000

  pushd "$repo" >/dev/null
  # The regression: the merge push must see the branch's doc, not main's script.
  np_st_diff merge-push       'docs/a.md'    push "$before" "$merge" main refs/heads/feature
  np_st_diff first-push       'docs/a.md'    push "$zero"   "$merge" main refs/heads/feature
  np_st_diff pull-request     'docs/a.md'    pull_request "$main" "$merge" main refs/pull/1/merge
  # A merge group is the branch on top of main; its base_sha is main.  It must
  # see the branch's doc, and with no base it is unknown (build), never empty.
  np_st_diff merge-group      'docs/a.md'    merge_group "$main" "$merge" main refs/heads/gh-readonly-queue/main/pr-1-abc
  np_st_diff merge-group-none 'UNKNOWN'      merge_group ''      "$merge" main refs/heads/gh-readonly-queue/main/pr-1-abc
  np_st_diff merge-group-zero 'UNKNOWN'      merge_group "$zero" "$merge" main refs/heads/gh-readonly-queue/main/pr-1-abc
  # main itself is diffed against `before`, never against origin/main (= itself).
  np_st_diff default-branch   'scripts/s.ts' push "$root" "$main" main refs/heads/main
  np_st_diff default-zero     'UNKNOWN'      push "$zero" "$main" main refs/heads/main
  np_st_diff dispatch         'UNKNOWN'      workflow_dispatch '' "$merge" main refs/heads/feature
  np_st_diff unknown-head     'UNKNOWN'      push "$before" "$zero" main refs/heads/feature
  # Without origin/<default>, a branch push falls back to `before` — which is
  # the old behaviour, and shows the defect: main's script, not the branch's doc.
  git update-ref -d refs/remotes/origin/main
  np_st_diff no-origin        'scripts/s.ts' push "$before" "$merge" main refs/heads/feature
  # ── last-green base ──
  # An orphan commit: it exists in the clone but is no ancestor of the head, which
  # is what a force-pushed-away head looks like.
  orphan=$(GIT_CONFIG_GLOBAL=/dev/null GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t@t \
    GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t@t \
    git commit-tree -m orphan "$(git rev-parse "${merge}^{tree}")")
  # Not an ancestor of the head, with the branch's tree before it merged main.
  rebased=$(GIT_CONFIG_GLOBAL=/dev/null GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t@t \
    GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t@t \
    git commit-tree -m rebased "$(git rev-parse "${before}^{tree}")")
  np_st_green nearest       "$before" "$merge" "$root" "$before"
  np_st_green order-free    "$before" "$merge" "$before" "$root"
  np_st_green only-head     NONE      "$merge" "$merge"
  # Content, not ancestry (§6.22).  The orphan has the head's tree, so it differs
  # in no file: it is the base, as a rebase that changed nothing would be.
  np_st_green orphan        "$orphan" "$merge" "$orphan"
  np_st_green orphan-nearest "$orphan" "$merge" "$root" "$orphan"
  # A rebased head with a different tree: the fewest differing files wins.
  np_st_green rebased       "$rebased" "$merge" "$root" "$rebased"
  np_st_green missing       NONE      "$merge" "$zero" "deadbeefdeadbeefdeadbeefdeadbeefdeadbeef"
  np_st_green empty         NONE      "$merge"
  np_st_green unknown-head  NONE      "$zero" "$root"
  # A force-push back to an older head: its diff to the newer green head lists
  # what differs, and only that (§6.22; refused before).
  np_st_green descendant    "$merge"  "$before" "$merge"

  # ── branch files and two-list relevance (§6.22, PR #1185) ──
  # The fixture is #1185's shape: the branch edits docs/a.md, was green at
  # `before`, then merged main, which had edited scripts/s.ts.
  np_st_branch pr-own-files   'docs/a.md'    pull_request "$main" "$before" "$merge"
  np_st_branch pr-first-run   'docs/a.md'    pull_request "$main" "$main"   "$merge"
  np_st_branch push-main      'scripts/s.ts' push         "$root" "$root"   "$main"
  np_st_branch merge-group    'docs/a.md'    merge_group  "$main" "$main"   "$merge"
  printf 'scripts/**\n'           > "$repo/../rel.scripts.paths"
  printf 'docs/**\nscripts/**\n'  > "$repo/../rel.both.paths"
  printf 'docs/**\n'              > "$repo/../rel.docs.paths"
  git diff --name-only "$before" "$merge" > "$repo/../rel.changed"
  git diff --name-only "$main"   "$merge" > "$repo/../rel.branch"
  # The regression: main's script is in scope since the last green head, the
  # branch's own doc is not, so nothing the branch made new is in scope.
  np_st_rel main-only        false "$repo/../rel.scripts.paths" "$repo/../rel.changed" "$repo/../rel.branch"
  # Without the branch list the old answer stands (a push to main, every caller
  # before §6.22).
  np_st_rel no-branch-list   true  "$repo/../rel.scripts.paths" "$repo/../rel.changed"
  # The branch touches the scope and main moved it too: the combined tree is new
  # and is rebuilt (§6.15.3 item 3), though the branch's file did not change
  # since its green run.
  np_st_rel combined-tree    true  "$repo/../rel.both.paths"    "$repo/../rel.changed" "$repo/../rel.branch"
  # The branch's own file was built green and nothing in scope moved since.
  np_st_rel built-already    false "$repo/../rel.docs.paths"    "$repo/../rel.changed" "$repo/../rel.branch"

  # ── np_resolve_base: the API half (OI-SWCI-52) ──
  # Arguments: <workflow> <merge-base> <event> <head> <branch> <default> <head-repo> <repo>.
  # `main` stands for the merge base; any answer that is not a proven green
  # ancestor must be exactly it.
  np_st_stub_gh "$repo/../stub-gh"
  nl='
'
  np_st_resolve found          "$before" yes ok   "o/r $before$nl"               w.yml "$main" pull_request "$merge" feature main o/r o/r
  np_st_resolve nearest-of-two "$before" yes ok   "o/r $root${nl}o/r $before$nl" w.yml "$main" pull_request "$merge" feature main o/r o/r
  np_st_resolve no-earlier-run "$main"   yes ok   ""                             w.yml "$main" pull_request "$merge" feature main o/r o/r
  np_st_resolve failing-call   "$main"   yes fail "o/r $before$nl"               w.yml "$main" pull_request "$merge" feature main o/r o/r
  # A fork can name its branch `feature` too.  Its green head is in this clone
  # only if someone fetched it, and it verified the fork's tree, not this one.
  np_st_resolve other-repo     "$main"   yes ok   "fork/r $before$nl"            w.yml "$main" pull_request "$merge" feature main o/r o/r
  np_st_resolve fork-pr        "$before" yes ok   "o/r $root${nl}fork/r $before$nl" w.yml "$main" pull_request "$merge" feature main fork/r o/r
  np_st_resolve only-this-head "$main"   yes ok   "o/r $merge$nl"                w.yml "$main" pull_request "$merge" feature main o/r o/r
  np_st_resolve force-pushed   "$orphan" yes ok   "o/r $orphan$nl"               w.yml "$main" pull_request "$merge" feature main o/r o/r
  # The default branch (§6.20).  `before` stands in as the merge base.  When the
  # run at `before` succeeded it is the answer, as it was before §6.20; when it
  # did not, the nearest older green head is, so a red run's files stay in the
  # diff of every later push (the revision App's docs-only commit no longer
  # reports green over a red main).  With no green ancestor, `before`.
  np_st_resolve main-before-green "$before" yes ok "o/r $root${nl}o/r $before$nl" w.yml "$before" push "$merge" main main o/r o/r
  np_st_resolve main-sticky-red   "$root"   yes ok "o/r $root$nl"                 w.yml "$before" push "$merge" main main o/r o/r
  np_st_resolve main-no-green     "$before" yes ok ""                             w.yml "$before" push "$merge" main main o/r o/r
  np_st_resolve main-api-down     "$before" yes fail "o/r $root$nl"               w.yml "$before" push "$merge" main main o/r o/r
  # Four cases where the API must not be asked at all: a wrong answer from it
  # could only narrow the diff.
  np_st_resolve fork-main-pr   "$main"   no  ok   "o/r $root$nl"                 w.yml "$main" pull_request "$merge" main main fork/r o/r
  np_st_resolve dispatch       "$main"   no  ok   "o/r $before$nl"               w.yml "$main" workflow_dispatch "$merge" feature main o/r o/r
  np_st_resolve no-branch      "$main"   no  ok   "o/r $before$nl"               w.yml "$main" pull_request "$merge" "" main o/r o/r
  # A merge group re-tests on the main it lands on: never a last-green base,
  # even if the API would name one (§6.19).
  np_st_resolve merge-group    "$main"   no  ok   "o/r $before$nl"               w.yml "$main" merge_group "$merge" gh-readonly-queue/main/pr-1-abc main o/r o/r
  # What was asked: this workflow's runs, on this branch, successful only.  A
  # query without `status=success` would offer a FAILED head as a base.
  np_st_resolve query-shape    "$before" yes ok   "o/r $before$nl"               w.yml "$main" pull_request "$merge" feature main o/r o/r
  for needle in 'repos/o/r/actions/workflows/w.yml/runs' 'branch=feature' 'status=success'; do
    grep -qF -- "$needle" "$np_st_stub/calls" || {
      printf 'FAIL resolve-base-query-shape: the API call does not carry [%s]\n' "$needle" >&2
      np_st_fail=$((np_st_fail + 1))
    }
  done
  # A failing call is said, not swallowed.
  np_st_resolve failing-said   "$main"   yes fail ""                             w.yml "$main" pull_request "$merge" feature main o/r o/r
  grep -q '::warning::could not list earlier runs' "$np_st_stub/stderr" || {
    printf 'FAIL resolve-base-failing-said: a failing API call printed no warning\n' >&2
    np_st_fail=$((np_st_fail + 1))
  }
  popd >/dev/null
}

np_self_test() {
  # prefix/** — the positive cases
  np_st_expect 0 'firmware/bootloader/**' 'firmware/bootloader/src/np_main.c'  'prefix-direct'
  np_st_expect 0 'firmware/bootloader/**' 'firmware/bootloader/a/b/c.h'        'prefix-nested'
  np_st_expect 0 'firmware/bootloader/**' 'firmware/bootloader/x y.c'          'prefix-space'

  # prefix/** — the boundary.  If this regresses, the Class B list starts
  # matching sibling paths and the scoping principle (§5.0) is silently gone.
  np_st_expect 1 'firmware/bootloader/**' 'firmware/bootloader_notes.md'       'prefix-boundary'
  np_st_expect 1 'firmware/bootloader/**' 'firmware/bootloaderx/y.c'           'prefix-boundary-dir'
  np_st_expect 1 'firmware/bootloader/**' 'firmware/bootloader'                'prefix-bare-dir'
  np_st_expect 1 'firmware/bootloader/**' 'docs/np_sw_ci_001.md'               'prefix-unrelated'

  # exact — must be a string compare, not a regex or a glob
  np_st_expect 0 'firmware/CMakeLists.txt' 'firmware/CMakeLists.txt'           'exact-hit'
  np_st_expect 1 'firmware/CMakeLists.txt' 'firmware/CMakeLists.txt.bak'       'exact-suffix'
  np_st_expect 1 'firmware/CMakeLists.txt' 'x/firmware/CMakeLists.txt'         'exact-prefixed'
  np_st_expect 1 'firmware/CMakeLists.txt' 'firmware/CMakeListsXtxt'           'exact-literal-dot'
  np_st_expect 1 'firmware/CMakeLists.txt' 'firmware/cmakelists.txt'           'exact-case'

  # unsupported shapes must be loud
  np_st_expect_die 'firmware/*.c'  'firmware/a.c'    'reject-star'
  np_st_expect_die '**/x'          'a/x'             'reject-leading-globstar'
  np_st_expect_die 'firmware/a?.c' 'firmware/ab.c'   'reject-question'

  # empty pattern file must be an error, never "nothing is relevant"
  tmp=$(mktemp -d)
  trap 'rm -rf "$tmp"' EXIT
  : > "$tmp/empty.paths"
  printf '# only a comment\n\n' > "$tmp/comments.paths"
  printf 'firmware/crypto/**\nfirmware/CMakeLists.txt\n' > "$tmp/real.paths"
  printf 'docs/a.md\n' > "$tmp/docsonly.files"
  printf 'docs/a.md\nfirmware/crypto/np_sha.c\n' > "$tmp/mixed.files"

  for f in empty comments; do
    set +e
    ( np_read_patterns "$tmp/$f.paths" ) >/dev/null 2>&1
    got=$?
    set -e
    [ "$got" -eq 2 ] || {
      printf 'FAIL empty-list-%s: expected exit 2, got %s\n' "$f" "$got" >&2
      np_st_fail=$((np_st_fail + 1))
    }
  done

  # exclusions (§6.22): a plain entry admits, a `!` entry removes, order-free
  printf 'app/ui/**\n!app/ui/ios/**\n!app/ui/README.md\n' > "$tmp/excl.paths"
  printf '!app/ui/ios/**\napp/ui/**\n' > "$tmp/excl-first.paths"
  printf 'app/ui/a.kt\napp/ui/ios/b.swift\napp/ui/README.md\napp/ui/iosx/c.kt\n' > "$tmp/excl.files"
  got=$(np_match "$tmp/excl.paths" "$tmp/excl.files" | tr '\n' ' ')
  [ "$got" = "app/ui/a.kt app/ui/iosx/c.kt " ] || { printf 'FAIL exclude: got [%s]\n' "$got" >&2; np_st_fail=$((np_st_fail + 1)); }
  got=$(np_match "$tmp/excl-first.paths" "$tmp/excl.files" | tr '\n' ' ')
  [ "$got" = "app/ui/a.kt app/ui/README.md app/ui/iosx/c.kt " ] || { printf 'FAIL exclude-order: got [%s]\n' "$got" >&2; np_st_fail=$((np_st_fail + 1)); }
  printf '!app/ui/**\n' > "$tmp/only-excl.paths"
  printf 'app/ui/**\n!\n' > "$tmp/bare-bang.paths"
  printf 'app/ui/**\n!app/*.kt\n' > "$tmp/bad-excl.paths"
  for f in only-excl bare-bang bad-excl; do
    set +e
    ( np_match "$tmp/$f.paths" "$tmp/excl.files" ) >/dev/null 2>&1
    got=$?
    set -e
    [ "$got" -eq 2 ] || { printf 'FAIL exclude-%s: expected exit 2, got %s\n' "$f" "$got" >&2; np_st_fail=$((np_st_fail + 1)); }
  done

  # end-to-end: relevance in both directions
  got=$(np_match "$tmp/real.paths" "$tmp/docsonly.files" | wc -l | tr -d ' ')
  [ "$got" = "0" ] || { printf 'FAIL e2e-negative: expected 0 matches, got %s\n' "$got" >&2; np_st_fail=$((np_st_fail + 1)); }
  got=$(np_match "$tmp/real.paths" "$tmp/mixed.files" | wc -l | tr -d ' ')
  [ "$got" = "1" ] || { printf 'FAIL e2e-positive: expected 1 match, got %s\n' "$got" >&2; np_st_fail=$((np_st_fail + 1)); }

  np_self_test_diff_base "$tmp/repo"

  if [ "$np_st_fail" -ne 0 ]; then
    printf 'ci-changed-scope: %s self-test assertion(s) FAILED\n' "$np_st_fail" >&2
    exit 1
  fi
  printf 'ci-changed-scope: self-test OK\n'
}

# np_check_tree <patterns-file>
# Assert every pattern still points at something that exists in the tracked tree.
#
# The `!= 'false'` fail-safe in the calling workflows protects against the matcher
# ERRORING.  It does not protect against a pattern that is merely WRONG:
# `firmware/bootlaoder/**` is a perfectly well-formed pattern that matches nothing,
# so a typo silently takes the whole module out of scope, every firmware job skips,
# and every check goes green.  A pattern pointing at nothing is an error here, for
# the same reason an empty pattern list is.
np_check_tree() {
  patterns=$(np_read_patterns "$1")
  bad=0
  printf '%s\n' "$patterns" | {
    while IFS= read -r pattern || [ -n "$pattern" ]; do
      [ -n "$pattern" ] || continue
      probe=${pattern#!}
      case $probe in
        */'**') probe=${probe%'**'} ;;
      esac
      if [ -z "$(git ls-files -- "$probe" | head -n 1)" ]; then
        printf '::error::relevance pattern matches nothing in the tracked tree: %s\n' "$pattern" >&2
        bad=$((bad + 1))
      else
        printf 'ok: %s\n' "$pattern"
      fi
    done
    [ "$bad" -eq 0 ]
  }
}

case ${1:-} in
  --self-test) np_self_test ;;
  --check-tree)
    [ $# -eq 2 ] || np_die "usage: --check-tree <patterns-file>"
    np_check_tree "$2"
    ;;
  --match)
    [ $# -eq 3 ] || np_die "usage: --match <patterns-file> <files-file>"
    np_match "$2" "$3"
    ;;
  --relevant)
    [ $# -eq 3 ] || [ $# -eq 4 ] || np_die "usage: --relevant <patterns-file> <files-file> [<branch-files-file>]"
    if [ $# -eq 4 ]; then
      [ -f "$4" ] || np_die "branch file list not found: $4"
      np_relevant "$2" "$3" "$4"
    else
      np_relevant "$2" "$3"
    fi
    ;;
  --branch-files)
    [ $# -eq 5 ] || np_die "usage: --branch-files <event> <merge-base> <base> <head>"
    np_branch_files "$2" "$3" "$4" "$5"
    ;;
  --diff-base)
    [ $# -eq 6 ] || np_die "usage: --diff-base <event> <event-base> <head> <default-branch> <ref>"
    np_diff_base "$2" "$3" "$4" "$5" "$6"
    ;;
  --resolve-base)
    [ $# -eq 9 ] || np_die "usage: --resolve-base <workflow-file> <merge-base> <event> <head> <head-branch> <default-branch> <head-repo> <repo>"
    np_resolve_base "$2" "$3" "$4" "$5" "$6" "$7" "$8" "$9"
    ;;
  --last-green-base)
    [ $# -eq 3 ] || np_die "usage: --last-green-base <head> <candidates-file>"
    np_last_green_base "$2" "$3"
    ;;
  *)
    np_die "usage: $0 --self-test | --match <patterns> <files> | --relevant <patterns> <files> [<branch-files>] | --branch-files <event> <merge-base> <base> <head> | --diff-base <event> <event-base> <head> <default-branch> <ref> | --last-green-base <head> <candidates> | --resolve-base ..."
    ;;
esac
