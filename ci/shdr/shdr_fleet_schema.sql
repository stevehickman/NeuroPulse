-- NeurOne SHDR Fleet Database Schema
-- Document: NP-FW-EMMC-002 Rev 2 §G.4, §H.2 / NP-FW-EMMC-001 Rev 1 §7
-- Revision: K
-- Effective date: 2026-12-26
-- Status: ACTIVE — BLOCKING for schema freeze (OI-EMMC2-07 must PASS)
--
-- (Schema revisions keep LETTERS. NP-CONV-001 §4.2: the integer-revision rule
--  binds document revisions; a database schema revision is an on-disk format
--  identity and renaming it would invalidate the migration record.)
--
-- Rev K (2026-12-26): THE WINDOW'S EXACT COUNTS (OI-PRIV-123 (3); OI-PRIV-82 Q4a A,
--   Q7 A; REQ-SHDR-25). Three tables are ADDED at the end, so no table before them
--   is renumbered on the wire: char_device_counts (18), char_socket_counts (19) and
--   char_module_counts (20). They hold the exact counts of use the general tables
--   may not (COUNT-01), for helmets whose warranty owner opted in to the
--   characterisation window, latest state per key, until the rated-life buckets
--   are chosen from them (OI-PRIV-82 Q4 A). Each carries the window's markers and
--   exists only while the firmware's characterisation build gate is open
--   (CWIN-01 in ci/test_shdr_schema.py, the pattern of CHAN-01). COUNT-01 now also
--   names the time totals (_seconds_present, _seconds_used). No hub writes them
--   yet. The hub writes schema byte 'K'. NO MIGRATION DML: no SHDR record exists.
--   The same revision (2026-12-26, before any of it was released) adds
--   predictions and the view predictions_for_claims at the very end, after every
--   table the record numbers, so no record can name them (REQ-SHDR-26; PRED-01).
--
-- Rev J (2026-12-25): THE UPLOAD ORDER IS A CONTENT-CHANGE SEQUENCE (OI-PRIV-123 (1);
--   the user, 2026-12-25). devices.session_count and devices.usb_c_insertion_count,
--   the last two counts of use, are REMOVED (OI-PRIV-82 Q4 A). In their place
--   devices.record_seq: the helmet advances it only when the record's content
--   changes, so it orders a helmet's uploads and names a resend (REQ-SHDR-14 (d))
--   while counting changes of condition, not sessions or dockings. An unchanged
--   helmet sends the same record_seq; the batch then writes nothing but marks the
--   device seen in the month. COUNT-01 now tolerates no count of use at all
--   (factory_reset_count is not one). The wire record's devices columns are
--   renumbered; the hub writes schema byte 'J'.
--
-- Rev I (2026-12-25): THE OI-PRIV-82 FIELD RULINGS (the user, 2026-12-25; brief
--   docs/human-input/oi-priv-82-shdr-fields-linked-to-named-owner.md §11, §11.5;
--   data-architecture-detail.md §5.1, the fleet count and fleet field rulings;
--   REQ-SHDR-24). See "THE SHAPE OF EVERY GENERAL TABLE" below for the rules.
--   * Every general table is latest state, UNIQUE on its key; no per-session or
--     per-event row (Q2 A). Removed: module_placement_events,
--     module_rotation_advice, socket_part_type_wear (window only, DOSE-01),
--     consumable_counts (a Q4 count), accessory_auth_log (replaced by
--     accessory_port_auth, a verdict for every port). The fleet-wide view
--     module_life_fleet_lower_bound and the grow-only trigger go with the counts
--     they summed.
--   * Every child month anchor is removed; devices.last_seen_month stays (Q3 A).
--   * Every count of use is removed from the general tables (Q4 A; Q4a A puts
--     exact counts in window tables, not built, OI-PRIV-123 (3)), except
--     devices.session_count and usb_c_insertion_count, which order uploads
--     (REQ-SHDR-14 (d)) until OI-PRIV-123 (1) gives the order another source.
--     Removed: supercap_cycle_count, socket_mate_cycles_observed,
--     distinct_module_count, module_session_count, module_mate_cycles_observed,
--     distinct_socket_count, irlt_session_count; and the ordinals session_index,
--     session_at_install, session_at_attempt, session_at_cal, gap_index,
--     placement_index, power_cycle_index. firmware_history, ota_events and
--     fault_log are ordered by the helmet's own install, attempt and fault
--     sequences.
--   * module_uid is replaced by module_ref, 16 bytes, keyed per helmet (Q5 A).
--   * Also removed as their rows rule: hub_ntc_celsius, the per-session PD
--     level (pd_lowest_watts and pd_negotiation_failures in its place),
--     fan_rpm, trend_slope_ohm_per_session, littlefs_block_utilisation,
--     irlt_enabled. Added: emf_shielding_telemetry.passive_attenuation_trend_db.
--   * The characterisation window's table is unchanged (Q7 A).
--   * The wire record (NP-FW-HUB-001 §6.12) numbers tables in this file's order;
--     the hub writes schema byte 'I' and only the devices table, since
--     consumable_counts is gone. NO MIGRATION DML: no SHDR record exists.
--
-- Rev H (2026-12-25): THE SCHEMA CATCHES UP WITH RULINGS IT PREDATED, AND
--   THERE IS TO BE NO LINK TO THE WARRANTY REGISTRY AT ALL.
--   * pbm_module_telemetry and module_thermal_telemetry are REMOVED. They held
--     per-session, per-socket rows (which sockets a session lit, the PD ratio
--     per session, the scalp-side NTC peak per socket) that the principal's
--     socket-lattice rulings of 2026-09-27 (NP-FW-HUB-001 §6.8-§6.9, F1, F7,
--     F9) and REQ-FWHUB-48 put in UHDR or keep out of session data: at 80-socket
--     resolution a value that exists only for the sockets a session lit is the
--     treatment montage (data-architecture-detail.md §5.1, the socket-lattice
--     row). The tile's SHDR is its idle latest-state record. LATTICE-01 in
--     ci/test_shdr_schema.py refuses both tables, and any per-socket table that
--     also carries a session counter.
--   * accessory_auth_log.session_index is REMOVED (REQ-NASAL-16; see the table).
--     AUTH-01 refuses a session or ordering counter there.
--   * Rule 3 below, the OI-EMMC2-08 text and the module identity layer's
--     comment no longer describe a join to the warranty registry, prohibited or
--     allowed. The user ruled on 2026-12-24 (OI-PRIV-82 Q10 A, Q11 B) that the
--     fleet and the registry share no standing link: the registry is to hold a
--     commitment to the helmet that only the owner's secret opens, at a claim,
--     and the fleet is to key a helmet's history on an ID the helmet does not
--     print. NOT BUILT (OI-PRIV-118): this schema still keys every table on
--     warranty_token and has no column for that helmet ID, which is
--     OI-PRIV-118 (3)'s to add.
--   * NOT CHANGED, because it waits on OI-PRIV-82 Q5: module_uid in
--     module_inventory, module_placement_events, module_life and
--     module_rotation_advice, which the Module UID row of
--     data-architecture-detail.md §5.1 holds back from upload until OI-UPG-07
--     closes. The hub's fleet record writes none of these tables
--     (NP-FW-HUB-001 §6.12), so no UID is uploaded meanwhile. Every other field
--     ruling of OI-PRIV-82 (Q1 to Q9) is also still open, and nothing here
--     assumes one.
--   * The wire record (NP-FW-HUB-001 §6.12) numbers tables in this file's order,
--     so removing two tables renumbers the ones after them: consumable_counts
--     is table 13, no longer 15. The hub writes schema byte 'H' and the ingest
--     reads 'H' (REQ-SHDR-21, REQ-SHDR-22). NO MIGRATION DML, for the reason
--     Rev D gives: no SHDR record exists anywhere.
--
-- Rev G (2026-11-22): NO FLEET-WIDE ORDER, AND NO DAY OF MANUFACTURE.
--   * OI-PRIV-53 (NP-PRIV-ANALYSIS-005 F3). Every `id BIGSERIAL` (22 tables) is
--     now `id UUID PRIMARY KEY DEFAULT gen_random_uuid()`. A sequence numbers
--     rows in insert order across the whole fleet, so within a month it ordered
--     every device's dockings and grouped one docking's rows in every table; with
--     any time anchor that is roughly day-level time again. A random (version 4)
--     UUID carries no order. Ordering is per device only (session_index,
--     gap_index, session_at_*). No foreign key or query used the ids. SEQ-01 in
--     ci/test_shdr_schema.py forbids SERIAL, identity columns, sequences and any
--     UUID default but gen_random_uuid() (a version 1 or 7 UUID embeds the time).
--     The fleet database runs with track_commit_timestamp = off (the PostgreSQL
--     default), which NP-INFRA-001 §3.4 states. What this does not remove: the
--     system columns xmin and ctid still record insert order to anyone with SQL
--     access; the ingest's batching is OI-PRIV-76.
--   * OI-PRIV-58 (F8). devices.manufacture_date and module_life.
--     module_manufacture_date are month-granular by CHECK. The warranty registry
--     keeps the serial number; if a serial encodes the day of manufacture, a
--     day-precise date here narrowed the SHDR row to the devices made that day.
--     TIME-02 now requires the month CHECK on EVERY date column, with no
--     exemption. NO MIGRATION DML, for the reason Rev D gives.
--
-- Rev F (2026-11-21): EVERY MONTH ANCHOR IS MONTH-GRANULAR BY CONSTRAINT (OI-PRIV-52,
--   NP-PRIV-ANALYSIS-005 F2). Thirteen of the 22 month anchors (devices.last_seen_month
--   and ingest_month in twelve tables) were month-granular only by their DEFAULT,
--   which applies when an insert leaves the column out. An ingest that wrote
--   CURRENT_DATE stored the docking day beside warranty_token: the side channel
--   Rev B removed. Each now carries CONSTRAINT ck_<table>_month, as the other nine
--   already did. (The review counted twelve; TIME-02, written for this revision,
--   found emf_shielding_telemetry as well.) ci/test_shdr_schema.py TIME-02 requires the CHECK on every DATE
--   column except a manufacture date, and TIME-01 now also refuses INTERVAL and a
--   clock-named column of any type. NO MIGRATION DML, for the reason Rev D gives:
--   no SHDR records exist anywhere in the programme.
--
-- Rev E (2026-08-12): ACCELEROMETER CHARACTERISATION WINDOW. Adds ONE table,
--   shdr_accel_characterisation, and changes nothing else. §G's prohibition
--   stands unaltered for every device that has not opted in — which is the whole
--   fleet by default, since the firmware build gate ships off.
--
--   WHY. shdr_accel_records carries two booleans derived from two numbers
--   (15.0 g; 3 drops per rolling window) that were guessed before any hardware
--   existed, and §G.3 bans every field that could validate them. The spec
--   forecloses its own evidence. Principal decision 2026-08-12: admit the
--   evidence under a time-boxed, consented, purpose-bound programme rather than
--   ship thresholds nobody can check. Pattern taken from NP-MOD-ID-001 §7.
--
--   The new table's own comment block carries the four structural markers, the
--   record-denominated window, the consent argument and the deletion-at-close
--   rule. NO MIGRATION DML: as Rev D recorded, no SHDR records exist anywhere in
--   the programme, so the schema is still free to re-layout at zero cost.
--
--   Also recorded, not fixed: OI-EMMC2-11 — shdr_accel_records' per-gap rows
--   already reconstruct both quantities §G.3 bans by name, as aggregates. See
--   that table's comment.
--
-- Rev D (2026-08-10): SOCKET+MODULE RE-KEY. Retires the fixed five-zone model.
--   Two tables are REPLACED, not edited:
--     * pbm_zone_telemetry  (zone_id SMALLINT CHECK BETWEEN 1 AND 5)
--         → pbm_module_telemetry, keyed (socket_number, module_uid).
--     * thermal_profiles    (zone1..zone5_peak_ntc_celsius fixed columns)
--         → module_thermal_telemetry (per socket+module row)
--         + hub_thermal_telemetry    (the device-level hub NTC, which has no
--           socket and no module and was conflated into the same row).
--   NO MIGRATION DML ACCOMPANIES THIS REVISION, and that is a decision, not an
--   omission. Rev C rows carry no module identity, so they are not convertible
--   to the new key even in principle — but the reason none is needed is that
--   NO SHDR RECORDS EXIST ANYWHERE IN THE PROGRAMME as of 2026-08-10 (no
--   hardware, no fleet, no field data). The schema is therefore still free to
--   re-layout at zero cost. That window is time-boxed: it closes the moment the
--   first device ships, after which any further re-key needs real migration.
--
--   Six tables are NEW:
--     * module_inventory        — current occupancy per (device, socket)
--     * module_placement_events — insertion/removal events + mate-cycle wear
--     * module_life             — per-PHYSICAL-MODULE lifetime accumulators
--     * socket_life             — per-SOCKET condition, independent of occupancy
--     * socket_part_type_wear   — socket wear ATTRIBUTED BY MODULE KIND
--     * module_rotation_advice  — wear-levelling recommendations + outcomes
--
--   THE CONNECTOR HAS TWO HALVES, AND THEY WEAR SEPARATELY. Module-side wear
--   leaves with the module; socket-side wear stays with the helmet and is
--   CUMULATIVE ACROSS EVERY MODULE EVER INSERTED THERE. Neither is recoverable
--   from the other: six module_life rows do not tell you the socket that hosted
--   all six is worn, and an empty socket still has its full history. Hence
--   socket_life is keyed on the socket alone, holds no module_uid, and is not
--   derived from occupancy. socket_part_type_wear splits that count by module
--   KIND, because whether some kinds (e.g. the ATtiny402-bearing 1064 smart
--   module vs a passive base tile — different pin loading, insertion force and
--   contact thermal cycling on the same 20-pin FPC) degrade sockets faster is
--   an open empirical question that a single summed counter has already thrown
--   the attribution away for. Splitting it is what makes the question askable
--   fleet-wide, and a kind that indicts itself changes both the rotation policy
--   and the connector qualification (OI-HEXTILE-11).
--
--   Note the loop this closes: rotation is the REMEDY for module wear and the
--   CAUSE of socket wear, so a socket can reach end of life before any module
--   in it does. socket_life.rotation_eligible_flag is what lets the optimiser
--   stop using a near-rating socket as a destination while it still works fine
--   in place.
--
--   WHY. The shipped hardware is an 80-socket hexagonal lattice of TYPE-AGNOSTIC
--   snap-in modules (NP-HEX-ZM-001 §3.4) discovered by UID auto-inventory
--   (np_module_map). zone_id conflated three things that move independently — a
--   physical position, a replaceable part, and an authored zone — so it was the
--   wrong key for all three. Modules are user-movable, so wear belongs to the
--   PART: a module that changed socket previously abandoned its degradation
--   history and inherited a stranger's. Nothing counted connector mating cycles
--   at all. And no table could express which module should move where, so the
--   §5.2 predictive-maintenance models had no wear-levelling surface to learn on.
--
--   IDENTITY IS MODALITY-AGNOSTIC. Every module type carries a UID, not just PBM
--   tiles: any type inserts in any socket (np_module_map.h), so an EEG/tES tile
--   loses its history on a move for exactly the same reason a PBM tile does.
--   module_inventory / module_placement_events / module_life are therefore above
--   the modality layer; pbm_module_telemetry is the PBM-specific optical layer
--   on top of it.
--
--   PRECEDENT, not a new direction: OI-HUB-C06 already requires PBM calibration
--   coefficients (K_PD1 / K_PD2 / K_ratio_nom) to be keyed to module UID via
--   np_module_map "because modules are swappable", and NP-SES-1064-001 Rev 2
--   (2026-08-02) already retired the fixed zone[5] arrays on the firmware side
--   in favour of per-socket entries (np_pbm_shdr_summary_t). Rev D is the
--   fleet-DB completion of a move the firmware has already made.
--
--   NEW PRIVACY INVARIANT (DOSE-01, CI-enforced). Socket resolution rises 5 → 80.
--   zone_id was already positional, so this is a resolution increase inside an
--   existing category — but at 80-socket granularity a per-socket DOSE or DUTY
--   figure would reconstruct the user's treatment geography, and treatment
--   geography implies indication. Per-zone PBM dose is UHDR (§5.1). SHDR may
--   record WHERE a module sits and HOW DEGRADED it is; never HOW MUCH ENERGY
--   was delivered there. Duty-based rotation optimisation runs on-device against
--   UHDR; only the advice and its outcome reach SHDR.
--
--   ⚠⚠ OPEN ITEM OI-EMMC2-08 — BLOCKING. Principal sign-off required before
--   schema freeze. DO NOT treat Rev D's choice as settled.
--
--   A persistent 64-bit hardware UID per socket DEFEATS THE FACTORY-RESET
--   DE-LINKING MECHANISM this schema is built on. devices.device_transferred
--   (see that column) documents the intent: factory reset clears the warranty
--   token, and the device becomes a new pseudonymous identity with no path back
--   to the old one. But after a reset the device re-uploads module_inventory
--   carrying the same ~80 module UIDs. Joining the old token's inventory to the
--   new token's on module_uid re-links them with ~80-way corroboration. The
--   same join links a clinic's devices to each other, and a resold device to
--   its previous owner's token. NEITHER CI GATE CAN SEE THIS: both are name-and-
--   type matchers, and the no-join gate guards SHDR↔warranty joins while saying
--   nothing about SHDR↔SHDR self-joins across tokens.
--
--   Mitigations applied in Rev D: module_life is keyed (warranty_token,
--   module_uid) so no row spans devices; the linkage is device↔device, never
--   device↔person, since warranty_token→person still requires the consented
--   warranty_db the no-join rule blocks.
--   [Rev H, 2026-12-25: that premise failed on 2026-11-29, when the join was
--   allowed for warranty contact (OI-PRIV-55), and is restored by the ruling of
--   2026-12-24 that the fleet and the registry share no link at all (OI-PRIV-82
--   Q10 A), except that a claim links one helmet. A claim then reaches every
--   helmet a raw UID was seen in, which is why OI-PRIV-82 Q5 asks whether
--   module_ref replaces it. Until it is ruled, no UID is uploaded (above).]
--
--   THE CONSERVATIVE ALTERNATIVE, costed and NOT taken here: store a per-device
--   derived handle — module_ref = HMAC(device-local key, uid) — stable within a
--   device, incomparable across devices. That closes the re-linking channel
--   completely. What it costs is exactly the capability that motivated Rev D:
--   a module's history could no longer follow it between devices, so clinic-pool
--   modules would restart their life record on every transfer. Rev D takes the
--   raw UID because per-part predictive maintenance is the stated requirement,
--   and records the cost here in full rather than burying it. If the principal
--   judges the re-linking channel unacceptable, module_ref is a drop-in column
--   swap and the schema is otherwise unchanged.
--
--   Related, same class, also unenforceable in SQL: mate-cycle counters are
--   cumulative physical-handling counts, structurally the same object as the
--   drop_count this file bans by name (see PROHIBITED patterns and the
--   shdr_accel_records note, which collapsed handling data to two booleans for
--   precisely this reason). Connector mate cycles genuinely are device-condition
--   data, but the placement-event RATE distinguishes a clinic swapping modules
--   between patients from a home user who never touches them. The precedent in
--   this very file cuts the other way; this is a judgment made explicitly, not
--   inherited.
--
-- Rev C (2026-07-14): freeze-prep integrity fix. consumable_counts documents a
--   "one upserted row per device" semantic but had no uniqueness enforcement on
--   warranty_token (PK was the BIGSERIAL id; the index was non-unique). Added a
--   UNIQUE (warranty_token) constraint so ON CONFLICT upsert has a valid arbiter
--   and duplicate per-device rows cannot accumulate. Removed the now-redundant
--   idx_consumable_token (the UNIQUE constraint provides the lookup index).
--   irlt_telemetry was reviewed in the same pass and intentionally LEFT
--   append-per-upload (audit trail for predictive maintenance) — no UNIQUE
--   constraint; its BIGSERIAL id PK is correct and warranty_token stays
--   non-unique. No privacy-surface change; both CI gates (OI-EMMC2-07 schema,
--   OI-EMMC2-06 no-join) remain PASS.
--
-- Rev B (2026-07-13): timestamp minimization. Per the directive "use the largest
--   granularity that maintains needed functionality; prefer a counter/boolean;
--   remove the timestamp if no functionality needs it," every per-row
--   TIMESTAMPTZ wall clock has been removed:
--     * Per-session/event tables now carry `ingest_month DATE` (month-granular
--       retention anchor only). Row ordering was already provided by an integer
--       counter (session_index / gap_index / *_at_* / *_count), so no clock is
--       needed for ordering.
--     * `devices.updated_at` → `last_seen_month DATE` (liveness + retention).
--     * `devices.created_at` removed (device age = manufacture_date; activation
--       date lives only in the consented warranty_db, which SHDR cannot join).
--     * `consumable_counts.updated_at` removed (reminders are count-triggered;
--       one upserted row per device — no functionality needed the timestamp).
--   This removes a per-row docking-time correlator keyed to warranty_token and
--   brings the schema into line with the §5.1 "no timestamps in SHDR" rule.
--
-- VERIFICATION. Two gates cover this file, and they answer different questions:
--   * ci/test_shdr_schema.py — STATIC. Reads the DDL as text and enforces the
--     privacy invariants (no PII, no wall clock, no dose columns, correct
--     socket/UID declarations). It cannot tell whether this file is valid SQL,
--     nor whether a CHECK actually fires — a constraint with a typo'd predicate
--     parses fine and passes every name-and-type check while silently admitting
--     the rows it was written to block.
--   * ci/run_shdr_constraint_tests.sh — LIVE. Executes this schema against a
--     real PostgreSQL and then runs ci/shdr/shdr_schema_constraint_tests.sql,
--     which proves each constraint rejects what it exists to reject (44
--     reject-cases) and still accepts the valid form (26 accept-cases, so a
--     uniformly hostile constraint cannot pass by refusing everything).
--   Both are wired into .github/workflows/shdr-schema-ci.yml.
--
-- PRIVACY RULES enforced by CI test (ci/test_shdr_schema.py, OI-EMMC2-07):
--   1. No raw accelerometer columns (g-force, orientation, drop_count, timestamps)
--   2. No personal-data columns (name, email, address, phone, postal)
--   3. No link to the warranty registry (Rev H wording). This schema holds no
--      foreign key to, and no column shared with, the warranty registration
--      database, and the two live in separate cloud projects with no shared IAM
--      roles; ci/test_warranty_nojoin.py (OI-EMMC2-06) confirms a join fails.
--      Since 2026-12-24 there is no link of any kind (OI-PRIV-82 Q10 A): the
--      registry holds neither the serial number nor the warranty token, only a
--      commitment to the helmet that the owner's secret opens at a claim
--      (helmet_commitment, ci/warranty/warranty_registration_schema.sql;
--      OI-PRIV-118), and the claim record alone keeps the link it makes, for that
--      one helmet.
--   4. No sub-day timestamps (TIME-01, TIME-02). SHDR carries no wall clock finer
--      than a month-granular DATE (ingest_month / last_seen_month, and the month of
--      manufacture).
--      Per-row ordering is an integer counter, never a clock. Enforced by CI:
--      no TIMESTAMP / TIMESTAMPTZ / TIME / INTERVAL column and no clock-named
--      column of any type (TIME-01), and every DATE column carries
--      CHECK (col = DATE_TRUNC('month', col)::date) (TIME-02: Rev F for the
--      retention anchors, Rev G for the two manufacture dates). A DEFAULT alone is
--      not enough: it applies only when the insert omits the column.
--   5. No fleet-wide order (SEQ-01, Rev G). Row keys are random UUIDs
--      (gen_random_uuid()); no SERIAL, identity column or sequence, and no
--      time-ordered UUID. Rows are ordered by per-device counters only.
--
-- PERMITTED accelerometer columns per NP-FW-EMMC-002 §G.2:
--   drop_detected BOOLEAN, maintenance_alert BOOLEAN  — and nothing else.
--
--   ONE EXCEPTION, Rev E: the shdr_accel_characterisation table, under
--   NP-FW-EMMC-002 §H. It is not a widening of the permitted set — the permitted
--   set is unchanged and still binds everywhere else. It is a separate table
--   whose extended columns are admitted by CHAR-01 only while all four of its
--   structural markers hold AND the firmware build gate is open, and the
--   ACCEL-01/ACCEL-02 exemption is COMPUTED from that check rather than declared
--   beside it, so it lapses the moment any condition fails.
--
-- WHAT THE STATIC GATE DOES AND DOES NOT PROVE. A PASS from ci/test_shdr_schema.py
-- asserts "no column is named or typed like a known leak". It does NOT assert
-- "SHDR is not health-inferrable" — no check here reasons about what a query
-- over accumulated rows can recover, which is exactly how OI-EMMC2-11 went
-- unnoticed. Read the PASS for what it is.
--
-- Column naming conventions:
--   All column names are snake_case.
--   Prohibited patterns checked by CI: g_force, accel_*, orientation_*,
--   drop_count, drop_timestamp, impact_*, fall_*, name, email, address,
--   phone, postal.


