## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: a file a build only copies into its package, such as a user document, no longer starts that build; a fast tooling-ci job checks the copy instead.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **New §6.22.10 (§6.22.9 noted): a file a job reads only to copy it unchanged into what it builds is not in that job's relevance list. PR #1264 changed one user document and started the Android Gradle job, the desktop installers and the iOS build. The user documents leave the android-ci, kotlin-ios-ci and desktop-package lists as `# copied:` lines naming tooling-ci's new `user-docs` job, which stages them and checks the copy in seconds. `scripts/check-relevance-reads.ts` exempts a copied file from read-not-listed and checks each entry offline (its files exist, start no other job there, and start the named job); self-test 26 → 34. `stageUserDocs` now declares only the linked controlled documents as inputs. Not yet observed on GitHub.**
