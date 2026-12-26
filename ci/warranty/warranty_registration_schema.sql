-- NeurOne Warranty Registration Database Schema
-- SEPARATE from SHDR fleet database (separate cloud project, no shared IAM roles).
-- Holds the warranty owner's contact details and warranty terms, and NOTHING the fleet
-- holds: no serial number, no warranty token and no helmet ID (the user's ruling of
-- 2026-12-24 on OI-PRIV-82, Q10 A and Q11 B; OI-PRIV-118; NP-FW-EMMC-002 §A). A
-- registration is tied to its helmet only by helmet_commitment, which the owner's app
-- computes from the helmet's ID and a secret kept in the warranty owner's sealed store,
-- and which the registry cannot open: only the owner's claim, which discloses the ID and
-- the secret, links a registration to that helmet's fleet record. There is no standing
-- link to the SHDR fleet DB, and ci/test_warranty_nojoin.py fails a column here that
-- the fleet could join on. Until 2026-12-24 the warranty_token was the permitted link
-- (NP-FW-EMMC-002 §A.3 as it then read, OI-PRIV-55); the no-join rule (OI-EMMC2-06)
-- still prohibits any cross-DB query.
--
-- Minimisation (OI-PRIV-54, NP-PRIV-ANALYSIS-005 F4; REQ-WARR-01 to REQ-WARR-04 in
-- docs/reference/data-architecture-detail.md §5.7; gated by ci/test_warranty_schema.py):
--   * contact is opt-in: support_contact_ok defaults to FALSE (REQ-WARR-01);
--   * no free text sits beside the owner's identity: a claim's kind is a fixed set the
--     database enforces, and any free-text note is in warranty_claim_notes, under a role
--     of its own (REQ-WARR-02);
--   * no column holds a time finer than a day (REQ-WARR-03);
--   * every table holding personal data carries retain_until, or is deleted with the
--     row it belongs to (REQ-WARR-04).
--
-- Retention, erasure and transfer (the principal's ruling of 2026-11-30 on OI-PRIV-54,
-- docs/human-input/oi-priv-54-warranty-retention-and-erasure.md; REQ-WARR-05 to
-- REQ-WARR-07, tested live by ci/test_warranty_lifecycle.py):
--   * Q1: a registration is kept until the warranty expires plus its market's period,
--     and longer while it has an open or held claim (REQ-WARR-05);
--   * Q2: a note is kept until its claim's resolution plus its market's note period;
--     a claim lives as long as its registration (REQ-WARR-05);
--   * Q3: erasure removes the registration, its claims and their notes, except a claim
--     under legal hold, which keeps itself, its notes and its registration until the
--     hold ends (REQ-WARR-06);
--   * Q4: when the device is registered again, the previous owner's name, email and
--     address are removed and the rest is kept until its date (REQ-WARR-07). Since
--     OI-PRIV-118 the registry learns that a registration is for the same helmet only
--     from the transfer secret the helmet keeps, never from a serial;
--   * Q5: free-text notes are kept, as above.
--
-- Ending a registration, and the safety-notice list (the principal's ruling of 2026-12-08
-- on OI-PRIV-101; REQ-WARR-08 and REQ-WARR-09, tested live by ci/test_warranty_lifecycle.py):
--   * ending a registration is the only way to stop a registered helmet's reports; it
--     removes the owner's name, email and address in the same transaction, turns contact
--     off and marks the registration ended, deferred only while a claim of it is under
--     legal hold (REQ-WARR-08). The rest is kept as a transferred registration is;
--   * every registration's contact details are copied, when it is made, to a list kept
--     apart from the registrations, holding contact details and a random key only, so a
--     recall can be broadcast to every past owner with nothing that says which helmet
--     (REQ-WARR-09). The daily job rewrites the list in random order under new keys, so
--     neither the physical order nor the transaction that wrote a row ties it to the
--     registration it came from for longer than a day.
-- The periods themselves are counsel's, per market (OI-PRIV-85). warranty_retention_policy
-- ships with NO row, so until counsel sets a market's periods no registration in that
-- market is accepted: the registry fails closed rather than keep data with no end. A
-- market's row is accepted only with the source of each figure beside it, and a period
-- changed later only with a new source (REQ-WARR-05 (f); CLAUDE.md §18, §19).
--
-- The route out for an injury or a symptom (the principal's ruling of 2026-12-09 on
-- OI-PRIV-86, docs/human-input/oi-priv-86-injury-report-route.md; REQ-WARR-11, tested
-- live by ci/test_warranty_lifecycle.py; NP-PMS-001 §3.3):
--   * Q2: every claim opens a complaint record, whatever it is about, and carries its
--     key (complaint_ref): there is no flag that says a claim concerns a body;
--   * Q3: a note that should have gone to the complaint record is withdrawn by a role
--     of its own (np_warranty_note_withdraw); the registry keeps no trace of why.
-- The complaint record itself is in a store of its own under the QMS, never here.
--
-- The registry service and its API (the user's ruling of 2026-12-09 on OI-PRIV-104;
-- NP-FW-EMMC-002 §A.4a; REQ-WARR-12 to REQ-WARR-16, built under OI-PRIV-109 by
-- infra/warranty/registry and tested live there and in ci/test_warranty_lifecycle.py):
--   * every live registration carries its owner's Ed25519 public key, removed with the
--     identity; an end the service accepts under it leaves the SHA-256 of its signature
--     (end_receipt), so a resend of that same end is recognised after the key is gone
--     (REQ-WARR-13);
--   * an owner who lost the key ends through a one-time link sent to the registered
--     email: the registry keeps only the link's SHA-256, one live link per registration,
--     valid until the end of the day after it was issued (REQ-WARR-14; UC-273);
--   * the live-token list the service exported to the fleet ingest (REQ-WARR-16) is
--     withdrawn with the token (OI-PRIV-118): the registry holds no token to list. How
--     the fleet accepts reports only from registered helmets is a blind-signed
--     credential the registry is to issue (ruled 2026-12-25, OI-PRIV-122; not built).
--
-- The functions are what the registry service calls: np_warranty_erase(commitment) for
-- an erasure request, np_warranty_end(commitment) when the owner ends a registration,
-- np_warranty_transfer(digest) when a registration presents the helmet's previous
-- transfer secret, and np_warranty_expire() once a day for the deletion job. Every date
-- below is computed by the database; a value written by hand is replaced.

