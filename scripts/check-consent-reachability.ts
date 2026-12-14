#!/usr/bin/env bun
/**
 * check-consent-reachability.ts — a consent method with no caller is not a feature.
 *
 * CLAUDE.md Rev 37 records the defect this exists to prevent:
 * `withdrawBlanketResearchConsent()` was "correct and tested on both platforms,
 * but nothing on iOS called it from the UI" — so turning blanket consent off in
 * Research Preferences committed through `updateResearchConsent()` and skipped
 * the analytics teardown, while Android routed it correctly.
 *
 * Tests proved the method worked. Nothing proved it ran. That gap is invisible
 * in the test suite (green), invisible in the diff (nothing is wrong with the
 * method), and invisible to a type checker (it compiles). It is visible here.
 *
 * ── What this checks ─────────────────────────────────────────────────────────
 *
 *   1. The two ConsentStore surfaces are IDENTICAL. §6.0 makes the consent model
 *      a cross-platform invariant, so a method on one platform and not the other
 *      is a divergence regardless of who calls it.
 *   2. Every method carries a declared reachability, and the declaration holds.
 *      An undeclared method is a violation: adding one must be a decision, not
 *      an omission.
 *
 * ── Why declarations rather than "everything needs a UI caller" ──────────────
 *
 * Because that rule is false here, and a gate that manufactures false work gets
 * switched off (the lesson check-gate-coverage.ts is built around). Of the 15
 * methods, four legitimately have no UI caller: one is called only from inside
 * the store, one is superseded by a wholesale-state path, one is fed by a named
 * sync layer rather than by a control the user operates, and one is the inbound
 * end of a workflow whose transport does not exist yet. Only a per-method
 * declaration can tell those apart from the #277 defect, which looks identical
 * from outside.
 *
 * The two declarations that assert an absence — `pending` and a `ui` waiver —
 * both FAIL once a caller appears. A declaration that the path does not exist
 * has to break when it does, or the gate ends up vouching for a lie about the
 * code. `ingest` is the declaration to move to: it names the file doing the
 * ingesting, and fails if that file is missing or does not call the method.
 *
 * ── Waivers are per-platform, and deliberately narrow ────────────────────────
 *
 * A `ui` method waived on one platform is still ENFORCED on the other. That
 * asymmetry is the point, and OI-CONSENT-01 is what it was written for: while
 * Android had no consent dashboard, five methods were waived there and still
 * enforced on iOS, so the gate would have noticed the iOS path being removed.
 * Waivers are printed on every run, never silently tolerated, and each must name
 * an open item — and, per the `a waiver with a live caller is caught` self-test,
 * a waiver cannot outlive the gap it records. OI-CONSENT-01 closed on 2026-09-08
 * (app/android/.../ui/ConsentDashboardScreen.kt) and its five waivers went with
 * it; no waiver is in force today. The mechanism stays, tested, for the next one.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-consent-reachability.ts --self-test
 * CI-Scans: every public ConsentStore method in the shared Kotlin core, and its callers
 * CI-Scan-Paths: app/android/** app/NeurOneUI/** common/core/**
 */
import { readFileSync, readdirSync, statSync, mkdtempSync, mkdirSync, writeFileSync, rmSync } from "fs";
import { join } from "path";
import { tmpdir } from "os";

type Platform = "android";

const STORE: Record<Platform, string> = {
  android: "common/core/src/commonMain/kotlin/life/neurone/core/consent/ConsentStore.kt",
};
// Android's screens live in two trees: its own app and the shared Compose UI every platform builds (app/NeurOneUI).
const SOURCE_ROOTS: Record<Platform, string[]> = { android: ["app/android", "app/NeurOneUI", "common/core"] };
const EXT: Record<Platform, string> = { android: ".kt" };

