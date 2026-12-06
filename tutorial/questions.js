/*
 * NeurOne codebase tutorial: the question bank.
 *
 * Every answer here was checked against the file its `cite` names, on origin/main at 5693d066 (2026-12-06). When the code or the rule
 * moves, the question is wrong: fix it in the same change (see tutorial/README.md, "Keeping it true").
 *
 * Text fields are plain text with two inline marks: `code` and **bold**. Question types:
 *   single  one right option (answer: index)
 *   multi   a set of right options, graded as a set (answer: [indices])
 *   order   options listed in the CORRECT order; the page shuffles them
 *   walk    a multi-step scenario; each step is a single-choice question with its own explanation
 */
window.TUTORIAL_MODULES = [
  /* ───────────────────────────────────────────────────────────── 1. CODE ── */
  {
    id: "code",
    title: "Reading the code",
    blurb: "Firmware C, the Rust core, the Kotlin consent engine: what the code actually does.",
    why: "Most of what is safety-critical here lives in a few hundred lines that read simply and are not simple. The safety MCU's main loop is a carefully ordered pipeline in which one line out of place energises a channel. The consent store keys on transitions, not values. These questions make you read the code the way a reviewer must: what does this line rely on, and what breaks if it moves?",
    read: ["firmware/safety_mcu/src/np_safety_main.c", "firmware/safety_mcu/src/np_spi_watchdog.c", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt", "common/npps-core/README.md"],
    questions: [
      {
        id: "code-grant", type: "single",
        prompt: "In the safety MCU, many functions *clear* bits in `granted_mask`. Exactly one place *grants* them. Which?",
        options: ["`np_gpio_mgr_apply()`, which writes the GPIO", "`np_spi_watchdog_tick()`, on a valid, live heartbeat", "`np_tier_identity_gate()`, which knows which lines the unit owns", "`np_charge_monitor_tick()`, after the session budget is checked"],
        answer: 1,
        explain: "`np_spi_watchdog_tick()` sets `granted_mask = requested_mask & NP_SAFETY_EN_ALL_MASK` when no all-channel fault is active. Every gate that runs after it (thermal, impedance, geometry, declaration, tier, charge) only removes bits. The comment above the tier gate says it outright: \"Nothing below adds a bit.\" That one-way property is what makes the gate order reviewable.",
        cite: ["firmware/safety_mcu/src/np_spi_watchdog.c (grant)", "firmware/safety_mcu/src/np_safety_main.c (tier-gate comment)"]
      },
      {
        id: "code-replay", type: "single",
        prompt: "A heartbeat frame arrives with correct magic and both checksums, but its sequence counter repeats the previous frame (a replay). What does the safety MCU do?",
        options: ["Acts on it and resets the watchdog: it is well formed", "Does not act on it and does not reset the watchdog, but still counts its commanded current toward the charge integral", "Ignores it entirely, charge accounting included", "Latches FAULT and cuts all stimulation"],
        answer: 1,
        explain: "`valid_frame` (well formed) and `live_frame` (well formed AND sequence-accepted) are separate flags. Only a live frame updates the request and resets the watchdog. The charge accumulation is gated on `valid_frame`, so a replay is still counted, because \"over-counting is the safe direction\" (OI-FMEA-12 (a), FMEA-M02-03).",
        cite: ["firmware/safety_mcu/src/np_safety_main.c (extended heartbeat block)"]
      },
      {
        id: "code-allchannel", type: "multi",
        prompt: "Which status bits make `np_spi_watchdog_tick()` grant **nothing**, on every channel? Select all that apply.",
        options: ["`NP_SAFETY_STATUS_FAULT`", "`NP_SAFETY_STATUS_THERMAL`", "`NP_SAFETY_STATUS_CHARGE`", "`NP_SAFETY_STATUS_SIG_PENDING`", "`NP_SAFETY_STATUS_CARDIAC`", "`NP_SAFETY_STATUS_WATCHDOG`"],
        answer: [0, 1, 2, 3],
        explain: "The all-channel set is FAULT, THERMAL, CHARGE and SIG_PENDING. CARDIAC is deliberately **not** all-channel: it withholds only `NP_CARDIAC_BLOCK_MASK` (cervical VNS) while still keeping CUTOFF set. WATCHDOG is excluded because the same function clears it on a valid beat. Including it would block the grant in the very tick that clears it.",
        cite: ["firmware/safety_mcu/src/np_spi_watchdog.c", "firmware/safety_mcu/include/np_safety_config.h (NP_CARDIAC_BLOCK_MASK)"]
      },
      {
        id: "code-packed", type: "single",
        prompt: "Before calling `np_charge_monitor_phase_tick()`, the main loop copies `rx.current_ua[]` into a local `uint32_t beat_ua[]`. Why not pass `&rx.current_ua[0]`?",
        options: ["To snapshot the values so an ISR cannot change them mid-check", "`rx` is `__attribute__((packed))`: its members have alignment 1, and a `uint32_t*` to one is an unaligned-pointer hazard on Cortex-M", "To convert from microamps to milliamps", "To zero-fill channels beyond `channel_count`, which is the only reason"],
        answer: 1,
        explain: "Reading a packed member by value is fine (the compiler emits safe loads), so the accumulate loop does that. Taking its address yields an under-aligned pointer (`-Waddress-of-packed-member`). The copy also zero-fills channels beyond `channel_count`, but that is a side benefit, not the reason the comment gives.",
        cite: ["firmware/safety_mcu/src/np_safety_main.c (per-phase ceiling block)"]
      },
      {
        id: "code-dt", type: "single",
        prompt: "The DC charge integral needs a time step per heartbeat. Where does `dt_us` come from?",
        options: ["Measured by SysTick between consecutive frames", "Sent by the hub in each heartbeat frame", "A compile-time constant: `NP_SAFETY_HEARTBEAT_MS × 1000` = 200,000 µs", "TIM2's independent 1 MHz counter"],
        answer: 2,
        explain: "It is not transmitted over SPI, so a corrupted or hostile hub cannot shrink it to under-count charge. `NP_SAFETY_HEARTBEAT_MS` lives in `firmware/common/include/np_shared_constants.h`, one definition for both processors, because \"the hub sends at the period this MCU expects\".",
        cite: ["firmware/safety_mcu/src/np_safety_main.c", "firmware/common/include/np_shared_constants.h"]
      },
      {
        id: "code-liveness", type: "single",
        prompt: "What failure does `np_spi_watchdog_tick_liveness()` exist to catch?",
        options: ["The hub stopping its heartbeat", "A stopped or slowed SysTick, which would freeze the heartbeat watchdog while the main loop keeps running and keeps refreshing the IWDG", "Flash wear on the fault latch", "A replayed session signature"],
        answer: 1,
        explain: "The heartbeat watchdog, the cardiac lockout and the R-peak staleness cutoff are all timed by SysTick. If SysTick stops, none of them can ever elapse, and the IWDG cannot see it because the loop is still alive. The function cross-checks SysTick against TIM2 and latches an all-channel FAULT (slot `NP_FAULT_SLOT_TICK`) that only a reset clears (FMEA-M02-02, OI-FMEA-12 (b)).",
        cite: ["firmware/safety_mcu/src/np_spi_watchdog.c"]
      },
      {
        id: "code-wrap", type: "single",
        prompt: "`elapsed = now - s_last_beat_ms` uses `uint32_t`. The millisecond tick wraps after about 49.7 days. Does the timeout comparison break at the wrap?",
        options: ["Yes: `now` becomes smaller than `s_last_beat_ms` and `elapsed` goes negative", "No: unsigned subtraction is modular, so the difference is correct across one wrap", "Only if the compiler optimises at -O2", "No, because the tick is 64-bit"],
        answer: 1,
        explain: "Unsigned arithmetic wraps modulo 2³², so `now - then` gives the true elapsed time as long as fewer than 2³² ms have passed. The code cites this as the FMEA-M02-01 mitigation. Signed arithmetic here would be the bug.",
        cite: ["firmware/safety_mcu/src/np_spi_watchdog.c (np_spi_watchdog_check)"]
      },
      {
        id: "code-zero-key", type: "single",
        prompt: "`np_proto_verify_signature()` on the hub refuses an all-zero public key before calling `crypto_ed25519_check()`. Why?",
        options: ["An all-zero key is reserved for test builds", "It saves a few milliseconds of verify time", "The all-zero key decodes to a point of small order (4); with S = 0 the verification equation accepts any message", "Monocypher crashes on it"],
        answer: 2,
        explain: "Small-order public keys are a known Ed25519 pitfall: verification can succeed for messages the key never signed. The same refusal is made in `firmware/crypto/src/np_crypto.c`. Checking with `or_bytes` over all 32 bytes is constant-shape and branch-light.",
        cite: ["firmware/hub_control/src/np_proto_verify.c"]
      },
      {
        id: "code-admit-order", type: "single",
        prompt: "`ConsentEngine.admit()` checks the descriptor's signature before anything else, including the k-anonymity floor. Why is that order \"load-bearing\"?",
        options: ["Signature checks are the cheapest", "So that nothing an unverified descriptor *claims* (its categories, element list or title) can influence any later step", "Because the k floor is stored inside the signature", "To satisfy the Kotlin compiler's exhaustive `when`"],
        answer: 1,
        explain: "Order of trust: verify the source, then the study's own properties (k ≥ 10, date rounding ≥ 7 days, expiry, requested elements), then the per-device consent state. An unverified descriptor gets no say in which branch runs.",
        cite: ["common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt (admit)"]
      },
      {
        id: "code-generated", type: "single",
        prompt: "`MINIMUM_K_ANONYMITY = 10` and `MINIMUM_DATE_ROUNDING_DAYS = 7` appear in `NppsConstants.generated.kt`. You need to change one. Where do you edit?",
        options: ["`NppsConstants.generated.kt` directly; it is committed", "`common/npps/constants.json`, then `bun scripts/sync-constants.ts`", "`ConsentEngine.kt`, where it is used", "Each platform's copy: Kotlin, TypeScript and C"],
        answer: 1,
        explain: "One source, many outputs: `sync-constants.ts` writes the TypeScript, Kotlin and C headers from the JSON, and the Rust core reads it at build time. CI runs `--check` to fail on a stale output. \"Edit the JSON, never an output.\" (A k floor is also a §5.3 locked decision, so changing its value is not a detail.)",
        cite: ["scripts/sync-constants.ts (header)", "common/npps/constants.json"]
      },
      {
        id: "code-verifier", type: "single",
        prompt: "What does the only shipped `StudyDescriptorVerifier` do today?",
        options: ["Verifies Ed25519 signatures against NeurOne's research key", "Refuses every descriptor", "Accepts every descriptor in debug builds", "Delegates to the server"],
        answer: 1,
        explain: "It refuses everything (`OI-CONSENT-07`). The admission pipeline is real and tested, but no study can be admitted until a verifier with a real trust anchor exists. A tutorial, or a reviewer, that says \"research studies flow to devices\" is describing the design, not the build.",
        cite: ["CLAUDE.md §6.3"]
      },
      {
        id: "code-core-text", type: "single",
        prompt: "The Rust validator in `common/npps-core/src/validate.rs` finds an irradiance over its ceiling. What does it return to the app?",
        options: ["An English error string", "A locale key and positional arguments, with numbers pre-rendered the way JavaScript renders them; the app resolves the text", "An HTTP-style status code", "It clamps the value and returns the clamped protocol"],
        answer: 1,
        explain: "\"The core returns no text\" (§17): each issue carries keys and arguments, and each app's `t()` resolves them against `locales/<bcp47>.json`. Clamping would violate a different rule: a ceiling refuses a protocol, it never reshapes one (§3).",
        cite: ["common/npps-core/README.md (Serializer and validator)", "CLAUDE.md §17"]
      }
    ]
  },

  /* ─────────────────────────────────────────────────────── 2. ARCHITECTURE ── */
  {
    id: "arch",
    title: "Architecture",
    blurb: "Two processors, one Rust core, two health records, five apps.",
    why: "The architecture is organised around one question: who is allowed to decide? The safety MCU decides whether current flows. The device decides whether health data leaves. The merge decides revision numbers. Once you can name the owner of a decision, most design questions answer themselves.",
    read: ["CLAUDE.md §1, §4, §5, §20, §22", "common/npps-core/README.md", "docs/np_fw_hub_001.md (section 2.5)"],
    questions: [
      {
        id: "arch-owner", type: "single",
        prompt: "The companion app crashes mid-session. What guarantees stimulation cannot continue unsafely?",
        options: ["The app's crash handler sends SESSION_STOP", "The i.MX RT1062 main processor detects the lost BLE link", "The STM32G071 safety MCU physically owns every stimulation enable GPIO, and cuts all of them when its heartbeat watchdog expires", "The hub's FreeRTOS watchdog resets the board"],
        answer: 2,
        explain: "The safety MCU is bare-metal, IEC 62304 Class C, and drives the enable lines (active-LOW open-drain, so HIGH means disabled, which is also the reset state). No app-side path may bypass it (constraint 3 at the top of CLAUDE.md).",
        cite: ["CLAUDE.md §4.2", "firmware/safety_mcu/src/np_safety_main.c (header)"]
      },
      {
        id: "arch-timing", type: "single",
        prompt: "Which pairing of figures is right?",
        options: ["Heartbeat every 200 ms; cutoff if none for 1.5 s; all stimulation cut in < 50 ms", "Heartbeat every 1.5 s; cutoff after 200 ms", "Heartbeat every 50 ms; cutoff after 200 ms", "Heartbeat every 200 ms; cutoff after 1000 ms (the IWDG)"],
        answer: 0,
        explain: "`NP_SAFETY_HEARTBEAT_MS = 200`, `NP_SAFETY_WATCHDOG_MS = 1500`. The 1000 ms figure is the safety MCU's own hardware IWDG, a different watchdog that guards a different failure (see the next question).",
        cite: ["firmware/common/include/np_shared_constants.h", "CLAUDE.md §4.2"]
      },
      {
        id: "arch-iwdg", type: "single",
        prompt: "The safety MCU's *own* main loop hangs. The heartbeat watchdog runs inside that loop. What catches the hang?",
        options: ["The heartbeat watchdog, because it is interrupt-driven", "The hub, which notices replies stopping and cuts the lines", "The hardware independent watchdog (IWDG, nominal 1000 ms), which resets the MCU so the enables return to their disabled reset state", "Nothing; this is an accepted residual risk"],
        answer: 2,
        explain: "A watchdog cannot watch the loop it runs in. The IWDG timeout is marked PROVISIONAL: it must exceed the worst-case iteration, which includes an Ed25519 verify and a 40 ms flash page erase and has never been measured on silicon (OI-SWCI-49). It is kept at or under the heartbeat timeout so the backstop is never slower than the primary.",
        cite: ["firmware/safety_mcu/include/np_safety_config.h (NP_SAFETY_IWDG_TIMEOUT_MS)"]
      },
      {
        id: "arch-t2-lines", type: "multi",
        prompt: "On a unit whose signed tier identity is not T2, which enable lines does `np_tier_identity_gate()` withhold? Select all.",
        options: ["Cervical VNS (`NP_SAFETY_EN_CVNS`)", "TMS (`NP_SAFETY_EN_TMS`)", "1170 nm deep PBM (`NP_SAFETY_EN_PBM_1170NM`)", "Clinical stimulation (`NP_SAFETY_EN_CLIN_STIM`)", "tDCS (`NP_SAFETY_EN_TDCS`)", "Auricular VNS/HRV (`NP_SAFETY_EN_VNS_HRV`)"],
        answer: [0, 1, 2, 3],
        explain: "`NP_SAFETY_EN_T2_MASK` is CVNS | TMS | PBM_1170NM | CLIN_STIM. tDCS and auricular VNS are T1 modalities. Note: the signed tier record is **not in force** until OI-UPG-08, so today every unit is T1.",
        cite: ["firmware/safety_mcu/include/np_safety_protocol.h", "CLAUDE.md §1"]
      },
      {
        id: "arch-t2-flag", type: "single",
        prompt: "The app computes `NP_PROTO_FLAG_T2_TIER` and puts it in the protocol. What does the safety MCU do with it?",
        options: ["Enables T2 lines when it is set", "Nothing: it decides nothing. The gate is the signed, UID-bound OTP tier record, failing closed to T1", "Logs it to SHDR", "Uses it only when the OTP record is blank"],
        answer: 1,
        explain: "An app-computed flag is a claim made by Class B code about itself. The authority is a signed record written once at manufacture (REQ-UPG-02), read by the Class C side. This is the same \"one authority per decision\" shape as the enable lines themselves.",
        cite: ["CLAUDE.md §1", "CLAUDE.md §4.2 (tier identity row)"]
      },
      {
        id: "arch-core", type: "single",
        prompt: "Why is there one NPPS parser, validator and hub-descriptor compiler (Rust, `common/npps-core`) instead of one per platform?",
        options: ["Rust is faster on phones", "Five hand-written parsers drifted (iOS read one tDCS field of four; iOS and Android read `protocol` where the spec says `tms_protocol`), and the same `.npps` file must mean the same thing everywhere", "App stores require it", "To avoid writing tests"],
        answer: 1,
        explain: "A protocol that means different things on two platforms is a safety defect, not a style issue. The core is reached through JNI (Android), a C ABI (iOS, Windows) and WebAssembly (web), and is held to the web reference by golden differential tests (`tests/differential.rs`, `tests/compiler.rs`).",
        cite: ["common/npps-core/README.md", "CLAUDE.md §22"]
      },
      {
        id: "arch-placement", type: "single",
        prompt: "A new file is needed by the Android app **and** the browser simulator bundle. Where does it live?",
        options: ["`app/android/`, and the simulator imports it from there", "`app/NeurOneShared/`", "`common/`, the lowest layer, which imports nothing outside itself", "Copied into both, kept in sync by a test"],
        answer: 2,
        explain: "§20: shared by apps only → `app/NeurOneShared/`. Shared by an app and a non-app artifact (simulator, firmware) → `common/`. Two copies are a violation, and nothing under `simulator/` or `firmware/` names a path under `app/`. Enforced by `scripts/check-shared-placement.ts`.",
        cite: ["CLAUDE.md §20"]
      },
      {
        id: "arch-uhdr-key", type: "single",
        prompt: "Where is the key that decrypts a user's UHDR partition?",
        options: ["NeurOne's KMS, released to support with a ticket", "Derived from the user's biometric on the device; NeurOne never holds it", "In the SHDR partition, wrapped with the device ID", "In the warranty database"],
        answer: 1,
        explain: "UHDR is AES-256 under a biometric-derived key that NeurOne infrastructure never holds, so even research extracts must be anonymised on the device (§5.3). The presence gate that makes reading it require the person is listed in §5.1 as **not yet built**: until it is, the apps seal UHDR under a key the device releases without the person. Parts of it exist; `docs/np_app_presence_001.md` section 6 tracks the increments.",
        cite: ["CLAUDE.md §5.1", "docs/np_app_presence_001.md"]
      },
      {
        id: "arch-autonomous", type: "single",
        prompt: "CLAUDE.md §4.6 names four operations: Connected, Programming, Autonomous and Download. What is Autonomous, and is it built?",
        options: ["The cloud runs the session; built", "The helmet runs with no device connected, from any USB-C PD power bank, with full closed-loop EEG-adaptive operation, started by a run control on the helmet. **Not built yet** (`OI-FWHUB-42`)", "The helmet streams to the app in under 1 ms; built", "The helmet downloads EDF+ recordings to the app; built"],
        answer: 1,
        explain: "The four are not mutually exclusive states: the hub has one state machine, the session runner, plus whether a device is connected, so a running session can be Connected or Autonomous. Autonomous closed-loop operation without a phone is the primary competitive moat (§1), one reason safety cannot depend on the app. It is not built: no run control exists, and no protocol is kept after a session (`OI-FWHUB-42`). The < 1 ms streaming is a target, not built; only the Bluetooth link is built; Download has no hub path yet.",
        cite: ["CLAUDE.md §4.6", "CLAUDE.md §1", "docs/np_fw_hub_001.md (section 5.1a)"]
      },
      {
        id: "arch-transport-gap", type: "single",
        prompt: "§23 says nothing uploads or downloads in the clear. Which protocol-upload path has **no encryption at all** today, and what does the hub do about it?",
        options: ["BLE `PROTOCOL_UPLOAD`: it is unencrypted, and the hub accepts it anyway", "USB-C CDC: USB-C has no link-layer encryption and the CDC driver is a platform seam not built in this tree, so the path is not covered; the hub refuses CDC uploads today, because an app on USB-C cannot read the one-time upload challenge (`REQ-FWHUB-97`)", "BLE `WARRANTY_TOKEN`: it is read in the clear", "None: every upload path is encrypted"],
        answer: 1,
        explain: "BLE characteristics require link encryption (ATT 0x0F otherwise). \"A path is conformant only when it is shown to be encrypted\", and \"encrypted\" is never assumed to cover CDC. The NP-FW-HUB-001 section 2.5 table lists the gaps (CDC upload; Download and OTA, which have no transfer path yet) instead of declaring the rule met. The challenge is a separate control: a signed descriptor is accepted once, so a captured upload cannot be replayed.",
        cite: ["docs/np_fw_hub_001.md (section 2.5 table)", "CLAUDE.md §23"]
      },
      {
        id: "arch-dual-record", type: "single",
        prompt: "What is the defining test for whether a new data field is SHDR?",
        options: ["Whether engineering needs it for support", "Whether it describes the device's condition with nothing that reveals user biology, demonstrated positively; when in doubt it is UHDR", "Whether it is small enough to upload", "Whether the user consented at onboarding"],
        answer: 1,
        explain: "UHDR asks \"does this tell us something about the person?\" SHDR needs positive demonstration of no user biology content. The per-field rulings live in `docs/reference/data-architecture-detail.md` section 5.1, and a field on neither list is decided by the test and then added there.",
        cite: ["CLAUDE.md §5.1"]
      }
    ]
  },

  /* ─────────────────────────────────────────────────────────── 3. HOW-TO ── */
  {
    id: "howto",
    title: "How to make a change",
    blurb: "Multi-step walkthroughs: land a change without tripping a gate.",
    why: "About forty gates run on every PR, and most exist because a specific mistake shipped once. Each walkthrough below follows one real kind of change from start to merge. At each step, pick what you would do next. Wrong answers are the mistakes that created the gates.",
    read: ["BUILDING.md", "docs/revisions/README.md", "scripts/req-trace.ts (header)", "docs/reference/localization.md"],
    questions: [
      {
        id: "howto-doc-order", type: "order",
        prompt: "You are changing the text of a controlled document (say NP-FW-HUB-001) in a PR. Put the steps in order.",
        options: [
          "Edit the document's content, leaving its `**Revision:**` line, its history table and its DHF `Rev` cell alone",
          "Add a fragment `docs/revisions/pending/<slug>.md` with a `## NP-FW-HUB-001` section and a `## DHF` section, each with `author:` and a one-line `text:`",
          "Run `bun scripts/check-revision-fragments.ts` locally",
          "Open the PR; CI runs the gates, including the fragment check",
          "Merge; the `assign-revisions` workflow on `main` sets the revision numbers, the DHF row and the history rows"
        ],
        explain: "Assign-at-merge exists because two parallel sessions took the same integer (125 commits touched the DHF in two weeks). A PR writes no revision number. `{NP-FW-HUB-001 to}` tokens in the fragment become the assigned numbers at merge. A brand-new document is the exception: it starts at its first revision by hand, with its DHF index row.",
        cite: ["docs/revisions/README.md"]
      },
      {
        id: "howto-close-oi", type: "walk",
        prompt: "Walkthrough: you have implemented the fix for open item `OI-PRIV-42` and want to close it in the same PR.",
        steps: [
          {
            prompt: "How do you mark the item closed in `docs/status/pending-decisions.md`?",
            options: ["Edit the line and commit the page", "Edit the page as usual, then run `bun scripts/assign-revisions.ts --convert-open`, which moves the edit into your fragment as a `## OPEN` hunk and restores the page", "Ask the maintainer to edit it after merge", "Delete the line"],
            answer: 1,
            explain: "Adjacent-line edits from parallel PRs conflict, so the page is edited only at merge. Rule M of `check-revision-fragments` fails a PR that edits it directly. Hunks are located by the text they replace, never by line number."
          },
          {
            prompt: "The closure is a decision worth recording in `docs/status/completed-decisions.md`. How?",
            options: ["Append a `- ` entry to the end of the log", "Add a `## LOG` section to the fragment with one `text:` line per entry, using `{date}`", "Put it in the PR description only", "Add it to CLAUDE.md"],
            answer: 1,
            explain: "The log is append-only and every PR would touch its last line, so they all conflicted. Rule K fails a hand-added `- ` entry. `## LOG` takes no `author:`, because git records the author on the commit that appends it."
          },
          {
            prompt: "CI fails rule N: your `## OPEN` hunk no longer applies, because another PR changed the same item first. What now?",
            options: ["Force-push the old page", "Merge `main`, run `--expand-open`, redo your edit on the current text, then `--convert-open` again", "Disable rule N for this PR", "Edit the hunk's hash by hand"],
            answer: 1,
            explain: "Rule N dry-runs every pending fragment's hunks, other PRs' first and this one's last. Expanding, redoing and converting again is the documented recovery."
          },
          {
            prompt: "Your fragment holds only `## OPEN` and `## LOG` sections. Does it bump the DHF revision?",
            options: ["Yes, every fragment bumps the DHF", "No: the open-items page is not a controlled document, and a LOG-only decision bumps nothing", "Only if the item is safety-related", "Only on Fridays"],
            answer: 1,
            explain: "A fragment may hold only OPEN or only LOG sections and bump nothing. A `## DHF` section is needed when a controlled document, or CLAUDE.md, changes."
          }
        ],
        cite: ["docs/revisions/README.md (## OPEN, ## LOG)"]
      },
      {
        id: "howto-string", type: "walk",
        prompt: "Walkthrough: the web app needs a new message, \"Session paused: electrode contact lost\".",
        steps: [
          {
            prompt: "Where does the English text go?",
            options: ["A string literal in the React component", "`locales/en.json` only", "Under a new key in **all eleven** `locales/<bcp47>.json` files; code carries only the key", "`common/generated/locales/en.json`, the copy the web app imports"],
            answer: 2,
            explain: "§17: non-firmware code carries only a key, and `locales/*.json` is the only committed copy. The web copy (`common/generated/locales/`), the Apple catalogue and the Android resources are git-ignored build outputs of `bun scripts/sync-locales.ts`, so an edit there is lost at the next build. Never edit or commit them."
          },
          {
            prompt: "The message needs a placeholder for the electrode name and a plural for \"N electrodes\". What do you read first?",
            options: ["Nothing; ICU syntax is standard", "`docs/reference/localization.md` sections 17.1–17.3, because a malformed placeholder or plural family fails the build", "The Android docs", "The translation vendor's guide"],
            answer: 1,
            explain: "CLAUDE.md says so explicitly. Plural families differ per locale (Arabic has six forms), and the gate knows the house conventions."
          },
          {
            prompt: "How does the web component display it?",
            options: ["`t('SESSION_PAUSED_CONTACT_LOST', …)`", "`String(localized:)`", "`stringResource(R.string.session_paused_contact_lost)`", "`fetch('/locales/en.json')`"],
            answer: 0,
            explain: "`t('KEY')` on the web, `String(localized:)` on Apple, `stringResource(R.string.key)` on Android."
          },
          {
            prompt: "Which commands prove it before you push?",
            options: ["`bun scripts/check-locale-strings.ts` and `bun scripts/sync-locales.ts --verify-untracked`", "`npm test`", "`cargo test`", "None; translators check it"],
            answer: 0,
            explain: "Those are the two §17 gates. (House rule: bun, never npm.)"
          },
          {
            prompt: "Product asks for the same text to appear on the hub's status LED controller. Firmware should:",
            options: ["Embed the English string in C", "Reference `locales/en.json` at build time", "Render no text: firmware has no locale and no strings, and a string under `firmware/` is a design decision, not a detail", "Use the Rust core's text"],
            answer: 2,
            explain: "Firmware renders no text and references no locale file. The hub reports a code and the app renders the words."
          }
        ],
        cite: ["CLAUDE.md §17", "docs/reference/localization.md"]
      },
      {
        id: "howto-safety-test", type: "walk",
        prompt: "Walkthrough: you are adding a new safety-MCU host test target, `np_widget_guard_tests`.",
        steps: [
          {
            prompt: "You configure with `cmake -B build -G Ninja -DNP_BUILD_TESTS=ON firmware/safety_mcu`. Tests build, and `ctest` says 0 tests. Why?",
            options: ["Ninja is not supported", "Test registrations live in the `NP_BUILD_TESTS` branch of `firmware/CMakeLists.txt`; configure `firmware`, not a subdirectory", "You forgot `-DCMAKE_BUILD_TYPE=Release`", "Host tests need the Arm toolchain"],
            answer: 1,
            explain: "BUILDING.md calls this out: pointing cmake at a subdirectory builds binaries and registers zero tests."
          },
          {
            prompt: "The new target is Class C. Besides the CMake registration, what must change in the same PR?",
            options: ["Nothing else", "The `NP_SAFETY_TESTS` regex in the three workflows, `NP_SAFETY_TEST_COUNT`, `ci/host-test-partition.txt` and `ci/host-test-floors.txt`", "Only `ci/required-checks.txt`", "The README"],
            answer: 1,
            explain: "`ctest` exits 0 on a shrunken subset, so CI asserts the count. `bun scripts/check-ci-scope.ts` names whichever of these you missed."
          },
          {
            prompt: "Each `static void test_*` function needs what directly above it?",
            options: ["`// TODO`", "A `@verifies REQ-X-NN#part` tag naming the requirement (part) it verifies", "A Doxygen `@brief`", "Nothing"],
            answer: 1,
            explain: "§21: every test names its requirement. If none exists, write the row first, to §18's standard (what fails, where it traces), and never invent a rule just to give a test a home. `bun scripts/req-trace.ts --check` enforces tags and a ratchet on untraced tests."
          },
          {
            prompt: "Which `ctest` invocation runs only Class C?",
            options: ["`ctest -E \"$NP_SAFETY_TESTS\"`", "`ctest -R \"$NP_SAFETY_TESTS\" --output-on-failure --no-tests=error`", "`ctest --class C`", "`ctest -L safety`"],
            answer: 1,
            explain: "`-R` selects the regex (Class C); `-E` excludes it (Class B). `--no-tests=error` stops an empty selection from passing."
          }
        ],
        cite: ["BUILDING.md", "scripts/req-trace.ts", "CLAUDE.md §21"]
      },
      {
        id: "howto-constant", type: "walk",
        prompt: "Walkthrough: you need a new protocol limit, the maximum audio session length, and nobody has a source for the number.",
        steps: [
          {
            prompt: "Where is the constant defined?",
            options: ["In the web validator", "`common/npps/constants.json`, with outputs regenerated by `bun scripts/sync-constants.ts`", "As a `#define` in hub firmware", "In each app's settings"],
            answer: 1,
            explain: "One name, one meaning, every runtime. The Rust core takes it at build time."
          },
          {
            prompt: "Before it becomes a \"shall\" in a controlled document, what must its row answer?",
            options: ["Who asked for it", "What fails if it is not met, and where that is traceable (a standard, a measurement, a derivation or a hazard control)", "Its unit", "Which sprint it is in"],
            answer: 1,
            explain: "§18: a requirement must be required. A Notes cell that restates the requirement is not a derivation."
          },
          {
            prompt: "It has no derivation, measurement or external citation. In the same change, you:",
            options: ["Ship it, and justify it later", "Add a row to `docs/status/unjustified-choices.md` (citing every source that bears on it) and mark the value, so `check-unjustified-register.ts` can see it", "Retire it", "Make it a soft warning so it does not need justifying"],
            answer: 1,
            explain: "§19. The gate is partial: it fails a *marked* value the register does not name and cannot see an unmarked one, so marking it is the author's duty."
          },
          {
            prompt: "Later you realise the minimum session must be at least twice the ramp time. How is that bound written?",
            options: ["As its own constant beside the ramp", "As a function of the foundational value, `np_hd_min_session_s(ramp_s)`, so it moves when the ramp moves", "As a comment", "In the UI only"],
            answer: 1,
            explain: "§18: a derived bound is computed from its foundational value, never stated beside it. If the foundational value is fixed, the reason it is fixed is written beside its definition."
          }
        ],
        cite: ["CLAUDE.md §18", "CLAUDE.md §19", "scripts/sync-constants.ts"]
      },
      {
        id: "howto-shdr-field", type: "walk",
        prompt: "Walkthrough: maintenance wants a new SHDR counter, \"times the cardiac interlock tripped\", to predict pad wear.",
        steps: [
          {
            prompt: "Apply the defining test. Is this counter SHDR?",
            options: ["Yes: it is about the interlock, which is hardware", "No: a cardiac cutoff tells you something about the person's heart, so it is UHDR. When in doubt, UHDR", "Yes, if it is anonymised", "Only for T2 units"],
            answer: 1,
            explain: "The cardiac bit is not a device-class bit. The fault-latch report was narrowed for exactly this reason (OI-PRIV-40): it carries only device-class status bits and their transition count."
          },
          {
            prompt: "Fine, ship pad wear instead, but zero the counter on units that ever had a cardiac cutoff \"for privacy\". Good idea?",
            options: ["Yes, it removes the data", "No: a redaction applied conditionally on a sensitive predicate leaks that predicate. A zero where others are non-zero is a one-bit cardiac oracle", "Yes, if documented", "Only if the user consents"],
            answer: 1,
            explain: "§5.1 rule 2, from #272. The fault latch zeroed `tick_ms` only for cardiac faults, so `count > 0 && tick_ms == 0` revealed the cardiac event. That is worse than not redacting at all."
          },
          {
            prompt: "Your firmware function `np_padwear_report()` writes to SHDR. What does `check-redaction-shape.ts` require?",
            options: ["Nothing; it only checks the fault latch", "It must be declared on `REPORTING_PATHS`, must not reference a sensitive predicate (comments stripped), and must not copy a whole status word unless it is masked to device-class bits", "A unit test", "A code owner's approval"],
            answer: 1,
            explain: "Since OI-PRIV-40 the list is derived from the code: any function that calls an SHDR sink must be declared, or the gate fails it as an undeclared writer."
          },
          {
            prompt: "Where is the per-field ruling recorded?",
            options: ["In the PR only", "`docs/reference/data-architecture-detail.md` section 5.1, which is authoritative per field", "CLAUDE.md §5", "The firmware header"],
            answer: 1,
            explain: "CLAUDE.md states the tests; the detail file holds every field's ruling."
          },
          {
            prompt: "When may the hub's SHDR reach the fleet database?",
            options: ["Always, on USB-C connect", "On USB-C connect, with the **warranty owner's** consent for **that helmet**", "When the wearer opts in", "When NeurOne requests it"],
            answer: 1,
            explain: "§6.0: warranty-owner consent is per helmet (REQ-SHDR-08). Consent for one helmet opens no upload for another, and the warranty owner may be a clinic, not the wearer. Consent once given lets SHDR upload on connection even with the owner absent (the principal, 2026-12-01)."
          }
        ],
        cite: ["CLAUDE.md §5.1", "scripts/check-redaction-shape.ts", "CLAUDE.md §6.0"]
      },
      {
        id: "howto-req-order", type: "order",
        prompt: "You are building a feature that a binding rule already requires but no requirement row names. Put the steps in order.",
        options: [
          "Write the requirement row in the owning controlled document, restating the binding rule, with what fails and where it traces",
          "Implement the behaviour",
          "Write the test, tagged `@verifies REQ-X-NN#a` directly above it",
          "Run `bun scripts/req-trace.ts --check` (tags valid, untraced ratchet not exceeded)",
          "Add the revision fragment for the document you changed, and open the PR"
        ],
        explain: "Tests are written for behaviour that exists (§21), so a requirement for an unbuilt feature stays untested. A row restates a rule already binding somewhere and never invents one.",
        cite: ["CLAUDE.md §21", "CLAUDE.md §18", "scripts/req-trace.ts"]
      },
      {
        id: "howto-crypto", type: "walk",
        prompt: "Walkthrough: the Android app needs HKDF for a new key-derivation step.",
        steps: [
          {
            prompt: "Where is HKDF implemented?",
            options: ["Kotlin, using `javax.crypto`", "Rust, once, in `common/npps-core`, reached over JNI", "Swift CryptoKit on iOS and Tink on Android", "TypeScript, shared via Kotlin/JS"],
            answer: 1,
            explain: "§22: real-time and cryptographic work is written in Rust, once, and every platform reaches it. It is not taken from a platform or third-party library ad hoc."
          },
          {
            prompt: "You want to add a crate for it. What else lands in the same change?",
            options: ["Nothing", "A row for the crate in `docs/np_soup_rust_001.md` (SOUP register), after checking it is not GPL or AGPL", "A blog post", "A Cargo feature flag"],
            answer: 1,
            explain: "Every new crate joins the SOUP register in the change that adds it. A licence that would oblige NeurOne's own code to be copyleft is not added."
          },
          {
            prompt: "A teammate says a Kotlin implementation would be quicker to ship. What is the process?",
            options: ["Fine for a prototype", "It is a design decision: record an open item first (`OI-SOUPKT-01` is the pattern), and do not merge it as a detail", "Allowed if it has tests", "Allowed on Android only"],
            answer: 1,
            explain: "CLAUDE.md §22 says a Kotlin, Swift, C# or TypeScript implementation of a primitive is a design decision, recorded as an open item first."
          }
        ],
        cite: ["CLAUDE.md §22", "docs/reference/engineering-rules.md"]
      }
    ]
  },

  /* ────────────────────────────────────────────────────────── 4. REVIEW ── */
  {
    id: "review",
    title: "Code review",
    blurb: "Spot the defect. Each snippet is shaped like a change that has been, or would be, proposed here.",
    why: "A high-quality review here is not about style. Almost every rule in CLAUDE.md started as a green PR that was wrong, where the tests passed and the change still broke an invariant they did not encode. These snippets are plausible, well-intentioned and wrong. Find the line a careful reviewer would stop on, and say why.",
    read: ["CLAUDE.md (preamble: three live constraints)", "scripts/check-redaction-shape.ts (header)", "scripts/check-consent-reachability.ts (header)"],
    questions: [
      {
        id: "rev-transition", type: "single",
        prompt: "A PR simplifies the consent store. Which line is the defect?",
        code: `fun updateResearchConsent(state: ResearchConsentState) {
    researchConsent = state                          // (A)
    save()                                           // (B)
    if (!state.blanketConsentGranted) {              // (C)
        revokeResearchAnalytics()
    }
}`,
        options: ["(A): it should deep-copy the state", "(B): save() should come last", "(C): it keys on the **value**, not the true→false **transition**, so every category-only edit by a user who never granted L3 tears down research analytics", "There is no defect"],
        answer: 2,
        explain: "`blanketConsentGranted == false` holds for \"never granted\" and for \"just revoked\", and only the second is a withdrawal. This is the 2026-06-16 regression inverted. (A) is also suspect: the real store never takes `blanketConsentWithdrawnAt` from the screen.",
        cite: ["common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentStore.kt (updateResearchConsent)", "CLAUDE.md §6.2"]
      },
      {
        id: "rev-oracle", type: "single",
        prompt: "A PR adds a fault-latch report to SHDR, \"redacting\" timing for cardiac events. What is wrong?",
        code: `void np_fault_latch_build_report(np_latch_report_t *r) {
    r->count   = s_latch.count;
    r->tick_ms = (s_latch.status & NP_SAFETY_STATUS_CARDIAC)
                     ? 0U : s_latch.tick_ms;
}`,
        options: ["Nothing: cardiac timing is hidden", "It should use `memset` first", "The redaction is conditional on a sensitive predicate, so `count > 0 && tick_ms == 0` is a one-bit cardiac oracle. Use a fixed shape: never report `tick_ms`, and project `status` onto device-class bits", "`count` should be 16-bit"],
        answer: 2,
        explain: "This is the real defect behind #272 and `check-redaction-shape.ts`. The redaction pattern was self-interpreting, while a bare SysTick value was meaningless without a session record SHDR does not hold, so redacting was *strictly worse* than not redacting. The fix is fixed-shape output.",
        cite: ["scripts/check-redaction-shape.ts", "firmware/safety_mcu/src/np_fault_latch.c (header)"]
      },
      {
        id: "rev-clamp", type: "single",
        prompt: "A PR makes PBM protocols \"just work\" on hardware with less headroom:",
        code: `for (each pbm block b) {
    if (b.peak_mw_cm2 > PBM_PEAK_MAX_MW_CM2)
        b.peak_mw_cm2 = PBM_PEAK_MAX_MW_CM2;   // keep the session running
}
sign_and_upload(protocol);`,
        options: ["Fine: the result is within limits", "Defect: a ceiling refuses a protocol, it never reshapes one. A clamped pulse train is a different stimulus from the one authored, so reject before signing", "Defect only because it should clamp the average, not the peak", "Defect: should log a warning"],
        answer: 1,
        explain: "§3: duty, mode and irradiance are the protocol's. If the hardware cannot deliver a protocol inside the ceilings, the hardware is redesigned. A silently reshaped dose is also a clinical-evidence and labelling problem, because the delivered stimulus no longer matches the one cited.",
        cite: ["CLAUDE.md §3"]
      },
      {
        id: "rev-grant-bit", type: "single",
        prompt: "A PR wants visual stimulation always available, \"since goggles are low risk\". It adds this near the end of the safety main loop:",
        code: `np_tier_identity_gate(&s_state);
s_state.granted_mask |= NP_SAFETY_EN_VISUAL;   /* goggles: always allowed */
np_charge_monitor_withhold_decide(&s_state, other_refusals_for_report(&s_state));
...
np_gpio_mgr_apply(&s_state);`,
        options: ["Fine: visual is not electrical", "Defect: grants happen only in `np_spi_watchdog_tick()`. Adding a bit here re-enables visual through a watchdog timeout, a FAULT, a THERMAL cutoff and a missing signature", "Defect only because it should come before the tier gate", "Fine, if it is in Class B"],
        answer: 1,
        explain: "\"Nothing below adds a bit.\" OR-ing a grant after the gates bypasses every all-channel cutoff, including the photic-driving protections behind REQ-FWHUB-65. The one-way invariant is the property every reviewer and auditor relies on.",
        cite: ["firmware/safety_mcu/src/np_safety_main.c (tier gate comment)", "CLAUDE.md §4.2"]
      },
      {
        id: "rev-ui-mark", type: "single",
        prompt: "A Compose screen saves consent like this. What is the defect?",
        code: `onSave = {
    store.updateResearchConsent(
        screenState.toConsent().copy(
            blanketConsentWithdrawnAt = screenState.withdrawnAt   // keep in sync
        )
    )
}`,
        options: ["`copy` is inefficient", "The withdrawal mark is the store's to set, never the screen's. A stale screen could erase the record that the person said stop, the one thing §6.0 needs to survive", "It should be async", "No defect"],
        answer: 1,
        explain: "\"Never asked\" and \"said stop\" must stay distinguishable, and `blanketConsentWithdrawnAt` outranks stale L2 ticks at the admission gate. The UI commits a whole state and cannot see the transition, so the store derives it.",
        cite: ["CLAUDE.md §6.0", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentStore.kt"]
      },
      {
        id: "rev-web-literal", type: "multi",
        prompt: "A web PR adds an irradiance check to a React component. Which review comments are warranted? Select all.",
        code: `function PbmBlockEditor({ block }) {
  const over = block.irradiance > 400;
  return over
    ? <Warning>Irradiance exceeds the 400 mW/cm² ceiling</Warning>
    : <Editor block={block} />;
}`,
        options: ["The user-facing literal violates §17; it needs a locale key in all eleven locales", "Validation belongs in the one core (`npps-core`'s validator), not a second TypeScript copy that can drift", "`400` is a magic number: limits come from the generated constants, never a literal", "The peak alone is not the PBM rule: the time-averaged weighted sum Σ Ēᵢ/(200·C_A(λᵢ)) ≤ 1 per tile also binds", "Use a class component"],
        answer: [0, 1, 2, 3],
        explain: "All four substantive comments apply. The deepest is the second: the core exists because per-platform validators drifted. The fourth is the domain catch: \"one channel alone: 200 mW/cm² at 660 nm\" is an average-term figure, and the 400 is a peak design figure.",
        cite: ["CLAUDE.md §17", "CLAUDE.md §22", "CLAUDE.md §3", "common/npps-core/README.md"]
      },
      {
        id: "rev-encrypt-stop", type: "single",
        prompt: "A security-minded PR: \"For §23 consistency, require link encryption on `SESSION_STOP` (0x000f) and the `SESSION_PAUSE` panic code.\" Approve?",
        options: ["Approve: §23 says nothing in the clear", "Request changes: they are unencrypted **on purpose**. A stop or panic that a failed pairing could refuse does not stop (REQ-FWHUB-81 (c)). On an unencrypted link each answers OK whatever happened, so the reply reveals nothing about the wearer's session", "Approve, but only for TMS sessions", "Approve if it ships behind a flag"],
        answer: 1,
        explain: "Two rules collide and the documented resolution is availability for the safety action plus a fixed-shape reply. That is the conditional-redaction rule again, applied to a BLE answer. Note the asymmetry: *resume* restarts stimulation, so it does require encryption.",
        cite: ["docs/np_fw_hub_001.md (section 2.5 table)", "CLAUDE.md §23"]
      },
      {
        id: "rev-revision", type: "single",
        prompt: "A PR diff contains `-**Revision:** 12` / `+**Revision:** 13` in `docs/np_fw_hub_001.md` and a new history row. Review comment?",
        options: ["LGTM", "Remove the hand-edited revision and history row; add a fragment under `docs/revisions/pending/` and let `assign-revisions` number it at merge. `check-revision-fragments` will fail this PR anyway", "Bump to 14 to be safe", "Also bump CLAUDE.md"],
        answer: 1,
        explain: "Mode `assign-at-merge` (docs/revisions/policy.json). The same applies to CLAUDE.md's own revision (rule L).",
        cite: ["docs/revisions/README.md"]
      },
      {
        id: "rev-paths-filter", type: "single",
        prompt: "A CI PR adds a `paths: ['firmware/**']` filter to a workflow whose job is listed in `ci/required-checks.txt`, \"to save minutes\". What happens?",
        options: ["CI gets faster with no downside", "Every PR that touches no firmware waits forever on a required check that never reports. `check-ci-scope.ts` (correspondence C) fails it", "The ruleset auto-updates", "GitHub skips the check and marks it passed"],
        answer: 1,
        explain: "A filtered workflow never reports on an out-of-scope PR, so requiring it deadlocks (NP-SW-CI-001 section 6.7.1). The same file explains why a renamed job or an added `strategy: matrix:` silently breaks the exact-string match.",
        cite: ["ci/required-checks.txt (header)", "scripts/check-ci-scope.ts"]
      },
      {
        id: "rev-zero-key", type: "single",
        prompt: "A PR replaces the hub's verify with a \"faster\" wrapper. What did it drop?",
        code: `int np_proto_verify_signature(const uint8_t *pk, const uint8_t *m,
                              uint32_t len, const uint8_t *sig) {
    return crypto_ed25519_check(sig, pk, m, len);
}`,
        options: ["Nothing important", "The NULL checks, the `NP_HUB_PROTO_BLOB_MAX` length bound and the all-zero (small-order) key refusal. Without the last, a zero key with S = 0 verifies any protocol", "Constant-time comparison", "Logging"],
        answer: 1,
        explain: "Every dropped line was a guard. The small-order key is the one that turns signing into a no-op, and signed protocols are the §4.2 control against corrupted or forged sessions.",
        cite: ["firmware/hub_control/src/np_proto_verify.c"]
      }
    ]
  },

  /* ──────────────────────────────────────────────────────── 5. TRADEOFFS ── */
  {
    id: "tradeoffs",
    title: "Architectural tradeoffs",
    blurb: "Every choice bought something and cost something. Name both.",
    why: "Locked decisions look arbitrary until you see the price paid for them and the price avoided. Knowing that price is what lets you tell a bad alternative from a good new idea. Each question below asks what a choice actually buys, broken down to the constraint that cannot move.",
    read: ["CLAUDE.md §1, §3, §4, §22, §23", "docs/reference/claude-md-revision-history.md"],
    questions: [
      {
        id: "to-two-cpu", type: "single",
        prompt: "What does the separate bare-metal safety MCU buy, compared with running the interlocks as a high-priority FreeRTOS task on the 600 MHz i.MX RT1062?",
        options: ["Lower BOM cost", "Confinement: the Class C code that can cause harm is a small, separately certified, bare-metal unit that physically owns the enables, so an app, BLE or Wi-Fi stack fault in Class B cannot cause unsafe stimulation", "Faster EEG processing", "Easier OTA updates"],
        answer: 1,
        explain: "The price: a second chip, an SPI wire protocol with magic, checksums and sequence numbers, a heartbeat and watchdog design, and two certification efforts (IEC 62304 Class C plus Class B). The alternative would pull the whole RTOS, BLE and Wi-Fi stack into Class C scope.",
        cite: ["CLAUDE.md §4.2"]
      },
      {
        id: "to-rust-core", type: "single",
        prompt: "What is the main cost the single Rust core (`npps-core`) accepts?",
        options: ["Slower parsing", "Foreign-function plumbing on every platform (JNI with cargo-ndk, a C ABI with a hand-maintained header, WebAssembly) and builds that need a Rust toolchain", "Loss of type safety", "A GPL licence"],
        answer: 1,
        explain: "It buys one meaning per `.npps` file and one place to fix a bug. The README admits the packaging \"could only be written, not run, in the authoring environment (no NDK): CI is its first execution\". That is the price stated honestly.",
        cite: ["common/npps-core/README.md"]
      },
      {
        id: "to-iwdg", type: "single",
        prompt: "Someone proposes tightening the safety MCU's IWDG from 1000 ms to 300 ms \"so a hung loop is caught faster\". Best response?",
        options: ["Do it: faster is safer", "Not yet: it must exceed the worst-case loop iteration (an Ed25519 verify plus a 40 ms flash page erase), which has never been measured on silicon (OI-SWCI-49). Too short, and the MCU resets spuriously mid-session", "Remove the IWDG; the heartbeat covers it", "Make it 10 s"],
        answer: 1,
        explain: "This is a two-sided bound. LSI spread already puts the real timeout at about 941–1085 ms. The lowest-leverage fix is to change the number; the highest is to measure the loop.",
        cite: ["firmware/safety_mcu/include/np_safety_config.h"]
      },
      {
        id: "to-area-only", type: "single",
        prompt: "For the charge ceilings, the hub sends per-channel electrode **area** and waveform **class** over SPI. It never sends the limit itself. What does that buy?",
        options: ["Smaller SPI frames", "The density constants (40 µC/cm² per phase, 150 mC/cm² per session) stay resident in Class C. A corrupted or compromised hub can only declare geometry; an undeclared channel is held off, so a lost frame costs a session, not its monitoring", "Faster sessions", "It lets the app raise limits for clinicians"],
        answer: 1,
        explain: "`set_channel_area_mcm2()` derives the limit on the safety MCU. The decl gate fails closed: \"an unmonitored channel must not be an energised one.\"",
        cite: ["firmware/safety_mcu/src/np_safety_main.c (charge-limit and waveform frames)", "CLAUDE.md §3"]
      },
      {
        id: "to-two-ceilings", type: "single",
        prompt: "Why are there two charge ceilings (DC per-session mC/cm², charge-balanced per-phase µC/cm²) instead of one session integral for everything?",
        options: ["Historical accident", "Charge-balanced biphasic waveforms deliver about zero net charge, so integrating |I| over a session measures nothing physical and would trip them in 0.4–1.0 s at rated current", "To save flash", "Regulators require two numbers"],
        answer: 1,
        explain: "The firmware comment says so directly. \"Never compare a per-phase limit with a session integral\" (§3). The per-phase check is a predicate on each beat's commanded amplitude, so it follows a ramp exactly.",
        cite: ["firmware/safety_mcu/src/np_safety_main.c (accumulate block)", "CLAUDE.md §3"]
      },
      {
        id: "to-wired", type: "single",
        prompt: "USB-C wired is the default, with zero RF at the scalp and antennas in the control hub. What did that trade away, and what does it still cost today?",
        options: ["Nothing", "It trades wireless convenience for clean EEG (µV signals) and no scalp RF exposure. Today's cost: USB-C CDC has no link-layer encryption, so the wired path is the §23 gap until its payload is encrypted", "It made BLE impossible", "It doubled the battery size"],
        answer: 1,
        explain: "Design choices interact: the safest physical default is currently the less-protected transfer path (`OI-SIMFW-71`). Today only the Bluetooth link is built (§4.6), and the hub refuses protocol uploads over USB-C CDC for want of a one-time upload challenge (`REQ-FWHUB-97`), so the wired default cannot yet carry a protocol at all.",
        cite: ["CLAUDE.md §1", "CLAUDE.md §23", "docs/np_fw_hub_001.md (section 2.5)"]
      },
      {
        id: "to-dfu", type: "single",
        prompt: "Recovery USB DFU carries a firmware image in plaintext, the one recorded exception to §23. Which condition is **not** one of the four that keep it acceptable?",
        options: ["It stays download-only", "Every image passes signature and rollback-floor checks before any bank write", "It carries nothing but a signed firmware image", "It may also carry calibration data if signed"],
        answer: 3,
        explain: "The fourth real condition is that it is revisited when the `OI-SIMFW-71` secure channel exists or firmware secrecy becomes a requirement. The trade: recoverability of a bricked device over secrecy of a firmware image whose authenticity is still verified.",
        cite: ["CLAUDE.md §23", "docs/np_fw_hub_001.md (section 2.5)"]
      },
      {
        id: "to-fragments", type: "single",
        prompt: "What does assign-at-merge give up?",
        options: ["Traceability", "Authors cannot know their final revision number while writing; they cite `{NP-X to}` tokens, and a workflow with write access to `main` applies them", "Code review", "The DHF"],
        answer: 1,
        explain: "It buys no collisions and no renumbering. Two failure modes stay documented: with `strict` off, two PRs editing the same open item can both merge and the second hunk fails on `main`, which emails the owner, who fixes it by hand.",
        cite: ["docs/revisions/README.md"]
      }
    ]
  },

  /* ──────────────────────────────────────────────────── 6. LEGAL & REG ── */
  {
    id: "legal",
    title: "Legal & regulatory",
    blurb: "FDA tiering, IEC 62304/60601/62471, ISO 14971, the Common Rule, consent and claims.",
    why: "This is a medical-adjacent product with a wellness tier and a 510(k) tier on one chassis. Code decisions carry regulatory weight: where a check runs decides its software safety class, a sentence of marketing copy can create an intended use, and a deleted limit can be an ISO 14971 decision. Nothing here is legal advice. These are the rules the project has written down and why they bind engineering work.",
    read: ["CLAUDE.md §1, §2, §4.3, §6, §18", "docs/reference/regulatory-strategy.md", "docs/np_reg_upg_001.md"],
    questions: [
      {
        id: "leg-upgrade-copy", type: "single",
        prompt: "Marketing drafts: \"Start with NeurOne Home and upgrade to Pro later with a snap-in module.\" What is the issue?",
        options: ["None: modules are field-upgradeable", "T1 to T2 is a new unit, never a conversion. T1 is FDA-exempt wellness and T2 targets 510(k). A T1 unit never enables a T2 modality whatever is attached (REQ-UPG-01), and \"field-upgradeable\" means within a tier", "Only the word \"snap-in\" is a problem", "It needs a trademark symbol"],
        answer: 1,
        explain: "Presenting T1 as upgradeable to Pro implies the wellness device can become the cleared device. That claim affects intended use. What *is* true: modules carry over to the purchaser's T2 (REQ-UPG-03).",
        cite: ["CLAUDE.md §1", "docs/np_reg_upg_001.md (section 7)"]
      },
      {
        id: "leg-62304", type: "single",
        prompt: "Why does it matter, for certification, that the safety MCU and the main processor are isolated and separately certified?",
        options: ["It doesn't", "IEC 62304 assigns a software safety class by the harm a failure could contribute to. Isolation confines Class C rigour to the small bare-metal safety firmware, while the larger main-processor code is certified as Class B", "Only the FCC cares", "It allows Python on the hub"],
        answer: 1,
        explain: "This is why \"no app-side path may bypass the safety MCU\" is constraint 3. A bypass would collapse the isolation argument the classification rests on.",
        cite: ["CLAUDE.md §4.2"]
      },
      {
        id: "leg-42c", type: "single",
        prompt: "You cannot find the derivation of the 42 °C PBM scalp limit. Under §18, what do you do?",
        options: ["Retire the row: a requirement must be required", "Downgrade it to a guideline", "Keep it. It is an external limit (IEC 60601-1 states 43 °C; the gap is tracked as OI-BIBPBM-03), and §18 never reaches external limits or hazard controls. \"Could not find the derivation\" means raise an open item, never retire", "Ask the hardware team to measure a new number"],
        answer: 2,
        explain: "§18 trims figures nothing requires, but it explicitly does not license stripping limits. Removing a safety control is an ISO 14971 risk-management decision, not a documentation edit.",
        cite: ["CLAUDE.md §18", "CLAUDE.md §3"]
      },
      {
        id: "leg-vulnerable", type: "single",
        prompt: "Per-project research consent repeats the irreversibility notice for vulnerable populations. Which regulation does the project cite for this?",
        options: ["HIPAA Privacy Rule", "45 CFR 46 (the Common Rule's human-subjects protections)", "GDPR Article 9", "21 CFR Part 11"],
        answer: 1,
        explain: "L3 (blanket consent) carries an irreversibility notice whenever it is on, because already-published anonymised extracts cannot be individually removed.",
        cite: ["CLAUDE.md §6.2", "docs/reference/consent-engine.md"]
      },
      {
        id: "leg-withdrawal", type: "multi",
        prompt: "A user withdraws blanket research consent (L3). Which statements are true? Select all.",
        options: ["All research flows stop and research analytics are torn down", "Future extracts are blocked for every data period, including sessions before the withdrawal", "Already-published extracts are individually deleted", "The user was told at consent time that published extracts cannot be removed", "Their nine L2 category ticks are automatically cleared"],
        answer: [0, 1, 3],
        explain: "Withdrawal does **not** un-tick L2, which is exactly why `admit()` checks `blanketConsentWithdrawn` before `hasAnyResearchConsent`: stale ticks would otherwise keep admitting studies. Published extracts cannot be individually removed, and that is disclosed up front.",
        cite: ["CLAUDE.md §5.3", "CLAUDE.md §6.0", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt"]
      },
      {
        id: "leg-clinic", type: "single",
        prompt: "A clinic registers the warranty for a device used by many patients. Whose consent covers patient UHDR in research?",
        options: ["The clinic's, given at warranty registration", "Each patient's own, in their own on-device `ConsentStore`. The warranty owner consents for SHDR only and is not assumed to be the wearer", "NeurOne's IRB", "The prescribing clinician's"],
        answer: 1,
        explain: "§6.0 has two consent subjects with code-structurally independent gates (`SHDRUploader` has no reference to `ConsentStore`). Revoking either does not affect the other.",
        cite: ["CLAUDE.md §6.0"]
      },
      {
        id: "leg-emf-claim", type: "single",
        prompt: "A spec sheet draft says: \"Measured 45 dB ELF magnetic attenuation, the only helmet with five-layer shielding.\" How many problems?",
        options: ["None", "Three: 35–45 dB is a design target and `EMF-1` has never run, so no figure may be published as measured; any \"only\" or \"measured\" claim waits on OI-BIBEMF-01; and the stack has four passive layers (1, 2, 3, 5), Layer 4 being deleted. \"Five-layer keying\" is a retired RISK-15 scheme", "One: the dB figure is too low", "Two: \"helmet\" should be \"headset\""],
        answer: 1,
        explain: "Unsubstantiated performance and comparative claims are a regulatory and advertising exposure. The evidence also supports EEG signal quality, not therapeutic outcome. And never renumber L5.",
        cite: ["CLAUDE.md §4.3", "docs/np_bib_emf_001.md"]
      },
      {
        id: "leg-price", type: "single",
        prompt: "A partner asks you to put the Home Standard retail price and its gross margin in a deck. What do you do?",
        options: ["Copy them from CLAUDE.md §1", "Don't quote them. Every T1 configuration is gross-margin negative, every cost figure is a floor (the uncosted emitter term U), retail is unlocked, and no price may be set before OI-HEXTILE-06. Any BOM, COGS, GM% or price figure needs `docs/np_cost_001.md` first", "Round to the nearest $50", "Use the T2 price instead"],
        answer: 1,
        explain: "This is live constraint 1 in CLAUDE.md's preamble. Every competitive price claim is also live again (OI-COST-09). This tutorial deliberately quotes no such figure.",
        cite: ["CLAUDE.md §2.1", "docs/np_cost_001.md"]
      },
      {
        id: "leg-gpl", type: "single",
        prompt: "A great signal-processing library is AGPL-3.0. Can it go into the app?",
        options: ["Yes, if attributed", "No: a library whose licence would oblige NeurOne's own code to be copyleft (GPL, AGPL) is not added", "Yes, server-side only", "Yes, if dynamically linked"],
        answer: 1,
        explain: "A principal ruling (2026-10-17) recorded in §22. It is also a SOUP question: every crate joins the SOUP register, and IEC 62304 requires known third-party software to be identified.",
        cite: ["CLAUDE.md §22"]
      },
      {
        id: "leg-citations", type: "single",
        prompt: "Why does a CI gate (`check-section-refs.ts`) fail the build over a firmware comment that cites a CLAUDE.md section number that no longer exists?",
        options: ["Style", "Those citations are the regulatory record. When Rev 33 moved sections 7–15 out of CLAUDE.md, 95 citations silently stopped resolving, and a 510(k) reviewer walking the traceability chain lands on nothing", "It slows compilation", "Doxygen needs it"],
        answer: 1,
        explain: "Traceability from requirement to design to code to test is what a submission is reviewed on. The gate re-derives valid section numbers from CLAUDE.md on every run rather than keeping a list that could rot.",
        cite: ["scripts/check-section-refs.ts (header)"]
      },
      {
        id: "leg-charger", type: "single",
        prompt: "A user plugs a third-party PD charger into an EU unit. What must the app do?",
        options: ["Block sessions until a branded charger is used", "Work, and inform (\"power level: reduced\"), never block. In the EU, chargers are branded recommendations, never proprietary requirements", "Warn and void the warranty", "Silently cap power"],
        answer: 1,
        explain: "§2.2 is locked and keyed to peak draw (T1 65 W PD, T2 100 W EPR), not price.",
        cite: ["CLAUDE.md §2.2", "CLAUDE.md §4.5"]
      },
      {
        id: "leg-treatment-consent", type: "single",
        prompt: "A person consented to treatment with every modality except tACS, then picks a protocol that uses PBM, audio and tACS. Under §6.4 (locked 2026-12-03), what must the app do?",
        options: ["Run PBM and audio, and skip tACS", "Run everything: treatment consent is a formality", "Refuse the protocol, never running it in part, and offer the consent screen; the protocol menu shows it yellow (a modality without consent)", "Run tACS at half current"],
        answer: 2,
        explain: "One consent to treatment covers every modality until counsel directs that a modality needs its own, and the person may consent in general or modality by modality. Menu colours, worst first: red (breaks a legal or medical limit), grey (a modality or module the helmet lacks), yellow (a modality without consent), green (runs completely). The EEG biometric-data consent stays separate, and the wording is a draft pending Clinical review (`OI-IFU-07`). Compare §3, where a ceiling refuses a protocol and never reshapes it.",
        cite: ["CLAUDE.md §6.4", "docs/np_sw_001.md (section 6.3.10)"]
      }
    ]
  },

  /* ─────────────────────────────────────────────────── 7. INTERACTIONS ── */
  {
    id: "interactions",
    title: "How choices interact",
    blurb: "Feedback loops, shared rules, and where one decision quietly constrains another.",
    why: "No rule here stands alone. A privacy rule changes a BLE reply. A security control lengthens a safety loop. A missing real-time clock rules out a business model's reminder. These questions follow the threads between decisions, which is where a locally sensible change does global damage.",
    read: ["CLAUDE.md (whole)", "docs/reference/data-architecture-detail.md", "docs/np_fw_hub_001.md (section 2.5)"],
    questions: [
      {
        id: "int-one-rule", type: "multi",
        prompt: "Which of these are the **same rule** (output must not depend on a sensitive predicate) applied in different places? Select all.",
        options: ["The fault-latch report's fixed shape: device-class bits only, no `tick_ms`, one record with no status-dependent behaviour", "`SESSION_STOP` and panic answering OK whatever happened on an unencrypted link", "Locale keys instead of literals", "Charge accumulation counting replayed frames", "Configuring cmake on `firmware/` rather than a subdirectory"],
        answer: [0, 1],
        explain: "Both remove a branch an observer could read: the shape of the output is the same whatever the sensitive fact is. `check-redaction-shape.ts` enforces it in firmware, and the stop and panic rows of the transfer table apply it to a BLE reply. The others are good rules about different things: text ownership, safe-direction counting, test registration.",
        cite: ["CLAUDE.md §5.1 (rule 2)", "scripts/check-redaction-shape.ts", "docs/np_fw_hub_001.md (section 2.5)"]
      },
      {
        id: "int-sig-loop", type: "single",
        prompt: "How does the session-signature control (security) interact with the IWDG timeout (safety)?",
        options: ["They are unrelated", "The Ed25519 verify runs inside the safety MCU's main loop, lengthening the worst-case iteration that the IWDG must exceed. The protection makes the hang backstop harder to tighten", "Signing makes the IWDG unnecessary", "The IWDG verifies signatures"],
        answer: 1,
        explain: "Every hang-hazard bound and interruption tolerance rests on one unmeasured figure (OI-SWCI-49). Measuring it on silicon is the highest-leverage action in that loop.",
        cite: ["firmware/safety_mcu/include/np_safety_config.h", "firmware/safety_mcu/src/np_safety_main.c (sig frame)"]
      },
      {
        id: "int-ratchet", type: "single",
        prompt: "\"Protection only goes up\" plus \"when in doubt, UHDR\" means SHDR fields move one way: out. Which locked feature does that ratchet quietly starve?",
        options: ["The consent engine", "Predictive maintenance (§5.2), whose survival models, fleet LSTM and Bayesian phases all train on SHDR", "Localisation", "The simulator"],
        answer: 1,
        explain: "Device condition must then come from device-only measurement (a known load in a harness or the maintenance dock), which is not built. The data architecture is right, and its cost shows up in a different section.",
        cite: ["CLAUDE.md §5.1", "CLAUDE.md §5.2"]
      },
      {
        id: "int-rtc", type: "single",
        prompt: "Product wants \"replace your sleeve every 30 days\" reminders to drive consumable revenue. What collides?",
        options: ["Nothing: easy to add", "Two rules: every consumable prompt is measurement-triggered, never calendar-triggered, and a threshold back-derived from a calendar interval *is* a calendar prompt (§2.3). Independently, there is no RTC backup (§4.5), so a calendar trigger cannot be implemented anyway", "Only the localisation of \"30 days\"", "The EU charger rule"],
        answer: 1,
        explain: "A commercial wish meets a policy rule and a hardware fact. A new prompt needs a Trigger-column row before it ships (`scripts/check-consumable-triggers.ts`), and inventing a trigger is design work.",
        cite: ["CLAUDE.md §2.3", "CLAUDE.md §4.5"]
      },
      {
        id: "int-pbm-math", type: "walk",
        prompt: "Walkthrough: the shipped preset `protocols/predefined/01-gamma-focus.npps` drives 660 nm and 808 nm, each at 322.4 mW/cm² peak, 25 % duty, 40 Hz, on the same zone. Assume both drive channels on one tile.",
        steps: [
          {
            prompt: "Peak check: is 322.4 mW/cm² within the 400 mW/cm² peak design figure?",
            options: ["Yes", "No"],
            answer: 0,
            explain: "322.4 ≤ 400. Note the comment in the file: these irradiances are conversions of former percentages, not evidence-sourced figures (register rows UC-064, UC-065)."
          },
          {
            prompt: "Time-averaged irradiance per channel is peak × duty. What is it?",
            options: ["322.4", "161.2", "80.6", "40.3"],
            answer: 2,
            explain: "322.4 × 0.25 = 80.6 mW/cm²."
          },
          {
            prompt: "The tile rule is Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1, where 200 × C_A is 200 at 660 nm and about 329 at 808 nm. What is the sum?",
            options: ["≈ 0.40", "≈ 0.65", "≈ 0.81", "≈ 1.30"],
            answer: 1,
            explain: "80.6/200 + 80.6/329 ≈ 0.403 + 0.245 ≈ 0.65 ≤ 1. It passes. (The C_A constants are themselves unverified, OI-BIBPBM-01, and the pre-signing check is not built, OI-HEXTILE-30/31.)"
          },
          {
            prompt: "An author raises both duty cycles to 50 %. The sum becomes about 1.30. What does the system do?",
            options: ["Scale the irradiance down to fit", "Lower the duty back to 38 %", "Refuse the protocol before it is signed; duty, mode and irradiance are the author's", "Run it with a warning"],
            answer: 2,
            explain: "\"A PBM ceiling refuses a protocol. It never reshapes one.\" If hardware cannot deliver a wanted protocol inside the ceilings, the hardware is redesigned."
          }
        ],
        cite: ["protocols/predefined/01-gamma-focus.npps", "CLAUDE.md §3"]
      },
      {
        id: "int-photic-zone", type: "single",
        prompt: "The Oz photoparoxysmal detector is not built (`OI-FWHUB-29`). An author uploads a protocol with PBM, audio and a 40 Hz photic visual block. What happens?",
        options: ["It runs in full: 40 Hz is gamma, outside the risk band", "PBM and audio run; only the visual block is skipped", "The hub refuses the whole protocol at load (`NP_HUB_ERR_PHOTIC_ZONE`) before anything is requested of the safety MCU: photic and combined visual modes at any whole-hertz frequency from 1 to 60 Hz are refused until the detector exists", "The visual block is retuned to 61 Hz so the rest can run"],
        answer: 2,
        explain: "`REQ-FWHUB-66`: `np_runner_load()` refuses it and leaves nothing behind (no lease, no descriptor, no event), and under `REQ-FWHUB-65` the goggles refuse the same zone at dispatch. The zone was 3–30 Hz until the principal raised the upper edge to 60 Hz on 2026-11-25 (`OI-FWHUB-37`, from the photic-stimulation literature) and lowered the bottom to 1 Hz on 2026-11-29 (`OI-FWHUB-38`). Its edges are `VISUAL_HIGH_RISK_MIN_HZ` and `_MAX_HZ` in `common/npps/constants.json`, generated into the hub's `np_app_wire_constants.h`, so the firmware has no hand-written copy to drift. The app's validator only warns, and an author can dismiss a warning, so the firmware refusal is the control. A missing safety function became a narrower feature set, not an unguarded one.",
        cite: ["docs/np_fw_hub_001.md (REQ-FWHUB-65, REQ-FWHUB-66)", "CLAUDE.md §4.2", "common/npps/constants.json"]
      },
      {
        id: "int-gamma-removed", type: "single",
        prompt: "The shipped preset Gamma Focus used to flash the goggles at 40 Hz. Once that zone was refused, what happened to the preset, and why?",
        options: ["Its visual block was retuned to a frequency outside the zone, so the preset still flickers", "Its visual block was **removed**, not retuned, because no evidence supports the stimulus at another rate; it returns only by a new ruling once the detector is armed", "The whole preset was deleted", "Nothing: the preset keeps the block and simply fails to load"],
        answer: 1,
        explain: "The preset's own comment records it (the principal, 2026-11-26, `OI-NPPS-LIMITS-01`). Retuning would have shipped a different stimulus with no evidence behind it, which is the content-level version of §3's rule that a ceiling refuses a protocol and never reshapes it. The description now says \"No visual flicker\"; the PBM and audio blocks are unchanged, so the PBM walkthrough in this module still holds.",
        cite: ["protocols/predefined/01-gamma-focus.npps", "CLAUDE.md §3"]
      },
      {
        id: "int-stealth", type: "single",
        prompt: "Stealth mode hides the status LEDs. Why does the BLE `STEALTH` characteristic require link encryption, and what can stealth never hide?",
        options: ["Encryption for performance; it hides everything", "Whether the wearer chose to hide the indicators is a fact about the person, so it is protected like UHDR in transit. Safety faults always fire regardless", "It doesn't need encryption; it hides faults too", "Only the red LED is affected"],
        answer: 1,
        explain: "A UI preference turned out to be personal data (REQ-FWHUB-86 (c)), and a privacy feature is bounded by the safety rule.",
        cite: ["CLAUDE.md §4.7", "docs/np_fw_hub_001.md (section 2.5 table)"]
      },
      {
        id: "int-tier-modules", type: "single",
        prompt: "A hardware engineer changes the PBM tile socket's pinout for a T1 cost reduction only. Which rule does that collide with?",
        options: ["None", "REQ-UPG-03: modules carry over to the purchaser's T2, so a change to a tile socket, accessory port or lens mount lands on both tiers or neither", "The charger policy", "§17"],
        answer: 1,
        explain: "\"New unit, never a conversion\" protects the regulatory boundary. \"Modules carry over\" protects the customer's investment, and that couples the two tiers' mechanical interfaces.",
        cite: ["CLAUDE.md §1", "docs/np_reg_upg_001.md"]
      },
      {
        id: "int-research-id", type: "single",
        prompt: "A study wants to follow participants over time. Combine §5.3 and §6.3: what happens?",
        options: ["The device sends its serial number so releases can be joined", "The study must declare tracking in its signed descriptor up front, and the default is none. With it, the device sends an identifier unique to that person **and that study**, the person is told in plain words and consents knowingly, k-anonymity applies to the linked series, and no device identifier reaches the research store", "NeurOne keeps a linkage table", "Tracking is impossible"],
        answer: 1,
        explain: "Several locked rulings combine here: OI-PRIV-70 (declared tracking), OI-PRIV-67 (no device identifier), \"no linkage table exists\", and per-study identifiers so studies cannot be joined to each other.",
        cite: ["CLAUDE.md §5.3", "CLAUDE.md §6.3"]
      },
      {
        id: "int-broadcast", type: "single",
        prompt: "Why does NeurOne publish each research request to **every** subscribed device instead of targeting likely participants?",
        options: ["It is cheaper", "Targeting would need NeurOne to know who consented to what, which is UHDR. Broadcasting lets each device compare its users' consents locally. The accepted cost is that the push service learns the app receives these broadcasts", "Push services require it", "To increase enrolment"],
        answer: 1,
        explain: "\"NeurOne builds no invitation list and filters nothing\" (OI-PRIV-68). The subscription record names no user, study or consent, and the device still does not trust the server: it re-verifies and re-checks via `ConsentEngine.admit()`.",
        cite: ["CLAUDE.md §6.3"]
      }
    ]
  }
];