-- The periods, per market (Q1, Q2). Holds no personal data. A market is an ISO 3166-1
-- alpha-2 country code (UC-243).
--
-- Each figure carries its source (REQ-WARR-05 (f), OI-PRIV-85): a period with nothing
-- beside it is a figure nothing requires (CLAUDE.md §18), and the controller must be able
-- to show why it keeps an owner's data as long as it does (GDPR Art. 5(2)). So a row
-- cannot be written without:
--   registration_period_source  the law, regulation or written advice the registration
--                               period rests on (Q1);
--   note_period_source          the same for the note period (Q2);
--   contact_floor_source        counsel's answer on whether a recall or safety-notice
--                               duty obliges NeurOne to keep an owner's contact details
--                               longer, setting a floor under the registration period, and
--                               where it comes from; an answer of "none" cites the advice
--                               that says so;
--   confirmed_by                who confirmed the figures for this market: the counsel
--                               engagement, named as an organisation or by NeurOne's
--                               reference to its written advice, never a private person's
--                               details (the table stays free of personal data, REQ-WARR-04);
--   confirmed_on                the day they confirmed them.
-- A blank source is refused like a missing one. np_warranty_policy_source() refuses a
-- period changed without a new source for it.
CREATE TABLE warranty_retention_policy (
    market                            CHAR(2)       PRIMARY KEY CHECK (market ~ '^[A-Z]{2}$'),
    registration_months_after_expiry  INTEGER       NOT NULL CHECK (registration_months_after_expiry > 0),
    note_days_after_resolution        INTEGER       NOT NULL CHECK (note_days_after_resolution > 0),
    registration_period_source        TEXT          NOT NULL CHECK (btrim(registration_period_source) <> ''),
    note_period_source                TEXT          NOT NULL CHECK (btrim(note_period_source) <> ''),
    contact_floor_source              TEXT          NOT NULL CHECK (btrim(contact_floor_source) <> ''),
    confirmed_by                      VARCHAR(128)  NOT NULL CHECK (btrim(confirmed_by) <> ''),
    confirmed_on                      DATE          NOT NULL
);