-- ===========================================================================
-- THE SHAPE OF EVERY GENERAL TABLE (Rev I; OI-PRIV-82 Q2 A, Q3 A, Q4 A, Q5 A,
-- REQ-SHDR-24; data-architecture-detail.md §5.1, the fleet count rulings and
-- the fleet field rulings).
--
--   * LATEST STATE, NEVER A LOG. Each general table holds one row per key
--     (the device, or the device and a socket, a module, a port, a sensor
--     coefficient, an electrode, an install or a fault), UNIQUE on that key,
--     and the batch writer replaces the row from the newest upload. No row is
--     written per session or per event, and no column orders rows by sessions,
--     gaps, power cycles or placements. SHAPE-01 in ci/test_shdr_schema.py.
--   * ONE MONTH. devices.last_seen_month is the only month anchor of the
--     general tables, overwritten at each upload: survival analysis needs the
--     last month a helmet was seen working. The characterisation window's table
--     keeps its own (it is deleted at window close). MONTH-01.
--   * NO COUNT OF USE. Counts of use are coarsened on the helmet into buckets
--     of rated life, whose sizes are chosen from an initial data set (Q4 A);
--     until then they reach the fleet only from helmets in the characterisation
--     window (Q4a A), in the char_*_counts tables at the end of this file (Rev K).
--     So no general table holds one (COUNT-01). Since Rev J a helmet's uploads are
--     ordered by devices.record_seq, which advances only when the record's
--     content changes (OI-PRIV-123 (1)).
--   * NO RAW MODULE UID. A module is module_ref, 16 bytes, a keyed hash of its
--     UID under a key one helmet holds (Q5 A; NP-MOD-ID-001 MODID-1 with a
--     per-helmet key). The raw UID never reaches the fleet. MODREF-01. The key's
--     provisioning is not built, and the hub writes no module table yet.
--   * NOT HERE, because the rulings keep them off general SHDR: per-session
--     telemetry rows, the module placement log, rotation advice, per-socket
--     wear by module kind (window only, DOSE-01's treatment geography),
--     consumable counts and the IRLT session count (Q4 counts), the accessory
--     authentication events (replaced by a verdict per port).
-- ===========================================================================

-- ---------------------------------------------------------------------------
-- Table: devices
-- One row per device, keyed by warranty_token only, never by an owner ID.
-- ---------------------------------------------------------------------------
CREATE TABLE devices (
    -- Primary key: opaque 256-bit TRNG token generated on first device activation.
    -- Never derived from any user-identifying input. Not a link to the warranty
    -- registry: under OI-PRIV-82 Q10 A (2026-12-24) the registry is to hold no
    -- token (OI-PRIV-118), and the fleet is to key on an unprinted helmet ID
    -- (Q11 B; OI-PRIV-118 (3) adds its column).
    warranty_token          BYTEA        NOT NULL PRIMARY KEY,  -- 32 bytes

    -- Hardware identity
    device_model            VARCHAR(32)  NOT NULL,   -- 'NP-T1-HOME-STD', etc.
    hw_revision             VARCHAR(16)  NOT NULL,   -- PCB revision string

    -- Manufacture record. Month-granular (Rev G, OI-PRIV-58).
    manufacture_date        DATE         NOT NULL
        CONSTRAINT ck_devices_manufacture_month
        CHECK (manufacture_date = DATE_TRUNC('month', manufacture_date)::date),
    factory_id              VARCHAR(16)  NOT NULL,

    -- The upload order (Rev J; OI-PRIV-123 (1); REQ-SHDR-14 (d)): the helmet
    -- advances it only when the record's content changes, so it counts changes
    -- of condition, never sessions or dockings. Two uploads with one value hold
    -- the same content; the ingest keeps one. Required: an upload without it
    -- could not be placed among the helmet's others.
    record_seq              INTEGER      NOT NULL CHECK (record_seq >= 1),

    -- About changes of hands, not use (OI-PRIV-82 §5.1, kept).
    factory_reset_count     SMALLINT     NOT NULL DEFAULT 0 CHECK (factory_reset_count >= 0),

    -- Marks an earlier era's rows (OI-PRIV-105 Q5; OI-PRIV-82 §5.1). No setter yet.
    device_transferred      BOOLEAN      NOT NULL DEFAULT FALSE,

    -- The only month anchor of the general tables (OI-PRIV-82 Q3 A): the last
    -- month the helmet was seen, for survival analysis, overwritten at each
    -- upload. Device age comes from manufacture_date.
    last_seen_month         DATE         NOT NULL DEFAULT DATE_TRUNC('month', NOW())::date,
    CONSTRAINT ck_devices_month CHECK (last_seen_month = DATE_TRUNC('month', last_seen_month)::date)
);

-- ---------------------------------------------------------------------------
-- Table: firmware_history
-- One row per firmware install, ordered by the helmet's own install sequence,
-- which counts installs, not sessions (OI-PRIV-82 §5.2).
-- ---------------------------------------------------------------------------
CREATE TABLE firmware_history (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    install_seq         INTEGER      NOT NULL CHECK (install_seq >= 0),
    fw_version          VARCHAR(32)  NOT NULL,
    safety_mcu_version  VARCHAR(32)  NOT NULL,
    install_method      VARCHAR(16)  NOT NULL CHECK (install_method IN ('OTA', 'DFU', 'FACTORY')),
    signature_verified  BOOLEAN      NOT NULL DEFAULT TRUE,

    CONSTRAINT uq_firmware_history_install UNIQUE (warranty_token, install_seq)
);

-- ---------------------------------------------------------------------------
-- Table: ota_events
-- One row per OTA attempt, ordered by the helmet's own attempt sequence.
-- ---------------------------------------------------------------------------
CREATE TABLE ota_events (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    attempt_seq         INTEGER      NOT NULL CHECK (attempt_seq >= 0),
    from_version        VARCHAR(32)  NOT NULL,
    to_version          VARCHAR(32)  NOT NULL,
    outcome             VARCHAR(16)  NOT NULL CHECK (outcome IN ('SUCCESS', 'ROLLBACK', 'ABORTED', 'FAILED')),
    failure_reason      VARCHAR(64),

    CONSTRAINT uq_ota_events_attempt UNIQUE (warranty_token, attempt_seq)
);

-- ---------------------------------------------------------------------------
-- MODULE IDENTITY (Rev I)
--
-- socket_number — WHERE. 1-BASED (NUMBER-1): socket 0 does not exist and is
--                 rejected, never clamped. Domain 1..128; 80 sockets in v1.
-- module_ref    — WHICH. 16 bytes: HMAC-SHA256 of the module's 8-byte UID under
--                 a key one helmet holds, truncated (NP-MOD-ID-001 §4.1, with a
--                 per-helmet key: OI-PRIV-82 Q5 A). Stable within a helmet,
--                 incomparable across helmets, so a claim on one helmet reaches
--                 no other through a tile, and a T1 tile carried to a T2 joins
--                 nothing. The cost, accepted with Q5: a module's history no
--                 longer follows it between helmets, and the fleet-wide
--                 lower-bound view of Rev D is gone.
-- ---------------------------------------------------------------------------

-- ---------------------------------------------------------------------------
-- Table: module_inventory
-- What is fitted where: one row per (device, socket). module_ref is NULL for an
-- empty socket. Configuration, not use (F14).
-- ---------------------------------------------------------------------------
CREATE TABLE module_inventory (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    socket_number           SMALLINT     NOT NULL CHECK (socket_number BETWEEN 1 AND 128),
    module_ref              BYTEA        CHECK (module_ref IS NULL OR octet_length(module_ref) = 16),
    module_part_type        VARCHAR(24),  -- 'T1-A-PBM-BASE', 'ZM-1064-SMART', 'T1-B-DUAL-ELEC'
    module_fw_version       VARCHAR(32),  -- on-module ATtiny402 image, smart modules only

    CONSTRAINT uq_module_inventory_socket UNIQUE (warranty_token, socket_number)
);

-- A module occupies at most one socket at a time.
CREATE UNIQUE INDEX uq_module_inventory_one_socket_per_module
    ON module_inventory (warranty_token, module_ref) WHERE module_ref IS NOT NULL;

-- ---------------------------------------------------------------------------
-- Table: socket_life
-- Per-socket condition, independent of what is plugged in: one row per
-- (device, socket). The socket half of the connector wears across every module
-- ever inserted; its verdicts are here. The mating-cycle count is a count of use
-- (OI-PRIV-82 Q4), coarsened on the helmet once the buckets are chosen, so it is
-- not here; mate_cycle_limit_flag is its verdict against the >=500-cycle rating
-- (NP-HW-HEXTILE-001; OI-HEXTILE-11).
-- ---------------------------------------------------------------------------
CREATE TABLE socket_life (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    socket_number           SMALLINT     NOT NULL CHECK (socket_number BETWEEN 1 AND 128),

    -- FALSE = this socket is not wired in this shell variant.
    socket_present_in_shell BOOLEAN      NOT NULL DEFAULT TRUE,

    -- Derived contact degradation only; raw contact resistance stays on-device.
    contact_resistance_trend_per_cycle REAL,
    contact_degraded_flag   BOOLEAN      NOT NULL DEFAULT FALSE,
    mate_cycle_limit_flag   BOOLEAN      NOT NULL DEFAULT FALSE,
    rotation_eligible_flag  BOOLEAN      NOT NULL DEFAULT TRUE,
    socket_disabled_flag    BOOLEAN      NOT NULL DEFAULT FALSE,

    -- Coarse remaining life (0 = end of life ... 4 = as new), not a date.
    remaining_life_bucket   SMALLINT     CHECK (remaining_life_bucket BETWEEN 0 AND 4),

    CONSTRAINT uq_socket_life_socket UNIQUE (warranty_token, socket_number)
);

-- ---------------------------------------------------------------------------
-- Table: module_life
-- Per-module condition, one row per (device, module_ref). Keyed per device by
-- construction: module_ref is incomparable across devices.
-- The module's session and mating-cycle counts are counts of use (Q4) and are
-- not here; the trends, flags and bucket carry its condition.
-- ---------------------------------------------------------------------------
CREATE TABLE module_life (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    module_ref              BYTEA        NOT NULL CHECK (octet_length(module_ref) = 16),
    module_part_type        VARCHAR(24)  NOT NULL,
    module_hw_revision      VARCHAR(16),

    -- Calendar-life anchor; month-granular (Rev G, OI-PRIV-58).
    module_manufacture_date DATE         NOT NULL
        CONSTRAINT ck_module_life_manufacture_month
        CHECK (module_manufacture_date = DATE_TRUNC('month', module_manufacture_date)::date),

    -- Derived degradation only, never raw output. The PD-ratio slope still lacks
    -- CLAUDE.md §5.1 rule 1's demonstration (F9 residual).
    pd_ratio_trend_per_session  REAL,
    peak_ntc_trend_per_session  REAL,

    output_derate_flag      BOOLEAN      NOT NULL DEFAULT FALSE,
    mate_cycle_limit_flag   BOOLEAN      NOT NULL DEFAULT FALSE,
    retirement_flag         BOOLEAN      NOT NULL DEFAULT FALSE,

    remaining_life_bucket   SMALLINT     CHECK (remaining_life_bucket BETWEEN 0 AND 4),

    CONSTRAINT uq_module_life_device_ref UNIQUE (warranty_token, module_ref)
);

-- ---------------------------------------------------------------------------
-- Table: emf_shielding_telemetry
-- One row per device: the latest attenuation and a trend, so Layer 3's
-- permanence (CLAUDE.md §4.3) is checked without a per-session history.
-- ---------------------------------------------------------------------------
CREATE TABLE emf_shielding_telemetry (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    passive_attenuation_db  REAL         NOT NULL,
    active_attenuation_db   REAL         NOT NULL,
    passive_attenuation_trend_db REAL,   -- slope over the helmet's readings; derived
    fabric_integrity_ok     BOOLEAN      NOT NULL DEFAULT TRUE,

    CONSTRAINT uq_emf_shielding_device UNIQUE (warranty_token)
);

-- ---------------------------------------------------------------------------
-- Table: hub_thermal_telemetry
-- One row per device. The hub NTC's per-session reading is gone (activity, and
-- its exposure to the head is unmeasured, OI-NVRAM-24); the drift verdict
-- stays. The hub ageing estimate (OI-HUB-C24) is specified, not built, and has
-- no column until it is.
-- ---------------------------------------------------------------------------
CREATE TABLE hub_thermal_telemetry (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    ntc_reference_drift_flag BOOLEAN     NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_hub_thermal_device UNIQUE (warranty_token)
);

