# Firmware Cross-Compile Continuous Integration Plan

**Project:** NeurOne

**Document:** NP-SW-CI-001

**Revision:** 95

**Date:** 2027-01-01

**Status:** DRAFT

**Effective Date:** —

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** — (DRAFT, not approved)

**References:** [NP-SW-001](np_sw_001.md) Rev 3 (Software Development Plan, incl. §9.4 MCUX SDK SOUP entry), [NP-SOUP-CMSIS-001](np_soup_cmsis_001.md) Rev 1 (Class C CMSIS anomaly evaluation, §7.1.2), [NP-FW-EMMC-001](np_fw_emmc_001.docx) Rev 1 (bootloader boot sequence), [NP-FW-CVNS-001](np_fw_cvns_001.md) Rev 1 (safety MCU interlock), `.github/workflows/firmware-host-tests.yml` (retired 2026-08-08, Phase 0 — see §6.1)

**Related Issues:** PR #250 (workflow least-privilege pass — where this gap was found), PR #592 (last-green diff base, §6.15)

**Gate:** —

**IEC 62304 Class:** SW-01 Class C (safety MCU), SW-02 Class B (main processor)

**Supersedes:** None

**Change Summary:** Rev 37 (2026-10-30) — **One file names every CI toolchain version and the macOS image (§6.16).** `.github/toolchain.json` holds them, `.github/actions/setup-toolchain` installs them, the four workflows that run on macOS read the image through their Relevance job, and `scripts/check-toolchain-pins.ts` fails a workflow that writes one itself. Bun and Rust are pinned to exact versions where they floated on `latest` and `stable`. All macOS jobs move to `macos-26`. Rev 36 (2026-10-28) — **Nine more workflows take the last-green rule (§6.15.3 item 5, `OI-SWCI-51` narrowed), pushes run on `main` only, and superseded pull-request runs are cancelled.** `android-ci.yml`, `ios-ci.yml`, `kotlin-ios-ci.yml`, `windows-ci.yml`, `desktop-package.yml`, `fleet-infra-ci.yml`, `posthog-infra-ci.yml`, `shdr-schema-ci.yml` and `warranty-nojoin-ci.yml` lose their workflow-level `paths:` filter, which GitHub evaluates against the whole pull request, and gain the §6.7 `changes` job with `--resolve-base`. Same lists, plus `scripts/ci-changed-scope.sh`. Every workflow except `build-all.yml` and `crate-release-watch.yml` now triggers on `push` to `main` only, so a pull-request branch no longer runs each commit twice, and all but those two carry a `concurrency` group that cancels a superseded `pull_request` run and never a run on `main`. **Still not covered:** `codeql.yml` (concurrency only, per §6.15.3 item 4), `dependency-scan.yml` (its list uses `**` shapes the matcher does not support) and `crate-release-watch.yml`. **Cost:** a branch with no open pull request gets no CI. **Not yet observed:** none of this has run on GitHub. — Rev 35 (2026-10-21) — **`watchos-ci.yml` is deleted with the Apple Watch app** (`NP-APP-ROADMAP-001` Rev 9, `NP-SW-001` Rev 103). The workflow lists in §6.7.1 and §6.8 name it as it was; it no longer exists, and nothing else in this plan changes. Rev 34 (2026-10-14) — **A push that touches nothing in scope no longer rebuilds what an earlier green push already built (new §6.15, PR #592).** The `changes` jobs diffed the head against the merge base, so a file touched in the first commit of a pull request kept every job it affects in scope on every later push. `firmware-cross-build.yml`, `safety-mcu-ci.yml`, `web-ci.yml` and `tooling-ci.yml` now diff from the nearest earlier head of the same branch whose run of the same workflow concluded `success`, and fall back to the merge base on any doubt. The rule is one function, `np_last_green_base`, behind `ci-changed-scope.sh --resolve-base`; nine self-test cases cover which candidates it refuses. Job names, the always-report property and the `!= 'false'` fail-safe are unchanged, so no required context moves. **Not covered:** `codeql.yml` and the six path-filtered app workflows (`OI-SWCI-51`). **Not tested by the self-test:** the API half of the resolver (`OI-SWCI-52`). **A property the merge-base diff had and this does not:** a green run tested the pull request merged with `main` as it was then, and is not repeated when only `main` moves (`OI-SWCI-53`). — Rev 33 (2026-09-28) — **The PBM HAL host-test double is out of the SW-02 image (new §4.8.7); census 101 → 119.** `firmware/pbm/src/np_pbm_hal.c` was in the target `np_pbm` library, so `np_application` resolved 18 `np_pbm_hal_*` symbols to plausible answers (an I2C ACK on socket 0, a RAM register file, `NP_PBM_OK` from the safety-MCU enable). They are now `NP_PLATFORM_TRAP()` traps in `np_platform_stub.c`, and the double builds only into the two host tests that use it. Falsified both ways: re-adding the file fails the link on 18 duplicate definitions, and a constant of 118 fails the census. **Census defect fixed:** the constant is read at configure time, but the header was not a configure dependency, so an incremental build asserted a stale value. — Rev 32 (2026-09-27) — **`OI-SWCI-14` CLOSED (new §6.14).** Its second half is built as an **executed-line floor**, not a case count, because the 55 suites share no reporting form. `scripts/check-host-test-floors.ts` runs each host-test target alone on a `--coverage` build and counts the distinct in-repo lines it executed. `ci/host-test-floors.txt` holds a measured floor for every target. The check runs **on every relevant PR**, as extra steps inside the two required host-test jobs (Class C in `safety-mcu-ci.yml`, Class B in `firmware-cross-build.yml`), so no ruleset change is needed. It also runs for all 55 targets weekly in `build-all.yml`. Correspondence E now also requires a floor for every partition entry. Falsified on `np_thermal_interlock_tests`: removing one of its six cases took it from 138 to 126 lines and failed the check. **Glob note resolved:** `firmware/cmake/np_platform_census.cmake`, a third file there that no relevance list named, is added by name to the Class B list. — Rev 31 (2026-09-27) — **`OI-SWCI-22` and `OI-SWCI-36` CLOSED (§6.13.5).** Steve applied §6.13.3 through the ruleset UI, before this PR merged, as the runbook orders. The rules in force on `main` are now `deletion`, `non_fast_forward`, `pull_request` (0 approvals) and `required_status_checks`. The manifest comparison is empty, and the admin bypass reads `bypass_mode: "pull_request"`. The UI also set a parameter the runbook did not name, `require_extra_approval_for_unattributed_changes: true`. It is recorded as observed, and its effect is not yet known. No code or workflow changes. — Rev 30 (2026-09-27) — **OI-SWCI-22 and OI-SWCI-36 decided; one ruleset session applies both (new §6.13).** **OI-SWCI-22:** the `Safety` ruleset gains a `pull_request` rule with zero required approvals, and its one bypass actor moves from `bypass_mode: always` to `pull_request`. **§6.10's recommendation was incomplete.** It kept the bypass as it was, and under `always` a direct push by an admin, the one actor that pushes to `main`, bypasses a `pull_request` rule too. The rule would have closed the direct-push path for everyone except the person who uses it. The last 300 commits on `main` all arrived through PRs, so the rule changes no one's working practice. **OI-SWCI-36:** the Class C cross-build job is renamed `Cross-build and link (STM32G071, Cortex-M0+, Class C)` in `safety-mcu-ci.yml` and in `ci/required-checks.txt`. Correspondence C was falsified on a manifest-only revert. The runbook orders the ruleset edit **before** the merge, so a mismatched window blocks PRs and never un-gates one. Both items stay open until Steve applies §6.13.3 and the checks in §6.13.4 pass. — Rev 29 (2026-09-27) — **§6.12.4 step 4 observed on PR #482.** On #482, a docs-only PR, all eight required contexts reached a terminal state by 18:31:41 UTC. `CMake host tests (Class B, ASan + UBSan)` was `skipped` and the two scope jobs were `success`. The PR merged at 18:33:00 with nothing required still pending or red. Rev 28 had recorded the step as not yet observed. No code or workflow changes. — Rev 28 (2026-09-27) — **`OI-SWCI-50` CLOSED (§6.12.4).** Steve added `CMake host tests (Class B, ASan + UBSan)` to the `Safety` ruleset after #480 merged. The ruleset now requires eight contexts. The manifest comparison was run twice, by Steve and independently here against the public `GET /repos/{owner}/{repo}/rules/branches/main` endpoint. Both came back empty, and all eight contexts are bound to GitHub Actions (`integration_id: 15368`). No code or workflow changes. — Rev 27 (2026-09-27) — **`CMake host tests (Class B, ASan + UBSan)` becomes a required context (new §6.12, `OI-SWCI-50` decided).** The precondition §7 recommended is met: the leg's first Linux gcc runs were green, on PR #478's head (run [36338935894](https://github.com/stevehickman/NeuroPulse/actions/runs/36338935894)) and on `main` at `9a55773` (run [36339258047](https://github.com/stevehickman/NeuroPulse/actions/runs/36339258047)), 44/44 under both sanitizers with UB fatal, canaries tripped and every binary instrumented. The in-repo half is done in one change: the context is added to `ci/required-checks.txt` and the job carries the in-file warning, and correspondence C was falsified in both directions. **The ruleset half is Steve's admin action (§6.12.3) and has not been taken, so `OI-SWCI-50` stays open until it is and the read-only diff is empty.** No firmware changes. — Rev 26 (2026-09-27) — **A sanitized Class B host-test leg (new §6.11, `NP-SOUP-LFS-001` `OI-LFS-13`).** `CMake host tests (Class B, ASan + UBSan)` runs the Class B selection with UB made fatal, behind two canaries that must abort and a check that all 44 selected binaries are instrumented, each falsified locally. It is not yet required: **`OI-SWCI-50` raised** for that ruleset decision. Rev 25 (2026-09-26) — **The bootloader verifies the bytes it executes, and its Ed25519 could never have verified anything** (new §4.15, GitHub #447). **OI-SWCI-15 CLOSED:** `load_and_jump()` now hashes the staged OCRAM copy and re-authenticates the header it re-read (`np_app_image_verify_staged()`), then invalidates the I-cache (`ICIALLU`) before the jump. Writing the first positive test found that **the bootloader's self-contained Ed25519 rejected every valid signature**: `ge_scalarmult_base()` overwrote its base point and `ge_p3_tobytes()` multiplied by Z^((p−5)/8) instead of inverting Z. A device built from it would have refused every signed image and fallen to DFU. It is replaced by the vendored Monocypher 4.0.2 the safety MCU already uses, behind a small-order-key guard. **OI-SWCI-16 CLOSED by audit:** the bootloader holds no secret, and its `memset` calls are padding, not scrubs. **OI-SWCI-05 CLOSED:** `firmware/hrv_biofeedback` gets its first host target, `np_hrv_session_tests` (Class B 38 → 39, total 49 → 50), because a host test was the only way to see two HRV defects (`NP-FW-HRV-001` Rev 2, OI-HRV-05). — Rev 24 (2026-09-26) — **CI pipeline hardening (GitHub #446), new §6.10. Eight open items closed: OI-SWCI-11, -13, -23, -24, -25, -26, -37 and -44.** The shared defect was one fact written in several places, with nothing comparing the copies. The fix adds three correspondences to `scripts/check-ci-scope.ts`, which already parses every workflow. **C** checks the seven required status-check contexts in the new `ci/required-checks.txt` against job names, so a rename or an added matrix fails the PR instead of silently deadlocking or un-gating `main`. **D** fails a relevance list that does not cover its own workflow; `web-ci.yml` now lists itself. **E** checks the new `ci/host-test-partition.txt` (11 C + 38 B, by name) against `add_test()`, against all three copies of `NP_SAFETY_TESTS`, and against every count copy. `build-all.yml` also diffs it by name against `ctest -N`. Each was mutation-tested on the real tree, and self-test coverage goes from 21 to 45 cases. OI-SWCI-11 was closed on a measurement: the whole host suite takes about 10 s. `NP_SCRATCH_SRAM_*` is deleted. **OI-SWCI-10, -14 (second half), -22, -36 and -43 stay open, with updated rows.** No ruleset was changed. — Rev 23 (2026-09-25) — **OI-SWCI-49 raised:** the new safety-MCU IWDG's 1,000 ms timeout is provisional until the main loop's WCET is measured on silicon. — **OI-SWCI-27 widened from pull-up *value* to pull-up value *and supply domain* (GitHub #437).** `NP-RISK-004` §2.2, adopted, found that a buffer inverts the active-low enable pins downstream. If the pull-up rail is lost while that buffer stays powered, the line reaches *enabled*. `NP-HW-HUB-001` HUB-REQ-C06 (b) now requires the pull-up and the buffer on one rail, and this item's PCB review checks it. No software changed. — Rev 22 (2026-09-23) — **A push to a feature branch is scoped against the default branch, not `before` (§6.7.3 addendum).** A "merge main into branch" push was diffed from the branch's previous tip to the merge, which is everything `main` gained meanwhile: docs-only [#408](https://github.com/stevehickman/NeuroPulse/pull/408)'s merge push ran the full web build because `main` had touched `scripts/sync-locales.ts`, while its `pull_request` run skipped. Base selection moves out of four inline copies (`web-ci`, `firmware-cross-build`, `safety-mcu-ci`, `tooling-ci`) into `scripts/ci-changed-scope.sh --diff-base`, whose `--self-test` now builds a real merge-from-main history. `codeql.yml` is unaffected: it scopes `pull_request` only. Prior: Rev 21 (2026-09-22) — **`codeql.yml` is scoped per language on pull requests (new §5.6).** It was the one PR-triggered workflow with no relevance list, so a docs-only PR ran all seven `Analyze (…)` legs, the Swift leg ~10 minutes on macOS. A `CodeQL scope` job now resolves one list per CodeQL language with `scripts/ci-changed-scope.sh` and emits the analysis matrix; a language whose list the change does not touch gets no job at all. **`push` to `main` and the weekly `schedule` are never scoped** — they are the baseline PR alerts are compared against. None of the `Analyze (…)` contexts is required (OI-SWCI-04 left them out), and the dynamic-matrix shape keeps that decision open rather than foreclosing it. `scripts/check-ci-scope.ts` and `check-gate-coverage.ts` pass unchanged. Prior: Rev 20 (2026-09-14) — **`ios-ci.yml` generates the Xcode project instead of building a committed one (GitHub Issue #189), and the generator ordering that makes that safe is now stated in three places.** The iOS workflow gains `brew install xcodegen` and a `xcodegen generate` step, matching `watchos-ci.yml`; `app/ios/NeurOne.xcodeproj` is untracked and git-ignored, so the `paths:`-filtered iOS job now builds from `app/ios/project.yml` alone and a spec edit can no longer produce a green run against a stale project. **The ordering is load-bearing and is the opposite of what Issue #189's implementation note assumed.** XcodeGen builds the project from what is on disk when it runs, so `xcodegen generate` must come AFTER the existing `bun scripts/sync-locales.ts` step, not before it: generated against a checkout without `Localizable.xcstrings`, it emits a project with no Resources entry for the catalogue — Rev 17's raw-key failure, reached by a second route — and with `knownRegions` collapsed from eleven locales to `en` + `Base`, because XcodeGen reads the project's known regions out of the catalogue file itself (`SourceGenerator.knownRegions`). Neither absence fails a build. `optional: true` does not rescue it, since XcodeGen creates no file reference for a missing optional path. The order is therefore enforced by the workflow step order, restated in `sync-locales.ts`, and made independent of the caller by `options.preGenCommand` in the spec, which runs the same generator before generation and aborts it if `bun` is absent. **One pre-existing drift was found and closed in the same change** — the bundled `protocols/predefined` folder reference lived only in the hand-edited `.pbxproj` (PR #285), so regenerating would have dropped the app's whole protocol library — which is the §5.0.2 shape again: a tracked generated file that had quietly become the only home of a fact. **Not verified here:** no macOS runner is available to this change, so the first `ios-ci` run on the PR is the check that the generated project builds and tests green. Prior: Rev 19 (2026-09-09) — **phase 11; OI-SWCI-45 CLOSED: the L1 D-cache stays OFF, and the cache state is now stated once, checked at boot, and asserted against the image.** New **§4.14**. (1) **The wrong claim was inherited, and there were five of it.** `system_MIMXRT1062.c` line 125 reads *"Enable instruction and data caches"* above code that enables one, with no `__DCACHE_PRESENT` branch in the file — the likely origin of §4.8.5, §4.10.6, OI-SWCI-42 and `app_imxrt1062.ld`'s `.bss` rationale, which was still uncorrected when the item was raised and is corrected here. Verified on the artifact: `SystemInit` touches `SCB->CCR` (`orr #0x20000`, the **IC** bit) and `ICIALLU`, and **no D-cache maintenance register in `+0x25C..+0x274` is written anywhere in the image**. The divergence lives in byte-exact SOUP, so the fix is a comparator, not another correction. (2) **The decision is OFF, with its four preconditions named.** MPU region attributes (nothing configures the MPU, so the ARMv7-M default map makes all of OCRAM2 **write-back write-allocate**); cache maintenance around every DMA buffer (there is none, because there is no DMA — 94 traps, and the bootloader's eMMC driver is PIO); the staging handover, which is **already OI-SWCI-15**, open since 2026-08-09 asking for exactly this clean/invalidate and never once named alongside OI-SWCI-45 — 24 rows apart in the same table; and a board. (3) **The value shrank the day before the item was raised.** TCM does not go through L1, so §4.12's move put `ucHeap` — every task stack — outside this decision entirely. What is left is 105,820 B of OCRAM2 data (`.bss` 88,404 + `.rodata` 17,416), **58.6 % of the `.bss` half being one unprofiled buffer**, against 20,480 B of already-identifiable DMA-facing buffers that would inherit write-back write-allocate. (4) **The state is now checkable.** `np_app_cache.h` states it once; `np_app_cache_assert_state()` reads `SCB->CCR` as the first statement of `main()` and halts into the safety-MCU cutoff on either mismatch — a check, not a configuration step, because the ROM, the bootloader's staging copy and `Reset_Handler` all ran before it. 28 bytes of code. (5) **A second record defect.** §4.12.4's "the startup cannot be taught about a second bss-class region" is wrong: `__STARTUP_INITIALIZE_NONCACHEDATA` is a switch the same file already tests for. It is still not `.dtcm_bss`'s mechanism — it initialises the `NonCacheable` section and copies an init image `.dtcm_bss` has none of — and it names the migration path the D-cache decision would take. (6) **One regression only CI catches.** Adding `SCB_EnableDCache()` to the image passes the host suite **34/34**; the new image census fails it, having measured 1 `DCISW` write. The census carries two positive controls so a codegen change blinds it loudly rather than reporting a clean image it can no longer read. New Class B host test `np_app_cache_agreement_tests` (Class B 26 → 27, total 33 → 34, re-derived by enumerating `ctest`). New open item: **OI-SWCI-47** (CLAUDE.md §4.1's "~1.1% CPU at full load", which no measurement supports and `NP-FEAS-FNIRS-001` already leans on).

> **This revision was authored as Rev 17 / §4.13 and renumbered to Rev 19 / §4.14 across two
> rebases — the SEVENTH instance, the third running, and the fourth to collide on a section number
> as well as a revision.** PR #319 (the locale-file change) took Rev 17 while this branch was open;
> PR #322 (external SDRAM, OI-SWCI-46) then took **Rev 18 *and* `### 4.13`** — the sibling item
> phase 10 raised alongside this one, landing three days later from a branch opened at the same
> commit. Nothing in either change moved; only the numbers did. **A citation of "§4.13" concerning
> external SDRAM, `.lpsdr4` or OI-SWCI-46 means #322's section, which is where it still is; the L1
> cache decision and OI-SWCI-45 are §4.14.** The two changes are independent and touch one file in
> common — `app_imxrt1062.ld`, #322 in the `.lpsdr4` and `.bss` placement, §4.14 in the one sentence
> of the `.bss` rationale that described a D-cache — and both hold on the merged tree. The mechanism
> is unchanged from every note below: a branch numbers its revision and its section when authored,
> and nothing compares either against `main` until the rebase.

Rev 18 (2026-09-08) — **OI-SWCI-46 CLOSED: there is no external SDRAM, and the demand that named it is deleted rather than the supply built.** New **§4.13**. (1) **Establishing SDRAM was not available and would not have been firmware's call.** No SDRAM appears in any BOM (`NP-COST-001` has no memory line), and there is no schematic, pinout or timing set — SEMC initialisation needs a specific part's row/column/bank counts, CAS latency, `tRP`/`tRAS`/`tRFC`/`tRC`/`tXSR`/`tWR` and refresh interval, so writing it now would be inventing register values for silicon nobody has run, the trade `firmware/vendor/mcux_sdk/VERSION` already refuses on the clock sequence. Selecting the part is a hardware decision with BOM, layout, EMF and §4.5 power consequences. (2) **The name does not match anything this processor can talk to.** Checked against the vendored device layer: `MIMXRT1062.h` declares exactly one external-memory controller, SEMC, and no DDR/LPDDR controller peripheral at all; SEMC's SDRAM interface is single-data-rate over an 8- or 16-bit port (`SEMC_SDRAMCR0_PS`). So "LPSDR4" in CLAUDE.md §4.1 is either low-power SDR SDRAM or a memory this part cannot interface — raised as **OI-SWCI-47**, not resolved here, because §4 is locked and this is a hardware-specification question. (3) **The whole demand fits on-chip several times over, and that is what decides it.** `s_source_power` (9,788 B) plus the weight matrix `np_hd_config.h` sizes (205,548 B) is 215,336 B, against a measured 312,716 B free in the staging region and ~439 KB of unallocated established DTCM. A 32 MB part would have carried 0.64 % of itself. `s_source_power` becomes an ordinary static in `.bss` — **not** DTCM, because §4.12.3's rule stands and only `ucHeap` can be argued without a profiler. (4) **A correctness fix came free.** The orphaned `.lpsdr4` fell outside both spans the startup touches, so the array would have held stale DTCM; in `.bss` it is inside the one span `__STARTUP_CLEAR_BSS` clears — verified on the artifact, `s_source_power` at `0x20263f7c`. (5) **The gate gets the timing it could not have before.** §4.12.2 deliberately omitted `KEEP()`, correctly, but the cost was that the ASSERT could only fire once a `.lpsdr4` buffer became *reachable* — the exact condition that hid the original defect. With the section empty at source, `KEEP()` is free: measured on the normal build with an unreachable 64-byte `.lpsdr4` object, §4.12.2's script **links green** and §4.13's **fails the link**. `np_app_link_agreement_tests` gained a check on the `KEEP()` itself, mutation-tested. (6) **Three more comments described a placement the compiler was never asked for** — `g_proto_buf`, the parsed session descriptor and the parsed command all said "LPSDR4 RAM" while being ordinary statics in `.bss`; §4.12.1's own census had measured `g_proto_buf` there at 6,144 B in the same document that repeated the claim. The cheap variety of §4.8's shape: free to be wrong because nothing acted on them. (7) **The image does not change** — `s_source_power` is unreachable and was gc-dropped before and after, every section byte-identical — which is precisely why the gate, not the artifact, is the deliverable. Host suite 33/33. New open item: **OI-SWCI-47** (CLAUDE.md §4.1's 32 MB "LPSDR4": no part, no BOM line, and a name that may denote a controller this processor does not have). Prior: Rev 17 (2026-09-08) — **the iOS String Catalog is no longer committed, so §5.0.2's fourth-instance scope entry is removed and `sync-locales.ts --check` is retired for `--verify-untracked`** (CLAUDE.md §17 Rev 41); `ios-ci`, `android-ci` and both compiled CodeQL legs gain a bun setup step, and the two `paths:`-filtered workflows gain `locales/**`. Prior: Rev 16 (2026-09-03) — **phase 10; OI-SWCI-42 CLOSED: `ucHeap` is in DTCM, and three figures the item rested on were wrong.** New **§4.12**. (1) **Re-measuring the record before acting on it found three defects in it.** The "162,436 B static footprint" carried verbatim through §4.8.5, §4.10.6 and the item is `.data` + `.bss` + the **8 KiB MSP stack** — Berkeley-format `arm-none-eabi-size` folds allocated `NOLOAD` sections into its `bss` column, and the stack is already placed separately by the linker script, so it was counted twice; the real figure is **154,244 B**. Two of the four named largest `.bss` contributors, `np_module_map`'s `s_map` and `s_nvram_scratch` (44,948 B), are **in no image** — `--gc-sections` drops them, at phase 8 and now, verified by building `100a410`; the census was taken over objects rather than the artifact. And the cost it records names an **L1 D-cache that is never enabled** — `SystemInit()` enables the I-cache only, so OCRAM2 access is *uncached* and the recorded cost was an understatement. `firmware/vendor/cmsis_core/VERSION` already said so in as many words: §4.8's "two statements in the tree, contradicting each other, compared by nothing", for the fourth time. The conclusion phase 8 drew survives — `.bss` in a 128 KiB DTCM overflows by a measured 31,384 B — but its arithmetic attributed that to the wrong sections. (2) **The choice was never all-or-nothing.** DTCM held 308 bytes of application data; 130,764 B of the 131,072 that exist under the DEFAULT eFuse partition were unallocated while 153,940 B of `.bss` sat in OCRAM2. **`ucHeap` (65,536 B) moves to a new `.dtcm_bss`**, leaving `.bss` at 88,404 B (−42.6 %). It is the one buffer whose placement can be argued without a profiler on an image that cannot be profiled: every FreeRTOS task stack is cut from it, which is a property of the calling convention, not a hypothesis about a workload. (3) **It needs nothing from OI-SWCI-39, and that is what answers §4.10.6 rather than overriding it.** 65,848 B of `.data` + `ucHeap` fit the 128 KiB the default partition provides with 65,224 B spare, asserted as `NP_DTCM_GUARANTEED_SIZE`; and §4.10.6's corruption-vs-fault objection does not reach it, because the MSP stack pinned at `0x20080000` already faults in `Reset_Handler` under a failed partition, upstream of every DTCM resident. The other 88,404 B stays in OCRAM2 for §4.10.6's reason. (4) **The startup zeroes exactly one span**, and the vendored file is byte-exact — so `.dtcm_bss` is zeroed by `np_app_dtcm_bss_clear()` as the first statement of `main()`, which is checkably the earliest C code in the image. Heap ownership moves via `configAPPLICATION_ALLOCATED_HEAP`, the mechanism heap_4's own comment says exists for this, so `firmware/vendor/freertos/` stays byte-exact too. (5) **`.lpsdr4` named a region that does not exist.** `np_hd_session.c` said the name "names a region in the ARM linker script"; none declared it, no SDRAM region or `0x80000000` address exists in the tree, and nothing configures the SEMC. Measured with `--gc-sections` off, `ld` orphan-placed it at VMA `0x20000554` — **inside DTCM** — with an LMA nothing copies from and no zeroing. The link now refuses (`ASSERT(SIZEOF(.lpsdr4) == 0)`) instead of mis-placing: **OI-SWCI-46**. (6) **One regression only the artifact can catch.** Reverting `configAPPLICATION_ALLOCATED_HEAP` to `0` fails nothing — heap_4 quietly supplies its own `ucHeap` in `.bss`, the link is green, every `ASSERT` passes and the host suite passes 33/33 — so the new CI step asserts against the **image** that `ucHeap` is inside `.dtcm_bss` and that `.dtcm_bss` is exactly 65,536 B, and prints the DTCM/OCRAM2 split. Every check here was mutation-tested. (7) **A measurement artifact caught before it was published.** The first before/after table had `.text` *shrinking by 496 B* for a change that only adds a function. `configASSERT` embeds `__FILE__`, the baseline had been built in a scratchpad worktree whose path is 39 characters longer than the repository's, and eight files' merged `.rodata` literals carried the difference — the build directory was being measured, not the change. §4.12.1's Berkeley-`size` error in a second costume, and it yields a rule: **an image comparison is valid only between builds made at the same absolute path** (§4.12.5). New open items: **OI-SWCI-45** (the D-cache is never enabled), **OI-SWCI-46** (no external SDRAM is established).

> **This revision was authored as Rev 17 and renumbered to Rev 18 on rebase — the SIXTH instance,
> and the second running.** PR #319 (the locale-file change) landed on `main` while this branch was
> open and took **Rev 17**. Only the revision number collided this time: `main`'s highest section is
> still `### 4.12`, so **§4.13 is this branch's and needs no renumbering** — unlike #312 below, which
> took a section number too. A citation of "Rev 17" concerning the iOS String Catalog or
> `sync-locales.ts` means #319's revision; external SDRAM and OI-SWCI-46 are **Rev 18 / §4.13**. The
> mechanism is the one the note below records and is unchanged: a branch numbers its revision when
> authored, and nothing compares it against `main` until the rebase.

> **This revision was authored as Rev 15 / §4.11 and renumbered to Rev 16 / §4.12 on rebase.**
> PR #312 (OI-SWCI-41, the SW-02 core clock) landed on `main` while this branch was open and took
> both — the revision number *and* `### 4.11`. Nothing in either change moved; only the numbers
> did. **A citation of "§4.11" concerning the core clock, `np_platform_clock_init()` or
> OI-SWCI-41 means #312's section, which is where it still is; DTCM residency and OI-SWCI-42 are
> §4.12.** This is the **fifth** instance of the pattern the notes below record, and the third
> running collision on a section number rather than only a revision — the mechanism is unchanged
> (a branch numbers its section and revision when authored, and nothing compares either against
> `main` until the rebase), which is why it is recorded rather than quietly resolved. The two
> changes are independent and meet only in bookkeeping and in one file: §4.11 adds the clock seam
> and its check to `main()`, §4.12 adds the `.dtcm_bss` clear to the same function. Both hold on
> the merged tree, and the ordering between them is a decision — the clear runs first, because it
> finishes the startup's memory initialisation and every later line, the clock driver included, is
> entitled to assume statics read as zero (`np_app_main.c` says so at the call site).

Rev 15 (2026-09-02) — **OI-SWCI-41 is PARTIALLY CLOSED: the SW-02 core clock is verified against the CCM before the scheduler starts, and §4.11 is the new record.** §4.8.5 recorded the missing board clock configuration as prose and left it there. That was wrong on two counts. (1) It was **the one missing driver the §4.8.4 census did not count** — uncounted only because the startup path calls it rather than a module, which is the gap-counting layer measuring around its own blind spot. `np_platform_clock_init()` is now the 94th seam and the **first platform call the image makes**, ahead of `np_hal_get_device_session_count()`. (2) More seriously, **nothing would have caught a clock that was configured wrong rather than not at all.** `configSYSTICK_CLOCK_HZ` is `configCPU_CLOCK_HZ` in the ARM_CM7 port, so every FreeRTOS interval in the image is denominated in that one number; a core clock that is not 600 MHz does not fault, it rescales all of them uniformly — and at the SDK's own `DEFAULT_SYSTEM_CLOCK` (528 MHz, a figure already in the tree and already disagreeing) the 200 ms safety heartbeat becomes **227 ms, still well inside the 1.5 s watchdog**, so the one independent Class C safeguard that watches that interval does not fire. A failure the existing safeguards cannot see needs its own check. `main()` now calls the seam, then the vendored `SystemCoreClockUpdate()` — which recomputes the frequency from the CCM and CCM_ANALOG dividers as they actually stand — and halts into the safety-MCU cutoff path unless both agree with `configCPU_CLOCK_HZ`. **This needed no board**, which is why it could be written now; what still needs one is the configuration step it checks, and that half of OI-SWCI-41 stays open. New Class B host test `np_app_clock_agreement_tests` (Class B count 24 → 25) pins both constants, computes the mis-timing table, and probes the boot path. **Its first version was a defect of exactly the kind this document collects:** a plain `strstr()` over `np_app_main.c` that passed against a boot path with the check deleted, because the file *explains* the check at length and every token was sitting in the prose — `np_bootloader_app_image_tests`' finding a second time, fixed the same way (strip comments and string literals first) and found only by mutating the file it reads. Measured against this change's parent commit — §4.9's — built with the same compiler (§4.11.3; §4.8's published figures came from CI's pinned toolchain, and a cross-toolchain delta would have charged ~500 B of code generation to this change): census 93 → 94, `.text` 48,443 → 49,092 B, `.bin` 48,752 → 49,404 B, `.bss` unchanged, 0 unresolved symbols, 0 warnings, `__isr_vector` still `0x20210000`. **Found in passing:** `build-all.yml`'s `NP_TOTAL_TEST_COUNT` had been 30 against a real 31 since phase 8 — the three authoritative counts contradicted each other, undetected only because that guard runs on Mondays and phase 8 landed on a Tuesday (§4.11.5). Corrected to 32 / 7 / 25. **On the rebase onto §4.9 (§4.11.6):** `np_app_main.c` is the first caller of a platform seam outside `hub_control`, so §4.9's `check-platform-seam-decls.ts` gained `firmware/application` as a third contract — without it the property that gate exists to hold would not have covered the newest caller. Two corrections came with it: the self-test wrote fixture files by contract *index*, so a third contract got an empty tree and the gate correctly failed it; and the summary line summed seams per contract, reporting **153 for 89** once two contracts shared one header — a population probe overstating its own population. `check-ci-scope.ts` then caught the matching relevance list, which is the first time that guard has caught a drift introduced by a change other than the one that created it.

> **This revision was authored as Rev 13 / §4.9, renumbered to Rev 14 / §4.10, and renumbered again to
> Rev 15 / §4.11.** Two PRs landed on `main` while this branch was open and took the numbers in turn:
> #310 (OI-SWCI-40) took Rev 13 and `### 4.9`, then phase 9 (#311, OI-SWCI-39) took Rev 14 and
> `### 4.10`. Nothing in any of the three changes moved; only the numbers did. **A citation of
> "§4.11" concerning the core clock, `np_platform_clock_init()` or OI-SWCI-41 means this section**;
> §4.10 is the FlexRAM partition and §4.9 the seam declarations. Phase 9's note below already records
> the pattern and its cost — this is the fourth instance, and the second on a section number. The
> three changes are independent and meet only in bookkeeping: §4.9 compares the platform contract
> against its callers, §4.10 establishes the memory map, and this one adds a seam to the contract and
> verifies the clock. All three hold on the merged tree, and the figures in §4.11.3 were re-measured
> against it.

Rev 14 (2026-09-02) — **phase 9; OI-SWCI-39 CLOSED: the i.MX RT1062 FlexRAM partition is a NeurOne decision, established in code, and checked in three places against the two linker scripts that depend on it.** New **§4.10**. (1) **The finding was not the one the item recorded.** OI-SWCI-39 said the bootloader script's 512 KiB OCRAM and the MCUX script's 768 KiB "do not agree". They never described the same memory: `0x20200000` is the **dedicated OCRAM2 array**, 512 KiB, not part of FlexRAM; the FlexRAM OCRAM aperture begins where it ends, at `0x20280000`; and the SDK's 768 KiB is the composite of the two under the **default eFuse** split (512 + 256). So there was no contradiction to resolve — the real defect is the one the item named second and buried: **both scripts asserted a partition nothing had chosen.** (2) **The partition is derived, not preferred: ITCM 0 banks · DTCM 16 banks (512 KiB) · FlexRAM OCRAM 0 banks.** Only three regions can consume banks and two of them have no section in either linker script — the bootloader executes from OCRAM2 where the ROM put it and the application executes in place from the OCRAM2 staging area, so neither has any `.text` in ITCM, and nothing addresses `0x20280000`. DTCM is the only claimant, so it takes all sixteen. Leaving banks unassigned would shrink the device's RAM to fit today's bring-up image, which is the reasoning §4.8.5 rejected when it declined to shrink `configTOTAL_HEAP_SIZE`. (3) **A consequence that closes the item's own complaint:** with zero FlexRAM OCRAM banks, OCRAM2 is the only OCRAM, so the bootloader script's 512 KiB stops being "conservative and therefore currently right" and becomes exact by construction. (4) **`firmware/bootloader/src/np_flexram.c`, called first in `Bootloader_Reset()`** — before the watchdog disable, so "no code runs before the memory map is established" is checkable by looking at the top of the function rather than arguable about every statement. It is safe to reassign banks from running code for a reason that is a *property of the linker script* rather than a promise: `bootloader_imxrt1062.ld` declares exactly one memory region and it is OCRAM2, so no section of the bootloader's can be in a bank the call reassigns. (5) **The module is split the way `np_app_image.c` is.** Two pure functions compute the GPR17 bank-config word and the GPR14 window codes and are checked by a new host suite against hand-worked oracles; the three register stores are compiled out on a host rather than replaced by a fake register file, because a fake would let the suite pass while the real layout was wrong. **The three GPR fields it writes are not in the vendored MCUX 2.16.0 header at all** — `MIMXRT1062.h` defines two GPR16 fields and no `CM7_CFG*TCMSZ` — so they are transcribed from IMXRT1060RM, corroborated against shipping RT1062 firmware, and the transcription is itself asserted. (6) **One fact, four declarations, and disagreement now fails a test rather than a device** — `np_config.h`, both linker scripts, and the linked artifact. `np_app_link_agreement_tests` gained five cases (it now includes `np_config.h` rather than parsing it); the bootloader link gained three `ASSERT`s; and the CI legs assert on the ARTIFACTS that `np_flexram_apply_partition` survived `--gc-sections` and that `__StackTop` sits at the top of the DTCM the partition establishes. Every one was mutation-tested before commit. (7) **`.bss` did NOT move into the new DTCM, and that is the deliberate half.** §4.8.5's stated blocker is gone and 162,436 B would now fit 524,288 B three times over — but DTCM exists only if three untested register writes do what the RM says, and with `.bss` there a partition that failed to take effect would take `ucHeap`, every task stack and every static buffer with it. **OI-SWCI-42 is re-scoped, not closed:** what gates it is now one bench confirmation, not a decision nobody has made. (8) **Two findings raised in passing.** `build-all.yml`'s `NP_TOTAL_TEST_COUNT` read 30 against a real total of 31 — phase 8 updated two of the three copies — so the weekly backstop's partition assertion had been failing, unseen, since 2026-09-01: OI-SWCI-37's shape, invisible for OI-SWCI-10's reason. Fixed here (7 + 25 = 32). And `np_config.h`'s `NP_SCRATCH_SRAM_BASE`/`_SIZE` describe a 64 KiB OCRAM window that overlaps `.app_staging` and the bootloader stack; they are referenced by nothing and are recorded as **OI-SWCI-44** rather than deleted in a phase about a different map.

> **This revision was authored as Rev 13 with its new section numbered §4.9, and was renumbered to
> **Rev 14 / §4.10** on rebase.** PR #310 landed on `main` while this branch was open and took both —
> the revision number *and* `### 4.9`, for an unrelated item (OI-SWCI-40, the SW-02 seam
> declarations). Neither number is shared. **This is the third time and the first collision on a
> section number rather than only a revision:** NP-DHF-001 §9 records PRs #272 and #273 both issuing
> a Rev 29, Rev 11 records the same for #307/#308, and the mechanism is identical each time — a
> branch numbers its section and its revision when it is authored, and nothing compares that number
> against `main` until the rebase. Recorded rather than quietly resolved, because it is now a
> pattern with a cost: **any citation of "NP-SW-CI-001 §4.9" written on this branch before
> 2026-09-02 21:20 UTC, and any citing OI-SWCI-39 or the FlexRAM partition, means §4.10.** A
> citation of §4.9 concerning the platform seam declarations means #310's.

Rev 17 (2026-09-08) — **§5.0.2's fourth instance is superseded by the change that removed its subject: the iOS String Catalog is no longer a committed file.** CLAUDE.md §17 Rev 41 makes `locales/*.json` the single committed copy of every user-facing string and turns the String Catalog, the web locale copies and `res/values*/strings.xml` into build outputs. Consequences for this plan: the `app/ios/NeurOne/Localizable.xcstrings` entry is removed from `web-ci.yml`'s relevance list (`--check-tree` requires each pattern to match a tracked path, and it no longer does); `sync-locales.ts --check` is replaced by `--verify-untracked`; and `ios-ci.yml`, `android-ci.yml` and both compiled CodeQL legs gain a bun setup step plus, for the two `paths:`-filtered workflows, `locales/**` and `scripts/sync-locales.ts` — without which a canonical edit would run neither. A correction note is appended in place at §5.0.2 rather than rewriting the Rev 10 record. `scripts/check-ci-scope.ts` passes unchanged.

Rev 13 (2026-09-02) — **OI-SWCI-40 is CLOSED: the SW-02 platform contract is now single-sourced against the CALLER, not just the definition, and `scripts/check-platform-seam-decls.ts` keeps it that way for both SW items.** §4.8.4 left `np_sw02_platform_hal.h` compared against `firmware/platform/`'s traps but not against the eleven `.c` files that call them, each of which carried its own `extern`. New **§4.9**: 59 declarations deleted across 11 translation units, replaced by an include of the header that already declared the symbol; three host-test files that *define* doubles include it too, so drift is a compile error in **both** directions — the half §4.4.1 records as why a header beat a shared test-double TU. **The item's count was wrong and the correction is a measurement:** the parsed census finds **56 distinct seams across 59 declaration sites in 11 files**, not 62 across twelve; 7 of the 63 have no caller in `hub_control` at all. Phase 8's figures are left standing with a pointer, as §4's measured-results table is. **A census over all 56 found zero pre-existing disagreements** — nothing had drifted yet, the same result §4.4.1 got on SW-01, and the same reason to do it before a driver exists. **What it would have cost is measured, not argued:** on the pre-change tree, declaring `np_mod_eeg_hal_read_impedance()` as returning `int` where the definition returns `float` built rc=0 **and linked rc=0**, in an image CI gates on zero unresolved symbols — C has no mangling and the declarations were in different translation units, so nothing was in a position to object. **The image is byte-for-byte what phase 8 measured** (0 unresolved, `.bin` 48,208 B, `__isr_vector` at `0x20210000`, census 93/0, 0 warnings) and host suites are 31/31 — the expected result, and the point of reporting it, since this change moves declarations and nothing else. All 11 changed TUs were cross-compiled, not just the 3 the host suites reach. **Demonstrated by holding a mutation constant across the change:** a test double whose parameter type disagrees built rc=0, 0 warnings and passed 1/1 before, and is `error: conflicting types` after; the caller-side `float`→`int` drift compiled *and linked* before. **Two controls are recorded because they do NOT discriminate** — a dropped argument and a pointer-for-scalar were caught before too, a local `extern` being still a prototype — and **M5 is a negative result stated as one**: a widened return type is caught at the definition site and in none of the three calling modules, `-Wconversion` being off, exactly the limit §4.4.1 recorded. **Two things surfaced by the deletion rather than sought:** `np_led_state_t` was still defined in `np_hub_control_main.c` after §4.8.4 moved it to the header, because nothing compared them; and OI-CVNS-HUB-09's start/poll contract prose sat beside one of three callers, so it moved to the declaration. The new gate covers **both** contracts — 63 SW-02 seams and the 25 SW-01 seams whose zero has been asserted only in prose since 2026-08-10 — 88 seams over 39 TUs, with the names **parsed from the headers at run time and never listed in the checker**, because a restated list is the one-value-two-places shape of Defects C and D inside a checker written to forbid it. Eight self-test cases, both directions, including the two vacuity cases; exit 1 on the pre-change tree with all 59 named, 0 after. New `seam-decls` job in `tooling-ci.yml` on its own relevance list. **A larger family was found and deliberately left:** 84 symbols declared by an `extern` that **no header declares at all** — the `np_mod_*_{init,detect,control,shutdown,telemetry}` registry entry points of 17 drivers, plus `np_ed25519_verify`, which does have one. There is no declaration to compare against, so nothing a build could assert; it is a design question about how the registry publishes modules. **OI-SWCI-43.**

Rev 12 (2026-09-01) — **OI-SWCI-08 is CLOSED: `scripts/check-ci-scope.ts` makes relevance-list drift self-detecting, and §5.0.2 is the new record.** Rev 10 closed the fourth instance of one defect class and ended by admitting the real problem — *"four instances of one class, every one found by a human diffing `CI-Scans` against a relevance list by hand."* Audit-dependence, not any single miss, was the defect. The guard checks **both** correspondences §5.0 rests on. **Axis A:** the `add_subdirectory()` closure of every CMakeLists a PR-triggered job configures — computed for that job's actual `-D` flags, so `NP_BUILD_TESTS` and the cross-compile branch stay distinct module sets, `return()` included — must be in scope for at least one PR-triggered job that builds it. **Axis B:** each gate's declared population must be covered by the relevance list of a PR-triggered job that runs it. Axis B needed a new declaration and that is the substance of the change: `CI-Scans:` is prose, it can say anything, and being unfalsifiable is exactly how it stayed wrong in three files at once — so all eleven gates now also carry **`CI-Scan-Paths:`**, the same population in the two shapes `ci-changed-scope.sh` understands. **`<tree>`** is the limiting case and is checked rather than waived: satisfiable only by a job with **no** relevance gate, which turns §5.0's argument for `section-refs` from a paragraph into a property. **Falsified by construction against the real tree, five mutations, one per shape of miss actually made here** — `add_subdirectory(hextile)` with no list entry (the case OI-SWCI-08 was raised for) → `A: firmware/hextile/** … in scope for NO PR-triggered job`, exit 1; `firmware/hrv_biofeedback/**` deleted from the Class B list → same; `docs/**` removed from `NP_SCOPE_DOCNAMING` (the #306 shape) → `B: scripts/check-doc-filenames.ts declares it scans docs/**, but every PR-triggered job that runs it … is gated by a relevance list that does not cover it`; a relevance gate added to `section-refs` (the OI-SWCI-38 shape) → the same message for `<tree>`; `app/ios/**` removed from `NP_SCOPE_CONSENT` → the same for half a population. Restored: `scanned: 26 PR-triggered job(s) in 10 workflow(s) · 5 cmake configure(s) · 21 build-graph target(s) · 11 gate(s)`, PASS, with the full module-and-population-to-job attribution printed. **Three limits stated rather than buried.** (i) Axis A is a **union** rule — a module must be gated by *some* job that builds it, not by every one: both firmware host-test jobs configure the whole super-project and partition by `ctest`, and §5.0 decided *on purpose* that a `safety_mcu`-only change must not rebuild the bootloader, so a per-job rule would report that decision as a defect and get the guard switched off. (ii) Only PR-triggered workflows count on either side — letting `build-all.yml` satisfy a coverage claim would mean "checked" where the truth is "checked within seven days". (iii) List **minimality** is not checked: over-broad scoping costs runner minutes, under-broad scoping costs coverage silently, and only the second is a correctness question. **One false positive found and fixed while building it, which would have hollowed the guard out:** `tooling-ci.yml`'s `changes` job names gates as test *data* (`assert scope.docnaming.paths true scripts/check-doc-filenames.ts`), a substring match read that as an invocation, and because `changes` is ungated every coverage question about that gate then answered "covered" for free. Invocation is now anchored and a self-test case pins it. **What it still does not check:** it reads `add_subdirectory()`, not `#include`, so `build-all.yml` remains the backstop for undeclared dependency edges (§5.5); and it does not read `EXCLUDE_FROM_ALL`, so the §6.6.1-adjacent gap one layer in stays open. OI-SWCI-26 and OI-SWCI-37 are explicitly **not** closed by this and now say so — the required-check context strings and the three hand-copied `NP_SAFETY_TESTS` regexes are still compared by nothing, though the workflow parser they need now exists. New `ci-scope` job in `tooling-ci.yml`, list = `.github/workflows/** firmware/** scripts/** ci/**` — the four surfaces it reads and nothing else; no `bun install`, no toolchain, no `cmake`.

> **This revision was authored as Rev 11 and renumbered to 12 on rebase.** PR #307 (phase 8) landed on `main` while this branch was open and took Rev 11 — itself a renumbering, from the Rev 10 it was authored as. Nothing in either revision changed; only the numbers did. Phase 8's two new modules, `firmware/application/` and `firmware/platform/`, are the first real exercise of the guard below on a build graph it did not grow up with, and the figures in §5.0.2 are re-measured against the rebased tree rather than carried over.

Rev 11 (2026-09-01) — **phase 8 complete; OI-SWCI-20 and OI-SWCI-21 CLOSED; the SW-02 Class B image links and the CI leg gates the link. OI-SWCI-35 closed in passing.** (1) **The MCUX SDK is vendored** — `firmware/vendor/mcux_sdk/`, MCUX SDK 2.16.0 tag `MCUX_2.16.000`, six files and a licence: the MIMXRT1062 device header, its feature macros, the CPU-macro dispatch header, `system_MIMXRT1062.{h,c}` and the GCC startup. Byte-exact, per-file SHA-256, with the "intentionally NOT vendored" list the FreeRTOS/CMSIS precedents require. **Class B, so §9.3 obligation 5 does not attach** — and that is a reachability claim, stated with the check that makes it observable rather than left as an assumption. `core_cm7.h` and `cachel1_armv7.h` went into the existing `firmware/vendor/cmsis_core/`, not into a second copy: one component, two SW items, and that record was revised to say so. **The SDK's linker scripts are deliberately NOT vendored** — every one of them links for execution in place from FlexSPI NOR at `0x60000000`, and NeurOne stages its application into OCRAM from eMMC, so an SDK script here would be a trap rather than a starting point. (2) **New §4.8 — `np_application` links.** 96 targets, 15 static libraries, **two** ELFs, 0 warnings, **0 unresolved symbols**; `.bin` 48,208 B of the bootloader's 440 KiB reservation (10.7%); `__isr_vector` at `0x20210000` exactly. §4.7's central claim is now retired: "zero unresolved symbols" on the main-firmware leg was **true and vacuous for SW-02**, and it is neither any more. (3) **The link found two defects that no compile could have found, both of them years-old-shaped.** `np_crypto` and `np_ota_state` were compiling as **ARMv4T, ARM ISA, soft-float** — not Cortex-M7, not even Thumb-only — because both deliberately set no CPU flags (they are shared with the Cortex-M0+ build) and `cmake/arm-none-eabi.cmake`, unlike its sibling `stm32g071.cmake`, set no `CMAKE_C_FLAGS_INIT` to supply them. Nothing observed it because no image linked them. And `firmware/hub_control/CMakeLists.txt` had named a consumer, `np_application`, that did not exist — while `firmware/CMakeLists.txt` called `np_hub_control` "the top-level application target". Both statements were in the tree, they contradicted each other, and neither was checked. (4) **The platform layer is 93 traps, not 93 drivers, and the number is asserted.** §4.4's argument against writing drivers to turn a leg green holds harder on SW-02 than it did on SW-01 — the hub fan-out is unimplemented (OI-HUB-C01..C19), the emitters are unselected (OI-HEXTILE-02). But a stub that returns a *plausible* value is the same trade with the failure hidden: `np_mod_visual_hal_hall_lifted()` returning "not lifted" converts a missing driver into a defeated interlock. So every seam halts, and the halt is the **designed** safe state — it stops the SPI heartbeat, and the safety MCU cuts every stimulation line within 1.5 s. `firmware/cmake/np_platform_census.cmake` asserts the count against `NP_SW02_PLATFORM_SYMBOL_COUNT` in the build itself, so the distance to a runnable image is a figure in the build output rather than something a reader has to reconstruct. (5) **Two measured findings recorded rather than papered over.** SW-02's static footprint is **162,436 B**, and the MCUX SDK declares **128 KiB** of DTCM — `.bss` does not fit and is placed in the application's own staging reservation, which costs the tightly-coupled path and is **OI-SWCI-42**. And **nothing in this repository configures the FlexRAM partition** that decides how much ITCM/DTCM/OCRAM exist; the bootloader script and the SDK do not even agree about OCRAM's size (512 KiB against 768 KiB) — **OI-SWCI-39**. (6) **CI now gates the artifact, not just the build.** The main-firmware leg asserts an exact ELF count (never a glob piped to `xargs -r`), the loadable image against the staging reservation, zero undefined symbols, no `tests/` object in the map, the presence of the trap layer, and the seam census. Every one was run locally first — which is how the `nm | grep -q` step in it was caught **failing on an image that did contain the symbol**, because `grep -q` exits early, `nm` takes SIGPIPE and `pipefail` promotes the 141. (7) **OI-SWCI-35 closed**: `np_bootloader` now sets `SUFFIX ".elf"`, and its `Report image size` step counts files instead of globbing — the step had been reporting on zero files, and passing, since it was written. New open items: **OI-SWCI-39** (FlexRAM partition), **OI-SWCI-40** (62 of the 93 seams are still declared by an `extern` in a `.c`), **OI-SWCI-41** (no board clock configuration — `SystemInit()` does not bring the PLLs to the 600 MHz `FreeRTOSConfig.h` assumes), **OI-SWCI-42** (DTCM/OCRAM partitioning of `.bss`).

> **This revision was authored as Rev 10 and renumbered to 11 on merge, and its four new open items were renumbered 38–41 → 39–42.** PR #308 landed on `main` while this branch was open and took both — the `Revision:` field (correcting it 8 → 10, which this branch had also spotted) and **OI-SWCI-38**, which it raised and closed for the `check-section-refs.ts` relevance gap. Neither number is shared. Recorded rather than quietly resolved because the repository has been here before: NP-DHF-001 §9 documents PRs #272 and #273 both issuing a Rev 29, because #273 branched first and merged third without re-checking. The same shape, caught at the rebase this time. Any citation of "NP-SW-CI-001 Rev 10" written before 2026-09-01 18:00 UTC that concerns phase 8 means this revision; a citation of OI-SWCI-38 that concerns the FlexRAM partition means OI-SWCI-39.

Rev 10 (2026-09-01) — **§5.0's accepted-exception record now enumerates TWO exceptions; `check-doc-filenames.ts` moves to its own `tooling-ci.yml` job with `docs/**` in its relevance list.** The document-naming guard enforces NP-CONV-001 §4.0 in both directions over every `.md`/`.docx`/`.pdf` in `docs/` and `docs/superseded/`, but ran only in the `scripts` job, whose list is `scripts/**`, `tsconfig.scripts.json`, `package.json`, `bun.lock`. **The only change that can violate either half of the rule — a document added, renamed or moved — matched none of those**, so the guard was skipped on precisely the PRs it exists to gate. Measured on [#306](https://github.com/stevehickman/NeuroPulse/pull/306), a docs-only PR adding five files under `docs/reference/`: the job skipped. The fix is a **separate `doc-naming` job**, not a wider `NP_SCOPE_SCRIPTS` — the two surfaces do not overlap, and merging the lists would run `tsc` over every documentation commit for no coverage. `scripts-check` is renamed `scripts/ type-check + gate-coverage guard` to stop describing work it no longer does; it is not in the repository ruleset's required-check list (firmware contexts only), so the rename hangs nothing. Falsified by construction rather than asserted: a `docs/np_bogus_001.md` carrying no `**Document:**` field is in scope for the new job (`--relevant` → `true`) and fails rule B (`exit=1`, *"has a serial-shaped name but no serial of record"*); removed, the gate returns `scanned: 111 files · 106 carry a serial`, A and B PASS. Scope assertions in the `changes` job pin all four cases, including `docs/superseded/**`, which `docs/**` reaches only via the matcher's `prefix/**` semantics. **One stale field corrected in passing:** the `Revision:` header read `8` while this summary's newest entry was Rev 9; it now reads 10, and the intervening history is unaltered. **The same defect, one surface over, fixed in the same change.** `check-gate-coverage.ts` reads `scripts/`, `ci/` **and every workflow** — it answers "does anything actually run this gate, and its self-test?" — but it too rode `NP_SCOPE_SCRIPTS`, which sees `scripts/**` and `tooling-ci.yml` and neither of the other two. A new `ci/test_*.py` with no `CI-Kind`, or any *other* workflow dropping the step that runs a gate, was invisible to the one gate whose entire job is to notice that. It moves to a `gate-coverage` job on `scripts/**` + `ci/**` + `.github/workflows/**`. This is **not** a §5.0 exception — those are precisely the files it reads, so listing them is build-only-what-changed. Both blind spots falsified by construction: `ci/test_bogus.py` with no declaration is out of scope on the old list, in scope on the new, and fails *"no CI-Kind declared"*; deleting web-ci.yml's `check-section-refs.ts` step is likewise out of scope on the old list, in scope on the new, and fails *"CI-Kind gate but no workflow runs it"*. `docs/**` is deliberately **absent** from the gate-coverage list even though its population probe runs `check-doc-filenames.ts` against the real tree: any change that makes a gate red is in scope for that gate's own job, which reports it in its own words, so adding `docs/**` would fail two jobs for one violation, one of them with the wrong message. No `bun install` in either new job — measured, both are clean against an empty `node_modules`. **And the third instance, which closes the class for now: `check-section-refs.ts` moves to its own always-run job and OI-SWCI-38 is CLOSED.** That gate walks from the repository root over 11 source extensions, but the `web-ci.yml` list deciding whether it ran covered `CLAUDE.md`, `docs/**`, `app/android/**`, `firmware/**` and the web surface — **34 tracked files carrying a literal `CLAUDE.md §N` citation fell outside it**, almost all `app/ios/**` and `app/NeurOneShared/`. It now runs in `tooling-ci.yml` with **no relevance gate at all**, which is the only honest list for a gate whose population is the tree; writing `**` and matching it every time would be the same thing dressed as scoping. Falsified by construction: a citation of a nonexistent section (`§12`) appended to `app/ios/NeurOne/Consent/ConsentStore.swift` was out of scope on the old list and is now reported as `ConsentStore.swift:185` · `§12`, exit 1. **Three consequences worth stating plainly.** (i) **§5.0's accepted-exception list is now empty**, and the earlier framing in this very entry — doc-naming as "a second accepted exception" — was wrong: `docs/**` IS that gate's population, and an exception only ever appeared when a repo-wide guard was bolted onto a build job whose surface was something else. (ii) **CI got cheaper, not dearer**: a docs-only, firmware-only or Android-only commit no longer runs `bun install`, `tsc`, the full Vitest suite and a Vite build inside `app/web` to reach two script steps, and `web-ci.yml`'s list has narrowed back to the web surface — its `assert true docs/np_sw_ci_001.md` and `assert true CLAUDE.md` now read `false`, which is the change rather than a regression. (iii) **A fourth instance surfaced while narrowing that list and is fixed here too**: `sync-locales.ts --check` compares the committed iOS String Catalog byte-for-byte against `locales/*.json`, and `app/ios/NeurOne/Localizable.xcstrings` was on **no** relevance list anywhere — a file §6.3 already records as a second source of truth that has drifted once, costing 26 keys. A one-character edit to a `"value"` makes `--check` report `STALE … 1 generated file(s) out of date`; the exact path is now listed, named precisely so `--check-tree` fails if it moves. **OI-SWCI-08 stays open**: four instances of one class, every one found by a human diffing `CI-Scans` against a relevance list by hand.

Rev 9 (2026-08-11) — **phase 7 complete; Defect E CLOSED; OI-SWCI-17 and OI-SWCI-19 closed; the SW-01 Class C image links and the CI leg gates the link.** (1) New **§4.4.2**. `firmware/safety_mcu/platform/` implements all 25 `np_hal_*` symbols in eight translation units — clock/timebase, GPIO, ADC, SPI slave, TIM2 + R-peak capture, impedance, OTP, and shared pin primitives — against vendored CMSIS device headers with zero `HAL_*` and zero `LL_*` calls (OI-SWCI-06 upheld). **Measured on `arm-none-eabi-gcc 14.2.1`: `rc=1` with 24 undefined symbols → `rc=0` producing `np_safety_mcu.elf`, 54,140 B, `ELF 32-bit LSB executable, ARM, EABI5`; 35,960 B flash (27.4 % of 128 KB); 824 B static SRAM (2.2 % of 36 KB − 64 B); 0 undefined `np_hal_*`.** `.bin` (35,960 B) and `.hex` (101,208 B) are produced by the existing POST_BUILD command, which had never run. (2) **Two toolchains, two sizes, both correct — stated so the numbers do not read as a contradiction.** The table above is `arm-none-eabi-gcc 14.2.1` (the dev host). CI pins `13.2.Rel1` (§5.3) and produces **31,088 B flash (23.7 %)** with identical `bss` (824 B) and an identical 0-undefined census — confirmed in the phase-7 run's `Report image size` step. The delta is code generation between GCC major versions, not a difference in what was built; anyone diffing the PR body against a CI log should expect it. The budget gate is set against the part, not against either measurement.

**A second, independent link blocker was hiding behind Defect E.** The `.fault_latch` section in `startup/stm32g071_flash.ld` could not link at all: `. = _fault_latch_start;` *inside* an output section carrying `>SRAM` makes `ld` size the section from the location-counter delta, so a 64-byte region reported `region 'SRAM' overflowed by 536870984 bytes`. Nothing had observed it because nothing had reached the linker script — Defect E stopped the build upstream at symbol resolution. **Supplying the platform layer alone would not have produced an image.** Fixed by moving the address onto the output-section line; placement and NOLOAD semantics are unchanged and verified by `nm` (latch at `0x20008FC0` = SRAM top − 64). A stack-headroom `ASSERT` was added alongside, since the `MEMORY` block cannot catch `.data`+`.bss` growing into the descending stack. (3) **A third defect, in the restored CI step itself.** CMake gives a cross-compiled executable no suffix, so the target produced `np_safety_mcu` while every document said `np_safety_mcu.elf`. The step phase 4 deleted was `find … -name '*.elf' | xargs -r arm-none-eabi-size`, and a glob matching nothing piped to `xargs -r` **exits 0** — restoring it verbatim would have restored exactly the always-passes-proving-nothing step §6 refused to keep. Fixed on both sides: `SUFFIX ".elf"` on the target *and* an explicit file-count assertion, because either alone is a single point of silent failure. **The same defect is still live on the Class B leg** (`np_bootloader` sets no suffix either) and is raised as **OI-SWCI-35** rather than silently fixed out of scope. (4) **CI promoted compile → link.** `safety-mcu-ci.yml`'s `cross-build` job now runs `Compile (all Class C translation units)`, `Link (np_safety_mcu image)`, `Report image size`, `Assert image fits its budgets` (flash ≤ 80 %, static SRAM ≤ 50 %) and `Assert no test double reached the image` (link-map grep for `tests/*.c.obj`, plus a zero-undefined-`np_hal_*` check). Region overflow and stack exhaustion fail the link itself. `build-all.yml` gains the link and a size report as a weekly trend. **The job `name:` is deliberately NOT changed** — it is a required-status-check context, and a rename un-gates the branch silently (§6.7.8, OI-SWCI-26); the now-underclaiming name is carried as **OI-SWCI-36** for a coordinated rename. (5) **Behaviour is tested, not just declared.** §4.4.1's stated limit — the guarantee is ABI, not behaviour, and an inverted `np_hal_gpio_write_pin` "compiles clean, links clean, and inverts every stimulation enable line" — is the gap a linked image does not close. New host-test target `np_hal_platform_tests` (the **seventh** Class C target; repo total 27 → 28) compiles the **real** driver sources against a plain-C register file and asserts on the register writes. **Verified by mutation:** inverted polarity → 3 failures; deleted `BSRR` preset → 2; dropped OTP erased-state translation → 1; permissive SPI classifier → 6. (6) **The enable-line reset window was a real hazard, and is the most consequential finding.** At reset `ODR` is 0, so switching `MODER` to output with `ODR` still 0 drives every active-LOW enable **LOW = ENABLED** until `np_gpio_mgr_init()` runs; an open-drain output at `ODR=0` sinks against the external pull-up and wins. `np_hal_gpio_init()` therefore presets every enable HIGH via `BSRR` before configuring the pin — a documented deviation from the header's "direction only" that does not change the logical state it describes. The hardware half (pull-up sizing, pad power-on window) is **OI-SWCI-27**. (7) **Two vacuous probes were caught and are recorded rather than buried.** The `BSRR`-preset assertion was first written as a negative ("the reset half was never set"), which an un-written register also satisfies — the mutation that deleted the preset **survived** it; rewritten as a positive assertion. Separately, the ADC fail-safe test first returned a constant tick, so `np_thermal_interlock_tick()`'s rate limiter returned early and neither the cut case nor its control ever polled a channel; both now assert the read count before believing the result. Same family as §4.7's vacuous-metric finding. (8) **Seven of the header's ten open contract questions are answered** in the driver that owns each, with reasoning at the decision: bounded blocking/WCET (~10.8 µs/conversion, ≈65 µs per 10 ms sweep); tick torn-read safety (ARMv6-M single-copy atomicity for aligned 32-bit access — which is also why the counter is 32-bit, not 64-bit); out-of-range arguments (fail-safe per consumer); impedance settling (**the HAL owns it**); pre-first-capture TIM2 (zero); the `int state` domain (**non-zero = HIGH = disabled**, the safe half on an active-LOW line); and SPI arrival semantics (per-type holding buffers, newest-wins, bad lengths counted and discarded). Question 8 is unfixable without a signature change; question 9 stays open as a protocol question but `np_hal_spi_send_frame` is now **bound by a definition**, closing the "verified by nothing" gap. (9) **The ADC fail-safe value was measured, not chosen.** `np_hal_adc_read_channel` returns **0** on every error path because `NTC_ADC[]` is *descending* — 0 maps to 110 °C and cuts, 4095 maps to 1 °C and does not. A driver returning `0xFFFF` on timeout would suppress the thermal interlock on the exact fault it was reporting. Verified by linking the real `np_thermal_interlock.c` into the test, with the full-scale control proving the extremes are not both "hot". (10) **OI-SWCI-19 closed** in the direction the code already chose: `SystemInit` is still not called and `system_stm32g0xx.c` is still not vendored (it does not configure the PLL, so it would leave the core at HSI16 and the 64 MHz claim unmet); clock bring-up is `np_hal_clock_init()` from `main()`, and the stale comment is replaced by the consequence — pre-`main()` code runs at HSI16 = 16 MHz. (11) **`-Wno-unused-parameter` retired**, as Rev 8 said phase 7 should decide with drivers in hand; rebuild is 0 warnings under `-Wall -Wextra -Werror`. (12) Test-count guards moved together and deliberately: `NP_SAFETY_TEST_COUNT` 6 → **7** and `NP_TOTAL_TEST_COUNT` 27 → **28** in `safety-mcu-ci.yml` and `build-all.yml`; `NP_CLASS_B_TEST_COUNT` untouched at 21; partition now 7 + 21 = 28. Full suite **28/28 pass**. No `permissions:` block, ruleset or branch-protection object touched. **What phase 7 did NOT do: bench validation.** No hardware exists, so no register sequence, timing or ohm value here has been measured on silicon. The NTC pin map (**OI-SWCI-28**) and the entire impedance analog front end (**OI-SWCI-34**) are declared placeholders — nothing in the repository specifies an impedance excitation source, sense amplifier or reference leg, so the ohms returned are uncalibrated, though the fail-safe *direction* holds regardless. `np_hal_rpeak.c` avoids TIM2 input capture because nothing in-tree can confirm PA8 has a TIM2 alternate-function route (**OI-SWCI-29**). New items **OI-SWCI-27..36**. Rev 8 (2026-08-10) — **phase 7 precondition work; OI-SWCI-18 closed; Defect E and OI-SWCI-17 deliberately unchanged and still open.** (1) New **§4.4.1** records that the SW-01 platform *contract* is now single-sourced in `firmware/safety_mcu/include/np_safety_hal.h` — all 25 `np_hal_*` symbols, grouped by peripheral, signatures derived verbatim, with per-symbol contract prose where the code makes it knowable. All eight `src/` modules that use platform symbols include it, as do all four host-test files that define doubles; `grep -c 'extern .*np_hal_' firmware/safety_mcu/src/*.c` totals **zero**. (`np_charge_monitor.c` is the ninth Class C module and uses no platform symbol, so it does not include the header.) Same one-value-several-places shape as Defects C and F, same resolution. (2) **A parsed census over all 25 symbols found zero pre-existing disagreements**, including across all nine copies of `np_hal_get_tick_ms` (five declarations, four test doubles) — nothing had drifted; the header preserves each signature verbatim rather than choosing between variants. (3) **The 24-vs-25 discrepancy is resolved by measurement, not by picking one.** 25 symbols are declared; 24 are undefined at link. The delta is exactly `np_hal_spi_send_frame`, declared at `np_safety_main.c` and **never called** — an unreferenced declaration produces no undefined reference. It appears superseded by `np_hal_spi_send_reply()` when OI-CVNS-HUB-11 widened the reply window 8 → 38 bytes; retained verbatim with that note, because "dead path" and "never-wired path" are different conclusions only the OI-SWCI-17 design review can separate. Every "24" elsewhere in this document is the linker's count and stands. (4) **The property is demonstrated, not asserted, by holding one mutation constant and varying only whether the header exists**: a test double whose parameter type disagrees with the production declaration built `rc=0` with 0 warnings and passed **35/35** before, and is `error: conflicting types` after. (5) **A negative result is recorded rather than buried:** a pure *return-type* change (`uint32_t` → `uint64_t` on `np_hal_get_tick_ms`) still compiles clean in all five consuming modules, because the implicit conversion at each assignment is legal C and `-Wconversion` is off. It is caught at all four definition sites, which is where the driver will be written, so the hazard is closed where it matters — but the header is not a substitute for `-Wconversion` and §4.4.1 says so. (6) The header carries a prominent banner — declarations only, no implementation, image has never linked, Defect E / OI-SWCI-17 owns it — and **explicitly refuses stubs**, for the same reason §6 opens by refusing a permanently-red required check. It also carries an itemised list of **ten contract questions not knowable from anything in this repository** (blocking/WCET, Cortex-M0+ torn-read atomicity on the watchdog timebase, out-of-range arguments, impedance settling-interval ownership, pre-first-capture TIM2, the `int state` domain on an active-LOW enable line, SPI arrival/buffering semantics, OTP failure signalling, `np_hal_spi_send_frame`'s disposition, reset-state pull-up guarantees) as direct design-review input. (7) **OI-SWCI-18 closed**, resolved by a single declaration point rather than by the shared test-double TU the item proposed — smaller, catches drift in both directions, adds no Class C translation unit; the shared-double option is recorded as still available. (8) §6's phase-7 row and body note it **unblocked but not started**: no driver, no stub, `--target np_safety_mcu` still `rc=1` on 24 undefined symbols, CI leg still `np_safety_mcu_objs`. (9) **Measured and reported rather than changed:** `-Wno-unused-parameter` in `firmware/safety_mcu/CMakeLists.txt` is dead today — removing it builds `rc=0` with zero warnings — but it is left in place as instructed; phase 7 should retire it deliberately once drivers land. (10) All three test-count guards untouched (`NP_SAFETY_TEST_COUNT` 6, `NP_CLASS_B_TEST_COUNT` 21, partition 27); no `permissions:` block, ruleset or branch-protection object touched; no workflow build step changed. All 10 Class C TUs compile (`rc=0`, 0 warnings) and all 6 host suites pass (264 assertions). Rev 7 (2026-08-09) — **phase 5 complete; Defect D closed; OI-SWCI-12 closed; the main-firmware leg is promoted from reporting-only to gating, and it is the last leg to be promoted.** (1) New §4.6 gives Defect D its own subsection — it had only ever been recorded inline in §6.1 and in OI-SWCI-12, which is why §4's "six defects" count did not resolve to six headings. Resolution: `np_mod_pbm.c` now calls `np_pbm_dose_load_cal_stub()` **once per zone, one wavelength row per call**, copying the pattern already used at `np_pbm_session.c:271-273`. **The rename the compiler suggests is recorded as rejected**, with the measurement: `-Wincompatible-pointer-types` under `-Werror` rejects passing the 2-D `s_cal` to a one-row parameter, and had it been coerced through it would have populated row 0 only, leaving zones 1–4 with zeroed dose-metering calibration — a wrong J/cm² instead of a loud build failure. `s_cal`'s bound moves from `NP_PBM_ZONE_COUNT` to `NP_HUB_ZONE_SLOT_COUNT`, the macro that already guards every index into it; `np_pbm_config.h:147-154` states in terms that `NP_PBM_ZONE_COUNT` bounds the retired ZONE_ID detection path *only* and must not size a calibration array, so the old declaration was a documented rule violation one line from the defect — the same one-value-two-places shape as Defects C and F. (2) **§6's phase-5 row is corrected on its premise, not on its criterion.** Rev 1–F said phase 5 required "Populate `NP_PLATFORM_INCLUDE_DIRS` with the MCUX SDK path". Measured: the cross-build has **zero** missing-header errors, because the platform layer is stubbed rather than called into; Defect D was the *only* error in the whole super-project. The MCUX SDK is real device-bring-up work and is not build-gating — it is decoupled from this phase and re-raised as **OI-SWCI-20**. The exit criterion itself, "Main firmware leg builds", stands verbatim — the first phase in this plan whose criterion has not needed correcting. (3) **New §4.7 records a measured limit of the promoted check, discovered while verifying that a link had actually happened rather than inferring it from a clean compile.** There is **no SW-02 application executable target in the repository**: the cross-build archives 13 static libraries and links exactly one ELF, `np_bootloader`, which the bootloader leg has gated since phase 3. `np_hub_control` is a `STATIC` library whose own CMakeLists names a parent `np_application` target that does not exist. So "zero undefined references" on this leg is true and **vacuous for SW-02** — the SW-02 HAL stubs (OI-PBM-HAL-01..03 and the OI-ZA/OI-HRV/OI-PBM/OI-CVNS families) can never be diagnosed by it. This is Defect E's shape one level further out, and it is raised as **OI-SWCI-21**, not fixed. §6's phase-5 row, §8's SW-02 traceability row and both workflow comment blocks are worded as **compiles**, never links, so a green check cannot be read as an image existing. (4) New §6.6 records the measured before/after (1 error → **0**, build `rc=1` → **`rc=0`**, 0 warnings and 0 unresolved throughout), the artifact enumeration behind §4.7, and a 5-run mutation set with a control either side — including M1, the Defect D regression itself, and M2, the naive rename. **M4 survives and is named rather than buried:** reverting `s_cal`'s bound to `NP_PBM_ZONE_COUNT` still compiles, because both macros are 5 today, so that half of the fix is a property of the source and not of any build output. (5) New §6.6.1 records the gate demonstration. Because this phase removes the *last* two masked legs, phases 3 and 4's within-run control — a second failing-but-masked job in the same run — no longer exists. It is replaced by a stronger one: the **breakage is held constant and only the setting varies**, so the run-conclusion difference is attributable to the setting on identical code. (6) `continue-on-error: true` removed from `firmware-cross-build.yml` job `main-firmware` and `build-all.yml` job `main-firmware-cross`; `rg 'continue-on-error: true' .github/workflows/` now returns nothing. Both `EXPECTED TO FAIL` comment blocks rewritten. (7) §8 traceability's SW-02 row is split along the same compile/link line phase 4 used for SW-01. (8) All three test-count guards untouched (`NP_SAFETY_TEST_COUNT` 6, `NP_CLASS_B_TEST_COUNT` 21, partition 6 + 21 = 27); no `permissions:` block and no branch-protection object touched; Defect E and phases 6–7 unchanged. Rev 6 (2026-08-09) — **phase 4 complete; Defect A closed; OI-SWCI-06 closed as device-headers-only.** (1) §4.1 gains a Resolution subsection: two Class C SOUP components vendored — ARM CMSIS-Core(M) 5.6.0 (CMSIS_5 tag `5.9.0`) and ST CMSIS-Device STM32G0 `v1.4.5`, eight Apache-2.0 header files, no translation unit — with `VERSION` records carrying per-file provenance and SHA-256, `README-NEURONE.md` integration notes, and explicit "intentionally NOT vendored" lists per the FreeRTOS template. **The ST HAL and LL drivers are excluded on evidence** (zero `HAL_*`, zero `LL_*` calls under word-boundary matching), and `USE_HAL_DRIVER` is removed — `stm32g0xx.h` includes `stm32g0xx_hal.h` under it, so it had become a hard build break the moment a device header existed. (2) **The §7.1.2 anomaly evaluation is performed and recorded as NP-SOUP-CMSIS-001 Rev 1**, the first for Class C software: method, per-item hazard assessment, and stated residuals. Its principal finding is a scoping one — CMSIS_5's 188 open issues sit almost entirely in components not vendored — which is the measurable return on §9.4's narrowness instruction. §9.3 gains obligation 5 making a versioned anomaly record mandatory for Class C SOUP, and §9.4 gains a resolution note. (3) **Two premises in the phase-4 framing were falsified and are corrected in §4.1:** `SysTick` is *not* why CMSIS-Core is needed (every occurrence in `firmware/safety_mcu` is a comment or a NeurOne identifier; the real reason is `stm32g071xx.h:115`), and `system_stm32g0xx.c` is *not* needed because `Reset_Handler` branches straight to `main` — determined by reading the startup assembly, whose own comment says otherwise (OI-SWCI-19). (4) **Two defects were discovered behind Defect A, previously unreachable.** New §4.5 records Defect F, a duplicate `-specs=` on the link line, fixed here by deduplication — the same one-value-two-places shape as Defect C, and toolchain-version-sensitive (fails on ARM GNU 14.2.1, tolerated on CI's 13.2.Rel1). New §4.4 records **Defect E: SW-01 has no platform layer** — 24 first-party `np_hal_*` symbols defined only as test doubles inside the six host-test files, so the image has never linked. Not fixed: Class C driver work needing design review. Raised as OI-SWCI-17, with OI-SWCI-18 on the duplicated test doubles. (5) **§6's phase-4 exit criterion is corrected**, as phases 2 and 3 were before it. "Safety MCU compiles; drop its `continue-on-error`" assumed Defect A was the only obstacle; vendoring makes the firmware compile but not link, and a leg pointed at the executable stays permanently red — the exact outcome §6 opens by refusing. The criterion now splits along where the defects fall: **compilation** of all 10 Class C TUs is gated from phase 4 via a new `np_safety_mcu_objs` target, **linking** becomes a new phase 7 gated on OI-SWCI-17. §8's traceability row is split to match, so a green check cannot be read as "an image exists". (6) New §6.5 records the measured before/after (4 errors → **0**, 9 of 10 TUs → **10 of 10**, 0 warnings throughout), the `objdump` evidence that `GPIOA`/`GPIOB` resolve to the correct `0x50000000`/`0x50000400` — a compile proves resolution, not correctness — and a 3-of-3 mutation run with a control run either side, including M1, the Defect A regression itself, and M2, reinstating `USE_HAL_DRIVER`. Also corrects §4's row-2 `rc=2` to `rc=1` under Ninja. (7) All three test-count guards untouched (`NP_SAFETY_TEST_COUNT` 6, Class B 21, partition 6 + 21 = 27); no `permissions:` block and no branch-protection object touched. Defect D unchanged; phases 5–6 unchanged. Rev 5 (2026-08-09) — **phase 3 complete; the bootloader cross-build leg is promoted from reporting-only to gating.** (1) `continue-on-error: true` removed from the bootloader leg in both workflows that carry it — `firmware-cross-build.yml` job `bootloader` and `build-all.yml` job `bootloader-cross`. Four settings remain, all on legs with open defects: main-firmware ×2 (Defect D, phase 5) and safety MCU ×2 (Defect A, phase 4). (2) **§6's phase-3 exit criterion is corrected.** "Bootloader leg blocking" overclaimed: dropping `continue-on-error` changes what the workflow *reports*, not whether a merge is *prevented*. Merge enforcement is branch protection — an admin setting outside the repository, still OI-SWCI-04 at phase 6. The criterion now reads "a failing bootloader leg makes the workflow run conclude `failure`". (3) §6 additionally records that `continue-on-error` suppresses less than its name suggests: a masked job still reports `conclusion: failure` and still shows a red ✗ in the PR check list — only its contribution to the *run* conclusion is suppressed. A phase-3 verification reading job or check-run state alone would have passed identically before the change, so the run conclusion is the sole discriminating signal. (4) New §6.4 records the phase-3 demonstration: a deliberate unresolved-symbol breakage in `np_main.c` turned the run red, the revert turned it green, and a within-run control (main-firmware failing and masked on both runs) attributes the difference to the removed setting rather than to anything else. (5) §4's measured-results table gains a supersession banner — the 2026-08-06 measurement is preserved verbatim as a record, with a row-by-row pointer to §6.2/§6.3 and a caution that row 4's stated cause has not been true since phase 1. (6) The `EXPECTED TO FAIL` comment blocks on both promoted legs are rewritten, and record that OCRAM at exactly 100.00% is the tiling design rather than a near miss, the code-size gate being the separate 48 KiB linker `ASSERT` (~26 KB used). (7) §8 traceability updated. Defects A and D unchanged; phases 4–6 unchanged; no test-count guard, `permissions:` block or branch-protection object touched. Rev 4 (2026-08-09) — **phase 2 complete; Defect C closed.** (1) §4.3 gains a Resolution subsection: the defect was the *duplication*, not the number, so neither `448K` nor `440K` is written anywhere in the build. `bootloader_imxrt1062.ld` derives the reservation as `LENGTH(OCRAM) - _app_load_offset - _stack_size` and exports `_app_staging_start`/`_app_staging_size`; the new `np_app_image.c` reads those symbols and `np_main.c` computes neither the ceiling nor the load address — `NP_APP_LOAD_ADDR` is retired along with `remaining_ocram`, being the same defect shape one line away. Two link-time `ASSERT`s make the OCRAM tiling a law: staging starts at `_app_load_offset` and ends at `_stack_base`. (2) New §6.3 records the measured before/after (101.56% → **100.00%**, build `rc=2` → **`rc=0`**, region overflow gone), the `nm`/`objdump` artifact evidence that the compiled `np_app_max_image_size()` returns the linker's own `0x6e000` — a binding no host test can reach, so it is checked where it exists — and a 7-of-7 mutation run that includes M2, the forbidden "change 448 to 440" fix, and M4, the original `np_main.c` stack-overwrite bug. (3) **§6's phase-2 exit criterion is corrected.** "`--print-memory-usage` under 100%" was unachievable as written: the three regions are specified to tile OCRAM, so a correct layout reports exactly 100.00%, and `ld` errors on overflow rather than on full allocation. It now reads "links successfully; no region overflow". (4) OI-SWCI-02 closed. (5) Class B host-test count 20 → 21 and repo total 26 → 27 across `firmware-cross-build.yml` and `build-all.yml`, for the new `np_bootloader_app_image_tests`; `NP_SAFETY_TEST_COUNT` untouched at 6. (6) §8 traceability gains two rows. Defects A and D unchanged; phases 3–6 unchanged. Rev 3 (2026-08-09) — **phase 1 complete; Defect B closed.** (1) §4.2 rewritten: `-lgcc` is removed as an option because it was empirically falsified — the Cortex-M7 hard-float libgcc defines neither `memcpy`/`memset` nor any `__aeabi_mem*` variant — and `--specs=nano.specs` is recorded as rejected for pulling newlib into a Class B bootloader as new SOUP. The chosen fix, freestanding `memcpy`/`memset` in `firmware/bootloader/src/np_mem.c`, is recorded with its rationale, the `-O2` `-ftree-loop-distribute-patterns` self-recursion trap, and the disassembly check that is the actual evidence (a successful link is not). (2) New §6.2 records the measured before/after (26 unresolved → 0, region overflow now the sole error), the bootloader's first host test target, and a mutation run in which five of six broken implementations were killed and the survivor — an unaligned word-copy, undetectable by any output-comparison test — is named rather than buried. (3) Class B host-test count 19 → 20 and repo total 25 → 26 across `firmware-cross-build.yml` and `build-all.yml`; `NP_SAFETY_TEST_COUNT` untouched. (4) §8 traceability updated. Defects A, C and D unchanged; phases 2–6 unchanged. Rev 2 (2026-08-08) — records five decisions and one investigation. (1) §9: all SDKs vendored in-tree, closing OI-SWCI-01 and unblocking phases 4–5; flags the STM32G0 CMSIS/HAL as Class C SOUP carrying the IEC 62304 §7.1.2 anomaly-list obligation, raising OI-SWCI-06. (2) §5: the Class C safety MCU gets its own workflow rather than a matrix leg, closing OI-SWCI-03. (3) §5.0: build and test only what the PR could have changed — `paths:` lists narrowed to real dependency sets, not `firmware/**`. (4) §5.5: `build-all.yml`, an unscoped scheduled backstop, without which per-PR scoping would let undeclared dependency edges and out-of-repo rot go undetected indefinitely. (5) §5.0.1: no cross-build unless the native build is green; because `needs:` works only within a workflow, this forces each workflow to be self-contained and closes OI-SWCI-07 (safety-MCU host tests move in), at the cost of absorbing and retiring `firmware-host-tests.yml` (OI-SWCI-09). Investigation: §4.3 now records that the 448 KiB OCRAM staging figure is derived arithmetic from the original bootloader commit rather than a requirement, that the correct value is 440 KiB, and that the same wrong constant in `np_main.c:220` is a latent stack-corruption bug rather than merely a link error — restating OI-SWCI-02. No change to Defects A or B. Rev 1 (2026-08-06) — initial revision: establishes that no CI verifies the firmware cross-compiles for its target, records three measured blocking defects, and specifies a phased cross-compile workflow.  
**Review Cadence:** On each phase transition in §6, and on any change to `firmware/cmake/*.cmake`

---

> **⚠ DRAFT — not a baselined verification plan.** The three workflows in §5/§5.5 landed in phase 0 (§6.1), the bootloader's C-runtime defect closed in phase 1 (§6.2), its [OCRAM](GLOSSARY.md#ocram) over-subscription closed in phase 2 (§6.3), the bootloader leg was promoted out of `continue-on-error` in phase 3 (§6.4), the [safety MCU](GLOSSARY.md#safety-mcu)'s missing device headers closed in phase 4 (§6.5), the main-firmware defect closed and its leg was promoted in phase 5 (§6.6), the required-check ruleset was applied in phase 6 (§6.7), and **the [SW-01](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) platform layer landed in phase 7 (§4.4.2), making the Class C image link for the first time.**
>
> §4 records **six** independent blocking defects: **A, B, C, D, E and F are all closed as of phase 7**, and §4.8 adds two more that no compile-only check could have found — `np_crypto` and `np_ota_state` targeting **ARMv4T soft-float** rather than [Cortex-M7](GLOSSARY.md#cortex-m), and a `np_application` consumer that two CMakeLists described contradictorily and neither of which existed. Both were found by the first SW-02 link, at phase 8, and both are closed. The bootloader configures and links cleanly (`rc=0`, OCRAM 100.00%). The safety MCU **compiles** for [STM32G071](GLOSSARY.md#stm32g071) — now 18 Class C translation units, 0 errors, 0 warnings — and **links**: `np_safety_mcu.elf` is a real artifact (54,140 B; 35,960 B flash = 27.4 %; 824 B [SRAM](GLOSSARY.md#sram) = 2.2 %; **0** undefined `np_hal_*`, down from 24), and the CI leg gates the link with an asserted size report (§4.4.2). Closing Defect E exposed a **second** link blocker behind it — the `.fault_latch` section could not link at all — which is the §4.7 lesson in miniature: a defect that nothing can observe is not thereby absent. **Read the closure narrowly.** It means the image links and its unit tests pass. It does **not** mean the platform layer is validated: no hardware exists, nothing has been measured on silicon, and the [NTC](GLOSSARY.md#ntc) pin map and the whole impedance [analog front end](GLOSSARY.md#afe) are declared placeholders (OI-SWCI-27..34). The main-firmware super-project builds clean as of phase 5 — `rc=0`, 0 errors, 0 warnings, 0 unresolved symbols — but **SW-02 still has no executable target, so its link remains unverified and unverifiable** (§4.7, OI-SWCI-21, phase 8); that row did not move with SW-01's.
>
> **As of phase 5 no cross-compile leg carries `continue-on-error`.** All four are gating; the main-firmware leg was the last promoted.
>
> **Read each check for exactly what it claims — and as of phase 8 all three claim a link.** The safety-MCU check gates the Class C link (`np_safety_mcu.elf`, phase 7, §4.4.2). The bootloader check has gated its link since phase 3. **The main-firmware check now gates the SW-02 link** — `np_application.elf`, 0 unresolved symbols out of a starting 102 (phase 8, §4.8, closing OI-SWCI-21) — where for five phases it could only say that every SW-02 translation unit *compiled*. That earlier wording was correct and is kept in §4.7 as the record of what the check meant at the time; what it concealed is now measured. **What none of the three claims is that any image RUNS.** `np_application`'s platform layer is 94 traps rather than 94 drivers (§4.8.4, §4.10); the image halts on its first platform call, deliberately, into the state the safety MCU already watches for. Branch protection has existed since phase 6 (§6.7.8, OI-SWCI-04): eight contexts are now required on PRs targeting `main`, and since 2026-09-27 a direct push is refused, because `Safety` carries a `pull_request` rule (§6.13.5, OI-SWCI-22 closed).

## 1. Purpose and scope

This plan covers **build verification for the cross-compiled firmware targets** — that the [NeurOne](GLOSSARY.md#neurone) firmware compiles and links for the hardware it ships on. It is a software-verification activity under NP-SW-001.

In scope: the [i.MX RT1062](GLOSSARY.md#imx-rt1062) main-processor firmware (SW-02 Class B), the STM32G071 safety MCU firmware (SW-01 Class C), and the dual-bank [OTA](GLOSSARY.md#ota) bootloader.

Out of scope: flashing, on-target execution, and hardware-in-the-loop testing. This plan verifies that the firmware **builds**, nothing more. Host-native unit testing is not restated here — as of Phase 0 it lives in the `host-tests` job of each of the two scoped workflows, absorbed from the retired `firmware-host-tests.yml` (§5.0.1, §6.1).

## 2. The gap

> **Historical as of Phase 0 (2026-08-08).** This section records the state that motivated the plan. The workflows described in §5 now exist and `firmware-host-tests.yml` is retired — see §6.1. Points 1 and 2 below remain true of the *code*; point 3's "nothing anywhere builds them" is closed.

The repository has one firmware workflow, `.github/workflows/firmware-host-tests.yml`. It configures with `-DNP_BUILD_TESTS=ON -DCMAKE_CROSSCOMPILING=OFF`, builds 13 modules host-native, and runs 25 ctest targets. That verifies *logic*. It does not verify that any of it builds for the target, because:

1. **The test branch returns before the cross-compiled tree.** `firmware/CMakeLists.txt` lines 122–242 are the `if(NP_BUILD_TESTS)` branch, and it ends in `return()`. Every `add_subdirectory()` below line 243 — the whole cross-compiled tree — is unreachable in the CI configuration.

2. **The safety MCU is a separate project.** `firmware/safety_mcu/CMakeLists.txt` declares `project(np_safety_mcu C ASM)` with its own toolchain file (`firmware/cmake/stm32g071.cmake`). Its cross-compile is built by no workflow. This is the **Class C** software that owns every stimulation enable [GPIO](GLOSSARY.md#gpio).

3. **Two modules have no CI at all.** `firmware/bootloader` and `firmware/hrv_biofeedback` are reachable only through the cross-compiled path. They are correctly absent from the host-test workflow's `paths:` filter — that workflow could not build them even if triggered — which means nothing anywhere builds them.

Point 3 is worth stating precisely, because an audit that greps every `add_subdirectory()` call in `firmware/CMakeLists.txt` rather than only the `NP_BUILD_TESTS` branch will misreport it as a paths-filter drift bug. It is not. The paths filter is correct; the gap is the absent workflow. A note to that effect is in the workflow header.

## 3. Method

Cross-compile run locally, macOS, [ARM](GLOSSARY.md#arm) GNU Toolchain 14.2.1 (satisfies the `NP_ARM_GCC_MIN_VERSION 12.3` gate in `firmware/cmake/arm-none-eabi.cmake`). Exit codes captured directly from each command rather than through a pipe — `cmd | tail` reports the exit status of `tail`, which masked a failure on the first attempt and would mask it again in any CI step written that way.

Four configurations were built: the three cross-compiled targets, plus the host-test build as a control.

## 4. Measured results

| # | Build | Configure | Build | Blocking defect |
|---|-------|-----------|-------|-----------------|
| 1 | Host tests (control) | `rc=0` | `rc=0` | — matches CI, no defect |
| 2 | Safety MCU (STM32G071, Class C) | `rc=0` | `rc=2` | Defect A — device headers absent |
| 3 | Bootloader (i.MX RT1062) | `rc=0` | `rc=2` | Defects B and C |
| 4 | Main firmware super-project | `rc=0` | `rc=2` | Fails at bootloader; remainder never attempted |

All three cross-compile targets **configure** cleanly and **fail to build**. The control builds clean, which confirms the method and the toolchain.

> **⚠ This table is the original investigation (2026-08-06) and is preserved as the measurement that was taken, not as a statement of current state.** All three of its failing rows have since been superseded:
>
> | Row | As measured 2026-08-06 | Current | Superseded by |
> |---|---|---|---|
> | 2 — Safety MCU | `rc=2`, Defect A | **compiles** (`rc=0` on `np_safety_mcu_objs`); does **not** link — Defect E open | §6.5 (Defect A), §4.4 (Defect E) |
> | 3 — Bootloader | `rc=2`, Defects B and C | **`rc=0`**, both defects closed | §6.2 (Defect B), §6.3 (Defect C) |
> | 4 — Main firmware | `rc=2`, "fails at bootloader" | **`rc=0`**, Defect D closed | §4.6, §6.6, OI-SWCI-12 |
>
> §4.2, §4.3 and §4.6 each carry their own Resolution subsection. Row 4's stated *cause* was the one to be careful with while it stood: it was measured under a sequential generator, and under Ninja the super-project failed first at `np_mod_pbm.c:112`, so "fails at bootloader" had not been true since phase 1 even while the row's `rc=2` still was. Both are now superseded. Row 4's `rc=0` should be read alongside §4.7 — the super-project builds clean, and what "builds" covers for SW-02 is narrower than the row's wording suggests.

### 4.1 Defect A — safety MCU has no CMSIS device headers

```
firmware/safety_mcu/include/np_safety_config.h:49:33:
  error: 'GPIOA' undeclared (first use in this function)
firmware/safety_mcu/include/np_safety_config.h:52:33:
  error: 'GPIOB' undeclared (first use in this function)
```

`np_safety_config.h` maps the stimulation enable lines to [CMSIS](GLOSSARY.md#cmsis) device symbols (`GPIOA`, `GPIOB`) that nothing in-tree defines. The STM32G0 CMSIS/HAL headers are not vendored. The Class C firmware therefore does not compile for its target in a clean checkout.

**Resolution (2026-08-09, phase 4): CMSIS device headers vendored; the [HAL](GLOSSARY.md#hal) is not.** Two [SOUP](GLOSSARY.md#soup) components, two upstreams, two licences, two records: ARM CMSIS-Core(M) 5.6.0 from CMSIS_5 tag `5.9.0` in `firmware/vendor/cmsis_core/`, and ST CMSIS-Device STM32G0 `v1.4.5` in `firmware/vendor/cmsis_device_g0/`. Both Apache-2.0, both header-only, eight files in total, both with `VERSION` records carrying per-file provenance and [SHA-256](GLOSSARY.md#sha-256). `np_safety_config.h` now includes `stm32g0xx.h`, gated on `STM32G071xx` so the host-test build — which never compiles `np_gpio_mgr.c`, the sole consumer of the peripheral macros — is untouched. **This closes OI-SWCI-06 in favour of device headers only**, and the [IEC 62304](GLOSSARY.md#iec-62304) §7.1.2 anomaly evaluation the Class C classification demands is recorded in NP-SOUP-CMSIS-001 Rev 1. Measured: 4 errors → **0**, all 10 Class C translation units compile, 0 warnings. See §6.5.

**Two corrections to the framing this defect was investigated under, both recorded because they changed the work:**

- **`SysTick` is not why CMSIS-Core is needed.** The phase-4 brief named `SysTick` as used in six source files. Every occurrence in `firmware/safety_mcu` is a comment or a NeurOne-authored identifier — `NP_SAFETY_SYSTICK_HZ`, `np_hal_systick_init`, and the `SysTick_Handler` vector entry defined in our own startup assembly. There is no CMSIS `SysTick` struct access and no `SysTick_Config()` call anywhere. CMSIS-Core is required because `stm32g071xx.h` line 115 includes `core_cm0plus.h` unconditionally — a structural dependency, not a usage one. This is the same shape of error as the `LL_` substring trap the brief itself warned about, and it matters because a transitively-included header nothing calls carries a smaller hazard surface than one on a timing-critical path; inheriting the stronger claim by repetition would have overstated the review.
- **`USE_HAL_DRIVER` had to be removed, and was load-bearing in the opposite direction to how it read.** `firmware/safety_mcu/CMakeLists.txt` defined it alongside `STM32G071xx`, which looked like evidence the build expected the HAL. `stm32g0xx.h` ends with `#if defined (USE_HAL_DRIVER) / #include "stm32g0xx_hal.h" / #endif`, so with device headers present and no HAL vendored it is a hard compile failure. It had never been load-bearing before only because no device header existed in-tree to act on it. Regression-tested as mutant M2 in §6.5.

**Vendoring did not make this leg green.** It made it *compile*. Two further blocking defects sat behind Defect A, unreachable while the build died at compile time — see §4.4 and §4.5. The safety MCU still does not link.

### 4.2 Defect B — bootloader links with no C runtime

`firmware/bootloader/CMakeLists.txt` sets `-nostdlib -nostartfiles -nodefaultlibs`. GCC still emits implicit `memcpy` and `memset` calls for structure copies and array initialisation, and nothing provides them:

```
np_dfu.c:(.text.np_dfu_enter+0xb0): undefined reference to `memset'
  → 19 unresolved memcpy, 7 unresolved memset
```

Note this is consistent with the design intent recorded for `np_signature.c` in the document register — the bootloader deliberately avoids `np_crypto` because `-nostdlib/-nodefaultlibs` makes Monocypher unavailable. The freestanding choice is intentional; providing the handful of primitives GCC assumes is the missing piece.

This is not a defect in the freestanding configuration. A freestanding C implementation is *required* to supply `memcpy`, `memmove`, `memset` and `memcmp`; the compiler emits calls to them for aggregate assignment and array initialisation, and `-ffreestanding -fno-builtin` do not change that — those flags stop GCC assuming library *semantics* for calls the programmer writes, not GCC emitting these four. Providing them is conformance, not a workaround.

**Resolution (2026-08-09, phase 1): implemented in the bootloader.** `firmware/bootloader/src/np_mem.c` defines `np_memcpy`/`np_memset`, with the [ABI](GLOSSARY.md#abi) names attached by `__attribute__((alias(...)))` so the shipped symbol and the host-tested symbol are one address rather than two copies. Byte-at-a-time, no alignment assumption — `load_and_jump()` stages an image whose [Ed25519](GLOSSARY.md#ed25519) signature has *already* been checked, so a subtly wrong copy corrupts it undetectably; the largest copy through these functions is 256 bytes, so there is nothing to buy with a word-at-a-time path and three extra chances to be wrong. `memcpy` is deliberately not overlap-safe: a caller needing that is itself the defect.

Only those two. `memmove` and `memcmp` are not implemented — they are not unresolved today, and CI will say so if that changes.

**Two of the three options originally listed here were wrong or unacceptable, and the list is corrected accordingly:**

- ~~`-lgcc`~~ — **does not work, verified.**
  `arm-none-eabi-nm --defined-only $(arm-none-eabi-gcc -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -print-libgcc-file-name)` filtered for `mem(cpy|set|move|cmp)` and `__aeabi_mem` returns **nothing**. libgcc carries compiler support routines — integer division, soft-float, unwinding — not memory functions. Rev 1 listed this as viable; it was never viable.
- ~~`--specs=nano.specs` with libc~~ — would link, but reverses the deliberate no-libc decision and pulls newlib into a Class B bootloader: new SOUP with IEC 62304 §7.1.2 obligations, in exchange for two functions of about twenty lines each.

**One trap, recorded because it is silent.** At `-O2` GCC's `-ftree-loop-distribute-patterns` recognises a naive byte loop and rewrites it into a call to `memcpy`/`memset` — including when that loop is the body of `memcpy` itself. The result links cleanly and recurses until the 8 KiB stack is gone. Measured on ARM GNU 14.2.1 against these exact loops: plain `-O2` emits a `memset` call; adding `-fno-builtin` suppresses it, so the bootloader's existing flags already cover this *on this compiler*. That is an implementation detail of how the pass looks up an implicit builtin declaration, not a guarantee, and it does not extend to the host-test build. `np_mem.c` is therefore compiled with `-fno-tree-loop-distribute-patterns` in both builds, applied per-source so no other translation unit loses an optimisation.

**A successful link is not evidence here** — it proves the symbol resolved, not that the body is sane. The check is on the artifact:

```
arm-none-eabi-objdump -d np_bootloader.elf | sed -n '/<memcpy>:/,/^$/p'
```

Measured 2026-08-09 on the linked ELF (not the object — the object is not necessarily what wins at link time): both bodies are leaves (`bx lr`, no `push`), contain no `bl`/`blx` and no branch to any function entry, and contain **none** of `ldr str ldrh strh ldrd strd ldm stm vldr vstr ldrex strex` at any width. That absence is the machine-checkable proof that no alignment is assumed. State it as an absence rather than a whitelist of `ldrb.w`/`strb.w`: register allocation may legally emit the 16-bit `ldrb`/`strb` encodings, and a check pinned to `.w` would break on a benign codegen change.

Three traps in writing that probe, all of which produce a false pass:

- The body *does* contain `bne.n … <memcpy+0x8>` — its own loop branch. A grep for the bare string `memcpy` inside the body matches it and must not be read as a self-call. Match a branch to the function *entry* (`<memcpy>` with no `+offset`), or simply assert there is no `bl`/`blx` at all.
- `objdump` labels the address with the alias name `<memcpy>`, not `<np_memcpy>`. A probe written against the latter returns empty, and an empty result reads as clean.
- Zero unresolved symbols does not by itself prove the alias survived. Assert it directly: `nm` must report `memcpy` and `np_memcpy` at the *same address* (measured: both `0x20200d9c`; `memset`/`np_memset` both `0x20200db4`).

Also assert on the mem-family symbol set as a whole. ARM EABI GCC can emit `__aeabi_memcpy`, `__aeabi_memcpy4/8`, `__aeabi_memset`, `__aeabi_memclr/4/8`, and the `4`/`8` variants **assume 4- and 8-byte alignment by contract** — if any of those were satisfied from elsewhere, the link would close at zero unresolved while some call sites bypassed this code and voided the alignment-agnostic property. Measured: the ELF defines exactly four symbols in that family, `memcpy`, `memset`, `np_memcpy`, `np_memset`, and no `__aeabi_mem*` of any kind.

### 4.3 Defect C — bootloader OCRAM region over-subscribed by 8 KiB

```
Memory region  Used Size  Region Size  %age Used
      OCRAM:      520 KB       512 KB     101.56%
```

This is **not** code size. Summing the compiled objects gives text 17 688, data 21, bss 9 029 — **26.1 KB total**. It is arithmetic in `firmware/bootloader/linker/bootloader_imxrt1062.ld`:

| Element | Directive | Consumes |
|---------|-----------|----------|
| Region | `OCRAM (rwx) : LENGTH = 512K` | 512 KiB available |
| App staging | `.app_staging (NOLOAD) : ALIGN(65536) { . += 448K; }` | starts at the 64 KiB boundary, spans 448 KiB → ends at exactly 512 KiB |
| Stack | `.stack (NOLOAD) : ALIGN(8) { . += _stack_size; }` where `_stack_size = 8K` | a further 8 KiB → 520 KiB |

The script's own comment describes the intent as "bootloader (low) + app staging (mid) + stack (high)". The staging allocation, starting at the 64 KiB boundary and spanning 448 KiB, consumes the region to its final byte, leaving nothing for the stack.

**Provenance of the 448 KiB (investigated 2026-08-08): it is not a requirement, it is derived arithmetic, and the derivation is wrong.**

The figure entered in commit `b24c356` — the original bootloader commit — and has never been revised since apart from the rebrand. There is no design decision behind it. The script states its own derivation inline: `/* 448 KiB for application (512 - 64 = 448 KiB) */`, i.e. OCRAM total minus the app load offset. The 64 KiB offset is itself derived: the bootloader's 48 KiB ROM load limit (`_bl_max_size = 48K`, ASSERT-enforced) rounded up to the next `ALIGN(65536)` boundary, which also leaves room for `.usb_qh`.

The error is that `512 − 64` ignores the 8 KiB stack the same script reserves at the top of OCRAM. The correct figure is `512 − 64 − 8 = 440 KiB`. So there is no product requirement to weigh — the earlier framing of this as "is 448 KiB a hard requirement?" was wrong, and OI-SWCI-02 is restated accordingly.

**The same wrong constant is computed independently in C, and there it is a memory-corruption bug rather than a link error.** `firmware/bootloader/src/np_main.c` line 220:

```c
uint32_t remaining_ocram = NP_OCRAM_SIZE - (NP_APP_LOAD_ADDR - NP_FW_LOAD_ADDR);
if (hdr.image_size > remaining_ocram) return NP_ERR_IMAGE_TOO_LARGE;
```

That evaluates to `512K − 64K = 448K` again. `load_and_jump()` will therefore accept an application image up to 448 KiB and `np_emmc_read()` it to `NP_APP_LOAD_ADDR`. An image in the 440–448 KiB band writes into `0x2027E000–0x2027FFFF` — the 8 KiB stack region — **while the bootloader is still executing on that stack**. Nothing in C accounts for the reservation; `_stack_top` is imported into `np_main.c` solely to seed the vector table's initial SP.

The link failure is loud and blocks the build. This one is silent and fires only for images in a specific 8 KiB band. **Critically, the obvious fix for the link error — dropping the linker script to 440K — leaves the C guard untouched.** Both constants must change together.

Note also that the application executes *from OCRAM*: `load_and_jump()` copies the image in and jumps, and the XIP-from-eMMC alternative is explicitly unimplemented (`return NP_ERR_IMAGE_TOO_LARGE`). So 440 KiB is a genuine hard ceiling on application image size, not a staging buffer — worth knowing whether the real application is anywhere near it.

**Resolution (phase 2, 2026-08-09): the defect is the duplication, not the number, so neither number is written down any more.** Setting both sites to 440 would have been correct on the day and would have re-armed the identical trap — two independent computations of one limit is precisely what produced this. Instead:

- `bootloader_imxrt1062.ld` derives the reservation from the boundaries that actually bound it: `_app_staging_size = LENGTH(OCRAM) - _app_load_offset - _stack_size`. `448K` is gone and `440K` was never written; the 64 KiB offset now exists once, used both as the `.app_staging` alignment and in the derivation. Two `ASSERT`s make the tiling a link-time law rather than a comment: staging must *start* at `ORIGIN(OCRAM) + _app_load_offset` (so bootloader growth past 64 KiB reports its own cause instead of a bare byte count) and must *end* at `_stack_base`, which catches over-subscription — Defect C — and silent under-subscription alike.
- Both bounds are exported (`_app_staging_start`, `_app_staging_size`). `np_app_image.c` reads them; `np_main.c` computes neither. `NP_APP_LOAD_ADDR` went with `remaining_ocram`: it duplicated the load *address* in exactly the same shape, one line away from the size bug, so leaving it would have de-duplicated half the defect. The linker-symbol-import idiom is not new here — `np_main.c` already imported `_stack_top` this way to seed the vector table.
- The runtime guard is now a pure function, `np_app_image_size_check(image_size, staging_size)`, separated from the symbol read so the boundary is testable on a host that has no linker script. `np_bootloader_app_image_tests` covers it and — the assertion that would have caught this defect — checks it against the reservation **parsed out of the shipping linker script**, so the two cannot diverge again without failing CI.

The C-to-linker binding itself is verified on the artifact rather than in a host test, because it is not a property any host-computable value can express (§6.3).

### 4.4 Defect E — safety MCU has no platform layer (OPEN)

**Discovered 2026-08-09 during phase 4, and only discoverable then.** Defect A stopped the Class C build at compile time, so nothing had ever reached its link. With the CMSIS headers vendored, the link runs — and fails on **24 distinct undefined first-party symbols**:

```
np_gpio_mgr.c:(.text.np_gpio_mgr_init+0xa): undefined reference to `np_hal_gpio_write_pin'
np_fault_latch.c:(.text.np_fault_latch_commit+0x14): undefined reference to `np_hal_get_tick_ms'
np_session_sig.c:(.text.np_session_sig_init+0x8): undefined reference to `np_hal_otp_read_pubkey'
  → 24 distinct np_hal_* symbols, 34 references
```

The full set spans GPIO (`np_hal_gpio_init`, `np_hal_gpio_write_pin`), timebase (`np_hal_get_tick_ms`, `np_hal_systick_init`), clock (`np_hal_clock_init`), [SPI](GLOSSARY.md#spi) slave (8 symbols), [ADC](GLOSSARY.md#adc) (`np_hal_adc_init`, `np_hal_adc_read_channel`), TIM2 capture (`np_hal_tim2_init`, `np_hal_tim2_get_capture`), the R-peak edge pair, impedance (4 symbols), and [OTP](GLOSSARY.md#otp) (`np_hal_otp_read_pubkey`).

**This is not something CMSIS vendoring can fix, and it is not the ST HAL.** The `np_` prefix is the giveaway: these are NeurOne-authored abstractions, declared `extern` at the top of each module. They are **defined only as test doubles inside the six Class C host-test files** — which is exactly why the host suite has always been green while the target image has never existed. Vendoring the full ST HAL, as phase 4's original wording ("Vendor STM32G0 CMSIS/HAL") anticipated, would not have defined a single one of them; the plan's phase-4 criterion was written without knowledge of this defect.

The gap is acknowledged in-tree, if obliquely: `firmware/safety_mcu/CMakeLists.txt` carries `-Wno-unused-parameter  # remove after HAL stubs filled in`. It also matches an established repository pattern — OI-ZA-01..04, OI-HRV-01..05, OI-PBM-01..08, OI-CVNS-01, OI-ANON-AES-01..05 are all "platform HAL stubs pending". SW-01 simply had no such [open item](GLOSSARY.md#open-item) until now.

**Not fixed here, and deliberately so.** These are the STM32G071 register drivers for stimulation GPIO, ADC, SPI and timers in **Class C** software. Writing them speculatively, without design review or bench validation, to make a CI leg go green would invert the purpose of the gate. Raised as **OI-SWCI-17**, and it is what phase 4's exit criterion had to be corrected around (§6).

> **CLOSED at phase 7 (2026-08-11) — see §4.4.2.** The platform layer exists in `firmware/safety_mcu/platform/`, `np_safety_mcu.elf` links, and the CI leg gates the image. The paragraph above is preserved as written because its reasoning still governs how phase 7 was built: the drivers touch real registers, and the behavioural claims are covered by a new host-test target rather than asserted. Bench validation remains outstanding — no hardware exists.

#### 4.4.2 Defect E is closed — the platform layer (2026-08-11, phase 7, closes OI-SWCI-17)

**`firmware/safety_mcu/platform/` supplies all 25 symbols across eight translation units** — clock/timebase, GPIO, ADC, SPI slave, TIM2 + R-peak capture, impedance, OTP, plus shared pin-configuration primitives. Written against the vendored CMSIS device headers with zero `HAL_*` and zero `LL_*` calls, consistent with OI-SWCI-06.

**Measured, on `arm-none-eabi-gcc 14.2.1`:**

| Property | Before phase 7 | After |
|---|---|---|
| `cmake --build …` (default target) | `rc=1`, 24 undefined `np_hal_*` | **`rc=0`, `Linking C executable np_safety_mcu.elf`** |
| `np_safety_mcu.elf` | never existed | **54,140 B**, `ELF 32-bit LSB executable, ARM, EABI5, statically linked` |
| `.bin` / `.hex` | never existed | 35,960 B / 101,208 B |
| flash (`text`+`data`) | — | **35,960 B of 131,072 (27.4 %)** |
| static SRAM (`data`+`bss`) | — | **824 B of 36,800 (2.2 %)** |
| undefined `np_hal_*` in image | 24 | **0** |
| Class C host-test targets | 6 | **7** (repo total 27 → 28), all passing |

**A second, independent link blocker was hiding behind Defect E.** The linker script's `.fault_latch` section could not link at all: `. = _fault_latch_start;` *inside* an output section that also carries `>SRAM` makes `ld` compute the section's size from the location-counter delta, so a 64-byte region read as `region 'SRAM' overflowed by 536870984 bytes`. Nothing had ever observed it because nothing had ever reached the linker script — Defect E stopped the build at symbol resolution, upstream. **Supplying the platform layer would not, by itself, have produced an image.** Fixed by moving the address to the output-section line (`.fault_latch _fault_latch_start (NOLOAD) :`), which sets the VMA without touching the size calculation. Placement and semantics are unchanged and verified by `nm`: the latch object lands at `0x20008FC0` = `ORIGIN(SRAM) + LENGTH(SRAM) - 64`. This is the §4.7 / OI-SWCI-21 lesson in its sharpest form — a defect that cannot be observed is not thereby absent, and closing the visible one is how the next one becomes visible.

**A third defect, in the restored CI step itself.** [CMake](GLOSSARY.md#cmake) gives a cross-compiled executable no suffix, so this target produced a file named `np_safety_mcu` while every document called it `np_safety_mcu.elf`. The image-size step phase 4 deleted was `find … -name '*.elf' | xargs -r arm-none-eabi-size`, and `find` matching nothing piped to `xargs -r` **exits 0** — restoring it verbatim would have restored precisely the "always passes while proving nothing" step §6 refused to leave in place. Fixed on both sides: `SUFFIX ".elf"` on the target, *and* an explicit file-count assertion in the workflow. Either alone would have been a single point of silent failure. **The same latent defect is still live on the Class B leg** — `np_bootloader` sets no suffix either, so `firmware-cross-build.yml`'s `Report image size` step has been reporting on zero files since it was written (**OI-SWCI-35**).

**Ten open contract questions, resolved or explicitly carried.** §4.4.1 listed ten things "not knowable from anything in this repository". Seven are answered in the driver that owns each, with reasoning recorded at the decision: bounded blocking/WCET (~10.8 µs per ADC conversion, ≈65 µs per 10 ms thermal sweep); `np_hal_get_tick_ms` torn-read safety (ARMv6-M guarantees single-copy atomicity for aligned 32-bit access — no masking needed, and this is why the counter is 32-bit and not 64-bit); out-of-range arguments (fail-safe per consumer); the impedance settling interval (**the HAL owns it**); capture before the first edge (zero); the `int state` domain (**non-zero = HIGH = disabled**, the safe half of the ambiguity on an active-LOW line); and SPI arrival semantics (per-type holding buffers, newest-wins, bad lengths counted and discarded). Question 8 (OTP failure signalling) is not fixable without a signature change, which phase 7 must not make. Question 9 (`np_hal_spi_send_frame`'s disposition) stays open as a protocol question, but the symbol is now **bound by a definition**, closing the "verified by nothing" gap §4.4.1 recorded. Question 10 is half-closed — see below.

**The reset-window hazard was real, and is the most consequential thing phase 7 found.** §4.4.1 recorded the header's note that between `np_hal_gpio_init()` and `np_gpio_mgr_init()` the enable lines are held disabled "by external pull-ups alone". Writing the driver showed that is not what the literal contract produces. At reset `ODR` is 0; switching `MODER` to output with `ODR` still 0 **drives the pin LOW**, which on an active-LOW line is a hard ENABLE on all ten channels until `np_gpio_mgr_init()` runs. An open-drain output at `ODR=0` sinks against the pull-up and wins. The driver therefore presets every enable HIGH via `BSRR` *before* switching `MODER`, a deliberate and documented deviation from "direction only" that does not change the logical state the header describes. The firmware-created window is gone; the silicon window between the power rail rising and the first instruction is a pull-up sizing question for the [PCB](GLOSSARY.md#pcb) review (**OI-SWCI-27**).

**Behaviour is now tested, not just declared.** §4.4.1's stated limit — "the guarantee is ABI, not behaviour… a driver implementing `np_hal_gpio_write_pin()` with `1 = enabled` compiles clean, links clean, and inverts every stimulation enable line" — is the gap a linked image does *not* close. `np_hal_platform_tests` (the seventh Class C target) compiles the **real driver sources** against a plain-C register file and asserts on the register writes they perform. **Verified by mutation, not by inspection:**

| Mutation | Outcome |
|---|---|
| Invert `np_hal_gpio_write_pin` polarity | **3 assertions fail** |
| Delete the `BSRR` preset (restore the reset-window hazard) | **2 assertions fail** ¹ |
| Drop the OTP erased-state translation | **1 assertion fails** |
| Make the SPI classifier accept any length | **6 assertions fail** |

¹ The first draft of this probe was negative ("`BSRR`'s reset half was never set") and this mutation **survived** it, because an un-written register also satisfies it — the probe could not distinguish "presets HIGH" from "does nothing". Rewritten as a positive assertion that the preset is observed. Recorded because it is the same failure shape as the vacuous-metric family in §4.7: a control case that passes for the wrong reason. A second instance was caught in the same suite — the ADC fail-safe test initially returned a constant tick, so `np_thermal_interlock_tick()`'s rate limiter returned early and *neither* the cut case nor its control ever polled a channel. Both now assert the read count first.

**The ADC fail-safe direction was measured, not chosen.** `np_hal_adc_read_channel` returns **0** on every error path. That is counter-intuitive — "0 means nothing was read" suggests a benign value — but `NTC_ADC[]` in `np_thermal_interlock.c` is *descending*, so 0 maps to 110 °C and **cuts**, while full-scale 4095 maps to 1 °C and does **not**. A driver returning `0xFFFF` on a timeout would suppress the thermal interlock on the exact fault it was reporting. The claim is verified by linking the real `np_thermal_interlock.c` into the test and asserting the enable bit, with the full-scale control proving the two extremes are not both "hot".

**What phase 7 did NOT do.** No bench validation — no hardware exists (pre-tooling design phase), so no register sequence, timing, or ohm value in this layer has been measured on silicon. The NTC pin map (**OI-SWCI-28**) and the *entire* impedance analog front end (**OI-SWCI-34**) are declared placeholders: nothing in this repository specifies an excitation source, sense amplifier or reference leg for the impedance check, so `NP_IMP_SENSE_R_OHM` is uncalibrated and the ohms returned rest on no measurement. The fail-safe *direction* holds regardless of calibration. `np_hal_rpeak.c` deliberately avoids TIM2 input capture because nothing in-tree records whether PA8 has a TIM2 alternate-function route — the vendored CMSIS headers carry register definitions only, never AF tables — so it uses EXTI, which is correct under either answer (**OI-SWCI-29**). Read the table at the top of this section as "it links and its unit tests pass", and no further.

**`-Wno-unused-parameter` retired.** §4.4.1 measured it as already dead and deliberately left the removal to phase 7 "with the drivers in hand". Removed: the platform layer uses every parameter it declares, and the suppression's only remaining effect would be to hide a genuinely ignored argument in a Class C interlock — precisely the diagnostic that matters most in a driver whose `channel` and `state` parameters decide whether stimulation is enabled. Rebuilt with `-Wall -Wextra -Werror`: 0 warnings.

#### 4.4.1 The contract is now single-sourced (2026-08-10, closes OI-SWCI-18)

**Defect E is still open. What changed is that the contract it is a contract *for* now exists in one place.** `firmware/safety_mcu/include/np_safety_hal.h` is the single declaration point for all 25 `np_hal_*` symbols. Every production module includes it; every host-test file that defines a double includes it too. `grep -c 'extern .*np_hal_' firmware/safety_mcu/src/*.c` totals **zero**.

Before it, each symbol was declared `extern` at the top of whichever module called it and defined again as a test double inside each host-test file that needed it. `np_hal_get_tick_ms` alone existed as **nine** independent copies of one contract — five declarations in `src/`, four definitions in `tests/`. This is the same shape as Defect C (§4.3) and Defect F (§4.5): one value, several places, kept equal by hand. It is resolved the same way — one source, everything else derived.

**Signatures were derived, not authored.** A parsed census over all 25 symbols across `src/` and `tests/` found **zero disagreements**, including across all nine copies of `np_hal_get_tick_ms`. Nothing had drifted yet; the header preserves each signature verbatim.

**Two counts, both correct.** The linker reports **24** undefined `np_hal_*` symbols while **25** are declared. The difference is exactly `np_hal_spi_send_frame`, which is declared in `np_safety_main.c` and **never called** — an unreferenced declaration produces no undefined reference. It appears to have been superseded by `np_hal_spi_send_reply()` when OI-CVNS-HUB-11 widened the reply window from 8 bytes to 38. It is retained verbatim in the header with that note, because "delete the dead TX path" and "the real TX path was never wired up" are materially different conclusions and only the OI-SWCI-17 design review can tell them apart. Every "24" elsewhere in this document is the linker's count and stands.

**What this bought, measured.** The property is demonstrated by holding one mutation constant and varying only whether the header exists — a test double's parameter type changed from `uint8_t` to `uint16_t` while the production declaration keeps `uint8_t`:

| Tree | Build | Warnings | Test run |
|------|-------|----------|----------|
| Before the header | `rc=0` | 0 | **35/35 PASS** |
| After the header | **`rc=1`** — `error: conflicting types for 'np_hal_adc_read_channel'` | — | never runs |

Before, that mismatch compiled, linked, and passed every assertion, while the double called into the module across an ABI the two sides did not agree on. In Class C software that owns every stimulation enable GPIO, that is undefined behaviour no test in the suite could see.

**What the header does NOT catch, stated precisely.** A change to a *return type* alone — `uint32_t` → `uint64_t` on `np_hal_get_tick_ms` — still compiles clean in all five consuming modules, because the implicit integer conversion at each assignment is legal C and `-Wconversion` is not enabled. It is caught at all four *definition* sites (`conflicting types`), which is where the real driver will be written, so the hazard is closed where it matters. But the header is not a substitute for `-Wconversion`, and this document should not be read as claiming it is.

**Scope of the guarantee — ABI, not behaviour.** What is single-sourced and compiler-checked is the *signature*: return type, parameter types, arity. The *behavioural* contract — units, polarity, blocking, buffer layout — is documented prose and is enforced by nothing. A driver implementing `np_hal_gpio_write_pin()` with `1 = enabled` has an identical signature, compiles clean, links clean, and inverts every stimulation enable line. §4.4.1 should not be read as broader assurance than that.

**Two propagation rules, now acceptance criteria for OI-SWCI-17.** (a) *The driver translation unit must include this header.* Nothing in CMake can compel it, and a `np_stm32g071_hal.c` that defines all 25 symbols without including the file links fine with wrong signatures — the original defect, with a header beside it looking like protection. (b) *The host-test doubles must never be added to the firmware link target.* This change has the side effect of making them ABI-guaranteed drop-in definitions for exactly the 24 undefined symbols — that is, the shortest path to a green and useless link. ISC-level probes prove the link fails today; only the prohibition prevents tomorrow. Both rules are written into the header banner as well, where the temptation will actually be felt.

**One symbol is bound by nothing.** `np_hal_spi_send_frame` has no call site and no test double, so unlike the other 24 its signature is checked by no consumer. "25 symbols single-sourced" is accurate about location and is 24-with-an-asterisk about verification. Annotated as such in the header.

**What remains for Defect E.** Everything: there is no implementation of any of the 25. The header's banner says so in terms, names OI-SWCI-17, and states the target image has never linked. It also carries an explicit, itemised list of **ten contract questions that are not knowable from anything in this repository** — blocking behaviour and [WCET](GLOSSARY.md#wcet) bounds for every symbol, `np_hal_get_tick_ms` torn-read atomicity on a Cortex-M0+ with no LDREX, out-of-range argument behaviour, who owns the `NP_IMPEDANCE_TEST_MS` settling interval, `np_hal_tim2_get_capture` before the first capture, the `int state` domain on an active-LOW enable line, SPI frame arrival and buffering semantics, OTP read-failure signalling, `np_hal_spi_send_frame`'s disposition, and the reset-state pull-up guarantees. That list is design-review input, not decoration: guessing any of them produces firmware that links, compiles clean, and is wrong.

**`-Wno-unused-parameter`: measured, reported, left in place.** §4.4 cites it as the in-tree acknowledgement of the gap. Measured on this branch by deleting the line and rebuilding: `rc=0`, **zero** `unused-parameter` warnings, zero warnings of any kind. It suppresses nothing today, because it exists for HAL *implementations* — which do not exist and which the header refuses. The header does not let it narrow, because there is nothing to narrow: the flag is already dead. It is deliberately retained rather than removed, since phase 7's first partially-implemented driver is exactly when unused parameters appear; retiring it should be a phase-7 decision made with the drivers in hand, not a side effect of this change.

Explicitly **not** done: no driver, and no stub implementation. A linkable image made of do-nothing drivers would be worse than no image, because the safety-MCU leg would go green while the firmware could not drive a single enable line. The gated CI target stays `np_safety_mcu_objs`, exactly as phase 4 left it, and `cmake --build … --target np_safety_mcu` still exits `rc=1` on 24 undefined symbols.

### 4.5 Defect F — duplicate `-specs=` on the safety MCU link line (CLOSED, phase 4)

Also unreachable behind Defect A, and hit before Defect E:

```
arm-none-eabi-gcc: fatal error: .../nano.specs:
  attempt to rename spec 'link' to already defined spec 'nano_link'
```

`-specs=nano.specs -specs=nosys.specs` appeared **twice** on the link line: once from `CMAKE_EXE_LINKER_FLAGS_INIT` in `firmware/cmake/stm32g071.cmake`, and again from `target_link_options` in `firmware/safety_mcu/CMakeLists.txt`. ARM GNU 14.2.1 rejects the repeat outright.

**Resolution: deduplicated, not version-guarded.** The toolchain file is the single source; the repetition is removed from the target. This is the same defect shape as Defect C — one value, two places to write it — and the same resolution: delete the duplicate rather than make both copies agree.

Worth recording that this one is toolchain-version-sensitive: it was measured on ARM GNU **14.2.1** locally, while CI pins **13.2.Rel1**, where the duplicate is tolerated. A CI-only investigation would not have found it, and it would have surfaced later as an unexplained red build on a toolchain bump — the failure mode §5.3's pinning rationale exists to avoid. Fixing it costs nothing and is correct on both versions.

### 4.6 Defect D — main firmware calls a symbol that does not exist (CLOSED, phase 5)

**Given its own subsection at Rev 7.** Defect D was discovered during phase 0 and recorded inline in §6.1 and in OI-SWCI-12, which is why §4's "six defects" count did not previously resolve to six headings. The content below is the same defect, relocated and completed with its resolution.

```
firmware/hub_control/modules/np_mod_pbm.c:112:9:
  error: implicit declaration of function 'np_pbm_dose_load_cal';
         did you mean 'np_pbm_dose_load_cal_stub'?
         [-Wimplicit-function-declaration]
```

`np_pbm_dose_load_cal` has no declaration and no definition anywhere in the tree. `np_hub_control` compiles with `-Wall -Wextra -Werror`, so the implicit declaration is a hard error. Measured on `143b023` with `-k 0` — keep-going, so every error surfaces rather than only the first — this was the **sole** error in the entire main-firmware super-project: 1 error, 0 warnings, 0 unresolved symbols, 0 missing headers.

**Resolution (2026-08-09, phase 5): call the real function once per zone, one wavelength row per call.** `np_pbm_dose_load_cal_stub()` is declared at `firmware/pbm/include/np_pbm_dose.h:28` — in a header `np_mod_pbm.c` already includes, which is why the compiler could suggest it. `np_mod_pbm.c` now reads:

```c
if (!s_cal_loaded) {
    for (uint8_t z = 0U; z < NP_HUB_ZONE_SLOT_COUNT; z++) {
        np_pbm_dose_load_cal_stub(s_cal[z]);
    }
    s_cal_loaded = true;
}
```

This is not a new idiom. It is the pattern `np_pbm_session.c:271-273` already uses over active sockets, and `np_pbm_fai.c:366` calls the same function on a single row. This one site was the outlier.

**The rename the compiler suggests is the wrong fix, and is recorded as rejected rather than left as an obvious-looking alternative.** The shapes differ:

| | Type |
|---|---|
| `s_cal` (`np_mod_pbm.c`) | `np_pbm_cal_t[…][NP_PBM_WL_COUNT]` — 2-D |
| stub parameter | `np_pbm_cal_t cal_out[NP_PBM_WL_COUNT]` — one row |

Measured: `np_pbm_dose_load_cal_stub(s_cal)` is rejected as `error: passing argument 1 … from incompatible pointer type [-Wincompatible-pointer-types]` under `-Werror`, so on this toolchain the compiler does stop it — it takes an added cast to get through. **What is on the other side of that cast is the reason to write it down:** the call would populate row 0 only and leave every remaining zone holding zeroed calibration. That is a dose-metering path — `np_pbm_dose_tick()` consumes `s_cal[slot]` to accumulate J/cm² per wavelength — so a silent partial initialisation there yields a wrong delivered dose, which is materially worse than the loud compile error it replaced. Regression-tested as mutant M2 in §6.6.

**The array's bound moved in the same change, because it was a documented rule violation one line from the defect.** `s_cal` was declared `[NP_PBM_ZONE_COUNT][NP_PBM_WL_COUNT]`, but every index into it — at the load site and at the `np_pbm_dose_tick()` site — is a hub slot guarded by `slot >= NP_HUB_ZONE_SLOT_COUNT`. The two macros are both `5` today, so nothing failed. But `np_pbm_config.h:147-154` says in terms that `NP_PBM_ZONE_COUNT` bounds the **retired** ZONE_ID resistor-ladder detection state machine *only*, and closes: *"Do NOT use it to size any session-descriptor / dose / drive / calibration array."* `s_cal` is a calibration array.

Rather than assert the equality with a `_Static_assert`, the declaration is bound by `NP_HUB_ZONE_SLOT_COUNT` — the macro that already indexes it — so the two are no longer required to stay equal and there is nothing left to assert. Same resolution as Defects C and F: one value, one place, delete the duplicate rather than make the copies agree.

**This half of the fix is not verifiable from any build output, and that is stated rather than implied.** Because both macros are `5`, reverting the bound still compiles clean — mutant M4 in §6.6 survives, deliberately. The compensating control is that the constraint is written where a reader changing either macro will meet it: in the comment on the declaration, and in `np_pbm_config.h` itself.

### 4.7 Measured limit of the main-firmware check: there is no SW-02 image to link

**Not a defect, and not fixed here — a property of the repository that phase 5's verification surfaced and that governs how §6 and §8 are worded.**

Phase 4 was caught by the gap between *compiles* and *links*, so phase 5's verification checked for a linked artifact rather than inferring one from a clean compile. The check found something different from Defect E's shape:

```
$ grep 'Linking C executable' build.log
[77/86] Linking C executable bootloader/np_bootloader; Generating np_bootloader.bin …

$ grep -c 'Linking C static library' build.log
13
```

**The cross-build links exactly one executable, and it is the bootloader.** Every SW-02 module — `np_hub_control`, `np_pbm`, `np_hrv_biofeedback`, `np_zone_announce`, `np_cervical_vns`, `np_sloreta_hdtdcs`, `np_anon`, `np_edf`, `np_factory_reset`, `np_uhdr_key`, `np_ota`, `np_crypto`, `np_freertos` — is archived to a `.a` and stops there. `firmware/hub_control/CMakeLists.txt:146` is `add_library(np_hub_control STATIC …)`, and the file's own header states the intended consumer:

```
#   add_subdirectory(firmware/hub_control)
#   target_link_libraries(np_application PRIVATE np_hub_control)
```

`np_application` does not exist in this repository. The same file says so again from the other direction at line 182: *"The MCUX [SDK](GLOSSARY.md#sdk) HAL is still provided by the parent application target."*

**The consequence for this plan is precise.** "Zero unresolved symbols" on the main-firmware leg is true, and it is **vacuous for SW-02** — no SW-02 link step runs, so nothing can be unresolved. SW-02 carries the same species of first-party HAL stub that Defect E records for SW-01: `np_mod_pbm_hal_pwm_set`, `np_mod_pbm_hal_ntc_read` and `np_mod_pbm_hal_pd_read` are declared `extern` at the top of `np_mod_pbm.c` (OI-PBM-HAL-01..03), alongside the OI-ZA-01..04, OI-HRV-01..05, OI-PBM-01..08, OI-CVNS-01 and OI-ANON-AES-01..05 families. **Defect E is visible only because SW-01 has an executable target; SW-02's equivalent gap is invisible for the opposite reason.** It is the same hazard behind a different symptom, and it does not become measurable until an application target exists.

Two things follow, and both are done rather than noted:

- §6's phase-5 row, §8's SW-02 traceability row, and the comment blocks on both promoted legs say **compiles**, never links. A green main-firmware check means every SW-02 translation unit compiled for the i.MX RT1062 under `-Wall -Wextra -Werror`. It does not mean an image exists.
- `np_bootloader` is **not** offered as the main-firmware leg's artifact. It is the bootloader's image, it is covered by the bootloader leg's own traceability row, and it has gated since phase 3. Counting it twice would make the main-firmware leg look like it verifies a link it does not.

Raised as **OI-SWCI-21**. Creating an `np_application` target is not CI work — it needs the platform layer and the MCUX SDK integration (OI-SWCI-20) that a real device bring-up entails, which is exactly the argument §4.4 makes for not writing Class C drivers to turn a leg green.


> **CLOSED at phase 8 (2026-09-01). `np_application` exists and links; see §4.8.** Everything above
> stays as written, because it is the record of what the check meant for five phases, and the
> wording of §6's phase-5 row, §8's SW-02 row and both promoted legs' comments was correct for that
> period. Two things in it are now false and are worth naming rather than leaving for a reader to
> infer: the cross-build links **two** executables, not one; and "zero unresolved symbols" on the
> main-firmware leg is a claim about SW-02, measured at **0 out of a starting 102**.
>
> The paragraph that has aged best is the argument for *why* this was not CI work — "it needs the
> platform layer and the MCUX SDK integration (OI-SWCI-20) that a real device bring-up entails,
> which is exactly the argument §4.4 makes for not writing Class C drivers to turn a leg green."
> Phase 8 vendored the SDK and did **not** write the drivers. What it wrote instead is a layer that
> halts, and §4.8.4 is the argument for why that is a different thing from a driver rather than a
> cheaper one.

### 4.8 The SW-02 application target — `np_application` links (2026-09-01, phase 8, closes OI-SWCI-20 and OI-SWCI-21)

**Measured, on `arm-none-eabi-gcc 13.2.1`:**

| Property | Before phase 8 | After |
|---|---|---|
| Executables linked by the cross-build | 1 (`np_bootloader`) | **2** (`np_bootloader.elf`, `np_application.elf`) |
| Static libraries archived | 13 | 15 (`np_platform` and `np_accel_shdr` added since §4.7 was written) |
| SW-02 unresolved symbols | **unmeasurable** — no link ran | **0**, from 102 at the first link attempt |
| `np_application.elf` | never existed | **126,224 B**, `ELF 32-bit LSB executable, ARM, EABI5, statically linked` |
| `.bin` / `.hex` | never existed | **48,208 B** / 135,639 B |
| Loadable image vs the bootloader's reservation | — | **48,208 B of 450,560 (10.7 %)** |
| `STAGING` region incl. `.bss` | — | 202,164 B of 450,560 (44.9 %) |
| `DTCM` | — | 8,496 B of 131,072 (6.5 %) |
| `__isr_vector` | — | **`0x20210000`** = `ORIGIN(OCRAM) + _app_load_offset`, exactly |
| Build warnings | 0 | **0** |
| Class B host-test targets | 23 | **24** (repo total 30 → 31) |

The 102 unresolved symbols at the first link attempt were 10 compiler-runtime and libm
(`__aeabi_*`, `memcpy`/`memset`/`memcmp`, `sinf`/`cosf`/`sqrtf`) and **92 first-party platform
seams** — the OI-PBM-HAL-01..03, OI-ZA, OI-HRV, OI-PBM, OI-CVNS and OI-ANON-AES families §4.7 named
as the ones that "can never be diagnosed by" the old leg. They are diagnosed now, and §4.8.4 is what
was done with them.

#### 4.8.1 The link found two defects that no amount of compiling could have found

**`np_crypto` and `np_ota_state` were not being built for this processor.** Measured with
`readelf -A` on 2026-09-01: `Tag_CPU_arch: v4T`, `Tag_ARM_ISA_use: Yes`, soft float. Not Cortex-M7,
not Thumb-only, not the hard-float ABI every other SW-02 object uses. The first link that included
them failed with `np_application.elf uses VFP register arguments, libnp_crypto.a(...) does not`.

The cause is a mechanism that works on one side of the repository and was never implemented on the
other. Both libraries deliberately set no CPU flags — they are shared between the Cortex-M7 and
Cortex-M0+ builds, and `firmware/crypto/CMakeLists.txt` says so in as many words: *"No CPU flags are
set here. The consuming project's CMakeLists sets CPU flags."* On the SW-01 side that is true,
because `cmake/stm32g071.cmake` supplies them through `CMAKE_C_FLAGS_INIT`. On the SW-02 side
`cmake/arm-none-eabi.cmake` had no such block, and CMake does not propagate a consumer's
`target_compile_options` into a library's own compilation, so there was nothing to supply them at
all. Fixed by adding the counterpart block, with the measurement in the comment.

**Why nothing had noticed.** The bootloader carries its own `np_signature.c` rather than depending
on `np_crypto` — deliberately, because `-nostdlib -nodefaultlibs` makes Monocypher unavailable — so
the only ARM image in the tree never linked either library. This is §4.7's own lesson with different
nouns, and it is the third time this document records it: *a defect that cannot be observed is not
thereby absent* (§4.4.2). Defect E hid the `.fault_latch` script defect; the absence of an SW-02
link hid this one.

**The second defect was a contradiction sitting in plain text.** `firmware/hub_control/CMakeLists.txt`
documents its intended consumer as `target_link_libraries(np_application PRIVATE np_hub_control)`
and says at line 199 that *"the MCUX SDK HAL is still provided by the parent application target"* —
while `firmware/CMakeLists.txt` called `np_hub_control` *"the top-level application target"*. Both
lines were in the repository, they said opposite things, and nothing compared them. `np_application`
now exists and the second comment is corrected.

#### 4.8.2 What was vendored, and the one thing that was refused

`firmware/vendor/mcux_sdk/` carries six files and a licence from tag `MCUX_2.16.000`: `MIMXRT1062.h`,
`MIMXRT1062_features.h`, `fsl_device_registers.h`, `system_MIMXRT1062.{h,c}` and
`gcc/startup_MIMXRT1062.S`. Byte-exactness was verified by two independent downloads and a recursive
byte comparison, with per-file SHA-256 recorded so the claim survives without network access — the
Class C standard from §9.3, applied here even though this component is Class B.

`core_cm7.h` and `cachel1_armv7.h` went into the **existing** `firmware/vendor/cmsis_core/` rather
than a second copy under the MCUX directory. The alternative was four byte-identical duplicates of
`cmsis_version.h`, `cmsis_compiler.h`, `cmsis_gcc.h` and `mpu_armv7.h`; two copies of one SOUP
component is worse than one component serving two SW items, because it doubles the surface to
justify and makes a future tag bump something that can be applied to one copy and not the other. The
core headers are disjoint (`core_cm0plus.h` reaches SW-01 only, `core_cm7.h` SW-02 only) and the two
builds are separate CMake projects with separate toolchain files, so neither can reach the other's by
accident. `cachel1_armv7.h`'s necessity was established by deletion, not by reading the `#if`, per
the `mpu_armv7.h` precedent.

**No peripheral drivers.** SW-02 makes zero `fsl_*` calls — verified by word-boundary grep, which
returns nothing outside comments — because the layer that would call them has not been written.
Vendoring drivers for a caller that does not exist means guessing the subset, and every guessed file
is SOUP surface to justify.

**No linker script, and this is the refusal worth recording.** Every MCUX linker script for this part
places `.text` at `0x60002400` for [execution in place](GLOSSARY.md#xip) from [FlexSPI](GLOSSARY.md#flexspi) [NOR flash](GLOSSARY.md#nor-flash). NeurOne has no FlexSPI
application image: the bootloader reads the application out of an [eMMC](GLOSSARY.md#emmc) bank into OCRAM staging and
jumps through the vector table it finds there. A vendored script that puts the image at
`0x60000000` is not a starting point to adapt — it is a plausible-looking file that would place the
image somewhere the bootloader never looks. `firmware/application/linker/app_imxrt1062.ld` is
NeurOne-authored instead.

#### 4.8.3 The duplication the application linker script cannot avoid, and what was done about it

`app_imxrt1062.ld` restates two numbers that `bootloader_imxrt1062.ld` owns — where staging begins
and how large it is. A GNU ld script cannot include another one, so the duplication is not
avoidable. **Defect C (§4.3) was this exact shape**, one number owned by a linker script and by C,
and the C copy omitted the 8 KiB stack. The lesson recorded there was not "never duplicate", which
is not always on offer; it was *if you must duplicate, make something fail*.

`np_app_link_agreement_tests` (the 24th Class B target) comment-strips both scripts, re-derives the
bootloader's staging size from the three terms it actually declares, and asserts the application's
constants against it. It also asserts two things a numeric comparison alone would miss: that the
`STAGING` region line is written **in terms of** those constants rather than in literals, and that
the bootloader's `_app_staging_size` is still **derived** rather than having been "simplified" back
to `440K`. Comment-stripping is not fastidiousness — both scripts *explain* the arithmetic in prose,
so a bare text probe matches the explanation rather than the assignment.

**Verified by mutation, not by inspection:**

| Mutation | Outcome |
|---|---|
| App `NP_APP_IMAGE_LENGTH` `440K` → `448K` (the Defect C value) | **fails** — "this is the Defect C shape" |
| App `NP_APP_LOAD_OFFSET` `64K` → `32K` | **fails** — staging begins elsewhere |
| Bootloader `_stack_size` `8K` → `16K` (app now stale) | **fails** — derived size no longer matches |
| Bootloader `_app_staging_size` replaced by the literal `440K` | **fails** — derivation gone |
| App `STAGING` region given literals instead of the constants | **fails, twice** — the constants were decoration |
| App `NP_OCRAM_ORIGIN` `0x20200000` → `0x20000000` | **fails** — the two disagree about OCRAM |

The fifth is the one worth keeping. Without it, every numeric assertion could pass while the region
line itself carried a literal, and the whole suite would be checking constants that placed nothing —
a control case that passes for the wrong reason, which is the vacuous-metric family §4.7 and §4.4.2
both record.

#### 4.8.4 The platform layer traps; it does not stub

94 symbols, 94 definitions, every one of them a call to `np_platform_unimplemented()`, which masks
interrupts and spins.

**Why not drivers.** §4.4's argument holds harder here than it did on SW-01. The hub
cluster-controller fan-out these seams would drive is unimplemented and carries nineteen open items
(OI-HUB-C01..C19); the hex-tile emitters the [PBM](GLOSSARY.md#pbm) seams would modulate are not selected
(OI-HEXTILE-02); the [EEG](GLOSSARY.md#eeg) net the impedance seams would read is not sized ([REG-1](GLOSSARY.md#reg-1)). A driver written
today would encode guesses about all three and would look, in the diff, exactly like one that had
been designed.

**Why not a plausible return value either.** This is the part that is not a restatement of §4.4. A
stub that answers `0`, or "not present", or "impedance OK" is the same trade as a fabricated driver
with the failure hidden instead of avoided, and several of these seams gate stimulation:
`np_mod_visual_hal_hall_lifted()` returning "not lifted", `np_mod_vns_hal_impedance_check()`
returning a passing value, or `np_proto_hal_get_proto_pubkey()` returning a zero key each converts a
missing driver into a **defeated interlock**. At the call site, a plausible stub is indistinguishable
from a driver that is wrong.

**Why halting is the right failure, and not merely a loud one.** It is the state the system is
already designed to enter. A halted [main processor](GLOSSARY.md#main-processor) stops `task_safety_heartbeat`'s 200 ms SPI
heartbeat; the safety MCU's 1.5 s [watchdog](GLOSSARY.md#watchdog) then cuts every stimulation enable line in under 50 ms
(CLAUDE.md §4.2, NP-FW-HUB-001 §2). That path is independently implemented, independently classified
Class C, and independently tested. Masking interrupts *first* is what makes it work — with them
enabled, SysTick keeps running and the scheduler keeps switching, so the heartbeat task would carry
on reporting a healthy main processor.

**The count is asserted, in the build.** `firmware/cmake/np_platform_census.cmake` counts the global
text symbols in `np_platform_stub.c.o` and fails unless the number equals
`NP_SW02_PLATFORM_SYMBOL_COUNT` in `np_sw02_platform_hal.h`. It is an equality, not a ceiling: a trap
disappearing means either a real driver landed (progress, which should be recorded) or a symbol left
the contract (a regression). Both are events. Mutating the constant `93 → 92` fails the build;
deleting one trap definition fails it **twice**, once at the census and once at the link.

Distance to a runnable image is therefore a figure the build prints — `SW-02 platform census: 93
seams trapped, 0 driven` — rather than something a reader has to reconstruct from the tree.

`-Wno-unused-parameter` is deliberately **absent** from this layer, and every stub casts its
parameters to `void` by hand. §4.4.2 retired that suppression from the SW-01 platform layer on the
reasoning that a silently ignored argument in a stimulation seam is the diagnostic that matters
most. A layer made entirely of stubs is where the suppression is most tempting and least affordable.

**The contract is single-sourced — for 32 of the 94.** `np_sw02_platform_hal.h` is the SW-02
counterpart of `np_safety_hal.h` (§4.4.1, OI-SWCI-18) and declares the 63 seams that had no header;
the other 30 are already single-sourced by the module header that owns them, and are deliberately
not restated. The stub file includes all nine headers, so the compiler — not the file — is what
compares declaration against definition. **What this did not yet cover, at phase 8:** the seams that
were *also* declared by an `extern` line inside the `.c` that calls them. Those local declarations
were redundant, but until they were deleted the compiler was comparing this header against the
definition and not against the caller — §4.4.1's finding on the SW-02 side, raised as
**OI-SWCI-40**. **Closed 2026-09-02; see §4.9**, which also corrects the count: 56 seams across 59
declaration sites in 11 translation units, not the 62 across twelve this phase estimated.

#### 4.8.5 Two things this phase measured and did not fix

> **Superseded in part by §4.10 (2026-09-02).** The [FlexRAM](GLOSSARY.md#flexram) finding below is CLOSED, and its framing
> was wrong in one respect worth keeping visible: the bootloader script's 512 KiB and the SDK's
> 768 KiB were never in conflict — `0x20200000` is the dedicated OCRAM2 array and the SDK figure is
> OCRAM2 plus the default-fuse FlexRAM above it. The half that was right, and that §4.10 acts on, is
> that both scripts asserted a partition nothing chose. The [DTCM](GLOSSARY.md#tcm) finding (OI-SWCI-42) is re-scoped
> rather than closed: `.bss` deliberately stays where this section put it.


**SW-02's static footprint does not fit the DTCM the SDK declares.** `.data` + `.bss` is
**162,436 B**; `m_data` in every MCUX linker script for this part is **128 KiB**. `.bss` in DTCM
overflows the region by 31,368 B and does not link. The four largest contributors are `ucHeap`
(65,536 — `configTOTAL_HEAP_SIZE`), [HRV](GLOSSARY.md#hrv)'s `s_session_pool` (51,804), and `np_module_map`'s `s_map`
and `s_nvram_scratch` (22,536 + 22,412).

`.bss` is therefore placed in the application's **own** staging reservation, which needs no
assumption that is not already in the bootloader's map: the application owns all 440 KiB once it is
running, the loadable image is 48 KiB of it, and `.bss` is `NOLOAD` so it costs region space and no
image bytes. The cost is real and is recorded rather than hidden — OCRAM is not tightly coupled, so
every access goes through the bus and the L1 D-cache instead of DTCM's single-cycle path. Which
buffers deserve DTCM is a partitioning decision that wants measurements behind it: **OI-SWCI-42**.

> **Corrected at phase 10 — see §4.12.1.** Three of the figures in this subsection do not survive re-measurement. The **162,436 B** is `.data` + `.bss` + the 8 KiB MSP stack, because it was taken from Berkeley-format `arm-none-eabi-size`, which folds allocated `NOLOAD` sections into its `bss` column; `.data` + `.bss` is **154,244 B**. **`s_map` and `s_nvram_scratch` are in no image** — `--gc-sections` drops them, here and at phase 8 — so 44,948 B of the four-largest list is sections that never shipped. And the **L1 D-cache is never enabled**, so the cost is uncached bus access rather than cached (**OI-SWCI-45**). The conclusion stands: `.bss` in a 128 KiB DTCM overflows by a measured 31,384 B, and the stack is genuinely a DTCM resident. What was wrong was the attribution, not the verdict.
The alternatives were worse: enlarging DTCM means configuring a FlexRAM partition nothing configures
(below), and shrinking `configTOTAL_HEAP_SIZE` is a product change made to fit a bring-up image.

**Nothing in this repository configures the FlexRAM partition.** The i.MX RT1062's ITCM/DTCM/OCRAM
split is set by fuses and `IOMUXC_GPR`, and no code in the tree touches it. The two declarations
in-tree do not agree: `bootloader_imxrt1062.ld` states OCRAM is 512 KiB at `0x20200000`, and the
MCUX linker script for the same part states 768 KiB at the same address. The bootloader's figure is
the conservative one, so nothing is currently wrong — but both scripts are asserting a memory map
that no code establishes. **OI-SWCI-39** — closed at phase 9, §4.10, though not in the shape stated
here: see the note at the head of this section.

**And one thing that is not a measurement but is the same species.** There is no board-level clock
configuration in the boot path. `BOARD_BootClockRUN()` lives in the SDK's board files, which are not
vendored because no NeurOne board exists to configure for. `SystemInit()` disables the watchdogs,
enables the I-cache and sets `SystemCoreClock` to the SDK's `DEFAULT_SYSTEM_CLOCK`; it does **not**
bring the [PLLs](GLOSSARY.md#pll) up to the 600 MHz `FreeRTOSConfig.h` assumes for `configCPU_CLOCK_HZ`. Every [FreeRTOS](GLOSSARY.md#freertos)
tick and timeout in the image is therefore derived from a clock nothing has established.
**OI-SWCI-41.**

> **Superseded in part by §4.10 (2026-09-02).** Leaving this as prose was wrong on two counts: it was
> the one missing driver the §4.8.4 census did not count, and nothing would have caught a clock that
> was configured *wrong* rather than not at all. The boot path now configures the clock through a
> counted seam and verifies it against the CCM before starting the scheduler. The half that needs a
> board — the configuration step itself — is still open.

#### 4.8.6 A defect in this phase's own CI step, caught by running it

Every assertion added to `firmware-cross-build.yml` was run locally before being committed, which is
the discipline `safety-mcu-ci.yml` records for the same reason. It paid immediately. The step that
asserts the trap layer is present in the image was written as:

```bash
arm-none-eabi-nm "$elf" | grep -q ' T np_platform_unimplemented$'
```

Under `set -o pipefail` **this fails on an image that contains the symbol**: `grep -q` exits on the
first match, `nm` dies of SIGPIPE, and `pipefail` promotes that 141 to the pipeline's status. A step
that reports a failure for a symbol that is present is worse than no step at all — it is the
inverse of the `xargs -r` family, passing-while-proving-nothing turned into failing-while-proving-nothing.
Fixed by writing the symbol table to a file first.


#### 4.8.7 The PBM HAL was a plausible stub inside the image (2026-09-28, census 101 → 119)

§4.8.4 says every SW-02 platform seam traps. For eighteen seams that was not true. The 1064 nm
[smart-module](GLOSSARY.md#smart-module) PBM library (`firmware/pbm/`) calls its hardware through `np_pbm_hal.h`, and
`PBM1064_SOURCES`, the target `np_pbm` library, contained `src/np_pbm_hal.c`. That file is the
host-test double, and its own header says "Do NOT call these stubs in production firmware".
`np_application` links `np_pbm` with `--whole-archive`, so every `np_pbm_hal_*` symbol the image
references resolved to a plausible answer: `np_pbm_hal_i2c_probe()` ACKed socket 0, the [I2C](GLOSSARY.md#i2c) read and
write seams served a 14-byte RAM register file, `np_pbm_hal_safety_mcu_enable()` returned `NP_PBM_OK`,
the [photodiode](GLOSSARY.md#photodiode) ADC returned nominal counts, and `np_pbm_hal_shdr_log_fault()` discarded its entry.
The census could not see this, because it counts definitions in `np_platform_stub.c`, and these
symbols never needed one.

**Measured on the pre-change image** (`arm-none-eabi-gcc`, `cmake --build` on `firmware/`):

- The link map pulls in `pbm/libnp_pbm.a(np_pbm_hal.c.obj)` under `--whole-archive`.
- After `--gc-sections`, five `np_pbm_hal_*` symbols survive in `np_application.elf`:
  `adc_read_zone_id`, `adc_read_pd`, `i2c_write`, `i2c_read` and `i2c_probe`. All five came from
  `np_pbm_hal.c`.
- Across the whole-archive objects (`np_pbm_detect/drive/dose/session/t2_combined/fai.c`,
  `np_mod_pbm.c` and `np_pbm_socket_telem.c`), **18** distinct `np_pbm_hal_*` symbols are referenced.
  All 18 must resolve, because symbol resolution runs before garbage collection.

**What changed.**

1. `src/np_pbm_hal.c` is removed from `PBM1064_SOURCES`. It still builds into
   `np_pbm_session_desc_tests` and `np_pbm_cal_bridge_tests`, and nowhere else.
2. `np_platform_stub.c` defines the 18 as `NP_PLATFORM_TRAP()` traps. It includes `np_pbm_hal.h`,
   which becomes the eleventh module header in the contract, so the compiler compares each trap
   against the declaration.
3. `NP_SW02_PLATFORM_SYMBOL_COUNT` goes **101 → 119**. These symbols were always owed. This change
   makes them visible to the census; it does not add new debt.

`np_pbm_hal_tia_gain_boot_init()` is declared in the same header but has no caller in the image, so
it is not owed and not trapped. `np_pbm_hal_adc_read_zone_id()` is marked RETIRED in the header
(NP-HW-HUB-001 Rev 3), but `np_mod_pbm.c` and `np_pbm_detect.c` still call it, so it still has to
resolve. It now resolves to a halt.

**Measured after.** `SW-02 platform census: 119 seams trapped, 0 driven`. `np_pbm_hal.c` does not
appear in `np_application.map`. The five surviving symbols are all attributed to
`np_platform_stub.c.obj`, and each disassembles to a `bl np_platform_unimplemented`. All 55 host
tests pass, including the two that still link the double.

**Falsified both ways.**

- With `src/np_pbm_hal.c` put back into `PBM1064_SOURCES`, the link fails with **18**
  `multiple definition of 'np_pbm_hal_…'` errors. The double cannot return without someone
  noticing.
- With the constant set to 118, the census fails with `trap count is 119`.

**A defect in the census, found while falsifying it.** `firmware/platform/CMakeLists.txt` reads the
constant with `file(READ)` at configure time, but did not register the header as a configure
dependency. So editing only the constant did not re-run CMake, and an incremental build kept
asserting the old value. This was observed: after the header was restored to 119, the census still
failed at `EXPECTED=118`. The same mechanism passes a constant that nobody has checked. CI configures
from scratch, so the required legs were never exposed. Fixed with
`CMAKE_CONFIGURE_DEPENDS` on `np_sw02_platform_hal.h`. After the fix, editing the constant alone
prints `Re-running CMake...` and the census tracks the edit in both directions.

**Not done here.**

- `np_pbm_fai.c`, the [FAI](GLOSSARY.md#fai) harness, is still in the target library. Its assertions were written
  against the double's answers.
- `np_mod_pbm.c` still calls the retired zone-ID seam.

Both are now visible as traps, which is the purpose of the census. Neither is fixed by this change.

#### 4.8.8 The first driven seams (2026-12-01, census 133 → 130, `OI-RESET-01`)

Until 2026-12-01 every seam this layer owed was a trap. The factory reset's two R-5 seams,
`np_factory_reset_hal_erase_group_sectors()` and `np_factory_reset_hal_erase_range()`, and R-7a's
`np_factory_reset_hal_purge_unmapped()` are now drivers, in `firmware/platform/src/np_platform_emmc.c`.
They run on the bootloader's eMMC driver, `firmware/bootloader/src/np_emmc.c` (deleted in Rev 82, §4.20), which `np_platform`
compiles from its one source with `NP_EMMC_WITHOUT_RPMB` (the [RPMB](GLOSSARY.md#rpmb) binding, and the key, [HMAC](GLOSSARY.md#hmac) and
entropy seams behind it, are the bootloader's). The driver's sequences are host-tested in
`np_emmc_proto.h`, `np_emmc_sanitize.h`, `np_emmc_erase_range.h` and `np_usdhc_clock.h`
(`REQ-SW02-13`, `-17`, `-18`, `-19`), and none of it has run on silicon (`FAI-RESET-01`).

**The census still counts traps only.** It counts the global text symbols of `np_platform_stub.c`, so
a driven seam leaves the count by construction, and `NP_SW02_PLATFORM_SYMBOL_COUNT` goes from 133 to
130. The census message and the CI step no longer print "0 driven", which stopped being true; they
say that driven seams are outside the count. **Measured after:** `SW-02 platform census: 130 seams
trapped`; `np_application.elf` links with 0 unresolved symbols, text 108,857 → 111,789 B; the three
seams resolve to `np_platform_emmc.c`; `np_bootloader.elf` text 21,720 → 22,376 B.

**Falsified both ways.** With the constant at 131 the census fails with `trap count is 130`. With
`np_factory_reset_hal_purge_unmapped()` put back into `np_platform_stub.c` as a trap, the census fails
with `trap count is 131` before the link is reached.

**What it does not cover.** The driver keeps its state in file-scope statics and takes no lock, so it
is safe only while the factory reset is its one caller in the application. The session-log backing
and the [UHDR](GLOSSARY.md#uhdr) file seams, which will also use the eMMC, still trap; they need a lock or one owning task
first (`OI-RESET-01`).

#### 4.8.9 The TRNG seams driven (2026-12-03, census 130 → 126, `OI-RESET-04`)

`np_factory_reset_hal_trng_generate()`, `np_warranty_hal_trng_generate()`, `np_uhdr_hal_trng_generate()` and
`np_anon_hal_trng_generate()` are drivers, in `firmware/platform/src/np_platform_trng.c`, on the bootloader's [TRNG](GLOSSARY.md#trng)
driver `firmware/bootloader/src/np_trng.c`, which `np_platform` compiles from its one source as it does `np_emmc.c`
(§4.8.8). The bootloader's `np_entropy_get()` uses the same driver (`np_entropy_trng.c`, which replaces
`np_entropy_unbuilt.c`). Configuration, read and health tests are in `np_trng.h` and host-tested
(`np_bootloader_trng_tests`, `REQ-SW02-20`).

**Measured after:** `SW-02 platform census: 126 seams trapped`; `np_application.elf` links with 0 warnings, text
111,789 → 113,217 B; `np_bootloader.elf` text 22,376 → 23,328 B. With the constant at 127 the census fails with
`trap count is 126`. The UHDR and anonymisation seams are not in the image because nothing in it calls them yet;
`--gc-sections` drops them, as it would a trap.

#### 4.8.10 R-6 and R-7 driven (2026-12-03, census 126 → 124, `OI-RESET-02`, `OI-RESET-03`)

`np_factory_reset_hal_zero_shdr()` and `np_factory_reset_hal_zero_config()` are drivers in
`firmware/platform/src/np_platform_emmc.c`, on the shared driver's new `np_emmc_zero()` (`REQ-SW02-21`).

**Measured after:** `SW-02 platform census: 124 seams trapped`, falsified at 125 (`trap count is 124`);
`np_application.elf` links with 0 warnings, text 113,217 → 118,117 B, of which 4,096 B is the block of zeros the
writes are made from.

#### 4.8.11 The anonymisation seams removed (2026-12-12, census 124 → 120, `NP-FW-ANON-001` `OI-ANON-07`)

> **Rev 65 (2026-12-12) — the census falls by four because the seams' module is gone, not because they were
> driven.**

Research anonymisation runs in the app, written once in [Rust](GLOSSARY.md#rust) in `common/npps-core` (the user, 2026-12-11,
`NP-FW-ANON-001` §1), so `firmware/anon/` was called by nothing and is removed with its tests. Its four traps in
`np_platform_stub.c` (`np_anon_hal_aes_ctr_crypt()` and the three Scratch calls `np_anon_hal_emmc_read_scratch()`,
`_write_scratch()` and `_sanitize_scratch()`) left the contract with it, and so did its TRNG driver
`np_anon_hal_trng_generate()` in `np_platform_trng.c` (§4.8.9), which was never counted. `NP_SW02_PLATFORM_SYMBOL_COUNT`
is 120, `np_application` no longer links `np_anon_scratch`, and the cross-build's relevance list no longer names
`firmware/anon/**`. Nothing in the application image called the module, and `--gc-sections` had already dropped it
(§4.8.9), so that image should not change. The bootloader does: its recovery branch for an interrupted run
(`NP_SNVS_ANON_IN_PROGRESS`, `SNVS_LPGPR2`) is removed, and B-1 still erases Scratch on every boot (`EMMC-SCR-01`),
which OTA staging relies on.

**Measured after:** the cross build needs the ARM toolchain, so the figures are the CI run's
(`firmware-cross-build.yml` on this change).

### 4.9 The contract is single-sourced against the caller too (2026-09-02, closes OI-SWCI-40)

§4.8.4 left the SW-02 contract single-sourced against the **definition** and not against the
**caller**: `firmware/platform/src/np_platform_stub.c` includes the headers, so a trap that
disagrees with `np_sw02_platform_hal.h` is a compile error, but every calling `.c` still carried its
own `extern` line and was therefore compared against nothing. This closes that, by the same
mechanism §4.4.1 used on SW-01 and for the same reason.

**The count in OI-SWCI-40 was wrong, and the correction is a measurement.** The item said 62 of the
63 seams; the parsed census finds **56 distinct seams across 59 declaration sites in 11 translation
units**, and 7 of the 63 had no local `extern` at all (the `np_config_*`, `np_imu_*` and
`np_shdr_write_accel_*` families, none of which has a caller in `firmware/hub_control`). Phase 8's
"62" and its "twelve translation units" are left standing in §4.8's record as written, with this
paragraph as the correction — the same treatment §4's measured-results table gets.

**A census over all 56 found zero pre-existing disagreements.** Every local declaration matched the
header verbatim, parameter names included, across all three symbols declared in more than one file
(`np_mod_cvns_hal_now_ms` in three). Nothing had drifted *yet* — which is the same result §4.4.1
recorded on SW-01, and it is worth stating in the same words: this is the value of doing it before a
driver exists, not evidence that it did not matter.

**What it would have cost, measured rather than argued.** On the pre-change tree, changing
`np_mod_eeg.c`'s local declaration of `np_mod_eeg_hal_read_impedance()` from `float` to `int` — the
definition returns `float` — built **rc=0** and **linked rc=0**, 0 warnings, in an image CI gates on
zero unresolved symbols. C has no mangling and the two declarations were in different translation
units, so nothing in the toolchain was in a position to object. That is not a style defect; it is a
silently misread impedance in a seam whose consumers gate contact confirmation.

#### 4.9.1 What changed

Fifty-nine `extern` declarations deleted from 11 files, each replaced by an include of the header
that already declared the symbol. Three host-test files that **define** doubles for these seams now
include it too, so drift is a compile error in both directions — the caller's and the definition's —
which is the half §4.4.1 records as the reason a header beat a shared test-double translation unit.

Two things came with it that are not deletions:

- **`np_led_state_t` was defined twice.** §4.8.4 moved the enum into the header because the type is
  part of `np_hal_status_led_set()`'s ABI, but the copy in `np_hub_control_main.c` outlived the move,
  because nothing compared them. Deleting the local `extern`s is what surfaced it.
- **The OI-CVNS-HUB-09 contract prose moved to the header.** The asynchronous start/poll semantics of
  the CVNS impedance seams — start once, poll each tick, `kohm_out` untouched while in flight — were
  stated beside one of three callers. A contract stated beside one caller is a contract the other
  callers and the definition never see, so it moved to the declaration.

`firmware/hub_control/CMakeLists.txt` gains the header's directory (and `../shdr/include`, which
`np_accel_shdr.h` comes from) on the cross library and on the three host-test targets that compile an
affected file. The `np_platform` **library** is deliberately still not linked into any host test, and
the CMake comment says why: its definitions are traps that halt the process, so linking it would
replace each suite's own doubles and kill every one at its first HAL call. Declaring the seams is the
part that buys the compile-time check; defining them is the part that would break the tests.

#### 4.9.2 Verified

The image is **byte-for-byte what phase 8 measured**: 0 unresolved symbols, `.bin` 48,208 B,
`__isr_vector` at `0x20210000`, census `93 seams trapped, 0 driven`, 0 warnings under
`-Wall -Wextra -Werror`. That is the expected result and is the point of reporting it — this change
moves declarations and nothing else, so any movement in those figures would have meant it had done
something it did not intend. Host suites **31/31**, unchanged.

All 11 changed translation units were compiled, not just the 3 the host suites reach: the other 8
exist only in the cross build, and checking this by host tests alone would have verified a quarter of
the change.

**Demonstrated by mutation, holding the mutation constant across the change** — §4.4.1's method:

| # | Mutation | Before | After |
|---|----------|--------|-------|
| M1 | A test double's parameter type disagrees with the production contract (`uint16_t` → `uint32_t`) | **rc=0, 0 warnings, 1/1 passed** | `error: conflicting types` |
| M4 | A caller's declaration disagrees with the definition (`float` → `int` return) | **rc=0, and it LINKED** | `error: conflicting types` |
| M2 | A caller drops an argument | error | error |
| M3 | A caller passes a pointer where a scalar is declared | error | error |
| M5 | A header return type widens (`uint32_t` → `uint64_t`) | — | error **at the definition site only** |

M2 and M3 are controls and are recorded **because they do not discriminate**: a local `extern` is
still a prototype, so arity and pointer/scalar errors were caught before this change too. M1 and M4
are the ones that moved, and M4 is the one that matters — it compiled *and linked* before.

**M5 is a negative result and is stated as one.** Widening a return type in the header is caught in
`np_platform_stub.c`, where the definition is, and in **none of the three calling modules** — the
implicit conversion at each assignment is legal C and `-Wconversion` is off. This is exactly the
limit §4.4.1 recorded on SW-01: the guarantee is caught where the driver will be written, which is
where it matters most, but the header is not a substitute for `-Wconversion`.

#### 4.9.3 The gate — `scripts/check-platform-seam-decls.ts`

The property was expensive to establish and is one careless `extern` from being lost for that
symbol, in a file nobody re-reads. `grep` totalling zero is a claim in a document; this makes it a
check. It covers **both** contracts — the 63 SW-02 seams and the 25 SW-01 seams §4.4.1 established,
whose zero has been asserted only in prose since 2026-08-10 — for 88 seams over 39 translation units.

The seam names are **parsed from the headers at run time and never listed in the checker**. A
restated list would be the one-value-two-places shape of Defects C and D, inside a checker written to
enforce single-sourcing, and it would fail the wrong way: going quiet as seams were added.

Falsified in both directions, and the falsification is kept and re-run rather than done once by hand:
eight self-test cases covering a re-added `extern` on each side, a drifted multi-line one, a
commented-out one that must **not** be reported, an `extern` for a symbol no header declares (out of
scope — see below), and both vacuity cases, a missing header and an empty source tree, which must
fail rather than pass on finding nothing. Against the real tree it exits 1 on the pre-change tree
(59 violations, every one named with its file and line) and 0 after.

#### 4.9.4 What this deliberately does not cover

Scanning for local `extern`s turned up a second and larger family: **84 symbols declared by an
`extern` inside a `.c` that no header declares at all** — the `np_mod_*_{init,detect,control,
shutdown,telemetry}` registration entry points of 17 module drivers, plus `np_ed25519_verify`, which
*does* have a header (`np_crypto.h`) and is one line from the same fix. These are the module-registry
idiom, and several files say so in as many words: *"module drivers expose no per-module header"*.

They are **not** in scope here and the gate does not report them, for a reason worth stating: there
is no declaration to compare against, so there is nothing a build could assert beyond "a header ought
to exist" — which is a design decision about how the registry publishes its modules, not a build
property. Folding it in would also have made a 59-line deletion into a new-header-per-module change
across 17 drivers. Raised as **OI-SWCI-43**.
### 4.10 The FlexRAM partition — a memory map nothing established (2026-09-02, phase 9, closes OI-SWCI-39)

> **Rev 88 (2026-12-23) — history.** This section describes the i.MX RT1062. Its code (`np_flexram.c`), its test and `bootloader_imxrt1062.ld` are
> removed. The STM32N657's DTCM needs no register write (§4.16.1), and its memory map is §4.18's.

§4.8.5 recorded that **nothing in this repository configures the i.MX RT1062 FlexRAM partition**,
and that the two in-tree declarations of the resulting map did not agree: `bootloader_imxrt1062.ld`
states OCRAM is 512 KiB at `0x20200000`, the MCUX linker script for the same part states 768 KiB at
the same address. It called the bootloader's figure "the conservative one", so "nothing is currently
wrong", and left it.

Both halves of that turn out to need correcting, and in opposite directions.

#### 4.10.1 The disagreement is not one, and the thing that is wrong is worse

`0x20200000` on this part is **OCRAM2** — a dedicated 512 KiB array that is *not part of FlexRAM at
all*. The FlexRAM OCRAM aperture begins exactly where OCRAM2 ends, at `0x20280000`. The SDK's
`m_data2 (RW) : ORIGIN = 0x20200000, LENGTH = 0x000C0000` is therefore the **composite of both**
under the default eFuse split: 512 KiB of OCRAM2 plus the 256 KiB of FlexRAM the default partition
maps above it. 512 + 256 = 768. The two numbers never described the same memory, so there was never
a contradiction between them, and "the bootloader's figure is the conservative one" was true for a
reason other than the one given — it is not a smaller estimate of the same region, it is an exact
statement about a different one.

That correction removes the alarming-looking half of the item and leaves the half that actually
matters, which §4.8.5 stated and then under-weighted: **both scripts assert a partition that no code
chooses.** The ITCM/DTCM/OCRAM split was whatever the eFuses said. A fuse-set partition is not
thereby wrong — the defect is that it was not a NeurOne decision, was not written down, and could not
be checked. It is the assumption `app_imxrt1062.ld`'s 128 KiB DTCM, `bootloader_imxrt1062.ld`'s
memory map and `np_config.h` all rested on, and it was the only one of the three with no owner.

This is §4.4.2's lesson in a fourth setting: *a defect that cannot be observed is not thereby
absent*. Here it could not even be stated, because the quantity it is about had no name in the tree.

#### 4.10.2 The decision, and why it is derived rather than preferred

    ITCM 0 banks  ·  DTCM 16 banks (512 KiB)  ·  FlexRAM OCRAM 0 banks

FlexRAM is 16 banks of 32 KiB — 512 KiB in total, and that figure is taken from the vendored
`MIMXRT1062_features.h` (`FSL_FEATURE_FLEXRAM_INTERNAL_RAM_TOTAL_BANK_NUMBERS` 16,
`..._BANK_SIZE` 32768) rather than from a datasheet reading, so it is checkable in the tree. Each
bank goes to ITCM, DTCM or the FlexRAM OCRAM aperture. Exactly three regions can consume banks, and
two of them have nothing to consume:

| Region | Base | What either linker script puts there |
|---|---|---|
| ITCM | `0x00000000` | **Nothing.** The bootloader executes from OCRAM2 where the ROM loaded it; the application executes in place from the OCRAM2 staging area `load_and_jump()` copies it into. Neither image has `.text` in ITCM, and putting one there would be a change to the boot architecture, not to a constant. |
| DTCM | `0x20000000` | The application's `.data` and its MSP stack. **The only claimant.** |
| FlexRAM OCRAM | `0x20280000` | **Nothing.** No section in either script addresses it, and none needs to: the 440 KiB OCRAM2 staging reservation is 10.7% used by the loadable image, so a future [DMA](GLOSSARY.md#dma) or buffer pool has room without taking a bank from DTCM. |

So every bank goes to the one region anything in this repository links into. The alternative —
assigning banks to `kFLEXRAM_BankNotUsed` because today's image does not fill 512 KiB — is a decision
to shrink the device's usable RAM to fit a bring-up artifact, which is precisely the reasoning
§4.8.5 rejected when it declined to shrink `configTOTAL_HEAP_SIZE` for the same reason.

**One consequence closes the item's own stated complaint.** With zero FlexRAM OCRAM banks, OCRAM2 is
the *only* OCRAM, so `0x20280000` upward is unmapped and the bootloader script's `LENGTH = 512K`
stops being "currently right by being conservative" and becomes exact by construction. That is the
difference OI-SWCI-39 asked for, and it is a property of the partition rather than a comment about
it.

#### 4.10.3 Where the code lives, and why it is safe to run

`firmware/bootloader/src/np_flexram.c`, called **first** in `Bootloader_Reset()` — a new step B-0,
ahead of the watchdog disable.

*Why the bootloader.* The application's SDK `Reset_Handler` sets MSP from `__isr_vector[0]`, which
`app_imxrt1062.ld` places at the top of DTCM, and then copies `.data` into DTCM — both before its
first C statement. DTCM must therefore already exist at the size the application was linked for, and
the bootloader is the only code that runs earlier.

*Why first.* The property worth having is "no code runs before the memory map is established". Placed
first, that is checkable by reading the top of one function; placed anywhere else, it is an argument
about every statement that precedes it. Ahead of the watchdog disable deliberately: three register
writes cannot outrun a watchdog the ROM has just been running itself, and if they somehow hang, a
live watchdog resets the device rather than leaving it dark.

*Why reassigning banks from running code is safe.* Reassignment discards a bank's contents, so this
holds only if nothing live is in FlexRAM — and for the bootloader that is **a property of its linker
script rather than a promise**: `bootloader_imxrt1062.ld` declares exactly one `MEMORY` region, and
it is OCRAM2, which is not FlexRAM. Code, `.data`, `.bss`, `.usb_qh`, the staging reservation and the
stack are all inside it. There is no second region a section could have landed in. The script now
says so where a future edit would see it.

#### 4.10.4 The registers, and a gap in the vendored header

The write sequence is stage-then-commit: GPR17 (bank assignment) and GPR14 (TCM window sizes) first,
then the single GPR16 write that enables the DTCM interface and switches allocation from the eFuses
to GPR17. Both GPR14 and GPR16 are read-modify-written, GPR16 for a sharper reason than tidiness:
bits 31:7 are `CM7_INIT_VTOR`, and a blind store would clear the reset vector-table address, with the
symptom appearing at the *next* reset, in a different image, with nothing to connect it to this
write.

**The fields being written are not in the vendored MCUX 2.16.0 header.** `MIMXRT1062.h` defines
exactly two GPR16 fields — `FLEXRAM_BANK_CFG_SEL` at bit 2 and `CM7_INIT_VTOR` at 31:7 — and no
`CM7_CFGITCMSZ`/`CM7_CFGDTCMSZ` in GPR14 at all; bits 0 and 1 of GPR16 and 23:16 of GPR14 are simply
absent from it. (The same is true of the MIMXRT1052 header, so it is not a per-part omission.) The
SDK's own `FLEXRAM_AllocateRam()` writes only GPR17 and GPR16 bit 2 and never touches the window
sizes, which is why it needs neither. NeurOne sizes the windows to the banks actually backing them
rather than opening both to the 512 KiB maximum, because a window wider than its backing turns a wild
pointer into a FlexRAM access error at an address that looks like ordinary RAM.

So the three fields are transcribed from IMXRT1060RM into `np_config.h`, corroborated against
shipping RT1062 firmware, and **the transcription is asserted rather than trusted**:
`np_bootloader_flexram_tests` checks the two GPR14 masks, that they do not overlap, that the largest
legal code fits each, and that the three GPR16 control bits are 0, 1 and 2. If a future SDK bump
starts defining them, the duplicate must be deleted rather than left to diverge — OI-SWCI-40's shape,
recorded next to the constants.

#### 4.10.5 One fact, four declarations, and what makes disagreement fail

The partition is now stated in `np_config.h` (what the code writes), `bootloader_imxrt1062.ld`,
`app_imxrt1062.ld`'s `NP_FLEXRAM_DTCM_SIZE`, and implicitly in the linked artifact. A linker script
can include neither another script nor a C header, so the duplication is unavoidable and §4.3's
answer applies: *if you must duplicate, make something fail.*

It fails in four places, and the reason there are four is that each catches something the others
cannot:

1. **`np_app_link_agreement_tests`** (host, +5 cases) — now `#include`s `np_config.h` rather than
   parsing it, since the third copy is C and the compiler reads C better than that file's parser
   does. It checks the header's counts for self-consistency, both scripts' declarations against the
   header, that OCRAM2 ends exactly where the FlexRAM aperture begins, and that the DTCM region's
   `LENGTH` is *written as* `NP_FLEXRAM_DTCM_SIZE` rather than a literal that would leave the checked
   constant as decoration.
2. **`np_bootloader_flexram_tests`** (host, new — the 25th Class B target) — the GPR17 packing and
   GPR14 codes against hand-worked oracles, including the asymmetric cases that a uniform split
   cannot catch because `0x55555555` and `0xAAAAAAAA` are palindromes.
3. **Three link-time `ASSERT`s** in the bootloader script — banks sum to 16; FlexRAM OCRAM stays
   zero, because assigning one silently makes the OCRAM region a description of a prefix; DTCM is
   non-zero, because a partition without it produces an image that faults before `main()`.
4. **Two CI steps on the ARTIFACTS** — that `np_flexram_apply_partition` survived `--gc-sections` in
   the bootloader image (it is one call from one function; dropping it would still link, still fit
   48 KiB, and still boot, with the application then linked for a DTCM nobody asked the fuses for),
   and that `__StackTop` in `np_application.elf` sits at DTCM base plus the partition's DTCM size,
   recomputed in the step from `np_config.h` so the step cannot become a fifth copy.

Every one was mutation-tested before commit, as §4.8.6 requires: the DTCM size changed in each of the
three files in turn, the region `LENGTH` replaced by a literal, the bank fill order reversed, and the
window-code table shifted by one. Each mutation failed the check that owns it, with the number
printed.

#### 4.10.6 What this phase deliberately did NOT do

**`.bss` did not move into the new DTCM.** §4.8.5 put it in the staging reservation because it did
not fit the SDK's 128 KiB and said, in the linker script, that the alternative "means configuring the
FlexRAM partition that NOTHING in this repository configures (OI-SWCI-39)". That blocker is gone:
162,436 B of `.data` + `.bss` fits 524,288 B three times over (the figure is phase 8's and is corrected
to 154,244 B in §4.12.1), and OI-SWCI-42's framing — *which*
buffers deserve DTCM — was a rationing question that no longer has anything to ration.

It stays in OCRAM2 anyway, and the reason is bring-up risk rather than arithmetic. DTCM exists only
if three register writes to silicon nobody has run do what the reference manual says. With `.bss` in
the staging area, a partition that fails to take effect costs `.data` and the MSP stack, and fails
loudly inside `Reset_Handler` before FreeRTOS starts. With `.bss` in DTCM, the same failure also
takes `ucHeap`, every task stack cut from it and every static buffer in the image, and presents as
arbitrary corruption at an arbitrary later moment. Staking the whole data image on an untested
register write, on the first board, to recover single-cycle access to buffers nobody has profiled, is
the wrong trade in that order. **OI-SWCI-42 is re-scoped rather than closed**: what gates it is now
one bench confirmation that the partition took effect, not a decision nobody has made.

> **Phase 10 (§4.12) closed OI-SWCI-42 without disturbing this argument, and it is worth saying which half moved.** The reasoning above is about the DTCM the partition *establishes*, and for the 88,404 B that remains in OCRAM2 it still holds. What it did not separate out is the 128 KiB that exists under the **default eFuse partition** whether or not those register writes take effect — the window `.data` was already living in. `ucHeap` moved into that window, so the failure mode described here cannot reach it; and the deterministic early fault this subsection wanted is supplied by the MSP stack pinned at `0x20080000`, which is upstream of every DTCM resident. The figures quoted above are also corrected in §4.11.1.

**It did not configure the clocks.** OI-SWCI-41 is untouched and is a different kind of item: the
FlexRAM partition depends only on the SoC and on this firmware's own memory needs, which is why it
was decidable today, whereas `BOARD_BootClockRUN()` depends on a board that does not exist.

**It did not touch the safety MCU.** `firmware/safety_mcu/` is a separate CMake project with a
separate toolchain file and has no FlexRAM.

#### 4.10.7 Two findings raised in passing

**`build-all.yml` has been failing weekly since phase 8, and nothing said so.** Its
`NP_TOTAL_TEST_COUNT` read `30` against a real total of 31 (7 Class C + 24 Class B), so two of its
four partition assertions — the total, and "the two halves sum to it" — were red every Monday. Phase
8 added `np_app_link_agreement_tests` and updated `firmware-cross-build.yml`'s
`NP_CLASS_B_TEST_COUNT` and `firmware/CMakeLists.txt`'s comment, but not this third copy. That is
exactly OI-SWCI-37's "one value in three files", for the second time; it stayed invisible for
OI-SWCI-10's reason, which is that a red `build-all` is surfaced nowhere. Corrected here to 7 + 25 =
32, with the history left in the file rather than quietly overwritten, and noted against OI-SWCI-37
because the fix for the class is a guard, not a third correction.

**`np_config.h` declares a fourth OCRAM window that is wrong and unused.**
`NP_SCRATCH_SRAM_BASE`/`NP_SCRATCH_SRAM_SIZE` describe 64 KiB at `0x20270000`, which lies inside
`.app_staging` and overlaps the bootloader stack. Nothing references either; they survive only as
part of the pre-Defect-C map. Flagged in place and recorded as **OI-SWCI-44** rather than deleted in
a phase whose subject is a different memory map — but they are exactly the shape of declaration this
phase exists to be suspicious of.

### 4.11 The core clock: verified rather than assumed (OI-SWCI-41, partially closed)

§4.8.5 recorded the missing board clock configuration as "not a measurement but is the same
species", and left it there. Two things were wrong with leaving it there, and both are the failure
modes this document keeps naming rather than anything new.

**It was the one missing driver the census did not count.** §4.8.4's argument is that the distance
to a runnable image should be a figure the build prints. The board clock configuration is a missing
driver exactly like the other 93 — it was uncounted only because the *startup path* calls it rather
than a module, so it had no seam in `np_sw02_platform_hal.h` to be counted in. A gap that the
gap-counting layer does not count is the census measuring around its own blind spot.

**And nothing would have caught a clock that was configured *wrong*.** This is the more serious
half. The ARM_CM7 port defines `configSYSTICK_CLOCK_HZ` as `configCPU_CLOCK_HZ`, so the SysTick
reload is `(configCPU_CLOCK_HZ / configTICK_RATE_HZ) - 1` and **every** FreeRTOS interval in the
image is denominated in that one number: every `vTaskDelay`, every timeout, and the
`NP_SAFETY_HEARTBEAT_MS` beat the safety MCU's watchdog is waiting on. A core clock that is not
`configCPU_CLOCK_HZ` does not fault, hang or assert. It rescales all of them, uniformly, by the ratio
between the two clocks — and because the rescaling is uniform, nothing inside the system has a
correct interval left to compare itself against.

Two files in the tree already state that clock, and they disagree:

| File | States | What it actually does |
|------|--------|-----------------------|
| `firmware/hub_control/include/FreeRTOSConfig.h` | `configCPU_CLOCK_HZ` = 600 MHz | Denominates every interval in the image |
| `firmware/vendor/mcux_sdk/.../system_MIMXRT1062.h` | `DEFAULT_SYSTEM_CLOCK` = 528 MHz | What `SystemInit()` **assigns** to `SystemCoreClock` |

Neither establishes anything. Assigning a variable is not configuring a PLL.

#### 4.11.1 What the disagreement costs, as a number rather than a worry

`np_app_clock_agreement_tests` computes it, and the figures are in the test output rather than in
this paragraph only:

| Quantity | Specified | At the SDK's own default clock | Error |
|----------|-----------|-------------------------------|-------|
| SysTick reload | 599,999 counts | (unchanged — it is linked in) | — |
| Tick period | 1,000,000 ns | 1,136,363 ns | +136,363 ppm (13.6%) |
| Safety heartbeat | 200 ms | 227.3 ms | +13.6% |

**The last row is the argument for the whole section.** 227 ms is still far inside the safety MCU's
1.5 s watchdog, so a 13.6% error on the one interval the system's independent Class C safeguard
watches **does not trip that safeguard**. The image would run indefinitely, with every interval in
it wrong and every existing check of those intervals satisfied. A failure the existing safeguards
cannot see is a failure that needs its own check — which is why the check below is in `main()` and
not left to the watchdog.

#### 4.11.2 What was added

**A 94th seam.** `np_platform_clock_init()` is declared in `np_sw02_platform_hal.h`, trapped in
`np_platform_stub.c` like the other 93, and `NP_SW02_PLATFORM_SYMBOL_COUNT` moves 93 → 94. It
returns the core frequency it established. It is now **the first platform call the image makes**, so
it is the trap `np_application` actually reaches — ahead of
`np_hal_get_device_session_count()`, which held that position from phase 8 until this change. That
is not cosmetic ordering: the boot contract genuinely breaks at the clock first.

**A check against the silicon, not against the driver.** `main()` calls the seam, then calls the
vendored `SystemCoreClockUpdate()` — which walks the CCM and CCM_ANALOG dividers and recomputes
`SystemCoreClock` from the registers as they actually stand — and halts unless *both* the returned
figure and the recomputed one equal `configCPU_CLOCK_HZ`. Both are checked because they are
different failures: the returned value catches a driver that configured one frequency and reported
another; `SystemCoreClock` catches a driver that reported honestly and did not achieve it. Neither
implies the other.

The halt is `np_platform_unimplemented()`, so a clock mismatch lands in the same designed safe state
as every other unhandled condition on this processor: the SPI heartbeat stops and the safety MCU
cuts every stimulation enable line within 1.5 s (CLAUDE.md §4.2).

**This check needed no board, which is why it could be written now.** `SystemCoreClockUpdate()` is
already vendored and reads real registers. What still needs a board is the *configuration* step it
checks.

**A host test.** `np_app_clock_agreement_tests` (Class B, ctest + `firmware-cross-build.yml`) is the
same species as `np_app_link_agreement_tests`: two files own one fact and no build step compares
them. It **includes** `FreeRTOSConfig.h` rather than text-parsing it — `configCPU_CLOCK_HZ` is
defined twice in that file, once per branch, so parsing it would mean taking the preprocessor's
decision out of the preprocessor's hands — pins both constants, computes the table in §4.11.1, and
probes the boot path for the check itself.

#### 4.11.3 Measured

**Read the baseline carefully.** §4.8's published figures (`.text` 47,899 / `.bin` 48,208) were
produced by CI's pinned `arm-none-eabi-gcc`; the measurements below were taken with
`arm-none-eabi-gcc 13.2.1`, which builds this change's parent — §4.10's commit, phase 9 — at
`.text` 48,443 / `.bin` 48,752. Quoting a delta across two toolchains would attribute 500-odd bytes
of code generation to this change. The "before" column is therefore the parent commit built with the
same compiler as the "after" column, re-measured after each rebase — not the number §4.8 published.
(§4.9 and §4.10 build byte-identically to each other on this compiler, so the rebase from one to the
other moved nothing in this table; it was re-measured rather than assumed.)

| | Parent commit, §4.10 (same toolchain) | Now | Δ |
|---|---|---|---|
| Platform seams (census assertion) | 93 | **94** | +1 |
| `.text` (berkeley) | 48,443 B | 49,092 B | +649 |
| `.data` | 304 B | 308 B | +4 |
| `.bss` | 162,132 B | 162,132 B | 0 — this change neither moves nor resizes it; §4.10 re-scoped OI-SWCI-42 |
| `.bin` | 48,752 B | **49,404 B** (11.0% of the 440 KiB reservation) | +652 |
| Unresolved symbols | 0 | **0** | — |
| Warnings | 0 | **0** | — |
| `__isr_vector` | `0x20210000` | `0x20210000` | — |

(§4.9 reports its own image as byte-for-byte identical to phase 8's, measured on CI's toolchain. On
`arm-none-eabi-gcc 13.2.1` it is 8 bytes larger than §4.8's commit — which is why the baseline above
was re-taken against the actual parent rather than reused. Neither figure contradicts the other;
they are different compilers, which is the whole reason this note exists. §4.10 then changed the
memory map without changing this image at all: same `.text`, `.data`, `.bss` and `.bin` as §4.9 on
this compiler.)

The growth is the point rather than a cost to apologise for, and it is almost entirely one decision:
reading the clock from the CCM rather than trusting a constant. The new symbols are
`SystemCoreClockUpdate()` (328 B) and `__udivmoddi4` (700 B — the 64-bit division helper its
fractional-PLL arithmetic pulls in), plus `np_platform_clock_init()` (12 B) and 44 B on `main()`.
Both of the first two were previously discarded by `--gc-sections` because nothing referenced them.
The section grew by less than those sizes sum to, which is linker layout; the section figures in the
table are the measured ones and the ones to quote. `.data`'s +4 is `SystemCoreClock` itself, now
kept for the same reason.

The boot order is verifiable in the artifact, not only in the source:

```
20211144 <main>:
  bl  np_platform_clock_init
  bl  SystemCoreClockUpdate
  cmp r4, r3            @ r3 = 0x23c34600 = 600,000,000
  ...
  bl  np_platform_unimplemented   @ on mismatch
  bl  np_hub_control_app_main     @ otherwise
```

#### 4.11.4 A defect in this change's own test, caught by mutating it

The boot-path probe in §4.11.2 was first written as a plain `strstr()` over `np_app_main.c`. It
passed against a boot path with the check **deleted**, because `np_app_main.c` explains the check at
length in its header comment and every token the probe searched for was sitting in the prose.

This is `np_bootloader_app_image_tests`' finding a second time — a text probe matching the comment
that *describes* a thing rather than the code that *does* it — and it took the same fix: strip what
the compiler would strip before looking. String literals are stripped too; this file's own build
note is a long string sitting in the middle of the code, and a string is as good a hiding place for
a token as a comment. The probe now also asserts ordering (the clock call precedes the handover to
`np_hub_control_app_main()`), which the raw-text version could not have expressed.

It was caught by deleting the call and re-running, which is the only reason it is a paragraph here
rather than a check that never worked. Three mutations were run and all three now fail as intended:
deleting the `SystemCoreClockUpdate()` call, moving the check after the handover, and changing
`configCPU_CLOCK_HZ` (7 assertions).

#### 4.11.5 The stale count: found twice, and §4.10 got there first

This change hit the same defect §4.10 did — `build-all.yml`'s `NP_TOTAL_TEST_COUNT` read 30 against a
real 31 from phase 8 onward, so its three authoritative values contradicted each other and its own
sum assertion could not hold. Two branches were open at once and both found it independently. **Phase
9's is the record**; it landed first, and it establishes the part this section had wrong.

The difference is worth keeping rather than quietly dropping. This branch reasoned that the guard
"was correct and simply had not fired yet", because `build-all.yml` runs on Mondays and phase 8
landed on a Tuesday. §4.10 establishes the sharper fact: the assertion had been **failing**, and a
red `build-all` is surfaced nowhere — **OI-SWCI-10**. A weekly check with a week of latency is a real
check; a weekly check whose failure nobody sees is not a check at all, and only the second
description explains why a contradiction sat in three files without consequence. The lesson §5.5
draws for the backstop is unchanged; the reason it needed stating is stronger than this branch had it.

What remains here is arithmetic, not a finding: `np_app_clock_agreement_tests` is one more Class B
target on top of phase 9's `np_bootloader_flexram_tests`, so the figures become **33 / 7 / 26**.
They were re-derived by enumerating `ctest` on the merged tree and running the partition guard's own
commands locally — not by adding one to a line, which is the habit that produced the defect.

#### 4.11.6 The rebases onto §4.9 and §4.10, and the two gates that caught the seam

§4.9 landed on `main` while this change was open. The two are independent — §4.9 compares the
contract against its **callers**, this section adds a seam **to** the contract — but they meet in
`np_sw02_platform_hal.h`, and the merge is worth recording because §4.9's own machinery immediately
found two things this change had left undone.

**`check-platform-seam-decls.ts` needed a third contract, and the reason is this change's fault.**
That gate holds "no `.c` under this tree may declare a seam its header already declares", and its
trees were `firmware/hub_control` and `firmware/safety_mcu/src`. `np_app_main.c` is the **first
caller of a platform seam outside `hub_control`** — nothing called one from `firmware/application`
before `np_platform_clock_init()` existed. So the property §4.9 exists to hold would simply not have
covered the newest caller: an `extern` re-added there would reopen OI-SWCI-40 in a file nothing
scans. `firmware/application` is now a third contract entry. It passes on the day it is added, which
is the point — the gate is not there to find today's defect.

Two follow-on corrections came with it, both from running the thing rather than reading it:

- The self-test wrote fixture files for `CONTRACTS[0]` and `CONTRACTS[1]` by index, so a third
  contract got an empty tree — and the gate correctly **fails** a tree it walked zero files in.
  Adding a contract turned the whole self-test red. The fixture now writes a translation unit for
  every contract beyond the two it names, so the next contract cannot repeat it.
- The summary line summed `seams.size` per contract, and two contracts now share
  `np_sw02_platform_hal.h` — so it reported **153 seams for 89**. A population probe that overstates
  its population is the failure that probe exists to prevent (§4.0.1a). It counts distinct
  `(header, seam)` pairs now.

**`check-ci-scope.ts` caught the relevance list, exactly as §5.0.2 says it should.** Declaring the
new scan path without widening `NP_SCOPE_SEAMDECLS` left the gate out of scope for changes under
`firmware/application` — "skipped on precisely the changes it exists to catch", in the guard's own
words. It failed the local run before anything was pushed. The list and its self-assertion in
`tooling-ci.yml` both name `firmware/application` now. This is the first time that guard has caught a
drift introduced by a change other than the one that created it, which is what it was written for.

#### 4.11.7 What is still open

**The configuration step itself.** There is still no `BOARD_BootClockRUN()`, because there is still
no NeurOne board to configure for, and writing one now would encode guesses about the external
crystal, the PLL loop filter and the power-domain sequencing — §4.4's argument, unchanged.
OI-SWCI-41 therefore stays **open**, but its shape has changed: it was "nothing establishes the
clock and nothing would notice"; it is now "nothing establishes the clock, the image halts rather
than running on an unestablished one, and the check that will validate the driver is already in
place and already exercised by the mutation above." The remaining work is a driver, not a decision.


### 4.12 DTCM residency — the question was never all-or-nothing (2026-09-03, phase 10, closes OI-SWCI-42)

§4.10.6 declined to move `.bss` into the DTCM phase 9 had just established, and the caution was
right. What it did not notice is that `.bss` and DTCM were being treated as two objects with one
switch between them. They are not. **DTCM held 308 bytes of application data and nothing else** —
`.data`, plus a `.stack` pinned at the far end of the region — while 153,940 B of `.bss` sat in
OCRAM2. Of the 131,072 B that exist at `0x20000000` under the **default eFuse partition**, before
any register is written, **130,764 were unallocated.**

This phase moves one buffer, `ucHeap`, into that window. The rest of `.bss` stays exactly where
§4.10.6 put it, for exactly the reason §4.10.6 gave.

#### 4.12.1 Three things the phase-8 record measured wrongly, and one it got right

The record that OI-SWCI-42 rests on has been carried verbatim through §4.8.5, §4.10.6 and the open
item itself. Re-measuring it before acting on it — `arm-none-eabi-gcc 13.2.1`, the CI toolchain,
against both `100a410` (phase 8) and `3ae38db` (phase 9 tip) — found that three of its four claims
do not survive contact with the linked artifact.

**The 162,436 B "static footprint" includes the MSP stack.** `.data` is 304 B and `.bss` is
153,940 B; the sum is **154,244 B**. The extra 8,192 B is `.stack`, and it is there because the
figure was taken from Berkeley-format `arm-none-eabi-size`, which folds every allocated `NOLOAD`
section into its `bss` column — it reports `bss 162,132`, which is `.bss` plus `.stack`. The stack is
not static data and it is already accounted for separately by the linker script's own `.stack`
section, so the phase-8 figure counts it twice.

*The conclusion it supported is nonetheless correct*, and for a reason worth stating rather than
glossing: the stack does genuinely live in DTCM, so the DTCM requirement really is
`.data + .bss + .stack`. Linked with `.bss` in a 128 KiB DTCM, `ld` reports the region overflowed by
**31,384 B** (162,456 B required, measured by relaxing the pinned `.stack` so `ld` computes a total
rather than reporting `overflowed by 0 bytes`, which is what an absolutely-placed section makes it
print). Phase 8's "does not fit" is right; its arithmetic attributed the overflow to the wrong
sections.

**Two of the four named largest contributors are in no image.** `np_module_map`'s `s_map` (22,536 B)
and `s_nvram_scratch` (22,412 B) are named in §4.8.5, in the linker script, in §4.10.6 and in the
open item. Neither is in `np_application.elf`, at phase 8 or now: `--gc-sections` drops both, because
`np_module_map` is unreachable from the entry point. `--whole-archive` forces the objects into the
link so their symbols must resolve, and `--gc-sections` then drops what the entry point cannot reach
— the census was taken over the objects rather than over the artifact, and 44,948 B of it is
sections that never shipped. ([sLORETA](GLOSSARY.md#sloreta)'s own `s_session_pool`, 9,304 B, goes the same way.)

The actual `.bss` census of the linked image, largest first:

| Symbol | Bytes | Share of `.bss` | Where it comes from |
|--------|------:|----------------:|---------------------|
| `ucHeap` | 65,536 | 42.6 % | `configTOTAL_HEAP_SIZE`, heap_4 |
| `s_session_pool` | 51,804 | 33.7 % | HRV [biofeedback](GLOSSARY.md#biofeedback) |
| `s_ctx` | 6,320 | 4.1 % | — |
| `s_blob` | 6,144 | 4.0 % | — |
| `g_proto_buf` | 6,144 | 4.0 % | protocol receive buffer |
| everything else | 17,992 | 11.7 % | 100+ symbols, none over 4,096 B |

**The recorded cost names a cache that is switched off.** OI-SWCI-42 says `.bss` in OCRAM2 goes
"through the bus and the L1 D-cache rather than DTCM's single-cycle path". There is no L1 D-cache in
this image. `SystemInit()` enables the I-cache only, under `#if __ICACHE_PRESENT`, and nothing in the
tree calls `SCB_EnableDCache()`. So every access is an **uncached** bus access, which makes the
recorded cost an understatement rather than an approximation.

This one is the §4.8 shape for the fourth time: **`firmware/vendor/cmsis_core/VERSION` already says
so**, in as many words — *"(The D-cache half is NOT enabled by SystemInit; nothing in-tree calls
`SCB_EnableDCache`.)"* Two statements in the tree, contradicting each other, compared by nothing.
Whether to enable the D-cache is a real decision with real costs (MPU attributes, and cache
maintenance around every DMA buffer), and it is raised as **OI-SWCI-45** rather than answered here.
**Answered at §4.14 (phase 11): it stays off, and the state is now stated once and checked against
`SCB->CCR` at boot.** §4.14.1 also finds a fifth statement of the wrong fact this subsection missed
— `app_imxrt1062.ld`'s own `.bss` rationale — and the vendored comment that is most likely where all
five came from.

#### 4.12.2 `.lpsdr4` — a section name that named nothing

Found while auditing what else the image places by attribute. `np_hd_session.c` puts
`s_source_power` (9,788 B) in a section called `.lpsdr4`, and its comment stated that the name
*"names a region in the ARM linker script"*.

No linker script in this repository declares `.lpsdr4`, or any [SDRAM](GLOSSARY.md#sdram) region, or any address at
`0x80000000`. Nothing configures the [SEMC](GLOSSARY.md#semc) controller that would make external SDRAM answer at all.
The statement had never been true.

It was invisible for the same reason the `s_map` census error was: `--gc-sections` drops the array,
because `np_hd_session` is unreachable. Measured with garbage collection disabled and
`--orphan-handling=warn`, `ld` reports `orphan section '.lpsdr4' ... being placed in section
'.lpsdr4'` and puts it at **VMA `0x20000554` — inside DTCM**, immediately after `.data`, with a load
address inside the staging image. Nothing would ever have initialised it: `Reset_Handler` copies only
`__etext..__data_end__`, and `__STARTUP_CLEAR_BSS` zeroes only `__bss_start__..__bss_end__`. A buffer
annotated *"put me in the 32 MB external SDRAM"* would have become 9,788 B of DTCM holding whatever
the previous image left there, on the first commit that made sLORETA reachable.

The fix is not to invent an SDRAM region — there is no evidence for one, and `np_hd_config.h`
specifies a further ~205 KB weight matrix for the same memory. It is to make the link refuse:
`app_imxrt1062.ld` now declares a `.lpsdr4` output section, which is what stops it being an orphan,
and asserts `SIZEOF(.lpsdr4) == 0`, which is what stops the section becoming a quiet home for the
problem. Deliberately no `KEEP()`: keeping it would defeat the `--gc-sections` that makes it empty
and fire the assert on a buffer nothing uses. Empty today, so the link is unaffected; non-empty and
the link fails naming the decision that has to come first. Establishing SDRAM is **OI-SWCI-46**.

#### 4.12.3 Why `ucHeap`, and why only `ucHeap`

**Because it is the one buffer whose placement can be argued without a profiler, and this image
cannot be profiled.** `np_application` traps a few hundred instructions into `main()` (§4.8), so
there is no run to measure. For most of `.bss` that is the end of the argument: which buffers are hot
is a question about a workload, and guessing it is the same trade §4.4 rejects elsewhere in this
document.

`ucHeap` is different in kind. `configAPPLICATION_ALLOCATED_HEAP` aside, every FreeRTOS task stack
and every dynamic allocation on this processor is cut from it by heap_4, so its memory class is the
memory class of nearly every call frame and local variable the device will execute. That is a
property of the calling convention, not a hypothesis about the workload — the one claim in this area
that does not need the bench to license it.

**Because it needs nothing from the partition.** This is the part that answers §4.10.6 rather than
overriding it. 128 KiB of DTCM at `0x20000000` is the **default eFuse partition** — the figure the
MCUX SDK's own linker scripts carry as `m_data`, and the figure every build in this repository was
linked against before phase 9 existed. `ucHeap` is 65,536 B and `.data` is 308 B, so the two together
occupy 65,848 B of that window and leave **65,224 B**. `np_flexram_apply_partition()` could work,
silently do nothing, or never be called, and this placement is correct in all three cases.

The linker script states that as `NP_DTCM_GUARANTEED_SIZE = 128K` and asserts
`__dtcm_bss_end__ <= ORIGIN(DTCM) + NP_DTCM_GUARANTEED_SIZE`, so the constant is a bound rather than
a comment. It is deliberately **not** a fourth statement of the partition (§4.10.5) — it is not the
partition — so `np_app_link_agreement_tests` checks it differently: that it equals the SDK's 128 KiB,
and that it does not exceed the DTCM the partition establishes.

**And because §4.10.6's failure mode is already covered upstream.** §4.10.6's argument against `.bss`
in DTCM was that a partition which failed to take effect would present as *arbitrary corruption*
rather than an immediate fault. That is true of a 512 KiB-dependent placement and remains the reason
the other 88,404 B stays in OCRAM2. It does not apply here, and the reason is a detail of §4.10.6's
own design: the MSP stack is pinned to the top of the **established** 512 KiB, at `0x20080000`. Under
the default partition that address does not exist, so the first `bl` in `Reset_Handler` faults —
before `.data` is copied, before `.bss` is zeroed, before any buffer is read. **The deterministic
early failure is provided by the stack placement, and it is upstream of every other DTCM resident.**
A `ucHeap` inside the guaranteed window adds no exposure to a failure that has already happened.

#### 4.12.4 What it cost to do it properly: the startup zeroes exactly one region

`ucHeap` cannot simply be annotated into DTCM, and the obstacle is worth recording because it is the
kind that turns into a field defect.

The vendored SDK startup clears exactly one span — `__bss_start__` to `__bss_end__`, under
`__STARTUP_CLEAR_BSS`. A second bss-class output section in a different region is **not zeroed by
anything**, and `firmware/vendor/mcux_sdk/` is byte-exact under §9, so the startup cannot be taught
about it. A statics-holding section that nothing zeroes does not fail loudly; on a warm reset it
holds plausible-looking data from the previous image.

> **Corrected at phase 11 — see §4.14.4.** "The startup cannot be taught about it" is wrong: the
> same file carries a second bss-class initialiser under `__STARTUP_INITIALIZE_NONCACHEDATA`, tested
> for by the same `#ifdef` idiom this build already exploits twice without patching anything. The
> conclusion below stands, for a different reason — that switch initialises the SDK's `NonCacheable`
> section, the D-cache-era home for DMA buffers, and copies an init image `.dtcm_bss` has none of —
> and it names the mechanism the D-cache decision would use when it is eventually made.

So the section comes with its own clear:

- `firmware/application/src/np_app_dtcm.c` defines `ucHeap` in `.dtcm_bss` and
  `np_app_dtcm_bss_clear()`, which zeroes `__dtcm_bss_start__..__dtcm_bss_end__`.
- `main()` calls it as its **first statement**. That is early enough, and checkably so rather than
  arguably: `__START` is defined to `main` in the application CMakeLists, so `__libc_init_array`
  never runs and the linker script's `.init_array` comes out empty. No C code can precede it.
- The bounds are linker symbols the C file reads, so renaming either breaks the **link** — verified
  by mutation: `ld` reports `undefined symbol '__dtcm_bss_start__' referenced in expression`.

Ownership of the array moves to the application via `configAPPLICATION_ALLOCATED_HEAP`, which is the
supported FreeRTOS mechanism for exactly this — heap_4's own comment says the switch exists so the
heap "can be placed in a special segment or address" — so `firmware/vendor/freertos/` stays
byte-exact too. The **host** smoke test keeps the kernel-allocated heap: there is no DTCM on a host
and no linker script placing anything, so an application-allocated array there would be the same
bytes in the same place with an extra file to keep in step. Size and behaviour are identical either
way; only the declaring translation unit differs.

#### 4.12.5 Measured

`arm-none-eabi-gcc 13.2.1`, `-DCMAKE_BUILD_TYPE=Release`, `--gc-sections`, 98 targets, 0 warnings,
0 unresolved symbols. Both sides built from the same working directory — see the note below, which
is the reason that sentence is in this record at all.

| | Before (§4.11 tip) | After | |
|---|---:|---:|---|
| `.text` | 47,811 B | **47,843 B** | +32 B — the clear function, and nothing else |
| `.data` (DTCM) | 308 B | 308 B | |
| `.dtcm_bss` (DTCM) | — | **65,536 B** | `ucHeap`, `0x20000138..0x20010138` |
| `.bss` (OCRAM2 staging) | 153,940 B | **88,404 B** | −42.6 % |
| `.stack` (DTCM, pinned) | 8,192 B | 8,192 B | at `0x2007E000` |
| loadable `.bin` | 49,404 B | **49,436 B** | +32 B; 11.0 % of the 440 KiB reservation |
| DTCM used within the 128 KiB guarantee | 308 B | **65,848 B** | 65,224 B still free |

The loadable image grows by exactly the 32 bytes of the clear function: `.dtcm_bss` is `NOLOAD`, so
65,536 B of heap moved memory class at zero image cost.

**A measurement artifact this nearly published, and the rule it produces.** The first attempt at the
table above built the baseline in a **git worktree under a scratchpad path** and the change in the
repository, then diffed the two. It reported `.text` **shrinking by 496 B** — an impossible result
for a change that only adds a function, and one that would have gone into this document as a curious
side benefit if the direction had been less obviously wrong.

The cause is that `configASSERT` embeds `__FILE__`, so every assertion string in the image carries
the **absolute path of the source file**. The scratchpad path is 39 characters longer than the
repository's, and with eight files contributing merged `.rodata.str1.1` literals the difference came
to 496 B. Nothing about the change was being measured; the *build directory* was.

It is the same species as §4.12.1's Berkeley-`size` error — a measurement instrument's own behaviour
read as a property of the thing measured — and it produces a rule worth stating once: **a
before/after image comparison is only valid between builds made at the same absolute path.** The
figures above were re-taken by checking `origin/main` out in the working directory itself,
building, then checking the branch back out and rebuilding.

**Files changed.**

| File | Change |
|---|---|
| `firmware/application/src/np_app_dtcm.c` · `include/np_app_dtcm.h` | **New.** Defines `ucHeap` in `.dtcm_bss`; `np_app_dtcm_bss_clear()` zeroes the region the vendored startup does not |
| `firmware/application/src/np_app_main.c` | `np_app_dtcm_bss_clear()` as the first statement of `main()` |
| `firmware/hub_control/include/FreeRTOSConfig.h` | `configAPPLICATION_ALLOCATED_HEAP` 1 on the device, 0 on the [POSIX](GLOSSARY.md#posix) host — heap ownership moves to the application so its placement is a NeurOne decision |
| `firmware/application/linker/app_imxrt1062.ld` | `NP_DTCM_GUARANTEED_SIZE`; the `.dtcm_bss` and `.lpsdr4` output sections; four `ASSERT`s; the `.bss` and `.stack` rationale brought up to date |
| `firmware/application/CMakeLists.txt` | `src/np_app_dtcm.c` added to `np_application` |
| `firmware/sloreta_hdtdcs/src/np_hd_session.c` | The `.lpsdr4` comment corrected — it claimed a linker-script region that has never existed |
| `firmware/application/tests/np_app_link_agreement_tests.c` | Four cases: the guarantee is the default-eFuse DTCM, it is enforced by an `ASSERT`, `.dtcm_bss` has bounds for the clear function, `.lpsdr4` is homed and asserted empty |
| `.github/workflows/firmware-cross-build.yml` | New step `Assert the SW-02 DTCM residency census` — the only check that catches a reverted heap-ownership switch |

No new test executable, so `NP_TOTAL_TEST_COUNT` stays at 33 (phase 11 added `np_app_clock_agreement_tests`); the four new
cases live inside `np_app_link_agreement_tests`.

#### 4.12.6 What fails if this is undone

Every check here was mutation-tested before commit, and the two kinds are worth separating.

**Three the link catches.** Shrinking `NP_DTCM_GUARANTEED_SIZE` below the residents fires the
guarantee assert; a `KEEP()` on `.lpsdr4` that defeats `--gc-sections` fires the empty assert;
renaming either `.dtcm_bss` bound fails the link at the assert expression.

**One only CI catches, and it is the one that matters.** Reverting
`configAPPLICATION_ALLOCATED_HEAP` to `0` for the device build **does not fail anything**: heap_4
quietly supplies its own `static ucHeap` in `.bss`, the link stays green, every `ASSERT` in the
linker script still passes, and the host suite still passes 33/33. Only the artifact says what
happened — measured, on that mutation: `.dtcm_bss` 0 B, `.bss` back to 153,940 B, `ucHeap` at
`0x202315C8` in OCRAM2. Every task stack on the device would be back through the uncached bus with
nothing in the tree saying so.

So the census is asserted against the **image**, not the sources: `Assert the SW-02 DTCM residency
census` checks that `ucHeap` lies inside `[__dtcm_bss_start__, __dtcm_bss_end__)` and that
`.dtcm_bss` is **exactly** 65,536 B — an equality rather than a ceiling, on §4.8's reasoning for the
seam census: it holding more means a buffer was moved into DTCM, which is a decision that belongs in
§4.12.4 and not one CI should absorb silently. The step prints the split, so the distance from "all
of `.bss` in OCRAM2" is a figure in the build output rather than something a reader reconstructs from
a map file. It also refuses Berkeley-format `size` explicitly, in a comment naming §4.12.1 — that
format is how the 162,436 B error was made, and it is the obvious tool to reach for here.

#### 4.12.7 What this phase deliberately did NOT do

**It did not move the other 88,404 B.** `s_session_pool` (51,804 B) and the ~150 smaller symbols
would fit the guaranteed window with room to spare, and there is no evidence about which of them is
worth a single-cycle path. §4.10.6's bench confirmation is still what unlocks that, and OI-SWCI-42
closes having answered the question it asked — *which* buffers deserve DTCM — for the one buffer the
answer was available for.

**It did not enable the D-cache** (OI-SWCI-45) **and did not establish SDRAM** (OI-SWCI-46). Both are
decisions with hardware consequences, raised with the measurement that found them. *(Both
are now closed: OI-SWCI-46 at §4.13 — not by establishing SDRAM, but by measuring that nothing
needs it — and OI-SWCI-45 at §4.14, where the answer is still "not enabled", but decided,
stated in one place and checked, rather than left as the state nothing had chosen.)*

**It did not touch `configTOTAL_HEAP_SIZE`.** §4.8.5 rejected shrinking it to fit a bring-up image
and that reasoning is untouched: the heap moved, it did not shrink.

### 4.13 External SDRAM — closing OI-SWCI-46 by deleting the demand (2026-09-08, closes OI-SWCI-46)

§4.12.2 found that `np_hd_session.c` placed `s_source_power` (9,788 B) in a section called
`.lpsdr4`, that no linker script declared such a region, that no address at `0x80000000` existed
anywhere in the tree, and that nothing configured the SEMC controller that would make an external
part answer at all. It made the link refuse rather than mis-place, and raised **establishing SDRAM**
as OI-SWCI-46, scoping it as *"SEMC configuration plus a region, not a one-line placement"*.

**The item is closed the other way round: the demand is deleted, not the supply built.** Three
measured facts decide it, in this order.

#### 4.13.1 There is no part, so a SEMC sequence would be invented register values

No SDRAM appears in any [BOM](GLOSSARY.md#bom) in this repository — `NP-COST-001` has no memory line at all — and there
is no schematic, no pinout and no timing set. SEMC SDRAM initialisation is not generic code: row and
column bit counts, bank count, CAS latency, `tRP`/`tRAS`/`tRFC`/`tRC`/`tXSR`/`tWR` and the refresh
interval all come from a specific part's datasheet, and the pad configuration comes from a specific
board. Writing that now would be inventing register values for silicon nobody has run — the trade
`firmware/vendor/mcux_sdk/VERSION` already refuses on the clock sequence, and §4.4's rejected trade
in different clothes.

Selecting the part is not firmware work either. A 16-bit SDRAM bus is ~40 routed signals switching at
up to 166 MHz inside a chassis whose whole competitive claim is measured [EMF](GLOSSARY.md#emf) shielding (CLAUDE.md
§4.3) next to a µV-level EEG front end, and it carries BOM, package, layout and refresh-power
consequences that reach §4.5's power table. That is a hardware decision with an owner, and firmware
choosing it by writing a driver would be the tail wagging the dog.

#### 4.13.2 The name does not match anything this processor can talk to

Checked against the vendored device layer rather than from memory. `MIMXRT1062.h` declares exactly
one external-memory controller, **SEMC** (`SEMC_BASE = 0x402F0000`); there is no MMDC or any other
DRAM controller peripheral in the header. SEMC's SDRAM interface is single-data-rate over an 8- or
16-bit parallel port — `SEMC_SDRAMCR0_PS` is *"0b0..8bit / 0b1..16bit"* — with `COL`, `CL` and
burst-length fields of an SDR SDRAM controller. Grepping the whole header for a DDR/LPDDR
memory-controller peripheral returns nothing: every `DDR` hit is an `ADDR` field or a FlexSPI/CSI
double-data-rate mode bit.

So "LPSDR4", the name CLAUDE.md §4.1 and `docs/ABBREVIATIONS.md` both carry for 32 MB of external
memory, is at best an unusual spelling of low-power SDR SDRAM (buildable) and at worst LPDDR4, which
this processor has no controller for at any price. **That contradiction is not resolved here** — it
is a hardware-specification question, not a CI one, and §4 of CLAUDE.md is locked. It is raised as
**OI-SWCI-47**.

#### 4.13.3 The whole demand fits on-chip several times over, and that is what actually decides it

The two buffers that named external memory are this array and the weight matrix
`NP_HD_WEIGHT_MATRIX_BYTES` describes:

| Buffer | Bytes | Allocated today? |
|--------|-------|------------------|
| `s_source_power` (2447 × float32) | 9,788 | yes, in `np_hd_session.c` |
| sLORETA weight matrix W (2447 × 21 × float32) | 205,548 | no — `np_hd_config.h` sizes it; §8 loads it from the Config partition at session start |
| **Total** | **215,336** | |

Measured against the phase-10 image, built at the repository path per §4.12.5
(2026-09-08, `arm-none-eabi-gcc 13.2.1`, `-O3 -ffunction-sections -fdata-sections --gc-sections`):

| Region | Allocated | Free | Note |
|--------|-----------|------|------|
| STAGING (OCRAM2, 440 KiB) | 137,844 B | **312,716 B** | loadable image 49,436 B + `.bss` 88,404 B |
| DTCM, established 512 KiB (§4.10) | 73,732 B | **~439 KB** below the pinned MSP stack | `.data` 308 + `.dtcm_bss` 65,536 + stack 8,192 |
| DTCM, default-eFuse guarantee (128 KiB) | 65,844 B | 65,224 B | §4.12's `NP_DTCM_GUARANTEED_SIZE` window |

215,336 B against 312,716 B of free staging alone. **A 32 MB external part would have been carrying
0.64 % of itself** — the external memory is not load-bearing for sLORETA, and never was. What the
`.lpsdr4` attribute bought was not capacity; it was a link that could not succeed.

**DTCM was not chosen, deliberately.** §4.12.3's rule stands: `ucHeap` earns DTCM without a profiler
because every FreeRTOS task stack is cut from it, which is a property of the calling convention.
Which *other* buffers are hot is a question about a workload, this image still cannot be profiled,
and sLORETA has no better claim than the rest of `.bss`. `s_source_power` is now an ordinary static
and goes where the rest of `.bss` goes.

#### 4.13.4 A correctness fix that came free with the placement

The old arrangement was not merely unbacked, it was *uninitialised*. `Reset_Handler` copies
`__etext..__data_end__` and `__STARTUP_CLEAR_BSS` zeroes `__bss_start__..__bss_end__`; an orphaned
`.lpsdr4` at VMA `0x20000554` fell in neither span, so the array would have held whatever the
previous image left in DTCM. In `.bss` it is inside the one span the vendored startup does clear.
Verified on the artifact: linked with `--no-gc-sections` so the module is present,
`s_source_power` resolves to `0x20263f7c` — inside STAGING, between `__bss_start__` and
`__bss_end__`.

#### 4.13.5 The gate gets the timing it could not have before

§4.12.2 gave `.lpsdr4` an output section and `ASSERT(SIZEOF(.lpsdr4) == 0)`, and **deliberately no
`KEEP()`** — correctly, because `s_source_power` still carried the attribute and keeping the section
would have fired the assert on a buffer nothing used.

The cost of that was the gate's *timing*. `--gc-sections` dropped the array, so the ASSERT could only
fire once a `.lpsdr4` buffer became **reachable** — which is exactly the condition under which the
original defect stayed invisible for as long as it did. Now that nothing in the tree places anything
in `.lpsdr4`, `KEEP()` is free, and it turns the gate around: a new `.lpsdr4` buffer fails the link
the moment it **exists**.

Both halves measured, on the normal `--gc-sections` build, with an unreachable 64-byte `.lpsdr4`
object linked in:

| Linker script | Result |
|---------------|--------|
| §4.12.2's, without `KEEP()` | **links green** — `.lpsdr4` dropped, gate silent |
| §4.13's, with `KEEP()` | **link fails** on the ASSERT, naming the decision |

`np_app_link_agreement_tests` gained a third `.lpsdr4` check, on the `KEEP()` itself, because losing
it would restore the old timing without failing anything. Mutation-tested: with `KEEP(*(.lpsdr4))`
reverted to `*(.lpsdr4)` the target exits 1 and names the reason; restored, it exits 0.

#### 4.13.6 Three comments described a placement the compiler was never asked for

Found while sweeping for other claims on this memory. `np_hub_control_main.c` said `g_proto_buf` was
"in LPSDR4 RAM (32 MB)"; `np_session_runner.h` said the parsed [session descriptor](GLOSSARY.md#session-protocol) was "in LPSDR4
RAM"; `np_hub_types.h` said the same of the parsed command, and that a sLORETA target map was
"written to LPSDR4". None of the four carried any section attribute — they are ordinary statics and
have always been in `.bss`. §4.12.1's own `.bss` census measured `g_proto_buf` there, at 6,144 B, in
the same document that repeated the LPSDR4 claim.

This is §4.8's shape again — two statements in the tree contradicting each other, compared by
nothing — and worth recording as the *cheap* variety: unlike `.lpsdr4`, these comments could never
have moved a byte, because nothing acted on them. They were free to be wrong, which is why they
stayed wrong. All are corrected to say `.bss`.

#### 4.13.7 Measured

The change is **invisible in today's image**, and that is the honest headline: `s_source_power` is
unreachable and `--gc-sections` dropped it before and drops it now. Every section is byte-identical
to the phase-10 baseline, built at the same absolute path per §4.12.5.

| Section | Before | After |
|---------|--------|-------|
| `.text` | 47,843 | 47,843 |
| `.data` | 308 | 308 |
| `.dtcm_bss` | 65,536 | 65,536 |
| `.bss` | 88,404 | 88,404 |

Which is exactly why §4.13.5's gate matters: an image that does not change is an image that proves
nothing about a buffer it never contained. The measurements that do move are on the artifact linked
with `--no-gc-sections`, where the module is present:

| Figure | Before | After |
|--------|--------|-------|
| `.lpsdr4` | 9,788 B at VMA `0x20010558` (in DTCM, unzeroed) | **section empty, not emitted** |
| `.bss` | 188,572 B | 198,356 B |
| `s_source_power` | in `.lpsdr4` | `0x20263f7c`, in `.bss`, inside the startup's cleared span |
| STAGING used, every object kept | 346,428 B / 76.89 % | 356,212 B / **79.06 %** |

Host suite 33/33. Cross-build green, 0 unresolved symbols.

#### 4.13.8 What this deliberately did NOT do

**It did not allocate the weight matrix.** Nothing allocates it today; `np_hd_config.h` only sizes
it. §4.13.3 records where it goes when the Config-partition loader exists — `.bss`, unless a bench
measurement earns it DTCM under §4.12.3 — and the numbers say it fits. Allocating 205 KB now, for a
loader that does not exist, in an image that traps a few hundred instructions into `main()`, would be
weight with no reader.

**It did not touch CLAUDE.md §4.1 or `docs/ABBREVIATIONS.md`.** Both state 32 MB of external LPSDR4
as a hardware fact. Firmware not needing it is not the same claim as the hardware not having it, and
§4 is locked; the contradiction §4.13.2 found is **OI-SWCI-47**, not an edit made here.

**It did not extend the gate to SW-01.** The safety MCU is a separate CMake project with its own
linker script, on a Cortex-M0+ with no external memory concept and no `.lpsdr4` anywhere. A tripwire
there would guard a risk that does not exist.

### 4.14 The L1 D-cache: decided off, and the state made checkable (2026-09-08, phase 11, closes OI-SWCI-45)

OI-SWCI-45 was raised at §4.12.1 for a documentation defect — four places in this tree described
`.bss` in OCRAM2 as reached "through the bus and the L1 D-cache", and `SystemInit()` has never
enabled a D-cache. The item asked the design question that sits under the defect: *should it be
enabled?*

**It stays off.** What this phase adds is not that state, which was already in force by omission;
it is that the state is now **stated in one place, checked against the silicon at boot, and
asserted against the linked image in CI** — because the reason the same error could be written four
times is that nothing in the tree held the cache state as a fact a check could read.

#### 4.14.1 The claim was inherited, not invented, and there were five of it

Re-measuring the record before acting on it found the origin, and it is not a NeurOne sentence.
`firmware/vendor/mcux_sdk/devices/MIMXRT1062/system_MIMXRT1062.c` line 125 reads:

```c
/* Enable instruction and data caches */
#if defined(__ICACHE_PRESENT) && __ICACHE_PRESENT
    if (SCB_CCR_IC_Msk != (SCB_CCR_IC_Msk & SCB->CCR)) {
        SCB_EnableICache();
    }
#endif
```

The comment says two caches. The code enables one, and there is no `__DCACHE_PRESENT` branch
anywhere in the file — verified by grep over the vendored tree and, more usefully, over the
artifact: the disassembly of `SystemInit` in `np_application.elf` touches exactly two cache
registers, `SCB->CCR` at `+0x14` (`orr` with `#0x20000`, the IC bit, never `#0x10000`) and
`ICIALLU` at `+0x250`. No D-cache maintenance register in `+0x25C..+0x274` is written anywhere in
the image.

So the count in the open item is one short. There were **five** statements of the wrong fact, not
four — §4.8.5, §4.10.6, OI-SWCI-42 itself, `app_imxrt1062.ld`'s `.bss` rationale (still uncorrected
when the item was raised; corrected here), and the vendored comment that is most likely where all
four came from. Against them, one statement in the tree had it right the whole time:
`firmware/vendor/cmsis_core/VERSION` — *"(The D-cache half is NOT enabled by SystemInit; nothing
in-tree calls `SCB_EnableDCache`.)"*

That the divergence lives in **byte-exact SOUP** decides the shape of the fix. §9 forbids patching
the vendored file — and correcting the NeurOne prose is what phase 10 already did, which is exactly
why it is not enough on its own: that pass fixed §4.8.5 and §4.10.6 and walked past the statement in
the shipping linker script. The remaining move is the one this phase makes: put the fact somewhere a
test can read it, and make every other statement of it something a test compares.

#### 4.14.2 What the D-cache would be caching, measured

The question "is the D-cache worth enabling" has a smaller answer than it did a week ago, and
§4.12 is why. The i.MX RT1062's TCM interface does not go through L1 at all, so **every byte in
DTCM is outside this decision entirely** — including, since §4.12, `ucHeap`.

| Where | Bytes | What is there | Cache decision reaches it? |
|---|---:|---|---|
| DTCM | 74,036 | `.data` 308 · `.dtcm_bss` 65,536 (`ucHeap`) · `.stack` 8,192 | **No** — TCM bypasses L1 |
| OCRAM2, data side | 105,820 | `.bss` 88,404 · `.rodata` 17,416 (198 input sections) | Yes — uncached today |
| OCRAM2, instruction side | 47,947 | `.text` | Already cached — the I-cache **is** on |

So the instruction side is settled and always was; the decision is about 105,820 B of data. And
**58.6 % of the `.bss` half is one buffer** — HRV biofeedback's `s_session_pool`, 51,804 B — whose
access pattern nobody has measured, on an image that traps a few hundred instructions into `main()`
and therefore cannot be profiled (§4.12.3). Every argument §4.12.3 gave for not moving the rest of
`.bss` into DTCM without a bench applies here unchanged.

The other half of the measurement is what enabling it would put at risk, and it is not
hypothetical either. Under the **ARMv7-M default system address map** — which is what is in force,
because no MPU region is configured anywhere in this repository — the whole of
`0x20000000..0x3FFFFFFF` is Normal, non-shareable, **write-back write-allocate**. OCRAM2 is inside
it. The buffers that will meet DMA first are already identifiable in the linked image, already in
that region, and would all inherit that attribute:

| Symbol | Bytes | Owner | Why it is a DMA target |
|---|---:|---|---|
| `s_blob` | 6,144 | `np_transport.c` | transport reassembly buffer |
| `g_proto_buf` | 6,144 | `np_hub_control_main.c` | protocol receive buffer |
| `s_uhdr_buf` | 4,096 | `np_session_log.c` | eMMC log staging (uSDHC ADMA) |
| `s_shdr_buf` | 4,096 | `np_session_log.c` | eMMC log staging (uSDHC ADMA) |

20,480 B, write-back write-allocate, with **no cache maintenance anywhere in the tree** — there is
none because there is no DMA yet: `firmware/platform/` is 94 traps, and the bootloader's own eMMC
driver is PIO (`np_emmc.c` reads the uSDHC FIFO word by word; it sets no `ADMA_SYS_ADDR`).

#### 4.14.3 The decision, and the four things "on" has to arrive with

**`NP_SW02_DCACHE_ENABLED` is 0.** Not "not yet done" — decided, with the conditions for revisiting
named, because an unmade decision is what produced the four wrong statements.

Enabling it is four pieces of work, and doing fewer than four produces the failure class that does
not announce itself:

1. **MPU region attributes.** Nothing in this tree calls an `ARM_MPU_*` function; `mpu_armv7.h` is
   vendored only because `core_cm7.h` includes it (`firmware/vendor/cmsis_core/VERSION` says so).
   Until regions exist, "enable the D-cache" means "make every buffer in `.bss` write-back
   write-allocate", which is the attribute above.
2. **Cache maintenance around every DMA buffer** — clean before an outbound transfer, invalidate
   after an inbound one, on buffers that must also be cache-line aligned and padded. None of that
   discipline exists, and it cannot be written against drivers that do not exist either.
3. **A handover contract, which is already an open item.** The bootloader stages this image into
   OCRAM2 with CPU stores and branches to it. With a D-cache on and no clean before the branch,
   those stores sit in dirty lines and the instruction fetch reads stale memory. **That is
   OI-SWCI-15**, open since 2026-08-09, which asks in as many words to *"confirm D-cache clean /
   I-cache invalidate happens after staging — the classic omission in exactly this sequence."*
4. **A board.** There is no measurement of what the cache buys, and none is possible: the image
   halts at the first platform seam.

Two alternatives were considered and rejected. **Enabling it for `.rodata` only** is not available
without (1) — attributes are per region, and there is no MPU. **Enabling it and accepting the DMA
risk until drivers land** inverts the order of the argument: the drivers are what create the
buffers whose attributes decide whether enabling was safe, so "enable now, fix later" schedules the
maintenance work for after the code it protects already exists. §4.4 rejects the same trade in
different clothes.

What would make this worth revisiting is not new reasoning, it is a bench: a board, a profile
showing OCRAM2 data access on the critical path, and the MPU configuration that any answer needs
first. Recorded as the successor question inside OI-SWCI-45's closure rather than as a new item,
because it is the same question with the missing input supplied.

#### 4.14.4 Two things the record had wrong, found while writing this

**The vendored startup CAN be taught about a second bss-class region.** §4.12.4 says it "cannot be
taught about a second region: `firmware/vendor/mcux_sdk/` is byte-exact under the §9 in-tree rule,
and patching it is precisely what that rule forbids." The conclusion is right and the reason is
wrong: `startup_MIMXRT1062.S` carries a second bss-class initialiser under
`__STARTUP_INITIALIZE_NONCACHEDATA`, tested for with the same `#ifdef` idiom the build already
exploits **twice** without patching anything (`__STARTUP_CLEAR_BSS`, `__START=main`). So a switch
did exist. It is nonetheless not `.dtcm_bss`'s mechanism, for reasons about meaning rather than
availability: it initialises the SDK's `NonCacheable` section — the place DMA buffers go **once the
D-cache is on** — and it first *copies* an initialised span (`__noncachedata_start__` to
`__noncachedata_init_end__`) that `.dtcm_bss` has no load image for. Borrowing the name would put
`ucHeap` in a section whose next reader expects uncached, DMA-visible memory.

That correction is worth more than its size, because it names the migration path this decision
would take: **when the D-cache is enabled, the four buffers in §4.14.2 move into `NonCacheable` and
the startup initialiser the SDK already ships is what zeroes them.** `np_app_cache_agreement_tests`
asserts both halves — that the switch is still in the vendored file, and that this build still does
not define it.

**OI-SWCI-45 and OI-SWCI-15 are two halves of one fact, and neither named the other.** OI-SWCI-15
had been asking for a D-cache clean in the staging path for 25 days when phase 10 raised OI-SWCI-45
for the D-cache being absent — 24 rows apart in the same table in §7, compared by nothing. That is
the shape this section exists to close, occurring inside the open-items list itself. The decision
here settles the *clean* half of OI-SWCI-15's cache clause — with the D-cache off there is nothing
to clean — and settles nothing about the *invalidate* half, because the I-cache is enabled and
nothing in this repository establishes what the boot ROM leaves behind. OI-SWCI-15's row now says
so, and the item stays open.

#### 4.14.5 The check: read the state, do not establish it

`np_app_cache_assert_state()` reads `SCB->CCR`, compares the IC and DC bits against
`NP_SW02_ICACHE_ENABLED` and `NP_SW02_DCACHE_ENABLED`, and halts through
`np_platform_unimplemented()` on either mismatch — the same designed failure as the core-clock
check beside it (§4.11): stop the 200 ms heartbeat, let the safety MCU cut every stimulation enable
line inside 1.5 s. Two distinct trap labels, `main:dcache-state-mismatch` and
`main:icache-state-mismatch`, because the trap latches the string for a debugger and *which cache*
is the whole content of the finding.

**It is deliberately not a configuration step**, and the reason is about who ran first. By the time
`main()` is reached, three things have already executed under whatever cache state the part came up
in: the boot ROM, the bootloader — whose job in that sequence was to copy *this image* into OCRAM2
with CPU stores — and `Reset_Handler`. An image that "fixed" `SCB->CCR` from inside would be
repairing the successor of a fault it had already suffered, silently. Refusing is the honest
response to finding the machine is not the one the image was built for.

It is the **first statement of `main()`**, ahead of `np_app_dtcm_bss_clear()`. The order is not
correctness — the clear stores to DTCM, which never goes through L1 whatever `CCR` says, and the
check reads one register and two compile-time constants, so neither depends on the other. It is
consequence: if the memory system is not the one this image reasons about, the right next
instruction is a halt, not 64 KiB of stores.

Cost, from the disassembly: **28 bytes of code and three literal words**, 40 B in all. One `ldr` of
`SCB->CCR`, two shift-and-branch bit tests, two tail calls to the trap.

#### 4.14.6 Measured

`arm-none-eabi-gcc 13.2.1` (the CI toolchain), `-DCMAKE_BUILD_TYPE=Release`, `--gc-sections`,
99 targets, 0 warnings, 0 unresolved symbols. Both sides built from the same absolute path, per
§4.12.5's rule — which is now a rule this document follows rather than one it merely stated.

| | Before (§4.12 tip) | After | |
|---|---:|---:|---|
| `.text` | 47,843 B | **47,947 B** | +104 B — the check and its two trap strings |
| `.data` (DTCM) | 308 B | 308 B | |
| `.dtcm_bss` (DTCM) | 65,536 B | 65,536 B | |
| `.bss` (OCRAM2 staging) | 88,404 B | 88,404 B | |
| `.stack` (DTCM, pinned) | 8,192 B | 8,192 B | |
| loadable `.bin` | 49,436 B | **49,540 B** | +104 B; 11.0 % of the 440 KiB reservation |
| host tests | 33 | **34** | `np_app_cache_agreement_tests` |

Cache-instruction census of the linked image, before and after: **1 `ICIALLU` store, 1 `CCR` I-bit
set, 0 D-cache maintenance operations.** The change adds no cache operation of any kind, which is
the point — it adds a *reader*.

**Files changed.**

| File | Change |
|---|---|
| `firmware/application/include/np_app_cache.h` · `src/np_app_cache.c` | **New.** The one statement of the L1 cache state, and the boot-time comparison of it against `SCB->CCR` |
| `firmware/application/src/np_app_main.c` | `np_app_cache_assert_state()` as the first statement of `main()`; the boot-contract comment and the `SystemInit()` description corrected |
| `firmware/application/src/np_app_dtcm.c` | §4.12.4's "the startup cannot be taught about a second region" corrected — it can be switched; why that switch is still not this region's |
| `firmware/application/linker/app_imxrt1062.ld` | The `.bss` rationale's "through the bus and the L1 D-cache" — the fifth statement of the wrong fact — corrected to uncached, with the decision named |
| `firmware/application/tests/np_test_strip_code.h` | **New.** `strip_to_code()` extracted from the clock suite rather than copied into the second suite that needed it |
| `firmware/application/tests/np_app_cache_agreement_tests.c` | **New.** Six cases holding the header, the vendored startup, the vendored SOUP record and the boot path against each other |
| `firmware/application/tests/np_app_clock_agreement_tests.c` | Uses the extracted helper; no behaviour change |
| `firmware/application/CMakeLists.txt` · `firmware/CMakeLists.txt` | The new source and the new test target; Class B count 26 → 27, total 33 → 34 |
| `.github/workflows/firmware-cross-build.yml` | New step `Assert the SW-02 L1 cache state`; `NP_CLASS_B_TEST_COUNT` 27 |
| `.github/workflows/build-all.yml` | `NP_TOTAL_TEST_COUNT` 34, `NP_CLASS_B_TEST_COUNT` 27 — re-derived by enumerating `ctest`, not by adding one |

#### 4.14.7 What fails if this is undone

Every check here was mutation-tested before commit, and the split is the same one §4.12.6 found.

**Three the host suite catches.** Flipping `NP_SW02_DCACHE_ENABLED` to 1 fails two cases at once —
the pinned decision, and its disagreement with the vendored startup (measured: 2 assertions).
Deleting the call from `main()` fails the boot-path probe, *and does so through the prose*: the
probe strips comments and string literals before looking, which matters because `np_app_main.c`
names the function three times in its own header comment. Moving the call after
`np_app_dtcm_bss_clear()` fails the ordering assertion.

**One only CI catches, and it is the one that matters.** Adding `SCB_EnableDCache()` to the image —
which is what a vendored board file, a new library, or an SDK bump would do — **passes the host
suite 34/34**, because the suite probes the one SDK file it knows about. Measured on that mutation:
the census reports 1 D-cache maintenance operation (`str.w r2, [r0, #608]` — `DCISW`) and the step
fails. That is why the assertion is against the artifact.

The census is a **tripwire, not a proof**, and it is written to fail rather than to reassure when it
stops being able to see: its two positive controls must match. Blinding it — the mutation was to
change the register offsets it looks for — fails the step with a message saying to re-derive the
patterns rather than delete the step. A census that cannot see reporting "no D-cache operations" is
worse than no census.

#### 4.14.8 What this phase deliberately did NOT do

**It did not touch the bootloader.** OI-SWCI-15's staging-path cache maintenance is a change to the
Class B boot path that belongs with the other half of that item (re-verifying the staged copy, not
just the source), and it cannot be validated without a board. What §4.14.3 settles for it is
recorded in its row; the item stays open. The application-side check does not cover it and does not
pretend to: if the ROM left the D-cache on, the bootloader's staging copy is already wrong and the
jump most likely faults before `main()` — the check closes the *silent* path, not the loud one.

**It did not configure the MPU.** Regions are precondition (1) of enabling the D-cache and have no
value on their own here; writing them now would add Class B code that nothing needs and nothing can
test.

**One thing it did fix in passing, because leaving it would have been dishonest about the record.**
`docs/status/document-register.md` carried **two rows each** for `firmware/platform/` and
`firmware/application/` — the phase-8 versions and the phase-10/§4.11 versions, side by side, in a
file whose own "How to read this file" block says one row per document. The stale application row
still described `.bss` as "162 KiB … does not fit the 128 KiB DTCM", the figure §4.12.1 measured as
wrong. The stale pair is deleted and the one sentence the newer platform row had dropped
(OI-SWCI-44's scope) is carried across rather than lost. A register that says a thing twice, in two
vintages, is the same failure this whole section is about, in the file that indexes it.

**It did not touch CLAUDE.md §4.1's "~1.1% CPU at full load".** The open item named it as an
interaction, and it is one — an uncached data path is exactly the kind of thing that figure would
have to account for. But the decision does not rest on it, and the figure is supported by no
measurement in this repository in either direction, while `docs/np_feas_fnirs_001.md` §3 already
leans on it ("~98.9% idle") to argue an [fNIRS](GLOSSARY.md#fnirs) modality fits. Changing a locked §4.1 figure on the
strength of this section would be replacing one unmeasured number with another. It is raised as
**OI-SWCI-48** instead.

### 4.15 The boot path verifies what executes (2026-09-26, GitHub #447; closes OI-SWCI-15, OI-SWCI-16, OI-SWCI-05)

#### 4.15.1 What was verified, and what ran

`verify_bank_header()` read the bank's header sector and called `np_signature_verify(&hdr, NULL)`. The `NULL` skips the image hash, so the boot path authenticated a *header* and never hashed a byte of the image. `load_and_jump()` then re-read the same sector, copied `image_size` bytes to the OCRAM staging area and jumped. A bit flip in the bank, a short eMMC read, or a copy that landed elsewhere would all reach the entry point under a boot record that says "verified". The comment above `verify_bank_header()` justified the omission as avoiding "re-hashing 128 MiB at boot", but what would be hashed is `image_size` bytes, at most the 440 KiB staging area (§4.3).

**Fix.** `np_app_image_verify_staged(hdr, staged, staging_size)` runs between the copy and the jump. It bounds `image_size` by the staging area before reading anything, refuses `NULL` data (so the skip-the-hash convention cannot be reached from the jump path), and calls `np_signature_verify()` with the staged bytes. The header [CRC](GLOSSARY.md#crc), magic, size, SHA-256 of the staged copy and Ed25519 over the header are all checked against **the header `load_and_jump()` itself read**, so the second read is authenticated rather than trusted because an earlier read of the same sector passed. A failure returns into the existing fallback: the other bank, then [DFU](GLOSSARY.md#dfu). `verify_bank_header()` stays in place as the cheap early check that decides whether a bank is worth copying.

**Cache half.** With the D-cache OFF (§4.14) there is nothing to clean. The I-cache is on, and nothing establishes what it holds for the staging range, so `load_and_jump()` writes `ICIALLU` after the verified copy and before the existing `DSB`/`ISB`. The comment there states that turning the D-cache on anywhere upstream makes a clean of the staging range mandatory at that line.

#### 4.15.2 The verifier could not verify

The first positive test of the new gate signs an image with Monocypher's [RFC 8032](GLOSSARY.md#rfc-8032) signer and hands it to the bootloader. **It was refused.** The bootloader's self-contained Ed25519 had never been run by anything:

- `ge_scalarmult_base()` computed `tmp = result + tmp` into the register that held the base point, then conditionally swapped. From the first set bit onward it was no longer multiplying B.
- `ge_p3_tobytes()` multiplied X and Y by `Z^((p−5)/8)` where it needed `Z^(p−2)`. The comment said "close enough for sign".

Both errors point the same way: **no valid signature verifies**, so a device built from this code would have refused every signed image and fallen to DFU. That failure is not unsafe, but the device could never have booted. The record's two statements about this file were both wrong. NP-FMEA-001 §3.7 said *"both paths are covered by the same RFC 8032 test vectors"*, and no test linked `np_signature.c`. It also said Monocypher could not be used because *"-nostdlib … makes Monocypher's libc dependencies unavailable"*. Monocypher includes `<stddef.h>` and `<stdint.h>` and calls no library function. The `memcpy`/`memset` the compiler may emit for it are `np_mem.c`'s (§4.2).

**Fix.** `ed25519_verify()` is now `crypto_ed25519_check()` from the vendored Monocypher 4.0.2 (`firmware/crypto/vendor/monocypher/VERSION`), the same SOUP SW01-M07 verifies with. It is compiled into the bootloader directly, with `-w` on the two SOUP sources only. The alternative, linking `np_crypto`, would collide on `np_sha256`/`np_crc32`. `np_sha512()` and the ~600 lines of field and point arithmetic are deleted. `np_sha256()` and `np_crc32()` stay, and the tests check them against Monocypher's signer end to end. Host `-fstack-usage` puts the deepest verify path at ~1.6 KiB against the bootloader's 8 KiB stack; the cross `.su` files in CI are the authoritative figure.

**A guard Monocypher does not provide.** `crypto_ed25519_check()` is cofactored: it accepts when `[8](S·B − H·A − R)` is the identity (Monocypher 4.0.2, `crypto_eddsa_check_equation`). Under a public key A of order dividing 8, `[8]·H·A` is the identity whatever H is, so `R = S·B` verifies for every message, and one such forgery verifies under each of the 14 encodings of those keys, not only under the identity. *Rev 64: this said "cofactorless", under which `R = S·B` would verify only a message whose `H·A` is the identity (every message only under the identity itself). The vendored source and a host run show the check is cofactored: `R` the identity and `S` = 0 verified 256 random messages under each of the 14 encodings, and a real key refused it; `np_crypto_tests` checks a forgery of the same kind under each encoding. The guard is unchanged, since it already refused all 14.* `np_signature_key_is_small_order()` refuses the 7 torsion y-encodings, canonical or not, with the sign bit masked. The set was derived by decoding every candidate y in exact integer arithmetic and checking `[8]P = identity` (14 encodings over both sign bits), and it matches libsodium's `has_small_order()` blocklist. **The placeholder key does not need the guard.** Its comment said "last byte = 1: y=1", but the encoding is little-endian, so it is y = 2^248. That value is not the y of any curve point, so the placeholder fails closed by failing to decode. The comment is corrected, and a test asserts that the placeholder verifies nothing.

#### 4.15.3 Evidence

`np_bootloader_app_image_tests` now links `np_app_image.c`, `np_signature.c` and Monocypher, with a test key force-included (`tests/np_bootloader_test_key.h`; the seed is re-derived at start-up and checked against the constant). T7 checks that a correctly signed staged image passes. T8 checks that a single-bit flip at six staged offsets (vector table included) and a truncated last sector are each refused as `NP_ERR_BAD_IMAGE_HASH`, and that a byte past `image_size` does not change the verdict. T9 checks that a re-read header with a changed version, a foreign signer, or a hash rewritten to match a modified image is refused as `NP_ERR_BAD_SIGNATURE`. T10 covers the size bound and `NULL`. T11 covers the small-order keys and the placeholder. **Mutation:** making the gate pass `NULL` instead of the staged bytes fails 8 assertions. No target was added, so the counts do not move for this half.

**Not verified here:** the cross build (no `arm-none-eabi` toolchain was available to this change; `firmware-cross-build.yml` builds it, and `firmware/crypto/**` is already in that workflow's relevance list), and the boot-time cost of hashing up to 440 KiB on target, which is unmeasured.

#### 4.15.4 OI-SWCI-16: no scrub sites exist

The audit it asks for finds no key or signature material to zeroise. The bootloader verifies and never signs, so every value it handles (public key, signature, image hash) is public. The `memset` calls in `np_signature.c` initialise SHA padding blocks and do not scrub anything, and the file that held them (SHA-512) is gone. A volatile zeroiser with no caller would be untested code in a Class B image ahead of a demonstrated need, which §4.2 refuses for `memmove`/`memcmp`. **The rule that survives:** a secret introduced into the bootloader must come with a zeroiser the compiler cannot elide, in the same change.

#### 4.15.5 OI-SWCI-05: HRV gets a host target

OI-SWCI-05 asked whether `firmware/hrv_biofeedback` warranted host tests. It did: `np_hrv_session_tests` found two defects no cross build could see (`NP-FW-HRV-001` Rev 2). A refused [taVNS](GLOSSARY.md#tavns) frequency left the previous session's enable callback, rate and current armed, and the session started anyway. The inspiration gate that callback sits behind could never open. The target is Class B, so `NP_CLASS_B_TEST_COUNT` moves 38 → 39 in `firmware-cross-build.yml` and `build-all.yml`, and `NP_TOTAL_TEST_COUNT` moves 49 → 50, re-derived with `ctest -N` (50 total, 39 outside `NP_SAFETY_TESTS`).

### 4.16 The application moves to the STM32N657; the bootloader does not yet (2026-12-22)

> **Rev 76 (2026-12-22) — `np_application` is built for the ST STM32N657.** §4.8 to §4.14 were written for the i.MX RT1062 and are kept as the record of how each check came to exist. For the application, this section says what each one is now. For the bootloader they still apply as written.

[The principal](GLOSSARY.md#the-principal) changed the main processor from the [NXP](GLOSSARY.md#nxp) i.MX RT1062 to the ST [STM32N657](GLOSSARY.md#stm32n657) (Cortex-M55) on 2026-12-22. This is the first step of the firmware port (`OI-FWHUB-55`).

> **Rev 79 (2026-12-23) — the bootloader is built for the STM32N657 too (§4.18).** The next paragraph and §4.16.2 are the record of what the first step left open.

**`main` now links two images for two different chips.** `np_application.elf` is for the STM32N657. `np_bootloader.elf` is still for the i.MX RT1062, because nearly all of it is that part's registers. They cannot boot as a pair. Neither could run before this change either: the application's platform layer traps at its first call (§4.8).

#### 4.16.1 What the application is built with

| | Now | Was |
|---|---|---|
| CPU flags | `-mcpu=cortex-m55 -mthumb -mfloat-abi=hard -mcmse`, written once, in `firmware/cmake/arm-none-eabi.cmake` | Cortex-M7 |
| Device layer | `firmware/vendor/stm32n6/`, `firmware/vendor/cmsis6_core/` | `firmware/vendor/mcux_sdk/`, removed 2026-12-23 |
| FreeRTOS port | `ARM_CM55_NTZ`, Secure state only | `ARM_CM7`, removed 2026-12-23 |
| Image, constants and `.bss` | AXISRAM1, `0x34064000`, 624 KiB | OCRAM2, 440 KiB |
| `.data`, FreeRTOS heap, MSP stack | DTCM, `0x30000000`, 128 KiB | DTCM, 512 KiB |
| Core clock the image assumes | 600 MHz, not yet set by any code (§4.16.3) | 600 MHz |

The addresses and sizes are ST's (`stm32n657xx.h`), and `np_app_link_agreement_tests` compares the linker script with that header. Both regions exist after reset with no register written: AXISRAM1 is enabled (RM0486 Rev 5 §10.4, p. 295) and 128 KiB is the DTCM size `SYSCFG_CM55TCMCR` resets to (p. 812). So the FlexRAM step the RT1062 needed (§4.10) has no equivalent here. The image starts above the 400 KiB FLEXRAM window, so enlarging a TCM later cannot take memory from under it (p. 293).

Measured on 2026-12-22 with arm-none-eabi-gcc 13.2.1: loadable image 119,912 B, AXISRAM1 use 322,616 B of 638,976 B, 0 undefined symbols.

#### 4.16.2 What the boot loader must do, when it is ported

1. Copy the image to `0x34064000` and jump through its vector table.
2. Hand over in the Secure state with the SAU disabled. ST's `SystemInit()` leaves `SAU->CTRL` as it finds it.
3. Clean the D-cache and turn it off. The boot ROM uses it unless a fuse says otherwise (`OTP_WORD11` bit 0, RM0486 p. 235). `main()` halts if it is on, and does not turn it off itself: if it was on, part of the image may never have reached RAM (§4.14.5).
4. Choose an address for the hand-over block (`NP_BOOT_HANDOFF_ADDR`).
5. Write the whole 128 KiB of DTCM, in whole words, before the hand-over. DTCM has ECC and is not among the RAMs the hardware erases on reset (RM0486 Tables 33 and 34, p. 291), and a store narrower than a word reads the old word first. The application clears only `.dtcm_bss`. Its 8 KiB MSP stack is used before any code could clear it, and byte-sized locals are stored there. **Bench check:** no TCM ECC error is raised between the hand-over and the start of the scheduler.
6. Set the core supply in `PWR_CR1` as early as it can and before it changes any clock, then read it back (RM0486 pp. 358, 387). It can be written only once after a power-on, so after a warm reset the bootloader must accept that it is already set. The value is a board decision (`OI-FWHUB-58`). **Bench check:** read `PWR_CR1` when the first-stage image starts, because ST's guide does not say whether the boot ROM writes it.
7. Restore the comparison of its staging area with the application's image region. `test_bootloader_is_still_the_rt1062_one` fails when the bootloader's RAM moves, and says so. That duplication is the one that shipped Defect C (§4.3).

*§4.18 does items 1 to 5 and 7. For item 6, the write and the read-back are built and refuse until the supply is chosen.*

The boot ROM uses AXISRAM2 from `0x34100000`, and it loads the first-stage image into the same bank (ST UM3234 Rev 6, Figure 8, p. 23). The application's region ends at `0x340FFFFF`, below both.

#### 4.16.3 The clock is chosen, and nothing sets it yet

> *Superseded the same day by §4.17, which sets it.*

`configCPU_CLOCK_HZ` is 600 MHz (`CLAUDE.md` §4.1). That is the part's maximum without overdrive, at the core voltage it has after reset (ST DS14791 Rev 12, Table 25, p. 140). `np_platform_clock_init()` still traps, and `main()` still halts unless the RCC registers read back as 600 MHz (§4.11).

After a cold boot the boot ROM hands over at 400 MHz, or at 64 MHz if a fuse turns its PLL off (ST UM3234 Rev 6, pp. 26-27). At 400 MHz a 200 ms heartbeat takes 300 ms, which the 1.5 s watchdog does not notice. That is why the clock is read back instead of assumed.

#### 4.16.4 Fails closed until its driver is written

| Function | On the STM32N657 now |
|---|---|
| eMMC (`np_emmc_sdmmc.c`, §4.20) | Built. Every call returns `NP_ERR_EMMC_INIT` until the board declares how the card is connected (`OI-FWHUB-62`), so a factory reset fails and reports no erase |
| Random numbers | **Driver written** (`np_trng_n657.c`, `REQ-SW02-20`), and never run on the part. Until 2026-12-23 every call failed |
| The factory reset's in-progress flag (`np_fr_hal_warm_reset_flags()`) | Driven since §4.19. Until then it trapped: it was written to `SNVS_LPGPR1` by address, and on this part that address belongs to something else |
| The bootloader's hand-over block (`np_image_floor_handoff.c`) | Read again since §4.18, at its new address (`REQ-SW02-24` (g)) |

The flag's replacement must be a register or RAM that keeps its value across a system reset. AXISRAM1, AXISRAM2 and AHBSRAM2 do not: the hardware erases them (RM0486 p. 291). Nothing else on the main processor relies on RAM keeping its contents across a reset. The bootloader keeps one such word, `SNVS_LPGPR0`.

**For driver code:** include `np_platform_device.h`, not ST's header. ST gives a file compiled without `-mcmse` the Non-secure address of every peripheral, and such a file compiles. `np_platform_device.h` refuses it.

#### 4.16.5 What changed in the checks

- **CI steps on the image.** The FlexRAM step is replaced by one that checks the initial stack pointer against the top of DTCM. The budgets keep their percentages (UC-238), of 624 KiB. The other steps are unchanged in what they check.
- **The job keeps its name,** "Main firmware (i.MX RT1062, Class B)". It is a required-check context, and renaming it without the ruleset would un-gate the branch (§6.7.8).
- **Coverage floors.** `np_app_link_agreement_tests` 202 → 185, `np_app_cache_agreement_tests` 84 → 80 and `np_app_clock_agreement_tests` 84 → 77: the removed cases compared the application with the RT1062's FlexRAM partition and with NXP's startup files and default clock, which it no longer uses.
- **New guards, each shown to fail by breaking what it guards:** the image region, the DTCM size, the core clock, the read-back order, the D-cache rule, an unported bootloader, a constructor in the image, and a register file built without `-mcmse`.

**Not verified here:** nothing has run on an STM32N657. The RM0486, UM3234 and DS14791 figures were read from ST's documents by the session that holds them and not by the one that wrote this.

### 4.17 The 600 MHz clock setup (2026-12-22)

> **Rev 78 (2026-12-22) — `np_platform_clock_init()` is written.** It halts at its first step until the board's core supply is chosen (`OI-FWHUB-58`), so the image still does not run.

`np_platform_clock_init()` takes the CPU from whatever clock it finds to 600 MHz, AXI to 400 MHz, and AHB and APB to 200 MHz (`REQ-SW02-26`). The sequence is `firmware/platform/include/np_clock_n657.h`. It moves the CPU and buses to the internal oscillator, stops PLL1, starts the crystal and its failure detector, sets PLL1 to 1200 MHz, sets the dividers and bus prescalers, and switches back. Every wait is bounded, and a wait that runs out halts with its own label.

**The crystal, not the internal oscillator.** The internal one drifts by up to 5% (ST DS14791 Rev 12, Table 56, p. 166). A nominal 600 MHz could be 630 MHz, above the part's maximum at this core voltage, and the read-back in `main()` could not see it. [USB](GLOSSARY.md#usb) needs a crystal in any case (RM0486 Rev 5, p. 459).

**The crystal is 48 MHz, provisionally** (UC-430). It is one constant, in `np_board_clock.h`. The PLL factors follow from it, and ST's `SystemCoreClockUpdate()` is built with the same constant. A crystal that cannot give these clocks exactly, or that USB cannot use, does not compile. **No register can show that the board carries a different crystal,** so its frequency must be measured on the bench.

**If the crystal fails later, assume the CPU stops.** The hardware also turns off a PLL that runs from a failed crystal (RM0486 p. 438), and the CPU runs from that PLL. No automatic switch to the internal oscillator was found in the manual. That means "not found", not "excluded". So what protects the wearer is the heartbeat stopping: the safety MCU's 1.5 s watchdog then cuts every stimulation enable line, with no main-processor software involved. If the CPU does keep a clock, the failure detector raises an [NMI](GLOSSARY.md#nmi) that cannot be masked (pp. 434, 476), and the handler halts. If the CPU stops, the handler does not run and no label is recorded.

The detector's bypass stays off for that reason. With it on, the PLL would relock on a slower clock, and the halt would depend on that and on the handler running (p. 434). The failure must not be wired to a tamper event, which would clear the backup registers (p. 434).

Software cannot turn the detector off again (pp. 434, 497). If the bootloader turned it on, the setup stops the crystal with the detector still armed. The manual says the detector does not work while the crystal is off (p. 434), so no false failure is expected.

**Bench checks**

- Stop the crystal during stimulation. Measure the time until every enable line is off, and whether the NMI handler ran.
- Run the clock setup with the detector already on, and see that no failure is raised.

**The core supply is checked, never written, by the application.** The bootloader writes it (§4.16.2). The application halts if none is declared in `np_board_supply.h`, or if the part does not match.

**How it was checked.** `np_clock_n657_tests` runs the device's own sequence on a model of the clock controller, from three starting points, and works out every clock after every write. Ten deliberate breaks of the sequence were each caught. The driver compares every register offset and bit it uses with ST's header at compile time. The PLL steps match ST's own driver (`stm32n6xx_hal_rcc.c` v1.4.0, read and not vendored).

**Not known or not checked**

- It has not run on the part. The model is written from the same manual pages as the code.
- No wait-state setting for AXISRAM at these clocks was found in RM0486. That means "not found", not "none needed".
- Drivers that take a clock from PLL1 must start after this step, because it stops PLL1.

### 4.18 The bootloader is built for the STM32N657, and does not boot yet (2026-12-23)

> **Rev 79 (2026-12-23) — `np_bootloader` links for the STM32N657.** This is pull request 1 of the bootloader port (`OI-FWHUB-55`). The image stops itself before it reads the eMMC, because the drivers and board facts it needs are missing (§4.18.4).

#### 4.18.1 Memory

| Region | Address | Holds |
|---|---|---|
| Boot ROM header | `0x34180000`, 1 KiB | Not in the image. ST's signing tool writes it in front of `np_bootloader.bin` (`OI-FWHUB-60`) |
| Bootloader | `0x34180400` upward | Vector table, code, constants, `.data`, then `.bss` |
| Stack | 8 KiB, below the hand-over block | Its lower end is in `MSPLIM`, so an overflow faults |
| Hand-over block | `0x341FFFC0`, 64 bytes | What the hub reads at bring-up (`np_boot_handoff.h`) |
| Application | `0x34064000`, 624 KiB | Copied here, verified here, run here |

The first four are the 512 KiB first-stage image space, the upper half of AXISRAM2 (ST UM3234 Rev 6, Figure 8, p. 23). The guide also prints other addresses (Table 20, p. 22; Figure 4, p. 8), so the load address is one constant and a bench check.

**There is no figure for the largest bootloader.** The RT1062's 48 KiB was that part's ROM load limit. Here the image, `.bss`, stack and hand-over block share the 512 KiB, and the link fails when they do not fit. Measured on 2026-12-22 with arm-none-eabi-gcc 13.2.1: image 27,232 B, `.bss` 4,648 B, 483,128 B free. `ld` prints about 100% for the region because the stack is at its top.

#### 4.18.2 Start-up and hand-over

Start-up (`np_boot_startup.c`) masks interrupts, sets the stack and its limit, gives access to the vector registers, clears `.bss`, sets the vector table, and turns the MPU and the D-cache off. **The MPU matters on production parts only:** on a locked part the boot ROM leaves it allowing execution only inside the bootloader (ST UM3234 Rev 6, Table 4 and p. 7), and on an unlocked one it does not. Left on, every development board would work and every production one could fault at the jump. The D-cache stays off for the bootloader's whole life. A fault causes a system reset.

The hand-over (`np_main.c` `load_and_jump()`, `np_handover.c`) runs in this order. A step that fails stops it.

1. Copy the image to `0x34064000`, hash it there and verify its signed header.
2. Check its first two vectors: a stack pointer in the application's DTCM, and an entry address inside the image. This refuses a signed image that was built for another part or address.
3. Finish the rollback-floor work and wipe the RPMB key.
4. Record the bank being booted, and read it back.
5. Wipe the dead stack. Then seal the RPMB key (§4.21).
6. Write all 128 KiB of DTCM in whole words.
7. Check that the D-cache and the MPU are off. Turn the SAU off and check it. Turn off every interrupt and SysTick. Invalidate the I-cache.
8. Clear the core and vector registers and the stack limit, then jump.

#### 4.18.3 Defects found in the old code

- **The stack wipe could corrupt its caller.** `wipe_dead_stack()` was C. The compiler saved `r4` below the stack pointer the loop had already read, so the loop cleared that copy, and the caller got `r4` back as 0. It is now assembly that saves nothing. Found in the disassembly of this build.
- **`.bss` was never cleared.** Static state such as "the eMMC is initialised" started as whatever the RAM held.
- **A fault re-entered the reset handler from the fault handler,** so the application would have been started at a priority where it takes no interrupt.

#### 4.18.4 Fails closed until it is built

| Missing | What the bootloader does now |
|---|---|
| The board's core supply (`OI-FWHUB-58`) | Halts first, and writes no supply setting (`np_boot_supply.c`) |
| A store that survives a warm reset, for the OTA trial, the boot bank and the factory-reset flag | **Built, §4.19.** The bootloader halts before it reads a bank only if the store cannot be written. Without it the application would confirm, or overwrite, the wrong bank |
| The eMMC's controller and pins (`OI-FWHUB-62`) | The driver is built (§4.20) and every call fails, so no bank is readable |
| Random numbers (`np_trng_n657.c`, shared) | **Driver written** (`REQ-SW02-20`), and never run on the part. A failure clears the buffer and refuses every later call |
| RPMB key | **Built, §4.21.** It gives no key until the eMMC can be read, because it needs the eMMC's CID. So the rollback floor is unreadable and every OTA and DFU image is refused |
| USB DFU (`np_dfu_unbuilt.c`, `OI-FWHUB-59`) | Refused, then halts. A helmet with two bad banks has no recovery path |

A halted main processor sends no heartbeat, so the safety MCU keeps every stimulation enable line off (`CLAUDE.md` §4.2).

The i.MX RT1062 sources these replace are in no image. They stay in the tree with their host tests until the port removes them.

#### 4.18.5 What changed in the checks

- `np_app_link_agreement_tests` compares the bootloader's staging area with the application's region again (Defect C, §4.3). It also compares the hand-over block's address, the DTCM the hand-over fills, and the first-stage space, each with its source.
- `np_bootloader_app_image_tests` checks the vector rule and the order of the start-up and hand-over steps. The RT1062 tiling cases are gone.
- The bootloader's FlexRAM step in CI is replaced by one on the linked image. It checks the staging area against the application's linker script, the first two vectors, the 32-byte length, and that no RT1062 register source is in the image.
- Sixteen deliberate breaks of the code, the linker script and the constants were each caught by the host tests, and an RT1062 source added to the image was caught by the CI step.
- The job keeps its name, "Bootloader (i.MX RT1062)", for the reason in §4.16.5.

#### 4.18.6 Bench checks

- The load address and the image header (`OI-FWHUB-60`).
- **Repeat the hand-over on a locked part** (§4.18.2). A pass on an unlocked board does not cover it.
- `PWR_CR1` as the first-stage image starts (§4.16.2, item 6), and how long `PWR_VOSCR.ACTVOSRDY` takes to set after the write (UC-434).
- No TCM ECC error between the hand-over and the start of the scheduler.
- The stack's high-water mark (UC-433).

**Not verified here:** nothing has run on an STM32N657. The UM3234 and RM0486 figures were read by the session that holds those documents, not by the one that wrote this.

### 4.19 Two flags survive a warm reset (2026-12-23)

> **Rev 80 (2026-12-23) — the OTA trial, the running bank and the factory-reset flag have a store.** The bootloader no longer halts for want of one. It still halts before the eMMC until the core supply is chosen (§4.18.4).

| Word | Register | Holds | Written by |
|---|---|---|---|
| BOOT | `TAMP_BKP8R` | Trial pending, attempts, the bank, DFU request, and a magic (UC-435) | The bootloader, and the application when it stages or confirms an update |
| RESET | `TAMP_BKP9R` | Bit 0: factory reset in progress | The application at R-3 and R-11, and the bootloader when it has erased everything again |
| PROBE | `TAMP_BKP10R` | Nothing. It is written to prove that a write lands | Both, when they open the store |

One driver serves both images (`firmware/bootloader/src/np_warm_store.c`, `REQ-SW02-28`).

**Why the backup registers.** A system reset does not touch them (ST RM0486 Rev 5, p. 3103). The backup SRAM also survives, but it has ECC and needs initialising, and its size is not needed. Registers 0 to 7 stay free because they are the slots for a hardware boot key (p. 3066).

**Opening the store.** Write access is lost at every system reset (`PWR_DBPCR`, p. 393). So each image turns on the bus clock, gives itself write access, checks that no tamper flag is set, and writes and reads back the probe word. If any step fails, the bootloader halts before it reads a bank, and the application halts.

**A cleared store is a power loss.** A power loss and a confirmed tamper both clear the words, and while a tamper flag is set they read as 0 (pp. 3063, 3103). A 0 therefore never means "bank A":

- **OTA trial.** With no magic there is no trial, and the last confirmed bank boots (`REQ-SW02-24`).
- **Running bank.** The application learns that the bank is not known (`np_boot_selector_running_bank()`), and `np_ota_confirm_boot()` records nothing. Before, it would have confirmed bank A whichever bank was running. **Whoever writes the application's update path must choose the bank to overwrite with the same call.** It must also call `np_boot_selector_ready()` before the first of these calls and handle `false`: without write access a write is silently ignored. No application code calls them yet.
- **Factory reset.** The durable marker in Config finds an interrupted reset without the flag (`NP-FW-EMMC-002` §B.4). `np_factory_reset_tests` clears the flag before every step from R-5 to R-10, once and then again during the resumed reset. The next boot either erases everything again or serves no data.

**Bench checks**

- Both words after a power-on, a watchdog reset, a software reset and a pin reset.
- Whether the boot ROM uses backup registers 8 to 10. Its guide (ST UM3234 Rev 6) does not mention backup registers.
- What the words and `TAMP_SR` read after a tamper, if tamper detection is ever turned on (`OI-SEC-05`).

**Not verified here:** nothing has run on an STM32N657. The host tests run the real driver on a model of these rules, written from the same pages as the code.

### 4.20 The eMMC driver for the STM32N657 (2026-12-23)

> **Rev 82 (2026-12-23) — `np_emmc_sdmmc.c` replaces the stand-in, in both images.** It refuses to start until the board says how the eMMC is connected (`OI-FWHUB-62`), so neither image reads the card yet.

The driver is `firmware/platform/src/np_emmc_sdmmc.c`, behind the unchanged `np_emmc.h` and `np_emmc_rpmb.h` (`REQ-SW02-29`). The bootloader and the application compile the same file. The i.MX RT1062's driver, its clock header and that header's test are deleted. The card's own command sequences were kept as they were (`np_emmc_proto.h`, `np_emmc_sanitize.h`, `np_emmc_erase_range.h`).

> **Rev 87 (2026-12-23) — the wait for the pins' supply is gone.** The driver as first merged waited for a "supply ready" flag that ST's errata sheet says never sets, so on any supply but VDD, the recommended one included, the card would never have started. The test model had a flag that worked. It now behaves as the sheet says, and the old driver fails against it.

#### 4.20.1 Choices

- **The CPU moves the data; the controller's [DMA](GLOSSARY.md#dma) is off.** The DMA is Non-secure after reset, and all the memory here is Secure (ST RM0486 Rev 5, pp. 252-256). It could not be assumed to reach a buffer in DTCM. It would also go wrong the day the D-cache is turned on (§4.14). The driver reads back that the DMA is off, and fails if it is not. The cost is CPU time during a transfer.
- **Hardware flow control is on.** The controller stops the card's clock when its FIFO cannot keep up, so a task switch in the middle of a block loses nothing (ST RM0486 Rev 5, pp. 1399, 1401). The AHB clock must be at least half the card clock (Table 225, p. 1406), and it always is, because the card clock is divided from it.
- **The clock source is the AHB clock.** It runs whenever the CPU does, and no other code has to set it up. The divider is worked out from the registers each time, because the bootloader runs on the boot ROM's clocks and the application on its own (`REQ-SW02-19`).
- **The board promises that the pins' supply is up; the driver cannot check.** The part's voltage monitoring of these supplies does not work (ST ES0620 Rev 5, §2.2.29, p. 14), so the driver declares the supply valid and connects the pins, as ST's manual says to do without monitoring for a supply tied to VDD (ST RM0486 Rev 5, p. 367). It refuses to start unless the board says the supply is up before the part leaves reset (`io_supply_up_first`). It never selects the 1.8 V range, which damages the part when the pins are at 3.3 V (pp. 395, 397), and refuses to start if something else has.
- **The pins' output compensation is ST's fixed code, `0x287`,** for the card's supply only. The reset value can put the clock's [duty cycle](GLOSSARY.md#duty-cycle) out of specification (ES0620 §2.2.20, p. 11). The driver does not check that the write took effect: a card that suffers from the clock's shape fails its CRC checks.
- **The controller's clock source stays at its reset value.** With another one selected, a software reset can leave the boot ROM without that clock, and the helmet does not start (ES0620 §2.2.22, p. 12).
- **At most 52 MHz, single data rate.** In the application that is 50 MHz.
- **The card's ID is checked before it is given out.** The RPMB key is derived from it and programmed once (`REQ-RPMBK-07`). The ID carries its own CRC, so a wrong byte order or a damaged bit gives an error, never a wrong key (`np_emmc_read_cid()`). An ID of all zeros or all ones, which is what a failed register read gives, passes its own CRC, so it is refused by a rule of its own.
- **More than one block goes in one command** (CMD23 with CMD18 or CMD25). The old driver sent one command per block.

#### 4.20.2 What happens when something fails

After a failed transfer the card may still be sending, or waiting for data. The driver resets the controller, starts the card again from CMD0, selects the same partition and returns the error. A read that failed clears its whole buffer. After a failed partition switch the user area is selected. If the restart fails too, every call fails until `np_emmc_init()` succeeds. So one bad block in one firmware bank does not stop the bootloader from trying the other.

#### 4.20.3 Defects found in the old driver

- **A partition switch would have left the helmet unable to start.** It wrote the whole of `PARTITION_CONFIG` and cleared the field that names the boot partition. The STM32N657's boot ROM reads the bootloader from that partition (ST UM3234 Rev 6, p. 16), and the card keeps the field without power. The new driver changes only the access bits.
- **A data CRC error was ignored.** The list of errors the old driver looked for left that flag out, so a block damaged on the bus was taken as good.
- **A plain write did not ask the card whether it had worked.** Only the zeroing step did (`REQ-SW02-21`). Now every write does.

#### 4.20.4 How it was checked

`np_emmc_sdmmc_tests` runs the device's own file on a model of the clock controller, the pins, the controller and the card. The model reports anything the part or the card forbids, such as a clock over the card's limit or a command to a busy card. Twelve kinds of fault are injected at every command of eight operations in turn, and at every command of the rollback-floor read. Thirty-three deliberate breaks of the code were each caught. The device build compares every register address and bit with ST's header.

The controller's rules were checked against ST RM0486 Rev 5 by the session that holds it: flow control (pp. 1399, 1401), the FIFO and its flags (pp. 1398, 1444, 1455), the data timer and the end of a transfer (pp. 1396, 1400, 1439), responses (p. 1437), power-on (p. 1433), the gap between register writes (pp. 1436, 1438) and the pins' supplies (pp. 367-368, 395-399). Which pin is on which supply comes from the datasheet's pin table (ST DS14791 Rev 12, Table 18 and p. 112). RM0486 p. 395 differs from it on PH3 to PH8, and the datasheet's supply figure (p. 137) agrees with the pin table. The manual does not say in words that the end of a write waits for the card to stop being busy, so the driver asks the card (CMD13).

#### 4.20.5 What only a bench can show

- That it works at all: it has never run on the part, and the model was written from the same pages as the driver.
- That `SYSCFG_VDDIO4CCCR` (or the one for the supply chosen) reads back `0x287`. ST's sheet can be read to say that the write also needs a second supply declared valid (ES0620 §2.2.19, p. 11).
- The pins, their electrical settings and their supply (`OI-FWHUB-62`), and the signal quality at 50 MHz.
- What access settings the boot ROM leaves. After a reset, Secure and Non-secure code can both reach the controller (p. 254); closing it to Non-secure code is `OI-FWHUB-64`.
- That the card's ID passes its CRC check on the real controller, compared with the ID read by another host. Do this before any RPMB key is programmed.
- That a restart from CMD0 recovers a real card in the middle of a transfer.
- That the card answers CMD8 while the RPMB is selected. If it does not, the rollback floor is unreadable and every update is refused.
- How long the card takes to read, program and SANITIZE, against the bounds in UC-440, UC-252 and UC-202.
- Whether the selected card needs a power class set for 8 lines at 52 MHz. The driver does not set one.

### 4.21 The RPMB key, its seal, and the locked-part check (2026-12-23)

> **Rev 84 (2026-12-23) — the bootloader derives the RPMB key on the STM32N657 and seals it before the application starts.** It gives no key yet, because the eMMC driver refuses to start until the board says how the eMMC is connected (`OI-FWHUB-62`).

#### 4.21.1 The boot order

1. **Is the part locked, and did the boot ROM authenticate this image?** (`np_boot_lifecycle.h`, `REQ-SW02-31`)
2. The core supply, the warm-reset store and the eMMC, as before (§4.18, §4.19).
3. The RPMB key is derived whenever the rollback floor is read or raised, and wiped after each use.
4. At the hand-over: the last floor work, the wipe of the key and the dead stack, **the seal**, then the jump. A seal that does not read back, or a key still loaded in SAES after it, stops the hand-over (`REQ-RPMBK-09` (e)).

#### 4.21.2 The locked-part check

On a locked part the bootloader goes on only if the boot ROM reports that it authenticated the image (`authStatus` 2, ST UM3234 Rev 6, Table 23, p. 25). On an unlocked part the ROM runs an image that fails authentication (p. 35), so there is nothing to ask. **This check does not make a part secure.** The ROM does that, once the part is locked (`OI-SEC-02`).

The lock is OTP word 18, which is not shadowed: its register reads 0 until software reloads it (ST RM0486 Rev 5, Table 17, p. 231; p. 205). A bare read would make every part look unlocked. The reload and the read are done twice, because the manual does not say how soon the busy flag rises. Any doubt counts as locked: a failed or unfinished reload, a BSEC that has not initialised or does not read closed, or a lock field with only some bits set.

So a board that was reopened or started in development boot halts here. It could not derive the RPMB key either (`OI-SEC-04`).

#### 4.21.3 The key

`np_rpmb_key_saes.c` is the register code under `np_rpmb_key_n6.c` (`REQ-RPMBK-12`). Three points decide whether the key is right:

- **The engine is tested first.** Before each derivation it must reproduce the AES-128 example of FIPS 197 under a software key. A wrong byte order would pass every other check and give a stable, wrong key, which could never be corrected on a keyed eMMC.
- **The context is read back.** A write the engine ignored would give another key.
- **The random number generator runs first,** because SAES draws from it after every reset (RM0486 p. 2308). An error in that draw, at the reset or at any block, gives no key.

#### 4.21.4 What changed in the checks

- `np_bootloader_rpmb_key_tests` also runs the register code and the locked-part rule on a model of the registers. Seventeen deliberate breaks were each caught.
- `np_bootloader_app_image_tests` checks that the seal comes after the last wipe and before the jump, and that the locked-part check comes first.
- A CI step fails an image that can derive the key and does not contain the seal.
- The stub that always failed (`np_rpmb_key_unbuilt.c`) is gone, and its test with it.

#### 4.21.5 Bench checks

- `authStatus` reads 2 on a locked part, 52 bytes into the context at `0x34100000`.
- OTP word 18 after a reload, on an unlocked and on a locked part.
- The bootloader's checks in `np_rpmb_key_n6.h`. **The one that blocks the factory step:** whether the derived key is the same before and after the part is locked.

**Not verified here:** nothing has run on an STM32N657. The figures were read by the session that holds ST's documents.

### 4.22 ST's errata sheet, read against the port (2026-12-23)

> **Rev 86 (2026-12-23) — ST's list of the STM32N657's known faults is read against the firmware.** The clock setup now lets the crystal settle, and a CI gate keeps three groups of clock fields at the values ST says are safe.

Source: ST ES0620 Rev 5 (August 2026), all of §2.1, §2.2 and §2.5, and the serial, timer, USB and power-delivery sections. Sections for parts of the chip NeurOne does not use were not read closely. `OI-FWHUB-72` tracks what is open.

**It matters which silicon revision is bought.** The provisional choice is revision X only (the principal, 2026-12-23, `OI-FWHUB-56`). ST lists revisions Z, B and X. "Z" below means the fault is in revision Z only.

| ES0620 | Fault | What it means here | State |
|---|---|---|---|
| §2.2.22, p. 12 | After a software reset the boot ROM can fail if one of its clock selectors was not at its default | Firmware resets by software after a fault, an update and a factory reset. A selector is never moved, because a fault gives no chance to restore it | **Held by a gate** |
| §2.2.15, p. 9 | A backup-domain reset (`VSWRST`) drops the core voltage for good when the internal converter is in use | The converter is the provisional core supply (`OI-FWHUB-58`) | **Held by the same gate** |
| §2.2.1, p. 7 | The APB clock prescalers do nothing | APB runs at the AHB rate, 200 MHz, which is within its limit (`REQ-SW02-26`) | **Held by the same gate** |
| §2.2.24, p. 12 | The crystal's ready flag means the first cycles were seen, not that the clock is stable | The clock setup waits after the flag, and stops if the flag drops (`REQ-SW02-26` (f)). The time is provisional (UC-454) | **Built** |
| §2.2.29, p. 14 | The supply monitors do not work for the I/O supplies, USB and the core voltage | No firmware or safety argument may rely on them. The eMMC driver waited for one. Now the board declares that the card's supply is up (§4.20) | **Built;** the board's part is open (`OI-FWHUB-62`) |
| §2.2.18, p. 10 | A reset through the `NRST` pin may not work and may need a full power cycle (Z and B) | Nothing says yet what drives `NRST`. ST's workaround runs once at start-up | **Open:** the schematic |
| §2.2.9 to §2.2.13, pp. 8-9 | Secure boot: rollback protection error, a 32-bit limit on the version counter, no fallback to a second image (Z) | Secure boot is not configured yet (`OI-SEC-02`) | **Open:** avoid revision Z |
| §2.2.17, p. 10 | Two security registers can be written only once per power-on, so provisioning needs a power cycle | A step in the factory procedure | **Open:** Manufacturing |
| §2.2.20, p. 11 | The I/O compensation cell can distort output edges | ST gives a fixed setting. It matters for the fast eMMC lines. The eMMC driver writes it for the card's supply (§4.20) | **Built** for the card's supply. **Open:** the pin map, for the others |
| §2.2.19, p. 11 | The compensation registers of the I/O supplies are reachable only after the supply is marked valid | The order of the step above. The eMMC driver keeps it. The sheet can be read to need a second supply marked valid, which the driver does not do | **Built** for the card's supply, with a bench check (§4.20.5). **Open** for the others |
| §2.2.5, p. 7 | The usual ID register does not tell the revisions apart (no workaround on Z; on B, read the boot ROM instead) | Firmware cannot take the revision from `DBGMCU_IDCODE` | Noted |
| §2.2.4, p. 7 | Standby draws too much current (Z) | NeurOne does not use the chip's Standby (`OI-SEC-06`) | Noted |
| §2.1.2, p. 6 | The debugger is unreliable with the D-cache on (Z) | The application runs with it off (§4.14) | No effect |
| §2.5.1, p. 20 | The eMMC controller does not check end bits | ST: the data received is correct | No effect |
| §2.11.1, p. 25 | I²C can misread data if its clock is too slow | A lower limit on the I²C clock | For the I²C driver |
| §2.11.2, p. 26 | I²C can report a false bus error | Clear the flag and go on | For the I²C driver |
| §2.13.1, p. 27 | The low-power UART can garble bytes at a clock-to-baud ratio of 3 to 4 | Avoid that ratio | For its driver |
| §2.9.1, p. 24 | Turning off a low-power timer can block Stop mode | Reset the timer instead | For its driver |
| §2.15.1, p. 28 | The USB VBUS pins do nothing | USB attach must be detected another way | For the USB driver (`OI-FWHUB-59`) |
| §2.16.2, p. 29 | The [USB-C](GLOSSARY.md#usb-c) controller can misread the charger's advertised current (Z and B) | It matters only if this controller negotiates power (`CLAUDE.md` §2.2, §4.5) | **Open:** the schematic |

**The gate,** `scripts/check-n657-errata.ts`, reads every main-processor source and fails a line that names one of those fields, unless that exact line was reviewed and is listed with its reason. It cannot see a register written by a bare address, or what the boot ROM does.

**The crystal's settling wait** is 10 ms, counted in register reads of at least one cycle each at the internal oscillator's fastest rate. A read takes several cycles, so the real wait is several times longer. It delays only the start-up, before any stimulation can be enabled. A crystal that is still off frequency after the wait would not be seen: no register shows it (§4.17).

**How it was checked.** `np_clock_n657_tests` counts the reads before the failure detector and the PLL start, and drops the ready flag half-way through. Four deliberate breaks were each caught: no wait, a wait counted at the nominal 64 MHz, a dropped flag ignored, and a wait placed after the detector. The gate's self-test has fifteen cases.

**Not verified here:** nothing has run on an STM32N657.

## 5. Specified workflows

**Two** scoped workflow files, not one, plus the unscoped `build-all.yml` backstop in §5.5 — three files in total. The Class C safety MCU gets its own workflow rather than a matrix leg — decision 2026-08-08, closing OI-SWCI-03.

| Workflow | Covers | Class |
|----------|--------|-------|
| `.github/workflows/safety-mcu-ci.yml` | STM32G071 safety MCU cross-compile | SW-01 **Class C** |
| `.github/workflows/firmware-cross-build.yml` | Bootloader + main firmware cross-compile (i.MX RT1062) | SW-02 Class B |

The rationale is auditability. The safety MCU is a separate CMake project with a separate toolchain file and a different IEC 62304 class, and it is the software that owns every stimulation enable GPIO. Burying its build status as one leg of a mixed-class matrix makes "is the Class C firmware building?" a question you answer by expanding a matrix and reading leg names. As its own workflow it is a single named check, which is what an auditor — or a reviewer under time pressure — actually reads.

Neither is a job added to `firmware-host-tests.yml`: both need a wider trigger surface, both need a toolchain install the host-test job does not, and keeping them separate means a cross-build failure does not obscure host-test results.

### 5.0 Governing principle — build only what the change could have affected

**Decision (2026-08-08, Steve Hickman): a workflow builds — and tests — only what the PR could have changed. Anything that was green and whose dependencies are untouched is neither rebuilt nor retested. A separate `build-all` / `test-all` exists for when everything should be rebuilt regardless (§5.5).**

The two halves are one decision. Per-PR scoping is only safe *because* an unscoped build-all backstops it, for reasons in §5.5 — without that backstop, an undeclared dependency edge means silent staleness with nothing to ever catch it.

This governs every `paths:` list in this document and any workflow added later. Two consequences applied here:

- `firmware-cross-build.yml` triggers on the modules it actually compiles, **not** on `firmware/**`. A change confined to `firmware/safety_mcu/**` must not rebuild the bootloader — the safety MCU is a separate CMake project and is not a dependency of it.
- `safety-mcu-ci.yml` triggers on `firmware/safety_mcu/**`, its toolchain file, and `firmware/crypto/**` — the last because `np_crypto` is consumed by SW-01 and a change there genuinely can break this build. Dependencies count; proximity in the tree does not.

The cost is enumerated path lists that can drift from the build graph, which is the same failure mode `firmware-host-tests.yml` warns about in its header. **That drift is now self-detecting: `scripts/check-ci-scope.ts` (2026-09-01, closes OI-SWCI-08) reads the `add_subdirectory()` closure of every CMakeLists a PR-triggered job configures and fails if a module in it is in scope for no PR-triggered job that builds it.** See §5.0.2.

> **The mechanism moved at phase 6; the principle did not (§6.7).** The `paths:` lists quoted in §5.1 and §5.2 below are the phase-0 form and are retained as the specification record. As implemented since 2026-08-10 the same lists live in a `changes` job and are applied with job-level `if:` conditions, because a workflow-level `paths:` filter makes a check un-requirable — it suppresses the check entirely rather than reporting it as skipped. Nothing about *what* gets built changed. Read §5.1/§5.2's `on:` blocks as the relevance lists they always were, not as the current trigger syntax.

**There are now NO accepted exceptions to this principle. There were two, and both dissolved rather than being grandfathered.** The governing rule turns out to be narrower and sharper than "some guards are special":

> **A gate's relevance list must cover the population its `CI-Scans` declares.**

An exception only ever appeared when a repo-wide guard was **bolted onto a build job whose surface was something else**. `check-section-refs.ts` rode `web-ci`, so `CLAUDE.md`, `docs/**`, `app/android/**` and `firmware/**` had to sit on the *web build's* relevance list — visibly foreign there, hence "exception". Give the guard its own job and the foreignness disappears: the list is simply what that gate reads.

Three gates violated the rule. Each was found by a human comparing `CI-Scans` against a relevance list by hand; all three are fixed as of 2026-09-01.

| Gate | Declares it scans | Its list saw | Resolution |
|---|---|---|---|
| `check-doc-filenames.ts` | `docs/` and `docs/superseded/` | `scripts/**` only | `doc-naming` job · list = `docs/**` + its own source |
| `check-gate-coverage.ts` | `scripts/`, `ci/`, and every workflow | `scripts/**` + `tooling-ci.yml` | `gate-coverage` job · list = `scripts/**` + `ci/**` + `.github/workflows/**` |
| `check-section-refs.ts` | CLAUDE.md citations in every tracked file of 11 extensions | `web-ci.yml`'s `NP_SCOPE_PATHS` | `section-refs` job · **no relevance gate at all** (closes OI-SWCI-38) |

**Why `section-refs` has no list, and why that is not a retreat from §5.0.** It walks from the repository *root*, skipping only build and vendor directories. Its population is the tracked tree, so **every** enumerable list is narrower than what it scans — which is the defect, not the fix. Writing `**` and matching it on every change would be the same thing dressed as scoping. §5.0 is satisfied on its own terms: the change surface for a repo-wide guard is the repo. It is affordable because it is now its own job — checkout plus `bun`, no install, two script steps.

**Splitting it out made CI cheaper, not dearer.** Under the old arrangement a docs-only, firmware-only or Android-only commit ran `bun install`, `tsc --noEmit`, the full Vitest suite and a Vite production build inside `app/web`, purely to reach two script steps. Those commits now run a ~30-second guard job and no web build at all. `web-ci.yml`'s list has narrowed back to the web surface, and the §6.7.4 measurement recorded below — *"`TypeScript type-check + Vitest + Vite build` ran for real — `docs/**` is in its list (§5.0 accepted exception)"* — is now a historical record of behaviour that has deliberately changed.

**A fourth instance, found while narrowing that list, and fixed in the same change.** `sync-locales.ts --check` compares the committed iOS String Catalog `app/ios/NeurOne/Localizable.xcstrings` byte-for-byte against what `locales/*.json` generates — and **no relevance list anywhere contained that path**, so an edit to it ran no check. This is not hypothetical: §6.3's own record states the catalogue is a second source of truth that has already drifted, with 26 keys existing only there, 18 of them referenced by iOS source, and regenerating would have reverted the NP-HFE-002 rewording. Falsified by construction — a one-character edit to a `"value"` in the catalogue makes `--check` report `STALE … 1 generated file(s) out of date`, exit 1. The exact path is now on `web-ci.yml`'s list, named precisely rather than as `app/ios/**`, so `--check-tree` fails there if the file ever moves.

> **Corrected by Rev 17 (2026-09-08) — the record above stands as written; the arrangement it describes no longer exists.** The catalogue is no longer committed: CLAUDE.md §17 now makes `locales/*.json` the only tracked copy of a user-facing string, and the String Catalog is a build output regenerated by the iOS target's first build phase (`docs/status/completed-decisions.md`, 2026-09-08). The scope entry this paragraph added has therefore been **removed** from `web-ci.yml` — not as a retreat from §5.0, but because `--check-tree` requires every pattern to match something *tracked*, and this one now matches nothing. The gap it closed is closed more strongly than by scoping: with no committed catalogue there is no edit to it to bring into scope, and `locales/**` — already on the list — covers the only file that can change a string. `sync-locales.ts --check` is retired for `--verify-untracked`, which asserts the artifacts stay uncommitted; `ios-ci.yml` and `android-ci.yml` gained `locales/**` and `scripts/sync-locales.ts` in their `paths:` filters, since a canonical edit no longer touches either app tree.

Every list carries `--check-tree` and `--relevant` assertions in its `changes` job, so a list that stops matching fails CI instead of silently narrowing. The `web-ci` assertions that used to read `assert true docs/np_sw_ci_001.md` and `assert true CLAUDE.md` now read `false`; **that flip is the change, not a regression**, and the comment beside them says so.

**OI-SWCI-08 was the right general remedy and is now CLOSED (2026-09-01) — see §5.0.2.** Four instances of one defect class, all caught by inspection, was exactly the audit-dependence it existed to remove. Nothing mechanically compared a gate's declared population against the relevance list that decides whether it runs; `scripts/check-ci-scope.ts` now does.

### 5.0.1 Ordering — cross-build runs only after the native build is green

**Decision (2026-08-08, Steve Hickman): do not cross-build if the native build fails.** A cross-compile of code that does not compile natively spends runner minutes to produce a second copy of a failure already reported, in a noisier form.

Expressing this needs `needs:` between jobs, which only works **within a single workflow**. The alternative for crossing workflow boundaries is the `workflow_run` trigger, and it is a poor fit here: it only fires for workflows on the default branch, it runs in base-repo context rather than PR context, and its results do not attach cleanly to a [pull request](GLOSSARY.md#pull-request)'s check list. Gating a PR check on it would be fragile in exactly the situation the gate exists for.

So the ordering decision forces each workflow to be **self-contained** — native tests and cross-build for the same scope, in one file:

| Workflow | Jobs |
|----------|------|
| `safety-mcu-ci.yml` | `host-tests` (the 6 safety-MCU targets) → `cross-build` (`needs: host-tests`) |
| `firmware-cross-build.yml` | `host-tests` (Class B modules) → `bootloader`, `main-firmware` (`needs: host-tests`) |

**This resolves OI-SWCI-07 as a consequence, not a separate choice.** The six safety-MCU host targets (`np_safety_spi_proto_tests`, `np_charge_monitor_tests`, `np_thermal_interlock_tests`, `np_impedance_report_tests`, `np_fault_latch_privacy_tests`, `np_cardiac_interlock_tests`) move into `safety-mcu-ci.yml`, which is also the better answer for Class C audit legibility — one workflow, one class, one named check covering both native and target verification.

Two consequences to be honest about:

1. **`firmware-host-tests.yml` gets absorbed and retired.** That is a restructure of something currently green and working, and it is a larger change than adding a new workflow. Its job name, `25 targets` count and header inventory all have to move with it or the file starts lying about itself. Sequencing this safely is OI-SWCI-09.

2. **The bootloader has no host tests to gate on.** It is cross-compile-only — it is not in the `NP_BUILD_TESTS` branch at all, and `np_signature.c` is deliberately self-contained rather than depending on `np_crypto`. Gating the bootloader cross-build on unrelated Class B host tests would be a *false* dependency: an unrelated `np_edf_tests` failure would block bootloader verification for no reason. The bootloader leg should therefore run unconditionally, and the gating rule applies only where a genuine native counterpart exists. The principle is "do not cross-build what failed natively", not "serialise everything behind something".

### 5.0.2 The guard — `scripts/check-ci-scope.ts` (closes OI-SWCI-08)

**The defect was never any one of the five misses. It was that a human found all five.** Each was a correspondence between two hand-maintained things that nothing compared, and the only reason any of them surfaced is that somebody sat down and diffed a declaration against a list by hand. That is not a process; it is an accident that happened five times.

The guard checks the two correspondences §5.0 is built out of:

| | Compared | Against |
|---|---|---|
| **A** | the `add_subdirectory()` closure of every CMakeLists a PR-triggered job configures, computed for that job's actual `-D` flags | the relevance list that decides whether the job runs |
| **B** | each gate's declared `CI-Scan-Paths` | the relevance list of every PR-triggered job that runs it |

**B needs a new declaration, and that is the point.** `CI-Scans:` is prose — it can say anything, and being unfalsifiable is precisely how it stayed wrong in three files at once. Each gate now also carries **`CI-Scan-Paths:`**, the same population written in the two pattern shapes `ci-changed-scope.sh` supports, so the claim and the list are finally in the same language. There were eleven declarations when the guard was added. On 2026-12-13 (Rev 66) sixty-three files in `scripts/` and `ci/` declare `CI-Kind: gate`, and this is each one in full: the jobs that run it (its `--self-test` step aside), what it checks in its own header's words, and its `CI-Scan-Paths` exactly as the header writes it.

| Gate | Run by | What it checks (its header) | `CI-Scan-Paths` |
|---|---|---|---|
| `scripts/ci-changed-scope.sh` | the `changes` job of every workflow that has one (fourteen) | Decide whether a change is in scope for a workflow. | `.github/workflows/**` |
| `scripts/check-toolchain-pins.ts` | `tooling-ci.yml` `toolchain-pins` | CI names a toolchain version or a runner image in one file, and nowhere else. | `.github/workflows/** .github/actions/** .github/toolchain.json scripts/check-toolchain-pins.ts` |
| `scripts/check-gate-coverage.ts` | `tooling-ci.yml` `gate-coverage` | Every gate declares what it is and is proven to fail. | `scripts/** ci/** .github/workflows/**` |
| `scripts/check-ci-scope.ts` | `tooling-ci.yml` `ci-scope` | A relevance list must cover what the job it gates actually reads. | `.github/workflows/** firmware/** scripts/** ci/**` |
| `scripts/check-relevance-reads.ts` | `tooling-ci.yml` `ci-scope` (the wiring); `relevance-reads` in eleven workflows, on the traced runs `build-all.yml` `relevance-traces` dispatches | Each relevance list names exactly the tracked files its jobs read. | `.github/workflows/** .github/actions/trace-reads/**` |
| `scripts/check-main-ruleset.ts` | `tooling-ci.yml` `ci-scope`; `build-all.yml` `main-ruleset-live` (`--live`) | The protection on `main` is written down, and GitHub is compared with it. | `ci/** .github/workflows/** scripts/check-main-ruleset.ts` |
| `scripts/check-main-pushes.ts` | `tooling-ci.yml` `ci-scope`; `build-all.yml` `main-pushes-audit` (`--live`) | What reached `main` without a pull request is only what the revision App is for. | `ci/** .github/workflows/** scripts/check-main-pushes.ts` |
| `scripts/check-doc-filenames.ts` | `tooling-ci.yml` `doc-naming` | Verify NP-CONV-001 §4.0 on the whole document set. | `docs/**` |
| `scripts/check-dhf-index.ts` | `tooling-ci.yml` `doc-naming` | Verify that NP-DHF-001 indexes every controlled Markdown document at the revision the document itself carries. | `docs/**` |
| `scripts/check-md-tables.ts` | `tooling-ci.yml` `doc-naming` | Verify that every Markdown table row in `docs/` has as many cells as its header. | `docs/**` |
| `scripts/check-rev-callouts.ts` | `tooling-ci.yml` `doc-naming` | Verify that a document's revision callouts name revisions it has, and name each one once. | `docs/**` |
| `scripts/check-revision-fragments.ts` | `tooling-ci.yml` `doc-naming` | Verify that a pull request follows the revision scheme in force (`docs/revisions/policy.json`). | `docs/**` |
| `scripts/check-open-item-ids.ts` | `tooling-ci.yml` `doc-naming` (`--open-prs` on a pull request) | Verify that no two open items on `docs/status/pending-decisions.md` carry the same ID, and, on a pull request, that no other open pull request raises an ID this one raises. | `docs/**` |
| `scripts/check-id-collisions.ts` | `tooling-ci.yml` `doc-naming` (`--open-prs` on a pull request) | On a pull request, no other open pull request defines anew a requirement or register ID this one defines anew (a requirement, risk, FAI item or HFE-R ID across documents, any other ID within its document); on a push, count the definitions. | `docs/**` |
| `scripts/check-wavelength-register.ts` | `tooling-ci.yml` `doc-naming` (`--open-prs` on a pull request) | A released set of wavelength rules is never changed; on a pull request, no other open pull request releases one of its new versions with a different set, or its new set under another version. | `common/npps/wavelength-rules-register.json` |
| `scripts/check-section-refs.ts` | `tooling-ci.yml` `section-refs` | Section references stay resolvable and machine-parseable. | `<tree>` |
| `scripts/check-front-matter-lines.ts` | `tooling-ci.yml` `section-refs` | Every front-matter field starts on its own line, after a blank line. | `<tree>` |
| `scripts/check-open-item-refs.ts` | `tooling-ci.yml` `section-refs` | Verify that every open-item ID cited in the repository is defined somewhere. | `<tree>` |
| `scripts/check-conflict-markers.ts` | `tooling-ci.yml` `section-refs` | No tracked file holds a merge-conflict marker. | `<tree>` |
| `scripts/check-js-syntax.sh` | `tooling-ci.yml` `simulator-syntax` | Parse every tracked JavaScript file under `simulator/`. | `simulator/**` |
| `scripts/check-consent-reachability.ts` | `tooling-ci.yml` `consent-reachability` | A consent method with no caller is not a feature: every public `ConsentStore` method in the shared Kotlin core, and its callers. | `app/android/** app/NeurOneUI/** common/core/**` |
| `scripts/check-redaction-shape.ts` | `tooling-ci.yml` `redaction-shape` | [SHDR](GLOSSARY.md#shdr) is written only by declared paths, and no declared path can disclose a sensitive predicate by name or by a whole-word copy. | `firmware/** docs/status/pending-decisions.md` |
| `scripts/check-bench-boundary.ts` | `tooling-ci.yml` `bench-boundary` | Bench mode never reaches the Class C tier. | `firmware/** scripts/check-bench-boundary.ts` |
| `scripts/check-map2-shdr-boundary.ts` | `tooling-ci.yml` `map2-shdr-boundary` | Map 2 never feeds SHDR, and no sync boundary or per-window delta is ever uploaded. | `app/** common/** firmware/** ci/shdr/shdr_fleet_schema.sql scripts/check-map2-shdr-boundary.ts` |
| `scripts/check-finite-volatile.ts` | `tooling-ci.yml` `finite-volatile` | `np_float_is_finite` still reads the float's bits through a `volatile` (`OI-SIMFW-31`). | `firmware/common/include/np_float_class.h scripts/check-finite-volatile.ts` |
| `scripts/check-n657-errata.ts` | `tooling-ci.yml` `n657-errata` | No main-processor source sets a clock field that ST's errata sheet says breaks the part (`OI-FWHUB-72`). | `firmware/application/include/** firmware/application/src/** firmware/bootloader/include/** firmware/bootloader/src/** firmware/cervical_vns/include/** firmware/cervical_vns/src/** firmware/common/include/** firmware/crypto/include/** firmware/crypto/src/** firmware/edf/include/** firmware/edf/src/** firmware/factory_reset/include/** firmware/factory_reset/src/** firmware/hrv_biofeedback/include/** firmware/hrv_biofeedback/src/** firmware/hub_control/include/** firmware/hub_control/modules/** firmware/hub_control/src/** firmware/ota/include/** firmware/ota/src/** firmware/pbm/include/** firmware/pbm/src/** firmware/platform/include/** firmware/platform/src/** firmware/shdr/include/** firmware/shdr/src/** firmware/sloreta_hdtdcs/include/** firmware/sloreta_hdtdcs/src/** firmware/uhdr_key/include/** firmware/uhdr_key/src/** firmware/zone_announce/include/** firmware/zone_announce/src/** scripts/check-n657-errata.ts` |
| `scripts/check-pbm-model.ts` | `tooling-ci.yml` `pbm-model` | The PBM power/thermal constants have one source, and the C runtime and the TypeScript audits both read it. | `hardware/np_pbm_model.json firmware/hub_control/include/np_pbm_model.generated.h scripts/**` |
| `scripts/check-unjustified-register.ts` | `tooling-ci.yml` `unjustified-register` (`--open-prs` on a pull request) | `docs/status/unjustified-choices.md` stays an index of what the tree actually marks as unjustified (CLAUDE.md §19), and, on a pull request, no other open pull request adds a `UC-nnn` ID this one adds. | `docs/** firmware/** hardware/** app/** common/** protocols/** simulator/** ci/**` |
| `scripts/req-trace.ts` | `tooling-ci.yml` `req-trace` (`--check`) | Requirements ↔ tests traceability report; `--check` exits 1 on a bad tag or on a file gaining untraced tests. | `docs/** firmware/** app/** common/** ci/** simulator/**` |
| `scripts/check-tcap-map.ts` | `tooling-ci.yml` `tcap-map` | The [T2](GLOSSARY.md#t2) cap electrode map is diffed, not read: NP-HW-TCAP-001 §3's map against the sLORETA and hub firmware tables. | `docs/np_hw_tcap_001.md firmware/** scripts/check-tcap-map.ts` |
| `scripts/check-hub-wire-format.ts` | `tooling-ci.yml` `hub-wire-format` | The hub session descriptor is diffed, not read: NP-FW-HUB-001 §4's wire format against `np_hub_config.h`, `np_hub_types.h` and the Rust [NPPS](GLOSSARY.md#npps) core's compiled output. | `docs/np_fw_hub_001.md firmware/hub_control/include/** firmware/hrv_biofeedback/include/np_hrv_types.h firmware/cervical_vns/include/np_cvns_config.h common/npps-core/** common/npps/constants.json common/lib/** scripts/check-hub-wire-format.ts` |
| `scripts/check-hub-bringup-order.ts` | `tooling-ci.yml` `hub-bringup-order` | The hub's bring-up sequence stays in the order its correctness depends on, and its banner stays honest about the task set. | `firmware/hub_control/** scripts/check-hub-bringup-order.ts` |
| `scripts/check-locale-strings.ts` | `tooling-ci.yml` `locale-strings` | User-facing text lives in `locales/`, never in code. | `app/** locales/** firmware/** common/core/** tutorial/**` |
| `scripts/check-platform-seam-decls.ts` | `tooling-ci.yml` `seam-decls` | Every platform seam is declared in exactly one place: its header. | `firmware/hub_control/** firmware/application/** firmware/safety_mcu/** firmware/platform/**` |
| `scripts/check-consumable-triggers.ts` | `tooling-ci.yml` `consumable-triggers` | Every consumable replacement prompt is [measurement-triggered](GLOSSARY.md#measurement-triggered), and says which measurement (CLAUDE.md §2.3). | `docs/reference/commercial-model.md app/android/** common/core/** firmware/**` |
| `scripts/check-prediction-catalogue.ts` | `tooling-ci.yml` `consumable-triggers` | Every predicted fault the app shows is a reminder by the [reminder engine](GLOSSARY.md#reminder-engine)'s rules: never safety-critical, carrying a value the helmet measured, and named in every locale (NP-SW-001 §6.3.11, `SWR-PF-03` (e)). | `common/core/** locales/** app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/PredictedFaults.kt` |
| `scripts/check-lfs-caller-rules.ts` | `tooling-ci.yml` `lfs-caller-rules` | The littlefs caller rules stay true of the code. | `firmware/** scripts/check-lfs-caller-rules.ts` |
| `scripts/check-retained-store.ts` | `tooling-ci.yml` `lfs-caller-rules` | Nothing outlives a factory reset unless it was admitted by name (`REQ-FWHUB-148`, NP-FW-NVRAM-001 §3.6). | `firmware/** scripts/check-retained-store.ts` |
| `scripts/check-migration-keys.ts` | `tooling-ci.yml` `migration-keys` | Every key an app stores is sorted for migration, on every platform. | `app/** common/lib/** common/core/** common/cloudauth/** common/npps/migration-keys.json common/npps-core/src/migration_flow.rs scripts/check-migration-keys.ts` |
| `scripts/check-analytics-track-callers.ts` | `tooling-ci.yml` `analytics-track-callers` | No analytics event is sent before the sealed relay path is built, and no call site names a term of the telemetry policy. | `app/** common/** scripts/check-analytics-track-callers.ts` |
| `scripts/check-release-pins.ts` | `tooling-ci.yml` `release-pins` | A release build cannot ship with the placeholder fleet certificate pins. | `common/core/src/commonMain/kotlin/life/neurone/core/analytics/FleetConfig.kt scripts/check-release-pins.ts` |
| `scripts/check-shared-placement.ts` | `tooling-ci.yml` `shared-placement` | A file two apps use lives in `app/NeurOneShared/`. | `app/** common/** simulator/** firmware/** scripts/check-shared-placement.ts` |
| `scripts/check-firmware-constants.ts` | `tooling-ci.yml` `shared-placement` | A firmware constant has one name and one definition. | `firmware/** scripts/check-firmware-constants.ts` |
| `scripts/check-host-test-floors.ts` | `firmware-cross-build.yml` `host-tests` (`--class B`); `safety-mcu-ci.yml` `host-tests` (`--class C`); `build-all.yml` `host-tests-all` | Per-target executed-line floor for the CMake host tests (`OI-SWCI-14`). | `firmware/safety_mcu/** firmware/crypto/** firmware/common/** firmware/CMakeLists.txt firmware/bootloader/** firmware/hub_control/** firmware/vendor/** firmware/ota/** firmware/zone_announce/** firmware/hrv_biofeedback/** firmware/pbm/** firmware/cervical_vns/** firmware/sloreta_hdtdcs/** firmware/anon/** firmware/edf/** firmware/factory_reset/** firmware/uhdr_key/** firmware/shdr/** firmware/platform/** firmware/application/** ci/host-test-floors.txt scripts/check-host-test-floors.ts` |
| `scripts/check-web-page-policy.ts` | `android-ci.yml` `android-unit-tests` (`--dist`, on the built web app) | The browser app's pages limit what can run in them. | `app/NeurOneUI/web/src/wasmJsMain/resources/** scripts/check-web-page-policy.ts` |
| `scripts/check-sim-host-only.ts` | `simulator-ci.yml` `simulator-tests` (`--cross-probe`) | The simulator's sim platform layer never reaches a device image. | `firmware/** scripts/check-sim-host-only.ts` |
| `scripts/check-sim-seam-routes.ts` | `simulator-ci.yml` `simulator-tests` | Every seam of the SW-02 platform contract is accounted for in the twin. | `firmware/** scripts/check-sim-seam-routes.ts` |
| `scripts/sync-use-cases.ts` | `web-ci.yml` `web-ci` (`--check`) | `app/NeurOneShared/Resources/clinician-use-cases.json` → the use-case library both apps hold. | `app/NeurOneShared/Resources/clinician-use-cases.json common/core/src/commonMain/kotlin/life/neurone/core/consent/ClinicalUseCaseLibrary.generated.kt app/NeurOneShared/Resources/uhdr-elements.json locales/en.json scripts/sync-use-cases.ts` |
| `scripts/sync-uhdr-elements.ts` | `web-ci.yml` `web-ci` (`--check`) | `app/NeurOneShared/Resources/uhdr-elements.json` → the `UHDRElement` enum both apps hold. | `app/NeurOneShared/Resources/uhdr-elements.json common/core/src/commonMain/kotlin/life/neurone/core/models/UHDRElement.generated.kt locales/en.json scripts/sync-uhdr-elements.ts` |
| `scripts/sync-clinician-tiers.ts` | `web-ci.yml` `web-ci` (`--check`) | `app/NeurOneShared/Resources/clinician-tiers.json` → the `ClinicianUseCaseTier` enum both apps hold. | `app/NeurOneShared/Resources/clinician-tiers.json app/NeurOneShared/Resources/uhdr-elements.json common/core/src/commonMain/kotlin/life/neurone/core/models/ClinicianUseCaseTier.generated.kt locales/en.json scripts/sync-clinician-tiers.ts` |
| `ci/test_shdr_schema.py` | `shdr-schema-ci.yml` `shdr-schema-gate` | Validates `ci/shdr/shdr_fleet_schema.sql` against all privacy constraints from NP-FW-EMMC-002 §G.3 and §A.4. | `ci/shdr/shdr_fleet_schema.sql firmware/shdr/include/np_accel_shdr.h` |
| `ci/run_shdr_constraint_tests.sh` | `shdr-schema-ci.yml` `shdr-schema-gate` | Executes the SHDR fleet schema against a real [PostgreSQL](GLOSSARY.md#postgresql) and proves each integrity constraint rejects the data it exists to reject. | `ci/shdr/shdr_fleet_schema.sql ci/shdr/shdr_schema_constraint_tests.sql` |
| `ci/test_shdr_batch_writer.py` | `shdr-schema-ci.yml` `shdr-schema-gate` | The SHDR batch writer leaves no docking order in `xmin` or `ctid`. | `infra/fleet/ingest/shdr_batch_writer.sql ci/shdr/shdr_fleet_schema.sql` |
| `ci/test_warranty_nojoin.py` | `warranty-nojoin-ci.yml` `warranty-nojoin-gate` | Validates that the [warranty registration](GLOSSARY.md#warranty-registration) DB and the SHDR [fleet DB](GLOSSARY.md#fleet-database) are kept completely separate. | `ci/shdr/shdr_fleet_schema.sql ci/warranty/warranty_registration_schema.sql` |
| `ci/test_warranty_schema.py` | `warranty-nojoin-ci.yml` `warranty-nojoin-gate` | Checks the warranty registry's own columns: it is the one database in the design that holds a name, an email and a postal address. | `ci/warranty/warranty_registration_schema.sql ci/test_warranty_nojoin.py` |
| `ci/test_warranty_lifecycle.py` | `warranty-nojoin-ci.yml` `warranty-nojoin-gate` | Warranty registry lifecycle tests, on a live PostgreSQL: each rule its triggers and functions carry, checked by what the tables hold afterwards. | `ci/warranty/warranty_registration_schema.sql` |
| `ci/test_warranty_registry_config.py` | `warranty-nojoin-ci.yml` `warranty-registry-edge` | The warranty registry's edge keeps no client address and no request header in any log, writes no access-log line for the registry's routes, and keeps its logs for the operator's retention. | `infra/warranty/Caddyfile` |
| `ci/test_fleet_ingest_config.py` | `fleet-infra-ci.yml` `fleet-ingest` | The SHDR fleet ingest edge keeps no source address and no device token in any log. | `infra/fleet/Caddyfile` |
| `ci/test_fleet_relay_config.py` | `fleet-infra-ci.yml` `fleet-relay` | The [Oblivious HTTP](GLOSSARY.md#ohttp) relay's reference configuration keeps no log and passes no address on. | `infra/fleet/relay/Caddyfile` |
| `ci/test_posthog_infra.py` | `posthog-infra-ci.yml` `posthog-infra` | The PostHog stack keeps its privacy configuration. | `infra/posthog/host infra/posthog/docker-compose.hobby.yml infra/posthog/docker-compose.pin.yml infra/posthog/docker-compose.neurone.yml infra/posthog/posthog-pin.json infra/posthog/reference infra/posthog/redpanda/.bootstrap.yaml infra/posthog/clickhouse/np-posthog-users.xml infra/posthog/clickhouse/np-retention-user.xml infra/posthog/caddy/Caddyfile infra/posthog/.env.example infra/posthog/clickhouse/np-erase-user.xml infra/posthog/clickhouse/np-privacy.xml` |
| `ci/test_posthog_pin.py` | `posthog-infra-ci.yml` `posthog-infra` | The analytics stack stays pinned to one PostHog commit, and refuses a ClickHouse older than its controls need. | `infra/posthog/pin_posthog.py infra/posthog/posthog-pin.json infra/posthog/docker-compose.pin.yml infra/posthog/clickhouse_version_guard.py` |
| `ci/test_posthog_project_settings.py` | `posthog-infra-ci.yml` `posthog-infra` | Tests for `infra/posthog/apply_project_settings.py` against a fake PostHog. | `infra/posthog/apply_project_settings.py` |
| `ci/test_posthog_event_retention.py` | `posthog-infra-ci.yml` `posthog-infra` | Tests for `infra/posthog/apply_event_retention.py` against a fake ClickHouse. | `infra/posthog/apply_event_retention.py infra/posthog/clickhouse/np-privacy.xml` |
| `ci/test_posthog_erase_view.py` | `posthog-infra-ci.yml` `posthog-infra` | Tests for `infra/posthog/apply_erase_view.py` against a fake ClickHouse. | `infra/posthog/apply_erase_view.py` |
| `ci/test_posthog_query_archive.py` | `posthog-infra-ci.yml` `posthog-infra` | Tests for `infra/posthog/stop_query_archive.py` against a fake ClickHouse. | `infra/posthog/stop_query_archive.py` |
| `ci/test_posthog_erase_relay.py` | `posthog-infra-ci.yml` `posthog-infra` | Tests for `infra/posthog/erase_relay.py` against a fake ClickHouse. | `infra/posthog/erase_relay.py` |
| `ci/test_posthog_read_access.py` | `posthog-infra-ci.yml` `posthog-infra` | Who may read the analytics store, and what the read log records. | `infra/posthog/clickhouse infra/posthog/docker-compose.neurone.yml infra/posthog/read_log.py` |
| `ci/test_posthog_read_log_pipeline.py` | `posthog-infra-ci.yml` `posthog-infra` | The analytics read log's pipeline: page recorder, forwarder, drift-check runner, relay counters and the [AWS](GLOSSARY.md#aws) configuration. | `infra/posthog/docker-compose.neurone.yml infra/posthog/caddy/Caddyfile infra/posthog/page_recorder.py infra/posthog/read_log_forwarder.py infra/posthog/drift_check.py infra/posthog/erase_relay.py infra/posthog/clickhouse/np-readlog-user.xml infra/read-log-aws/main.tf infra/read-log-aws/variables.tf` |

Eight more scripts can fail a run but declare no `CI-Kind: gate`. Six are generators that a job runs in a checking mode, one is the behavioural test of a generator's audit, and one declares `CI-Kind: tool`. `check-gate-coverage.ts` leaves generators out of its population on purpose, and its header says why.

| Script | Run by | What it does (its header) |
|---|---|---|
| `scripts/sync-locales.ts` | `tooling-ci.yml` `locale-strings` (`--verify-untracked`, then two runs, the second of which must rewrite nothing); `web-ci.yml` `web-ci` | Canonical [JSON](GLOSSARY.md#json) → platform-native locale file generator. |
| `scripts/sync-socket-map.ts` | `web-ci.yml` `web-ci` (`--check`) | Canonical helmet socket geometry → shared JSON + typed tables. |
| `scripts/sync-constants.ts` | `web-ci.yml` `web-ci` (`--check`) | `common/npps/constants.json` → the constants every runtime reads. |
| `scripts/build-simulator-runtime.ts` | `web-ci.yml` `web-ci` (`--check`) | Bundle the simulator's NPPS runtime to plain JS. |
| `scripts/gen-npps-parse-golden.ts` | `web-ci.yml` `web-ci` (`--check`) | The web parser's own output, as the golden vectors the shared NPPS core is diffed against. |
| `scripts/gen-hub-descriptor-golden.ts` | `web-ci.yml` `web-ci` (`--check`) | The web compiler's own descriptors, as the Android compiler's golden vectors. |
| `scripts/test-lateralization-audit.sh` | `web-ci.yml` `web-ci` | Behavioural tests for the single-hemisphere-zone audit in `sync-socket-map.ts`. |
| `scripts/stage-user-docs.ts` | `tooling-ci.yml` `user-docs` (`--check`, then a staging run) | Collect every user document into one folder, so each platform's installation package carries them. |

Not in either table:
- **the thirteen `CI-Kind: report` files:** ten `check-*` models that no workflow runs; `assign-revisions.ts` and `watch-crate-release.ts`, which their own workflows run on a push to `main` and weekly; and `renumber-revisions.ts`;
- **the two `CI-Kind: self-test` files,** which falsify `ci/test_shdr_schema.py` in `shdr-schema-gate`;
- **the build and report scripts the workflows also call:** `build-npps-wasm.sh`, `gen-sbom.ts`, `junit-results.ts`, and `main-health.ts` (§6.20);
- **the test suites:** CMake `ctest`, Gradle, Vitest and `cargo test`. §5.1, §5.2 and §8 cover the firmware ones.

`<tree>` is the limiting case, and it is checked rather than waived: it is satisfiable **only** by a job with no relevance gate at all. §5.0's argument for `section-refs` — that every enumerable list is narrower than what it scans — is now a machine-checked property of that job rather than a paragraph, and putting `section-refs` behind any list fails the guard.

**Three decisions worth stating, because each is a place the guard is deliberately weaker than it could be.**

1. **A is a union rule — "gated by SOME job that builds it", not "by the job that builds it".** Both firmware host-test jobs configure the whole super-project (`cmake … firmware`, then `ctest -R`/`-E` to partition), so each *builds* modules the other *owns*. §5.0 decided on purpose that a `firmware/safety_mcu/**` change must not rebuild the bootloader. A per-job rule would report that decision as a defect, and a guard that reports decisions as defects gets switched off. What must never be true is a module built by jobs and gated by **none** — that is the silent staleness `build-all.yml` backstops weekly, caught here on the PR instead.
2. **Only PR-triggered workflows count, on both sides.** `build-all.yml` runs weekly and unconditionally, so letting it satisfy a coverage claim would mean "this is checked" where the truth is "this is checked within seven days". It neither requires nor provides coverage.
3. **Minimality is not checked.** Over-broad scoping costs runner minutes; under-broad scoping costs coverage, silently. Only the second is a correctness question.

**Falsified by construction, against the real tree, in both axes.** Five mutations, each the shape of a miss actually made here:

| Mutation | Reported |
|---|---|
| `add_subdirectory(hextile)` added to `firmware/CMakeLists.txt`, no list touched — the shape OI-SWCI-08 was raised for | `A: firmware/hextile/** is in the CMake build graph of firmware-cross-build.yml:main-firmware and in scope for NO PR-triggered job`, exit 1 |
| `firmware/hrv_biofeedback/**` deleted from the Class B list | `A: firmware/hrv_biofeedback/** … in scope for NO PR-triggered job` |
| `docs/**` removed from `NP_SCOPE_DOCNAMING` — the #306 shape | `B: scripts/check-doc-filenames.ts declares it scans docs/**, but every PR-triggered job that runs it (tooling-ci.yml:doc-naming) is gated by a relevance list that does not cover it` |
| `section-refs` given a relevance gate — the OI-SWCI-38 shape | `B: scripts/check-section-refs.ts declares it scans <tree>, but …` |
| `app/ios/**` removed from `NP_SCOPE_CONSENT` — half a population dropped | `B: scripts/check-consent-reachability.ts declares it scans app/ios/**, but …` |

Restored, the guard reports `scanned: 26 PR-triggered job(s) in 10 workflow(s) · 5 cmake configure(s) · 21 build-graph target(s) · 11 gate(s)` and prints the full attribution — every module and every declared population next to the job that gates it — then PASS. Its `--self-test` carries 21 cases and asserts both that each rule fires and that none over-fires: the union rule, the weekly-backstop exclusion, the `NP_BUILD_TESTS`/cross-compile module split, prefix coverage in both directions, and two shapes it refuses to guess at.

**One false positive was found and fixed during that work, and it mattered.** The `changes` job in `tooling-ci.yml` carries lines like `assert scope.docnaming.paths true scripts/check-doc-filenames.ts`, which name a gate as test *data*. A substring match read that as an invocation — and because `changes` has no relevance gate, the guard then believed an ungated job ran the doc-naming guard, so every coverage question about it answered "covered" for free. Invocation is now anchored (optional interpreter, then the gate path), and a case pinning it is in the self-test.

**Its first exercise was not a fixture.** This branch was written against the pre-phase-8 tree, where the answer was 19 build-graph targets. Rebasing onto §4.8 added two modules the guard had never seen — `firmware/application/` (host-test **and** cross closure, since `np_app_link_agreement_tests` registers a host target) and `firmware/platform/` (cross-only, like `hrv_biofeedback`) — and phase 8 had put both on the Class B relevance list, so the count moved 19 → 21 and the run stayed green. That is the outcome to want and it is worth naming as evidence rather than as reassurance: the guard read a build graph it did not grow up with, attributed both new modules to the jobs that build them, and agreed with a decision made independently in another PR.

**What it still does not check.** A relevance list can be right about paths and wrong about dependencies: a header included across module boundaries, a generated file consumed by a build whose list names neither. Axis A sees `add_subdirectory()`, not `#include`. `build-all.yml` remains the backstop for undeclared dependency edges (§5.5) and this does not replace it — it removes the *enumerable* half of the drift, which is the half that was being caught by hand.

### 5.1 `firmware-cross-build.yml` (Class B — bootloader + main firmware)

```yaml
name: Firmware Cross-Compile (ARM)

# Trigger only on what this build actually compiles. firmware/safety_mcu/** is
# deliberately ABSENT: it is a separate CMake project with its own toolchain and
# its own workflow, and is not a dependency of the bootloader or main firmware.
#
# The two lists below MUST stay identical. GitHub Actions does not support YAML
# anchors/aliases, so the duplication cannot be collapsed — same constraint, and
# same reason, as firmware-host-tests.yml. When adding a module, edit BOTH.
on:
  push:
    paths:
      - 'firmware/bootloader/**'
      - 'firmware/hub_control/**'
      - 'firmware/vendor/**'
      - 'firmware/crypto/**'
      - 'firmware/ota/**'
      - 'firmware/zone_announce/**'
      - 'firmware/hrv_biofeedback/**'
      - 'firmware/pbm/**'
      - 'firmware/cervical_vns/**'
      - 'firmware/sloreta_hdtdcs/**'
      - 'firmware/edf/**'
      - 'firmware/factory_reset/**'
      - 'firmware/uhdr_key/**'
      - 'firmware/common/**'
      - 'firmware/CMakeLists.txt'
      - 'firmware/cmake/arm-none-eabi.cmake'
      - '.github/workflows/firmware-cross-build.yml'
  pull_request:
    paths:
      - 'firmware/bootloader/**'
      - 'firmware/hub_control/**'
      - 'firmware/vendor/**'
      - 'firmware/crypto/**'
      - 'firmware/ota/**'
      - 'firmware/zone_announce/**'
      - 'firmware/hrv_biofeedback/**'
      - 'firmware/pbm/**'
      - 'firmware/cervical_vns/**'
      - 'firmware/sloreta_hdtdcs/**'
      - 'firmware/edf/**'
      - 'firmware/factory_reset/**'
      - 'firmware/uhdr_key/**'
      - 'firmware/common/**'
      - 'firmware/CMakeLists.txt'
      - 'firmware/cmake/arm-none-eabi.cmake'
      - '.github/workflows/firmware-cross-build.yml'
  workflow_dispatch:

# Least privilege. Required for actions/checkout, which hard-fails without it
# once the repository is private. Matches every other workflow in the repo.
permissions:
  contents: read

jobs:
  cross-build:
    name: ${{ matrix.name }}
    runs-on: ubuntu-latest
    continue-on-error: ${{ matrix.experimental }}
    strategy:
      fail-fast: false
      matrix:
        include:
          - name: Bootloader (i.MX RT1062)
            src: firmware/bootloader
            toolchain: firmware/cmake/arm-none-eabi.cmake
            experimental: true
          - name: Main firmware (i.MX RT1062, Class B)
            src: firmware
            toolchain: firmware/cmake/arm-none-eabi.cmake
            experimental: true
    steps:
      - uses: actions/checkout@v4

      - name: Install ARM GNU toolchain
        uses: carlosperate/arm-none-eabi-gcc-action@v1
        with:
          release: '13.2.Rel1'

      - name: Record toolchain version
        run: arm-none-eabi-gcc --version

      - name: Configure
        run: |
          cmake -B build/cross -G Ninja \
                -DCMAKE_TOOLCHAIN_FILE=${{ github.workspace }}/${{ matrix.toolchain }} \
                -DCMAKE_BUILD_TYPE=Release \
                ${{ matrix.src }}

      - name: Build
        run: cmake --build build/cross

      - name: Report image size
        if: success()
        run: find build/cross -name '*.elf' | xargs -r arm-none-eabi-size

      - name: Upload map and logs on failure
        if: failure()
        uses: actions/upload-artifact@v4
        with:
          name: cross-build-${{ strategy.job-index }}
          path: |
            build/cross/**/*.map
            build/cross/**/CMakeFiles/*.log
          retention-days: 7
          if-no-files-found: ignore
```

### 5.2 `safety-mcu-ci.yml` (Class C — safety MCU)

Deliberately a single job, not a matrix. One named check, one answer.

```yaml
name: Safety MCU CI (STM32G071, Class C)

# SW-01 Class C — the firmware that owns every stimulation enable GPIO.
# Its own workflow rather than a matrix leg so its build status is a single
# named check rather than something you read out of a mixed-class matrix
# (NP-SW-CI-001 §5, OI-SWCI-03).

on:
  push:
    paths:
      - 'firmware/safety_mcu/**'
      - 'firmware/cmake/stm32g071.cmake'
      - 'firmware/crypto/**'          # np_crypto is consumed by SW-01 (Class C)
      - '.github/workflows/safety-mcu-ci.yml'
  pull_request:
    paths:
      - 'firmware/safety_mcu/**'
      - 'firmware/cmake/stm32g071.cmake'
      - 'firmware/crypto/**'
      - '.github/workflows/safety-mcu-ci.yml'
  workflow_dispatch:

# Least privilege. Required for actions/checkout, which hard-fails without it
# once the repository is private. Matches every other workflow in the repo.
permissions:
  contents: read

jobs:
  safety-mcu-cross-build:
    # Phase 4 (§6.5) renamed this to "…, Class C" and promoted it out of
    # continue-on-error.  "Cross-compile" is now literal: the step below builds
    # np_safety_mcu_objs, not the image, because Defect E (§4.4) means no image
    # can link.  Phase 7 re-points it at the full build.
    name: Cross-compile (STM32G071, Cortex-M0+, Class C)
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4

      - name: Install ARM GNU toolchain
        uses: carlosperate/arm-none-eabi-gcc-action@v1
        with:
          release: '13.2.Rel1'

      - name: Record toolchain version
        run: arm-none-eabi-gcc --version

      - name: Configure
        run: |
          cmake -B build/safety-mcu -G Ninja \
                -DCMAKE_TOOLCHAIN_FILE=${{ github.workspace }}/firmware/cmake/stm32g071.cmake \
                -DCMAKE_BUILD_TYPE=Release \
                firmware/safety_mcu

      # Phase 4: --target np_safety_mcu_objs.  The image-size step that stood
      # here is removed with it — there is no image, and `find … *.elf` matching
      # nothing exits 0, so it would have been a step that always passed while
      # proving nothing.  Both return at phase 7.
      #
      # THEY DID RETURN, AT PHASE 7 (§4.4.2).  The live workflow now runs
      # Compile → Link → Report image size → Assert image fits its budgets →
      # Assert no test double reached the image.  The listing in this section is
      # the phase-4 snapshot and is kept as the record of what was decided then;
      # `.github/workflows/safety-mcu-ci.yml` is the source of truth.
      - name: Compile (all Class C translation units)
        run: cmake --build build/safety-mcu --target np_safety_mcu_objs

      - name: Upload map and logs on failure
        if: failure()
        uses: actions/upload-artifact@v4
        with:
          name: safety-mcu-build
          path: |
            build/safety-mcu/**/*.map
            build/safety-mcu/**/CMakeFiles/*.log
          retention-days: 7
          if-no-files-found: ignore
```

Note the `firmware/crypto/**` trigger. `np_crypto` is consumed by the safety MCU and is recorded as Class C as well as Class B, so a change there can break this build. `firmware-host-tests.yml` already lists `firmware/crypto/**` for the same reason.

### 5.3 Toolchain version pinning

`firmware/cmake/arm-none-eabi.cmake` already enforces a minimum of 12.3 and queries `-dumpfullversion` rather than `-dumpversion` — correct, since plain `-dumpversion` returns only the major number on GCC 7 and later, which would let "12" falsely satisfy a "12.3" gate. The action is pinned to a specific release rather than `latest` so that a toolchain change is a reviewable commit and not an unexplained red build. `13.2.Rel1` is the conservative pin; 14.2.1 was used for the measurements in §4 and also satisfies the gate.

### 5.4 Size gating

No separate size-checking step. The bootloader already links with `-Wl,--print-memory-usage`, and its linker script carries `ASSERT((_bootloader_end - ORIGIN(OCRAM)) <= _bl_max_size, ...)`. A region overflow fails the link and therefore the job — as Defect C demonstrates. **The link failing is the size test.** A second size-parsing step could disagree with the linker, and the linker is authoritative.

### 5.5 `build-all.yml` — the unscoped backstop

Per-PR path scoping has two blind spots that no amount of careful `paths:` maintenance closes:

1. **Undeclared dependency edges.** If module A's build depends on module B and nobody put `firmware/B/**` in A's paths list, a change to B never triggers A. A stays green forever while being broken. The enumerated lists in §5.1 and §5.2 are hand-maintained and *will* drift — that is not pessimism, it is the failure mode `firmware-host-tests.yml` already documents in its own header.
2. **Rot from outside the repository.** GitHub runner images update, actions publish new majors, the pinned toolchain gets yanked, an upstream SOUP dependency changes. None of that is a code change, so no `paths:` filter can ever fire on it. A repository with only scoped triggers can sit broken for months and look green, because nothing ran.

`build-all.yml` closes both. It has **no `paths:` filter at all** — that is the entire point — and builds and tests everything from a clean checkout.

```yaml
name: Build All / Test All

# The unscoped backstop for the per-PR path scoping in NP-SW-CI-001 §5.0.
# No paths filter, deliberately: this exists to catch what scoped triggers
# structurally cannot — undeclared dependency edges between modules, and rot
# originating outside the repo (runner image updates, action majors, toolchain
# changes) that no code change would ever trigger.

on:
  schedule:
    - cron: '0 6 * * 1'        # Mondays 06:00 UTC — one clean full build per week
  workflow_dispatch:            # on demand, e.g. before a release or a tooling cut

permissions:
  contents: read

jobs:
  # host tests — all targets, no ctest filtering
  # firmware cross-build — bootloader + main firmware
  # safety MCU cross-build
  # (each mirrors its scoped counterpart, minus the paths: filter)
```

**Failure policy differs from the scoped workflows.** A red `build-all` does not block any PR — it is not a PR check. It means something drifted, and it should be loud out-of-band rather than silently reported: it wants a notification, not a status badge nobody reads. How that notification is delivered is OI-SWCI-10.

**Cadence.** Weekly is the starting proposal, not a measured one. Nightly costs more runner minutes for a repo where firmware changes are not daily; weekly risks up to seven days of undetected drift. Worth revisiting once there is a base rate for how often it actually catches something.

### 5.6 `codeql.yml` — per-language scoping on pull requests (Rev 21)

**What changed.** Until 2026-09-22 `codeql.yml` was the only PR-triggered workflow without a relevance list: every PR ran all seven [CodeQL](GLOSSARY.md#codeql) legs, whatever it touched. It now follows the §6.7.2 shape — a `changes` job (`CodeQL scope`) resolves one list per CodeQL language against the PR's merge-base diff — with one difference forced by the matrix: a job-level `if:` cannot read `matrix`, so per-language skipping is done by **building the matrix** (`include` from the job's language × build-mode table) rather than by `if:`. A skipped language has no job and no check context at all.

**What is never scoped.** Only `pull_request` is scoped. `push` to `main` and the weekly `schedule` analyse every language unconditionally: the push is the baseline each PR's alerts are compared against, and the schedule is what re-scans unchanged code when the query packs change — CodeQL's equivalent of §5.5's backstop. Any unresolvable base on a PR also analyses everything (fail-safe direction: analyse).

**Why a dynamic matrix, not `on: … paths:`.** §6.7.1. None of the seven `Analyze (…)` contexts is a required check today — OI-SWCI-04 deliberately left them out of the `Safety` ruleset, and the ruleset has no "require code scanning results" rule (confirmed 2026-09-22) — so a `paths:` filter would not deadlock now. It would the day someone requires them. The analyze job's own `if:` exists only because GitHub rejects an empty matrix, and skips only when every language is a definite `false`.

**The lists** are measured, not inferred: each names the directories `git ls-files` finds holding that language, because the matcher supports `prefix/**` and exact paths only. `codeql.yml` and the matcher are in every list. `locales/**` is deliberately absent from the java-kotlin and swift lists — the compiled legs run the locale generator, but what it emits is string resources, not code CodeQL analyses, and a locale edit that breaks the build is `android-ci.yml`'s / `ios-ci.yml`'s failure to report.

**Known costs.** (1) A new directory holding one of these languages must be added to its list, or its edits are analysed only by the next push to `main` or the weekly run — `--check-tree` catches a typo, not an omission. (2) On a PR that skips a language, the code-scanning `CodeQL` check may note that a configuration present on `main` has no analysis on the PR; that is informational and cannot hide an alert in code the PR did not touch.

**CodeQL does not check anything across languages.** Recorded here because it bears on what these lists can promise: each language is a separate database, so no CodeQL leg — scoped or not — checks that the firmware's C wire formats agree with the Swift, Kotlin or TypeScript code that parses them. That remains the job of the repository's own gates.

**One thing is never analysed: vendored third-party code (`.github/codeql/codeql-config.yml`, 2026-11-27, `OI-PRIV-44`).** The config's `paths-ignore` excludes `simulator/vendor/**`, and nothing else. Those files are committed byte for byte from upstream (Three.js 0.164.1 and two fonts), and each one's SHA-256 is pinned (`simulator/vendor/VENDOR.md`, `NP-SIM-FW-001` `REQ-SIMFW-30` (d)). So a finding in them cannot be fixed in place, and every upstream update would raise the same findings again. The first such finding was `js/insecure-randomness` on Three.js's `MathUtils.generateUUID`, whose value names a scene object and is no secret (PR #1103). Vendored code is reviewed through its SOUP record, `NP-SOUP-SIM-001`, instead. The config is in every leg's relevance list, so an edit to it runs every leg. **An exclusion added to it later needs its reasoning written in the config and here.**

## 6. Phased rollout

A permanently red required check trains reviewers to ignore it, which is worse than no check. So both workflows land reporting-only and are promoted independently as each defect closes. The two workflows are on separate tracks — the Class C safety MCU is not gated behind Class B bootloader work.

| Phase | Workflow | Action | Exit criterion |
|-------|----------|--------|----------------|
| ~~0~~ | both | ~~Land `firmware-cross-build.yml` and `safety-mcu-ci.yml`, cross-build legs `continue-on-error: true`~~ **COMPLETE 2026-08-08** | ~~Jobs run, log the known failures, block nothing~~ **Met — see §6.1** |
| ~~1~~ | cross-build | ~~Fix Defect B (bootloader C runtime)~~ **COMPLETE 2026-08-09** | ~~Bootloader link resolves `memcpy`/`memset`~~ **Met — 26 unresolved → 0; see §6.2** |
| ~~2~~ | cross-build | ~~Fix Defect C (OCRAM arithmetic) — see §4.3; the linker script **and** the duplicate constant in `np_main.c`~~ **COMPLETE 2026-08-09** | ~~Bootloader links; no region overflow~~ **Met — 101.56% → 100.00%, `rc=0`; see §6.3** |
| ~~3~~ | cross-build | ~~Drop `continue-on-error` on the bootloader leg~~ **COMPLETE 2026-08-09** | ~~Bootloader leg blocking~~ **Corrected — see below. Met: a failing bootloader leg makes the workflow run conclude `failure`; demonstrated by breakage/revert, §6.4** |
| ~~4~~ | safety-mcu | ~~Vendor STM32G0 CMSIS/HAL (Defect A) per §9~~ **COMPLETE 2026-08-09 — CMSIS device headers only, not the HAL (OI-SWCI-06 closed)** | ~~Safety MCU compiles; drop its `continue-on-error`~~ **Corrected — see below. Met: all 10 Class C TUs compile for STM32G071 (4 errors → 0), and the compile leg is promoted to gating; see §6.5** |
| ~~5~~ | cross-build | ~~Populate `NP_PLATFORM_INCLUDE_DIRS` with the MCUX SDK path — currently an empty stub in `firmware/CMakeLists.txt`~~ **COMPLETE 2026-08-09 — the MCUX premise was wrong; the work was Defect D (§4.6). MCUX decoupled to OI-SWCI-20** | ~~Main firmware leg builds; drop its `continue-on-error`~~ **Met as written — 1 error → 0, `rc=1` → `rc=0`, and the leg is promoted to gating; see §6.6** |
| ~~6~~ | both | ~~Add all three checks to branch protection~~ **COMPLETE 2026-08-10.** Made the checks *requirable* — workflow-level `paths:` filters converted to job-level `if:` so every check reports on every PR, and the moving counts removed from two check contexts — then Steve added the `required_status_checks` rule to the `Safety` ruleset with seven contexts (§6.7.8) | ~~Cross-compile regressions become unmergeable~~ **Met — and the load-bearing assumption was verified rather than assumed.** A docs-only PR carries five of the seven required contexts at `conclusion: skipped`, GitHub marks all seven `isRequired: true`, and the PR reads `CLEAN`/`MERGEABLE`, not `BLOCKED`. See §6.7.5 |
| 7 | safety-mcu | Implement the SW-01 platform layer (Defect E, §4.4, OI-SWCI-17) and re-point the CI leg from `np_safety_mcu_objs` to the full build. **COMPLETE (2026-08-11) — see §4.4.2.** `firmware/safety_mcu/platform/` supplies all 25 `np_hal_*` symbols in eight TUs; the image links; the leg builds both the compile target and the link target, reports image size against an asserted file count, and fails on flash > 80 %, static SRAM > 50 %, any `tests/*.c.obj` in the link map, or any undefined `np_hal_*`. Closing Defect E exposed a second link blocker behind it (the `.fault_latch` placement) and a third in the restored size step itself (the `.elf` suffix), both fixed. A seventh Class C host-test target (`np_hal_platform_tests`) covers the behavioural contract the header could not enforce, verified by mutation. | **Met:** `np_safety_mcu.elf` links (54,140 B; 35,960 B flash = 27.4 %; 824 B SRAM = 2.2 %; 0 undefined `np_hal_*`, was 24); 28/28 host tests pass; the size step fails on a zero-file match. **Not claimed:** bench validation — no hardware exists (OI-SWCI-27..34) |
| ~~8~~ | cross-build | ~~Create the SW-02 application target (§4.7, OI-SWCI-21), which needs the SW-02 platform layer and the MCUX SDK integration (OI-SWCI-20), and point the main-firmware leg at it~~ **COMPLETE 2026-09-01 — see §4.8 and §6.8.** OI-SWCI-20 and OI-SWCI-21 closed; OI-SWCI-35 closed in passing | ~~Main firmware **links**; an SW-02 image exists~~ **Met — `np_application.elf`, 0 unresolved symbols out of a starting 102, loadable image 48,208 B of the 440 KiB reservation; the leg asserts the artifact, not only the build** |
| ~~9~~ | cross-build | ~~Decide and establish the i.MX RT1062 FlexRAM partition (§4.8.5, OI-SWCI-39): both linker scripts assert an ITCM/DTCM/OCRAM map that no code chooses~~ **COMPLETE 2026-09-02 — see §4.10 and §6.9.** ITCM 0 / DTCM 16 banks / FlexRAM OCRAM 0, established by `np_flexram.c` at boot step B-0 | ~~The partition is stated once as a decision, written by code, and disagreement between the code and either linker script fails a check~~ **Met — one host suite, five new cases in another, three link `ASSERT`s and two artifact assertions, all mutation-tested (§6.9)** |

**The phase-5 exit criterion was NOT corrected, and that is worth stating explicitly because every phase before it needed one.** "Main firmware leg builds; drop its `continue-on-error`" is met verbatim. What was wrong in phase 5's row was its *premise*, not its criterion: "Populate `NP_PLATFORM_INCLUDE_DIRS` with the MCUX SDK path" asserted that the SDK was what stood between this leg and green. Measured with `-k 0` on `143b023`, the whole super-project produced **one** error — Defect D — and **zero** missing-header errors, because the platform layer is stubbed rather than called into. No MCUX header is needed to build what is in this repository today.

The SDK is still needed for real device bring-up and the `# ← append MCUX SDK path` marker at `firmware/CMakeLists.txt:132` stands, but it is not build-gating work and leaving it in the phase-5 row implied phase 5 was blocked on it. It is decoupled and re-raised as **OI-SWCI-20**.

Read this alongside §4.7, which is where the caution that phases 2–4 spent on their criteria has gone instead. The criterion is achievable exactly as written, and the reason it is achievable is that "builds" for SW-02 means *compiles* — there is no SW-02 executable target to link. That is the same distinction phase 4 was caught by, arriving one level further out, and it is handled by wording rather than by correction.

**The phase-4 exit criterion was corrected when phase 4 landed**, in the same way and for the same reason as phases 2 and 3. Rev 1–E stated it as "Safety MCU compiles; drop its `continue-on-error`", written on the assumption that Defect A was the only thing between the Class C firmware and a working build. It was not. Vendoring the headers made the firmware **compile**; it did not make it **link**, because Defect E (§4.4) leaves 24 first-party `np_hal_*` platform symbols undefined and was invisible until the compile stage was cleared. Note the criterion's own wording is "compiles", which is now literally true — but `cmake --build` on the executable target includes the link, so a leg pointed at the executable stays red no matter how correct the vendoring is.

Promoting a permanently-red leg is precisely what §6 opens by refusing to do. So the criterion is now split along the line the defects actually fall on: **compilation of every Class C translation unit for STM32G071 is gated from phase 4** — that is exactly the property Defect A broke, it is real regression surface, and it is verified by its own `np_safety_mcu_objs` target — while **linking the image** becomes phase 7, gated on the platform layer existing. The alternative was to hold a working gate hostage to an unrelated open defect for as long as Class C driver development takes.

This is deliberately *not* dressed up as full coverage. A green safety-MCU check after phase 4 means "every Class C source compiles for the target"; it does **not** mean an image exists. §5.2's job name and §8's traceability row both say so, so the check cannot be read as more than it is.

**The phase-3 exit criterion was corrected when phase 3 landed.** Rev 1–D stated it as "Bootloader leg blocking", which overclaims in a way worth being precise about, because the two properties have different owners. Dropping `continue-on-error` changes what the *workflow* reports: a failing job stops being excluded from the run conclusion, so the run concludes `failure` instead of `success`. Whether a failing run can actually **prevent a merge** is branch protection — a required-check policy, an admin setting outside the repository, and still an open decision (OI-SWCI-04, phase 6). Nothing in phase 3 touches merge enforcement. Measured on the day phase 3 landed: `main` carries no branch-protection object (`GET /branches/main/protection` → 404), and the sole ruleset (`Safety`, active) contains exactly two rules, `deletion` and `non_fast_forward`. Neither is a `required_status_checks` rule, so no check of any kind can currently prevent a merge. (§6.1 recorded that ruleset as having an empty rules array in 2026-08-08; the two protective rules have been added since, and neither changes the conclusion.) The criterion now reads "a failing bootloader leg makes the workflow run conclude `failure`" — which is what was demonstrated.

Worth reading alongside that: `continue-on-error` suppresses **less** than the name suggests. It does not hide the job and it does not hide the check. A masked job still reports `conclusion: failure` at job level, and its check-run still shows a red ✗ in the PR check list — `Main firmware (i.MX RT1062, Class B)` does exactly this on every run today. The *only* thing `continue-on-error` suppresses is the job's contribution to the run conclusion. So "the job goes red" was never the thing phase 3 changed, and a phase-3 verification that looked only at job or check-run state would have passed identically before the change. The run conclusion is the single discriminating signal, which is why §6.4 is built around it.

**The phase-2 exit criterion was corrected when phase 2 landed.** Rev 2 and Rev 3 stated it as "`--print-memory-usage` under 100%", which is not achievable and never was: the bootloader, the staging area and the stack are specified to *tile* OCRAM, so a correct layout reports exactly 100.00%. `ld` errors on **overflow**, not on full allocation, so 100.00% links cleanly and zero headroom is the design rather than a near miss. Anyone working to the original wording would have concluded a correct fix had failed, and the obvious way to "reach" under 100% is to shrink the staging reservation below what the memory map actually allows. The criterion now reads "links successfully; no region overflow".

**Phase 7 is complete (2026-08-11).** Rev 8 recorded it as *unblocked but not started*, and was careful that "unblocked" meant its **precondition** was done — the platform contract single-sourced in `np_safety_hal.h` — **not** that any part of the driver work had happened. That distinction is worth keeping in view now that the work has landed, because the same care applies to the closure: **§4.4.2 records that the image links and its unit tests pass, and deliberately does not record that the platform layer is validated.** No hardware exists in this programme yet, so nothing here has been measured on silicon; the register sequences, the NTC pin map and the entire impedance analog front end are design-review artifacts awaiting the G1 gate. A reader — or a dashboard — that reads "Defect E closed, SW-01 links" as "the safety MCU firmware is verified" would be drawing exactly the inference this document has refused to license at every previous phase. The two most useful things phase 7 produced are not in the table above. First, **closing the visible defect exposed two more behind it**: the `.fault_latch` section could not link at all, and the image-size step that was about to be restored would have passed over a file whose name no target produced. Both had been unobservable for the same reason — nothing had ever linked — which is §4.7's lesson arriving twice more. Second, **writing the driver falsified a contract the header stated**: `np_hal_gpio_init()` as literally specified ("direction only") drives every active-LOW stimulation enable LOW for the window before `np_gpio_mgr_init()` runs. That is not a defect anyone could have found by reading; it appears the first time someone has to decide the order of two register writes.

Phase 4 is independent of phases 1–3 and 5 and can be worked in parallel — giving the safety MCU its own workflow is what makes that separation clean.

~~Phases 4 and 5 both mean bringing a vendor SDK into the build, which is an SOUP decision with design-control consequences.~~ **Half true, and corrected at phase 5.** Phase 4 did mean bringing a vendor SDK in, and the SOUP decision in §9 is what unblocked it. **Phase 5 did not.** It was a one-line first-party firmware defect (§4.6), and no vendored header was needed to close it. The MCUX SDK remains a live SOUP obligation under §9.3 whenever it is integrated, but it is no longer on any phase's critical path — OI-SWCI-20.

### 6.1 Phase 0 as implemented (2026-08-08)

> **Historical record — the counts and the blocking column below are as of 2026-08-08.** Phase 1 added `np_bootloader_mem_tests` and phase 2 added `np_bootloader_app_image_tests` to the Class B side, so the live figures are 6 + 21 = 27 (see §6.2, §6.3). The "Blocking?" column is also superseded: phase 3 promoted the bootloader leg in both `firmware-cross-build.yml` and `build-all.yml`, so "cross legs no" is no longer true of the bootloader (see §6.4). The reasoning in this section is unaffected; only the arithmetic and the one column moved.

Three workflows landed, not two: §5's table covers the two scoped ones, and §5.5's `build-all.yml` is the third.

| File | Jobs | Blocking? |
|------|------|-----------|
| `safety-mcu-ci.yml` | `host-tests` (6 Class C targets) → `cross-build` (`needs: host-tests`) | host-tests yes; cross-build no |
| `firmware-cross-build.yml` | `host-tests` (19 Class B targets) → `main-firmware` (`needs: host-tests`); `bootloader` unconditional | host-tests yes; cross legs no |
| `build-all.yml` | `host-tests-all` (25, unfiltered, + partition guard), `safety-mcu-cross`, `bootloader-cross`, `main-firmware-cross` | not a PR check |

**`firmware-host-tests.yml` is retired** (OI-SWCI-09). Its 25 ctest targets were partitioned 6 + 19 across the two scoped workflows — disjoint, union verified equal to the original 25-name list. Two things make the split self-detecting rather than audit-dependent: each scoped workflow asserts its own selected-target count before running anything, and `build-all.yml` re-checks the whole partition (total = 25, 6 + 19 = 25, no overlap, no orphan) every week. That is a partial down-payment on OI-SWCI-08 for the ctest axis; the `paths:`-vs-build-graph axis was closed separately on 2026-09-01 by `scripts/check-ci-scope.ts` (§5.0.2).

**The host-test jobs are NOT `continue-on-error`.** Phase 0's reporting-only mandate covers the *new* cross-compile verification. `firmware-host-tests.yml` was a blocking check, and making its successor non-blocking during absorption would have been exactly the silent coverage regression OI-SWCI-09 warned about.

**Verified before retirement:** `main` carries no branch-protection object and the sole ruleset (`Safety`) has an empty rules array, so no required status check referenced `CMake host tests (25 targets)`. Retiring the workflow could not wedge merges.

**Defect D (new, undocumented in §4).** §4 row 4 records the main-firmware super-project as "fails at bootloader; remainder never attempted" — measured under a sequential generator. Under Ninja it fails *first* at `firmware/hub_control/modules/np_mod_pbm.c:112`, `implicit declaration of function 'np_pbm_dose_load_cal'` (did you mean `np_pbm_dose_load_cal_stub`?). With `-k 0` both that and the bootloader link failure appear. This is a fourth blocking defect, independent of A, B and C; the main-firmware leg therefore carries diagnostic value the bootloader leg does not. Not fixed here — it is a firmware change needing design review. Raised as OI-SWCI-12.

#### 6.1.1 What the partition guard does and does not prove

The absorption was reviewed against the question "what could silently lose coverage that a count assertion would not catch?" Four things were checked and are closed; four are named limitations rather than gaps that were missed.

**Closed by verification, not by assumption:**

- **Argument-vector drift.** The classic lossless-absorption failure is 6 + 19 green targets that verify materially less than the 25 did, because a successor quietly dropped `CMAKE_BUILD_TYPE=Debug` (→ `NDEBUG` → every `assert()` becomes a no-op), `--no-tests=error`, a sanitiser, or `-Werror`. Diffed against `git show origin/main:.github/workflows/firmware-host-tests.yml`: both successors configure with exactly `-DCMAKE_BUILD_TYPE=Debug -DNP_BUILD_TESTS=ON -DCMAKE_CROSSCOMPILING=OFF` and run `ctest --output-on-failure --no-tests=error`. The only delta is the `-R`/`-E` selection, which is the intended change.
- **Guards that cannot fire.** No `set +e`, no `|| true`, no `--no-tests=ignore`, no `cmake --build -k 0`, no `if: always()`, no `--repeat` in any of the three files. `continue-on-error` is job-level only and appears on exactly the cross-compile legs — never on a step, never on a `host-tests` job.
- **Orphaned targets are impossible by construction.** Class B's selection is the *complement* (`ctest -E`) of the Class C regex, not an independently maintained list of 19. A newly added test therefore lands in Class B automatically and trips its count assertion **on the PR that adds it**, rather than surfacing in the weekly run up to seven days later. "No orphan" is a per-PR structural property, not an audit.
- **`firmware/cmake/`** holds exactly `arm-none-eabi.cmake` and `stm32g071.cmake`, both named in the union of the two path lists, so the whole-directory glob the retired workflow used is fully reproduced *today*.

**Named limitations — recorded, not closed (OI-SWCI-14):**

1. **The counts are literals, not a manifest.** `build-all.yml` compares `ctest -N` against hardcoded 25/6/19. That catches arithmetic drift (add, delete, rename-out-of-regex) but not *substitution*: renaming a target, or deleting one and adding a trivial replacement in the same PR, leaves 25 = 6 + 19 intact and passes. A checked-in name manifest diffed against `ctest -N` would make substitution a visible line in the diff. Not built here.
2. **Intra-target erosion is invisible by construction.** A ctest entry is one process. Dropping a source file from a test executable, `#ifdef`-ing out a block, losing runner lines, or an early `return` under a CI env check all leave the name registered and green. **`6 + 19 = 25` is a partition guarantee, not a coverage guarantee**, and should not be read as one. A per-target case count or a gcov floor in the weekly job is the natural place to address this.
3. **A third file added under `firmware/cmake/`** would trigger neither workflow, because §5.1/§5.2 specify single named files rather than the directory glob. Complete today; not future-proof.
4. **The Class C regex is duplicated across all three workflows** — GitHub Actions has no mechanism to share an `env:` across files short of a composite action or reusable workflow. Divergence is partially self-catching: widening or narrowing the regex in a scoped workflow trips that workflow's own count assertion.

A terminal `gate` job asserting `needs.host-tests.result == 'success'` was considered and not added: it is redundant while the `host-tests` jobs are themselves blocking. It becomes relevant at Phase 6, when required-check policy is set.

**Also still stale:** references to `firmware-host-tests.yml` remain in `docs/np_sw_001.md`, `docs/np_dhf_001.md`, `docs/status/pending-decisions.md`, `docs/status/document-register.md` and `docs/status/completed-decisions.md`. The in-repo section-ref guard does not validate workflow filenames, so nothing fails on them. Sweeping them is OI-SWCI-13.

### 6.2 Phase 1 as implemented (2026-08-09)

Defect B is closed. Measured before and after on the same host (macOS, ARM GNU 14.2.1), exit codes captured directly rather than through a pipe:

| | before | after |
|---|---|---|
| configure | `rc=0` | `rc=0` |
| build | `rc=2` | `rc=2` |
| unresolved `memcpy` | 19 | **0** |
| unresolved `memset` | 7 | **0** |
| unresolved, any symbol | 26 | **0** |
| remaining errors | region overflow + 26 unresolved | **region overflow only** |

**The bootloader leg is still red, and that is the expected phase-1 outcome, not a failure.** The sole remaining error is Defect C — `OCRAM: 520 KB / 512 KB / 101.56%`, `region 'OCRAM' overflowed by 8192 bytes`. That was phase 2, **closed 2026-08-09 — see §6.3**; it needed `bootloader_imxrt1062.ld` and the duplicate constant at `np_main.c:220` addressed together (OI-SWCI-02). `continue-on-error` stays on the bootloader leg even now that it is green; dropping it is phase 3 — **done 2026-08-09, see §6.4**.

**The bootloader gained its first host test.** `np_bootloader_mem_tests` covers `src/np_mem.c` only — zero length; 1/2/3/4/8-byte lengths; unaligned source, unaligned destination and both; lengths crossing a word boundary; an exhaustive 8×8×18 offset/length matrix; non-zero and high-bit `memset` fills; `int`→`unsigned char` truncation; 4 KiB and 8 KiB transfers at every start alignment — against the host libc as oracle, in canary-framed buffers so a one-byte overrun fails rather than passes. The rest of the bootloader stays cross-compile-only: it is device firmware with no host-executable surface, and a host job that cannot run it would produce a green check proving nothing.

**The suite was falsified, and one survivor is recorded rather than buried.** Built against six deliberately broken implementations: five were killed (off-by-one short copy, one-byte overrun, masked fill value, a `do/while` that writes when `n == 0`, wrong return pointer), at 359–1371 assertions. The sixth — a word-at-a-time copy casting both operands to `uint32_t *` without checking alignment — **survived**, because its output is byte-identical on any host tolerating unaligned access. No output-comparison test can catch it; the defect is undefined behaviour and a strict-alignment fault, not a wrong byte. The alignment obligation is therefore verified at the artifact level instead, by the wide-access-absence disassembly check in §4.2.

**That compensating control was itself falsified rather than asserted.** The surviving mutant was compiled into the *cross* build at the bootloader's own flags and run through the disassembly check: it emits `ldr.w`/`str.w` in `memcpy` and the check fails, where the real implementation emits none and passes. Without that step the mutant would have lived in one build while its claimed killer lived in another — a seam, not a control. Across the two probes the score is 6 of 6.

A [UBSan](GLOSSARY.md#ubsan) host build would also catch it and is worth having, but it is a wider CI change than this phase and is not a substitute for inspecting what ships.

**Residual, stated rather than left implicit:** nothing executes the cross-compiled machine code. The host tests prove the algorithm, the disassembly proves the codegen shape, and neither proves the `arm-none-eabi` output behaves correctly when run — that needs on-target or emulated execution, which §1 puts out of scope for this plan. For a byte loop with no alignment path and no branches beyond the loop, the residual is small and is accepted here with the disassembly evidence as the compensating control.

**Count guards moved in the same commit.** Adding a target made the Class B selection 20 and the repo total 26. `NP_CLASS_B_TEST_COUNT` is `20` in `firmware-cross-build.yml`; `build-all.yml`'s partition arithmetic is `6 + 20 = 26`, changed because its own error text says to update all three workflows together. `NP_SAFETY_TEST_COUNT` is untouched at 6 — the bootloader is Class B. Verified locally under Ninja: the drift guard reports `Total Tests: 20` and all 20 Class B targets pass. The new target lands in the Class B selection automatically, because that selection is the *complement* of the Class C regex rather than a maintained list (§6.1.1).

This is a partial down-payment on the "two modules have no CI at all" gap in §2: `firmware/bootloader` now has both a cross-compile leg and a host test. `firmware/hrv_biofeedback` still has neither a host test nor a reason recorded for wanting one — that remains OI-SWCI-05.

### 6.3 Phase 2 as implemented (2026-08-09)

Defect C is closed and OI-SWCI-02 with it. Measured on the same host as phase 1 (macOS, ARM GNU 14.2.1), exit codes captured directly rather than through a pipe — `cmd | tail` reports `tail`'s status and had already masked a failure twice in this work:

| | before | after |
|---|---|---|
| configure | `rc=0` | `rc=0` |
| build | `rc=2` | **`rc=0`** |
| OCRAM used | 520 KB / 512 KB — **101.56%** | 512 KB / 512 KB — **100.00%** |
| `region 'OCRAM' overflowed` | by 8192 bytes | **absent** |
| errors of any kind in the build log | 1 | **0** |
| C image-size ceiling | 448 KiB, computed in `np_main.c` | 440 KiB, read from the linker |

**100.00% is the pass condition, not a near miss.** `ld` errors on overflow, so a fully allocated region links cleanly. The three regions are specified to tile OCRAM and now provably do:

```
bootloader ≤48K │ slack + .usb_qh │ .app_staging 64K–504K (440K) │ .stack 504K–512K (8K)
```

The 48 KiB bootloader `ASSERT` is unaffected and still passes — measured `_bootloader_end = 0x20207078`, i.e. 28 792 bytes of the 49 152 allowed. `_bl_max_size`, `_stack_size` and the OCRAM `LENGTH` are untouched.

**The C-to-linker binding is verified on the artifact, because it is not in any output a host can compute.** A host build has no linker script. Feeding `np_app_max_image_size()` a host stand-in would let the suite pass while the device binding was broken — the exact failure the suite exists to catch — so `np_app_image.c`'s symbol readers are `#ifdef`-excluded from the host build (`NP_APP_IMAGE_HOST_TEST`) rather than substituted. This is the same shape of compensating control as the §4.2 disassembly check, and for the same reason: some properties are properties of the linked image, not of any value. Measured on `np_bootloader`:

```
$ arm-none-eabi-nm np_bootloader | grep -E '_app_staging|_stack_base'
0006e000 A _app_staging_size      ← 440 KiB, derived by ld
20210000 B _app_staging_start     ← ORIGIN(OCRAM) + 64 KiB
2027e000 B _app_staging_end       ← identical to _stack_base
2027e000 A _stack_base

$ arm-none-eabi-objdump -d np_bootloader | sed -n '/<np_app_max_image_size>:/,/^$/p'
20203d30 <np_app_max_image_size>:
20203d30:  4800   ldr r0, [pc, #0]
20203d32:  4770   bx  lr
20203d34:  0006e000  .word 0x0006e000     ← the linker's value, not C's
```

**The suite was falsified before it was believed.** Seven mutants, all killed:

| Mutant | Killed by | Assertions |
|---|---|---|
| M1 linker reverted to the literal `448K` — the original defect | derivation + value + tiling | 4 |
| M2 linker set to the literal `440K` — right number, still duplicated | "must reference LENGTH/offset/stack, no numeric literal" | 4 |
| M3 `.app_staging` body hardcodes its size, symbol defined but unused | section-body check | 1 |
| M4 C ceiling = `staging_size + 8192` — **the original `np_main.c` bug** | 440–448 KiB band scan | 20 |
| M5 C off-by-one (`>=`), rejects an image that exactly fits | boundary | 2 |
| M6 C zero-length check removed | empty-image | 2 |
| M7 C size limit removed entirely | boundary + band | 21 |

M2 is the one worth noting: it is the fix this phase was told not to make, and the suite rejects it. M4 is the defect itself, and the assertion that kills it is a scan of every 512-byte-aligned image size in the old 440–448 KiB acceptance band — each one a size that would have been copied over the live stack.

**The linker script is parsed, not grepped.** The §4.3 rewrite above and the new comment block in the script both contain the strings "448" and "440", and the derivation comment contains the literal text `_stack_size) = 440K`. A regex for `_stack_size *= *([0-9]+)K` finds that comment. The test therefore strips block comments first and reads the assignments out of the stripped text — a probe that matches the text the change itself just wrote is not a probe.

**Residual, stated rather than left implicit.** Nothing executes the cross-compiled image, so the guard is verified as an algorithm (host tests), as a value in the linked artifact (`nm`/`objdump`), and as a layout invariant (link-time `ASSERT`) — but not as behaviour on target. §1 puts on-target execution out of scope. Separately, OI-SWCI-15 remained open on this same function: the Ed25519 check covered the image in its eMMC bank, not the copy in staging that actually executes. *(Closed 2026-09-26, §4.15.)*

**Count guards moved in the same commit.** Adding `np_bootloader_app_image_tests` makes the Class B selection 21 and the repo total 27. `NP_CLASS_B_TEST_COUNT` is `21` in both `firmware-cross-build.yml` and `build-all.yml`; `build-all.yml`'s partition arithmetic is `6 + 21 = 27`. `NP_SAFETY_TEST_COUNT` is untouched at 6 — the bootloader is Class B. Verified locally: `ctest` reports `Total Tests: 27`, the Class C selection 6, its complement 21, and 27/27 pass.

**The bootloader leg is now green, and `continue-on-error` still stays on it.** Dropping it is phase 3, deliberately a separate reviewable change — **done 2026-08-09, see §6.4**. The main-firmware leg remains red on Defect D (`np_mod_pbm.c:112`, OI-SWCI-12) — unrelated to this fix and expected until phase 5.

### 6.4 Phase 3 as implemented (2026-08-09)

`continue-on-error: true` is removed from the bootloader cross-compile leg in the two workflows that carried it — `firmware-cross-build.yml` job `bootloader` and `build-all.yml` job `bootloader-cross`. Four settings remain, all on legs whose defects are still open: `main-firmware` and `main-firmware-cross` (Defect D, OI-SWCI-12, phase 5), `safety-mcu-cross` and `safety-mcu-ci.yml`'s `cross-build` (Defect A, phase 4).

**A green run is not evidence that a gate gates, so the gate was demonstrated by making it fail.** Through phases 0–2 this leg was *already* green while blocking nothing; a phase-3 verification that only observed a passing run would have been satisfied identically by the unchanged file. A deliberate unresolved-symbol breakage was pushed, the run was measured, the breakage was reverted, and the run was measured again.

| | red — breakage present | green — reverted |
|---|---|---|
| commit | `1e63026` | `785f1ef` |
| run | [31333323733](https://github.com/stevehickman/NeuroPulse/actions/runs/31333323733) | [31333406860](https://github.com/stevehickman/NeuroPulse/actions/runs/31333406860) |
| `Bootloader (i.MX RT1062)` | **failure**, failing step `Build` | **success**, `Build` success |
| `CMake host tests (21 Class B targets)` | success | success |
| `Main firmware (i.MX RT1062, Class B)` | failure, failing step `Build` | failure, failing step `Build` |
| **workflow run conclusion** | **`failure`** | **`success`** |

The breakage was an `extern void np_phase3_gate_probe(void)` declared and called from `Bootloader_Reset()`, chosen so the failure is an *unresolved symbol at link* — deliberately the same shape as Defect B, the class of regression this leg exists to catch — rather than a compile diagnostic:

```
np_main.c:(.text.Bootloader_Reset+0x6): undefined reference to `np_phase3_gate_probe'
collect2: error: ld returned 1 exit status
```

**The pair is a within-run control, not just a before/after.** Two things make the run-conclusion difference attributable to the removed setting and nothing else:

- **`main-firmware` fails on *both* runs and is masked on both.** On the green run a job concluded `failure` and the run still concluded `success` — that is `continue-on-error` working, observed in the same workflow, on the same commit, at the same time as the bootloader leg was gating. The only difference between the two legs is the setting this phase removed.
- **`host-tests` succeeds on both runs**, so the red run's redness cannot be coming from the one other non-masked job. This is structural rather than lucky: `firmware/bootloader/CMakeLists.txt` puts only `src/np_mem.c` and `src/np_app_image.c` into host-test targets, so a breakage in `np_main.c` is invisible to them.

**What `continue-on-error` actually suppresses — narrower than the name implies.** A masked job still reports `conclusion: failure` at job level and its check-run still shows a red ✗ in the PR check list; `Main firmware` does exactly this on every run, including the green one above. Only the job's contribution to the **run conclusion** is suppressed. Job state and check-run state therefore cannot distinguish a gating leg from a masked one, and any phase-3 verification built on them would have passed before the change was made. The run conclusion is the sole discriminating signal, which is why it is the row in bold.

**`build-all.yml` was exercised separately.** It is `schedule` + `workflow_dispatch` only and never runs on a pull request, so its promoted leg cannot be observed on the PR that changes it. Dispatched against the branch: run [31333420250](https://github.com/stevehickman/NeuroPulse/actions/runs/31333420250), conclusion `success`, with `Bootloader cross-compile (i.MX RT1062)` success and **both** `main-firmware-cross` (Defect D) and `safety-mcu-cross` (Defect A) concluding `failure` while still masked. That is the same control as above with two masked jobs instead of one: three cross-compile legs, two failing, run green — the promoted leg is the only one whose state the run now follows.

**OCRAM stays at exactly 100.00% and that is not a number to watch.** The region is fully allocated by the `NOLOAD` reservations that tile it (§4.3, §6.3), so the figure is a property of the memory map rather than of code size and will not move as code changes. The code-size gate is a different mechanism entirely: the `ASSERT((_bootloader_end - ORIGIN(OCRAM)) <= _bl_max_size)` on the 48 KiB limit, currently about 26 KB used. Making this leg blocking protects both — the `ASSERT` fails the link, the link failure fails the job, and the job now fails the run.

**What this phase did not do.** It did not make the bootloader leg a *required* check, and nothing here prevents a merge. That is branch protection, it is an admin setting outside the repository, and it is OI-SWCI-04 at phase 6. Measured on the day: `main` has no branch-protection object, and the `Safety` ruleset's two rules (`deletion`, `non_fast_forward`) include no `required_status_checks`. Phases 4 and 5 are untouched, as are all three test-count guards and every `permissions:` block.

### 6.5 Phase 4 as implemented (2026-08-09)

Defect A is closed and OI-SWCI-06 with it. Measured on the same host as phases 1–3 (macOS, ARM GNU 14.2.1, Ninja), exit codes captured directly rather than through a pipe:

| | before | after |
|---|---|---|
| configure | `rc=0` | `rc=0` |
| build (`np_safety_mcu_objs`) | `rc=1` | **`rc=0`** |
| `'GPIOA'`/`'GPIOB' undeclared` errors | 4 | **0** |
| errors of any kind | 4 | **0** |
| warnings of any kind | 0 | **0** |
| Class C translation units compiling | 9 of 10 | **10 of 10** |
| distinct SOUP components for SW-01 | 1 (Monocypher) | 3 |

One correction to §4's original measurement while it is in view: row 2 records `rc=2`, taken under the sequential generator. Under Ninja the pre-fix failure is `rc=1`. The defect is identical; only the generator's exit convention differs.

**The failing set was exactly one translation unit, and that was checked rather than assumed.** A clean `-k 0` build — not the incremental one, which silently reports only what it retried — fails `np_gpio_mgr.c` alone, with 4 errors and no others hidden behind it. This matters because the naive reading of §4.1 is that the whole Class C firmware is broken; in fact nine of ten TUs already compiled, and `np_gpio_mgr.c` is the sole consumer of the peripheral macros. That is also why the host-test build never needed CMSIS: no host-test target compiles `np_gpio_mgr.c`.

**What was vendored, and what deliberately was not.** Two components — ARM CMSIS-Core(M) 5.6.0 (CMSIS_5 tag `5.9.0`) and ST CMSIS-Device STM32G0 `v1.4.5` — eight files, both Apache-2.0, both header-only, both with `VERSION` records carrying per-file provenance and SHA-256, byte-exactness verified by an independent second download and `cmp`. The ST HAL and LL drivers are **not** vendored: SW-01 makes zero `HAL_*` and zero `LL_*` calls under word-boundary matching, so the HAL would be tens of thousands of lines of third-party logic added to **Class C** SOUP surface for no benefit. The full "intentionally NOT vendored" lists are in the two `VERSION` files, per the FreeRTOS template.

**The §7.1.2 anomaly review was performed as an activity, not asserted as a conclusion.** This is the first SOUP vendored specifically for Class C software, so the evaluation is a separate, attributable, versioned record: **NP-SOUP-CMSIS-001 Rev 1**. It states its method (vendor release notes at the exact tag; the upstream issue tracker filtered to the vendored files; a v1.4.4→v1.4.5 peripheral-struct differential), its per-item assessment, and its limitations — a keyword-driven issue search is not exhaustive, and ARM publishes no numbered CMSIS-Core errata. Two findings worth surfacing here:

- The dominant result is a **scoping** one. CMSIS_5 carried 188 open issues at review; essentially all are in [DSP](GLOSSARY.md#dsp), NN, RTOS2, DAP, SVDConv and Pack tooling — none of it vendored. That is the measurable return on §9.4's "vendor the narrowest possible subset", and it is why a Class C review of a large upstream came out clean.
- ST publishes "Known Limitations: **None**" for v1.4.5, which is a weak result taken alone, so it was used as a starting point. v1.4.5's own changelog includes *"Correct the definition of the `TIMx_CCR5` Capture/Compare register"*, and SW-01 uses TIM2 for R-peak capture — a plausible hazard. Checked: the correction narrows `TIM_CCR5_CCR5_Msk` from `0xFFFFFFFF` to `0xFFFF`, a bit-mask `#define`, and a diff of **every** `typedef struct` block in `stm32g071xx.h` between v1.4.4 and v1.4.5 shows **no struct layout changes at all**, so no register offset moved. SW-01 never names `TIM_CCR5_*`.

**The symbols were verified on the artifact, because a successful compile only proves they resolved — not that they resolved correctly.** Same principle as the §4.2 disassembly check and the §6.3 `nm` check. Measured on `np_gpio_mgr.c.obj`:

```
00000000 <np_gpio_mgr_init>:
   0:  20a0    movs r0, #160    ┐ 160 << 23 = 0x50000000 = GPIOA_BASE
   8:  05c0    lsls r0, r0, #23 ┘
  12:  4817    ldr  r0, [pc, #92]  → literal 0x50000400 = GPIOB_BASE
```

`IOPORT_BASE` is `0x50000000` with `GPIOA_BASE` at `+0x000` and `GPIOB_BASE` at `+0x400`, so both are right. A wrong-but-defined `GPIOA` would compile identically and silently address the wrong peripheral — on the ten lines that own every stimulation enable.

**The gate was falsified before it was believed.** `np_safety_mcu_objs` is a new target, and a target that compiles nothing also exits 0. Four mutants, three killed and one control, run clean each time:

| Mutant | Result | Killed by |
|---|---|---|
| M0 control (unmutated), run before and after the set | `rc=0` | — passes, twice |
| M1 vendored include dirs removed — **the Defect A regression** | `rc=1` | `fatal error: stm32g0xx.h: No such file` |
| M2 `USE_HAL_DRIVER` reinstated — demands the un-vendored HAL | `rc=1` | `fatal error: stm32g0xx_hal.h: No such file` |
| M3 syntax error in a Class C TU | `rc=1` | compile diagnostic |

M1 is the one that matters: it is the exact defect this phase closed, and the leg rejects it. Note it now fails on the *include* rather than on `'GPIOA' undeclared`, because `np_safety_config.h` names the header — same defect, louder diagnostic. M2 guards the `USE_HAL_DRIVER` removal, which is otherwise the kind of one-line deletion a later reader restores as "obviously missing".

**Two defects were discovered behind Defect A, one closed and one not.** Defect F (duplicate `-specs=`, §4.5) is fixed in this phase. Defect E (§4.4) — 24 undefined `np_hal_*` platform symbols — is **open** and is Class C driver work needing design review; it is OI-SWCI-17 and phase 7. The safety MCU compiles for its target and still has no linkable image, and §6's phase-4 criterion was corrected to say exactly that rather than to imply an image exists.

**Count guards untouched.** No test target was added or removed: `NP_SAFETY_TEST_COUNT` stays `6`, `NP_CLASS_B_TEST_COUNT` stays `21`, and `build-all.yml`'s partition arithmetic stays `6 + 21 = 27`. Verified locally: the Class C selection matches 6 targets and 6/6 pass. The host build is genuinely unaffected — the device-header include is gated on `STM32G071xx`, which the `NP_BUILD_TESTS` branch returns before ever defining.

#### 6.5.1 The gate promotion, and its demonstration

`continue-on-error: true` is removed from the two safety-MCU cross-compile legs — `safety-mcu-ci.yml` job `cross-build` and `build-all.yml` job `safety-mcu-cross`. **Two settings remain, both on `main-firmware` legs, both Defect D / OI-SWCI-12 / phase 5.** Landed as a separate PR from the vendoring so a two-line gate change is reviewable on its own rather than buried under ~14,000 lines of vendored headers.

Both legs build `--target np_safety_mcu_objs`. The job is renamed `Cross-compile (STM32G071, Cortex-M0+, Class C)` and the `Report image size` step is deleted — there is no image, and `find … -name '*.elf'` matching nothing exits `0`, so that step would have passed forever while proving nothing. Both revert at phase 7.

**A green run is not evidence that a gate gates, so the gate was demonstrated by making it fail** — the same requirement and the same reason as phase 3. Through the vendoring PR this leg was *already* green while blocking nothing, so a verification that only observed a passing run would have been satisfied identically by the unpromoted file.

| | red — breakage present | green — reverted |
|---|---|---|
| commit | `a0ee6c6` | `4b203f5` |
| `safety-mcu-ci.yml` run | [31336301542](https://github.com/stevehickman/NeuroPulse/actions/runs/31336301542) | [31336559374](https://github.com/stevehickman/NeuroPulse/actions/runs/31336559374) |
| `Cross-compile (STM32G071, Cortex-M0+, Class C)` | **failure**, failing step `Compile (all Class C translation units)` | **success** |
| `Safety MCU host tests (6 targets)` | success | success |
| **workflow run conclusion** | **`failure`** | **`success`** |

The breakage was an undeclared CMSIS device symbol used from the enable-GPIO path in `np_gpio_mgr.c`, chosen so the failure is **the same shape as Defect A** — a compile diagnostic on a missing device symbol in a Class C translation unit — rather than an arbitrary syntax error:

```
np_gpio_mgr.c:31:27: error: 'GPIOZ' undeclared (first use in this function);
                     did you mean 'GPIOD'?
ninja: build stopped: subcommand failed.
```

**`host-tests` succeeds on both runs**, so the red run's redness cannot be coming from the other non-masked job in that workflow. This is structural rather than lucky: no host-test target compiles `np_gpio_mgr.c` (§6.5), so a breakage there is invisible to them — which is also the reason this leg exists.

**`build-all.yml` was exercised separately, and supplies the within-run masked control.** It is `schedule` + `workflow_dispatch` only and never runs on a pull request, so its promoted leg cannot be observed on the PR that changes it. Dispatched twice against the branch:

| Dispatch | commit | `safety-mcu-cross` | `main-firmware-cross` | `bootloader-cross` | run conclusion |
|---|---|---|---|---|---|
| [31336496931](https://github.com/stevehickman/NeuroPulse/actions/runs/31336496931) | `a0ee6c6` (broken) | **failure** (gating) | failure (masked) | success | **`failure`** |
| [31336735985](https://github.com/stevehickman/NeuroPulse/actions/runs/31336735985) | `4b203f5` (reverted) | success (gating) | failure (**masked**) | success | **`success`** |

The second row is the control that makes the difference attributable to the removed setting and nothing else: **a job concluded `failure` and the run still concluded `success`** — `continue-on-error` working, observed in the same workflow, on the same commit, at the same time as the safety-MCU leg was gating. The only difference between the two legs is the setting phase 4 removed. It also confirms the phase-5 legs were not promoted by accident.

As at phase 3, `continue-on-error` suppresses **less** than its name implies: `main-firmware-cross` reports `conclusion: failure` at job level on both runs and shows a red ✗ regardless. Only its contribution to the **run conclusion** is suppressed, which is why the run conclusion is the row in bold and the sole discriminating signal.

**What this phase did not do.** It did not make the safety-MCU leg a *required* check, and nothing here prevents a merge — that is branch protection, an admin setting outside the repository, and it remains OI-SWCI-04 at phase 6. It did not touch any `permissions:` block, any test-count guard, or the phase-5 `main-firmware` legs. And it did not make the Class C firmware *link* — see Defect E.

### 6.6 Phase 5 as implemented (2026-08-09)

Defect D is closed and OI-SWCI-12 with it. Measured on the same host as phases 1–4 (macOS, ARM GNU 14.2.1, Ninja), exit codes captured directly rather than through a pipe, and built with `-k 0` so every error surfaces rather than only the first:

| | before | after |
|---|---|---|
| configure | `rc=0` | `rc=0` |
| build (super-project, `-k 0`) | `rc=1` | **`rc=0`** |
| `implicit declaration` errors | 1 | **0** |
| errors of any kind | 1 | **0** |
| warnings of any kind | 0 | **0** |
| `undefined reference`, any symbol | 0 | **0** |
| missing-header errors | 0 | **0** |
| targets built | 85 of 86 | **86 of 86** |

**Defect D was the only thing wrong, and that was checked rather than assumed.** A clean `-k 0` build — not the incremental one, which reports only what it retried — produced exactly one error before the fix and none after. The two zero rows matter as much as the first: **zero missing-header errors** is what falsifies phase 5's MCUX premise (§6, OI-SWCI-20), and **zero unresolved symbols** is what had to be read carefully rather than celebrated (§4.7).

**"Every SW-02 translation unit" was measured, not assumed.** That word is load-bearing — `cmake --build` compiles what is reachable from the default target, so a `.c` belonging to no target, or to an `EXCLUDE_FROM_ALL` target, would compile nowhere and leave this leg green forever while covering less than it claims. Checked by set difference: every `.c` under the thirteen SW-02 source roots the super-project adds, excluding `tests/` and `vendor/`, against the `.c.obj` files the cross build actually produced.

```
compiled translation units:  72   (includes vendored FreeRTOS + Monocypher)
first-party source .c files: 62
.c present in the tree but never compiled: 0
```

`rg EXCLUDE_FROM_ALL firmware/` also returns nothing, so no target is withheld from the default build. The claim stands as written. Worth re-running whenever a module is added — this is the same class of gap as OI-SWCI-08 (a module in the build graph missing from a `paths:` list), one layer in. **OI-SWCI-08 itself is now closed (§5.0.2), and this layer is not.** `check-ci-scope.ts` reads `add_subdirectory()`, so it would see the module enter the graph and demand a relevance-list entry for it; it does not read `EXCLUDE_FROM_ALL`, so a module that is in the graph and withheld from the default build would satisfy the guard while still building nothing.

**A successful build is not evidence that an image exists, so the artifacts were enumerated rather than inferred.** This is the phase-4 lesson applied one step earlier. Measured on the same build:

```
$ grep 'Linking C executable' build-after.log
[77/86] Linking C executable bootloader/np_bootloader; Generating np_bootloader.bin and np_bootloader.hex

$ grep -c 'Linking C static library' build-after.log
13

$ file build/fw/bootloader/np_bootloader
ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV), statically linked, not stripped

$ arm-none-eabi-size build/fw/bootloader/np_bootloader
   text    data     bss     dec     hex
  17280       1  469112  486393   76bf9
```

One executable, and it is the bootloader — already covered by its own leg and its own traceability row since phase 3. Thirteen static libraries, which is every SW-02 module. **There is no SW-02 application image, because there is no target that would produce one.** That is §4.7 and OI-SWCI-21, and it is why the promoted check is described everywhere as compiling SW-02 rather than building it.

**The fix was falsified before it was believed.** Five runs against `np_hub_control`, with the unmutated control run first and last:

| Mutant | Result | Killed by |
|---|---|---|
| M0 control (unmutated), run before and after the set | `rc=0` | — passes, twice |
| M1 `np_pbm_dose_load_cal(s_cal)` restored — **the Defect D regression** | `rc=1` | `implicit declaration of function … did you mean 'np_pbm_dose_load_cal_stub'?` |
| M2 naive rename: `…_stub(s_cal)`, 2-D array into a one-row parameter | `rc=1` | `passing argument 1 … from incompatible pointer type` |
| M3 loop kept, but passes the whole array each iteration | `rc=1` | same incompatible-pointer diagnostic |
| M4 `s_cal` bound reverted to `NP_PBM_ZONE_COUNT` | `rc=0` | **SURVIVES — see below** |

M1 is the defect this phase closed, and the leg rejects it. M2 is the fix this phase was told not to make, and it is worth being exact about *why* it is rejected: `-Wincompatible-pointer-types` under `-Werror` stops it at compile time, so it takes an added cast to reach the hazard. The hazard on the far side of that cast — row 0 populated, every other zone left with zeroed dose calibration, on the path that accumulates J/cm² — is the reason the alternative is recorded in §4.6 as rejected rather than silently not chosen.

**M4 survives, and is named rather than buried.** `NP_PBM_ZONE_COUNT` and `NP_HUB_ZONE_SLOT_COUNT` are both `5`, so reverting the array's bound compiles clean and behaves identically. No build output can distinguish them, which means that half of the fix is a property of the *source* and not of any artifact — the same shape as the surviving unaligned-copy mutant in §6.2, where the compensating control had to live somewhere other than the test. Here the control is placement: the constraint is written on the declaration itself, and `np_pbm_config.h:147-154` independently forbids sizing a calibration array with `NP_PBM_ZONE_COUNT`. A reader who changes either macro meets the statement at both ends. A `_Static_assert` was considered and not added: it would assert an equality the fix exists to stop depending on.

**Count guards untouched.** No test target was added or removed: `NP_CLASS_B_TEST_COUNT` stays `21`, `NP_SAFETY_TEST_COUNT` stays `6`, and `build-all.yml`'s partition arithmetic stays `6 + 21 = 27`. Verified locally: `ctest` on the Class B complement selection reports `Total Tests: 21` and 21/21 pass.

**One note on the verification command, recorded because it costs a wasted run.** `-DCMAKE_TOOLCHAIN_FILE=firmware/cmake/arm-none-eabi.cmake` given as a *relative* path fails with `Could not find toolchain file`, because CMake resolves a relative toolchain path against the build directory rather than the source directory or the cwd. Use an absolute path, which is also the form both workflows already use (`${{ github.workspace }}/firmware/cmake/arm-none-eabi.cmake`). Not a defect in the tree, and the failure is loud rather than silent — but it presents as a missing file, which reads like a checkout problem.

#### 6.6.1 The gate promotion, and its demonstration

`continue-on-error: true` is removed from the two main-firmware cross-compile legs — `firmware-cross-build.yml` job `main-firmware` and `build-all.yml` job `main-firmware-cross`. **Zero settings remain: `rg 'continue-on-error: true' .github/workflows/` returns nothing.** This is the last leg to be promoted, and all four cross-compile legs across the three workflows now gate. Both `EXPECTED TO FAIL` comment blocks are rewritten to say what a green result does and does not claim (§4.7).

**A green run is not evidence that a gate gates, so the gate was demonstrated by making it fail** — the same requirement and the same reason as phases 3 and 4. `continue-on-error` suppresses only the job's contribution to the **run** conclusion; a masked job still reports `conclusion: failure` at job level and still shows a red ✗ in the PR check list. Job state and check-run state are therefore non-discriminating: a verification built on either would have passed identically before this change was made. The run conclusion is the sole signal that moves.

**Phases 3 and 4's within-run control is not available at phase 5, and the replacement is stronger.** Both earlier phases leaned on a second failing-but-masked job in the same run — "job A fails and the run goes red, job B fails and the run stays green, same run, same commit" — to attribute the difference to the removed setting rather than to anything environmental. This phase removes the last masked legs, so no such job exists any more. Instead the **breakage is held constant and only the setting varies**: the same broken commit is run with the setting restored and with it removed. That isolates the setting on *identical code*, which the within-run control never did — it compared two different legs and relied on them being otherwise alike.

Four runs of `firmware-cross-build.yml` on the phase-5 branch. The middle two are the control pair: **the firmware is byte-identical between them, and the only difference in the entire tree is the one line of YAML this phase removed.**

| | 1 — fixed, gating | 2 — broken, setting **restored** | 3 — broken, setting **removed** | 4 — reverted, gating |
|---|---|---|---|---|
| commit | `b80b4db` | `e5749f6` | `c5a7ed3` | `2de8cd0` |
| run | [31346446631](https://github.com/stevehickman/NeuroPulse/actions/runs/31346446631) | [31346536157](https://github.com/stevehickman/NeuroPulse/actions/runs/31346536157) | [31346603332](https://github.com/stevehickman/NeuroPulse/actions/runs/31346603332) | [31346722647](https://github.com/stevehickman/NeuroPulse/actions/runs/31346722647) |
| `Main firmware (i.MX RT1062, Class B)` | success | **failure**, step `Build` | **failure**, step `Build` | success |
| `Bootloader (i.MX RT1062)` | success | success | success | success |
| `CMake host tests (21 Class B targets)` | success | success | success | success |
| **workflow run conclusion** | `success` | **`success`** | **`failure`** | `success` |

**Read columns 2 and 3 together — that is the whole demonstration.** The `Main firmware` job concludes `failure` in both, with the same failing step, on the same firmware, from the same diagnostic. The **run** concludes `success` in one and `failure` in the other. The only thing that changed is `continue-on-error`. This is a cleaner attribution than phases 3 and 4 achieved: their control compared two *different legs* within one run and relied on the legs being otherwise alike, whereas this compares one leg against itself with the code held constant.

It also demonstrates, on this leg specifically, the property §6 and the phase-3/4 sections both state: **job conclusion is non-discriminating.** Column 2 and column 3 have identical job-level results. A phase-5 verification that read `gh run view --json jobs` and stopped there would have reported the same answer whether or not the setting had been removed.

The breakage was an implicit declaration of a non-existent function called from the calibration-load path in `np_mod_pbm.c`, chosen so the failure is **the same shape as Defect D** — the class of regression this leg exists to catch — rather than an arbitrary syntax error:

```
firmware/hub_control/modules/np_mod_pbm.c:128:9: error: implicit declaration
  of function 'np_phase5_gate_probe' [-Werror=implicit-function-declaration]
ninja: build stopped: subcommand failed.
```

**`host-tests` succeeds on all four runs**, so the red run's redness cannot be coming from the other non-masked job in that workflow. This is structural rather than lucky: `np_mod_pbm.c` is compiled into no host-test target — the Class B suite reaches `np_hub_control` through `np_cvns_reenable_tests`, `np_log_backend_tests`, `np_transport_tests`, `np_mod_cvns_tests`, `np_module_map_tests`, `np_protocol_tests` and `np_mod_stim_tests`, none of which build the PBM module. Which is also why Defect D survived to be found by a cross-build in the first place.

**`build-all.yml` was exercised separately.** It is `schedule` + `workflow_dispatch` only and never runs on a pull request, so its promoted leg cannot be observed on the PR that changes it. Dispatched twice against the branch:

| Dispatch | commit | `main-firmware-cross` | `bootloader-cross` | `safety-mcu-cross` | run conclusion |
|---|---|---|---|---|---|
| [31346672311](https://github.com/stevehickman/NeuroPulse/actions/runs/31346672311) | `c5a7ed3` (broken) | **failure** (gating) | success | success | **`failure`** |
| [31346727224](https://github.com/stevehickman/NeuroPulse/actions/runs/31346727224) | `2de8cd0` (reverted) | success (gating) | success | success | **`success`** |

Both dispatches double as the check that this phase left the other legs alone: `bootloader-cross` and `safety-mcu-cross` succeed on both, including on the run where the main-firmware leg took the run down. `safety-mcu-ci.yml` did not trigger on this branch at all, which is its `paths:` filter behaving correctly — nothing under `firmware/safety_mcu/**` was touched.

**The breakage was reverted in the same PR, and the revert was verified as a revert rather than assumed.** `git diff b80b4db 2de8cd0` is empty: the tree after the demonstration is byte-identical to the tree before it.



**What this phase did not do.** It did not make the main-firmware leg a *required* check, and nothing here prevents a merge — that is branch protection, an admin setting outside the repository, and it remains OI-SWCI-04 at phase 6. It did not touch any `permissions:` block, any test-count guard, or the bootloader and safety-MCU legs. It did not vendor or reference the MCUX SDK (OI-SWCI-20). It did not touch Defect E or the SW-01 platform layer (OI-SWCI-17, phase 7). And it did not produce an SW-02 application image, because no target for one exists (§4.7, OI-SWCI-21).

### 6.7 Phase 6 as implemented (2026-08-10) — COMPLETE

**Cross-compile regressions are now unmergeable.** The `Safety` ruleset carries a `required_status_checks` rule with seven contexts, applied by Steve on 2026-08-10 (`updated_at 2026-08-10T12:24:38-07:00`).

The phase ran in two halves, and the split was deliberate. Everything inside the repository — the `paths:` → `if:` conversion, the check renames, the measurements and the two gate demonstrations — was prepared and verified first, with **no mutating [API](GLOSSARY.md#api) call of any kind**. Adding the rule is an admin action with merge-blocking consequences for every PR in the repository, it was gated on an open policy question (OI-SWCI-04), and it was Steve's to run. It was deliberately not run from inside the repository, including not run "to test": a failed experiment there blocks every merge, and the blocked state is not obvious from inside a PR.

The apply step is §6.7.8, its rollback is §6.7.9, and §6.7.5 records the one assumption that could not be verified before the rule existed — together with the measurement, taken afterwards, that settled it.

#### 6.7.1 The deadlock — `paths:` and "required" are mutually exclusive

A required status check that never reports does not pass. It renders as *"Expected — waiting for status"* and blocks the pull request **forever**; GitHub treats a missing check as pending, not as satisfied. A workflow-level `paths:` filter suppresses the entire workflow, so none of its checks report at all.

So on 2026-08-10, requiring `Bootloader (i.MX RT1062)` would have made **every docs-only PR permanently unmergeable**. That is a direct collision between phase 6 and the §5.0 principle — build only what the PR could have changed — and both are correct. Resolving it is what this phase is for.

Measured on `main` at `9e01c0e`, before any change:

| Workflow | Paths-filtered | Reports on a docs-only PR? |
|---|---|---|
| `firmware-cross-build.yml` | yes | no |
| `safety-mcu-ci.yml` | yes | no |
| `web-ci.yml` | yes | **yes — see below** |
| `codeql.yml` | no | yes |
| `build-all.yml` | n/a — `schedule` + `workflow_dispatch` only | **never, on any PR** |

**One correction to that table, found on inspection and confirmed by measurement.** `web-ci.yml` *is* paths-filtered but its list contains `docs/**`, `CLAUDE.md`, `firmware/**` and `app/android/**` — the §5.0 "known accepted exception" for the section-ref guard. It therefore **does** report on a docs-only PR and always did. It was converted anyway, for the single-list benefit in §6.7.3, but it was never part of the deadlock.

#### 6.7.2 The fix — always report, but still don't build

Workflow-level `paths:` filters become **job-level `if:` conditions**. The workflow always triggers, so every check always reports; jobs whose scope is untouched **skip**, and a skipped job satisfies a required status check where one that never reports does not.

§5.0 is preserved exactly. Nothing irrelevant is compiled or tested — the `changes` job resolves the same list against the same changed-file set and the build surface is identical. Only the *reporting* surface moved.

Change detection is a ~40-line in-repo shell script, `scripts/ci-changed-scope.sh`, not a third-party action. This repository has just completed a Class C SOUP exercise (§9, `NP-SOUP-CMSIS-001`); importing `dorny/paths-filter` or similar would add supply-chain surface for something `git diff` against the merge base does in a few lines — and unlike an action, this file is reviewed, diffed and unit-tested in the same PR as the code it gates.

The script supports exactly two pattern shapes, `prefix/**` and an exact path, which is all the retired `paths:` lists ever used. **Any other shape is a hard error, not a silent non-match** — a pattern the matcher does not understand must be loud, because the failure mode of quietly matching nothing is a gate that reports green having built nothing.

Three guards run in every `changes` job before the matcher is trusted, because everything about this mechanism fails toward green:

| Guard | Catches |
|---|---|
| `--self-test` | The matcher itself being wrong — prefix-boundary bugs, an unsupported shape silently not matching, an empty list read as "nothing is relevant" |
| `--check-tree` | A *well-formed but wrong* pattern. `firmware/bootlaoder/**` is valid, matches nothing, and silently takes the whole module out of scope. Measured: with that one typo, a real `firmware/bootloader/src/np_main.c` change evaluates `relevant=false`. Every pattern must still resolve to something tracked |
| *Scope assertions* | The list being wrong at the §5.0 level — Class B judging a safety-MCU-only change in scope, Class C judging a `firmware/crypto/**` change out of scope |

The first two were each falsified against deliberately broken copies before being relied on: three mutants of the matcher (dropped prefix slash, unsupported shape returning "no match", exact-match becoming a glob) and one typo'd relevance list. The first two mutants and the typo were caught. The third was not, and is an **equivalent mutant** rather than a test gap: shell glob treats `.` literally, and every glob metacharacter is rejected upstream by the shape guard that mutant 2 does test. Recorded rather than papered over.

#### 6.7.3 What the conversion also fixed, and what it broke

Three things came out of this that were not the goal:

**The two-list hazard is gone rather than relocated.** `firmware-cross-build.yml` and `safety-mcu-ci.yml` each carried the `paths:` list twice, under `push:` and under `pull_request:`, with a header warning that the duplication was deliberate — the Actions parser has no YAML anchors — and that a module addition must edit BOTH. There is now one list per workflow.

**The §5.0 dependency reasoning is now executable rather than only written down.** Each `changes` job carries a *Scope assertions* step that fails the job if a safety-MCU-only change is ever judged in scope for Class B, or a `firmware/crypto/**` change out of scope for Class C. Those two facts were previously prose in a header comment that nothing checked.

**A §5.0 regression was introduced and then closed, in this phase.** The first implementation treated any event without a usable base revision as in-scope — the fail-safe direction is "build", because skipping on uncertainty is how a gate becomes a no-op unnoticed. But a branch's *first* push carries an all-zero `before`, so every new branch ran a full firmware build regardless of what it touched. It was caught by measurement rather than by review: on the scratch PR's first commit, for the same head SHA, the `pull_request` event skipped correctly (run [31388449142](https://github.com/stevehickman/NeuroPulse/actions/runs/31388449142)) while the `push` event built everything (run [31388444439](https://github.com/stevehickman/NeuroPulse/actions/runs/31388444439)). `push` now falls back to the default branch. `workflow_dispatch` deliberately keeps the build-everything fail-safe: on the default branch a default-branch fallback would diff `main` against itself, find nothing, and turn the manual "build it now" button into a no-op.

**Addendum (2026-09-23, Rev 22) — the first-push fix was one case of a wider defect, now closed.** Comparing a push against `before` is right for an ordinary commit and wrong for a merge *into* the branch: the diff from the branch's previous tip to a "merge main into branch" commit is everything `main` gained in the meantime, so the push is judged by `main`'s changes rather than the branch's. Measured on [#408](https://github.com/stevehickman/NeuroPulse/pull/408), whose diff against its base is 17 `.md` files: the merge push (run [35930198671](https://github.com/stevehickman/NeuroPulse/actions/runs/35930198671)) listed 31 files including `scripts/sync-locales.ts` — changed on `main` by #396 — and ran the full web build, while the `pull_request` event for the same PR skipped. The same shape as the first-push regression above: two events for one change, disagreeing. **A push to any branch other than the default is now diffed against its merge base with `origin/<default>`** — the question the pull request asks — with `before` only as a fallback when that ref is missing; this subsumes the all-zero first-push case. A push to the default branch still uses `before`, and `workflow_dispatch` still builds everything, for the reasons given above. The choice now lives once, in `scripts/ci-changed-scope.sh --diff-base`, instead of in four hand-kept copies of the same shell in the `changes` jobs of `web-ci.yml`, `firmware-cross-build.yml`, `safety-mcu-ci.yml` and `tooling-ci.yml`; `codeql.yml` never scopes a push and is unaffected. **Consequence, deliberate:** a branch push is judged by the whole branch, not the commits in that push, so a docs-only commit on a branch that touched `app/web/**` earlier still builds the web app — the pull request's answer, erring toward building. `--self-test` builds a real history (`main` advances a script, the branch edits a doc, the branch merges `main`) and asserts eight cases; with the old candidate order restored it fails on exactly the merge push. Replaying run 35930198671 through the new selection yields #408's 17 `.md` files and `relevant=false`.

#### 6.7.4 Measured — the docs-only PR

Scratch PR [#262](https://github.com/stevehickman/NeuroPulse/pull/262), based on the phase-6 branch so the converted workflows are the ones under test and the diff is genuinely docs-only (one file under `docs/`, `git diff --name-only` against its base = exactly `docs/_scratch_phase6_probe.md`).

At head `c3999a5`, on **both** the `push` and `pull_request` events:

| Context | Conclusion |
|---|---|
| `Class B scope` | `success` |
| `CMake host tests (Class B)` | **`skipped`** |
| `Bootloader (i.MX RT1062)` | **`skipped`** |
| `Main firmware (i.MX RT1062, Class B)` | **`skipped`** |
| `Class C scope` | `success` |
| `Safety MCU host tests (Class C)` | **`skipped`** |
| `Cross-compile (STM32G071, Cortex-M0+, Class C)` | **`skipped`** |
| `Web scope` | `success` |
| `TypeScript type-check + Vitest + Vite build` | ran for real — `docs/**` is in its list (§5.0 accepted exception) |

Runs: `pull_request` [31388830758](https://github.com/stevehickman/NeuroPulse/actions/runs/31388830758) (Class B), [31388830730](https://github.com/stevehickman/NeuroPulse/actions/runs/31388830730) (Class C); `push` [31388828525](https://github.com/stevehickman/NeuroPulse/actions/runs/31388828525), [31388828490](https://github.com/stevehickman/NeuroPulse/actions/runs/31388828490).

**The load-bearing observation is that these contexts are PRESENT with `conclusion: skipped`, not absent.** That is the whole difference between a check that satisfies a requirement and one that hangs a PR forever. Before the conversion, `GET /commits/{sha}/check-runs` on a docs-only PR returned no row for any of them.

#### 6.7.5 The load-bearing assumption — and how it was settled

**Does a `skipped` check satisfy a *required* check?** Everything in this phase rests on yes. It was documented and corroborated before the rule was applied, and **directly measured after** — recorded here in that order, because the order is the point: the corroborating evidence available beforehand was weaker than it looked, and saying so was what made the apply step safe.

##### Before the rule existed — documented, corroborated, not exercised

**Primary evidence — GitHub's own documentation** ([Troubleshooting required status checks](https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/collaborating-on-repositories-with-code-quality-features/troubleshooting-required-status-checks), retrieved 2026-08-10) states both halves of the distinction this phase is built on, and states them separately:

- when a **workflow** is skipped by path or branch filtering — *"Associated checks stay in a 'Pending' state and block merging"*
- when a **job** is skipped by a conditional — *"The job reports 'Success'"*

That is precisely the transformation §6.7.2 performs: the same scoping decision, moved from the first mechanism to the second.

**Corroborating measurement.** On PR #262 with **10 check-runs concluding `skipped`**, GitHub's own status aggregate reports `statusCheckRollup.state = SUCCESS`, not `PENDING`.

Read that as corroboration and nothing more. The rollup is computed over all check runs regardless of whether any are required, and it never touches the required-context **name-matching** path — which is the part that could actually surprise, since a required context is an exact string match and a mismatch produces no error anywhere. A green rollup shows `skipped` is not treated as failing in general; it does not show that these seven specific strings will be matched and satisfied. Absence of a symptom is not absence of the hazard.

##### After the rule was applied — measured, and the assumption holds

Measured on PR [#262](https://github.com/stevehickman/NeuroPulse/pull/262) on 2026-08-10, immediately after Steve saved the rule. All seven contexts are marked required **by GitHub, for this pull request** — `isRequired(pullRequestNumber: 262)` via GraphQL, not inferred from the ruleset:

| Required context | Conclusion on a docs-only PR |
|---|---|
| `Class B scope` | `SUCCESS` |
| `Class C scope` | `SUCCESS` |
| `CMake host tests (Class B)` | **`SKIPPED`** |
| `Bootloader (i.MX RT1062)` | **`SKIPPED`** |
| `Main firmware (i.MX RT1062, Class B)` | **`SKIPPED`** |
| `Safety MCU host tests (Class C)` | **`SKIPPED`** |
| `Cross-compile (STM32G071, Cortex-M0+, Class C)` | **`SKIPPED`** |
| | `mergeStateStatus = CLEAN`, `mergeable = MERGEABLE` |

**Five required checks in `skipped` state, and the PR is `CLEAN` rather than `BLOCKED`.** That is the assumption, exercised on this repository against a live rule, on exactly the PR shape that would otherwise deadlock. It matches GitHub's documentation.

Two honest caveats on that reading, neither of which changes the conclusion:

- **A `CLEAN` reading taken *before* the rule existed would have been vacuous** — with no required checks, nothing can block, so `CLEAN` is guaranteed and identical whether or not skipped satisfies. It was in fact observed in that state first. The measurement only discriminates once `required_status_checks` is present and `isRequired` is true, which is why both are quoted above rather than the merge state alone.
- **The `Safety` ruleset grants `RepositoryRole` 5 `bypass_mode: always`**, so the observer is an actor who could bypass. That raised the question of whether a non-`BLOCKED` reading was simply bypass showing through. **It is not, and this was observed rather than argued:** PR [#264](https://github.com/stevehickman/NeuroPulse/pull/264) — opened by the same actor, minutes later — read `mergeStateStatus: BLOCKED` while `Class B scope` was still `IN_PROGRESS`, and moved to `UNSTABLE`/`MERGEABLE` when it finished. `BLOCKED` is therefore reachable and reported to this viewer, so a non-`BLOCKED` reading on #262 carries information. The `isRequired` flags remain the primary evidence; this is the control that makes the merge state admissible alongside them.

  Note also what #264 demonstrates on its own: a **pending** required check blocks, exactly as a never-reporting one would. That is the §6.7.1 deadlock in miniature, resolving itself in about a minute because the check does eventually report — which is the entire difference this phase created.

##### The order §6.7.8 was written to be applied in

§6.7.8 was deliberately sequenced to be safe if the assumption turned out to be wrong, and §6.7.9 is the rollback. Retained as the record of how it was done, and as the procedure to reuse if the required set is ever changed:

1. Apply the rule — §6.7.8, and note its step 0: the conversion must already be on `main`.
2. **Immediately** re-check scratch PR [#262](https://github.com/stevehickman/NeuroPulse/pull/262), which is **deliberately left open for this** — a one-file docs-only PR against `main` (re-targeted there on 2026-08-10, once phase 6 merged), with the firmware contexts sitting at `conclusion: skipped`. It is the exact shape that would deadlock, ready to answer the question in one page load. If it has since been closed, any one-file PR touching only `docs/` does the same job.

   The discriminator, in one command:
   ```bash
   gh pr view 262 --json mergeStateStatus --jq .mergeStateStatus
   ```
3. If it shows the firmware checks as satisfied, the assumption holds and phase 6 is complete. **This is what happened.**
4. If it shows *"Expected — waiting for status"*, the assumption does not hold — run the §6.7.9 rollback and require only the checks that never skip: `Class B scope`, `Class C scope`, `Web scope`, plus the `codeql.yml` contexts.

Do not merge anything else until step 2 has been read.

**One thing this sequence got wrong in practice, worth recording.** The first `mergeStateStatus` reading was taken before the rule had actually been saved, and returned `CLEAN` — the right answer for the wrong reason, and indistinguishable from success. The ruleset's own `updated_at` (still `2026-05-14`) is what exposed it. **Assert that the rule landed before reading the thing the rule is supposed to affect**; step 2's `gh pr view` is only meaningful downstream of the `.rules[].type` check in §6.7.8.

#### 6.7.6 The gate demonstration — the conversion did not create a no-op

A green run is not evidence that a gate gates, and this change is exactly the kind that can silently turn a gate into a no-op: if the matcher stopped matching, every firmware job would skip, every check would go green, and nothing would be built. So it was demonstrated by breaking it — the same requirement and the same reason as phases 3, 4 and 5.

Two breakages, because this phase has two distinct ways to fail silently.

**Demonstration A — the leg still runs and still fails.** Same shape as Defect D (§4.6) and the phase-5 probe: an implicit declaration of a function that does not exist, on the calibration-load path in `np_mod_pbm.c`, chosen so the failure is the class of regression this leg exists to catch and so it is directly comparable with §6.6.1.

| | commit `e7b6ed9` — probe present | commit `1159902` — probe reverted |
|---|---|---|
| run | [31388849670](https://github.com/stevehickman/NeuroPulse/actions/runs/31388849670) | see Demonstration B |
| `Class B scope` | success | success |
| `CMake host tests (Class B)` | success | — |
| `Bootloader (i.MX RT1062)` | success | success |
| `Main firmware (i.MX RT1062, Class B)` | **failure**, step `Build` | — |
| **workflow run conclusion** | **`failure`** | — |

```
firmware/hub_control/modules/np_mod_pbm.c:132:9: error: implicit declaration
  of function 'np_phase6_gate_probe' [-Werror=implicit-function-declaration]
```

`host-tests` and `bootloader` succeed on that run, so the red run's redness is attributable to the `main-firmware` leg and not to something environmental — structurally, for the reason §6.6.1 records: `np_mod_pbm.c` is compiled into no host-test target.

**Demonstration B — the §5.0.1 ordering gate survived the conversion.** This is the failure mode specific to phase 6 and it has no analogue in phases 3–5. `main-firmware` has always been `needs: host-tests`, and GitHub skips a needs-gated job by applying an implicit `success()` — but **a custom `if:` containing a status function replaces that default**. The `if:` this phase adds contains `!cancelled()`. So without an explicit clause, converting `paths:` to `if:` would have quietly allowed the cross-build to run after the host tests had failed, with every file still looking correct. The conditions therefore name `needs.host-tests.result == 'success'` in full.

Measured by failing a Class B host test — a one-line `g_fail_count++` in `np_edf_tests.c`, so every real assertion still runs and the only difference is the exit status, and with `np_mod_pbm.c` byte-identical to the green baseline so a skip cannot be attributed to the firmware:

| Job | `push` run [31389139410](https://github.com/stevehickman/NeuroPulse/actions/runs/31389139410) | `pull_request` run [31389142982](https://github.com/stevehickman/NeuroPulse/actions/runs/31389142982) |
|---|---|---|
| `Class B scope` | success | success |
| `CMake host tests (Class B)` | **failure** | **failure** |
| `Bootloader (i.MX RT1062)` | success — correct: it deliberately has no `needs: host-tests` (§5.0.1) | success |
| `Main firmware (i.MX RT1062, Class B)` | **`skipped`** — the ordering gate held | **`skipped`** |
| **workflow run conclusion** | **`failure`** | **`failure`** |

**Both probes were reverted in this PR, and the reverts were verified as reverts rather than assumed** — `git diff` between the pre-probe and post-revert trees is empty for `np_mod_pbm.c` and for `np_edf_tests.c`.

**Scoping was demonstrated as a side effect, on a single commit.** At `e7b6ed9`, whose last commit touches only `firmware/hub_control/`, the `push`-event Class C run [31388848684](https://github.com/stevehickman/NeuroPulse/actions/runs/31388848684) reports both safety-MCU contexts `skipped` while the Class B legs run for real. §5.0 is doing its job under the new mechanism, on the same commit, in the same minute.

#### 6.7.7 Check names — a count in a required context is a latent deadlock

**A required context is an exact string match.** A context whose name contains a number that changes is a merge deadlock waiting for the next phase: the check gets renamed, the required context stops matching, nothing matches it, and the PR waits forever for a check that will never report under that name — with no error message anywhere pointing at the cause.

Two contexts had this defect:

| Was | Now | Count has moved |
|---|---|---|
| `CMake host tests (21 Class B targets)` | `CMake host tests (Class B)` | 19 → 20 → 21, three times, in phases 0–2 |
| `Safety MCU host tests (6 targets)` | `Safety MCU host tests (Class C)` | not yet — but phase 7 is Class C work |

The second was not in the phase-6 brief; it was found by reading the contexts off a live run rather than assuming them, which is also how the rest of §6.7's context strings were obtained.

**The counts did not go away — they moved to where they belong.** `NP_CLASS_B_TEST_COUNT: '21'` and `NP_SAFETY_TEST_COUNT: '6'` are unchanged, both assertion steps still name their count in the step title, and both still fail the job on selection drift. The number now lives in the assertion, not in the string that branch protection matches on.

**The aggregate-gate alternative was considered and rejected.** §6.1.1 anticipated it: *"A terminal `gate` job asserting `needs.host-tests.result == 'success'` was considered and not added… It becomes relevant at Phase 6."* A single `firmware-ci-gate` job would give one stable context regardless of how the legs are named or how many exist. It was rejected because it adds a second mechanism that can itself skip — an `if: always()` aggregate has to classify `skipped` dependencies correctly or it either blocks everything or passes everything — and the minimal change closes the same deadlock by deleting four characters from a `name:`. If the leg set becomes volatile enough that per-leg contexts are a maintenance burden, the aggregate is the right answer then.

**`build-all.yml` can never be a required check.** It is `schedule` + `workflow_dispatch` only, by design (§5.5), with no `pull_request` trigger — so it never reports on any PR and requiring it would block every PR unconditionally and permanently. It is recorded here, next to the required-checks list, because "add build-all for completeness" is exactly the kind of well-meant later edit that would wedge the repository. Its job names also carry counts (`CMake host tests (27 targets, unfiltered)`); that is harmless precisely because it is not requirable, and it should stay that way.

Workflows still `paths:`-filtered and therefore **still not requirable**: `android-ci.yml`, ~~`ios-ci.yml`~~ (deleted with the [SwiftUI](GLOSSARY.md#swiftui) app, 2026-11-21, `OI-UI-KMP-05`), ~~`windows-ci.yml`~~ (deleted with the Windows project, 2026-11-24, `OI-UI-KMP-05`; it was added 2026-10-05, OI-AND-WIRE-01: `dotnet test app/windows/NeurOne.Tests` on `windows-latest`, whose tests diff the compiler against Android's shared golden file), ~~`watchos-ci.yml`~~ (deleted, Rev 35), `shdr-schema-ci.yml`, `warranty-nojoin-ci.yml`. Converting them is the same mechanical change if they are ever wanted as required checks. **Renamed 2026-12-06 (`OI-UI-KMP-05`, the React app retired):** `web-ci.yml`'s job, `TypeScript type-check + Vitest + Vite build` in every table below, is now `TypeScript type-check + Vitest`, run from the repository root over the shared TypeScript (`common/lib`, the simulator runtime); its `Vite build` step, its `app/web` working directory and its `app/web/**` relevance entry are deleted. The tables below keep the old name as the record of what was measured.

#### 6.7.8 Applying it — the runbook Steve runs, not CI

Read §6.7.5 first.

**Where:** a terminal on the workstation, or a browser — both routes are given below. Nothing here runs in CI, and nothing here is automatable: it is an admin action on the repository by design.

##### Step 0 — ORDER OF OPERATIONS. Merge first.

**The workflow conversion must be on `main` BEFORE the rule is added. Not after, and not at the same time.**

This is not a stylistic preference. Required contexts are matched by exact string against the checks a PR actually reports, and a PR reports whatever the workflows on *its* branch produce. Until the conversion is on `main`:

- the old, `paths:`-filtered workflows are what PRs run, so on a docs-only PR the firmware checks do not report at all — the §6.7.1 deadlock, still live;
- the check names are still the old count-bearing ones (`CMake host tests (21 Class B targets)`), so the seven contexts below match nothing;
- and the PR carrying the conversion **cannot itself merge**, because it too would be waiting on seven contexts that do not exist. The fix locks itself out.

Sequence:

1. Merge the phase-6 PR ([#261](https://github.com/stevehickman/NeuroPulse/pull/261), merged 2026-08-10 — this step is done).
2. Confirm `main` carries the new names before going further:
   ```bash
   gh api repos/stevehickman/NeuroPulse/contents/.github/workflows/firmware-cross-build.yml \
     --jq '.content' | base64 -d | grep -E '^    name: '
   ```
   Expect `Class B scope`, `CMake host tests (Class B)`, `Bootloader (i.MX RT1062)`, `Main firmware (i.MX RT1062, Class B)` — no digits.
3. Have an open docs-only PR ready (§6.7.5 step 2). [#262](https://github.com/stevehickman/NeuroPulse/pull/262) was re-targeted to `main` for this on 2026-08-10; without one, the admin action is spent and observes nothing.
4. Then apply — Option A or Option B below.

##### Option A — the ruleset UI (preferred)

**Use this one.** Almost every hazard in Option B — the whole-ruleset replacement, the `before.json` capture, the `enforcement`-defaults-to-disabled warning — is an artefact of the API route and does not exist here. The [UI](GLOSSARY.md#ui) edits the ruleset in place; the two existing rules are never resent, so they cannot be lost.

1. **https://github.com/stevehickman/NeuroPulse/settings/rules** → the **Safety** ruleset.
2. Tick **Require status checks to pass**.
3. Leave **Require branches to be up to date before merging** unticked — that is the `strict_required_status_checks_policy: false` choice discussed below.
4. Add these seven contexts, exactly as written:
   ```
   Class B scope
   CMake host tests (Class B)
   Bootloader (i.MX RT1062)
   Main firmware (i.MX RT1062, Class B)
   Class C scope
   Safety MCU host tests (Class C)
   Cross-compile (STM32G071, Cortex-M0+, Class C)
   ```
5. **Save changes**, then go to §6.7.5 step 2 before merging anything else.

To undo: untick the box and save. That is the whole rollback for this route.

##### Option B — the API payload

Equivalent to Option A and offered for the record, for scripting, and because it makes the resulting state explicit. It carries hazards Option A does not — read the warnings.

The contexts below were read from live runs on 2026-08-10, not hand-written; `integration_id: 15368` is the GitHub Actions app, confirmed from `GET /commits/{sha}/check-runs`.

> **`PUT /rulesets/{id}` REPLACES the entire ruleset.** It is not a merge. The payload below therefore restates the two rules the `Safety` ruleset already has (`deletion`, `non_fast_forward`), its existing `bypass_actors` entry, **and `enforcement: active`**. Omitting any of them deletes or defaults it — and an `enforcement` that silently defaults to `disabled` would switch the whole `Safety` ruleset off while every check still reported green, which is the exact "gate becomes a no-op" failure this phase exists to prevent.

**The payload below is hand-constructed, not a round-trip of the GET.** A `GET` response carries `id`, `source`, `source_type`, `created_at`, `updated_at`, `node_id` and `_links`, none of which belong in a `PUT` body; piping GET output back into PUT is a known foot-gun. Diff the two by eye before running.

**Read-only pre-flight, verified 2026-08-10** — repeat it, because either could hold an orphaned context referencing the old count-bearing names:

```bash
gh api repos/stevehickman/NeuroPulse/rulesets --jq '.[] | "\(.id) \(.name) \(.enforcement)"'
gh api repos/stevehickman/NeuroPulse/branches/main/protection   # expect: 404 Branch not protected
gh api repos/stevehickman/NeuroPulse/rulesets/16412379 > before.json   # KEEP THIS — it is the rollback
```

Measured: `Safety` is the **only** ruleset (`16412379`, `active`), targeting `~DEFAULT_BRANCH`, rules exactly `deletion` + `non_fast_forward`, one bypass actor (`RepositoryRole` 5, `always`). `GET /branches/main/protection` → 404: there is no classic branch-protection object, so nothing else can be holding a stale required context.

**Preconditions:** step 0 above — the conversion is on `main`, and an open docs-only PR is live.

```bash
gh api --method PUT repos/stevehickman/NeuroPulse/rulesets/16412379 --input - <<'JSON'
{
  "name": "Safety",
  "target": "branch",
  "enforcement": "active",
  "conditions": { "ref_name": { "include": ["~DEFAULT_BRANCH"], "exclude": [] } },
  "bypass_actors": [
    { "actor_id": 5, "actor_type": "RepositoryRole", "bypass_mode": "always" }
  ],
  "rules": [
    { "type": "deletion" },
    { "type": "non_fast_forward" },
    {
      "type": "required_status_checks",
      "parameters": {
        "strict_required_status_checks_policy": false,
        "do_not_enforce_on_create": false,
        "required_status_checks": [
          { "context": "Class B scope",                                  "integration_id": 15368 },
          { "context": "CMake host tests (Class B)",                     "integration_id": 15368 },
          { "context": "Bootloader (i.MX RT1062)",                       "integration_id": 15368 },
          { "context": "Main firmware (i.MX RT1062, Class B)",           "integration_id": 15368 },
          { "context": "Class C scope",                                  "integration_id": 15368 },
          { "context": "Safety MCU host tests (Class C)",                "integration_id": 15368 },
          { "context": "Cross-compile (STM32G071, Cortex-M0+, Class C)", "integration_id": 15368 }
        ]
      }
    }
  ]
}
JSON
```

Then, immediately — assert the delta is *only* the added rule, rather than assuming it:

```bash
gh api repos/stevehickman/NeuroPulse/rulesets/16412379 > after.json
diff <(jq -S 'del(.rules)|del(.updated_at)|del(._links)' before.json) \
     <(jq -S 'del(.rules)|del(.updated_at)|del(._links)' after.json)   # expect: no output
jq -r '.rules[].type' after.json   # expect: deletion, non_fast_forward, required_status_checks
jq -r '.enforcement' after.json    # expect: active
```

Then do §6.7.5 step 2 — check the docs-only PR — before merging anything. The discriminator is `gh pr view 262 --json mergeStateStatus`: `BLOCKED` means the assumption failed and §6.7.9 is needed; anything else (`CLEAN`, `UNSTABLE`, `BEHIND`) means the skipped checks were satisfied.

Four notes on the choices, all of which are Steve's to overrule:

- **The two `* scope` jobs are required deliberately.** They are what run the matcher's self-test and the scope assertions. If the matcher breaks, that job goes red and the PR blocks — which is the point. The downstream jobs are already written to build rather than skip when `changes` fails (`!= 'false'`, not `== 'true'`), so this is belt and braces, not the only guard.
- **`strict_required_status_checks_policy: false`** — does not force a branch to be up to date with `main` before merging. `true` adds real merge friction on a busy branch; it is the more conservative choice for correctness and the less conservative one for throughput.
- **A merge queue would reinstate the deadlock in a new shape.** If a `merge_queue` rule is ever added to `Safety`, required checks must also report on `merge_group` events — and none of these workflows subscribe to that trigger, so every check would sit un-reported in the queue. Adding `merge_group:` to the three converted workflows is the fix, and it must land *before* the queue does. Same family as the `build-all.yml` finding: a later well-meant addition that wedges the repository.
- **Web and CodeQL are not in the payload.** `Web scope` + `TypeScript type-check + Vitest + Vite build`, and the seven `Analyze (…)` contexts from `codeql.yml`, all report on every PR and are equally requirable — add them as further `{ "context": …, "integration_id": 15368 }` entries. Left out because OI-SWCI-04 asks about the *firmware* checks and adding more surface is a separate decision.

#### 6.7.9 Rollback

If a docs-only PR shows the firmware checks as *"Expected — waiting for status"* rather than satisfied, §6.7.5's assumption does not hold.

**If §6.7.8 Option A was used, the rollback is: untick "Require status checks to pass" and save.** Nothing below applies — the rest of this section is the Option B rollback.

**Prefer the captured `before.json` over the payload below.** Reconstructing a pre-state at rollback time is how a rollback quietly becomes a second change; the file captured in §6.7.8's pre-flight is the authoritative record:

```bash
jq '{name,target,enforcement,conditions,bypass_actors,rules}' before.json \
  | gh api --method PUT repos/stevehickman/NeuroPulse/rulesets/16412379 --input -
```

The literal payload, for the case where `before.json` was not captured:

```bash
gh api --method PUT repos/stevehickman/NeuroPulse/rulesets/16412379 --input - <<'JSON'
{
  "name": "Safety",
  "target": "branch",
  "enforcement": "active",
  "conditions": { "ref_name": { "include": ["~DEFAULT_BRANCH"], "exclude": [] } },
  "bypass_actors": [
    { "actor_id": 5, "actor_type": "RepositoryRole", "bypass_mode": "always" }
  ],
  "rules": [ { "type": "deletion" }, { "type": "non_fast_forward" } ]
}
JSON
```

The fallback is then to require only the checks that never skip: `Class B scope`, `Class C scope`, `Web scope`, and the `codeql.yml` contexts.

#### 6.7.10 Two findings raised, not fixed

**A direct push to `main` is currently permitted and bypasses every check.** The `Safety` ruleset contains `deletion` and `non_fast_forward` and no `pull_request` rule. `non_fast_forward` blocks force-pushes; it does **not** block an ordinary fast-forward push. So requiring status checks constrains the PR path while leaving the direct-push path wide open — and status checks are only ever evaluated on PRs. Verified 2026-08-10: `GET /repos/…/rules/branches/main` returns exactly those two rule types. Raised as **OI-SWCI-22**; not changed here, because adding a `pull_request` rule changes how everyone commits and is Steve's decision, not a side effect of a CI phase.

**`build-all.yml` can never be a required check** — recorded in §6.7.7 next to the required-checks list, and raised as **OI-SWCI-23** so it has an ID to cite when someone proposes adding it.

#### 6.7.11 What this phase did not do

**The in-repository half of this phase changed no ruleset and made no mutating API call of any kind** — every `gh api` call while preparing it was a plain `GET`, with no `--method`, no `--input`, and no `-f`/`-F` field flags (any of which silently promote `gh api` to `POST`). Corroborated at the time by the ruleset's own `updated_at`, still `2026-05-14T11:50:38.699-07:00` when the preparation was handed over — untouched since the day it was created. **Steve applied the rule himself on 2026-08-10** (`updated_at 2026-08-10T12:24:38-07:00`); that is the only change to merge enforcement, and it is recorded in §6.7.8 and OI-SWCI-04.

**Still open after this phase.** A direct push to `main` bypasses every one of these checks — `Safety` has no `pull_request` rule, and status checks are only evaluated on pull requests (OI-SWCI-22). Requiring the checks constrained the PR path and left that one untouched. The web and CodeQL contexts remain requirable but unrequired, a separate decision. Neither `strict_required_status_checks_policy` nor the bypass actor was changed.

It did not touch any `permissions:` block, or change `NP_CLASS_B_TEST_COUNT` (21) or `NP_SAFETY_TEST_COUNT` (6), or alter `build-all.yml`. It did not add a third-party action. It did not change what any workflow builds — only when the jobs are allowed to skip. It did not touch Defect E, the SW-01 platform layer (OI-SWCI-17, phase 7), the MCUX SDK (OI-SWCI-20) or the missing SW-02 application target (OI-SWCI-21, phase 8). And it did not convert the five remaining `paths:`-filtered workflows, which stay non-requirable by omission rather than by decision.


### 6.8 Phase 8 as implemented (2026-09-01) — COMPLETE

**Exit criterion met as written**, which is worth saying because phases 2, 3, 4 and 5 all needed
theirs corrected. "Main firmware **links**; an SW-02 image exists" was achievable exactly as stated,
and §4.7 — written at phase 5, when the criterion was set — is why: it had already established what
was missing and what it would take, so nothing about the target came as a surprise. The criterion
that survives contact is the one written after the measurement.

**What landed.** The vendored MCUX SDK device layer (§4.8.2), `firmware/platform/` (§4.8.4),
`firmware/application/` with a NeurOne-authored linker script (§4.8.3), the 24th Class B host test,
five artifact assertions on the main-firmware leg, and the `CMAKE_C_FLAGS_INIT` block that the SW-02
toolchain file had been missing since it was written (§4.8.1).

**Gate promotion, and its demonstration.** The main-firmware leg has been blocking since phase 5, so
nothing needed promoting — what changed is what it gates. Before: every SW-02 translation unit
compiles. After: they compile **and** link into an image with nothing unresolved, and the image is
checked as an artifact. The demonstration that this is not a no-op is §4.8.1: the first link failed,
on two libraries that had compiled cleanly for five phases while targeting the wrong instruction
set. A leg that could not have caught that has been replaced by one that did.

**What phase 8 did NOT do.**

- **It did not write drivers.** 94 platform seams trap (93 at phase 8; §4.10 added the clock seam).
  §4.8.4 is the argument, and the census makes
  the number a build output rather than a claim.
- **It did not make a runnable image.** `np_application` halts inside `np_hub_control_app_main()`, at
  `np_hal_get_device_session_count()`, a few hundred instructions in (as of §4.10 the first trap reached is `np_platform_clock_init()`, earlier still). The image says so about itself
  in a `.np_build_note` string, because build logs get separated from artifacts and the one question
  worth asking about a recovered `.bin` — real image or bring-up artifact — is not answerable from
  its size.
- **It did not touch the safety MCU.** `firmware/safety_mcu/` is a separate CMake project with a
  separate toolchain file; the Class C build was re-run to confirm (`np_safety_mcu.elf`, 31,360 B
  text, unchanged).
- **It did not resolve the memory map.** `.bss` is placed where it fits, on the smallest assumption
  available, and both the FlexRAM question (OI-SWCI-39) and the DTCM partitioning question
  (OI-SWCI-42) are raised rather than answered. *(OI-SWCI-39 closed at phase 9, §4.10; OI-SWCI-42 closed at phase 10, §4.12; earlier note: OI-SWCI-42
  re-scoped there, and `.bss` deliberately did not move.)*
- **It did not delete the redundant `extern` declarations** that OI-SWCI-40 records, which is the
  difference between the contract being single-sourced against the *definition* and against the
  *caller*. (The "62" this list carried is superseded by the parsed census in §4.9: 56 seams, 59
  declaration sites, 11 translation units. Left as written, per the treatment §4's measured-results
  table gets.)

**One thing it did that was not planned.** OI-SWCI-35 — `np_bootloader` setting no `.elf` suffix, so
the leg's `Report image size` step had globbed zero files and exited 0 since it was written — was
raised at phase 7 and deliberately left. Phase 8 rewrote that exact step, so fixing it here was
narrower than working around it. Fixed on both sides, as phase 7 did on the Class C leg: `SUFFIX
".elf"` on the target *and* a file-count assertion in the workflow, because either alone is a single
point of silent failure.

### 6.9 Phase 9 as implemented (2026-09-02) — COMPLETE

**Scope: one open item, OI-SWCI-39 — the FlexRAM partition — and nothing else.** §4.10 is the record.

**What changed.**

| File | Change |
|---|---|
| `firmware/bootloader/include/np_config.h` | The partition (`NP_FLEXRAM_*_BANKS`, `NP_DTCM_*`, `NP_ITCM_*`, `NP_FLEXRAM_OCRAM_BASE`), the IOMUXC_GPR addresses, and the three register fields the vendored MCUX header does not define. `NP_OCRAM_BASE`/`_SIZE` annotated as OCRAM2 and partition-independent |
| `firmware/bootloader/src/np_flexram.c` · `include/np_flexram.h` | **New.** Two pure encoders and the three-register commit |
| `firmware/bootloader/src/np_main.c` | New step **B-0**: `np_flexram_apply_partition()`, first in `Bootloader_Reset()` |
| `firmware/bootloader/linker/bootloader_imxrt1062.ld` | `NP_FLEXRAM_*` declarations + three `ASSERT`s; the OCRAM region documented as OCRAM2 and its single-region property recorded as load-bearing |
| `firmware/application/linker/app_imxrt1062.ld` | `DTCM` 128 KiB → `NP_FLEXRAM_DTCM_SIZE` (512 KiB); the `.bss` rationale rewritten now that its stated blocker is gone |
| `firmware/bootloader/tests/np_bootloader_flexram_tests.c` | **New**, 25th Class B target |
| `firmware/application/tests/np_app_link_agreement_tests.c` | +5 cases; now `#include`s `np_config.h` |
| `.github/workflows/firmware-cross-build.yml` | Two artifact assertions; counts 24 → 25 |
| `.github/workflows/build-all.yml` | Counts corrected — see below |

**Gate promotion: none, and that is the right answer.** Both legs were already blocking and already
gated their links. What changed is what a green leg asserts about the artifacts: that the one
function establishing the memory map survived `--gc-sections`, and that the application image's DTCM
matches the partition the bootloader will create. Neither was checkable before, because the quantity
had no name in the tree.

**The demonstration that this is not a no-op.** Five mutations, each run before commit (§4.8.6's
discipline):

| Mutation | Caught by |
|---|---|
| `NP_FLEXRAM_DTCM_SIZE` 512K → 256K in the app script | `np_app_link_agreement_tests` — *"app NP_FLEXRAM_DTCM_SIZE = 262144, 16 banks x 32768 B = 524288"* |
| `NP_FLEXRAM_DTCM_BANKS` 16 → 8 in the bootloader script | same suite — *"script 8, np_config.h 16"* |
| `DTCM … LENGTH` replaced by the literal `512K` | same suite — the constant would have become decoration |
| `NP_FLEXRAM_OCRAM_BANKS` 0 → 4 in `np_config.h` | same suite, 4 failures |
| bank fill order reversed in `np_flexram_bank_cfg()` | `np_bootloader_flexram_tests` — *"got 0x6AAAAAAA, want 0xAAAAAAA9"*, and three more |
| window size table shifted by one | same suite — *"4 KiB → 3: got 2, want 3"* |
| `NP_FLEXRAM_DTCM_BANKS` 16 → 12 in the linker script | the link itself — *"ERROR: FlexRAM banks do not sum to NP_FLEXRAM_BANK_COUNT"* |

The two CI steps were also run locally against synthesised `nm` output, in both the passing and the
failing direction, before being committed — including the `grep -q` under `pipefail` shape §4.8.6
records, which is why both write the symbol table to a file first.

**What phase 9 did NOT do.**

- **It did not move `.bss` into DTCM.** §4.10.6 is the argument; OI-SWCI-42 was re-scoped, not closed.
  *(Phase 10 then closed it by moving `ucHeap` alone, into the DTCM the default eFuse partition already
  guarantees — §4.12. The other 88,404 B stays here, for the reason this bullet gives.)*
- **It did not configure the clocks** (OI-SWCI-41). The partition was decidable today because it
  depends only on the SoC and on this firmware's own memory needs; `BOARD_BootClockRUN()` depends on
  a board that does not exist.
- **It did not delete `NP_SCRATCH_SRAM_BASE`/`_SIZE`**, which describe a fourth OCRAM window that is
  both wrong and unused — raised as OI-SWCI-44.
- **It did not make the image runnable.** 93 platform seams still trap. The FlexRAM partition is one
  of the things standing between `np_application` and a board; the clock (OI-SWCI-41) and the
  platform layer are the others.

**One thing it did that was not planned.** `build-all.yml`'s `NP_TOTAL_TEST_COUNT` read `30` against
a real total of 31, so the weekly backstop's partition assertion had been failing since phase 8 —
which updated two of the three copies of that count and not the third. Nothing surfaced it, because
nothing surfaces a red `build-all` (OI-SWCI-10). Corrected to 7 + 25 = 32, with the history left in
the file, and noted against OI-SWCI-37 — the fix for the class is a guard that diffs the copies, not
a third manual correction. §4.10.7.


### 6.10 CI hardening as implemented (2026-09-26, GitHub #446)

**Scope.** GitHub #446 gathered every open `OI-SWCI` item that no issue tracked. Its one goal: a
change cannot reach `main` without the checks that apply to it, and those checks cannot silently
shrink. This phase closes what is code, and leaves open, with a reason, what is somebody's decision.

**The method.** Every item closed here had the same shape: one fact written in several places, with
nothing comparing the copies. That is Defect C (§4.3), OI-SWCI-08 and OI-SWCI-40 again. So the fix is
the one §5.0.2 already established: **add a correspondence to `scripts/check-ci-scope.ts`, which
already parses every workflow**, rather than write a sixth parser. The gate had two correspondences
(A, B) and now has five:

| | Correspondence | Closes | Manifest |
|---|---|---|---|
| **C** | Each required status-check context names exactly one job that can report it. That job is in a `pull_request`-triggered workflow with no `paths:` filter, and has no `strategy:`. No context names a job that never runs on a PR. The in-file `⚠ … required-status-check CONTEXT` warning and the manifest agree in both directions | OI-SWCI-26, OI-SWCI-23 | `ci/required-checks.txt` |
| **D** | Every relevance list in a PR-triggered workflow covers its own workflow file | OI-SWCI-25 | — |
| **E** | The host-test manifest equals the `add_test()` names of the `NP_BUILD_TESTS` graph. All copies of `NP_SAFETY_TESTS` are byte-identical, and the regex puts each name in its listed class. Every `NP_{SAFETY,CLASS_B,TOTAL}_TEST_COUNT` copy, `build-all.yml`'s included, equals the manifest's count. A copy assigned below top-level `env:` is refused, because the gate would otherwise compare it with nothing | OI-SWCI-37, OI-SWCI-14 (manifest half) | `ci/host-test-partition.txt` |

Both manifests are under `ci/**`, which the `ci-scope` job's relevance list already covers, as does
the gate's own `CI-Scan-Paths`. Correspondence B therefore proves that an edit to either manifest
re-runs the gate. The production run refuses to pass if either manifest is missing. Otherwise,
deleting a manifest would switch its correspondence off in silence.

**What changed.**

| File | Change |
|---|---|
| `scripts/check-ci-scope.ts` | Correspondences C, D, E; self-test 21 → 45 cases. The `CI-*` declaration moved to the top of the header, because the 80-line field reader no longer reached it |
| `ci/required-checks.txt` | **New.** The seven contexts §6.7.8 applied, verbatim |
| `ci/host-test-partition.txt` | **New.** All 49 host tests by class: 11 C + 38 B |
| `.github/workflows/web-ci.yml` | Lists itself, with a scope assertion (OI-SWCI-25) |
| `.github/workflows/build-all.yml` | The partition step also diffs each half against the manifest, **by name**, from a real `ctest -N`. The header no longer restates the arithmetic, and the count history stops growing |
| `.github/workflows/safety-mcu-ci.yml` · `firmware-cross-build.yml` | Stale header arithmetic removed rather than corrected (OI-SWCI-24). The `NP_SAFETY_TESTS` warning records the guard |
| `firmware/bootloader/include/np_config.h` | `NP_SCRATCH_SRAM_BASE`/`_SIZE` deleted (OI-SWCI-44) |
| `docs/np_sw_001.md` | The one live citation of `firmware-host-tests.yml` corrected (OI-SWCI-13) |

**Why a guard on the copies, not one source (OI-SWCI-37).** A workflow's top-level `env:` cannot
read a file. A single source would have to be a step that loads it into `$GITHUB_ENV`, run first by
every job that selects tests, and that includes two required checks. That adds more machinery to the
checks that gate Class C than a comparison that runs in seconds. The copies stay, and the gate fails
the PR on which any copy disagrees.

**Why the manifest is names, not counts (OI-SWCI-14).** `11 + 38 = 49` survives a rename, a swap, and
two targets crossing between classes in opposite directions. A name list survives none of those. The
static comparison runs on every PR. It reads only literal `add_test(NAME …)`, so a test registered
through `foreach()` or a function would be invisible to it. `build-all.yml`'s diff against a real
`ctest -N` is the backstop for that case.

**The demonstration that this is not a no-op.** Each row below was run against the **real tree**, not
a fixture, and each was then reverted:

| Mutation | Caught by |
|---|---|
| Rename `Cross-compile (STM32G071, Cortex-M0+, Class C)` → `Cross-compile and link (STM32G071)`, which is the OI-SWCI-36 rename done alone | C, twice: *"'Cross-compile (STM32G071, Cortex-M0+, Class C)' is required, but no pull_request-triggered job is named that"*, and the renamed job *"carries the … warning but is not in ci/required-checks.txt"* |
| `strategy: matrix:` added to `Class C scope` | C: *"a matrix reports as 'Class C scope (<value>)', which never matches"* |
| `gpio_mgr` dropped from `firmware-cross-build.yml`'s `NP_SAFETY_TESTS` only, the phase-7 miss | E: *"NP_SAFETY_TESTS differs between workflows"* |
| `build-all.yml` `NP_TOTAL_TEST_COUNT` 49 → 48, the phase-8 miss | E: *"build-all.yml NP_TOTAL_TEST_COUNT is '48', but ci/host-test-partition.txt gives 49"*. Before this phase, that miss was found a month late, by counting |
| The unmodified tree before `web-ci.yml` was fixed | D: *"web-ci.yml:changes NP_SCOPE_PATHS does not cover .github/workflows/web-ci.yml"*, the PR #261 observation |
| Manifest entry `np_zone_notify_tests` → `np_zone_notified_tests`, run through `build-all.yml`'s partition step against a real configure | *"Class B selection differs from ci/host-test-partition.txt by name"*. Every count still held |

On the clean tree, the same step passes (`total=49 safety=11 classb=38`), and all 49 host tests pass.

**OI-SWCI-11 measured, and closed on the measurement.** From scratch, on a 4-core runner-class
machine, the whole host suite takes 0.4 s to configure, 2.0 s to build and 7.2 s to run. The slowest
target, `np_hd_fai_tests`, takes 4.0 s. Per-module selection would save single-digit seconds in a job
whose checkout and `apt-get` take longer, at the cost of a module → target map, and that map is a
seventh hand-kept correspondence. The §5.0 principle is about not running *unrelated* work, and the
host suite is already scoped per class. Selection within a class buys nothing that is worth a list to
keep in step. Reopen if the suite's run time passes a minute.

**What this phase did NOT do, and why.**

- **OI-SWCI-22 (direct push to `main`).** Adding a `pull_request` rule to `Safety` changes how everyone
  commits, and it is an admin action. It stays Steve's decision, as §6.7.10 left it. A recommendation, for the record:
  require a pull request, with zero required approvals (a solo maintainer cannot approve
  their own PR), and keep the `RepositoryRole 5` bypass for emergencies. That closes the silent path
  without blocking a single-author workflow. **Corrected in §6.13.1:** kept at `bypass_mode: always`,
  that bypass also lets an admin push directly, so the rule would not have closed the path it was for.
- **OI-SWCI-36 (rename the Class C cross-build check).** The rename is still one coordinated
  operation with the ruleset, and CI cannot perform it. It is now routine: edit the `name:` and
  `ci/required-checks.txt` in one PR, and correspondence C passes only when the two agree. Then
  update the ruleset before merging, as §6.7.8 Step 0 requires.
- **Manifest ↔ live ruleset.** CI holds no admin token and should not. The comparison is the
  read-only `gh api` one-liner in the manifest's header, run by whoever edits either side.
- **OI-SWCI-10 (surfacing a red `build-all`).** Every delivery route is a choice about who gets
  paged, and that choice is Steve's. The lowest-machinery option is a final `if: failure()` job in
  `build-all.yml` that opens or updates one labelled issue. That needs `issues: write` on that one
  job only, and GitHub's own notifications deliver it. Correspondence E removes the one failure the
  record shows went unseen (§4.10.7), because that was copy drift, which now fails on the PR. What is left for
  `build-all` to catch is rot from outside the repository, which still needs someone to hear about it.
- **OI-SWCI-14's second half.** A per-target case-count or gcov floor is not built here. It catches
  erosion inside a target, not drift between copies, and it needs each suite to report its case count
  in one parseable form. They do not.
- **OI-SWCI-43 (undeclared registry `extern`s).** Six of the fourteen registry modules are defined
  only as stubs in `firmware/platform/src/np_platform_stub.c`, and `np_mod_stim_tests.c` defines test
  doubles. A registry header therefore decides what the stubs and the doubles include, and that is the
  OI-HUB-C01..C19 fan-out design, not a CI change.
- **OI-SWCI-05 (`hrv_biofeedback` host tests).** Still a firmware question.

### 6.11 A sanitized Class B host-test leg (2026-09-27, `NP-SOUP-LFS-001` `OI-LFS-13`)

**Why.** `NP-SOUP-LFS-001` `OI-LFS-13` (§13.15 there): `np_cfg_store`'s single opener gave
`lfs_file_opencfg()` a stack `struct lfs_file_config`. littlefs reads it again at every sync and
close, so every Config-store close read a dead frame. It was on `main` for three days, and
`CMake host tests (Class B)` passed on every run, because gcc's stack held harmless values there.
It surfaced only as a macOS-only test failure, and [AddressSanitizer](GLOSSARY.md#asan) found the cause. A plain build
fails on undefined behaviour only by luck.

**What was added.** A job in `firmware-cross-build.yml`, `host-tests-sanitized`, named
**`CMake host tests (Class B, ASan + UBSan)`**. It builds the same super-project with the same
`-D` flags as `host-tests`, adds
`-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`, and runs the same
Class B selection against the same `NP_CLASS_B_TEST_COUNT`. It takes `needs: changes` and the same
`if:` as `host-tests`, for §6.7's reasons.

| Decision | Why |
|---|---|
| A separate job, not `strategy: matrix:` on `host-tests` | A matrix renames the check to "name (value)" and silently un-gates the branch (§6.7.8) |
| ~~**Not required yet — `OI-SWCI-50`**~~ **Required from Rev 27 (§6.12)** | Adding a context is a ruleset change made together with `ci/required-checks.txt` (§6.7.8, §6.10). ~~Until then a red result blocks nothing~~ Decided once the first Linux gcc run was green |
| Not `continue-on-error` | A sanitizer finding must show red |
| `-fno-sanitize-recover=all`, `halt_on_error=1` | Without them UBSan prints and exits 0, so the test passes. That was shown locally: the UBSan canary compiled without the flag exits 0 |
| `detect_leaks=0` and nothing else relaxed | `firmware/` allocates nothing on the heap (`LFS_NO_MALLOC`; the FreeRTOS heap is a static pool), so a leak can only be a test harness's. This job is for memory errors in firmware code |

**Evidence that it is not green without evidence.** Two steps run before and after the build, and
each was falsified locally.

1. **Canaries.** A one-line heap overflow and a one-line signed overflow are compiled with the job's
   exact flags, and each must abort. Locally both abort (exit 134) with the flags and exit 0
   without them. A flag typo, a recover-mode build, or a runner without the sanitizer runtime fails
   here, not silently later.
2. **Instrumentation.** Every binary ctest will run is listed (`--show-only=json-v1`), the count must
   equal `NP_CLASS_B_TEST_COUNT`, and each must reference both `__asan_init` and `__ubsan_handle*`.
   `nm` writes to a file, not a pipe, because under the runner's `pipefail` `nm | grep -q` fails when
   grep exits early. Against the sanitized build all 44 pass; against a plain build all 44 are
   flagged. A target whose CMakeLists overwrote `CMAKE_C_FLAGS` would be caught here.

**Local result (macOS, x86_64 Apple clang):** all 44 Class B targets pass under both sanitizers with
UB fatal. **The first Linux gcc result is this PR's own CI run**, and gcc's instrumentation may find
what clang's did not. A finding there is a defect to fix, not a reason to relax the job.

**Scope left out.** The Class C targets (`safety-mcu-ci.yml`) are not sanitized by this change. They
are a separate workflow, and adding a leg there is a Class C CI change for its own review.

### 6.12 The sanitized leg becomes required (2026-09-27, `OI-SWCI-50`)

**The decision.** `CMake host tests (Class B, ASan + UBSan)` is a required status-check context. §7
recommended requiring it once the first Linux gcc run was green. §6.11 left that open because gcc's
instrumentation might find what Apple clang's did not.

#### 6.12.1 The precondition, read from the runs

| Run | Commit | Canaries | Instrumented | Tests | Conclusion |
|---|---|---|---|---|---|
| [36338935894](https://github.com/stevehickman/NeuroPulse/actions/runs/36338935894) (`pull_request`, PR #478) | `b30bbe0` | both tripped | pass | pass | `success` |
| [36339258047](https://github.com/stevehickman/NeuroPulse/actions/runs/36339258047) (`push`, `main`) | `9a55773` | both tripped | pass | **44/44**, 31.5 s | `success` |

These rows were read from job step conclusions and the job log, not from the run conclusion. The job
is not `continue-on-error`, so a red step would have failed the job, and the run could not have masked
it (§6.6). gcc found nothing that clang had missed.

**Cost.** The job took about 60 s end to end on both runs, in parallel with `CMake host tests (Class
B)`. `Main firmware` waits on `host-tests` and not on this job, and it still finished last. Requiring
the job adds no time to the critical path.

#### 6.12.2 Why requiring it is safe

- **It reports on every PR.** It has the same `needs: changes` and `if:` as `host-tests`, so an
  out-of-scope PR reports it `skipped`, and §6.7.5 measured that a skipped required context does
  not block. There is no workflow-level `paths:`, so there is no §6.7.1 deadlock. Correspondence C
  checks both conditions.
- **The name has no count and no matrix**, so it does not drift the way §6.7.7 describes.
- **The ways it can fail when nothing is wrong are the ones it is built to show.** A runner image
  without the sanitizer runtime fails the canary step with a message that names the cause. It does
  not produce a false finding. A real finding is a firmware defect, and the job must not be relaxed
  to clear it (§6.11).

#### 6.12.3 Applying it — the runbook Steve runs, not CI

The in-repo half is this revision's change. The ruleset half is an admin action, as in §6.7.8.
**Either order is safe:** the job already exists on `main` and reports on every PR. Until both are
done, the manifest names a context that the ruleset does not require, so a red result still blocks
nothing.

1. Merge the PR carrying this revision.
2. **Option A (UI, preferred):** https://github.com/stevehickman/NeuroPulse/settings/rules → **Safety**
   → *Require status checks to pass* → add `CMake host tests (Class B, ASan + UBSan)`, exactly as
   written → **Save changes**. Leave the other seven contexts and *Require branches to be up to date*
   as they are. **Option B (API)** follows §6.7.8's hazards: `PUT` replaces the whole ruleset, so
   capture `before.json` and resend every existing rule, `bypass_actors` and `enforcement: active`.
3. Check the result against the manifest with the read-only comparison in `ci/required-checks.txt`'s
   header. Expect no output.
4. On the next docs-only PR, confirm that GitHub marks the new context `isRequired: true`, that it
   reports `SKIPPED`, and that the PR reads `CLEAN` (§6.7.5's method).

**Rollback.** Remove the context from the ruleset. Then, in one PR, remove its line from
`ci/required-checks.txt` and the warning from the job. Correspondence C fails a PR that removes only
one of them.

~~**Status.** Steps 1–4 have not been run. `OI-SWCI-50` stays open until step 3 prints nothing.~~ **Superseded by §6.12.4.**

#### 6.12.4 Applied (2026-09-27) — `OI-SWCI-50` CLOSED

| Step | Result |
|---|---|
| 1. Merge | #480 merged as `d9f6af4` |
| 2. Ruleset | Steve added the context through the ruleset UI (Option A) |
| 3. Comparison | **Empty, twice.** Steve ran the `gh api` form from an admin workstation. It was also run here without a token, against `GET /repos/stevehickman/NeuroPulse/rules/branches/main`, which reports the rules in force on `main`. It is not the ruleset definition, so it confirms the ruleset is in effect as well as defined. It lists `deletion`, `non_fast_forward` and `required_status_checks` with eight contexts, each `integration_id: 15368` (GitHub Actions), and `strict_required_status_checks_policy: false`, as before |
| 4. Docs-only PR | **Observed on PR #482 (Rev 29).** It is docs-only, and its `pull_request` run started 18:31:33 UTC. All eight required contexts were terminal by 18:31:41: `Class B scope` and `Class C scope` `success`, the other six `skipped`, `CMake host tests (Class B, ASan + UBSan)` among them (finished 18:31:40). The PR merged at 18:33:00 with no required context pending or red, and Steve's view of the checks panel agreed. The merging role can bypass `Safety` (§6.7.5), but nothing was left to bypass. This matches §6.7.5's August measurement: a skipped required context does not block. ~~Not yet observed. The first docs-only PR after the change is the observation.~~ |

`OI-SWCI-50` closed on step 3, the criterion §6.12.3 set. §6.11's leg now blocks a merge on a sanitizer finding.

### 6.13 The direct-push path closes, and the Class C check is renamed (2026-09-27, `OI-SWCI-22`, `OI-SWCI-36`)

Both items are ruleset edits, so both are applied in one admin session. The in-repo half is this
revision's change. Until §6.13.3 runs, both items stay open.

#### 6.13.1 `OI-SWCI-22` — the decision, and the flaw in the recommendation it replaces

**Decided.** The `Safety` ruleset (`16412379`) gains a `pull_request` rule, and its one bypass actor
changes mode:

| Setting | Value | Why |
|---|---|---|
| `required_approving_review_count` | `0` | A solo maintainer cannot approve their own PR. One approval would block every merge, and the only way through would be bypass, which is what the rule is meant to stop |
| `dismiss_stale_reviews_on_push`, `require_code_owner_review`, `require_last_push_approval`, `required_review_thread_resolution` | `false` | With no required approvals, none of these has anything to act on. Thread resolution is a separate policy, and this item does not decide it |
| `allowed_merge_methods` | `merge`, `squash`, `rebase` | All three are allowed today. A PR requirement should not also change how PRs merge |
| Bypass actor `RepositoryRole 5` | `bypass_mode: pull_request` (was `always`) | Explained below |

**Why the bypass mode has to change.** §6.10 recommended keeping the bypass as it was, "for
emergencies". It is `bypass_mode: always` (§6.7.8, measured 2026-08-10). Under `always`, the actor can
bypass every rule on every path, and that includes pushing directly to `main` with a `pull_request`
rule in place. Role 5 is the repository admin, and the admin is the one actor who can push to `main`
at all. §6.10's version would therefore have closed the direct-push path for every actor except the
one who could use it. `bypass_mode: pull_request` keeps the admin's ability to merge a PR over a
failing or pending check, which §6.7.5 relies on for an emergency. It removes only the push that no
check ever sees.

**Emergency path.** With `pull_request` mode, a hotfix still goes through a PR. The admin can merge it
at once, whatever state its checks are in. A true lock-out, such as GitHub Actions being down while a
fix must land, is handled by editing the ruleset. That edit is itself logged in the ruleset history.
A path that leaves a record is the point of the change.

**Cost, measured.** None of the last 300 commits on `main` arrived other than through a PR (each
subject carries `(#N)`; checked 2026-09-27). Claude sessions push only to `claude/*` branches, which
`~DEFAULT_BRANCH` does not target. Nothing in `.github/workflows/` pushes to any branch. The rule
changes no working practice that exists today.

**What it still does not do.** An admin can merge a red PR by bypass. That is a visible act on a PR,
not a silent push, and preventing it would need a second person. It also does not require the web
or CodeQL contexts, which is a separate decision (§6.7.11).

#### 6.13.2 `OI-SWCI-36` — the rename

`safety-mcu-ci.yml`'s `cross-build` job, `Cross-compile (STM32G071, Cortex-M0+, Class C)`, is renamed
**`Cross-build and link (STM32G071, Cortex-M0+, Class C)`**. The leg has linked `np_safety_mcu.elf`
and reported its size since phase 7 (§4.4.2), so the old name underclaimed. The new name keeps the
architecture and class tags its siblings carry, and it contains no count and no matrix suffix
(§6.7.7). `ci/required-checks.txt` changes in the same commit. The block comment that explained why
the name was being held is replaced with the history of the rename.

**Falsified.** With the workflow renamed and the manifest reverted, `check-ci-scope.ts` fails twice
under correspondence C: the old context is *"required, but no pull_request-triggered job is named
that"*, and the renamed job *"carries the required-status-check CONTEXT warning but is not in
ci/required-checks.txt"*. With both changed, it passes.

Earlier sections that quote the old string (§5, §6.5, §6.7.4 – §6.7.9, §6.10) record what the check
was called when they were written. They are left as they are.

#### 6.13.3 Applying both — the runbook Steve runs, not CI

**Order: the ruleset first, then the merge.** This is the reverse of §6.7.8 Step 0, and the
difference is deliberate. Step 0 added contexts that no PR yet reported. Here the PR carrying this
revision already reports the new name. Each possible order leaves a window with one of two failures:

- *Merge first:* while the ruleset still requires the old name, this PR can merge only by admin
  bypass over a context that never reports.
- *Ruleset first:* other open PRs, whose runs still report the old name, block until they run
  again.

The second failure blocks and never un-gates, so it is the one chosen. The `pull_request` rule and
the bypass mode are independent of the order and can be applied in the same save.

1. Check that this PR's `Cross-build and link (STM32G071, Cortex-M0+, Class C)` check is green, or
   `skipped` on an out-of-scope head. It must be reporting under the new name.
2. **Option A (UI, preferred):** https://github.com/stevehickman/NeuroPulse/settings/rules → **Safety**:
   - *Bypass list*: set **Repository admin** from *Always allow* to **For pull requests only**.
   - Tick **Require a pull request before merging**. Set *Required approvals* to **0**. Leave the
     other sub-options unticked, and leave all three merge methods allowed.
   - *Require status checks to pass*: remove `Cross-compile (STM32G071, Cortex-M0+, Class C)`, add
     `Cross-build and link (STM32G071, Cortex-M0+, Class C)` exactly as written, and leave the other
     seven contexts and *Require branches to be up to date* as they are.
   - **Save changes.**

   **Option B (API)** carries §6.7.8's hazards. `PUT` replaces the whole ruleset, so capture
   `before.json` first, then send every rule and `enforcement: active` again:
   ```bash
   gh api repos/stevehickman/NeuroPulse/rulesets/16412379 > before.json
   jq '{name,target,enforcement,conditions,
        bypass_actors: [.bypass_actors[] | .bypass_mode = "pull_request"],
        rules: ([.rules[]
                 | if .type == "required_status_checks"
                   then .parameters.required_status_checks |= map(
                          if .context == "Cross-compile (STM32G071, Cortex-M0+, Class C)"
                          then .context = "Cross-build and link (STM32G071, Cortex-M0+, Class C)"
                          else . end)
                   else . end]
                + [{type: "pull_request", parameters: {
                     required_approving_review_count: 0,
                     dismiss_stale_reviews_on_push: false,
                     require_code_owner_review: false,
                     require_last_push_approval: false,
                     required_review_thread_resolution: false,
                     allowed_merge_methods: ["merge", "squash", "rebase"]}}])}' before.json \
     | gh api --method PUT repos/stevehickman/NeuroPulse/rulesets/16412379 --input -
   ```
3. Merge this PR. The new context is now required, and this PR reports it.
4. For each other open PR targeting `main`, merge `main` into it. That run reports the new name. A
   re-run of an old run does not, because it re-uses the old merge commit.

**Rollback.** Remove the `pull_request` rule, set the bypass back to *Always allow*, and put the old
context back in place of the new one. Then revert this PR's workflow and manifest lines together.
Correspondence C fails a PR that reverts only one of them. `before.json` is the authoritative
pre-state for Option B.

#### 6.13.4 How closure is verified

| Check | Expect | Closes |
|---|---|---|
| The manifest comparison in `ci/required-checks.txt`'s header | No output | `OI-SWCI-36` |
| `curl -sS https://api.github.com/repos/stevehickman/NeuroPulse/rules/branches/main \| jq -r '.[].type' \| sort` | `deletion`, `non_fast_forward`, `pull_request`, `required_status_checks`. No token is needed, and the endpoint reports rules in force, not only defined (§6.12.4) | `OI-SWCI-22`, with the next row |
| `gh api repos/stevehickman/NeuroPulse/rulesets/16412379 --jq '.bypass_actors'` (admin) | One entry, `RepositoryRole 5`, `bypass_mode: "pull_request"`. The public endpoint does not show bypass actors | `OI-SWCI-22` |
| The next docs-only PR | All eight required contexts are terminal, the renamed one among them, and the PR reads `CLEAN` with no review given | Both, as observation |

~~**Status.** Nothing in §6.13.3 has been run. `OI-SWCI-22` and `OI-SWCI-36` stay open until the first
three rows pass.~~ **Superseded by §6.13.5.**

#### 6.13.5 Applied (2026-09-27) — `OI-SWCI-22` and `OI-SWCI-36` CLOSED

Steve applied step 2 through the UI (Option A) while PR #486 was still open, which is the order
§6.13.3 sets.

| Check | Result |
|---|---|
| Manifest comparison | **Empty.** It was run against the public rules-in-force endpoint for `main`, without a token. All eight contexts are bound to `integration_id: 15368` (GitHub Actions), `Cross-build and link (STM32G071, Cortex-M0+, Class C)` among them, and `strict_required_status_checks_policy` is still `false` |
| Rule types in force | `deletion`, `non_fast_forward`, `pull_request`, `required_status_checks`, all from ruleset `16412379` |
| `pull_request` parameters | `required_approving_review_count: 0`. `dismiss_stale_reviews_on_push`, `require_code_owner_review`, `require_last_push_approval` and `required_review_thread_resolution` are `false`. `required_reviewers` is empty. `allowed_merge_methods` is `merge`, `squash`, `rebase`. These match §6.13.1 |
| Bypass actors (Steve, admin `gh api`) | One entry: `RepositoryRole 5`, `bypass_mode: "pull_request"` |
| Next docs-only PR | Not yet observed. It is an observation, not a closure criterion (as in §6.12.4) |

**One parameter the runbook did not name.** The rule in force also carries
`require_extra_approval_for_unattributed_changes: true`, which the UI set. §6.13.1 did not decide it,
and this record does not say what it does. The next PR merged under the rule shows whether it asks
for an approval that a solo maintainer cannot give. If it does, set it to `false`: §6.13.1's
zero-approval reasoning covers it.

`OI-SWCI-22` and `OI-SWCI-36` closed on the first three rows of §6.13.4, the criterion that section
set. A push to `main` that did not come through a PR is now refused for every actor.

### 6.14 Per-target executed-line floor (2026-09-27, GitHub #446, `OI-SWCI-14`)

§6.10 built the first half of `OI-SWCI-14`: the name manifest, which catches a target renamed or
swapped. It left the second half open, the floor that catches **erosion inside a target**. That
means a case deleted, a loop cut short, or an early `return 0;` in `main()`. The target still
registers, runs and passes, so every name and count check stays green.

#### 6.14.1 Why lines and not cases

§6.10 recorded the obstacle: a case-count floor needs every suite to report its count in one
parseable form, and the 55 suites do not. They print `ALL TESTS PASSED`, `OK: 0 failure(s)`,
`86 checks, 0 failure(s)`, or nothing per case. Rewriting 55 harnesses to one form would be a large
change to test code, and 11 of those suites are Class C.

The executed-line count needs nothing from the suite. `scripts/check-host-test-floors.ts` works on a
`--coverage` build of the host-test super-project. For each target, it clears every `.gcda`, runs that
one target through `ctest`, and counts the distinct in-repo `(file, line)` pairs that
`gcov --json-format` reports as executed. System headers are excluded. A deleted case removes the
lines only it reached, at least its own body, so the count falls.

| Property | Value |
|---|---|
| Metric | Distinct in-repo source lines executed by one target, run alone |
| Floors | `ci/host-test-floors.txt`, one measured value per target (55) |
| Determinism | Two full measurements on the same tree gave identical files |
| Cost | ~11 s for all 55 targets after the coverage build, on the development container |
| Falsification | `np_thermal_interlock_tests` with its sixth case's call removed: 126 lines against a floor of 138, check failed. Restored: passed |
| Self-test | `--self-test` (hermetic): parsing, the comparison at, above and one line below a floor, a missing floor, an unmeasured target, and line counting across duplicated headers and out-of-repo files |

**What it cannot see.** A pure duplicate case, whose every line another case still reaches, can be
removed without the count moving. An assertion weakened on the same line (`==` to `>=`) executes the
same lines. Both need mutation testing, which this is not. A runner-image `gcc` that counts lines
differently would move every floor at once. `build-all.yml` shows that first, because no PR changes it.

**A floor, not an exact value.** A target above its floor passes and the surplus is printed, so
adding cases never fails anything. Lowering a floor is a diff to `ci/host-test-floors.txt` in the PR
that removed the coverage. That is the point: the shrinkage becomes a reviewed line instead of a
silent one.

#### 6.14.2 Where it runs

| Where | What | Enforcing? |
|---|---|---|
| `safety-mcu-ci.yml`, job `host-tests` | `--class C`, 11 targets | Yes. The job is a required context |
| `firmware-cross-build.yml`, job `host-tests` | `--class B`, 44 targets | Yes. The job is a required context |
| `build-all.yml`, job `host-tests-all` | All 55 | Weekly backstop (not a PR check) |
| `check-ci-scope.ts`, correspondence E | `ci/host-test-floors.txt` names exactly the targets in `ci/host-test-partition.txt` | Yes, on every PR touching `firmware/`, `ci/`, `scripts/` or a workflow |

The floor runs as **steps inside the existing required jobs**, not as a new job. A new job would not
be required until its context was added to the `Safety` ruleset, which is an admin action (§6.12.3).
Steps inside a required job are enforced from the merge. The coverage build is a separate build
directory (`build/host-cov`), so the gating build and its tests are unchanged.

Both relevance lists gain `ci/host-test-floors.txt` and `scripts/check-host-test-floors.ts`. An edit
that raises a floor, or changes the checker, re-runs the job that enforces it. The scope assertions
in both `changes` jobs check this.

#### 6.14.3 The `firmware/cmake/**` note

`OI-SWCI-14` also carried *"widen `firmware/cmake/**` back to a directory glob if a third toolchain file
is ever added."* A third file is there: `np_platform_census.cmake`, the SW-02 platform trap census. It
is not a toolchain file. `firmware/platform/CMakeLists.txt` runs it as a `cmake -P` script, so no
`include()` edge makes it visible to correspondence A. **No relevance list named it.** A change to it
alone ran no firmware job. It is added by name to the Class B list, which owns the platform build.
It is not added as a glob, which would rebuild Class B on a Class C toolchain edit. Both
`changes` jobs assert the split.

`OI-SWCI-14` is closed.

### 6.15 The diff base is the last green head, not the merge base (2026-10-14, PR #592)

§6.7 moved the relevance lists into `changes` jobs, and `np_diff_base` fixed which revision each event
is diffed against: the merge base with the default branch. That answers "what does this branch change
relative to `main`", and §6.7.2 records it as deliberate. It has a cost the record did not count. The
diff is the whole branch, so a file touched in the first commit keeps every job it affects in scope on
every later push. A docs-only fix-up at the end of a firmware pull request rebuilds every firmware job
that already passed on the commit before it.

#### 6.15.1 The rule

A `changes` job diffs the head against the **nearest earlier head of the same branch whose run of the
same workflow concluded `success`**. Where there is none, or there is any doubt, it diffs against the
merge base exactly as before.

| Piece | Where |
|-------|-------|
| Choosing among candidate commits | `np_last_green_base <head> <candidates-file>`, `ci-changed-scope.sh --last-green-base` |
| Listing the candidates and falling back | `np_resolve_base`, `ci-changed-scope.sh --resolve-base`; one `gh api` call to `actions/workflows/<file>/runs?branch=<branch>&status=success&per_page=100`, filtered to the head repository |
| Callers | the `Changed files` step of the `changes` job in `firmware-cross-build.yml`, `safety-mcu-ci.yml`, `web-ci.yml`, `tooling-ci.yml` |
| Permission | `actions: read` on those four `changes` jobs, with `contents: read` restated because a job-level `permissions:` replaces the workflow's |

Nothing else moves. The job names are the required-check contexts (§6.7.8) and are untouched. Every
workflow still triggers on every push and every job still reports. A job the new base takes out of
scope reports `skipped`, which satisfies a required check (§6.7.1). The `!= 'false'` gate on the
downstream jobs is unchanged.

#### 6.15.2 Why it is sound, and what it refuses

The argument is an induction. The first run on a branch has no candidate and diffs the whole branch
against the merge base, so every file the branch changes is examined. A later run diffs from a commit
whose own run succeeded, so every file changed since is examined, and every file changed before was
examined by a run that passed. A run that **failed** is never a candidate, so the files it examined
stay in every later diff until a run passes. A run that was **skipped as irrelevant** concluded
`success` having built nothing, and is a valid base for exactly that reason: nothing it skipped was in
scope.

`np_last_green_base` refuses a candidate, and the caller then falls back, in each of these cases:

| Candidate | Why it is refused |
|-----------|-------------------|
| not a commit in this clone | a force-pushed-away head, or garbage |
| the head itself | a re-run; nothing was verified before it |
| not an ancestor of the head | a force-push replaced it, so what it verified is no longer in the tree |
| a descendant of the head | the head would be diffed backwards, and a force-push to an older commit would verify nothing |

> **Replaced 2026-12-02 (§6.22.3).** The two ancestry refusals above are gone: a candidate is compared with the head
> by content, so a rebased or force-pushed head diffs against its nearest green tree instead of the merge base.

`np_resolve_base` also falls back, without asking the API, for `workflow_dispatch` (a person asked for
a build and gets one), for a head on the default branch (a push to `main` is never scoped this way), and
for an empty branch name. If the API call fails it prints a warning and uses the merge base. Runs are
matched on the **head repository** as well as the branch, because a fork's `head_branch` is the fork's
branch name and could equal one of ours. Among the valid candidates the nearest wins, meaning the fewest
commits to the head. Any ancestor would be sound; the nearest is the smallest diff.

`per_page=100` lists the hundred most recent successful runs. A branch with more than that drops its
oldest candidates, which are the furthest from the head, so the limit errs toward a larger diff.

#### 6.15.3 What it does not claim

1. **The base is a run, not a job.** A run concludes `success` when every job in it succeeded or was
   skipped. The resolver does not ask which jobs ran. The induction in §6.15.2 is what makes that
   enough.
2. **A green run tested the pull request merged with `main` as `main` was at that time.** A
   `pull_request` run checks out `refs/pull/N/merge`. When only `main` moves and the branch changes
   nothing in scope, the merge-base design re-ran the jobs against the new `main` and this one does not.
   `OI-SWCI-53` (closed 2026-11-21: a branch must now be up to date before it merges, §6.18.4). The pull request's own content is never skipped; what is skipped is a re-test against
   a moved base. The push to `main` and `build-all.yml` (§5.5) are the backstop.
3. **Merging `main` into the branch rebuilds what `main` changed in scope.** The diff from the last
   green head to a merge commit includes `main`'s files. This is wanted, because the combined tree is
   new, and it is what 6.15.4 observed. **Narrowed 2026-12-02 (§6.22):** only on a pull request whose
   own diff from the merge base touches the scope. When it touches nothing in scope the in-scope tree
   is `main`'s, not new, and the job is skipped.
4. **`codeql.yml` does not use it, on purpose.** Its `analyze` jobs are per language, and a skipped
   language gets no fresh analysis on the new head. What GitHub's code-scanning check does with a
   category that was not re-analysed is not established here, and a security scanner is the wrong place
   to guess. Decided 2026-11-21 ([the principal](GLOSSARY.md#the-principal)): it stays as it is. `OI-SWCI-51`, closed.
5. **The path-filtered workflows were converted at Rev 36.** `android-ci.yml`, ~~`ios-ci.yml`~~ (deleted 2026-11-21), `kotlin-ios-ci.yml`,
   ~~`windows-ci.yml`~~ (deleted 2026-11-24), `desktop-package.yml`, `fleet-infra-ci.yml`, `posthog-infra-ci.yml`, `shdr-schema-ci.yml` and
   `warranty-nojoin-ci.yml` had a workflow-level `paths:` filter (~~`watchos-ci.yml`~~ deleted, Rev 35), which §6.7.1
   shows cannot be a required check and which GitHub applies to the whole pull request. They now have the §6.7
   `changes` shape. `dependency-scan.yml` keeps its filter, because its list uses `**/` and `*` shapes the matcher
   rejects. Decided 2026-11-21 (the principal): it keeps it. `OI-SWCI-51`, closed.
6. **A workflow that edits itself still runs in full.** Each relevance list names its own workflow file
   and `scripts/ci-changed-scope.sh`, so a change to the resolver rebuilds everything it gates. This is
   the §6.7.2 rule and is why the first push of this change was a full run.

#### 6.15.4 Observed on PR #592

All four were read from the `changes` job logs and the check runs of the pull request, not inferred from
timing. Where the log's notice line was read, it is quoted. Where only the file list was read, the table
says so.

| Push | Base the `changes` job used | Result |
|------|-----------------------------|--------|
| `e807407`, `BUILDING.md` only | last green head `5b1ba90` (notice line read) | changed files were `BUILDING.md`; `relevant=false`; the Class B bootloader, main-firmware and both host-test jobs reported `skipped` |
| `d58c23a`, resolver plus the `safety-mcu-ci.yml` and `web-ci.yml` callers | not read | in-scope files in all three scoped workflows, so they ran in full |
| `db7f7f5`, merge of `main` | last green head (file list read, notice line not) | Class C scope listed one file, `firmware/common/include/np_app_wire_constants.h`, which is `main`'s change; Class C ran. It did not list the pull request's earlier files |
| `5717578`, `tooling-ci.yml` caller | last green head `2508b27` (notice line read) | changed files were `.github/workflows/tooling-ci.yml` and `BUILDING.md`; Class B and Class C jobs `skipped`; all 21 tooling outputs `true`, because every tooling list names `tooling-ci.yml` (§6.15.3 item 6) |
| `594c90a`, this section and the [DHF](GLOSSARY.md#dhf) entry (`docs/**` only) | not read; inferred from which jobs ran | Class B, Class C and web: every job `skipped`. `tooling-ci.yml`: 4 of 21 gates ran and passed (document filenames, requirement trace, unjustified-choice register, T2 cap map), the other 17 `skipped`, which is the set whose lists name `docs/**` against the set that do not |

The saving has not been measured as time. The `5717578` row shows why a push that edits the workflow
cannot show the tooling saving: its own file is in every list. The last row is the test that was missing:
a push that touches only `docs/**` ran the four tooling gates whose lists name `docs/**` and skipped the
other seventeen. The notice line was not read for that push, so the base is inferred from the pattern of
jobs, which a merge-base diff could not have produced (it would have kept `tooling-ci.yml` in scope).

#### 6.15.5 Tests

`ci-changed-scope.sh --self-test` runs nine `np_last_green_base` cases against a real history (the
fixture that tests `np_diff_base`, extended with an orphan commit): nearest candidate wins; order of the
candidates does not matter; the head alone gives nothing; an orphan gives nothing; an orphan next to a
valid candidate is skipped; a missing object and an all-zero hash give nothing; an empty file gives
nothing; an unknown head gives nothing; a descendant gives nothing. Falsified once: replacing the
ancestry test with a no-op fails the orphan and descendant cases.

The `gh api` half of `np_resolve_base` is **not** in the self-test. It was exercised by hand against a
stub `gh` for four cases (a green head found, the default branch, `workflow_dispatch`, a failing call),
and by the four pushes in §6.15.4. `OI-SWCI-52`.

`bun scripts/check-ci-scope.ts` is unaffected. It compares the relevance lists with the build graph and
the host-test partition, and this change touches neither.

### 6.16 One file names every toolchain version and the macOS image (2026-10-30)

**The problem.** GitHub retires the macOS 14 images on 2026-11-02 and runs brownouts before then that fail a job
at once. One workflow (`desktop-package.yml`) was on `macos-14`, the iOS workflows on `macos-15`, and CodeQL's
Swift leg on `macos-latest`: three answers to one question. Toolchain versions had the same shape. `bun-version:
latest` stood in 33 places and Rust `stable` in 7, so two jobs in one run could build with different compilers;
[JDK](GLOSSARY.md#jdk) 17, Gradle 8.11.1 and Python 3.11 were each repeated six times, so a bump meant six edits and a miss.

**What was built.**

| Piece | What it does |
|---|---|
| `.github/toolchain.json` | The one place. Holds `macos`, `java` and its distribution, `gradle`, `bun`, `rust`, `python`, `armGcc` and `terraform` (the `dotnet` pin went with the Windows project, `OI-UI-KMP-05`; `terraform` was added 2026-12-11 for the read-log Terraform check in `posthog-infra-ci.yml`, `OI-PRIV-47`), each with a note where the reason is not obvious (AGP 8.9.3 needs JDK 17 and Gradle 8.11.1 or later) |
| `.github/actions/setup-toolchain` | A composite action. A job asks for a toolchain by flag (`bun: 'true'`, `rust: 'true'`, `rust-targets: '…'`, `terraform: 'true'`), and the action installs the version in the file. Terraform comes through `hashicorp/setup-terraform` with its wrapper off, so `terraform` is the binary itself. It reads the file from the checked-out workspace, so a checkout step comes first |
| The Relevance job's `macos` output | `runs-on` cannot read a file, so `desktop-package`, `ios-ci`, `kotlin-ios-ci` and `codeql` read `macos` in their existing Relevance job and pass it on as `needs.changes.outputs.macos`. No extra job |
| `scripts/check-toolchain-pins.ts` | A gate in `tooling-ci.yml` (`toolchain-pins`). Seven rules: no macOS image in `runs-on` or `os`, no direct setup action (`hashicorp/setup-terraform` among them since 2026-12-11), no version key (`terraform_version:` among them) or `rustup` in a workflow, exact pins in the file, no literal version in the action, the `macos` output exists where it is read, and checkout before the action. Its self-test proves each rule can fail |
| Relevance lists | Every workflow that uses the action lists `.github/toolchain.json` and `.github/actions/setup-toolchain/**`, so a pin change re-runs what it affects |

**Decided** (the repository owner, 2026-10-30). Bun and Rust are pinned to exact versions, not left on `latest` and
`stable`, so a new release cannot change what CI builds until the file changes. The source is a committed file, not
GitHub repository variables, so a change goes through review and is versioned. The image is the newest generally
available arm64 one (`macos-26`), not the next one to be retired. Every macOS job uses it.

**Pinned at.** `bun` 1.4.4 and `rust` 1.97.0 are the versions in the environment that authored this change. They are
**not** the versions `latest` and `stable` resolved to in CI on that day, which was not measured, so the first CI run
on each is the test of the pin.

**Not covered, stated rather than omitted.**
- The versions of actions themselves (`actions/checkout@v4`): references, not toolchains.
- Packages fetched by a package manager: `brew install xcodegen` and `swiftlint`, `cargo install cargo-ndk`, `apt-get` libraries. A lockfile or a flag pins them where one exists.
- The Android SDK and [NDK](GLOSSARY.md#ndk) versions in `android-ci.yml`, `codeql.yml` and `dependency-scan.yml`, and the Xcode selection in `ios-ci.yml`.
- The Linux and Windows runner images (`ubuntu-latest`, `windows-latest`), which float by choice.

**Open.** The iOS jobs move from `macos-15` to `macos-26` with this change. Their Xcode selection picks Xcode 16.x
when present and otherwise the image default, and the simulator runtime they rely on was written against the
`macos-15` image. Whether they pass unchanged on `macos-26` is established by the first CI run, not by this
section.

### 6.17 The ruleset on `main` is written down and compared with GitHub (2026-11-11, GitHub #446, `OI-SWCI-54`, `OI-SWCI-52`)

**What GitHub #446 asked for already exists.** The issue was written on 2026-09-25. Its first group, a
`pull_request` rule on `main` and exact required contexts, was applied on 2026-09-27 (§6.13.5), and its other
items closed in §6.10, §6.14 and §4.15. Read on 2026-11-11, the `Safety` ruleset (`16412379`) holds
`deletion`, `non_fast_forward`, `pull_request`, `required_status_checks` (ten contexts) and
`copilot_code_review`, and it is `active`.

**What was still wrong.** The ruleset is a GitHub setting. No pull request shows an edit to it, and the only
comparison with the tree was a `diff` in the header of `ci/required-checks.txt`, run by hand. Three things had
drifted, and nothing had said so:

| Drift | Since | Where the record stood |
|---|---|---|
| The bypass list has a second entry, `Integration 5585393` in mode `always` | 2026-11-02, when the revision App was added (`docs/revisions/README.md`) | §6.13.5: "One entry", and "a push to `main` that did not come through a PR is now refused for every actor". **Both statements are superseded by this section.** The App can push to `main` with no pull request |
| A `copilot_code_review` rule is in force | not known | no record |
| Ten contexts are required, not eight | the two simulator contexts were added with `simulator-ci.yml` | `ci/required-checks.txt` was kept in step. §6.13.4's "all eight" is the count on its date |

None of the three is a defect in the protection. Each is a settings change that left no record, which is the
failure this section closes.

**What was built.**

| Piece | What it does |
|---|---|
| `ci/main-ruleset.json` | The expected protection apart from the contexts: the rule types in force, the `pull_request` parameters, the strict flag, the App the contexts are bound to, and the bypass actors. The contexts stay in `ci/required-checks.txt` and are not restated. Each value was read from GitHub on 2026-11-11; the file says which were decided by a record and which were only observed |
| `scripts/check-main-ruleset.ts` (offline) | Rules R1 to R6: the expected state is itself a protection. The ruleset is active on the default branch with no exclusion; the four core rules are expected; no person or role bypasses outside a pull request (`OI-SWCI-22`); an App that bypasses names a workflow that still exists; the manifest is not empty and has no duplicate; every compared parameter is stated. Runs in `tooling-ci.yml`'s `ci-scope` job, whose list already covers `ci/**` and every workflow |
| `scripts/check-main-ruleset.ts --live` | Rules L1 to L8: GitHub against the expected state, in both directions. A context GitHub requires that the manifest lacks (it may block every merge); a manifest context GitHub does not require (the gate does not apply); a context bound to another App or to none; a rule type missing or undeclared; a parameter that differs; enforcement or conditions that differ; the bypass list; a rule from another ruleset. Runs weekly and on demand as the `main-ruleset-live` job of `build-all.yml`, and by hand after any settings change |
| `--live-from <ruleset.json> <rules.json>` | The same comparison on two saved API responses |
| `--contexts` | A report, not a gate: every job, and whether its name can be required as it stands. On this tree 70 jobs: 10 required, 38 eligible, 22 not (ten workflows name their scope job `Relevance`, two jobs are matrices, two workflows have a `paths:` filter, two do not run on pull requests) |

**It reads and changes nothing.** `--live` calls `GET /rulesets/{id}` and `GET /rules/branches/main` through
`gh api`. Applying a change stays the principal's, by the runbook in
`docs/human-input/oi-swci-54-main-ruleset.md`.

**Why the live half is not a pull-request check.** Two documented orders put the tree and the ruleset out of
step on purpose: a context is added to the manifest and merged before the ruleset requires it (§6.7.8 Step 0),
and a rename changes the ruleset before the pull request merges (§6.13.3). A pull-request check would be red
in the middle of both. The weekly run sees only the settled state.

**Falsified.** The self-test passes an unchanged fixture and fails 15 single mutations of the expected state
and 22 of the live responses, each on its own rule, plus 9 cases of the context report and 5 runs through the
files (a missing expected file fails; it does not pass empty). Against the real files and the two live
responses saved on 2026-11-11, each row was run and then discarded:

| Mutation | Caught by |
|---|---|
| `Simulator scope` deleted from `ci/required-checks.txt` | L1: *"GitHub requires 'Simulator scope', which ci/required-checks.txt does not list"* |
| `Web scope` added to the manifest only | L2: *"is in ci/required-checks.txt but GitHub does not require it"* |
| Admin bypass set to `always` in `ci/main-ruleset.json` | R3: *"may bypass outside a pull request"* |
| `assign-revisions.yml` deleted, App bypass kept | R4: *"bypasses for .github/workflows/assign-revisions.yml, which does not exist"* |
| `copilot_code_review` dropped from the expected file | L4: *"is in force on main but not in ci/main-ruleset.json"* |
| `pull_request` rule removed from the live response | L4: *"is expected but not in force on main: the protection shrank"* |
| Admin bypass `always` in the live response | L7, both directions |
| Bypass list absent from the live response | passes with a printed note; fails with `--require-bypass` |

On the unchanged tree, `bun scripts/check-main-ruleset.ts --live` passed against GitHub on 2026-11-11, with a
token that could see the bypass list.

**Not established.** (1) The `main-ruleset-live` job has not run on GitHub. Whether the job token can read
the ruleset, and whether it sees the bypass list, is settled by its first run; if it cannot see the list the
script says so and compares the rest. (2) That `Integration 5585393` is the App `RevNumberFixer`: the session
could not read the Apps endpoint. **Confirmed by the principal on 2026-11-25 (§6.21.5).** (3) Classic branch protection: `GET /branches/main/protection` returned 403
to the session; it was 404 on 2026-08-10. (4) The job is only as loud as a red `build-all`, which is
`OI-SWCI-10`.

**`OI-SWCI-52` closed in the same change.** `ci-changed-scope.sh --self-test` now runs `np_resolve_base`
against a stub `gh` first on `PATH`. The stub reads the head repository out of the `--jq` filter, prints the
matching head commits or fails, and records what it was asked. Thirteen cases: a green head found; the nearer
of two; no earlier run; a failing call; a head from another repository; a fork's own pull request; the head
alone; a force-pushed-away head; and three where the API must not be asked at all (the default branch,
`workflow_dispatch`, no branch). The last two check the query (this workflow, this branch, `status=success`)
and that a failing call prints its warning. Falsified: nine single mutations of `np_resolve_base` each fail at
least one case, among them dropping the head-repository filter, dropping `status=success`, and trusting the
first candidate without the ancestry test.

**Settings nobody has decided (`OI-SWCI-54`).** Five, put to the principal in
`docs/human-input/oi-swci-54-main-ruleset.md`: the App's `always` bypass; whether more contexts are required
(none of the privacy gates is); `require_extra_approval_for_unattributed_changes`, which §6.13.5 left to be
observed; the `copilot_code_review` rule; and whether a branch must be up to date (`OI-SWCI-53` in settings
form). Until an answer is recorded, `ci/main-ruleset.json` states what GitHub holds, and no setting changes.

### 6.18 The redaction-shape gate becomes a required context (2026-11-21, `OI-SWCI-54` Q2, in part)

**The decision.** `reporting paths cannot leak a sensitive predicate (§5.1)`, the `redaction-shape` job in
`tooling-ci.yml`, is to be a required status-check context: the principal asked for it on 2026-11-21. This
answers `OI-SWCI-54` Q2 for this one context only. The other two contexts of set P (`SHDR Schema Privacy Gate`,
`Warranty No-Join Privacy Gate`) and Q1, Q3, Q4 and Q5 stay undecided.

#### 6.18.1 Why this context

The gate enforces CLAUDE.md §5.1 rule 2: SHDR is written only by declared reporting paths, and no declared path
can vary its shape with a sensitive predicate. It also fails a known violation once the open item that owns it
is checked off in `docs/status/pending-decisions.md`, so that closing an item and updating the gate land
together. **Today a red result blocks nothing.** `check-redaction-shape.ts` failed on `main` after #983 merged
and passed again with #1000. #983 closed `OI-PRIV-21 (NP-PRIV-ANALYSIS-004)`, and #995, merged earlier on
the same day, had made that item the owner of three known violations. #983's checks had run on a base older
than #995, so each pull request was green alone and `main` was red with both.

**What requiring it does not do.** It blocks a pull request that breaks the gate by itself. It does not catch
the #983/#995 shape, two pull requests each green against an older `main`: that needs a branch to be up to
date before it merges, which is Q5 (`OI-SWCI-53`), ~~still `strict: false`, and not changed here~~ **set to `true` on 2026-11-21 (§6.18.4)**.

#### 6.18.2 Why requiring it is safe

- **It reports on every PR.** `tooling-ci.yml` runs on `pull_request` with no workflow-level `paths:`. The
  job has `needs: changes` and `if: !cancelled() && needs.changes.outputs.redaction != 'false'`, so an
  out-of-scope PR reports it `skipped`, which does not block (§6.7.5), and a failed or empty scope runs it
  (§6.7's fail-safe direction). Correspondence C checks the trigger, the absent `paths:` and the absent
  `strategy:`.
- **The name has no count, revision or matrix**, so it does not drift the way §6.7.7 describes. `--contexts`
  listed it as eligible on 2026-11-11 (§6.17).
- **It is cheap.** On #1000 it took 12 s on `ubuntu-latest`, in parallel with the other tooling jobs.
- **The ways it can fail when nothing is wrong** are a closed open item whose entry was not updated, and a
  renamed function that was not renamed in the gate. Both are what it exists to show, and its message names the
  entry. It must not be relaxed to clear one.

#### 6.18.3 Applying it: the runbook the principal runs, not CI

Tree first, as `docs/human-input/oi-swci-54-main-ruleset.md` §5 orders for an added context: a context required
before pull requests report it blocks every merge.

1. Merge the PR carrying this revision. It adds the context to `ci/required-checks.txt` and the in-file warning
   to the job; correspondence C fails a PR that adds only one of them. Until step 3,
   `check-main-ruleset.ts --live` reports rule L2 for this context, which is correct.
2. Confirm on an open PR that the check reports (`success`, or `skipped` when out of scope).
3. https://github.com/stevehickman/NeuroPulse/settings/rules → **Safety** → *Require status checks to pass* →
   **Add checks** → `reporting paths cannot leak a sensitive predicate (§5.1)`, exactly as written, source
   **GitHub Actions** → **Save changes**. Leave the other ten contexts and *Require branches to be up to date*
   as they are. For the API form, use the brief's §5 step 2, which resends every rule.
4. From a checkout of `main`: `bun scripts/check-main-ruleset.ts --live --require-bypass` prints `OK`.
5. On the next PR that does not touch the gate's scope, the context is `isRequired: true`, reports `SKIPPED`,
   and the PR reads `CLEAN` (§6.7.5's method).

**Rollback.** Remove the context from the ruleset. Then, in one PR, remove its line from `ci/required-checks.txt`
and the warning from the job.

~~**Status.** Steps 2 to 5 have not been run. `OI-SWCI-54` stays open for them and for its other questions.~~ **Superseded by §6.18.4.**

#### 6.18.4 Applied (2026-11-21), and branches must be up to date: `OI-SWCI-53` CLOSED

| Step | Result |
|---|---|
| 1. Merge | #1001 merged as `1b4d7af` |
| 2. The check reports | On #1001 itself the context reported `success` |
| 3. Ruleset | The principal added the context through the ruleset UI and, in the same edit, ticked *Require branches to be up to date before merging* |
| 4. `--live` | The principal ran `check-main-ruleset.ts --live` from a workstation: one violation, `L5: strict_required_status_checks_policy is true, expected false`, and **no `L2`**, so GitHub requires every context in `ci/required-checks.txt`, this one included. Asked whether `strict: true` was intended, the principal answered **keep it on**. This revision sets `status_checks.strict` to `true` in `ci/main-ruleset.json`, so the next run is expected to print `OK`; it has not been run since |
| 5. Out-of-scope PR | **Observed on #1002** (`ci/`, `docs/` only), while `strict: true` was in force. The context reported `skipped` (job 137027391132), every other check was `success`, `neutral` or `skipped`, and GitHub reported the PR `mergeable_state: clean` before it merged at 23:53:43 UTC on 2026-11-21. That the context was required rests on the principal's `--live` run in step 4 (no `L2`); the PR's own `isRequired` flag was not read, because the session had no GraphQL access. ~~Not yet observed~~ |

**`OI-SWCI-54` Q5 is answered: option B, `true`** (the principal, 2026-11-21), against the brief's recommendation of
A. The reason is the case §6.18.1 describes: #983 and #995 were each green against an older `main` and red
together, and only a branch that must be up to date re-runs its checks on the `main` it will join.

**`OI-SWCI-53` closes with it.** It asked whether a green run against an older `main` was acceptable. It is not:
GitHub now refuses to merge a pull request whose branch is behind `main`, so its required checks run on a head
that contains `main`. The last-green diff base (§6.15) is unchanged. Updating by a merge diffs from the last green
head to the merge commit, so what `main` gained since is in scope (§6.15.3 item 3). Updating by a rebase leaves the
old head off the branch's ancestry, so the resolver falls back to the merge base. *(No longer: since 2026-12-02 a green head is compared by content, §6.22.3.)*

**Cost, accepted.** Each merge to `main` puts every other open pull request behind it. It must take `main` (the
*Update branch* button, or a merge) and run its checks again before it can merge. With several sessions merging
a day, that is several rounds per pull request. The admin can still merge over a red or out-of-date branch by the
`pull_request` bypass, on the pull request, visibly (§6.13.1). The revision App pushes to `main` with no pull
request (bypass `always`, Q1), so the flag does not touch it, and each of its commits puts open pull requests
behind as any merge does.

`OI-SWCI-54` stays open for ~~step 5,~~ Q1, Q3, Q4, the rest of set P and the App id. Step 5 was observed on #1002.

> **Replaced 2026-11-22 (§6.20).** `strict` is to be `false` again, with a required status that holds merging while
> `main` is red. The #983/#995 case is caught after it lands, by a red `main` that alerts and holds, not before.

### 6.19 The merge queue: the tree half (2026-11-22, `OI-SWCI-55`)

#### 6.19.1 Why

§6.18.4 made a branch be up to date with `main` before it merges, and accepted the cost: each merge puts every
other open pull request behind, and each must take `main` and run its checks again by hand. A merge queue gives the
same guarantee without the hand step. GitHub builds a merge-group commit (the `main` it will land on, plus the pull
requests queued ahead, plus this one), runs the required checks on it, and merges only if they pass. The checks that
gate a merge therefore still run on the tree that lands, which is what §6.18.1's #983/#995 case needed.

The queue runs workflows on the `merge_group` event, not `pull_request`. A required context that does not report on
the merge-group commit never satisfies the queue, and every queued pull request waits until it times out. That is
the §6.7.1 deadlock in a new form, so the triggers have to land before the setting does.

#### 6.19.2 What this revision changes

| Where | Change |
|---|---|
| `firmware-cross-build.yml`, `safety-mcu-ci.yml`, `simulator-ci.yml`, `tooling-ci.yml` | `on: merge_group`. These four hold every context in `ci/required-checks.txt`. No other workflow gets the trigger: an unrequired check does not hold the queue, and running it there costs runner time and verifies nothing the push to `main` does not |
| The same four, `Changed files` step | `NP_BASE` is `github.event.merge_group.base_sha` on a merge group. `NP_HEAD` was already `github.sha`, which is the merge-group commit |
| `scripts/ci-changed-scope.sh` | `np_diff_base`: a merge group diffs its head against `base_sha`, as a pull request diffs against its base. No base, or an all-zero one, is unknown and builds. `np_resolve_base`: a merge group never takes a last-green base and never asks the API. Five new self-test cases, each killed by reverting its line |
| `tooling-ci.yml`, `doc-naming` job | `check-revision-fragments.ts` and `check-wavelength-register.ts` run on `merge_group` as well as `pull_request` (below) |
| `scripts/check-ci-scope.ts` | Correspondence C: a required context's workflow must trigger on `merge_group`. Fails today's tree if the trigger is removed from any of the four (checked by doing so) |
| `scripts/check-main-ruleset.ts` | R7: `merge_queue` in `rule_types` and a non-empty `merge_queue` parameter object go together. L5 compares every queue parameter on either side, as it does for `pull_request`, so the file names none of GitHub's parameter keys. `ci/main-ruleset.json` is **not** changed: the queue is not on, and the file states what GitHub holds |

**Why `base_sha` is sound as the diff base.** The argument is §6.15.2's induction with the queue as its chain.
Every commit the queue lands is a merge-group commit whose required jobs either ran, or were skipped because nothing
in their scope differs from `base_sha`, the commit the group was built on. Since GitHub builds each group on the one
ahead of it, or on `main`, every state the queue lands was gated against a parent that was itself gated, or is a
commit on `main`. If `base_sha` turns out to be `main` rather than the group ahead, the diff is wider (it includes
the pull requests ahead) and the argument holds with more building. Commits that reach `main` outside the queue (the
revision App's, and an admin's bypass merge) are not gated by it; the push to `main` and `build-all.yml` (§5.5) stay
their backstop, as they are with `strict: true` today.

**Why the last-green base is refused.** The queue exists to re-test against the `main` the change lands on. The
last-green base skips exactly that re-test (§6.15.3 item 2). A queue branch, `gh-readonly-queue/<base>/pr-<n>-<sha>`,
is new for every group, so the API would find no earlier run anyway; refusing by event says why, and does not depend
on GitHub's branch naming.

**Why the two pull-request-only guards also run in the queue.** Rule N of `check-revision-fragments.ts` dry-runs every
pending fragment's `## OPEN` hunks, other pull requests' first. With `strict: true` it re-ran each time another
pull request landed first, because the branch had to take `main` (`docs/revisions/README.md`). In the queue it runs on
the merge-group commit, whose tree holds the fragments of the pull requests queued ahead, so two pull requests that
edit the same open item are caught before the second lands. Both guards compare `HEAD` with `HEAD^1` when `HEAD` is a
merge. **That needs the queue's merge method to be `MERGE`.** With squash or rebase the group commit has one parent,
the guards find no base and read fragments only, and the re-check is gone with no error.

#### 6.19.3 Applying it: the runbook the principal runs, not CI

> **Not available on this repository (2026-11-22).** GitHub offers the merge queue only on repositories an
> organization owns: any public one, or a private one on GitHub Enterprise Cloud. `stevehickman/NeuroPulse` is owned
> by a personal account (the API reports owner type `User`, public), so *Require merge queue* does not appear in the
> ruleset editor, and a paid personal plan would not add it. This revision assumed it did, and step 2 could not be
> done. The principal decided to keep `strict: true` and not to move the repository for now (§6.19.4). Step 1 is
> done (#1007); steps 2 to 5 wait for the repository to be owned by an organization.

The order matters. Steps 2 onward wait for this revision to be on `main`; a queue switched on first waits forever on
eleven contexts no workflow reports.

1. **Merge this revision.** Confirm on any later pull request that the four workflows still report as before.
2. **Switch the queue on.** Settings → Rules → Rulesets → `Safety` → tick *Require merge queue*. Set **Merge method:
   Merge** (§6.19.2: the guards need a two-parent commit). Leave the other queue settings at GitHub's defaults unless
   there is a reason to change one; whatever they are, step 4 records them as observed, as `_observed` does for the
   other undecided parameters. Save.
3. **Decide whether a branch must still be up to date (`OI-SWCI-55` Q6).** A. Keep `strict: true`. B. Untick
   *Require branches to be up to date before merging*: the queue gives the guarantee §6.18.4 wanted, and the update
   rounds were the cost it accepted. Whether GitHub still makes an author update a branch before it can join the queue
   while `strict` is on was not confirmed from GitHub's documentation by the session that wrote this; observe it in
   step 5 before choosing.
4. **Record it.** Run `bun scripts/check-main-ruleset.ts --live` from a workstation. Expect
   `L4: rule 'merge_queue' is in force on main but not in ci/main-ruleset.json`, and an `L5` on the strict flag if
   step 3 changed it. Then a pull request: add `merge_queue` to `rule_types`, copy the parameters from
   `gh api repos/stevehickman/NeuroPulse/rules/branches/main --jq '.[] | select(.type=="merge_queue") | .parameters'`
   into a `merge_queue` object, set `status_checks.strict`, and say in `_observed` which values a record decided
   (the merge method) and which were only observed. `--live` then prints `OK`.
5. **Observe one pull request through the queue.** The eleven required contexts report on the
   `gh-readonly-queue/main/…` commit, out-of-scope jobs report `skipped`, and the `doc-naming` job runs the two guards
   against `HEAD^1`. Also observe what happens to a queued group when the revision App pushes to `main` after the
   merge ahead of it: if GitHub rebuilds the group, every merge with a fragment costs the queue one more round, which
   is the same cost `strict: true` has today, but without a hand step.

#### 6.19.4 Deferred (2026-11-22): the queue needs an organization-owned repository

Found when the principal looked for the setting and it was not there. The options put to the principal:

| Option | What it takes |
|---|---|
| A. Move the repository to a free organization | The queue is free for a public organization repository. GitHub redirects the old [URL](GLOSSARY.md#url). The two GitHub Apps (RevNumberFixer, which `assign-revisions.yml` pushes with, and the Claude app) are installed on the organization; the `Safety` ruleset and the repository secrets are checked after the move; the files that name `stevehickman/NeuroPulse` (`ci/main-ruleset.json`, the runbook commands) are updated. Making the repository private later would need GitHub Enterprise Cloud for the queue |
| B. Keep `strict: true` | The update-and-re-run cost §6.18.4 accepted stays. Nothing else changes |
| C. Update open pull requests from a workflow | On each push to `main`, update every open pull request that has auto-merge on. It must push as a GitHub App, because a commit pushed with `GITHUB_TOKEN` starts no workflow. A new workflow with write access, and more re-runs than a queue |
| D. A third-party queue | A service with write access to `main`, against this repository's preference for no imported supply-chain surface (§6.7, `ci-changed-scope.sh` header) |

**Decided: B, for now** (the principal, 2026-11-22). The tree half stays: a `merge_group` trigger that never fires
costs nothing, and correspondence C keeps it in place for the day the repository moves. `OI-SWCI-55` stays open on
that condition.

### 6.20 Main health: a red `main` is heard, and holds merging until it is green (2026-11-22, `OI-SWCI-10`, `OI-SWCI-54` Q5)

#### 6.20.1 Why, and what was decided

With the merge queue unavailable (§6.19.4), the principal asked whether *Require branches to be up to date* could be
off normally and on only while `main` is red, to get `main` green again. That is "stop the line": it keeps the update
rounds §6.18.4 accepted to the periods when they buy something. It needs two things the repository did not have. A
red `main` has to reach a person (`OI-SWCI-10`, open since 2026-08-08). And the switch has to be thrown without an
admin token in CI, which the records refuse (`ci/required-checks.txt` header; a leaked admin token on a public
repository can remove every protection on `main`).

**Decided (the principal, 2026-11-22):**

- **`OI-SWCI-10`: option C, an email.** To the repository owner, who is the only human working on the repository and
  so the one who gets the notices. High importance, and a fixed subject a mail rule can match.
- **`OI-SWCI-54` Q5: `strict: false`, with the merge hold below** instead of the setting turned on and off by hand.
  Q5's option B (2026-11-21) is replaced. `OI-SWCI-53`'s gap, a pull request green against an older `main`, is
  accepted again while `main` is green, and closed by the hold while it is red.
- The automatic switch is built as a required commit status, not as a token that edits the ruleset.

#### 6.20.2 What this revision changes

| Where | Change |
|---|---|
| `.github/workflows/main-health.yml` (new) | Runs on `workflow_run` of every workflow that runs on `main`, on `pull_request_target` (opened, synchronize, reopened) and by hand. Job `freeze-status` posts the status; job `alert` sends the email. It checks out the default branch, never the pull request |
| `scripts/main-health.ts` (new) | The decisions and the calls: `--post-status [--pr N]`, `--alert`, `--self-test` (40 cases, run in `tooling-ci.yml`'s `ci-scope` job and before each use) |
| `ci/required-statuses.txt` (new) | The status context `main is green, or this PR is up to date with main`, as a required context. `check-main-ruleset.ts` reads it with `ci/required-checks.txt` (four new end-to-end cases); `check-ci-scope.ts` correspondence C requires exactly one workflow on `pull_request` or `pull_request_target` to post it |
| `scripts/check-ci-scope.ts` | Correspondence F: the `workflow_run` list names every workflow that runs on `main` (a push to `main`, or a schedule) by the name GitHub reads, and nothing else; `NP_GATE_WORKFLOWS` names exactly the files that hold a required context. Nine new self-test cases |
| `scripts/ci-changed-scope.sh` | A push to `main` diffs from the last green head of that workflow on `main`, not from `before` (below). Five new self-test cases; reverting the change fails the four on `main`, and the fifth holds a fork's `main` branch to the merge base |

**The hold.** The status is posted on the head of every open pull request into `main`, and again whenever one of the
four workflows that hold a required context finishes on `main`:

| `main` | The pull request | Status |
|---|---|---|
| green | any | `success` |
| red | its head contains `main`'s tip | `success`: its other checks ran on the broken `main`, so it passes them only by fixing it |
| red | behind `main` | `failure`: *update this branch from main and let its checks run* |
| unreadable | any | `error` (fail-closed) |

That is the up-to-date requirement, in force exactly while `main` is red. "Red" is the latest decisive push run of
`firmware-cross-build`, `safety-mcu-ci`, `simulator-ci` or `tooling-ci` on `main` concluding `failure`, `timed_out` or
`startup_failure`; a cancelled, skipped or neutral run decides nothing. Only those four hold merging, because a hold
bites only through a required check: a pull request that is up to date with a `main` broken elsewhere still passes
everything required. Every workflow on `main` alerts.

**`main` is red until it is fixed.** Every scoped workflow diffed a push to `main` from `before`. The revision App
commits to `main` after most merges, with docs only, so that run skipped every job and concluded `success` a minute
after a red one: `main` looked green, and would have released the hold. On `main`, `np_resolve_base` now takes the
nearest earlier head whose run of the same workflow succeeded. When the run at `before` succeeded that is `before`, and
nothing changes. When it failed, the diff reaches back past it, the failing job runs again on every push, and `main`
stays red until a run passes. It is §6.15.2's induction applied to `main`.

**The email.** On each run that finishes on `main` (a push or a schedule), `--alert` compares it with the previous
decisive run of the same workflow. Green to red sends `[NEURONE MAIN RED] <workflow> failed on main (<sha>)` with
`Importance: High`, `X-Priority: 1 (Highest)`, `Priority: urgent` and `X-MSMail-Priority: High`. Red to green sends
`[NEURONE MAIN GREEN] <workflow> passed on main (<sha>) - main is green` (or `- still red: …`), at normal priority.
Nothing is sent while the colour holds, so one breakage is one email. Every message also carries the header
`X-NeurOne-Main-Health: 1`. It is sent over SMTP with STARTTLS by `curl`, with the password in a netrc file rather than
on the command line. The recipient and the sending account are repository secrets, not literals, because the
repository is public.

**Why `pull_request_target`.** It runs the workflow file and the script from the default branch, with a write token,
on pull requests from forks too. With `pull_request`, both would come from the pull request, which could then post its
own `success`. The workflow never checks out or runs the pull request's code. It reads the number and head sha
through the API, which is what makes `pull_request_target` safe here. The cost: a change to the script is first used
after it merges, so its self-test runs on the pull request that changes it (`tooling-ci.yml`). **Since 2026-12-02** GitHub
blocks `pull_request_target` on a public repository unless an Actions event policy allows it; the policy that allows
it for this workflow alone, and the condition that keeps it safe, are §6.23.

#### 6.20.3 Applying it: the runbook the principal runs, not CI

1. **Merge this revision.** Nothing is required yet. The status starts appearing on pull requests, and red runs on
   `main` start trying to send email (and fail loudly until step 2 is done).
2. **The sending account.** Create a Gmail account used only for sending (it limits what a leaked password reaches),
   turn on 2-Step Verification, and create an app password (Google Account → Security → App passwords). In the
   repository, Settings → Secrets and variables → Actions → New repository secret, add:
   `NP_ALERT_SMTP_USER` (the sending address), `NP_ALERT_SMTP_PASSWORD` (the app password), `NP_ALERT_TO` (the
   owner's address). `NP_ALERT_SMTP_URL` is optional; unset, it is `smtp://smtp.gmail.com:587`. Enter the app
   password as its 16 letters, without the spaces Google shows between its groups of four (§6.20.6).
3. **A mail rule.** Match the subject `[NEURONE MAIN RED]`, or the sending address. Apple Mail: Mail → Settings →
   Rules → Add Rule, *Subject contains* `[NEURONE MAIN RED]`, actions *Set Color* (red), *Mark as Flagged*,
   *Play Sound*, *Send Notification*. A rule runs only on a Mac with Mail open; on an iPhone, add the sending address
   as a VIP and turn on VIP notifications. Gmail ignores the priority headers; a filter on the subject (star, mark
   important, label) does the same there. Run *Main health* by hand (Actions → Run workflow) to post the status on
   open pull requests; sending a test email waits for a real change of colour on `main`.
4. **The ruleset.** In `Safety` → *Require status checks to pass*, add `main is green, or this PR is up to date with
   main` (source: GitHub Actions), and untick *Require branches to be up to date before merging*. Save.
5. **Record it.** Run `bun scripts/check-main-ruleset.ts --live`. Expect `L5: strict_required_status_checks_policy is
   false, expected true`, and nothing else; an `L3` on the new context would mean GitHub attributes the posted
   status to another source. Then a pull request sets `status_checks.strict` to `false` in `ci/main-ruleset.json`.
   `--live` then prints `OK`.
6. **Observe** the first red run on `main`: one email, the status turning to `failure` on pull requests behind `main`,
   and back to `success` everywhere when `main` is green.

#### 6.20.4 What it does not do

1. **The hold starts when the red run finishes, not when the breaking merge lands.** A pull request merged in that
   window (minutes) is not held. It is the window `strict: false` always had.
2. **A red workflow that holds no required context alerts and holds nothing.** Fixing it is on the owner, prompted by
   the email.
3. **`build-all.yml` alerts and holds nothing.** It runs weekly, so a hold on it would last until it was re-run by
   hand after the fix.
4. **Rule N of `check-revision-fragments.ts` no longer re-runs when another pull request lands first**
   (`docs/revisions/README.md`). Two pull requests that edit the same open item can both merge; the second's hunk
   then fails in `assign-revisions.yml` on `main`, which alerts, and the fix is by hand.
5. ~~**That GitHub attributes a status posted with `GITHUB_TOKEN` to the GitHub Actions App (`integration_id` 15368)**
   was not confirmed by the session that wrote this. Step 5's `--live` shows it.~~ Confirmed by step 5 (§6.20.5).
6. **No email is sent before step 2.** The `alert` job fails instead, which GitHub reports to the person whose action
   started the run.

#### 6.20.5 Applied (2026-11-22)

| Step | Result |
|---|---|
| 1. Merge | #1008 merged |
| 4. Ruleset | The principal added `main is green, or this PR is up to date with main` to the required status checks and unticked *Require branches to be up to date before merging* |
| 5. `--live` | One violation, `L5: strict_required_status_checks_policy is false, expected true`. **No `L2`**, so GitHub requires the new status, and **no `L3`**, so GitHub binds it to the App the other contexts are bound to: the status posted with `GITHUB_TOKEN` is attributed to GitHub Actions, which closes §6.20.4 item 5. This revision sets `status_checks.strict` to `false` in `ci/main-ruleset.json`, so the next run is expected to print `OK` |
| 2. The sending account | **Done (the principal, reported 2026-11-25):** the mail secrets are set on the repository. ~~The sending account's secrets and the mail rule are the principal's, outside the repository~~ |
| 3. A mail rule | **Done (the principal, reported 2026-11-25):** a rule in Apple Mail and the iPhone set-up (the sending address as a VIP, or the equivalent). ~~The mail rule is the principal's, outside the repository, and is not reported~~ |
| 6. Observe | The first red run on `main` (one email, the status turning `failure` on pull requests behind `main`) is not yet observed. **2026-12-21:** no email has been sent; every attempt failed with `Login denied` (§6.20.6) |

#### 6.20.6 No alert was ever sent: the SMTP login was refused (2026-11-25 to 2026-12-21)

**What the runs show.** Every `alert` job that found a change of colour, 49 of them from the first on 2026-11-25
(run 45637437824, `[NEURONE MAIN RED] Android CI (Gradle) failed on main`) to 2026-12-21 (run 50919669462), failed
with `curl: (67) Login denied`: the server answered the SMTP login with a refusal. [TLS](GLOSSARY.md#tls) had been negotiated (`--ssl-reqd`
passed) and the secrets were set (unset, the job fails with "not all set" instead). No run's log holds `sent:`; the
183 runs between #1008 and 2026-11-25 found no change of colour. So no alert email has been sent since §6.20 was
applied, and step 6 of §6.20.3 has never been observable.

**The likely cause.** `main-health.ts` wrote the login to a netrc file as `machine <host> login <user> password
<pass>`, unquoted. curl splits a netrc line at whitespace, and Google shows an app password as four groups of four
letters with spaces between them. Measured with curl 8.5.0, the version on `ubuntu-latest`, against a local server
that prints the credentials it receives: the unquoted line `password abcd efgh ijkl mnop` sends `abcd`; the quoted
line sends `abcd efgh ijkl mnop`. The secret cannot be read back, so whether it holds spaces is not known. A wrong
address in `NP_ALERT_SMTP_USER`, an app password revoked (Google revokes them when the account password changes or
2-Step Verification is turned off), or the account password in place of an app password would fail the same way.

**What this revision changes.** `main-health.ts` writes each netrc token quoted, with `\` and `"` escaped and tab,
carriage return and newline written as escapes (`netrcLine`, `netrcToken`; curl reads quoted tokens from 7.84). A
password with spaces now reaches the server as stored, and a newline in a secret can no longer start a second netrc
entry. Three self-test cases hold the format, and a round trip through curl 8.5.0 delivered `abcd efgh ijkl mnop`,
a password holding `"`, `\` and a tab, and a plain 16-letter password unchanged. Step 2 of §6.20.3 now says to enter
the app password without its spaces, so the fix does not depend on Gmail accepting them.

**Still open.** Whether this was the cause is shown only by the next change of colour on `main`, because the
`alert` job runs only on one: a run that ends `sent:` closes it. If it still ends `Login denied`, the principal
re-creates the app password and enters it again in `NP_ALERT_SMTP_PASSWORD` (step 2), and checks that
`NP_ALERT_SMTP_USER` is the full sending address.

### 6.21 The five ruleset questions are answered (2026-11-24, `OI-SWCI-54`)

**The principal answered all five questions of `docs/human-input/oi-swci-54-main-ruleset.md` on 2026-11-24.**
He gave an option for each and no separate reason, so the reason recorded here is the one the brief gives in its §3.

| # | Answer | Reason (the brief's §3) | Reopens if |
|---|--------|-------------------------|------------|
| Q1 | **B**: keep the revision App's bypass in mode `always`, and audit what it pushed | Keeps the 2026-11-02 decision (`docs/human-input/np-qms-dc-001-revision-assignment.md`, option A) and makes its one side effect visible. Detection after the fact, not prevention | the audit finds a push outside `docs/`, or the App is given any other duty |
| Q2 | **As recommended: B, set P**: add `SHDR Schema Privacy Gate`, `Warranty No-Join Privacy Gate` and `reporting paths cannot leak a sensitive predicate (§5.1)` | Each is a locked-rule gate for CLAUDE.md §5 and already reports on every pull request. The third was required on 2026-11-21 (§6.18); this completes the set | one of the three becomes unreliable, or a job name has to change (§6.13.3) |
| Q3 | **A**: keep `require_extra_approval_for_unattributed_changes: true` | Pull requests merge under it with no approval (#833 on 2026-11-11 is one), so it does not block the owner's own pull requests | a pull request from a fork or with unattributed commits is blocked or let through unexpectedly (not yet observed) |
| Q4 | **A**: keep the `copilot_code_review` rule | It asks for a review and requires nothing | the review becomes noise or a cost |
| Q5 | **A**: leave `strict_required_status_checks_policy` `false` | The same answer as 2026-11-22 (§6.20). **The merge hold of §6.20 stays**: it is the status `main is green, or this PR is up to date with main`, not the strict flag, and this answer does not remove it | `main` goes red again and the hold is not enough |

#### 6.21.1 What this revision changes

| Where | Change |
|---|---|
| `ci/required-checks.txt` | Adds `SHDR Schema Privacy Gate` and `Warranty No-Join Privacy Gate` (Q2) |
| `shdr-schema-ci.yml`, `warranty-nojoin-ci.yml` | The in-file required-context warning on each job. A `merge_group:` trigger, and `merge_group.base_sha` as the base in the `changes` job, as `simulator-ci.yml` has: a required context in a workflow with no `merge_group:` trigger never reports on the queue's commit (§6.19). Correspondence C of `check-ci-scope.ts` fails a tree that has one half of any of these |
| `main-health.yml` | The two workflows join `NP_GATE_WORKFLOWS`, so a red run of either on `main` holds merging (§6.20). Their names were already in the `workflow_run` list. Correspondence F fails a tree where a workflow that holds a required context is not in the list |
| `scripts/check-main-pushes.ts` (new) | The audit for Q1: §6.21.3 |
| `build-all.yml` | Job `main-pushes-audit`, weekly with the rest of the file, read-only, never a required context (`OI-SWCI-23`) |
| `tooling-ci.yml` | Two steps in the job that runs `check-main-ruleset.ts`: the audit's self-test, and its offline mode |
| `ci/main-ruleset.json` | `_observed`: the App bypass mode, the unattributed-changes parameter and the Copilot rule are now decided by a record |

Q3, Q4 and Q5 change no setting. Q1 changes no setting. Only Q2 has a settings half.

#### 6.21.2 Why requiring the two gates is safe

- **They report on every pull request.** Both workflows run on `pull_request` with no `paths:`, and both have the §6.7 `changes` shape: a pull request out of scope reports the job as `skipped`, which does not block (§6.7.5), and an unknown scope runs it. `check-ci-scope.ts` correspondence C passes on this tree, which covers the trigger, the absent `paths:`, the absent `strategy:`, the `merge_group:` trigger and the marker comment.
- **The names carry no count, revision or matrix** (`--contexts` listed both as eligible on 2026-11-11, §6.17).
- **What is not measured here:** the time either job takes. The SHDR gate starts a PostgreSQL service container.
- **What a red run now does:** blocks the pull request that causes it, and when it is red on `main` it holds merging through the §6.20 status.

#### 6.21.3 The audit of the App's pushes (Q1, option B)

The App bypasses in mode `always` and a bypass cannot be limited to a path. The audit is the detection of the limit it was granted for: it commits what `assign-revisions.yml` stages. **That was `docs/` only when the audit was built, and was out of date:** the workflow stages `git add -A docs CLAUDE.md`, because a fragment's `## CLAUDE.md` section sets CLAUDE.md's revision line. The principal decided on 2026-11-26 to allow `CLAUDE.md` beside `docs/` (§6.21.6).

`bun scripts/check-main-pushes.ts --live` reads the commits on `main` from the last 14 days, two periods of the weekly schedule, so one missed run leaves nothing unaudited. A commit passes if GitHub names a merged pull request for it (`GET /commits/SHA/pulls`). A commit with none passes only if every path it touches, a rename's old path included, is `docs`, `CLAUDE.md` or under `docs/` (the `allowed_paths` of the App's entry in `ci/main-ruleset.json`, §6.21.6). Committer names are not used: whoever pushes sets them. A failed API call exits 2 and audits nothing, and a commit with no merged pull request whose file list was not read is a violation.

Its offline mode, run on every pull request that touches `ci/` or a workflow, fails if `ci/main-ruleset.json` lets an App bypass in mode `always` and `build-all.yml` no longer runs `--live` or has no `schedule:`, or the bypass declares no `allowed_paths`, or they differ from the paths the App's workflow stages with `git add -A` (§6.21.6). Without that, deleting the job would leave the bypass with no detection and nothing red.

**Falsified.** The self-test has 20 cases. Five single mutations of the script each fail at least one: the `docs/` boundary written as a string prefix, a rename's old path ignored, any associated pull request counted as a merge, a missing file list let through, and the window arithmetic. Deleting the `--live` step from `build-all.yml` fails the offline mode.

**What it does not do.** It does not prevent a push; that is option C of the brief, not chosen. It reads 14 days, not all history. A rebase-merged pull request's earlier commits are reported as pushes if GitHub does not list the pull request for them. The report is wrong in the safe direction. Its first run on GitHub crashed on a defect in the script (§6.21.5); its first result is in §6.21.5 too.

#### 6.21.4 Applying it: the runbook the principal runs, not CI

Tree first, as `docs/human-input/oi-swci-54-main-ruleset.md` §5 orders for an added context.

1. Merge the pull request carrying this revision.
2. Confirm on an open pull request that `SHDR Schema Privacy Gate` and `Warranty No-Join Privacy Gate` report (`success`, or `skipped` when out of scope).
3. https://github.com/stevehickman/NeuroPulse/settings/rules → **Safety** → *Require status checks to pass* → **Add checks**: each of the two names exactly as written, source **GitHub Actions** → **Save changes**. Leave the other contexts and the strict flag as they are.
4. From a checkout of `main`: `bun scripts/check-main-ruleset.ts --live --require-bypass` prints `OK`.
5. Run *Build All / Test All* by hand and read `main-pushes-audit`.

**Rollback.** Remove the two contexts from the ruleset. Then, in one pull request, remove their lines from `ci/required-checks.txt`, their warnings, and their names from `NP_GATE_WORKFLOWS`.

~~**Still open under `OI-SWCI-54`:** steps 3 to 5 above, whether `Integration 5585393` is the App `RevNumberFixer` (the brief's §4 asked; no answer was given), and the first run of the `main-ruleset-live` job on GitHub.~~ **Superseded by §6.21.5.**

#### 6.21.5 Applied, and the App id confirmed (2026-11-25)

| Step | Result |
|---|---|
| 1. Merge | #1050 merged on 2026-11-25 |
| 2. The contexts report | On #1050 both reported `success` |
| 3. Ruleset | In force when read. `check-main-ruleset.ts --live` found no `L1` (nothing GitHub requires that the manifest lacks) and no `L2` (nothing in the manifest that GitHub does not require), so GitHub requires both contexts. Who applied it, and when, is not recorded: only that it was in force on 2026-11-25 |
| 4. `--live` | `bun scripts/check-main-ruleset.ts --live --require-bypass` printed `OK` on 2026-11-25, run from `main` at `fb9137f`: "GitHub requires the 14 manifest contexts on main, and the ruleset matches `ci/main-ruleset.json`". The token could see the bypass list, so the bypass entries were compared too |
| 5. The audit | **First run failed, on a defect in the script (2026-11-25).** The principal ran *Build All / Test All* by hand: `main-pushes-audit` stopped with `TypeError: null is not an object (evaluating 'p.startsWith')` in `outsideDocs`. `live()` asks `gh` for `{filename, previous_filename}`, and `jq` writes `previous_filename: null` for every file that was not renamed; `outsideDocs` skipped only an absent key. No commit was judged: the crash came before any verdict. Fixed by treating `null` as absent, with two self-test cases in the shape `gh` returns (both fail on the old code, with the same `TypeError`). The audit's result was then read from a session against the real API, with the fixed script, on 2026-11-25 (it takes about 3.75 minutes): **3 violations**, `eebd299`, `3dcb09e` and `f732cd3`, each `Assign revisions for: …`, committer `RevNumberFixer[bot]`, each touching `CLAUDE.md`. They are the App's own commits (its revision line), so the allowance of `docs/` only no longer matches what `assign-revisions.yml` stages (below). **Not yet read as the job on GitHub.** ~~Not yet read: `main-pushes-audit` has not run on GitHub as far as this record knows~~ |

**The App id.** The principal confirmed on 2026-11-25 that `Integration 5585393` is the App `RevNumberFixer`. `ci/main-ruleset.json` and the brief (`docs/human-input/oi-swci-54-main-ruleset.md`) say so now, which settles the second item §6.17 listed as not established.

**What the audit found.** `assign-revisions.yml` stages `docs` and `CLAUDE.md`. CLAUDE.md is the always-loaded file of locked decisions; the App writes only its `**Revision:**` line, its history entry and its DHF row there, but no setting limits it to that. Q1 B (§6.21) was answered on the premise that the App touches `docs/` only. **Decided 2026-11-26: allow `CLAUDE.md` beside `docs/` (§6.21.6).**

**First runs as jobs on GitHub (2026-11-26).** The principal ran *Build All / Test All* by hand after #1077 merged: all 6 jobs passed, `main-pushes-audit` and `main-ruleset-live` among them. `main-pushes-audit` printed `check-main-pushes: OK — every commit on main in the last 14 days arrived by a merged pull request or touches only CLAUDE.md, docs`, so the 3 commits §6.21.5 found are allowed now (§6.21.6) and the job's own token can read the commits and their files. **`main-ruleset-live` cannot see the bypass list.** Its log says the bypass list is not visible to the job's token (the principal read it, 2026-11-26), so the weekly job compares the contexts and rule types and not the bypass entries. A bypass actor added in GitHub's settings would not turn it red. `--require-bypass` is not added to the job: it would fail every run until the job has a token that can read the bypass list, and which token that is is a security decision, not made. The bypass entries were last compared by hand on 2026-11-25 (step 4 above); running `bun scripts/check-main-ruleset.ts --live --require-bypass` as a person who can see them repeats that.

**Still open under `OI-SWCI-54`:** a token for `main-ruleset-live` that can read the bypass list, so the weekly job can compare it. Not decided; until then the comparison is the manual one above.

#### 6.21.6 `CLAUDE.md` is allowed beside `docs/` (2026-11-26)

**Decided (the principal, 2026-11-26):** the audit allows `CLAUDE.md` beside `docs/`. The three commits §6.21.5 found are the App doing what `assign-revisions.yml` is for, and are not findings. The other option, `docs/` only with every CLAUDE.md revision commit a finding, would have made the weekly run red after every revision that touches CLAUDE.md.

**How.** The allowance is `allowed_paths` on the App's bypass entry in `ci/main-ruleset.json`: `["docs", "CLAUDE.md"]`. A path is allowed when it equals an entry or lies under it, so `CLAUDE.mdx`, `app/CLAUDE.md` and `docs-extra/x.md` are not. The audit (`--live`, `--from`) reads the allowance from that entry and exits 2 if there is none.

**Agreement with the workflow.** The offline mode, run on every pull request that touches `ci/` or a workflow, parses the `git add -A` lines of `assign-revisions.yml` and fails if their paths differ from `allowed_paths`, in either direction. Widening what the App commits is then a visible edit to this recorded decision, and a change to one file alone is red. A comment above the `git add` line says so.

**Falsified.** The self-test has 40 cases. Mutations made: a `.github/workflows/assign-revisions.yml` that stages `ci` as well fails the offline mode with both sets named; the path boundary written as a string prefix is caught by `CLAUDE.mdx` and `docs-extra`.

**Not changed:** the ruleset, the App's bypass mode, and the window. This is still detection, not prevention.

### 6.22 A workflow runs only when a file it reads has changed (2026-12-02, PR #1185)

**The rule (requested 2026-12-02, after PR #1185):** a workflow runs only if a file it uses changed, and that holds
for every file. It cuts both ways. A file the workflow does not read must not start it, and a file it does read
must. This section applies the rule to the diff base (§6.22.2, §6.22.3), to the shape of a relevance list (§6.22.4)
and to the lists themselves (§6.22.5), and keeps the lists current by comparing them each week with what the jobs
read (§6.22.9). §6.22.7 lists what still breaks the rule.

#### 6.22.1 Why: PR #1185

PR #1185 changed three files, all under `docs/human-input/` and `docs/revisions/pending/`. Its run on head
`f14e8a2` built the desktop installers (`Desktop package (macOS, Windows)`, macOS arm64 and Windows x64), the
Android and Kotlin iOS apps, both firmware images, the simulator and the web app. None of those workflows'
relevance lists names a file the pull request changed.

The cause was §6.15.3 item 3. Each `changes` job diffed from the branch's last green head, `94909ad`, and the
branch had merged `main` since. The Relevance log of `desktop-package.yml` reads *"diffing from last green head
94909ad… (merge base d9a7e8f…)"* and lists 54 in-scope files, every one of them `main`'s: `app/NeurOneUI/`,
`common/core/`, `common/npps-core/`, `common/npps/`, `locales/` and four user documents. Item 3 calls that rebuild
wanted "because the combined tree is new". For #1185 it was not: the pull request touched nothing in any of those
scopes, so its in-scope tree was byte-identical to `main` at `d9a7e8f`.

Reading the lists against what the builds read then found the second half of the rule broken too: the
desktop list named iOS sources and test files that packaging never reads, and left out `protocols/predefined/**`,
which `:core` bundles into every app, and `scripts/sync-locales.ts`, which `:shared` runs (§6.22.5).

#### 6.22.2 The branch's own files

On a `pull_request` run, a job is in scope only when **both** lists have a file in its relevance list:

1. the changed list, from the base `np_resolve_base` gives (a green head, else the merge base), as before;
2. the branch's own files, from the merge base to the head (`ci-changed-scope.sh --branch-files`).

Every other event passes the changed list as the second list too, so the answer is the one it was. That is
deliberate for a push to `main`: §6.20's rule is that a red run's files stay in scope until a run passes, and
filtering by the push's own diff would let the revision App's docs-only commit report green over a red `main`
again. A merge group's base is its merge base, so its two lists are the same list.

**Why it is sound.** A pull request whose own diff touches nothing in a list cannot change any of those files on
`main`: a merge takes `main`'s side of every file the branch left alone. Its in-scope tree is the merge base's, a
`main` commit that `main`'s push run tests, and a red `main` holds merging (§6.20). If the branch does touch the
scope, the combined tree is new and item 3 holds as it was: everything changed since the green head is in scope,
`main`'s files included, even when the branch's own files have not changed since its green run.

**A first run is unchanged.** With no green head the base is the merge base and the two lists are the same.

#### 6.22.3 The green base is compared by content, not ancestry

`np_last_green_base` required a candidate to be an ancestor of the head (§6.15.2). After a rebase or a force-push
none is, so the run fell back to the merge base and rebuilt everything the pull request touches, though no file a
job reads had changed. §6.18.4 recorded that consequence for an update by rebase.

Now any commit a successful run of the workflow verified on the branch is a candidate, and the nearest is the one
whose tree differs from the head's in the fewest files. **Why it is sound:** `git diff <green> <head>` lists every
file whose content differs between the two trees, whatever history joins them, so a file it does not list is byte
for byte one a passing run had. The ancestry rule was the induction's way of knowing which files a run had seen;
a content diff states it directly. A force-push back to an older commit is the same case, and §6.15.2's refusal of
a descendant goes with it. Two refusals stay: a commit not in the clone (nothing to diff), and the head itself (a
re-run asks for a build). Runs are still matched on the head repository, and a merge group never takes a green base.

#### 6.22.4 Exclusions in a relevance list

A list entry may start with `!` to exclude. A file is in scope when a plain entry matches it and no `!` entry does,
whatever the order; what follows the `!` is one of the two shapes of §6.7. `app/NeurOneUI/**` with
`!app/NeurOneUI/iosApp/**` is every file under `app/NeurOneUI` except the Xcode project. A new directory is then
in scope by default, which is the safe direction; listing subdirectories instead would let one added later fall
out of scope. A list of exclusions only, a bare `!`, and an exclusion of an unsupported shape are errors (exit 2),
as an empty list is. `check-ci-scope.ts` treats an exclusion that removes any part of a build-graph module or a
gate's `CI-Scan-Paths` as not covering it (correspondences A, B and D).

#### 6.22.5 The lists are what the workflows read

| Workflow | Read but not listed (added) | Listed but not read (excluded) | How it was established |
|---|---|---|---|
| `desktop-package.yml` | `protocols/predefined/**` (`:core` bundles it), `scripts/sync-locales.ts` (`:shared`'s `syncLocales`), `hardware/np_socket_map_v1.json` (npps-core's `build.rs`), `common/npps-ffi/Cargo.toml` (a workspace member's manifest, which cargo reads), the build scripts of every project `settings.gradle.kts` includes | iOS and wasm source sets, every test source set, the crates' `tests/`, `app/NeurOneUI/web/src`, `common/npps/bounds.json`, the two module READMEs | read from the Gradle and cargo build files |
| `android-ci.yml` | `common/testdata/**` (`:core`'s jvmTest resources and goldens), `firmware/common/include/np_spi_wire_types.h` and `firmware/hub_control/include/np_hub_types.h` (opened by [JVM](GLOSSARY.md#jvm) tests), `hardware/np_socket_map_v1.json`, `scripts/build-npps-wasm.sh` | iOS source sets, `iosApp`, the Gradle wrapper (setup-gradle installs the pinned Gradle), the crates' `tests/`, npps-ffi's C header, the READMEs | read from the build files and the paths the tests open |
| `kotlin-ios-ci.yml` | `common/testdata/**`, `npps/fixtures/**` (`:core`'s commonTest goldens), `hardware/np_socket_map_v1.json`, the Gradle wrapper (iosApp's pre-build script runs `./gradlew`) | JVM and wasm source sets, `:desktop` and `:web` sources, `:shared`'s desktopTest, the `:app` module but its build script, `btle-jni` and `npps-jni` but their manifests | read from the build files and `iosApp/project.yml` |
| `fleet-infra-ci.yml` | `hardware/np_socket_map_v1.json` | `common/npps-core/tests/**`, its README, `common/npps/bounds.json` | `infra/fleet/gateway/Cargo.toml` (a path dependency) |
| `web-ci.yml` | `hardware/np_socket_map_v1.json` and `hardware/np_helmet_surface.json` and the generated firmware layouts (`sync-socket-map.ts`), four firmware headers (opened by `cargo test --workspace`), the four Compose editors and `npps-resolve-golden.json` (`appBounds.test.ts` and a golden test), the two golden generators, the vendored simulator runtime bundle (`build-simulator-runtime.ts --check`), the root `package.json` | `common/**` narrowed to the parts read: `common/core`, `cloudauth` and `cloudstore` (Kotlin, never read but for the generated files listed by name), `osv-scanner.toml`; `ConsentModels.kt` (named in the list, only mentioned in two scripts' comments); `app/web/package-lock.json` (bun reads `bun.lock`); `locales/_metadata.json`; two READMEs | traced, as `simulator-ci.yml` (343 files); `tsc` walks the whole `common/` tree for `.ts` files, so a TypeScript file added to a new `common/` directory would be read and is not in scope. Two probe assertions added |
| `simulator-ci.yml` | `common/npps/**` and `hardware/np_socket_map_v1.json` (npps-core's `build.rs` and `include_str!`), `common/npps-jni/Cargo.toml` and `common/btle-jni/Cargo.toml` (workspace manifests), `common/testdata/**` (the bridge tests read the three goldens), the root `package.json` (node reads it for module semantics) | `simulator/HOWTO.md`, `simulator/src/**` and the vendored `npps-runtime.js` (built and checked by `web-ci.yml`, not read here), two files under `simulator/server`, the crates' `tests/`, npps-ffi's C header, `common/npps/bounds.json`. `firmware/**` stays whole: `check-sim-host-only.ts` lists the whole tree | traced: the job's steps run under `strace -f`, every tracked file opened recorded (602 files); the build-script inputs cargo did not re-read on a cached build come from the script |

**The socket map was missing from every list.** `common/npps-core/build.rs` reads `hardware/np_socket_map_v1.json`
into the core every app and the fleet gateway build, and no relevance list named it.

#### 6.22.6 What this revision changes

| Where | Change |
|---|---|
| `scripts/ci-changed-scope.sh` | `--branch-files`; `--relevant` takes an optional third file (§6.22.2). `np_last_green_base` picks by content (§6.22.3). `!` exclusions in `np_match` and `--check-tree` (§6.22.4). The `CI-*` header fields move to the top of the file, because `check-ci-scope.ts` reads only the first 80 lines |
| The 12 workflows that call `--resolve-base` | The `Changed files` step writes `branch.txt` and prints it; the Relevance step passes it to `--relevant` |
| `desktop-package.yml`, `android-ci.yml`, `kotlin-ios-ci.yml`, `fleet-infra-ci.yml`, `web-ci.yml`, `simulator-ci.yml` | Relevance lists rewritten as §6.22.5 |
| `scripts/check-ci-scope.ts` | Accepts `!` entries and the three-file `--relevant` binding; an exclusion that removes part of a target fails coverage |

No job name or required context changes, and the `!= 'false'` fail-safe is unchanged: an unknown base still runs
every job. `codeql.yml` diffs from the merge base only and is not changed (§6.22.7).

#### 6.22.7 What still breaks the rule

1. **The Relevance job itself runs on every pull request**, about 15 s on `ubuntu-latest`. It has to: a workflow
   that does not run reports no check, and a required check that never reports blocks the pull request (§6.7.1).
2. **Lists are written by hand and checked weekly, not on every change.** §6.22.9 compares each list with what its
   jobs read on a traced run each week, so a list that starts to miss an input or keeps one the build dropped is
   caught within a week, not on the pull request that caused it. The jobs that run on macOS or Windows
   (`desktop-package.yml`, `kotlin-ios-ci.yml`) are not traced, so their lists are still checked by hand only.
   `OI-SWCI-56`.
3. **The other lists were not re-derived.** `firmware-cross-build.yml` and `safety-mcu-ci.yml` are held to the
   CMake build graph by correspondence A, and the tooling, PostHog, SHDR and warranty lists to each gate's
   `CI-Scan-Paths` by correspondence B. Both are lower bounds: they catch a missing input, not an extra one.
4. **Four workflows run on a timer or without scoping, by earlier decisions.** `codeql.yml` is not scoped on a push
   to `main` or on its weekly schedule, and on a pull request it diffs from the merge base, not a green head
   (§5.6, §6.15.3 item 4, decided 2026-11-21). `dependency-scan.yml` keeps its `paths:` filter, which GitHub applies
   to the whole pull request (§6.15.3 item 5, decided 2026-11-21). `build-all.yml` builds everything weekly, and
   `crate-release-watch.yml` checks crates.io weekly. Each of the scheduled runs reads an input from outside the
   repository (CodeQL's queries, the [OSV](GLOSSARY.md#osv) database, the runner image, a crate registry). **The principal decided on
   2026-12-02 that all four stay as they are, as exceptions to this rule.** `codeql.yml` is therefore not traced by
   §6.22.9 either, and gains no `workflow_dispatch`.

#### 6.22.8 Tests

`ci-changed-scope.sh --self-test` gains, on the existing merge-from-`main` fixture (#1185's shape: the branch edits
a doc, was green, then merged a `main` that had edited a script): four `--branch-files` cases, one per event; four
`--relevant` cases (`main`'s file alone with the branch list is `false`, the regression; the same without it is
`true`; a list covering both is `true`, the combined tree; the branch's own file already built green is `false`);
content-based green bases (a commit with the head's tree and no shared history is chosen; a rebased commit beats an
older ancestor; a force-push back is diffed against the newer green head); and six exclusion cases (exclusion in
either order, a sibling with the same prefix not excluded, and the three malformed lists). `check-ci-scope.ts
--self-test` gains three (an exclusion outside every built module passes, one inside a built module is caught, a
malformed one is a hard error). **Falsified:** dropping the branch-list condition, diffing the branch files from
the base, ignoring exclusions in the matcher, and ignoring them in `listCovers` each fail at least one case.

**Replayed on #1185.** With head `f14e8a2`, green head `94909ad` and merge base `d9a7e8f` fetched, the changed
list and the branch list were computed as the jobs compute them. For `desktop-package`, `android-ci`,
`kotlin-ios-ci`, `firmware-cross-build`, `safety-mcu-ci`, `simulator-ci` and `web-ci`, `--relevant` was `true`
with two files and is `false` with three.

**Not yet observed on GitHub.** This revision's own pull request edits `scripts/ci-changed-scope.sh` and every
workflow above, which are in their own relevance lists (§6.15.3 item 6), so its runs are full runs and show
nothing about the new rule. The first pull request that merges `main` after a green run and touches no scope is
the observation; the first update by rebase is the observation for §6.22.3. **The Kotlin lists were not traced:**
no Android SDK or macOS runner is available to the session that wrote this, so a file a Gradle task reads that the
build files do not name would be missed. The first run after a change outside the list that should have built is
how that shows.

#### 6.22.9 The lists are checked against what the jobs read (2026-12-02)

**Decided by the principal on 2026-12-02:** a CI check keeps the relevance lists current (`OI-SWCI-56` part 1). A
hand derivation is right on the day it is made, and §6.22.5's became wrong the first time a build read a new file.
The check compares each list with the files its jobs actually open, both ways.

**How the reads are observed.** Every workflow with a relevance list, except the three below, takes a boolean
`trace_reads` input on `workflow_dispatch`. With it set, every job that checks the repository out runs
`.github/actions/trace-reads` as the step right after the checkout. The action starts a watcher
(`watch.py`, Python standard library) that puts an inotify watch on every directory holding a tracked file and
records each file closed without having been written (`IN_CLOSE_NOWRITE`). The kernel raises that event whichever
process opened the file: a compiler, Gradle hashing its inputs, a container through a bind mount, a read through
io_uring, or the runner loading a local action. A file opened for writing is not a read. Before it watches
anything, the action waits into the next second and runs `git update-index --refresh` once. A fresh checkout is
racily clean (its files carry the index's second), so the first git command that refreshes the whole index
rehashes every tracked file. `git diff -- <path>` does that whenever a step has rewritten a tracked file with the
same content, and on the first traced web-ci run (2026-12-03) its golden check read all 2085 tracked files that way.
After the refresh git rehashes only the files a step rewrites. The action's post step
stops the watcher and prints the tracked files read into the job's log. The workflow's last job,
`relevance-reads`, runs only under the same input, needs every other job, reads the logs back through the API
(`actions: read`, with `gh api --allow-escape-sequences`, because a job log carries the build tools' colour codes,
which the script strips) and runs `scripts/check-relevance-reads.ts`. inotify was chosen over `strace`, which §6.22.5
used: `strace` misses a read made through io_uring and a read inside a container, and stopping on every system
call slows a Gradle build several times over.

**The two findings:**

| Finding | Means | Judged |
|---|---|---|
| Read, not listed | A traced job read a tracked file that a list gating it does not match. A change to that file would not start the job, so it goes untested | For every traced job, whatever its result |
| Listed, not read | A list matches a tracked file that no job gated on it read. A change to that file starts jobs it cannot affect | Only for a list whose every gated job succeeded with a complete trace. A job that failed, was skipped, ran on macOS or Windows, overflowed the event queue or lost a watched directory may have read more |

Exempt: the workflow file and `scripts/ci-changed-scope.sh`, which GitHub and the untraced Relevance job read
(every list must still name them, §6.7 and correspondence D); and `.github/actions/trace-reads/**`, which runs
only on a traced run. A list entry with the comment `# not-read: <reason>` is exempt from *listed, not read* for
the files it matches, for a file that matters to a job without being opened. A comment line in a list,
`# copied: <pattern> (checked by <workflow>/<job>): <reason>`, exempts the files it matches from *read, not listed*,
for a file a job reads only to copy it unchanged into what it builds (§6.22.10). Each reason is printed on every run.

**When it runs.** `build-all.yml`, already weekly (§6.22.7 item 4), has a job `relevance-traces` that dispatches
each traced workflow on `main` with `trace_reads` set (its `NP_TRACE_WORKFLOWS` list). A red traced run sends
`main-health.yml`'s email (§6.20) and holds no merge, because the hold reads push runs only. A traced dispatch
has its own concurrency group (`…-trace`), so it never cancels a pending push run on `main` and is never cancelled
by one. On every other run the tracer step and the `relevance-reads` job are skipped by their `if:`.

**What a pull request checks.** The wiring, offline, in tooling-ci's `ci-scope` job: `bun
scripts/check-relevance-reads.ts` with no arguments fails if any workflow file is not valid YAML (Bun's parser
decides; every other check reads workflows line by line, and on PR #1210 a tracer step inserted inside a checkout's
`with:` passed them all while GitHub could not load `tooling-ci.yml`, ran none of its jobs and reported a failed push
run named by its path), or if a workflow with a relevance list lacks the input,
leaves a job that checks out untraced, traces in the wrong place or on every run, has no `relevance-reads` job
needing every other job, shares the concurrency group of untraced runs, or is missing from `NP_TRACE_WORKFLOWS`
(or that list names one that is not traced).

**Not traced, and why** (named in the script, each with its reason):

| Workflow | Why |
|---|---|
| `codeql.yml` | A decided exception (§6.22.7 item 4): it stays as it is, with no `workflow_dispatch` |
| `desktop-package.yml` | Its package job runs only on macOS and Windows, which inotify cannot watch |
| `kotlin-ios-ci.yml` | Its compile job runs only on macOS |

The second and third exemptions lapse on their own: the wiring check fails the day either workflow gains a job on
an Ubuntu runner. Tracing them would need `fs_usage` on macOS and an equivalent on Windows (`OI-SWCI-56`).

**Limits.** A file that a step reads only from git's object store (`git show HEAD:path`) is not seen. A tool that
skips a fresh input by its timestamp without opening it would hide it; no traced job restores a build-output
cache, and Gradle's build cache still hashes every input. The traced run is on `main` at one commit, so a step
that runs only on a pull request is not observed, and a file only it reads shows as *listed, not read* until it
carries `# not-read:`.

**Tests.** `check-relevance-reads.ts --self-test` had 28 cases after the fixes of 2026-12-03 (36 since §6.22.10): fifteen on the comparison (a clean run passes with
every exemption in play and judges both its lists; a read outside the list, a read the list excludes with `!`, an unread listed file and an
entry with no reader are each found; an untracked read is ignored; a failed, untraced or overflowed job leaves its
list unjudged; a lost directory is skipped; a second matrix leg does not hide an unread file; a run with no
complete trace fails; log lines parse with timestamps, carriage returns and spaces; colour codes do not hide a
record), eleven on the wiring (correct
wiring passes, each rule above broken once including #1210's unparseable file, and the no-Linux exemption lapses), and two that run the real tracer on a scratch repository whose
index shares its files' second: a file read by the script and one read by a child are recorded, and a written file
and an untracked one are not; and `git diff -- <path>` after a same-content rewrite records that file alone
(without the refresh it records the whole repository). **Falsified:** dropping the tracer exemption, the lost-directory skip, the `not-read`
exemption, the job-result condition or the position check each fail at least one case. **Dry run:** the web-ci
reads traced under `strace` for §6.22.5, converted to the log format and judged against the current list, gave
one real finding, `common/npps-ffi/include/module.modulemap`, which only the Apple build reads; `web-ci.yml` now
excludes it. **First observed on GitHub 2026-12-03,** a manual dispatch of web-ci with `trace_reads`. The comparison step
failed before judging: `gh` refuses a response holding terminal escape sequences unless told otherwise. Fetched by
hand, the job's trace was complete and held every tracked file, the racy-index refresh above. Both are fixed; the
next traced run is the first real comparison. The lists §6.22.5 did not re-derive (firmware, safety
[MCU](GLOSSARY.md#mcu), tooling, PostHog, SHDR, warranty) are lower bounds (§6.22.7 item 3) and are likely to show *listed, not read*
findings on that run.

#### 6.22.10 A file the build only copies does not start the build (2026-12-07, PR #1264)

**Why.** PR #1264 reordered the revision notes of `NP-NPPS-REF-001` and changed nothing else. It started
`android-ci.yml`'s Gradle job (about 20 minutes: the JVM, desktop and wasm tests, the debug [APK](GLOSSARY.md#apk) and the browser
bundle), `desktop-package.yml` on macOS and Windows and `kotlin-ios-ci.yml` on macOS, because each lists the user
documents: `docs/external-facing/**` and the three [controlled documents](GLOSSARY.md#controlled-document) its README links. The lists were right
under §6.22: every package carries the documents (`scripts/stage-user-docs.ts`), and even `:app:testDebugUnitTest`
merges the debug assets, which depend on `stageUserDocs`. The rule as written could not tell a file a job compiles
or tests from one it only copies.

**What a copied file can break.** The build reads a user document to copy it byte for byte into the package.
No test, compile or packaging step depends on its text. A change to one can break only the copy: a document the
README links that does not exist, or one that no longer stages under its name. That is checked in seconds on
Linux without building any package.

**The rule.** A file a job reads only to copy it unchanged into what it builds is not in that job's list. The list
carries instead a comment line, `# copied: <pattern> (checked by <workflow>/<job>): <reason>`, naming the job that
checks the copy. The traced comparison (§6.22.9) does not report a read of such a file as *read, not listed*, and
prints the reason on every run. The offline wiring check, on every pull request, fails an entry that is malformed,
whose pattern matches no tracked file, whose files also start another job in the same workflow (listed or copied,
not both), or whose named job does not exist or is not started by a change to every file the pattern matches. A
change to the script that does the copying, or to a build file, still starts every job that packages.

**What changes.**

| Where | Change |
|---|---|
| `android-ci.yml`, `kotlin-ios-ci.yml`, `desktop-package.yml` | The four user-document entries become `# copied:` lines naming `tooling-ci.yml/user-docs`. `scripts/stage-user-docs.ts` stays listed, and the steps that check the documents are inside the APK, the iOS app, the installers and the browser bundle are unchanged |
| `tooling-ci.yml` | New list `NP_SCOPE_USERDOCS` and job `user-docs`: `stage-user-docs.ts --check`, a staging run into a scratch folder, and a check that the manifest, the install guide and every controlled document the README links were staged. Five scope assertions |
| `scripts/check-relevance-reads.ts` | The `# copied:` exemption in the comparison and its five wiring rules; eight self-test cases (two on the comparison, six on the wiring), 26 → 34 |
| `app/android/build.gradle.kts` | `stageUserDocs` declared every `docs/np_*.md` as an input; it now declares the controlled documents the README links, read as the script reads them. The comment that a draft is withheld is corrected: every listed document ships, a draft included |

No job name or required context changes. `user-docs` is not a required check.

**What it costs.** A document-only change no longer proves the APK, the iOS app and the installers build with it;
it proves the documents stage. The three heavy workflows check the staged documents again on the next change that
starts them, and `build-all.yml` builds everything weekly. **The `# copied:` lines are kept by hand:** a controlled
document newly linked from the README starts nothing until it is added, to the three workflows' `# copied:` lines
and to `NP_SCOPE_USERDOCS`. The weekly traced run of `android-ci.yml` reports it as *read, not listed* within a
week. The macOS and Windows workflows are not traced (§6.22.9), so their `# copied:` lines are checked by the
wiring rules only.

**Tests.** `check-relevance-reads.ts --self-test`: a copied file read by a job outside its list is not a finding
and the exemption is printed; without the line the same read is *read, not listed*; each of the five wiring rules
is broken once. The wiring check passes on the tree. The `user-docs` job's steps were run locally on this branch
(18 user documents and 3 controlled documents staged, 22 files). **Not yet observed on GitHub:** the first
document-only pull request after this merges is the check that only `tooling-ci.yml` runs.

### 6.23 `pull_request_target` is allowed for `main-health.yml` alone (2026-12-03, `OI-SWCI-57`)

#### 6.23.1 What happened

GitHub began enforcing a new default on 2026-12-02: a public repository with no Actions event policy of its own gets
one that blocks `pull_request_target`. Until then the default only reported what it would have blocked, and runs went
ahead. `main-health.yml` (§6.20) is the repository's only workflow on `pull_request_target`, and its runs on that
trigger stopped starting. The last one that succeeded started 2026-12-02 20:48 UTC; every one from 2026-12-03 00:02
UTC ended `startup_failure` with no job created. GitHub's annotation on the run reads: *"GitHub restricts
`pull_request_target` on public repositories by default. To allow the event trigger, configure an Actions policy."*
The workflow file had not changed since 2026-11-25, and its runs on `workflow_run` from `main` kept succeeding.

So a push to a pull request no longer posted the required status `main is green, or this PR is up to date with main`.
The other path still did: whenever a workflow finishes on `main`, the status is posted on every open pull request
(§6.20.2). Two pull requests whose runs failed to start at 00:02 and 00:08 UTC got their status that way and merged.
#1212, opened at 03:31 UTC, came after the last such run (03:18 UTC); nothing landed on `main` after it, so the ruleset
waited on a context that nothing would post, and #1212 sat with it *pending* overnight. The principal started *Main
health* by hand at 19:37 UTC (run 47187122616), which posted `success` (`main is green`) on #1212 and cleared it.
**The failure is quiet while `main` is busy:** each run on `main` covers for the blocked trigger, and a pull request is
held only when it is pushed after the last one.

#### 6.23.2 What was decided (the principal, 2026-12-03)

Four options were set out:

| Option | Kept | Cost | Chosen |
|---|---|---|---|
| 1. An Actions event policy that allows `pull_request_target` for `main-health.yml` | §6.20 unchanged; a status within seconds of every push | A standing exception to a safety default, safe only while the workflow keeps not checking out pull-request code | **Yes** |
| 2. Run *Main health* by hand when pull requests are held | Nothing changes | Clears only the heads that exist; every later push is held again | Once, as the stopgap (§6.23.1) |
| 3a. Move to `pull_request` | No policy needed | The pull request supplies the workflow and the script and could post its own `success`; a fork's read-only token posts nothing, so a fork could never merge. It undoes §6.20.2's reason | No |
| 3b. Post on `workflow_run` of a pull-request workflow, from the default branch | As safe as today, with no exception | Minutes, not seconds; since §6.22 no workflow is certain to run on every pull request, so one would have to be added | No |
| 3c. Post on a schedule | As safe as today | A push waits up to the interval; scheduled runs are delayed under load | No |

**Applied (the principal, 2026-12-03):** a repository Actions event policy named **Main Health Check Allowed**,
targeting `.github/workflows/main-health.yml` only. The public account of the same failure that this was written
from (`evcc-io/evcc#36855`) found the policy to be an allowlist of every event of the files it targets, so it was set
to allow all three of the workflow's triggers: `pull_request_target`, `workflow_run` and `workflow_dispatch`. Nothing
else in the repository runs on `pull_request_target`, and no other workflow is named by the policy.

#### 6.23.3 Why the exception is safe, and the condition that keeps it so

GitHub blocks `pull_request_target` by default because a workflow on it runs with a write token and the repository's
secrets on a pull request from any fork. Such a workflow is dangerous when it checks out or runs the pull request's
code. `main-health.yml` does neither (§6.20.2, *Why `pull_request_target`*). It checks out the default branch with
`persist-credentials: false`, runs `scripts/main-health.ts` from it, and reads the pull request only through the API,
by its number and head sha. Its token holds `statuses: write` and nothing else that writes. The `alert` job, the only
one that reads secrets, is skipped by its `if:` on every `pull_request_target` run.

**The condition.** The exception stays only while that is true. A change to `main-health.yml` that checks out, runs or
reads a file from the pull request, adds a write permission, or gives a secret to a job that runs on
`pull_request_target` must remove the workflow from the policy first, or answer for it in its own record. **Only review
enforces this today:** no check reads the workflow for it (`OI-SWCI-57` part 2).

#### 6.23.4 What is shown, and what is not

1. **The policy's contents are as the principal set them, not read back.** The session that wrote this revision could
   not read Actions policies (the API path is closed to it), and `ci/main-ruleset.json` and `check-main-ruleset.ts`
   cover the ruleset, not Actions policies.
2. **Each trigger is shown working by its first run after the policy was saved.** Whether the manual run of §6.23.1
   came before or after the save was not recorded, so it shows nothing. **Observed 2026-12-03:** after #1212 merged,
   `workflow_run` started *Main health* on `main` (runs 47188792277 and 47188856989, both jobs `success`), and the push
   of the pull request carrying this revision started it on `pull_request_target` (run 47189000011, `success`), which
   posted `success` (`main is green`) on its head. Both automatic triggers start under the policy. A run by hand under
   it is not yet observed.
3. **If the policy is removed or narrowed,** pull requests opened or pushed afterwards are held with the context
   pending, and the failure shows only as a `startup_failure` run of *Main health*. A run by hand clears the heads
   that exist (option 2).

## 7. Open items

| ID | Item | Owner | Blocking |
|----|------|-------|----------|
| ~~OI-SWCI-01~~ | ~~Vendored or fetched SDKs?~~ **CLOSED 2026-08-08 — vendored in all cases.** See §9 | Quality / Firmware | ~~Phases 4, 5~~ |
| ~~OI-SWCI-02~~ | ~~Restated 2026-08-08. The remaining work is a fix in *two* places: the linker script **and** the duplicate constant at `np_main.c:220`~~ **CLOSED 2026-08-09 — fixed as one place, not two.** The linker script derives the reservation from `LENGTH(OCRAM) - _app_load_offset - _stack_size` and exports it; `np_app_image.c` reads the symbol; `np_main.c` computes neither the limit nor the load address. Neither `448K` nor `440K` appears in the build. Two link-time `ASSERT`s and a host test that parses the shipping linker script make divergence fail CI. See §4.3 and §6.3 | Firmware | ~~Phase 2~~ |
| ~~OI-SWCI-03~~ | ~~Own workflow or matrix leg for the Class C safety MCU?~~ **CLOSED 2026-08-08 — its own workflow, `safety-mcu-ci.yml`.** See §5 | Quality | ~~Phase 4~~ |
| ~~OI-SWCI-04~~ | ~~Required-check policy: all PRs, or `main` only?~~ **CLOSED 2026-08-10 — all PRs targeting the default branch.** Applied by Steve to the `Safety` ruleset (`16412379`) as a `required_status_checks` rule over seven contexts: `Class B scope`, `CMake host tests (Class B)`, `Bootloader (i.MX RT1062)`, `Main firmware (i.MX RT1062, Class B)`, `Class C scope`, `Safety MCU host tests (Class C)`, `Cross-compile (STM32G071, Cortex-M0+, Class C)`. `strict_required_status_checks_policy: false` — a branch need not be up to date with `main` to merge. The two `* scope` contexts are required deliberately: they run the matcher self-test, the pattern-resolution check and the scope assertions, so a broken relevance list blocks rather than silently skips. Web and CodeQL contexts are requirable but were **not** added — a separate decision, still open. Verified on a docs-only PR: five of the seven required contexts `SKIPPED`, `mergeStateStatus: CLEAN` (§6.7.5) | Steve | ~~Phase 6~~ |
| ~~OI-SWCI-22~~ | **CLOSED 2026-09-27 (Rev 31, §6.13.5)** — the `pull_request` rule and `bypass_mode: "pull_request"` are in force on `main`. ~~Raised 2026-08-10 during phase 6 (§6.7.10). A direct push to `main` is currently permitted and bypasses every status check.** The `Safety` ruleset (`16412379`) contains exactly `deletion` and `non_fast_forward`, and there is no classic branch-protection object (`GET /branches/main/protection` → 404). `non_fast_forward` blocks force-pushes but **not** ordinary fast-forward pushes, and no `pull_request` rule exists. Status checks are only ever evaluated on pull requests, so requiring them (OI-SWCI-04) constrains the PR path while leaving the direct-push path entirely open — a regression could land on `main` without any check having run. The decision is whether to add a `pull_request` rule (with what review count, and which bypass actors), which changes how everyone commits and is not a side effect a CI phase should apply. Deliberately not changed by phase 6 **Update 2026-09-26 (GitHub #446, §6.10):** still open. §6.10 records a recommendation: a `pull_request` rule with zero required approvals and the existing bypass actor kept, which closes the direct-push path without blocking a solo author **Update 2026-09-27 (Rev 30, §6.13): DECIDED, not yet applied.** A `pull_request` rule with zero approvals, **and** the bypass actor moved from `bypass_mode: always` to `pull_request`. §6.10's recommendation left the bypass at `always`, which would have let the admin, the only actor who pushes to `main`, keep pushing directly. Closes when §6.13.4's first three rows pass~~ | Steve | — |
| ~~OI-SWCI-23~~ | ~~**Raised 2026-08-10 during phase 6 (§6.7.7). `build-all.yml` must never become a required check.** It is `schedule` + `workflow_dispatch` only by design (§5.5) and has no `pull_request` trigger, so it never reports on any PR; requiring it would block every PR unconditionally and permanently. Its job names also carry counts (`CMake host tests (27 targets, unfiltered)`), which is harmless only because it is not requirable. Recorded as an open item purely so there is an ID to cite when someone proposes adding it "for completeness"~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — now enforced rather than recorded. Correspondence C in `scripts/check-ci-scope.ts` fails any `ci/required-checks.txt` context that names a job in a workflow with no `pull_request` trigger, with a message that cites this ID | Quality | — |
| ~~OI-SWCI-24~~ | ~~**Raised 2026-08-10 during phase 6.** Header arithmetic in `safety-mcu-ci.yml` is stale: it says "6 of the repo's 25" and "The remaining 19 belong to firmware-cross-build.yml. 6 + 19 = 25", while the live partition is 6 + 21 = 27 (`build-all.yml`'s own job is named `CMake host tests (27 targets, unfiltered)`, and §8 records 6 + 21 = 27). `firmware-cross-build.yml` has the same drift in the other direction — its header says "21 of the repo's 27" in one place and "6 + 20 = 26" in another. Phases 1 and 2 each added a Class B target and the prose counts were not swept. No check is affected — the enforced counts are the `NP_*_TEST_COUNT` env vars, which are correct — so this is a documentation defect, not a coverage one. Related to OI-SWCI-13 (the other stale-reference sweep) and naturally worked with it~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — the stale arithmetic was removed rather than corrected. Both headers now point at `ci/host-test-partition.txt`, which correspondence E checks on every PR. A prose count that nothing checks is how both headers went stale | Quality | — |
| ~~OI-SWCI-26~~ | ~~**Raised 2026-08-10 during phase 6 (§6.7.7).** Once OI-SWCI-04 is applied, seven job `name:` strings become required-check contexts, and a required context is an exact string match whose mismatch produces **no error anywhere** — the check simply never satisfies and the PR waits forever. Phase 6 mitigated this with an in-file `⚠` comment on each of the seven `name:` lines, which is a convention, not a guard. The real fix is a checked-in manifest of the exact context strings, diffed against the parsed workflow YAML in CI, so a phase-7 rename fails a check instead of silently un-gating the branch. Note the same hazard has a second trigger: adding `strategy: matrix:` to any of these jobs renames its check to `name (value)`. Same shape as OI-SWCI-08 and OI-SWCI-14 — a hand-maintained correspondence that nothing verifies — and naturally worked with them. **OI-SWCI-08 closed 2026-09-01 and `scripts/check-ci-scope.ts` is now the in-repo precedent for this exact shape**: it already parses every workflow's jobs and `if:` expressions, so the context-string manifest is an addition to a parser that exists rather than a new one~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — `ci/required-checks.txt` holds the seven contexts, and correspondence C in `check-ci-scope.ts` checks them. Each must be the `name:` of exactly one job in a PR-triggered, un-`paths:`-filtered workflow, with no `strategy:`. The `⚠` comment is now checked in both directions. Mutation-tested on the real tree: a rename, and a matrix. **Not covered:** agreement with the live ruleset, since CI has no admin token. The manifest header carries the read-only `gh api` diff | Quality | — |
| ~~OI-SWCI-25~~ | ~~**Raised 2026-08-10 during phase 6.** `web-ci.yml`'s relevance list does not contain `.github/workflows/web-ci.yml`, so a change to that workflow does not re-run it — observed on PR #261, where a commit touching only the three converted workflow files left `TypeScript type-check + Vitest + Vite build` correctly `skipped`. This is faithful to the retired `paths:` list, which never self-referenced either, and phase 6 preserved it rather than silently widening scope. `firmware-cross-build.yml` and `safety-mcu-ci.yml` both DO list themselves, so the inconsistency is real. Decide whether every workflow should list its own file — the argument for is that a workflow edit is exactly the change most likely to break the workflow~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — yes, every workflow lists its own file. `web-ci.yml` now does, with a scope assertion. Correspondence D in `check-ci-scope.ts` fails any relevance list in a PR-triggered workflow that does not cover its own workflow file. `web-ci.yml` was the only one | Quality | — |
| ~~OI-SWCI-05~~ | `firmware/hrv_biofeedback` has no test target at all, only a static library. Whether it warrants host tests alongside cross-compile coverage is a separate question this plan does not answer **CLOSED 2026-09-26 (§4.15.5, GitHub #447): yes.** `np_hrv_session_tests` is its first host target and found two taVNS defects on its first run (`NP-FW-HRV-001` Rev 2, OI-HRV-05). Class B 38 → 39, total 49 → 50 | Firmware | Closed |
| ~~OI-SWCI-06~~ | ~~For the safety MCU: vendor CMSIS device headers only or the full ST HAL drivers?~~ **CLOSED 2026-08-09 — device headers only.** Two components, eight header files, no translation unit: ARM CMSIS-Core(M) 5.6.0 (CMSIS_5 `5.9.0`) and ST CMSIS-Device STM32G0 `v1.4.5`, both Apache-2.0, both with `VERSION` SOUP records. **The HAL and LL drivers are not vendored** — SW-01 makes zero `HAL_*` and zero `LL_*` calls (word-boundary matched), so the HAL would add substantive third-party logic to Class C SOUP surface for no benefit; `USE_HAL_DRIVER` removed accordingly. The §7.1.2 anomaly evaluation the Class C classification demands is recorded as NP-SOUP-CMSIS-001 Rev 1, and its cleanest finding is a direct consequence of this choice: essentially the whole published anomaly surface of CMSIS_5 lies in components that were not vendored. See §4.1 and §6.5 | Quality / Firmware | ~~Phase 4~~ |
| ~~OI-SWCI-17~~ | **CLOSED 2026-08-11 (§4.4.2) — Defect E is fixed.** ~~SW-01 has no platform layer: 24 distinct first-party `np_hal_*` symbols are declared `extern` and defined only as test doubles, so the target image has never linked.~~ `firmware/safety_mcu/platform/` now supplies all 25 symbols across eight translation units, written against vendored CMSIS device headers with zero `HAL_*`/`LL_*` calls (consistent with OI-SWCI-06). **Measured: `rc=1` with 24 undefined symbols → `rc=0` producing `np_safety_mcu.elf` (54,140 B; 35,960 B flash = 27.4 %; 824 B SRAM = 2.2 %; 0 undefined).** Both propagation rules §4.4.1 set as acceptance criteria are met, and one is now asserted rather than trusted: every platform TU includes `np_safety_hal.h` transitively, and a CI step fails the job if any `tests/*.c.obj` reaches the link map. The warning this item carried — *do not write it speculatively to make a CI leg go green; a linkable image made of stubs is worse than no image* — governed the implementation rather than being routed around: the drivers touch real registers, and the behavioural contract the header could not enforce is covered by mutation-verified host tests (`np_hal_platform_tests`). **Closing this item did NOT produce a validated platform layer.** No bench validation exists, because no hardware exists. Register sequences, the NTC pin map and the whole impedance analog front end are design-review artifacts pending G1, carried as OI-SWCI-27..34. Read the closure as "the image links and its unit tests pass", and nothing more | Firmware / Safety SW | ~~Phase 7~~ |
| ~~OI-SWCI-18~~ | **CLOSED 2026-08-10 (§4.4.1).** ~~The six Class C host tests each define their own copies of the `np_hal_*` doubles (`np_hal_get_tick_ms` appears in four files independently). Once OI-SWCI-17 lands a real platform layer, there is no mechanism ensuring the doubles still match the production signatures — a drifted double compiles and passes while the shipped code does something else.~~ **Resolved by a single declaration point rather than by the shared test-double TU this item proposed.** `firmware/safety_mcu/include/np_safety_hal.h` declares all 25 symbols; all eight modules that use platform symbols and all four test files that define doubles include it; `extern .*np_hal_` in `src/` is now zero. The header was chosen over a shared double TU because it is strictly smaller, it makes drift a compile error in **both** directions (production declaration *and* test definition) rather than only unifying the doubles, and it adds no translation unit to the Class C build surface. Demonstrated by holding a mutation constant across the change: a double whose parameter type disagrees with the production declaration built clean with 0 warnings and passed 35/35 before, and is `error: conflicting types` after. The shared-double TU remains available and is not foreclosed. **This closure does not advance OI-SWCI-17 or Defect E by one line** — a dashboard counting closed OI items in this cluster should not read movement into it. **Scope limits recorded rather than buried:** the guarantee is ABI-only, not behavioural (§4.4.1); `np_hal_spi_send_frame` is bound by no consumer and so verified by nothing; and a pure *return-type* change is still not caught in consuming modules (legal implicit conversion; `-Wconversion` is off), only at the four definition sites | Firmware | Closed |
| ~~OI-SWCI-19~~ | **CLOSED 2026-08-11 (phase 7) — comment corrected; `SystemInit` deliberately still not called.** ~~`startup_stm32g071xx.s` says `Reset_Handler` will "copy `.data`, zero `.bss` … then call SystemInit and main". It does not — it branches straight to `main`.~~ Resolved in the direction the code already chose, now that the clock-init code the other option depended on exists. Clock bring-up is `np_hal_clock_init()`, which `np_safety_main.c` calls as its first statement, before every other HAL call and every module init — exactly what `np_safety_hal.h` specifies. ST's `system_stm32g0xx.c` is still not vendored (consistent with OI-SWCI-06) and would not have helped: ST's `SystemInit` does not configure the PLL, so it would leave the core at HSI16 and the 64 MHz claim unmet — ceremony with no effect. The stale four words are removed and the consequence is stated in their place: code between reset and `main()` runs at HSI16 = 16 MHz, harmless for a `.data` copy and a branch, but binding on anything added to `Reset_Handler` later | Firmware | ~~Phase 7~~ |
| ~~OI-SWCI-07~~ | ~~Move the six safety-MCU host-test targets into `safety-mcu-ci.yml`?~~ **CLOSED 2026-08-08 — yes, forced by the §5.0.1 ordering decision.** `needs:` only works within one workflow, so each workflow must be self-contained | Quality / Firmware | ~~—~~ |
| ~~OI-SWCI-08~~ | **CLOSED 2026-09-01 — `scripts/check-ci-scope.ts`, see §5.0.2.** ~~Build a guard that fails CI when a module in the CMake build graph is missing from the corresponding workflow's `paths:` list, making enumerated-path drift self-detecting rather than audit-dependent.~~ Built wider than raised, because by the time it was built the same defect had appeared four more times outside the firmware build graph: the guard checks **both** correspondences §5.0 rests on — the `add_subdirectory()` closure of every CMakeLists a PR-triggered job configures against the list that gates that job, and each gate's `CI-Scan-Paths` against the list of every PR-triggered job that runs it. `CI-Scan-Paths` is new and is the enabling half: `CI-Scans` is prose, and being unfalsifiable is exactly how it stayed wrong in three files at once. **Falsified by construction against the real tree in five mutations**, one per shape of miss actually made here, including the original `add_subdirectory()`-without-a-`paths:`-entry case. Three limits stated rather than buried: axis A is a *union* rule (a module must be gated by some job that builds it, not by every one — otherwise §5.0's deliberate Class B/Class C split reports as a defect); only PR-triggered workflows count, so `build-all.yml` can neither require nor provide coverage; and list *minimality* is not checked, because over-broad scoping costs minutes while under-broad scoping costs coverage silently. It sees `add_subdirectory()`, not `#include`, so `build-all.yml` remains the backstop for undeclared dependency edges | Firmware | Closed 2026-09-01 |
| ~~OI-SWCI-09~~ | ~~Sequence the absorption and retirement of `firmware-host-tests.yml`~~ **CLOSED 2026-08-08 — absorbed and retired in Phase 0.** 25 targets partitioned 6 + 19, union verified identical to the original list, per-workflow count assertions plus a weekly partition guard added so the split is self-detecting. See §6.1 | Firmware | ~~Phase 0~~ |
| ~~OI-SWCI-12~~ | ~~**Defect D (new).** `firmware/hub_control/modules/np_mod_pbm.c:112` calls `np_pbm_dose_load_cal`, which is not declared~~ **CLOSED 2026-08-09 — fixed as a per-zone loop, not as a rename.** `np_mod_pbm.c` now calls `np_pbm_dose_load_cal_stub()` once per zone with one wavelength row per call, copying the pattern at `np_pbm_session.c:271-273`. The suggested rename is recorded as rejected in §4.6: the shapes differ, `-Werror` rejects it as an incompatible pointer type, and behind a cast it would populate row 0 only and leave the remaining zones with zeroed dose calibration — a wrong J/cm² rather than a build error. `s_cal`'s bound moved to `NP_HUB_ZONE_SLOT_COUNT` in the same change, per the explicit prohibition at `np_pbm_config.h:147-154`. Measured: 1 error → **0**, `rc=1` → **`rc=0`**, 86 of 86 targets. See §4.6 and §6.6 | Firmware | ~~Phase 5~~ |
| ~~OI-SWCI-20~~ | **CLOSED 2026-09-01 (phase 8, §4.8.2) — the MCUX SDK is vendored.** `firmware/vendor/mcux_sdk/`, MCUX SDK 2.16.0 tag `MCUX_2.16.000`: six files and a licence, byte-exact, per-file SHA-256, with the "intentionally NOT vendored" list §9.3 obligation 2 requires. `NP_PLATFORM_INCLUDE_DIRS` now carries the device path and the `# ← append MCUX SDK path` marker is gone. **Class B, so §9.3 obligation 5 (the §7.1.2 anomaly evaluation) does not attach** — and that is a reachability claim, recorded in the `VERSION` file with the check that makes it observable rather than left as an assumption. `core_cm7.h` went into the existing `firmware/vendor/cmsis_core/` rather than a second copy of a shared component. The SDK's linker scripts were deliberately NOT taken: every one links for XIP from FlexSPI NOR at `0x60000000`, and NeurOne stages into OCRAM from eMMC. ~~Firmware / Quality~~ | Firmware / Quality | ~~Phase 8~~ **Done** |
| ~~OI-SWCI-21~~ | **CLOSED 2026-09-01 (phase 8, §4.8) — `np_application` exists and links.** 0 unresolved symbols out of a starting 102; `np_application.elf` 126,224 B; `.bin` 48,208 B of the bootloader's 440 KiB reservation; `__isr_vector` at `0x20210000` exactly. The 92 first-party seams this item said "can never be diagnosed" were diagnosed on the first link and are now trapped, not stubbed (§4.8.4). The item's own prediction held: creating the target was not CI work, and the two defects it surfaced (§4.8.1) were invisible to every compile-only check that preceded it. ~~Firmware~~ | Firmware | ~~Phase 8~~ **Done** |
| ~~OI-SWCI-14~~ | ~~Strengthen the host-test absorption guards beyond counts: a checked-in ctest name manifest (catches rename/substitution, which 25 = 6 + 19 cannot) and a per-target case-count or gcov floor in `build-all.yml` (catches intra-target erosion). Also widen `firmware/cmake/**` back to a directory glob if a third toolchain file is ever added. See §6.1.1 **Update 2026-09-26 (GitHub #446, §6.10):** **the manifest half is done**: `ci/host-test-partition.txt`, checked statically on every PR by correspondence E and by name against `ctest -N` weekly in `build-all.yml`. A rename or substitution is now caught. **Still open:** the per-target case-count or gcov floor, which needs every suite to report its case count in one parseable form, and the `firmware/cmake/**` note~~ **CLOSED 2026-09-27 (GitHub #446, §6.14)** — the floor is an executed-line count per target, not a case count, because the suites share no reporting form. `scripts/check-host-test-floors.ts` checks `ci/host-test-floors.txt` inside both required host-test jobs on every relevant PR, and for all 55 targets weekly in `build-all.yml`. Correspondence E requires a floor for every partition entry. Falsified: one case removed from `np_thermal_interlock_tests` took it from 138 to 126 lines. **Not covered:** a pure duplicate case, or an assertion weakened on the same line. The `firmware/cmake/**` note: `np_platform_census.cmake` was named by no relevance list and is added by name to the Class B list (§6.14.3) | Firmware | — |
| ~~OI-SWCI-13~~ | ~~Sweep the five documents still citing the retired `firmware-host-tests.yml` (`np_sw_001.md`, `np_dhf_001.md`, `status/pending-decisions.md`, `status/document-register.md`, `status/completed-decisions.md`). The section-ref guard does not validate workflow filenames, so nothing fails on them~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — the one live citation (`np_sw_001.md` §9.4 FreeRTOS row, a present-tense "passes in `firmware-host-tests` CI") is corrected. The rest are dated history and stay as written: `np_dhf_001.md` revision row 17, closed `[x]` entries in `pending-decisions.md`, a dated entry in `completed-decisions.md`, and the frozen `document-register.md` (OI-CONV-07). Rewriting a dated record to name a workflow that did not exist on that date would falsify it | Quality | — |
| ~~OI-SWCI-15~~ | **Raised 2026-08-09 during phase 1 review; a firmware finding, not a CI one.** `load_and_jump()` verifies the image in its eMMC bank, then copies it to OCRAM, then jumps — so the signature check covers the *source*, not the copy that actually executes. A bit flip, a truncated copy, or a wrong length yields corrupt code at an entry point the boot record says was verified. Standard practice is to re-hash (or at minimum CRC) the staged image after the copy and before the jump. While in that path, confirm D-cache clean / I-cache invalidate happens after staging — the classic omission in exactly this sequence. Out of scope for phase 1 (which only supplies the C runtime); it touches the same function as the phase-2 OCRAM fix, so the two are naturally worked together. **Half of the cache clause is settled by §4.14 (phase 11, OI-SWCI-45), and the way it got settled is itself the finding:** this row had been asking for a D-cache clean in the staging path for 25 days when phase 10 raised OI-SWCI-45 for the D-cache being absent, 24 rows apart in this table, with neither naming the other — §4.8's "two statements compared by nothing", occurring inside the open-items list. With the D-cache decided OFF there is **nothing to clean**, so that half is a no-op for as long as the decision holds and for as long as nothing upstream turns the cache on. The **invalidate** half is untouched and is the reason this stays open: the I-cache *is* enabled, nothing in this repository establishes what the boot ROM leaves behind, and the application-side check added at §4.14.5 cannot cover it — a stale-instruction fault at the jump happens before `main()` is ever reached. Re-verifying the staged copy, the other half of this item, is unaffected by any of it **CLOSED 2026-09-26 (§4.15, GitHub #447).** `load_and_jump()` now hashes the staged copy and re-authenticates the header it re-read (`np_app_image_verify_staged()`), then writes `ICIALLU` before the jump. The D-cache clean stays a no-op while §4.14's OFF decision holds, and the code says where it becomes mandatory. The first positive test found that **the bootloader's own Ed25519 could not verify any valid signature**. It is replaced by the vendored Monocypher 4.0.2 behind a small-order-key guard (§4.15.2). Boot-time cost on target is unmeasured | Firmware / Safety SW | Closed |
| ~~OI-SWCI-16~~ | **Raised 2026-08-09.** If `memset` is ever used to zeroise key or signature material in the bootloader, it survives dead-store elimination today only because it is an opaque cross-TU call. Enabling LTO would make those stores removable. Audit the `np_signature.c` scrub sites and give them an explicit volatile-based zeroiser rather than depending on that accident **CLOSED 2026-09-26 by audit (§4.15.4).** There are no scrub sites. The bootloader verifies and never signs, so it holds no secret, and the `memset` calls were SHA padding initialisation, not scrubs. The rule carried forward: a secret introduced into the bootloader arrives with a non-elidable zeroiser in the same change | Firmware / Security | Closed |
| ~~OI-SWCI-10~~ | **CLOSED 2026-11-22 (§6.20): option C, an email to the repository owner, high importance with a fixed subject, on every change of colour of any workflow on `main`, `build-all` included (`main-health.yml`, the principal).** ~~How should a red `build-all` be surfaced? It is not a PR check and blocks nothing, so a status badge nobody reads is not sufficient — it needs an out-of-band notification **Update 2026-09-26 (GitHub #446, §6.10):** still open (Steve). §6.10 records the lowest-machinery option, a final `if: failure()` job that opens or updates one labelled issue with `issues: write` on that job alone. Correspondence E now catches on the PR the copy drift that was the one recorded unseen failure (§4.10.7) **Update 2026-11-11 (GitHub #446, §6.17):** still open. The question is drafted for the principal in `docs/human-input/oi-swci-10-build-all-red.md`. It now also decides how loud the weekly ruleset comparison is~~ | Steve | Phase 0 |
| ~~OI-SWCI-11~~ | ~~Per-PR ctest granularity: should a change to one module run only that module's ctest targets, or is the full 25-target host suite cheap enough that selection adds drift risk for no gain? The §5.0 principle argues for selection; the suite's runtime may argue against. Measure before deciding~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — measured and decided against selection. The whole host suite configures in 0.4 s, builds in 2.0 s and runs in 7.2 s on a 4-core machine (slowest target `np_hd_fai_tests`, 4.0 s). A module → target map would be one more hand-kept correspondence, bought for single-digit seconds. Reopen if the suite's run time passes a minute | Firmware | — |
| OI-SWCI-27 | **Raised 2026-08-11 during phase 7 (§4.4.2).** The firmware half of the enable-line reset window is closed — `np_hal_gpio_init()` presets every enable HIGH via `BSRR` before switching `MODER` to output, so no driven-LOW window exists in software. The **hardware** half is not: the external pull-up value and the pad's power-on high-impedance window are hardware facts recorded in no software document here, and they alone hold the ten enable lines disabled between the power rail rising and the first instruction. This is `np_safety_hal.h` open question 10's second half. Pull-up sizing for the PCB review. **Widened Rev 23 (2026-09-25, GitHub #437): the review checks the pull-up's supply domain as well as its value.** The enable pins drive an inverting buffer (`np_gpio_mgr.c:5-7`). A pull-up rail lost while the buffer stays powered therefore reaches *enabled*, and `NP-HW-HUB-001` **HUB-REQ-C06 (b)** requires the pull-up and the buffer on one rail (`NP-RISK-004` §2.2, adopted) | Firmware / Safety HW | G1 |
| OI-SWCI-28 | **Raised 2026-08-11 during phase 7.** The six NTC sense-domain pins and ADC1 input channels (`NP_NTC0..5_*` in `np_safety_config.h`) are **provisional**, on the same footing as every other GPIO assignment in that file. `np_hal_adc.c` needs a concrete input per domain to be a driver rather than a stub, so they are declared beside the enable lines — where a double-assignment would be visible, which is the failure mode that bit `NP_EN_PBM_ZONE4_PIN`/PA4. Confirm against PCB layout | Firmware | G1 |
| OI-SWCI-29 | **Raised 2026-08-11 during phase 7.** `np_safety_hal.h` describes TIM2 "with input capture on RPEAK_IN (PA8)", and **nothing in this repository can confirm PA8 has a TIM2 alternate-function route** — the vendored CMSIS device headers carry register definitions only, never AF tables. `np_hal_rpeak.c` therefore runs TIM2 free-running with no channel and latches `TIM2->CNT` in an EXTI rising-edge handler on PA8, which is correct under either answer since every GPIO can drive an EXTI line. Had a timer-capture driver been written against an AF that does not exist, it would have configured a channel that silently never fires, and the cardiac interlock would sit pre-baseline forever — which `np_cardiac_interlock.c` treats as a conservative hold, so a dead input would have looked like a working safe state. Confirm the pin against the datasheet AF table; migrating to true input capture needs no contract change | Firmware | G1 |
| OI-SWCI-30 | **Raised 2026-08-11 during phase 7.** `np_hal_otp.c` reads the root Ed25519 public key from the base of the STM32G071 OTP window (`0x1FFF7000`). That the key lives at offset 0 is a **production-programming contract, not a silicon fact**, and it is the one constant in that file a provisioning change would have to update. Review the manufacturing flow and this constant together | Firmware / Manufacturing | — |
| OI-SWCI-31 | **Raised 2026-08-11 during phase 7.** `np_hal_spi.c` closes a frame by polling the NSS pin level rather than taking an EXTI interrupt on PA4 — deliberately, so EXTI4_15 stays single-owner for the R-peak capture and an R-peak timestamp never waits behind SPI work. The cost is a timing requirement: the main loop must call one of the three `_ready()` predicates between the end of one transfer and the start of the next. Margin today is the full 200 ms heartbeat period against a loop whose slowest element is a ~65 µs six-channel ADC sweep. Recorded so a future long-running addition to the loop is measured against it rather than assumed safe | Firmware | — |
| OI-SWCI-32 | **Raised 2026-08-11 during phase 7.** SPI mode 0 (CPOL=0, CPHA=0) is **assumed**. Nothing in this repository records the hub's SPI clock polarity or phase — `np_safety_config.h` names the instance and the pins and stops there, and the hub-side driver is across the SPI boundary. A mismatch is not silently dangerous (every byte corrupts, so every frame fails magic and checksum, no enable is granted, and the watchdog cuts after 1.5 s) but it is an assumption. Cross-check against the i.MX RT1062 ECSPI configuration | Firmware | — |
| OI-SWCI-33 | **Raised 2026-08-11 during phase 7.** `np_hal_spi.c` counts frame overruns and bad-length transfers but has nowhere to report them — the 8-byte TX frame has no spare field. They are the only signal that would distinguish "the hub is silent" from "the hub is talking and every frame is the wrong length", which are identical from the watchdog's point of view. Exposed through `np_hal_spi_stats()` for the host tests. Consider a diagnostic frame, or a spare byte in the 38-byte reply window | Firmware | — |
| OI-SWCI-34 | **Raised 2026-08-11 during phase 7 — the weakest part of the platform layer, and the weakness is in the hardware record, not the code.** `np_safety_config.h` specifies the impedance *measurement* (1 kHz, 50 ms, reject above 10 kΩ) and specifies **nothing** about the analog front end that performs it: no excitation source, no sense amplifier, no reference resistor, no pins. Every other driver in `platform/` was written against a peripheral the config header names. `np_hal_impedance.c` is written against an explicitly declared provisional front end (TIM3 excitation, one ADC1 input per channel, `NP_IMP_SENSE_R_OHM` reference leg), all marked in `np_safety_config.h` rather than buried in the driver. **The ohms it returns are uncalibrated and no bench measurement stands behind them.** The fail-safe direction — every error path returns a value above `NP_IMPEDANCE_MAX_OHM`, refusing the enable — holds regardless of calibration, which is why implementing it was preferable to leaving four symbols undefined. Needs the analog design | Firmware / Safety HW | G1 |
| ~~OI-SWCI-35~~ | **CLOSED 2026-09-01 (phase 8, §6.8).** Fixed on both sides, as phase 7 did on the Class C leg: `SUFFIX ".elf"` on `np_bootloader` **and** a file-count assertion in the workflow, because either alone is a single point of silent failure. Phase 8 rewrote that exact step, so fixing it here was narrower than working around it. ~~Quality / Firmware~~ | Quality | ~~—~~ **Done** |
| ~~OI-SWCI-36~~ | **CLOSED 2026-09-27 (Rev 31, §6.13.5)** — the renamed context is required, and the manifest comparison is empty. ~~Raised 2026-08-11 during phase 7.** The `cross-build` job in `safety-mcu-ci.yml` is still named `Cross-compile (STM32G071, Cortex-M0+, Class C)`, which now **underclaims** — the leg links the image and reports its size. It was not renamed because that string is a required-status-check context (§6.7.8, OI-SWCI-26): a required context is an exact string match whose mismatch produces no error anywhere, so a rename un-gates the branch silently and every PR waits forever. Underclaiming in a job name is a documentation cost; un-gating the check that guards every stimulation enable GPIO is a safety cost. Rename the job and update the `Safety` ruleset in one coordinated operation — the manifest guard proposed in OI-SWCI-26 is what would make this routine **Update 2026-09-26 (GitHub #446, §6.10):** still not renamed, because the ruleset is an admin action. The rename is now routine: change the `name:` and `ci/required-checks.txt` in one PR (correspondence C passes only when they agree), then update the ruleset before merging (§6.7.8 Step 0) **Update 2026-09-27 (Rev 30, §6.13): the in-repo half is DONE.** The job is `Cross-build and link (STM32G071, Cortex-M0+, Class C)` in `safety-mcu-ci.yml` and `ci/required-checks.txt`, and correspondence C was falsified on a manifest-only revert. The ruleset swap is ordered **before** the merge (§6.13.3), so the window blocks PRs rather than un-gating them. Closes when the manifest comparison prints nothing~~ | Quality | — |
| ~~OI-SWCI-37~~ | ~~**Raised 2026-08-11 during phase 7, by CI catching a real miss in this very change.** `NP_SAFETY_TESTS` — the regex that defines the Class C / Class B host-test partition — exists as a hand-copied string in **three** workflow files (`safety-mcu-ci.yml`, `firmware-cross-build.yml`, `build-all.yml`), and nothing verifies they agree. Phase 7 added `hal_platform` to two of the three and missed `firmware-cross-build.yml`, so the new Class C target was not excluded there and the Class B leg selected 22 against an expected 21. **The partition guard worked** (`ctest selection drift — expected 21 Class B targets, matched 22`) and is the reason this was a red check rather than a silently mis-partitioned suite. But it fires on the *symptom*, one CI round-trip after the edit, and only because the counts happen to be asserted — a change that moved a target between halves without changing either count would pass all three guards. This is the one-value-several-places shape §4.3 calls Defect C, in the CI configuration rather than in the firmware. Hoist the regex to a single source (a composite action, a shared env file, or a checked-in manifest), or add a guard that diffs the three copies directly. Closely related to OI-SWCI-08 and OI-SWCI-26, and naturally worked with them. **OI-SWCI-08 closed 2026-09-01** without touching this: `check-ci-scope.ts` reads each workflow's `cmake` invocations and relevance lists, not its `ctest` selection regex, so the three copies of `NP_SAFETY_TESTS` are still compared by nothing **Second instance, 2026-09-02 (§4.10.7):** `build-all.yml`'s `NP_TOTAL_TEST_COUNT` read `30` against a real total of 31 — phase 8 added a target and updated `firmware-cross-build.yml`'s `NP_CLASS_B_TEST_COUNT` and `firmware/CMakeLists.txt`'s comment, but not this third copy — so the weekly partition assertion had been failing on both the total and the sum since 2026-09-01. Found by counting, not by CI, because a red `build-all` is surfaced nowhere (OI-SWCI-10). Corrected to 7 + 25 = 32 in phase 9; the counts are a second value living in three files alongside the `NP_SAFETY_TESTS` regex, and both want the same fix~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — with a guard, not a hoist. Correspondence E fails a PR on which the `NP_SAFETY_TESTS` copies differ, on which the regex places a target in the other class from `ci/host-test-partition.txt`, or on which any `NP_*_TEST_COUNT` copy (`build-all.yml`'s included) disagrees with the manifest. Both recorded instances were re-run on the real tree and caught. The hoist was rejected because top-level `env:` cannot read a file, so a single source would add a loader step to two required checks | Quality | — |
| OI-SWCI-38 | **Raised AND CLOSED 2026-09-01 — the third instance of one defect class, see §5.0.** `check-section-refs.ts` declares `CI-Scans: CLAUDE.md section citations in every tracked file of 11 source extensions` and walks from the repository root, but the `web-ci.yml` relevance list that decided whether it ran enumerated `CLAUDE.md`, `docs/**`, `app/android/**`, `firmware/**` and the web surface. **Measured: 34 tracked files carrying a literal `CLAUDE.md §N` citation fell outside it**, almost all `app/ios/**` and `app/NeurOneShared/`; `app/android/**` was on the list only because #249's audit happened to find five dangling Kotlin citations, and iOS was never added. **Resolution:** the guard moved to its own `section-refs` job in `tooling-ci.yml` with **no relevance gate**, because its population is the tracked tree and every enumerable list is narrower than what it scans. Falsified by construction — a citation of a nonexistent section (`§12`) appended to `app/ios/NeurOne/Consent/ConsentStore.swift` was `false` against the old web-ci list and is now reported as `ConsentStore.swift:185` · `§12`, exit 1. Splitting it out also **removed** the last §5.0 exception and made docs/firmware/Android commits cheaper: they no longer run `bun install`, tsc, Vitest and a Vite build to reach two script steps. The general remedy that would have caught all four instances mechanically is **OI-SWCI-08**, closed the same day (§5.0.2): this case is now the `<tree>` row of that guard's axis B, and re-introducing a relevance gate on `section-refs` fails CI | Quality | Closed 2026-09-01 |
| ~~OI-SWCI-39~~ | **Raised 2026-09-01 during phase 8 (§4.8.5); CLOSED 2026-09-02 (phase 9, §4.10) — and the item as written was half wrong, which is the part worth keeping.** It said the two in-tree declarations "do not agree": `bootloader_imxrt1062.ld` states OCRAM is **512 KiB** at `0x20200000`, the MCUX script states **768 KiB** at the same address. They never described the same memory. `0x20200000` is the **dedicated OCRAM2 array** — 512 KiB, not part of FlexRAM, unaffected by any partition — and the FlexRAM OCRAM aperture starts where it ends, at `0x20280000`; the SDK's 768 KiB is the composite of both under the **default eFuse** split (512 + 256). No contradiction, and "conservative" was true for the wrong reason. **What was genuinely wrong is the clause after it: both scripts asserted a partition that no code chose**, and that is what is fixed. The partition is now a NeurOne decision — **ITCM 0 banks · DTCM 16 banks (512 KiB) · FlexRAM OCRAM 0 banks**, derived from the fact that DTCM is the only region either linker script places a section in — established by `firmware/bootloader/src/np_flexram.c` at B-0 of the boot sequence, and checked in four places: a new host suite (`np_bootloader_flexram_tests`, the 25th Class B target) against hand-worked GPR17/GPR14 oracles, five new cases in `np_app_link_agreement_tests` binding `np_config.h` to both linker scripts, three link-time `ASSERT`s, and two CI steps on the artifacts themselves. With zero FlexRAM OCRAM banks the bootloader's 512 KiB is now exact by construction rather than conservative — which is the specific thing this item asked for | Firmware | ~~Device bring-up~~ |
| ~~OI-SWCI-40~~ | **CLOSED 2026-09-02 (§4.9).** ~~`np_sw02_platform_hal.h` single-sources 63 platform seams and the module headers single-source the other 30, so the definitions in `firmware/platform/` are compiler-checked. 62 of those 63 are still ALSO declared by an `extern` line inside the `.c` that calls them, so the compiler compares the header against the definition and not against the caller.~~ **Closed as the item specified — include the header, delete the local `extern`s — with the count corrected by measurement: 56 distinct seams across 59 declaration sites in 11 translation units, not 62 across twelve. Seven of the 63 have no caller in `hub_control` at all.** `grep -c 'extern .*_hal_' firmware/hub_control/**/*.c` now totals zero, as it does for `firmware/safety_mcu/src/*.c`. A parsed census over all 56 found **zero pre-existing disagreements** — nothing had drifted yet, which is the same result §4.4.1 got on SW-01 and the same argument for doing it before a driver exists. **What it would have cost was measured:** on the pre-change tree a caller declaring `np_mod_eeg_hal_read_impedance()` as returning `int`, where the definition returns `float`, compiled rc=0 **and linked rc=0** — the image CI gates on zero unresolved symbols would have carried it. Demonstrated by holding a mutation constant across the change (a drifted test double: rc=0, 0 warnings, 1/1 passed before; `error: conflicting types` after). Image byte-identical to phase 8's figures; host suites 31/31. **Scope limits recorded rather than buried:** the guarantee is ABI, not behaviour; a widened return type is caught at the definition site and in none of the three calling modules, `-Wconversion` being off (§4.4.1's negative result, reproduced); and the 84 headerless registry `extern`s found alongside are **not** covered, as OI-SWCI-43. Held by `scripts/check-platform-seam-decls.ts`, which guards the SW-01 contract too — that one had been asserted only in prose since 2026-08-10. | Firmware | Closed |
| OI-SWCI-41 | **Raised 2026-09-01 during phase 8 (§4.8.5); PARTIALLY CLOSED 2026-09-02 (§4.11) — the verification exists, the configuration step does not.** **Update 2026-12-22 (§4.17): the configuration step is written for the STM32N657. Open until it has run on the part, which waits for `OI-FWHUB-58`. The rest of this row describes the RT1062.** **There is still no board-level clock configuration in the SW-02 boot path.** `BOARD_BootClockRUN()` lives in the MCUX SDK's board files, which are not vendored because no NeurOne board exists to configure for, and writing one now would encode guesses about the crystal, the PLL loop filter and power-domain sequencing (§4.4). **What changed:** the missing driver is now a counted seam — `np_platform_clock_init()`, the 94th, and the first platform call the image makes — and `main()` verifies the result against the CCM (`SystemCoreClockUpdate()`) and against `configCPU_CLOCK_HZ` before the scheduler starts, halting into the safety-MCU cutoff path on any mismatch. This closes the half that was actually dangerous: a clock configured *wrongly* rescales every FreeRTOS interval uniformly — a 200 ms safety heartbeat becomes 227 ms at the SDK's own default clock — and stays inside the 1.5 s watchdog, so the interlock that would otherwise catch it does not fire. `np_app_clock_agreement_tests` asserts those figures and that the boot path still contains the check. **What remains:** a driver, not a decision. Needs a board. | Firmware | Device bring-up |
| OI-SWCI-42 | **Raised 2026-09-01 during phase 8 (§4.8.5); RE-SCOPED 2026-09-02 (phase 9, §4.10.6) — the blocker is gone, the placement is not.** As raised: SW-02's static footprint (162,436 B) exceeded the DTCM the MCUX SDK declares for this part (128 KiB), so `.bss` was placed in the application's own OCRAM2 staging reservation, costing the tightly-coupled path for `ucHeap` (65,536 B), HRV's `s_session_pool` (51,804 B) and `np_module_map`'s `s_map`/`s_nvram_scratch` (22,536 + 22,412 B). It recorded that enlarging DTCM "is a FlexRAM decision, not a linker-script one" and waited on OI-SWCI-39. **OI-SWCI-39 is closed and DTCM is 524,288 B, so 162,436 B now fits three times over** — the original question, *which* buffers deserve DTCM, was a rationing question and there is nothing left to ration. `.bss` nonetheless stays in the staging reservation, deliberately: DTCM exists only if three register writes to silicon nobody has run behave as IMXRT1060RM says, and with `.bss` there a partition that failed to take effect would take the heap, every task stack and every static buffer with it, presenting as arbitrary corruption rather than as an immediate fault in `Reset_Handler`. **What now gates this item is one bench confirmation that the partition took effect, not a decision nobody has made.** After that it is a one-line change of the `.bss` output region | Firmware | — |
| OI-SWCI-41 | **Raised 2026-09-01 during phase 8 (§4.8.5).** **There is no board-level clock configuration in the SW-02 boot path.** `BOARD_BootClockRUN()` lives in the MCUX SDK's board files, which are not vendored because no NeurOne board exists to configure for. The vendored `SystemInit()` disables the watchdogs, enables the I-cache and sets `SystemCoreClock` to the SDK's `DEFAULT_SYSTEM_CLOCK`; it does **not** bring the PLLs up to the 600 MHz `FreeRTOSConfig.h` declares as `configCPU_CLOCK_HZ`. Every FreeRTOS tick, timeout and the 200 ms safety heartbeat interval is therefore derived from a clock nothing establishes. Not build-gating and not fixable without a board: recorded so the gap is not rediscovered on a bench. | Firmware | Device bring-up |
| OI-SWCI-42 | **Raised 2026-09-01 during phase 8 (§4.8.5); re-scoped 2026-09-02 (phase 9, §4.10.6); CLOSED 2026-09-03 (phase 10, §4.12).** As raised, the item asked *which buffers deserve DTCM*, on a record that re-measurement did not support (§4.11.1): the "162,436 B static footprint" was `.data` + `.bss` + the 8 KiB MSP stack, double-counting a section the linker script already places — the real figure is **154,244 B**; and two of its four named largest contributors, `np_module_map`'s `s_map` and `s_nvram_scratch` (44,948 B together), are dropped by `--gc-sections` and were in no image at phase 8 or since. Its stated cost also named an L1 D-cache that `SystemInit()` never enables, which `firmware/vendor/cmsis_core/VERSION` already said in as many words. **The question is answered for the one buffer it could be answered for.** `ucHeap` (65,536 B) is in `.dtcm_bss` in DTCM: every FreeRTOS task stack is cut from it, which makes its memory class a property of the calling convention rather than a hypothesis about a workload, and it fits the 128 KiB the **default eFuse partition** provides — so it needs nothing from OI-SWCI-39's register writes, and §4.10.6's corruption-vs-fault objection does not reach it (the stack pinned at `0x20080000` already faults first). `NP_DTCM_GUARANTEED_SIZE` and its link assert keep it there. The other 88,404 B of `.bss` stays in OCRAM2 for §4.10.6's reason, and moving any of it is now one attribute per buffer once the bench confirms the partition | Firmware | Closed |
| OI-SWCI-43 | **Raised 2026-09-02 while closing OI-SWCI-40 (§4.9.4).** **84 symbols are declared by an `extern` inside a `.c` that NO header declares at all** — the `np_mod_*_{init,detect,control,shutdown,telemetry}` registration entry points of 17 module drivers, plus `np_ed25519_verify`, which does have a header (`np_crypto.h`) and is one line from the same fix the 56 seams just got. This is the module-registry idiom and several files state it in as many words (*"module drivers expose no per-module header"*), so it is a deliberate design position and not an oversight — but it is the OI-SWCI-18/40 hazard with the mitigation *absent* rather than merely unused: there is no second declaration to disagree with, so a registry entry point whose definition drifts from every caller's guess compiles and links exactly as the closed items' worst case did. Deliberately out of scope for the §4.9 gate, which reports only seams a header already declares: with nothing to compare against, the only assertion available is "a header ought to exist", which is a design decision about how the registry publishes its modules rather than a build property. Closing it means either a per-module header for 17 drivers or one registry header declaring the vtable entry points, and that choice interacts with the hub cluster-controller fan-out (OI-HUB-C01..C19) still being unimplemented. **Update 2026-09-26 (GitHub #446, §6.10):** not closed. Six of the fourteen registry modules exist only as stubs in `firmware/platform/src/np_platform_stub.c`, and `np_mod_stim_tests.c` defines test doubles. A registry header therefore decides what they include, which is OI-HUB-C01..C19 design rather than CI | Firmware | — |
| ~~OI-SWCI-44~~ | ~~**Raised 2026-09-02 during phase 9 (§4.10.7); authored as OI-SWCI-43 and renumbered on rebase, as this revision itself was (see the header note).** PR #310 took 43 for the undeclared-`extern` family above. The two are unrelated. `np_config.h` declares `NP_SCRATCH_SRAM_BASE` = `0x20270000` and `NP_SCRATCH_SRAM_SIZE` = 64 KiB — a window that lies **inside** `.app_staging` (`0x20210000`–`0x2027DFFF`) and overlaps the bootloader's 8 KiB stack at the top of OCRAM2. Nothing references either; they are residue of the pre-Defect-C map (§4.3), where OCRAM was believed to have room the derivation later showed it does not. Harmless while unused and a trap the moment someone uses them — a scratch buffer placed there would be overwritten by the next application image the bootloader stages, after signature verification passed, which is Defect C's failure mode with a different cause. Flagged in place rather than deleted: phase 9's subject was a different memory map, and removing constants is a reviewed decision, not a side effect. The fix is deletion unless someone can name the consumer~~ **CLOSED 2026-09-26 (GitHub #446, §6.10)** — deleted. A repository-wide search found no reference in any source, header, linker script or test. `np_config.h` now records that OCRAM2 has no scratch window, and that scratch storage is eMMC. The host suite passes 49/49. The cross-build legs confirm the rest in CI | Firmware | — |
| OI-SWCI-45 | **Raised 2026-09-03 during phase 10 (§4.12.1); CLOSED 2026-09-08 (phase 11, §4.14).** As raised: **the L1 D-cache is never enabled, and the record assumed it was** — `SystemInit()` enables the I-cache only, nothing calls `SCB_EnableDCache()`, so the 88,404 B in OCRAM2 is reached by **uncached** bus access and the recorded cost was an understatement. Re-measurement found the count one short: there were **five** statements of the wrong fact, not four, and the fifth is `app_imxrt1062.ld`'s own `.bss` rationale — while the likeliest origin of all of them is the vendored `system_MIMXRT1062.c`'s comment *"Enable instruction and data caches"* sitting above code that enables one. **Decision: the D-cache stays OFF**, and the four things enabling it has to arrive with are named — MPU region attributes (nothing configures the MPU, so the ARMv7-M default map makes all of OCRAM2 write-back write-allocate), cache maintenance around every DMA buffer (none exists, because no DMA does), the staging handover (**OI-SWCI-15**, which had been asking for the same clean since 2026-08-09), and a board. **The value of enabling it also shrank the day before the item was raised**: TCM does not go through L1, so §4.12's move of `ucHeap` put every task stack outside the decision, leaving 105,820 B of OCRAM2 data of which 58.6 % of the `.bss` half is one unprofiled buffer. What is new is that the state is no longer an omission: `np_app_cache.h` states it once, `np_app_cache_assert_state()` reads `SCB->CCR` as the first statement of `main()` and halts on mismatch, a host suite holds the header, the vendored startup and the CMSIS SOUP record against each other, and CI censuses the linked image — the only check that catches a `SCB_EnableDCache()` arriving from anywhere the host suite does not probe. Revisiting needs a bench, not new reasoning | Firmware | Closed |
| ~~OI-SWCI-46~~ | **Raised 2026-09-03 during phase 10 (§4.12.2); CLOSED 2026-09-08 (§4.13) — by deleting the demand, not building the supply.** ~~No external LPSDR4 SDRAM is established, and code already places data in it.~~ The item scoped the answer as "SEMC configuration plus a region"; it is neither, and three measurements say so. **There is no part** — no BOM line in `NP-COST-001`, no schematic, no pinout, no timing set — so a SEMC sequence would be invented register values for silicon nobody has run, and selecting the part is a hardware decision with BOM, layout, EMF and §4.5 power consequences rather than a firmware one. **The name may not denote anything this processor can talk to**: `MIMXRT1062.h` declares one external-memory controller, SEMC, whose SDRAM interface is single-data-rate over an 8- or 16-bit port (`SEMC_SDRAMCR0_PS`), and no DDR/LPDDR controller peripheral at all — split out as OI-SWCI-47 rather than resolved here, because CLAUDE.md §4 is locked. **And the whole demand fits on-chip several times over**: `s_source_power` (9,788 B) + the weight matrix `np_hd_config.h` sizes (205,548 B) = 215,336 B, against a measured 312,716 B free in the staging region and ~439 KB of unallocated established DTCM — a 32 MB part would have carried 0.64 % of itself. `s_source_power` is an ordinary static in `.bss` now (not DTCM — §4.12.3's rule stands), which also puts it inside the one span the vendored startup zeroes, where the orphaned `.lpsdr4` never was. The `.lpsdr4` ASSERT stays as a permanent tripwire and gains the `KEEP()` §4.12.2 could not afford: measured, §4.12.2's script links an unreachable `.lpsdr4` buffer green and §4.13's fails the link | Firmware | ~~Device bring-up~~ |
| OI-SWCI-47 | **Raised 2026-09-08 during §4.13.2.** **CLAUDE.md §4.1 and `docs/ABBREVIATIONS.md` both state 32 MB of external "LPSDR4" as a hardware fact, and three things in the record disagree with it.** No SDRAM appears in any BOM — `NP-COST-001` has no memory line at all — so the part is unpriced as well as unselected. The vendored device layer declares exactly one external-memory controller, **SEMC** (`SEMC_BASE = 0x402F0000`), with an SDR SDRAM interface over an 8- or 16-bit port (`SEMC_SDRAMCR0_PS`: *0b0..8bit / 0b1..16bit*) and no MMDC or other DRAM controller peripheral anywhere in the header — so if "LPSDR4" means LPDDR4, this processor has no controller for it at any price; if it means low-power SDR SDRAM, the name is non-standard and the spelling is what caused `.lpsdr4` to look like a region someone had declared. And §4.13.3 measured SW-02's entire stated demand for it at 215,336 B, which fits on-chip with 312,716 B of staging free — so nothing in the firmware needs the part to exist. **The decision is whether §4.1 keeps a 32 MB external memory at all**, and if it does, which part and under what name; a 16-bit bus is ~40 signals at up to 166 MHz beside a µV EEG front end inside the §4.3 shielding claim, with BOM, layout and refresh-power consequences reaching §4.5. Not resolved in firmware: §4 is locked, and firmware not needing the memory is not the same claim as the hardware not having it | Hardware / Systems engineering | CLAUDE.md §4.1 accuracy; any SW-02 use of external memory |
| OI-SWCI-48 | **Raised 2026-09-08 during phase 11 (§4.14.8); authored as OI-SWCI-47 and renumbered on rebase, as this revision itself was (see the header note).** PR #322 took 47 for the 32 MB LPSDR4 claim in the same CLAUDE.md §4.1 line. **The two are siblings and neither subsumes the other:** 47 asks whether a part named there exists, this one asks whether a load figure stated beside it was ever measured. **CLAUDE.md §4.1's "~1.1% CPU at full load (98.9% headroom for future ML)" is supported by no measurement in this repository, in either direction.** OI-SWCI-45 named it as an interaction, correctly: an uncached OCRAM2 data path for 105,820 B of `.bss` and `.rodata` is exactly the kind of thing such a figure would have to account for, and §4.13 declined to move it because that would replace one unmeasured number with another. It is already load-bearing beyond §4.1 — `docs/np_feas_fnirs_001.md` §3 cites "~98.9% idle" to argue an fNIRS modality fits the processor budget. Not answerable today for the same reason as the cache benefit: the image traps a few hundred instructions into `main()` and no board exists. What would answer it is one profiling run on a board, against a session doing real work, with the cache state stated alongside the number so the two cannot drift apart again | Firmware / Systems | Device bring-up |
| OI-SWCI-49 | **Raised 2026-09-25 with the safety-MCU [IWDG](GLOSSARY.md#iwdg) (`NP-RISK-002` OI-RISK2-05, GitHub #437).** `np_hal_iwdg.c` starts the IWDG immediately before the main loop at **1,000 ms nominal** (`NP_SAFETY_IWDG_TIMEOUT_MS`; ~941–1,085 ms across the [LSI](GLOSSARY.md#lsi)'s 29.5–34 kHz spread). The value is **provisional**. It must exceed the main loop's worst-case iteration, and no WCET for that loop has ever been measured: it contains an Ed25519 verify (`np_session_sig_verify()`) and a flash page erase (40 ms max). On silicon: (i) measure the worst-case iteration, including a signature verify and an NV rotation; (ii) show the IWDG running, i.e. that a deliberately stalled loop resets and every enable reads disabled after reset, and record that latency for `NP-FMEA-001` OI-FMEA-01; (iii) set the timeout to about 2× the measured WCET, and consider the window option (WINR) once a minimum iteration time is known. The host test covers the timeout arithmetic and the refresh key only, because the fake register file cannot observe the start key | Firmware / Safety HW | G1 |
| ~~OI-SWCI-50~~ | **CLOSED 2026-09-27 (Rev 28, §6.12.4): the context is required.** The `Safety` ruleset requires it, and the manifest comparison is empty. — Rev 27: **DECIDED 2026-09-27 (§6.12): require it. In-repo half done; open until Steve applies the ruleset (§6.12.3) and the read-only diff is empty.** The precondition below was met: 44/44 green under gcc ASan + UBSan on PR #478 and on `main` `9a55773`. `ci/required-checks.txt` lists the context and the job carries the warning. — As raised: **Raised 2026-09-27 with §6.11 (`NP-SOUP-LFS-001` `OI-LFS-13`).** `CMake host tests (Class B, ASan + UBSan)` runs on every in-scope PR but is **not a required context**, so a sanitizer finding shows red and blocks nothing. Decide whether to require it. Requiring it means, in one operation (§6.7.8): add the line to `ci/required-checks.txt`, add the in-file "required-status-check CONTEXT" warning to the job (`check-ci-scope.ts` correspondence C demands both), and add the context to the `Safety` ruleset. **Recommended once the first Linux gcc run is green**, since it is the only Class B check that fails on UB by design and not by luck | Steve | — |
| ~~OI-SWCI-51~~ | **CLOSED 2026-11-21 (the principal): `codeql.yml` and `dependency-scan.yml` keep what they have; twelve workflows have the last-green base (counted 2026-11-25 from the `--resolve-base` call sites, after `ios-ci.yml` and `windows-ci.yml` were deleted).** ~~**Raised 2026-10-14 with §6.15; narrowed 2026-10-28 (Rev 36).** The last-green diff base now covers thirteen of the repository's workflows. It does not cover `codeql.yml` (per-language `analyze` jobs: whether GitHub's code-scanning check accepts a category that was not re-analysed on the new head has to be established before a security scanner skips one) or `dependency-scan.yml` (its `paths:` list uses `**/` and `*` shapes `ci-changed-scope.sh` rejects). Both only gained a `concurrency` group. **Read 2026-11-21:** the ten converted workflows (the nine and `simulator-ci.yml`) were each read over their 30 most recent pull-request runs. Four runs failed, `android-ci.yml` three times in `Gradle unit tests` and `kotlin-ios-ci.yml` once in `Compile Kotlin iOS targets and build iosApp`. None failed in a scope job, so the clause that they were untested on GitHub is retired. **`dependency-scan.yml`: decided 2026-11-21 (the principal): it keeps its `paths:` filter.** Converting it would need a third pattern shape (`prefix/**/name` and `**/name`) taught to both `ci-changed-scope.sh` and `check-ci-scope.ts`, each with self-tests, and the saving is only for pull requests that already touch a dependency declaration. It reopens if a dependency-scan run on a pull request that already touches a dependency declaration becomes a cost worth cutting, and the third shape is then taught to both parsers first. **`codeql.yml`: decided 2026-11-21 (the principal): it stays as it is, on the merge base.** The question was not settled, and is not needed to keep it as it is: the session's token could not read it, because `GET /code-scanning/analyses` returned 403 (`Resource not accessible by integration`). The `Safety` ruleset had no `code_scanning` rule when read on 2026-11-11 (§6.17), so the scanner does not gate a merge. That lowers the cost of a wrong guess and does not answer the question. Reopens if the Swift or Kotlin analysis cost becomes a problem, and then someone with security-events read access settles the question first by listing the analyses of the merge ref of a pull request whose later push skipped a language.~~ | Quality / Firmware | — |
| ~~OI-SWCI-52~~ | **CLOSED 2026-11-11 (§6.17).** `ci-changed-scope.sh --self-test` runs `np_resolve_base` against a stub `gh`: thirteen cases, the four named here among them, and nine single mutations of the function each fail one. ~~**Raised 2026-10-14 with §6.15.5.** The `gh api` lookup in `np_resolve_base` has no self-test. Only the candidate selection does. Add a stub `gh` to `--self-test` covering a found head, no head, a failing call and a head from another repository~~ | Quality | — |
| ~~OI-SWCI-53~~ | **CLOSED 2026-11-21 (§6.18.4): not acceptable; the `Safety` ruleset requires a branch to be up to date before it merges (`strict: true`, the principal).** ~~**Raised 2026-10-14 with §6.15.3 item 2.** A green run tested the pull request merged with `main` as it was then, and a later push that changes nothing in scope does not re-test it against a `main` that has since moved. Decide whether that is acceptable given the push to `main` and `build-all.yml`, or whether a candidate older than the last move of the base should be refused~~ | Quality | 2026-11-21 |
| OI-SWCI-54 | **Raised 2026-11-11 with §6.17 (GitHub #446).** Five settings on the `main` ruleset are in force and decided by no record, or were decided before something changed: the revision App's bypass in mode `always` (it can push to `main` with no pull request); which contexts beyond the ten are required (no privacy gate is); `require_extra_approval_for_unattributed_changes: true`; the `copilot_code_review` rule; and `strict_required_status_checks_policy: false` (`OI-SWCI-53`). `ci/main-ruleset.json` states what GitHub holds today and `check-main-ruleset.ts --live` reports any change to it. The questions, the options and the runbook are `docs/human-input/oi-swci-54-main-ruleset.md`. Also open under this item: the first run of the `main-ruleset-live` job on GitHub, and confirming that `Integration 5585393` is the App `RevNumberFixer`. **2026-11-21 (§6.18):** Q2 answered for one context, `reporting paths cannot leak a sensitive predicate (§5.1)`; the tree half is done, and the ruleset half (§6.18.3 steps 2 to 5), the rest of set P and Q1, Q3, Q4 and Q5 are open. **2026-11-21 (§6.18.4):** the context is in force; Q5 answered B (`strict: true`) and `OI-SWCI-53` closed. Open: ~~§6.18.3 step 5,~~ the rest of set P, Q1, Q3, Q4 and the App id (step 5 observed on #1002, recorded 2026-11-24) **2026-11-22 (§6.20): Q5 answered again: `strict: false`, with the merge hold (`main is green, or this PR is up to date with main`) in force while `main` is red; replaces option B. The settings half is §6.20.3 steps 4 and 5.** **2026-11-24 (§6.21): Q1 B, Q2 B (set P), Q3 A, Q4 A and Q5 A answered (the principal). The tree half is done, the audit for Q1 is built, and Q3, Q4 and Q5 change no setting. Open: the ruleset half of Q2 (§6.21.4 steps 3 to 5), the App id, and the first run of the `main-ruleset-live` job.** **2026-11-25 (§6.21.5): the App id is confirmed (the principal) and the ruleset half of Q2 is in force (read live: `--live --require-bypass` printed `OK`). Open: the first run of `main-pushes-audit` and of the `main-ruleset-live` job.** **2026-11-25 (§6.21.5): the audit read from a session with the fixed script reports 3 commits by the revision App that touch `CLAUDE.md`.** **2026-11-26 (§6.21.6): decided (the principal): `CLAUDE.md` is allowed beside `docs/`, declared as `allowed_paths` and checked against `assign-revisions.yml`. **2026-11-26 (§6.21.5): the first manual Build All run passed all 6 jobs, `main-pushes-audit` and `main-ruleset-live` included; `main-ruleset-live` cannot see the bypass list with the job's token, so the weekly job does not compare it (the principal read the log); open and undecided: a token that can, and until then the manual `--live --require-bypass` run is the check.** | Steve | — |
| OI-SWCI-55 | **Raised 2026-11-22 with §6.19.** The tree half of a merge queue is in (the `merge_group` trigger on the four workflows that hold required contexts, the merge-group diff base, the two guards in the queue, and correspondence C and rule R7 to keep it so). **2026-11-22 (§6.19.4): deferred.** GitHub offers the queue only on organization-owned repositories, and this one is owned by a personal account; the principal chose to keep `strict: true` and not to move it for now. Open until the repository is organization-owned: §6.19.3 steps 2 to 5 (switch the queue on with merge method `MERGE`; Q6, whether `strict` stays on; record the queue's parameters in `ci/main-ruleset.json`; observe one pull request through the queue) | Steve | — |
| OI-SWCI-56 | **Raised 2026-12-02 with §6.22; both parts decided by the principal 2026-12-02.** (1) The relevance lists are written by hand. **Decided: a CI check keeps them current**, built as §6.22.9: a weekly traced dispatch from `build-all.yml` compares each list with the files its jobs open, both ways, and the wiring is checked on every pull request. Open until the first traced runs are observed on GitHub and their findings resolved, and while the macOS and Windows jobs of `desktop-package.yml` and `kotlin-ios-ci.yml` are not traced (`fs_usage` on macOS is one shape). (2) `codeql.yml`, `dependency-scan.yml`, `build-all.yml` and `crate-release-watch.yml` run without a changed file by earlier decisions. **Decided: all four stay as they are, as exceptions to the rule** (§6.22.7 item 4) | Quality (the principal) | — |
| OI-SWCI-57 | **Raised 2026-12-03 with §6.23.** Since 2026-12-02 GitHub blocks `pull_request_target` on public repositories by default, and `main-health.yml`'s runs on it ended `startup_failure`, holding #1212 with the required status pending overnight. **Decided and applied (the principal, 2026-12-03):** a repository Actions event policy, *Main Health Check Allowed*, allows `pull_request_target`, `workflow_run` and `workflow_dispatch` for `main-health.yml` alone. **Observed 2026-12-03:** a `pull_request_target` run and a `workflow_run` run of *Main health* succeed under the policy (§6.23.4 item 2). **Open:** the condition of §6.23.3 (no pull-request code, no added write permission, no secret on a `pull_request_target` job) is enforced only by review; a check on the workflow is the proposed answer, not decided. | Steve | — |
| OI-SWCI-58 | **Raised 2026-12-25 from the hardware program's document review; checked against `main` `4f7d3b594`. The safety MCU's provisional pin map gives six ADC inputs to pins that already have another job, and one thermal input names the wrong ADC channel.** Pins and channels were read from ST's STM32G071x8/xB datasheet, DS12232 Rev 5 (June 2025), Table 12. Nothing is changed by this row. **(a) Impedance sense against SPI1, confirmed.** `np_safety_config.h:49-50` puts SPI1, the heartbeat link, on PA4 to PA7. Lines 408 to 413 put `NP_IMP0_ADC_CH` to `NP_IMP3_ADC_CH` on `GPIOA` channels 4 to 7, the same four pins. `np_hal_imp_configure()` (`np_hal_impedance.c:143-145`) switches all four to analog whichever channel is asked for. It does not run at boot: `np_hal_spi_slave_init()` runs at `np_safety_main.c:281`, and the switch happens at the first impedance check (`np_safety_main.c:441`, `:529`; `np_impedance_check.c:208`), once, with nothing that restores SPI1 before a reset. *Result:* the first request for [VNS](GLOSSARY.md#vns), [tDCS](GLOSSARY.md#tdcs), [BES](GLOSSARY.md#bes)/tACS or [cervical VNS](GLOSSARY.md#tcvns) after a reset ends the SPI link. No later frame can arrive, so the 1.5 s watchdog clears every enable. **This is fail-safe:** the requested electrical channel is never enabled, because `np_impedance_check_gate()` clears it in the same loop pass and only a new heartbeat can grant it again. Any other line already granted (cranial PBM, for example) stays on until the watchdog, at most 1.5 s, and then goes off. **But none of the four electrical modalities can ever run**, and the ohms read are the levels of SPI lines. **(b) Cervical VNS electrodes against two enable lines, confirmed.** `NP_IMP_CVNS_L_ADC_CH` 8 and `NP_IMP_CVNS_R_ADC_CH` 9 (lines 414 and 415) are PB0 and PB1, which are `NP_EN_BES_PIN` and `NP_EN_TDCS_PIN` (lines 116 to 119). The driver never sets those two pins to analog, so the enables still work, but the hub's per-electrode report is the level of two enable lines. **A board wired to this map is not shown to be fail-safe:** the enables are active-LOW, and the sense divider's 10 kΩ reference leg goes to ground, so it could pull an enable LOW, which is *enabled*, depending on the pull-up (`OI-SWCI-27`). **(c) Fifth cranial NTC, confirmed (found in this check).** `NP_NTC4` is PB11 with ADC channel 12 (lines 290 to 292). PB11 is `ADC_IN15`; ST's own driver (`stm32g0xx_ll_adc.h`) gives channel 12 to the internal temperature sensor, which this firmware never switches on. So cranial sense domain 4 does not read its thermistor. **Not fail-safe:** the count is undefined, and a high count reads as cold, which does not cut. The other four cranial domains and the hub NTC are not affected. **(d) Hub NTC, suspected and cleared.** `NP_NTC5` is PB12 with channel 16, which is correct. **Why nothing caught it:** `test_no_pin_collisions` (`np_hal_platform_tests.c`) checks only the enable lines, no test compares an ADC channel with its pin, and `np_safety_config.h:112` states that PA4 is "SPI1 NSS only". **The map cannot be repaired by moving the sense inputs alone.** The part has 14 external ADC inputs on a 48-pin package, all taken by this map, and 16 on a 64-pin one (PC4 and PC5 more), while the impedance check needs six. SPI1 or enable lines have to move to pins with no ADC input. The ~25 I/O of `NP-HW-HUB-001` §7.2.3 and `OI-HUB-C20` counts no impedance input and no excitation output. **Not checked:** ST's reference manual RM0444 (too large to fetch) for what an analog-mode pin reads back; the result in (a) does not depend on it. No hardware exists, so nothing was measured. **Related:** `OI-SWCI-34` (the impedance front end is undesigned), `OI-SWCI-28` (NTC pins), `OI-HUB-C20` (package), `NP-FMEA-001` FMEA-M08-04 (an enable sharing a pin; its earlier PA4 case was fixed), UC-009, UC-010. **Closes when:** (1) EE and Safety settle one pin map in which every function has its own pin on the chosen package and every ADC channel matches its pin in DS12232 Table 12, with the impedance inputs in `OI-HUB-C20`'s I/O list; (2) `np_safety_config.h` matches it, under Class C change control; (3) a host test fails when two functions share a pin or a channel does not match its pin; (4) Safety has decided whether `NP-FMEA-001` needs new failure modes for (a) to (c) | EE Lead + Safety (pin map); Firmware (Class C change, approved by the principal) | Hub PCB Rev C schematic; `OI-HUB-C20`; G1 |

## 8. Traceability

| Requirement | Source | Verified by |
|-------------|--------|-------------|
| SW-02 Class B firmware **compiles** for i.MX RT1062 | NP-SW-001 Rev 3 | `firmware-cross-build.yml` — `main-firmware` job, **gating since phase 5 (§6.6)**. Covers every SW-02 translation unit under `-Wall -Wextra -Werror`; 86 of 86 targets, 0 errors, 0 warnings. Read this row as written: it is a compile guarantee, **not** an assertion that an SW-02 image exists **As of phase 8 this row is no longer the strongest claim this leg makes** — see the links row below; it is kept because compilation under `-Wall -Wextra -Werror` is a separate requirement from linking and is still separately verified. |
| SW-02 Class B firmware **links** into an image | NP-SW-001 Rev 3 | **VERIFIED — phase 8 (§4.8), OI-SWCI-21 closed.** `firmware-cross-build.yml` — `main-firmware` job: `Build` links `np_application.elf`, then `Report image sizes` asserts an exact ELF count, `Assert the SW-02 image fits its budgets` checks the loadable `.bin` against the bootloader's 440 KiB reservation, and `Assert the SW-02 image is whole and free of test doubles` asserts **0 undefined symbols**, no `tests/` object in the link map, and that the platform trap layer is actually in the image. Measured 2026-09-01: 0 unresolved from a starting 102; `.bin` 48,208 B (10.7 %). **Read for exactly what it claims — the image links, it does not run** (§4.8.4). |
| SW-01 Class C firmware **compiles** for STM32G071 | NP-SW-001 Rev 3 | `safety-mcu-ci.yml` — `cross-build` job, step `Compile (all Class C translation units)`, target `np_safety_mcu_objs`, **gating since phase 4 (§6.5)**. Covers all 18 Class C translation units under `-Wall -Wextra -Werror` — the 10 application modules plus the 8 platform TUs added at phase 7. Read this row as written: it is a compile guarantee, and the link is the row below |
| SW-01 Class C firmware **links** into an image | NP-SW-001 Rev 3 | **VERIFIED — phase 7 (§4.4.2), OI-SWCI-17 closed.** `safety-mcu-ci.yml` — `cross-build` job, step `Link (np_safety_mcu image)`, **gating**. Evidence is the artifact, not the exit status: `Report image size` asserts exactly one `np_safety_mcu.elf` exists and is >4 KB, then reports `arm-none-eabi-size`; `Assert image fits its budgets` fails on flash >80 % or static SRAM >50 %; `Assert no test double reached the image` fails if any `tests/*.c.obj` appears in the link map (np_safety_hal.h rule 2) or if any `np_hal_*` symbol is still undefined. Measured 2026-08-11: 54,140 B ELF, 35,960 B flash (27.4 %), 824 B SRAM (2.2 %), **0** undefined. Region overflow and stack exhaustion fail the link itself, via the `MEMORY` block and the `ASSERT` in `startup/stm32g071_flash.ld` |
| SW-01 platform-layer **behaviour** (enable polarity, fail-safe directions) | §4.4.2 | `safety-mcu-ci.yml` — `host-tests` job, `np_hal_platform_tests`. Compiles the real `platform/*.c` sources against a plain-C register file and asserts on the register writes. **Verified by mutation**: inverted polarity → 3 failures; deleted `BSRR` preset → 2; dropped OTP erased-state translation → 1; permissive SPI classifier → 6. This row exists because the link proves the symbols exist and proves nothing about what they do |
| Vendored CMSIS is byte-exact from its named upstream tags | §9.3 obligation 2 | `firmware/vendor/cmsis_core/VERSION` and `firmware/vendor/cmsis_device_g0/VERSION` — per-file SHA-256, verified against an independent second download by `cmp` |
| Class C SOUP anomaly lists evaluated for hazard contribution | IEC 62304 §7.1.2; §9.4 | **NP-SOUP-CMSIS-001 Rev 1** — method, per-item assessment, and stated residuals; bound to the pinned tags and voided by moving either |
| `GPIOA`/`GPIOB` resolve to the correct STM32G071 addresses | §4.1, phase 4 | `objdump` on `np_gpio_mgr.c.obj` — `0x50000000`/`0x50000400` (§6.5). A compile alone proves resolution, not correctness |
| Bootloader fits its OCRAM allocation | `bootloader_imxrt1062.ld` ASSERT | `firmware-cross-build.yml` — bootloader leg, **gating since phase 3 (§6.4)**. The `ASSERT` fails the link, the link failure fails the job, and the job now fails the run |
| The FlexRAM partition the memory map assumes is **established by code**, not by eFuses | §4.10, phase 9; OI-SWCI-39 | **Retired 2026-12-23 with the i.MX RT1062's code** (§4.10); the STM32N657's map is checked by §4.18's CI step. As it stood: **VERIFIED — four independent checks.** `np_bootloader_flexram_tests` (GPR17/GPR14 encodings against hand-worked oracles) · `np_app_link_agreement_tests` (`np_config.h` against both linker scripts) · three link-time `ASSERT`s in `bootloader_imxrt1062.ld` · `firmware-cross-build.yml` steps `Assert the bootloader establishes the FlexRAM partition` (the call survived `--gc-sections`) and `Assert the SW-02 image matches the established DTCM partition` (`__StackTop` against the bank count in `np_config.h`) |
| Host-native logic verified (Class B, 27 targets) | NP-SW-001 Rev 3 | `firmware-cross-build.yml` — `host-tests` job. 24th target `np_app_link_agreement_tests` added at phase 8 (§4.8.3); 25th `np_bootloader_flexram_tests` at phase 9 (§4.10.5); 26th `np_app_clock_agreement_tests` at §4.11; 27th `np_app_cache_agreement_tests` at §4.14. **This row and the one below read 25 and 32 until phase 11** — stale from §4.11 onward, which is the count-in-prose failure §4.10.5 and `firmware/CMakeLists.txt` both warn about, here in the traceability table itself. The authoritative figures are the `NP_*_TEST_COUNT` env vars, asserted against a live `ctest` enumeration |
| Host-native logic verified (Class C, 7 targets) | NP-SW-001 Rev 3 | `safety-mcu-ci.yml` — `host-tests` job. Seventh target `np_hal_platform_tests` added at phase 7 (§4.4.2) |
| Host-test partition remains complete (7 + 27 = 34) | OI-SWCI-09 | `build-all.yml` — `host-tests-all` partition guard, weekly, asserted against a live `ctest` enumeration rather than a comment. Moved 7 + 21 = 28 → 7 + 22 = 29 → 7 + 23 = 30 → 7 + 24 = 31 at phase 8 (`np_app_link_agreement_tests`, §4.8.3) → **7 + 25 = 32** at phase 9 (`np_bootloader_flexram_tests`, §4.10.5). **This row read `7 + 24 = 31` while `build-all.yml` itself said `30`** — the guard was asserting a number the document had already moved past, and had been failing every Monday since phase 8. Corrected at phase 9 (§4.10.7); raised against OI-SWCI-37 |
| A cross-compile or host-test regression cannot be merged to `main` | §6, phase 6 | `Safety` ruleset (`16412379`) — `required_status_checks` over seven contexts, **applied 2026-08-10** (§6.7.8). An eighth, `CMake host tests (Class B, ASan + UBSan)`, was **applied 2026-09-27** (§6.12.4, `OI-SWCI-50`). Read this row with its limit: it binds the **pull-request** path only. ~~A direct push to `main` still bypasses every check, because `Safety` carries no `pull_request` rule — OI-SWCI-22~~ Since 2026-09-27 `Safety` also carries a `pull_request` rule, and the admin bypass applies only to pull requests (§6.13.5, OI-SWCI-22 closed), so there is no direct-push path |
| An out-of-scope PR is not blocked by checks it never needed to run | §5.0, phase 6 | Job-level `if:` on every gated job, so out-of-scope jobs report `skipped` rather than not reporting. Measured: a docs-only PR carries five required contexts at `SKIPPED` and reads `CLEAN` (§6.7.5) |
| A push that touches nothing in scope does not rebuild what an earlier green push built | §6.15, PR #592 | `ci-changed-scope.sh --self-test` (nine `np_last_green_base` cases) for which base is trusted; the `changes` job logs of PR #592 (§6.15.4) for the workflows. The API lookup itself has no self-test (`OI-SWCI-52`) |
| The relevance list that decides what to skip is itself checked | §6.7.2 | `changes` job — `ci-changed-scope.sh --self-test` (matcher semantics), `--check-tree` (every pattern resolves to something tracked), and per-workflow scope assertions. All three gate, because `Class B scope` and `Class C scope` are required contexts |
| Bootloader supplies its own freestanding `memcpy`/`memset` | §4.2, phase 1 | `np_bootloader_mem_tests`; `objdump` body check in §4.2 |
| Application staging area is sized by the linker, not by C | §4.3, phase 2 | `np_bootloader_app_image_tests` (parses the linker script); `nm`/`objdump` checks in §6.3 |
| OCRAM is tiled exactly by bootloader + staging + stack | §4.3, phase 2 | **Retired 2026-12-23 with that linker script;** §4.18 has the STM32N657's. As it stood: `bootloader_imxrt1062.ld` `ASSERT`s (`_app_staging_start`, `_app_staging_end`) — link-time |
| The application image is linked for the address the bootloader stages it at | §4.8.3 | `app_imxrt1062.ld` `ASSERT(__isr_vector_start == NP_APP_IMAGE_ORIGIN)` at link time, plus `nm` on the artifact: `__isr_vector` = `0x20210000` = `ORIGIN(OCRAM) + _app_load_offset`. |
| The two linker scripts agree about the staging reservation | §4.8.3 | `np_app_link_agreement_tests` — parses both scripts, re-derives the bootloader's size from its three declared terms, and asserts the region line is written in terms of the checked constants. Falsified by six mutations, including the one that makes the constants decoration. |
| Every SW-02 platform seam is accounted for, and none is a driver | §4.8.4 | `firmware/cmake/np_platform_census.cmake` in the build (equality against `NP_SW02_PLATFORM_SYMBOL_COUNT`), re-run independently by `firmware-cross-build.yml`. Falsified in both directions: mutating the constant fails; deleting one trap fails twice, at the census and at the link. |
| The L1 cache state the SW-02 image assumes is the state it runs under | §4.14, phase 11; OI-SWCI-45 | **VERIFIED — three checks, one per failure mode.** `np_app_cache_agreement_tests` holds `np_app_cache.h`, the vendored `SystemInit()` and `firmware/vendor/cmsis_core/VERSION` against each other and probes the boot path's *code*; `firmware-cross-build.yml` step `Assert the SW-02 L1 cache state` censuses the linked image for D-cache maintenance in `SCB+0x25C..0x274`, with two positive controls so a blinded census fails rather than reassures; and on the device `np_app_cache_assert_state()` reads `SCB->CCR` as the first statement of `main()` and halts into the safety-MCU cutoff on either mismatch. Falsified in five directions (§4.14.7), including the one only the image census catches |
| Vendored MCUX SDK is byte-exact from its named upstream tag | §9.3 obligation 2 | **Retired 2026-12-23: the component is removed.** As it stood: `firmware/vendor/mcux_sdk/VERSION` — per-file SHA-256, two independent downloads compared with `diff -r`. The five CMSIS files vendored at phase 4 were re-fetched and re-compared at the same time: all still identical, so the tag has not moved under the record. |
| Every SW-02 library is built for Cortex-M7, hard float | §4.8.1 | The link itself: `--whole-archive` puts every SW-02 translation unit in the image, and ld rejects a float-ABI mismatch. This is what caught `np_crypto` and `np_ota_state` compiling as ARMv4T soft-float; `readelf -A` is the direct check. |

## 9. Vendoring decision (closes OI-SWCI-01)

**Decision (2026-08-08, Steve Hickman): vendor SDKs in-tree in all cases.** No build-time fetching of MCUX SDK, STM32G0 CMSIS/HAL, or any future third-party SDK.

### 9.1 Rationale

A build that reaches the network is not reproducible, and a medical-device build that reaches the network has a supply-chain surface that has to be assessed and re-assessed. Vendoring makes the exact bytes that went into a release part of the design record, reviewable in a diff and recoverable from the repository alone. It is also what the repo already does twice over, so this is consistency rather than novelty.

### 9.2 Existing precedents to follow

| Component | Location | SOUP record | Class |
|-----------|----------|-------------|-------|
| FreeRTOS-Kernel V11.3.0 | `firmware/vendor/freertos/` | `VERSION` + `README-NEURONE.md`; NP-SW-001 §9.4 | SW-02 Class B |
| Monocypher 4.0.2 | `firmware/crypto/vendor/monocypher/` | `VERSION` (IEC 62304 §8.1.2 header, per-file provenance) | Class B + Class C |
| **ARM CMSIS-Core(M) 5.6.0** (CMSIS_5 `5.9.0`) | `firmware/vendor/cmsis_core/` | `VERSION` + `README-NEURONE.md`; NP-SW-001 §9.4; **anomaly review NP-SOUP-CMSIS-001 §3** | **SW-01 Class C** |
| **ST CMSIS-Device STM32G0 `v1.4.5`** | `firmware/vendor/cmsis_device_g0/` | `VERSION` + `README-NEURONE.md`; NP-SW-001 §9.4; **anomaly review NP-SOUP-CMSIS-001 §4** | **SW-01 Class C** |
| **[NXP](GLOSSARY.md#nxp) MCUX SDK 2.16.0** — MIMXRT1062 device layer | **Removed 2026-12-23** (was `firmware/vendor/mcux_sdk/`) | NP-SW-001 §9.4, retired row | was SW-02 Class B |
| **littlefs `v2.11.3`** | `firmware/vendor/littlefs/` | `VERSION` + `README-NEURONE.md`; NP-SW-001 §9.4; **hazard analysis NP-SOUP-LFS-001 Rev 3**; **§7.1.2 evaluation performed — NP-SOUP-LFS-001 §11**; power-loss verification §12 | SW-02 Class B — **conditionally**, see NP-SOUP-LFS-001 §6.2 |

The littlefs row was added 2026-09-14 (closing `OI-LFS-01`) and is the first row here that does
**not** follow the obligation-5 pattern in either direction. It is Class B, so §9.3 obligation 5 does
not attach — but `NP-SOUP-LFS-001` requires the §7.1.2 evaluation for this component anyway, because
unlike MCUX its Class B argument is a property of the *caller* rather than of the component
(`NP-SOUP-LFS-001` §6.2, `REQ-LFS-01`). Two consequences a later reader should not have to
reconstruct. **A `VERSION` record here is complete without a current evaluation and incomplete
without a pointer to why one is owed** — this one named `OI-LFS-02` explicitly, and stated what the
vendoring did *not* establish, because a populated vendor directory reads as an answer. And **the
"intentionally NOT vendored" list carries a reason the other rows' lists do not**: upstream's own
test suite is excluded precisely because the defective SOUP cell this whole record replaced cited it
as NeurOne's verification. Vendoring it would make that citation look discharged.

**Update 2026-09-14 — `OI-LFS-02` closed, and the pattern this row establishes changed shape.**
`NP-SOUP-LFS-001` Rev 3 §11 performs the evaluation and §12 runs the power-loss test, so the
`VERSION` record now carries a *performed* evaluation rather than a pointer to an owed one. **The
part worth carrying to the next vendored component is what replaced the missing notice**: the record
does not simply drop the warning, it states the boundary of what was verified — the test interrupts
the `struct lfs_config` contract and not the eMMC beneath it (`OI-LFS-07`). A discharged obligation
that leaves a narrower one behind should say so in the same place the broad one was stated, or the
next reader infers the wrong scope from the absence. The exclusion of upstream's test suite also
paid off exactly as intended: the power-loss injector is `firmware/hub_control/tests/np_lfs_powerbd.c`,
NeurOne's own, and `np_lfs_powerloss_tests` is a NeurOne target — nothing in this row cites work
somebody else ran.

*The next four paragraphs are history: the MCUX component was removed on 2026-12-23 with the i.MX RT1062 (`OI-FWHUB-55`).*

The MCUX row was added by phase 8 (2026-09-01, closing OI-SWCI-20) and is the first component
vendored for SW-02 since FreeRTOS. Three things about it are worth reading off the table rather than
discovering later.

**It carries no §7.1.2 anomaly evaluation, and that is the class rather than an omission.**
Obligation 5 below attaches the recorded evaluation to Class C SOUP; this component is compiled into
`np_application` and into nothing else. That is a *reachability* claim, so it is stated with the
check that makes it observable — `firmware/safety_mcu/` is a separate CMake project whose toolchain
file and include paths never mention MIMXRT1062 — and with the standing obligation that if the claim
ever stops holding, the evaluation must exist before that change lands.

**The CMSIS-Core row above served two SW items until 2026-12-23, when its Cortex-M7 headers were removed.** `MIMXRT1062.h` includes `core_cm7.h`, so the
Cortex-M7 core header and `cachel1_armv7.h` went into the existing `firmware/vendor/cmsis_core/`
rather than into a second copy under the MCUX directory. The alternative was four byte-identical
duplicates of the core-agnostic headers, and two copies of one component is worse than one component
serving two SW items: it doubles the surface to justify and makes a tag bump something that can be
applied to one copy and not the other. `core_cm0plus.h` reaches SW-01 only and `core_cm7.h` SW-02
only, so the Class C and Class B subsets stay disjoint at the file level. That record was revised at
the same time to say all of this; the anomaly review NP-SOUP-CMSIS-001 Rev 1 did **not** change
scope, because neither added file is on SW-01's include path.

**One thing was deliberately refused, and it is the entry a later reader is most likely to
second-guess: none of the SDK's linker scripts were taken.** Every MCUX script for this part links
`.text` at `0x60002400` for execution in place from FlexSPI NOR flash. NeurOne has no FlexSPI
application image — the bootloader reads the application out of an eMMC bank into OCRAM staging and
jumps through the vector table it finds there. A vendored script that places the image at
`0x60000000` is not a starting point to adapt; it is a plausible-looking file that would put the
image somewhere the bootloader never looks. See §4.8.2 and §4.8.3.

The bottom two rows were added by phase 4 (2026-08-09) and are the first components vendored under this decision. They follow the FreeRTOS template — byte-exact subset of a named tag, plus an explicit "intentionally NOT vendored" list — and add two things the Class C bar required that neither precedent carries: **per-file SHA-256**, so "byte-exact" is checkable offline rather than asserted, and a **separate versioned anomaly-review record** (§9.4 obligation 5 below).

The FreeRTOS record is the stronger template because it does two things the new SDKs also need: it declares a **byte-exact subset** of a named upstream tag, and it declares explicitly what was **intentionally not vendored** and why. The second half is what stops a later reader assuming an omission is an oversight.

### 9.3 Obligations this creates

Vendoring is not just copying files in. Each SDK brought in under this decision needs:

1. **A `VERSION` SOUP record** in the vendored directory, following the Monocypher header format — component, version, upstream URL, exact tag, license, SW item, IEC 62304 class, vendoring date.
2. **A byte-exact subset from a named upstream tag**, with the "intentionally NOT vendored" list spelled out, per the FreeRTOS pattern. Vendor only what the build actually needs — a full vendor SDK is large, and pulling all of it in would bloat the repository and widen the SOUP surface for no benefit.
3. **A SOUP entry in NP-SW-001**, alongside the existing §9.4 FreeRTOS entry.
4. **A document-register entry** in `docs/status/document-register.md`.
5. **For Class C components only: a recorded IEC 62304 §7.1.2 anomaly evaluation** — added 2026-08-09 when phase 4 made this concrete. §9.4 below already flagged the obligation; what phase 4 establishes is the *form*. It is a separate, versioned, attributable document (NP-SOUP-CMSIS-001 is the first), not a line in the `VERSION` file, because it must state its method and its residual limitations to be worth anything, and because it is bound to the pinned version rather than to the component — moving a tag voids the evaluation and requires a new revision. A `VERSION` record without a resolvable pointer to a current evaluation is an incomplete Class C SOUP record.

### 9.4 Consequence worth flagging: the STM32G0 CMSIS/HAL is Class C SOUP

The two existing vendored components are Class B (FreeRTOS) and Class B + C (Monocypher, already handled as such). **The STM32G0 CMSIS/HAL headers feed the safety MCU, which is SW-01 Class C** — the software that owns every stimulation enable GPIO.

SOUP in Class C software carries a higher bar under IEC 62304 than the Class B case: the anomaly-list evaluation under §7.1.2 applies, and the published anomaly list for the SDK version has to be reviewed for defects that could contribute to a hazardous situation, with the review recorded. That is a real activity with a real cost, and it is a consequence of this decision rather than a consequence of the CI work that surfaced it.

Two things follow. First, vendor the **narrowest possible subset** for the safety MCU — the register/bit definitions `np_safety_config.h` actually needs, not the whole HAL, since every vendored file is SOUP surface that has to be justified. Second, whether to vendor CMSIS device headers only (register definitions, essentially a hardware description) versus the full ST HAL drivers (substantive third-party logic) is a genuine engineering choice with different Class C consequences, and should be decided deliberately rather than by whichever is easier to copy. This is raised as OI-SWCI-06.

> **Resolved at phase 4 (2026-08-09) — OI-SWCI-06 closed: device headers only.** Both instructions above were followed and both paid off, which is worth recording because the cost of the Class C bar was the argument for taking them seriously.
>
> The vendored surface is **eight header files across two components**, contributing no translation unit to the image. The ST HAL and LL drivers are excluded on evidence rather than preference: SW-01 makes zero `HAL_*` and zero `LL_*` calls under word-boundary matching. `USE_HAL_DRIVER` was removed from the build in the same change, having turned from inert into a hard failure the moment a device header existed in-tree.
>
> The anomaly evaluation is **NP-SOUP-CMSIS-001 Rev 1**, and its principal finding vindicates the narrowness instruction directly: CMSIS_5 carried 188 open issues at review, and essentially all of them sit in DSP, NN, RTOS2, DAP, SVDConv and Pack — components that were not vendored. The anomaly surface follows the subset, not the repository. Had the full HAL and driver bodies been taken "because they were easier to copy", that evaluation would have been a substantially larger and less conclusive piece of work.
>
> One thing this section did not anticipate: vendoring closed Defect A but did **not** produce a linkable image, because Defect E (§4.4) leaves the SW-01 platform layer unwritten. The SOUP decision was never the only thing between the Class C firmware and a working build — see the corrected phase-4 criterion in §6.

### 9.5 What this unblocks

Phases 4 and 5 in §6 are no longer blocked on a decision — they are now ordinary work items, gated only on the vendoring being performed to the standard in §9.3. Phase 0 (the workflow itself) never depended on this and can proceed independently.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 38 | 2026-11-11 | NeurOne Software Engineering | **New §6.17: the expected protection of `main` and its comparison with GitHub (rules R1 to R6 and L1 to L8), the three settings changes that had left no record (§6.13.5's "one bypass entry" and "refused for every actor" are superseded), and what is not established. §7: `OI-SWCI-52` closed, `OI-SWCI-54` raised, `OI-SWCI-10` updated.** |
| 39 | 2026-11-21 | NeurOne Tooling | **§5.0.2 CI-Scan-Paths table: `check-redaction-shape.ts` also reads `docs/status/pending-decisions.md`, to fail a known violation whose open item is closed (OI-PRIV-40 (NP-PRIV-ANALYSIS-004)).** |
| 40 | 2026-11-21 | NeurOne Tooling | **New §6.18: `reporting paths cannot leak a sensitive predicate (§5.1)` joins `ci/required-checks.txt` and carries the in-file warning; why it is safe to require, what it does not catch (two PRs each green against an older `main`, which is Q5), and the runbook. `OI-SWCI-54` row updated; it stays open.** |
| 41 | 2026-11-21 | NeurOne Tooling | **New §6.18.4: the redaction-shape context applied; `strict_required_status_checks_policy` is `true` (OI-SWCI-54 Q5 option B, the principal), so `ci/main-ruleset.json` says `true`; why and the cost. OI-SWCI-53 closed; OI-SWCI-54 row updated and still open.** |
| 42 | 2026-11-22 | NeurOne Tooling | **New §6.19: the four workflows holding required contexts trigger on `merge_group`; `ci-changed-scope.sh` diffs a merge group against its `base_sha` and never a last-green base; the revision-fragment and wavelength-register guards run in the queue (merge method `MERGE`); correspondence C requires the trigger; `check-main-ruleset.ts` R7 and L5 cover a `merge_queue` rule; the settings runbook (§6.19.3) and Q6 on `strict`. OI-SWCI-55 raised; no setting changed.** |
| 43 | 2026-11-22 | NeurOne Tooling | **§6.19.3 notes the merge queue is offered only on organization-owned repositories; new §6.19.4 records the options and the principal's choice to keep `strict: true` for now (OI-SWCI-55 deferred). New §6.20: `main-health.yml` and `scripts/main-health.ts` email the owner on each change of colour on `main` and post the required status `main is green, or this PR is up to date with main` (the up-to-date requirement while `main` is red); `ci/required-statuses.txt`; `check-ci-scope.ts` correspondence F and posted statuses in C; `check-main-ruleset.ts` reads both manifests; `ci-changed-scope.sh` diffs a push to `main` from its last green head; runbook §6.20.3. §6.18.4 marked replaced. OI-SWCI-10 closed; OI-SWCI-54 Q5 answered again (`strict: false` with the hold).** |
| 44 | 2026-11-22 | NeurOne Tooling | **New §6.20.5: the principal added the required status and unticked *Require branches to be up to date*; `--live` reported only the strict flag, which confirms the posted status is bound to GitHub Actions (§6.20.4 item 5 closed). `ci/main-ruleset.json` now says `strict: false`.** |
| 45 | 2026-11-25 | NeurOne Tooling | **§6.18.4 step 5 observed on #1002 (context `skipped`, PR `clean`, required per the principal's `--live` run); `OI-SWCI-54` row no longer lists step 5.** |
| 46 | 2026-11-24 | NeurOne Software Engineering | **§6.7 and §6.7.8: `windows-ci.yml` is deleted with the Windows project, and `ios-ci.yml` is struck as deleted with the SwiftUI app, in the lists of path-filtered workflows (`OI-UI-KMP-05`).** |
| 47 | 2026-11-24 | NeurOne Software Engineering | **New §6.21: Q1 B (audit of the App's pushes, `check-main-pushes.ts`), Q2 set P (`SHDR Schema Privacy Gate`, `Warranty No-Join Privacy Gate`), Q3 A, Q4 A, Q5 A; the OI-SWCI-54 row updated. The ruleset half of Q2 is the principal's. §7 and §6.15.3: OI-SWCI-51 closed (codeql.yml and dependency-scan.yml keep what they have).** |
| 48 | 2026-11-25 | NeurOne Software Engineering | **New §6.21.5: the ruleset half of Q2 is in force (read live on 2026-11-25), the App id `5585393` is `RevNumberFixer` (confirmed by the principal), and what is still open. §6.17 and the OI-SWCI-54 row updated. No workflow, script or setting changed.** |
| 49 | 2026-11-25 | NeurOne Tooling | **§6.20.5: step 2 (the sending account's secrets) and step 3 (a mail rule in Apple Mail and on the iPhone) are done, reported by the principal on 2026-11-25; step 6 stays open. §6.21.5 step 5: the first `main-pushes-audit` run stopped on a `TypeError` in `check-main-pushes.ts` (`jq` writes `previous_filename: null`); the script treats null as absent, with two new self-test cases; the audit's result is the next run after this merges.** |
| 50 | 2026-11-26 | NeurOne Software Engineering | **§6.21.3, §6.21.5, new §6.21.6 and the OI-SWCI-54 row: the audit's first real read found 3 commits by the revision App that touch CLAUDE.md; the principal decided to allow CLAUDE.md beside docs/. The allowance is `allowed_paths` on the App's bypass in ci/main-ruleset.json, and the offline mode fails a pull request where it differs from the paths assign-revisions.yml stages.** |
| 51 | 2026-11-26 | NeurOne Software Engineering | **§6.21.5 and the OI-SWCI-54 row: the first manual Build All run after #1077 passed all 6 jobs, main-pushes-audit and main-ruleset-live included. A duplicated copy of §6.21.5 is removed. No workflow, script or setting changed.** |
| 52 | 2026-11-26 | NeurOne Software Engineering | **§6.21.4, §6.21.5 and the OI-SWCI-54 row: the log of main-ruleset-live says the bypass list is not visible to the job's token, so the weekly job does not compare the bypass entries; --require-bypass is not added; a token that can read them is open and undecided. A line in §6.21.4 that the previous revision overwrote is restored. No workflow, script or setting changed.** |
| 53 | 2026-11-27 | NeurOne Software Engineering | **§5.6: CodeQL excludes vendored third-party code, `simulator/vendor/**`, and nothing else (`.github/codeql/codeql-config.yml`, `OI-PRIV-44`). The files are pinned by hash, so a finding cannot be fixed in place; they are reviewed through `NP-SOUP-SIM-001`. The first finding was `js/insecure-randomness` on Three.js `generateUUID`, a false positive.** |
| 54 | 2026-12-02 | NeurOne Software Engineering | **New §6.22 (§6.15.2, §6.15.3 item 3 and §6.18.4 noted; OI-SWCI-56 raised, both parts decided by the principal 2026-12-02): the rule that a workflow runs only when a file it reads changed, both ways. PR #1185 (three files under docs/) built the installers, both apps, both firmware images, the simulator and the web app, because the diff from its last green head held 54 files that were all `main`'s. On a pull request a job now also needs the branch's own diff to touch its list (`--branch-files`); pushes to `main` and merge groups are unchanged. The green base is compared by content, so a rebase no longer falls back to the merge base. Lists may exclude with `!` (matcher, `--check-tree`, `check-ci-scope.ts`). desktop-package, android-ci, kotlin-ios-ci, fleet-infra-ci, web-ci and simulator-ci (the last two traced under strace) lists re-derived: missed inputs added (the socket map everywhere, protocols/predefined and sync-locales.ts for packaging, firmware headers the JVM tests open), unread files excluded (other platforms' and test source sets). New §6.22.9: the lists are kept current by a check. `build-all.yml` dispatches ten workflows weekly with `trace_reads`; each job that checks out runs `.github/actions/trace-reads` (inotify on every tracked directory), and a last job compares the files read with each list both ways (`scripts/check-relevance-reads.ts`); the wiring is checked offline on every pull request. Not traced: `codeql.yml` (a decided exception), and the macOS and Windows jobs of `desktop-package.yml` and `kotlin-ios-ci.yml`. §6.22.7 item 4: `codeql.yml`, `dependency-scan.yml`, `build-all.yml` and `crate-release-watch.yml` stay as they are. Not yet observed on GitHub.** |
| 55 | 2026-12-01 | NeurOne Firmware Engineering | **§4.8.8 added: the first driven SW-02 seams. The factory reset's R-5 and R-7a seams run on the bootloader's eMMC driver, which `np_platform` compiles from its one source without its RPMB binding. The census, which counts traps only, goes from 133 to 130, falsified both ways, and no longer prints "0 driven" (`OI-RESET-01`).** |
| 56 | 2026-12-03 | NeurOne Software Engineering | **New §6.23 (§6.20.2 noted; OI-SWCI-57 raised, decided and applied by the principal 2026-12-03): since 2026-12-02 GitHub blocks `pull_request_target` on public repositories by default, so `main-health.yml`'s runs on it ended `startup_failure` and the required status `main is green, or this PR is up to date with main` sat pending on #1212 overnight; the options (policy, run by hand, `pull_request`, `workflow_run`, schedule) and the choice, a repository Actions event policy *Main Health Check Allowed* allowing `pull_request_target`, `workflow_run` and `workflow_dispatch` for `main-health.yml` alone; why it is safe and the condition that keeps it so (no pull-request code, no added write permission, no secret on a `pull_request_target` job), enforced only by review; both automatic triggers observed starting under the policy.** |
| 57 | 2026-12-03 | NeurOne Firmware Engineering | **§4.8.9 added: the four TRNG seams are driven on the bootloader's `np_trng.c`, which `np_platform` compiles from its one source; the census goes from 130 to 126, falsified at 127 (`OI-RESET-04`).** |
| 58 | 2026-12-03 | NeurOne Firmware Engineering | **§4.8.10 added: R-6's and R-7's seams are driven on `np_emmc_zero()`; the census goes from 126 to 124, falsified at 125 (`OI-RESET-02`, `OI-RESET-03`).** |
| 59 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 60 | 2026-12-06 | NeurOne Software Engineering | **§6.7: `web-ci.yml`'s job is renamed `TypeScript type-check + Vitest` and runs from the repository root over the shared TypeScript; its Vite build and `app/web` working directory are deleted with the React app.** |
| 61 | 2026-12-08 | NeurOne Software Engineering | **New §6.22.10 (§6.22.9 noted): a file a job reads only to copy it unchanged into what it builds is not in that job's relevance list. PR #1264 changed one user document and started the Android Gradle job, the desktop installers and the iOS build. The user documents leave the android-ci, kotlin-ios-ci and desktop-package lists as `# copied:` lines naming tooling-ci's new `user-docs` job, which stages them and checks the copy in seconds. `scripts/check-relevance-reads.ts` exempts a copied file from read-not-listed and checks each entry offline (its files exist, start no other job there, and start the named job); self-test 26 → 34. `stageUserDocs` now declares only the linked controlled documents as inputs. Not yet observed on GitHub.** |
| 62 | 2026-12-11 | NeurOne Software Engineering | **§6.16: .github/toolchain.json holds a terraform pin, the setup-toolchain action installs it through hashicorp/setup-terraform (wrapper off), and check-toolchain-pins.ts forbids that action and a terraform_version key in a workflow, with self-test cases; used by the read-log Terraform job of posthog-infra-ci.yml (OI-PRIV-47).** |
| 63 | 2026-12-12 | NeurOne Software Engineering | **§5.0.2: the declaration table lists every gate CI runs (sixty-two, eleven when the guard was added), each with the jobs that run it, what it checks in its own header's words and its `CI-Scan-Paths` as written; eight scripts that check without declaring a gate, and what neither table holds, follow it.** No gate or workflow changes. |
| 64 | 2026-12-12 | NeurOne Software Engineering | **§4.15.2: crypto_ed25519_check() checks the cofactored equation [8](S·B − H·A − R) = identity (Monocypher 4.0.2, crypto_eddsa_check_equation), so under a key A of order dividing 8 R = S·B verifies every message, under each of the fourteen encodings and not only the identity; it said cofactorless. Checked against the vendored source and by a host run (R the identity, S = 0: 256 random messages verified under each encoding, and a real key refused it). np_signature_key_is_small_order() and its seven entries are unchanged; the same wording is corrected in np_signature.h, np_signature.c and the T11 comment of np_bootloader_app_image_tests.c.** |
| 65 | 2026-12-12 | NeurOne Software Engineering | **New §4.8.11: the SW-02 platform census falls from 124 to 120 because firmware/anon/ is removed with its seams (NP-FW-ANON-001 OI-ANON-07), not because they were driven; §5.1's listing drops the firmware/anon/ path.** |
| 66 | 2026-12-14 | NeurOne Software Engineering | **§5.0.2: the declaration table gains `scripts/check-finite-volatile.ts`, run by `tooling-ci.yml` `finite-volatile` (sixty-three gates): `np_float_is_finite` still reads the float's bits through a `volatile`. It reads the source text, not the compiled code: LLVM 22 and later fold the plain bit test under `-ffast-math`, and the runner's clang 18 and gcc 13 do not, so no CI build can show the fold (`OI-SIMFW-31`).** |
| 67 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 68 | 2026-12-20 | NeurOne Software Engineering | **The gate table adds `scripts/check-conflict-markers.ts` (`tooling-ci.yml` `section-refs`, population `<tree>`): no tracked file holds a merge-conflict marker. A line starting with exactly seven of the same marker character (`<`, `>`, or the diff3 vertical bar) and then a space or the line's end fails, except inside a Markdown code fence or a binary file. Raised by #1482, whose unresolved conflict block in `NP-ACC-PRIORITY-001` §8 passed every other gate (#1490 removed it).** |
| 69 | 2026-12-21 | NeurOne Software Engineering | **§5.0.2: `scripts/check-unjustified-register.ts` runs with `--open-prs` on a pull request in `tooling-ci.yml` `unjustified-register`, which now has `pull-requests: read`: it also fails when another open pull request adds a `UC-nnn` row ID to `docs/status/unjustified-choices.md` that this one adds (#1495 and #1499 each added `UC-418`, 2026-12-20), and fails rather than passes when GitHub cannot be read.** |
| 70 | 2026-12-21 | NeurOne Software Engineering | **§5.0.2: `scripts/check-open-item-ids.ts` runs with `--open-prs` on a pull request in `tooling-ci.yml` `doc-naming`, which now has `pull-requests: read`: it also fails when another open pull request's fragment raises an open-item ID this one raises (#1477 and #1478 each raised `OI-FWHUB-53`; #1484 and #1481 each took `OI-FWHUB-54`), and fails rather than passes when GitHub cannot be read.** |
| 71 | 2026-12-21 | NeurOne Software Engineering | **The register row of `ci/test_warranty_registry_config.py`: it also checks that the registry's routes write no access-log line and that the logs keep the operator's retention (W4, W9; `OI-FLEET-01` (f)).** |
| 72 | 2026-12-22 | NeurOne Software Engineering | **New §6.20.6: every main-health alert from 2026-11-25 to 2026-12-21 (49) failed with `curl: (67) Login denied` and none was sent; the likely cause is the unquoted netrc line, which sends a password pasted with spaces only up to its first space (measured with curl 8.5.0). `scripts/main-health.ts` now quotes and escapes each netrc token (three self-test cases). §6.20.3 step 2 says to enter the app password without its spaces; §6.20.5 step 6 notes that no email has been sent. Open until a change of colour on `main` ends `sent:`.** |
| 73 | 2026-12-22 | NeurOne Software Engineering | **§5.0.2: the gate table adds `scripts/check-id-collisions.ts` (`tooling-ci.yml` `doc-naming`, `--open-prs` on a pull request, population `docs/**`). req-trace files a second definition of a requirement ID as a verification note of the first, so two pull requests that each took the next `REQ-X-NN` both merged green; the gate compares the IDs this pull request defines anew with those every other open pull request's diff defines anew (a requirement ID across documents, a `RISK-NN` or other ID within its document), and fails rather than passes when GitHub cannot be read.** |
| 74 | 2026-12-22 | NeurOne Software Engineering | **§5.0.2: the `check-wavelength-register.ts` row adds its `--open-prs` run on a pull request. Rules A and B see one tree, so two pull requests in flight that each appended `1.1` to `common/npps/wavelength-rules-register.json` both passed, and the second met the first's row only after it merged; renumbering a release changes the shipped set's stated version and its test as well as the row. Rule C reads every other open pull request's register at its head and compares the releases neither base has: one version with two sets, or one set under two versions, fails; one row in both (a stacked pull request) and two different new releases are noted. It fails rather than passes when GitHub cannot be read.** |
| 75 | 2026-12-22 | NeurOne Software Engineering | **§5.0.2: the `check-id-collisions.ts` row reads "a requirement or risk ID across documents". `RISK-NN` and `RISK-<AREA>-NN` are one register: NP-RISK-002 carried NP-RISK-001's `RISK-01` to `RISK-26` into NP-RISK-003 and NP-RISK-004 under the same IDs, and `RISK-25`'s register entry is in NP-FW-CVNS-001. The gate keyed a risk ID by its document, so `RISK-27` added to NP-RISK-003 by one pull request and to NP-RISK-004 by another passed; it now keys it by the ID, and also reads a risk defined by a heading that opens with the ID and a dash, or ends with a dash and the ID (`## 13. Risk Register Entry — RISK-25`).** |
| 76 | 2026-12-22 | NeurOne Firmware Engineering | **§4.16 added: `np_application` moves to the ST STM32N657 (the principal, 2026-12-22). Its memory map, what the ported boot loader must do, the 600 MHz clock and the check that it was reached, what fails closed until its driver is written, and what changed in the CI checks and coverage floors.** |
| 77 | 2026-12-22 | NeurOne Software Engineering | **§5.0.2: the `check-id-collisions.ts` row reads "a requirement, risk or FAI item ID across documents". FAI items are numbered `FAI-<GROUP><NN>` (NP-FAI-001 §3), often with no hyphen before the number (`FAI-M01`, `FAI-TC04a`, `FAI-HD01`, `FAI-CV01`), and the gate's ID pattern needed one, so it saw none of the `FAI-M`, `FAI-TC`, `FAI-HD` or `FAI-CV` items: two pull requests that each added `FAI-HD05` passed. It now reads an FAI item in either form, from a table row or from a heading that opens with it and a dash (`### 12.1 FAI-HD01 — …`), and keys it by the ID: a group lives in its owning document and an item restated elsewhere keeps its ID (`FAI-IPX-02` in NP-FAI-001 and NP-QMS-DC-001).** |
| 78 | 2026-12-22 | NeurOne Firmware Engineering | **§4.17 added: the 600 MHz clock setup from the crystal, how it was checked and what is not known. §4.16.2: the bootloader sets the core supply. OI-SWCI-41 updated: the configuration step is written and has not run on the part.** |
| 79 | 2026-12-23 | NeurOne Firmware Engineering | **§4.18 added: `np_bootloader` for the STM32N657. Its memory map and size limit, the start-up and hand-over order, three defects found in the old code, what fails closed until it is built, the changed checks and the bench checks. §4.16: which of the application's demands are met.** |
| 80 | 2026-12-23 | NeurOne Firmware Engineering | **§4.19 added: the store for the two flags that survive a warm reset, why the backup registers, how it is opened, what a cleared store means, and the bench checks. §4.16.4 and §4.18.4: the store is built.** |
| 81 | 2026-12-23 | NeurOne Firmware Engineering | **§4.16.4 and §4.18.4: the random number driver is written.** |
| 82 | 2026-12-23 | NeurOne Firmware Engineering | **§4.20 added: the STM32N657 eMMC driver, why the CPU moves the data, what happens after a failure, three defects of the old driver, how it was checked and what only a bench can show. §4.16.4 and §4.18.4: the driver is built and waits for the board.** |
| 83 | 2026-12-23 | NeurOne Software Engineering | **§5.0.2: the `check-id-collisions.ts` row reads "a requirement, risk, FAI item or HFE-R ID across documents". NP-HFE-002 §8 defines `HFE-R-01` to `HFE-R-17`, and other documents cite them bare (NP-HFE-001 names "HFE-R-01..15", NP-HW-EEGNET-001 `HFE-R-05`), so an `HFE-R` number is one ID wherever it is written. The gate compared it within its document only: `HFE-R-18` added to NP-HFE-001 by one pull request and to NP-HFE-002 by another passed. It now keys it by the ID, as it does a requirement, risk or FAI item.** |
| 84 | 2026-12-23 | NeurOne Firmware Engineering | **§4.21 added: the bootloader's locked-part check, the RPMB key's register code and self-test, the seal at the hand-over, the changed checks and the bench checks. §4.18.4: the RPMB key is built.** |
| 85 | 2026-12-23 | NeurOne Firmware Engineering | **§4.18: the hand-over's fifth step names the RPMB key's seal, which is built (§4.21).** |
| 86 | 2026-12-23 | NeurOne Firmware Engineering | **§4.22 added: ST ES0620 Rev 5 read against the port, the crystal's settling wait and how it was checked. §5.0.2: the declaration table gains `scripts/check-n657-errata.ts`, run by `tooling-ci.yml` `n657-errata`.** |
| 87 | 2026-12-23 | NeurOne Firmware Engineering | **§4.20: the pins' supply is a condition the board declares, because the part cannot monitor it (ST ES0620 §2.2.29); ST's fixed output compensation is applied; the reason the clock source stays at its reset value; one bench check added. §4.22: the rows for §2.2.29, §2.2.20 and §2.2.19 say what the eMMC driver now does.** |
| 88 | 2026-12-23 | NeurOne Firmware Engineering | **§4.10 is history: the i.MX RT1062's FlexRAM code, its test and the bootloader's linker script for that part are removed. The two rows that verified them are marked retired.** |
| 89 | 2026-12-23 | NeurOne Firmware Engineering | **§4.16, §8, §9.2 and §9.3: the vendored MCUX SDK is removed. Its rows are marked retired and its paragraphs as history.** |
| 90 | 2026-12-23 | NeurOne Firmware Engineering | **§4.22: the provisional choice of silicon revision, X only, is stated.** |
| 91 | 2026-12-23 | NeurOne Firmware Engineering | **§4.16 and §9.2: the ARM_CM7 port and the Cortex-M7 headers are recorded as removed.** |
| 92 | 2026-12-25 | NeurOne Systems Engineering | **Open items: OI-SWCI-58 raised. The impedance sense inputs share PA4 to PA7 with SPI1 and PB0 and PB1 with the BES and tDCS enables, and NP_NTC4 names ADC channel 12 where PB11 is channel 15 (ST DS12232 Rev 5, Table 12). No firmware or pin assignment changed.** |
| 93 | 2027-01-01 | NeurOne Firmware Engineering | **§5.0.2: the declaration table gains scripts/check-retained-store.ts, run by tooling-ci.yml lfs-caller-rules: nothing outlives a factory reset unless admitted by name (REQ-FWHUB-148).** |
| 94 | 2026-12-31 | NeurOne Software Engineering | **§5.0.2: the gate table gains `scripts/check-prediction-catalogue.ts` (`tooling-ci.yml` `consumable-triggers`; OI-PRIV-126, SWR-PF-03 (e)).** |
| 95 | 2027-01-01 | NeurOne Software Engineering | **§6.22.9, after the first traced web-ci dispatch (2026-12-03). That run's comparison step failed because `gh api` refused a job log holding terminal escape sequences. It now passes `--allow-escape-sequences`, falling back without it on an older `gh`, and strips colour codes before parsing. The run's trace held all 2085 tracked files, because its golden check's `git diff -- <path>` refreshed a racily clean index and rehashed every file. `.github/actions/trace-reads` now waits into the next second and runs `git update-index --refresh` before it watches. Self-test 26 → 28 cases, the new tracer case falsified by removing the refresh.** |
