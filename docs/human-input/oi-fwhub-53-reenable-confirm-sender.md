# Question for Safety and the Quality Lead: OI-FWHUB-53, who may confirm that cervical VNS resumes after a cardiac cutoff

> **SAFETY-SENSITIVE.** The confirmation is the human step of a safety control (`REQ-CVNS-09`, `NP-RISK-002` RISK-25).
> Nothing here is applied: no file under `firmware/` or `app/` was changed, and none may be changed as a detail
> (`CLAUDE.md` §4.2, §18).

**Status:** ANSWERED 2026-12-15 by the user: Q1, the app whose protocol key signed the running session (C) or a
physical action on the helmet (D); Q2, keep accepting (A). Recorded in §7; the safety lead's and the Quality Lead's
review of the RISK-25 record is still owed. Drafted 2026-12-15, recommending Q1 C and Q2 A. Not a
[controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1476](https://github.com/stevehickman/NeuroPulse/issues/1476)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-FWHUB-53` in `docs/status/pending-decisions.md`; owning section `NP-FW-HUB-001`
§2.5, the row for `ACTIVE_USER` and `CVNS_REENABLE_CONFIRM`). Raised 2026-12-15 by the user, who asked for this question
after the `ACTIVE_USER` binding was decided (`OI-PRIV-29` (NP-PRIV-ANALYSIS-004), `REQ-FWHUB-107`, #1330).

**To:** the safety lead and the Quality Lead, for `NP-RISK-002` RISK-25. [The principal](../GLOSSARY.md#the-principal) if the answer changes what
`REQ-CVNS-09`'s "app confirmation" means, since that requirement was presented to [FDA](../GLOSSARY.md#fda). No names are assigned.

**Response needed:** a choice for Q1 and for Q2, each with a short rationale, a name, a role and a date.

## 1. The questions

1. **Q1.** Who may send the confirmation that lets [cervical VNS](../GLOSSARY.md#tcvns) resume after a cardiac cutoff: any central on an
   encrypted link, as today (A); any paired app on the secure channel (B); only the app whose key signed the running
   session (C); or a physical action on the helmet (D)?
2. **Q2.** Every option but A waits for parts that are not built. Until they are, does the hub keep accepting the
   confirmation from any encrypted central (A), or refuse every confirmation, so that a cutoff ends cervical VNS for the
   rest of that session (B)?

## 2. What the code does today (checked 2026-12-15 on `main` at `a9ba6588`)

- **The write.** `CVNS_REENABLE_CONFIRM` (0x0015) is a one-byte write, `0x01`, that needs an encrypted link and nothing
  else (`np_gatt_server.c`, `NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC`; `NP-FW-HUB-001` §2.5). It is handled by
  `np_cvfs_on_reenable_confirm_write()` and then `np_hub_cvns_reenable_confirm()`.
- **When it counts.** `np_cvns_reenable.c` honours it only while a session is running, after the 30 s lockout
  (`NP_CARDIAC_LOCKOUT_MS`, gate 1), in `AWAIT_CONFIRM`. Any other state refuses it, and a new cutoff discards a pending
  confirmation.
- **What it causes.** It starts the repeat impedance check (gate 3). If the pads pass, the hub asserts the re-enable bit,
  the [safety MCU](../GLOSSARY.md#safety-mcu) re-enables cervical VNS (`np_cardiac_interlock_reenable()`), and the [MCU](../GLOSSARY.md#mcu) writes `CLR` for the current
  user. That clears this person's held cutoff, and every unattributable one, in its flash (`np_nv_state.c`). The
  confirmation therefore also acknowledges the cutoff on the device for good.
- **Who sends it.** The app sends it from the wearer's resume control only (`sendCervicalReenableConfirm()` in
  `NeurOneGattManager.kt`, `SessionTab.kt`). The hub does not check that it came from that app. It serves one central at a
  time and refuses a second, so while the wearer's app is connected no one else can send it. Once that app disconnects,
  any central can connect, encrypt the link and confirm. A session the helmet starts with no device (Autonomous,
  `OI-FWHUB-42`) is not built; when it is, every confirmation in it will come from a central that connects afterwards.
- **What `REQ-CVNS-09` says.** "30 s lockout, app confirmation and repeat impedance before re-enable"
  (`NP-HW-CVNS-001` §3, presented to FDA). Nothing makes "app" mean the wearer's app.

## 3. What has changed since the `ACTIVE_USER` decision

- **`REQ-FWHUB-107`** (2026-12-09) binds `ACTIVE_USER` writes to a paired app inside an `OI-SIMFW-71` secure-channel
  session, to be enforced when that session is built. The confirmation was not part of it.
- **`OI-FWHUB-48`** (closed 2026-12-09) gave each paired app its own [Ed25519](../GLOSSARY.md#ed25519) protocol-signing key, sent at pairing. That
  is what makes option C possible: the hub could know which pairing signed the running session. It is not built
  (`OI-FWHUB-49`).
- **Not built:** the channel's pairing, handshake and record layer (`NP-FW-HUB-001` §2.6), and the per-app keys
  (`OI-FWHUB-49`). Until they exist the hub has no app identity to check, so options B and C cannot be enforced.

## 4. Options for Q1

| Option | What it means | Cost |
|---|---|---|
| **A. As today** | Any central on an encrypted link may confirm. The lockout and the impedance pass still gate re-enable | None in code. A central that is not the wearer's app can resume cervical stimulation after a cardiac event without the explanation the app shows, and the confirmation clears the person's held cutoff on the device |
| **B. A paired app** | As `REQ-FWHUB-107`: accepted only from an app in the pairing table, inside an authenticated session; refused otherwise | A requirement now, enforced with `OI-SIMFW-71` stage 3. Any paired app may confirm, including another household member's or a clinic's admin app |
| **C. The session's own app** | Accepted only on a session from the pairing whose protocol key signed the running session. The hub keeps that key for the session | Needs `OI-SIMFW-71` stage 3 and `OI-FWHUB-49`. If that app does not come back, no one can confirm and cervical VNS stays off for the rest of the session. That is the safe direction, but it costs a session, and RISK-25's nuisance cutoff (25-e, P5) makes cutoffs common |
| **D. On the helmet** | A physical action at the hub confirms | The rear toggle's function is not established (`OI-FWHUB-42`), and the helmet has no display for the explanation. It changes what `REQ-CVNS-09`'s "app confirmation" means, which was presented to FDA |

**Recommendation: C.** The confirmation is the wearer's informed decision to resume after a cardiac event. C ties it to
the app that started the session, which is the closest the hub can get to "the wearer". B lets anyone with a paired app
decide for them. C fails safe when that app is gone. D changes a presented requirement and needs hardware that is not
there.

## 5. Options for Q2 (until B or C can be enforced)

| Option | What it means | Cost |
|---|---|---|
| **A. Keep accepting** | Today's behaviour stays until the channel is built | The residual in option A above, for as long as the channel takes |
| **B. Refuse every confirmation** | The hub refuses `CVNS_REENABLE_CONFIRM` until the binding exists. A cutoff ends cervical VNS for the rest of the session; the next session needs a new upload, which needs the wearer to have read the fault (the app's ledger, `NP-SW-FAULTMSG-001`) | One hub change (Class B). Every nuisance cutoff ends the session's cervical VNS. It changes how `REQ-CVNS-09`'s re-enable path behaves on a device |

**Recommendation: A.** No hardware is in the field (pre-tooling), the one-central rule already keeps a second phone out
while the wearer's app is connected, and B makes nuisance cutoffs cost whole sessions before `OI-CVNS-13` has measured how
common they are. Revisit Q2 if a device ships before the channel does.

## 6. What to send back

- Q1: A, B, C or D (or another), the rationale, and whether it changes what `REQ-CVNS-09`'s "app confirmation" means.
- Q2: A or B.
- Name, role, date. Record the answer in `NP-FW-HUB-001` §2.5 (and a requirement row if B or C is chosen), in
  `NP-RISK-002` RISK-25, and in the decisions log through a [revision fragment](../GLOSSARY.md#revision-fragment)'s `## LOG`.

## 7. The answer (2026-12-15)

**Given by the user, 2026-12-15:** "Q1: a physical action on the helmet or the app that signed the running session; Q2:
keep accepting them".

- **Q1: C or D.** Either path confirms: a write from the app whose protocol key signed the running session, carried in
  a record of that pairing's secure-channel session, or a physical action on the helmet. Nothing else does. Specified as
  `NP-FW-HUB-001` `REQ-FWHUB-138`. The lockout and the repeat impedance check of `REQ-CVNS-09` still gate both paths.
- **What D needs before it is built.** The helmet path waits for a control whose function is established
  (`OI-FWHUB-42`), and it is the only path in a session no device started. It widens what `REQ-CVNS-09`'s "app
  confirmation" means, which was presented to FDA, so `REQ-FWHUB-138` (b) has Regulatory confirm it, or `REQ-CVNS-09`
  revised, before it is built. The helmet has no display, so how the wearer gets the explanation the app shows is
  part of that design.
- **What C needs.** `OI-SIMFW-71` stage 3 (the session) and `OI-FWHUB-49` (the per-app protocol keys). If the signing
  app does not come back and no helmet control exists, cervical VNS stays off for the rest of the session.
- **Q2: A.** Until one path is built the hub keeps accepting the confirmation from any central on an encrypted link
  (`REQ-FWHUB-138` (f)). Revisit if a device ships before the channel does.
- **Recorded in:** `NP-FW-HUB-001` §2.5 and `REQ-FWHUB-138`; `NP-RISK-002` RISK-25 control C3; the decisions log.
- **Still owed:** the safety lead's and the Quality Lead's review of the RISK-25 record, and of the residual of Q2 A
  while the binding is not built.