-- ---------------------------------------------------------------------------
-- Table: power_telemetry
-- One row per device: supercapacitor and fan condition. The PD level per
-- session told where the helmet was used (home charger or power bank); only
-- the lowest level seen and the count of failed negotiations remain.
-- ---------------------------------------------------------------------------
CREATE TABLE power_telemetry (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    pd_lowest_watts         SMALLINT     CHECK (pd_lowest_watts IN (5, 15, 30, 45, 65, 100)),
    pd_negotiation_failures INTEGER      NOT NULL DEFAULT 0 CHECK (pd_negotiation_failures >= 0),

    supercap_capacitance_f  REAL         NOT NULL CHECK (supercap_capacitance_f > 0),
    supercap_esr_ohm        REAL,
    supercap_eol_flag       BOOLEAN      NOT NULL DEFAULT FALSE,

    fan_fault               BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_power_device UNIQUE (warranty_token)
);

-- ---------------------------------------------------------------------------
-- Table: accessory_port_auth
-- One row per (device, accessory slot), written for EVERY accessory slot whether or not
-- anything was ever inserted, so a row's presence says nothing about which
-- accessories are used (CLAUDE.md §5.1 rule 2). auth_failed is TRUE when the
-- port's most recent authentication failed. No accessory type, no event, no
-- session count (REQ-NASAL-16 (a); OI-PRIV-82 §5.6). Replaces the per-insertion
-- accessory_auth_log of Rev H.
-- ---------------------------------------------------------------------------
CREATE TABLE accessory_port_auth (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    -- The hub's slot number (np_hub_config.h NP_HUB_SLOT_*), as the 0x83 record names it.
    accessory_slot      SMALLINT     NOT NULL CHECK (accessory_slot >= 0),
    auth_failed         BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_accessory_port_auth UNIQUE (warranty_token, accessory_slot)
);

