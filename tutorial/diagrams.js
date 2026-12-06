/*
 * NeurOne codebase tutorial: dataflow diagrams and the safety-gate simulator.
 *
 * Each diagram is data: nodes (with the files that implement them), edges, and an ordered list of steps that the
 * page animates. The simulator is a deliberately SIMPLIFIED teaching model of the gate order in
 * firmware/safety_mcu/src/np_safety_main.c. It is not the firmware, and when the two disagree the firmware wins.
 */
window.TUTORIAL_DIAGRAMS = [
  {
    id: "session",
    title: "A session protocol, from text to current",
    intro: "Follow one protocol from an `.npps` file to an enable line on the safety MCU. Notice how many times something is checked, and by whom: the app validates, the hub verifies, the safety MCU still decides.",
    width: 980, height: 430,
    nodes: [
      { id: "npps", x: 20, y: 40, w: 150, h: 62, label: ".npps protocol", sub: "text file", files: ["protocols/predefined/*.npps", "npps/grammar/"],
        detail: "Protocols are text: one block per modality (`pbm_transcranial`, `audio_entrainment`, `visual_stimulation`, …) with irradiance, frequency, duty and zones. Shipped presets are read-only. The field table (`common/npps/fields.json`) defines every spelling and default, once." },
      { id: "core", x: 215, y: 40, w: 170, h: 62, label: "npps-core", sub: "parse + validate (Rust)", files: ["common/npps-core/src/parser.rs", "common/npps-core/src/validate.rs", "common/npps-core/src/resolve.rs"],
        detail: "One implementation for every app: JNI on Android, a C ABI on iOS and Windows, WASM on the web. The validator checks hardware ceilings, dosage, charge density and cross-modality rules, and returns locale keys, never text (§17). Limits resolve `individual ?? helmet ?? global`, field by field. A protocol outside a ceiling is **refused**, never reshaped (§3)." },
      { id: "compile", x: 430, y: 40, w: 170, h: 62, label: "Descriptor compiler", sub: "15 encoders", files: ["common/npps-core/src/compiler.rs", "docs/np_fw_hub_001.md (section 4)"],
        detail: "Compiles the protocol into the binary hub descriptor: interval expansion, PBM tile merge, all 15 encoders. Byte-for-byte golden tests (`hub-descriptor-golden.json`) hold every platform to the web reference." },
      { id: "sign", x: 645, y: 40, w: 150, h: 62, label: "App signs", sub: "Ed25519", files: ["common/core/src/commonMain/kotlin/life/neurone/core/session/Ed25519ProtocolSigner.kt"],
        detail: "The app signs the descriptor's raw signed region (not a digest). Honest status: the key is a fresh secret per process, so the hub's key-pinning contract is a placeholder (`OI-AND-SIGN-01`). The headset rejects unsigned or corrupted protocols (§4.2)." },
      { id: "transport", x: 820, y: 40, w: 140, h: 62, label: "Transport", sub: "BLE GATT · USB-C CDC", files: ["firmware/hub_control/src/np_transport.c", "firmware/hub_control/src/np_gatt_server.c"],
        detail: "Both transports feed the same chunked upload path. BLE characteristics require link encryption (ATT 0x0F otherwise), and only the Bluetooth link is built (§4.6). **USB-C CDC has no link-layer encryption, is listed as not covered, and its uploads are refused today**: CDC has no request-response path, so an app on USB-C cannot read the upload challenge (`REQ-FWHUB-97`, `OI-SIMFW-71`, §23). Signing and encryption are separate controls; a path needs both." },
      { id: "verify", x: 820, y: 175, w: 140, h: 62, label: "Hub verifies", sub: "np_proto_verify.c", files: ["firmware/hub_control/src/np_proto_verify.c", "firmware/hub_control/src/np_upload_check.c"],
        detail: "Ed25519 check via the vendored Monocypher SOUP, with a length bound and an explicit refusal of the all-zero (small-order) key that would otherwise verify anything. **A signed descriptor is accepted once:** the hub issues a one-time 16-byte upload challenge (`UPLOAD_CHALLENGE`, readable only over an encrypted link) and refuses a descriptor that does not carry it, so a captured upload cannot be replayed (`REQ-FWHUB-97`). `np_runner_load()` then refuses any protocol that drives the goggles photically at 1–60 Hz (`REQ-FWHUB-66`)." },
      { id: "runner", x: 600, y: 175, w: 170, h: 62, label: "Session runner", sub: "hub, Class B", files: ["firmware/hub_control/src/np_session_runner.c", "firmware/hub_control/src/np_safety_spi.c", "firmware/hub_control/src/np_chan_decl.c"],
        detail: "Runs the session on the i.MX RT1062 (FreeRTOS, IEC 62304 Class B). It composes the safety heartbeat, declares each electrical channel's waveform class, and sends electrode areas. It can **request** channels and never enable them." },
      { id: "spi", x: 380, y: 175, w: 170, h: 62, label: "SPI frames", sub: "sig · beat · area · wave", files: ["firmware/common/include/np_spi_wire_types.h", "firmware/safety_mcu/include/np_safety_protocol.h"],
        detail: "Four frame types: a 102-byte session-signature command (once per session, before any non-zero request), a 38-byte heartbeat every 200 ms (magic, two checksums, sequence counter, requested mask, commanded µA), a 34-byte electrode-area frame and a 76-byte waveform-class frame. Only area and class cross; the density limits stay on the safety MCU." },
      { id: "safety", x: 160, y: 175, w: 170, h: 62, label: "Safety MCU", sub: "STM32G071, Class C", files: ["firmware/safety_mcu/src/np_safety_main.c"],
        detail: "Bare-metal. Grants only on a valid, sequence-fresh heartbeat with no all-channel fault, then runs every gate that can only remove bits: thermal, impedance, cardiac, geometry, waveform declaration, tier, charge. Try the simulator below." },
      { id: "gpio", x: 20, y: 300, w: 170, h: 62, label: "Enable GPIO", sub: "active-LOW, open-drain", files: ["firmware/safety_mcu/src/np_gpio_mgr.c"],
        detail: "LOW = enabled, HIGH = disabled, and HIGH is the reset state, so a reset or a hung-then-reset MCU leaves every line off. `np_gpio_mgr_apply()` writes the granted mask once per loop." },
      { id: "log", x: 600, y: 300, w: 170, h: 62, label: "Session log · EDF+", sub: "UHDR", files: ["firmware/edf/", "firmware/hub_control/src/np_session_log.c"],
        detail: "Recordings are user health data (UHDR). The hub has an EDF+ writer and an anonymisation gate. **Download has no transfer path yet** (`OI-SIMFW-71`): when built, it must be encrypted end to end (§23)." },
      { id: "reply", x: 380, y: 300, w: 170, h: 62, label: "Reply frame", sub: "status · granted · fault", files: ["firmware/safety_mcu/src/np_safety_main.c (reply build)"],
        detail: "Sent every loop so the hub always has fresh state: status bits, the granted mask, the fault slot and an impedance report. The cardiac report says whether the active user is withheld and whether anyone has an outstanding cutoff, but never **which** user. That is UHDR, never forwarded to SHDR." }
    ],
    edges: [
      ["npps", "core", "text"], ["core", "compile", "model"], ["compile", "sign", "descriptor"], ["sign", "transport", "signed blob"],
      ["transport", "verify", "chunks"], ["verify", "runner", "verified"], ["runner", "spi", "heartbeat"], ["spi", "safety", "frames"],
      ["safety", "gpio", "granted mask"], ["safety", "reply", "status"], ["reply", "runner", "state"], ["runner", "log", "samples"]
    ],
    steps: [
      { on: ["npps"], say: "An author (NeurOne, a clinician or a user) writes or picks an `.npps` protocol." },
      { on: ["core", "npps>core"], say: "The Rust core parses and validates it. A protocol outside a ceiling is refused here, before signing." },
      { on: ["compile", "core>compile"], say: "The same core compiles it to the binary hub descriptor that every platform's golden tests pin." },
      { on: ["sign", "compile>sign"], say: "The app signs the descriptor (Ed25519). Key pinning on the hub is still a placeholder: `OI-AND-SIGN-01`." },
      { on: ["transport", "sign>transport"], say: "Upload over BLE, which requires link encryption. USB-C CDC carries no encryption and its uploads are refused today: a §23 known gap." },
      { on: ["verify", "transport>verify"], say: "The hub verifies the signature and the one-time upload challenge. Small-order keys, oversize blobs, replays and photic-zone protocols are refused." },
      { on: ["runner", "verify>runner"], say: "An accepted upload starts the session at once (§4.6). The session runner (Class B) can only **request** channels." },
      { on: ["spi", "runner>spi"], say: "It sends the signature command once, then a heartbeat every 200 ms, plus electrode areas and waveform classes." },
      { on: ["safety", "spi>safety"], say: "The safety MCU verifies the session signature and grants only on a live heartbeat with no all-channel fault." },
      { on: ["gpio", "safety>gpio"], say: "Gates remove bits; the result drives the active-LOW enables. 1.5 s without a live beat cuts everything." },
      { on: ["reply", "safety>reply", "reply>runner"], say: "Every loop, the reply tells the hub what was granted and why lines are held." },
      { on: ["log", "runner>log"], say: "Session data is recorded as UHDR. Download has no hub path yet." }
    ]
  },
  {
    id: "data",
    title: "Where health data goes, and who can stop it",
    intro: "Two records, two consent subjects, one rule: NeurOne never reads UHDR. Follow a session's data to the four places it can go, and find the gate in front of each.",
    width: 980, height: 470,
    nodes: [
      { id: "session", x: 20, y: 190, w: 140, h: 62, label: "Session data", sub: "EEG · HRV · logs", files: ["firmware/edf/", "firmware/hub_control/src/np_session_log.c"],
        detail: "Everything a session produces. Before storage, each field is classified by the defining tests of §5.1." },
      { id: "classify", x: 200, y: 190, w: 150, h: 62, label: "Classify field", sub: "person or device?", files: ["docs/reference/data-architecture-detail.md (section 5.1)"],
        detail: "\"Does this record tell us something about the person?\" Yes → UHDR. SHDR needs **positive** demonstration of no user biology. When in doubt → UHDR. A conditional redaction leaks its predicate, so shapes must be fixed (`scripts/check-redaction-shape.ts`)." },
      { id: "uhdr", x: 400, y: 70, w: 160, h: 62, label: "UHDR partition", sub: "AES-256, user key", files: ["firmware/uhdr_key/", "docs/np_app_presence_001.md"],
        detail: "Owned by the user unconditionally. The key is biometric-derived, and NeurOne does not hold it. NeurOne access: **never**, for support, engineering, research or regulatory submission. The presence gate (reading UHDR requires the person) is listed in §5.1 as **not yet built**. Protection only goes up (REQ-PRES-09)." },
      { id: "shdr", x: 400, y: 320, w: 160, h: 62, label: "SHDR partition", sub: "device condition", files: ["firmware/shdr/"],
        detail: "Owned by NeurOne. Linked only to device ID plus an opaque TRNG warranty token, never to user identity. Feeds predictive maintenance (§5.2)." },
      { id: "backup", x: 620, y: 10, w: 160, h: 56, label: "Backup", sub: "USB-C or E2E cloud", files: ["CLAUDE.md §5.1"],
        detail: "Nightly incremental backup to USB-C local storage or E2E-encrypted cloud, under a user-held key." },
      { id: "clinician", x: 620, y: 80, w: 160, h: 56, label: "Clinician grant", sub: "use case, time-limited", files: ["docs/reference/consent-engine.md", "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt"],
        detail: "Clinicians select **use cases**, never data elements. The system derives the minimum UHDR elements and tells the user in plain words what the clinician can and cannot learn. Retroactive and prospective access are separate decisions. Grants are audited and revocable." },
      { id: "anon", x: 620, y: 160, w: 160, h: 62, label: "On-device anonymiser", sub: "k ≥ 10 · ≥ 1 week", files: ["CLAUDE.md §5.3", "docs/reference/data-architecture-detail.md (section 5.3)"],
        detail: "All anonymisation happens on the device. A record whose group is smaller than k is dropped, which is the device's rule, never a descriptor field. Only the extract leaves. No linkage table exists. The extractor is not built (`OI-CONSENT-07`)." },
      { id: "admit", x: 800, y: 240, w: 170, h: 62, label: "ConsentEngine.admit", sub: "signature first", files: ["common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentEngine.kt"],
        detail: "Verify the signed descriptor → k and date floors → expiry → requested elements → consent record readable → L3 not withdrawn → some consent → L1 … The shipped verifier refuses everything today." },
      { id: "broadcast", x: 800, y: 330, w: 170, h: 62, label: "Research request", sub: "broadcast to all", files: ["CLAUDE.md §6.3"],
        detail: "NeurOne builds no invitation list: each request goes to every subscribed device, and each device matches its users' consents locally. One subscription per device, naming no user, study or consent." },
      { id: "research", x: 800, y: 150, w: 170, h: 62, label: "Research store", sub: "no device ID", files: ["CLAUDE.md §5.3"],
        detail: "Receives anonymised extracts only. No device identifier ever. A per-study, per-person identifier only if the study declared tracking up front in its signed descriptor (default: none)." },
      { id: "uploader", x: 620, y: 320, w: 160, h: 62, label: "SHDRUploader", sub: "warranty-owner consent", files: ["CLAUDE.md §6.0", "docs/np_infra_001.md"],
        detail: "Uploads on USB-C connect, only with the **warranty owner's** consent for **that helmet** (REQ-SHDR-08); consent once given lets it upload with the owner absent (the principal, 2026-12-01). The owner may be a clinic. It has no reference to `ConsentStore`: the two gates are code-structurally independent." },
      { id: "fleet", x: 620, y: 405, w: 160, h: 56, label: "Fleet database", sub: "no-join", files: ["ci/shdr/shdr_fleet_schema.sql", ".github/workflows/warranty-nojoin-ci.yml"],
        detail: "Device condition across the fleet. CI checks the schema constraints and that warranty registration cannot be joined to it (`warranty-nojoin-ci.yml`, OI-EMMC2-06)." }
    ],
    edges: [
      ["session", "classify", ""], ["classify", "uhdr", "about the person"], ["classify", "shdr", "device only"],
      ["uhdr", "backup", "user key"], ["uhdr", "clinician", "use case"], ["uhdr", "anon", "consented"],
      ["broadcast", "admit", "descriptor"], ["admit", "anon", "admitted"], ["anon", "research", "extract"],
      ["shdr", "uploader", ""], ["uploader", "fleet", "owner consent"]
    ],
    steps: [
      { on: ["session"], say: "A session produces data." },
      { on: ["classify", "session>classify"], say: "Each field is classified. When in doubt, UHDR." },
      { on: ["uhdr", "classify>uhdr"], say: "About the person → UHDR, under a key only the user's biometric releases. NeurOne never reads it." },
      { on: ["backup", "uhdr>backup"], say: "Backup stays under the user's key." },
      { on: ["clinician", "uhdr>clinician"], say: "Clinicians get use cases, scoped in time, audited and revocable." },
      { on: ["broadcast"], say: "A study is published to every subscribed device. NeurOne filters nothing." },
      { on: ["admit", "broadcast>admit"], say: "The device verifies the descriptor and re-checks every floor and the user's consent. It does not trust the server." },
      { on: ["anon", "admit>anon", "uhdr>anon"], say: "Anonymisation happens on the device: groups smaller than k are dropped." },
      { on: ["research", "anon>research"], say: "Only the extract leaves, with no device identifier and no linkage table." },
      { on: ["shdr", "classify>shdr"], say: "Device-only fields → SHDR (NeurOne's), linked to device ID plus a warranty token." },
      { on: ["uploader", "shdr>uploader"], say: "Upload needs the warranty owner's consent, per helmet: a different person from the wearer." },
      { on: ["fleet", "uploader>fleet"], say: "The fleet database cannot be joined to warranty registration. CI checks it." }
    ]
  },
  {
    id: "change",
    title: "How a change lands",
    intro: "From a branch to `main`, and what writes the numbers. The key idea: a PR never writes a revision number, a decision-log entry or an open-item edit directly. It writes a fragment, and the merge applies it.",
    width: 980, height: 400,
    nodes: [
      { id: "edit", x: 20, y: 60, w: 150, h: 62, label: "Edit on a branch", sub: "code · docs · tests", files: ["CLAUDE.md", "docs/"],
        detail: "Change the content. Leave the `**Revision:**` lines, history rows, DHF `Rev` cells, `completed-decisions.md` entries and `pending-decisions.md` lines alone." },
      { id: "fragment", x: 215, y: 60, w: 170, h: 62, label: "Revision fragment", sub: "docs/revisions/pending/", files: ["docs/revisions/README.md", "docs/revisions/policy.json"],
        detail: "`## <serial>` per controlled document changed, `## DHF` once, `## LOG` for decisions, `## OPEN` (written by `--convert-open`) for open items, `## CLAUDE.md` for CLAUDE.md. Tokens like `{NP-FW-HUB-001 to}` become numbers at merge." },
      { id: "trace", x: 430, y: 60, w: 170, h: 62, label: "Registers + tags", sub: "§18 · §19 · §21", files: ["docs/status/unjustified-choices.md", "scripts/req-trace.ts", "docs/status/requirement-parts.json"],
        detail: "A new unjustified figure → a register row in the same change. A new test → `@verifies REQ-…#part`. A new requirement row answers \"what fails?\" and \"where traceable?\"." },
      { id: "local", x: 645, y: 60, w: 150, h: 62, label: "Local gates", sub: "bun scripts/check-*", files: ["BUILDING.md", "scripts/"],
        detail: "BUILDING.md lists the commands CI runs, so a green local run predicts a green PR. Firmware host tests are partitioned into Class B and Class C, with counts asserted." },
      { id: "ci", x: 820, y: 60, w: 140, h: 62, label: "PR CI", sub: "required checks", files: ["ci/required-checks.txt", ".github/workflows/"],
        detail: "The `Safety` ruleset requires exact job names listed in `ci/required-checks.txt`. A required workflow may not carry a `paths:` filter (it would deadlock). `check-ci-scope.ts` keeps the two halves in step." },
      { id: "queue", x: 820, y: 200, w: 140, h: 62, label: "Merge queue", sub: "merge_group", files: [".github/workflows/*.yml (merge_group trigger)"],
        detail: "Every workflow holding a required context must also run on `merge_group`, or every queued PR waits forever." },
      { id: "assign", x: 560, y: 200, w: 210, h: 62, label: "assign-revisions (on main)", sub: "oldest fragment first", files: ["scripts/assign-revisions.ts", ".github/workflows/assign-revisions.yml"],
        detail: "Sets each named document's revision and date, its DHF row and its history row; appends `## LOG` entries to `completed-decisions.md`; applies `## OPEN` hunks by the text they replace; numbers CLAUDE.md and inserts its history entry." },
      { id: "main", x: 300, y: 200, w: 210, h: 62, label: "main", sub: "\"Assign revisions for: …\" commit", files: ["git log --oneline"],
        detail: "Look at `git log`: each PR's merge is followed by an \"Assign revisions for: …\" commit. That pair is this workflow in action." },
      { id: "fail", x: 300, y: 310, w: 210, h: 62, label: "If a hunk fails on main", sub: "strict off", files: ["docs/revisions/README.md"],
        detail: "With `strict` off, two PRs editing the same open item can both merge. The second's hunk fails on `main`, the workflow emails the owner, and it is fixed by hand." }
    ],
    edges: [
      ["edit", "fragment", ""], ["fragment", "trace", ""], ["trace", "local", ""], ["local", "ci", "push"],
      ["ci", "queue", "approve"], ["queue", "assign", "merge"], ["assign", "main", "numbers"], ["assign", "fail", "conflict"]
    ],
    steps: [
      { on: ["edit"], say: "Edit content on a branch. Write no revision number." },
      { on: ["fragment", "edit>fragment"], say: "Describe the change in one fragment: document sections, DHF, LOG, OPEN, CLAUDE.md." },
      { on: ["trace", "fragment>trace"], say: "Keep the registers current: unjustified choices, requirement rows, test tags." },
      { on: ["local", "trace>local"], say: "Run the gates locally (BUILDING.md lists exactly what CI runs)." },
      { on: ["ci", "local>ci"], say: "CI runs the required checks named in `ci/required-checks.txt`." },
      { on: ["queue", "ci>queue"], say: "The merge queue re-runs the required contexts on the merge-group commit." },
      { on: ["assign", "queue>assign"], say: "On `main`, `assign-revisions` applies fragments, oldest first." },
      { on: ["main", "assign>main"], say: "Numbers, history, the decision log and open items are all written by the merge, so PRs never collide on them." },
      { on: ["fail", "assign>fail"], say: "The documented failure mode: a stale OPEN hunk fails on `main` and is fixed by hand." }
    ]
  }
];

