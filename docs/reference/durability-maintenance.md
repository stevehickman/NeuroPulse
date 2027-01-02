# Durability + Maintenance (all locked)

> Relocated from CLAUDE.md Rev 32 §7 to slim the always-loaded core. Authoritative content for durability/maintenance design changes. Referenced from CLAUDE.md → Document Map.

## 7.1 Critical design changes (must be in tooling specifications before first cut)

> **⚠ 2026-12-30: the cluster clamp named in the rows below is replaced** ([decision log](../status/completed-decisions.md),
> 2026-12-30; calculated, not built). A module is pressed in by hand and a tool releases its own catch. One flat 45 mm
> hexagon with one cut corner as its key fits all 31 sockets. **The ≤ 1 N promise to take a module out is not met by the
> catch on paper (33 N calculated) and is not loosened:** Human Factors and Safety decide it.

| Change | [BOM](../GLOSSARY.md#bom) delta | Why critical |
|--------|-----------|-------------|
| [ITO](../GLOSSARY.md#ito) → [AgNW](../GLOSSARY.md#agnw) conductive lens coating | +$8–12/lens | ITO: 0.5% strain-to-failure, cracks on flex or point impact. AgNW: 5–10% flex, compatible with hard coat, maintains 85–90% transmission |
| Hard clamshell case (replaces soft pouch) | +$8–14 | Lens scratching certain within first month without case. Includes probe dock. Doubles as shipping container. |
| Intranasal probe hub dock (molded) | Hub retool | [Y-probe](../GLOSSARY.md#y-probe) dropped probe-first fractures junction. Cannot be retrofitted. |
| Reference [photodiode](../GLOSSARY.md#photodiode) per zone (behind [PDMS](../GLOSSARY.md#pdms) window) | +$2 total | Detects [LED](../GLOSSARY.md#led) aging AND PDMS window fouling simultaneously. Eliminates 3-year service calibration visit. Protects J/cm² dose metering claim. |
| **Second scalp-side photodiode PD2 per zone (RISK-14 Option B)** | +$0.75–1.50/headset total | On scalp-facing PDMS surface, pin 19. PD1/PD2 ratio separates fouling (PD1↓ PD2 stable) from LED aging (both↓). [T1](../GLOSSARY.md#t1) and [T2](../GLOSSARY.md#t2) share identical [zone module](../GLOSSARY.md#zone-module) mold — firmware flag only. |
| ~~Zone module connectors: 1,000-cycle rated (Hirose FH34S-20S-0.5SH or JAE FF03 — 0.5 mm pitch, back-flip lever [ZIF](../GLOSSARY.md#zif), ≥1,000 insertion cycles)~~ **RETIRED 2026-12-10 (`OI-SVC-11`)** | ~~+$2.00~~ | ~~Molex SlimStack is a board-to-board connector — not an [FPC](../GLOSSARY.md#fpc) family. Standard Molex ZIF FPC connectors rated only 20–30 cycles. Hirose FH34S confirmed as correct family. Confirm ≥1,000-cycle rating from full datasheet before BOM lock. 0.35 mm pitch insufficient — current per pin too high. Must specify before [PCB](../GLOSSARY.md#pcb) layout. See NP-HW-FPC-001.~~ **Retired in place (`CLAUDE.md` §18): the hex tile has no FPC connector.** Each tile mates through a 19-contact spring-contact (compression) array, pins on the socket and pads on the tile (`NP-HW-HEXTILE-001` §7.1, D-5; `NP-DRV-SHELL-002` §5.1); its contact force, wipe and ≥ 1,000-cycle rating are verified by `NP-DRV-SHELL-002` `SH2-DRC-08`. `NP-COST-001` §3 already removes the five FH34S as retired architecture; no cost figure changes here. |
| ~~Lever-actuated ZIF for zone modules~~ **RETIRED 2026-12-10 (`OI-SVC-11`)** | ~~Included above~~ | ~~Back-flip lever ZIF (Hirose FH34S mechanism) — zero insertion force, tool-free extraction. Enables user self-service zone module swaps.~~ **Retired in place (`CLAUDE.md` §18): no ZIF exists.** A tile is held by its cluster clamp (`NP-HEX-ZM-001` §5.4a, one over-centre clamp per cluster) and contacts by compression (`SH2-DRC-08`); `NP-HW-HEXTILE-001` §7.1 retired the ZIF lever because a lever per tile contradicts the clamp's accessibility purpose. |
| ~~**Zone module sliding eject lever (RISK-22 Option A)**~~ **RETIRED 2026-12-10 (`OI-SVC-11`)** | ~~+$0.40/module~~ | ~~10–12mm lever arm, 3:1 mechanical advantage, ≤1N extraction force. Recessed flush when closed; snap-fit detent prevents accidental ejection. 316SS hinge pin. Required for users with Parkinson's/post-stroke hand weakness.~~ **Retired in place (`CLAUDE.md` §18) with `NP-TOOL-ZM-001` F-08 (`NP-TOOL-HEXTILE-001` §1.2):** extraction moves to the cluster clamp (`NP-HEX-ZM-001` §5.4a). **The accessibility requirement is not retired and is now unverified:** the lever's ≤ 1 N tip force has no equivalent figure at the clamp (34.2–57.0 N plate load), `NP-RISK-004` RISK-22, `OI-SHELL2-03` (b). |
| **Self-sealing co-molded silicone gasket per zone module (RISK-16 Option A)** | +$0.30–0.60/module | [Shore](../GLOSSARY.md#shore-hardness) 40–50A medical silicone, D-section ~~2.5×2.0mm~~, 20% compression when seated. No user RTV required. [IPX4](../GLOSSARY.md#ip-code) compliant after 10 field swap cycles (FAI-IPX-02 BLOCKING test, `NP-FAI-001` §5). Gasket retention groove + silicone primer prevent delamination. **Section not kept (`OI-SVC-11`, 2026-12-23):** 2.5 × 2.0 mm was the retired module's section. The hex tile carries the gasket forward as `NP-TOOL-HEXTILE-001` F-TH-06, *re-dimensioned to the hex perimeter*, with its section **TBD** and the feature BLOCKED: the section, the F-TH-07 groove and the window bead must share the bezel band (THEX-MDR-08), whose width no document derives yet (F-TH-09b, `OI-HEXTILE-01`, `OI-THEX-02`). The Shore 40–50 A hardness and the 20 % compression carry forward with no derivation (`UC-456`). |
| **Zone module keying — REDESIGNED 2026-07-28, replaces RISK-15 five-layer scheme** | Included in tooling | All sockets share one identical shape (SMART-1 — no per-position or per-type mechanical key). Two controls instead: an orientation-only mating feature (not rotationally symmetric where pin alignment requires it) and software placement validation (`np_module_map` [UID](../GLOSSARY.md#uid) inventory, blocks a protocol from running against a mismatched module map). **Open gap:** braille/raised-numeral and tactile-dot position-ID (old Layers 3–4) were built for 5 positions, not ~30–80 sockets — need a new design, not a bigger version. **[Bone-conduction](../GLOSSARY.md#bone-conduction) audio (old Layer 5) can't do this job at any socket count** — it needs head contact, and inserting a module needs the helmet off-head; redirect the confirmation to the companion phone/tablet/computer app instead, which already gets module status over [BLE](../GLOSSARY.md#ble) during setup. Covers color-blind and blind users — that requirement doesn't change. See `docs/np_hfe_001.md` CT-01, `docs/superseded/np_fw_za_001.md`. |
| **[EEG](../GLOSSARY.md#eeg) cable routing channel in shell (RISK-21)** | $0 (tooling) | Dedicated 8×5mm molded channel on outer [CFRP](../GLOSSARY.md#cfrp) surface (opposite side from FPC bundle). ≥15mm separation from zone module FPCs required (DRC-18). Must be in shell tooling spec before first cut. |
| **PDMS [SiO₂](../GLOSSARY.md#sio₂) interlayer bonding process** | Process cost | 75 nm RF magnetron sputtered SiO₂ on PI surface before O₂ plasma activation. Achieves 174–860 N/m peel force. 200-cycle [IEC 60068-2-14](../GLOSSARY.md#iec-60068-2-14) qualification required before production. See `NP-FAI-001` §4 (FAI-M01…M03, FAI-TC01…TC06), which carries the method forward from the retired NP-FAI-ZM-001 §3e. |
| Interface protection covers (all tethered) | +$8–9 total | Anchor posts molded into shell at zero cost if specified before first cut. |
| Sliding rail [lens mount](../GLOSSARY.md#lens-mount) | +$1.20 | Eliminates alignment jig. User self-install. |
| Dual-bank [OTA](../GLOSSARY.md#ota) firmware + [USB-C](../GLOSSARY.md#usb-c) [DFU](../GLOSSARY.md#dfu) recovery | $0 (software) | Must be in bootloader from first firmware line. Cannot be added later. |
| Separate [UHDR](../GLOSSARY.md#uhdr)/SHDR [eMMC](../GLOSSARY.md#emmc) partitions | $0 (firmware) | Must be in firmware specification before any storage architecture is written. |

## 7.2 Other locked design changes

| Change | BOM delta | Rationale |
|--------|-----------|-----------|
| Palladium-coated [EMF](../GLOSSARY.md#emf) shielding fabric | +$6/headset | Silver tarnishes 12–18 months. Palladium tarnish-immune for device lifetime. Fleet [SHDR](../GLOSSARY.md#shdr) verifies stable attenuation — marketable, measurable claim. |
| [N52](../GLOSSARY.md#neodymium-magnet) → N42 magnets in lens rim | −$0.80 | N52 brittle under corner drop. N42 more impact-tolerant, ≥1mm polymer wall required on all faces. |
| Braided aramid USB-C cable + dual silicone strain relief | +$3–4/cable | Commodity cables fail at strain relief within 6–18 months. 50,000+ flex cycle rating. Spare in box. |
| MagSafe hard gold contacts (>0.5µm cobalt-alloyed) | +$1.20 | Oxidised contacts → power throttling. Contact resistance monitored in SHDR. |
| 22F [supercapacitor](../GLOSSARY.md#supercapacitor) (from 10F) | +$1.80 | Allows 50% degradation over 5 years while maintaining transient absorption. |
| Industrial eMMC + [LittleFS](../GLOSSARY.md#littlefs) | +$2.40 | 30,000+ P/E cycles. Write endurance monitored in SHDR. |
| Bone conduction driver silicone isolator | +$1.80 | Piezoelectric element brittle — Shore 20–30A silicone mount absorbs impact. |
| Silicone over-mold at Y-probe junction | +$1.20 | Flex without fracture. Minimum 20mm bend radius marked on probe shaft. |
| Silicone [potting](../GLOSSARY.md#potting) for [micro-LED](../GLOSSARY.md#micro-led) array | +$2.40/lens | 1,800+ thermal cycles over device lifetime without delamination. |
| Hard coat on EC lens (3–5µm silicone) | +$4.00/lens | Standard in automotive EC mirrors. Prevents scratch damage to active EC layer. |
| Aluminium bayonet for audio cups | +$1.60 | Plastic detent flattens at 500–1,000 cycles. Metal-to-metal rated for device lifetime. |
| Moisture-barrier electrode tip hydration caps ([WVTR](../GLOSSARY.md#wvtr) <0.5) | +$0.80 | Extends factory-sealed electrode storage life to 24+ months. |
| Audio cup user-replaceable snap-in mesh frame | +$0.60 | Snap-in frame; user pops out, rinses, reinserts or replaces ($9.99/pair). |
| Mesh cleaning brush in box | Minimal | Standard maintenance tool for mesh surfaces. |
| Hub air filter (30-micron foam, snap-out) | +$0.45 | Captures carpet fibres in clinical environments. Hub [NTC](../GLOSSARY.md#ntc) temperature trend flags cleaning need. |
| Automated nightly UHDR backup (incremental) | $0 | When on USB-C power. Failure becomes hardware swap not data loss. |
| ADS1299 self-calibration at session start | $0 | Internal reference routed to all channels. Eliminates EEG amplitude drift. Coefficients in SHDR. |
| Plasma-activated PDMS for optical windows | Minimal | Hydrophilic surface repels sebum. Anti-fouling without additional parts. |
| EC rim contact hard gold plating | Included in contact spec | EC driver monitors transition time as contact resistance proxy. Cleaning prompt when >3s transition. |
| Hub NTC thermistor | +$0.15 | Cross-calibrates headset NTCs, monitors supercapacitor aging, enables hub temperature-based SHDR alerts. |
| Enclosed PTFE-lined [Boa](../GLOSSARY.md#boa) cable channel | $0 (tooling) | Prevents hair entanglement — must be in occipital arch tooling. |
| Tool-free hub fan (quarter-turn captive fastener) | +$0.80 | No screwdriver required for fan replacement. |
| Humidity indicator card in box | +$0.30 | Visual confirmation package integrity during shipping and storage. |
| IPX4 rating target for headset | Testing cost | Splash-proof from all directions. Enables "workout-safe" marketing claim. |

## 7.3 Calibration self-maintenance

| Sensor | Self-calibration method | Residual service requirement |
|--------|------------------------|------------------------------|
| [PBM](../GLOSSARY.md#pbm) photodiode | Dual-PD: PD1 (behind PDMS, forward emission) + PD2 (scalp-facing, backscatter). PD1/PD2 ratio separates fouling from LED aging. PD1↓ PD2 stable → fouling prompt. Both↓ proportional → LED aging correction. | None — dual-PD eliminates ambiguity that single PD could not resolve |
| EEG amplifier (ADS1299) | Internal reference routed to all channels at session start — gain/offset correction applied | None — fully self-calibrating |
| NTC thermistors | Hub NTC cross-calibration: compare headset NTCs vs hub reference at ambient equilibrium (>10 min since last session) | None — flag at ±1.5°C offset |
| [Fluxgate magnetometers](../GLOSSARY.md#fluxgate-magnetometer) | Zero-field nulling at session start. ~~+ geomagnetic field magnitude comparison via phone GPS~~ **Retired 2026-12-22 (`OI-SVC-05`): the helmet cannot detect scale-factor drift itself.** The comparison has no field model, threshold or axis separation, and the sensors sit behind the shell and the active nulling | **3–5 year service visit, a calendar-denominated service interval** (scale factor drift requires Helmholtz test coil; a service visit is outside the §2.3 prompt rule, `commercial-model.md` §2.3) |
| EC lens contacts | EC driver monitors transition time — flag when >3 seconds (vs 2s spec) | Cleaning prompt; no service visit |
| Audio cup mesh | Driver impedance monitoring — detects fouling pattern | User-replaceable snap-in frame — no service visit |