-- ---------------------------------------------------------------------------
-- Table: calibration_history
-- The latest coefficient per (device, sensor, key). Any coefficient an AUTO
-- calibration fits on the head needs CLAUDE.md §5.1 rule 1's demonstration
-- before it is written here (OI-PRIV-82 §5.5).
-- ---------------------------------------------------------------------------
CREATE TABLE calibration_history (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    sensor_id           VARCHAR(32)  NOT NULL,   -- 'EEG_CH1', 'PBM_ZM01_660', etc.
    coefficient_key     VARCHAR(32)  NOT NULL,   -- 'K_PD1_660', 'GAIN_CH1', etc.
    cal_type            VARCHAR(16)  NOT NULL CHECK (cal_type IN ('FACTORY', 'FIELD', 'AUTO')),
    coefficient_value   DOUBLE PRECISION NOT NULL,

    CONSTRAINT uq_calibration_key UNIQUE (warranty_token, sensor_id, coefficient_key)
);

-- ---------------------------------------------------------------------------
-- Table: eeg_impedance_trend
-- One row per (device, electrode): the replacement verdict only. The slope
-- stays on the helmet: the impedance runs through the wearer's scalp (the
-- reasoning of OI-PRIV-40); the device-only test through a known load
-- (OI-FWHUB-36) is the clean source.
-- ---------------------------------------------------------------------------
CREATE TABLE eeg_impedance_trend (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    electrode_id        VARCHAR(8)   NOT NULL,   -- 'Fp1', 'C3', etc.
    replacement_flag    BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_eeg_electrode UNIQUE (warranty_token, electrode_id)
);