CREATE TABLE warranty_registrations (
    -- The registry's own key for a registration. Claims and end links reference it. It
    -- leaves the registry in no answer and no export, so it names nothing outside.
    id                   BIGSERIAL    PRIMARY KEY,
    -- c = SHA-256("np-warranty-v1" || helmet ID || r), computed by the owner's app; r is
    -- a 256-bit secret kept in the warranty owner's sealed store (REQ-SHDR-10) and never
    -- sent here except in a claim (OI-PRIV-82 brief §10.2 (1)). The registry stores it
    -- as given and cannot open it: the database holds no cryptography, and the
    -- construction is the cryptography reviewer's (OI-EMMC2-02; OI-PRIV-118 (2)). An
    -- owner's signed end names the registration by it (REQ-WARR-13).
    -- warranty_token and serial_number were removed (OI-PRIV-118): either would join a
    -- registration to the fleet, the token directly and the serial through any record
    -- that holds it beside the helmet's history.
    helmet_commitment    BYTEA        NOT NULL UNIQUE CHECK (octet_length(helmet_commitment) = 32),
    -- SHA-256(e) of the transfer secret e the helmet keeps for this registration (brief
    -- §10.2 (2)). A later registration made with the helmet presents e, and the service
    -- passes its digest to np_warranty_transfer(), which marks this one transferred
    -- (REQ-WARR-07). UNIQUE: a digest names at most one registration, so a registration
    -- that reuses the secret it presents is refused.
    transfer_digest      BYTEA        NOT NULL UNIQUE CHECK (octet_length(transfer_digest) = 32),
    device_model         VARCHAR(32)  NOT NULL,
    -- Identity. Removed when the device is transferred (REQ-WARR-07) or the owner ends
    -- the registration (REQ-WARR-08); only such a registration may lack it
    -- (identity_until_released below), and once removed it never comes back
    -- (np_warranty_released_is_final()).
    registered_name      VARCHAR(128),
    registered_email     VARCHAR(254),
    registered_address   TEXT,
    -- The owner's Ed25519 public key (REQ-WARR-13 (a); NP-FW-EMMC-002 §A.4a (2)). An end is
    -- accepted only under it. Part of the identity: required while the identity is, removed
    -- with it by np_warranty_clear_released_identity() and never written back.
    owner_public_key     BYTEA        CHECK (owner_public_key IS NULL OR octet_length(owner_public_key) = 32),
    -- Which period applies (Q1). RESTRICT: removing a market's periods never deletes
    -- registrations, and is refused while any registration names it.
    market               CHAR(2)      NOT NULL REFERENCES warranty_retention_policy(market) ON DELETE RESTRICT,
    registration_date    DATE         NOT NULL DEFAULT CURRENT_DATE,
    -- The original purchase date, from NeurOne's sale record, never typed by the owner (NP-FW-EMMC-002
    -- §A.4a (1); the rulings on OI-PRIV-110 Q3′ and Q3″, 2026-12-10). Required: the warranty period runs
    -- from it (OI-SVC-01 C4), so a registration without one has no expiry. The purchase transaction ID
    -- that proved the registration is not stored.
    purchase_date        DATE         NOT NULL,
    purchase_retailer    VARCHAR(128),
    warranty_tier        VARCHAR(16)  NOT NULL DEFAULT 'STANDARD' CHECK (warranty_tier IN ('STANDARD', 'PREMIUM', 'PRO_ENTRY', 'PRO_FULL')),
    -- Required: the retention date is computed from it (Q1).
    warranty_expires     DATE         NOT NULL,
    -- Opt-in (REQ-WARR-01): the owner is contacted for support only after choosing it.
    -- GDPR Art. 25(2) (data protection by default) and Recital 32 (silence or a
    -- pre-ticked box is not consent). Was DEFAULT TRUE (UC-199, now retired).
    support_contact_ok   BOOLEAN      NOT NULL DEFAULT FALSE,
    -- created_at and updated_at (TIMESTAMPTZ) were removed (REQ-WARR-03):
    -- registration_date already records the day of registration, and no function
    -- needed the time of an edit.
    -- warranty_expires plus the market's period, set by np_warranty_registration_dates().
    retain_until         DATE         NOT NULL,
    -- The day a later registration presented this one's transfer secret (REQ-WARR-07).
    transferred_on       DATE,
    -- The day an erasure request was deferred by a legal hold (REQ-WARR-06 (b)).
    erasure_requested_on DATE,
    -- The day the owner ended the registration (REQ-WARR-08). Final: never cleared or moved.
    ended_on             DATE,
    -- The SHA-256 of the owner's signature on the end the service accepted (REQ-WARR-13 (e)).
    -- An Ed25519 signature is deterministic, so an app resending its queued end after a lost
    -- answer sends the same bytes, and this recognises it once the key has gone with the
    -- identity. It names no one: a digest of a signature over the commitment alone.
    end_receipt          BYTEA        CHECK (end_receipt IS NULL OR octet_length(end_receipt) = 32),
    CONSTRAINT receipt_only_when_ended CHECK (end_receipt IS NULL OR ended_on IS NOT NULL),
    CONSTRAINT identity_until_released CHECK (transferred_on IS NOT NULL OR ended_on IS NOT NULL OR (registered_name IS NOT NULL AND registered_email IS NOT NULL AND owner_public_key IS NOT NULL)),
    -- A registration that was transferred or ended is contacted about nothing (REQ-WARR-07 (a), REQ-WARR-08 (a)).
    CONSTRAINT no_contact_once_released CHECK ((transferred_on IS NULL AND ended_on IS NULL) OR NOT support_contact_ok)
);

-- The safety-notice list (REQ-WARR-09). Contact details of everyone who has registered a
-- helmet, and nothing else: no commitment, model, registration, claim or market, and no
-- date (b). The key is a random UUID, not a sequence, and no column or foreign key reaches
-- a registration (c). It is used only to send one notice to every row (d), and ending,
-- transferring or erasing a registration leaves its row (e). How long a row is kept is
-- counsel's (OI-PRIV-102), so the table carries no retain_until: a date here would be a
-- date tied to the person, which (b) forbids. One row per email address: a person who
-- registers again is not sent each notice twice. Written only by
-- np_warranty_safety_notice_copy(); read only through warranty_safety_notice_broadcast.
CREATE TABLE warranty_safety_notice_contacts (
    contact_key          UUID         PRIMARY KEY DEFAULT gen_random_uuid(),
    contact_name         VARCHAR(128),
    contact_email        VARCHAR(254) NOT NULL UNIQUE,
    contact_address      TEXT
);

CREATE TABLE warranty_claims (
    id                   BIGSERIAL    PRIMARY KEY,
    -- A claim has no retention of its own: it is deleted with its registration (Q2).
    registration_id      BIGINT       NOT NULL REFERENCES warranty_registrations(id) ON DELETE CASCADE,
    -- What failed, as a fixed set (REQ-WARR-02 (a)). Every value names a part or a
    -- function of the product, never an effect on a body: an injury or a symptom is not
    -- a warranty category. Its route is the complaint record that complaint_ref names
    -- (OI-PRIV-86, NP-PMS-001 §3.3). The list itself is a placeholder (UC-229).
    -- claim_description (free text) was removed: it sat beside name, email and address
    -- and would have collected health statements (GDPR Art. 9).
    claim_type           VARCHAR(32)  NOT NULL CHECK (claim_type IN ('HUB_POWER_OR_CHARGING', 'CONNECTIVITY', 'PBM_MODULE', 'INTRANASAL_PROBE', 'EEG_ELECTRODE', 'STIM_ELECTRODE', 'VNS_CLIP', 'AUDIO', 'VISUAL_LENS', 'FIT_SYSTEM', 'FIRMWARE_OR_UPDATE', 'COSMETIC', 'OTHER_FAULT')),
    claim_status         VARCHAR(16)  NOT NULL DEFAULT 'OPEN' CHECK (claim_status IN ('OPEN', 'IN_PROGRESS', 'RESOLVED', 'DENIED')),
    -- Was created_at TIMESTAMPTZ (REQ-WARR-03). A claim needs the day it was opened,
    -- to be tested against warranty_expires; it needs no time of day.
    opened_on            DATE         NOT NULL DEFAULT CURRENT_DATE,
    -- The day the claim reached RESOLVED or DENIED; empty while open. Set by
    -- np_warranty_claim_resolution(), and the start of its notes' period (Q2).
    resolved_on          DATE,
    -- A claim in dispute, or under a duty counsel names (Q3). While set, the claim, its
    -- notes and its registration survive erasure, transfer and expiry.
    legal_hold           BOOLEAN      NOT NULL DEFAULT FALSE,
    -- The key of the complaint record this claim opened (REQ-WARR-11 (a)). Every claim
    -- has one, whatever it is about: the principal's ruling of 2026-12-09 on OI-PRIV-86
    -- (Q2 B) opens a complaint record for every warranty claim, so that the registry
    -- never records which claims concern a body (CLAUDE.md §5.1 rule 2). Random, so it
    -- says nothing about the claim, the owner or the order of claims. The complaint
    -- record lives in its own store under the QMS (NP-PMS-001 §3.2), never here.
    complaint_ref        UUID         NOT NULL DEFAULT gen_random_uuid() UNIQUE
);

