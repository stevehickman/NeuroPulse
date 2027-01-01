# Running the NeurOne test harness

**For:** partner developers, test laboratories and auditors who need to reproduce [NeurOne](../GLOSSARY.md#neurone)'s automated tests. It says what each set of
tests covers, the commands that run it, how to read the result, and what a result does and does not prove.

**Status:** DRAFT, awaiting review by [the principal](../GLOSSARY.md#the-principal) (CEO); written from the project's continuous-integration set-up on 2026-12-01. Commands are copied from the build
definitions; check them against the project's current workflow files if a command fails.

## What the harness is

Four sets of automated tests, all run on an ordinary computer with no helmet:

| Set | What it tests | Counts as verification of the device? |
|-----|---------------|----------------------------------------|
| **Firmware host tests** | The helmet firmware's logic, built for your computer and run by `ctest` | **Yes**, together with hardware tests; the safety processor's tests are the Class C set |
| **Simulator scenario suites and bridge tests** | The firmware driving simulated tiles, and the simulator's web server and page | **No.** Development tests only; never verification evidence |
| **App tests** | The shared app's rules, protocol engine and screens (Gradle) | Supports the app's own verification |
| **Repository checks** | Scripts that check documents, requirements traceability, security and consistency rules | A gate on the project, not a test of the device |

**A pass in this harness is not a clinical or safety claim.** Nothing here touches a person or a real helmet.

## What you need

| For | Install |
|-----|---------|
| Firmware host tests and simulator suites | `cmake`, `ninja-build`, a C compiler (`gcc`) |
| Simulator bridge and page tests | Node.js, Bun, and the project's one built file (`scripts/build-npps-wasm.sh`, which needs [Rust](../GLOSSARY.md#rust)) |
| App tests | [JDK](../GLOSSARY.md#jdk) 17, Rust, Bun, and Gradle; the Android part also needs the Android [SDK](../GLOSSARY.md#sdk) and [NDK](../GLOSSARY.md#ndk) |
| Repository checks | Bun |

## Procedure 1: firmware host tests

From the project's top folder:

```bash
cmake -B build/host-tests -G Ninja -DCMAKE_BUILD_TYPE=Debug -DNP_BUILD_TESTS=ON -DCMAKE_CROSSCOMPILING=OFF firmware
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure --no-tests=error
```

**Pass:** every test passes and none is skipped; `ctest` ends "100% tests passed". **Fail:** any failure, or "no tests were found". The
set is split into a Class C group (the safety processor) and a Class B group (the [main processor](../GLOSSARY.md#main-processor)); the project holds the split in
`ci/host-test-partition.txt`, and a test that belongs to neither group is itself a failure.

## Procedure 2: simulator scenario suites and bridge tests

```bash
cmake -B build/sim -G Ninja -DCMAKE_BUILD_TYPE=Debug -DNP_BUILD_TESTS=ON -DNP_BUILD_SIM=ON -DCMAKE_CROSSCOMPILING=OFF firmware
cmake --build build/sim --target np_sim_run_tests np_sim_pbm_spike
scripts/build-npps-wasm.sh
(cd simulator/server && bun install --frozen-lockfile)
(cd simulator && NP_SIM_FW_BIN="$PWD/../build/sim/platform_sim/np_sim_pbm_spike" \
   node --test --test-reporter=tap server/*.test.js js/*.test.mjs)
```

**Pass:** every scenario suite prints `ALL PASS (0 failures)`, no line begins `FAIL`, and the node run ends with `# fail 0` **and**
`# skipped 0`. **Important:** without `NP_SIM_FW_BIN` the end-to-end cases skip and the command still exits 0, so **a skip is a failure**.
Check the summary lines, not only the exit status.

## Procedure 3: app tests

From `app/android`:

```bash
gradle :core:jvmTest :cloudstore:jvmTest :cloudauth:jvmTest :core:wasmJsNodeTest :shared:desktopTest :desktop:test :web:compileKotlinWasmJs
gradle :app:testDebugUnitTest      # needs the Android SDK
```

**Pass:** `BUILD SUCCESSFUL` and no failed tests in the reports. The desktop tests need `libdbus-1-dev` and `pkg-config` on Linux.

## Procedure 4: repository checks

From the project's top folder, run the checks you need, for example:

```bash
bun scripts/req-trace.ts --check        # every test names the requirement it verifies
bun scripts/check-ci-scope.ts           # the build's coverage rules agree with each other
```

**Pass:** exit status 0 and the script's own PASS line. A check that fails on an unchanged copy of the project's main branch is not caused
by your change: say so, and report it.

## Recording a run

Record, for each set: the project version (the commit), the date, the operating system and tool versions, the exact command, and the
final summary lines (the `ctest` percentage, the suite count of `ALL PASS`, the `# fail` and `# skipped` counts, `BUILD SUCCESSFUL`). Keep
the full log. **Never include health data**; the harness uses none.

## If you adapt a scenario to a real bench rig

A scenario written for the simulator can be re-run on a bench rig with real hardware, but a rig changes what is safe. A scenario run
against real hardware **must not make the helmet believe a driven emitter is stopped, or a hot module cool**: it may inject only for
modules the rig does not have, and the rig refuses an injection aimed at a module backed by real hardware. A rig that produces evidence
must itself be validated under the quality system. If you are unsure, do not run it on hardware.