-- ---------------------------------------------------------------------------
-- Table: shdr_accel_records
-- One row per device. ONLY THESE TWO ACCELEROMETER-DERIVED COLUMNS ARE
-- PERMITTED (NP-FW-EMMC-002 §G.2). The per-gap rows of Rev B to H counted
-- sessions and rebuilt drop counts by aggregate (OI-EMMC2-11); as one latest-
-- state row they do neither.
-- ---------------------------------------------------------------------------
CREATE TABLE shdr_accel_records (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    drop_detected       BOOLEAN      NOT NULL DEFAULT FALSE,
    maintenance_alert   BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_shdr_accel_records_device UNIQUE (warranty_token)
);

-- ---------------------------------------------------------------------------
-- Table: shdr_accel_characterisation           (Rev E — NP-FW-EMMC-002 §H)
--
-- THE ONE PLACE IN THIS SCHEMA WHERE §G.3's PROHIBITION IS RELAXED, and it is
-- relaxed narrowly, temporarily, with consent, and self-revocably.
--
-- WHY IT EXISTS. shdr_accel_records' two booleans are computed from two numbers
-- nobody has validated, and §G.3 bans every field that could validate them. The
-- spec forecloses the evidence needed to make the spec correct. §H is the
-- bounded exception that unblocks it, on the pattern NP-MOD-ID-001 §7 set for
-- the DOSE-01 relaxation.
--
-- THE COLUMNS ARE NAMED HONESTLY. impact_* is a pattern ACCEL-01 rejects, and
-- these columns keep it deliberately. An innocuous name would have let this
-- data past the gate without anyone deciding to admit it; carrying the banned
-- prefix makes the CHAR-01 exemption load-bearing and visible in every diff.
--
-- THE FOUR MARKERS are not documentation. ci/test_shdr_schema.py requires all
-- four, checks them against the firmware constants in
-- firmware/shdr/include/np_accel_shdr.h, and DERIVES the ACCEL-01/ACCEL-02
-- exemption from the result. Weaken any marker and the exemption lapses, so the
-- impact_* columns immediately become ACCEL-01 violations again. The exception
-- revokes itself rather than needing to be revoked.
--
--   char_programme_id      — pinned by CHECK. Consent to programme N does not
--                            authorise N+1; a closed programme's rows can never
--                            be silently re-attributed to an open one.
--   char_consent_granted   — CHECK satisfiable ONLY by TRUE, so a row for a
--                            non-consented device is not merely unsent, it is
--                            unstorable. PostgreSQL is the enforcement, not the
--                            uploader.
--   char_consent_epoch     — bumped on each grant, so a row cannot outlive the
--                            consent decision that authorised it.
--   char_record_seq        — bounded to NP_ACCEL_CHAR_RECORD_BUDGET. This IS
--                            the window (see below).
--
-- THE WINDOW HAS NO CALENDAR. NP-MOD-ID-001 §7.3 bounds its programme at "24
-- months from first fleet upload"; that is not implementable here. The headset
-- has no battery, coin cell or VBAT rail — it is USB-C powered (CLAUDE.md §4.5)
-- — so the RT1062's SNVS RTC has no backup domain: wall time is lost on every
-- disconnect and re-supplied by the phone. A calendar expiry would be both
-- losable and settable backwards. So the window is denominated in the records it
-- admits: char_record_seq counts up to a build-time per-device budget, advances
-- only when a record is emitted, and cannot be un-advanced. Exhausting the
-- budget and answering the question are the same act.
--
-- CONSENT SUBJECT is the WARRANTY OWNER (CLAUDE.md §6.0) — a separate,
-- affirmative, granular, revocable opt-in, never folded into warranty
-- registration. It is sufficient in every device configuration because there is
-- no identifiable subject: SHDR holds no user identifier, the warranty DB (which
-- SHDR cannot join) names the REGISTRANT, and nothing anywhere records the
-- registrant↔wearer relationship (NP-MOD-ID-001 §7.5.1). The argument is
-- STRONGER here than in the precedent it follows: a duty map at least requires
-- the device to be WORN, whereas a drop does not — anyone handling the headset
-- can drop it.
--
-- PURPOSE BINDING: predictive-maintenance model training only (§H.5). Rows are
-- DELETED from this table at window close; the fitted model survives, the
-- evidence does not.
--
-- WHAT IS STILL PROHIBITED HERE, exactly as in shdr_accel_records: any raw
-- series, any per-event g value, any orientation, any per-event timestamp. What
-- is admitted is a COARSENED per-gap histogram — counts per fixed bin — which
-- carries the distribution the review gate needs while destroying the per-event
-- trajectory that made the raw series health-inferrable.
-- ---------------------------------------------------------------------------
CREATE TABLE shdr_accel_characterisation (
    id                    UUID       PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token        BYTEA      NOT NULL REFERENCES devices(warranty_token),

    -- ── The four CHAR-01 structural markers ──────────────────────────────
    char_programme_id     SMALLINT   NOT NULL CHECK (char_programme_id = 1),
    char_consent_granted  BOOLEAN    NOT NULL CHECK (char_consent_granted),
    char_consent_epoch    INTEGER    NOT NULL CHECK (char_consent_epoch >= 1),
    char_record_seq       INTEGER    NOT NULL CHECK (char_record_seq BETWEEN 1 AND 512),

    -- ── Coarsened impact histogram — counts per fixed bin, per gap ────────
    -- Bin lower edges in g, from np_accel_char_g_bin_edges:
    --   1:[2.0,3.0) 2:[3.0,4.5) 3:[4.5,6.5) 4:[6.5,9.5)
    --   5:[9.5,14.0) 6:[14.0,21.0) 7:[21.0,31.0) 8:[31.0,∞)
    -- The 15.0 g placeholder sits inside bin 6, with 5 and 7 either side, so the
    -- review gate can resolve both directions from the number it is testing.
    impact_g_bin_1        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_1 >= 0),
    impact_g_bin_2        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_2 >= 0),
    impact_g_bin_3        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_3 >= 0),
    impact_g_bin_4        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_4 >= 0),
    impact_g_bin_5        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_5 >= 0),
    impact_g_bin_6        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_6 >= 0),
    impact_g_bin_7        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_7 >= 0),
    impact_g_bin_8        BIGINT     NOT NULL DEFAULT 0 CHECK (impact_g_bin_8 >= 0),

    -- Σ of the bins. Counts are 32-bit unsigned on the device and never saturate (OI-UINT16-01), so BIGINT holds every value.
    impact_event_count    BIGINT     NOT NULL DEFAULT 0 CHECK (impact_event_count >= 0),

    -- Between-session gap index — ordering with no wall clock, as elsewhere.
    gap_index             INTEGER    NOT NULL CHECK (gap_index >= 0),

    -- Month-granular retention anchor only.
    ingest_month          DATE       NOT NULL DEFAULT DATE_TRUNC('month', NOW())::date,
    CONSTRAINT ck_shdr_accel_characterisation_month CHECK (ingest_month = DATE_TRUNC('month', ingest_month)::date)
);


