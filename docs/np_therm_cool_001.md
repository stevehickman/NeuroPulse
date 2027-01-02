# Cooling Architecture Options for the Sealed Cavity — Airflow, Liquid, Stored Coolth, and the Ambient Lever

**Project:** NeurOne

**Document:** NP-THERM-COOL-001

**Revision:** 21

**Date:** 2027-01-02

**Status:** DRAFT — DESIGN STUDY. Not a tooling, firmware or release baseline. Modifies no locked section and changes no safety requirement.

**Effective Date:** —

**Author:** NeurOne Systems Engineering

**Approved By:** — (pending design review)

**References:** [NP-THERM-CFD-R1-001](np_therm_cfd_r1_001.md) Rev 1 (§2 the resistance network, §3 the inward-flux ceiling, §5 BN-boss export study, §5.3 findings, OI-R1-01…05); [NP-THERM-CFD-001](np_therm_cfd_001.md) (BC spec, case matrix); [NP-THERM-CFD-C2-001](np_therm_cfd_c2_001.md) (§2 stack-up, §7 the 1D network); [NP-THERM-BEZEL-001](np_therm_bezel_001.md) (THERM-1 coupling, the 0.6–1.0 mm scalp gap); [NP-REQ-FANHEALTH-001](np_req_fanhealth_001.md) (SR-FAN-01…06, Path B1); [NP-PWR-BUDGET-001](np_pwr_budget_001.md) Rev 3 (§3.2 aggregate estimate, §3.3 the three levers, OI-PWR-01/08); [NP-PWRSRC-001](np_pwrsrc_001.md) Rev 1 (§4.1 the cavity wall, §7.0 coverage 2/23); [NP-HEX-ZM-001](np_hex_zm_001.md) (§5.1–5.3 two-bowl shell, §5.3a rim slot, §5.3c posterior boss, §5.3d mu-metal continuity); [NP-DRV-SHELL-002](np_drv_shell_002.md) Rev 2 (§4.3 one aperture, segregated returns); [NP-ENV-001](np_env_001.md) (§1 two envelopes, §2 survival, §5 humidity survival-only); [NP-ENV-OPRANGE-001](np_env_oprange_001.md) (§1 the derate definition, §2 per-modality ambient bounds); [NP-FW-POE-001](np_fw_poe_001.md) (§3 the POE block, §5 the min() rule, §6.1 the hard-edge hysteresis — the consumers of §7.4); [NP-PWR-BUDGET-001](np_pwr_budget_001.md) Rev 3 §3.4 (the efficacy floor); [NP-PWRSRC-001](np_pwrsrc_001.md) Rev 1 §5.5 (CEM43 and time-at-ceiling); [NP-DT-001](np_dt_001.md) Rev 2 (DI-SAFE-13); [NP-HELMET-GEOM-001](np_helmet_geom_001.md) (§2 radial stack, §8 THERM-1a gate); [CLAUDE.md](../CLAUDE.md) §4.2 (42/62 °C interlocks), §4.3 (EMF stack), §4.5 (power); [IEC 60601-1](https://webstore.iec.ch/en/publication/67497) (42 °C applied part); [`scripts/check-thermal-network.ts`](../scripts/check-thermal-network.ts) (§17 the derate semantics, §18 the hysteresis sizing); [`firmware/safety_mcu/src/np_thermal_interlock.c`](../firmware/safety_mcu/src/np_thermal_interlock.c) + `np_safety_config.h` (the 62/55 °C junction re-arm precedent §7.5.1 declines to copy)

**Related Issues:** —

**Gate:** No gate. D-1, D-2, D-3 and D-4 are all **decided** (2026-08-30/31 and 2026-09-02/03); raises `OI-THCOOL-01…21`, of which `OI-THCOOL-16` and `OI-THCOOL-17` are closed and `OI-THCOOL-21` is re-baselined (Rev 16) but held open on `OI-SINK-10`. **`OI-THCOOL-06` was closed 2026-08-30 and REOPENED 2026-09-20 against the posterior-boss collar** (principal direction) — it is BLOCKING again, on `OI-EMCCAV-10` and MECH-1's boss cut.

**IEC 62304 Class:** — (analysis document; no code changed). No SR-FAN requirement is altered.

**Supersedes:** None — new document.

**Parent Document:** NP-THERM-CFD-R1-001

---

> **⚠ 2026-12-30: the helmet this document was worked for is replaced** ([decision log](status/completed-decisions.md),
> 2026-12-30): one shell with a light socket frame in place of two bowls, and one flat hexagon, 45 mm across flats, in
> 31 sockets in place of ~80 domed 40 mm ones, as helmet version 2 after people have worn a trial shell. It is
> calculated, not built. The heat path here (module, socket, gap between the bowls, outer bowl) is the older one. No
> figure is recomputed, and none may be quoted for the new helmet until Thermal re-runs it. The 42 °C and 62 °C limits
> are unchanged. The cases at +35 °C and above are hotter than any room a module is to light in: the stop is +30 °C
> (decided 2026-12-31, not built; `NP-ENV-OPRANGE-001` §2).

> **Rev 16 (2026-09-23) — `OI-THCOOL-21` executed: the network is re-run with the Layer 4 absorber
> station deleted and the outer bowl re-lofted 3 mm (`REQ-CAV-04`, GitHub #391 / #407).** The outward
> path is **0.335 m²K/W** (was 0.410); every table in §4, §5, §6.7 and §6.9 now carries a **CURRENT**
> set, with the as-was rows kept beneath it and labelled **HISTORICAL** — D-2 was decided on them and
> the §2 note's *"2 mm of gap beats deleting the absorber"* only means something with the absorber in.
> The constants live in one exported place, `scripts/thermal-outward-path.ts`, and #403's
> `check-thermal-bowl.ts` now reads them (reconciled; every `NP-THERM-BOWL-001` figure reproduces).
> **`OI-THBOWL-05` answered:** (a) agreed — on the via network the foam term alone is worth ~0 (bowl
> +0.002 K there, face −0.02 K here), so the capability understatement Rev 13 described belongs to
> the no-via, per-area models below; (b) the current path is **0.335**, the decision record's figure;
> `NP-THERM-SINK-001` §3.1's foam at k 0.05 would give **0.350** on R1's film, and its `--validate` now
> asserts the 0.015 is exactly that k difference. **What changed, and what did not:**
>
> - **Scalp safety (§4) — nothing gets worse.** With the via, inward heat goes **7.9 % → 7.8 %**; with
>   no via, 78.8 % → 75.3 %. Every current inward fraction is at or below its as-was row. R1's own four
>   published operating points, re-run at 0.335, move **−0.01 to −0.03 K** at the face
>   (`check-thermal-multitile.ts` §2c), so every R1 temperature quoted in the set is a conservative bound.
>   **One exception is recorded, not adjusted:** in the lumped N1 network, above ~39 °C ambient (where
>   the room is hotter than a lightly-driven face) a less resistive outward path imports heat, and the
>   N = 1 max-ambient cells at `R_sink` 1.00/2.00 fall by 0.05/0.11 K. All are ≥ 39.9 °C, above the
>   +35 °C block, so no verdict moves.
> - **§5's aggregate ceiling rises 1.22×** from the deletion alone (6.0 → 7.3 tiles on the calibrated
>   yardstick). The ranking of the options is unchanged. **The shield-safe stack still beats the
>   shield-breaching one, but by less:** RE (the old RFE, with no absorber left to specify) 3.19×
>   against X's 2.68× over the current baseline — **19 % ahead, down from 60 %** — because the deletion
>   helps the ventilated row too. On `NP-THERM-CFD-N1-001`'s coupled lattice the same comparison is RE
>   1.39× against X 1.30× (was 1.36× against 1.17×).
> - **D-2's ranking is unchanged and the static stack's lead WIDENS:** GE (was GFE) **60.6 tiles vs RE's
>   23.4, 2.6×** (was 40.6 vs 19.7, 2.1×). **The GFE 6.77× becomes GE 8.26×** over the current baseline
>   (10.12× on the as-was yardstick) — a ratio of a model `OI-PWR-08` bounds to N ≤ 8, so read it as an
>   order, as before; on the coupled lattice GE still clears all 80 sockets. The rows RF and GF
>   **collapse** into R and G: there is no station left to specify thermally. §6.9.1's full-area
>   optimism grows 1.12× → 1.18×, because the gap is now a larger share of what is left.
> - **§6.7.1's conclusion is unchanged**: on the 45 W brick electrical still binds at 6.4 tiles. The
>   conservative end of the thermal band rises 4.4 → 5.4 tiles; the mains-station cooled figure falls
>   25.8 → 25.1, because the deletion banks part of the chiller's gain in the uncooled baseline.
>   §6.7.2's cascade reduction becomes 3.9× (~75 CEM43) from 4.0× (~73).
> - **⚠ FLAGGED — `OI-SINK-10`, to the principal.** The per-area network above cannot see it, but the
>   re-loft that moved with the deletion also moves the **exterior skin** 3 mm inward. In
>   `NP-THERM-SINK-001`'s model, where the via terminates on that skin, the rejecting area falls
>   **4.6 %**, `SPEC-SINK-01` rises **1.08 → 1.14 K/W**, and the net effect on the scalp is **worse,
>   not better**: max face at N = 6 on the library floor **+0.2 K** (40.7 → 40.9 °C), the occlusion
>   fraction at which that case crosses 42 °C falls **0.72 → 0.64**, and the bare-shell floor ceiling
>   drops 2 → 1 tile. The attribution is clean — removing the foam alone moves the face −0.02 K; the
>   smaller exterior alone moves it +0.19 K. **No limit is changed** (the 42 °C interlock and Path B1's
>   face NTC still cover the hazard), and this revision does not decide whether that trade is
>   acceptable: it is a consequence of the binding re-loft that `NP-EMC-CAV-001` §8.2's per-area
>   0.335 did not price. See `NP-THERM-SINK-001` Rev 3 §3a.
>
> **Still open under `OI-THCOOL-21`: `OI-SINK-10` only.** `OI-EMCCAV-07`, which the issue ties it to, was
> answered by `NP-THERM-BOWL-001` (Rev 14 above) — whose "post" cases hold R1's exterior and so do not
> include the area term either; its coil and bowl figures are therefore slight under-estimates for the
> re-lofted design, recorded in `check-thermal-bowl.ts`'s header. `OI-THCOOL-04` stays closed; no
> SR-FAN requirement moves.

> **Rev 15 (2026-09-23) — `OI-EMCCAV-11` (GitHub #404): the fluxgates are not in the inter-bowl gap.**
> §6.9.1 said *"§5.3c puts the fluxgate magnetometers there"*, and §5.3(c) never did. The sensor body is
> on L1, inboard of the gap (`NP-HEX-ZM-001` §5.3(c), which owns the siting). §6.9.1 now carries a dated
> correction, and `OI-THCOOL-15`'s *"fluxgate keep-outs"* is annotated: **no fluxgate keep-out is
> specified**, and whether one is needed is an EE decision (`NP-EMC-CAV-001` §8.6.1). No number in this
> document changes. The pad's *electrically insulating, non-magnetic* constraint stands, because it is a
> material rule and does not depend on where the sensor is.

> **Rev 14 (2026-09-23) — `OI-EMCCAV-07` answered by `NP-THERM-BOWL-001` (GitHub #403); one hand-off
> to `OI-THCOOL-21`, no figure here changed.** On `NP-THERM-SINK-001`'s via network the deletion moves
> the outer bowl **0.002 K** and the admissible drive by **< 0.01 W**, because the via runs in parallel
> with the station. So `OI-THCOOL-21`'s *"every capability figure is understated"* holds for this
> document's **no-via** models (§5's 1/R_out ceiling, BASE), not for the network of record. The record
> also carries the foam at 0.075 here and at 0.060 in `NP-THERM-SINK-001` §3.1, so the post-deletion
> path reads **0.335** or **0.355**. Both go to the re-baseline as `OI-THBOWL-05`.

> **Rev 13 (2026-09-23) — the Layer 4 absorber station is DELETED (`REQ-CAV-04` taken by the principal,
> GitHub #391), with the 3 mm outer-bowl re-loft binding.** §2's 0.075 m²K/W term (18 %) leaves the
> outward path, which becomes **0.410 → 0.335 m²K/W** (`NP-EMC-CAV-001` §8.2). Consequences here:
> **`OI-THCOOL-04` is CLOSED** — there is no station to specify thermally, and §6.3's ceramic-filled
> substitution survives only as `OI-EMCCAV-08`'s fallback; **`OI-THCOOL-15` loses its counterface
> sub-question** — the gap pad now presses against the rigid Pd-polyester/mu-metal/CFRP bowl, not
> compressible foam (§6.9.1's *"local omission"* and *"one part"* options are moot); and **row 1 of §8's
> action list is done by deletion rather than substitution.** What this revision does **not** do is
> re-run the network: `scripts/check-thermal-network.ts` and every §4/§5/§6 table still carry the
> as-was 0.410 baseline, because those numbers are cited downstream and re-baselining them is analysis,
> not an edit. **`OI-THCOOL-21`** carries it, together with `NP-EMC-CAV-001`'s `OI-EMCCAV-07` (the heat
> that now lands in the outer bowl, beside the mu-metal and Helmholtz coils). The §2 and §6.3 notes
> below are kept as written, in the tense of their date.

> **Rev 12 (2026-09-20) — `OI-THCOOL-06` REOPENED by principal direction, against the posterior-boss
> COLLAR rather than the pneumatic loop.** Rev 10's closure (2026-08-30, by D-2) was correct on its own
> terms — the item was BLOCKING only on the pneumatic loop's penetration of the posterior boss, and §6.9
> put that loop out of scope. **Its reopen trigger was not.** *"Reopen only if the loop is revived"*
> scoped the item to a **consumer** rather than to the thing measured, which is **ELF magnetic leakage
> through a formed mu-metal chimney collar at a penetration**. Two things need that number and neither is
> pneumatic. **(a) The collar exists either way** — `NP-DRV-SHELL-002` §4.3 routes the whole module
> interconnect (**216 pins in 20 tail groups** plus the fluxgate/coil harness) through that **one
> aperture**, so mu-metal continuity is interrupted at the boss whatever its geometry, and
> `docs/reference/hardware-detail.md` §4.3's **D3** makes that continuity load-bearing for Layer 2.
> **(b) An outward emboss adds a distinct question** — `NP-EMC-CAV-001` §8.6.3 recommends embossing the
> boss **outward** to decouple the inter-bowl Gap from it (`FLUSH-1`'s prize), and drawing mu-metal over
> a local dome **work-hardens it**, with **no re-anneal possible after lamination** to PETG and CFRP —
> trading Gap millimetres for a local permeability dip in exactly the layer D3 depends on. Scope is
> **ELF, below ~100 Hz, where waveguide-below-cutoff does not apply**, so it is a fluxgate/Helmholtz
> bench and **not** the VNA sweep `EMF-1a`–`EMF-1d` use; it rides the `EMF-1` fixture as **`EMF-1e`**.
> **BLOCKING again**, on `OI-EMCCAV-10` (boss projection direction) and on MECH-1 cutting the posterior
> boss — the same time-box `NP-DRV-SHELL-002` §4.3 already sets. The 2026-08-30 closure row and the
> original text are **retained struck-through** per `NP-CONV-001` §4; §6.1's, §6.9's and §8's "no longer
> needed" / "closed with it" statements are marked superseded **in place** rather than rewritten.
> **No figure in this document changes and no decision is reversed** — only the item's status and scope.

> **Rev 11 (2026-09-08) — one Rev 10 claim is withdrawn, and the gap it papered over is raised as
> `OI-POE-09`. No decision changes.** Rev 10 sited the efficacy-floor refusal in SW-02 at **Class B**
> (§7.4.4) while `OI-THCOOL-16`'s hysteresis latch, specified one revision earlier, is **Class C**
> (`NP-FW-POE-001` §6.1: *"the latch is SW-01 state"* — written when every hard edge was Class C).
> Rev 10's `NP-FW-POE-001` §4 step 4 bridged that by asserting a floor refusal *"sets the §6.1 latch
> … exactly as a thermal denial does"*. **That mechanism is specified nowhere, and the assertion is
> withdrawn.** It is not a safety defect — setting the latch only ever restricts — but a Class B write
> into Class C state needs a segregation argument, and the alternative (one latch per class) costs
> §6.1's *"one boolean and one timer"* property. **The choice is real and unmade**, so step 4 now
> records the gap instead of assuming past it. `OI-POE-09` also asks whether **Δ = 1.0 °C is the right
> band for this edge at all**: §7.5.1 sized it on ADC representation, thermostat differential and
> re-arm wait — none of which is about dose — and carried onto the floor edge it buys 1.8× the floor
> at 40 J/cm², 2.2× at 60 and 3.4× at 120, defensible in every row but inherited rather than chosen.
> **D-4, the band endpoints and every figure in §7.4 stand unchanged.**
>
> **⚠ 2026-09-15 — `OI-POE-09` is CLOSED** (`NP-PWR-THERM-001` §10). The gap Rev 11 recorded rather
> than assumed past is answered in both halves: **two independent latches, one per IEC 62304 class**
> (PWRTH-D-5) — a Class B write into Class C state is the same coupling §7.4.4 refused, through a
> narrower aperture — and the efficacy edge gets **its own band, chosen in dose**:
> `Δ = max(1.0 °C, 50/D °C)`, i.e. ≥ 2.0× the floor on re-admission (PWRTH-D-6). §7.5.1's Δ = 1.0 °C
> is unchanged for the **thermal** edge and unchanged for every protocol above 50 J/cm² on the
> efficacy edge; what changes is that it is now *chosen* there rather than inherited. **No figure in
> §7.4 or §7.5 moves, and D-4 is untouched.**
>
> **Rev 10 (2026-09-03) — D-4 decides the derate semantics Rev 8 raised: the session length is
> FIXED, dose scales with duty, and the ramp is clamped at the efficacy floor and refuses below it.
> `OI-THCOOL-17` closes; §7.4 is rewritten from a proposal into a decision.** Rev 8 stated two
> readings of *"linear duty derate"* and said neither was free. It is settled the way Rev 8 proposed,
> but on a reason Rev 8 did not have: **the dose-preserving reading is not merely expensive, it
> breaches the one thermal-injury line the document set draws.** `scripts/check-thermal-network.ts`
> §17.2 puts a 20-minute 60 J/cm² protocol, extended to hold dose, at **25 CEM43 at 34 °C and 50 at
> 34.5 °C — past `NP-PWRSRC-001` §5.5's 40 CEM43 concern line in a single session** — because the
> derate band is by construction the region where the face is held at the 42 °C interlock, and
> extension multiplies time there by 1/duty. Fixed length holds it at **5.0 CEM43 anywhere in the
> band.** That is decisive rather than a trade, and it is §5.5's own finding one level down: the
> interlock caps temperature and says nothing about how long the face may stay there.
>
> **The clamp.** Derate down the shared curve to the duty at which the protocol reaches
> `NP-PWR-BUDGET-001` §3.4's 10 J/cm² floor, then **refuse** — never derate below it. Effective block
> becomes per-protocol (33.8 / 34.2 / 34.6 °C at 40 / 60 / 120 J/cm²), costing **at most 1.3 °C** off
> an envelope §7.2 already records as ~8 °C more conservative than the physics requires.
>
> **Three things Rev 8 did not see, each recorded rather than left to be discovered.**
> **(i) Rev 7's "one curve for every module" survives intact** — the duty curve is unchanged and
> still shared; only *where a protocol stops walking down it* is per-protocol, so `OI-OPR-01`
> specifies one curve plus a termination rule, not a family of curves.
> **(ii) The floor clamp must NOT enter the Class C gate**, which is where `OI-THCOOL-17` assumed
> protocol dose was needed. Running a sub-threshold session is ineffective, not hazardous, so by
> `NP-ENV-001` §4's own class rule it is not a safety bound; siting it in SW-01 would put an efficacy
> computation inside the certified boundary and re-open it every time the floor is revised. It is a
> **non-dismissible Class B refusal** in SW-02/SW-03, and `NP-FW-POE-001` §1's load-bearing property
> is untouched. **(iii) The clamp inverts dose ordering** — a 120 J/cm² protocol runs in a *hotter*
> room than a 40 J/cm² one — which is correct but reads backwards, and makes the only honest advice
> at a refusal *"a higher-dose protocol may still run."* `OI-THCOOL-18`.
>
> **`OI-THCOOL-16` needs no reopening, and Rev 9 is why.** §7.5 anchored its rule on
> `T_block_eff = min(TABLE_block, POE_block)` rather than on the constant +35 *precisely so it would
> hold whichever way this item landed* — so the efficacy-floor edge inherits the 1.0 °C band and the
> terminate-never-pause rule for free, and §7.5's conditional *"if `OI-THCOOL-17`'s efficacy clamp is
> adopted"* is now simply the case. It also **answers a question this decision would otherwise have
> raised**: what happens when ambient crosses the floor edge mid-session. It terminates. New
> `OI-THCOOL-18` (HFE), `OI-THCOOL-19` (the dose input and its integrity), `OI-THCOOL-20` (T2 research
> protocols that are sub-threshold by design). **No number in §2–§6 changes; the band's endpoints are
> untouched.**
>
> **Rev 9 (2026-09-02) — `OI-THCOOL-16` CLOSED. New §7.5 specifies the hysteresis on the ambient hard
> edges: Δ = 1.0 °C, anchored on the *effective* block rather than on 35.0, and applied as a raised
> admission bar rather than a hold-off.** Three independent bounds land on the same number — the shipped
> sense path can only express whole degrees, a room's own thermostat differential is 0.5–1.0 °C so
> anything finer sits inside the room's oscillation, and the band is charged to the user as a 20–60 min
> wait. **The junction interlock's 7 °C band is explicitly not the precedent**: that is a reactive fault
> where over-cutting is free, this is an admission gate where the band is a lock-out. Two structural
> results: a mid-session crossing **terminates** the session rather than pausing it, which removes every
> automatic re-entry path and makes chatter impossible by construction; and because the rule is written
> against `T_block_eff`, **it holds whichever way `OI-THCOOL-17` lands, so 16 closes without waiting for
> 17.** Normative encoding in `NP-FW-POE-001` §6.1 (new). **No envelope number changes**; the block stays
> at +35 and the latch can only ever be more restrictive.
>
> **Rev 8 (2026-08-31) — the shared band's derate semantics are unspecified, and under the reading
> actually written it reopens the failure mode D-1 was built to close. New §7.4 states the question and
> proposes an efficacy-floor clamp.** `NP-ENV-OPRANGE-001` §1 specifies *"linear duty derate"* — duty
> scales, and **nothing says the session extends to compensate**. Under that reading a fixed-length
> session delivers proportionally less dose, and above roughly **34.2 °C** (a 60 J/cm² protocol) it
> falls below `NP-PWR-BUDGET-001` §3.4's efficacy floor: **the device runs to completion and cannot
> work.** That is precisely what the D-1 chain removed at Rev 6 and the shared band silently brought
> back, in a ~0.8 °C sliver. The alternative reading — extend the session to hold dose — preserves
> efficacy but turns 20 min into 100 min at 34 °C, and time-at-ceiling is what drives CEM43. **Neither
> reading is free, so the semantics must be chosen, not inherited.** §7.4 proposes clamping the derate
> at the efficacy floor and blocking there instead of ramping to zero. New `OI-THCOOL-17`; `OI-OPR-01`
> is scoped accordingly. **No number in §2–§6 changes; the envelope itself is untouched.**
>
> **Rev 7 (2026-08-31) — one shared thermal envelope for the whole product line: full dose ≤ +30 °C,
> derate +30 → +35, block > +35, on every helmet module and the intranasal probe.** Principal
> direction — *"consistency makes products easier to understand."* T2-D's numbers were adopted
> wholesale, since it was already the tightest and a shared envelope must be the intersection of what
> every module can do. **One sentence now describes the thermal envelope of the entire product line,
> at any tier, in any configuration.**
>
> **Two consequences, stated rather than left to be discovered. (i) T1's full-dose ceiling tightens
> +35 → +30** — a real capability reduction, deliberately more conservative than the physics requires
> (§7 puts T1-std's full-dose ceiling at 37.9 °C), bought on purpose in exchange for one envelope
> instead of four. **(ii) `OI-OPR-01` is live again.** Rev 6 recorded the T1-A derate curve as *moot*
> because the band had zero width; the band is 5 °C wide again, so that curve must be specified after
> all — but **once, for every helmet module, rather than per module.** `OI-THCOOL-16` still applies to
> the block edge at +35.
>
> **Rev 6 (2026-08-31) — two changes. (a) T1 PBM block moves +38 °C → +35 °C to match T2, which
> collapses the T1-A derate band to zero width. (b) New §6.9.1 specifies the gap-pad geometry and
> corrects §6.9's full-area assumption.**
>
> **(a) Block alignment (principal).** T2-D already blocked at +35; T1 now blocks there too, so a
> customer upgrading T1 → T2 meets the same usage limit rather than a tighter one. **The consequence is
> that T1-A's derate band vanishes** — full dose held to ≤ +35 and blocking above it leaves no
> reduced-duty region. That is a simplification, not a loss: §7.2 records that the derate band was
> exactly where sub-threshold "completed" sessions could occur, and **`OI-OPR-01`'s T1-A derate curve
> becomes moot because there is no curve left to specify.** One new item: a hard cliff at a single
> temperature needs **hysteresis** so an ambient NTC sitting on +35 cannot chatter (`OI-THCOOL-16`).
>
> **(b) §6.9.1 — pad geometry, and a correction.** §6.9's 0.0022 m²K/W assumed a **full-area** pad. The
> cluster clamps, fluxgates and the bowl-separation requirement force a **discrete, boss-co-located**
> pattern instead. Modelled properly (§16 of the script), a realistic 20 mm pad per tile gives 22.7 %
> coverage, R_gap 0.0022 → **0.0094**, and the tile ceiling **40.6 → 36.3 — only 1.1× optimistic, not
> the ~5× a first estimate suggested**, because once the gap term is small the other terms dominate
> R_out. **D-2's conclusion is unaffected**: every coverage row from 10 mm up still beats the stirred
> gap's 0.067. Coverage, not pad conductivity, is the design variable.
>
> **Rev 5 (2026-08-30) — D-1 DECIDED: the T1-A PBM block threshold moves +43 °C → +38 °C, and with it
> all three principal decisions are closed.** Band becomes full dose ≤ +35, derate +35 → +38, block
> > +38, applied to `NP-ENV-OPRANGE-001` §2/§4/§5 where those rows are now **decided, not `†`
> provisional**. The decisive argument was **use case, not thermal** — there is no non-emergency reason
> to run the device in a room above +35 °C, so an envelope reaching +43 bought availability nobody
> wants, and paid for it with a derate band the design was never validated across (§7 puts T1-std's
> full-dose ceiling at 37.9 °C). A supporting benefit, recorded but not load-bearing: the old band's
> top approached `NP-PWR-BUDGET-001` §3.4's efficacy floor, where the device could report a finished
> session while delivering a sub-threshold dose — **a null session is indistinguishable from a real one
> to the person wearing it.** The derate *curve* within 35 → 38 remains `OI-OPR-01`.
>
> **Rev 4 (2026-08-30) — D-2 and D-3 both DECIDED by the principal; D-2's criterion retires the
> pneumatic loop.** D-2: *a sealed pneumatic loop is in scope only if it provides a real benefit, and
> one not obtainable by other means.* Applying that test (new §6.9) finds the benefit **is** obtainable
> otherwise, and better: the loop and a **static conductive gap bridge** attack the same 0.23 m²K/W
> stagnant-gap term, and a compliant ceramic-filled gap pad reaches 0.0022 against the stirred gap's
> 0.067. The full static stack reaches **40.6 tiles against the loop stack's 19.7 — 2.1× better with no
> blower, no tubes and no penetration.** So **§6.2's pneumatic loop is not in scope**, and
> **`OI-THCOOL-06` (the ELF bench measurement) is no longer needed** unless the loop is revived. *(**♻ Superseded 2026-09-20:** REOPENED against the posterior-boss **collar**, which exists whatever passes through it — the loop was never the only consumer. See the open-items table.)* New
> `OI-THCOOL-15` carries the mechanical question the pad now depends on.
>
> **Rev 4 (2026-08-30) — D-3 DECIDED by the principal. Both accessories are on the roadmap; the ice
> pack is LOW priority and the chiller HIGHER, ranked on value delivered; and the honest-claim
> constraint is now binding, not advisory.** The ice pack is to be marketed **only for what it does** —
> it extends the ambient envelope and does **not** shorten sessions on a 45 W brick (§6.7.1). The
> session-time claim belongs to the base-station chiller alone. That ranking follows directly from
> §6.7.1: the chiller arrives with the watts that actually move `maxConcurrent`, and the ice pack does
> not. **A general TODO is raised** for a complete ordered priority set across *all* accessories, not
> just these two — `docs/status/pending-decisions.md` §13.2. No figure changes; §8's D-3 is closed.
>
> **Rev 3 (2026-08-30) — two optional, power-source-keyed cooling accessories added (§6.7), and the
> session-planner requirement they create (§6.8). One Rev 1/2 claim is corrected.** Principal direction:
> an **ice/PCM pack at the hip** for USB-C operation and a **TEC chiller in a mains base station**,
> both *optional purchases*, aimed at users who want shorter treatment times. Analysis of that proposal
> produced the correction: **the chiller belongs on the via's hub heatsink, not on the recirculated
> cavity air** — with the via fitted, the cavity path carries ~2 % of tile heat and the via ~90 % (§4).
> And **cooling raises only the `thermal` term of `NP-PWRSRC-001` §11's `min(electrical, thermal, dose)`
> governor**: on the 45 W brick electrical binds first at 6.4 tiles, so the ice pack buys **ambient
> envelope but no session-length reduction**; only the mains base station buys both, because it brings
> the watts as well (§6.7). §6.5's thermoelectric rejection is narrowed to *on-head* TEC, and §6.6's
> head-borne PCM sizing is superseded by hip-mounted ice at 334 kJ/kg. New `OI-THCOOL-11…14`.
>
> **Rev 2 (2026-08-30) — `OI-R1-03` is answerable from architecture alone, and the answer is
> "outer shell only." No figure in this study changes.** Rev 1 §6.4 presented *"does the fan ventilate
> the inter-bowl gap or only cool the outer shell?"* as a live empirical question gating the §5
> baseline. It is not: the inter-bowl gap is **inside** the Faraday envelope and the fan is **outside**
> it, so the ventilating branch has no physical path that does not breach the shield (§6.4). Every
> figure here was already computed on the correct branch — the model uses R_out = 0.41 regardless of
> fan state, per `NP-PWR-BUDGET-001` §3.2 — so §4, §5 and §7 are unaffected. Two consequences are new:
> `NP-THERM-CFD-R1-001` §4's *"up to ~6 °C"* fan-loss branch describes a configuration that does not
> exist and should collapse to the 0.6 °C branch (§6.4), and the inner bowl's moulded vent paths
> currently discharge into a stagnant dead end (§6.1). New `OI-THCOOL-10` routes the closure to the
> owning document rather than asserting it here.
>
> **⚠ READ FIRST — six answers, before the analysis that produced them.**
>
> **1. Cooling the cavity does almost nothing for scalp safety, and that is not a reason to drop it.**
> Once the adopted BN-boss via is fitted, only **7.9 %** of tile heat reaches the scalp and only **2.1 %**
> uses the cavity path at all (§4). Driving the outward resistance from 0.41 to 0.13 m²K/W — everything
> in this study, stacked — moves the inward fraction from 7.9 % to **7.5 %**. *(Rev 16, station deleted: 7.8 % → 6.6 % across the
> current option set.)* **No cooling architecture
> in this document is a safety improvement, and none is offered as one.** `SR-FAN-01/03`, Path B1 and
> the `NP-ENV-OPRANGE-001` ambient gate stand exactly as written. What cooling buys is **capability**,
> and that is a different and much larger prize.
>
> **2. The capability prize is real and scales cleanly: the aggregate tile ceiling goes as 1/R_out.**
> The cavity residual is what sets concurrency, and concurrency is what sets `NP-PWRSRC-001` §7.0's
> **2-of-23 thermally achievable protocols**. At equal cavity temperature rise the full shield-safe
> stack takes the ceiling from the published ~6 tiles to **~20 (3.3×)** — see §5 and its warning label.
> *(Rev 16: the Layer 4 deletion alone takes it to ~7.3 (1.22×); the current shield-safe loop stack RE
> reaches ~23 (3.19× over that).)*
>
> **3. The decisive result: the shield-safe option BEATS the shield-breaching one.** Ventilating the
> cavity to outside air — the thing `NP-THERM-CFD-R1-001` §5 was written to avoid — is worth **2.05×**.
> **Sealed recirculation with a thermally-specified absorber and forced external convection is worth
> 3.28×, with the EMF envelope untouched** (§4, §6). *(Rev 16: with the station deleted both rows
> improve — RE 3.19× against X 2.68× over the current baseline; the shield-safe stack still wins, by
> 19 % rather than 60 %.)* The question "can we ventilate without breaching
> the shield" has a better answer than "yes": *breaching it was never the stronger option.*
>
> **4. All three of the principal's architectural challenges hold.** Air need not cross the shield —
> **recirculate inside it** and the dominant stagnant-gap term collapses anyway (§6.1). The motor need
> not be near the helmet — **put the blower in the hub and run dielectric tubes**, the MRI pneumatic-audio
> pattern, which also passes RF cleanly: a 20 mm bore is below TE11 cutoff at **8.8 GHz**, above the
> 6 GHz band `NP-HEX-ZM-001` §5.3a bounds, giving ~96 dB at L/D = 3 (§6.2). And lowering max ambient is
> a genuine, zero-BOM lever — **but §7 finds `NP-ENV-OPRANGE-001`'s provisional bounds have already
> taken most of it**, which is a validation of those bounds, not a new opportunity.
>
> **5. The fan does not, and cannot, ventilate the inter-bowl gap — so `OI-R1-03` needs no CFD and no
> bench.** The gap is inside the EMF envelope and the fan is outside it; the only two routes across
> (through the outer bowl, or through the rim labyrinth) each breach a stated shielding requirement.
> The open item reads as a measurement question but is settled by geometry (§6.4).
>
> **6. Cooling accessories buy concurrency only when watts come with them.** Cooling raises the
> `thermal` term of `min(electrical, thermal, dose)` and nothing else. On the 45 W brick, electrical
> binds first at **6.4 tiles** and a cooled thermal term changes the answer not at all — so the hip ice
> pack buys **ambient envelope, not shorter sessions**. The mains base station buys both, because it
> raises electrical *and* carries the chiller. Session length is `duration × ceil(sockets /
> maxConcurrent)`, so cooling enters the planner at exactly one variable (§6.7, §6.8).
>
> **What this study does not do.** It does not resurrect Path A (§7.3 — lowering ambient does not, and
> cannot, because the fault case pins the junction at 62 °C independently of ambient). It sets no
> requirement, changes no constant, and commits no hardware. Every figure inherits `OI-R1-01`'s missing
> verification-grade CFD and is **directional**.

---

## 1. Method, and the one script

Per `NP-SES-PWR-001` **D-1** — *the audit is a committed script, not a table in a document* — every
figure below that is not quoted from another document is produced by:

```bash
bun scripts/check-thermal-network.ts
```

The model is a parallel-conductance network at the junction node, built on the resistances
`NP-THERM-CFD-R1-001` §2 and §3 publish. Two parameters are **calibrated to reproduce published
results** rather than asserted:

| Calibrated | To reproduce | Value |
|---|---|---|
| `R_via_eff` | R1 §5.1's 90 % export fraction | **0.0096 m²K/W** |
| Cavity ΔT budget | `NP-PWR-BUDGET-001` §3.2's ~6-tile rule | **6.7 K** |

Calibrating rather than asserting matters twice over. It keeps this study consistent with the
document it extends, and it produces the first finding in §3.

**Validation.** The network returns **78.8 %** of junction heat flowing inward at baseline against
R1 §2's published **~83 %** — within 4 pp on a 1D network against a 2D FD result, which is the
agreement needed for the *ratios* in §4 and §5 to carry weight.

### 1.1 Five limits every figure inherits

1. **`OI-R1-01` is open.** The verification-grade 2D-axisymmetric [CFD](GLOSSARY.md#cfd) has not been run. R1 §8 calls its
   own numbers directional; this study is a layer on top of them.
2. **`OI-PWR-08` bounds the lumped aggregate model to roughly N ≤ 8 tiles.** §5 predicts ceilings of
   10–20 tiles, which is **outside the validity of the model producing it.** §5 states the ratio and
   refuses the absolute number for exactly this reason.
3. **The 6.7 K cavity budget is calibrated to the published ~6-tile rule**, so absolute tile counts
   inherit whatever uncertainty that rule carries. The **ratios** are the load-bearing output.
4. **§7's ambient crossovers are a two-point linear fit** through R1 §5.1's only two published ambients
   (25 °C and 43.3 °C), assuming a config-independent slope. Treat as ±2–3 °C.
5. **The convection coefficients are assumed, not measured** — h = 30 W/m²K stirred, h = 30 forced
   external, against h ≈ 10 natural. `OI-THCOOL-03`.

---

## 2. The outward path, decomposed

R1 §2 publishes the outward path as **0.41 m²K/W total, of which the stagnant inter-bowl air gap is
0.23**. The remaining 0.18 is unallocated in the source. Allocating it from `NP-THERM-CFD-C2-001` §2's
stack is what makes each term separately attackable:

| Term | R (m²K/W) | Share of outward path | Attackable by |
|---|---:|---:|---|
| **Stagnant inter-bowl air gap** (6 mm, k = 0.026) | **0.23** | 56 % (**69 %** of the current 0.335) | stirring the gas (§6.1) — **or NARROWING it, newly available 2026-09-20 under `FLUSH-1`** |
| ~~**Carbon-loaded [EMI](GLOSSARY.md#emi) absorber foam** (3 mm, k ≈ 0.04)~~ | ~~**0.075**~~ | ~~18 %~~ | **DELETED 2026-09-23** with a binding 3 mm re-loft (`REQ-CAV-04`) → outward total **0.335**. Row kept because every **HISTORICAL** table below was computed with it; the **CURRENT** tables (Rev 16, `OI-THCOOL-21`) set it to 0 |
| **External natural convection** (h ≈ 10) | **0.10** | 24 % (30 % current) | forced external air (§6.4) |
| Shell — [CFRP](GLOSSARY.md#cfrp) 2.5 mm + Pd-polyester + [mu-metal](GLOSSARY.md#mu-metal) | 0.005 | 1 % | nothing; already negligible |
| — inward path, junction → perfused core | **0.11** | — | **nothing. This is a floor.** |

Two things fall out immediately.

**The EMI absorber foam is a thermal insulator that nobody thermally specified.** It is Layer 4 of the
CLAUDE.md §4.3 stack, chosen for cavity-resonance suppression in [dB](GLOSSARY.md#db). At ~0.075 m²K/W it is **18 % of
the entire outward resistance** — the second-largest term after the air gap, larger than external
convection would be with a fan on it. It appears in no thermal requirement anywhere in the document
set. **`OI-THCOOL-04`.**

> **⚠ CORRECTED 2026-09-20 — "in dB" was never true, and the constraint is now gone.** Layer 4 carried
> **no dB figure in any document** when this was written (`NP-BIB-EMF-001` §7.3; it is the only layer in
> the stack that did not). `NP-EMC-CAV-001` has since stated one — `REQ-CAV-02`, Q_L ≤ 20 over
> 420 MHz – 3 GHz — and found that **this station supplies 0.26 dB of the 26.2 dB it needs, while the
> wearer's head supplies 49.8 dB**. So the 18 % term is not defended by an electrical requirement:
> **it may be specified or re-specified on thermal grounds alone.** §6.3 carries the consequence,
> including a correction to the material it proposes.
>
> **⚠ AND ROW 1 IS NOW ATTACKABLE A SECOND WAY, WORTH MORE THAN ROW 2 ENTIRELY (2026-09-20).**
> `FLUSH-1` (`NP-HEX-ZM-001` §5.4a) establishes that the cluster lever **throws only with the bowls
> separated** — §5.2 reaches the levers *"by unclamping the bowls"*. So the *"inter-bowl clamp
> **travel**"* in `NP-HELMET-GEOM-001` §2's 5–7 mm Gap allocation is **not an assembled-state
> requirement**, and the gap can be re-dimensioned against the **closed** lever footprint, the
> labyrinth lip, the [fluxgates](GLOSSARY.md#fluxgate-magnetometer) and the boss — the last being a **standalone posterior-centre
> feature**, so a **locally-relieved** gap is available. **At k = 0.026 each millimetre is worth
> 0.0385 m²K/W: 2 mm beats deleting the whole Layer 4 absorber (0.077 vs 0.075), and 3 mm recovers
> 0.115.** Against §6.1's sealed recirculation (0.23 → 0.067, recovery 0.164) that is **~70 % of the
> prize with no motor, no power and no [BOM](GLOSSARY.md#bom) line** — but the two **interact rather than compose** (less
> volume at higher flow resistance to stir) and must be **traded, not stacked**. Dimensioning it is
> `MECH-2`'s; the thermal case is this document's. **`NP-EMC-CAV-001` §8.5 / `OI-EMCCAV-09`.**

> **Deleting the station recovers the 18 % ONLY WITH a 3 mm re-loft of the outer bowl, and this
> table is why.** Vacating 3 mm does not remove the resistance — it fills it with the **stagnant air
> of row 1**, at k = 0.026 against the foam's 0.04. That is **0.115 m²K/W where 0.075 stood, 54 %
> worse per mm**, and the outward total would go **0.410 → 0.450**. With the re-loft it goes to
> **0.335** — the best figure available, against §6.3's substitution at 0.355. **The re-loft costs
> nothing today**: no mould is cut (`NP-REV-SHELL-001` is DRAFT) and `OI-ART-01` already owes a
> re-scope of `NP-TOOL-SHELL-001`. `NP-EMC-CAV-001` §8.2 (Rev 3) recommends **deletion with the
> re-loft binding**; `OI-EMCCAV-08` (`MECH-2`) is the one open question. **→ TAKEN 2026-09-23
> (GitHub #391): the station is deleted and the re-loft binds. Outward path 0.335.**

**The inward path is a floor and cannot be fought.** R_in = 0.11 m²K/W is 1.6 mm of [PDMS](GLOSSARY.md#pdms) and air to a
*perfused* sink. No outward-path work changes it. This is why §4's inward fractions asymptote, and it
is the quantitative statement of R1 §5.3's finding that the face "tracks the junction to within ~1 °C".

---

## 3. Where the via's resistance actually is

Calibrating `R_via_eff` to the published 90 % export returns **0.0096 m²K/W**. An ideal 4 mm copper via
through 14 mm at k = 400, normalised to the 1,385 mm² tile, is **~0.001 m²K/W**.

> **~90 % of the via path's resistance is not the via.** It is contact resistance at the boss, spreading
> resistance into a 4 mm target, and the real sink at the far end — not the copper.

This redirects `NP-PWR-BUDGET-001` §3.3's first lever ("improve via export efficiency beyond ~90 %").
Going to a 5 mm via bought 91 % → 93 % in R1 §5.1, which is the geometry term, already near its
asymptote. **The recoverable resistance is in the interface, not the conductor** — boss TIM selection,
mounting pressure, and sink design. `OI-THCOOL-05`.

---

## 4. Heat split — the safety question, answered negatively

`bun scripts/check-thermal-network.ts` §4 — **CURRENT** (Layer 4 deleted, outward 0.335; Rev 16,
`OI-THCOOL-21`). RF and GF have no current counterpart: with no station left there is nothing to
specify thermally, so they collapse into R and G, and RFE/GFE become **RE**/**GE**.

| ID | Option | R_out | → scalp | → cavity | → exported | Shield |
|---|---|---:|---:|---:|---:|---|
| BASE | As-modelled, fan off, no via | 0.335 | **75.3 %** | 24.7 % | — | ok |
| **V** | **BN-boss export (ADOPTED)** | 0.335 | **7.8 %** | 2.6 % | 89.6 % | ok |
| X | External cavity ventilation | 0.125 | 53.2 % | 46.8 % | — | **BREACH** |
| R | Sealed recirculation | 0.172 | 7.7 % | 4.9 % | 87.4 % | ok |
| RE | R + forced external (was RFE) | 0.105 | 7.4 % | 7.8 % | 84.8 % | ok |
| G | Gap bridge (pad) | 0.107 | 7.4 % | 7.6 % | 84.9 % | ok |
| GE | G + forced external (was GFE) | 0.041 | **6.6 %** | 17.9 % | 75.5 % | ok |

**HISTORICAL** — the same network with the foam in (`check-thermal-network.ts` §4h), as published
through Rev 13. The findings below were stated against it and hold on the current table unchanged:

| ID | Option | R_out | → scalp | → cavity | → exported | Shield |
|---|---|---:|---:|---:|---:|---|
| BASE | As-modelled, fan off, no via | 0.41 | **78.8 %** | 21.2 % | — | ok |
| **V** | **BN-boss export (ADOPTED)** | 0.41 | **7.9 %** | 2.1 % | 90.0 % | ok |
| X | External cavity ventilation | 0.20 | 64.5 % | 35.5 % | — | **BREACH** |
| R | Sealed recirculation | 0.25 | 7.8 % | 3.5 % | 88.8 % | ok |
| RF | R + thermal absorber | 0.19 | 7.7 % | 4.4 % | 87.9 % | ok |
| RFE | RF + forced external | 0.13 | **7.5 %** | 6.6 % | 85.9 % | ok |

**Three findings, and the first is the one that governs this study.**

**4.1 — No cooling option here is a safety improvement.** With the via fitted, the scalp fraction moves
7.9 % → 7.5 % across the entire option space (current: 7.8 % → 6.6 %, and the deletion itself buys
0.1 pp of it). The via already won that fight; everything after it is
rearranging 2 % of the heat. **Nothing in this study justifies reopening `SR-FAN-01/03`, Path B1, or
`DI-SAFE-13`.** Any proposal that arrives claiming a cooling change improves scalp safety should be
checked against this row first.

**4.2 — Cavity ventilation was never the strong option, even ignoring the shield.** Row X — a *perfect*
external ventilation of the cavity, granted for argument — reaches 64.5 % inward. The adopted via, with
the cavity left stagnant, reaches 7.9 %. R1 §5's decision to export conductively rather than ventilate
was not a compromise forced by the shield; **it was the better thermal answer**, and the shield was
preserved for free. This study confirms that finding from an independent direction.

**4.3 — The via's dominance is why the cavity work has to be justified on capability.** Which §5 does.

---

## 5. Aggregate cavity ceiling — the capability question, answered positively

The per-tile split is not the concurrency question. Concurrency is set by the **cavity's own temperature
rise**: N tiles each dump their un-exported residual into a shared, sealed volume that rejects through
R_out over the vault. Holding the allowed rise fixed, the tolerable tile count scales as **1/R_out**.

**CURRENT** (Rev 16, `OI-THCOOL-21`). The cavity budget stays calibrated to the ~6-tile rule **at the
as-was 0.41** — that is the configuration the rule was stated for — so both ratio columns share one
yardstick:

| ID | Option | R_out | Tile ceiling | vs as-was base | vs current V | Shield |
|---|---|---:|---:|---:|---:|---|
| BASE / V | As adopted, station deleted | 0.335 | 7.3 | 1.22× | 1.00× | ok |
| X | External ventilation | 0.125 | 19.7 | 3.28× | **2.68×** | **BREACH** |
| R | Sealed recirculation | 0.172 | 14.3 | 2.39× | 1.95× | ok |
| **RE** | **R + forced external (was RFE)** | **0.105** | **23.4** | **3.90×** | **3.19×** | **ok** |

**HISTORICAL** (foam in, as published through Rev 13):

| ID | Option | R_out | Tile ceiling | vs baseline | Shield |
|---|---|---:|---:|---:|---|
| BASE / V | As adopted | 0.41 | 6.0 | 1.00× | ok |
| X | External ventilation | 0.20 | 12.3 | **2.05×** | **BREACH** |
| R | Sealed recirculation | 0.25 | 10.0 | 1.66× | ok |
| RF | R + thermal absorber | 0.19 | 12.8 | 2.14× | ok |
| **RFE** | **RF + forced external** | **0.13** | **19.7** | **3.28×** | **ok** |

> ⚠ **The ratios are the result. The absolute tile counts are not.** The baseline is *calibrated* to the
> published ~6-tile rule, and `OI-PWR-08` bounds the underlying lumped model to roughly N ≤ 8 — so the
> 19.7 in that last row is produced by a model that is not valid there. Read it as *"the same order as
> a threefold improvement,"* never as twenty tiles. `OI-PWR-01`'s multi-tile CFD is the only thing that
> can turn this into a number.
>
> **⚠ Superseded 2026-09-03 — `NP-THERM-CFD-N1-001` §8 re-ran this table on the coupled 80-tile
> network.** The ratios shrink by roughly 2.4×: **BASE 1.00× · X 1.17× · R 1.10× · RF 1.17× ·
> RFE 1.36×**, with the static gap-bridge stack **GFE at ≥1.90×**, the strongest row. The cause is
> structural — this table attributes the entire ceiling to the cavity leg, which carries ~10 % of the
> heat, so improving it cannot triple the ceiling. **The paragraph below is unaffected and remains the
> result of this section: RFE still beats X (1.36× against 1.17×), so the shield-safe answer is still
> the best available one.** The absolute counts now inherit `OI-N1-02` (the external heatsink is
> unspecified and sets the ceiling), and **GFE displacing RFE is a live input to D-2.**
>
> **Rev 16 — the same coupled re-run with the station deleted** (`check-thermal-multitile.ts` §8,
> CURRENT): **BASE 1.00× · X 1.30× · R 1.16× · RE 1.39× · GE ≥ 1.82×** over the current baseline, whose
> own ceiling rises 42 → 44 tiles (1.05×). **RE still beats X — by 7 % rather than 16 %** — and GE still
> clears the whole lattice.

**Why this matters more than it looks.** `NP-PWRSRC-001` §7.0 finds **2 of 23 protocols thermally
achievable under every candidate power source**, and §4.1 identifies the sealed cavity — not the supply
— as the wall. `NP-SES-PWR-001` §4's sanctioned workaround for insufficient power is *cascading*, which
`NP-PWRSRC-001` §5.5 then shows is what generates the **292 [CEM43](GLOSSARY.md#cem43)** thermal-dose exposure on Vascular
Baseline. **Raising the cavity ceiling attacks the root of both**: it is the term that makes protocols
unachievable *and* the term that makes cascading necessary. That is a stronger case for this work than
any per-session temperature figure.

**And row RFE beats row X.** The shield-safe stack outperforms the shield-breaching one by 60 % —
**19 % on the current table** (RE 3.19× against X 2.68×), because deleting the absorber lowers the
ventilated row's R_out as well. Smaller, and still the same sign. This is
the study's central result and it is worth stating in the form the design conversation needs:

> **We do not have to choose between the [EMF](GLOSSARY.md#emf) claim and the thermal ceiling.** The best available
> thermal answer is also the one that leaves the envelope intact.

---

## 6. The architectural options

### 6.1 Sealed recirculation — stir the cavity, exchange nothing

> **⚠ A NO-MOTOR ALTERNATIVE TO THIS SECTION EXISTS AS OF 2026-09-20, AND IT MUST BE TRADED AGAINST
> IT RATHER THAN ADDED TO IT.** `FLUSH-1` removes *clamp travel* from the assembled-state Gap
> allocation (§2's note), so the gap can simply be made **narrower**. Each millimetre is worth
> **0.0385 m²K/W**; **3 mm of narrowing recovers 0.115 against this section's 0.164 — ~70 % of the
> prize with no motor, no power draw, no moving part inside the sealed cavity, and no BOM line.**
> The two **do not compose**: a narrower gap is a smaller volume at higher flow resistance to stir, so
> the recirculation figure above would have to be re-derived at whatever gap `MECH-2` lands on.
> **`NP-EMC-CAV-001` §8.5 / `OI-EMCCAV-09`.**

**Air need not cross the shield to be useful.** The dominant outward term is the *stagnancy* of the
inter-bowl gap, not the presence of air in it. A closed loop that circulates the cavity's own fixed air
mass converts that gap from conduction (k = 0.026) to forced convection, collapsing 0.23 → ~0.067 m²K/W
without a single gas molecule crossing the envelope.

This disposes of every objection that applies to *ventilation*, because none of them was ever an
objection to *circulation*:

| Objection to ventilating | Applies to a sealed loop? |
|---|---|
| Apertures through mu-metal / Pd-polyester / CFRP | **No** — nothing is exchanged |
| Dust and particulate onto PDMS windows and the PD2 funnel | **No** — fixed, filtered-once air mass |
| Hygiene / cross-contamination in multi-patient [T2](GLOSSARY.md#t2) use | **No** — no path to the wearer |
| Condensation risk (`NP-ENV-001` §2.2) | **Reduced** — fixed absolute humidity, no moist make-up air |
| IP-seal and ingress qualification (`NP-FAI-001`) | **No** — the seal is unbroken |

**The inner bowl is already moulded for the half of this mechanism that does not work.**
`NP-HELMET-GEOM-001` §3.2 specifies, for the L1 inner bowl, *"boron-nitride-filled thermally-conductive
polymer bosses at module heat pickups **+ molded vent paths** for the peak-power configs"* — channels
whose function is to deliver module heat **into** the inter-bowl gap. That gap is stagnant at
0.23 m²K/W, the largest single term in the outward path (§2), and §6.4 establishes that nothing
ventilates it. **The vent paths therefore discharge into a dead end.** Getting heat into the gap is
solved and moulded; moving it across the gap is not addressed anywhere. Sealed recirculation is the
missing half of a mechanism the tooling already anticipates.

Note this is **not** `NP-PWR-BUDGET-001` §3.3's second lever. That lever proposes a better *conductive*
path to the shell via the existing metallic layers. This is convective, it attacks a different term, and
the two compose. §3.3's three-item list has no fourth entry for stirring the gas; it should. `OI-THCOOL-01`.

### 6.2 Remote blower and dielectric tubes — the MRI pneumatic pattern

**The motor does not have to be anywhere near the helmet.** MRI-suite audio drives long plastic tubes
from a remote transducer precisely because no motor or conductor may approach the magnet. The same
pattern applies here and removes three objections at once — the fan's ELF magnetic signature at the
inner-bowl fluxgates, its vibration into the ±12 mm electrode pods, and its acoustic noise beside the
[bone-conduction](GLOSSARY.md#bone-conduction) modality.

**One honest difference from the [MRI](GLOSSARY.md#mri) case:** pneumatic audio transmits *pressure waves*, not bulk flow.
This needs mass flow. The numbers still work — that is the point of running them:

| Bore | Velocity | Re | Δp/tube | TE11 cutoff | BCO atten @ L/D = 3 |
|---:|---:|---:|---:|---:|---:|
| 10 mm | 18.4 m/s | 11,476 | 888 Pa | 17.6 GHz | ~96 dB |
| 12 mm | 12.8 m/s | 9,563 | 373 Pa | 14.7 GHz | ~96 dB |
| 16 mm | 7.2 m/s | 7,172 | 95 Pa | 11.0 GHz | ~96 dB |
| **20 mm** | **4.6 m/s** | 5,738 | **33 Pa** | **8.8 GHz** | **~96 dB** |

*(20 W removed at a 12 K rise, 1.5 m each way.)*

**Velocity, not pressure drop, is the binding constraint** — because the audio [entrainment](GLOSSARY.md#entrainment) and bone
conduction modalities are adjacent, and jet noise goes as a high power of velocity. The 10 mm bore is
pneumatically trivial and acoustically unacceptable; the 20 mm bore is the opposite trade and needs a
blower delivering only tens of pascals. **`OI-THCOOL-02` owns the acoustic bound**, which should be set
against the audio modality's noise floor, not against a comfort number.

**On the aperture — there is already exactly one, and the convention is to share it.** `NP-HEX-ZM-001`
§5.3c routes the fluxgate and Helmholtz harness through a **standalone blind-mate boss at the posterior
centreline**, so the outer bowl and its mu-metal are *already* penetrated at that point. `NP-DRV-SHELL-002`
§4.3 then establishes the governing principle explicitly, for the module interconnect: share the existing
aperture rather than defend a second one. Air tubes should follow the same rule and enter at the same
boss. This does not make the penetration free — it enlarges an existing defect rather than creating a
new class of one — and the two shielding regimes behave completely differently:

- **RF:** clean. Every bore above is below TE11 cutoff far above the 6 GHz [Wi-Fi 6](GLOSSARY.md#wi-fi-6) band `NP-HEX-ZM-001`
  §5.3a bounds the concern to, and a dielectric tube in a conductive collar of L/D ≥ 3 gives ~96 dB —
  comfortably beyond the 40–60 dB claim.
- **ELF magnetic:** **not clean, and waveguide-below-cutoff does not apply at DC–100 Hz.** A hole in
  mu-metal is a hole. The mitigation is a mu-metal chimney collar (L/D ≥ 3–5) restoring reluctance
  geometrically. **This must be bench-measured with `EMF-1`, not argued** — the measured-shielding claim
  is the product's primary technical differentiator. **`OI-THCOOL-06`, BLOCKING on any adoption.**

### 6.3 Specify the EMI absorber thermally as well as electrically

§2's finding. 18 % of the outward path is a foam chosen only for dB. Conductive-filled absorber
elastomers reach k ≈ 1–3 W/m·K against ~0.04 for open-cell carbon foam. If the RF absorption is held,
0.075 → ~0.02 m²K/W is a materials substitution with no architectural consequence — the cheapest row in
§5's table by a wide margin. `OI-THCOOL-04`.

> **⚠ CORRECTED 2026-09-20 by `NP-EMC-CAV-001` — the constraint is gone and the material named above
> was wrong.** Two changes, in opposite directions.
>
> **(a) The premise is void: there was never a dB figure to hold.** §2 above says the absorber was
> *"chosen for cavity-resonance suppression in dB"* and `OI-THCOOL-04` says it is *"currently specified
> in dB only"*. **Neither is true** — Layer 4 is the one layer in the CLAUDE.md §4.3 stack that has
> never carried a number anywhere, which is the defect `OI-BIBEMF-08` was raised about.
> `NP-EMC-CAV-001` has now stated one (`REQ-CAV-02`: Q_L ≤ 20 over 420 MHz – 3 GHz, ≥ 26.2 dB) and
> found that **this station supplies 0.26 dB of it while the wearer's head supplies 49.8 dB**. So
> *"if the RF absorption is held"* has no force: **there is no RF absorption to hold, and the station
> may be specified on thermal grounds alone.** **This row is now the FALLBACK, not the lead** — see
> §2's note. `NP-EMC-CAV-001` §8.2 (Rev 3) recommends deleting the station with a binding 3 mm bowl
> re-loft, reaching **0.335** against this row's 0.355; the 0.020 between them is **contact
> resistance**, the price of the interface a compliant pad necessarily creates. This row returns
> only if `OI-EMCCAV-08` (`MECH-2`) finds the over-center cluster clamps cannot take up the
> tolerance stack without the foam — and then as a **thin pad sized by that stack**, not 3.0 mm.
>
> **(b) "Conductive-filled absorber elastomer" is the wrong material, on three independent grounds.**
> First, it is a contradiction in EM terms — raising bulk *electrical* conductivity turns an absorber
> into a **reflector**, because the wave stops penetrating to be dissipated. Second, it collides with
> the constraint §6.9.1 below already imposes on the gap pad that lands on this same station:
> **electrically insulating and non-magnetic**, because a conductive or ferrous bridge between the
> inner-bowl fluxgates and the outer-bowl [Helmholtz coils](GLOSSARY.md#helmholtz-coil) perturbs the cancellation. Third,
> `REQ-EMI-10` states the same thing as a prohibition.
>
> **The fix is routine and §6.9.1 already names it:** take k from an **electrically insulating**
> ceramic filler — BN, [AlN](GLOSSARY.md#aln) or Al₂O₃ at k ≈ 1–3 W/m·K, i.e. §6.9.1's "ceramic-filled silicone" — not
> from a conductive one. Nothing lossy need be added at all. `REQ-CAV-03` binds. **The 0.075 → ~0.02
> m²K/W target is unaffected; only the filler chemistry is.**
>
> **→ 2026-09-23: superseded by deletion.** [The principal](GLOSSARY.md#the-principal) took `REQ-CAV-04` (GitHub #391); the station
> is gone and the bowl re-lofted, reaching 0.335. §6.3 now describes only the fallback `OI-EMCCAV-08`
> would bring back — a thin ceramic-filled pad, `REQ-CAV-03`, sized by the ±0.80 clamp tolerance stack.

### 6.4 Forced external convection on the outer shell

The remaining 0.10 m²K/W, on the outer shell's **external** face — which the hub fan can reach, and
which is the only thermal service it can perform for the helmet.

**`OI-R1-03` is not an empirical question.** It asks *"does the fan ventilate the inter-bowl gap or only
cool the outer shell?"*, which reads as a measurement to be taken. It is settled by geometry:

- The inter-bowl gap is **inside** the Faraday envelope — `NP-HEX-ZM-001` §5.1: the outer bowl is the
  complete EMF envelope and the inner bowl nests inside it. The fan is **outside** that envelope, in the
  hub at the occipital arch (`NP-TOOL-HUB-001` §3, F-04).
- Air can cross that boundary only two ways, and **both breach a stated requirement**. Through the outer
  bowl contradicts `NP-HELMET-GEOM-001` §3.3's *"unbroken 5-layer stack on its inner face"* (4-layer since the 2026-09-23 Layer 4 deletion — the argument is unchanged) and its
  *"mu-metal continuity depends on staying one bowl"*. Through the rim defeats `NP-HEX-ZM-001` §5.3a's
  labyrinth lip, whose purpose is that there be *"no line-of-sight aperture from outside to the
  modules"* with any residual slot ≤ 2.5 mm — making that slot continuous is the slot antenna the fold
  exists to prevent.

So the ventilating branch is not a possible description of the current design; it would be a design
change. **The answer is "outer shell only."** `NP-PWR-BUDGET-001` §3.2 already asserts it in passing —
*"the cavity itself is never actively ventilated regardless of fan state — the fan cools the external
heatsink at the via terminus, not the cavity air"* — but never connects that back to `OI-R1-03`, which
is why the item still reads as open.

**Two consequences.**

1. **`NP-THERM-CFD-R1-001` §4's uncertainty band collapses.** It gives fan-loss face rise as *"~0.6 °C
   if the fan cools only the outer shell, up to ~6 °C if the fan ventilates the inter-bowl gap"*. The
   second branch describes a configuration that does not exist, so τ_face and t₄₂ should be taken on
   the 0.6 °C branch. This **tightens** the transient result and strengthens R1's own conclusion that
   response speed is not the binding constraint; `SR-FAN-04` is undisturbed.
2. **Nothing in this study moves.** §4, §5 and §7 use R_out = 0.41 — the fan-off outward path — as the
   cavity's rejection resistance throughout, on §3.2's justification above. Every figure was already
   computed on the correct branch. *(Rev 16: the fan-off path is now **0.335** with the absorber station
   deleted; §4/§5's CURRENT tables use it. The branch argument is unchanged. §7's ambient crossovers
   are R1's published temperatures at 0.41 and are left as conservative floors — the current path is
   less resistive, and `check-thermal-multitile.ts` §2c moves R1's faces by −0.01 to −0.03 K.)*

**The `NP-HELMET-GEOM-001` "vents" are not a counterexample.** Its vent references trace back to
§3.2's **L1 inner bowl** — moulded channels inboard of the shield that carry module heat into the
inter-bowl gap; the §7 traceability row cites §3.2 explicitly, and the §8 THERM-1 gate's *"fan + vents
+ BN bosses"* names the same features. **No reference anywhere specifies an opening through the outer
bowl, and §3.3 forbids one.** See §6.1 for what this implies.

**This item is not closed here.** `OI-R1-03` belongs to `NP-THERM-CFD-R1-001`; the disposition above is
routed to its owner as `OI-THCOOL-10` rather than marked closed by a document that does not own it.

### 6.5 Two options assessed and not recommended

**Liquid cooling.** Rejects to ambient like air, so it clears no wall air does not. It has one real
structural advantage — it crosses the envelope as a *dielectric tube*, no conductor, routable through the
same below-cutoff collar — but that advantage is equally available to air (§6.2), which does not put
coolant over conductive applied parts. Against it: leak risk with `NP-DT-001` **VE-11** open at the
[510(k)](GLOSSARY.md#510k) tier, pump complexity, and no thermal capability the copper via is not already delivering at 90 %.

**On-head thermoelectric.** Goes sub-ambient, but pumps 2–4× the heat into the path that is already the
constraint, on a supply `NP-PWRSRC-001` §4.1 finds oversubscribed by 4.7–8.4×, with DC loops beside the
fluxgates. `NP-ENV-OPRANGE-001` already records that the [T2-D](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) [TEC](GLOSSARY.md#tec) cannot hold setpoint above +35 °C
ambient — the approach is weakest at exactly the ambient that matters.

> **Rev 3 narrows this rejection to its stated subject.** Every objection above is about siting a TEC
> **on the head**: the head's power budget, the head's thermal path, the fluxgates. None of them
> survives moving the device into a mains base station, where `NP-PWRSRC-001` §8 already says mains
> hardware belongs. §6.7 carries the base-station case; the *on-head* rejection stands.

### 6.6 Stored coolth (PCM) — the only sub-ambient option, held in reserve

A phase-change pack melting at ~28–32 °C in the export path absorbs heat at constant **sub-ambient**
temperature. It is passive, silent, zero-EMF, needs no aperture, and sessions are bounded at 6–30 min:

| Load | Duration | Latent mass |
|---:|---:|---:|
| 10 W | 20 min | 60 g |
| 20 W | 20 min | 120 g |
| 20 W | 30 min | 180 g |

A real pack is 2–3× this with matrix, shell and sensible heat — so **~0.2–0.5 kg**, feasible but not
trivial head-borne mass. Two limits: it is a **capacity, not a rate**, so it saturates; and a 30 °C PCM
stored in a 40 °C room arrives already melted.

> **Rev 3 supersedes the sizing above, on two counts.** The mass objection dissolves once the pack is
> **worn at the hip rather than on the head** — the loop reaches it through the hub, which is already
> outside the shield. And **ice at 334 kJ/kg beats paraffin's 200 by 1.67×**, so the store should be
> ice, not PCM: 182 g covers the 6-tile via load for 30 min. The "capacity, not a rate" limit is real
> and becomes §6.8's planning problem. See §6.7.

---

### 6.7 Remote-sink accessories — optional, keyed to the power source

**Principal direction (2026-08-30): two optional accessories, never required purchases**, for users who
want shorter treatment times — clinics above all. Both put the sink *off the head* and both are
`OI-THCOOL-06`-free, because neither crosses the EMF envelope: the BN-boss via already terminates in a
hub heatsink that is outside it.

**The correction that came out of analysing them: chill the via, not the air.** With the via fitted the
cavity path carries ~2 % of tile heat and the via ~90 % (§4). Chilling recirculated cavity air is
chilling the wrong stream.

| | Hip ice/PCM pack | TEC base-station chiller |
|---|---|---|
| Power source | [USB-C](GLOSSARY.md#usb-c), incl. power bank | mains |
| Electrical draw | **~1–2 W** (pump only) | 56 W at 6 tiles · 188 W at 20 |
| Heat rejected to room | none — latent storage | 90 W at 6 tiles |
| **[Autonomous operation](GLOSSARY.md#autonomous)** | **preserved** | not possible |
| Ice / capacity | 182 g per 30 min at 6 tiles | continuous |
| BOM (estimate) | **$52–107** | **$33–71** |

The TEC is cheaper in BOM and far worse in the currency that is actually scarce. `NP-PWRSRC-001` §4.1
finds the supply oversubscribed 4.7–8.4× already; 56 W at six tiles is not available from a brick.
Latent storage decouples cooling from the power budget entirely, which is why the ice pack is the only
sub-ambient option that preserves CLAUDE.md §1's *"runs from any [USB-C PD](GLOSSARY.md#usb-pd) power bank."* Vapour
compression was costed for contrast at $105–240 and is the wrong technology at a 10–30 W duty.

**Use liquid, not air, to the hip.** The same 34 W moves through a 4 mm line at 0.13 m/s, or a 20 mm
duct at 7.8 m/s. Pump hydraulic power is under a milliwatt.

#### 6.7.1 What each one actually buys — and it is not the same thing

Cooling raises the **`thermal`** term of `NP-PWRSRC-001` §11's governor and nothing else:

```
maxConcurrent = min(electrical, thermal, dose)
```

| Source | Electrical tiles | Thermal tiles | min | **min, cooled** |
|---|---:|---:|---:|---:|
| **45 W brick** ([Home Standard](GLOSSARY.md#home-standard)) | 6.4 | 4.4–7.9 → **5.4–7.9** | 6.4 | **6.4 — unchanged** |
| 65 W brick | 9.6 | 4.4–7.9 → **5.4–7.9** | 7.9 | 9.6 |
| 100 W [EPR](GLOSSARY.md#epr) | 15.2 | 4.4–7.9 → **5.4–7.9** | 7.9 | 15.2 |
| **Mains base station** | 37.6 | 4.4–7.9 → **5.4–7.9** | 7.9 | **25.8 → 25.1** |

*Rev 16 (`OI-THCOOL-21`, `check-thermal-network.ts` §10): as-was → current. Only the conservative end of
the thermal band moves, because `NP-PWRSRC-001` §4.1's optimistic end (0.23) is the gap term alone,
which the deletion does not touch. The cooled mains figure falls because part of the chiller's gain is
now banked in the uncooled baseline (cooling gain 3.28× → 3.19×). **Every conclusion below stands.***

> **On the 45 W brick — the configuration the ice pack targets — a cooled thermal term changes nothing,
> because electrical binds first.** The gain is bought by **watts first and cooling second**. So the
> hip ice pack buys the **ambient envelope** (running in a hot room instead of derating or blocking
> above +43 °C, which needs no extra watts) and **no session-length reduction**. Only the mains base
> station buys both — because it brings the watts *and* carries the chiller.

This is `NP-PWR-BUDGET-001` §4.4.4's warning run in reverse: relieving power moved the constraint to
heat; relieving heat moves it straight back to power.

#### 6.7.2 The clinic argument is dose, not time

Cascade length scales as `1/maxConcurrent`. Taking 6.4 → 25.8 tiles is a **4.0× reduction**, which on
`NP-PWRSRC-001` §5.5's worst case (Vascular Baseline, 40 groups, 20.0 h, **292 CEM43**) is roughly 10
groups, ~5.0 h and **~73 CEM43** at an unchanged plateau *(Rev 16, station deleted: 6.4 → 25.1, 3.9×,
~11 groups, ~5.1 h, ~75 CEM43 — the accessory buys slightly less on top of a better baseline)* — and CEM43 uses R = 0.25 below 43 °C, so each
1 °C the chiller removes cuts it a further **4×**.

That matters more than the time saved. §5.5's finding is that **cascading is what creates the only real
thermal-injury exposure in the document set**, and cascading exists solely as the sanctioned workaround
for insufficient concurrency. The accessory's best argument is that it retires a hazard. Directional —
`NP-PWRSRC-001` owns the dose model and `scripts/check-thermal-dose.ts` must be re-run at the raised
concurrency (`OI-THCOOL-13`).

#### 6.7.3 The binding constraint is fogging, not cooling

| Air | Dew point |
|---|---:|
| Room, 25 °C / 60 % | 16.7 °C |
| Room, 30 °C / 70 % | 23.9 °C |
| **Scalp gap, ~33 °C / 90 %** | **31.1 °C** |
| Scalp gap, ~35 °C / 95 % | 34.1 °C |

**The scalp gap governs, not the room** — a head makes it warm and near-saturated. Let the module face
fall below ~31 °C and condensation forms on the scalp-facing PDMS window and the PD2 aperture, the
surfaces the J/cm² dose-metering claim depends on. The usable band is therefore **~32 °C to 42 °C** and
a thermostatic tempering valve is mandatory, not optional.

`NP-ENV-001` §5 provides **no live [RH](GLOSSARY.md#rh) sensor** from which to compute that clamp. An RH part is cheap
($2–5, SHT4x / HDC3020 / BME280 class) but three things argue against adding one: it would sample the
room rather than the scalp gap, the assembly is silicone-rich and siloxane outgassing is a known
polymer-RH-sensor contaminant, and it reverses a decided position. **The existing dual-PD loop may
already be the fog detector**: CLAUDE.md §3's RISK-14 Option B puts PD2 on the scalp-facing surface and
uses the PD1/PD2 ratio to separate fouling from ageing, and condensation is a fast fouling step,
separable from slow ageing by rate. Closing the clamp on sensors already specified beats an open-loop
dew-point calculation from air sampled elsewhere. `OI-THCOOL-11`. If an RH sensor is wanted anyway, put
it **in the accessory**, so the fleet and `NP-ENV-001` §5 are untouched.

**Condensation behaves oppositely on the two sides.** The sealed cavity loop self-desiccates — 13–20 mg
of water, once, handled permanently by a desiccant pad. The **external** chilled lines see unlimited
room air and sweat continuously, so they need closed-cell insulation, and a wet line against the body
is a comfort problem.

### 6.8 The session planner must know the cooling state — and detect it, not be told

Session length is `duration × ceil(sockets / maxConcurrent)` (`scripts/check-pbm-power.ts`), so
**cooling enters the planner at exactly one variable**. The plumbing is trivial; knowing the state
reliably is not.

**Three facts are needed, and only one is new:**

| Fact | Source | Status |
|---|---|---|
| Electrical contract | PD negotiation, already logged to [SHDR](GLOSSARY.md#shdr) | **exists** |
| Cooling present | accessory-port [UID](GLOSSARY.md#uid), per the `np_module_map` auto-inventory precedent | new, easy |
| **Cooling effective and not exhausted** | coolant-return thermistor + pump-current check | **new, and the one that matters** |

**Presence is not sufficiency, and this is the real problem.** An ice pack attached but melted reads
"present"; a chiller plugged in but saturated reads "present." Latent storage is a **depleting budget** —
182 g covers ~30 min at six tiles while a cascade can run for hours, so **the planner would be
committing to a plan longer than the accessory's capacity.** Better detection does not fix that; it
needs capacity-aware planning, with a re-plan point or a defined fallback to the uncooled cascade when
the budget runs out (`OI-THCOOL-12`).

The right signal is **coolant return temperature**: it measures the effect rather than the claim, it is
the same signal for both accessories, and it degrades gracefully — as the pack melts, return temperature
rises and the planner can derate before anything becomes unsafe.

**Two rules, both inherited rather than invented:**

1. **Fail-safe, verbatim from `SR-FAN-06`** — *absent, stale, or invalid → treated as "cooling NOT
   confirmed" → uncooled thermal term.* That pattern is already reviewed for exactly this shape of
   input; do not write a second one.
2. **A manual declaration may never raise a ceiling.** Manual entry is error-prone, and here it is
   error-prone in the fail-*dangerous* direction: asserting "chiller attached" when it is not yields a
   plan the thermal path cannot sustain. Manual may lower a ceiling; only measurement may raise one.

**Safety is already covered; planning is not.** Path B1's scalp-facing [NTC](GLOSSARY.md#ntc) plus `SR-FAN-03` catch pack
exhaustion as a face-temperature rise, so **no new Class C requirement falls out of this.** What is new
is Class B planning correctness — a session that runs longer than promised, or re-cascades mid-run.
Keeping that line explicit is what keeps an availability feature out of Class C scope.

### 6.9 D-2 applied — the pneumatic loop is not in scope

**D-2 (principal, 2026-08-30): a sealed pneumatic loop is in scope only if it provides a real benefit,
and a benefit not obtainable by other means.** That is a sharper test than "is it shield-safe," and the
loop fails its second limb.

**Both the loop and a static conductive bridge attack the same term.** §2's decomposition makes the
stagnant inter-bowl gap 0.23 m²K/W — 56 % of the outward path. §6.1 stirs it convectively. But a
compliant **thermally-conductive, electrically-insulating gap pad** spanning the same 6 mm shorts it
conductively, and conduction through a solid beats convection across a gap by two orders of magnitude:

| Route | R across the gap |
|---|---:|
| Stagnant air (today) | 0.230 |
| Stirred air (§6.1 loop) | 0.067 |
| **Ceramic-filled gap pad, k ≈ 3 W/m·K** | **0.0022** |

Carried through the network (`bun scripts/check-thermal-network.ts` §15):

| ID | Option | R_out | Tiles | vs base | Moving parts |
|---|---|---:|---:|---:|---|
| RFE | Recirculation + absorber + forced external | 0.125 | 19.7 | 3.28× | blower + tubes |
| **GFE** | **Gap bridge + absorber + forced external** | **0.061** | **40.6** | **6.77×** | **none** |

**Rev 16 — CURRENT** (station deleted, `check-thermal-network.ts` §15). The table above is the one
D-2 was decided on and is kept as its record; this is what the same comparison reads today:

| ID | Option | R_out | Tiles | vs current V | vs as-was base | Moving parts |
|---|---|---:|---:|---:|---:|---|
| RE | Recirculation + forced external | 0.105 | 23.4 | 3.19× | 3.90× | blower + tubes |
| **GE** | **Gap bridge + forced external** | **0.041** | **60.6** | **8.26×** | **10.12×** | **none** |

**D-2's ranking is unchanged and the static stack's lead widens, 2.1× → 2.6×**: removing a series term
common to both rows helps the row whose remainder is smaller more. The absolute counts sit far outside
`OI-PWR-08`'s N ≤ 8 and are an order, not a number; on `NP-THERM-CFD-N1-001`'s coupled lattice GE still
clears all 80 sockets (§5's note).

> **The static stack is 2.1× better than the loop stack, with no blower, no tubes, no acoustic path
> beside the audio modality, and no penetration of any kind.** The loop's benefit is therefore not
> unique to it, and D-2's criterion is not met. **§6.2's pneumatic loop is out of scope**, and with it
> `OI-THCOOL-06` — *(**♻ reopened 2026-09-20 against the collar**)* the ELF magnetic bench measurement was BLOCKING only on the loop's penetration,
> which no longer exists. Both are retained in this document as the record of why, not as live work.

#### 6.9.1 Pad geometry — discrete and boss-co-located, not a sheet

**The obvious shape is wrong.** A continuous sheet across the vault is what the §6.9 arithmetic
assumes, and three fixed features forbid it: `NP-HEX-ZM-001` §5.4a puts **cluster-clamp actuators** in
that gap (one per cluster, on the inner bowl's outer face, **18 clusters** under SYM-1/CONTIG-1);
§5.3c puts the **fluxgate magnetometers** there; and §5.1 requires the bowls to **separate for module
replacement**, so anything spanning the gap is re-compressed at every service event.

> **⚠ Corrected 2026-09-23 (`OI-EMCCAV-11`, GitHub #404; Rev 15).** The middle clause is wrong:
> **§5.3c does not put the fluxgates in the gap.** The sensor body sits on L1, inside the socket-wall
> station, **inboard** of the gap (`NP-HEX-ZM-001` §5.3(c)'s fluxgate-siting paragraph, which owns
> this). **The record also specifies no fluxgate keep-out.** So the fluxgates are not an established
> obstruction to pad coverage. They are an **open question** about whether a planform keep-out is
> needed, and it is EE's. Its two readings are in `NP-EMC-CAV-001` §8.6.1. The first clause has also
> moved on: the clamps are flush (`FLUSH-1`), and the obstruction that now caps coverage is the 18
> cluster controller boards (`NP-EMC-CAV-001` §8.7.3, `OI-EMCCAV-12`). **The discrete-pad conclusion
> below is unaffected.** It rests on the controller boards and on bowl separation, not on the
> fluxgates. The paragraph is kept as written, in the tense of its date.

**So the shape follows the heat, not the area.** Heat arrives at discrete points — `NP-HELMET-GEOM-001`
§3.2's *"boron-nitride-filled thermally-conductive polymer bosses at module heat pickups"*. The pad
pattern should be **one pad per tile, co-located with that tile's BN boss**, sized to the boss
footprint. Discrete pads route around the clamps and fluxgates *(see the 2026-09-23 correction above: the fluxgates are not in the gap)* instead of fighting them, and the
network sees their parallel sum.

**Coverage is the design variable, and §6.9's number assumed the wrong one.** Pads at area fraction φ
sit in parallel with stagnant air over the remaining (1 − φ). From `bun scripts/check-thermal-network.ts`
§16, on a 40 mm [hex tile](GLOSSARY.md#zone-module):

| Pad Ø | Coverage φ | R_gap | R_out (full static stack) | Tiles | vs base | **R_out current** | **Tiles current** | **vs current V** |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 10 mm | 5.7 % | 0.0335 | 0.092 | 26.8 | 4.47× | 0.072 | 34.2 | 4.66× |
| 12 mm | 8.2 % | 0.0243 | 0.083 | 29.7 | 4.96× | 0.063 | 39.2 | 5.35× |
| 16 mm | 14.5 % | 0.0144 | 0.073 | 33.8 | 5.64× | 0.053 | 46.6 | 6.36× |
| **20 mm** | **22.7 %** | **0.0094** | **0.068** | **36.3** | **6.05×** | **0.048** | **51.5** | **7.02×** |
| 25 mm | 35.4 % | 0.0061 | 0.064 | 38.1 | 6.36× | 0.044 | 55.3 | 7.54× |
| *(full area, §6.9 as written)* | *100 %* | *0.0022* | *0.061* | *40.6* | *6.77×* | *0.041* | *60.6* | *8.26×* |

*Rev 16 (`check-thermal-network.ts` §16): the left six columns are HISTORICAL (the absorber's 0.02
"thermally-specified" allowance in the stack); the right three are CURRENT, with no station.*

> **§6.9's headline is optimistic by ~1.1×, not by the large factor a first estimate suggested** —
> **~1.2× on the current stack** (60.6 against 51.5), because with the absorber gone the gap is a larger
> share of what is left, so coverage matters slightly more. R_gap
> alone degrades 4.3× going from full area to a 20 mm pad — but by then the gap has stopped being the
> dominant term, so R_out moves only 0.061 → 0.068 and the ceiling only 40.6 → 36.3. **D-2's conclusion
> is untouched**: every row above, down to a 10 mm pad, still beats the stirred gap's 0.067.

**One mechanical problem this exposes, and it is not small.** The pad must compress against something
rigid. On the outer bowl's inner face the first thing it meets is the **carbon-loaded absorber foam**
(§2's 0.075 m²K/W term), which is itself compressible — so a pad pressed against foam compresses the
*foam*, not the pad, and never reaches its rated conductivity. Two ways out, both needing review:
locally omit the absorber where pads land, creating a rigid path to the CFRP; or make the pad and the
absorber one part. **Local omission is plausible but not free** — the absorber suppresses cavity
resonance rather than providing primary shielding (the mu-metal and Pd-polyester do that), so windows
in it are an [EMC](GLOSSARY.md#emc) question, not a shielding-claim question. **This couples `OI-THCOOL-15` to
`OI-THCOOL-04`** — the absorber's thermal specification and the pad's land are the same decision.

> **→ 2026-09-23: this problem is gone.** The absorber station is deleted (`REQ-CAV-04`, GitHub #391) and
> the outer bowl re-lofted 3 mm inward, so the pad's counterface is **rigid Pd-polyester on mu-metal on
> CFRP**. Neither local omission nor a combined part is needed. `OI-THCOOL-04` is closed; the rest of
> `OI-THCOOL-15` — diameter, coverage, two-face contact, compression set — is unchanged.

**Two constraints the pad inherits, and they are mechanical rather than electromagnetic.** It must be
**electrically insulating and non-magnetic** — the fluxgates sit on the inner bowl and the Helmholtz
coils on the outer, so a conductive or ferrous bridge between them would perturb the cancellation the
pad is not otherwise touching. Ceramic-filled silicone satisfies both. And it must achieve **real
two-face contact across a curved 5–7 mm gap** with the tolerance stack, through hardware already in
that gap (the cluster clamps), and survive **compression set** over repeated bowl separations for
module replacement. That is `OI-THCOOL-15`, and it is now the gating question for the largest single
term in the outward path.

**This also strengthens `NP-PWR-BUDGET-001` §3.3's second lever** rather than competing with it. That
lever proposes a better conductive path to the outer shell *via the existing metallic layers*; this is
a conductive path *across the gap that precedes them*. They are in series and compose.

---

## 7. The ambient lever — real, zero-BOM, and largely already taken

**43.3 °C is a choice, not physics**, and R1 §5.3's wall ("ambient 43.3 °C already exceeds the 42 °C
limit") is a consequence of that choice. Lowering the maximum operating ambient dissolves it at zero BOM
cost. Fitting R1 §5.1's two published ambients gives the max ambient at which each configuration holds
face ≤ 42 °C in the healthy state, with the via fitted:

| Config | Face @ 43.3 °C | **Implied max ambient** | `NP-ENV-OPRANGE-001` full-dose bound |
|---|---:|---:|---|
| T1-std (125 mW/cm²) | 46.7 °C | **37.9 °C** | +35 † |
| T1-peak (190 mW/cm²) | 48.9 °C | **35.4 °C** | +35 † |
| T2-peak (300 mW/cm²) | 52.6 °C | **31.2 °C** | +30 † (T2-D) |

**7.1 — This validates the provisional bounds rather than replacing them.** `NP-ENV-OPRANGE-001`'s
†-marked numbers were placeholders explicitly awaiting THERM-1a C3/C4. They land within ~1–3 °C of what
the R1 data independently implies. **The envelope has already absorbed most of the ambient lever**, which
is why lowering it further buys less than it first appears — and is a good outcome for those bounds.

**7.2 — ✅ RESOLVED (principal): one shared band — full dose ≤ +30 °C, derate +30 → +35, block > +35.**
It arrived in three steps: block +43 → +38 (2026-08-30, physics and use case), +38 → +35 (2026-08-31,
alignment with T2's block), then the whole band shared across every helmet module and the intranasal
probe (2026-08-31, consistency). `NP-ENV-OPRANGE-001` §2, footnote ‖.

**The final step was a product decision, not a thermal one** — *"consistency makes products easier to
understand."* T2-D's numbers were adopted wholesale because it was already the tightest, and a shared
envelope must be the **intersection** of what every module can do, never the union. The result is that
one sentence describes the thermal envelope of the whole line at any tier.

**Two consequences worth stating plainly.**

1. **[T1](GLOSSARY.md#t1)'s full-dose ceiling tightens +35 → +30, and that is a real capability reduction.** Full dose in
   a 32 °C room was previously allowed and now derates. It is **deliberately more conservative than the
   physics requires** — §7's fit puts T1-std's full-dose ceiling at 37.9 °C, nearly 8 °C above the new
   bound — and is paid on purpose in exchange for a single envelope.
2. **`OI-OPR-01` is live again, and this reverses what Rev 6 recorded.** Rev 6 called the T1-A derate
   curve *moot* because the band had zero width. The band is 5 °C wide again, so the curve must be
   specified after all. The work is nonetheless **smaller** than before: one curve now serves every
   helmet module rather than one per module.

`OI-THCOOL-16` is **closed by §7.5**: the block edge at +35 is a discrete transition, and it carries a
1.0 °C band with re-arm at 34.0 °C.

The decisive argument was **use case, not thermal**: there is no non-emergency reason to run the device
in a room above +35 °C, so an envelope reaching +43 bought availability nobody wants — and paid for it
with a derate band the design was never validated across, since §7's fit puts T1-std's full-dose ceiling
at **37.9 °C**. Aligning the block with that number costs nothing anyone wanted.

**A third benefit that was not the reason but is worth recording.** `NP-PWR-BUDGET-001` §3.4 supplies an
efficacy **floor** — 0.02–0.3 W/cm², 10–120 J/cm², with *"under-dosing, not mechanism failure, explains
most nulls."* Near the top of the old 35→43 band the derated duty approached that floor, so the device
could run to completion and report a finished session while delivering a sub-threshold dose. **A null
session is indistinguishable from a real one to the person wearing it**, which makes that failure mode
worse than a refusal. The narrower 35→38 band stays clear of it. The exact crossover was not computed —
it needs the derate curve, itself provisional under `OI-OPR-01` — so this is a supporting argument, not
a load-bearing one.

**7.3 — Lowering ambient does NOT resurrect Path A, and cannot.** The C2 fault case pins the junction at
its 62 °C throttle setpoint and solves for the face; the face lands at 60.2 °C because it is 1.6 mm from
a 62 °C plane, **almost independently of ambient**. Ambient is not the variable in that case. `SR-FAN-01`,
`SR-FAN-03` and Path B1 stand unchanged. Similarly, R1 §3's fan-off safe-duty ceiling improves only from
~4.5 to ~9.0 mW/cm² between 43.3 °C and 25 °C — **halt-or-trickle at both ends.** No ambient choice
changes the character of the fan-fault derate.

---

**7.4 — ✅ DECIDED (D-4, 2026-09-02): the session length is fixed, dose scales with duty, and the
ramp is clamped at the efficacy floor and refuses below it. `OI-THCOOL-17` closes.**

`NP-ENV-OPRANGE-001` §1 said *"linear **duty** derate T_f → T_max"* and stopped there. Duty scales;
**nothing said whether the session extends to compensate**, and the two readings are not
interchangeable. Rev 8 put both on the table and concluded neither was free. They are not equally
unfree, and §17 of `bun scripts/check-thermal-network.ts` produces every figure below.

**7.4.1 — The reading as written, and how much of it is actually pathological.**

| Ambient | Duty | Dose (60 J/cm² protocol) | |
|---:|---:|---:|---|
| ≤ 30 °C | 100 % | 60 J/cm² | full dose |
| 32 °C | 60 % | 36 | under-dosed — **but inside the 10–120 J/cm² band** |
| 34 °C | 20 % | 12 | still inside it, barely |
| **34.2 °C** | 17 % | **10** | **reaches `NP-PWR-BUDGET-001` §3.4's efficacy floor** |
| 34.5 °C | 10 % | 6 | **sub-threshold — a session that cannot work** |

Rev 8 read this as the D-1 failure mode restored wholesale. **It is narrower than that, and the
correction matters because it sizes the fix.** §3.4's therapeutic window is 10–120 J/cm², so a
derated 36 J/cm² session is a *weaker* treatment, not a null one — most of the 5 °C band lands
inside the window. Only the top **~0.8 °C** does not, and that sliver is where the device runs to
completion and cannot work. **A null session is indistinguishable from a real one to the person
wearing it**, which is what makes it worse than a refusal. The crossover moves with the protocol's
dose — 33.8 °C at 40 J/cm², 34.6 °C at 120 — so it is **per-protocol, not one temperature.**

**7.4.2 — The dose-preserving reading is not a trade. It breaches the one thermal-injury line the
document set draws, and that is what decided D-4.**

Rev 8 costed extension in minutes: a 20-minute session becomes 100 min at 34 °C. The right unit is
CEM43. **The derate band is by construction the region where the face is held at the 42 °C
interlock** — that is what the derate is *for* — so `NP-PWRSRC-001` §5.5's accumulation rate of
**0.25 CEM43/min at the limit** is the design condition inside the band, not a pessimistic overlay:

| Ambient | Duty | Extended session | **CEM43, one session** |
|---:|---:|---:|---:|
| 30 °C | 100 % | 20 min | 5.0 |
| 32 °C | 60 % | 33 min | 8.3 |
| 34 °C | 20 % | 100 min | **25.0** |
| 34.5 °C | 10 % | 200 min | **50.0 — past the 40 CEM43 concern line** |

> **A routine 20-minute protocol, run in a 34.5 °C room under the dose-preserving reading, exceeds
> `NP-PWRSRC-001` §5.5's 40 CEM43 line in a single session.** Fixed length holds it at **5.0 CEM43
> at every ambient in the band**, because duty, not duration, is what moves. §5.5 already stated the
> mechanism in general terms — *"the interlock caps temperature and says nothing about how long the
> face may stay there"* — and found it in cascading; extension is the same defect reached from the
> other direction, and it arrives without anyone choosing it, as the default reading of one word.

**This is why D-4 is not a balance of costs.** Under-dosing inside the therapeutic window is a
weaker session; extension past the concern line is a thermal-dose exposure. The first is fixable
with a clamp; the second is not fixable at all without an arbitrary length cap — and at that cap
extension is back to under-dosing, so it **relocates the failure mode rather than removing it.**

**7.4.3 — The clamp: derate to the efficacy floor, then refuse.**

| Protocol full dose | Length | Duty floor | **Blocks at** | (was) | CEM43 at its own length |
|---:|---:|---:|---:|---:|---:|
| 40 J/cm² | 13.3 min | 25 % | **33.8 °C** | 35.0 °C | 3.3 |
| 60 J/cm² | 20 min | 17 % | **34.2 °C** | 35.0 °C | 5.0 |
| 90 J/cm² | 25 min | 11 % | **34.4 °C** | 35.0 °C | 6.3 |
| 120 J/cm² | 30 min | 8 % | **34.6 °C** | 35.0 °C | 7.5 |

This is **D-1's own principle one level down — do not run a session that cannot work; refuse it** —
and it costs **at most 1.3 °C** off the top of an envelope §7.2 already records as ~8 °C more
conservative than the physics requires.

**Rev 7's "one curve for every module" is not disturbed.** The duty curve is unchanged and still
shared by T1-A, T1-B, T1-C, T2-D and the intranasal probe. What is per-protocol is only **where a
protocol stops walking down it**, since the floor binds on *delivered dose* and the derate is
multiplicative. `OI-OPR-01` therefore specifies **one curve plus a termination rule**, not a family
of curves — strictly less work than Rev 7 left it with.

**7.4.4 — The clamp is a Class B refusal, and `OI-THCOOL-17`'s own premise about where the dose
input lands is corrected here.**

`OI-THCOOL-17` said the per-protocol block *"makes `NP-FW-POE-001`'s gate need protocol dose as an
input."* **The descriptor needs it; the Class C gate must not have it.**

- **Running a sub-threshold [PBM](GLOSSARY.md#pbm) session is ineffective, not hazardous.** By `NP-ENV-001` §4's own
  class rule that makes the floor an **Efficacy**-class bound, and Efficacy-class bounds are not
  enforced in [SW-01](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04). Siting it there would put an efficacy computation inside the certified Class C
  boundary and re-open that boundary every time `NP-PWR-BUDGET-001` §3.4's floor is revised — for a
  quantity that cannot injure anyone.
- **`NP-FW-POE-001` §1's load-bearing property survives untouched.** The [MCU](GLOSSARY.md#mcu)'s authoritative table
  still terminates at 0 % above +35 °C; the floor clamp only ever refuses *earlier*. A descriptor
  that overstates its dose therefore degrades **its own efficacy guarantee and nothing else** — it
  cannot widen any thermal bound, because +35 is not its to move.
- **Efficacy-class does not mean dismissible here.** `NP-ENV-001` §4 pairs SOFT with a dismissible
  warning, and that default is wrong for this one bound for D-1's exact reason: the user cannot tell
  a null session from a real one, so "run it anyway" is a choice made without the information that
  would inform it. It is a **non-dismissible Class B refusal** in SW-02 ([session runner](GLOSSARY.md#session-runner)) and SW-03
  (app). SW-02 runs on the [main processor](GLOSSARY.md#main-processor), so **Autonomous operation is covered without the app present.**

The encoding — `dose_full_dJ`, a derived `duty_floor_pct`, and a distinct refusal reason — is
specified in `NP-FW-POE-001` §3. Residuals: `OI-THCOOL-19`, and `OI-POE-09` — **splitting the two
edges across two classes leaves `OI-THCOOL-16`'s latch with two candidate owners.** §6.1 says the
latch is SW-01 state, which was written when both edges were Class C; either SW-02 signals SW-01 (a
Class B write into Class C state — restricting only, so no hazard, but it needs a segregation
argument) or each class carries its own latch. Nothing here is unsafe in either arrangement; it is
unspecified, which is why it is raised rather than assumed.

> **CLOSED 2026-09-15 — each class carries its own latch** (`NP-PWR-THERM-001` §10.1, PWRTH-D-5).
> A floor refusal sets the **SW-02 efficacy latch**; the §6.1 Class C latch is a distinct object and
> the two never write to each other. Admission requires both clear, composed at the admission test
> in `NP-FW-POE-001` §5's existing `min()` shape. The efficacy edge also gets its own band, chosen
> in dose: `Δ = max(1.0 °C, 50/D °C)` (PWRTH-D-6). `OI-THCOOL-19` is unaffected.

**7.4.5 — One consequence that reads backwards, stated because it will be misread.**

A **120 J/cm² protocol survives to 34.6 °C; a 40 J/cm² protocol blocks at 33.8 °C.** The heavier
protocol runs in the hotter room. That is arithmetically correct — the floor is on delivered dose,
and 8 % of 120 still clears 10 J/cm² where 25 % of 40 only just does — but it inverts the
intuition, and it means the only honest advice at a refusal is *"a higher-dose protocol may still
run,"* never *"try a shorter one."* That is an odd sentence to put in front of a user and it is not
an [HFE](GLOSSARY.md#hfe) detail: `OI-THCOOL-18`.

**It is also not free, and the clamp inherits §7.4.2's objection in bounded form.** The heavier
protocol buys its extra 0.8 °C by spending 2.3× the time at the ceiling (7.5 against 3.3 CEM43).
**The difference from the extension reading is the bound, and it is the whole distinction:** the
time spent is the protocol's *own declared length*, fixed at authoring time and already audited
across the protocol library by `scripts/check-thermal-dose.ts`, not a new ambient-dependent length
that nothing in the document set has assessed.

**One thing this does not change.** The band applies to PBM only. `NP-ENV-OPRANGE-001` §5's
intersection rule leaves EEG-only at +5 → +45 and [tDCS](GLOSSARY.md#tdcs) at −10 → +45, so a user in a 33 °C room keeps
full-capability [EEG](GLOSSARY.md#eeg) and [tES](GLOSSARY.md#tes). Only PBM protocols derate, which bounds the blast radius considerably.

---

**7.5 — ✅ RESOLVED (`OI-THCOOL-16`): hysteresis on the ambient hard edges — 1.0 °C, anchored on the
effective block, applied as a raised admission bar rather than a hold-off.**

The block edge is a **discrete** transition: below it a session is admitted, above it denied. Every
discrete transition driven by a noisy, drifting input chatters unless re-entry is separated from exit.
The derate ramp needs no such treatment — it is continuous, and ±0.2 °C of ambient noise moves duty by
±4 %, which nobody can perceive. **Only the hard edges need a band: the +35 °C block, the cold block at
the low bound, and — if `OI-THCOOL-17`'s efficacy clamp is adopted — the floor-clamp edge that replaces
the flat 35.**

**7.5.1 — The band is 1.0 °C, and three independent bounds land on it.**
`bun scripts/check-thermal-network.ts` §18:

| Bound | What it says | Number |
|---|---|---:|
| **Representation** | `adc_to_celsius()` returns whole degrees (`uint8_t`), so 1 °C is the smallest band the shipped sense path can express. The *analog* chain is not the limit — 70 [ADC](GLOSSARY.md#adc) counts/K at the edge is 0.014 K/LSB, ~0.04 K at 3 LSB of noise | **≥ 1.0 °C** |
| **Environment** | A hysteresis band suppresses cycling only when it exceeds the input's peak-to-peak excursion, and a room's own thermostat differential is 0.5–1.0 °C. A band inside that sits inside the room's oscillation and does nothing | **≥ 1.0 °C** |
| **Availability** | The band is a wait. At 1–3 °C/h of room recovery, 1.0 °C costs **20–60 min** before a denied session can be retried; 2.0 °C costs 40–120 min | **≤ ~1.0 °C** |

**The floors and the ceiling meet at one number, which is the whole argument for it.** It is also why
the junction interlock's **7 °C** band (`NP_NTC_CUTOFF_DEG_C` 62 / `NP_NTC_REARM_DEG_C` 55) is not the
precedent to copy, despite being the obvious one in the tree. That latch is a **reactive fault** where
over-cutting is free — a cranial domain that stays cut for an extra minute costs nothing. This is a
**predictive admission gate**, where the band is charged directly to the user as a wait: 7 °C here is
2.5–7 hours, which is not a hysteresis band but a lock-out.

**The 20–60 minute wait is a real cost and is accepted, not waved away.** It is paid only by a user
whose room is within 1 °C of a block that already sits ~2.9 °C below §7's fitted 37.9 °C full-dose
ceiling — and the alternative is a device that starts, refuses, and starts again on the same room.

**7.5.2 — The mechanism: the latch raises the bar, it does not hold the device off.**

The naïve form — "once blocked, deny everything until ambient falls" — is both over-restrictive and
wrong per-protocol, because under `OI-THCOOL-17` the block is not one temperature. A **higher**-dose
protocol tolerates a **higher** ambient (its derated dose reaches the 10 J/cm² floor later: 34.6 °C at
120 J/cm² against 33.8 at 40), so a blanket hold-off would deny a session that is genuinely admissible.

The form specified instead:

> **While the latch is set, admission tests `ambient ≤ T_block_eff − Δ` instead of `ambient < T_block_eff`,
> where `T_block_eff` is that protocol's own effective block anchor and Δ = 1.0 °C.** The latch is set
> whenever an admission is denied on ambient, or a mid-session re-read crosses the anchor. It is cleared
> by any evaluation that passes the margined test continuously for `t_dwell` (§7.5.4).

Three properties follow, and each is the reason for the shape:

1. **It is strictly more restrictive than the unlatched test, at every ambient and every protocol.** So
   it composes with the `min()` of `NP-FW-POE-001` §5 without touching that rule's proof — a term that
   can only move the bar down in temperature cannot widen safety.
2. **It is per-protocol without any latch bookkeeping.** No stored anchor, no map of which envelope
   latched: one boolean and one dwell timer, evaluated against whatever anchor the current request
   computes.
3. **It is anchored on `T_block_eff`, not on 35.0.** `T_block_eff = min(TABLE_block, POE_block)` today
   and per-protocol if `OI-THCOOL-17` adopts the efficacy clamp. **The rule therefore holds whichever
   way 17 lands, which is why 16 closes now rather than waiting on it.** Re-arm points either way:

| Anchor | Block | Re-arm |
|---|---:|---:|
| Flat block, as specified today (§7.2) | 35.0 °C | **34.0 °C** |
| 40 J/cm² protocol, under `OI-THCOOL-17`'s clamp | 33.8 °C | **32.8 °C** |
| 60 J/cm² protocol | 34.2 °C | **33.2 °C** |
| 120 J/cm² protocol | 34.6 °C | **33.6 °C** |

**7.5.3 — A mid-session crossing terminates the session; it never pauses it.**

The coarse periodic ambient re-read (`NP-FW-POE-001` §6) can cross the anchor mid-session. It must end
the session, not suspend it, for three reasons that all point the same way. **(i)** A resumed session is
a split, partially-dosed session, and its completion report would claim a dose it did not deliver —
the D-1 failure mode again, one level down. **(ii)** Suspend/resume cycles *add* time-at-ceiling, and
time-at-ceiling is what drives CEM43 (`NP-PWRSRC-001` §5.5), so the "gentler" option is the thermally
worse one. **(iii)** A resume path is an automatic re-entry loop — precisely the loop this item exists
to remove, sited at the worst possible place. **With no automatic re-entry anywhere, chatter is
impossible by construction, and Δ only governs the next *user-initiated* start.** The session record
reports the dose actually delivered, honestly, as a terminated session.

**7.5.4 — The dwell time is not free-standing; it inherits `OI-ENV-05`.**

Clearing the latch also requires the margined test to hold continuously for a dwell `t_dwell`. Its value
depends on a decision not yet made — **which sensor is "ambient".** `NP-FW-POE-001` §6 leaves it as "NTC
read at session start before self-heating, **and/or** a dedicated ambient NTC", and the shipped MCU
config has no ambient channel at all (five cranial sense domains plus the hub NTC).

- **Dedicated ambient NTC, outside the thermal path:** `t_dwell` = **60 s**, enough to reject transient
  air movement, negligible against a 20–60 min wait.
- **Hub NTC as ambient proxy:** `t_dwell` must exceed the device's own self-heat decay, which is minutes,
  not seconds — **≥ 5τ_hub**, and τ_hub is unmeasured.

**Either way the error is fail-safe**: a self-heat-contaminated proxy reads *high*, making the gate more
restrictive after a session, never less. So the dwell can be specified as a rule now and given its number
when `OI-ENV-05` closes; nothing downstream is blocked on it.

**7.5.5 — Three things this deliberately does not do.**

- **It does not persist across a power cycle.** The latch is RAM state; unplugging clears it. That is a
  dodge, and it is an acceptable one, because **the dodge cannot cross the safety bound** — it buys
  re-entry only in the band between `T_block_eff − Δ` and `T_block_eff`, where the plain admission test
  already passes. Persisting it would mean [NVRAM](GLOSSARY.md#nvram) writes (`NP-FW-NVRAM-001`) for a usability latch with
  no safety content.
- **It adds no SHDR field.** The existing `NP_POE_OUT_OF_RANGE` denial reason covers it; distinguishing
  "denied on the margined test" from "denied on the plain test" is diagnostic only, and a new field would
  need a `docs/reference/data-architecture-detail.md` §5.1 boundary resolution to earn its place.
- **It changes no descriptor format.** Δ and `t_dwell` live in the Class C versioned envelope table
  alongside the bounds they modify, not in the POE block — which avoids a trap worth naming: **a margin
  parameter composes by `max()`, not `min()`.** If Δ were ever descriptor-supplied and folded into
  `NP-FW-POE-001` §5's `min()`, a stale or hostile descriptor supplying Δ = 0 would erase the hysteresis
  while appearing to obey the rule that the descriptor can only restrict. The direction of "restrictive"
  inverts for a parameter that is itself a margin. `NP-FW-POE-001` §6.1 records this.

Normative encoding, enforcement flow, failure modes and verification: **`NP-FW-POE-001` §6.1**.

## 8. Recommendation

**Sequenced, cheapest-first. Nothing here is a safety change; §4.1 governs.**

| # | Action | Cost | Worth | Owner |
|---|---|---|---|---|
| 0 | **Close `OI-R1-03`** — pin the existing fan's airflow path | ~0 | Gates every baseline below | ME + Thermal |
| 1 | ~~**Thermally specify the EMI absorber** (§6.3)~~ **DONE BY DELETION 2026-09-23** (`REQ-CAV-04`, 3 mm re-loft binding) | [CAD](GLOSSARY.md#cad) re-loft, carried in `OI-ART-01`'s shell re-scope | 0.075 → **0** (outward 0.410 → 0.335) | ME + EMC |
| 2 | **Attack the via interface, not the via** (§3) | TIM + mounting | ~90 % of via-path R | ME |
| 3 | **Conductive gap bridge across the inter-bowl gap** (§6.9) — supersedes the pneumatic loop, which D-2 puts out of scope | Gap pad + assembly force | **0.23 → ~0.002** | ME |
| 4 | **Forced external convection** (§6.4) | Depends on step 0 | 0.10 → ~0.033 | ME |
| 5 | **Optional accessories** (§6.7): hip ice pack, TEC base-station chiller | $52–107 / $33–71, accessory not base BOM | Envelope; concurrency only with mains watts | ME + FW |
| — | *On-head TEC, scalp-gap ventilation, vapour compression* | — | **Not recommended** (§6.5, §6.7, §9) | — |

Steps 1 and 2 are incremental work on an adopted architecture with no EMF, regulatory or architectural
consequence, and together are worth roughly half of §5's total. **Do them regardless of what is decided
about step 3.**

**Four decisions, all closed:**

- **D-1 — ✅ DECIDED (principal), in three steps, ending in one shared band: full dose ≤ +30 °C, derate
  +30 → +35, block > +35, on every helmet module and the intranasal probe.** (i) Block +43 → +38
  (2026-08-30) on **use case, not thermal** — there is no non-emergency reason to run the device in a
  room above +35 °C, so an envelope reaching +43 bought availability nobody wants; it also aligned the
  block with §7's 37.9 °C full-dose ceiling and retired the band where derated duty approached the
  `NP-PWR-BUDGET-001` §3.4 efficacy floor. (ii) Block +38 → +35 (2026-08-31) on **tier consistency** —
  T2-D already blocked at +35, so a T1 → T2 upgrader would otherwise meet a tighter limit on the more
  expensive tier. (iii) The **whole band** shared (2026-08-31) on **product consistency**, adopting
  T2-D's numbers wholesale because a shared envelope must be the intersection of what every module can
  do. Applied to `NP-ENV-OPRANGE-001` §2/§4/§5; those rows are decided rather than `†` provisional.
  **Two consequences:** T1's full-dose ceiling tightens +35 → +30, a real and deliberate capability
  reduction; and **`OI-OPR-01` is live again** — Rev 6 had recorded the derate curve as moot on a
  zero-width band, and the band is 5 °C wide once more, though one curve now serves every module.
  Hysteresis on the +35 block edge is specified in §7.5 (`OI-THCOOL-16`, closed).
- **D-2 — ✅ DECIDED 2026-08-30 (principal): in scope only for a real benefit not obtainable by other
  means — and §6.9 finds it is obtainable otherwise, better.** A static conductive gap bridge attacks
  the same 0.23 m²K/W term and reaches **40.6 tiles against the loop's 19.7**, with no moving parts and
  no penetration. *(Rev 16, station deleted: **60.6 against 23.4** — the ranking holds and the margin
  widens; the decision is not reopened.)* **The pneumatic loop is out of scope; `OI-THCOOL-06` is closed with it.** *(**♻ Superseded 2026-09-20** — reopened against the collar rather than the loop; principal direction.)* The
  criterion did the work here — "is it shield-safe" would have kept the loop alive, and "is the benefit
  unique to it" killed it. Replacement gating question: `OI-THCOOL-15`.
- **D-3 — ✅ DECIDED 2026-08-30 (principal).** Both accessories go on the roadmap. **Priority follows
  value delivered: the TEC base-station chiller is the higher priority; the hip ice pack is low.**
  §6.7.1 is why — the chiller brings the watts that actually move `maxConcurrent`, and the ice pack
  does not. **All marketing claims must be honest, so the ice pack is to be marketed only for what it
  does:** it extends the ambient envelope and does **not** shorten sessions on a 45 W brick. The
  session-time claim belongs to the base station alone. This is a binding constraint on copy, not an
  observation, and it is the same prohibition `NP-PWRSRC-001` §12 states — do not sell a source that
  changes nothing. Recorded in `docs/reference/accessories-roadmap.md`; a complete ordered priority
  set across **all** accessories is raised as a general TODO in
  `docs/status/pending-decisions.md` §13.2.
- **D-4 — ✅ DECIDED 2026-09-02: fixed session length, dose scales with duty, and the ramp is
  clamped at the efficacy floor (§7.4).** Rev 8 raised the question and called both readings costly;
  they are not equally costly. **The dose-preserving reading puts a routine 20-minute 60 J/cm²
  protocol past `NP-PWRSRC-001` §5.5's 40 CEM43 concern line in a single session at 34.5 °C** — 50
  against the 5.0 that fixed length holds anywhere in the band — because the derate band is by
  construction where the face sits at the 42 °C interlock, and extension multiplies time there by
  1/duty. That is §5.5's own finding arriving by default, as the reading of one unqualified word.
  **The clamp:** derate down the shared curve to the duty at which the protocol reaches
  `NP-PWR-BUDGET-001` §3.4's 10 J/cm² floor, then refuse — 33.8 / 34.2 / 34.6 °C at 40 / 60 /
  120 J/cm², costing at most 1.3 °C. **Three consequences recorded rather than discovered:**
  (i) Rev 7's one-curve-for-every-module result is **intact** — the curve is shared, only the
  termination point is per-protocol, so `OI-OPR-01` gains a rule, not a family of curves;
  (ii) the floor is an **Efficacy**-class bound and is enforced as a **non-dismissible Class B
  refusal in SW-02/SW-03, never in the Class C gate** — which corrects `OI-THCOOL-17`'s own premise
  about where protocol dose belongs, and leaves `NP-FW-POE-001` §1's load-bearing property untouched;
  (iii) the clamp **inverts dose ordering** — the heavier protocol runs in the hotter room —
  correct but backwards-reading, and it costs 2.3× the time at ceiling, bounded by the protocol's own
  declared length rather than an ambient-dependent one (`OI-THCOOL-18`). Applied to
  `NP-ENV-OPRANGE-001` §1/§2/§7 and `NP-FW-POE-001` §1/§3/§4/§5/§9.

---

## 9. What this study rejects, and why

**Ventilating the scalp gap** (inner shell to skull) was assessed and is not carried forward. It is
thermodynamically the correct node — a forced film at the face against 25 °C air removes ~425–850 W/m²
against an inward budget of 47.4 W/m² — and it need not touch the shield, since the helmet mouth is
already open. Four things defeat it:

1. **It inverts at the case it would have to survive.** At 43.3 °C ambient the same film *adds* ~65 W/m²
   to a 42 °C-limited surface. It can never be a safety mechanism.
2. **The channel does not exist.** The gap is 0.6–1.0 mm (`NP-HELMET-GEOM-001` §2, 1.0 mm on optical
   modules), packed with hair — hair being why optical contact is unachievable in the first place
   (`NP-THERM-BEZEL-001` §2) — and discontinuous, since T1-B electrode pods protrude *past* the bezel
   plane to skin contact, blocking flow at every electrode site.
3. **It is the optical path.** It contains the PDMS windows, the PD1 baffle and the PD2 backscatter
   aperture. Forced unfiltered air across them is a fouling accelerator on the surfaces the J/cm² dose
   claim depends on. Filtering returns to point 2.
4. **Hygiene.** T2 is multi-patient by design; forced air over a scalp and back into the assembly is a
   cross-contamination path and fights the `NP-FAI-001` ingress qualifications.

**External cavity ventilation** is rejected on §4.2 and §5: it is worth less than the shield-safe
alternative *and* costs the ELF magnetic claim. It should not be revisited.

---

## 10. Open items

| Ref | Item | Owner | Blocking? |
|---|---|---|---|
| **OI-THCOOL-01** | Add convective stirring of the cavity gas as a fourth lever in `NP-PWR-BUDGET-001` §3.3, whose three-item list covers only conduction | Thermal | No |
| **OI-THCOOL-02** | Set the tube acoustic-velocity bound against the audio/bone-conduction noise floor, not a comfort number; it sizes the bore | ME + Audio | No |
| **OI-THCOOL-03** | Replace assumed convection coefficients (h = 30 stirred, 30 forced external, 10 natural) with CFD or bench values | Thermal | No |
| ~~**OI-THCOOL-04**~~ | ~~Thermally specify the Layer 4 EMI absorber~~ **✅ CLOSED 2026-09-23 — the station is DELETED** (`REQ-CAV-04` taken, GitHub #391; `NP-EMC-CAV-001` §8.2), with the 3 mm bowl re-loft binding: outward path **0.410 → 0.335**. There is nothing left to specify. History: unblocked 2026-09-20 by `NP-EMC-CAV-001` §8.1, which found the station supplied 0.26 dB of a 26.2 dB requirement. **The ceramic-filled substitution (0.355, `REQ-CAV-03`) survives only as `OI-EMCCAV-08`'s fallback**, at a thickness set by the ±0.80 clamp tolerance stack, if `MECH-2`'s spring plungers cannot cover it | ME + EMC | — (closed) |
| **OI-THCOOL-05** | Characterise the via *interface* (contact + spreading + sink), which §3 shows is ~90 % of that path's resistance | ME | No |
| **OI-THCOOL-15** | **Gap-pad geometry and contact (§6.9.1).** Fix the pad diameter and coverage fraction against the cluster-clamp and fluxgate keep-outs *(2026-09-23: no fluxgate keep-out is specified. Whether one is needed is `OI-EMCCAV-11`, an EE decision, per `NP-HEX-ZM-001` §5.3(c). The fluxgate bodies are not in the gap. The coverage cap now comes from the cluster controller boards, `OI-EMCCAV-12`)*; establish real two-face contact across the curved 5–7 mm gap under the tolerance stack; and ~~resolve **what the pad compresses against**~~ (**✅ answered 2026-09-23: the rigid Pd/mu-metal/CFRP bowl**, because the absorber station is deleted — `REQ-CAV-04`). Must be electrically insulating and non-magnetic (fluxgates inner, Helmholtz outer), and survive compression set over repeated bowl separations. **Coupled to `OI-THCOOL-04`** — the absorber's thermal spec and the pad's land are one decision. **The gating question for the largest term in the outward path.** **UNBLOCKED ON THE EMC SIDE 2026-09-20 by `NP-EMC-CAV-001` §8.1** — there is no electrical requirement on that station in 420 MHz – 3 GHz, so "what the pad compresses against" is now a purely mechanical question and needs no EMC clearance. **Rev 3 goes further: if the station is deleted (§8.2, re-loft binding), "what the pad compresses against" is the bare Pd-polyester/CFRP bowl and this sub-question disappears entirely** — which makes `OI-EMCCAV-08` (`MECH-2`) the prior question for this row too. **The rest of the mechanical half — diameter, coverage, two-face contact, compression set — is untouched and still gates** | ME (~~+EMC~~) | **Gates §6.9** |
| ~~OI-THCOOL-17~~ | **✅ CLOSED 2026-09-02 by D-4 (§7.4) — fixed session length, dose scales with duty, and the ramp is clamped at `NP-PWR-BUDGET-001` §3.4's 10 J/cm² floor and refuses below it.** The dose-preserving alternative was not merely costly: it puts a 20-minute 60 J/cm² protocol at **50 CEM43 at 34.5 °C, past `NP-PWRSRC-001` §5.5's 40 concern line in one session**, against 5.0 for fixed length anywhere in the band. Effective block becomes per-protocol (33.8 / 34.2 / 34.6 °C at 40 / 60 / 120 J/cm²), at most 1.3 °C. **This item's own premise is corrected in closing it:** the descriptor gains protocol dose, but the **Class C gate must not** — a sub-threshold session is ineffective, not hazardous, so it is an Efficacy-class bound enforced as a non-dismissible **Class B** refusal in SW-02/SW-03 (`NP-FW-POE-001` §3/§4). `OI-OPR-01` inherits a **termination rule on one shared curve**, not a family of curves. **Costs `OI-THCOOL-16` nothing**: §7.5 anchored its band on `T_block_eff`, not on the constant +35, so the floor edge inherits the 1.0 °C hysteresis and the terminate-never-pause rule already, and §7.5's *"if the clamp is adopted"* conditional is now simply the case. Residuals: `OI-THCOOL-18`, `-19`, `-20` | — (closed) | — |
| ~~OI-THCOOL-16~~ | **✅ CLOSED 2026-09-02 by §7.5.** Band **Δ = 1.0 °C** on every ambient hard edge, anchored on `T_block_eff = min(TABLE_block, POE_block)` rather than on the constant 35.0, and applied as a **raised admission bar** (`ambient ≤ T_block_eff − Δ` while latched) rather than a hold-off — strictly more restrictive at every ambient, so it composes with `NP-FW-POE-001` §5's `min()` untouched. A mid-session crossing **terminates** the session rather than pausing it, which removes the last automatic re-entry path. Normative in `NP-FW-POE-001` §6.1. Retained struck-through per `NP-CONV-001` §4. **Residual, not blocking:** `t_dwell` inherits `OI-ENV-05` (60 s with a dedicated ambient NTC, ≥ 5τ_hub with the hub NTC as proxy — fail-safe either way), and a sub-1 °C band would need the ambient path specified at 0.1 °C resolution → `OI-POE-06` | FW (closed) | — |
| ~~OI-THCOOL-16 (original text)~~ | **Hysteresis on the +35 °C PBM ambient cliff.** With the derate band collapsed (Rev 6), the T1-A envelope is a hard block at a single temperature, so an ambient NTC sitting on +35 could chatter start/stop. Specify the hysteresis band and its interaction with `NP-FW-POE-001`'s gate | FW | No |
| **OI-THCOOL-18** | **The dose-ordering inversion is a human-factors problem, not a copy problem (§7.4.5).** Because the floor binds on delivered dose and the derate is multiplicative, a **120 J/cm² protocol runs in a hotter room than a 40 J/cm² one** — heavier survives longer. The only honest advice at a refusal is therefore *"a higher-dose protocol may still run"*, which reads as an instruction to take more treatment because the room is hot. Establish whether that can be said safely at all, or whether the refusal should name the room rather than the protocol; owned with `NP-HFE-001`/`NP-HFE-002`. **Do not resolve it by hiding the inversion** — a user who discovers it unaided will read it as a fault | HFE + App | No |
| **OI-THCOOL-19** | **Protocol dose becomes a signed descriptor input, and nothing yet checks it against what the protocol actually commands.** `NP-FW-POE-001` §3 gains `dose_full_dJ`; the floor clamp is computed from it. Overstating it cannot widen any thermal bound (§7.4.4) — the Class C table still blocks at +35 — but it silently defeats the efficacy guarantee this decision exists to provide, which is the very failure mode D-4 closes, re-entering through the descriptor instead of the ambient. Specify the consistency check between `dose_full_dJ` and the commanded [irradiance](GLOSSARY.md#irradiance) × duty × length, where it runs (app sign-time, SW-02 admission, or both), and what an inconsistency does | FW + App | No |
| **OI-THCOOL-20** | **A sub-threshold session is sometimes the point — T2 research needs a way to say so.** The clamp refuses any session below 10 J/cm², but sham and dose-ranging arms are deliberately sub-threshold, and `NP-IRB-001`/the T2 scripting [API](GLOSSARY.md#api) can legitimately request one. Decide whether a signed research descriptor may declare intent and bypass the **efficacy** floor (never the +35 thermal block), and how that is surfaced to the wearer without unblinding the arm. **Not a T1 question** — the T1 refusal is absolute | FW + Clinical | No |
| **OI-THCOOL-21** | **✅ RE-BASELINED 2026-09-23 (Rev 16, GitHub #407) — held OPEN on two things, neither of them the re-run.** Every script now carries a CURRENT case beside a labelled HISTORICAL one, constants in `scripts/thermal-outward-path.ts`; §4, §5, §6.7, §6.9 and §6.9.1 carry current tables; `NP-THERM-SINK-001` Rev 3, `NP-THERM-CFD-N1-001` Rev 2 and `NP-THERM-CFD-R1-001` Rev 2 updated. Results in the Rev 16 banner. **Still open on `OI-SINK-10` only** — `OI-EMCCAV-07` was answered by `NP-THERM-BOWL-001` (Rev 14), and its `OI-THBOWL-05` hand-back is answered in the Rev 16 banner (current path 0.335; SINK's k-0.05 foam gives 0.350, asserted). **`OI-SINK-10`** — the binding 3 mm re-loft shrinks the exterior the via rejects through by 4.6 %, raising `SPEC-SINK-01` 1.08 → 1.14 K/W and moving the N = 6 floor-case face **+0.2 K** and its occlusion crossing 0.72 → 0.64: the one scalp-side figure that gets **worse**, flagged to the principal and **not** absorbed into any limit. *Original text:* **Re-baseline the outward path at 0.335 m²K/W now that the Layer 4 absorber is deleted (2026-09-23, `REQ-CAV-04`).** `scripts/check-thermal-network.ts` (`R_FOAM`), `check-thermal-multitile.ts` (`R_CAV_AMB`), `check-thermal-sink.ts` (the absorber layer) and every table in §4–§6 of this document, `NP-THERM-SINK-001` §3.1 and `NP-THERM-CFD-R1-001` §2 still carry the 0.410 baseline with the foam in it. They are **conservative** (the real path is less resistive), so nothing they conclude about a safety ceiling is weakened — but every *capability* figure (§5's aggregate ceiling, D-2's option ranking, the GFE 6.77×) is understated, and none may be quoted as current until re-run. Do together with `OI-EMCCAV-07` (outer-bowl heat budget) | Thermal | No — conservative on every per-area figure; **see `OI-SINK-10` for the one that is not** |
| **OI-THCOOL-06** | **♻ REOPENED 2026-09-20 (principal direction) — AGAINST THE COLLAR, NOT THE LOOP.** **Bench-measure ELF magnetic leakage through a formed mu-metal chimney collar at the posterior boss, and the permeability the forming costs.** The 2026-08-30 closure below is **retained and correct on its own terms** — D-2 did put the pneumatic loop out of scope — but its trigger, *"reopen only if the loop is revived"*, **was too narrow**: the measurement is about a **formed collar at a penetration**, not about what passes through it. Two things now need it, neither pneumatic. **(a) The collar exists either way.** `NP-DRV-SHELL-002` §4.3 routes the entire module interconnect — **234 pins in 18 tail groups, 260 at the 20 provisioned**, plus the fluxgate/coil harness — through this **one aperture**, so mu-metal continuity is interrupted at the boss regardless of geometry, and `hardware-detail.md` §4.3 **D3** makes that continuity load-bearing for Layer 2. **(b) An OUTWARD emboss adds a second, distinct question, and it is now COMMITTED, not hypothetical** — **`BOSS-1`** (principal direction 2026-09-20, `NP-HEX-ZM-001` §5.3(c)) projects the boss **outward** as a local emboss (`NP-EMC-CAV-001` §8.6.3): drawing mu-metal over a local dome **work-hardens it**, and it **cannot be re-annealed after lamination** to [PETG](GLOSSARY.md#petg) and CFRP — so the emboss trades Gap millimetres for a local permeability dip in the one layer D3 depends on. **Scope: ELF magnetic, below ~100 Hz, where waveguide-below-cutoff does not apply** — a fluxgate/Helmholtz bench, **not** the [VNA](GLOSSARY.md#vna) sweep `EMF-1a`–`EMF-1d` use. Rides the `EMF-1` fixture as **`EMF-1e`** | EMC (`EMF-1`) + ME | **BLOCKING on `OI-EMCCAV-10` (boss projection direction) and on MECH-1 cutting the posterior boss** — the same time-box `NP-DRV-SHELL-002` §4.3 already sets |
| ~~OI-THCOOL-06~~ | **✅ CLOSED 2026-08-30 by D-2** — this was BLOCKING only on the pneumatic loop's penetration of the posterior boss, and §6.9 puts that loop out of scope. Retained struck-through rather than deleted, per `NP-CONV-001` §4's append-only open-item rule; ~~reopen only if the loop is revived~~ — **that trigger was too narrow; REOPENED 2026-09-20 against the collar, see the row above** | — (closed) | — |
| ~~OI-THCOOL-06 (original text)~~ | **Bench-measure ELF magnetic leakage through a mu-metal chimney collar at the posterior boss with tube penetrations.** Waveguide-below-cutoff does not apply below ~100 Hz | EMC ([EMF-1](GLOSSARY.md#emf-1)) | **BLOCKING on §6.2** |
| **OI-THCOOL-07** | Confirm the sealed loop's condensation behaviour across the `NP-ENV-001` §2.2 warm-up transient — fixed absolute humidity should help, but the cold-optics case is untested | Thermal | No |
| **OI-THCOOL-08** | Re-run §5 against `OI-PWR-01`'s multi-tile CFD; the ratios need a valid model at N > 8 before any number is quoted. **DONE 2026-09-03 — `NP-THERM-CFD-N1-001` §8.** The ratios shrink by ~2.4× (RFE **3.28× → 1.36×**; X 2.05× → 1.17×; R 1.66× → 1.10×) because §5 routes the whole concurrency question through a cavity leg that carries ~10 % of the heat. **§5's central ordering survives and its recommendation is unchanged** — the shield-safe stack still beats the shield-breaching one — and the static gap bridge **GFE is now the strongest row**, clearing the whole lattice at the library floor with no blower, tubes or aperture, which leaves the pneumatic loop with no case on this model. §5's absolute counts are superseded; the new ones inherit `OI-N1-02` | Thermal | **Answered.** §5 numbers superseded by `NP-THERM-CFD-N1-001` §8 |
| **OI-THCOOL-09** | Assess whether tubes at the posterior boss disturb `NP-DRV-SHELL-002` §9.3's loop-area control or the §4.3 segregated-return requirement | EE | No |
| **OI-THCOOL-11** | **Test whether the existing PD1/PD2 fouling discriminator detects condensation onset** fast enough to serve as the anti-fog clamp, before adding an RH sensor that would sample the wrong air and reverse `NP-ENV-001` §5 | Optical + FW | Gates §6.7.3 |
| **OI-THCOOL-12** | **Capacity-aware planning for a depleting sink.** A latent store is a budget, not a state; specify the re-plan point or the fallback to the uncooled cascade when it is exhausted | FW + Systems | Gates §6.8 |
| **OI-THCOOL-13** | Re-run `scripts/check-thermal-dose.ts` at the raised concurrency to confirm §6.7.2's CEM43 reduction; the model is owned by `NP-PWRSRC-001` | Thermal | No |
| **OI-THCOOL-14** | Confirm the accessory-port UID scheme and the coolant-return thermistor channel against the hub's existing [I2C](GLOSSARY.md#i2c) fan-out and `SR-FAN-06`'s fail-safe shape | EE + FW | No |
| **OI-THCOOL-10** | **Close `OI-R1-03` on the architectural grounds in §6.4** (answer: outer shell only) and collapse `NP-THERM-CFD-R1-001` §4's *"up to ~6 °C"* fan-loss branch to the 0.6 °C branch, re-stating τ_face / t₄₂ accordingly. Owned by `NP-THERM-CFD-R1-001`, not by this document — raised, not actioned | Thermal | No |

---

## 11. Cross-references

`NP-THERM-CFD-R1-001` (the network, the via study, the ambient wall) · `NP-THERM-CFD-001` / `-C2-001`
(BCs, stack-up) · `NP-REQ-FANHEALTH-001` (SR-FAN — **unchanged by this study**) · `NP-PWR-BUDGET-001`
§3.2/§3.3 (aggregate ceiling, the three levers this adds a fourth to) · `NP-PWRSRC-001` §4.1/§7.0 (the
cavity wall, 2/23 coverage) · `NP-HEX-ZM-001` §5.1–5.3 (two-bowl shell, the one existing aperture) ·
`NP-DRV-SHELL-002` §4.3 (share the aperture) · `NP-ENV-OPRANGE-001` (the ambient bounds §7
validates; §1's derate definition, which §7.4 completes) ·
`NP-FW-POE-001` §1/§3/§4/§5 (the descriptor block that carries §7.4's dose input, and the min() rule
that keeps the efficacy floor out of the Class C gate) · `NP-PWR-BUDGET-001` §3.4 (the efficacy floor
§7.4 clamps at) · `NP-PWRSRC-001` §5.5 (the CEM43 accounting that decided D-4) · `NP-HFE-001` /
`NP-HFE-002` (`OI-THCOOL-18`) · `NP-IRB-001` (`OI-THCOOL-20`) ·
`NP-DT-001` DI-SAFE-13 · `NP-PWRSRC-001` §11 (the `min(electrical, thermal, dose)` governor §6.7.1
raises one term of), §12 (the prohibition D-3 invokes), §5.5 (the CEM43 exposure §6.7.2 attacks) ·
`NP-ENV-001` §5 (no live RH sensor — §6.7.3) · `NP-REQ-FANHEALTH-001` `SR-FAN-06` (the fail-safe rule
§6.8 inherits) · CLAUDE.md §1 (Autonomous operation), §3 (RISK-14 dual-PD), §4.2/§4.3/§4.5 ·
`scripts/check-pbm-power.ts` (where `maxConcurrent` becomes session length) ·
`scripts/check-thermal-network.ts` §9–§18 (§17 produces every §7.4 figure, §18 every §7.5 one) ·
`scripts/thermal-outward-path.ts` (the as-was and current outward path, one exported place — Rev 16) ·
`NP-THERM-SINK-001` §3a / `OI-SINK-10` (the exterior-area term the per-area network cannot see) ·
`scripts/check-thermal-dose.ts` (the CEM43 model §7.4.2 uses, and the per-protocol audit §7.4.5
relies on) ·
`NP-FW-POE-001` §6.1 (the hysteresis §7.5 specifies, whose anchor §7.4 makes per-protocol) ·
`firmware/safety_mcu/src/np_thermal_interlock.c` (the 62/55 °C junction re-arm precedent)

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 17 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 18 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 19 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 20 | 2026-12-26 | NeurOne Systems Engineering + principal | **OI-THCOOL-06: the boss carries 234 interconnect pins, 260 at 20 positions, not 216 (OI-HUB-C25). The item is otherwise unchanged.** |
| 21 | 2027-01-02 | NeurOne Thermal / Systems Engineering | **A note at the top: the helmet this document was worked for is replaced (decision log, 2026-12-30). No figure is recomputed and no limit changes.** |
