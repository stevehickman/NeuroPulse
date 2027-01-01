## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: §6.22.9's traced-read check made to work on its first real run. The comparison now fetches job logs that hold colour codes, and the tracer refreshes git's index before watching, so a `git diff` in a fresh checkout no longer reads as the job reading every tracked file.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **§6.22.9, after the first traced web-ci dispatch (2026-12-03). That run's comparison step failed because `gh api` refused a job log holding terminal escape sequences. It now passes `--allow-escape-sequences`, falling back without it on an older `gh`, and strips colour codes before parsing. The run's trace held all 2085 tracked files, because its golden check's `git diff -- <path>` refreshed a racily clean index and rehashed every file. `.github/actions/trace-reads` now waits into the next second and runs `git update-index --refresh` before it watches. Self-test 26 → 28 cases, the new tracer case falsified by removing the refresh.**