-- ---------------------------------------------------------------------------
-- Table: irlt_telemetry
-- One row per device: whether the build is cleared for IRLT. irlt_session_count
-- is a count of use (OI-PRIV-82 Q4, R1), and irlt_enabled is removed until it is
-- shown to be a hardware or build fact (nothing says what sets it).
-- ---------------------------------------------------------------------------
CREATE TABLE irlt_telemetry (
    id                    UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token        BYTEA        NOT NULL REFERENCES devices(warranty_token),

    regulatory_cleared    BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_irlt_device UNIQUE (warranty_token)
);

-- ---------------------------------------------------------------------------
-- Table: fault_log
-- One row per fault, ordered by the helmet's own fault sequence, which orders
-- faults among themselves and says nothing of sessions (OI-PRIV-82 §5.2). A
-- fault that reveals a modality is kept (Q6 A).
-- ---------------------------------------------------------------------------
CREATE TABLE fault_log (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    fault_seq           INTEGER      NOT NULL CHECK (fault_seq >= 0),
    fault_type          VARCHAR(64)  NOT NULL,
    fault_source        VARCHAR(16)  NOT NULL CHECK (fault_source IN ('SAFETY_MCU', 'MAIN_PROC', 'APP')),
    fault_cleared       BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_fault_log_seq UNIQUE (warranty_token, fault_seq)
);

