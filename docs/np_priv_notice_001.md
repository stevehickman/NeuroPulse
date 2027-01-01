# NeurOne Privacy Notice

**Project:** NeurOne

**Document:** NP-PRIV-NOTICE-001

**Revision:** 10

**Date:** 2026-12-15

**Status:** ACTIVE

**Effective Date:** 2026-08-16

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** [NP-PRIV-001](np_priv_001.pdf) Rev 2; [NP-PRIV-REM-001](np_priv_rem_001.md) Rev 2; [NP-FW-EMMC-001](np_fw_emmc_001.docx) Rev 1; [NP-FW-EMMC-002](np_fw_emmc_002.md) Rev 1; [CLAUDE.md](../CLAUDE.md) Rev 37 §6.2

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** —

**Applicable Standard:** GDPR; CCPA/CPRA; HIPAA; FTC Act §5

**Next Review:** Annual; also triggered by any material change to data processing

**Jurisdiction Scope:** Global — applies to NeurOne Home and NeurOne Pro devices; NeurOne iOS app; NeurOne Android app

---

## 1. Who we are

[NeurOne](GLOSSARY.md#neurone) Inc. ("NeurOne", "we", "us") is the manufacturer of the NeurOne wearable platform. For users in the European Economic Area, NeurOne Inc. is the data controller for the limited personal data described in this notice.

Contact: privacy@neurone.life

---

## 2. What data your device collects — and who owns it

NeurOne operates a strict two-category data architecture. Understanding the difference is important.

### User Health Data Record (UHDR) — yours, always

Your [UHDR](GLOSSARY.md#uhdr) contains all data that reflects your biology: [EEG](GLOSSARY.md#eeg) brainwave recordings, [heart rate variability](GLOSSARY.md#hrv) time series, optical [PPG](GLOSSARY.md#ppg) signals, [neurofeedback](GLOSSARY.md#neurofeedback) performance scores, session timestamps, the protocol parameters used, closed-loop adaptive events, [PBM](GLOSSARY.md#pbm) light-energy dose per zone, and any symptom or outcome notes you enter.

**NeurOne cannot access your UHDR.** It is stored only on your device, encrypted under a key derived from your biometric or PIN. NeurOne has never held and will never hold your decryption key.

Your UHDR is backed up nightly (when the device is on [USB-C](GLOSSARY.md#usb-c) power) to a location you control — local USB-C drive or an [end-to-end encrypted](GLOSSARY.md#e2e) cloud service. NeurOne cannot decrypt your backups.

### System Health Data Record (SHDR) — device diagnostics only

Your [SHDR](GLOSSARY.md#shdr) contains data about the *device's condition*, not about you: [LED](GLOSSARY.md#led) output levels, temperature readings, shielding performance ratios, a session count (a plain unsigned integer — no timestamps), consumable usage counts, firmware version history, and connection logs.

SHDR is labelled with your device's serial number and [warranty token](GLOSSARY.md#warranty-token), never with your name, email address, or any biometric. NeurOne can match the warranty token to the device's [warranty registration](GLOSSARY.md#warranty-registration), and may use SHDR to contact the registered [warranty owner](GLOSSARY.md#warranty-owner) about a fault it predicts, if the owner agreed to be contacted. It is uploaded to NeurOne when your device is connected via USB-C, and only while the helmet's warranty is registered (below).

**Important: SHDR consent is held by the warranty owner, not the device user.** The warranty owner is the person or organisation that registered the device — this may be a clinic, employer, or purchasing institution, not the individual wearing the device. A user does not need to take any action to consent to SHDR uploads; that consent was provided at warranty registration by whoever purchased the device. If you are a device user who did not register the warranty yourself, the SHDR consent decision was made by the registrant. SHDR contains no user biology and cannot identify you — it describes your device's condition only.

**Boundary rule:** When in doubt, data is classified as UHDR. Reclassification to SHDR requires positive proof that no user biology is present.

### SHDR sent for predictive maintenance belongs to NeurOne

Helmet health reports are how NeurOne's [predictive maintenance](GLOSSARY.md#predictive-maintenance) works: reports from the whole fleet are what let NeurOne find a wearing part before it fails. **Registering a helmet's warranty is the warranty owner's agreement to a trade, on these terms:**

- **Registration and reports go together.** A registered helmet sends health reports. The only way to stop them is to end the helmet's warranty registration.
- **NeurOne owns what is sent.** Every SHDR report a helmet sends while it is registered belongs to NeurOne alone from the moment it is sent. The warranty owner keeps no ownership of it.
- **NeurOne may keep it indefinitely.** No end date applies. NeurOne decides how long to keep it, and may keep it for good.
- **Ending the registration ends the trade from then on, not before.** Nothing more is sent after the registration ends. Reports already sent stay NeurOne's: ending the registration or asking in writing does not return them, delete them or take back NeurOne's ownership of them.
- **Ending the registration erases you from the helmet's record, at once.** NeurOne deletes the record that says you own that helmet. The reports already sent stay, labelled only with the helmet's serial number and warranty token, as the helmet's own history: NeurOne no longer knows they came from you. If the helmet is registered again, by you or by someone you sell or give it to, that history is linked to the new registration to help predict the helmet's faults. Nothing about you goes with it. While a warranty claim of yours is held for a legal dispute, that registration is kept until the dispute ends.
- **NeurOne decides how it is used.** Because that SHDR is NeurOne's, the warranty owner may not use it for any other purpose, and NeurOne may refuse it for any other use, now or later.
- **What does not change.** NeurOne never sells SHDR (§11). SHDR still holds nothing about anyone's biology, and UHDR is never sent. SHDR is protected as §9 describes.

If you do not accept these terms, do not register the helmet's warranty.

**Safety notices.** NeurOne keeps the name and contact details of everyone who has ever registered a helmet, with nothing that says which helmet, and sends every recall or safety notice to all of them; each notice is also published on NeurOne's website. A notice says which helmets it covers, and checking whether any helmet you still have is covered is up to you. A recall also comes as an update of the NeurOne app, through your app store, for every helmet it covers, registered or not, and you choose whether to install it. Once it is installed, the app will not run a session on a covered helmet until the recall has been dealt with. If the fix is a software update, the app applies it, and where it changes the helmet's firmware the app waits until the helmet confirms that the new firmware is running. If the fix is anything else, such as replacing a part or a visit to a service centre, the warranty owner (or, for a helmet with no registered owner, whoever has it) confirms in the app that it has been done, and the helmet keeps that confirmation. Once a recall has been dealt with, the app sends NeurOne a record that it was dealt with for that helmet, the next time it has an internet connection, so NeurOne can check that the recall is reaching the helmets it covers; the helmet never waits for that record to arrive. The app checks for itself whether a helmet is covered, so NeurOne does not need to know who has it. A helmet used on its own, or with a phone or computer that has not installed the update, keeps working as before. NeurOne gives notice of a recall by posting it on its website, contacting the owners of registered helmets and releasing the app update; notice counts as given when it is sent, so a helmet that is not in use, or is used only with a device that has not been updated, may never receive it. A recall that blocks a helmet out of warranty, or one whose owner NeurOne does not know, is free. Its remedy may leave the helmet with less functionality than before, for example a function turned off for safety. Every recall notice says what the remedy changes on the helmet, what is lost and what is gained, and why each change is being made. A helmet under warranty may receive additional or different updates than the standard recall.

**Where your law gives you more.** If the data protection law that applies to you gives you a right over this data that an agreement cannot take away (for example a right of access, erasure or objection while a registration ties SHDR to you), NeurOne honours that right as that law requires. Write to privacy@neurone.life.

### Two consent subjects

NeurOne operates with two entirely separate consent subjects. They are independent and do not cross-affect each other.

| Consent subject | Scope | Who holds it | What it covers |
|----------------|-------|-------------|---------------|
| **Warranty owner** | SHDR fleet telemetry | The person or organisation that registered the device (may be a clinic, employer, or institution — not necessarily the device user) | Device diagnostics uploaded to NeurOne for warranty and fleet health analytics, while the helmet's warranty is registered. What is sent becomes NeurOne's (above). No user biology. |
| **Device user** | UHDR research data flows | Each individual who uses the device | Whether and how anonymised session data may be contributed to research studies. Managed entirely within the app by the user. Unrelated to warranty registration. |

A clinic registering 20 devices gives SHDR warranty consent for all 20 devices. Each patient using those devices makes their own independent research consent decisions — the clinic's warranty consent has no effect on patient research consent, and a patient's research withdrawal has no effect on SHDR uploads.

---

## 3. Data we collect through the app

The NeurOne app collects a small amount of data to operate:

- **Account identifier:** your email address, used to manage your subscription (if any) and, if you are the warranty registrant, to manage the warranty. If a clinic, employer, or institution purchased your device, the warranty was registered by them — their contact details are linked to the device, not yours.
- **Device pairing data:** [BLE](GLOSSARY.md#ble) device identifiers, to maintain the connection between your phone and your hub.
- **[Session protocol](GLOSSARY.md#session-protocol) uploads:** the protocol you choose is compiled into an Ed25519-signed binary and uploaded to your hub. A copy is stored on your device only.
- **Consumable state:** counts of consumable sessions remaining, stored locally. Not transmitted to NeurOne.
- **Analytics events:** we use a privacy-respecting analytics [SDK](GLOSSARY.md#sdk) (vendor and DPA to be confirmed — see OI-AUDIT-01). We collect app-launch counts, feature interaction events (e.g., "protocol selected"), and crash reports. We do **not** collect session counts, session durations, protocol names, or any UHDR-derived values in analytics. We collect a coarsened engagement tier ("new", "active", or "established") — not a raw session count. The analytics SDK is not initialised until after you complete the consent flow.
- **Consent records:** your consent choices (onboarding, research opt-in layers, clinician access grants) are stored locally and backed up with your UHDR.

---

## 4. Automated processing and adaptive stimulation

**This section is provided under [GDPR](GLOSSARY.md#gdpr) Article 13(2)(f).** It describes automated processing that affects how your device operates during a session.

### What adaptive stimulation does

NeurOne uses a closed-loop adaptive algorithm during sessions. This algorithm monitors real-time signals from your device — principally your brainwave activity (EEG band patterns) and your heart rhythm (HRV coherence score) — and automatically adjusts stimulation parameters to keep the session working effectively for you.

Parameters the algorithm can adjust include:

- **Audio beat frequency** — the binaural beat or isochronic tone frequency delivered through the headset speakers
- **PBM pulse frequency** — the pulse rate of the [near-infrared](GLOSSARY.md#nir) light panels
- **[tACS](GLOSSARY.md#tacs)/BES stimulus frequency or amplitude** — the brainwave [entrainment](GLOSSARY.md#entrainment) signal
- **[VNS](GLOSSARY.md#vns) stimulation phase** — the timing of the vagus nerve stimulation pulse relative to your breathing cycle

The algorithm does **not** make decisions with legal effects, and it does **not** produce clinical diagnoses. All adaptive changes remain within the safety limits set at the hardware level (the [Safety MCU](GLOSSARY.md#safety-mcu), which cannot be overridden by software).

### Why we do this

Static stimulation protocols are less effective than closed-loop adaptive ones. If your focus-related brainwave activity drops mid-session, the algorithm increases the entrainment frequency to support focus. If your heart rhythm coherence rises above target, it eases the breathing pacer rate to avoid over-correction. The goal is to make every session as effective as possible without any manual adjustment from you.

### What is recorded

Every adaptation event is recorded in your UHDR with a plain-language trigger classification (e.g., "calm-focus brainwave activity dipped"), the modality that was changed, the parameter that changed, and the session timestamp. Raw EEG values and raw HRV values are never stored in the adaptation event record — only the classified trigger and the parameter change.

### Your right to view adaptive adjustments

You can view a summary of all adaptive adjustments made during any session in the **Session History** screen within the NeurOne app. The summary shows each adjustment as a plain-language sentence. For longer sessions, a "View all" option shows the full list.

Because this data is part of your UHDR, it remains on your device under your sole control. NeurOne cannot view your adaptive adjustment history.

### Your rights

You have the right to request a plain-language explanation of any specific adaptive adjustment at any time by contacting privacy@neurone.life. You also have the right to disable closed-loop adaptive stimulation entirely through the app's Session Settings screen, in which case sessions run on fixed parameters only.

---

## 5. Research data (if you have opted in)

If you opted into research participation during onboarding, a separately consented process governs how anonymised session data may be shared with researchers. Key facts:

- Data is anonymised **on your device** before any transmission. NeurOne does not receive your raw UHDR at any point.
- Anonymisation uses [k-anonymity](GLOSSARY.md#k-anonymity) (k≥10) and differential privacy (ε≤1.0) techniques.
- You can view all studies your device has contributed to in the **Research** section of the app.
- Withdrawing research consent immediately and permanently stops your device from contributing to any future study — including studies that would have used data from sessions before your withdrawal. Studies that have already published cannot individually remove your anonymised data (explained at the time of consent), but no new data will ever flow.

### 5.1 What the research consent flow asks you

The flow is two screens, and every part of it is optional. Skipping it entirely leaves every device function working identically.

**Screen 1 — what you get back.** Whether you want to hear the results of studies your data contributes to (including studies that found nothing — null results), whether you want access to the [research suggestion portal](GLOSSARY.md#research-suggestion-portal), and if so how we should reach you and how often.

We show this first deliberately, and it is worth being plain about why. A study that uses your data and never tells you what it found has taken something and returned nothing. Being told the results is the other half of that exchange, not a reward for agreeing to it. **Turning these options on gives no one any access to your data, and turning them off costs you nothing** — you have not been asked to share anything at this point in the flow.

**Screen 2 — what you share.** Two separate questions, because they are genuinely different questions:

| Question | What it controls |
|---|---|
| **Which research areas interest you?** | *Scope.* Nine areas — dementia, depression, [PTSD](GLOSSARY.md#ptsd), brain injury, sleep, attention, Parkinson's, healthy ageing, visual health. You are contacted only about studies in the areas you pick. |
| **Do you want to be asked about each study?** | *Posture.* By default we ask you separately about every study and you decide each time. You may instead pre-approve reviewed studies, in which case we tell you about each one rather than asking. |

**Selecting all nine areas is not the same as pre-approving studies, and we do not treat it as such.** Ticking every area says you are interested in everything; it does not say you want us to stop asking. If you select all nine and leave the second setting alone, you will still be asked about each individual study — which is a position many people want and which the app lets you hold. The two settings are never linked automatically in either direction.

If you turn on pre-approval, the irreversibility notice is shown alongside it, and remains visible whenever that setting is on.

### 5.2 Withdrawing

You can withdraw at three levels, at any time, from the **Research** section:

| Level | Effect |
|---|---|
| **A single study** | Your device stops contributing to that study. Other studies and app analytics are unaffected. |
| **A research area** | Your device stops contributing to studies in that area. Other areas and app analytics are unaffected. |
| **Pre-approval (all reviewed research)** | Your device stops contributing to every study, and **app research analytics are switched off as well** — turning this off is a signal that you do not want data collection beyond basic device function. Your research-area choices are kept, so you go back to being asked about each study individually. |

Withdrawal is unchanged by the shorter consent flow: making it quicker to say yes has not made it slower, coarser, or harder to say no.

---

## 6. Clinician access (T2 / Pro users)

If you grant a clinician access through the Clinical Consent Engine, they receive read-only access to specific elements of your UHDR — only the elements you approved, for the use case you approved, for the time period you approved. Access is revocable immediately from the app at any time. Revocation takes effect at the [API](GLOSSARY.md#api) level within minutes.

Clinicians cannot access your adaptive adjustment event log unless you grant Full Clinical tier access.

---

## 7. Your rights (EEA, UK, and California users)

| Right | How to exercise |
|-------|----------------|
| Access | Export your full UHDR archive from the app (Settings → Privacy → Export my data) |
| Erasure | Factory reset your device (Settings → Privacy → Factory reset). This irreversibly deletes all UHDR. SHDR is wiped from the device. SHDR already sent to NeurOne is NeurOne's and is not erased on request (§2), except where the law that applies to you requires it. Ending the helmet's warranty registration erases the record that ties that SHDR to you (§2). |
| Portability | UHDR is exported in [EDF+](GLOSSARY.md#edf) format (open standard). Adaptation event logs export as [JSON](GLOSSARY.md#json). |
| Correction | For UHDR data, corrections are made in the app. For warranty/account data, contact privacy@neurone.life. |
| Restriction / objection | Contact privacy@neurone.life. Adaptive stimulation can be disabled entirely from app settings without a formal request. |
| Withdraw consent | **Research consent (user):** withdraw any scope in the app Research section — by study, by category, or blanket. Blanket research withdrawal also revokes app analytics. **Clinician access:** revoke in the Clinical Access section. **Analytics only:** opt out in Settings → Privacy. **SHDR warranty consent:** held by the warranty registrant, and given by registering. The registrant can end a helmet's warranty registration at any time in the app's Helmet owner screen, which is the only way to stop its health reports: nothing more is sent, the record that ties the helmet to the registrant is erased at once, and reports already sent stay NeurOne's as the helmet's history (§2). The app says this before the registrant confirms. Contact the registrant or privacy@neurone.life for queries about SHDR consent. |

---

## 8. Data retention

| Data | Retention | Deletion mechanism |
|------|-----------|-------------------|
| UHDR (on-device) | Until you delete or factory reset | [eMMC](GLOSSARY.md#emmc) SANITIZE ([NIST SP 800-88](GLOSSARY.md#nist-sp-800-88)) |
| SHDR (NeurOne [fleet DB](GLOSSARY.md#fleet-database)) | Indefinitely, as NeurOne chooses: SHDR sent while a helmet is registered is NeurOne's (§2). Once the registration ends it is kept against the helmet's serial number only | None at the warranty owner's request; ending the registration stops further uploads and erases the record tying the SHDR to the owner. A right to erasure that the law applying to you gives and an agreement cannot remove: write to privacy@neurone.life |
| Warranty / account data (warranty owner) | While account is open + 2 years; the record tying a helmet to its owner ends at once when the owner ends that helmet's registration (§2) | Account deletion request by warranty owner; ending a registration |
| Safety-notice contacts (every past warranty owner) | Not yet set (counsel, `OI-PRIV-102`) | Write to privacy@neurone.life |
| Anonymised research data | Per study protocol; NeurOne cannot individually remove | Irreversibility notice given at consent |
| Analytics events | 90 days rolling (vendor-dependent) | Automatic |

---

## 9. Security

UHDR is encrypted with AES-256-XTS using a key derived from your biometric or PIN ([Argon2id](GLOSSARY.md#argon2), 64 MB memory, 4 iterations). NeurOne holds no copy of your key and cannot decrypt your UHDR under any circumstances.

SHDR is encrypted with AES-256-XTS using a key derived from NeurOne's manufacturing root key and your device's unique hardware identifier. This allows NeurOne to read SHDR for warranty and fleet health analytics.

All [over-the-air](GLOSSARY.md#ota) firmware updates are Ed25519-signed. The device rejects any unsigned or corrupted update.

---

## 10. Biometric data — your written release and our retention policy

Your EEG brainwave recordings are **biometric information**. Some laws impose specific requirements on biometric data — most notably the Illinois [Biometric Information Privacy Act](GLOSSARY.md#bipa) (BIPA, 740 [ILCS](GLOSSARY.md#ilcs) 14) and EU GDPR Article 9. **We apply these protections to every NeurOne user, everywhere, regardless of where you live.** We do not switch this protection on or off based on your location.

- **Written release.** Before your first EEG session, we ask for your explicit written release to collect and store your EEG biometric data. You may decline. If you decline, EEG recording and closed-loop adaptive (EEG-driven) stimulation are disabled — the device still functions for light (PBM), vagus-nerve, audio, and visual modalities.
- **Retention and destruction policy.** NeurOne collects brainwave (EEG) biometric data during sessions. It is stored only on your device, encrypted under a key NeurOne does not hold. It is retained until (1) you delete your data in the app, (2) you perform a factory reset, or (3) you request account deletion — after which it is permanently erased from the device using hardware-level secure erasure (eMMC SANITIZE, NIST SP 800-88). NeurOne never receives or retains a copy of your EEG biometric data. This policy is also published at neurone.life/biometric-policy.
- **Withdrawing your release.** You may withdraw your release at any time, in the app's Settings. Withdrawing stops EEG recording and EEG-driven stimulation from then on. It does not delete recordings already made: they stay on your device, on your headset and in any backup you made. Deleting them is a separate step, which you take in the app's Settings (under EEG recordings) whenever you choose; deleting them does not change your release. *(Added Rev 5, 2026-12-01: [the principal](GLOSSARY.md#the-principal)'s ruling on `OI-PRIV-80`. To be reviewed with the rest of this section's wording, `docs/human-input/oi-priv-27-bipa-release-wording.md`.)*
- **Deleting your recordings.** Deleting your EEG recordings in the app's Settings removes them from your device, and from the backups the app keeps in a folder it can open: at once where the app keeps that backup's key (the automatic backup), and otherwise the next time you back up to that folder or restore from it. For a backup locked with a code or passphrase the app does not keep, you can instead remove all of that backup's recordings at once. Until a backup is done, the app does not restore the recordings you deleted from it. The app tells you, for each backup, whether they were removed or are still there. Deleting does not reach your headset's copies, which cannot yet be erased from the app; a backup in a folder the app no longer uses; or a copy that a folder's provider keeps after a file is deleted, such as a recycle bin or a version history. *(Added Rev 9, 2026-12-13: the principal's ruling on `OI-PRIV-80` (2). To be reviewed with the rest of this section's wording, `docs/human-input/oi-priv-27-bipa-release-wording.md`.)*
- **No profiting from biometric data.** We do not sell, lease, trade, or otherwise profit from your biometric data (see §11).

---

## 11. We do not sell your data

**We do not sell, lease, or trade your data — and this applies to every user, everywhere.** This covers:

- your UHDR (EEG, HRV, PPG, dose, adaptive events, and everything else on your device);
- your SHDR device diagnostics, **including behavioral indicators such as consumable usage counts and the device session count**; and
- your app and account data.

Washington's [My Health My Data](GLOSSARY.md#mhmd) Act (RCW 70.372) prohibits the sale of consumer health data and requires a standalone authorization — separate from any [HIPAA](GLOSSARY.md#hipaa) consent — before such data is collected. Rather than apply that protection only to Washington residents, **we apply it as a baseline commitment to all NeurOne users.** Accordingly: (1) we never sell your data, even with your permission; (2) SHDR uploads are governed by a standalone warranty-owner authorization that is separate and distinct from any HIPAA consent, obtained from every warranty owner (not only Washington registrants); and (3) we do not condition any device function on permission to sell or share your data.

---

## 12. Changes to this notice

We will notify you in-app of any material change to this notice before it takes effect. The notice version and effective date are shown at the top of this document.

*Rev 8 (2026-12-10): **A recall comes as an app update, and the updated app, not the helmet, refuses to run a covered helmet until the recall is dealt with** (the user's ruling on `OI-PRIV-106`). §2 "Safety notices": you choose whether to install the update; a firmware fix counts only once the helmet confirms the new firmware is running; any other fix is confirmed in the app by the warranty owner, or by whoever has a helmet with no registered owner, and the helmet keeps the confirmation; a helmet used on its own or with a device that is not updated keeps working; once a recall is dealt with, the app sends NeurOne a record of it when it next has a connection, and the helmet never waits for it. The helmet no longer has to send NeurOne a signed record before it can be used.*

*Rev 7 (2026-12-09): **SHDR sent for predictive maintenance belongs to NeurOne, and ending a helmet's warranty registration erases the owner from its record** (the principal's ruling on `OI-PRIV-101`). §2 gains "SHDR sent for predictive maintenance belongs to NeurOne": registering a helmet's warranty is the owner's agreement that the health reports it sends are NeurOne's alone, kept as long as NeurOne chooses; ending the registration is the only way to stop them, takes nothing back, and erases at once the record that ties the helmet to the owner, so the reports stay only as the helmet's history and follow it to its next registration; the owner may not use that SHDR for any other purpose; every past owner stays on a safety-notice list tied to no helmet, and notices are also published on the website; every helmet a recall covers, registered or not, gets it in its software update and cannot be used until it is addressed. §7's erasure and withdrawal rows and §8's rows now say this, replacing "while warranty is active + 5 years" and the 30-day erasure on request. Rights that the law gives and an agreement cannot remove are kept, pending counsel's answer per market (`OI-PRIV-102`). §2 also no longer says SHDR is never linked to the owner's name: NeurOne can match it to the warranty registration while it lasts (the principal's ruling on `OI-PRIV-55`, 2026-11-29). **This is a material change:** owners are told in the app before it takes effect.*

*Rev 4 (2026-08-16): §5 expanded with §5.1 (what the research consent flow asks) and §5.2 (withdrawal levels), reflecting the move from four consent screens to two (CLAUDE.md Rev 37 §6.2). **No data processing changed and no consent option was removed.** The four consent layers are unchanged; they are now presented on two screens, with the reciprocity question (results and portal) shown first. §5.1 states in the notice's own voice the two things a user could otherwise get wrong: that opting into results grants no data access, and that selecting all nine research areas is not the same as pre-approving studies — the app never links those two settings automatically. §5.2 sets out the three withdrawal levels and states plainly that the shorter flow to consent has not made withdrawal any coarser. §7's withdraw-consent row is unchanged and remains accurate.*

*Rev C (2026-07-10): Added §10 (biometric written release + retention/destruction policy) and §11 (no-sale), both stated unconditionally for all users. These universalize protections whose driving regulations are BIPA (IL) and MHMD (WA) respectively, per NeurOne's most-privacy-protecting-globally principle. No change to data processing — these sections make existing universal commitments explicit.*

---

*NeurOne Inc. · privacy@neurone.life*

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 5 | 2026-12-01 | NeurOne Software Engineering | **§10: new bullet, withdrawing your release: it stops EEG from then on and does not delete recordings already made, which stay on the device, the headset and any backup until the person deletes them as a separate step (the principal's ruling on `OI-PRIV-80`); for review with §10's other wording.** |
| 6 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 7 | 2026-12-09 | NeurOne Software Engineering | **§2: new subsection "SHDR sent for predictive maintenance belongs to NeurOne" (the principal's ruling on `OI-PRIV-101`): registration and reports are one choice; what is sent is NeurOne's, kept as long as NeurOne chooses; ending the registration erases the owner from the helmet's record at once and leaves the SHDR as the helmet's history; safety notices go to every past owner and the website, and a recall blocks every helmet it covers, registered or not, through its software update until NeurOne receives the helmet's signed record that it is addressed; a saving for rights the law gives that an agreement cannot remove (`OI-PRIV-102`). §2 no longer says SHDR is never linked to the owner's name (`OI-PRIV-55`); §7 erasure and withdrawal rows and §8 rows replace "while warranty is active + 5 years" and the 30-day erasure on request, and §8 gains the safety-notice contacts; §12 note. Material change: owners are told in the app before it takes effect.** |
| 8 | 2026-12-10 | NeurOne Software Engineering | **§2 "Safety notices" (the user's ruling on `OI-PRIV-106`): a recall comes as an update of the app through the app store, and the owner chooses whether to install it; once installed, the app runs no session on a covered helmet until the recall is dealt with: a firmware fix only once the helmet confirms the new firmware is running, any other fix once the warranty owner (or whoever has a helmet with no registered owner) confirms it in the app, kept on the helmet; a helmet used on its own, or with a device that is not updated, keeps working; once a recall is dealt with, the app sends NeurOne a record of it when it next has a connection, and the helmet never waits for it. The helmet no longer sends NeurOne a signed record before it can be used.** |
| 9 | 2026-12-13 | NeurOne Software Engineering | **§10: new bullet, deleting your recordings: it removes them from the device and from the folder backups the app can open, and does not reach the headset's copies, a folder the app no longer uses or a provider's bin (the principal's ruling on `OI-PRIV-80` (2), 2026-12-11).** |
| 10 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