-- Free-text notes on a claim, kept apart from identity (REQ-WARR-02 (c), (d)). The
-- table holds no identity field and no registration key: a note reaches a person only
-- through its claim, and only a holder of warranty_claim_notes_access can read it.
-- Kept at all by the principal's ruling (Q5).
CREATE TABLE warranty_claim_notes (
    id                   BIGSERIAL    PRIMARY KEY,
    claim_id             BIGINT       NOT NULL REFERENCES warranty_claims(id) ON DELETE CASCADE,
    note                 TEXT         NOT NULL,
    written_on           DATE         NOT NULL DEFAULT CURRENT_DATE,
    -- The claim's resolution day plus the market's note period; empty while the claim
    -- is open. Set by np_warranty_note_dates().
    retain_until         DATE
);

-- One-time links that end a registration through its registered email (REQ-WARR-14;
-- NP-FW-EMMC-002 §A.4a (2)), for an owner whose key is lost. Only the link's SHA-256 is
-- kept, so a reader of the table cannot follow one. One live link per registration
-- (UNIQUE registration_id), deleted when followed, when the registration is released (ended or
-- transferred) and by the daily job once expired, and with the registration (CASCADE,
-- REQ-WARR-04 (a)). expires_on is a day (REQ-WARR-03): the link works through the end of
-- the day after it was issued, between one and two days (UC-273).
CREATE TABLE warranty_end_links (
    link_digest          BYTEA        PRIMARY KEY CHECK (octet_length(link_digest) = 32),
    registration_id      BIGINT       NOT NULL UNIQUE REFERENCES warranty_registrations(id) ON DELETE CASCADE,
    expires_on           DATE         NOT NULL
);

-- helmet_commitment and transfer_digest are indexed by their UNIQUE constraints.
CREATE INDEX idx_warranty_reg_email    ON warranty_registrations(registered_email);
CREATE INDEX idx_warranty_reg_market   ON warranty_registrations(market);
CREATE INDEX idx_warranty_claims_reg   ON warranty_claims(registration_id);
CREATE INDEX idx_warranty_notes_claim  ON warranty_claim_notes(claim_id);

-- ---------------------------------------------------------------------------
-- Dates (Q1, Q2; REQ-WARR-05)
-- ---------------------------------------------------------------------------

-- A registration's retain_until: warranty_expires plus its market's period, recomputed
-- on every write so that no hand-written value survives.
CREATE FUNCTION np_warranty_registration_dates() RETURNS trigger LANGUAGE plpgsql AS $fn$
DECLARE months INTEGER;
BEGIN
    SELECT p.registration_months_after_expiry INTO months
      FROM warranty_retention_policy p WHERE p.market = NEW.market;
    IF months IS NULL THEN
        RAISE EXCEPTION 'no retention period is set for market %', NEW.market;
    END IF;
    NEW.retain_until := (NEW.warranty_expires + make_interval(months => months))::date;
    RETURN NEW;
END;
$fn$;

CREATE TRIGGER warranty_registration_dates BEFORE INSERT OR UPDATE ON warranty_registrations
    FOR EACH ROW EXECUTE FUNCTION np_warranty_registration_dates();

-- A claim's resolved_on: the day it first reached RESOLVED or DENIED, cleared if reopened.
CREATE FUNCTION np_warranty_claim_resolution() RETURNS trigger LANGUAGE plpgsql AS $fn$
BEGIN
    IF NEW.claim_status IN ('RESOLVED', 'DENIED') THEN
        IF TG_OP = 'UPDATE' AND OLD.claim_status IN ('RESOLVED', 'DENIED') THEN
            NEW.resolved_on := OLD.resolved_on;
        ELSE
            NEW.resolved_on := CURRENT_DATE;
        END IF;
    ELSE
        NEW.resolved_on := NULL;
    END IF;
    RETURN NEW;
END;
$fn$;

CREATE TRIGGER warranty_claim_resolution BEFORE INSERT OR UPDATE ON warranty_claims
    FOR EACH ROW EXECUTE FUNCTION np_warranty_claim_resolution();

-- A note's retain_until, from its claim and its registration's market. SECURITY DEFINER:
-- the notes role writes notes but reads no claim, registration or policy row.
CREATE FUNCTION np_warranty_note_retain_until(p_claim_id BIGINT) RETURNS DATE
    LANGUAGE sql STABLE SECURITY DEFINER SET search_path = public, pg_temp AS $fn$
    SELECT c.resolved_on + p.note_days_after_resolution
      FROM warranty_claims c
      JOIN warranty_registrations r ON r.id = c.registration_id
      JOIN warranty_retention_policy p ON p.market = r.market
     WHERE c.id = p_claim_id;
$fn$;