-- ---------------------------------------------------------------------------
-- Table: storage_health
-- One row per device: eMMC wear. littlefs_block_utilisation is removed: it
-- grows with what people recorded if it covers the UHDR partition, and nothing
-- showed it does not (CLAUDE.md §5.1 rule 1; OI-PRIV-82 §5.2).
-- ---------------------------------------------------------------------------
CREATE TABLE storage_health (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    pre_eol_info        SMALLINT     NOT NULL CHECK (pre_eol_info IN (1, 2, 3)),
    wear_indicator_slc  SMALLINT     NOT NULL CHECK (wear_indicator_slc BETWEEN 0 AND 255),
    eol_block_flag      BOOLEAN      NOT NULL DEFAULT FALSE,

    CONSTRAINT uq_storage_health_device UNIQUE (warranty_token)
);

-- ===========================================================================
-- THE WINDOW'S EXACT COUNTS (Rev K; OI-PRIV-82 Q4a A, Q7 A; REQ-SHDR-25)
--
-- Q4 A coarsens every count of use on the helmet into buckets of the part's
-- rated life, and the bucket edges are to be chosen once an initial data set
-- exists. These three tables are that data set: until the buckets are set,
-- exact counts reach the fleet only from helmets in the characterisation
-- window, and from no other helmet. They follow shdr_module_channel_totals'
-- pattern (REQ-SHDR-13, CHAN-01):
--   * ONE WINDOW. Each carries the window's three markers, pinned by CHECK
--     (char_programme_id to the firmware's programme, char_consent_granted
--     satisfiable only by TRUE, char_consent_epoch at least 1), so a row for a
--     helmet that did not opt in is unstorable, not merely unsent. CWIN-01
--     refuses the tables while the firmware's characterisation build gate is
--     closed: they go with the window (NP-FW-NVRAM-001 D-43, one window for all
--     the extended content).
--   * A FIXED LIST OF COLUMNS. CWIN-01 refuses any column not named for its
--     table, so the exemption from COUNT-01 cannot be borrowed by another
--     field; the counts keep names COUNT-01 matches, so the exemption shows in
--     every diff.
--   * LATEST STATE. One row per key, replaced from the newest upload, and no
--     month anchor: the buckets need each part's counts beside its condition,
--     not a history of how fast they grew.
--   * DELETED AT WINDOW CLOSE, as shdr_accel_characterisation is (§H.5); a
--     claim's handling never reads them (Q7 A, Q8 A).
-- NOT WRITTEN YET: the hub's record carries the devices row alone
-- (NP-FW-HUB-001 §6.12). The ingest reads them as it reads
-- shdr_accel_characterisation, and the CHECKs above refuse a row from a helmet
-- that did not opt in.
-- ===========================================================================

-- ---------------------------------------------------------------------------
-- Table: char_device_counts
-- One row per opted-in device: the helmet-level counts of use.
-- ---------------------------------------------------------------------------
CREATE TABLE char_device_counts (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    char_programme_id       SMALLINT     NOT NULL CHECK (char_programme_id = 1),
    char_consent_granted    BOOLEAN      NOT NULL CHECK (char_consent_granted),
    char_consent_epoch      INTEGER      NOT NULL CHECK (char_consent_epoch >= 1),

    usb_c_insertion_count   BIGINT       CHECK (usb_c_insertion_count >= 0),
    supercap_cycle_count    BIGINT       CHECK (supercap_cycle_count >= 0),
    -- The hub's four consumable counts (np_consumables.h, kinds 0 to 3): sessions
    -- that used each kind's modality since its last reset.
    intranasal_sleeve_count BIGINT       CHECK (intranasal_sleeve_count >= 0),
    electrode_hydrogel_count BIGINT      CHECK (electrode_hydrogel_count >= 0),
    vns_clip_pad_count      BIGINT       CHECK (vns_clip_pad_count >= 0),
    audio_cup_foam_count    BIGINT       CHECK (audio_cup_foam_count >= 0),
    irlt_session_count      BIGINT       CHECK (irlt_session_count >= 0),

    CONSTRAINT uq_char_device_counts UNIQUE (warranty_token)
);