/* ── Safety-gate simulator: a teaching model of np_safety_main.c's gate order ─────────────────────────────── */
window.TUTORIAL_SIM = {
  channels: [
    { id: "PBM_CRANIAL", label: "PBM cranial", t2: false, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "BES_TACS", label: "BES / tACS", t2: false, electrical: true, imp: true, cardiac: false, geom: true },
    { id: "TDCS", label: "tDCS", t2: false, electrical: true, imp: true, cardiac: false, geom: true },
    { id: "VNS_HRV", label: "Auricular VNS", t2: false, electrical: true, imp: true, cardiac: false, geom: false },
    { id: "VISUAL", label: "Visual", t2: false, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "INTRANASAL", label: "PBM intranasal", t2: false, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "CVNS", label: "Cervical VNS (T2)", t2: true, electrical: true, imp: true, cardiac: true, geom: false },
    { id: "TMS", label: "TMS (T2)", t2: true, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "PBM_1170NM", label: "PBM 1170 nm (T2)", t2: true, electrical: false, imp: false, cardiac: false, geom: false },
    { id: "CLIN_STIM", label: "Clinical stim (T2)", t2: true, electrical: true, imp: false, cardiac: false, geom: true }
  ],
  conditions: [
    { id: "beat", label: "Heartbeat", kind: "select", options: [["live", "Live, sequence-fresh (every 200 ms)"], ["replay", "Only replayed frames for > 1.5 s"], ["none", "None for > 1.5 s"]], def: "live" },
    { id: "sig", label: "Session signature", kind: "select", options: [["ok", "Verified"], ["pending", "Not yet delivered"], ["bad", "Verification failed"]], def: "ok" },
    { id: "tick", label: "SysTick frozen (TIM2 disagrees)", kind: "check", def: false },
    { id: "thermal", label: "Thermal interlock tripped", kind: "check", def: false },
    { id: "cardiac", label: "Cardiac cutoff active", kind: "check", def: false },
    { id: "geomLost", label: "Small-electrode geometry required, area frame lost", kind: "check", def: false },
    { id: "undeclared", label: "Waveform-class frame lost (channels undeclared)", kind: "check", def: false },
    { id: "impFail", label: "Impedance check not passed this session", kind: "check", def: false },
    { id: "t2", label: "Unit has a verified signed T2 tier record (not in force until OI-UPG-08)", kind: "check", def: false },
    { id: "charge", label: "DC session charge budget exhausted", kind: "check", def: false }
  ]
};