CREATE FUNCTION np_warranty_note_dates() RETURNS trigger
    LANGUAGE plpgsql SECURITY DEFINER SET search_path = public, pg_temp AS $fn$
BEGIN
    NEW.retain_until := np_warranty_note_retain_until(NEW.claim_id);
    RETURN NEW;
END;
$fn$;

CREATE TRIGGER warranty_note_dates BEFORE INSERT OR UPDATE ON warranty_claim_notes
    FOR EACH ROW EXECUTE FUNCTION np_warranty_note_dates();

-- When a claim resolves or reopens, its notes' dates follow.
CREATE FUNCTION np_warranty_claim_notes_follow() RETURNS trigger LANGUAGE plpgsql AS $fn$
BEGIN
    IF NEW.resolved_on IS DISTINCT FROM OLD.resolved_on THEN
        UPDATE warranty_claim_notes SET retain_until = NULL WHERE claim_id = NEW.id;
    END IF;
    RETURN NULL;
END;
$fn$;

CREATE TRIGGER warranty_claim_notes_follow AFTER UPDATE ON warranty_claims
    FOR EACH ROW EXECUTE FUNCTION np_warranty_claim_notes_follow();

-- When counsel changes a market's periods, every date in that market is recomputed
-- (the BEFORE triggers above do the arithmetic; these updates only touch the rows).
CREATE FUNCTION np_warranty_policy_follow() RETURNS trigger LANGUAGE plpgsql AS $fn$
BEGIN
    UPDATE warranty_registrations SET retain_until = NULL WHERE market = NEW.market;
    UPDATE warranty_claim_notes n SET retain_until = NULL
      FROM warranty_claims c JOIN warranty_registrations r ON r.id = c.registration_id
     WHERE n.claim_id = c.id AND r.market = NEW.market;
    RETURN NULL;
END;
$fn$;

CREATE TRIGGER warranty_policy_follow AFTER UPDATE ON warranty_retention_policy
    FOR EACH ROW EXECUTE FUNCTION np_warranty_policy_follow();

-- A period changed keeps no source unless its source changes with it (REQ-WARR-05 (f)):
-- the old citation explains the old figure, not the new one. Changing a period also needs
-- a new confirmation day, because a figure counsel has not confirmed has no one behind it.
CREATE FUNCTION np_warranty_policy_source() RETURNS trigger LANGUAGE plpgsql AS $fn$
BEGIN
    IF NEW.registration_months_after_expiry IS DISTINCT FROM OLD.registration_months_after_expiry
       AND NEW.registration_period_source IS NOT DISTINCT FROM OLD.registration_period_source THEN
        RAISE EXCEPTION 'market %: the registration period changed without a new source', NEW.market;
    END IF;
    IF NEW.note_days_after_resolution IS DISTINCT FROM OLD.note_days_after_resolution
       AND NEW.note_period_source IS NOT DISTINCT FROM OLD.note_period_source THEN
        RAISE EXCEPTION 'market %: the note period changed without a new source', NEW.market;
    END IF;
    IF (NEW.registration_months_after_expiry, NEW.note_days_after_resolution)
         IS DISTINCT FROM (OLD.registration_months_after_expiry, OLD.note_days_after_resolution)
       AND NEW.confirmed_on IS NOT DISTINCT FROM OLD.confirmed_on THEN
        RAISE EXCEPTION 'market %: a period changed without a new confirmation day', NEW.market;
    END IF;
    RETURN NEW;
END;
$fn$;

CREATE TRIGGER warranty_policy_source BEFORE UPDATE ON warranty_retention_policy
    FOR EACH ROW EXECUTE FUNCTION np_warranty_policy_source();

-- ---------------------------------------------------------------------------
-- Transfer (Q4; REQ-WARR-07) and ending a registration (OI-PRIV-101; REQ-WARR-08)
-- ---------------------------------------------------------------------------

-- Remove the identity of every transferred or ended registration that has no claim under hold.
-- The owner's public key is part of the identity (REQ-WARR-13 (b)). A released registration
-- can be ended by no link, so its links go whether or not a claim is held (REQ-WARR-14).
CREATE FUNCTION np_warranty_clear_released_identity() RETURNS void LANGUAGE sql AS $fn$
    UPDATE warranty_registrations r
       SET registered_name = NULL, registered_email = NULL, registered_address = NULL, owner_public_key = NULL
     WHERE (r.transferred_on IS NOT NULL OR r.ended_on IS NOT NULL)
       AND (r.registered_name IS NOT NULL OR r.registered_email IS NOT NULL OR r.registered_address IS NOT NULL
            OR r.owner_public_key IS NOT NULL)
       AND NOT EXISTS (SELECT 1 FROM warranty_claims c WHERE c.registration_id = r.id AND c.legal_hold);
    DELETE FROM warranty_end_links l
     USING warranty_registrations r
     WHERE r.id = l.registration_id
       AND (r.transferred_on IS NOT NULL OR r.ended_on IS NOT NULL);
$fn$;

-- A registration that presents the helmet's previous transfer secret is a transfer
-- (REQ-WARR-07 (a); OI-PRIV-118). The service verifies nothing here: it passes the
-- SHA-256 of the secret the new registration presented, in the transaction that inserts
-- the new registration, and the registration whose transfer_digest it is (if it is not
-- already transferred) is marked, its contact turned off, and its identity removed unless
-- a claim of it is held. The registry learns that the two registrations are for one
-- helmet and nothing about which helmet. Returns whether a registration was marked: a
-- secret that names none (its registration already erased or expired) marks nothing,
-- and a factory reset that lost the secret leaves the earlier registration until its own
-- date (brief §10.2 (2)). Every other registration is untouched.
CREATE FUNCTION np_warranty_transfer(p_prior_digest BYTEA) RETURNS BOOLEAN LANGUAGE plpgsql AS $fn$
DECLARE marked BOOLEAN;
BEGIN
    UPDATE warranty_registrations
       SET transferred_on = CURRENT_DATE, support_contact_ok = FALSE
     WHERE transfer_digest = p_prior_digest
       AND transferred_on IS NULL;
    marked := FOUND;
    PERFORM np_warranty_clear_released_identity();
    RETURN marked;