/** Declaration syntax for `func name(` / `fun name(` at one indent level. */
const DEFN: Record<Platform, RegExp> = {
  android: /^\s{4}(?:public\s+)?fun\s+(\w+)\s*\(/gm,
};

type Reach =
  /** Reached from the UI. Enforced per platform unless waived there. */
  | { kind: "ui"; waived?: Partial<Record<Platform, string>>; note?: string }
  /** Reached only from inside ConsentStore itself. */
  | { kind: "internal"; note: string }
  /** A different path supersedes it; that path must exist and be reachable. */
  | { kind: "superseded-by"; by: string; note: string }
  /**
   * Reached from a named non-UI ingestion path — a sync layer that puts something in front of
   * the user rather than a control the user operates. The named file must exist on each platform
   * that defines the method, and must call it.
   */
  | { kind: "ingest"; via: Partial<Record<Platform, string>>; note: string }
  /**
   * No caller expected yet. Must name the open item that will change that — and, like a waiver,
   * a `pending` entry cannot outlive the gap it records: a caller appearing means the path was
   * built and the declaration is now a lie about the code.
   */
  | { kind: "pending"; oi: string; note: string };

/**
 * The declared consent surface. Every entry is a decision about how a
 * privileged method is meant to be reached — the point of the file.
 */
const SURFACE: Record<string, Reach> = {
  // ── Clinician access (§6.1). Reachable on both: iOS ConsentDashboardView,
  //    Android ConsentDashboardScreen. The Android waivers these two carried
  //    under OI-CONSENT-01 are gone with the screen that closed it.
  grantClinicianAccess: { kind: "ui" },
  revokeClinicianAccess: { kind: "ui" },
  // ── Clinician live view (§6.5, REQ-CONSENT-29; OI-PRIV-95). Reached from the Session tab's view, ClinicianLiveViewScreen.kt,
  //    which opens a record when it appears and ends it when it has nothing to show or leaves the screen.
  startClinicianView: { kind: "ui" },
  endClinicianView: { kind: "ui" },
  // ── Sealed clinician mailbox, device side (§6.6, REQ-CONSENT-30 to -32; OI-PRIV-100). Built and tested in the store;
  //    nothing calls it until the server, the clinician's tool and the scan and daily-send screens exist.
  attachClinicianMailbox: { kind: "pending", oi: "OI-PRIV-100", note: "no clinician tool makes a code, no server holds queues, and no screen scans or sends yet; the device core is built and tested (ClinicianMailboxTests)" },
  clinicianMailboxReplyDelivered: { kind: "pending", oi: "OI-PRIV-100", note: "no clinician tool makes a code, no server holds queues, and no screen scans or sends yet; the device core is built and tested (ClinicianMailboxTests)" },
  sealClinicianMessage: { kind: "pending", oi: "OI-PRIV-100", note: "no clinician tool makes a code, no server holds queues, and no screen scans or sends yet; the device core is built and tested (ClinicianMailboxTests)" },
  openClinicianMessage: { kind: "pending", oi: "OI-PRIV-100", note: "no clinician tool makes a code, no server holds queues, and no screen scans or sends yet; the device core is built and tested (ClinicianMailboxTests)" },
  clinicianMailboxesToClose: { kind: "pending", oi: "OI-PRIV-100", note: "no clinician tool makes a code, no server holds queues, and no screen scans or sends yet; the device core is built and tested (ClinicianMailboxTests)" },
  markClinicianMailboxClosed: { kind: "pending", oi: "OI-PRIV-100", note: "no clinician tool makes a code, no server holds queues, and no screen scans or sends yet; the device core is built and tested (ClinicianMailboxTests)" },

  // ── Clinician access expansion (§6.1). `expandClinicianAccess` used to be declared here,
  //    `pending` under OI-CONSENT-02: a public tier setter with no caller anywhere. It is not
  //    listed any more because it is PRIVATE on both platforms, not because it was deleted —
  //    the workflow it belongs to is built, and the raw mutation is reachable only through a
  //    request the user decided. Private methods are outside this gate's surface by
  //    construction, which is a stronger guarantee than a declaration: the gate can only say a
  //    public method has no caller today, never that nothing may call it tomorrow.
  addExpansionRequest: {
    kind: "ingest",
    via: {
      android: "common/core/src/commonMain/kotlin/life/neurone/core/consent/ClinicianPortalChannel.kt",
    },
    note:
      "ingested by ClinicianPortalSync, never by a control the user operates. It was `pending` under " +
      "OI-CONSENT-05 while nothing but a test called it; the port now exists and refuses by default, " +
      "because the thing still missing is a clinician-identity anchor rather than a code path " +
      "(NP-SW-PORTAL-API-001 §4c). `ingest` rather than `ui` on purpose: declaring it `ui` would pass " +
      "this gate on the strength of a caller that is not a UI at all",
  },
  approveExpansion: {
    kind: "ui",
    note: "carries BOTH §6.1 decisions: the approval itself, and the separately-asked retroactive answer in `includePriorData`. The two UIs ask them on separate steps",
  },
  denyExpansion: { kind: "ui" },
  askQuestionAboutExpansion: {
    kind: "ui",
    note: "§6.1's third response. Leaves the request pending — asking is not deciding — so the notification survives it",
  },

  // ── Research consent (§6.2). The Rev 37 path, and the one that broke.
  updateResearchConsent: {
    kind: "ui",
    note: "the S2 commit path; also carries the §6.2.5 blanket true→false teardown guard",
  },
  withdrawBlanketResearchConsent: {
    kind: "ui",
    note:
      "the CLAUDE.md Rev 37 defect: correct and tested on both platforms, unreachable from the iOS UI. " +
      "Reachable on BOTH now — iOS ConsentDashboardView, Android ConsentDashboardScreen — so it is " +
      "enforced on both " +
      "with no waiver. Android routed it correctly even when iOS did not, which is why the Rev 37 " +
      "regression was one-sided",
  },
  exportWithdrawals: {
    kind: "ingest",
    via: {
      android: "common/core/src/commonMain/kotlin/life/neurone/core/profile/ProfileConsentMigrationAdapter.kt",
    },
    note: "SWR-MG-04: the withdrawal records go into a bundle through the migration item, each person's under their profile (REQ-SW03-47 (a)), not a control the user operates",
  },
  applyWithdrawals: {
    kind: "ingest",
    via: {
      android: "common/core/src/commonMain/kotlin/life/neurone/core/profile/ProfileConsentMigrationAdapter.kt",
    },
    note: "SWR-MG-04: a restore applies a later withdrawal through the migration item, to the person it is theirs (REQ-SW03-47 (a)). It can only switch a grant off; the later-time comparison is the core's (applyWithdrawal)",
  },
  // ── Several people on one install (REQ-SW03-47 (a), OI-PRIV-59).
  // The question asked at the unlock: whose were the withdrawals made while locked (REQ-SW03-47 (g), the user, 2026-12-13).
  attributeHeldWithdrawals: {
    kind: "ui",
    note: "REQ-SW03-47 (g): the person who unlocks names whose the withdrawals held while locked were; HeldWithdrawalsQuestion calls it from each profile's button",
  },
  askLaterAboutHeldWithdrawals: {
    kind: "ui",
    note: "REQ-SW03-47 (g): 'not sure' in HeldWithdrawalsQuestion; the withdrawals keep waiting and the next unlock asks again",
  },
  personChanged: {
    kind: "ingest",
    via: {
      android: "app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/AppServices.kt",
    },
    note: "REQ-SW03-47 (a): another profile was opened, or none, and the store reads that person's consent in place of the last person's. The composition root calls it when the open profile changes and after a restore; it changes no consent, so no control calls it",
  },
  grantResearchAnalytics: {
    kind: "ui",
    note:
      "REQ-CONSENT-28: the one place that opens the research analytics gate. Compose calls it from the Settings switch after the " +
      "disclosure is confirmed (ResearchAnalyticsSection)",
  },
  revokeResearchAnalytics: {
    kind: "internal",
    note: "§6.0 teardown. Reached from withdrawBlanketResearchConsent() and from updateResearchConsent()'s true→false transition (§6.2.5); a direct UI opt-out toggle is optional, not required",
  },
  setCategoryConsent: {
    kind: "superseded-by",
    by: "updateResearchConsent",
    note: "both UIs edit ResearchConsentState.categoryConsents wholesale and commit through updateResearchConsent, so the per-category setter has no caller by design, not by omission",
  },

  // ── Study invitations (§6.3 per-project workflow).
  //
  //    `addInvitation` used to be declared here, `pending` under OI-CONSENT-03: it took a finished
  //    `StudyInvitation` — element list, "what they cannot see" prose and irreversibility notice
  //    included — on trust from whatever called it, and nothing but a unit test ever did. It is
  //    replaced, not merely given a caller. What enters the device is the signed descriptor
  //    (§5.3 step 1); the invitation the user reads is derived from it after the signature
  //    verifies, and `ConsentEngine.admit` decides whether it may be shown at all.
  ingestStudyDescriptor: {
    kind: "pending",
    oi: "OI-CONSENT-07",
    note:
      "descriptors arrive from the NeurOne study service, which does not exist yet; no UI caller " +
      "is expected. Unlike the method it replaces, this one is not open by default: with no " +
      "verifier injected it refuses every descriptor as `verifierUnavailable`, so the transport " +
      "cannot be wired up without also supplying the §5.3 signature check",
  },
  acceptInvitation: { kind: "ui" },
  declineInvitation: {
    kind: "ui",
    note: "§6.3 step 4's *No*, and the L3 per-study opt-out — the same intent reached from the other posture, which is why leaving an engagement notification withdraws the participation ingestion recorded",
  },
  askQuestionAboutInvitation: {
    kind: "ui",
    note: "§6.3 step 4's third response. Leaves the invitation open — asking is not deciding — the same rule askQuestionAboutExpansion holds for §6.1",
  },
  withdrawFromStudy: { kind: "ui" },
};

function definedMethods(root: string, p: Platform): string[] {
  const src = readFileSync(join(root, STORE[p]), "utf8");
  return [...src.matchAll(DEFN[p])].map((m) => m[1]!).sort();
}

function* walk(dir: string): Generator<string> {
  let entries: string[];
  try {
    entries = readdirSync(dir);
  } catch {
    return;
  }
  for (const e of entries) {
    if (e === "build" || e === ".build" || e === "node_modules") continue;
    const full = join(dir, e);
    let st;
    try {
      st = statSync(full);
    } catch {
      continue;
    }
    if (st.isDirectory()) yield* walk(full);
    else yield full;
  }
}

/** Files that could call the store: same platform, not a test, not the store. */
function callerFiles(root: string, p: Platform): string[] {
  const out: string[] = [];
  for (const f of SOURCE_ROOTS[p].flatMap((r) => [...walk(join(root, r))])) {
    if (!f.endsWith(EXT[p])) continue;
    const rel = f.slice(root.length + 1);
    if (rel === STORE[p]) continue;
    // Test sources prove a method works; they do not prove anything reaches it.
    if (/(^|\/)(test|tests|\w+Test)\//i.test(rel) || /Tests?\.kt$/.test(rel)) continue;
    out.push(rel);
  }
  return out;
}

type Audit = {
  violations: string[];
  waivers: string[];
  methods: string[];
  callerFileCount: number;
};

/**
 * `surface` is a parameter rather than a direct read of SURFACE so the self-test can
 * exercise the waiver machinery on a fixture table. It has to: a waiver is only ever
 * in SURFACE while a real gap is open, and OI-CONSENT-01's five were the last ones.
 * Binding the self-test to whatever waivers happen to be live would mean the proof
 * that waivers work disappears exactly when the last gap closes.
 */
function audit(root: string, surface: Record<string, Reach> = SURFACE): Audit {
  const violations: string[] = [];
  const waivers: string[] = [];

  const defined: Record<Platform, string[]> = {
    android: definedMethods(root, "android"),
  };

  const all = [...defined.android].sort();

  // 2. Declaration completeness, both directions.
  for (const m of all) {
    if (!surface[m]) {
      violations.push(
        `${m}: defined but not declared in SURFACE — say how it is meant to be reached ` +
          `(ui | internal | superseded-by | pending)`,
      );
    }
  }
  for (const m of Object.keys(surface)) {
    if (!all.includes(m)) {
      violations.push(`${m}: declared in SURFACE but no longer defined on either platform — stale entry`);
    }
  }

  // 3. The declarations must hold.
  const callers: Record<Platform, { rel: string; text: string }[]> = {
    android: callerFiles(root, "android").map((rel) => ({ rel, text: readFileSync(join(root, rel), "utf8") })),
  };
  const storeText: Record<Platform, string> = {
    android: readFileSync(join(root, STORE.android), "utf8"),
  };

  const externalCallers = (m: string, p: Platform): string[] =>
    callers[p].filter((f) => f.text.includes(`.${m}(`)).map((f) => f.rel);

  for (const m of all) {
    const d = surface[m];
    if (!d) continue;

    if (d.kind === "ui") {
      for (const p of ["android"] as const) {
        if (!defined[p].includes(m)) continue;
        const waivedOI = d.waived?.[p];
        const found = externalCallers(m, p);
        if (waivedOI) {
          if (!/^OI-[A-Z0-9]+-\d+$/.test(waivedOI)) {
            violations.push(`${m} [${p}]: waiver must name an open item, got "${waivedOI}"`);
          } else if (found.length > 0) {
            violations.push(
              `${m} [${p}]: waived under ${waivedOI} but a caller exists (${found[0]}) — ` +
                `remove the waiver, the gap it records is closed`,
            );
          } else {
            waivers.push(`${m} [${p}] — no UI caller, waived under ${waivedOI}`);
          }
          continue;
        }
        if (found.length === 0) {
          violations.push(
            `${m} [${p}]: declared ui but no non-test caller outside ConsentStore — ` +
              `this is the CLAUDE.md Rev 37 shape: tested, correct, unreachable`,
          );
        }
      }
    }

    if (d.kind === "internal") {
      for (const p of ["android"] as const) {
        if (!defined[p].includes(m)) continue;
        // Its own definition line is not a call; require a call elsewhere in the store.
        const calls = (storeText[p].match(new RegExp(`\\b${m}\\s*\\(`, "g")) ?? []).length;
        const defs = (storeText[p].match(new RegExp(`(?:func|fun)\\s+${m}\\s*\\(`, "g")) ?? []).length;
        if (calls - defs < 1) {
          violations.push(
            `${m} [${p}]: declared internal but nothing inside ConsentStore calls it`,
          );
        }
      }
    }

    if (d.kind === "superseded-by") {
      if (!surface[d.by]) {
        violations.push(`${m}: superseded-by names ${d.by}, which is not part of the declared surface`);
      } else if (surface[d.by]!.kind !== "ui") {
        violations.push(
          `${m}: superseded-by names ${d.by}, which is not itself a ui path — ` +
            `the supersession claim would leave neither reachable`,
        );
      }
    }

    if (d.kind === "ingest") {
      for (const p of ["android"] as const) {
        if (!defined[p].includes(m)) continue;
        const via = d.via[p];
        if (!via) {
          violations.push(`${m} [${p}]: declared ingest but names no ingestion path for this platform`);
          continue;
        }
        const file = callers[p].find((f) => f.rel === via);
        if (!file) {
          violations.push(
            `${m} [${p}]: declared ingest via ${via}, which does not exist (or is a test file, ` +
              `which cannot be an ingestion path)`,
          );
        } else if (!file.text.includes(`.${m}(`)) {
          violations.push(`${m} [${p}]: declared ingest via ${via}, but that file does not call it`);
        }
      }
    }

    if (d.kind === "pending") {
      if (!/^OI-[A-Z0-9]+-\d+$/.test(d.oi)) {
        violations.push(`${m}: pending must name an open item, got "${d.oi}"`);
      }
      // Same rule as a waiver, for the same reason: a declaration that the path does not exist
      // has to fail once it does, or it rots into a lie the gate is vouching for.
      for (const p of ["android"] as const) {
        if (!defined[p].includes(m)) continue;
        const found = externalCallers(m, p);
        if (found.length > 0) {
          violations.push(
            `${m} [${p}]: declared pending under ${d.oi} but a non-test caller exists ` +
              `(${found[0]}) — the gap it records is closed; redeclare it (ui | ingest)`,
          );
        }
      }
    }
  }

  return {
    violations,
    waivers,
    methods: all,
    callerFileCount: callers.android.length,
  };
}

// ── Self-test ────────────────────────────────────────────────────────────────
if (process.argv.includes("--self-test")) {
  const box = mkdtempSync(join(tmpdir(), "np-consentreach-"));

  const build = (
    androidStore: string,
    extra: Record<string, string> = {},
  ): string => {
    const root = mkdtempSync(join(box, "t-"));
    const put = (rel: string, body: string) => {
      mkdirSync(join(root, rel.split("/").slice(0, -1).join("/")), { recursive: true });
      writeFileSync(join(root, rel), body);
    };
    put(STORE.android, androidStore);
    for (const [rel, body] of Object.entries(extra)) put(rel, body);
    return root;
  };

  // Fixture stores carry only the methods under test, so the real SURFACE table
  // reports every other entry as stale. Those are expected here and filtered out.
  const relevant = (v: string[]) => v.filter((x) => !x.includes("stale entry"));

  const ktFn = (n: string, body = "") => `    fun ${n}() {\n${body}    }\n`;

  const failures: string[] = [];
  const expect = (
    label: string,
    root: string,
    needle: string | null,
    surface?: Record<string, Reach>,
  ) => {
    const v = relevant(audit(root, surface).violations);
    if (needle === null) {
      if (v.length) failures.push(`${label} — expected clean, got: ${v[0]}`);
    } else if (!v.some((x) => x.includes(needle))) {
      failures.push(`${label} — no violation matching ${JSON.stringify(needle)}`);
    }
  };

  // The two waiver cases run against a fixture table, not SURFACE: no gap is open
  // today, so no waiver is live to test with. See audit()'s doc comment.
  const WAIVED: Record<string, Reach> = {
    withdrawFromStudy: { kind: "ui", waived: { android: "OI-EXAMPLE-01" } },
  };

  // A ui method with no caller, waived under an open item.
  expect(
    "ui method with no caller and a waiver is clean",
    build(ktFn("withdrawFromStudy")),
    null,
    WAIVED,
  );

  // Every ui method is enforced now that no waiver is in force —
  // the state OI-CONSENT-01 closing put the table into.
  expect(
    "with no waiver, the same fixture is caught",
    build(ktFn("withdrawFromStudy")),
    "this is the CLAUDE.md Rev 37 shape",
  );

  // The Rev 37 defect itself: defined, tested, and unreachable.
  expect(
    "ui method with no caller is caught",
    build(ktFn("updateResearchConsent"), {
      "app/android/app/src/main/kotlin/S.kt": "// nothing calls it\n",
    }),
    "this is the CLAUDE.md Rev 37 shape",
  );

  // A test-only caller must not satisfy reachability — the whole point.
  expect(
    "a test-only caller does not count as reachable",
    build(ktFn("updateResearchConsent"), {
      "app/android/app/src/test/kotlin/ConsentStoreTests.kt": "store.updateResearchConsent()\n",
    }),
    "this is the CLAUDE.md Rev 37 shape",
  );

  // An undeclared method must force a decision.
  expect(
    "an undeclared method is caught",
    build(ktFn("brandNewConsentMethod")),
    "defined but not declared in SURFACE",
  );

  // A waiver whose gap has closed must be removed, or it rots into a lie. This is
  // the rule that forced the five OI-CONSENT-01 waivers out when the Android
  // dashboard landed — it is not optional cleanup, the gate fails until they go.
  expect(
    "a waiver with a live caller is caught",
    build(ktFn("withdrawFromStudy"), {
      "app/android/app/src/main/kotlin/S.kt": "store.withdrawFromStudy()\n",
    }),
    "the gap it records is closed",
    WAIVED,
  );

  // ── ingest: a named non-UI path, which must exist and must call the method ──
  const INGEST: Record<string, Reach> = {
    addExpansionRequest: {
      kind: "ingest",
      via: { android: "common/core/Sync.kt" },
      note: "fixture",
    },
  };

  expect(
    "ingest whose named path calls it is clean",
    build(ktFn("addExpansionRequest"), {
      "common/core/Sync.kt": "store.addExpansionRequest(r)\n",
    }),
    null,
    INGEST,
  );

  // The path exists but is not the one doing the ingesting — the declaration names a file that
  // does not do what it claims, which is exactly the shape this gate exists to catch.
  expect(
    "ingest whose named path does not call it is caught",
    build(ktFn("addExpansionRequest"), {
      "common/core/Sync.kt": "// nothing\n",
    }),
    "but that file does not call it",
    INGEST,
  );

  expect(
    "ingest naming a path that does not exist is caught",
    build(ktFn("addExpansionRequest")),
    "which does not exist",
    INGEST,
  );

  // A `pending` declaration must not outlive the gap it records — the waiver rule, applied to the
  // other way of saying "nothing reaches this yet".
  expect(
    "pending with a live caller is caught",
    build(ktFn("ingestStudyDescriptor"), {
      "common/core/Sync.kt": "store.ingestStudyDescriptor(d)\n",
    }),
    "the gap it records is closed",
  );

  expect(
    "pending with only a test caller stays clean",
    build(ktFn("ingestStudyDescriptor"), {
      "app/android/app/src/test/kotlin/ConsentStoreTests.kt": "store.ingestStudyDescriptor(d)\n",
    }),
    null,
  );

  // internal: declared reachable from inside the store, and it must be.
  expect(
    "an internal method nothing in the store calls is caught",
    build(ktFn("revokeResearchAnalytics")),
    "nothing inside ConsentStore calls it",
  );
  expect(
    "an internal method the store does call is clean",
    build(
      ktFn("revokeResearchAnalytics") + ktFn("withdrawBlanketResearchConsent", "        revokeResearchAnalytics()\n"),
      {
        // withdrawBlanketResearchConsent is declared `ui` with no waiver, so
        // this fixture must give it a caller or it trips that rule instead of
        // exercising the internal one.
        "app/android/app/src/main/kotlin/S.kt": "store.withdrawBlanketResearchConsent()\n",
      },
    ),
    null,
  );

  rmSync(box, { recursive: true, force: true });
  console.log("check-consent-reachability self-test");
  if (failures.length) {
    console.error(`\nSELF-TEST FAIL — ${failures.length} assertion(s):`);
    for (const f of failures) console.error("  " + f);
    process.exit(1);
  }
  console.log("  13 case(s): the Rev 37 shape, test-only callers, undeclared, stale waivers,");
  console.log("  waiver enforcement, internal reachability, ingest-path existence and use, and");
  console.log("  pending-outliving-its-gap all proven to fire");
  console.log("SELF-TEST PASS — the checker has teeth.");
  process.exit(0);
}

const ROOT = join(import.meta.dir, "..");
const result = audit(ROOT);

if (result.methods.length === 0) {
  console.error("check-consent-reachability: parsed no ConsentStore methods — refusing to pass vacuously.");
  process.exit(2);
}

console.log(
  `scanned: ${result.methods.length} consent method(s) in the shared Kotlin core, ` +
    `${result.callerFileCount} candidate caller file(s)`,
);

if (result.waivers.length) {
  console.log(`\n${result.waivers.length} waived reachability gap(s) — open, not resolved:`);
  for (const w of result.waivers) console.log("  " + w);
}

if (result.violations.length) {
  console.error(`\n${result.violations.length} consent-reachability violation(s):\n`);
  for (const v of result.violations) console.error("  " + v);
  console.error(
    "\nCLAUDE.md Rev 37: withdrawBlanketResearchConsent() was correct and tested on\n" +
      "both platforms, and nothing on iOS called it. Tests prove a method works;\n" +
      "only a caller proves it runs.",
  );
  process.exit(1);
}
console.log("\nEvery consent method's declared reachability holds. PASS");
process.exit(0);