-- ---------------------------------------------------------------------------
-- Table: char_socket_counts
-- One row per (opted-in device, socket): the socket half's mating cycles,
-- whose verdict is socket_life.mate_cycle_limit_flag.
-- ---------------------------------------------------------------------------
CREATE TABLE char_socket_counts (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    char_programme_id       SMALLINT     NOT NULL CHECK (char_programme_id = 1),
    char_consent_granted    BOOLEAN      NOT NULL CHECK (char_consent_granted),
    char_consent_epoch      INTEGER      NOT NULL CHECK (char_consent_epoch >= 1),

    socket_number           SMALLINT     NOT NULL CHECK (socket_number BETWEEN 1 AND 128),
    socket_mate_cycles_observed BIGINT   NOT NULL CHECK (socket_mate_cycles_observed >= 0),

    CONSTRAINT uq_char_socket_counts UNIQUE (warranty_token, socket_number)
);

-- ---------------------------------------------------------------------------
-- Table: char_module_counts
-- One row per (opted-in device, module_ref): the module's counts of use and
-- its four exposure totals (np_module_usage.h: sessions and seconds present,
-- sessions and seconds used). module_ref, never the raw UID (MODREF-01).
-- ---------------------------------------------------------------------------
CREATE TABLE char_module_counts (
    id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token          BYTEA        NOT NULL REFERENCES devices(warranty_token),

    char_programme_id       SMALLINT     NOT NULL CHECK (char_programme_id = 1),
    char_consent_granted    BOOLEAN      NOT NULL CHECK (char_consent_granted),
    char_consent_epoch      INTEGER      NOT NULL CHECK (char_consent_epoch >= 1),

    module_ref              BYTEA        NOT NULL CHECK (octet_length(module_ref) = 16),
    module_session_count    BIGINT       CHECK (module_session_count >= 0),
    module_mate_cycles_observed BIGINT   CHECK (module_mate_cycles_observed >= 0),
    module_sessions_present BIGINT       CHECK (module_sessions_present >= 0),
    module_seconds_present  BIGINT       CHECK (module_seconds_present >= 0),
    module_sessions_used    BIGINT       CHECK (module_sessions_used >= 0),
    module_seconds_used     BIGINT       CHECK (module_seconds_used >= 0),

    CONSTRAINT uq_char_module_counts UNIQUE (warranty_token, module_ref)
);

-- ===========================================================================
-- PREDICTIONS (Rev K; OI-PRIV-82 Q8 A; OI-PRIV-118 (4); REQ-SHDR-26)
--
-- The fleet's predicted faults, one row per (helmet, part, fault), written by
-- the prediction model, never by an upload: the table comes after every table
-- the record numbers (NP-FW-HUB-001 §6.12), so no record can name it, and the
-- ingest and the batch writer leave it out by name.
--   * READ BY TWO PATHS ONLY (Q8 A): the return to the helmet with its next
--     upload (OI-PRIV-118 (4); REQ-SHDR-27, not built), which reads the whole
--     row, so the app can say which socket or slot; and a claim's handling,
--     which reads predictions_for_claims below, without the socket or slot (the
--     user, 2026-12-26, P1 B: a socket number beside a name is treatment
--     geography, DOSE-01). Neither reads the fleet tables. Their roles are
--     np_prediction_return and np_claims_reader (REQ-SHDR-26 (d);
--     infra/fleet/ingest/deploy/roles.sql, checked by
--     ci/test_fleet_db_deploy.py); no other role reads either.
--   * NO HORIZON (the user, 2026-12-26, P2 A): no date, no time to failure, no
--     count. A horizon is the helmet's use rate in another form, and nothing a
--     prediction says may tell how much or when the helmet was used (Q8 A).
--     PRED-01 refuses any column not on the list.
--   * A MODULE IS ITS module_ref (the user, 2026-12-26, module naming A): a
--     module moves between sockets, so a socket does not name it. The
--     reference is the one the fleet saw from this helmet, the last it was in;
--     the hub hashes the modules fitted now to find its socket, and looks a
--     reference no longer fitted up in its own table of module_ref to UID
--     (NP-FW-HUB-001 REQ-FWHUB-143), so the app can tell the owner which
--     module to look for. The fleet never holds a UID (MODREF-01).
--   * KEYED ON warranty_token until the fleet keys on the unprinted helmet ID
--     (OI-PRIV-118 (3), OI-PRIV-119), as every table here is.
-- ===========================================================================
CREATE TABLE predictions (
    id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    warranty_token      BYTEA        NOT NULL REFERENCES devices(warranty_token),

    part_kind           VARCHAR(8)   NOT NULL CHECK (part_kind IN ('HELMET', 'SOCKET', 'PORT', 'MODULE')),
    part_type           VARCHAR(24)  NOT NULL,   -- 'SUPERCAP', 'EMMC', 'SOCKET', 'EEG_ELECTRODE', ...
    socket_number       SMALLINT     CHECK (socket_number BETWEEN 1 AND 128),
    accessory_slot      SMALLINT     CHECK (accessory_slot >= 0),
    module_ref          BYTEA        CHECK (module_ref IS NULL OR octet_length(module_ref) = 16),
    fault_type          VARCHAR(64)  NOT NULL,
    model_version       VARCHAR(32)  NOT NULL,

    -- Each kind names its own key and no other: a socket its socket, a port its
    -- slot, a module its module_ref, the helmet none.
    CONSTRAINT ck_predictions_part CHECK (
        (part_kind = 'HELMET' AND socket_number IS NULL AND accessory_slot IS NULL AND module_ref IS NULL) OR
        (part_kind = 'SOCKET' AND socket_number IS NOT NULL AND accessory_slot IS NULL AND module_ref IS NULL) OR
        (part_kind = 'PORT'   AND socket_number IS NULL AND accessory_slot IS NOT NULL AND module_ref IS NULL) OR
        (part_kind = 'MODULE' AND socket_number IS NULL AND accessory_slot IS NULL AND module_ref IS NOT NULL)),
    CONSTRAINT uq_predictions UNIQUE NULLS NOT DISTINCT
        (warranty_token, part_kind, part_type, socket_number, accessory_slot, module_ref, fault_type)
);

-- What a claim's handling reads (Q8 A; P1 B): the fault and the model, never
-- where on the helmet, nor which module.
CREATE VIEW predictions_for_claims AS
    SELECT warranty_token, part_kind, part_type, fault_type, model_version
    FROM predictions;

-- ---------------------------------------------------------------------------
-- Indexes. Every general table's UNIQUE key is its lookup index.
-- ---------------------------------------------------------------------------
CREATE INDEX idx_module_life_part_type     ON module_life(module_part_type);
CREATE INDEX idx_module_life_retirement    ON module_life(retirement_flag) WHERE retirement_flag;
CREATE INDEX idx_socket_life_worn          ON socket_life(warranty_token) WHERE mate_cycle_limit_flag;
CREATE INDEX idx_fault_log_type            ON fault_log(fault_type);