END;
$fn$;

-- An ended registration stays ended, and an identity once removed does not come back
-- (REQ-WARR-08 (a), (c)): the end is what makes the helmet's SHDR the helmet's history
-- rather than the owner's, so an edit that undid it would re-identify that history.
CREATE FUNCTION np_warranty_released_is_final() RETURNS trigger LANGUAGE plpgsql AS $fn$
BEGIN
    IF OLD.ended_on IS NOT NULL AND NEW.ended_on IS DISTINCT FROM OLD.ended_on THEN
        RAISE EXCEPTION 'an ended registration cannot be reopened or re-dated';
    END IF;
    IF (OLD.transferred_on IS NOT NULL OR OLD.ended_on IS NOT NULL)
       AND ((OLD.registered_name IS NULL AND NEW.registered_name IS NOT NULL)
         OR (OLD.registered_email IS NULL AND NEW.registered_email IS NOT NULL)
         OR (OLD.registered_address IS NULL AND NEW.registered_address IS NOT NULL)
         OR (OLD.owner_public_key IS NULL AND NEW.owner_public_key IS NOT NULL)) THEN
        RAISE EXCEPTION 'the identity of a transferred or ended registration cannot be written back';
    END IF;
    IF OLD.end_receipt IS NOT NULL AND NEW.end_receipt IS DISTINCT FROM OLD.end_receipt THEN
        RAISE EXCEPTION 'an end receipt cannot be changed';
    END IF;
    RETURN NEW;
END;
$fn$;

CREATE TRIGGER warranty_released_is_final BEFORE UPDATE ON warranty_registrations
    FOR EACH ROW EXECUTE FUNCTION np_warranty_released_is_final();

-- The owner ends a registration (REQ-WARR-08). In one transaction: the registration is
-- marked ended, its contact turned off and its name, email and address removed, unless a
-- claim of it is under legal hold, in which case the removal waits for the job once the
-- hold ends (b). Returns 'ended' or 'held'. Claims, dates and the commitment stay (c),
-- and the registry touches no SHDR (d). Ending a registration already ended changes
-- nothing. A commitment that names no registration is refused rather than reported as
-- ended.
CREATE FUNCTION np_warranty_end(p_commitment BYTEA) RETURNS TEXT LANGUAGE plpgsql AS $fn$
DECLARE rid BIGINT;
BEGIN
    UPDATE warranty_registrations
       SET ended_on = COALESCE(ended_on, CURRENT_DATE), support_contact_ok = FALSE
     WHERE helmet_commitment = p_commitment
    RETURNING id INTO rid;
    IF rid IS NULL THEN
        RAISE EXCEPTION 'no registration holds this commitment';
    END IF;
    PERFORM np_warranty_clear_released_identity();
    IF EXISTS (SELECT 1 FROM warranty_claims WHERE registration_id = rid AND legal_hold) THEN
        RETURN 'held';
    END IF;
    RETURN 'ended';
END;
$fn$;

-- The owner's signed end (REQ-WARR-13 (c), (e)). The service has verified the signature
-- under the registration's owner_public_key (Ed25519 in common/npps-core, CLAUDE.md §22:
-- the database holds no cryptography) and passes its SHA-256. The end is recorded with
-- its receipt, then made by np_warranty_end(). Returns 'ended' or 'held'.
CREATE FUNCTION np_warranty_end_signed(p_commitment BYTEA, p_receipt BYTEA) RETURNS TEXT LANGUAGE plpgsql AS $fn$
DECLARE outcome TEXT;
BEGIN
    UPDATE warranty_registrations
       SET ended_on = COALESCE(ended_on, CURRENT_DATE), support_contact_ok = FALSE,
           end_receipt = COALESCE(end_receipt, p_receipt)
     WHERE helmet_commitment = p_commitment;
    outcome := np_warranty_end(p_commitment);
    RETURN outcome;
END;
$fn$;

-- An end link is issued (REQ-WARR-14 (b)): the registration p_registration must be live
-- (neither ended nor transferred) and hold no unexpired link. An expired link is replaced.
-- Returns FALSE, and stores nothing, when a link is still live or the registration is
-- not, so one registration is sent at most one link per expiry window.
CREATE FUNCTION np_warranty_end_link_put(p_registration BIGINT, p_digest BYTEA) RETURNS BOOLEAN LANGUAGE plpgsql AS $fn$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM warranty_registrations
                    WHERE id = p_registration AND ended_on IS NULL AND transferred_on IS NULL) THEN
        RETURN FALSE;
    END IF;
    DELETE FROM warranty_end_links WHERE registration_id = p_registration AND expires_on < CURRENT_DATE;
    INSERT INTO warranty_end_links (link_digest, registration_id, expires_on)
    VALUES (p_digest, p_registration, CURRENT_DATE + 1)
    ON CONFLICT (registration_id) DO NOTHING;
    RETURN FOUND;
END;
$fn$;

