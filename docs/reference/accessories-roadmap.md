# Optional Accessories + Companion Software (provisional specs)

> Relocated from CLAUDE.md Rev 32 §3b to slim the always-loaded core. This is the authoritative content for provisional accessories. Referenced from CLAUDE.md → Document Map.
>
> **⚠ This file holds accessory *specifications*, not their relative priority.** The ordered priority
> set covering every accessory and companion-software item — and, more importantly, the **ranking
> criterion** that places a new one without re-opening the list — is `docs/np_acc_priority_001.md`
> (`NP-ACC-PRIORITY-001`). Rank numbers quoted below are that document's; **do not change one here.**
> It also covers items specified elsewhere (consumables, the shade and lens options, the 1064 nm
> smart module, cervical tcVNS), which is why it is a separate document rather than a section of
> this one.

## 40Hz Vibrotactile — Mastoid LRA Pad (provisional)

Accessory intended to deliver 40Hz somatosensory stimulation at the mastoid, in time with the 40 Hz audio channel. *(The design was first described as aligned to the Tsai lab (MIT) GENUS multi-sensory protocol. That is not a claim: the Tsai lab's tactile work is whole-body vibration in mice, and no human GENUS protocol has a tactile arm.)* **Provisional. Release gate decided 2026-12-07 (`NP-ACC-PRIORITY-001` `OI-ACC-10`, closed): a wellness accessory that makes no outcome claim, released once three internal gates pass, namely the bench (`OI-ACC-11`), limits and the risk file (`OI-HLIM-15`, `OI-ACC-12`), and a NeurOne tolerability and entrainment study (`OI-ACC-12`). Hardware provision in first revision at zero tooling cost.**

- **Actuator:** Linear resonant actuator (LRA), 8–10mm diameter, e.g. Jinlong JMC0834 or equivalent. LRA preferred over ERM: precise frequency control, low distortion, flat resonance profile at 40Hz drive. **⚠ Probably not achievable as written (`OI-ACC-11`):** coin LRAs of this class resonate at about 150–240 Hz and respond only near resonance, so none has a flat profile at 40 Hz. A 40 Hz-resonant voice-coil exciter is the likely class.
- **Driver IC:** Texas Instruments DRV2605L (I2C, open-loop mode). Open-loop drive at 40Hz ± 0.5Hz with amplitude control via gain register. No resonant frequency tuning required (drive frequency set in firmware, not actuator resonance). **⚠ Unverified (`OI-ACC-11`):** read from the 7-bit `OL_LRA_PERIOD` register (× 98.46 µs), the slowest open-loop drive is about 80 Hz, and closed-loop mode follows the actuator's own resonance. The ± 0.5 Hz tolerance has no derivation (`UC-068`).
- **Placement:** Posterior temporal / mastoid process. Rationale: (1) direct bone coupling to skull — better transmission to somatosensory cortex than wrist; (2) adjacent to temporal lobe somatosensory representation; (3) compatible with existing temporal stability wing anchor — no new shell tooling required if anchor boss provisioned at first cut.
- **Output spec:** 0.6–1.2G peak acceleration at skin surface (DRV2605L gain register configurable); 40Hz ± 0.5Hz; duty cycle 100% continuous (20-minute session target). The acceleration range has no derivation (`UC-258`), and the pad has no health limit of any kind (`OI-HLIM-15`).
- **Form factor:** 30mm diameter silicone overmoulded pad; clip attachment to temporal wing; 3-pin pogo or JST connector to hub accessory port. Shore 30A silicone contact face for comfort.
- **Power draw:** ~80–120mW continuous. Supplied from hub accessory port (existing 500mA capability).
- **BOM estimate:** LRA $1.50–2.50 + DRV2605L $1.20–1.80 + PCB/passives $0.50 + silicone housing $0.80–1.20 = **$4–7 total per pad**. Pair (bilateral option): $8–14.
- **Retail accessory price (projected):** $49–79 per pad / $79–119 bilateral. **A projection, not a price:** no new price may be set before `OI-HEXTILE-06` (`OI-COST-10`, CLAUDE.md §2).
- **Firmware:** 40Hz square-wave drive pattern; session start/stop synchronized with audio/visual 40Hz channels via hub; amplitude ramp 2s up/down (comfort). The goggles refuse 40 Hz photic driving until the Oz detector is built (`REQ-FWHUB-65`), so on T1 today the pad can pair only with 40 Hz audio. The hub driver is a stub (`NP_HUB_SLOT_VIBROTACTILE`).
- **Marketing note (not approved; the Watch app is retired, and the pad's copy is bound by `marketing-notes.md`):** Apple Watch sync app is available as a free companion — but the mastoid pad delivers results the Watch cannot. Key differences: mastoid placement couples directly to skull (vs wrist-to-brain soft tissue attenuation); 40Hz ± 0.5Hz locked precision (vs uncharacterised Taptic Engine output); hub-powered (vs Watch battery drain from 20 min continuous haptics). Message: "Use the Watch app as an extra layer — for the full experience, the pad is what delivers it." See marketing-notes.md for full draft copy.
- **Status:** PROVISIONAL, **release gate decided 2026-12-07** (`NP-ACC-PRIORITY-001` `OI-ACC-10`, closed; the principal with Product and Clinical). The pad is released as a wellness accessory that makes no outcome claim once (1) the bench shows 40 Hz ± 0.5 Hz from the selected actuator (`OI-ACC-11`), (2) it has limits (`OI-HLIM-15`) and its vestibular hazard is in `NP-RM-001` (`OI-ACC-12`), and (3) a NeurOne tolerability and 40 Hz entrainment study at the mastoid passes (`OI-ACC-12`). No human outcome evidence gates it, because none could be claimed on T1. The review found no sham-controlled human trial of 40 Hz tactile stimulation with a clinical endpoint (`OI-ACC-10` records the sources). The former rule (release within 6 months if HOPE Phase 3 was positive) did not fire. HOPE (Cognito Therapeutics, n=673) missed its primary endpoint on 2026-11-16. Spectris is light and sound only, so the trial never bore on a 40 Hz tactile pad. Hardware anchor boss in temporal wing tooling at first cut (zero incremental tooling cost), retained and marked inactive until the gates pass (`NP-TOOL-SHELL-002` S2-F01, `OI-TSHELL2-08` closed).
- **Priority: rank 1 of 19** — `NP-ACC-PRIORITY-001` §5, class **C1 (access)**: the 40 Hz somatosensory channel exists nowhere else on the platform, and watchOS has no continuous-waveform haptic API to substitute for it. **The anchor-boss provision does not wait on HOPE** (`NP-ACC-PRIORITY-001` §7): the provision is free at first tooling cut and the retrofit is not, so it should be made whichever way the trial reads out. That is an argument for a provision already described here, not a change to it.

## Thermal Remote-Sink Accessories (provisional) — TEC base-station chiller · hip ice pack

Two optional accessories that move the thermal sink off the head, from `NP-THERM-COOL-001` §6.7.
**Optional purchases, never required**; the device is complete and safe without either. Both attach to
the hub heatsink that the BN-boss conductive via already terminates in, which sits **outside** the EMF
envelope — so neither crosses the shield and neither is gated on `OI-THCOOL-06`.

**Priority (principal decision, 2026-08-30, D-3): the chiller ranks ABOVE the ice pack, on value
delivered.** The reason is `NP-THERM-COOL-001` §6.7.1: cooling raises only the `thermal` term of
`min(electrical, thermal, dose)`, and on a 45 W brick the **electrical** term binds first at 6.4 tiles.
The chiller arrives with a mains base station, so it raises both terms; the ice pack raises only one.

| | **TEC base-station chiller** (higher priority) | **Hip ice/PCM pack** (low priority) |
|---|---|---|
| Power source | mains, in a separate base station | USB-C, including a power bank |
| Draw | 56 W at 6 tiles · 188 W at 20 | ~1–2 W (pump only) |
| Autonomous operation | not possible | **preserved** |
| **What it buys** | **ambient envelope + concurrency** (shorter cascades) | **ambient envelope only** |
| Capacity | continuous | 182 g ice per 30 min at 6 tiles; a depleting budget |
| BOM (estimate) | $33–71 | $52–107 |

- **Siting:** mains hardware goes in a **separate attached base station**, never in the head-worn
  assembly or the occipital-arch hub — `NP-PWRSRC-001` §8. The ice pack is worn at the hip; liquid, not
  air, carries the heat to it (a 4 mm line at 0.13 m/s does the work of a 20 mm duct at 7.8 m/s).
- **The clinic argument is dose, not time.** Raising concurrency shortens cascades, and cascading is
  what creates the only real thermal-injury exposure in the document set (`NP-PWRSRC-001` §5.5, 292
  CEM43 on Vascular Baseline). See `NP-THERM-COOL-001` §6.7.2.
- **Binding constraint — anti-fog, not cooling.** The scalp gap's dew point is ~31 °C, so the module
  face must stay in a ~32–42 °C band and a thermostatic tempering valve is mandatory. `NP-ENV-001` §5
  provides no live RH sensor; `OI-THCOOL-11` tests whether the existing dual-PD fouling discriminator
  already detects condensation onset.
- **The session planner must detect cooling state, not be told it** (`NP-THERM-COOL-001` §6.8).
  Fail-safe per `SR-FAN-06`; a manual declaration may lower a ceiling, never raise one.

> ### ⚠ Marketing constraint (binding, principal decision 2026-08-30)
>
> **All marketing claims must be honest, so the ice pack is to be marketed only for what it does.** It
> extends the **ambient envelope** — the device runs in a hot room instead of derating or blocking
> above +43 °C. It does **not** shorten sessions on a 45 W brick, because electrical binds before
> thermal there. **The session-time claim belongs to the base-station chiller alone.**
>
> Marketing the ice pack as a time-saver would be selling a source that changes nothing, which is the
> prohibition `NP-PWRSRC-001` §12 sets out. This applies to copy, packaging, the store page and the
> in-app upsell alike.

- **Status:** PROVISIONAL. On the roadmap, priority as above — now placed against the whole set:
  **chiller rank 5 of 19** (class **C2**, binding relief — the only C2 item in the document set) and
  **ice pack rank 15 of 19** (class **C4**, envelope), `NP-ACC-PRIORITY-001` §5. D-3's own reasoning
  is what the criterion generalises, and §4 of that document re-derives this pair from the criterion
  as its falsification case — including D-3's "low", which lands at 15th with only the two lens
  options, the Watch app and the deferred fit-over goggle below it. `D-2` (whether the sealed pneumatic loop is in scope at all) is
  separate and was decided out of scope on 2026-08-30; `OI-THCOOL-06` closed with it.

## Apple Watch Sync App — RETIRED (2026-10-21)

> **RETIRED.** The principal retired the Apple Watch app on 2026-10-21 (`NP-APP-ROADMAP-001` Rev 9). Nothing below is planned or built; the page is kept as the record (`CLAUDE.md` §18). The 40 Hz somatosensory channel is the mastoid LRA pad above, which never depended on the Watch.

Companion watchOS app extending NeurOne session experience to Apple Watch. Three sync channels. Does **not** replace purpose-built NeurOne hardware for any therapeutic function — supplements it.

- **Communication:** BT 5.3 LE (hub already has BT radio, antennas in hub); WatchConnectivity framework via paired iPhone app; session sync protocol over BLE GATT custom service.
- **Channel 1 — Haptic sync:** watchOS Core Haptics delivers 40Hz pattern in synchronization with NeurOne hub session clock. Adds wrist somatosensory channel on top of mastoid LRA pad. Not a standalone therapeutic — supplement only. Caveat in app: "Works best with NeurOne mastoid vibrotactile accessory."
- **Channel 2 — Audio sync:** Watch app plays binaural beats / isochronic tones / breathing pacer audio through AirPods or earphones paired to Watch, synchronized to hub session. Useful when user wants bone conduction reserved for breathing cue while earphones handle binaural beats, or for sessions away from the hub speaker range.
- **Channel 3 — Visual sync:** Watch display shows 40Hz visual flicker (reduced brightness, GENUS-compatible) or EMDR left/right indicator arrow synchronized to goggle session. Also: session status, coherence score live feed, HRV biofeedback breathing ring (complementary to app display for wrist-glance UX).
- **Additional Watch functions:** Session timer + haptic end-of-session alert; protocol selector (basic, without phone); quick impedance check result notification; consumable low reminders.
- **Regulatory note:** All Watch-delivered functions are declared as session monitoring / user interface aids, not therapeutic delivery. Therapeutic claims attach to NeurOne hardware only.
- **BOM delta:** $0 hardware. Software development cost only.
- **Priority: rank 18 of 19** — `NP-ACC-PRIORITY-001` §5, class **C5 (experience)**. The class is set by this page's own regulatory note above and `NP-APP-ROADMAP-001` §6 — every Watch-delivered function is declared session monitoring / user-interface aid, not therapeutic delivery, which forecloses the four higher classes. Highest reach in its class and $0 hardware BOM; capability class is the primary key and neither is a tie-break against it.
- **Status:** RETIRED 2026-10-21 (was PROVISIONAL). Added to Year 1 iOS app development roadmap (NP-APP-ROADMAP-001 Rev 1 — Issue #32). Develops in 4 phases post-core-app-launch: Phase 1 session status + HRV breathing ring (Month 1–2), Phase 2 audio sync (Month 3–4), Phase 3 haptic sync 40Hz (Month 4–5), Phase 4 40Hz visual flicker (Month 6+, blocked on OI-WA-02 screen brightness characterization ≥100 nits at 40Hz). See `docs/np_app_roadmap_001.md`.

## Fit-Over Goggle Assembly (DEFERRED — not on the development plan)

A goggle assembly sized to be worn over the user's own glasses. **Specified so the option is on the
record; deliberately not being built.** Full concept specification, including the requirements and
what it would cost in currently-locked constraints: `docs/np_hw_fitover_001.md`
(`NP-HW-FITOVER-001` Rev 1).

- **The decision (principal, 2026-09-14):** users who want correction while wearing the goggles
  **buy prescription lenses for the goggle assembly** — the S3 Rx path, already supported by the
  Tier A optician network. **There is no intent at this time to build a fit-over assembly**, and it
  will not be implemented without specific user requests for it.
- **Priority: rank 19 of 19 — bottom of the set**, class **C5**, `NP-ACC-PRIORITY-001` §5. It
  unlocks nothing: access to the visual modality already reaches this cohort via the S3 insert, so a
  second route to it is convenience. It is also the highest-engineering-cost item in the set.
- **Gate: EXTERNAL — demand.** Recorded, never ranked (`NP-ACC-PRIORITY-001` §3.3).
- **Two findings make this a design decision rather than a scheduling one**, and both are safety
  rather than sizing. A user-supplied spectacle lens sits **inside** the 940 nm IR eye-open interlock
  path — where a snap-on shade never does, because shades mount outboard and the sensor looks inboard
  — so an unknown coating could read as a **false eye-open**, the permissive direction on a Class C
  interlock. And Invisible Retinal Light Therapy (IRLT) meters a retinal NIR dose through an optic whose 808–830 nm transmission is
  undisclosed and uncharacterised, which is a metered *emission*, not a metered dose;
  `NP-HW-FITOVER-001` §5.2 recommends **withdrawing IRLT** on such an assembly. The deferred
  alternative is therefore **capability-negative** against the committed one.
- **It forecloses nothing by waiting** — a separate assembly needs no first-cut provision, unlike the
  mastoid-pad anchor boss above. Deferring costs nothing that cannot be recovered.
