# NeurOne Glossary

> **One glossary for the whole document set** ([NP-CONV-001 §4.5](np_conv_001.md#45-a-terms-first-use-links-to-its-definition-and-every-listed-reference-is-a-link-binding)).
> Every document links the first use of each term here to its entry, and `scripts/check-term-links.ts` checks it in CI.
> Each definition is at most two sentences: what the term means, and how NeurOne documents use it. **Source** names the
> original definition: the standard, law or publication that defines an external term, or the NeurOne document that
> holds a NeurOne term's full context. `NeurOne (defined here)` means this entry is the definition.
>
> **Forms** are the exact strings the check matches as uses of the term (a plural `s` included). `Forms: none` marks a
> short form that means two things in this document set; such a term is linked by hand. To add a term, add its entry
> here and run `bun scripts/check-term-links.ts --fix` (NP-CONV-001 §4.5, "Adding a term").
>
> **Naming and notation conventions** (signal names, document serials, `§N` references, identifier families) are
> [NP-CONV-001](np_conv_001.md): this file defines what terms mean, NP-CONV-001 how names are formed. Identifiers
> (open items, requirements, risks, document serials, part numbers) are not terms and have no entries here.
>
> This file was `docs/ABBREVIATIONS.md` until 2026-12-13.

**Sections:** [0–9](#09) · [A](#a) · [B](#b) · [C](#c) · [D](#d) · [E](#e) · [F](#f) · [G](#g) · [H](#h) · [I](#i) · [J](#j) · [K](#k) · [L](#l) · [M](#m) · [N](#n) · [O](#o) · [P](#p) · [Q](#q) · [R](#r) · [S](#s) · [T](#t) · [U](#u) · [V](#v) · [W](#w) · [X](#x) · [Y](#y) · [Z](#z) · [Standards, regulations and specifications](#standards-regulations-and-specifications)

---

## 0–9

### 10-20 system

**International 10-20 system.** The standard scheme for placing EEG electrodes on the scalp at fixed percentage distances between skull landmarks (nasion, inion, preauricular points), with each site named by a letter and number (Fp1, C3, Oz). NeurOne documents use it as the target that every EEG and tES electrode site must register to, and whether one adult helmet size can do that is `REG-1` in NP-HW-EEGNET-001.

Forms: `10-20 system`, `10-20 System`, `10-20` · Source: [Wikipedia: 10–20 system (EEG)](https://en.wikipedia.org/wiki/10–20_system_%28EEG%29)

### 510(k)

**Premarket notification (FD&C Act §510(k)).** A submission to the FDA showing that a device is substantially equivalent to a legally marketed predicate device, which clears it for sale in the US. NeurOne Pro (T2) is the 510(k) target; NeurOne Home (T1) is not, and its documents may never describe it as cleared.

Forms: `510(k)` · Source: [FDA, Premarket Notification 510(k)](https://www.fda.gov/medical-devices/premarket-submissions-selecting-and-preparing-correct-submission/premarket-notification-510k)

## A

### AAMI

**Association for the Advancement of Medical Instrumentation.** A US organisation that develops medical-device standards, many published jointly with ANSI. NeurOne documents meet it only in joint citations such as ANSI/AAMI EC12 and ANSI/AAMI HE75.

Forms: `AAMI` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Association_for_the_Advancement_of_Medical_Instrumentation)

### ABI

**Application binary interface.** The machine-level contract (calling convention, data layout, floating-point handling) that lets separately compiled code link and call each other. In NeurOne documents it is chiefly the C ABI through which iOS, Windows and the web reach the Rust core (`npps-ffi`), and the Cortex-M7 hard-float ABI every firmware library must match.

Forms: `ABI` · Source: [Wikipedia: Application binary interface](https://en.wikipedia.org/wiki/Application_binary_interface)

### accessory port

**Accessory port.** A connector on the control hub through which an accessory that is not a tile (the intranasal Y-probe, the audio cups, the cervical VNS accessory and others) joins the hub; its filters are shielding Layer 5. It is one of the module interfaces kept compatible on both tiers, so a change to it lands on T1 and T2 or on neither (`REQ-UPG-03`).

Forms: `accessory port`, `hub accessory port` · Source: [NP-REG-UPG-001 §7.5](np_reg_upg_001.md#75-requirements-the-decision-derives)

### ACT-1

**ACT-1.** The programme gate that sets the active-surface boundary of the socket lattice deliberately, from the over-ear audio-cup footprint and the clinical coverage targets, and so defines which boundary tiles are element-masked. Together with `REG-1` it must confirm the lattice before the v1 socket map is treated as final, so figures that rest on the socket count are PROVISIONAL until both pass.

Forms: `ACT-1` · Source: [NP-HEX-ZM-001 §7](np_hex_zm_001.md#7-open-items--gates)

### active-low signal

**Active-low signal.** A hardware signal that is asserted when it is low. NeurOne names every active-low signal with a trailing `#` (`PBM_CRANIAL_EN#`), and the polarity is part of the signal's specification, never left to its implementation.

Forms: `active-low` · Source: [NP-CONV-001 §1.1](np_conv_001.md#11-active-low-signals---suffix-binding)

### ADC

**Analog-to-digital converter.** A circuit that samples an analogue voltage and outputs it as a number. NeurOne documents use ADCs for EEG acquisition, photodiode dose metering and temperature sensing.

Forms: `ADC` · Source: [Wikipedia: Analog-to-digital converter](https://en.wikipedia.org/wiki/Analog-to-digital_converter)

### ADHD

**Attention deficit hyperactivity disorder.** A neurodevelopmental condition marked by persistent inattention, hyperactivity and impulsivity. NeurOne documents name it as an indication studied in the neuromodulation and neurofeedback literature they cite, never as a claim for the device.

Forms: `ADHD` · Source: [Wikipedia: Attention deficit hyperactivity disorder](https://en.wikipedia.org/wiki/Attention_deficit_hyperactivity_disorder)

### AEAD

**Authenticated encryption with associated data.** An encryption mode that both hides a message and proves that it, and any unencrypted associated data, was not altered, refusing to decrypt on any change. NeurOne's sealed stored values, encrypted links and Oblivious HTTP upload all use AEAD ciphers (AES-GCM).

Forms: `AEAD`, `authenticated encryption` · Source: [Wikipedia: Authenticated encryption](https://en.wikipedia.org/wiki/Authenticated_encryption)

### AES

**Advanced Encryption Standard.** The NIST block cipher (128-bit block; 128-, 192- or 256-bit key) used for almost all symmetric encryption. NeurOne uses AES-256, in XTS mode for the eMMC data partitions and in GCM mode for sealing keys and stored values and on encrypted links.

Forms: `AES`, `AES-256` · Source: [Wikipedia: Advanced Encryption Standard](https://en.wikipedia.org/wiki/Advanced_Encryption_Standard)

### AFE

**Analog front end.** The analog circuitry (amplification, filtering, conversion) between a sensor or electrode and the digital processor. NeurOne documents use it for the EEG acquisition chain built on the ADS1299 and for the photodiode front ends on the cluster carriers and the impedance-measurement front end of the safety MCU.

Forms: `AFE`, `analog front end`, `Analog Front End`, `analogue front-end` · Source: [Wikipedia: Analog front-end](https://en.wikipedia.org/wiki/Analog_front-end)

### AGND / PGND

**Analogue ground / power ground.** Separate ground returns for sensitive analogue circuits and for high-current power circuits, kept apart so load currents do not disturb measurements. NeurOne's socket pinout carries both, AGND for the electrodes and PGND for the LED return.

Forms: `AGND`, `PGND` · Source: [Wikipedia: Ground (electricity)](https://en.wikipedia.org/wiki/Ground_(electricity))

### AgNW

**Silver nanowire (coating).** A transparent conductive coating made of a mesh of silver nanowires, which tolerates far more strain than ITO. NeurOne uses it as the conductive coating of the visual-stimulation lens in place of ITO.

Forms: `AgNW` · Source: [Wikipedia: Nanowire](https://en.wikipedia.org/wiki/Nanowire)

### AGPL

**GNU Affero General Public License.** A strong-copyleft licence that extends the GPL's duty to share source to software offered to users over a network. CLAUDE.md §22 bars any AGPL library from NeurOne code.

Forms: `AGPL` · Source: [Wikipedia: GNU Affero General Public License](https://en.wikipedia.org/wiki/GNU_Affero_General_Public_License)

### ALARP

**As low as reasonably practicable.** A risk-acceptability principle: a residual risk is tolerable once further reduction would cost grossly more than the safety it buys. NeurOne's risk registers use ALARP as the middle acceptability rating, between ACCEPTABLE and UNACCEPTABLE.

Forms: `ALARP` · Source: [Wikipedia](https://en.wikipedia.org/wiki/As_low_as_reasonably_practicable)

### AlN

**Aluminium nitride.** An electrically insulating ceramic with high thermal conductivity. NeurOne documents name it, with BN and Al₂O₃, as an acceptable ceramic filler for thermally conductive, electrically insulating pads.

Forms: `AlN` · Source: [Wikipedia: Aluminium nitride](https://en.wikipedia.org/wiki/Aluminium_nitride)

### Amazon S3

**Amazon Simple Storage Service.** Amazon Web Services' object store, whose API many other "S3-compatible" stores also speak. NeurOne documents name it as a backup destination a person may choose for UHDR and as write-once storage (S3 Object Lock) for the analytics read log.

Forms: `Amazon S3` · Source: [Wikipedia: Amazon S3](https://en.wikipedia.org/wiki/Amazon_S3)

### ANSI

**American National Standards Institute.** The private body that accredits US standards developers and publishes American National Standards. NeurOne documents cite ANSI standards such as ANSI Z136.1 (laser safety) beside the matching IEC texts.

Forms: `ANSI` · Source: [Wikipedia](https://en.wikipedia.org/wiki/American_National_Standards_Institute)

### API

**Application programming interface.** A defined set of calls through which one piece of software uses another. In NeurOne documents it most often names the T2 clinical scripting API (NP-API-001) and the platform and cloud-provider APIs the apps call.

Forms: `API` · Source: [Wikipedia: API](https://en.wikipedia.org/wiki/API)

### APK

**Android package.** The archive format in which Android apps are distributed and installed. NeurOne's CI builds a debug-signed APK of the Android app, which the device-run procedures install on a phone.

Forms: `APK` · Source: [Wikipedia: Apk (file format)](https://en.wikipedia.org/wiki/Apk_(file_format))

### APNs

**Apple Push Notification service.** Apple's service that delivers push notifications to apps on Apple devices. NeurOne documents name it, with FCM, as the route for pushing published research requests to subscribed devices; no push sender is built.

Forms: `APNs` · Source: [Wikipedia: Apple Push Notification service](https://en.wikipedia.org/wiki/Apple_Push_Notification_service)

### Argon2

**Argon2 (Argon2id).** A memory-hard password-hashing and key-derivation function; Argon2id is the variant that resists both side-channel and GPU attacks. NeurOne derives UHDR key material from the person's secret with Argon2id, on the phone and in a smaller stage on the hub.

Forms: `Argon2id`, `Argon2` · Source: RFC 9106 §3 ([entry](#rfc-9106))

### ARM

**Arm architecture.** A family of RISC processor architectures licensed by Arm Ltd. NeurOne documents use it for the processor cores and the cross-compilation toolchain.

Forms: `ARM` · Source: [Wikipedia: ARM architecture family](https://en.wikipedia.org/wiki/ARM_architecture_family)

### ASan

**AddressSanitizer.** Compiler instrumentation that detects memory errors such as out-of-bounds access and use after free while a program runs. NeurOne's Class B firmware host tests run under ASan and UBSan as a required CI check.

Forms: `ASan`, `AddressSanitizer` · Source: [Clang: AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html)

### ASTM

**ASTM International.** A standards organisation that publishes test methods for materials and products. NeurOne documents cite ASTM test methods (ASTM D395, ASTM E96) as the measurement behind material requirements.

Forms: `ASTM` · Source: [Wikipedia](https://en.wikipedia.org/wiki/ASTM_International)

### ATP

**Adenosine triphosphate.** The molecule that carries chemical energy within cells, produced mainly by mitochondrial respiration. NeurOne documents cite increased mitochondrial ATP production as part of the proposed mechanism of photobiomodulation.

Forms: `ATP` · Source: [Wikipedia: Adenosine triphosphate](https://en.wikipedia.org/wiki/Adenosine_triphosphate)

### ATT

**Attribute Protocol.** The Bluetooth LE protocol beneath GATT that reads, writes and notifies attributes and answers each request with a status code. NeurOne documents cite ATT status codes (such as 0x0F, Insufficient Encryption, for a request on an unencrypted link) and the ATT MTU that sets the hub's write size.

Forms: `ATT` · Source: [Bluetooth Core Specification](https://www.bluetooth.com/specifications/specs/core-specification-6-0/)

### AuCPace

**Augmented Composable Password Authenticated Connection Establishment.** An augmented PAKE proposed to the IETF, in which the server stores a password verifier rather than a password equivalent. NeurOne documents list it as an alternative to SPAKE2 for the helmet pairing channel.

Forms: `AuCPace` · Source: [IETF draft-haase-aucpace](https://datatracker.ietf.org/doc/draft-haase-aucpace/)

### authenticated consumable

**Authenticated consumable.** A consumable the device checks is genuine before use; the intranasal hygiene sleeve is the only one, and it is the primary MRR driver. The check (optical code plus pogo-pin resistive ID) authenticates the sleeve type, not the unit, so it cannot enforce single use (`OI-NASAL-04`).

Forms: `authenticated consumable` · Source: [commercial-model.md §2.3](reference/commercial-model.md#23-consumables--recurring-revenue)

### Autonomous

**Autonomous (operating mode).** The helmet running with no device connected, from any USB-C PD power bank, with full closed-loop EEG-adaptive operation, a run control on the helmet starting the last loaded protocol. A session started from a device already carries on when the device goes, but starting one without a device is not built (`OI-FWHUB-42`): there is no run control and no protocol is kept after a session.

Forms: `Autonomous operation`, `Autonomous mode`, `Autonomous session` · Source: [NP-FW-HUB-001 §5.1a](np_fw_hub_001.md#51a-the-operating-modes-are-not-states-2026-11-30)

### AWS

**Amazon Web Services.** Amazon's cloud platform. NeurOne documents use it for the analytics read log's account (locked S3 buckets, CloudTrail, SNS, Cognito) and as a backup provider a person may choose.

Forms: `AWS` · Source: [Wikipedia: Amazon Web Services](https://en.wikipedia.org/wiki/Amazon_Web_Services)

## B

### BAA

**Business Associate Agreement.** The contract HIPAA requires between a covered entity and a business associate that creates, receives, keeps or sends protected health information on its behalf. NeurOne needs one with each vendor that handles T2 clinical data (template `NP-LEGAL-BAA-001`), and T1 vendor selection names it beside the DPA.

Forms: `BAA`, `Business Associate Agreement`, `business associate agreement` · Source: 45 CFR 164.504(e) ([entry](#45-cfr-part-164))

### BDNF

**Brain-derived neurotrophic factor.** A protein that supports the survival and growth of neurons and synaptic plasticity. NeurOne documents cite it as a mechanistic marker or outcome measure in the PBM and combination-therapy literature.

Forms: `BDNF` · Source: [Wikipedia: Brain-derived neurotrophic factor](https://en.wikipedia.org/wiki/Brain-derived_neurotrophic_factor)

### BEE

**Bus Encryption Engine.** The i.MX RT block that decrypts encrypted code on the fly as it is read from external flash. NeurOne documents leave open whether it is wanted.

Forms: `BEE` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### BES

**Brainwave Entrainment Stimulation.** The consumer name for T1 transcranial alternating current stimulation (tACS): charge-balanced biphasic, 0.5–40 Hz, at most 1 mA, with per-electrode impedance monitoring. The documents write the modality as BES / tACS; the consumer name is regulatory naming meant to avoid an FDA medical-device classification trigger, and the channel takes the 40 µC/cm² per-phase charge ceiling.

Forms: `BES`, `Brainwave Entrainment Stimulation` · Source: [modality-stack.md, T1 item 4](reference/modality-stack.md#t1--8-modalities)

### biofeedback

**Biofeedback.** A technique that shows a person a live measurement of a body function so that they can learn to change it voluntarily. NeurOne documents use it chiefly for HRV biofeedback (modality ⑥: a paced-breathing display driven by the PPG heart signal); EEG-based biofeedback is called neurofeedback.

Forms: `biofeedback`, `Biofeedback` · Source: [Wikipedia: Biofeedback](https://en.wikipedia.org/wiki/Biofeedback)

### BIPA

**Illinois Biometric Information Privacy Act (740 ILCS 14).** An Illinois law that requires a written release before biometric identifiers or information are collected, and a published retention and destruction schedule. NeurOne applies its written-release and retention rules to every user everywhere, with no location detection, because EEG-derived data may be biometric information.

Forms: `BIPA`, `Biometric Information Privacy Act` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Biometric_Information_Privacy_Act)

### blanket consent

**Blanket consent (consent layer L3).** The user pre-approves the inclusion of their anonymised data in all NeurOne-reviewed research, and still receives per-study engagement notifications, which are not consent requests. An irreversibility notice is shown whenever it is on, withdrawing it stops every research flow and tears down research analytics, select-all of the nine L2 categories never enables it, and "never asked" stays distinguishable from "said stop" (`blanketConsentWithdrawnAt`).

Forms: `blanket consent`, `Blanket consent` · Source: [consent-engine.md §6.2](reference/consent-engine.md#62-a-priori-research-consent--rationale-and-workflows-detail)

### BLE

**Bluetooth Low Energy.** The low-power mode of Bluetooth, with its own link layer, pairing and GATT data model. It is the built wireless link between the NeurOne apps and the control hub (BT 5.3 LE), carrying protocol uploads and session data over a custom GATT service.

Forms: `BLE`, `Bluetooth LE` · Source: [Wikipedia: Bluetooth Low Energy](https://en.wikipedia.org/wiki/Bluetooth_Low_Energy)

### Bluetooth

**Bluetooth.** The short-range 2.4 GHz wireless standard maintained by the Bluetooth SIG. In NeurOne the control hub carries the Bluetooth radio and antennas, never the headset, and the apps reach the hub over Bluetooth LE.

Forms: `Bluetooth` · Source: [Wikipedia: Bluetooth](https://en.wikipedia.org/wiki/Bluetooth)

### BlueZ

**BlueZ.** The official Linux Bluetooth protocol stack. The desktop app reaches it over D-Bus through the btleplug crate on Linux.

Forms: `BlueZ` · Source: [Wikipedia: Bluetooth stack](https://en.wikipedia.org/wiki/Bluetooth_stack)

### Boa

**Boa fit system.** A commercial closure system in which a ratcheting dial tightens a lace running through guides. NeurOne's fit system uses a Boa occipital dial to tighten the helmet on the head.

Forms: `Boa` · Source: BOA Technology (no verified URL: its site refuses plain requests and Wikipedia has no article)

### BOM

**Bill of materials.** The list of every part, with quantity and unit cost, that goes into one manufactured unit. NeurOne's BOM figures are cost floors that leave out uncosted parts, and none may be quoted without first reading `NP-COST-001`.

Forms: `BOM`, `bill of materials` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Bill_of_materials)

### bone conduction

**Bone conduction.** Transmission of sound to the inner ear through the bones of the skull. NeurOne's audio modality has a bone-conduction path beside its planar magnetic drivers.

Forms: `bone conduction`, `bone-conduction`, `Bone-conduction` · Source: [Wikipedia: Bone conduction](https://en.wikipedia.org/wiki/Bone_conduction)

### bpm

**Beats per minute.** The unit in which heart rate is counted. NeurOne documents use it for heart-rate figures in the cervical VNS cardiac interlock and the HRV firmware; the upper-case `BPM` is not a form here because NP-FW-HRV-001 and NP-DT-001 also write it for breaths per minute.

Forms: `bpm`, `beats per minute` · Source: [Wikipedia: Heart rate](https://en.wikipedia.org/wiki/Heart_rate)

### BSP

**Board support package.** The low-level code that configures a specific board's processor, clocks and peripherals for the software above it. NeurOne documents review it alongside the schematics.

Forms: `BSP` · Source: [Wikipedia: Board support package](https://en.wikipedia.org/wiki/Board_support_package)

## C

### C_A

**C_A (wavelength correction factor).** The ICNIRP laser-exposure correction factor that scales the skin exposure limit with wavelength: 1 from 400 to 700 nm, 10^(0.002 × (λ − 700)) from 700 to 1050 nm, and 5 from 1050 to 1400 nm. NeurOne's PBM scalp ceiling requires the time-averaged Σ Ēᵢ / (200 × C_A(λᵢ)) over the channels on one tile to be at most 1, at zero margin, and the C_A constants as applied are unverified until `OI-BIBPBM-01`.

Forms: `C_A` · Source: ICNIRP 2013 (laser) Table 3 ([entry](#icnirp-2013))

### CAAM

**Cryptographic Acceleration and Assurance Module.** The NXP hardware block providing AES, hashing, random numbers and key derivation. NeurOne documents plan to use it for AES and for deriving device-bound keys.

Forms: `CAAM` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### CAD

**Computer-aided design.** Software for creating and modifying geometric models and drawings. NeurOne documents use it for the helmet and module geometry, where a change is "a CAD edit".

Forms: `CAD` · Source: [Wikipedia: Computer-aided design](https://en.wikipedia.org/wiki/Computer-aided_design)

### CameraX

**CameraX.** An Android Jetpack library that gives apps a consistent camera API across devices. The Android app uses it to read a colleague's creator key from a QR code.

Forms: `CameraX` · Source: [Android Developers: CameraX](https://developer.android.com/media/camera/camerax)

### CAPA

**Corrective and preventive action.** The quality-system process that finds the cause of a nonconformity and acts to stop it recurring (corrective) or occurring (preventive). NeurOne's procedure is `NP-QMS-CAPA-001`, and complaints and field issues open CAPA records numbered `CAPA-YYYY-NNN`.

Forms: `CAPA`, `Corrective and Preventive Action` · Source: ISO 13485:2016 §8.5.2–§8.5.3 ([entry](#iso-13485))

### CCPA

**California Consumer Privacy Act.** A California law giving residents rights to know about, delete and opt out of the sale of their personal information, as amended by the CPRA. NeurOne's privacy analyses include it in their US state scope, and cite its definition of deidentified data.

Forms: `CCPA` · Source: [California Attorney General, CCPA](https://oag.ca.gov/privacy/ccpa)

### CDN

**Content delivery network.** A distributed set of caching servers that serve files from locations near the client. NeurOne plans OTA firmware distribution from a CDN at `firmware.neurone.life`, while the simulator page loads nothing from a CDN (`REQ-SIMFW-30`).

Forms: `CDN` · Source: [Wikipedia: Content delivery network](https://en.wikipedia.org/wiki/Content_delivery_network)

### CDRH

**Center for Devices and Radiological Health.** The FDA centre that regulates medical devices and radiation-emitting products. NeurOne's T2 510(k) and Q-Sub are addressed to it, and its general wellness policy is what keeps T1 outside device regulation.

Forms: `CDRH` · Source: [FDA, CDRH](https://www.fda.gov/about-fda/fda-organization/center-devices-and-radiological-health)

### CE marking

**CE marking.** The mark a manufacturer affixes to show that a product conforms to the EU legislation that applies to it, after the conformity assessment that legislation requires. NeurOne's EU route for T2 is CE marking under the EU MDR with a notified body; whether T1 needs it, and under which law, is open.

Forms: `CE marking`, `CE mark`, `CE-marked` · Source: [European Commission, CE marking](https://single-market-economy.ec.europa.eu/single-market/goods/ce-marking_en)

### CEM43

**Cumulative equivalent minutes at 43 °C.** A thermal-dose measure that converts a tissue temperature history into the number of minutes at 43 °C that would cause the same thermal damage (Sapareto and Dewey). NeurOne documents use it to bound the cumulative heating a PBM protocol or session course can cause, computed by `scripts/check-thermal-dose.ts`.

Forms: `CEM43` · Source: [NP-PWRSRC-001 §5.2](np_pwrsrc_001.md#52-method--scriptscheck-thermal-dosets)

### certificate pinning

**Certificate pinning.** A client check that accepts a server only if its certificate or public key matches one built into the client, not merely any certificate a public authority vouches for. NeurOne pins the SHDR fleet endpoint and the firmware host by SPKI hash.

Forms: `certificate pinning` · Source: [OWASP Pinning Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Pinning_Cheat_Sheet.html)

### CFD

**Computational fluid dynamics.** Numerical simulation of fluid flow and heat transfer. NeurOne documents use CFD for the helmet's thermal analysis.

Forms: `CFD` · Source: [Wikipedia: Computational fluid dynamics](https://en.wikipedia.org/wiki/Computational_fluid_dynamics)

### CFR

**Code of Federal Regulations.** The codification of the permanent rules of US federal agencies, cited by title and part (for example 21 CFR Part 820). NeurOne documents cite it for FDA device rules (title 21), human-subjects research and HIPAA (title 45) and FTC rules (title 16).

Forms: `CFR` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Code_of_Federal_Regulations)

### CFRP

**Carbon-fibre-reinforced polymer.** A composite of carbon fibres in a polymer matrix, stiff, light and electrically conductive. The helmet's outer shell is a CFRP laminate, with a non-conductive window at the TMS coil site.

Forms: `CFRP` · Source: [Wikipedia: Carbon fiber reinforced polymer](https://en.wikipedia.org/wiki/Carbon_fiber_reinforced_polymer)

### CGNAT

**Carrier-grade NAT.** Address translation run by an internet provider, which shares public IPv4 addresses among customers using the 100.64.0.0/10 range. NeurOne's host-validation rule refuses a numeric host in that range, as it refuses private and reserved addresses.

Forms: `CGNAT` · Source: [Wikipedia: Carrier-grade NAT](https://en.wikipedia.org/wiki/Carrier-grade_NAT)

### characterisation cohort

**Characterisation cohort.** The devices whose warranty owner has opted in to contribute a coarsened per-gap impact histogram for the characterisation window (`NP-FW-EMMC-002` §H), and which are to receive Phase 2/3 maintenance personalisation first. Participation buys earlier and better maintenance prediction, never baseline safety (non-coercion, CHAR-4), and because the cohort is self-selected a positive result sized on it does not generalise to the fleet.

Forms: `characterisation cohort` · Source: [data-architecture-detail.md §5.2](reference/data-architecture-detail.md#52-predictive-maintenance-system-shdr-based)

### charge ceiling

**Charge ceiling.** The per-electrode, commanded-dose limit on electrical stimulation, which is two ceilings, one per waveform class: 150 mC/cm² per session for DC channels (tDCS, HD-tDCS) and 40 µC/cm² per phase for charge-balanced channels (BES/tACS, VNS, cervical VNS, clinical tACS). The safety MCU enforces both against the electrode area in the signed descriptor and the app cannot override them; a per-phase limit is never compared with a session integral, and the 150 is provisional (`NP-DT-001` §3.2.1).

Forms: `charge ceiling` · Source: [NP-DT-001 §3.2.1](np_dt_001.md#321-derivation-of-the-two-charge-ceilings-oi-charge-05-d)

### charge density

**Charge density.** Electric charge per unit electrode area; for a stimulation pulse it is the charge delivered in one phase divided by the electrode's area. NeurOne documents use it for the per-phase ceiling on charge-balanced stimulation channels (BES/tACS, VNS, cVNS), enforced by the safety MCU against the electrode area in the signed descriptor.

Forms: `charge density`, `Charge density` · Source: [Wikipedia: Charge density](https://en.wikipedia.org/wiki/Charge_density)

### charge-balanced biphasic

**Charge-balanced biphasic waveform.** A stimulation pulse with two phases of opposite polarity that carry equal charge, so that no net charge is left at the electrode. NeurOne documents use it as one of the two waveform classes (the other is DC), and a charge-balanced channel is limited per phase rather than per session.

Forms: `charge-balanced biphasic`, `Charge-balanced biphasic`, `charge-balanced`, `charge balanced` · Source: [NP-DT-001 §3.2.1](np_dt_001.md#321-derivation-of-the-two-charge-ceilings-oi-charge-05-d)

### chromophore

**Chromophore.** A molecule, or the part of one, that absorbs light at particular wavelengths. NeurOne documents use it for the light absorbers that decide PBM wavelength choice and fNIRS feasibility: cytochrome c oxidase, hemoglobin, water and melanin.

Forms: `chromophore` · Source: [Wikipedia: Chromophore](https://en.wikipedia.org/wiki/Chromophore)

### CI

**Continuous integration.** Building and testing every change automatically before it merges. NeurOne's CI is a set of GitHub Actions workflows, some of whose checks are required before a change can merge to main.

Forms: none (`CI` also means confidence interval in the clinical documents, and occurs inside `NP-SW-CI-001`) · Source: [Wikipedia: Continuous integration](https://en.wikipedia.org/wiki/Continuous_integration)

### CLDR

**Unicode Common Locale Data Repository.** Unicode's shared database of locale data, including each language's plural categories. NeurOne's localization rules use the CLDR plural categories to decide which plural forms each locale file carries.

Forms: `CLDR` · Source: [Unicode CLDR](https://cldr.unicode.org/)

### CMAC

**Cipher-based Message Authentication Code.** A MAC built on a block cipher, specified by NIST SP 800-38B and, for AES-128, by RFC 4493. NeurOne uses CMAC over AES-128 as the pseudorandom function of the bootloader's RPMB key derivation, because the hidden hardware key can only be used through AES blocks, never read.

Forms: `CMAC` · Source: [NIST SP 800-38B](https://doi.org/10.6028/NIST.SP.800-38B) ([entry](#nist-sp-800-38b))

### CMake

**CMake.** A cross-platform build-system generator for C and C++ projects. NeurOne's firmware, including the safety MCU's separate project with its own toolchain file, and its host tests are built with CMake.

Forms: `CMake` · Source: [Wikipedia: CMake](https://en.wikipedia.org/wiki/CMake)

### CMRR

**Common-mode rejection ratio.** The ratio by which a differential amplifier rejects a signal present equally on both inputs, relative to the difference signal it amplifies. NeurOne documents use it for how well the EEG front end, with its DRL drive, rejects mains and other interference coupled equally onto the electrodes.

Forms: `CMRR`, `common-mode rejection ratio` · Source: [Wikipedia: Common-mode rejection ratio](https://en.wikipedia.org/wiki/Common-mode_rejection_ratio)

### CMSIS

**Common Microcontroller Software Interface Standard.** Arm's vendor-independent software interface and headers for Cortex-M processors. NeurOne vendors CMSIS-Core(M) in its firmware tree.

Forms: `CMSIS` · Source: [Arm: CMSIS](https://www.arm.com/technologies/cmsis)

### CN X

**Cranial nerve X, the vagus nerve.** The tenth cranial nerve, which carries parasympathetic fibres to the heart, lungs and gut and has a sensory branch in the outer ear. NeurOne documents name its auricular branch as the target of the VNS clip and its cervical trunk as the target of the T2 cervical VNS accessory.

Forms: `CN X`, `vagus nerve` · Source: [Wikipedia: Vagus nerve](https://en.wikipedia.org/wiki/Vagus_nerve)

### CNIL

**Commission nationale de l'informatique et des libertés.** France's data protection authority. NeurOne documents cite its recommendation 2021-122 for how long security logs are kept.

Forms: `CNIL` · Source: [CNIL](https://www.cnil.fr/en)

### CodeQL

**CodeQL.** GitHub's semantic code-analysis engine, which runs queries over a codebase to find vulnerabilities. NeurOne runs CodeQL code-scanning workflows in CI.

Forms: `CodeQL` · Source: [CodeQL](https://codeql.github.com/)

### COGS

**Cost of goods sold.** The direct cost of producing a unit that is sold: parts, assembly, test and packaging. NeurOne's COGS figures are floors derived from the BOM floors, and no COGS figure may be quoted without first reading `NP-COST-001`.

Forms: `COGS` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Cost_of_goods_sold)

### commanded dose

**Commanded dose.** Charge counted from the current commanded in the signed session descriptor, never from an ADC measurement of what reached the scalp. Both charge ceilings are commanded-dose limits so that a Class C cutoff does not inherit the integrity of the Class B hub; the commanded-versus-delivered cross-check and its SHDR divergence flag (`OI-FMEA-07`) are the control that covers the difference.

Forms: `commanded dose`, `commanded-dose`, `commanded charge` · Source: [NP-DT-001 §3.2.1](np_dt_001.md#321-derivation-of-the-two-charge-ceilings-oi-charge-05-d)

### Common Rule

**Federal Policy for the Protection of Human Subjects.** The US rule, codified for HHS at 45 CFR 46, that governs federally funded or regulated research with human subjects, including IRB review and informed consent. NeurOne's research protocols use its exemption categories, and its anonymised research extracts are argued against it.

Forms: `Common Rule` · Source: 45 CFR 46 ([entry](#45-cfr-46))

### Connected

**Connected (operating mode).** The helmet connected to a device (phone, tablet or computer) over USB-C, Bluetooth or Wi-Fi, the device seeing session progress; it is a label, not a hub state, and any session state can be connected. Only the Bluetooth link is built, and the real-time streaming under 1 ms is a target, not built.

Forms: `Connected mode` · Source: [NP-FW-HUB-001 §5.1a](np_fw_hub_001.md#51a-the-operating-modes-are-not-states-2026-11-30)

### ConsentStore

**ConsentStore.** The per-user, on-device store of a wearer's research consent (layers L1 to L4); each person on a shared or clinic device has their own. It is code-structurally independent of `SHDRUploader`, the warranty owner's gate, so revoking either consent does not affect the other, and the withdrawal state is set by the store, never by a screen.

Forms: `ConsentStore` · Source: [CLAUDE.md §6.0](../CLAUDE.md#60-two-consent-subjects-locked)

### control hub

**Control hub.** The NeurOne enclosure that holds the radios' antennas (never the headset), the hub electronics, the hub's service and accessory ports and the intranasal probe dock; its placement, externally at the headset's occipital arch outside the shielded shell, is a working assumption, not yet CAD-locked (`OI-HTOOL-01`), and since 2026-12-30 most of it is to move off the head. "The hub" in the firmware and hardware documents (`NP-FW-HUB-001`, `NP-HW-HUB-001`) means this unit and its electronics.

Forms: `control hub` · Source: [NP-TOOL-HUB-001 §2](np_tool_hub_001.md#2-background--hub-placement-assumption)

### controlled document

**Controlled document.** A design input or output under change control, with a document serial `NP-<DOMAIN>-<NNN>` that is also its file name, indexed in the DHF index (`NP-DHF-001`). Human-input requests, external-facing documents, reference files and the status logs are not controlled documents, and a PR changes a controlled document's revision only through its revision fragment.

Forms: `controlled document`, `Controlled document` · Source: [HANDBOOK §9.1](HANDBOOK.md#91-the-document-system)

### COPPA

**Children's Online Privacy Protection Act.** A US law requiring verifiable parental consent before an online service collects personal information from a child under 13. NeurOne cites it when setting the app's minimum age.

Forms: `COPPA` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Children%27s_Online_Privacy_Protection_Act)

### Core — EEG only

**Core — EEG only.** The entry T1 configuration: EEG with all connectivity, the EMF shielding, the processor stack and storage, and no PBM tiles. Like every T1 configuration it is gross-margin negative at the price in force and every cost figure for it is a floor; its figures are only in `commercial-model.md` §2.1 and may not be quoted without first reading `NP-COST-001`.

Forms: `Core — EEG only`, `Core (EEG only)` · Source: [commercial-model.md §2.1](reference/commercial-model.md#21-configuration-cost-table--bom--cogs--gm-and-the-full-caveats)

### CORS

**Cross-origin resource sharing.** The browser mechanism by which a server lets pages from other origins read its responses. NeurOne documents note that browsers apply no CORS to WebSockets, so the simulator bridge must check the origin itself.

Forms: `CORS` · Source: [Wikipedia: Cross-origin resource sharing](https://en.wikipedia.org/wiki/Cross-origin_resource_sharing)

### Cortex-M

**Arm Cortex-M.** Arm's family of 32-bit processor cores for microcontrollers. NeurOne's main processor, the STM32N657, has a Cortex-M55 core (the retired i.MX RT1062 had a Cortex-M7).

Forms: `Cortex-M55`, `Cortex-M7`, `Cortex-M` · Source: [Wikipedia: ARM Cortex-M](https://en.wikipedia.org/wiki/ARM_Cortex-M)

### Cortical Priming Stimulation

**Cortical Priming Stimulation.** The consumer name for T1 transcranial direct current stimulation (tDCS): 0.1–2 mA DC with a 30 s ramp up and down and at most three electrode pairs. It takes the DC charge ceiling of 150 mC/cm² per session per electrode, enforced by the safety MCU, and T1 tDCS runs on pads outside the tile lattice.

Forms: `Cortical Priming Stimulation` · Source: [modality-stack.md, T1 item 5](reference/modality-stack.md#t1--8-modalities)

### CPRA

**California Privacy Rights Act.** The 2020 ballot measure that amended the CCPA, adding sensitive-personal-information rights and creating the California Privacy Protection Agency. NeurOne documents cite it with the CCPA as one California regime (`CCPA/CPRA`).

Forms: `CPRA` · Source: [California Privacy Protection Agency](https://cppa.ca.gov/)

### CPSA

**Consumer Product Safety Act (US).** The US law that created the Consumer Product Safety Commission; its §15(b) obliges a manufacturer to report a defect that could create a substantial product hazard. Whether it reaches T1, a general wellness product that may or may not be a device, is an open question put to counsel.

Forms: `CPSA` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Consumer_Product_Safety_Act)

### CRC

**Cyclic redundancy check.** A short checksum over data that detects accidental corruption but not deliberate change. NeurOne's stored records (the module map, the enrolment record, the OTA state) carry a CRC-32 (the IEEE 802.3 polynomial), so a torn or corrupted record is detected and discarded.

Forms: `CRC`, `CRC-32`, `CRC32` · Source: [Wikipedia: Cyclic redundancy check](https://en.wikipedia.org/wiki/Cyclic_redundancy_check)

### CSF

**Cerebrospinal fluid.** The clear fluid that surrounds the brain and spinal cord, between the skull and the cortex. NeurOne documents use it as one of the tissue layers in the optical (photon-transport) and thermal head models.

Forms: `CSF` · Source: [Wikipedia: Cerebrospinal fluid](https://en.wikipedia.org/wiki/Cerebrospinal_fluid)

### CSP

**Content Security Policy.** An HTTP header or meta element that tells a browser which sources a page may load scripts, styles and other content from. The simulator page and the Compose web app each ship a CSP; its absence from the retired React app was a privacy finding.

Forms: `CSP`, `Content Security Policy`, `Content-Security-Policy` · Source: [Wikipedia: Content Security Policy](https://en.wikipedia.org/wiki/Content_Security_Policy)

### CSPRNG

**Cryptographically secure pseudorandom number generator.** A random-number generator whose output cannot feasibly be predicted, even from earlier output, so it is fit for keys, salts and nonces. NeurOne software takes its salts, nonces and keys from the platform's CSPRNG, and CLAUDE.md §4.2's "CSPRNG session protocol signing" refers to the signed-protocol scheme whose signature is Ed25519.

Forms: `CSPRNG` · Source: [Wikipedia: Cryptographically secure pseudorandom number generator](https://en.wikipedia.org/wiki/Cryptographically_secure_pseudorandom_number_generator)

### CTE

**Coefficient of thermal expansion.** The fractional change in a material's size per degree of temperature change. NeurOne documents use it for the PDMS-to-polyimide expansion mismatch that risks delamination.

Forms: `CTE` · Source: [Wikipedia: Thermal expansion](https://en.wikipedia.org/wiki/Thermal_expansion)

### CW

**Continuous wave.** Emission at constant output rather than in pulses. NeurOne documents use it for a PBM channel or protocol block that runs unpulsed (frequency code `0x00`, 100 % duty), as opposed to a pulsed one.

Forms: `CW`, `continuous wave`, `continuous-wave`, `Continuous wave`, `Continuous-wave` · Source: [Wikipedia: Continuous wave](https://en.wikipedia.org/wiki/Continuous_wave)

### CWE

**Common Weakness Enumeration.** MITRE's catalogue of software and hardware weakness types, each with a numbered ID such as CWE-77. NeurOne security findings name the CWE of each weakness found.

Forms: `CWE` · Source: [Wikipedia: Common Weakness Enumeration](https://en.wikipedia.org/wiki/Common_Weakness_Enumeration)

### cytochrome c oxidase

**Cytochrome c oxidase (CCO).** The terminal enzyme of the mitochondrial respiratory chain, which absorbs red and near-infrared light. NeurOne documents treat it as the main proposed photoacceptor for PBM, and its absorption peaks inform the choice of PBM wavelengths.

Forms: `cytochrome c oxidase`, `Cytochrome c Oxidase`, `CCO` · Source: [Wikipedia: Cytochrome c oxidase](https://en.wikipedia.org/wiki/Cytochrome_c_oxidase)

## D

### DAC

**Digital-to-analog converter.** A circuit that converts a number into an analogue voltage or current. In NeurOne documents the DAC sets the stimulation current waveform on the stimulation board.

Forms: `DAC` · Source: [Wikipedia: Digital-to-analog converter](https://en.wikipedia.org/wiki/Digital-to-analog_converter)

### data processing agreement

**Data processing agreement (DPA).** The contract GDPR Art. 28(3) requires between a controller and a processor that handles personal data for it. NeurOne requires one with each analytics or crash-reporting vendor before any EU/EEA user's data reaches that vendor.

Forms: `Data Processing Agreement` · Source: GDPR Art. 28(3) ([entry](#gdpr))

### Data Protection Act 2018

**Data Protection Act 2018 (UK).** The UK statute that sits beside the UK GDPR and supplements it. NeurOne's privacy analyses name it with the UK GDPR as the UK part of their jurisdiction scope.

Forms: `DPA 2018`, `Data Protection Act 2018` · Source: [legislation.gov.uk](https://www.legislation.gov.uk/ukpga/2018/12/contents)

### dB

**Decibel.** A logarithmic unit for the ratio of two power or field quantities. NeurOne documents use it for shielding attenuation and, as dB SPL, for audio level.

Forms: `dB` · Source: [Wikipedia: Decibel](https://en.wikipedia.org/wiki/Decibel)

### de-identification

**De-identification.** Removing or transforming the data that links a record to a person, to the standard a given law sets (HIPAA, the Common Rule and the CCPA each define it differently). NeurOne documents use it when asking whether research extracts, SHDR or closed complaint records count as de-identified under a named law.

Forms: `de-identification`, `de-identified`, `deidentified` · Source: [Wikipedia](https://en.wikipedia.org/wiki/De-identification)

### design input

**Design input.** A physical or performance requirement of the device used as the basis for its design, which design controls require to be documented, reviewed and approved. NeurOne registers its design inputs in `NP-DT-001` §3 as `DI-PERF`, `DI-SAFE`, `DI-USE`, `DI-REG` and `DI-INT` rows, each traced to design outputs (`DO-`) and verification evidence (`VE-`).

Forms: `design input`, `Design input`, `Design Input` · Source: 21 CFR 820.30(c) ([entry](#21-cfr-82030))

### device tier

**Device tier (presence).** The short list, accepted by the principal, of app-stored values that are not UHDR and stay readable while the presence gate is locked, so that consumable reminders and the fleet upload work locked. Every value not on the list is UHDR-tier and waits for the person's presence; moving a value back to the UHDR tier is always allowed, because protection only goes up.

Forms: `device-tier` · Source: [NP-APP-PRESENCE-001 §4](np_app_presence_001.md#4-the-device-tier-accepted-by-the-principal-2026-10-21--oi-pres-01)

### DFM

**Design for manufacturability.** Designing a part so that it can be made reliably and cheaply with the chosen process. In NeurOne documents a DFM review or DFM letter is the fabricator's written sign-off that a design can be built as drawn.

Forms: `DFM` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Design_for_manufacturability)

### DFU

**Device Firmware Upgrade.** The USB device class for loading firmware into a device through its bootloader. NeurOne's USB DFU recovery path carries a signed firmware image into the hub bootloader in plaintext, the one recorded exception to CLAUDE.md §23's encryption rule.

Forms: `DFU`, `USB DFU` · Source: [USB-IF: Device Firmware Upgrade 1.1](https://www.usb.org/sites/default/files/DFU_1.1.pdf)

### DHF

**Design History File.** The compilation of records that shows a device was designed according to its approved design plan and design-control requirements. NeurOne's single maintained DHF index is `NP-DHF-001`, which lists each controlled document and its revision.

Forms: `DHF`, `Design History File` · Source: 21 CFR 820.30(j) ([entry](#21-cfr-82030))

### DHF index

**DHF index (NP-DHF-001).** The Design History File index `docs/np_dhf_001.md`, the single maintained index of NeurOne's controlled documents, gated by `scripts/check-dhf-index.ts`. `docs/status/document-register.md` is frozen history (`OI-CONV-07`), and a PR changes a document's `Rev` cell in the index only through its revision fragment.

Forms: `DHF index` · Source: [NP-DHF-001](np_dhf_001.md#neurone-design-history-file-index)

### DHKEM

**Diffie–Hellman-based key encapsulation mechanism.** The HPKE construction that turns a Diffie–Hellman group such as X25519 into a key-encapsulation mechanism. NeurOne's SHDR fleet upload uses DHKEM(X25519, HKDF-SHA256) inside Oblivious HTTP.

Forms: `DHKEM` · Source: RFC 9180 §4.1 ([entry](#rfc-9180))

### DHR

**Device history record.** The record of the production history of each unit or batch: dates, quantities, acceptance records, labelling and identification. NeurOne documents use "DHR-grade build history" for the per-unit record every T1 unit would need if a T1 could be converted to a T2.

Forms: `DHR` · Source: 21 CFR Part 820 (QSR §820.184, before the QMSR) ([entry](#21-cfr-part-820))

### DLPFC

**Dorsolateral prefrontal cortex.** The upper outer region of the frontal lobe, involved in working memory, attention and mood regulation. NeurOne documents use it as a stimulation target (left and right) for HD-tDCS and TMS, notably in depression protocols.

Forms: `DLPFC`, `dorsolateral prefrontal cortex` · Source: [Wikipedia: Dorsolateral prefrontal cortex](https://en.wikipedia.org/wiki/Dorsolateral_prefrontal_cortex)

### DMA

**Direct memory access.** Hardware that moves data between peripherals and memory without the processor copying each word. NeurOne documents use it for EEG sample and audio transfers on the main processor.

Forms: `DMA` · Source: [Wikipedia: Direct memory access](https://en.wikipedia.org/wiki/Direct_memory_access)

### DMG

**Apple disk image.** The macOS disk-image format used to distribute apps. NeurOne's CI packages the desktop app for macOS as a DMG.

Forms: `DMG` · Source: [Wikipedia: Apple Disk Image](https://en.wikipedia.org/wiki/Apple_Disk_Image)

### DMN

**Default mode network.** A large-scale brain network most active when a person is at rest and not attending to an external task. NeurOne documents mention it only in the cited clinical literature, as a connectivity outcome of PBM and stimulation studies.

Forms: `DMN` · Source: [Wikipedia: Default mode network](https://en.wikipedia.org/wiki/Default_mode_network)

### DNPMD

**Division of Neurological and Physical Medicine Devices.** The FDA CDRH review division for neurological and physical-medicine devices. NeurOne's cervical VNS Q-Sub package is prepared for it.

Forms: `DNPMD`, `Division of Neurological and Physical Medicine Devices` · Source: [FDA, Office of Product Evaluation and Quality](https://www.fda.gov/about-fda/cdrh-offices/office-product-evaluation-and-quality)

### DNS

**Domain Name System.** The internet's distributed directory that resolves host names to IP addresses. NeurOne's SHDR fleet host `fleet.neurone.internal` resolves only in a private DNS zone.

Forms: `DNS` · Source: [Wikipedia: Domain Name System](https://en.wikipedia.org/wiki/Domain_Name_System)

### document serial

**Document serial.** A controlled document's identifier `NP-<DOMAIN>-<NNN>`, which is also its file name (`NP-HW-HUB-001` is `docs/np_hw_hub_001.md`). The serial and the revision are different numbers: revisions are integers held in the `**Revision:**` field only, and no revision information goes in a file name.

Forms: `document serial` · Source: [NP-CONV-001 §4.0](np_conv_001.md#40-the-filename-is-the-document-serial-binding-added-at-rev-3)

### Download

**Download (operating mode).** Retrieving the EDF+ session file and parameter logs from the helmet to the app after a session, on a USB-C reconnect. It is not built: the hub writes the EDF+ file but publishes no path to retrieve it.

Forms: none (the documents write the bare word "Download", which is also ordinary English; link by hand) · Source: [NP-FW-HUB-001 §5.1a](np_fw_hub_001.md#51a-the-operating-modes-are-not-states-2026-11-30)

### DPA

**DPA (ambiguous).** NeurOne documents use the bare abbreviation for a data processing agreement, for a national data protection authority, and in `DPA 2018` for the UK Data Protection Act 2018. Each has its own entry: [data processing agreement](#data-processing-agreement), [supervisory authority](#supervisory-authority), [Data Protection Act 2018](#data-protection-act-2018).

Forms: none (bare `DPA` means three different things; linked by hand only) · Source: NeurOne (defined here)

### DPAPI

**Data Protection API.** The Windows facility that encrypts secrets under a key tied to the user's logon. The retired Windows C# app wrapped its protocol-signing seed with DPAPI.

Forms: `DPAPI` · Source: [Wikipedia: Data Protection API](https://en.wikipedia.org/wiki/Data_Protection_API)

### DPF

**EU-US Data Privacy Framework.** The 2023 mechanism under which a US company that self-certifies to the US Department of Commerce may receive personal data from the EU/EEA without other transfer safeguards. NeurOne's privacy remediation plans a self-certification so that SHDR fleet data and warranty tokens may stay in a US region.

Forms: `DPF`, `Data Privacy Framework` · Source: [Data Privacy Framework program](https://www.dataprivacyframework.gov/)

### DRL

**Driven right leg.** An amplifier circuit that drives the body toward the amplifier's common-mode voltage to cancel common-mode interference in biopotential recording. NeurOne documents use it for the EEG reference drive, to which the conductive shell and guard planes are bonded (CLAUDE.md §4.3).

Forms: `DRL`, `driven right leg`, `Driven Right Leg` · Source: [Wikipedia: Driven right leg circuit](https://en.wikipedia.org/wiki/Driven_right_leg_circuit)

### DSP

**Digital signal processing.** The numerical processing of sampled signals, such as filtering and spectral analysis, and the processor instructions that speed it up. In NeurOne documents it names the Cortex-M7's DSP instruction extension and the CMSIS-DSP library, which NeurOne does not vendor.

Forms: `DSP` · Source: [Wikipedia: Digital signal processing](https://en.wikipedia.org/wiki/Digital_signal_processing)

### duty cycle

**Duty cycle.** The fraction of each period during which a pulsed signal is on. NeurOne documents use it for PBM pulse trains and LED drive, where duty is the protocol's to set and a ceiling refuses a protocol rather than clamping its duty.

Forms: `duty cycle`, `duty-cycle`, `Duty cycle`, `Duty Cycle` · Source: [Wikipedia: Duty cycle](https://en.wikipedia.org/wiki/Duty_cycle)

## E

### E2E

**End-to-end encryption.** Encryption in which only the communicating ends hold the keys, so no intermediary, the service operator included, can read the data. NeurOne's UHDR cloud backup is end-to-end encrypted under a key the user holds and NeurOne never does.

Forms: `E2E`, `end-to-end encryption`, `end-to-end encrypted` · Source: [Wikipedia: End-to-end encryption](https://en.wikipedia.org/wiki/End-to-end_encryption)

### ECDH

**Elliptic-curve Diffie–Hellman.** Key agreement in which two parties derive a shared secret from their elliptic-curve key pairs. In NeurOne documents it is the key agreement of Bluetooth LE Secure Connections pairing and an option for encrypting research extracts to a study's public key.

Forms: `ECDH` · Source: [Wikipedia: Elliptic-curve Diffie–Hellman](https://en.wikipedia.org/wiki/Elliptic-curve_Diffie%E2%80%93Hellman)

### ECG

**Electrocardiography.** Recording of the heart's electrical activity through skin electrodes. NeurOne documents cite it as the reference cardiac recording in the testing and detection-adequacy analysis of the cervical VNS cardiac interlock, which itself works from R-peak pulses.

Forms: `ECG` · Source: [Wikipedia: Electrocardiography](https://en.wikipedia.org/wiki/Electrocardiography)

### ECR

**Engineering change request.** A formal request to change a released design or controlled document, stating the change and the reason, for review before it is made. NeurOne raises one for each change to a controlled document held as a `.docx` (for example `ECR-EMMC-002` against `NP-FW-EMMC-001`), giving the replacement text.

Forms: `ECR`, `engineering change request` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Engineering_change_order)

### Ed25519

**Ed25519.** The EdDSA signature scheme over the edwards25519 curve, with 32-byte keys and 64-byte signatures. NeurOne signs session protocols, OTA firmware images and its other signed records with Ed25519.

Forms: `Ed25519` · Source: RFC 8032 §5.1 ([entry](#rfc-8032))

### EDF+

**European Data Format (EDF) and its extension EDF+.** The open file format for multichannel biosignal recordings, which EDF+ extends with annotations and discontinuous recordings. NeurOne exports session EEG recordings as EDF+ files, which are UHDR and enter no research extract.

Forms: `EDF+`, `EDF` · Source: [EDF and EDF+ specification](https://www.edfplus.info/)

### EDPB

**European Data Protection Board.** The EU body of national data protection authorities that issues guidelines on applying the GDPR consistently. NeurOne's breach procedures cite its Guidelines 9/2022 on personal data breach notification.

Forms: `EDPB` · Source: [EDPB](https://www.edpb.europa.eu/home_en)

### EEG

**Electroencephalography.** Recording of the brain's electrical activity through electrodes on the scalp. NeurOne documents use it for modality ③ (the 8-channel semi-dry T1 array) and the 21-channel T2 qEEG array, and as the sensor that closes the loop for EEG-adaptive stimulation.

Forms: `EEG`, `Electroencephalography`, `electroencephalogram` · Source: [Wikipedia: Electroencephalography](https://en.wikipedia.org/wiki/Electroencephalography)

### EEPROM

**Electrically erasable programmable read-only memory.** Small non-volatile memory that can be rewritten byte by byte. NeurOne documents use the hex-tile MCU's EEPROM for the tile's odometer.

Forms: `EEPROM` · Source: [Wikipedia: EEPROM](https://en.wikipedia.org/wiki/EEPROM)

### EHR

**Electronic health record.** A clinic's or health system's digital record of a patient's health information. NeurOne's T2 clinical integration hands data to the clinic's EHR (through FHIR) under the clinic's own agreements, and the clinic, not NeurOne, holds the patient mapping there.

Forms: `EHR`, `electronic health record` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Electronic_health_record)

### electrochromic

**Electrochromic.** Describes a material that changes its light transmission when a voltage is applied. NeurOne's EC lens option is an electrochromic shade on the goggles.

Forms: `electrochromic` · Source: [Wikipedia: Electrochromism](https://en.wikipedia.org/wiki/Electrochromism)

### electrode impedance

**Electrode impedance.** The electrical impedance between an electrode and the skin, which sets EEG signal quality and whether stimulation current reaches the tissue as intended. NeurOne documents use it as a measured quantity: it gates stimulation (the VNS contact confirmation) and signals a worn hydrogel tip or pad.

Forms: `electrode impedance`, `contact impedance` · Source: [Wikipedia: Electrical impedance](https://en.wikipedia.org/wiki/Electrical_impedance)

### ELF

**Extremely low frequency.** Electromagnetic fields and radiation at the lowest frequencies, roughly 3 to 30 Hz (more loosely, below a few kHz, including mains). NeurOne documents use it for the magnetic-field band that the mu-metal layer and the active Helmholtz cancellation are meant to attenuate ("ELF magnetic"), as distinct from RF.

Forms: none (`ELF` also means the Executable and Linkable Format firmware binary in NP-SW-CI-001) · Source: [Wikipedia: Extremely low frequency](https://en.wikipedia.org/wiki/Extremely_low_frequency)

### EMC

**Electromagnetic compatibility.** The ability of equipment to work in its electromagnetic environment without causing or suffering unacceptable interference. NeurOne documents use it for the device's emissions and immunity design and testing.

Forms: `EMC` · Source: [Wikipedia: Electromagnetic compatibility](https://en.wikipedia.org/wiki/Electromagnetic_compatibility)

### EMDR

**Eye movement desensitization and reprocessing.** A psychotherapy for trauma in which the person attends to a memory while following alternating left-right stimulation. NeurOne documents use it for the visual modality's left-right alternating light mode, which is refused while its flash rate across both eyes falls in the photic refusal range.

Forms: `EMDR`, `Eye Movement Desensitization and Reprocessing` · Source: [Wikipedia: Eye movement desensitization and reprocessing](https://en.wikipedia.org/wiki/Eye_movement_desensitization_and_reprocessing)

### EMF

**Electromagnetic field.** The electric and magnetic fields produced by charges and currents, here the ambient fields from mains, electronics and radios. NeurOne documents use it for the external fields the four-layer shell and active cancellation are designed to attenuate at the scalp (CLAUDE.md §4.3).

Forms: `EMF` · Source: [Wikipedia: Electromagnetic field](https://en.wikipedia.org/wiki/Electromagnetic_field)

### EMF-1

**EMF-1.** The programme gate test that shows prototype two-layer shell attenuation is at least the single-shell baseline, with the cavity sweeps `EMF-1a` to `EMF-1f` riding on its fixture (`NP-HEX-ZM-001` §5.6.1). It has never run, so every EMF shielding dB figure is a design target, never a measurement, and it is the measurement that decides each layer's value.

Forms: `EMF-1` · Source: [NP-HEX-ZM-001 §7](np_hex_zm_001.md#7-open-items--gates)

### EMG

**Electromyography.** Recording of the electrical activity of muscles. NeurOne documents cite it in the TMS safety literature, where EMG afterdischarge is an endpoint of the stimulation-train safety tables.

Forms: `EMG` · Source: [Wikipedia: Electromyography](https://en.wikipedia.org/wiki/Electromyography)

### EMI

**Electromagnetic interference.** Unwanted electromagnetic energy that disturbs a circuit. NeurOne documents use it mainly for interference from the stimulation and LED drive into the EEG recording.

Forms: `EMI` · Source: [Wikipedia: Electromagnetic interference](https://en.wikipedia.org/wiki/Electromagnetic_interference)

### eMMC

**Embedded MultiMediaCard.** A soldered flash-storage package with an integrated controller that follows the JEDEC MMC standard. NeurOne stores firmware, UHDR and SHDR on an 8 GB industrial eMMC, in separate partitions.

Forms: `eMMC` · Source: [Wikipedia: MultiMediaCard](https://en.wikipedia.org/wiki/MultiMediaCard)

### entrainment

**Neural entrainment.** The synchronisation of brain rhythms to a periodic external stimulus such as flicker, sound or alternating current. NeurOne documents use it for the mechanism that the audio, visual and tACS modalities claim, notably the 40 Hz gamma protocols.

Forms: `entrainment` · Source: [Wikipedia: Brainwave entrainment](https://en.wikipedia.org/wiki/Brainwave_entrainment)

### EOL

**End of life (of a product or part).** A manufacturer's notice that a part is discontinued and will no longer be supplied after a last-buy date. NeurOne documents use it for discontinued candidate components, and distinguish a vendor status field from a formal PCN confirming the EOL.

Forms: `EOL` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Product_lifecycle)

### ePHI

**Electronic protected health information.** Protected health information that is created, kept or sent in electronic form, the subject of the HIPAA Security Rule. NeurOne documents use it when asking whether a cloud provider that holds only encrypted ePHI, without the key, is a business associate.

Forms: `ePHI`, `EPHI`, `Electronic Protected Health Information` · Source: 45 CFR Part 164 ([entry](#45-cfr-part-164))

### EPR

**Extended Power Range.** The part of USB PD that raises the negotiable voltage above 20 V (to 48 V), allowing contracts above 100 W up to 240 W. NeurOne documents use it for the T2 supply contract and for the 140 W and 240 W charger classes compared against it.

Forms: `EPR` · Source: [USB-IF: USB Charger (USB Power Delivery)](https://www.usb.org/usb-charger-pd)

### eQMS

**Electronic quality management system.** A software platform that holds a QMS's documents, records and workflows (document control, CAPA, complaints) in place of paper or spreadsheets. NeurOne has none yet: its CAPA log and complaint records stay manual until the eQMS transition planned in `NP-QMS-001` §18.2.

Forms: `eQMS` · Source: [NP-QMS-001 §12](np_qms_001.md#12-qms-formalisation-roadmap)

### ERM

**Eccentric rotating mass (motor).** A vibration motor that spins an off-centre mass, whose frequency and amplitude are coupled to its speed. NeurOne documents mention it only as the alternative passed over for an LRA, which was itself retired.

Forms: `ERM` · Source: [Wikipedia: Haptic technology](https://en.wikipedia.org/wiki/Haptic_technology)

### ESD

**Electrostatic discharge.** A sudden current between two objects at different electrostatic potential, which can damage electronics. NeurOne documents use it for protection components on the boards and for ESD-safe service workstations.

Forms: `ESD` · Source: [Wikipedia: Electrostatic discharge](https://en.wikipedia.org/wiki/Electrostatic_discharge)

### EU MDR

**EU Medical Device Regulation, Regulation (EU) 2017/745.** The EU regulation that sets the requirements a medical device must meet to be CE marked and sold in the EU/EEA and Northern Ireland, including classification, notified-body assessment, post-market surveillance and vigilance. NeurOne's EU route for T2 runs under it, and whether its Annex XVI brings T1 into scope is open.

Forms: `EU MDR`, `Medical Device Regulation` · Source: Regulation (EU) 2017/745 ([entry](#regulation-eu-2017745))

### EUDAMED

**European Database on Medical Devices.** The EU database where devices, economic operators, certificates, vigilance reports and clinical investigations are registered under the EU MDR. NeurOne documents list EUDAMED registration and vigilance reporting among the EU duties for T2.

Forms: `EUDAMED` · Source: [European Commission, EUDAMED](https://health.ec.europa.eu/medical-devices-eudamed/overview_en)

### external-facing document

**External-facing document.** A document for a party outside NeurOne (users, warranty owners, testers who hold hardware, clinicians, researchers), kept in `docs/external-facing/` or, if it is a controlled document, listed in that directory's README. Every document listed there ships in the installation package of every platform, drafts included; the directory's own documents are not controlled documents and are not requests for a ruling.

Forms: `external-facing document` · Source: [external-facing/README.md](external-facing/README.md#external-facing-documents)

## F

### FAI

**First article inspection.** A full inspection of the first parts made by a production process, measuring every specified feature against the drawing before the process is released. NeurOne's FAI programme is `NP-FAI-001`, and each manufactured artifact's checklist items are numbered `FAI-<artifact>-NN`.

Forms: `FAI`, `First Article Inspection`, `first article inspection` · Source: [Wikipedia](https://en.wikipedia.org/wiki/First_article_inspection)

### Faraday cage

**Faraday cage.** A conductive enclosure that blocks external electric fields and RF from its interior. NeurOne documents use it when reasoning about what the conductive shielding layers can and cannot block.

Forms: `Faraday cage`, `Faraday shield` · Source: [Wikipedia: Faraday cage](https://en.wikipedia.org/wiki/Faraday_cage)

### fault latch

**Fault latch.** The safety MCU's latched fault state: any safety cutoff latches it, and re-enabling stimulation needs an explicit app confirmation and a repeat impedance check (`DI-SAFE-09`). Safety faults cannot be suppressed by stealth mode, and the fault-latch report is held to the conditional-redaction rule of `CLAUDE.md` §5.1, whose worked case is the fault-latch cardiac oracle.

Forms: `fault latch`, `Fault latch`, `fault-latch` · Source: [NP-DT-001 §3.2](np_dt_001.md#32-safety-inputs-di-safe)

### FCC

**Federal Communications Commission.** The US agency that regulates radio spectrum use and electromagnetic emissions from electronic equipment. NeurOne documents cite its Part 15 emission limits and its 6 GHz band order for the hub's radios.

Forms: `FCC` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Federal_Communications_Commission)

### FCM

**Firebase Cloud Messaging.** Google's push-notification service for Android and other apps. NeurOne documents name it, with APNs, as the route for pushing published research requests to subscribed devices; no push sender is built.

Forms: `FCM` · Source: [Wikipedia: Firebase Cloud Messaging](https://en.wikipedia.org/wiki/Firebase_Cloud_Messaging)

### FDA

**US Food and Drug Administration.** The federal agency that regulates medical devices in the US, through CDRH. NeurOne T1 is sold under the FDA's general wellness policy, and T2 targets FDA 510(k) clearance.

Forms: `FDA` · Source: [FDA](https://www.fda.gov/)

### FDCA

**Federal Food, Drug, and Cosmetic Act.** The US statute that gives the FDA its authority over drugs and devices; its §201(h) defines a device. NeurOne documents cite §201(h) when asking whether a general wellness product is a device for other laws.

Forms: `FDCA` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Federal_Food,_Drug,_and_Cosmetic_Act)

### FEA

**Finite element analysis.** Numerical solution of structural, thermal or other field problems by dividing a part into small elements. NeurOne documents call for FEA or hand calculation to verify shell and gasket loads.

Forms: `FEA` · Source: [Wikipedia: Finite element method](https://en.wikipedia.org/wiki/Finite_element_method)

### FET

**Field-effect transistor.** A transistor whose channel current is controlled by the voltage on its gate. NeurOne's hex tiles switch each LED channel's current with its own FET.

Forms: `FET` · Source: [Wikipedia: Field-effect transistor](https://en.wikipedia.org/wiki/Field-effect_transistor)

### FFI

**Foreign function interface.** The mechanism by which code in one language calls functions written in another. NeurOne's `npps-ffi` crate is the C-callable interface of the Rust core, linked by iOS and Windows and built to WebAssembly for the web.

Forms: `FFI` · Source: [Wikipedia: Foreign function interface](https://en.wikipedia.org/wiki/Foreign_function_interface)

### FFT

**Fast Fourier transform.** An efficient algorithm for computing a signal's discrete Fourier transform, its frequency content. The hub firmware computes EEG band power and HRV spectra with its own radix-2 FFT, depending on no external DSP library.

Forms: `FFT` · Source: [Wikipedia: Fast Fourier transform](https://en.wikipedia.org/wiki/Fast_Fourier_transform)

### FHIR

**Fast Healthcare Interoperability Resources.** HL7's standard for exchanging health records as typed resources over a REST API. NeurOne T2 defines a FHIR R4 clinical profile (NP-INT-FHIR-001) for exporting EEG, HRV and session data to clinicians' systems.

Forms: `FHIR` · Source: [Wikipedia: Fast Healthcare Interoperability Resources](https://en.wikipedia.org/wiki/Fast_Healthcare_Interoperability_Resources)

### field-upgradeable

**Field-upgradeable.** Upgradeable in the field within a tier, by snap-in zone modules, tiles and accessories. It never means T1 to Pro: a T1 owner reaches T2 by buying a new unit, and T1 is never presented as upgradeable to Pro.

Forms: `field-upgradeable`, `Field-upgradeable` · Source: [CLAUDE.md §1](../CLAUDE.md#1-product-overview)

### fleet database

**Fleet database (SHDR fleet DB).** NeurOne's database of the SHDR that helmets upload, linked to helmets by warranty token, whose schema refuses any name, email, address, phone or postal column. It is a separate instance from the warranty registry with no cross-database keys, and joining the two on the token is prohibited in production.

Forms: `fleet database`, `fleet DB` · Source: [NP-FW-EMMC-002 §A.4](np_fw_emmc_002.md#a4-warranty-registration-flow)

### FlexRAM

**FlexRAM.** The i.MX RT on-chip RAM block whose banks can be assigned to ITCM, DTCM or OCRAM. NeurOne documents fix the FlexRAM partition of the main processor.

Forms: `FlexRAM` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### FlexSPI

**FlexSPI.** The i.MX RT controller for serial NOR flash and similar memories, supporting execute in place. NeurOne has no FlexSPI flash and boots from eMMC instead.

Forms: `FlexSPI` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### fluence

**Fluence (radiant exposure).** Radiant energy delivered per unit area, in J/cm², equal to irradiance multiplied by exposure time. NeurOne documents use it as the PBM dose measure, as distinct from irradiance, which is a rate.

Forms: `fluence`, `radiant exposure` · Source: [Wikipedia: Radiant exposure](https://en.wikipedia.org/wiki/Radiant_exposure)

### fluxgate magnetometer

**Fluxgate magnetometer.** A magnetic-field sensor that measures low-frequency fields by driving a ferromagnetic core in and out of saturation. NeurOne uses fluxgate sensors to measure the ambient ELF field for the active cancellation system.

Forms: `fluxgate magnetometer`, `Fluxgate magnetometer`, `fluxgate` · Source: [Wikipedia: Magnetometer](https://en.wikipedia.org/wiki/Magnetometer)

### FMEA

**Failure mode and effects analysis.** A bottom-up risk analysis that lists how each component or function can fail, the effect of each failure, and its severity and probability. NeurOne's FMEAs (`NP-FMEA-001` and the per-item analyses) feed the ISO 14971 risk registers, with rows numbered such as `FMEA-M05-06`.

Forms: `FMEA`, `Failure Mode and Effects Analysis` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Failure_mode_and_effects_analysis)

### fMRI

**Functional magnetic resonance imaging.** MRI that measures brain activity through changes in blood oxygenation and flow. NeurOne documents cite it in the clinical literature, for imaging outcomes and fMRI-guided targeting.

Forms: `fMRI` · Source: [Wikipedia: Functional magnetic resonance imaging](https://en.wikipedia.org/wiki/Functional_magnetic_resonance_imaging)

### fNIRS

**Functional near-infrared spectroscopy.** An optical method that monitors brain activity by measuring changes in oxygenated and deoxygenated hemoglobin through the scalp. NeurOne documents assess whether the existing PBM optics and photodiodes could also perform it (NP-FEAS-FNIRS-001), and it is not a NeurOne modality.

Forms: `fNIRS`, `functional near-infrared spectroscopy` · Source: [Wikipedia: Functional near-infrared spectroscopy](https://en.wikipedia.org/wiki/Functional_near-infrared_spectroscopy)

### FPC

**Flexible printed circuit.** A circuit printed on a thin flexible polymer film (usually polyimide), which can bend to follow a curved surface. NeurOne uses FPCs for the hex tiles and for routing inside the helmet shell.

Forms: `FPC`, `flexible printed circuit` · Source: [Wikipedia: Flexible electronics](https://en.wikipedia.org/wiki/Flexible_electronics)

### FreeRTOS

**FreeRTOS.** An open-source, MIT-licensed real-time kernel for microcontrollers. It is the RTOS of NeurOne's main processor, vendored in the firmware tree.

Forms: `FreeRTOS` · Source: [FreeRTOS](https://www.freertos.org/)

### FRU

**Field-replaceable unit.** An assembly that a service technician can replace as a whole, without repairing it in place. NeurOne's hub keeps board, clamp and sockets as one FRU, and a design that splits them is rejected on that ground.

Forms: `FRU` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Field-replaceable_unit)

### FSCA

**Field safety corrective action.** An action a manufacturer takes for safety reasons on devices already on the market, such as a recall, a modification or a field safety notice. NeurOne's complaint and post-market procedures route a safety issue to an FSCA decision by the Quality Lead.

Forms: `FSCA`, `field safety corrective action` · Source: Regulation (EU) 2017/745 Art. 2(68) ([entry](#regulation-eu-2017745))

### FTC

**Federal Trade Commission.** The US agency that enforces against unfair or deceptive practices, including unsubstantiated health claims, and enforces the Health Breach Notification Rule. NeurOne's T1 marketing claims and consumer health data fall under its authority.

Forms: `FTC`, `Federal Trade Commission` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Federal_Trade_Commission)

### FWHM

**Full width at half maximum.** The width of a peaked curve measured between the two points at half its maximum value. NeurOne documents use it for the spread of an optical point-spread function and the spectral width of an emitter.

Forms: `FWHM` · Source: [Wikipedia: Full width at half maximum](https://en.wikipedia.org/wiki/Full_width_at_half_maximum)

## G

### G1, G2, G3

**G1, G2, G3 (design gates).** The three phase-exit design reviews of `NP-DP-001` under 21 CFR 820.30(e): G1 closes system architecture, G2 detailed design and G3 design verification. `NP-COORD-001` defines what each review checks, artifact by artifact (no steel is cut before G1, for example), and numbers the gate items it tracks under each gate (`G2-14`).

Forms: none (G1 to G3 also begin gate-item IDs such as `G2-14` and occur inside other names; link by hand) · Source: [NP-COORD-001 §2](np_coord_001.md#2-gate-definitions)

### GAD

**Generalized anxiety disorder.** A long-lasting anxiety disorder with excessive worry not tied to a specific object or situation. NeurOne documents name it as an indication in the cited neuromodulation protocol literature.

Forms: `GAD` · Source: [Wikipedia: Generalized anxiety disorder](https://en.wikipedia.org/wiki/Generalized_anxiety_disorder)

### GaN

**Gallium nitride.** A wide-bandgap semiconductor whose power transistors make small, efficient chargers. NeurOne documents use it for the branded USB PD chargers.

Forms: `GaN` · Source: [Wikipedia: Gallium nitride](https://en.wikipedia.org/wiki/Gallium_nitride)

### GATT

**Generic Attribute Profile.** The Bluetooth LE data model of services and characteristics, each identified by UUID and read, written or notified over ATT. The control hub exposes a custom GATT service through which the apps upload protocols, control sessions and read the warranty token.

Forms: `GATT` · Source: [Bluetooth Core Specification](https://www.bluetooth.com/specifications/specs/core-specification-6-0/)

### GCM

**Galois/Counter Mode.** An AEAD mode of a block cipher that combines counter-mode encryption with a GHASH authentication tag. NeurOne uses AES-256-GCM to seal stored values and wrapped keys and on its encrypted links, and AES-128-GCM inside the Oblivious HTTP upload.

Forms: `GCM`, `AES-GCM` · Source: NIST SP 800-38D ([entry](#nist-sp-800-38d))

### GCS

**Google Cloud Storage.** Google Cloud's object store. NeurOne documents name it as a backup provider (reached with HMAC keys) and as an option for write-once, bucket-locked storage.

Forms: `GCS`, `Google Cloud Storage` · Source: [Wikipedia: Google Cloud Storage](https://en.wikipedia.org/wiki/Google_Cloud_Storage)

### GDPR

**General Data Protection Regulation, Regulation (EU) 2016/679.** The EU regulation that governs the processing of personal data, with special protection for health and biometric data under Art. 9. NeurOne's privacy analyses, consent engine and breach procedures apply it to every EU/EEA user.

Forms: `GDPR`, `General Data Protection Regulation` · Source: [Wikipedia](https://en.wikipedia.org/wiki/General_Data_Protection_Regulation)

### GHSA

**GitHub Security Advisory identifier.** The ID (GHSA-xxxx-xxxx-xxxx) that GitHub's Advisory Database gives each vulnerability advisory. NeurOne's OSV-Scanner job reports advisories against Rust dependencies by GHSA ID as well as by RustSec ID.

Forms: `GHSA` · Source: [GitHub Docs: GitHub Advisory Database](https://docs.github.com/en/code-security/concepts/vulnerability-reporting-and-management/github-advisory-database)

### GM%

**Gross margin percentage.** Revenue less cost of goods sold, as a percentage of revenue. Every NeurOne GM% figure is a floor, every T1 configuration's is negative, and none may be quoted without first reading `NP-COST-001`.

Forms: `GM%`, `gross margin` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Gross_margin)

### GPIO

**General-purpose input/output.** A microcontroller pin whose direction and level software sets or reads. In NeurOne documents the safety MCU owns the GPIO enable lines of every stimulation channel.

Forms: `GPIO` · Source: [Wikipedia: General-purpose input/output](https://en.wikipedia.org/wiki/General-purpose_input%2Foutput)

### GPL

**GNU General Public License.** A strong-copyleft licence that requires software derived from or linked with GPL code to be distributed with its source under the same licence. CLAUDE.md §22 bars any GPL library from NeurOne code.

Forms: `GPL` · Source: [Wikipedia: GNU General Public License](https://en.wikipedia.org/wiki/GNU_General_Public_License)

### GPSR

**General Product Safety Regulation, Regulation (EU) 2023/988.** The EU regulation that sets safety, traceability and accident-reporting duties for consumer products not covered by more specific law. NeurOne documents ask whether it, rather than the EU MDR, governs T1 in the EU.

Forms: `GPSR`, `General Product Safety Regulation` · Source: Regulation (EU) 2023/988 ([entry](#regulation-eu-2023988))

## H

### HAB

**High Assurance Boot.** The i.MX boot-ROM feature that verifies signed boot images against fused key hashes. NeurOne documents record that HAB is currently disabled and that its closed configuration for production is open.

Forms: `HAB` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### HAL

**Hardware abstraction layer.** Software that gives higher layers a fixed interface over hardware-specific drivers. NeurOne firmware puts every peripheral and storage access behind a HAL so the same code runs on target and in the simulator.

Forms: `HAL`, `hardware abstraction layer`, `Hardware Abstraction Layer` · Source: [Wikipedia: Hardware abstraction](https://en.wikipedia.org/wiki/Hardware_abstraction)

### Hall sensor

**Hall-effect sensor.** A sensor that detects a magnetic field through the Hall effect, often used with a magnet to sense position. NeurOne's goggles use one as a layer of the visual interlock that detects a goggle lifted off.

Forms: `Hall sensor`, `Hall-effect sensor` · Source: [Wikipedia: Hall-effect sensor](https://en.wikipedia.org/wiki/Hall-effect_sensor)

### HBNR

**FTC Health Breach Notification Rule.** The FTC rule requiring vendors of personal health records that HIPAA does not cover to notify individuals, the FTC and sometimes the media after a breach of unsecured health information. NeurOne's breach procedure applies it to T1 consumer operations, and HIPAA's rule to T2 clinical operations.

Forms: `HBNR`, `Health Breach Notification Rule` · Source: 16 CFR Part 318 ([entry](#16-cfr-part-318))

### HbO₂ and HbR

**Oxygenated and deoxygenated hemoglobin.** The two forms of hemoglobin whose different absorption spectra let near-infrared light measure blood oxygenation. NeurOne documents use them for the quantities fNIRS would measure and for the cerebral oxygenation reported in the 1064 nm PBM literature.

Forms: `HbO₂`, `HbR` · Source: [Wikipedia: Hemoglobin](https://en.wikipedia.org/wiki/Hemoglobin)

### HD-tDCS

**High-definition transcranial direct current stimulation.** tDCS delivered through an array of small electrodes (commonly a 4×1 ring: one centre electrode and four returns) that focuses current on a cortical target. NeurOne documents use it for the T2 modality, with targets chosen by sLORETA source localisation.

Forms: `HD-tDCS`, `high-definition tDCS`, `High-Definition tDCS` · Source: [Wikipedia: Transcranial direct-current stimulation](https://en.wikipedia.org/wiki/Transcranial_direct-current_stimulation)

### heart rate

**Heart rate (HR).** The number of heartbeats per minute. NeurOne documents use it for the baseline and step changes that the cervical VNS cardiac interlock monitors, and for the HRV biofeedback measurements.

Forms: `HR`, `heart rate`, `Heart rate`, `Heart Rate` · Source: [Wikipedia: Heart rate](https://en.wikipedia.org/wiki/Heart_rate)

### helmet

**Helmet (headset).** The head-worn NeurOne device; "helmet" is the word for the unit as a whole, the thing that has a serial number, a warranty registration and a tier identity. The documents also call it the headset, a word used especially for the head-worn shell as distinct from the control hub ("antennas in the control hub, not the headset").

Forms: none (`helmet` and `headset` are ordinary English words; link by hand) · Source: NeurOne (defined here)

### helmet commitment

**Helmet commitment.** The value `c = SHA-256("np-warranty-v1" ‖ helmet ID ‖ r)` a warranty registration stores in place of the serial and the warranty token, where `r` is a 256-bit secret kept in the warranty owner's sealed store. The registry cannot open it; the owner's claim, which discloses the helmet ID and `r`, links that one registration to the helmet's fleet record.

Forms: `helmet commitment`, `Helmet commitment` · Source: [NP-FW-EMMC-002 §A.7](np_fw_emmc_002.md#a7-no-standing-link-between-the-fleet-and-the-registry-ruled-2026-12-24-registry-built-2026-12-25-the-rest-designed-not-built)

### helmet ID

**Helmet ID.** The random value written once into a helmet at manufacture, kept across a factory reset and never printed on the label or the box, on which the fleet keys a helmet's SHDR history in place of the serial (`OI-PRIV-82` Q11 B). 128 random bits, read on the hub by the admin pairing alone; its storage and its field in the SHDR record are designed and not built (`OI-PRIV-119`, `NP-FW-HUB-001` §6.13).

Forms: `helmet ID`, `unprinted helmet ID` · Source: [NP-FW-EMMC-002 §A.7](np_fw_emmc_002.md#a7-no-standing-link-between-the-fleet-and-the-registry-ruled-2026-12-24-registry-built-2026-12-25-the-rest-designed-not-built)

### Helmholtz cancellation

**Helmholtz cancellation (active EMF cancellation).** The active half of the EMF shielding: three-axis fluxgate magnetometers drive Helmholtz coil pairs to cancel ambient magnetic field, the coils co-designed with the Layer 2 mu-metal as one magnetic circuit. It is specified to be gated off by the safety MCU 5 ms before each TMS pulse and held off 50 ms after, with an adaptive notch so it does not cancel the BES/tACS stimulus, and its dB figure is a design target until `EMF-1` runs.

Forms: `Helmholtz cancellation`, `EMF cancellation`, `active cancellation` · Source: [hardware-detail.md §4.3](reference/hardware-detail.md#43-emf-shielding-4-layer-passive--active)

### Helmholtz coil

**Helmholtz coil.** A pair of coaxial coils spaced one radius apart that produce a nearly uniform magnetic field between them. NeurOne documents use Helmholtz coils to drive the active field cancellation.

Forms: `Helmholtz coil` · Source: [Wikipedia: Helmholtz coil](https://en.wikipedia.org/wiki/Helmholtz_coil)

### HFE

**Human factors engineering.** Applying knowledge of human abilities and limits to the design of a device's user interface so that it is used safely and effectively. NeurOne's HFE plan is `NP-HFE-001` (formative and summative evaluation under IEC 62366-1), and "Clinical/HFE" is a named reviewer role.

Forms: `HFE`, `Human Factors Engineering`, `human factors engineering` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Ergonomics)

### HHS

**US Department of Health and Human Services.** The federal department that includes the FDA and NIH, and whose Office for Civil Rights enforces HIPAA and whose OHRP oversees human-subjects research. NeurOne documents meet it in HIPAA breach reporting and the Common Rule.

Forms: `HHS` · Source: [Wikipedia](https://en.wikipedia.org/wiki/United_States_Department_of_Health_and_Human_Services)

### HIG

**Human Interface Guidelines.** Apple's design guidance for apps on its platforms. NeurOne documents cite it for control design (a slider paired with a text field and stepper) and for falling back from biometrics to the passcode.

Forms: `HIG`, `Human Interface Guidelines` · Source: [Apple: Human Interface Guidelines](https://developer.apple.com/design/human-interface-guidelines)

### HIPAA

**Health Insurance Portability and Accountability Act of 1996.** The US law whose Privacy, Security and Breach Notification Rules govern protected health information held by covered entities and their business associates. NeurOne's T2 clinical operations and HIPAA cloud fall under it; T1 consumer operations fall under the FTC instead.

Forms: `HIPAA` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Health_Insurance_Portability_and_Accountability_Act)

### HITECH

**Health Information Technology for Economic and Clinical Health Act.** The 2009 US law that strengthened HIPAA, extending its rules to business associates and adding breach notification. NeurOne's BAA template and privacy audit cite it with HIPAA for T2.

Forms: `HITECH` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Health_Information_Technology_for_Economic_and_Clinical_Health_Act)

### HKDF

**HMAC-based Key Derivation Function.** A key-derivation function that extracts a uniform key from input keying material and expands it into keys bound to context labels. NeurOne derives link, manufacturing and sealing keys with HKDF-SHA-256.

Forms: `HKDF` · Source: RFC 5869 §2 ([entry](#rfc-5869))

### HL7

**Health Level Seven International.** The standards body for health-data exchange that publishes FHIR. NeurOne documents name its FHIR IG Publisher as the tool that builds the T2 implementation guide.

Forms: `HL7` · Source: [Wikipedia: HL7](https://en.wikipedia.org/wiki/HL7)

### HMAC

**Hash-based message authentication code.** A message authentication code built from a cryptographic hash function and a secret key. NeurOne uses HMAC-SHA-256 for authentication tags over tokens and records, and it is the core of HKDF.

Forms: `HMAC` · Source: RFC 2104 §2 ([entry](#rfc-2104))

### Home Lite

**Home Lite.** The T1 configuration that adds PBM tiles, 8-channel EEG and the VNS + HRV clip to Core. Like every T1 configuration it is gross-margin negative at the price in force and every cost figure for it is a floor; its figures are only in `commercial-model.md` §2.1 and may not be quoted without first reading `NP-COST-001`.

Forms: `Home Lite` · Source: [commercial-model.md §2.1](reference/commercial-model.md#21-configuration-cost-table--bom--cogs--gm-and-the-full-caveats)

### Home Premium

**Home Premium.** The top T1 configuration: all T1 modalities plus the electrochromic (EC) lens, an extended warranty and priority support. Like every T1 configuration it is gross-margin negative at the price in force and every cost figure for it is a floor; its figures are only in `commercial-model.md` §2.1 and may not be quoted without first reading `NP-COST-001`.

Forms: `Home Premium` · Source: [commercial-model.md §2.1](reference/commercial-model.md#21-configuration-cost-table--bom--cogs--gm-and-the-full-caveats)

### Home Standard

**Home Standard.** The flagship T1 configuration (★), carrying all eight T1 modalities. Like every T1 configuration it is gross-margin negative at the price in force and every cost figure for it is a floor; its figures and box contents are only in `commercial-model.md` §2.1, and no figure may be quoted without first reading `NP-COST-001`.

Forms: `Home Standard` · Source: [commercial-model.md §2.1](reference/commercial-model.md#21-configuration-cost-table--bom--cogs--gm-and-the-full-caveats)

### HPKE

**Hybrid Public Key Encryption.** A scheme that encrypts to a recipient's public key by combining a key-encapsulation mechanism, a key schedule and an AEAD. NeurOne uses it (X25519, HKDF-SHA256, AES-128-GCM) for the SHDR fleet upload through Oblivious HTTP and for the T2 clinician's sealed mailbox.

Forms: `HPKE` · Source: RFC 9180 ([entry](#rfc-9180))

### HRV

**Heart rate variability.** The variation in time between successive heartbeats, an index of autonomic (largely vagal) regulation. NeurOne documents use it for modality ⑥ (VNS + HRV + HRV biofeedback), measured by PPG, and treat the HRV time series and coherence trend as UHDR.

Forms: `HRV`, `heart-rate variability`, `heart rate variability`, `Heart Rate Variability` · Source: [Wikipedia: Heart rate variability](https://en.wikipedia.org/wiki/Heart_rate_variability)

### HSM

**Hardware security module.** A tamper-resistant device that generates and holds cryptographic keys and uses them without ever exporting them. NeurOne documents place production signing roots and fleet-wide secrets in an HSM; none has been chosen.

Forms: `HSM`, `hardware security module` · Source: [Wikipedia: Hardware security module](https://en.wikipedia.org/wiki/Hardware_security_module)

### HSTS

**HTTP Strict Transport Security.** A response header that tells a browser to reach a host only over HTTPS from then on. NeurOne's analytics proxy sends HSTS for its public hosts.

Forms: `HSTS` · Source: [Wikipedia: HTTP Strict Transport Security](https://en.wikipedia.org/wiki/HTTP_Strict_Transport_Security)

### HTTP

**Hypertext Transfer Protocol.** The request-response protocol of the web and of most service APIs. NeurOne documents use it for app-to-service and cloud-provider calls, normally over TLS, and the device's calls to NeurOne travel as HTTP requests sealed inside Oblivious HTTP.

Forms: `HTTP` · Source: RFC 9110 ([entry](#rfc-9110))

### HTTPS

**HTTP over TLS.** HTTP carried inside a TLS connection, which authenticates the server and encrypts the exchange. NeurOne requires it for firmware distribution, cloud backup providers and its service endpoints.

Forms: `HTTPS` · Source: RFC 9110 §4.2.2 ([entry](#rfc-9110))

### HUK

**Hardware unique key.** A secret key unique to each chip, derived in hardware and never exposed to software. NeurOne documents bind the UHDR key to the device through a HUK derived from the CAAM and OTPMK.

Forms: `HUK` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### human-input request

**Human-input request.** A document in `docs/human-input/` that puts a question an open item waits on to a person (a clinical, regulatory or principal ruling, or a supplier confirmation) and says what to send back. It is neither a controlled document nor a design input, and an answer takes effect only when it is recorded in the owning file and logged in `docs/status/completed-decisions.md`; a draft is never quoted as a decision.

Forms: `human-input request` · Source: [human-input/README.md](human-input/README.md#human-input-requests)

### hydrogel

**Hydrogel.** A soft, water-rich polymer gel. NeurOne documents use it for the skin-contact material of the EEG electrode tips and the stimulation pads, which are replaceable consumables whose wear shows as rising electrode impedance.

Forms: `hydrogel`, `Hydrogel` · Source: [Wikipedia: Hydrogel](https://en.wikipedia.org/wiki/Hydrogel)

### hygiene sleeve

**Intranasal hygiene sleeve.** The single-use barrier fitted over the intranasal Y-probe, a separately manufactured consumable (artifact A12.6) and NeurOne's only authenticated consumable. Its authentication (optical code plus pogo-pin resistive ID, no NFC) asserts the sleeve type and cannot see the unit, so the device cannot enforce single use (`OI-NASAL-04`).

Forms: `hygiene sleeve` · Source: [NP-HW-NASAL-001 §6](np_hw_nasal_001.md#6-the-hygiene-sleeve)

## I

### i.MX RT1062

**NXP i.MX RT1062.** A 600 MHz Arm Cortex-M7 crossover microcontroller of NXP's i.MX RT1060 family. It was NeurOne's main processor until the principal replaced it with the STM32N657 on 2026-12-22; code and documents that still name it describe the retired part (`OI-FWHUB-55`).

Forms: `i.MX RT1062` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### I2C

**Inter-Integrated Circuit bus.** A two-wire (clock and data) addressed serial bus for low-speed peripherals. NeurOne documents use I2C for the socket and tile bus between the hub and the zone modules.

Forms: `I2C`, `I²C` · Source: [Wikipedia: I2C](https://en.wikipedia.org/wiki/I2C)

### I2S

**Inter-IC Sound.** A serial bus that carries stereo digital audio between chips. NeurOne documents use it for the audio path from the main processor.

Forms: `I2S` · Source: [Wikipedia: I2S](https://en.wikipedia.org/wiki/I2S)

### IAM

**Identity and access management.** A cloud provider's system of users, roles and permission policies. NeurOne keeps the SHDR fleet database and the warranty registry in cloud projects with no shared IAM role, so that no single reader can join them.

Forms: `IAM` · Source: [Wikipedia: Identity and access management](https://en.wikipedia.org/wiki/Identity_and_access_management)

### ICNIRP

**International Commission on Non-Ionizing Radiation Protection.** An independent scientific body that publishes exposure guidelines for electromagnetic fields and optical radiation. NeurOne documents cite its 2010 low-frequency and 2013 incoherent optical guidelines for EMF and PBM exposure limits.

Forms: `ICNIRP` · Source: [Wikipedia](https://en.wikipedia.org/wiki/International_Commission_on_Non-Ionizing_Radiation_Protection)

### IEC

**International Electrotechnical Commission.** The international body that publishes standards for electrical and electronic technologies, including the IEC 60601 medical electrical equipment series and IEC 62304. NeurOne documents meet it chiefly in standard citations, each of which has its own entry.

Forms: `IEC` · Source: [Wikipedia](https://en.wikipedia.org/wiki/International_Electrotechnical_Commission)

### IEEE

**Institute of Electrical and Electronics Engineers.** A professional association that publishes engineering standards and journals. NeurOne documents cite IEEE standards such as IEEE Std 1619 (XTS-AES), IEEE 1789 (LED flicker) and IEEE 2883 (sanitization).

Forms: `IEEE` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Institute_of_Electrical_and_Electronics_Engineers)

### IETF

**Internet Engineering Task Force.** The standards body that develops Internet protocols and publishes them as RFCs. NeurOne documents cite IETF RFCs for cryptographic and network protocols.

Forms: `IETF` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Internet_Engineering_Task_Force)

### IFU

**Instructions for use.** The information a manufacturer provides to tell the user a device's intended purpose, its proper use and the precautions to take. NeurOne's working IFU text is `NP-IFU-001`, and its open items are numbered `OI-IFU-NN`.

Forms: `IFU`, `Instructions for Use`, `instructions for use` · Source: Regulation (EU) 2017/745 Art. 2(14) ([entry](#regulation-eu-2017745))

### ILCS

**Illinois Compiled Statutes.** The codified statutes of the State of Illinois, cited by chapter, act and section. NeurOne documents meet it in BIPA citations such as 740 ILCS 14/15(b).

Forms: `ILCS` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Illinois_Compiled_Statutes)

### implied retail ladder

**Implied retail ladder.** The retail prices each configuration's floor costs imply, retail = COGS ÷ (1 − original GM target), set beside each configuration's break-even, published when retail was unlocked on 2026-08-16; they are implied prices, not decided ones. Because term U is excluded the ladder is the least retail would have to move, and the documents use it to show that break-even binds before margin does and that the T1 and T2 ladders collide (`OI-COST-08`).

Forms: `implied ladder`, `Implied retail ladder` · Source: [NP-COST-001 §8.2](np_cost_001.md#82-the-implied-ladder)

### InGaAs

**Indium gallium arsenide.** A semiconductor alloy whose photodiodes respond into the near infrared beyond silicon's range. The hex tiles' dose-metering photodiodes are InGaAs.

Forms: `InGaAs` · Source: [Wikipedia: Indium gallium arsenide](https://en.wikipedia.org/wiki/Indium_gallium_arsenide)

### IP address

**Internet Protocol address (IPv4 or IPv6).** The numeric address that identifies a host on an IP network: 32 bits in IPv4, 128 bits in IPv6. NeurOne's Oblivious HTTP relay keeps the phone's IP address from NeurOne, the analytics proxy masks it, and the host-validation rule refuses private, CGNAT and reserved IPv4 and IPv6 hosts.

Forms: `IP address`, `IPv4`, `IPv6` · Source: [Wikipedia: IP address](https://en.wikipedia.org/wiki/IP_address)

### IP code

**Ingress protection code.** The rating of an enclosure's protection against solid objects (first digit) and water (second digit), with X for an untested property. NeurOne documents target IPX4 (splashing water) for the headset.

Forms: `IPX4`, `IP54` · Source: IEC 60529 §4 ([entry](#iec-60529))

### IQ / OQ / PQ

**Installation, operational and performance qualification.** The three stages of manufacturing process validation: the equipment is installed correctly, operates within its limits, and consistently makes conforming product. NeurOne's QMS plan lists IQ/OQ/PQ of the first production line as a condition of production release.

Forms: `IQ/OQ/PQ` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Verification_and_validation)

### IR

**Infrared.** Electromagnetic radiation with wavelengths longer than visible red light. NeurOne documents use it for the 940 nm eye-open proximity interlock and for IR-attenuating lens coatings.

Forms: `IR`, `infrared` · Source: [Wikipedia: Infrared](https://en.wikipedia.org/wiki/Infrared)

### IR proximity sensor

**Infrared proximity sensor.** A sensor that detects a nearby surface from reflected infrared light. NeurOne's goggles use 940 nm IR proximity sensing as a layer of the visual interlock.

Forms: `IR proximity sensor`, `IR proximity` · Source: [Wikipedia: Proximity sensor](https://en.wikipedia.org/wiki/Proximity_sensor)

### IRB

**Institutional review board.** A committee that reviews and approves research with human subjects to protect their rights and welfare. NeurOne's research consent and anonymisation design is submitted to an IRB (or a Canadian REB), and `NP-IRB-001` holds the protocol.

Forms: `IRB`, `Institutional Review Board` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Institutional_review_board)

### IRK

**Identity Resolving Key.** The Bluetooth LE key exchanged at bonding that lets a bonded peer recognise a device behind its changing resolvable private addresses. NeurOne documents list IRK storage with the hub's other BLE bonding functions, which are still behind a platform trap.

Forms: `IRK` · Source: [Bluetooth Core Specification](https://www.bluetooth.com/specifications/specs/core-specification-6-0/)

### IRLT

**Invisible Retinal Light Therapy.** Bilateral 808–830 nm retinal PBM from the goggles during normal-looking wear (the invisible NIR retinal walk), part of visual stimulation. It is disabled in all shipping firmware until the RISK-03 regulatory opinion covers it (the compiler refuses an IRLT block), it is covered by the one consent to treatment rather than a consent of its own, and its triple-pulse amber indicator is a safety indicator that stealth mode cannot suppress.

Forms: `IRLT`, `Invisible Retinal Light Therapy` · Source: [NP-FW-EMMC-002 §F](np_fw_emmc_002.md#f--invisible-retinal-light-therapy-irlt-consent-and-safety-specification)

### irradiance

**Irradiance.** Radiant power received per unit area, given in these documents in mW/cm². NeurOne documents use it for the PBM scalp and deep ceilings (average and peak) and for what each emitter channel delivers at the skin.

Forms: `irradiance`, `Irradiance` · Source: [Wikipedia: Irradiance](https://en.wikipedia.org/wiki/Irradiance)

### ISED

**Innovation, Science and Economic Development Canada.** The Canadian federal department that certifies radio equipment for sale in Canada. NeurOne documents list ISED radio certification among the Canadian requirements for both tiers.

Forms: `ISED` · Source: [ISED](https://ised-isde.canada.ca/site/ised/en)

### ISO

**International Organization for Standardization.** The international body that publishes standards across industries, including ISO 13485 and ISO 14971 for medical devices. NeurOne documents meet it chiefly in standard citations, each of which has its own entry.

Forms: `ISO` · Source: [Wikipedia](https://en.wikipedia.org/wiki/International_Organization_for_Standardization)

### ISR

**Interrupt service routine.** The function the processor runs in response to an interrupt. NeurOne documents use it in firmware timing and safety-cutoff analysis.

Forms: `ISR` · Source: [Wikipedia: Interrupt handler](https://en.wikipedia.org/wiki/Interrupt_handler)

### iTBS

**Intermittent theta-burst stimulation.** A TMS pattern of short bursts of high-frequency pulses repeated at theta rate, delivered in trains separated by pauses, used to raise cortical excitability. NeurOne documents use it as one of the T2 TMS protocol forms, as in accelerated depression protocols.

Forms: `iTBS`, `Intermittent theta-burst stimulation` · Source: [Wikipedia: Transcranial magnetic stimulation](https://en.wikipedia.org/wiki/Transcranial_magnetic_stimulation)

### ITO

**Indium tin oxide.** A transparent conductive oxide used as a thin-film electrode on glass and plastic, brittle under flexing. NeurOne documents record that the lens coating moved from ITO to AgNW because ITO cracks on flex.

Forms: `ITO` · Source: [Wikipedia: Indium tin oxide](https://en.wikipedia.org/wiki/Indium_tin_oxide)

### ITU

**International Telecommunication Union.** The UN agency for telecommunications standards and spectrum. NeurOne documents cite the WHO–ITU H.870 safe-listening standard for audio exposure limits.

Forms: `ITU` · Source: [Wikipedia](https://en.wikipedia.org/wiki/International_Telecommunication_Union)

### IWDG

**Independent watchdog.** The STM32 hardware watchdog clocked by its own LSI oscillator, so it keeps running if the main clock fails. NeurOne's safety MCU uses the IWDG as its hardware watchdog.

Forms: `IWDG`, `independent watchdog` · Source: [STMicroelectronics RM0444 (STM32G0x1 reference manual)](https://www.st.com/resource/en/reference_manual/rm0444-stm32g0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

## J

### JDK

**Java Development Kit.** The compiler, tools and runtime needed to build and run Java and Kotlin/JVM code. Building the NeurOne apps needs JDK 17 or later.

Forms: `JDK` · Source: [Wikipedia: Java Development Kit](https://en.wikipedia.org/wiki/Java_Development_Kit)

### JEDEC

**JEDEC Solid State Technology Association.** The standards body for semiconductor memory and packaging. NeurOne documents cite its eMMC standard JESD84-B51 for the storage driver's command sequences.

Forms: `JEDEC` · Source: [Wikipedia](https://en.wikipedia.org/wiki/JEDEC)

### JNI

**Java Native Interface.** The interface through which JVM code calls native code and native code calls back. The Android and desktop apps reach the Rust core through its JNI crate (`npps-jni`).

Forms: `JNI` · Source: [Wikipedia: Java Native Interface](https://en.wikipedia.org/wiki/Java_Native_Interface)

### JSON

**JavaScript Object Notation.** A text format for structured data built from objects, arrays, strings, numbers and booleans. NeurOne uses it for data and configuration files such as `constants.json`, the locale files and the protocol field table, and for service request bodies.

Forms: `JSON` · Source: [Wikipedia: JSON](https://en.wikipedia.org/wiki/JSON)

### JTAG

**Joint Test Action Group (interface).** The IEEE 1149.1 boundary-scan port, widely used for chip debugging and programming. NeurOne documents require the main processor's JTAG port to be locked in production.

Forms: `JTAG` · Source: [Wikipedia: JTAG](https://en.wikipedia.org/wiki/JTAG)

### junction temperature

**Junction temperature.** The temperature of a semiconductor's active junction, higher than its case temperature under load. NeurOne documents use it for the PBM LED thermal limits and the firmware throttle.

Forms: `junction temperature` · Source: [Wikipedia: Junction temperature](https://en.wikipedia.org/wiki/Junction_temperature)

### JVM

**Java virtual machine.** The runtime that executes Java and Kotlin bytecode. NeurOne's Kotlin desktop app runs on the JVM, and CLAUDE.md §22 forbids any JVM code on the helmet.

Forms: `JVM` · Source: [Wikipedia: Java virtual machine](https://en.wikipedia.org/wiki/Java_virtual_machine)

## K

### k-anonymity

**k-anonymity.** A property of a released data set in which every record is indistinguishable, on its identifying attributes, from at least k−1 others. NeurOne's on-device research anonymisation releases only groups of at least k = 10, and drops any smaller group rather than sending it.

Forms: `k-anonymity`, `k-anonymous`, `k-anonymised` · Source: [Wikipedia](https://en.wikipedia.org/wiki/K-anonymity)

### KDF

**Key derivation function.** A function that turns a secret, such as a password or a shared key, into one or more cryptographic keys. In NeurOne documents it names the derivation steps of the UHDR key scheme and the hub's file KDF, to be done in the processor's CAAM and not yet wired.

Forms: `KDF` · Source: [Wikipedia: Key derivation function](https://en.wikipedia.org/wiki/Key_derivation_function)

### Keychain

**Keychain.** Apple's encrypted store for passwords, keys and other small secrets on iOS and macOS. The iOS app keeps secrets such as the UHDR seed, warranty tokens and signing key in the Keychain, whose items survive an app uninstall.

Forms: `Keychain` · Source: [Wikipedia: Keychain (software)](https://en.wikipedia.org/wiki/Keychain_(software))

### Keystore

**Android Keystore.** Android's system for generating and holding keys, in secure hardware where available, so that the app cannot export them. The Android app wraps its data key with a Keystore key, which is not backed up.

Forms: `Android Keystore`, `Keystore` · Source: [Android Developers: Android Keystore system](https://developer.android.com/privacy-and-security/keystore)

### Kotlin Multiplatform

**Kotlin Multiplatform.** Kotlin's technology for sharing one codebase across JVM, Android, iOS and web targets. NeurOne's shared `:core` and `common/cloudstore` modules are Kotlin Multiplatform and back the one shared app on every platform.

Forms: `Kotlin Multiplatform` · Source: [Wikipedia: Kotlin Multiplatform](https://en.wikipedia.org/wiki/Kotlin_Multiplatform)

## L

### L1, L2, L3, L4

**L1, L2, L3, L4 (research consent layers).** The four data-model units of a priori research consent: L1 contact (may NeurOne reach you about research), L2 category (which of nine research areas), L3 blanket (pre-approve all NeurOne-reviewed research) and L4 results (study results, null results included, and the suggestion portal). Layers are not screens: screen S1 carries L4 and L1, S2 carries L2 and L3, and "L3" always means blanket consent.

Forms: `contact consent`, `Contact consent`, `Category consent` · Source: [consent-engine.md §6.2](reference/consent-engine.md#62-a-priori-research-consent--rationale-and-workflows-detail)

### Layer 1, 2, 3, 5

**EMF shielding layers.** The four passive layers of the helmet's EMF shielding: Layer 1 the CFRP outer shell, Layer 2 the mu-metal liner, Layer 3 the palladium-coated polyester inner liner (tarnish-immune, its permanence verified by fleet SHDR attenuation) and Layer 5 the USB-C and accessory port filters, paired with active Helmholtz cancellation. Layer 4, the absorber foam, was deleted on 2026-09-23 (`REQ-CAV-04`) and its number is retired and held, so Layer 5 is never renumbered, every historical "Layer 4" means the absorber, and every layer's dB figure is a design target until `EMF-1` runs.

Forms: none ("Layer N" and "LN" also name RISK-15 identification layers, key-hierarchy layers, feasibility-study layers and the consent layers; link by hand) · Source: [hardware-detail.md §4.3](reference/hardware-detail.md#43-emf-shielding-4-layer-passive--active)

### LE Audio

**Bluetooth LE Audio.** The Bluetooth standard for streaming audio over the low-energy radio, with the LC3 codec. NeurOne specifies the control hub's radio as BT 5.3 with LE Audio.

Forms: `LE Audio` · Source: [Bluetooth SIG: LE Audio](https://www.bluetooth.com/learn-about-bluetooth/feature-enhancements/le-audio/)

### LED

**Light-emitting diode.** A semiconductor diode that emits light at a wavelength set by its material when current flows through it. In NeurOne documents LEDs are the PBM emitters on the hex tiles, the visual-stimulation sources in the goggles and the status indicators.

Forms: `LED` · Source: [Wikipedia: Light-emitting diode](https://en.wikipedia.org/wiki/Light-emitting_diode)

### lens mount

**Lens mount.** The sliding-rail mount (a T-slot groove in the lens rim and a tongue in the goggle arm) by which a user fits the goggle lenses without an alignment jig. It is one of the module interfaces kept compatible on both tiers (`REQ-UPG-03`).

Forms: `lens mount` · Source: [modality-stack.md, T1 item 8](reference/modality-stack.md#t1--8-modalities)

### LGPL

**GNU Lesser General Public License.** A weak-copyleft licence whose sharing duty covers the library itself but not a program that only links to it as the licence allows. NeurOne's licence rule permits an LGPL library only when it is used as the licence allows, with its obligations recorded.

Forms: `LGPL` · Source: [Wikipedia: GNU Lesser General Public License](https://en.wikipedia.org/wiki/GNU_Lesser_General_Public_License)

### LINDDUN

**LINDDUN.** A privacy threat-modelling framework named for its threat categories: Linkability, Identifiability, Non-repudiation, Detectability, Disclosure of information, Unawareness and Non-compliance. NeurOne privacy analyses cite a LINDDUN category as the threat behind a finding.

Forms: `LINDDUN` · Source: [LINDDUN](https://linddun.org/)

### LittleFS

**LittleFS.** An open-source, power-loss-resilient file system for microcontroller flash. NeurOne uses it on the eMMC partitions.

Forms: `LittleFS` · Source: [littlefs (GitHub)](https://github.com/littlefs-project/littlefs)

### LLM

**Large language model.** A neural network trained on large text corpora to generate and process language. NeurOne documents mention it only as a class of analytics-platform endpoints (PostHog's LLM capture), which the analytics proxy refuses.

Forms: `LLM` · Source: [Wikipedia: Large language model](https://en.wikipedia.org/wiki/Large_language_model)

### LOINC

**Logical Observation Identifiers Names and Codes.** The standard code system for laboratory and clinical observations. NeurOne's FHIR profile uses LOINC codes for HRV observations where they exist and local codes for EEG spectral features, for which none exist.

Forms: `LOINC` · Source: [Wikipedia: LOINC](https://en.wikipedia.org/wiki/LOINC)

### LRA

**Linear resonant actuator.** A vibration actuator that drives a mass on a spring at its resonant frequency, and responds only near it. The 40 Hz vibrotactile pad was first specified with one; it was retired on 2026-12-08 because coin LRAs resonate at about 150–240 Hz (`NP-ACC-PRIORITY-001` `OI-ACC-11`).

Forms: `LRA`, `linear resonant actuator` · Source: [Wikipedia: Haptic technology](https://en.wikipedia.org/wiki/Haptic_technology)

### LSI

**Low-speed internal oscillator.** The STM32's internal RC oscillator of about 32 kHz that clocks the independent watchdog. NeurOne documents treat its frequency spread as a timing scenario for the safety MCU.

Forms: `LSI` · Source: [STMicroelectronics RM0444 (STM32G0x1 reference manual)](https://www.st.com/resource/en/reference_manual/rm0444-stm32g0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

### LSL

**Lab Streaming Layer.** An open-source system for streaming and time-synchronised recording of research data in real time. T2 specifies an LSL streaming endpoint for EEG, HRV, dose and session events, which must be tunnelled through TLS.

Forms: `LSL`, `Lab Streaming Layer` · Source: [Lab Streaming Layer](https://labstreaminglayer.org/)

### LSTM

**Long short-term memory.** A recurrent neural-network architecture that learns long-range patterns in sequences. Phase 2 of NeurOne's predictive maintenance plans a fleet-trained LSTM on SHDR sensor trajectories.

Forms: `LSTM` · Source: [Wikipedia: Long short-term memory](https://en.wikipedia.org/wiki/Long_short-term_memory)

### LTS

**Long-term support.** A software release maintained with fixes for an extended period. NeurOne vendors its FreeRTOS kernel from a FreeRTOS LTS release.

Forms: `LTS` · Source: [Wikipedia: Long-term support](https://en.wikipedia.org/wiki/Long-term_support)

## M

### MAC

**Message authentication code.** A short tag, computed with a secret key, that proves a message came from a key holder and was not changed. NeurOne authenticates records and frames with MACs (HMAC, the GCM tag, the eMMC RPMB frame MAC).

Forms: none (`MAC` also means a Bluetooth or network MAC address in these documents) · Source: [Wikipedia: Message authentication code](https://en.wikipedia.org/wiki/Message_authentication_code)

### main processor

**Main processor.** The STMicroelectronics STM32N657 (Cortex-M55, FreeRTOS; firmware port from the i.MX RT1062 not finished, `OI-FWHUB-55`) that runs SW-02, the Class B hub firmware: session orchestration, EEG signal processing and device management. It sends the safety MCU an SPI heartbeat every 200 ms and requests stimulation enables, but the safety MCU, not it, owns every enable line.

Forms: `main processor`, `Main processor` · Source: [hardware-detail.md §4.1](reference/hardware-detail.md#41-processor-stack--detail)

### MASVS

**OWASP Mobile Application Security Verification Standard.** OWASP's standard set of security requirements for mobile apps. NeurOne privacy audits cite MASVS (for example MASVS-PLATFORM) as the reference for app findings.

Forms: `MASVS` · Source: [OWASP MASVS](https://mas.owasp.org/MASVS/)

### MCI

**Mild cognitive impairment.** A decline in memory or thinking greater than expected for age but not severe enough to be dementia. NeurOne documents name it as an indication in the cited PBM and stimulation literature and in the proposed clinical studies.

Forms: `MCI` · Source: [Wikipedia: Mild cognitive impairment](https://en.wikipedia.org/wiki/Mild_cognitive_impairment)

### MCU

**Microcontroller unit.** A single-chip computer combining a processor core, memory and peripherals for embedded control. NeurOne has several: the main processor (STM32N657), the safety MCU (STM32G071), and a small MCU on each hex tile.

Forms: `MCU`, `microcontroller` · Source: [Wikipedia: Microcontroller](https://en.wikipedia.org/wiki/Microcontroller)

### MDD

**Major depressive disorder.** A mood disorder of persistent low mood or loss of interest lasting at least two weeks. NeurOne documents name it as an indication in the cited TMS, tDCS and PBM literature.

Forms: `MDD`, `major depressive disorder` · Source: [Wikipedia: Major depressive disorder](https://en.wikipedia.org/wiki/Major_depressive_disorder)

### MDR

**MDR (ambiguous).** NeurOne documents use the bare abbreviation for the EU Medical Device Regulation, for FDA Medical Device Reporting, and for a mould design review (`HUB-MDR-04`, "MDR checklist"). See [EU MDR](#eu-mdr), [Medical Device Reporting](#medical-device-reporting) and [UK MDR 2002](#uk-mdr-2002).

Forms: none (bare `MDR` means three different things; linked by hand only) · Source: NeurOne (defined here)

### MDSAP

**Medical Device Single Audit Program.** A programme in which one audit of a manufacturer's quality system satisfies the regulators of several countries, including the US, Canada and Brazil. NeurOne documents note that a Canadian Medical Device Licence requires an MDSAP-certified ISO 13485 QMS.

Forms: `MDSAP` · Source: [FDA, MDSAP](https://www.fda.gov/medical-devices/cdrh-international-affairs/medical-device-single-audit-program-mdsap)

### measurement-triggered

**Measurement-triggered (prompt).** A consumable replacement prompt that fires on a measurement of the part's own condition, or on an exposure count the device already takes with the degradation mechanism named, never on a calendar interval (which the device cannot keep anyway, having no RTC backup). A threshold back-derived from a calendar interval counts as a calendar prompt, a consumable with no measurement gets no prompt, and service and calibration intervals are outside the rule.

Forms: `measurement-triggered` · Source: [commercial-model.md §2.3](reference/commercial-model.md#23-consumables--recurring-revenue)

### MECH-2

**MECH-2.** The programme gate for the module cluster-clamp design: an over-centre lever actuator with per-module spring plungers, low one-handed input force, verifying the cluster size that `CLUSTER-1` fixes. It is also where the residual of the Layer 4 deletion sits: if the plungers cannot take up the tolerance stack, a thin insulating, non-magnetic pad returns to the station (`OI-EMCCAV-08`), never an absorber.

Forms: `MECH-2` · Source: [NP-HEX-ZM-001 §7](np_hex_zm_001.md#7-open-items--gates)

### Medical Device Reporting

**Medical Device Reporting (FDA MDR).** The FDA rule requiring manufacturers to report deaths, serious injuries and certain malfunctions their devices may have caused or contributed to. NeurOne's complaint and post-market procedures decide when a T2 event is an MDR filing.

Forms: `Medical Device Reporting` · Source: 21 CFR Part 803 ([entry](#21-cfr-part-803))

### MEG

**Magnetoencephalography.** Mapping of brain activity by measuring the very weak magnetic fields produced by neural currents. NeurOne documents cite it as the technology that multi-layer mu-metal shielding was developed for, which EEG, unlike MEG, does not require.

Forms: `MEG`, `magnetoencephalography` · Source: [Wikipedia: Magnetoencephalography](https://en.wikipedia.org/wiki/Magnetoencephalography)

### MHMD

**Washington My Health My Data Act (RCW 70.372).** A Washington State law that requires consent to collect consumer health data, a separate signed authorisation to sell it, and a right to delete it. NeurOne applies its no-sale and authorisation protections to all users everywhere, and its documents write it as MHMD or MHMDA.

Forms: `MHMD`, `MHMDA`, `My Health My Data` · Source: [Washington State Legislature, RCW 70.372](https://app.leg.wa.gov/RCW/default.aspx?cite=70.372)

### MHRA

**Medicines and Healthcare products Regulatory Agency.** The UK regulator of medicines and medical devices. NeurOne documents name MHRA registration as part of the Great Britain route for T2.

Forms: `MHRA` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Medicines_and_Healthcare_products_Regulatory_Agency)

### micro-LED

**Micro light-emitting diode.** An LED die tens of micrometres across, small enough to be placed in dense arrays. The visual-stimulation goggles carry arrays of micro-LEDs in each lens.

Forms: `micro-LED` · Source: [Wikipedia: MicroLED](https://en.wikipedia.org/wiki/MicroLED)

### MinIO

**MinIO.** An open-source object-storage server compatible with the Amazon S3 API. NeurOne documents name it among the S3-compatible stores a person may choose for backup through the S3 adapter.

Forms: `MinIO` · Source: [Wikipedia: MinIO](https://en.wikipedia.org/wiki/MinIO)

### MISRA C

**MISRA C.** The Motor Industry Software Reliability Association's coding guidelines for C in safety-critical systems. NeurOne requires MISRA C:2012 for the safety-MCU software (SW-01) and applies it as advisory, with documented deviations, to the main-processor firmware (SW-02).

Forms: `MISRA C`, `MISRA` · Source: [Wikipedia: MISRA C](https://en.wikipedia.org/wiki/MISRA_C)

### MIT licence

**MIT licence.** A short permissive open-source licence that allows reuse with attribution and no warranty. Many of NeurOne's third-party libraries are under the MIT licence, which CLAUDE.md §22's no-copyleft rule permits.

Forms: `MIT licence`, `MIT license`, `MIT-licensed` · Source: [Wikipedia: MIT License](https://en.wikipedia.org/wiki/MIT_License)

### MMSE

**Mini-Mental State Examination.** A 30-point questionnaire that screens for cognitive impairment. NeurOne documents cite it as an outcome or entry criterion in the dementia and MCI trials they review.

Forms: `MMSE` · Source: [Wikipedia: Mini–mental state examination](https://en.wikipedia.org/wiki/Mini–mental_state_examination)

### MNI

**Montreal Neurological Institute (MNI) coordinate space.** A standard three-dimensional brain coordinate system based on an average of many MRI scans, used to report brain and scalp locations. NeurOne documents use it for the 10-20 scalp positions (Jurcak et al. 2007) and the voxel grid on which sLORETA source localisation runs.

Forms: `MNI` · Source: [Wikipedia: Talairach coordinates](https://en.wikipedia.org/wiki/Talairach_coordinates)

### MoCA

**Montreal Cognitive Assessment.** A brief screening test for mild cognitive impairment, scored out of 30. NeurOne documents cite it as an outcome measure in the PBM trials they review.

Forms: `MoCA` · Source: [Wikipedia: Montreal Cognitive Assessment](https://en.wikipedia.org/wiki/Montreal_Cognitive_Assessment)

### MOSFET

**Metal-oxide-semiconductor field-effect transistor.** The most common type of FET, used as a power switch. The hex tiles use a low-side N-channel MOSFET per LED channel.

Forms: `MOSFET` · Source: [Wikipedia: MOSFET](https://en.wikipedia.org/wiki/MOSFET)

### MPE

**Maximum permissible exposure.** The level of optical radiation to which the eye or skin can be exposed without hazardous effect. NeurOne's visual stimulation is held by hardware to 50% of the IEC 62471 exempt-group limit, and documents call that check the MPE ceiling.

Forms: `MPE`, `Maximum Permissible Exposure` · Source: IEC 60825-1 ([entry](#iec-60825-1))

### MPFC

**Medial prefrontal cortex.** The midline region of the frontal lobe, involved in self-referential thought and emotion regulation. NeurOne documents list it among the HD-tDCS and TMS stimulation targets.

Forms: `MPFC`, `mPFC` · Source: [Wikipedia: Prefrontal cortex](https://en.wikipedia.org/wiki/Prefrontal_cortex)

### MRI

**Magnetic resonance imaging.** Medical imaging that uses strong magnetic fields and radio waves to form images of the body. NeurOne documents cite it in the clinical literature, notably for MRI-guided HD-tDCS targeting.

Forms: `MRI` · Source: [Wikipedia: Magnetic resonance imaging](https://en.wikipedia.org/wiki/Magnetic_resonance_imaging)

### MRR

**Monthly recurring revenue.** The revenue a business expects to receive each month from subscriptions and repeat purchases. NeurOne's intranasal hygiene sleeves are its only authenticated consumable and its primary MRR driver.

Forms: `MRR` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Revenue_stream#Recurring_revenue)

### MSI

**Windows Installer package.** The Windows installation-package format. NeurOne's CI packages the desktop app for Windows as an MSI.

Forms: `MSI` · Source: [Wikipedia: Windows Installer](https://en.wikipedia.org/wiki/Windows_Installer)

### MSL

**Moisture sensitivity level.** The rating of how long a plastic-packaged component may be exposed to ambient humidity before reflow soldering. NeurOne documents use it in emitter part specifications.

Forms: `MSL` · Source: [Wikipedia: Moisture sensitivity level](https://en.wikipedia.org/wiki/Moisture_sensitivity_level)

### MTBF

**Mean time between failures.** The average operating time between failures of a repairable item. NeurOne's thermal and hardware risk tables carry an MTBF source column so that each failure probability rests on a cited figure, not an assertion.

Forms: `MTBF` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Mean_time_between_failures)

### MTU

**Maximum transmission unit.** The largest payload a single packet on a link can carry. On the hub's BLE link the negotiated ATT MTU sets the write size: the apps cut each upload into writes of the MTU less 3 bytes, never above 512.

Forms: `MTU` · Source: [Wikipedia: Maximum transmission unit](https://en.wikipedia.org/wiki/Maximum_transmission_unit)

### mu-metal

**Mu-metal.** A nickel-iron alloy of very high magnetic permeability used to shield low-frequency magnetic fields. NeurOne documents use it for the ELF magnetic shielding layer of the helmet.

Forms: `mu-metal`, `µ-metal` · Source: [Wikipedia: Mu-metal](https://en.wikipedia.org/wiki/Mu-metal)

## N

### NAT64

**NAT64.** Address translation that lets IPv6-only clients reach IPv4 hosts through IPv6 addresses that embed the IPv4 address. NeurOne's host-validation rule checks an IPv4 address embedded in a NAT64, IPv4-mapped or 6to4 address against the same refusals as a plain IPv4 host.

Forms: `NAT64` · Source: [Wikipedia: NAT64](https://en.wikipedia.org/wiki/NAT64)

### NCSC

**National Cyber Security Centre (UK).** The UK government's cyber security authority. NeurOne documents cite its *10 Steps to Cyber Security* guidance on logging and monitoring for how long security logs are kept.

Forms: `NCSC` · Source: [Wikipedia](https://en.wikipedia.org/wiki/National_Cyber_Security_Centre_(United_Kingdom))

### NDK

**Android Native Development Kit.** Google's toolset for building native (C, C++, Rust) code into Android apps. The Android build uses it to compile the Rust core for Android.

Forms: `NDK` · Source: [Wikipedia: Android NDK](https://en.wikipedia.org/wiki/Android_NDK)

### neodymium magnet

**Neodymium (NdFeB) magnet.** A permanent magnet of neodymium, iron and boron, graded by strength (N42, N52). NeurOne documents choose grade N42 over N52 for the lens-rim magnets because it tolerates impact better.

Forms: `neodymium magnet`, `N52`, `N42` · Source: [Wikipedia: Neodymium magnet](https://en.wikipedia.org/wiki/Neodymium_magnet)

### neurofeedback

**Neurofeedback.** Biofeedback in which a person is shown a live measure of their own brain activity, usually EEG, so that they learn to change it. NeurOne documents use it for modality ③, EEG neurofeedback, which records and delivers no stimulation.

Forms: `neurofeedback`, `Neurofeedback` · Source: [Wikipedia: Neurofeedback](https://en.wikipedia.org/wiki/Neurofeedback)

### NeurOne

**NeurOne.** The closed-loop, multi-modal neuromodulation wearable platform this design program specifies (a helmet, a control hub and accessories), in two tiers sharing one chassis, processor stack, app and USB-C connectivity. The documents also use the name for the company, which never accesses UHDR.

Forms: `NeurOne` · Source: [CLAUDE.md §1](../CLAUDE.md#1-product-overview)

### NFC

**Near-field communication.** Very short-range radio for exchanging data between devices a few centimetres apart. NeurOne has none by design: consumables are authenticated by optical code and pogo-pin resistance, keeping RF away from the scalp.

Forms: `NFC` · Source: [Wikipedia: Near-field communication](https://en.wikipedia.org/wiki/Near-field_communication)

### NFKC

**Unicode Normalization Form KC.** The Unicode normalization that applies compatibility decomposition and then canonical composition, so that equivalent strings get the same code points. The Rust core normalizes a passphrase to NFKC before it becomes key material.

Forms: `NFKC` · Source: [Unicode UAX #15: Unicode Normalization Forms](https://www.unicode.org/reports/tr15/)

### NIH

**National Institutes of Health.** The US federal agency for biomedical research, and a source of research grants. NeurOne documents name NIH grant mechanisms (R21, SBIR) as funding routes for pilot studies, and cite NIH-funded researchers.

Forms: `NIH` · Source: [Wikipedia](https://en.wikipedia.org/wiki/National_Institutes_of_Health)

### NIR

**Near-infrared.** Light just beyond the visible red, roughly 700 to 1,400 nm, which penetrates tissue further than visible light. NeurOne documents use it for the 808–830 nm, 1064 nm and 1170 nm PBM channels and for the invisible retinal light of IRLT.

Forms: `NIR`, `near-infrared`, `Near-infrared`, `Near-Infrared`, `near infrared` · Source: [Wikipedia: Infrared](https://en.wikipedia.org/wiki/Infrared)

### NIST

**National Institute of Standards and Technology.** The US agency that publishes measurement standards and the NIST SP 800 and FIPS security publications. NeurOne documents cite its publications for cryptography and media sanitization, and NIST traceability for optical calibration.

Forms: `NIST` · Source: [Wikipedia](https://en.wikipedia.org/wiki/National_Institute_of_Standards_and_Technology)

### NMI

**Non-maskable interrupt.** A hardware interrupt that software cannot disable. NeurOne documents analyse the NMI raised when the safety MCU reads a flash word with an ECC error.

Forms: `NMI` · Source: [Wikipedia: Non-maskable interrupt](https://en.wikipedia.org/wiki/Non-maskable_interrupt)

### NOR flash

**NOR flash memory.** Flash memory with random-access reads, so code can execute directly from it. NeurOne documents note that the vendor examples assume FlexSPI NOR flash, which NeurOne does not have.

Forms: `NOR flash` · Source: [Wikipedia: Flash memory](https://en.wikipedia.org/wiki/Flash_memory)

### NPPS

**NeurOne Protocol Script.** The UTF-8 text language, in `.npps` files, in which NeurOne session protocols are written, shared and stored. A protocol is compiled into a binary session descriptor and signed before upload; any modality may appear in one, and a protocol outside a ceiling is refused, never reshaped.

Forms: `NeurOne Protocol Script`, `NPPS` · Source: [NP-NPPS-REF-001](np_npps_ref_001.md#npps-language-reference)

### NRE

**Non-recurring engineering.** The one-time cost of designing, tooling and qualifying a product, as opposed to its per-unit cost. NeurOne design documents weigh an option's NRE (new boards, re-run qualifications, tooling) beside its per-unit cost.

Forms: `NRE` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Non-recurring_engineering)

### NTC

**Negative temperature coefficient (thermistor).** A thermistor whose resistance falls as its temperature rises, used as a temperature sensor. NeurOne puts an NTC in each PBM zone and in the hub, and the firmware's thermal throttle and cutoff read them.

Forms: `NTC` · Source: [Wikipedia: Thermistor](https://en.wikipedia.org/wiki/Thermistor)

### NVRAM

**Non-volatile random-access memory.** Memory that keeps its contents without power. NeurOne documents use it for the hub's persistent record store and its HAL, including the on-helmet module record.

Forms: `NVRAM` · Source: [Wikipedia: Non-volatile random-access memory](https://en.wikipedia.org/wiki/Non-volatile_random-access_memory)

### NXP

**NXP Semiconductors.** A Dutch semiconductor manufacturer. It makes the i.MX RT1062, NeurOne's main processor until 2026-12-22.

Forms: `NXP` · Source: [Wikipedia: NXP Semiconductors](https://en.wikipedia.org/wiki/NXP_Semiconductors)

## O

### OAuth

**OAuth 2.0.** An authorization framework through which a user grants an app a limited access token for a service without sharing the password. The apps sign in to the cloud backup providers (Google, Microsoft, Dropbox) with OAuth.

Forms: `OAuth` · Source: RFC 6749 ([entry](#rfc-6749))

### OCD

**Obsessive-compulsive disorder.** A mental disorder of intrusive thoughts and repetitive behaviours. NeurOne documents name it as an indication in the cited TMS literature, where TMS is FDA-cleared for it.

Forms: `OCD` · Source: [Wikipedia: Obsessive–compulsive disorder](https://en.wikipedia.org/wiki/Obsessive–compulsive_disorder)

### OCRAM

**On-chip RAM.** NXP's name for the general-purpose on-chip SRAM of i.MX processors, outside the TCMs. NeurOne's bootloader stages the application image in OCRAM.

Forms: `OCRAM` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### OHRP

**Office for Human Research Protections.** The HHS office that oversees protection of human subjects in research under the Common Rule, and that issues Federalwide Assurances. NeurOne's research plan needs an OHRP Federalwide Assurance if NeurOne acts as sponsor-investigator.

Forms: `OHRP` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Office_for_Human_Research_Protections)

### OHTTP

**Oblivious HTTP.** A protocol in which a client encrypts an HTTP request to a gateway's key and sends it through a separate relay, so that the relay sees the client's address but not the request and the gateway sees the request but not the address. Every NeurOne device call, the SHDR fleet upload included, travels as Oblivious HTTP through a relay, so NeurOne never sees the phone's IP address.

Forms: `OHTTP`, `Oblivious HTTP` · Source: RFC 9458 ([entry](#rfc-9458))

### OIDC

**OpenID Connect.** An identity layer on top of OAuth 2.0 that lets a client verify who signed in. The analytics read log signs its readers in through a Cognito user pool behind `oauth2-proxy` over OIDC.

Forms: `OIDC` · Source: [Wikipedia: OpenID](https://en.wikipedia.org/wiki/OpenID)

### on-module odometer

**On-module odometer.** The record each hex tile keeps in its own microcontroller's EEPROM of its net use totals (sessions, mate cycles, emitter-on time and the like), never a history, so the part's reading travels with the part. It is specified in `NP-MOD-ID-001` §5 (`MODID-4`) for the SW-04 tile firmware (`NP-FW-HEXTILE-001` §8).

Forms: `on-module odometer`, `On-module odometer` · Source: [NP-MOD-ID-001 §5](np_mod_id_001.md#5-on-module-odometer-modid-4)

### open item

**Open item (OI).** An unresolved question owned by one document, identified `OI-<DOC>-<NN>`, numbered append-only and never renumbered; a closed item is struck through and retained, never deleted. Every cited open item must be defined in `docs/status/pending-decisions.md` or a controlled document's open-items section (`scripts/check-open-item-refs.ts`), and a PR edits the log only through its revision fragment's `## OPEN` section.

Forms: `open item`, `Open item` · Source: [NP-CONV-001 §6](np_conv_001.md#6-identifier-families)

### OpenDAL

**Apache OpenDAL.** A Rust data-access library that offers one API over many storage services. NeurOne documents record its evaluation for the cloud-backup adapters, including whether its conditional create works on S3.

Forms: `OpenDAL` · Source: [Apache OpenDAL](https://opendal.apache.org/)

### OSV

**Open Source Vulnerabilities.** An open database of vulnerabilities in open-source packages, and OSV-Scanner, the tool that checks lock files against it. NeurOne's dependency-scan workflow runs OSV-Scanner over the Rust lock file on every change to it and weekly.

Forms: `OSV` · Source: [OSV](https://osv.dev/)

### OTA

**Over-the-air update.** Delivering a software or firmware update to a device over a data connection rather than by hand. NeurOne's OTA path installs a dual-bank hub firmware image only after its Ed25519 signature and the rollback floor are checked.

Forms: `OTA`, `over-the-air` · Source: [Wikipedia: Over-the-air update](https://en.wikipedia.org/wiki/Over-the-air_update)

### OTG

**USB On-The-Go.** A USB specification that lets one port act as either host or device. The STM32N657's high-speed USB controller is an OTG (dual-role) controller.

Forms: `OTG` · Source: [Wikipedia: USB On-The-Go](https://en.wikipedia.org/wiki/USB_On-The-Go)

### OTP

**One-time programmable (memory).** Memory or fuses that can be written once and never changed. NeurOne documents use OTP to hold the root public key and the signed tier identity written at manufacture.

Forms: `OTP`, `one-time-programmable` · Source: [Wikipedia: Programmable ROM](https://en.wikipedia.org/wiki/Programmable_ROM)

### OTPMK

**One-Time Programmable Master Key.** A device-unique key fused into the i.MX processor and readable only by its security hardware. NeurOne documents wrap stored keys under the OTPMK so they are bound to one unit.

Forms: `OTPMK` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### overmould

**Overmould.** A layer of one material moulded over a part of another, such as soft silicone over a rigid insert. NeurOne documents use silicone and LSR overmoulds on shell and mount parts.

Forms: `overmould`, `overmold` · Source: [Wikipedia: Injection moulding](https://en.wikipedia.org/wiki/Injection_moulding)

### OWASP

**Open Worldwide Application Security Project.** A non-profit that publishes open application-security standards and guides. NeurOne documents cite its API Security Top 10 and MASVS as security references for the T2 API and the apps.

Forms: `OWASP` · Source: [Wikipedia: OWASP](https://en.wikipedia.org/wiki/OWASP)

### Oz

**Oz electrode site.** The midline occipital position of the 10-20 system, over the visual cortex. NeurOne documents use it as the electrode for the photoparoxysmal detector that is to halt the visual goggles, a detector not yet built.

Forms: `Oz` · Source: [Wikipedia: 10–20 system (EEG)](https://en.wikipedia.org/wiki/10–20_system_%28EEG%29)

## P

### PAKE

**Password-authenticated key exchange.** A key exchange in which two parties who share only a low-entropy password or code agree on a strong key without exposing the password to an eavesdropper. NeurOne uses the PAKE SPAKE2 for the phone-to-phone migration link and has designed the helmet pairing on it.

Forms: `PAKE` · Source: [Wikipedia: Password-authenticated key agreement](https://en.wikipedia.org/wiki/Password-authenticated_key_agreement)

### PBKDF2

**Password-Based Key Derivation Function 2.** An older password-based key-derivation function that iterates an HMAC to slow guessing. In NeurOne documents it is only the placeholder in the retired Swift app's UHDR key manager, which Argon2id replaced.

Forms: `PBKDF2` · Source: [Wikipedia: PBKDF2](https://en.wikipedia.org/wiki/PBKDF2)

### PBM

**Photobiomodulation.** The use of low-power red and near-infrared light to change cellular function, proposed to act through mitochondrial cytochrome c oxidase. NeurOne documents use it for modalities ① (transcranial, hex-tile lattice) and ② (intranasal), and for the T2 1170 nm deep channel.

Forms: `PBM`, `photobiomodulation`, `Photobiomodulation` · Source: [Wikipedia: Low-level laser therapy](https://en.wikipedia.org/wiki/Low-level_laser_therapy)

### PBT

**Polybutylene terephthalate.** A thermoplastic polyester, usually glass-filled for dimensional stability, common in connectors. NeurOne documents consider glass-filled PBT for the socket-layer structure.

Forms: `PBT` · Source: [Wikipedia: Polybutylene terephthalate](https://en.wikipedia.org/wiki/Polybutylene_terephthalate)

### PC/ABS

**Polycarbonate / acrylonitrile butadiene styrene blend.** A tough, mouldable thermoplastic blend widely used for electronics enclosures. NeurOne documents specify PC/ABS for enclosure and mount bodies.

Forms: `PC/ABS`, `PC-ABS` · Source: [Wikipedia: Acrylonitrile butadiene styrene](https://en.wikipedia.org/wiki/Acrylonitrile_butadiene_styrene)

### PCB

**Printed circuit board.** A rigid laminated board whose copper traces connect and support electronic components. NeurOne documents speak of the hub PCB, the zone module PCB and the socket boards.

Forms: `PCB` · Source: [Wikipedia: Printed circuit board](https://en.wikipedia.org/wiki/Printed_circuit_board)

### PCN

**Product change notification.** A supplier's formal notice that a part is changing or being discontinued. NeurOne documents treat only a PCN, not a distributor's status field, as confirming that a candidate part is EOL.

Forms: `PCN` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Product_change_notification)

### PCROP

**Proprietary code readout protection.** The STM32 feature that makes a flash area execute-only. NeurOne documents record that no PCROP configuration is used, because the root key lives in OTP.

Forms: `PCROP` · Source: [STMicroelectronics RM0444 (STM32G0x1 reference manual)](https://www.st.com/resource/en/reference_manual/rm0444-stm32g0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

### PDMS

**Polydimethylsiloxane.** A transparent, flexible silicone polymer. NeurOne documents use PDMS for the optical windows and encapsulation of the hex tiles, where its thermal expansion against polyimide is a named delamination risk.

Forms: `PDMS` · Source: [Wikipedia: Polydimethylsiloxane](https://en.wikipedia.org/wiki/Polydimethylsiloxane)

### PETG

**Polyethylene terephthalate glycol-modified.** A clear, tough copolyester that is easy to thermoform and laminate. NeurOne documents use a PETG laminate to encapsulate the mu-metal shielding layer.

Forms: `PETG` · Source: [Wikipedia: Polyethylene terephthalate](https://en.wikipedia.org/wiki/Polyethylene_terephthalate)

### PGA

**Programmable-gain amplifier.** An amplifier whose gain is set digitally, usually placed in front of an ADC. NeurOne documents use it for the ADS1299 EEG input gain and the hex-tile photodiode metering path.

Forms: `PGA` · Source: [Wikipedia: Programmable-gain amplifier](https://en.wikipedia.org/wiki/Programmable-gain_amplifier)

### PHI

**Protected health information.** Individually identifiable health information held or sent by a HIPAA covered entity or business associate. NeurOne holds none for T1, and handles it for T2 clinical operations under BAAs.

Forms: `PHI`, `Protected Health Information`, `protected health information` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Protected_health_information)

### patient salt card

**Patient salt card.** A printed QR code a clinic patient who unlocks with a passphrase carries, holding the phone salts of every helmet they are enrolled on, each entry sealed under a key the helmet's serial gives, so any clinic tablet can open their profile and the clinic keeps no salt. It is UHDR and the patient's own (the user, 2026-12-20).

Forms: `patient salt card` · Source: [NP-FW-EMMC-002 §C.8.10](np_fw_emmc_002.md#c810-the-patient-salt-card-decided-2026-12-20)

### photic driving refusal

**Photic driving refusal.** The interim visual-stimulation control: until the photoparoxysmal detector is built (`OI-FWHUB-29`), the goggles refuse photic driving at 1–65 Hz outright, the 40 Hz gamma protocols included, and EMDR alternation whose flash rate across both eyes falls in that range (`REQ-FWHUB-65`). No clinician unlock exists yet.

Forms: none (no fixed phrase; link by hand) · Source: [CLAUDE.md §4.2](../CLAUDE.md#42-safety-architecture)

### photodiode

**Photodiode.** A semiconductor diode that converts incident light into a current proportional to the optical power. Each PBM hex tile carries two photodiodes (PD1 and PD2) that meter the delivered dose.

Forms: `photodiode` · Source: [Wikipedia: Photodiode](https://en.wikipedia.org/wiki/Photodiode)

### photoparoxysmal response

**Photoparoxysmal response (PPR).** An abnormal epileptiform EEG discharge provoked by flashing or patterned light, the marker of photosensitivity. NeurOne documents use it for the Oz-based detector meant to halt the goggles, and, until that detector exists, for the outright refusal of photic driving in the provoking frequency range.

Forms: `photoparoxysmal response`, `photoparoxysmal discharge`, `photoparoxysmal`, `PPR` · Source: [Wikipedia: Photosensitive epilepsy](https://en.wikipedia.org/wiki/Photosensitive_epilepsy)

### photosensitive epilepsy

**Photosensitive epilepsy.** Epilepsy in which seizures are triggered by flashing light or certain visual patterns. NeurOne documents treat it as the hazard behind the visual modality's photic refusal range and the photoparoxysmal interlock.

Forms: `photosensitive epilepsy`, `Photosensitive Epilepsy` · Source: [Wikipedia: Photosensitive epilepsy](https://en.wikipedia.org/wiki/Photosensitive_epilepsy)

### PHR

**Personal health record.** An electronic record of an individual's health information that the individual manages, shares or controls. The FTC Health Breach Notification Rule applies to NeurOne's T1 app as a vendor of PHRs.

Forms: `PHR`, `personal health record` · Source: 16 CFR 318.2 ([entry](#16-cfr-part-318))

### PII

**Personally identifiable information.** Information that can identify a person, alone or combined with other information. NeurOne documents use it for data that must never reach logs, crash reports or telemetry.

Forms: `PII` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Personal_data)

### PIPEDA

**Personal Information Protection and Electronic Documents Act.** Canada's federal private-sector privacy law. NeurOne's privacy analyses include it, with Quebec's Law 25, as the Canadian part of their jurisdiction scope.

Forms: `PIPEDA` · Source: [Office of the Privacy Commissioner of Canada](https://www.priv.gc.ca/en/privacy-topics/privacy-laws-in-canada/the-personal-information-protection-and-electronic-documents-act-pipeda/)

### PKCE

**Proof Key for Code Exchange.** An OAuth extension that binds an authorization code to a one-time secret made by the client, so that a public client with no client secret can use the code flow safely. The apps' Microsoft and Dropbox sign-ins are public clients with PKCE.

Forms: `PKCE`, `Proof Key for Code Exchange` · Source: RFC 7636 ([entry](#rfc-7636))

### planar magnetic driver

**Planar magnetic driver.** A loudspeaker driver whose thin diaphragm carries a flat conductor pattern driven between magnet arrays. NeurOne's over-ear audio uses planar magnetic drivers alongside bone conduction.

Forms: `planar magnetic driver`, `planar magnetic` · Source: [Wikipedia: Magnetostatic loudspeaker](https://en.wikipedia.org/wiki/Magnetostatic_loudspeaker)

### PLL

**Phase-locked loop.** A circuit that generates a stable clock at a multiple of a reference frequency. NeurOne documents use it for the safety MCU's system clock derived from its internal oscillator.

Forms: `PLL` · Source: [Wikipedia: Phase-locked loop](https://en.wikipedia.org/wiki/Phase-locked_loop)

### PMCF

**Post-market clinical follow-up.** The EU MDR's continuing collection of clinical data on a CE-marked device in use, to confirm its safety and performance over its lifetime. NeurOne's post-market surveillance plan names a PMCF plan as an EU duty for T2, not yet active.

Forms: `PMCF` · Source: Regulation (EU) 2017/745 Annex XIV Part B ([entry](#regulation-eu-2017745))

### POSIX

**Portable Operating System Interface.** The IEEE standard family for Unix-like operating-system interfaces and shells. In NeurOne documents it names the FreeRTOS POSIX port that runs the hub firmware in the simulator, and the shell the procedures assume.

Forms: `POSIX` · Source: [Wikipedia: POSIX](https://en.wikipedia.org/wiki/POSIX)

### PostgreSQL

**PostgreSQL.** An open-source relational database. NeurOne's SHDR fleet database and warranty registry are PostgreSQL databases, whose integrity constraints CI tests against a live server.

Forms: `PostgreSQL`, `Postgres` · Source: [Wikipedia: PostgreSQL](https://en.wikipedia.org/wiki/PostgreSQL)

### potting

**Potting.** Filling an electronic assembly with a solid compound such as silicone or epoxy for protection. NeurOne documents use silicone potting for the lens micro-LED array.

Forms: `potting` · Source: [Wikipedia: Potting (electronics)](https://en.wikipedia.org/wiki/Potting_(electronics))

### PPG

**Photoplethysmography.** Optical measurement of the changes in blood volume in tissue with each heartbeat. NeurOne documents use it for the heart-signal sensor in the auricular VNS clip, from which HRV is computed.

Forms: `PPG`, `photoplethysmography`, `Photoplethysmography` · Source: [Wikipedia: Photoplethysmogram](https://en.wikipedia.org/wiki/Photoplethysmogram)

### predictive maintenance

**Predictive maintenance.** NeurOne's planned SHDR-based prediction of part failure, in three phases by fleet size: population-average survival analysis, then a fleet-trained LSTM, then Bayesian personalisation of remaining useful life, every model version-stamped by hardware revision and deployed by OTA. Registering a helmet's warranty is the warranty owner's contract for it, paid in SHDR, and a new hardware revision falls back to Phase 1 until fleet data accumulates.

Forms: `predictive maintenance`, `Predictive maintenance` · Source: [data-architecture-detail.md §5.2](reference/data-architecture-detail.md#52-predictive-maintenance-system-shdr-based)

### presence gate

**Presence gate (UHDR).** The rule that reading UHDR on any platform the app holds it on needs the person's presence: the data key is bound to the device credential (biometric or passcode), or, on a host with none, to a passphrase the person sets, and the person is asked at cold start and after a background timeout. Only UHDR is gated (the device tier stays readable), the same gate is the login for warranty owners and users, and once it is on there is no way to turn it off.

Forms: `presence gate` · Source: [NP-APP-PRESENCE-001 §1](np_app_presence_001.md#1-the-rulings-the-principal-2026-10-21)

### Pro Entry

**Pro Entry.** The entry T2 configuration: all T1 modalities plus 21-channel qEEG, 1170 nm deep PBM, clinical tACS, the HIPAA cloud and sLORETA. Its cost figures are floors, kept only in `commercial-model.md` §2.1, and none may be quoted without first reading `NP-COST-001`.

Forms: `Pro Entry` · Source: [commercial-model.md §2.1](reference/commercial-model.md#21-configuration-cost-table--bom--cogs--gm-and-the-full-caveats)

### Pro Full

**Pro Full.** The full T2 configuration: all T2 modalities with TMS, plus the multi-patient dashboard, the scripting API, FHIR R4 and an annual service plan. Its cost figures are floors, kept only in `commercial-model.md` §2.1, and none may be quoted without first reading `NP-COST-001`.

Forms: `Pro Full` · Source: [commercial-model.md §2.1](reference/commercial-model.md#21-configuration-cost-table--bom--cogs--gm-and-the-full-caveats)

### programme gate

**Programme gate.** A named checkpoint, written `<NAME>-<n>` (`REG-1`, `EMF-1`, `MECH-2`, `THERM-1a`), that a measurement, test or design step must pass before the work resting on it is treated as final. The same `<NAME>-<n>` shape also names standing principal decisions (`CLUSTER-1`, `SMART-1`), and, like every identifier family, gate numbering is append-only and never renumbered.

Forms: none (an identifier family; each gate is linked under its own ID) · Source: [NP-CONV-001 §6](np_conv_001.md#6-identifier-families)

### Programming

**Programming (operating mode).** One event, not a state: the app uploads a session protocol, which passes through loading and verification and, once accepted, starts the session at once, since there is no separate Start command. An upload while a session holds the lease is refused.

Forms: none (the documents write the bare word "Programming", which is also ordinary English; link by hand) · Source: [NP-FW-HUB-001 §5.1a](np_fw_hub_001.md#51a-the-operating-modes-are-not-states-2026-11-30)

### PROVISIONAL, PLACEHOLDER, UNCALIBRATED, UNVALIDATED

**Unjustified-value markers.** Labels written beside a constant, limit, tolerance, threshold or assumption that has no derivation, measurement or external citation yet. A change that marks a value with one adds its row to the unjustified-choices register in the same change, `scripts/check-unjustified-register.ts` fails a marked value the register does not name, and the marker stays until the open item that tracks the value's check closes.

Forms: `PROVISIONAL`, `PLACEHOLDER`, `UNCALIBRATED`, `UNVALIDATED` · Source: [CLAUDE.md §19](../CLAUDE.md#19-unjustified-choices--the-register-is-kept-current-locked--docsstatusunjustified-choicesmd)

### PSF

**Point-spread function.** The pattern an imaging or optical system produces from a single point source; for light in tissue, the spread of a narrow beam as it scatters. NeurOne documents use it for the optical resolution floor of PBM, which bounds any claim that light targets a given brain region (NP-OPT-PSF-001).

Forms: `PSF`, `point-spread function`, `Point-Spread Function` · Source: [Wikipedia: Point spread function](https://en.wikipedia.org/wiki/Point_spread_function)

### PSQI

**Pittsburgh Sleep Quality Index.** A self-rated questionnaire that scores sleep quality over the previous month. NeurOne documents cite it as an outcome measure in the insomnia trials they review.

Forms: `PSQI` · Source: [Wikipedia: Pittsburgh Sleep Quality Index](https://en.wikipedia.org/wiki/Pittsburgh_Sleep_Quality_Index)

### PSUR

**Periodic safety update report.** The EU MDR report in which a manufacturer of a Class IIa or higher device summarises its post-market surveillance data and conclusions at set intervals. NeurOne documents list it among the EU post-market duties for T2.

Forms: `PSUR` · Source: Regulation (EU) 2017/745 Art. 86 ([entry](#regulation-eu-2017745))

### PTC

**Positive temperature coefficient (thermistor or resettable fuse).** A device whose resistance rises sharply above a trip temperature, so it limits current when it overheats. NeurOne documents use a PTC thermal fuse on the zone module PCB as the hardware backstop below the firmware's thermal throttle and cutoff.

Forms: `PTC` · Source: [Wikipedia: Thermistor](https://en.wikipedia.org/wiki/Thermistor)

### PTFE

**Polytetrafluoroethylene.** A low-friction, chemically inert fluoropolymer. NeurOne documents use it to line the Boa cable channel and arch of the fit system.

Forms: `PTFE` · Source: [Wikipedia: Polytetrafluoroethylene](https://en.wikipedia.org/wiki/Polytetrafluoroethylene)

### PTSD

**Post-traumatic stress disorder.** A mental disorder that can follow a traumatic event, with intrusive memories, avoidance and hyperarousal. NeurOne documents name it as an indication in the cited PBM, VNS and stimulation literature.

Forms: `PTSD` · Source: [Wikipedia: Post-traumatic stress disorder](https://en.wikipedia.org/wiki/Post-traumatic_stress_disorder)

### pull request

**Pull request (PR).** A request on GitHub to merge one branch into another, with its review and checks. Every NeurOne change lands by pull request, and a PR writes a revision fragment rather than setting revision numbers by hand.

Forms: `pull request` · Source: [GitHub Docs: Pull requests](https://docs.github.com/en/pull-requests/reference/pull-requests)

### PWM

**Pulse-width modulation.** Control of average power by switching a signal on and off and varying the on fraction of each period. NeurOne's hex-tile MCUs drive the LED current by PWM.

Forms: `PWM` · Source: [Wikipedia: Pulse-width modulation](https://en.wikipedia.org/wiki/Pulse-width_modulation)

## Q

### qEEG

**Quantitative electroencephalography.** Numerical analysis of EEG, such as spectral power, connectivity and comparison with normative databases. NeurOne documents use it for the T2 21-channel wet-gel EEG array and the analyses run on it.

Forms: `qEEG`, `quantitative EEG`, `Quantitative EEG` · Source: [Wikipedia: Quantitative electroencephalography](https://en.wikipedia.org/wiki/Quantitative_electroencephalography)

### QMS

**Quality management system.** The documented processes and records by which a manufacturer controls design, production and post-market activities. NeurOne's QMS is built to ISO 13485 and documented in `NP-QMS-001` and its procedures (`NP-QMS-*`).

Forms: `QMS`, `Quality Management System` · Source: ISO 13485:2016 ([entry](#iso-13485))

### QMSR

**Quality Management System Regulation.** The FDA's device quality rule at 21 CFR Part 820, in effect since 2026-02-02, which replaced the Quality System Regulation (QSR) and incorporates ISO 13485:2016 by reference. NeurOne documents apply it to T2 in the US.

Forms: `QMSR`, `Quality Management System Regulation` · Source: 21 CFR Part 820 ([entry](#21-cfr-part-820))

### QR code

**QR code.** A two-dimensional matrix barcode that a camera can read. The apps show a creator's public key as a QR code, which another person's app reads with the camera.

Forms: `QR code` · Source: ISO/IEC 18004 ([entry](#isoiec-18004))

## R

### R-R interval

**R-R interval.** The time between successive R peaks of the heartbeat, the basic quantity from which heart rate and HRV are computed. NeurOne documents use it for the beat-to-beat series that the cervical VNS interlock times from R-peak pulses and that the HRV firmware analyses.

Forms: `R-R interval`, `RR interval` · Source: [Wikipedia: Heart rate](https://en.wikipedia.org/wiki/Heart_rate)

### RCT

**Randomised controlled trial.** A study that assigns participants at random to an intervention or a control, the strongest design for testing whether an intervention works. NeurOne's evidence reviews grade modality and protocol claims by the RCTs behind them.

Forms: `RCT` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Randomized_controlled_trial)

### RDP

**Readout protection.** The STM32 option-byte level that blocks debugger access to flash. NeurOne documents plan the safety MCU's RDP level for production.

Forms: `RDP`, `readout protection` · Source: [STMicroelectronics RM0444 (STM32G0x1 reference manual)](https://www.st.com/resource/en/reference_manual/rm0444-stm32g0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

### REB

**Research Ethics Board.** The Canadian equivalent of an IRB, reviewing research with human subjects under the Tri-Council Policy Statement. NeurOne's research protocol is written to serve both an IRB and a Canadian REB.

Forms: `REB`, `Research Ethics Board` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Institutional_review_board)

### REG-1

**REG-1.** The programme gate that confirms the socket lattice registers to the 10-20 electrode positions within tolerance without breaking the coverage and bezel budget; since `ZONE-1` its scope is the lattice row boundaries only. Together with `ACT-1` it must confirm the lattice before the v1 socket map is treated as final, so figures resting on the socket count, the cost model among them, are PROVISIONAL until both pass.

Forms: `REG-1` · Source: [NP-HEX-ZM-001 §7](np_hex_zm_001.md#7-open-items--gates)

### reminder engine

**Reminder engine.** The rules for maintenance reminders: a safety-critical reminder cannot be dismissed and blocks session start, a performance-critical one may be snoozed at most three times, and a comfort or longevity one at most five. Every reminder is measurement-triggered, never calendar-triggered, and shows the measured data that triggered it with a one-tap order link.

Forms: `reminder engine`, `Reminder engine` · Source: [data-architecture-detail.md §5.2](reference/data-architecture-detail.md#52-predictive-maintenance-system-shdr-based)

### REQ ID

**Requirement ID.** A binding requirement, identified `REQ-<AREA>-<NN>` (`REQ-UPG-01`), whose lettered parts are cited as `REQ-X-NN#a`. A requirement must be required: its row says what fails if it is not met and where that traces (`CLAUDE.md` §18), and every test names the requirement part it verifies with `@verifies`.

Forms: none (an identifier family; each requirement is cited by its own ID) · Source: [NP-CONV-001 §7.1](np_conv_001.md#71-a-requirement-must-be-required-binding-added-at-rev-7)

### research suggestion portal

**Research suggestion portal.** The consent-layer L4 portal with three functions: a patient research agenda (ideas and votes), a pre-identified subject pool that shows researchers only the count of willing participants per suggestion, and crowdfunding pledges that are intent, not charges. NeurOne publishes each research request to every subscribed device and filters nothing; each device matches the request against its users' consents, on the device only (`ConsentEngine.admit()`).

Forms: `research suggestion portal`, `suggestion portal` · Source: [consent-engine.md §6.3](reference/consent-engine.md#63-research-suggestion-portal-three-functions)

### resonance breathing

**Resonance-frequency breathing.** Slow paced breathing at the rate, typically about six breaths a minute, at which a person's heart rate oscillation is largest. NeurOne documents use it for the HRV biofeedback breathing pacer, which sweeps to find each person's rate and keeps that rate as UHDR.

Forms: `resonance breathing`, `Resonance breathing`, `resonance-frequency breathing`, `Resonance frequency breathing` · Source: [NP-FW-HRV-001 §7](np_fw_hrv_001.md#7-breathing-pacer--resonance-frequency-sweep)

### retained store

**Retained store.** The one store on the helmet that a factory reset leaves alone and firmware can still write. It holds only the records named in its list, none of them about a person.

Forms: `retained store`, `Retained store` · Source: [NP-FW-NVRAM-001 §3.6](np_fw_nvram_001.md)

### revision fragment

**Revision fragment.** The file `docs/revisions/pending/<slug>.md` that a PR adds instead of writing any revision number: one `## <serial>` section per controlled document it changes, a `## DHF` section, and, where needed, `## LOG`, `## CLAUDE.md`, `## OPEN` and `## INPUT` sections. When the PR merges, the revision numbers, history rows, DHF `Rev` cells, the decision-log entry and the `CLAUDE.md` revision are assigned from it.

Forms: `revision fragment` · Source: [docs/revisions/README.md](revisions/README.md#mode-assign-at-merge)

### RF

**Radio frequency.** Electromagnetic frequencies from about 9 kHz to 300 GHz, used by radios and emitted by electronics. NeurOne documents use it for the band the shell's conductive layers attenuate and for the radio links kept in the control hub so that the scalp sees no RF.

Forms: none (`RF` also means resonance frequency in NP-FW-HRV-001 and NP-SIM-FW-001) · Source: [Wikipedia: Radio frequency](https://en.wikipedia.org/wiki/Radio_frequency)

### RH

**Relative humidity.** The water vapour in air as a percentage of the maximum it can hold at that temperature. NeurOne documents use it for environmental test conditions and condensation analysis.

Forms: `RH`, `relative humidity` · Source: [Wikipedia: Humidity](https://en.wikipedia.org/wiki/Humidity)

### RISK ID

**Risk ID.** The identifier of a hazard in NeurOne's ISO 14971 risk file: `RISK-01` to `RISK-26` from the original register, a sequence closed at 26, and artifact-prefixed IDs (`RISK-HEX-nn`, `RISK-SHELL-nn`, `RISK-HUB-nn`) for hazards raised after the 2026-08-11 re-baseline. The risk file of record is `NP-RISK-002` (index and disposition) with `NP-RISK-003` and `NP-RISK-004`, and no retired number is reused.

Forms: none (an identifier family; each risk is cited by its own ID) · Source: [NP-RM-001 §8.1](np_rm_001.md#81-baseline-risk-register)

### RMSSD

**Root mean square of successive differences.** A time-domain HRV measure: the root mean square of the differences between successive R-R intervals, reflecting vagal activity. NeurOne documents use it as one of the HRV statistics the HRV firmware computes.

Forms: `RMSSD` · Source: [Wikipedia: Heart rate variability](https://en.wikipedia.org/wiki/Heart_rate_variability)

### RoHS

**Restriction of Hazardous Substances Directive (2011/65/EU).** The EU directive that limits lead, mercury, cadmium and other substances in electrical and electronic equipment. NeurOne part requirements list RoHS compliance with each component, and documents name it among the EU product laws that may apply to T1.

Forms: `RoHS` · Source: [Wikipedia](https://en.wikipedia.org/wiki/RoHS)

### RPM

**Revolutions per minute.** The unit of rotational speed. NeurOne documents use it for the cooling fan speed logged in SHDR.

Forms: `RPM` · Source: [Wikipedia: Revolutions per minute](https://en.wikipedia.org/wiki/Revolutions_per_minute)

### RPMB

**Replay Protected Memory Block.** An eMMC partition whose writes are authenticated with a shared key and a write counter, so stale data cannot be replayed. NeurOne documents use it for records that must resist rollback, bound to a per-helmet RPMB key.

Forms: `RPMB`, `Replay Protected Memory Block` · Source: [Wikipedia: Replay Protected Memory Block](https://en.wikipedia.org/wiki/Replay_Protected_Memory_Block)

### RSA

**RSA (Rivest–Shamir–Adleman).** The public-key cryptosystem used for encryption and digital signatures. NeurOne documents meet it only in third-party interfaces, such as Oracle Cloud's RSA-SHA256 request signatures, and in a considered RSA blind-signature token issuer.

Forms: none (`RSA` also means respiratory sinus arrhythmia in the HRV documents) · Source: [Wikipedia: RSA cryptosystem](https://en.wikipedia.org/wiki/RSA_cryptosystem)

### RTC

**Real-time clock.** A circuit that keeps calendar time, normally with a battery so it runs when the device is off. The helmet has no RTC backup, so it does not know wall-clock time after power loss.

Forms: `RTC`, `real-time clock` · Source: [Wikipedia: Real-time clock](https://en.wikipedia.org/wiki/Real-time_clock)

### rTMS

**Repetitive transcranial magnetic stimulation.** TMS delivered as trains of pulses at a set frequency to raise or lower cortical excitability over time. NeurOne documents use it as one of the T2 TMS protocol forms, alongside theta-burst stimulation.

Forms: `rTMS`, `repetitive TMS` · Source: [Wikipedia: Transcranial magnetic stimulation](https://en.wikipedia.org/wiki/Transcranial_magnetic_stimulation)

### RTOS

**Real-time operating system.** An operating system that schedules tasks to meet timing deadlines. NeurOne's main processor runs FreeRTOS, while the safety MCU is bare-metal with no RTOS.

Forms: `RTOS` · Source: [Wikipedia: Real-time operating system](https://en.wikipedia.org/wiki/Real-time_operating_system)

### Rust

**Rust.** A systems programming language that gives memory safety without a garbage collector. CLAUDE.md §22 requires real-time and cryptographic code to be written once in Rust, in `common/npps-core`, and reached from every platform.

Forms: `Rust` · Source: [Wikipedia: Rust (programming language)](https://en.wikipedia.org/wiki/Rust_(programming_language))

## S

### S1, S2

**S1, S2 (research consent screens).** The two onboarding screens that carry the four consent layers: S1 carries L4 and L1 ("what you get back"), S2 carries L2 and L3 ("what you share"). Layers are not screens, and S2 shares a screen but not a control between L2 and L3.

Forms: none (S1 to S3 also name the snap-on shades; link by hand) · Source: [CLAUDE.md §6.2](../CLAUDE.md#62-a-priori-research-consent-4-layers-2-onboarding-screens)

### SAB

**Scientific Advisory Board.** NeurOne's planned board of outside scientists, not yet formed, that will own scientific decisions such as the NIR wavelength choice. Open items name the SAB as a decision owner, and some name candidate members.

Forms: `SAB`, `Scientific Advisory Board` · Source: NeurOne (defined here)

### safety MCU

**Safety MCU.** The STM32G071 bare-metal microcontroller that physically owns every stimulation enable line and runs SW-01, IEC 62304 Class C, so an app crash cannot cause unsafe stimulation. It cuts all stimulation within 50 ms if the main processor's 200 ms SPI heartbeat lapses for 1.5 s, enforces the charge ceilings in hardware, and no app-side path may bypass it.

Forms: `safety MCU`, `Safety MCU` · Source: [CLAUDE.md §4.2](../CLAUDE.md#42-safety-architecture)

### SBIR

**Small Business Innovation Research.** A US federal programme that funds research and development at small businesses through agency grants. NeurOne documents name SBIR grants as a possible funding route, and draw market figures from SBIR material.

Forms: `SBIR` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Small_Business_Innovation_Research)

### SBOM

**Software bill of materials.** A machine-readable inventory of the components, versions and licences that make up a piece of software. NeurOne plans an SBOM (NP-SBOM-001) for the FDA cybersecurity content of the T2 510(k) submission.

Forms: `SBOM`, `Software Bill of Materials` · Source: [CISA: Software Bill of Materials](https://www.cisa.gov/topics/information-communications-technology-supply-chain-security/sbom)

### SDK

**Software development kit.** A packaged set of libraries, tools and documentation for building software on a platform or service. In NeurOne documents it names platform kits (the Android SDK, NXP's MCUXpresso SDK) and third-party client libraries such as the analytics SDK.

Forms: `SDK` · Source: [Wikipedia: Software development kit](https://en.wikipedia.org/wiki/Software_development_kit)

### SDMMC

**Secure Digital and MultiMediaCard interface.** The STM32 peripheral that drives SD cards and eMMC devices. On the STM32N657 it carries NeurOne's eMMC.

Forms: `SDMMC` · Source: ST RM0486 (STM32N6 reference manual), p. 1373

### SDRAM

**Synchronous dynamic random-access memory.** Clocked DRAM used as large external working memory. NeurOne documents record that the device has no external SDRAM and runs from on-chip RAM.

Forms: `SDRAM` · Source: [Wikipedia: Synchronous dynamic random-access memory](https://en.wikipedia.org/wiki/Synchronous_dynamic_random-access_memory)

### SeaweedFS

**SeaweedFS.** An open-source distributed file and object store. It appears in NeurOne documents as a component of the self-hosted PostHog analytics stack.

Forms: `SeaweedFS` · Source: [SeaweedFS](https://github.com/seaweedfs/seaweedfs)

### section reference (§N)

**Section reference.** The citation form `§N`, written with no space between the section sign and the number (`§7.2`), with a cross-document reference naming the document first (`NP-HW-HUB-001` §7.4). `scripts/check-section-refs.ts` checks the form in CI and that every reference resolves to a section that exists.

Forms: none (a notation, not a word; link by hand) · Source: [NP-CONV-001 §5](np_conv_001.md#5-section-references)

### SELV

**Safety extra-low voltage.** An electrical circuit whose voltage stays below the extra-low-voltage limit and is separated from mains so that a single fault cannot raise it. NeurOne keeps the helmet and hub on SELV DC behind a certified external charger, which is why a mains-derived inlet is refused.

Forms: `SELV` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Extra-low_voltage)

### SEMC

**Smart External Memory Controller.** The i.MX RT controller for external SDRAM, NOR and NAND memory. NeurOne documents leave it unconfigured, because the device has no external SDRAM.

Forms: `SEMC` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### semi-dry electrode

**Semi-dry electrode.** An EEG electrode that releases a small amount of electrolyte, here through a hydrogel tip, so that it needs no gel application but contacts the skin better than a dry electrode. NeurOne documents use it for the T1 8-channel EEG array, as opposed to the T2 wet-gel array.

Forms: `semi-dry electrode`, `semi-dry`, `Semi-dry` · Source: [modality-stack.md, T1 — 8 modalities](reference/modality-stack.md#t1--8-modalities)

### session protocol

**Session protocol.** The instructions a session runs: written in NPPS, compiled to a binary session descriptor and signed by the app, and verified by the hub before it runs, the headset rejecting an unsigned or corrupted protocol. An accepted upload starts the session at once, and `CLAUDE.md` §23 requires every transfer of a protocol to be both signed and encrypted.

Forms: `session protocol`, `session descriptor` · Source: [NP-FW-HUB-001 §4](np_fw_hub_001.md#4-session-descriptor-wire-format)

### session runner

**Session runner.** The hub firmware's session state machine: `IDLE` → `LOADING` → `VERIFYING` → `RUNNING` → `STOPPING` → `COMPLETE` or `FAULT`, plus `PAUSED`. It is the hub's only state machine; whether a device is connected is tracked separately, so the four operating-mode names label overlapping parts of the picture rather than states.

Forms: `session runner` · Source: [NP-FW-HUB-001 §5](np_fw_hub_001.md#5-session-runner)

### SHA-256

**SHA-256.** The 256-bit member of the SHA-2 family of cryptographic hash functions. NeurOne uses it for digests and identifiers (export receipts, key IDs, vendored-file provenance, firmware image hashes) and inside HMAC and HKDF.

Forms: `SHA-256` · Source: FIPS 180-4 §6.2 ([entry](#fips-180-4))

### shade system

**Snap-on shade system.** The interchangeable shades of the visual-stimulation goggles: S1 opaque (in the box), S2 polarising, and S3 the prescription clip, which by decision is the only path for users who need corrective lenses. The shades mount outboard of the 940 nm eye-open sensor, so safety is not shade-dependent, and the goggles are not designed to be worn over the user's own glasses.

Forms: `shade system`, `snap-on shade` · Source: [modality-stack.md, T1 item 8](reference/modality-stack.md#t1--8-modalities)

### SHDR

**System Health Data Record.** The record of the device's condition with nothing that reveals user biology, owned by NeurOne and linked only to the device ID and the opaque warranty token, never to user identity; its consent subject is the warranty owner, who is not assumed to be the wearer. It is uploaded to the fleet database with the warranty owner's consent, per helmet, and feeds predictive maintenance; registering a warranty is the owner's contract whose price is the SHDR.

Forms: `SHDR`, `System Health Data Record` · Source: [CLAUDE.md §5.1](../CLAUDE.md#51-definitions)

### shielding effectiveness

**Shielding effectiveness.** The ratio, in decibels, of field strength without a shield to field strength with it. NeurOne documents use it for the attenuation each shielding layer must provide.

Forms: `shielding effectiveness` · Source: [Wikipedia: Electromagnetic shielding](https://en.wikipedia.org/wiki/Electromagnetic_shielding)

### Shore hardness

**Shore durometer hardness.** A scale of the indentation hardness of elastomers and plastics, in families such as Shore A and Shore 00. NeurOne documents use it to specify silicone pads, gaskets and guards.

Forms: `Shore`, `durometer` · Source: [Wikipedia: Shore durometer](https://en.wikipedia.org/wiki/Shore_durometer)

### SimpleBLE

**SimpleBLE.** A cross-platform C++ Bluetooth LE library. NeurOne considered it for the desktop app and chose btleplug instead, in part because of SimpleBLE's Business Source License.

Forms: `SimpleBLE` · Source: [SimpleBLE](https://github.com/simpleble/simpleble)

### SiO₂

**Silicon dioxide.** An insulating, transparent oxide used as a thin-film interlayer and coating. NeurOne documents use a SiO₂ interlayer to mitigate the thermal-expansion mismatch between the hex tile's PDMS and polyimide layers.

Forms: `SiO₂` · Source: [Wikipedia: Silicon dioxide](https://en.wikipedia.org/wiki/Silicon_dioxide)

### SKU

**Stock keeping unit.** A distinct item a business stocks and sells, identified by its own code. NeurOne documents use it for each distinct product or board variant, as in "one adult SKU", the single adult helmet size.

Forms: `SKU` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Stock_keeping_unit)

### sLORETA

**Standardized low-resolution brain electromagnetic tomography.** A method that estimates the cortical sources of scalp EEG on a three-dimensional brain grid. NeurOne documents use it to choose the targets of T2 HD-tDCS from the 21-channel qEEG.

Forms: `sLORETA`, `Standardized Low Resolution Brain Electromagnetic Tomography` · Source: [KEY Institute, University of Zurich: LORETA, sLORETA, eLORETA](https://www.keyinst.uzh.ch/loreta.htm)

### smart module

**Smart zone module (tile type T1-C).** The 1064 nm smart PBM tile, whose on-module driver runs three independent emitter channels (660, 808 and 1064 nm), with InGaAs photodiodes for dose metering. It is the T1 accessory upgrade for deeper PBM (on hold since 2026-12-30: reserved, not offered for now), and the `SMART-1` decision requires every socket to be I2C- and TIA-capable so that any socket can take one (the hub-side fan-out is not yet built).

Forms: `smart module`, `smart zone module`, `smart-module` · Source: [modality-stack.md, T1 item 1](reference/modality-stack.md#t1--8-modalities)

### SMBus

**System Management Bus.** A stricter variant of I2C with defined timeouts, an alert line and address resolution. NeurOne documents cite SMBus practice as precedent for discovering and addressing modules on the socket bus.

Forms: `SMBus` · Source: [Wikipedia: System Management Bus](https://en.wikipedia.org/wiki/System_Management_Bus)

### SMD

**Surface-mount device.** A component soldered directly onto the surface of a board rather than through holes. NeurOne documents use it for the package of the PBM emitters and photodiodes.

Forms: `SMD` · Source: [Wikipedia: Surface-mount technology](https://en.wikipedia.org/wiki/Surface-mount_technology)

### SNOMED CT

**SNOMED Clinical Terms.** The international clinical terminology of coded concepts for diagnoses, procedures and findings. NeurOne's FHIR profile codes a session Procedure as SNOMED CT 229070002 (Biofeedback therapy), pending review.

Forms: `SNOMED CT` · Source: [Wikipedia: SNOMED CT](https://en.wikipedia.org/wiki/SNOMED_CT)

### SNR

**Signal-to-noise ratio.** The ratio of the power of a wanted signal to the power of the background noise. NeurOne documents use it for EEG, fNIRS and source-localisation quality and for the effect of interference on recordings.

Forms: `SNR`, `signal-to-noise ratio` · Source: [Wikipedia: Signal-to-noise ratio](https://en.wikipedia.org/wiki/Signal-to-noise_ratio)

### SNS

**Amazon Simple Notification Service.** AWS's publish-subscribe messaging service, which can deliver messages by email. The analytics read log sends its alerts by email to role addresses through three Amazon SNS topics.

Forms: `SNS`, `Amazon SNS` · Source: [Wikipedia: Amazon Simple Notification Service](https://en.wikipedia.org/wiki/Amazon_Simple_Notification_Service)

### SNVS

**Secure Non-Volatile Storage.** The i.MX RT always-on block holding the real-time counter, tamper logic, general-purpose registers and the OTPMK path. NeurOne documents note that its RTC has no battery backup on this device.

Forms: `SNVS` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### software safety class

**Software safety class (Class A, B or C).** The class IEC 62304 assigns to a software system by the severity of harm its failure could contribute to (A: no injury; B: non-serious injury; C: death or serious injury), which sets the rigour of its life-cycle activities. NeurOne's safety MCU firmware is Class C and the main processor firmware Class B; the companion app's class is open (`OI-SW03-01`).

Forms: `software safety class`, `software safety classification` · Source: IEC 62304:2006+A1:2015 §4.3 ([entry](#iec-62304))

### SOUP

**Software of unknown provenance.** Software already developed and generally available that was not developed for the medical device, or whose development records are not available, and which is incorporated into it. NeurOne assesses each SOUP item in its own document (`NP-SOUP-*`, for example `NP-SOUP-LFS-001` for LittleFS).

Forms: `SOUP`, `Software of Unknown Provenance` · Source: IEC 62304:2006+A1:2015 §3.29 ([entry](#iec-62304))

### SPAKE2

**SPAKE2.** A symmetric PAKE, in which both sides hold the same password, so a stored copy is a password equivalent. NeurOne's phone-to-phone migration link runs SPAKE2 over the 8-digit code, and the helmet pairing design runs it over the printed label code, with SPAKE2+ as the upgrade path.

Forms: `SPAKE2` · Source: RFC 9382 ([entry](#rfc-9382))

### SPDT

**Single-pole double-throw.** A switch that connects one common terminal to either of two others. NeurOne documents use SPDT analogue switches to change the photodiode amplifier's gain.

Forms: `SPDT`, `single-pole double-throw` · Source: [Wikipedia: Switch](https://en.wikipedia.org/wiki/Switch)

### SPDX

**Software Package Data Exchange.** The Linux Foundation's standard for software bills of materials, including its short licence identifiers such as `MIT` or `BSD-3-Clause`. NeurOne's SOUP records read each library's licence from its SPDX identifier where the files carry one.

Forms: `SPDX` · Source: [SPDX](https://spdx.dev/)

### SPI

**Serial Peripheral Interface.** A synchronous, full-duplex serial bus with a clock, two data lines and a chip select per device. NeurOne uses SPI for the main processor's heartbeat to the safety MCU and to read the EEG front end.

Forms: `SPI`, `Serial Peripheral Interface` · Source: [Wikipedia: Serial Peripheral Interface](https://en.wikipedia.org/wiki/Serial_Peripheral_Interface)

### SPKI

**Subject Public Key Info.** The X.509 certificate field that holds the public key and its algorithm; its hash is the usual target of public-key pinning. NeurOne pins the SHDR fleet endpoint and the firmware host by SPKI hash.

Forms: `SPKI`, `SubjectPublicKeyInfo` · Source: [RFC 5280 §4.1.2.7](https://www.rfc-editor.org/info/rfc5280/)

### SQL

**Structured Query Language.** The standard language for defining and querying relational databases. NeurOne documents use it for the fleet and warranty database schemas and the analytics grants and views.

Forms: `SQL` · Source: [Wikipedia: SQL](https://en.wikipedia.org/wiki/SQL)

### SRAM

**Static random-access memory.** Fast volatile memory that holds data without refresh while powered. NeurOne documents use it for the on-chip RAM of the main processor and of the safety MCU, whose SRAM size is why the STM32G031 was rejected.

Forms: `SRAM` · Source: [Wikipedia: Static random-access memory](https://en.wikipedia.org/wiki/Static_random-access_memory)

### SRK

**Super Root Key.** The HAB signing root whose hash is fused into the i.MX processor. NeurOne documents leave open who generates and holds the SRK table.

Forms: `SRK` · Source: [NXP i.MX RT1060 product page](https://www.nxp.com/products/i.MX-RT1060)

### stealth mode

**Stealth mode.** The app-controlled setting that suppresses the helmet's status indicators (the power and in-use LEDs). Safety faults always fire, and the IRLT triple-pulse pattern is a safety indicator that stealth mode cannot suppress.

Forms: `stealth mode`, `Stealth mode` · Source: [hardware-detail.md §4.7](reference/hardware-detail.md#47-status-indicators)

### STM32G071

**STMicroelectronics STM32G071.** An Arm Cortex-M0+ microcontroller of ST's STM32G0 family. It is NeurOne's safety MCU, chosen over the STM32G031 for its larger SRAM.

Forms: `STM32G071`, `STM32` · Source: [STMicroelectronics STM32G071x8/xB datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf)

### STM32N657

**STMicroelectronics STM32N657.** An Arm Cortex-M55 microcontroller of ST's STM32N6 series, rated to 800 MHz and run at 600 MHz. It is NeurOne's main processor (the principal, 2026-12-22), replacing the i.MX RT1062, and its derived hardware unique key (DHUK) is the root of the RPMB key under `OI-PRIV-32`.

Forms: `STM32N657` · Source: [STMicroelectronics STM32N6 series](https://www.st.com/en/microcontrollers-microprocessors/stm32n6-series.html)

### sTMS

**Single-pulse transcranial magnetic stimulation.** TMS given as isolated pulses, as in handheld devices for acute migraine. NeurOne documents mention it only in the protocol tables, as a therapy outside the T2 coil's targets.

Forms: `sTMS` · Source: [Wikipedia: Transcranial magnetic stimulation](https://en.wikipedia.org/wiki/Transcranial_magnetic_stimulation)

### study descriptor

**Study descriptor.** The signed description of an approved study that NeurOne publishes to devices: the study ID, the requested UHDR elements, k ≥ 10, a date-rounding interval of at least one week and an expiry day. The device verifies the signature and re-checks the floors and the user's consents before showing anything; suppression is the device's own rule, never a descriptor field, and the only shipped `StudyDescriptorVerifier` refuses everything (`OI-CONSENT-07`).

Forms: `study descriptor` · Source: [data-architecture-detail.md §5.3](reference/data-architecture-detail.md#53-research-data-anonymization-architecture-locked)

### supercapacitor

**Supercapacitor.** A very-high-capacitance electrochemical capacitor that stores and releases charge quickly. NeurOne's hub uses one to absorb the LED duty-cycle current transients.

Forms: `supercapacitor`, `supercap` · Source: [Wikipedia: Supercapacitor](https://en.wikipedia.org/wiki/Supercapacitor)

### supervisory authority

**Supervisory authority (data protection authority).** An independent public authority that a member state sets up to enforce the GDPR. NeurOne's breach procedures notify the lead supervisory authority, or each affected member state's authority while NeurOne has no EU establishment.

Forms: `supervisory authority` · Source: GDPR Art. 4(21), Art. 51 ([entry](#gdpr))

### SW-01, SW-02, SW-03, SW-04

**NeurOne software items.** The four IEC 62304 software items: SW-01 the safety MCU firmware (Class C), SW-02 the main processor firmware (Class B), SW-03 the companion apps (Class B) and SW-04 the hex-tile on-module firmware (Class B, not yet written). SW-03 signs session protocols and SW-01 and SW-02 reject unsigned ones, and SW-01's independent ownership of every stimulation enable line is what lets SW-02 be Class B.

Forms: `SW-01`, `SW-02`, `SW-03`, `SW-04` · Source: [NP-SW-001 §3](np_sw_001.md#3-software-safety-classification)

### SWD

**Serial Wire Debug.** Arm's two-wire debug and programming interface, an alternative to JTAG. NeurOne documents require the debug ports to be locked in production.

Forms: `SWD` · Source: [Wikipedia: JTAG](https://en.wikipedia.org/wiki/JTAG)

### SwiftPM

**Swift Package Manager.** The package manager for Swift code. NeurOne documents record the PostHog analytics package as a SwiftPM dependency, which the dependency scan does not read.

Forms: `SwiftPM` · Source: [Swift.org: Package Manager](https://www.swift.org/documentation/package-manager/)

### SwiftUI

**SwiftUI.** Apple's declarative user-interface framework for its platforms. NeurOne's original iOS app was written in SwiftUI and was deleted in favour of the shared app (`OI-UI-KMP-05`).

Forms: `SwiftUI` · Source: [Wikipedia: SwiftUI](https://en.wikipedia.org/wiki/SwiftUI)

### SYSCLK

**System clock.** The STM32 clock that drives the processor core and buses. NeurOne documents analyse a SYSCLK slowdown of the safety MCU as a failure mode.

Forms: `SYSCLK` · Source: [STMicroelectronics RM0444 (STM32G0x1 reference manual)](https://www.st.com/resource/en/reference_manual/rm0444-stm32g0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)

## T

### T1

**Tier 1 (NeurOne Home).** The consumer tier: FDA-exempt wellness in the US, with eight modalities, while its device status for the EU/EEA, UK and Canada is open (`OI-REGSTRAT-02`). A T1 unit never enables a T2 modality or unlocks a T2 feature whatever is attached (`REQ-UPG-01`), and T1 → T2 is a new unit, never a conversion.

Forms: `T1`, `NeurOne Home` · Source: [CLAUDE.md §1](../CLAUDE.md#1-product-overview)

### T1-A, T1-B, T1-C, T2-D

**Hex-tile types.** The four tile types, which share one size and one mould and differ only by element population: T1-A base PBM, T1-B the EEG and electrode tile (two Ag/AgCl electrodes with reduced PBM), T1-C the 1064 nm smart PBM tile (reserved, on hold since 2026-12-30), and T2-D the T2 tile for 1170 nm deep PBM (retired in place on 2026-12-30: a separate applicator delivers it). Every T1 type must run on a T2 socket, and a T2-D tile in a T1 unit's socket must be refused (`REQ-UPG-01`).

Forms: `T1-A`, `T1-B`, `T1-C`, `T2-D` · Source: [NP-HEX-ZM-001 §4a](np_hex_zm_001.md#4a-module-type-taxonomy)

### T2

**Tier 2 (NeurOne Pro).** The clinical tier, an FDA 510(k) target with 11 modalities, whose EU/EEA, UK and Canada routes are open (`OI-REGSTRAT-01`). Modules a purchaser bought for T1 carry over to their T2 (`REQ-UPG-03`), and the safety MCU withholds the T2 lines unless the signed tier identity says T2, which is not in force until `OI-UPG-08`.

Forms: `T2`, `NeurOne Pro` · Source: [CLAUDE.md §1](../CLAUDE.md#1-product-overview)

### tACS

**Transcranial alternating current stimulation.** Weak sinusoidal current passed through scalp electrodes to influence brain rhythms at the stimulation frequency. NeurOne documents use it for T1 modality ④ (consumer name Brainwave Entrainment Stimulation, BES) and for T2 clinical tACS.

Forms: `tACS`, `transcranial alternating current stimulation`, `Transcranial Alternating Current Stimulation`, `Transcranial alternating current stimulation` · Source: [Wikipedia: Non-invasive brain stimulation](https://en.wikipedia.org/wiki/Non-invasive_brain_stimulation)

### TAM

**Total addressable market.** The total revenue opportunity if a product reached every potential buyer in its market. NeurOne's market sizing separates a primary TAM (device sales by use case) from a speculative secondary TAM that depends on restorative clinical outcomes.

Forms: `TAM` · Source: [Wikipedia](https://en.wikipedia.org/wiki/Total_addressable_market)

### taVNS

**Transcutaneous auricular vagus nerve stimulation.** Stimulation of the auricular branch of the vagus nerve through skin electrodes on the outer ear. NeurOne documents use it for the T1 auricular VNS clip of modality ⑥, gated by contact impedance on the safety MCU.

Forms: `taVNS`, `auricular VNS` · Source: [Wikipedia: Vagus nerve stimulation](https://en.wikipedia.org/wiki/Vagus_nerve_stimulation)

### TBI

**Traumatic brain injury.** Injury to the brain caused by an external force. NeurOne documents name it as an indication in the cited PBM literature and in its protocol library.

Forms: `TBI`, `traumatic brain injury` · Source: [Wikipedia: Traumatic brain injury](https://en.wikipedia.org/wiki/Traumatic_brain_injury)

### TBS

**Theta-burst stimulation.** A TMS pattern of bursts of high-frequency pulses repeated at theta rate (about 5 Hz), intermittent (iTBS) to excite or continuous to inhibit. NeurOne documents use it, with rTMS, as one of the two T2 TMS protocol forms.

Forms: `TBS`, `theta-burst stimulation`, `theta burst`, `Theta Burst Stimulation` · Source: [Wikipedia: Transcranial magnetic stimulation](https://en.wikipedia.org/wiki/Transcranial_magnetic_stimulation)

### TCM

**Tightly coupled memory.** Processor-local RAM with single-cycle access that bypasses the cache, split into instruction (ITCM) and data (DTCM) banks. NeurOne documents place time-critical code and data of the main processor in TCM.

Forms: `TCM`, `ITCM`, `DTCM` · Source: [Arm Cortex-M7 Technical Reference Manual (DDI 0489)](https://developer.arm.com/documentation/ddi0489/latest/)

### TCP

**Transmission Control Protocol.** The internet's reliable, ordered, connection-based transport protocol. The direct LAN link between phones uses TCP sockets, and the Oblivious HTTP gateway reaches the ingest service over TCP.

Forms: `TCP` · Source: [Wikipedia: Transmission Control Protocol](https://en.wikipedia.org/wiki/Transmission_Control_Protocol)

### tcVNS

**Transcutaneous cervical vagus nerve stimulation.** Stimulation of the vagus nerve through the skin of the neck, over the carotid sheath. NeurOne documents use it for the T2 cervical VNS accessory (cVNS), whose safety MCU holds a cardiac rhythm interlock.

Forms: `tcVNS`, `cVNS`, `cervical VNS` · Source: [Wikipedia: Vagus nerve stimulation](https://en.wikipedia.org/wiki/Vagus_nerve_stimulation)

### tDCS

**Transcranial direct current stimulation.** Weak constant current passed between scalp electrodes to shift cortical excitability. NeurOne documents use it for T1 modality ⑤ (consumer name Cortical Priming Stimulation), limited per session as a DC waveform class.

Forms: `tDCS`, `transcranial direct current stimulation`, `Transcranial Direct Current Stimulation` · Source: [Wikipedia: Transcranial direct-current stimulation](https://en.wikipedia.org/wiki/Transcranial_direct-current_stimulation)

### TEC

**Thermoelectric cooler.** A solid-state Peltier heat pump that moves heat from one face to the other when current flows. NeurOne documents use a TEC to stabilise the T2 1170 nm laser and in a base-station chiller accessory.

Forms: `TEC` · Source: [Wikipedia: Thermoelectric heat pump](https://en.wikipedia.org/wiki/Thermoelectric_heat_pump)

### term U

**Term U (the uncosted term).** The remainder every BOM, COGS and GM% figure excludes: the emitter-count delta of the hex-tile design net of the retired hub-side LED drive stage and the retired module substrates, unpriceable because the 660/808 nm emitters are not selected (`OI-HEXTILE-02`). Because of U every cost figure in the document set is a floor, U is very likely large and positive, and `OI-HUB-C08` cannot be closed.

Forms: `term U`, `term **U**` · Source: [NP-COST-001 §5](np_cost_001.md#5-term-u--what-is-not-in-the-table-above-and-why-oi-hub-c08-cannot-be-closed)

### tES

**Transcranial electrical stimulation.** The family of methods that pass current through scalp electrodes, including tDCS, tACS and tRNS. NeurOne documents use it for the electrical-stimulation montage and channel capacity of the EEG and stimulation cap, as distinct from recording.

Forms: `tES`, `transcranial electrical stimulation`, `Transcranial electrical stimulation` · Source: [Wikipedia: Non-invasive brain stimulation](https://en.wikipedia.org/wiki/Non-invasive_brain_stimulation)

### tFUS

**Transcranial focused ultrasound.** Low-intensity ultrasound focused through the skull to modulate a small brain region (also LIFU, low-intensity focused ultrasound). NeurOne documents list it only as a modality under watch, not part of either tier.

Forms: `tFUS`, `LIFU` · Source: [Wikipedia: Transcranial focused ultrasound](https://en.wikipedia.org/wiki/Transcranial_focused_ultrasound)

### the principal

**The principal.** The person with final design authority for NeurOne, currently the CEO (see the front matter of `NP-QMS-001`). "The principal, 2026-11-20" marks a decision they made on that date, and a change that would lower a UHDR or transfer protection is the principal's decision, never a detail.

Forms: `the principal`, `The principal` · Source: [HANDBOOK §8](HANDBOOK.md#8-language-and-naming)

### thermal runaway

**Thermal runaway.** A positive feedback in which rising temperature increases dissipation, which raises temperature further. NeurOne documents treat it as a hazard in LED drive and contact heating.

Forms: `thermal runaway` · Source: [Wikipedia: Thermal runaway](https://en.wikipedia.org/wiki/Thermal_runaway)

### TIA

**Transimpedance amplifier.** An amplifier that converts an input current into an output voltage, the usual front end for a photodiode. NeurOne's hex tiles use a switchable-gain TIA to read the dose-metering photodiodes.

Forms: `TIA`, `transimpedance amplifier` · Source: [Wikipedia: Transimpedance amplifier](https://en.wikipedia.org/wiki/Transimpedance_amplifier)

### tier identity

**Tier identity.** A signed record, written once at manufacture into the unit's one-time-programmable memory and bound to its UID, stating whether the unit is T1 or T2 (and, decided but not built, the helmet hardware version); no field path writes or changes it (`REQ-UPG-02`). T2 modalities and features unlock only against it, a unit whose identity is missing or does not verify is T1, and it is not in force until `OI-UPG-08`, so every unit is T1 and the app-computed `NP_PROTO_FLAG_T2_TIER` decides nothing.

Forms: `tier identity` · Source: [NP-REG-UPG-001 §7.5](np_reg_upg_001.md#75-requirements-the-decision-derives)

### tile socket

**Tile socket (hex-socket lattice).** One position in the lattice of identical sockets that lines the helmet interior and into which any hex tile plugs; a zone in a protocol is a named set of sockets, not a fixed hardware slot. The socket interface (mechanical, electrical, and the module inventory and UID protocol) is the invariant of the hex-tile design, and a change to it is made to both tiers or to neither (`REQ-UPG-03`).

Forms: `tile socket`, `hex-socket lattice`, `hex-tile lattice` · Source: [NP-HEX-ZM-001 §2](np_hex_zm_001.md#2-decision-record-2026-07-15)

### TLS

**Transport Layer Security.** The protocol that authenticates a server (and optionally the client) and encrypts a connection. NeurOne documents require it on network paths such as LSL streams, cloud-provider calls and the fleet gateway's ingest connection, which is TLS 1.3 to a pinned CA.

Forms: `TLS` · Source: RFC 8446 ([entry](#rfc-8446))

### TMS

**Transcranial magnetic stimulation.** Brain stimulation by brief magnetic pulses from a coil on the scalp, which induce currents in the cortex beneath. NeurOne documents use it for the T2 focal figure-8 coil, which needs a non-conductive window in the shell and gates the EMF cancellation off around each pulse.

Forms: `TMS`, `transcranial magnetic stimulation`, `Transcranial Magnetic Stimulation`, `Transcranial magnetic stimulation` · Source: [Wikipedia: Transcranial magnetic stimulation](https://en.wikipedia.org/wiki/Transcranial_magnetic_stimulation)

### tPBM

**Transcranial photobiomodulation.** PBM delivered through the scalp and skull to the brain. NeurOne documents use it in the literature reviews for what modality ① does, as distinct from intranasal PBM.

Forms: `tPBM` · Source: [Wikipedia: Low-level laser therapy](https://en.wikipedia.org/wiki/Low-level_laser_therapy)

### TRNG

**True random number generator.** A hardware source of randomness drawn from a physical noise process rather than an algorithm. The hub uses the STM32N657's for the warranty token, keys, salts and nonces; NeurOne holds no NIST SP 800-90B entropy assessment of it yet (`OI-RESET-06`).

Forms: `TRNG` · Source: [Wikipedia: Hardware random number generator](https://en.wikipedia.org/wiki/Hardware_random_number_generator)

### transfer secret

**Transfer secret.** A secret the helmet keeps for its current warranty registration, whose SHA-256 the registry stores. A later registration made with the helmet presents it, and the registry marks the earlier registration transferred and removes its owner without learning which helmet it was.

Forms: `transfer secret`, `Transfer secret` · Source: [NP-FW-EMMC-002 §A.7](np_fw_emmc_002.md#a7-no-standing-link-between-the-fleet-and-the-registry-ruled-2026-12-24-registry-built-2026-12-25-the-rest-designed-not-built)

### tRNS

**Transcranial random noise stimulation.** tES in which the current fluctuates randomly across a band of frequencies. NeurOne documents mention it only for competitors' devices and the protocol literature; it is not a NeurOne modality.

Forms: `tRNS` · Source: [Wikipedia: Transcranial random noise stimulation](https://en.wikipedia.org/wiki/Transcranial_random_noise_stimulation)

## U

### UBSan

**UndefinedBehaviorSanitizer.** Compiler instrumentation that detects undefined behaviour in C and C++, such as signed overflow and misaligned access, while a program runs. NeurOne's Class B firmware host tests run under UBSan, with undefined behaviour made fatal, as part of a required CI check.

Forms: `UBSan`, `UndefinedBehaviorSanitizer` · Source: [Clang: UndefinedBehaviorSanitizer](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html)

### UDI

**Unique device identifier.** A code assigned to a device that identifies its model and, at production level, the individual unit or lot, carried on its label. NeurOne documents require each T2 to be UDI-marked, and list UDI and EUDAMED registration among the EU duties.

Forms: `UDI` · Source: [FDA, UDI System](https://www.fda.gov/medical-devices/device-advice-comprehensive-regulatory-assistance/unique-device-identification-system-udi-system)

### UDP

**User Datagram Protocol.** The internet's connectionless, unreliable datagram transport protocol. The direct LAN link between phones uses UDP sockets alongside TCP.

Forms: `UDP` · Source: [Wikipedia: User Datagram Protocol](https://en.wikipedia.org/wiki/User_Datagram_Protocol)

### UHDR

**User Health Data Record.** Every record that tells something about the person, owned unconditionally by the user and stored encrypted under a key derived from the user's biometric credential, which NeurOne does not hold. NeurOne never accesses it, not for support, engineering, research or regulatory submission; a field in doubt is UHDR, and UHDR protection is never made weaker.

Forms: `UHDR`, `User Health Data Record` · Source: [CLAUDE.md §5.1](../CLAUDE.md#51-definitions)

### UI

**User interface.** The screens and controls through which a person operates software. NeurOne's cross-platform UI is one shared Compose app (`app/NeurOneUI/`), whose user-facing text lives only in the locale files (CLAUDE.md §17).

Forms: `UI`, `user interface` · Source: [Wikipedia: User interface](https://en.wikipedia.org/wiki/User_interface)

### UID

**Unique identifier.** A value that identifies one item among all others of its kind. In NeurOne documents it most often means a hardware UID: the per-module UID behind the zone-module auto-inventory, and the processor UID to which the tier-identity record is bound.

Forms: `UID` · Source: [Wikipedia: Unique identifier](https://en.wikipedia.org/wiki/Unique_identifier)

### UK GDPR

**UK General Data Protection Regulation.** The GDPR as retained in UK law after Brexit, read with the Data Protection Act 2018. NeurOne's privacy analyses apply it to UK users beside the EU GDPR.

Forms: `UK GDPR` · Source: [legislation.gov.uk](https://www.legislation.gov.uk/eur/2016/679/contents)

### UK MDR 2002

**UK Medical Devices Regulations 2002 (SI 2002/618).** The regulations that govern placing medical devices on the market in Great Britain, with UKCA marking and MHRA registration. NeurOne documents ask whether T1 is a device under them and plan T2's Great Britain route through them.

Forms: `UK MDR 2002`, `UK MDR`, `Medical Devices Regulations 2002` · Source: [legislation.gov.uk](https://www.legislation.gov.uk/uksi/2002/618/contents)

### UKCA

**UK Conformity Assessed marking.** The product marking for Great Britain that replaced CE marking after Brexit, while CE-marked goods are still accepted for a transition period. NeurOne's Great Britain route for T2 is UKCA through a UK approved body, or CE recognition while it lasts.

Forms: `UKCA` · Source: [GOV.UK, UKCA or CE marked products in Great Britain](https://www.gov.uk/guidance/placing-ukca-or-ce-marked-products-on-the-market-in-great-britain)

### UKNI

**UKNI marking.** The mark added beside the CE mark on goods for Northern Ireland whose conformity was assessed by a UK notified body. NeurOne documents name it for the Northern Ireland route, which follows the EU MDR under the Windsor Framework.

Forms: `UKNI` · Source: [GOV.UK, CE and UKNI marked products in Northern Ireland](https://www.gov.uk/guidance/placing-ce-or-ce-and-ukni-marked-products-on-the-market-in-northern-ireland)

### unjustified choice

**Unjustified choice.** A choice (a constant, limit, tolerance, threshold or assumption) with no derivation, no measurement and no external citation, each listed as a `UC-nnn` row of `docs/status/unjustified-choices.md` that points at its owning open item. The row is added, or moved to "Justified or retired", in the same change that alters the choice, and a row is never deleted nor its ID reused (`CLAUDE.md` §19).

Forms: `unjustified choice`, `unjustified-choices register`, `Unjustified-choices register` · Source: [unjustified-choices.md](status/unjustified-choices.md#unjustified-choices-register)

### UPDI

**Unified Program and Debug Interface.** Microchip's single-pin programming and debug interface for its tinyAVR and megaAVR parts. NeurOne's hex-tile MCU is programmed over UPDI at manufacture and then locked.

Forms: `UPDI` · Source: [Microchip ATtiny202/402 datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/ATtiny202-402-AVR-MCU-with-Core-Independent-Peripherals_and-picoPower-40001969A.pdf)

### UPDRS

**Unified Parkinson's Disease Rating Scale.** The standard clinical scale for the severity of Parkinson's disease, in parts (part III is the motor examination). NeurOne documents cite it as an outcome measure in the Parkinson's protocol literature.

Forms: `UPDRS` · Source: [Wikipedia: Unified Parkinson's Disease Rating Scale](https://en.wikipedia.org/wiki/Unified_Parkinson's_Disease_Rating_Scale)

### URI

**Uniform Resource Identifier.** The standard syntax for identifying a resource by scheme, authority, path, query and fragment. NeurOne documents use it for FHIR identifier systems and the OAuth redirect URIs of the backup providers.

Forms: `URI` · Source: RFC 3986 ([entry](#rfc-3986))

### URL

**Uniform Resource Locator.** A URI that also says where and how to reach the resource. NeurOne documents use it for service endpoints, signed upload URLs and the host-validation rules applied to a URL before the app connects.

Forms: `URL` · Source: RFC 3986 §1.1.3 ([entry](#rfc-3986))

### USB

**Universal Serial Bus.** The industry standard for wired data connections and power between a host and peripherals. NeurOne uses USB over a USB-C connector as its default, zero-RF link between the headset or hub and a phone, tablet or computer.

Forms: `USB` · Source: [Wikipedia: USB](https://en.wikipedia.org/wiki/USB)

### USB CDC

**USB Communications Device Class.** The USB device class for communication devices, whose ACM subclass presents a serial-style data channel and whose NCM and ECM subclasses carry network traffic. The hub's wired link is USB-C CDC (CDC-ACM bulk transfers), which has no link-layer encryption, so CLAUDE.md §23 counts it covered only once its payload is encrypted (`OI-SIMFW-62`).

Forms: `USB CDC`, `USB-C CDC`, `CDC-ACM` · Source: [Wikipedia: USB communications device class](https://en.wikipedia.org/wiki/USB_communications_device_class)

### USB PD

**USB Power Delivery.** The USB-IF specification by which a source and sink negotiate a supply voltage and current over USB-C, up to 240 W with Extended Power Range. NeurOne is powered only by USB PD, and the charger policy is keyed to the PD power each tier's peak draw needs.

Forms: `USB-C PD`, `USB PD`, `USB Power Delivery`, `Power Delivery` · Source: [USB-IF: USB Charger (USB Power Delivery)](https://www.usb.org/usb-charger-pd)

### USB-C

**USB Type-C connector.** The reversible 24-pin USB connector that carries data, USB PD power and alternate modes. It is NeurOne's default wired connection and its only power input.

Forms: `USB-C` · Source: [Wikipedia: USB-C](https://en.wikipedia.org/wiki/USB-C)

### UUID

**Universally unique identifier.** A 128-bit identifier generated so that collisions are practically impossible without central coordination. NeurOne uses UUIDs for the hub's GATT services and characteristics and as stable IDs for predefined protocols.

Forms: `UUID` · Source: RFC 4122 ([entry](#rfc-4122))

### UV

**Ultraviolet.** Electromagnetic radiation with wavelengths shorter than visible violet light. NeurOne documents use it mostly for UV-stable materials and UV exposure of the device.

Forms: `UV` · Source: [Wikipedia: Ultraviolet](https://en.wikipedia.org/wiki/Ultraviolet)

### UX

**User experience.** A person's whole experience of using a product, and the design discipline that shapes it. NeurOne documents use it for interaction-design work items, such as the research-consent formative study and privacy behaviour on a watch display.

Forms: `UX`, `user experience` · Source: [Wikipedia: User experience](https://en.wikipedia.org/wiki/User_experience)

## V

### VBAT

**Battery supply pin.** The power pin that keeps a chip's backup domain (clock and backup registers) alive from a battery when main power is off. NeurOne documents record that the device has no battery and no VBAT rail.

Forms: `VBAT` · Source: [Wikipedia: IC power-supply pin](https://en.wikipedia.org/wiki/IC_power-supply_pin)

### VNA

**Vector network analyser.** An instrument that measures the amplitude and phase of a network's response across frequency. NeurOne documents use it for RF bench measurements.

Forms: `VNA` · Source: [Wikipedia: Network analyzer (electrical)](https://en.wikipedia.org/wiki/Network_analyzer_(electrical))

### VNS

**Vagus nerve stimulation.** Electrical stimulation of the vagus nerve, implanted or through the skin. NeurOne documents use it for the auricular clip of T1 modality ⑥ (taVNS) and the T2 cervical accessory (tcVNS), both charge-balanced and gated by the safety MCU.

Forms: `VNS`, `vagus nerve stimulation`, `Vagus Nerve Stimulation` · Source: [Wikipedia: Vagus nerve stimulation](https://en.wikipedia.org/wiki/Vagus_nerve_stimulation)

### VPN

**Virtual private network.** An encrypted tunnel that carries network traffic between endpoints over an untrusted network. NeurOne documents accept a VPN (WireGuard, OpenVPN) as one way to tunnel LSL streams.

Forms: `VPN` · Source: [Wikipedia: Virtual private network](https://en.wikipedia.org/wiki/Virtual_private_network)

### VREF

**Voltage reference.** A stable voltage against which an ADC or DAC measures. NeurOne documents use the hex-tile MCU's internal ADC reference.

Forms: `VREF` · Source: [Wikipedia: Voltage reference](https://en.wikipedia.org/wiki/Voltage_reference)

## W

### WAL

**Write-ahead log.** A database's sequential log of changes, written before the changes reach the tables, for crash recovery and replication. NeurOne's privacy analysis notes that PostgreSQL's WAL and backups keep the arrival order of SHDR rows, which can serve as a time anchor.

Forms: `WAL` · Source: [Wikipedia: Write-ahead logging](https://en.wikipedia.org/wiki/Write-ahead_logging)

### warranty owner

**Warranty owner.** The entity that registered a helmet's warranty (a clinic, an institution or an individual), not assumed to be the person wearing it, and the consent subject for SHDR only. Its consent is per helmet and independent of any user's `ConsentStore`, and its data has its own store, sealed under its own key, that opens only at its login.

Forms: `warranty owner`, `Warranty owner` · Source: [consent-engine.md §6.0](reference/consent-engine.md#60-two-consent-subjects--the-warranty-owners-data-detail)

### warranty registration

**Warranty registration.** The warranty owner's registration of a helmet with NeurOne's warranty registry, the one database that holds a person's name, email and address, linked to SHDR by nothing: it holds a helmet commitment that only the owner's secret opens, at a claim, and neither the serial nor the warranty token (`OI-PRIV-82` Q10 A, `OI-PRIV-118`). It is the owner's contract for predictive maintenance whose price is the SHDR: a registered helmet reports until the registration ends, and ending it erases the owner, never the SHDR already sent (`OI-PRIV-101`).

Forms: `warranty registration`, `Warranty registration` · Source: [data-architecture-detail.md §5.2](reference/data-architecture-detail.md#52-predictive-maintenance-system-shdr-based)

### warranty token

**Warranty token.** An opaque 256-bit value drawn from the device's TRNG at first activation and stored in the Config partition, carried with a helmet's SHDR uploads without naming a person; a factory reset draws a new one. Since 2026-12-25 only the fleet holds it: the warranty registry keeps no token, so nothing joins the two (`OI-PRIV-118`).

Forms: `warranty token` · Source: [NP-FW-EMMC-002 §A.2](np_fw_emmc_002.md#a2-warranty-token-definition)

### watchdog

**Watchdog timer.** A hardware timer that resets or shuts down a system unless software restarts it periodically. NeurOne's safety MCU cuts all stimulation if the main processor's heartbeat stops, and has its own hardware watchdog.

Forms: `watchdog`, `watchdog timer`, `Watchdog timer` · Source: [Wikipedia: Watchdog timer](https://en.wikipedia.org/wiki/Watchdog_timer)

### waveform class

**Waveform class.** The class an electrical stimulation channel declares, DC (tDCS, HD-tDCS) or charge-balanced (BES/tACS, VNS, cervical VNS, clinical tACS), which selects the charge ceiling that applies to it. The safety MCU enforces the ceiling against the declared class and electrode area and fails closed: a channel whose waveform class was not declared is never granted.

Forms: `waveform class` · Source: [NP-DT-001 §3.2.1](np_dt_001.md#321-derivation-of-the-two-charge-ceilings-oi-charge-05-d)

### WCAG

**Web Content Accessibility Guidelines.** The W3C's guidelines for making web and app content accessible. NeurOne documents cite WCAG 2.2 AA for contrast, and its three-flashes threshold (2.3.1) among the photosensitivity references.

Forms: `WCAG` · Source: [W3C: WCAG 2.2](https://www.w3.org/TR/WCAG22/)

### WCET

**Worst-case execution time.** The longest time a piece of code can take to run on given hardware. NeurOne documents need the safety MCU main loop's WCET measured before its watchdog timeout can be tightened.

Forms: `WCET` · Source: [Wikipedia: Worst-case execution time](https://en.wikipedia.org/wiki/Worst-case_execution_time)

### WebAssembly

**WebAssembly.** A portable binary instruction format that browsers run at near-native speed. The Rust core is compiled to WebAssembly for the web app and the simulator page.

Forms: `WebAssembly`, `WASM`, `Wasm` · Source: [Wikipedia: WebAssembly](https://en.wikipedia.org/wiki/WebAssembly)

### WebDAV

**Web Distributed Authoring and Versioning.** An HTTP extension for creating, moving and locking files on a web server. A person may back up UHDR to their own WebDAV server through the WebDAV adapter.

Forms: `WebDAV` · Source: RFC 4918 ([entry](#rfc-4918))

### WHO

**World Health Organization.** The UN agency for international public health. NeurOne documents cite its ELF field publications (EHC 238, Fact Sheet 322) for residential field levels, and the WHO–ITU safe-listening standard.

Forms: `WHO` · Source: [Wikipedia](https://en.wikipedia.org/wiki/World_Health_Organization)

### Wi-Fi 6

**Wi-Fi 6 (IEEE 802.11ax).** The sixth generation of the Wi-Fi wireless-LAN standard. The control hub carries a Wi-Fi 6 radio alongside Bluetooth, with the antennas in the hub and never in the headset.

Forms: `Wi-Fi 6` · Source: [Wikipedia: Wi-Fi 6](https://en.wikipedia.org/wiki/Wi-Fi_6)

### WinRT

**Windows Runtime.** Microsoft's component API for Windows apps, which includes the Windows Bluetooth API. The desktop app reaches Bluetooth on Windows through WinRT, via the btleplug crate.

Forms: `WinRT` · Source: [Wikipedia: Windows Runtime](https://en.wikipedia.org/wiki/Windows_Runtime)

### WVTR

**Water vapour transmission rate.** The rate at which water vapour passes through a material, in g/m² per day. NeurOne documents use it to specify the electrode hydration caps' moisture barrier.

Forms: `WVTR` · Source: [Wikipedia: Moisture vapor transmission rate](https://en.wikipedia.org/wiki/Moisture_vapor_transmission_rate)

## X

### X25519

**X25519.** Elliptic-curve Diffie–Hellman key agreement over Curve25519. NeurOne uses X25519 in HPKE for the SHDR upload and the clinician mailbox, and for the static keys of the designed Noise IK helmet channel.

Forms: `X25519` · Source: [Wikipedia: Curve25519](https://en.wikipedia.org/wiki/Curve25519)

### XCTest

**XCTest.** Apple's framework for unit and UI tests in Xcode. The retired SwiftUI app's unit tests were XCTest tests.

Forms: `XCTest` · Source: [Apple Developer: XCTest](https://developer.apple.com/documentation/xctest)

### XIP

**Execute in place.** Running code directly from non-volatile memory without copying it to RAM first. NeurOne does not use XIP: the bootloader copies the application image from eMMC into RAM.

Forms: `XIP`, `execution in place` · Source: [Wikipedia: Execute in place](https://en.wikipedia.org/wiki/Execute_in_place)

### XTS

**XEX-based tweaked-codebook mode with ciphertext stealing.** A block-cipher mode for encrypting storage sectors in place, in which each sector's position tweaks the cipher. NeurOne encrypts the eMMC UHDR and SHDR partitions with AES-256-XTS, each under its own key.

Forms: `XTS` · Source: NIST SP 800-38E ([entry](#nist-sp-800-38e))

## Y

### Y-probe

**Intranasal bilateral Y-probe (artifact A12).** The hand-placed intranasal PBM applicator: one 660 + 808–830 nm probe tip per nostril on a silicone over-moulded Y-junction, with depth-stop rings, photodiode sensing and contacts that authenticate the hygiene sleeve. It is the only NeurOne applicator that enters a body cavity, occupies no tile socket, connects to the hub accessory port and is stored in the hub dock.

Forms: `Y-probe` · Source: [NP-HW-NASAL-001 §2](np_hw_nasal_001.md#2-the-artifact)

## Z

### ZIF

**Zero insertion force (connector).** A connector whose contacts are opened by a lever so a cable or part can be inserted without force. NeurOne documents record ZIF connectors once specified, and since struck, for zone module connection.

Forms: `ZIF`, `zero insertion force` · Source: [Wikipedia: Zero insertion force](https://en.wikipedia.org/wiki/Zero_insertion_force)

### zone module

**Zone module (hex tile).** The universal hexagonal module (a rigid flat hexagon, 45 mm across flats, since 2026-12-30, designed but not yet built; before that a 40 mm domed one) that tiles the helmet interior, one mould and one footprint for every type, replacing the earlier position-unique zone modules. Types differ only by element population, the firmware inventories whatever is plugged in by UID, and the tiles a purchaser bought carry over to their T2.

Forms: `zone module`, `hex tile` · Source: [NP-HEX-ZM-001 §1](np_hex_zm_001.md#1-purpose)

## Standards, regulations and specifications

Each entry names the edition the documents cite. **Source** is the official page; a document's `**References:**` field links that page directly, and its body links the entry here.

### 16 CFR Part 255

**16 CFR Part 255, Guides Concerning Use of Endorsements and Testimonials in Advertising.** The FTC's guides on how endorsements and testimonials in advertising may be used without deceiving consumers. NeurOne documents cite them with the FTC's health-claim policy when asking counsel whether a PBM depth claim is substantiated.

Forms: `16 CFR Part 255` · Source: [eCFR, 16 CFR Part 255](https://www.ecfr.gov/current/title-16/chapter-I/subchapter-B/part-255)

### 16 CFR Part 318

**16 CFR Part 318, Health Breach Notification Rule.** The FTC rule requiring vendors of personal health records and related entities, outside HIPAA, to notify individuals, the FTC and sometimes the media after a breach of unsecured health information. NeurOne documents cite it (often as "FTC HBNR") for breach response and for limits on sharing app telemetry with third parties.

Forms: `16 CFR Part 318` · Source: [eCFR, 16 CFR Part 318](https://www.ecfr.gov/current/title-16/chapter-I/subchapter-C/part-318)

### 16 CFR Part 1115

**16 CFR Part 1115, Substantial Product Hazard Reports.** The CPSC rule interpreting the Consumer Product Safety Act §15(b) duty to report product defects and setting out corrective action plans and recall notices. NeurOne documents cite it as a possible reporting and recall route for T1 in the US.

Forms: `16 CFR Part 1115` · Source: [eCFR, 16 CFR Part 1115](https://www.ecfr.gov/current/title-16/chapter-II/subchapter-B/part-1115)

### 21 CFR 177

**21 CFR Part 177, Indirect Food Additives: Polymers.** The FDA part listing polymers permitted in food-contact surfaces and their conditions of use. NeurOne documents use it only as a proxy for "cleanable to food-contact grade" on helmet faces that touch the wearer.

Forms: `21 CFR 177` · Source: [eCFR, 21 CFR Part 177](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-B/part-177)

### 21 CFR 801.5

**21 CFR 801.5, Medical devices; adequate directions for use.** The FDA section defining "adequate directions for use" as directions under which a lay person can use a device safely for its intended purposes. NeurOne documents cite it for whether cleaning instructions belong in the instructions for use.

Forms: `21 CFR 801.5` · Source: [eCFR, 21 CFR 801.5](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-801/subpart-A/section-801.5)

### 21 CFR 801.109

**21 CFR 801.109, Prescription devices.** The FDA section exempting prescription devices from adequate directions for use when they carry "Rx only" labeling and practitioner information. NeurOne documents cite it beside 21 CFR 801.5 for the conditions on instructions for use.

Forms: `21 CFR 801.109` · Source: [eCFR, 21 CFR 801.109](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-801/subpart-D/section-801.109)

### 21 CFR 820.30

**21 CFR 820.30, Design controls (Quality System Regulation).** The section of the former Quality System Regulation that required design planning, design inputs, outputs, review, verification, validation, transfer and a design history file; the QMSR removed it in favour of ISO 13485 §7.3. NeurOne documents cite §820.30(c) for the rule that a design input whose only source is the document asserting it is not yet a design input.

Forms: `21 CFR 820.30`, `21 CFR §820.30` · Source: [eCFR, 21 CFR Part 820 as of 2023-02-27](https://www.ecfr.gov/on/2023-02-27/title-21/chapter-I/subchapter-H/part-820)

### 21 CFR 878.5400

**21 CFR 878.5400, Low level laser system for aesthetic use.** The FDA classification regulation (Class II, product code OLI) for low-level laser systems used for aesthetic purposes. NeurOne documents list it among the classification regulations that bear on PBM devices.

Forms: `21 CFR 878.5400` · Source: [eCFR, 21 CFR 878.5400](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-878/subpart-F/section-878.5400)

### 21 CFR 882.5800

**21 CFR 882.5800, Cranial electrotherapy stimulator.** The FDA classification regulation for devices that apply electrical current to the head to treat insomnia, anxiety or depression. NeurOne documents list it as an applicable regulation for the T2 cervical VNS accessory.

Forms: `21 CFR 882.5800` · Source: [eCFR, 21 CFR 882.5800](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-882/subpart-F/section-882.5800)

### 21 CFR 890.5500

**21 CFR 890.5500, Infrared lamp.** The FDA classification regulation (Class II, product code ILY) for lamps that emit infrared energy for topical heating. NeurOne documents list it among the classification regulations that bear on PBM devices.

Forms: `21 CFR 890.5500` · Source: [eCFR, 21 CFR 890.5500](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-890/subpart-F/section-890.5500)

### 21 CFR 1040.10

**21 CFR 1040.10, Laser products.** The FDA laser performance standard that classifies laser products (Class I to IV) and sets their housings, interlocks and labels. NeurOne documents note that it applies to lasers only and not to the LED arrays.

Forms: `21 CFR 1040.10` · Source: [eCFR, 21 CFR 1040.10](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-J/part-1040/section-1040.10)

### 21 CFR Part 7

**21 CFR Part 7, Enforcement Policy.** The FDA part that includes recall policy, recall classification and the effectiveness checks a recalling firm runs. NeurOne documents cite it for T2 recall duties when designing the recall block and the warranty-record retention periods.

Forms: `21 CFR Part 7` · Source: [eCFR, 21 CFR Part 7](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-A/part-7)

### 21 CFR Part 11

**21 CFR Part 11, Electronic Records; Electronic Signatures.** The FDA rule setting when electronic records and signatures are trusted as equivalent to paper, including audit trails and access controls. NeurOne documents apply it to digital quality records and to the choice of an eQMS platform.

Forms: `21 CFR Part 11` · Source: [eCFR, 21 CFR Part 11](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-A/part-11)

### 21 CFR Part 50

**21 CFR Part 50, Protection of Human Subjects.** The FDA rule on informed consent and safeguards for subjects in FDA-regulated clinical investigations. NeurOne documents cite it, with 21 CFR Part 56, as applying if a study involves an investigational device.

Forms: `21 CFR Part 50` · Source: [eCFR, 21 CFR Part 50](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-A/part-50)

### 21 CFR Part 56

**21 CFR Part 56, Institutional Review Boards.** The FDA rule on the composition, operation and responsibilities of IRBs that review FDA-regulated research. NeurOne documents cite it as the FDA IRB regulation for any study involving an investigational device.

Forms: `21 CFR Part 56` · Source: [eCFR, 21 CFR Part 56](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-A/part-56)

### 21 CFR Part 803

**21 CFR Part 803, Medical Device Reporting.** The FDA rule requiring manufacturers, importers and user facilities to report device-related deaths, serious injuries and malfunctions. NeurOne documents apply it to T2 after clearance, in the post-market surveillance and CAPA procedures.

Forms: `21 CFR Part 803` · Source: [eCFR, 21 CFR Part 803](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-803)

### 21 CFR Part 806

**21 CFR Part 806, Medical Devices; Reports of Corrections and Removals.** The FDA rule requiring manufacturers to report, or record, corrections and removals of devices that reduce a health risk. NeurOne documents cite it for T2 recall reporting and the device identifiers a report needs.

Forms: `21 CFR Part 806`, `21 CFR 806` · Source: [eCFR, 21 CFR Part 806](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-806)

### 21 CFR Part 820

**21 CFR Part 820, Quality Management System Regulation (QMSR).** The FDA rule requiring device manufacturers to keep a quality management system; since 2026-02-02 it incorporates ISO 13485:2016 by reference and replaces the former Quality System Regulation. NeurOne built its QMS to it and ISO 13485 so that T2 can be submitted, and its design-control, document-control and CAPA procedures cite it.

Forms: `21 CFR Part 820`, `21 CFR 820` · Source: [eCFR, 21 CFR Part 820](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-820)

### 21 CFR Part 1040

**21 CFR Part 1040, Performance Standards for Light-Emitting Products.** The FDA radiological-health part setting performance standards for laser and other light-emitting products. NeurOne documents rely on its scope to hold that the LED emitters, including the 1064 nm arrays, are not laser products, pending counsel's confirmation.

Forms: `21 CFR Part 1040` · Source: [eCFR, 21 CFR Part 1040](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-J/part-1040)

### 45 CFR 46

**45 CFR Part 46, Protection of Human Subjects (the Common Rule).** The HHS regulation on IRB review, informed consent and exemptions for federally supported human-subjects research. NeurOne documents cite it for IRB approval of studies, the limits of withdrawing from released anonymized data and the irreversibility notice at research consent.

Forms: `45 CFR 46`, `45 CFR Part 46` · Source: [eCFR, 45 CFR Part 46](https://www.ecfr.gov/current/title-45/subtitle-A/subchapter-A/part-46)

### 45 CFR Part 164

**45 CFR Part 164, Security and Privacy (the HIPAA Security, Privacy and Breach Notification Rules).** The HHS part setting safeguards for protected health information and the duties of covered entities and business associates. NeurOne documents cite it in the business associate agreement and in the breach, de-identification and minimum-necessary analyses for T2's HIPAA cloud.

Forms: `45 CFR Part 164` · Source: [eCFR, 45 CFR Part 164](https://www.ecfr.gov/current/title-45/subtitle-A/subchapter-C/part-164)

### 47 CFR 15.407

**47 CFR 15.407, General technical requirements (U-NII devices).** The FCC section setting power, EIRP and operating limits for unlicensed devices in the 5 GHz and 6 GHz bands. NeurOne documents use its Wi-Fi 6E EIRP ceiling as the worst-case nearby source in the helmet cavity-resonance analysis.

Forms: `47 CFR §15.407` · Source: [eCFR, 47 CFR 15.407](https://www.ecfr.gov/current/title-47/chapter-I/subchapter-A/part-15/subpart-E/section-15.407)

### ANSI Z136.1

**ANSI Z136.1-2022, American National Standard for Safe Use of Lasers.** The US laser safety standard (secretariat: Laser Institute of America) giving laser classes and maximum permissible exposures for eye and skin from 180 nm to 1000 µm. NeurOne documents cite it with ICNIRP 2013 and IEC 60825-1 as a source of the skin exposure limit behind the PBM scalp ceiling.

Forms: `ANSI Z136.1`, `ANSI Z136.1-2022` · Source: [ANSI Webstore, ANSI Z136.1-2022](https://webstore.ansi.org/standards/lia/ANSIZ1362022)

### ANSI/ASA S3.6

**ANSI/ASA S3.6-2010, Specification for Audiometers.** The Acoustical Society of America standard for audiometers, including reference equivalent threshold levels for earphones and bone vibrators. NeurOne documents meet it only as the source a vendor datasheet names for its bone-vibrator threshold table, which is carried as a lead and not applied.

Forms: `ANSI/ASA S3.6-2010`, `ANSI S3.6-2010` · Source: [ANSI Webstore, ANSI/ASA S3.6-2010](https://webstore.ansi.org/standards/asa/ansiasas32010)

### ASTM D395

**ASTM D395, Standard Test Methods for Rubber Property—Compression Set.** The ASTM methods for measuring how much a rubber fails to recover after sustained compression. NeurOne documents cite it for the compression-set requirement on the medical silicone overmould of the shell.

Forms: `ASTM D395` · Source: [ASTM D395-18](https://store.astm.org/d0395-18.html)

### CISPR 11

**CISPR 11, Industrial, scientific and medical equipment — Radio-frequency disturbance characteristics — Limits and methods of measurement.** The IEC/CISPR emission standard for ISM equipment, including medical equipment, split into groups and classes. NeurOne documents cite Group 1 Class B emissions, with FCC Part 15, for the hub and helmet pre-scans.

Forms: `CISPR 11` · Source: [CISPR 11:2024 (IEC webstore)](https://webstore.iec.ch/en/publication/66118)

### Directive 2003/10/EC

**Directive 2003/10/EC on the minimum health and safety requirements regarding the exposure of workers to the risks arising from physical agents (noise).** The EU directive setting daily noise exposure action and limit values for workers. NeurOne documents cite it, with NIOSH 98-126, as a basis for the audio output ceiling.

Forms: `Directive 2003/10/EC` · Source: [EUR-Lex, Directive 2003/10/EC](https://eur-lex.europa.eu/eli/dir/2003/10/oj)

### Ecma TR-105

**Ecma TR/105, A Shaped Noise File Representative of Speech.** An Ecma International technical report describing a shaped noise test signal and its spectrum. NeurOne documents cite its description of the IEC 60268-1 noise file when setting the audio test-signal band and crest factor.

Forms: `Ecma TR-105` · Source: [Ecma TR/105](https://ecma-international.org/publications-and-standards/technical-reports/ecma-tr-105/)

### EN 50332

**EN 50332, Sound system equipment: headphones and earphones associated with personal music players — Maximum sound pressure level measurement methodology (parts 1 to 3).** The CENELEC series of methods for measuring the maximum sound level of personal music players and their headphones; the limits themselves are in the product safety standards. NeurOne documents cite it with IEC 62368-1 clause 10.6 for the audio ceiling, and withdrew an earlier claim that it treats 85 dB(A) as the normal maximum.

Forms: `EN 50332`, `EN 50332-1` · Source: EN 50332-1:2013, CENELEC (official page not found)

### FCC Part 15

**47 CFR Part 15, Radio Frequency Devices.** The FCC rules for intentional and unintentional radiators, including emission limits for digital devices and unlicensed radios. NeurOne documents cite it as design input `DI-REG-05` for the Bluetooth and Wi-Fi radios in the hub and for EMC pre-compliance.

Forms: `FCC Part 15` · Source: [eCFR, 47 CFR Part 15](https://www.ecfr.gov/current/title-47/chapter-I/subchapter-A/part-15)

### FDA HFE Guidance

**Applying Human Factors and Usability Engineering to Medical Devices (FDA guidance, 2016).** FDA's guidance on human factors engineering, use-related risk analysis and summative (validation) usability testing for medical devices. NeurOne's human factors plan follows it with IEC 62366-1.

Forms: `FDA HFE Guidance`, `Applying Human Factors and Usability Engineering to Medical Devices` · Source: [FDA guidance](https://www.fda.gov/regulatory-information/search-fda-guidance-documents/applying-human-factors-and-usability-engineering-medical-devices)

### FIPS 140-3

**FIPS 140-3, Security Requirements for Cryptographic Modules.** The NIST standard, with its implementation guidance, for validating cryptographic modules. NeurOne documents cite its guidance that XTS-AES requires two distinct key halves, against a degenerate UHDR partition key.

Forms: `FIPS 140-3`, `FIPS 140` · Source: [NIST FIPS 140-3](https://csrc.nist.gov/pubs/fips/140-3/final)

### FIPS 180-4

**FIPS 180-4, Secure Hash Standard (SHS).** The NIST standard defining the SHA-1 and SHA-2 hash functions, including SHA-256. NeurOne firmware and apps check their SHA-256 against its test vectors so a protocol or descriptor hash agrees on every platform.

Forms: `FIPS 180-4`, `FIPS 180` · Source: [NIST FIPS 180-4](https://csrc.nist.gov/pubs/fips/180-4/upd1/final)

### FIPS 203

**FIPS 203, Module-Lattice-Based Key-Encapsulation Mechanism Standard (ML-KEM).** NIST's post-quantum key-encapsulation standard. NeurOne documents weigh it, as hybrid X25519 with ML-KEM-768, for the helmet channel and other key exchanges.

Forms: `FIPS 203` · Source: [NIST FIPS 203](https://csrc.nist.gov/pubs/fips/203/final)

### FIPS 204

**FIPS 204, Module-Lattice-Based Digital Signature Standard (ML-DSA).** NIST's post-quantum lattice signature standard. NeurOne documents weigh it as a future protocol-signing algorithm and reserve room for its key hash in the hub's OTP.

Forms: `FIPS 204` · Source: [NIST FIPS 204](https://csrc.nist.gov/pubs/fips/204/final)

### FIPS 205

**FIPS 205, Stateless Hash-Based Digital Signature Standard (SLH-DSA).** NIST's post-quantum hash-based signature standard. NeurOne documents name it among the post-quantum options in the key-exchange and signing reviews.

Forms: `FIPS 205` · Source: [NIST FIPS 205](https://csrc.nist.gov/pubs/fips/205/final)

### FTC Health Products Compliance Guidance

**Health Products Compliance Guidance (FTC, 2022).** The FTC's business guidance on substantiating health-related advertising claims, generally with randomized controlled human trials. NeurOne documents cite it as the bar any marketing claim about health benefits, such as EMF shielding, must meet.

Forms: `Health Products Compliance Guidance` · Source: [FTC guidance](https://www.ftc.gov/business-guidance/resources/health-products-compliance-guidance)

### General Wellness: Policy for Low Risk Devices

**General Wellness: Policy for Low Risk Devices (FDA guidance, 2016, revised 2026).** FDA's policy that low-risk products intended only for general wellness are not regulated as devices. NeurOne's T1 FDA-exempt wellness route rests on it, and the documents track how its 2026 revision's exclusions apply to the T1 LED array.

Forms: `General Wellness: Policy for Low Risk Devices` · Source: [FDA guidance](https://www.fda.gov/regulatory-information/search-fda-guidance-documents/general-wellness-policy-low-risk-devices)

### ICNIRP 2010

**ICNIRP Guidelines for Limiting Exposure to Time-Varying Electric and Magnetic Fields (1 Hz – 100 kHz), Health Physics 99(6), 2010.** The ICNIRP exposure limits for low-frequency fields, based on acute nerve-stimulation effects. NeurOne documents cite it in the EMF bibliography that bounds what the shielding stack may claim.

Forms: `ICNIRP 2010` · Source: [ICNIRP low-frequency guidelines (2010)](https://www.icnirp.org/cms/upload/publications/ICNIRPLFgdl.pdf)

### ICNIRP 2013

**ICNIRP guidelines on limits of exposure to laser radiation (180 nm – 1000 µm) and to incoherent visible and infrared radiation, Health Physics 105, 2013.** The two ICNIRP exposure-limit guidelines for optical radiation on eye and skin. NeurOne documents cite them as the source of the PBM skin limit and the retinal limits for visual stimulation.

Forms: `ICNIRP 2013` · Source: [ICNIRP laser guidelines (2013)](https://www.icnirp.org/cms/upload/publications/ICNIRPLaser180gdl_2013.pdf); [ICNIRP infrared and visible guidelines](https://www.icnirp.org/en/frequencies/infrared/index.html)

### IEC 60028

**IEC 60028:1925, International standard of resistance for copper.** The IEC standard fixing the resistivity and temperature coefficient of standard annealed copper. NeurOne documents take the copper temperature coefficient from it for the Helmholtz coil thermal model.

Forms: `IEC 60028` · Source: [IEC 60028:1925 (IEC webstore)](https://webstore.iec.ch/en/publication/98)

### IEC 60068-2-14

**IEC 60068-2-14, Environmental testing — Part 2-14: Tests — Test N: Change of temperature.** The IEC thermal-cycling and thermal-shock test methods. NeurOne uses its condition Na for the blocking 200-cycle PDMS window bond qualification (`FAI-TC02`).

Forms: `IEC 60068-2-14` · Source: [IEC 60068-2-14:2023 (IEC webstore)](https://webstore.iec.ch/en/publication/71503)

### IEC 60068-2-21

**IEC 60068-2-21, Environmental testing — Part 2-21: Tests — Test U: Robustness of terminations and integral mounting devices.** The IEC tests for how component terminations withstand assembly and handling stresses. NeurOne documents cite it in the flexible-shell design and review records.

Forms: `IEC 60068-2-21` · Source: [IEC 60068-2-21:2021 (IEC webstore)](https://webstore.iec.ch/en/publication/59705)

### IEC 60068-2-66

**IEC 60068-2-66:1994, Environmental testing — Part 2: Test methods — Test Cx: Damp heat, steady state (unsaturated pressurized vapour).** An accelerated damp-heat test for small non-hermetic components. NeurOne cites it for the tile gasket ageing step before the IPX4 check.

Forms: `IEC 60068-2-66` · Source: [IEC 60068-2-66:1994 (IEC webstore)](https://webstore.iec.ch/en/publication/549)

### IEC 60268-1

**IEC 60268-1, Sound system equipment — Part 1: General.** The IEC general standard for sound system equipment, including its band-limited noise test signal. NeurOne documents cite its 20 Hz to 20 kHz noise band for the audio level verification, with the text itself still unread.

Forms: `IEC 60268-1` · Source: [IEC 60268-1:1985 (IEC webstore)](https://webstore.iec.ch/en/publication/1204)

### IEC 60318-1

**IEC 60318-1, Electroacoustics — Simulators of human head and ear — Part 1: Ear simulator for the measurement of supra-aural and circumaural earphones.** The IEC ear simulator used to calibrate earphones. NeurOne documents name it as one candidate measurement fixture for the planar audio cup.

Forms: `IEC 60318-1` · Source: [IEC 60318-1:2009 (IEC webstore)](https://webstore.iec.ch/en/publication/1443)

### IEC 60318-4

**IEC 60318-4, Electroacoustics — Simulators of human head and ear — Part 4: Occluded-ear simulator for the measurement of earphones coupled to the ear by means of ear inserts.** The IEC occluded-ear simulator. NeurOne documents name it, with a pinna simulator, as the other candidate fixture for the planar audio cup.

Forms: `IEC 60318-4` · Source: [IEC 60318-4:2010 (IEC webstore)](https://webstore.iec.ch/en/publication/1445)

### IEC 60318-6

**IEC 60318-6:2007, Electroacoustics — Simulators of human head and ear — Part 6: Mechanical coupler for the measurement on bone vibrators.** The IEC artificial mastoid for measuring the output force of bone vibrators. NeurOne states the bone-conduction output ceiling (`REQ-AUDIO-21`) as a force level on this coupler.

Forms: `IEC 60318-6`, `IEC 60318-6:2007` · Source: [IEC 60318-6:2007 (IEC webstore)](https://webstore.iec.ch/en/publication/1447)

### IEC 60529

**IEC 60529, Degrees of protection provided by enclosures (IP Code).** The IEC standard defining IP codes for protection against solid objects and water, with their tests. NeurOne uses it for the IPX4 rating of the headset, tiles and seals and their first-article tests.

Forms: `IEC 60529` · Source: [IEC 60529:1989 (IEC webstore)](https://webstore.iec.ch/en/publication/2447)

### IEC 60601

**IEC 60601, Medical electrical equipment (the series).** The IEC family made of the general standard IEC 60601-1, its collateral standards (60601-1-x) and particular standards (60601-2-x) for basic safety and essential performance. NeurOne documents often write "IEC 60601" for the 42 °C applied-part limit, which is IEC 60601-1's.

Forms: `IEC 60601` · Source: [IEC 60601-1 series (IEC webstore)](https://webstore.iec.ch/en/publication/2603)

### IEC 60601-1

**IEC 60601-1:2005+AMD1:2012+AMD2:2020, Medical electrical equipment — Part 1: General requirements for basic safety and essential performance.** The general safety standard for medical electrical (ME) equipment, covering applied parts, single-fault conditions, temperature limits and protection against hazards. NeurOne takes the 42 °C applied-part surface limit and single-fault reasoning from it, and treats it as an external limit that is never relaxed.

Forms: `IEC 60601-1` · Source: [IEC 60601-1:2005+AMD1:2012+AMD2:2020 CSV (IEC webstore)](https://webstore.iec.ch/en/publication/67497)

### IEC 60601-1-2

**IEC 60601-1-2:2014+AMD1:2020, Medical electrical equipment — Part 1-2: General requirements for basic safety and essential performance — Collateral standard: Electromagnetic disturbances — Requirements and tests.** The EMC collateral standard for ME equipment, setting emission and immunity requirements. NeurOne lists it among the required standards and uses its immunity fields and test levels in the EMF shielding and cavity analyses.

Forms: `IEC 60601-1-2`, `IEC 60601-1-2:2014+A1:2020` · Source: [IEC 60601-1-2:2014+AMD1:2020 CSV (IEC webstore)](https://webstore.iec.ch/en/publication/67554)

### IEC 60601-2-10

**IEC 60601-2-10, Medical electrical equipment — Part 2-10: Particular requirements for the basic safety and essential performance of nerve and muscle stimulators.** The particular standard for electrical nerve and muscle stimulators. NeurOne documents list it as a required standard for the electrical stimulation modalities, notably the T2 cervical VNS accessory.

Forms: `IEC 60601-2-10` · Source: [IEC 60601-2-10:2012+AMD1:2016+AMD2:2023 CSV (IEC webstore)](https://webstore.iec.ch/en/publication/81814)

### IEC 60601-2-37

**IEC 60601-2-37, Medical electrical equipment — Part 2-37: Particular requirements for the basic safety and essential performance of ultrasonic medical diagnostic and monitoring equipment.** The particular standard for diagnostic ultrasound equipment. NeurOne documents cite its 43 °C contact limit only as a precedent for the skin temperature figure.

Forms: `IEC 60601-2-37` · Source: [IEC 60601-2-37:2024 (IEC webstore)](https://webstore.iec.ch/en/publication/78093)

### IEC 60601-2-57

**IEC 60601-2-57, Medical electrical equipment — Part 2-57: Particular requirements for the basic safety and essential performance of non-laser light source equipment intended for therapeutic, diagnostic, monitoring and cosmetic/aesthetic use.** The particular standard for non-laser optical sources from 200 to 3000 nm, classified by IEC 62471 risk group. NeurOne documents apply it to the PBM emitters.

Forms: `IEC 60601-2-57`, `IEC 60601-2-57:2023`, `IEC 60601-2-57:2011` · Source: [IEC 60601-2-57:2023 (IEC webstore)](https://webstore.iec.ch/en/publication/73147)

### IEC 60645-1

**IEC 60645-1:2017, Electroacoustics — Audiometric equipment — Part 1: Equipment for pure-tone and speech audiometry.** The IEC audiometer standard, including bone-vibrator output levels. NeurOne documents cite its clause 6.1.5 for the bone-conduction output ceiling.

Forms: `IEC 60645-1`, `IEC 60645-1:2017` · Source: [IEC 60645-1:2017 (IEC webstore)](https://webstore.iec.ch/en/publication/32370)

### IEC 60825-1

**IEC 60825-1:2014, Safety of laser products — Part 1: Equipment classification and requirements.** The IEC laser safety standard defining laser classes and accessible emission limits. NeurOne documents cite it for laser classification at 1170 nm and as a source of the PBM skin limit.

Forms: `IEC 60825-1`, `IEC 60825-1:2014` · Source: [IEC 60825-1:2014 (IEC webstore)](https://webstore.iec.ch/en/publication/3587)

### IEC 61000

**IEC 61000, Electromagnetic compatibility (EMC) (the series).** The IEC family of basic EMC publications covering environments, limits, and testing and measurement techniques. NeurOne documents cite the family for EMC pre-compliance testing.

Forms: `IEC 61000` · Source: [IEC basic EMC publications](https://www.iec.ch/basic-emc-publications)

### IEC 61000-4-8

**IEC 61000-4-8, Electromagnetic compatibility (EMC) — Part 4-8: Testing and measurement techniques — Power frequency magnetic field immunity test.** The IEC immunity test against 50 Hz and 60 Hz magnetic fields, incorporated by IEC 60601-1-2. NeurOne documents ask whether this test is what actually requires shielding Layer 2 (`OI-BIBEMF-04`).

Forms: `IEC 61000-4-8` · Source: [IEC 61000-4-8:2009 (IEC webstore)](https://webstore.iec.ch/en/publication/4229)

### IEC 61000-4-21

**IEC 61000-4-21, Electromagnetic compatibility (EMC) — Part 4-21: Testing and measurement techniques — Reverberation chamber test methods.** The IEC method for immunity, emission and shielding tests in reverberation chambers. NeurOne documents use its treatment of chamber Q to bound the diffuse field in the helmet cavity.

Forms: `IEC 61000-4-21` · Source: [IEC 61000-4-21:2011 (IEC webstore)](https://webstore.iec.ch/en/publication/4191)

### IEC 61032

**IEC 61032:1997, Protection of persons and equipment by enclosures — Probes for verification.** The IEC standard defining the test probes, including the jointed test finger, used by IEC 60529 and IEC 60601-1. NeurOne documents cite its 12 mm test finger to show that the hub's 6 mm louvre limit is not the finger-probe dimension it was said to be.

Forms: `IEC 61032` · Source: [IEC 61032:1997 (IEC webstore)](https://webstore.iec.ch/en/publication/4336)

### IEC 61672-1

**IEC 61672-1, Electroacoustics — Sound level meters — Part 1: Specifications.** The IEC sound level meter standard, which defines the A and C frequency weightings. NeurOne computes the A-weighting for the audio ceiling from its formula.

Forms: `IEC 61672-1` · Source: [IEC 61672-1:2013 (IEC webstore)](https://webstore.iec.ch/en/publication/5708)

### IEC 61967-4

**IEC 61967-4, Integrated circuits — Measurement of electromagnetic emissions — Part 4: Measurement of conducted emissions — 1 Ω/150 Ω direct coupling method.** The IEC method for measuring conducted emissions from integrated circuits. NeurOne documents cite it only for injection-network practice in the op-amp EMI-rejection characterisation, not as a limit.

Forms: `IEC 61967-4` · Source: [IEC 61967-4:2021 (IEC webstore)](https://webstore.iec.ch/en/publication/64113)

### IEC 62133

**IEC 62133, Secondary cells and batteries containing alkaline or other non-acid electrolytes — Safety requirements for portable sealed secondary cells and batteries.** The IEC safety standard for portable rechargeable cells and batteries (part 2 covers lithium systems). NeurOne lists it as design input `DI-REG-04` for the hub power path and power banks, while noting the USB-C-powered hub carries no battery.

Forms: `IEC 62133` · Source: [IEC 62133-2:2017 (IEC webstore)](https://webstore.iec.ch/en/publication/32662)

### IEC 62304

**IEC 62304:2006+AMD1:2015, Medical device software — Software life cycle processes.** The IEC standard for the development and maintenance of medical device software, including software safety classes A, B and C (§4.3) and SOUP management. NeurOne classifies every software item under it (the safety MCU firmware is Class C, the main processor Class B), and every controlled document carries an IEC 62304 Class field.

Forms: `IEC 62304`, `IEC 62304:2006+AMD1:2015` · Source: [IEC 62304:2006+AMD1:2015 CSV (IEC webstore)](https://webstore.iec.ch/en/publication/22794)

### IEC 62366-1

**IEC 62366-1:2015+AMD1:2020, Medical devices — Part 1: Application of usability engineering to medical devices.** The IEC usability engineering process for medical devices, from use specification to summative evaluation of critical tasks. NeurOne's human factors programme (NP-HFE-001) follows it with the FDA HFE Guidance.

Forms: `IEC 62366-1`, `IEC 62366-1:2015+AMD1:2020`, `IEC 62366-1:2015` · Source: [IEC 62366-1:2015+AMD1:2020 CSV (IEC webstore)](https://webstore.iec.ch/en/publication/67220)

### IEC 62368-1

**IEC 62368-1, Audio/video, information and communication technology equipment — Part 1: Safety requirements.** The hazard-based safety standard for AV and ICT equipment, including clause 10.6 on sound exposure from personal music players. NeurOne documents note that commodity USB-C PD supplies are qualified to it rather than IEC 60601-1 (`OI-PWRSRC-10`), and cite clause 10.6 for the audio ceiling.

Forms: `IEC 62368-1` · Source: [IEC 62368-1:2023 (IEC webstore)](https://webstore.iec.ch/en/publication/69308)

### IEC 62471

**IEC 62471:2006, Photobiological safety of lamps and lamp systems.** The IEC standard for assessing the eye and skin hazards of incoherent optical sources, LEDs included, and assigning risk groups by exposure limits. NeurOne caps visual stimulation at 50% of its exempt-group limit and treats it as an external limit that is never relaxed.

Forms: `IEC 62471`, `IEC 62471:2006` · Source: [IEC 62471:2006 (IEC webstore)](https://webstore.iec.ch/en/publication/7076)

### IEEE 802.3

**IEEE 802.3, IEEE Standard for Ethernet.** The IEEE standard for Ethernet LANs, including its frame check sequence (the CRC-32 polynomial) and physical-layer isolation. NeurOne documents use its reflected CRC-32 for the hex-tile map blob and note that Ethernet isolation is specified by it, not by IEC 60601-1.

Forms: `IEEE 802.3` · Source: [IEEE 802.3-2022](https://standards.ieee.org/ieee/802.3/10422/)

### IEEE 1528

**IEEE 1528, Recommended Practice for Determining the Peak Spatial-Average Specific Absorption Rate (SAR) in the Human Head from Wireless Communications Devices: Measurement Techniques.** The IEEE SAR measurement practice using a tissue-equivalent head phantom. NeurOne documents cite its phantom class for the head phantom fitted in the `EMF-1b` cavity sweep.

Forms: `IEEE 1528` · Source: [IEEE 1528-2013](https://standards.ieee.org/ieee/1528/4418/)

### IEEE 1789

**IEEE 1789-2015, IEEE Recommended Practices for Modulating Current in High-Brightness LEDs for Mitigating Health Risks to Viewers.** The IEEE practice relating LED flicker frequency and modulation depth to low-risk and no-observable-effect regions. NeurOne documents cite it in deciding that goggle LED duty is realised as current only, never by switching.

Forms: `IEEE 1789`, `IEEE 1789-2015` · Source: [IEEE 1789-2015](https://standards.ieee.org/ieee/1789/4479/)

### IEEE 2883

**IEEE 2883-2022, IEEE Standard for Sanitizing Storage.** The IEEE standard for clear, purge and destruct sanitization methods by storage technology, which NIST SP 800-88 Rev 2 refers to. NeurOne documents use it to judge whether eMMC SANITIZE and ERASE purge UHDR at factory reset.

Forms: `IEEE 2883`, `IEEE 2883-2022` · Source: [IEEE 2883-2022](https://standards.ieee.org/ieee/2883/10277/)

### IEEE Std 1619

**IEEE Std 1619, IEEE Standard for Cryptographic Protection of Data on Block-Oriented Storage Devices.** The IEEE standard defining the XTS-AES mode for storage encryption, whose key is two AES keys joined. NeurOne documents cite it for the 64-byte XTS-AES-256 key the UHDR partition needs.

Forms: `IEEE Std 1619` · Source: [IEEE 1619-2025](https://standards.ieee.org/ieee/1619/11552/)

### IPC-2223

**IPC-2223, Sectional Design Standard for Flexible/Rigid-Flexible Printed Boards.** The IPC design standard for flexible circuits, used with IPC-2221, including minimum bend radii. NeurOne documents use its revision D as the bend-radius basis of the flexible shell circuits.

Forms: `IPC-2223D`, `IPC-2223` · Source: [ANSI Webstore, IPC-2223D](https://webstore.ansi.org/standards/ipc/ipc2223d2016)

### ISO 179

**ISO 179, Plastics — Determination of Charpy impact properties.** The ISO Charpy impact test for plastics (part 1 non-instrumented, part 2 instrumented). NeurOne documents cite it for the notched impact requirement on the PC/ABS shell bosses.

Forms: `ISO 179` · Source: [ISO 179-1](https://www.iso.org/standard/91071.html)

### ISO 389-1

**ISO 389-1:2017, Acoustics — Reference zero for the calibration of audiometric equipment — Part 1: Reference equivalent threshold sound pressure levels for pure tones and supra-aural earphones.** The ISO reference hearing threshold for earphone (air-conduction) audiometry. NeurOne documents use it with ISO 389-7 as the air-path reference when carrying the audio ceiling to the bone path.

Forms: `ISO 389-1`, `ISO 389-1:2017` · Source: [ISO 389-1:2017](https://www.iso.org/standard/69855.html)

### ISO 389-3

**ISO 389-3:2016, Acoustics — Reference zero for the calibration of audiometric equipment — Part 3: Reference equivalent threshold vibratory force levels for pure tones and bone vibrators.** The ISO reference hearing threshold for bone-conduction audiometry, normative at the mastoid. NeurOne sets the bone-conduction output ceiling (`REQ-AUDIO-21`) against its thresholds.

Forms: `ISO 389-3`, `ISO 389-3:2016`, `ISO 389-3:1994` · Source: [ISO 389-3:2016](https://www.iso.org/standard/59759.html)

### ISO 389-7

**ISO 389-7:2019, Acoustics — Reference zero for the calibration of audiometric equipment — Part 7: Reference threshold of hearing under free-field and diffuse-field listening conditions.** The ISO reference hearing threshold for binaural listening in free and diffuse fields. NeurOne documents cite it with ISO 389-1 for the air-path reference of the audio ceiling.

Forms: `ISO 389-7`, `ISO 389-7:2019` · Source: [ISO 389-7:2019](https://www.iso.org/standard/77365.html)

### ISO 1856

**ISO 1856, Flexible cellular polymeric materials — Determination of compression set.** The ISO method for measuring compression set of foams. NeurOne documents name it as one source of the foam compression-set figure that a measurement-triggered audio cup cushion prompt would need.

Forms: `ISO 1856` · Source: [ISO 1856:2018](https://www.iso.org/standard/70213.html)

### ISO 3166-1

**ISO 3166-1, Codes for the representation of names of countries and their subdivisions — Part 1: Country code.** The ISO standard for two-letter, three-letter and numeric country codes. NeurOne's warranty registry keys a "market" by its alpha-2 code.

Forms: `ISO 3166-1` · Source: [ISO 3166-1:2020](https://www.iso.org/standard/72482.html)

### ISO 3166-2

**ISO 3166-2, Codes for the representation of names of countries and their subdivisions — Part 2: Country subdivision code.** The ISO standard for codes of states, provinces and other subdivisions, built on the ISO 3166-1 alpha-2 code. NeurOne documents weigh it for warranty retention periods set below country level.

Forms: `ISO 3166-2` · Source: [ISO 3166-2:2020](https://www.iso.org/standard/72483.html)

### ISO 5349

**ISO 5349, Mechanical vibration — Measurement and evaluation of human exposure to hand-transmitted vibration.** The ISO method for assessing hand-arm vibration exposure. NeurOne documents list it among sources not yet read for vibrotactile exposure limits.

Forms: `ISO 5349` · Source: [ISO 5349-1:2001](https://www.iso.org/standard/32355.html)

### ISO 8601

**ISO 8601, Date and time — Representations for information interchange.** The ISO format for dates, times, durations and week numbers. NeurOne documents use it for date fields, API timestamps and the 7-day anonymization windows.

Forms: `ISO 8601` · Source: [ISO 8601-1:2019](https://www.iso.org/standard/70907.html)

### ISO 9241-391

**ISO 9241-391:2016, Ergonomics of human-system interaction — Part 391: Requirements, analysis and compliance test methods for the reduction of photosensitive seizures.** The ISO standard on flashing and patterned images that can trigger photosensitive seizures. NeurOne documents cite its treatment of flashing above 65 per second as safe in setting the upper edge of the goggles' photic-driving refusal band.

Forms: `ISO 9241-391` · Source: [ISO 9241-391:2016](https://www.iso.org/standard/56350.html)

### ISO 10993

**ISO 10993, Biological evaluation of medical devices (the series).** The ISO family for evaluating the biocompatibility of device materials within a risk management process. NeurOne documents require it for every skin-contact material (electrodes, silicone, PDMS windows).

Forms: `ISO 10993` · Source: [ISO catalogue, ICS 11.100.20 (biological evaluation of medical devices)](https://www.iso.org/ics/11.100.20/x/)

### ISO 10993-1

**ISO 10993-1, Biological evaluation of medical devices — Part 1: Requirements and general principles for the evaluation of biological safety within a risk management process.** The framework part that decides which biological tests a device needs from its contact type and duration. NeurOne plans its risk-based biocompatibility assessment of contact materials under it.

Forms: `ISO 10993-1` · Source: [ISO 10993-1](https://www.iso.org/standard/10993-1)

### ISO 10993-5

**ISO 10993-5:2009, Biological evaluation of medical devices — Part 5: Tests for in vitro cytotoxicity.** The ISO cytotoxicity test methods for device materials and extracts. NeurOne requires an ISO 10993-5 certificate for skin-contact parts such as silicone covers and electrode tips.

Forms: `ISO 10993-5` · Source: [ISO 10993-5:2009](https://www.iso.org/standard/36406.html)

### ISO 13485

**ISO 13485:2016, Medical devices — Quality management systems — Requirements for regulatory purposes.** The quality management system standard for medical device organizations, incorporated by reference into 21 CFR Part 820. NeurOne's QMS is built to it, and its design, feedback and improvement clauses are cited throughout the DHF.

Forms: `ISO 13485`, `ISO 13485:2016` · Source: [ISO 13485:2016](https://www.iso.org/standard/59752.html)

### ISO 14971

**ISO 14971:2019, Medical devices — Application of risk management to medical devices.** The risk management process for medical devices: hazard identification, risk estimation and evaluation, risk control and post-production monitoring. NeurOne's risk management file follows it, and removing a safety control is an ISO 14971 decision, never an edit.

Forms: `ISO 14971`, `ISO 14971:2019` · Source: [ISO 14971:2019](https://www.iso.org/standard/72704.html)

### ISO 17049

**ISO 17049:2013, Accessible design — Application of braille on signage, equipment and appliances.** The ISO standard for braille dimensions and materials on products. NeurOne documents use its braille cell size to show braille does not fit between tile sockets, so tactile marking follows module type.

Forms: `ISO 17049`, `ISO 17049:2013` · Source: [ISO 17049:2013](https://www.iso.org/standard/58086.html)

### ISO 17664-1

**ISO 17664-1:2021, Processing of health care products — Information to be provided by the medical device manufacturer for the processing of medical devices — Part 1: Critical and semi-critical medical devices.** The ISO standard for the reprocessing information a manufacturer gives. NeurOne documents raise it as a possible basis for the cleaning instructions in the IFU, its scope still unconfirmed.

Forms: `ISO 17664-1`, `ISO 17664-1:2021` · Source: [ISO 17664-1:2021](https://www.iso.org/standard/81720.html)

### ISO 21542

**ISO 21542:2021, Building construction — Accessibility and usability of the built environment.** The ISO standard for accessible buildings, including tactile wayfinding. NeurOne documents cite its tactile wayfinding clause as precedent for tactile marking on the helmet.

Forms: `ISO 21542`, `ISO 21542:2021` · Source: [ISO 21542:2021](https://www.iso.org/standard/71860.html)

### ISO/IEC 17025

**ISO/IEC 17025:2017, General requirements for the competence of testing and calibration laboratories.** The standard laboratories are accredited against. NeurOne requires ISO 17025 accreditation of the laboratory that runs its IEC 60601-1, IEC 62471 and EMC tests.

Forms: `ISO 17025` · Source: [ISO/IEC 17025:2017](https://www.iso.org/standard/66912.html)

### ISO/IEC 18004

**ISO/IEC 18004, Information technology — Automatic identification and data capture techniques — QR Code bar code symbology specification.** The QR code standard. NeurOne documents cite it as the symbology the `qrcodegen` crate implements for showing a public key.

Forms: `ISO/IEC 18004` · Source: [ISO/IEC 18004:2024](https://www.iso.org/standard/83389.html)

### ISO/IEC 20008-2

**ISO/IEC 20008-2:2013, Information technology — Security techniques — Anonymous digital signatures — Part 2: Mechanisms using a group public key.** The standard for group signatures that prove membership without revealing the signer. NeurOne documents weigh it as an alternative to Privacy Pass tokens for proving a research extract came from a genuine device.

Forms: `ISO/IEC 20008-2` · Source: [ISO/IEC 20008-2:2013](https://www.iso.org/standard/56916.html)

### ISO/IEC 27040

**ISO/IEC 27040, Information technology — Security techniques — Storage security.** The standard for protecting stored data, including sanitization and cryptographic erase. NeurOne documents cite it, as NIST SP 800-88 Rev 2 quotes it, on destroying every copy of a key for a cryptographic erase.

Forms: `ISO/IEC 27040` · Source: [ISO/IEC 27040:2024](https://www.iso.org/standard/80194.html)

### ISO/IEC 80001-1

**IEC 80001-1:2021, Application of risk management for IT-networks incorporating medical devices — Part 1: Safety, effectiveness and security in the implementation and use of connected medical devices or connected health software.** The standard for risk management when health software and devices are connected to IT networks. NeurOne documents list it for the T2 HIPAA cloud.

Forms: `ISO/IEC 80001-1` · Source: [IEC 80001-1:2021 (IEC webstore)](https://webstore.iec.ch/en/publication/34263)

### ITU-R BT.1702

**Recommendation ITU-R BT.1702, Guidance for the reduction of photosensitive epileptic seizures caused by television.** The broadcast rule limiting flashes and patterns on screen. NeurOne documents cite its 3-flashes-per-second rule as an acceptable-risk screen rule, not a safe level for full-field goggles.

Forms: `ITU-R BT.1702` · Source: [ITU-R BT.1702](https://www.itu.int/rec/R-REC-BT.1702)

### ITU-T H.870

**Recommendation ITU-T H.870, Guidelines for safe listening devices/systems (WHO–ITU).** The joint WHO–ITU standard for sound dose measurement and limits in personal audio devices. NeurOne documents cite it as a basis for the audio output ceiling.

Forms: `H.870` · Source: [ITU-T H.870](https://www.itu.int/rec/T-REC-H.870)

### NIOSH 98-126

**NIOSH Publication 98-126, Criteria for a Recommended Standard: Occupational Noise Exposure.** NIOSH's recommended exposure limit of 85 dBA over 8 hours with a 3 dB exchange rate. NeurOne documents cite it as a verified basis for the audio output ceiling.

Forms: `NIOSH 98-126`, `NIOSH Pub. 98-126` · Source: [NIOSH 98-126](https://www.cdc.gov/niosh/publications/numbered/98-126.html)

### NIST SP 800-38B

**NIST SP 800-38B, Recommendation for Block Cipher Modes of Operation: the CMAC Mode for Authentication.** The NIST specification of CMAC. NeurOne documents cite it for the PRF of the RPMB key derivation.

Forms: `NIST SP 800-38B`, `SP 800-38B` · Source: [NIST SP 800-38B](https://doi.org/10.6028/NIST.SP.800-38B)

### NIST SP 800-38D

**NIST SP 800-38D, Recommendation for Block Cipher Modes of Operation: Galois/Counter Mode (GCM) and GMAC.** The NIST specification of AES-GCM, including its limits on nonce reuse under one key. NeurOne documents cite it for how many seals one key may make in the apps' AES-GCM storage.

Forms: `NIST SP 800-38D` · Source: [NIST SP 800-38D](https://csrc.nist.gov/pubs/sp/800/38/d/final)

### NIST SP 800-38E

**NIST SP 800-38E, Recommendation for Block Cipher Modes of Operation: The XTS-AES Mode for Confidentiality on Storage Devices.** NIST's approval of the IEEE Std 1619 XTS-AES mode. NeurOne documents cite it for the 64-byte key that XTS-AES-256 encryption of the UHDR partition requires.

Forms: `NIST SP 800-38E` · Source: [NIST SP 800-38E](https://csrc.nist.gov/pubs/sp/800/38/e/final)

### NIST SP 800-52

**NIST SP 800-52 Rev. 2, Guidelines for the Selection, Configuration, and Use of Transport Layer Security (TLS) Implementations.** NIST's TLS configuration guidance. NeurOne documents cite it in the privacy analysis of transport security.

Forms: `NIST SP 800-52r2` · Source: [NIST SP 800-52 Rev. 2](https://csrc.nist.gov/pubs/sp/800/52/r2/final)

### NIST SP 800-57

**NIST SP 800-57 Part 1, Recommendation for Key Management: Part 1 – General.** NIST's key management guidance, including the security strength of each algorithm and key size. NeurOne takes the 128-bit security strength of the recovery code from it.

Forms: `NIST SP 800-57` · Source: [NIST SP 800-57 Part 1 Rev. 5](https://csrc.nist.gov/pubs/sp/800/57/pt1/r5/final)

### NIST SP 800-63B

**NIST SP 800-63B, Digital Identity Guidelines: Authentication and Authenticator Management.** NIST's requirements for authenticators, multi-factor authentication and rate limiting of failed attempts (revision 4 superseded revision 3). NeurOne documents cite it for the UHDR unlock lockout and for multi-factor sign-in to analytics accounts.

Forms: `NIST SP 800-63B`, `NIST SP 800-63B-4`, `NIST SP 800-63B-3` · Source: [NIST SP 800-63B-4](https://csrc.nist.gov/pubs/sp/800/63/b/4/final)

### NIST SP 800-88

**NIST SP 800-88, Guidelines for Media Sanitization.** NIST's clear, purge and destroy guidance for media sanitization; Rev 1 was withdrawn in 2025 and Rev 2 refers technology-specific purge techniques to IEEE 2883. NeurOne documents cite it for the eMMC SANITIZE in a full factory reset that removes residual UHDR.

Forms: `NIST SP 800-88`, `NIST SP 800-88r2`, `NIST SP 800-88r1`, `SP 800-88` · Source: [NIST SP 800-88 Rev. 2](https://csrc.nist.gov/pubs/sp/800/88/r2/final)

### NIST SP 800-90A

**NIST SP 800-90A, Recommendation for Random Number Generation Using Deterministic Random Bit Generators.** NIST's approved DRBG designs. NeurOne documents raise an SP 800-90A DRBG as a possible stage between the hardware TRNG and the keys it feeds.

Forms: `SP 800-90A` · Source: [NIST SP 800-90A Rev. 1](https://csrc.nist.gov/pubs/sp/800/90/a/r1/final)

### NIST SP 800-90B

**NIST SP 800-90B, Recommendation for the Entropy Sources Used for Random Bit Generation.** NIST's requirements and health tests for entropy sources. NeurOne draws the warranty token and other secrets from the STM32N657's TRNG, whose hardware runs SP 800-90B health tests on its noise.

Forms: `NIST SP 800-90B`, `SP 800-90B` · Source: [NIST SP 800-90B](https://csrc.nist.gov/pubs/sp/800/90/b/final)

### NIST SP 800-108

**NIST SP 800-108 Rev. 1, Recommendation for Key Derivation Using Pseudorandom Functions.** The NIST key-derivation functions built on HMAC, CMAC or KMAC, in counter, feedback and double-pipeline modes. NeurOne derives each helmet's RPMB key with its §4.1 counter mode over CMAC-AES-128.

Forms: `NIST SP 800-108`, `SP 800-108`, `SP 800-108r1` · Source: [NIST SP 800-108r1-upd1](https://doi.org/10.6028/NIST.SP.800-108r1-upd1)

### NIST SP 800-121

**NIST SP 800-121, Guide to Bluetooth Security.** NIST's guidance on Bluetooth pairing methods and their security. NeurOne documents cite it, unverified, on which Bluetooth LE pairing methods resist man-in-the-middle attack.

Forms: `NIST SP 800-121` · Source: [NIST SP 800-121 Rev. 2](https://csrc.nist.gov/pubs/sp/800/121/r2/upd1/final)

### NIST SP 800-132

**NIST SP 800-132, Recommendation for Password-Based Key Derivation: Part 1: Storage Applications.** NIST's guidance on deriving storage keys from passwords. NeurOne documents cite it in the privacy analysis of the user-held UHDR key scheme.

Forms: `NIST SP 800-132` · Source: [NIST SP 800-132](https://csrc.nist.gov/pubs/sp/800/132/final)

### NIST SP 800-226

**NIST SP 800-226, Guidelines for Evaluating Differential Privacy Guarantees.** NIST's guidance for evaluating differential privacy claims. NeurOne documents cite it for the differential privacy test of anonymized research extracts.

Forms: `NIST SP 800-226` · Source: [NIST SP 800-226](https://csrc.nist.gov/pubs/sp/800/226/final)

### Photobiomodulation (PBM) Devices — Premarket Notification [510(k)] Submissions

**Photobiomodulation (PBM) Devices — Premarket Notification [510(k)] Submissions (FDA draft guidance, 2023).** FDA's draft recommendations on testing, clinical data and labeling for 510(k)s of PBM (low-level light therapy) devices. NeurOne documents cite it in the PBM irradiance bibliography.

Forms: `Photobiomodulation (PBM) Devices — Premarket Notification [510(k)] Submissions` · Source: [FDA draft guidance](https://www.fda.gov/regulatory-information/search-fda-guidance-documents/photobiomodulation-pbm-devices-premarket-notification-510k-submissions)

### Regulation (EU) 2017/745

**Regulation (EU) 2017/745 on medical devices (EU MDR).** The EU regulation governing medical devices, their classification, conformity assessment, CE marking and vigilance; its Annex XVI brings certain products without a medical purpose, including transcranial brain stimulation, into scope. NeurOne documents use it for T2's EU route and for whether T1's electrical stimulation falls under Annex XVI.

Forms: `Regulation (EU) 2017/745` · Source: [EUR-Lex, Regulation (EU) 2017/745](https://eur-lex.europa.eu/eli/reg/2017/745/oj/eng/pdf)

### Regulation (EU) 2022/2346

**Commission Implementing Regulation (EU) 2022/2346 laying down common specifications for the groups of products without an intended medical purpose listed in Annex XVI to Regulation (EU) 2017/745.** It sets the safety specifications for Annex XVI products, with brain-stimulation equipment in Annex VII. NeurOne documents cite it in deciding whether T1 with BES/tACS or tDCS is in EU MDR scope.

Forms: `Regulation (EU) 2022/2346` · Source: [EUR-Lex, Implementing Regulation (EU) 2022/2346](https://eur-lex.europa.eu/legal-content/EN/TXT/?uri=CELEX%3A32022R2346)

### Regulation (EU) 2022/2347

**Commission Implementing Regulation (EU) 2022/2347 laying down rules for the reclassification of groups of certain active products without an intended medical purpose.** It reclassifies Annex XVI active products, placing brain-stimulation equipment in Class III. NeurOne documents cite it for T1's likely class if it is in EU MDR scope.

Forms: `Regulation (EU) 2022/2347` · Source: [EUR-Lex, Implementing Regulation (EU) 2022/2347](https://eur-lex.europa.eu/eli/reg_impl/2022/2347/oj/eng)

### Regulation (EU) 2023/988

**Regulation (EU) 2023/988 on general product safety (GPSR).** The EU regulation on consumer product safety, accident reporting through the Safety Business Gateway, and recalls. NeurOne documents apply it to T1 in the EU if T1 is outside the MDR.

Forms: `Regulation (EU) 2023/988` · Source: [EUR-Lex, Regulation (EU) 2023/988](https://eur-lex.europa.eu/eli/reg/2023/988/oj/eng)

### Regulation (EU) 2023/2854

**Regulation (EU) 2023/2854 on harmonised rules on fair access to and use of data (Data Act).** The EU regulation giving users of connected products access to the data those products generate. NeurOne documents ask counsel whether the helmet is a connected product under it.

Forms: `Regulation (EU) 2023/2854` · Source: [EUR-Lex, Regulation (EU) 2023/2854](https://eur-lex.europa.eu/eli/reg/2023/2854/oj/eng)

### Regulation (EU) 2024/1435

**Commission Implementing Regulation (EU) 2024/1435 establishing the template for a recall notice under Regulation (EU) 2023/988.** It fixes the form of a written product safety recall notice to consumers. NeurOne documents cite it for T1 recall notices if the GPSR applies.

Forms: `Regulation (EU) 2024/1435` · Source: [EUR-Lex, Implementing Regulation (EU) 2024/1435](https://eur-lex.europa.eu/eli/reg_impl/2024/1435/oj/eng)

### RFC 1321

**RFC 1321, The MD5 Message-Digest Algorithm.** The IETF specification of the MD5 hash, no longer fit for security use. NeurOne code uses MD5 only for name-based (version 3) UUIDs, which is not a security use.

Forms: `RFC 1321` · Source: [RFC 1321](https://www.rfc-editor.org/rfc/rfc1321.html)

### RFC 1918

**RFC 1918, Address Allocation for Private Internets.** The IETF reservation of private IPv4 address ranges. NeurOne's link checker refuses hosts in these ranges along with loopback and other non-public addresses.

Forms: `RFC1918` · Source: [RFC 1918](https://www.rfc-editor.org/rfc/rfc1918.html)

### RFC 2104

**RFC 2104, HMAC: Keyed-Hashing for Message Authentication.** The IETF specification of HMAC. NeurOne documents cite it for the HMAC constructions in the apps and the bootloader's RPMB authentication.

Forms: `RFC 2104` · Source: [RFC 2104](https://www.rfc-editor.org/rfc/rfc2104.html)

### RFC 3986

**RFC 3986, Uniform Resource Identifier (URI): Generic Syntax.** The IETF definition of URI syntax. NeurOne's link checker uses its scheme rule to tell absolute addresses from relative ones.

Forms: `RFC 3986` · Source: [RFC 3986](https://www.rfc-editor.org/rfc/rfc3986.html)

### RFC 4122

**RFC 4122, A Universally Unique IDentifier (UUID) URN Namespace.** The IETF specification of UUIDs and their versions, since obsoleted by RFC 9562. NeurOne uses its name-based UUIDs, for example a warranty-derived UUID that must agree across platforms.

Forms: `RFC 4122` · Source: [RFC 4122](https://www.rfc-editor.org/rfc/rfc4122.html)

### RFC 4231

**RFC 4231, Identifiers and Test Vectors for HMAC-SHA-224, HMAC-SHA-256, HMAC-SHA-384, and HMAC-SHA-512.** The IETF test vectors for HMAC-SHA-2. NeurOne checks its HMAC-SHA-256 implementations against them.

Forms: `RFC 4231` · Source: [RFC 4231](https://www.rfc-editor.org/rfc/rfc4231.html)

### RFC 4331

**RFC 4331, Quota and Size Properties for Distributed Authoring and Versioning (DAV) Collections.** The IETF WebDAV quota properties. NeurOne's WebDAV cloud store reads its available-bytes property, which a server may omit.

Forms: `RFC 4331` · Source: [RFC 4331](https://www.rfc-editor.org/rfc/rfc4331.html)

### RFC 4493

**RFC 4493, The AES-CMAC Algorithm.** The IETF specification of CMAC over AES-128, with test vectors the same as NIST SP 800-38B's. NeurOne checks the CMAC of the RPMB key derivation against them.

Forms: `RFC 4493` · Source: [RFC 4493](https://www.rfc-editor.org/rfc/rfc4493.html)

### RFC 4918

**RFC 4918, HTTP Extensions for Web Distributed Authoring and Versioning (WebDAV).** The IETF WebDAV protocol. NeurOne's WebDAV cloud backup store is written against it.

Forms: `RFC 4918` · Source: [RFC 4918](https://www.rfc-editor.org/rfc/rfc4918.html)

### RFC 5321

**RFC 5321, Simple Mail Transfer Protocol.** The IETF SMTP specification, including the size limits of an email address. NeurOne's onboarding contact field takes its address length limit from it.

Forms: `RFC 5321` · Source: [RFC 5321](https://www.rfc-editor.org/rfc/rfc5321.html)

### RFC 5869

**RFC 5869, HMAC-based Extract-and-Expand Key Derivation Function (HKDF).** The IETF specification of HKDF. NeurOne derives keys with HKDF, for example within HPKE and the apps' sealed storage.

Forms: `RFC 5869` · Source: [RFC 5869](https://www.rfc-editor.org/rfc/rfc5869.html)

### RFC 6455

**RFC 6455, The WebSocket Protocol.** The IETF WebSocket specification, including the Origin header as the server's protection against cross-origin pages. NeurOne's simulator WebSocket server checks the origin under it.

Forms: `RFC 6455` · Source: [RFC 6455](https://www.rfc-editor.org/rfc/rfc6455.html)

### RFC 6585

**RFC 6585, Additional HTTP Status Codes.** The IETF definition of status codes including 429 Too Many Requests. NeurOne's cloud stores treat a 429 as an answer to retry later.

Forms: `RFC 6585` · Source: [RFC 6585](https://www.rfc-editor.org/rfc/rfc6585.html)

### RFC 6749

**RFC 6749, The OAuth 2.0 Authorization Framework.** The IETF OAuth 2.0 specification, including the authorization-code flow and its error codes. NeurOne's cloud sign-in follows it and names a provider's error only as one of its fixed kinds.

Forms: `RFC 6749` · Source: [RFC 6749](https://www.rfc-editor.org/rfc/rfc6749.html)

### RFC 6761

**RFC 6761, Special-Use Domain Names.** The IETF reservation of special-use names such as `.invalid`. NeurOne's default OAuth redirect host uses a reserved name so that it never resolves.

Forms: `RFC 6761` · Source: [RFC 6761](https://www.rfc-editor.org/rfc/rfc6761.html)

### RFC 7231

**RFC 7231, Hypertext Transfer Protocol (HTTP/1.1): Semantics and Content.** The IETF HTTP/1.1 semantics, since obsoleted by RFC 9110. NeurOne's WebDAV store cites it for the status codes a PUT returns.

Forms: `RFC 7231` · Source: [RFC 7231](https://www.rfc-editor.org/rfc/rfc7231.html)

### RFC 7232

**RFC 7232, Hypertext Transfer Protocol (HTTP/1.1): Conditional Requests.** The IETF HTTP conditional requests, since obsoleted by RFC 9110. NeurOne's WebDAV store uses `If-None-Match: *` from it so a claim file is never overwritten.

Forms: `RFC 7232` · Source: [RFC 7232](https://www.rfc-editor.org/rfc/rfc7232.html)

### RFC 7239

**RFC 7239, Forwarded HTTP Extension.** The IETF `Forwarded` header that carries client addresses through proxies. NeurOne's privacy analysis checks whether the server edges strip it from logs.

Forms: `RFC 7239` · Source: [RFC 7239](https://www.rfc-editor.org/rfc/rfc7239.html)

### RFC 7617

**RFC 7617, The 'Basic' HTTP Authentication Scheme.** The IETF Basic authentication scheme. NeurOne's WebDAV login sends Basic credentials as it specifies.

Forms: `RFC 7617` · Source: [RFC 7617](https://www.rfc-editor.org/rfc/rfc7617.html)

### RFC 7636

**RFC 7636, Proof Key for Code Exchange by OAuth Public Clients (PKCE).** The IETF extension that protects the OAuth authorization code of public clients. NeurOne's cloud sign-in uses PKCE and checks it against the RFC's test vector.

Forms: `RFC 7636` · Source: [RFC 7636](https://www.rfc-editor.org/rfc/rfc7636.html)

### RFC 8030

**RFC 8030, Generic Event Delivery Using HTTP Push.** The IETF Web Push protocol. NeurOne documents cite it among the push channels considered for the research portal, with RFC 8291 and RFC 8292.

Forms: `RFC 8030` · Source: [RFC 8030](https://www.rfc-editor.org/rfc/rfc8030.html)

### RFC 8032

**RFC 8032, Edwards-Curve Digital Signature Algorithm (EdDSA).** The IETF specification of Ed25519 and Ed448 signatures. NeurOne signs and verifies session protocols, descriptors and tier identity records with Ed25519 under it.

Forms: `RFC 8032` · Source: [RFC 8032](https://www.rfc-editor.org/rfc/rfc8032.html)

### RFC 8252

**RFC 8252, OAuth 2.0 for Native Apps.** The IETF best practice for OAuth in native apps: the system browser, loopback or claimed redirects, and PKCE. NeurOne's cloud sign-in follows it, accepting only a `127.0.0.1` loopback redirect on desktop.

Forms: `RFC 8252` · Source: [RFC 8252](https://www.rfc-editor.org/rfc/rfc8252.html)

### RFC 8291

**RFC 8291, Message Encryption for Web Push.** The IETF encryption of Web Push payloads. NeurOne documents list it with RFC 8030 as part of the open Web Push route.

Forms: `RFC 8291` · Source: [RFC 8291](https://www.rfc-editor.org/rfc/rfc8291.html)

### RFC 8292

**RFC 8292, Voluntary Application Server Identification (VAPID) for Web Push.** The IETF scheme by which a push sender identifies itself. NeurOne documents list it with RFC 8030 as part of the open Web Push route.

Forms: `RFC 8292` · Source: [RFC 8292](https://www.rfc-editor.org/rfc/rfc8292.html)

### RFC 8446

**RFC 8446, The Transport Layer Security (TLS) Protocol Version 1.3.** The IETF TLS 1.3 specification. NeurOne documents cite it for the transport protection of the fleet ingest.

Forms: `RFC 8446` · Source: [RFC 8446](https://www.rfc-editor.org/rfc/rfc8446.html)

### RFC 8785

**RFC 8785, JSON Canonicalization Scheme (JCS).** The IETF canonical form of JSON, so that key order does not change a hash or signature. NeurOne's simulator signs session-start descriptors over their RFC 8785 form.

Forms: `RFC 8785` · Source: [RFC 8785](https://www.rfc-editor.org/rfc/rfc8785.html)

### RFC 9106

**RFC 9106, Argon2 Memory-Hard Function for Password Hashing and Proof-of-Work Applications.** The IETF specification of Argon2. NeurOne derives the phone-migration bundle key with Argon2id and checks it against the RFC's test vector.

Forms: `RFC 9106` · Source: [RFC 9106](https://www.rfc-editor.org/rfc/rfc9106.html)

### RFC 9110

**RFC 9110, HTTP Semantics.** The IETF HTTP semantics that obsolete RFC 7231 and RFC 7232. NeurOne's cloud stores cite it for 408 as an answer to retry later.

Forms: `RFC 9110` · Source: [RFC 9110](https://www.rfc-editor.org/rfc/rfc9110.html)

### RFC 9180

**RFC 9180, Hybrid Public Key Encryption (HPKE).** The IETF scheme for encrypting to a recipient's public key, here DHKEM(X25519, HKDF-SHA256) with AES-128-GCM. NeurOne seals SHDR uploads and analytics events with HPKE, tested against the RFC's vectors.

Forms: `RFC 9180` · Source: [RFC 9180](https://www.rfc-editor.org/rfc/rfc9180.html)

### RFC 9285

**RFC 9285, The Base45 Data Encoding.** The IETF encoding of bytes into the 45 characters of the QR alphanumeric set. NeurOne writes the patient salt card's bytes in it, so its QR code uses the alphanumeric mode.

Forms: `RFC 9285` · Source: [RFC 9285](https://www.rfc-editor.org/rfc/rfc9285.html)

### RFC 9382

**RFC 9382, SPAKE2, a Password-Authenticated Key Exchange.** The IETF SPAKE2 PAKE. NeurOne's phone-to-phone migration link runs SPAKE2 with the 8-digit code as the password.

Forms: `RFC 9382` · Source: [RFC 9382](https://www.rfc-editor.org/rfc/rfc9382.html)

### RFC 9383

**RFC 9383, SPAKE2+, an Augmented Password-Authenticated Key Exchange (PAKE) Protocol.** The augmented SPAKE2 in which the verifier holds a record, not the password. NeurOne documents weigh it for the helmet secure-channel design.

Forms: `RFC 9383` · Source: [RFC 9383](https://www.rfc-editor.org/rfc/rfc9383.html)

### RFC 9458

**RFC 9458, Oblivious HTTP.** The IETF protocol in which a relay run by another party forwards encrypted requests so that the gateway never sees the sender's address. NeurOne sends SHDR fleet uploads and app analytics through an Oblivious HTTP relay.

Forms: `RFC 9458` · Source: [RFC 9458](https://www.rfc-editor.org/rfc/rfc9458.html)

### RFC 9474

**RFC 9474, RSA Blind Signatures.** The IETF blind RSA signature scheme. NeurOne's research token issuer blind-signs Privacy Pass tokens with it, so it cannot link a spent token to the device it issued it to.

Forms: `RFC 9474` · Source: [RFC 9474](https://www.rfc-editor.org/rfc/rfc9474.html)

### RFC 9576

**RFC 9576, The Privacy Pass Architecture.** The IETF architecture for anonymous authorization tokens. NeurOne uses Privacy Pass tokens to prove a research extract came from a genuine device without identifying it.

Forms: `RFC 9576` · Source: [RFC 9576](https://www.rfc-editor.org/rfc/rfc9576.html)

### RFC 9578

**RFC 9578, Privacy Pass Issuance Protocols.** The IETF protocols for issuing Privacy Pass tokens. NeurOne's research token issuance follows it.

Forms: `RFC 9578` · Source: [RFC 9578](https://www.rfc-editor.org/rfc/rfc9578.html)

### SMPTE ST 2095-1

**SMPTE ST 2095-1, Cinema Sound — Calibration Reference Wideband Digital Pink Noise Signal.** The SMPTE definition of a calibration pink noise signal. NeurOne documents use its band and crest factor in sizing the audio headroom.

Forms: `SMPTE ST 2095-1`, `SMPTE ST 2095-1:2023` · Source: [SMPTE 2095 documents](https://pub.smpte.org/doc/2095/)

### UL 94

**UL 94, Standard for Tests for Flammability of Plastic Materials for Parts in Devices and Appliances.** The UL flammability test and rating scheme for plastics (HB, V-0, V-1, V-2, 5VA, 5VB). NeurOne specifies UL 94 V-0 PC/ABS for the shell bosses and tile bodies.

Forms: `UL 94`, `UL94` · Source: [UL, combustion (fire) tests for plastics](https://www.ul.com/services/combustion-fire-tests-plastics)

### WHO EHC 238

**WHO Environmental Health Criteria 238, Extremely Low Frequency Fields (2007).** The WHO monograph assessing the health effects of ELF electric and magnetic fields. NeurOne documents cite it in the EMF bibliography that bounds what the shielding stack may claim.

Forms: `WHO EHC 238` · Source: [WHO EHC 238](https://www.who.int/publications/i/item/9789241572385)