-- The registrations a recovery request for p_email may be sent a link for: live, with
-- that registered email, and no unexpired link (REQ-WARR-14 (b)). The service sends one
-- link per row, to that email only. The mail names the model, never a serial, which the
-- registry does not hold (OI-PRIV-118).
CREATE FUNCTION np_warranty_end_link_candidates(p_email TEXT)
    RETURNS TABLE (registration_id BIGINT, device_model VARCHAR) LANGUAGE sql STABLE AS $fn$
    SELECT r.id, r.device_model
      FROM warranty_registrations r
     WHERE lower(btrim(r.registered_email)) = lower(btrim(p_email))
       AND r.ended_on IS NULL AND r.transferred_on IS NULL
       AND NOT EXISTS (SELECT 1 FROM warranty_end_links l
                        WHERE l.registration_id = r.id AND l.expires_on >= CURRENT_DATE);
$fn$;

-- A link is followed (REQ-WARR-14 (d)): an unexpired link ends its registration and is
-- deleted, in one transaction. Returns 'ended' or 'held', or NULL for a link that is
-- unknown, used or expired, which the service answers alike.
CREATE FUNCTION np_warranty_end_link_follow(p_digest BYTEA) RETURNS TEXT LANGUAGE plpgsql AS $fn$
DECLARE rid BIGINT;
DECLARE c BYTEA;
BEGIN
    DELETE FROM warranty_end_links WHERE link_digest = p_digest AND expires_on >= CURRENT_DATE
    RETURNING registration_id INTO rid;
    IF rid IS NULL THEN
        RETURN NULL;
    END IF;
    SELECT helmet_commitment INTO c FROM warranty_registrations WHERE id = rid;
    RETURN np_warranty_end(c);
END;
$fn$;

-- np_warranty_live_tokens() (REQ-WARR-16) was removed with the token (OI-PRIV-118): the
-- registry holds no token, so it has none to publish (a blind-signed credential replaces
-- it, OI-PRIV-122).

-- ---------------------------------------------------------------------------
-- The safety-notice list (OI-PRIV-101; REQ-WARR-09)
-- ---------------------------------------------------------------------------

-- A registration's contact details join the list when it is made (a). SECURITY DEFINER:
-- whoever writes registrations needs no grant on the list. A person already on it (the
-- same email) has their name and address brought up to date rather than a second row.
CREATE FUNCTION np_warranty_safety_notice_copy() RETURNS trigger
    LANGUAGE plpgsql SECURITY DEFINER SET search_path = public, pg_temp AS $fn$
BEGIN
    INSERT INTO warranty_safety_notice_contacts (contact_name, contact_email, contact_address)
    VALUES (NEW.registered_name, lower(btrim(NEW.registered_email)), NEW.registered_address)
    ON CONFLICT (contact_email) DO UPDATE
        SET contact_name = EXCLUDED.contact_name, contact_address = EXCLUDED.contact_address;
    RETURN NULL;
END;
$fn$;

CREATE TRIGGER warranty_safety_notice_copy AFTER INSERT ON warranty_registrations
    FOR EACH ROW EXECUTE FUNCTION np_warranty_safety_notice_copy();

-- A row is written in the registration's own transaction and appended after the rows
-- before it, so until it is rewritten its system column xmin equals the registration's
-- and its physical place follows the order of registration (c). The daily job therefore
-- rewrites the whole list in random order, under new random keys, in its own transaction:
-- afterwards no row shares a transaction with any registration and the physical order is
-- random. The tie lasts at most until the next run, and the registration itself records
-- only the day it was made (REQ-WARR-03). The old row versions stay on disk until VACUUM,
-- which a function cannot run; the job's caller runs it after the job.
CREATE FUNCTION np_warranty_safety_notice_shuffle() RETURNS void
    LANGUAGE plpgsql SECURITY DEFINER SET search_path = public, pg_temp AS $fn$
DECLARE everyone warranty_safety_notice_contacts[];
BEGIN
    SELECT coalesce(array_agg(c ORDER BY random()), '{}') INTO everyone FROM warranty_safety_notice_contacts c;
    DELETE FROM warranty_safety_notice_contacts;
    INSERT INTO warranty_safety_notice_contacts (contact_name, contact_email, contact_address)
    SELECT u.contact_name, u.contact_email, u.contact_address
      FROM unnest(everyone) WITH ORDINALITY AS u(contact_key, contact_name, contact_email, contact_address, n)
     ORDER BY u.n;
END;
$fn$;

-- ---------------------------------------------------------------------------
-- Erasure (Q3; REQ-WARR-06) and the deletion job (Q1, Q2; REQ-WARR-05)
-- ---------------------------------------------------------------------------

-- An owner's erasure request. Deletes every claim not under hold (its notes go with
-- it). With no held claim left, deletes the registration and returns 'erased';
-- otherwise keeps the registration, turns contact off, records the request and
-- returns 'held', and np_warranty_expire() finishes the erasure once the hold ends.
CREATE FUNCTION np_warranty_erase(p_commitment BYTEA) RETURNS TEXT LANGUAGE plpgsql AS $fn$
DECLARE rid BIGINT;
BEGIN
    SELECT id INTO rid FROM warranty_registrations WHERE helmet_commitment = p_commitment;
    DELETE FROM warranty_claims WHERE registration_id = rid AND NOT legal_hold;
    IF EXISTS (SELECT 1 FROM warranty_claims WHERE registration_id = rid AND legal_hold) THEN
        UPDATE warranty_registrations
           SET erasure_requested_on = COALESCE(erasure_requested_on, CURRENT_DATE),
               support_contact_ok = FALSE
         WHERE id = rid;
        RETURN 'held';
    END IF;
    DELETE FROM warranty_registrations WHERE id = rid;
    RETURN 'erased';
END;
$fn$;

