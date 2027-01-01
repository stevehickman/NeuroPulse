/*
 * NeurOne codebase tutorial: dataflow diagrams and the safety-gate simulator.
 *
 * Structure and KEYS only (the CLAUDE.md §17 rule): every title, label, detail, edge label and step caption is a DIAG_*
 * or SIM_* key in tutorial/locales/*.json. Each diagram is data: nodes (with the files that implement them), edges,
 * and an ordered list of steps that the page animates. The simulator is a deliberately SIMPLIFIED teaching model of
 * the gate order in firmware/safety_mcu/src/np_safety_main.c. It is not the firmware, and when the two disagree the
 * firmware wins.
 */
window.TUTORIAL_DIAGRAMS = [
  {
    id: "session",
    title: "DIAG_SESSION_TITLE",
    intro: "DIAG_SESSION_INTRO",
    width: 980,
    height: 430,
    nodes: [
      {
        id: "npps",
        x: 20,
        y: 40,
        w: 150,
        h: 62,
        label: "DIAG_SESSION_NPPS_LABEL",
        sub: "DIAG_SESSION_NPPS_SUB",
        files: ["protocols/predefined/*.npps", "npps/grammar/"],
        detail: "DIAG_SESSION_NPPS_DETAIL"
      },
      {
        id: "core",
        x: 215,
        y: 40,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_CORE_LABEL",
        sub: "DIAG_SESSION_CORE_SUB",
        files: ["common/npps-core/src/parser.rs", "common/npps-core/src/validate.rs", "common/npps-core/src/resolve.rs"],
        detail: "DIAG_SESSION_CORE_DETAIL"
      },
      {
        id: "compile",
        x: 430,
        y: 40,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_COMPILE_LABEL",
        sub: "DIAG_SESSION_COMPILE_SUB",
        files: ["common/npps-core/src/compiler.rs", "DIAG_SESSION_COMPILE_FILE_2"],
        detail: "DIAG_SESSION_COMPILE_DETAIL"
      },
      {
        id: "sign",
        x: 645,
        y: 40,
        w: 150,
        h: 62,
        label: "DIAG_SESSION_SIGN_LABEL",
        sub: "DIAG_SESSION_SIGN_SUB",
        files: ["common/core/src/commonMain/kotlin/life/neurone/core/session/Ed25519ProtocolSigner.kt"],
        detail: "DIAG_SESSION_SIGN_DETAIL"
      },
      {
        id: "transport",
        x: 820,
        y: 40,
        w: 140,
        h: 62,
        label: "DIAG_SESSION_TRANSPORT_LABEL",
        sub: "DIAG_SESSION_TRANSPORT_SUB",
        files: ["firmware/hub_control/src/np_transport.c", "firmware/hub_control/src/np_gatt_server.c"],
        detail: "DIAG_SESSION_TRANSPORT_DETAIL"
      },
      {
        id: "verify",
        x: 820,
        y: 175,
        w: 140,
        h: 62,
        label: "DIAG_SESSION_VERIFY_LABEL",
        sub: "DIAG_SESSION_VERIFY_SUB",
        files: ["firmware/hub_control/src/np_proto_verify.c", "firmware/hub_control/src/np_upload_check.c"],
        detail: "DIAG_SESSION_VERIFY_DETAIL"
      },
      {
        id: "runner",
        x: 600,
        y: 175,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_RUNNER_LABEL",
        sub: "DIAG_SESSION_RUNNER_SUB",
        files: ["firmware/hub_control/src/np_session_runner.c", "firmware/hub_control/src/np_safety_spi.c", "firmware/hub_control/src/np_chan_decl.c"],
        detail: "DIAG_SESSION_RUNNER_DETAIL"
      },
      {
        id: "spi",
        x: 380,
        y: 175,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_SPI_LABEL",
        sub: "DIAG_SESSION_SPI_SUB",
        files: ["firmware/common/include/np_spi_wire_types.h", "firmware/safety_mcu/include/np_safety_protocol.h"],
        detail: "DIAG_SESSION_SPI_DETAIL"
      },
      {
        id: "safety",
        x: 160,
        y: 175,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_SAFETY_LABEL",
        sub: "DIAG_SESSION_SAFETY_SUB",
        files: ["firmware/safety_mcu/src/np_safety_main.c"],
        detail: "DIAG_SESSION_SAFETY_DETAIL"
      },
      {
        id: "gpio",
        x: 20,
        y: 300,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_GPIO_LABEL",
        sub: "DIAG_SESSION_GPIO_SUB",
        files: ["firmware/safety_mcu/src/np_gpio_mgr.c"],
        detail: "DIAG_SESSION_GPIO_DETAIL"
      },
      {
        id: "log",
        x: 600,
        y: 300,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_LOG_LABEL",
        sub: "DIAG_SESSION_LOG_SUB",
        files: ["firmware/edf/", "firmware/hub_control/src/np_session_log.c"],
        detail: "DIAG_SESSION_LOG_DETAIL"
      },
      {
        id: "reply",
        x: 380,
        y: 300,
        w: 170,
        h: 62,
        label: "DIAG_SESSION_REPLY_LABEL",
        sub: "DIAG_SESSION_REPLY_SUB",
        files: ["DIAG_SESSION_REPLY_FILE_1"],
        detail: "DIAG_SESSION_REPLY_DETAIL"
      }
    ],
    edges: [
      ["npps", "core", "DIAG_SESSION_EDGE_1"],
      ["core", "compile", "DIAG_SESSION_EDGE_2"],
      ["compile", "sign", "DIAG_SESSION_EDGE_3"],
      ["sign", "transport", "DIAG_SESSION_EDGE_4"],
      ["transport", "verify", "DIAG_SESSION_EDGE_5"],
      ["verify", "runner", "DIAG_SESSION_EDGE_6"],
      ["runner", "spi", "DIAG_SESSION_EDGE_7"],
      ["spi", "safety", "DIAG_SESSION_EDGE_8"],
      ["safety", "gpio", "DIAG_SESSION_EDGE_9"],
      ["safety", "reply", "DIAG_SESSION_EDGE_10"],
      ["reply", "runner", "DIAG_SESSION_EDGE_11"],
      ["runner", "log", "DIAG_SESSION_EDGE_12"]
    ],
    steps: [
      { on: ["npps"], say: "DIAG_SESSION_STEP_1" },
      { on: ["core", "npps>core"], say: "DIAG_SESSION_STEP_2" },
      { on: ["compile", "core>compile"], say: "DIAG_SESSION_STEP_3" },
      { on: ["sign", "compile>sign"], say: "DIAG_SESSION_STEP_4" },
      { on: ["transport", "sign>transport"], say: "DIAG_SESSION_STEP_5" },
      { on: ["verify", "transport>verify"], say: "DIAG_SESSION_STEP_6" },
      { on: ["runner", "verify>runner"], say: "DIAG_SESSION_STEP_7" },
      { on: ["spi", "runner>spi"], say: "DIAG_SESSION_STEP_8" },
      { on: ["safety", "spi>safety"], say: "DIAG_SESSION_STEP_9" },
      { on: ["gpio", "safety>gpio"], say: "DIAG_SESSION_STEP_10" },
      { on: ["reply", "safety>reply", "reply>runner"], say: "DIAG_SESSION_STEP_11" },
      { on: ["log", "runner>log"], say: "DIAG_SESSION_STEP_12" }
    ]
  },
  {
    id: "data",
    title: "DIAG_DATA_TITLE",
    intro: "DIAG_DATA_INTRO",
    width: 980,
    height: 470,
    nodes: [
      {
        id: "session",
        x: 20,
        y: 190,
        w: 140,
        h: 62,
        label: "DIAG_DATA_SESSION_LABEL",
        sub: "DIAG_DATA_SESSION_SUB",
        files: ["firmware/edf/", "firmware/hub_control/src/np_session_log.c"],
        detail: "DIAG_DATA_SESSION_DETAIL"
      },
      {
        id: "classify",
        x: 200,
        y: 190,
        w: 150,
        h: 62,
        label: "DIAG_DATA_CLASSIFY_LABEL",
        sub: "DIAG_DATA_CLASSIFY_SUB",
        files: ["DIAG_DATA_CLASSIFY_FILE_1"],
        detail: "DIAG_DATA_CLASSIFY_DETAIL"
      },
      {
        id: "uhdr",
        x: 400,
        y: 70,
        w: 160,
        h: 62,
        label: "DIAG_DATA_UHDR_LABEL",
        sub: "DIAG_DATA_UHDR_SUB",
        files: ["firmware/uhdr_key/", "docs/np_app_presence_001.md"],
        detail: "DIAG_DATA_UHDR_DETAIL"
      },
      {
        id: "shdr",
        x: 400,
        y: 320,
        w: 160,
        h: 62,
        label: "DIAG_DATA_SHDR_LABEL",
        sub: "DIAG_DATA_SHDR_SUB",
        files: ["firmware/shdr/"],
        detail: "DIAG_DATA_SHDR_DETAIL"
      },
      {
        id: "backup",
        x: 620,
        y: 10,
        w: 160,
        h: 56,
        label: "DIAG_DATA_BACKUP_LABEL",
        sub: "DIAG_DATA_BACKUP_SUB",
        files: ["DIAG_DATA_BACKUP_FILE_1"],
        detail: "DIAG_DATA_BACKUP_DETAIL"
      },
      {
        id: "clinician",
        x: 620,
        y: 80,
        w: 160,
        h: 56,
        label: "DIAG_DATA_CLINICIAN_LABEL",
        sub: "DIAG_DATA_CLINICIAN_SUB",
        files: ["docs/reference/consent-engine.md", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt"],
        detail: "DIAG_DATA_CLINICIAN_DETAIL"
      },
      {
        id: "anon",
        x: 620,
        y: 160,
        w: 160,
        h: 62,
        label: "DIAG_DATA_ANON_LABEL",
        sub: "DIAG_DATA_ANON_SUB",
        files: ["DIAG_DATA_ANON_FILE_1", "DIAG_DATA_ANON_FILE_2"],
        detail: "DIAG_DATA_ANON_DETAIL"
      },
      {
        id: "admit",
        x: 800,
        y: 240,
        w: 170,
        h: 62,
        label: "DIAG_DATA_ADMIT_LABEL",
        sub: "DIAG_DATA_ADMIT_SUB",
        files: ["common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt"],
        detail: "DIAG_DATA_ADMIT_DETAIL"
      },
      {
        id: "broadcast",
        x: 800,
        y: 330,
        w: 170,
        h: 62,
        label: "DIAG_DATA_BROADCAST_LABEL",
        sub: "DIAG_DATA_BROADCAST_SUB",
        files: ["DIAG_DATA_BROADCAST_FILE_1"],
        detail: "DIAG_DATA_BROADCAST_DETAIL"
      },
      {
        id: "research",
        x: 800,
        y: 150,
        w: 170,
        h: 62,
        label: "DIAG_DATA_RESEARCH_LABEL",
        sub: "DIAG_DATA_RESEARCH_SUB",
        files: ["DIAG_DATA_RESEARCH_FILE_1"],
        detail: "DIAG_DATA_RESEARCH_DETAIL"
      },
      {
        id: "uploader",
        x: 620,
        y: 320,
        w: 160,
        h: 62,
        label: "DIAG_DATA_UPLOADER_LABEL",
        sub: "DIAG_DATA_UPLOADER_SUB",
        files: ["DIAG_DATA_UPLOADER_FILE_1", "docs/np_infra_001.md"],
        detail: "DIAG_DATA_UPLOADER_DETAIL"
      },
      {
        id: "fleet",
        x: 620,
        y: 405,
        w: 160,
        h: 56,
        label: "DIAG_DATA_FLEET_LABEL",
        sub: "DIAG_DATA_FLEET_SUB",
        files: ["ci/shdr/shdr_fleet_schema.sql", ".github/workflows/warranty-nojoin-ci.yml"],
        detail: "DIAG_DATA_FLEET_DETAIL"
      }
    ],
    edges: [
      ["session", "classify", "DIAG_DATA_EDGE_1"],
      ["classify", "uhdr", "DIAG_DATA_EDGE_2"],
      ["classify", "shdr", "DIAG_DATA_EDGE_3"],
      ["uhdr", "backup", "DIAG_DATA_EDGE_4"],
      ["uhdr", "clinician", "DIAG_DATA_EDGE_5"],
      ["uhdr", "anon", "DIAG_DATA_EDGE_6"],
      ["broadcast", "admit", "DIAG_DATA_EDGE_7"],
      ["admit", "anon", "DIAG_DATA_EDGE_8"],
      ["anon", "research", "DIAG_DATA_EDGE_9"],
      ["shdr", "uploader", "DIAG_DATA_EDGE_10"],
      ["uploader", "fleet", "DIAG_DATA_EDGE_11"]
    ],
    steps: [
      { on: ["session"], say: "DIAG_DATA_STEP_1" },
      { on: ["classify", "session>classify"], say: "DIAG_DATA_STEP_2" },
      { on: ["uhdr", "classify>uhdr"], say: "DIAG_DATA_STEP_3" },
      { on: ["backup", "uhdr>backup"], say: "DIAG_DATA_STEP_4" },
      { on: ["clinician", "uhdr>clinician"], say: "DIAG_DATA_STEP_5" },
      { on: ["broadcast"], say: "DIAG_DATA_STEP_6" },
      { on: ["admit", "broadcast>admit"], say: "DIAG_DATA_STEP_7" },
      { on: ["anon", "admit>anon", "uhdr>anon"], say: "DIAG_DATA_STEP_8" },
      { on: ["research", "anon>research"], say: "DIAG_DATA_STEP_9" },
      { on: ["shdr", "classify>shdr"], say: "DIAG_DATA_STEP_10" },
      { on: ["uploader", "shdr>uploader"], say: "DIAG_DATA_STEP_11" },
      { on: ["fleet", "uploader>fleet"], say: "DIAG_DATA_STEP_12" }
    ]
  },
  {
    id: "change",
    title: "DIAG_CHANGE_TITLE",
    intro: "DIAG_CHANGE_INTRO",
    width: 980,
    height: 400,
    nodes: [
      {
        id: "edit",
        x: 20,
        y: 60,
        w: 150,
        h: 62,
        label: "DIAG_CHANGE_EDIT_LABEL",
        sub: "DIAG_CHANGE_EDIT_SUB",
        files: ["CLAUDE.md", "docs/"],
        detail: "DIAG_CHANGE_EDIT_DETAIL"
      },
      {
        id: "fragment",
        x: 215,
        y: 60,
        w: 170,
        h: 62,
        label: "DIAG_CHANGE_FRAGMENT_LABEL",
        sub: "DIAG_CHANGE_FRAGMENT_SUB",
        files: ["docs/revisions/README.md", "docs/revisions/policy.json"],
        detail: "DIAG_CHANGE_FRAGMENT_DETAIL"
      },
      {
        id: "trace",
        x: 430,
        y: 60,
        w: 170,
        h: 62,
        label: "DIAG_CHANGE_TRACE_LABEL",
        sub: "DIAG_CHANGE_TRACE_SUB",
        files: ["docs/status/unjustified-choices.md", "scripts/req-trace.ts", "docs/status/requirement-parts.json"],
        detail: "DIAG_CHANGE_TRACE_DETAIL"
      },
      {
        id: "local",
        x: 645,
        y: 60,
        w: 150,
        h: 62,
        label: "DIAG_CHANGE_LOCAL_LABEL",
        sub: "DIAG_CHANGE_LOCAL_SUB",
        files: ["BUILDING.md", "scripts/"],
        detail: "DIAG_CHANGE_LOCAL_DETAIL"
      },
      {
        id: "ci",
        x: 820,
        y: 60,
        w: 140,
        h: 62,
        label: "DIAG_CHANGE_CI_LABEL",
        sub: "DIAG_CHANGE_CI_SUB",
        files: ["ci/required-checks.txt", ".github/workflows/"],
        detail: "DIAG_CHANGE_CI_DETAIL"
      },
      {
        id: "queue",
        x: 820,
        y: 200,
        w: 140,
        h: 62,
        label: "DIAG_CHANGE_QUEUE_LABEL",
        sub: "DIAG_CHANGE_QUEUE_SUB",
        files: ["DIAG_CHANGE_QUEUE_FILE_1"],
        detail: "DIAG_CHANGE_QUEUE_DETAIL"
      },
      {
        id: "assign",
        x: 560,
        y: 200,
        w: 210,
        h: 62,
        label: "DIAG_CHANGE_ASSIGN_LABEL",
        sub: "DIAG_CHANGE_ASSIGN_SUB",
        files: ["scripts/assign-revisions.ts", ".github/workflows/assign-revisions.yml"],
        detail: "DIAG_CHANGE_ASSIGN_DETAIL"
      },
      {
        id: "main",
        x: 300,
        y: 200,
        w: 210,
        h: 62,
        label: "DIAG_CHANGE_MAIN_LABEL",
        sub: "DIAG_CHANGE_MAIN_SUB",
        files: ["DIAG_CHANGE_MAIN_FILE_1"],
        detail: "DIAG_CHANGE_MAIN_DETAIL"
      },
      {
        id: "fail",
        x: 300,
        y: 310,
        w: 210,
        h: 62,
        label: "DIAG_CHANGE_FAIL_LABEL",
        sub: "DIAG_CHANGE_FAIL_SUB",
        files: ["docs/revisions/README.md"],
        detail: "DIAG_CHANGE_FAIL_DETAIL"
      }
    ],
    edges: [
      ["edit", "fragment", "DIAG_CHANGE_EDGE_1"],
      ["fragment", "trace", "DIAG_CHANGE_EDGE_2"],
      ["trace", "local", "DIAG_CHANGE_EDGE_3"],
      ["local", "ci", "DIAG_CHANGE_EDGE_4"],
      ["ci", "queue", "DIAG_CHANGE_EDGE_5"],
      ["queue", "assign", "DIAG_CHANGE_EDGE_6"],
      ["assign", "main", "DIAG_CHANGE_EDGE_7"],
      ["assign", "fail", "DIAG_CHANGE_EDGE_8"]
    ],
    steps: [
      { on: ["edit"], say: "DIAG_CHANGE_STEP_1" },
      { on: ["fragment", "edit>fragment"], say: "DIAG_CHANGE_STEP_2" },
      { on: ["trace", "fragment>trace"], say: "DIAG_CHANGE_STEP_3" },
      { on: ["local", "trace>local"], say: "DIAG_CHANGE_STEP_4" },
      { on: ["ci", "local>ci"], say: "DIAG_CHANGE_STEP_5" },
      { on: ["queue", "ci>queue"], say: "DIAG_CHANGE_STEP_6" },
      { on: ["assign", "queue>assign"], say: "DIAG_CHANGE_STEP_7" },
      { on: ["main", "assign>main"], say: "DIAG_CHANGE_STEP_8" },
      { on: ["fail", "assign>fail"], say: "DIAG_CHANGE_STEP_9" }
    ]
  }
];

window.TUTORIAL_SIM = {
  channels: [
    { id: "PBM_CRANIAL", label: "SIM_CH_PBM_CRANIAL", t2: false, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "BES_TACS", label: "SIM_CH_BES_TACS", t2: false, electrical: true, imp: true, cardiac: false, geom: true },
    { id: "TDCS", label: "SIM_CH_TDCS", t2: false, electrical: true, imp: true, cardiac: false, geom: true },
    { id: "VNS_HRV", label: "SIM_CH_VNS_HRV", t2: false, electrical: true, imp: true, cardiac: false, geom: false },
    { id: "VISUAL", label: "SIM_CH_VISUAL", t2: false, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "INTRANASAL", label: "SIM_CH_INTRANASAL", t2: false, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "CVNS", label: "SIM_CH_CVNS", t2: true, electrical: true, imp: true, cardiac: true, geom: false },
    { id: "TMS", label: "SIM_CH_TMS", t2: true, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "PBM_1170NM", label: "SIM_CH_PBM_1170NM", t2: true, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "CLIN_STIM", label: "SIM_CH_CLIN_STIM", t2: true, electrical: true, imp: false, cardiac: false, geom: true }
  ],
  conditions: [
    {
      id: "beat",
      label: "SIM_COND_BEAT",
      kind: "select",
      options: [["live", "SIM_COND_BEAT_LIVE"], ["replay", "SIM_COND_BEAT_REPLAY"], ["none", "SIM_COND_BEAT_NONE"]],
      def: "live"
    },
    {
      id: "sig",
      label: "SIM_COND_SIG",
      kind: "select",
      options: [["ok", "SIM_COND_SIG_OK"], ["pending", "SIM_COND_SIG_PENDING"], ["bad", "SIM_COND_SIG_BAD"]],
      def: "ok"
    },
    { id: "tick", label: "SIM_COND_TICK", kind: "check", def: false },
    { id: "thermal", label: "SIM_COND_THERMAL", kind: "check", def: false },
    { id: "cardiac", label: "SIM_COND_CARDIAC", kind: "check", def: false },
    { id: "geomLost", label: "SIM_COND_GEOMLOST", kind: "check", def: false },
    { id: "undeclared", label: "SIM_COND_UNDECLARED", kind: "check", def: false },
    { id: "impFail", label: "SIM_COND_IMPFAIL", kind: "check", def: false },
    { id: "t2", label: "SIM_COND_T2", kind: "check", def: false },
    { id: "charge", label: "SIM_COND_CHARGE", kind: "check", def: false }
  ]
};
