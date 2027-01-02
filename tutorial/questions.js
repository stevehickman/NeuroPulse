/*
 * NeurOne codebase tutorial: the question bank.
 *
 * This file holds structure and KEYS, never text (the CLAUDE.md §17 rule): every prompt, option, explanation and code sample is a
 * Q_* key in tutorial/locales/*.json, and the page resolves it with t() at render. A `cite`, `read` or `files` entry
 * that is a bare repository path stays literal (a path is an identifier); one that carries a note is a key.
 *
 * Every answer was checked against the file its `cite` names, on origin/main at 5693d066 (2026-12-06); what was
 * checked again since is listed in tutorial/README.md ("Keeping it true"). When the code or the rule moves, the question is wrong: fix the English in tutorial/locales/en.json in the same change (tutorial/README.md).
 *
 * Question types:
 *   single  one right option (answer: index)
 *   multi   a set of right options, graded as a set (answer: [indices])
 *   order   options listed in the CORRECT order; the page shuffles them
 *   walk    a multi-step scenario; each step is a single-choice question with its own explanation
 */
window.TUTORIAL_MODULES = [
  {
    id: "code",
    title: "MOD_CODE_TITLE",
    blurb: "MOD_CODE_BLURB",
    why: "MOD_CODE_WHY",
    read: [
      "firmware/safety_mcu/src/np_safety_main.c",
      "firmware/safety_mcu/src/np_spi_watchdog.c",
      "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt",
      "common/npps-core/README.md"
    ],
    questions: [
      {
        id: "code-grant",
        type: "single",
        prompt: "Q_CODE_GRANT_PROMPT",
        options: ["Q_CODE_GRANT_OPT_1", "Q_CODE_GRANT_OPT_2", "Q_CODE_GRANT_OPT_3", "Q_CODE_GRANT_OPT_4"],
        answer: 1,
        explain: "Q_CODE_GRANT_EXPLAIN",
        cite: ["Q_CODE_GRANT_CITE_1", "Q_CODE_GRANT_CITE_2"]
      },
      {
        id: "code-replay",
        type: "single",
        prompt: "Q_CODE_REPLAY_PROMPT",
        options: ["Q_CODE_REPLAY_OPT_1", "Q_CODE_REPLAY_OPT_2", "Q_CODE_REPLAY_OPT_3", "Q_CODE_REPLAY_OPT_4"],
        answer: 1,
        explain: "Q_CODE_REPLAY_EXPLAIN",
        cite: ["Q_CODE_REPLAY_CITE_1"]
      },
      {
        id: "code-allchannel",
        type: "multi",
        prompt: "Q_CODE_ALLCHANNEL_PROMPT",
        options: [
          "Q_CODE_ALLCHANNEL_OPT_1",
          "Q_CODE_ALLCHANNEL_OPT_2",
          "Q_CODE_ALLCHANNEL_OPT_3",
          "Q_CODE_ALLCHANNEL_OPT_4",
          "Q_CODE_ALLCHANNEL_OPT_5",
          "Q_CODE_ALLCHANNEL_OPT_6"
        ],
        answer: [0, 1, 2, 3],
        explain: "Q_CODE_ALLCHANNEL_EXPLAIN",
        cite: ["firmware/safety_mcu/src/np_spi_watchdog.c", "Q_CODE_ALLCHANNEL_CITE_2"]
      },
      {
        id: "code-packed",
        type: "single",
        prompt: "Q_CODE_PACKED_PROMPT",
        options: ["Q_CODE_PACKED_OPT_1", "Q_CODE_PACKED_OPT_2", "Q_CODE_PACKED_OPT_3", "Q_CODE_PACKED_OPT_4"],
        answer: 1,
        explain: "Q_CODE_PACKED_EXPLAIN",
        cite: ["Q_CODE_PACKED_CITE_1"]
      },
      {
        id: "code-dt",
        type: "single",
        prompt: "Q_CODE_DT_PROMPT",
        options: ["Q_CODE_DT_OPT_1", "Q_CODE_DT_OPT_2", "Q_CODE_DT_OPT_3", "Q_CODE_DT_OPT_4"],
        answer: 2,
        explain: "Q_CODE_DT_EXPLAIN",
        cite: ["firmware/safety_mcu/src/np_safety_main.c", "firmware/common/include/np_shared_constants.h"]
      },
      {
        id: "code-liveness",
        type: "single",
        prompt: "Q_CODE_LIVENESS_PROMPT",
        options: ["Q_CODE_LIVENESS_OPT_1", "Q_CODE_LIVENESS_OPT_2", "Q_CODE_LIVENESS_OPT_3", "Q_CODE_LIVENESS_OPT_4"],
        answer: 1,
        explain: "Q_CODE_LIVENESS_EXPLAIN",
        cite: ["firmware/safety_mcu/src/np_spi_watchdog.c"]
      },
      {
        id: "code-wrap",
        type: "single",
        prompt: "Q_CODE_WRAP_PROMPT",
        options: ["Q_CODE_WRAP_OPT_1", "Q_CODE_WRAP_OPT_2", "Q_CODE_WRAP_OPT_3", "Q_CODE_WRAP_OPT_4"],
        answer: 1,
        explain: "Q_CODE_WRAP_EXPLAIN",
        cite: ["Q_CODE_WRAP_CITE_1"]
      },
      {
        id: "code-zero-key",
        type: "single",
        prompt: "Q_CODE_ZERO_KEY_PROMPT",
        options: ["Q_CODE_ZERO_KEY_OPT_1", "Q_CODE_ZERO_KEY_OPT_2", "Q_CODE_ZERO_KEY_OPT_3", "Q_CODE_ZERO_KEY_OPT_4"],
        answer: 2,
        explain: "Q_CODE_ZERO_KEY_EXPLAIN",
        cite: ["firmware/hub_control/src/np_proto_verify.c"]
      },
      {
        id: "code-admit-order",
        type: "single",
        prompt: "Q_CODE_ADMIT_ORDER_PROMPT",
        options: ["Q_CODE_ADMIT_ORDER_OPT_1", "Q_CODE_ADMIT_ORDER_OPT_2", "Q_CODE_ADMIT_ORDER_OPT_3", "Q_CODE_ADMIT_ORDER_OPT_4"],
        answer: 1,
        explain: "Q_CODE_ADMIT_ORDER_EXPLAIN",
        cite: ["Q_CODE_ADMIT_ORDER_CITE_1"]
      },
      {
        id: "code-generated",
        type: "single",
        prompt: "Q_CODE_GENERATED_PROMPT",
        options: ["Q_CODE_GENERATED_OPT_1", "Q_CODE_GENERATED_OPT_2", "Q_CODE_GENERATED_OPT_3", "Q_CODE_GENERATED_OPT_4"],
        answer: 1,
        explain: "Q_CODE_GENERATED_EXPLAIN",
        cite: ["Q_CODE_GENERATED_CITE_1", "common/npps/constants.json"]
      },
      {
        id: "code-verifier",
        type: "single",
        prompt: "Q_CODE_VERIFIER_PROMPT",
        options: ["Q_CODE_VERIFIER_OPT_1", "Q_CODE_VERIFIER_OPT_2", "Q_CODE_VERIFIER_OPT_3", "Q_CODE_VERIFIER_OPT_4"],
        answer: 1,
        explain: "Q_CODE_VERIFIER_EXPLAIN",
        cite: ["Q_CODE_VERIFIER_CITE_1"]
      },
      {
        id: "code-core-text",
        type: "single",
        prompt: "Q_CODE_CORE_TEXT_PROMPT",
        options: ["Q_CODE_CORE_TEXT_OPT_1", "Q_CODE_CORE_TEXT_OPT_2", "Q_CODE_CORE_TEXT_OPT_3", "Q_CODE_CORE_TEXT_OPT_4"],
        answer: 1,
        explain: "Q_CODE_CORE_TEXT_EXPLAIN",
        cite: ["Q_CODE_CORE_TEXT_CITE_1", "Q_CODE_CORE_TEXT_CITE_2"]
      }
    ]
  },
  {
    id: "arch",
    title: "MOD_ARCH_TITLE",
    blurb: "MOD_ARCH_BLURB",
    why: "MOD_ARCH_WHY",
    read: ["MOD_ARCH_READ_1", "common/npps-core/README.md", "MOD_ARCH_READ_3"],
    questions: [
      {
        id: "arch-owner",
        type: "single",
        prompt: "Q_ARCH_OWNER_PROMPT",
        options: ["Q_ARCH_OWNER_OPT_1", "Q_ARCH_OWNER_OPT_2", "Q_ARCH_OWNER_OPT_3", "Q_ARCH_OWNER_OPT_4"],
        answer: 2,
        explain: "Q_ARCH_OWNER_EXPLAIN",
        cite: ["Q_ARCH_OWNER_CITE_1", "Q_ARCH_OWNER_CITE_2"]
      },
      {
        id: "arch-timing",
        type: "single",
        prompt: "Q_ARCH_TIMING_PROMPT",
        options: ["Q_ARCH_TIMING_OPT_1", "Q_ARCH_TIMING_OPT_2", "Q_ARCH_TIMING_OPT_3", "Q_ARCH_TIMING_OPT_4"],
        answer: 0,
        explain: "Q_ARCH_TIMING_EXPLAIN",
        cite: ["firmware/common/include/np_shared_constants.h", "Q_ARCH_TIMING_CITE_2"]
      },
      {
        id: "arch-iwdg",
        type: "single",
        prompt: "Q_ARCH_IWDG_PROMPT",
        options: ["Q_ARCH_IWDG_OPT_1", "Q_ARCH_IWDG_OPT_2", "Q_ARCH_IWDG_OPT_3", "Q_ARCH_IWDG_OPT_4"],
        answer: 2,
        explain: "Q_ARCH_IWDG_EXPLAIN",
        cite: ["Q_ARCH_IWDG_CITE_1"]
      },
      {
        id: "arch-t2-lines",
        type: "multi",
        prompt: "Q_ARCH_T2_LINES_PROMPT",
        options: [
          "Q_ARCH_T2_LINES_OPT_1",
          "Q_ARCH_T2_LINES_OPT_2",
          "Q_ARCH_T2_LINES_OPT_3",
          "Q_ARCH_T2_LINES_OPT_4",
          "Q_ARCH_T2_LINES_OPT_5",
          "Q_ARCH_T2_LINES_OPT_6"
        ],
        answer: [0, 1, 2, 3],
        explain: "Q_ARCH_T2_LINES_EXPLAIN",
        cite: ["firmware/safety_mcu/include/np_safety_protocol.h", "Q_ARCH_T2_LINES_CITE_2"]
      },
      {
        id: "arch-t2-flag",
        type: "single",
        prompt: "Q_ARCH_T2_FLAG_PROMPT",
        options: ["Q_ARCH_T2_FLAG_OPT_1", "Q_ARCH_T2_FLAG_OPT_2", "Q_ARCH_T2_FLAG_OPT_3", "Q_ARCH_T2_FLAG_OPT_4"],
        answer: 1,
        explain: "Q_ARCH_T2_FLAG_EXPLAIN",
        cite: ["Q_ARCH_T2_FLAG_CITE_1", "Q_ARCH_T2_FLAG_CITE_2"]
      },
      {
        id: "arch-core",
        type: "single",
        prompt: "Q_ARCH_CORE_PROMPT",
        options: ["Q_ARCH_CORE_OPT_1", "Q_ARCH_CORE_OPT_2", "Q_ARCH_CORE_OPT_3", "Q_ARCH_CORE_OPT_4"],
        answer: 1,
        explain: "Q_ARCH_CORE_EXPLAIN",
        cite: ["common/npps-core/README.md", "Q_ARCH_CORE_CITE_2"]
      },
      {
        id: "arch-placement",
        type: "single",
        prompt: "Q_ARCH_PLACEMENT_PROMPT",
        options: ["Q_ARCH_PLACEMENT_OPT_1", "Q_ARCH_PLACEMENT_OPT_2", "Q_ARCH_PLACEMENT_OPT_3", "Q_ARCH_PLACEMENT_OPT_4"],
        answer: 2,
        explain: "Q_ARCH_PLACEMENT_EXPLAIN",
        cite: ["Q_ARCH_PLACEMENT_CITE_1"]
      },
      {
        id: "arch-uhdr-key",
        type: "single",
        prompt: "Q_ARCH_UHDR_KEY_PROMPT",
        options: ["Q_ARCH_UHDR_KEY_OPT_1", "Q_ARCH_UHDR_KEY_OPT_2", "Q_ARCH_UHDR_KEY_OPT_3", "Q_ARCH_UHDR_KEY_OPT_4"],
        answer: 1,
        explain: "Q_ARCH_UHDR_KEY_EXPLAIN",
        cite: ["Q_ARCH_UHDR_KEY_CITE_1", "docs/np_app_presence_001.md"]
      },
      {
        id: "arch-autonomous",
        type: "single",
        prompt: "Q_ARCH_AUTONOMOUS_PROMPT",
        options: ["Q_ARCH_AUTONOMOUS_OPT_1", "Q_ARCH_AUTONOMOUS_OPT_2", "Q_ARCH_AUTONOMOUS_OPT_3", "Q_ARCH_AUTONOMOUS_OPT_4"],
        answer: 1,
        explain: "Q_ARCH_AUTONOMOUS_EXPLAIN",
        cite: ["Q_ARCH_AUTONOMOUS_CITE_1", "Q_ARCH_AUTONOMOUS_CITE_2", "Q_ARCH_AUTONOMOUS_CITE_3"]
      },
      {
        id: "arch-transport-gap",
        type: "single",
        prompt: "Q_ARCH_TRANSPORT_GAP_PROMPT",
        options: ["Q_ARCH_TRANSPORT_GAP_OPT_1", "Q_ARCH_TRANSPORT_GAP_OPT_2", "Q_ARCH_TRANSPORT_GAP_OPT_3", "Q_ARCH_TRANSPORT_GAP_OPT_4"],
        answer: 1,
        explain: "Q_ARCH_TRANSPORT_GAP_EXPLAIN",
        cite: ["Q_ARCH_TRANSPORT_GAP_CITE_1", "Q_ARCH_TRANSPORT_GAP_CITE_2"]
      },
      {
        id: "arch-dual-record",
        type: "single",
        prompt: "Q_ARCH_DUAL_RECORD_PROMPT",
        options: ["Q_ARCH_DUAL_RECORD_OPT_1", "Q_ARCH_DUAL_RECORD_OPT_2", "Q_ARCH_DUAL_RECORD_OPT_3", "Q_ARCH_DUAL_RECORD_OPT_4"],
        answer: 1,
        explain: "Q_ARCH_DUAL_RECORD_EXPLAIN",
        cite: ["Q_ARCH_DUAL_RECORD_CITE_1"]
      }
    ]
  },
  {
    id: "howto",
    title: "MOD_HOWTO_TITLE",
    blurb: "MOD_HOWTO_BLURB",
    why: "MOD_HOWTO_WHY",
    read: ["BUILDING.md", "docs/revisions/README.md", "MOD_HOWTO_READ_3", "docs/reference/localization.md"],
    questions: [
      {
        id: "howto-doc-order",
        type: "order",
        prompt: "Q_HOWTO_DOC_ORDER_PROMPT",
        options: ["Q_HOWTO_DOC_ORDER_OPT_1", "Q_HOWTO_DOC_ORDER_OPT_2", "Q_HOWTO_DOC_ORDER_OPT_3", "Q_HOWTO_DOC_ORDER_OPT_4", "Q_HOWTO_DOC_ORDER_OPT_5"],
        explain: "Q_HOWTO_DOC_ORDER_EXPLAIN",
        cite: ["docs/revisions/README.md"]
      },
      {
        id: "howto-close-oi",
        type: "walk",
        prompt: "Q_HOWTO_CLOSE_OI_PROMPT",
        steps: [
          {
            prompt: "Q_HOWTO_CLOSE_OI_STEP_1_PROMPT",
            options: ["Q_HOWTO_CLOSE_OI_STEP_1_OPT_1", "Q_HOWTO_CLOSE_OI_STEP_1_OPT_2", "Q_HOWTO_CLOSE_OI_STEP_1_OPT_3", "Q_HOWTO_CLOSE_OI_STEP_1_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CLOSE_OI_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CLOSE_OI_STEP_2_PROMPT",
            options: ["Q_HOWTO_CLOSE_OI_STEP_2_OPT_1", "Q_HOWTO_CLOSE_OI_STEP_2_OPT_2", "Q_HOWTO_CLOSE_OI_STEP_2_OPT_3", "Q_HOWTO_CLOSE_OI_STEP_2_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CLOSE_OI_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CLOSE_OI_STEP_3_PROMPT",
            options: ["Q_HOWTO_CLOSE_OI_STEP_3_OPT_1", "Q_HOWTO_CLOSE_OI_STEP_3_OPT_2", "Q_HOWTO_CLOSE_OI_STEP_3_OPT_3", "Q_HOWTO_CLOSE_OI_STEP_3_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CLOSE_OI_STEP_3_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CLOSE_OI_STEP_4_PROMPT",
            options: ["Q_HOWTO_CLOSE_OI_STEP_4_OPT_1", "Q_HOWTO_CLOSE_OI_STEP_4_OPT_2", "Q_HOWTO_CLOSE_OI_STEP_4_OPT_3", "Q_HOWTO_CLOSE_OI_STEP_4_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CLOSE_OI_STEP_4_EXPLAIN"
          }
        ],
        cite: ["Q_HOWTO_CLOSE_OI_CITE_1"]
      },
      {
        id: "howto-string",
        type: "walk",
        prompt: "Q_HOWTO_STRING_PROMPT",
        steps: [
          {
            prompt: "Q_HOWTO_STRING_STEP_1_PROMPT",
            options: ["Q_HOWTO_STRING_STEP_1_OPT_1", "Q_HOWTO_STRING_STEP_1_OPT_2", "Q_HOWTO_STRING_STEP_1_OPT_3", "Q_HOWTO_STRING_STEP_1_OPT_4"],
            answer: 2,
            explain: "Q_HOWTO_STRING_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_STRING_STEP_2_PROMPT",
            options: ["Q_HOWTO_STRING_STEP_2_OPT_1", "Q_HOWTO_STRING_STEP_2_OPT_2", "Q_HOWTO_STRING_STEP_2_OPT_3", "Q_HOWTO_STRING_STEP_2_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_STRING_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_STRING_STEP_3_PROMPT",
            options: ["Q_HOWTO_STRING_STEP_3_OPT_1", "Q_HOWTO_STRING_STEP_3_OPT_2", "Q_HOWTO_STRING_STEP_3_OPT_3", "Q_HOWTO_STRING_STEP_3_OPT_4"],
            answer: 0,
            explain: "Q_HOWTO_STRING_STEP_3_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_STRING_STEP_4_PROMPT",
            options: ["Q_HOWTO_STRING_STEP_4_OPT_1", "Q_HOWTO_STRING_STEP_4_OPT_2", "Q_HOWTO_STRING_STEP_4_OPT_3", "Q_HOWTO_STRING_STEP_4_OPT_4"],
            answer: 0,
            explain: "Q_HOWTO_STRING_STEP_4_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_STRING_STEP_5_PROMPT",
            options: ["Q_HOWTO_STRING_STEP_5_OPT_1", "Q_HOWTO_STRING_STEP_5_OPT_2", "Q_HOWTO_STRING_STEP_5_OPT_3", "Q_HOWTO_STRING_STEP_5_OPT_4"],
            answer: 2,
            explain: "Q_HOWTO_STRING_STEP_5_EXPLAIN"
          }
        ],
        cite: ["Q_HOWTO_STRING_CITE_1", "docs/reference/localization.md"]
      },
      {
        id: "howto-safety-test",
        type: "walk",
        prompt: "Q_HOWTO_SAFETY_TEST_PROMPT",
        steps: [
          {
            prompt: "Q_HOWTO_SAFETY_TEST_STEP_1_PROMPT",
            options: [
              "Q_HOWTO_SAFETY_TEST_STEP_1_OPT_1",
              "Q_HOWTO_SAFETY_TEST_STEP_1_OPT_2",
              "Q_HOWTO_SAFETY_TEST_STEP_1_OPT_3",
              "Q_HOWTO_SAFETY_TEST_STEP_1_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SAFETY_TEST_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SAFETY_TEST_STEP_2_PROMPT",
            options: [
              "Q_HOWTO_SAFETY_TEST_STEP_2_OPT_1",
              "Q_HOWTO_SAFETY_TEST_STEP_2_OPT_2",
              "Q_HOWTO_SAFETY_TEST_STEP_2_OPT_3",
              "Q_HOWTO_SAFETY_TEST_STEP_2_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SAFETY_TEST_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SAFETY_TEST_STEP_3_PROMPT",
            options: [
              "Q_HOWTO_SAFETY_TEST_STEP_3_OPT_1",
              "Q_HOWTO_SAFETY_TEST_STEP_3_OPT_2",
              "Q_HOWTO_SAFETY_TEST_STEP_3_OPT_3",
              "Q_HOWTO_SAFETY_TEST_STEP_3_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SAFETY_TEST_STEP_3_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SAFETY_TEST_STEP_4_PROMPT",
            options: [
              "Q_HOWTO_SAFETY_TEST_STEP_4_OPT_1",
              "Q_HOWTO_SAFETY_TEST_STEP_4_OPT_2",
              "Q_HOWTO_SAFETY_TEST_STEP_4_OPT_3",
              "Q_HOWTO_SAFETY_TEST_STEP_4_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SAFETY_TEST_STEP_4_EXPLAIN"
          }
        ],
        cite: ["BUILDING.md", "scripts/req-trace.ts", "Q_HOWTO_SAFETY_TEST_CITE_3"]
      },
      {
        id: "howto-constant",
        type: "walk",
        prompt: "Q_HOWTO_CONSTANT_PROMPT",
        steps: [
          {
            prompt: "Q_HOWTO_CONSTANT_STEP_1_PROMPT",
            options: ["Q_HOWTO_CONSTANT_STEP_1_OPT_1", "Q_HOWTO_CONSTANT_STEP_1_OPT_2", "Q_HOWTO_CONSTANT_STEP_1_OPT_3", "Q_HOWTO_CONSTANT_STEP_1_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CONSTANT_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CONSTANT_STEP_2_PROMPT",
            options: ["Q_HOWTO_CONSTANT_STEP_2_OPT_1", "Q_HOWTO_CONSTANT_STEP_2_OPT_2", "Q_HOWTO_CONSTANT_STEP_2_OPT_3", "Q_HOWTO_CONSTANT_STEP_2_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CONSTANT_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CONSTANT_STEP_3_PROMPT",
            options: ["Q_HOWTO_CONSTANT_STEP_3_OPT_1", "Q_HOWTO_CONSTANT_STEP_3_OPT_2", "Q_HOWTO_CONSTANT_STEP_3_OPT_3", "Q_HOWTO_CONSTANT_STEP_3_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CONSTANT_STEP_3_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CONSTANT_STEP_4_PROMPT",
            options: ["Q_HOWTO_CONSTANT_STEP_4_OPT_1", "Q_HOWTO_CONSTANT_STEP_4_OPT_2", "Q_HOWTO_CONSTANT_STEP_4_OPT_3", "Q_HOWTO_CONSTANT_STEP_4_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CONSTANT_STEP_4_EXPLAIN"
          }
        ],
        cite: ["Q_HOWTO_CONSTANT_CITE_1", "Q_HOWTO_CONSTANT_CITE_2", "scripts/sync-constants.ts"]
      },
      {
        id: "howto-shdr-field",
        type: "walk",
        prompt: "Q_HOWTO_SHDR_FIELD_PROMPT",
        steps: [
          {
            prompt: "Q_HOWTO_SHDR_FIELD_STEP_1_PROMPT",
            options: [
              "Q_HOWTO_SHDR_FIELD_STEP_1_OPT_1",
              "Q_HOWTO_SHDR_FIELD_STEP_1_OPT_2",
              "Q_HOWTO_SHDR_FIELD_STEP_1_OPT_3",
              "Q_HOWTO_SHDR_FIELD_STEP_1_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SHDR_FIELD_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SHDR_FIELD_STEP_2_PROMPT",
            options: [
              "Q_HOWTO_SHDR_FIELD_STEP_2_OPT_1",
              "Q_HOWTO_SHDR_FIELD_STEP_2_OPT_2",
              "Q_HOWTO_SHDR_FIELD_STEP_2_OPT_3",
              "Q_HOWTO_SHDR_FIELD_STEP_2_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SHDR_FIELD_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SHDR_FIELD_STEP_3_PROMPT",
            options: [
              "Q_HOWTO_SHDR_FIELD_STEP_3_OPT_1",
              "Q_HOWTO_SHDR_FIELD_STEP_3_OPT_2",
              "Q_HOWTO_SHDR_FIELD_STEP_3_OPT_3",
              "Q_HOWTO_SHDR_FIELD_STEP_3_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SHDR_FIELD_STEP_3_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SHDR_FIELD_STEP_4_PROMPT",
            options: [
              "Q_HOWTO_SHDR_FIELD_STEP_4_OPT_1",
              "Q_HOWTO_SHDR_FIELD_STEP_4_OPT_2",
              "Q_HOWTO_SHDR_FIELD_STEP_4_OPT_3",
              "Q_HOWTO_SHDR_FIELD_STEP_4_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SHDR_FIELD_STEP_4_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_SHDR_FIELD_STEP_5_PROMPT",
            options: [
              "Q_HOWTO_SHDR_FIELD_STEP_5_OPT_1",
              "Q_HOWTO_SHDR_FIELD_STEP_5_OPT_2",
              "Q_HOWTO_SHDR_FIELD_STEP_5_OPT_3",
              "Q_HOWTO_SHDR_FIELD_STEP_5_OPT_4"
            ],
            answer: 1,
            explain: "Q_HOWTO_SHDR_FIELD_STEP_5_EXPLAIN"
          }
        ],
        cite: ["Q_HOWTO_SHDR_FIELD_CITE_1", "scripts/check-redaction-shape.ts", "Q_HOWTO_SHDR_FIELD_CITE_3"]
      },
      {
        id: "howto-req-order",
        type: "order",
        prompt: "Q_HOWTO_REQ_ORDER_PROMPT",
        options: ["Q_HOWTO_REQ_ORDER_OPT_1", "Q_HOWTO_REQ_ORDER_OPT_2", "Q_HOWTO_REQ_ORDER_OPT_3", "Q_HOWTO_REQ_ORDER_OPT_4", "Q_HOWTO_REQ_ORDER_OPT_5"],
        explain: "Q_HOWTO_REQ_ORDER_EXPLAIN",
        cite: ["Q_HOWTO_REQ_ORDER_CITE_1", "Q_HOWTO_REQ_ORDER_CITE_2", "scripts/req-trace.ts"]
      },
      {
        id: "howto-crypto",
        type: "walk",
        prompt: "Q_HOWTO_CRYPTO_PROMPT",
        steps: [
          {
            prompt: "Q_HOWTO_CRYPTO_STEP_1_PROMPT",
            options: ["Q_HOWTO_CRYPTO_STEP_1_OPT_1", "Q_HOWTO_CRYPTO_STEP_1_OPT_2", "Q_HOWTO_CRYPTO_STEP_1_OPT_3", "Q_HOWTO_CRYPTO_STEP_1_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CRYPTO_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CRYPTO_STEP_2_PROMPT",
            options: ["Q_HOWTO_CRYPTO_STEP_2_OPT_1", "Q_HOWTO_CRYPTO_STEP_2_OPT_2", "Q_HOWTO_CRYPTO_STEP_2_OPT_3", "Q_HOWTO_CRYPTO_STEP_2_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CRYPTO_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_HOWTO_CRYPTO_STEP_3_PROMPT",
            options: ["Q_HOWTO_CRYPTO_STEP_3_OPT_1", "Q_HOWTO_CRYPTO_STEP_3_OPT_2", "Q_HOWTO_CRYPTO_STEP_3_OPT_3", "Q_HOWTO_CRYPTO_STEP_3_OPT_4"],
            answer: 1,
            explain: "Q_HOWTO_CRYPTO_STEP_3_EXPLAIN"
          }
        ],
        cite: ["Q_HOWTO_CRYPTO_CITE_1", "docs/reference/engineering-rules.md"]
      }
    ]
  },
  {
    id: "review",
    title: "MOD_REVIEW_TITLE",
    blurb: "MOD_REVIEW_BLURB",
    why: "MOD_REVIEW_WHY",
    read: ["MOD_REVIEW_READ_1", "MOD_REVIEW_READ_2", "MOD_REVIEW_READ_3"],
    questions: [
      {
        id: "rev-transition",
        type: "single",
        prompt: "Q_REV_TRANSITION_PROMPT",
        code: "Q_REV_TRANSITION_CODE",
        options: ["Q_REV_TRANSITION_OPT_1", "Q_REV_TRANSITION_OPT_2", "Q_REV_TRANSITION_OPT_3", "Q_REV_TRANSITION_OPT_4"],
        answer: 2,
        explain: "Q_REV_TRANSITION_EXPLAIN",
        cite: ["Q_REV_TRANSITION_CITE_1", "Q_REV_TRANSITION_CITE_2"]
      },
      {
        id: "rev-oracle",
        type: "single",
        prompt: "Q_REV_ORACLE_PROMPT",
        code: "Q_REV_ORACLE_CODE",
        options: ["Q_REV_ORACLE_OPT_1", "Q_REV_ORACLE_OPT_2", "Q_REV_ORACLE_OPT_3", "Q_REV_ORACLE_OPT_4"],
        answer: 2,
        explain: "Q_REV_ORACLE_EXPLAIN",
        cite: ["scripts/check-redaction-shape.ts", "Q_REV_ORACLE_CITE_2"]
      },
      {
        id: "rev-clamp",
        type: "single",
        prompt: "Q_REV_CLAMP_PROMPT",
        code: "Q_REV_CLAMP_CODE",
        options: ["Q_REV_CLAMP_OPT_1", "Q_REV_CLAMP_OPT_2", "Q_REV_CLAMP_OPT_3", "Q_REV_CLAMP_OPT_4"],
        answer: 1,
        explain: "Q_REV_CLAMP_EXPLAIN",
        cite: ["Q_REV_CLAMP_CITE_1"]
      },
      {
        id: "rev-grant-bit",
        type: "single",
        prompt: "Q_REV_GRANT_BIT_PROMPT",
        code: "Q_REV_GRANT_BIT_CODE",
        options: ["Q_REV_GRANT_BIT_OPT_1", "Q_REV_GRANT_BIT_OPT_2", "Q_REV_GRANT_BIT_OPT_3", "Q_REV_GRANT_BIT_OPT_4"],
        answer: 1,
        explain: "Q_REV_GRANT_BIT_EXPLAIN",
        cite: ["Q_REV_GRANT_BIT_CITE_1", "Q_REV_GRANT_BIT_CITE_2"]
      },
      {
        id: "rev-ui-mark",
        type: "single",
        prompt: "Q_REV_UI_MARK_PROMPT",
        code: "Q_REV_UI_MARK_CODE",
        options: ["Q_REV_UI_MARK_OPT_1", "Q_REV_UI_MARK_OPT_2", "Q_REV_UI_MARK_OPT_3", "Q_REV_UI_MARK_OPT_4"],
        answer: 1,
        explain: "Q_REV_UI_MARK_EXPLAIN",
        cite: ["Q_REV_UI_MARK_CITE_1", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentStore.kt"]
      },
      {
        id: "rev-web-literal",
        type: "multi",
        prompt: "Q_REV_WEB_LITERAL_PROMPT",
        code: "Q_REV_WEB_LITERAL_CODE",
        options: ["Q_REV_WEB_LITERAL_OPT_1", "Q_REV_WEB_LITERAL_OPT_2", "Q_REV_WEB_LITERAL_OPT_3", "Q_REV_WEB_LITERAL_OPT_4", "Q_REV_WEB_LITERAL_OPT_5"],
        answer: [0, 1, 2, 3],
        explain: "Q_REV_WEB_LITERAL_EXPLAIN",
        cite: ["Q_REV_WEB_LITERAL_CITE_1", "Q_REV_WEB_LITERAL_CITE_2", "Q_REV_WEB_LITERAL_CITE_3", "common/npps-core/README.md"]
      },
      {
        id: "rev-encrypt-stop",
        type: "single",
        prompt: "Q_REV_ENCRYPT_STOP_PROMPT",
        options: ["Q_REV_ENCRYPT_STOP_OPT_1", "Q_REV_ENCRYPT_STOP_OPT_2", "Q_REV_ENCRYPT_STOP_OPT_3", "Q_REV_ENCRYPT_STOP_OPT_4"],
        answer: 1,
        explain: "Q_REV_ENCRYPT_STOP_EXPLAIN",
        cite: ["Q_REV_ENCRYPT_STOP_CITE_1", "Q_REV_ENCRYPT_STOP_CITE_2"]
      },
      {
        id: "rev-revision",
        type: "single",
        prompt: "Q_REV_REVISION_PROMPT",
        options: ["Q_REV_REVISION_OPT_1", "Q_REV_REVISION_OPT_2", "Q_REV_REVISION_OPT_3", "Q_REV_REVISION_OPT_4"],
        answer: 1,
        explain: "Q_REV_REVISION_EXPLAIN",
        cite: ["docs/revisions/README.md"]
      },
      {
        id: "rev-paths-filter",
        type: "single",
        prompt: "Q_REV_PATHS_FILTER_PROMPT",
        options: ["Q_REV_PATHS_FILTER_OPT_1", "Q_REV_PATHS_FILTER_OPT_2", "Q_REV_PATHS_FILTER_OPT_3", "Q_REV_PATHS_FILTER_OPT_4"],
        answer: 1,
        explain: "Q_REV_PATHS_FILTER_EXPLAIN",
        cite: ["Q_REV_PATHS_FILTER_CITE_1", "scripts/check-ci-scope.ts"]
      },
      {
        id: "rev-zero-key",
        type: "single",
        prompt: "Q_REV_ZERO_KEY_PROMPT",
        code: "Q_REV_ZERO_KEY_CODE",
        options: ["Q_REV_ZERO_KEY_OPT_1", "Q_REV_ZERO_KEY_OPT_2", "Q_REV_ZERO_KEY_OPT_3", "Q_REV_ZERO_KEY_OPT_4"],
        answer: 1,
        explain: "Q_REV_ZERO_KEY_EXPLAIN",
        cite: ["firmware/hub_control/src/np_proto_verify.c"]
      }
    ]
  },
  {
    id: "tradeoffs",
    title: "MOD_TRADEOFFS_TITLE",
    blurb: "MOD_TRADEOFFS_BLURB",
    why: "MOD_TRADEOFFS_WHY",
    read: ["MOD_TRADEOFFS_READ_1", "docs/reference/claude-md-revision-history.md"],
    questions: [
      {
        id: "to-two-cpu",
        type: "single",
        prompt: "Q_TO_TWO_CPU_PROMPT",
        options: ["Q_TO_TWO_CPU_OPT_1", "Q_TO_TWO_CPU_OPT_2", "Q_TO_TWO_CPU_OPT_3", "Q_TO_TWO_CPU_OPT_4"],
        answer: 1,
        explain: "Q_TO_TWO_CPU_EXPLAIN",
        cite: ["Q_TO_TWO_CPU_CITE_1"]
      },
      {
        id: "to-rust-core",
        type: "single",
        prompt: "Q_TO_RUST_CORE_PROMPT",
        options: ["Q_TO_RUST_CORE_OPT_1", "Q_TO_RUST_CORE_OPT_2", "Q_TO_RUST_CORE_OPT_3", "Q_TO_RUST_CORE_OPT_4"],
        answer: 1,
        explain: "Q_TO_RUST_CORE_EXPLAIN",
        cite: ["common/npps-core/README.md"]
      },
      {
        id: "to-iwdg",
        type: "single",
        prompt: "Q_TO_IWDG_PROMPT",
        options: ["Q_TO_IWDG_OPT_1", "Q_TO_IWDG_OPT_2", "Q_TO_IWDG_OPT_3", "Q_TO_IWDG_OPT_4"],
        answer: 1,
        explain: "Q_TO_IWDG_EXPLAIN",
        cite: ["firmware/safety_mcu/include/np_safety_config.h"]
      },
      {
        id: "to-area-only",
        type: "single",
        prompt: "Q_TO_AREA_ONLY_PROMPT",
        options: ["Q_TO_AREA_ONLY_OPT_1", "Q_TO_AREA_ONLY_OPT_2", "Q_TO_AREA_ONLY_OPT_3", "Q_TO_AREA_ONLY_OPT_4"],
        answer: 1,
        explain: "Q_TO_AREA_ONLY_EXPLAIN",
        cite: ["Q_TO_AREA_ONLY_CITE_1", "Q_TO_AREA_ONLY_CITE_2"]
      },
      {
        id: "to-two-ceilings",
        type: "single",
        prompt: "Q_TO_TWO_CEILINGS_PROMPT",
        options: ["Q_TO_TWO_CEILINGS_OPT_1", "Q_TO_TWO_CEILINGS_OPT_2", "Q_TO_TWO_CEILINGS_OPT_3", "Q_TO_TWO_CEILINGS_OPT_4"],
        answer: 1,
        explain: "Q_TO_TWO_CEILINGS_EXPLAIN",
        cite: ["Q_TO_TWO_CEILINGS_CITE_1", "Q_TO_TWO_CEILINGS_CITE_2"]
      },
      {
        id: "to-wired",
        type: "single",
        prompt: "Q_TO_WIRED_PROMPT",
        options: ["Q_TO_WIRED_OPT_1", "Q_TO_WIRED_OPT_2", "Q_TO_WIRED_OPT_3", "Q_TO_WIRED_OPT_4"],
        answer: 1,
        explain: "Q_TO_WIRED_EXPLAIN",
        cite: ["Q_TO_WIRED_CITE_1", "Q_TO_WIRED_CITE_2", "Q_TO_WIRED_CITE_3"]
      },
      {
        id: "to-dfu",
        type: "single",
        prompt: "Q_TO_DFU_PROMPT",
        options: ["Q_TO_DFU_OPT_1", "Q_TO_DFU_OPT_2", "Q_TO_DFU_OPT_3", "Q_TO_DFU_OPT_4"],
        answer: 3,
        explain: "Q_TO_DFU_EXPLAIN",
        cite: ["Q_TO_DFU_CITE_1", "Q_TO_DFU_CITE_2"]
      },
      {
        id: "to-fragments",
        type: "single",
        prompt: "Q_TO_FRAGMENTS_PROMPT",
        options: ["Q_TO_FRAGMENTS_OPT_1", "Q_TO_FRAGMENTS_OPT_2", "Q_TO_FRAGMENTS_OPT_3", "Q_TO_FRAGMENTS_OPT_4"],
        answer: 1,
        explain: "Q_TO_FRAGMENTS_EXPLAIN",
        cite: ["docs/revisions/README.md"]
      }
    ]
  },
  {
    id: "legal",
    title: "MOD_LEGAL_TITLE",
    blurb: "MOD_LEGAL_BLURB",
    why: "MOD_LEGAL_WHY",
    read: ["MOD_LEGAL_READ_1", "docs/reference/regulatory-strategy.md", "docs/np_reg_upg_001.md"],
    questions: [
      {
        id: "leg-upgrade-copy",
        type: "single",
        prompt: "Q_LEG_UPGRADE_COPY_PROMPT",
        options: ["Q_LEG_UPGRADE_COPY_OPT_1", "Q_LEG_UPGRADE_COPY_OPT_2", "Q_LEG_UPGRADE_COPY_OPT_3", "Q_LEG_UPGRADE_COPY_OPT_4"],
        answer: 1,
        explain: "Q_LEG_UPGRADE_COPY_EXPLAIN",
        cite: ["Q_LEG_UPGRADE_COPY_CITE_1", "Q_LEG_UPGRADE_COPY_CITE_2"]
      },
      {
        id: "leg-62304",
        type: "single",
        prompt: "Q_LEG_62304_PROMPT",
        options: ["Q_LEG_62304_OPT_1", "Q_LEG_62304_OPT_2", "Q_LEG_62304_OPT_3", "Q_LEG_62304_OPT_4"],
        answer: 1,
        explain: "Q_LEG_62304_EXPLAIN",
        cite: ["Q_LEG_62304_CITE_1"]
      },
      {
        id: "leg-42c",
        type: "single",
        prompt: "Q_LEG_42C_PROMPT",
        options: ["Q_LEG_42C_OPT_1", "Q_LEG_42C_OPT_2", "Q_LEG_42C_OPT_3", "Q_LEG_42C_OPT_4"],
        answer: 2,
        explain: "Q_LEG_42C_EXPLAIN",
        cite: ["Q_LEG_42C_CITE_1", "Q_LEG_42C_CITE_2"]
      },
      {
        id: "leg-vulnerable",
        type: "single",
        prompt: "Q_LEG_VULNERABLE_PROMPT",
        options: ["Q_LEG_VULNERABLE_OPT_1", "Q_LEG_VULNERABLE_OPT_2", "Q_LEG_VULNERABLE_OPT_3", "Q_LEG_VULNERABLE_OPT_4"],
        answer: 1,
        explain: "Q_LEG_VULNERABLE_EXPLAIN",
        cite: ["Q_LEG_VULNERABLE_CITE_1", "docs/reference/consent-engine.md"]
      },
      {
        id: "leg-withdrawal",
        type: "multi",
        prompt: "Q_LEG_WITHDRAWAL_PROMPT",
        options: ["Q_LEG_WITHDRAWAL_OPT_1", "Q_LEG_WITHDRAWAL_OPT_2", "Q_LEG_WITHDRAWAL_OPT_3", "Q_LEG_WITHDRAWAL_OPT_4", "Q_LEG_WITHDRAWAL_OPT_5"],
        answer: [0, 1, 3],
        explain: "Q_LEG_WITHDRAWAL_EXPLAIN",
        cite: ["Q_LEG_WITHDRAWAL_CITE_1", "Q_LEG_WITHDRAWAL_CITE_2", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt"]
      },
      {
        id: "leg-clinic",
        type: "single",
        prompt: "Q_LEG_CLINIC_PROMPT",
        options: ["Q_LEG_CLINIC_OPT_1", "Q_LEG_CLINIC_OPT_2", "Q_LEG_CLINIC_OPT_3", "Q_LEG_CLINIC_OPT_4"],
        answer: 1,
        explain: "Q_LEG_CLINIC_EXPLAIN",
        cite: ["Q_LEG_CLINIC_CITE_1"]
      },
      {
        id: "leg-emf-claim",
        type: "single",
        prompt: "Q_LEG_EMF_CLAIM_PROMPT",
        options: ["Q_LEG_EMF_CLAIM_OPT_1", "Q_LEG_EMF_CLAIM_OPT_2", "Q_LEG_EMF_CLAIM_OPT_3", "Q_LEG_EMF_CLAIM_OPT_4"],
        answer: 1,
        explain: "Q_LEG_EMF_CLAIM_EXPLAIN",
        cite: ["Q_LEG_EMF_CLAIM_CITE_1", "docs/np_bib_emf_001.md"]
      },
      {
        id: "leg-price",
        type: "single",
        prompt: "Q_LEG_PRICE_PROMPT",
        options: ["Q_LEG_PRICE_OPT_1", "Q_LEG_PRICE_OPT_2", "Q_LEG_PRICE_OPT_3", "Q_LEG_PRICE_OPT_4"],
        answer: 1,
        explain: "Q_LEG_PRICE_EXPLAIN",
        cite: ["Q_LEG_PRICE_CITE_1", "docs/np_cost_001.md"]
      },
      {
        id: "leg-gpl",
        type: "single",
        prompt: "Q_LEG_GPL_PROMPT",
        options: ["Q_LEG_GPL_OPT_1", "Q_LEG_GPL_OPT_2", "Q_LEG_GPL_OPT_3", "Q_LEG_GPL_OPT_4"],
        answer: 1,
        explain: "Q_LEG_GPL_EXPLAIN",
        cite: ["Q_LEG_GPL_CITE_1"]
      },
      {
        id: "leg-citations",
        type: "single",
        prompt: "Q_LEG_CITATIONS_PROMPT",
        options: ["Q_LEG_CITATIONS_OPT_1", "Q_LEG_CITATIONS_OPT_2", "Q_LEG_CITATIONS_OPT_3", "Q_LEG_CITATIONS_OPT_4"],
        answer: 1,
        explain: "Q_LEG_CITATIONS_EXPLAIN",
        cite: ["Q_LEG_CITATIONS_CITE_1"]
      },
      {
        id: "leg-charger",
        type: "single",
        prompt: "Q_LEG_CHARGER_PROMPT",
        options: ["Q_LEG_CHARGER_OPT_1", "Q_LEG_CHARGER_OPT_2", "Q_LEG_CHARGER_OPT_3", "Q_LEG_CHARGER_OPT_4"],
        answer: 1,
        explain: "Q_LEG_CHARGER_EXPLAIN",
        cite: ["Q_LEG_CHARGER_CITE_1", "Q_LEG_CHARGER_CITE_2"]
      },
      {
        id: "leg-treatment-consent",
        type: "single",
        prompt: "Q_LEG_TREATMENT_CONSENT_PROMPT",
        options: ["Q_LEG_TREATMENT_CONSENT_OPT_1", "Q_LEG_TREATMENT_CONSENT_OPT_2", "Q_LEG_TREATMENT_CONSENT_OPT_3", "Q_LEG_TREATMENT_CONSENT_OPT_4"],
        answer: 2,
        explain: "Q_LEG_TREATMENT_CONSENT_EXPLAIN",
        cite: ["Q_LEG_TREATMENT_CONSENT_CITE_1", "Q_LEG_TREATMENT_CONSENT_CITE_2"]
      }
    ]
  },
  {
    id: "interactions",
    title: "MOD_INTERACTIONS_TITLE",
    blurb: "MOD_INTERACTIONS_BLURB",
    why: "MOD_INTERACTIONS_WHY",
    read: ["MOD_INTERACTIONS_READ_1", "docs/reference/data-architecture-detail.md", "MOD_INTERACTIONS_READ_3"],
    questions: [
      {
        id: "int-one-rule",
        type: "multi",
        prompt: "Q_INT_ONE_RULE_PROMPT",
        options: ["Q_INT_ONE_RULE_OPT_1", "Q_INT_ONE_RULE_OPT_2", "Q_INT_ONE_RULE_OPT_3", "Q_INT_ONE_RULE_OPT_4", "Q_INT_ONE_RULE_OPT_5"],
        answer: [0, 1],
        explain: "Q_INT_ONE_RULE_EXPLAIN",
        cite: ["Q_INT_ONE_RULE_CITE_1", "scripts/check-redaction-shape.ts", "Q_INT_ONE_RULE_CITE_3"]
      },
      {
        id: "int-sig-loop",
        type: "single",
        prompt: "Q_INT_SIG_LOOP_PROMPT",
        options: ["Q_INT_SIG_LOOP_OPT_1", "Q_INT_SIG_LOOP_OPT_2", "Q_INT_SIG_LOOP_OPT_3", "Q_INT_SIG_LOOP_OPT_4"],
        answer: 1,
        explain: "Q_INT_SIG_LOOP_EXPLAIN",
        cite: ["firmware/safety_mcu/include/np_safety_config.h", "Q_INT_SIG_LOOP_CITE_2"]
      },
      {
        id: "int-ratchet",
        type: "single",
        prompt: "Q_INT_RATCHET_PROMPT",
        options: ["Q_INT_RATCHET_OPT_1", "Q_INT_RATCHET_OPT_2", "Q_INT_RATCHET_OPT_3", "Q_INT_RATCHET_OPT_4"],
        answer: 1,
        explain: "Q_INT_RATCHET_EXPLAIN",
        cite: ["Q_INT_RATCHET_CITE_1", "Q_INT_RATCHET_CITE_2"]
      },
      {
        id: "int-rtc",
        type: "single",
        prompt: "Q_INT_RTC_PROMPT",
        options: ["Q_INT_RTC_OPT_1", "Q_INT_RTC_OPT_2", "Q_INT_RTC_OPT_3", "Q_INT_RTC_OPT_4"],
        answer: 1,
        explain: "Q_INT_RTC_EXPLAIN",
        cite: ["Q_INT_RTC_CITE_1", "Q_INT_RTC_CITE_2"]
      },
      {
        id: "int-pbm-math",
        type: "walk",
        prompt: "Q_INT_PBM_MATH_PROMPT",
        steps: [
          {
            prompt: "Q_INT_PBM_MATH_STEP_1_PROMPT",
            options: ["Q_INT_PBM_MATH_STEP_1_OPT_1", "Q_INT_PBM_MATH_STEP_1_OPT_2"],
            answer: 0,
            explain: "Q_INT_PBM_MATH_STEP_1_EXPLAIN"
          },
          {
            prompt: "Q_INT_PBM_MATH_STEP_2_PROMPT",
            options: ["Q_INT_PBM_MATH_STEP_2_OPT_1", "Q_INT_PBM_MATH_STEP_2_OPT_2", "Q_INT_PBM_MATH_STEP_2_OPT_3", "Q_INT_PBM_MATH_STEP_2_OPT_4"],
            answer: 2,
            explain: "Q_INT_PBM_MATH_STEP_2_EXPLAIN"
          },
          {
            prompt: "Q_INT_PBM_MATH_STEP_3_PROMPT",
            options: ["Q_INT_PBM_MATH_STEP_3_OPT_1", "Q_INT_PBM_MATH_STEP_3_OPT_2", "Q_INT_PBM_MATH_STEP_3_OPT_3", "Q_INT_PBM_MATH_STEP_3_OPT_4"],
            answer: 1,
            explain: "Q_INT_PBM_MATH_STEP_3_EXPLAIN"
          },
          {
            prompt: "Q_INT_PBM_MATH_STEP_4_PROMPT",
            options: ["Q_INT_PBM_MATH_STEP_4_OPT_1", "Q_INT_PBM_MATH_STEP_4_OPT_2", "Q_INT_PBM_MATH_STEP_4_OPT_3", "Q_INT_PBM_MATH_STEP_4_OPT_4"],
            answer: 2,
            explain: "Q_INT_PBM_MATH_STEP_4_EXPLAIN"
          }
        ],
        cite: ["protocols/predefined/01-gamma-focus.npps", "Q_INT_PBM_MATH_CITE_2"]
      },
      {
        id: "int-photic-zone",
        type: "single",
        prompt: "Q_INT_PHOTIC_ZONE_PROMPT",
        options: ["Q_INT_PHOTIC_ZONE_OPT_1", "Q_INT_PHOTIC_ZONE_OPT_2", "Q_INT_PHOTIC_ZONE_OPT_3", "Q_INT_PHOTIC_ZONE_OPT_4"],
        answer: 2,
        explain: "Q_INT_PHOTIC_ZONE_EXPLAIN",
        cite: ["Q_INT_PHOTIC_ZONE_CITE_1", "Q_INT_PHOTIC_ZONE_CITE_2", "common/npps/constants.json"]
      },
      {
        id: "int-gamma-removed",
        type: "single",
        prompt: "Q_INT_GAMMA_REMOVED_PROMPT",
        options: ["Q_INT_GAMMA_REMOVED_OPT_1", "Q_INT_GAMMA_REMOVED_OPT_2", "Q_INT_GAMMA_REMOVED_OPT_3", "Q_INT_GAMMA_REMOVED_OPT_4"],
        answer: 1,
        explain: "Q_INT_GAMMA_REMOVED_EXPLAIN",
        cite: ["protocols/predefined/01-gamma-focus.npps", "Q_INT_GAMMA_REMOVED_CITE_2"]
      },
      {
        id: "int-stealth",
        type: "single",
        prompt: "Q_INT_STEALTH_PROMPT",
        options: ["Q_INT_STEALTH_OPT_1", "Q_INT_STEALTH_OPT_2", "Q_INT_STEALTH_OPT_3", "Q_INT_STEALTH_OPT_4"],
        answer: 1,
        explain: "Q_INT_STEALTH_EXPLAIN",
        cite: ["Q_INT_STEALTH_CITE_1", "Q_INT_STEALTH_CITE_2"]
      },
      {
        id: "int-tier-modules",
        type: "single",
        prompt: "Q_INT_TIER_MODULES_PROMPT",
        options: ["Q_INT_TIER_MODULES_OPT_1", "Q_INT_TIER_MODULES_OPT_2", "Q_INT_TIER_MODULES_OPT_3", "Q_INT_TIER_MODULES_OPT_4"],
        answer: 1,
        explain: "Q_INT_TIER_MODULES_EXPLAIN",
        cite: ["Q_INT_TIER_MODULES_CITE_1", "docs/np_reg_upg_001.md"]
      },
      {
        id: "int-research-id",
        type: "single",
        prompt: "Q_INT_RESEARCH_ID_PROMPT",
        options: ["Q_INT_RESEARCH_ID_OPT_1", "Q_INT_RESEARCH_ID_OPT_2", "Q_INT_RESEARCH_ID_OPT_3", "Q_INT_RESEARCH_ID_OPT_4"],
        answer: 1,
        explain: "Q_INT_RESEARCH_ID_EXPLAIN",
        cite: ["Q_INT_RESEARCH_ID_CITE_1", "Q_INT_RESEARCH_ID_CITE_2"]
      },
      {
        id: "int-broadcast",
        type: "single",
        prompt: "Q_INT_BROADCAST_PROMPT",
        options: ["Q_INT_BROADCAST_OPT_1", "Q_INT_BROADCAST_OPT_2", "Q_INT_BROADCAST_OPT_3", "Q_INT_BROADCAST_OPT_4"],
        answer: 1,
        explain: "Q_INT_BROADCAST_EXPLAIN",
        cite: ["Q_INT_BROADCAST_CITE_1"]
      }
    ]
  }
];