-- The daily deletion job.
CREATE FUNCTION np_warranty_expire() RETURNS void LANGUAGE plpgsql AS $fn$
DECLARE t BYTEA;
BEGIN
    -- Deferred erasures whose hold has ended.
    FOR t IN SELECT helmet_commitment FROM warranty_registrations WHERE erasure_requested_on IS NOT NULL LOOP
        PERFORM np_warranty_erase(t);
    END LOOP;
    -- Notes past their date, unless their claim is held.
    DELETE FROM warranty_claim_notes n
     WHERE n.retain_until < CURRENT_DATE
       AND NOT EXISTS (SELECT 1 FROM warranty_claims c WHERE c.id = n.claim_id AND c.legal_hold);
    -- Registrations past their date with no open and no held claim; claims and notes cascade.
    DELETE FROM warranty_registrations r
     WHERE r.retain_until < CURRENT_DATE
       AND NOT EXISTS (SELECT 1 FROM warranty_claims c
                        WHERE c.registration_id = r.id
                          AND (c.legal_hold OR c.claim_status IN ('OPEN', 'IN_PROGRESS')));
    -- End links past their day (REQ-WARR-14 (e)).
    DELETE FROM warranty_end_links WHERE expires_on < CURRENT_DATE;
    -- Transferred and ended registrations whose hold has ended.
    PERFORM np_warranty_clear_released_identity();
    -- The safety-notice list, rewritten so that nothing ties a row to a registration (REQ-WARR-09 (c)).
    PERFORM np_warranty_safety_notice_shuffle();
END;
$fn$;

-- Withdrawing a misfiled note (REQ-WARR-11 (b); OI-PRIV-86 Q3 D). A note that says
-- something happened to someone's body belongs in the complaint record, not here
-- (NP-PMS-001 §3.3). The caller copies it there first, then withdraws it: the note is
-- deleted and the claim's complaint_ref is returned, naming the record that now holds
-- it. Nothing in the registry records that a note was withdrawn or why: the reason is
-- written in the complaint record, because a reason kept beside a claim would say which
-- claims concern a body (CLAUDE.md §5.1 rule 2). Refused while the claim is under legal
-- hold, which keeps every note of it (REQ-WARR-06 (b)); the complaint record says so,
-- and the note is withdrawn when the hold ends. SECURITY DEFINER: the notes role may
-- not delete, and the correction role is granted this function and nothing else.
CREATE FUNCTION np_warranty_note_withdraw(p_note_id BIGINT) RETURNS UUID
    LANGUAGE plpgsql SECURITY DEFINER SET search_path = public, pg_temp AS $fn$
DECLARE ref UUID;
BEGIN
    SELECT c.complaint_ref INTO ref
      FROM warranty_claim_notes n JOIN warranty_claims c ON c.id = n.claim_id
     WHERE n.id = p_note_id AND NOT c.legal_hold;
    IF ref IS NULL THEN
        RAISE EXCEPTION 'note % does not exist or its claim is under legal hold', p_note_id;
    END IF;
    DELETE FROM warranty_claim_notes WHERE id = p_note_id;
    RETURN ref;
END;
$fn$;

REVOKE ALL ON FUNCTION np_warranty_erase(BYTEA) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_transfer(BYTEA) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_end(BYTEA) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_end_signed(BYTEA, BYTEA) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_end_link_put(BIGINT, BYTEA) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_end_link_candidates(TEXT) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_end_link_follow(BYTEA) FROM PUBLIC;
REVOKE ALL ON warranty_end_links FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_safety_notice_shuffle() FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_expire() FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_note_retain_until(BIGINT) FROM PUBLIC;
REVOKE ALL ON FUNCTION np_warranty_note_withdraw(BIGINT) FROM PUBLIC;

-- The notes table's own access role (REQ-WARR-02 (d)). No other role is granted on the
-- notes table, and this role is granted on nothing but the notes table and its sequence,
-- so a support role that reads registrations and claims does not read notes. Created
-- only if absent: a role is cluster-wide, and the live tests load the schema more than
-- once in one cluster.
DO $role$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'warranty_claim_notes_access') THEN
        CREATE ROLE warranty_claim_notes_access NOLOGIN;
    END IF;
END
$role$;
REVOKE ALL ON warranty_claim_notes FROM PUBLIC;
GRANT SELECT, INSERT ON warranty_claim_notes TO warranty_claim_notes_access;
GRANT USAGE ON SEQUENCE warranty_claim_notes_id_seq TO warranty_claim_notes_access;

-- The safety-notice list's own reader (REQ-WARR-09 (d)): the service that broadcasts a
-- recall or field safety notice reads the whole list and nothing else. No role is granted
-- to write it; only the SECURITY DEFINER functions above do. Created only if absent, as
-- above.
DO $role$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'warranty_safety_notice_broadcast') THEN
        CREATE ROLE warranty_safety_notice_broadcast NOLOGIN;
    END IF;
END
$role$;
REVOKE ALL ON warranty_safety_notice_contacts FROM PUBLIC;
GRANT SELECT ON warranty_safety_notice_contacts TO warranty_safety_notice_broadcast;

-- The correction role (REQ-WARR-11 (b)): it may withdraw a note and do nothing else. It
-- is not the notes role, so the support staff who write notes cannot delete them, and
-- the schema grants it to no one; who holds it (Quality, at the sample review of
-- NP-PMS-001 §9) is an operational decision.
DO $role$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'warranty_claim_notes_correction') THEN
        CREATE ROLE warranty_claim_notes_correction NOLOGIN;
    END IF;
END
$role$;
GRANT EXECUTE ON FUNCTION np_warranty_note_withdraw(BIGINT) TO warranty_claim_notes_correction;
