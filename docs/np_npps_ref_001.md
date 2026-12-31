# NPPS Language Reference

**Project:** NeurOne

**Document:** NP-NPPS-REF-001

**Revision:** 91

**Date:** 2026-12-30

**Status:** ACTIVE

**Effective Date:** 2026-07-17

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** NP-NPPS-GRAM-001 Rev 2 (`npps/grammar/npps.peggy`); [NP-HEX-ZM-001](np_hex_zm_001.md) (module redesign)

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** —

---

> **Rev 2 (2026-07-17) — module-set zones, conditions, references, one namespace.** With the hexagonal module redesign (NP-HEX-ZM-001) a *zone* is no longer a fixed hardware index — it is a **named set of modules**, and nothing more. Several predefined sets happen to correspond to anatomical lobes, but that is a property of how their author chose the membership, not a concept any code models: the firmware lobe/hemisphere assignment, the eight-entry predefined-lobe-group table and the `NP_GROUP_KIND_LOBE` query were all retired outright (OI-HUB-C14 — see the header of `firmware/hub_control/include/np_module_map.h`). Rev 2 adds top-level `zone` blocks (**14** predefined zones in `00-zones.npps` + user-defined), top-level `condition` blocks (condition name → external definition link), protocol `conditions` and `references` fields, and the single-namespace / whole-directory loading model (§1.6). Legacy `zones: all|front|rear` and `zones: [0,1]` numeric forms still parse.
>
> **Rev 3 (2026-08-23) — new §12 Keyword dictionary. No language change.** One alphabetical table documenting every keyword the language recognises — not just the metadata fields: the five top-level block keywords, `layer`, the fifteen modality block keywords, all field names (metadata, modality parameter, interval, layer, limits, zone, condition), every enumerated value (bands, waveforms, HRV and TMS protocols, visual modes, montages, references, targets, conflict-resolution and limits levels, `until_end`, the thirteen element types, the three `wavelength` values), the boolean literals and the unit suffixes. Placed immediately after the grammar summary so the grammar's production names and the dictionary's entries read together; the alias/canonical pairs from §4 appear as separate rows because both spellings are accepted in source. Nothing in §§1–11 was edited and no grammar, parser or predefined file was touched. The old §12 (*Predefined protocol coverage*) is renumbered **§13**.
>
> **Rev 4 (2026-08-23) — three toolchain discrepancies found while compiling §12, now fixed.** (i) `npps.peggy` carried two modality types **no other component recognised** — `hrv_biofeedback` and `pbm`; a file using either parsed under the PEG grammar and then yielded a null modality in every consumer. Removed (NP-NPPS-GRAM-001 Rev 3); both were already expressible as `vns_hrv`'s `hrv_protocol` and `pbm_transcranial` + `wavelength: "1064nm"`. (ii) **`mode_f` vs `enable_mode_f` was a cross-platform divergence, not a typo:** iOS read *and wrote* the Mode F boolean as `mode_f:`, the web parser read only `enable_mode_f:`, and the shipped `09-retinal-health.npps` used the iOS spelling — so on web the flag was silently dropped as an unknown key and Mode F was enabled only by `mode: mode_f`. Canonical is now `enable_mode_f` (§4.8); **both** parsers accept either spelling and serialize the canonical one, and the shipped file is corrected. (iii) `nppsParser.ts`'s `KEYWORDS` set was stale — two vestigial zone-era entries (`side`, `addrs`) and eight missing real ones. Corrected; it is token classification only and no parse outcome changes. **§12 gains a row for `mode_f`'s second sense** and §4's alias table gains the pair. Four regression tests added (`npps.test.ts`), verified to fail without the fix.
>
> **Rev 5 (2026-08-23) — the remaining nine cross-platform field-name divergences closed, plus a parser bug that hid five of them.** Rev 4 fixed `mode_f`; the same audit found nine more field names the iOS parser read **and wrote** that no other component recognised: `sloreta` (→ `sloreta_enabled`), `intensity_mt` (→ `intensity_percent_mt`), `sync_audio` / `sync_visual` (→ `sync_to_audio` / `sync_to_visual`), and in `limits` sub-blocks `max_volume` and `max_intensity_g` (→ `max_intensity`), `max_binaural_hz` (→ `max_binaural_beats`), `max_isochronic_hz` (→ `max_isochronic_tones`) and `max_intensity_mt` (→ `max_intensity_pct_mt`). A file written on one platform silently lost those fields on the other. **The canonical spelling is the one §12 documents**; both parsers now accept either, serialize canonical only, and let canonical win when both appear in one block. **A separate defect was blocking five of these and is fixed too:** `nppsParser.ts`'s `readKeyValue()` demanded a `:` after every key, but a per-modality limits sub-block is `pbm_transcranial { … }` with no colon — so **the whole of §7's documented syntax was a parse error on web** and every per-modality limits field map was unreachable dead code. Split out as `readLimitsKey()`, which distinguishes the two shapes and reports a mismatch explicitly. Fourteen regression tests added; the npps suite goes 87 → 101. §4's alias table, §4.9/§4.10/§4.15, §7 and §12 all record the legacy names (§12 is now 198 rows). **Not fixed, reported:** `montage: 10-20` (§4.9's only documented montage value) does not parse — the lexer reads `10` then chokes on `-20`.
>
> **Rev 6 (2026-08-23) — `montage: 10-20` fixed, and values are now JSON-shaped.** The fix for the montage bug and the JSON-compatibility cleanup are the same change. **A bare value may now only be a plain identifier `[A-Za-z_][A-Za-z0-9_]*`, a number (unit suffixes kept), or a boolean; anything else is a quoted string** — so every value maps onto a JSON scalar. Two lexer rules that existed solely to admit awkward bare values are removed: digit-leading compound identifiers (`660_808nm`, `1064nm`) and the hyphen tail of bare identifiers (`wind-down`). **This is what fixes `montage: 10-20`** — it matched *neither* rule, so §4.9's only documented montage value was a hard parse error in all three parsers; written `"10-20"` it parses everywhere. The shipped library is migrated (26 files, 29 values) along with the iOS bundled copies; **the old readers are dropped, not kept as a fallback**, and unquoted forms now fail with a message naming the fix instead of mis-lexing. Two iOS-only defects disappear with them: `1064nm` silently split into the number 1064 plus a stray identifier (the compound branch only fired when the next character was `_`), and `wind-down` never lexed at all because Swift's `readIdent` had no hyphen support. Serializers on both platforms now quote `wavelength`, and `serializeTag` no longer emits a digit-leading tag bare. **`#` comments and unit suffixes (`20m`, `40Hz`, `80%`) are deliberately kept** — the format is JSON-*shaped* in its values, not JSON. Three `error_*` fixtures plus eleven TS tests lock the rejections in; npps suite 101 → 113. §2 gains the value-shape table, §11 the grammar note, §4.1/§4.9/§12 the quoted spellings.
>
> **Rev 7 (2026-08-23) — `zones: named` round-trip fixed; a Rev 6 statement about the qEEG montage corrected.** (i) A `pbm_transcranial` block with no `zones` field inherited the default's **discriminant without its paired refs** — `{zones:'named'}` with no `zoneRefs`, the state §4.1's own type comment rules out — and the serializer then wrote it as the bare word `named`, which no parser accepts. So any protocol whose PBM block omitted `zones` produced a file the toolchain could not read back. Absent `zones` now inherits both halves of the default (`["All"]`, the whole-helmet zone), as every other field in that builder already did; and the serializer no longer writes the discriminant unguarded — `clinician_selected` is emitted as the keyword it is, a named target as its ref list, and an empty ref list raises a caller error instead of being written into an unreadable file. A sweep over **all 16 modality types** confirms `pbm_transcranial` was the only one affected, and that sweep is now a standing test. (ii) While proving that fix, §4.1's *Accepted `zones` forms* table was found to document **five selectors that no longer parse** — `all`, `front`, `rear`, `custom`, `custom_zones` and numeric `zones: [0,1,2]` are rejected outright, not accepted-and-ignored — and §12 had inherited that claim. Both now state the two real forms (a named-zone-reference array, or `clinician_selected`, which §12 was missing entirely), and the retired names are kept as rows saying they are retired. (iii) **Correction to Rev 6:** it recorded the fix for `montage: 10-20` as quoting it. Quoting makes it *lex*, but `10-20` was never a value any implementation mapped — both parsers use `standard_1020` — so §4.9 documented a montage that could not work however it was spelled. §4.9 and §12 now carry `standard_1020` / `custom`, and the unquoted form stays rejected. npps suite 113 → 132; §12 is 199 rows.
>
> **Rev 8 (2026-08-23) — hd_tdcs montage aligned across all three runtimes; retired spellings removed rather than aliased; a third runtime brought into the audit.** **`app/android/` has a full parallel NPPS implementation** — lexer, parser, serializer, models, 4,486 lines — and it was outside every earlier revision's audit. Revs 4–5 said "both parsers"; that meant web and iOS. Android is a faithful port of the iOS parser **including all nine of Rev 5's divergent field names**, so it read only the retired spellings. **(i) hd_tdcs montage diverged on both values, in opposite directions:** `standard_2_electrode` (doc, iOS, Android) was `standard_2el` in the web type — so a protocol authored from `.npps` was silently rejected by any limits list built in the web UI, since `protocolValidator` string-matches montage against `allowed_montages`; and `ring_4x1` (doc, web) was **serialized** as `4x1_ring` by both iOS and Android, which since Rev 6 is not even lexable, being digit-leading. All three runtimes and §4.13 now use `ring_4x1` / `bilateral_4x1` / `standard_2_electrode`. **(ii) The retired spellings are gone, not aliased** — the only `.npps` files are the shipped predefined ones and they are all canonical, so Rev 4's `mode_f` alias and Rev 5's nine legacy readers are removed from every runtime, along with `4x1_ring` and the `legacyKeys` machinery in `parseLimitsSubBlock`. Android is moved onto the canonical names for all ten. **(iii) A tenth divergence found by the same sweep:** `clinical_tacs` read and wrote `channels` on iOS and Android against `channel_count` in the doc and the web parser; both now use `channel_count`. iOS and Android now read an identical set of 56 field names, verified mechanically. §4's alias table keeps only the ten documented short aliases; §12 drops the retired rows (189).
>
> **Rev 9 (2026-08-23) — bundled protocols now come from `protocols/predefined/` at build time on every runtime; the hand-maintained duplicates are gone.** iOS and Android each carried the shipped library transcribed into source — `NPBundledProtocols.swift` (809 lines) and `NPBundledProtocols.kt` (744) — and both had drifted. **Android was shipping 19 of the library's 69 protocols and composites**, and 8 of those 19 were missing the `conditions` / `references` fields added in Rev 2. Both are replaced by loaders that read the real files: Android via a `bundlePredefinedProtocols` Gradle task that copies the directory onto `:core`'s resource path (JVM resources, not Android assets — `:core` is a pure-JVM module by design), iOS via a folder reference in the Xcode target's Resources build phase. Web already fetched them at runtime and is unchanged. The test assertions that pinned the count at 19 now derive it from `manifest.json`, so the bundle cannot silently diverge from the library again. §1.6 records the three mechanisms. **A gap this surfaced, recorded not closed:** neither mobile parser implements `zone` or `condition` top-level blocks, so both load the `protocols` and `composites` arrays only — `OI-NPPS-MOBILE-01`. Android `:core` verified green (156 tests); the iOS project change is unbuilt here — no Xcode in this environment.
>
> **Rev 10 (2026-08-23) — `zone` and `condition` blocks implemented on iOS and Android; `OI-NPPS-MOBILE-01` closed.** Rev 2 added §8 zones, §9 conditions and the §1.6 namespace, and only the web parser ever implemented them: both mobile parsers raised on either keyword, so the shipped definition files could not be loaded at all and Rev 9's bundling had to exclude them. Both now parse `zone` and `condition`, build the single namespace, and resolve a protocol's zone and condition references against it — verified on the shipped library, which yields **14 zones, 26 conditions, 69 runnable protocols and zero unresolved references**. **Four gaps closed along the way, all found by implementing this:** (i) neither mobile parser read a protocol's `conditions:` or `references:` — the fields Rev 2 added — so both models gain them, with a `[label, url]` reference type; (ii) **Android's PBM targeting was still the retired five-slot model** (`ZoneSelection {ALL, FRONT, REAR, CUSTOM}` + numeric `custom_zones`, resolving to slot indices 0–4), which could not express a named zone at all; it is replaced by the `NPPBMTarget` sum type iOS and web already use, and named zones now resolve to real socket ids through the generated `SocketZones` map, newly emitted for Kotlin by `scripts/sync-socket-map.ts`; (iii) `scripts/sync-conditions.ts` stopped emitting Swift and Kotlin — the registry had two representations only because the parsers could not read the file, and Windows, which has no NPPS parser, keeps its generated table; (iv) §8's socket range said `1..30` against a lattice of **80**. Android `:core` verified green (172 tests, up from 156, including a 14-case namespace suite); the iOS changes are unbuilt — no Xcode here.
>
> **Rev 11 (2026-08-23) — `retinal_pbm` documented, and the two visual-mode vocabularies separated.** §4.8 listed three visual modes; there are **four**. `retinal_pbm` is implemented by all four runtimes *and* the firmware, which gives it its own mode value (`np_hub_types.h`, mode 2) — the omission was the doc's, not the code's. Documenting it surfaced a round-trip bug of the same class as `4x1_ring`: **the iOS and Android enums used one string for two different vocabularies.** Their `rawValue` was the camelCase session-wire name (`retinalPBM`, `modeF`), and the NPPS serializer writes `rawValue` — but the parsers only accept `retinal_pbm` and `mode_f`, so **both modes serialized to text neither parser could read back**, silently resetting to the default mode on a round-trip. `rawValue` is now the NPPS token on both platforms, with a separate `sessionWireName` for the descriptor, mirroring the mapping `app/windows`'s compiler already had. That also fixes a second divergence the split exposed: iOS was sending `"modeF"` into a field whose own documented vocabulary is `binocular` / `emdr` / `retinalPBM`, where Windows correctly sent `retinalPBM`; all three now agree. Web needed no change — it already keyed its wire map on the NPPS tokens. Android `:core` verified green (175 tests, up from 172), and the three new mode tests fail if the raw values are put back.
>
> **Rev 12 (2026-08-23) — six lexer and serializer defects on the mobile runtimes, all found by running the iOS suite for the first time.** The Rev 10/11 work compiled on iOS only at the fourth attempt; once it ran, one failing test unpicked a chain. **(i) `%` was never lexed as a unit on either mobile platform** — both unit scanners accept letters, digits and `_`, so the `%` in `intensity: 80%` fell through to the unknown-character branch and was discarded; neither ever produced a `NumberWithUnit` for it despite `%` being a documented suffix (§2). **(ii) Both lexers silently discarded any unrecognised character**, so `wind-down` became the two identifiers `wind` and `down` — a tag split in half rather than refused, where web and the PEG grammar both reject it. Now an error. **(iii) Both tag-list parsers silently skipped a token they did not recognise**, which dropped the `40Hz` in `01-gamma-focus.npps`'s `tags: [focus, gamma, 40Hz, cognitive, multimodal]`: the mobile apps showed four tags where web shows five. A number is now a valid list element, and anything else is an error. **(iv) Android never lost the Rev 6 compound-identifier rule** — that removal reached the web and Swift lexers and the shipped library, but not Kotlin, so Android alone still accepted bare `660_808nm`. **(v) The Kotlin serializer wrote `wavelength` unquoted**, i.e. NPPS text its own parser cannot read back, which is what broke saving and reloading a user protocol. **(vi) The Kotlin limits serializer still emitted five retired field names** (`max_volume`, `max_binaural_hz`, `max_isochronic_hz`, `max_intensity_mt`, `max_intensity_g`) that Rev 8 removed from its parser, so every one of those values was lost on reload while the block around them still parsed. Android `:core` 175 → 180 tests; the new list-element, unit-suffix and limits-round-trip tests each fail if the fix is reverted.
>
> **Rev 13 (2026-08-24) — a zone's only ORIGIN is a `zone` block in a `.npps` file; duplicate definitions are now an error, not last-write-wins.** Three corrections and one implementation change, all of them about where a zone comes from.
>
> **(i) The document named sources of zone definitions that do not exist.** §1.6 and §4.1 both resolved a named `zones` entry against "a loaded `zone` block **or a predefined lobe zone**", as though the eight lobe zones were a second, built-in source. They are not: all fourteen shipped zones are ordinary `zone` blocks in `00-zones.npps`, and the firmware lobe/hemisphere assignment, the eight-entry predefined-lobe-group table and `NP_GROUP_KIND_LOBE` were retired outright at the module redesign (OI-HUB-C14). §8's *Predefined zones* is now *Shipped zones* and says what those zones actually are. **Indirection is explicitly allowed** — a generated table or cache is fine *provided it is derived from `.npps` and regenerates with it*; what is prohibited is a definition whose origin is anything else.
>
> **(ii) §8 described a derivation that was deleted a month ago.** It said the eight lobe zones' membership was "derived from skull geography, not authored" and that `scripts/sync-socket-map.ts` "regenerates all eight and fails the build if the shipped file disagrees". That derivation was removed by ZONE-1 (2026-07-30) as circular — on disagreement the *file* was re-cut from the same four guessed arc constants, so it validated no anatomy — and the script's own header has said so since. **The socket lists are human-authored, like every other zone's.** What the script still does is structural validation against the lattice it owns: it can reject a zone, never author one.
>
> **(iii) §11's grammar summary still documented the retired five-slot `zones` selectors** (`ZONE_KEYWORD 'all'|'front'|'rear'|'custom'`, `INT_ARRAY (legacy indices)`) and its forward-compatibility note still claimed they "continue to parse". Rev 7 established that all of them are rejected outright and §4.1/§12 were corrected then; §11 was not. It is now, and this belongs to the same defect: `front` and `rear` named zones no `.npps` file defines, and a numeric index bypassed zone definitions altogether.
>
> **Duplicate zone/condition names are an error and bind to NEITHER definition (§1.6).** Last-write-wins was unsound because "later" is not a property the loader has: the protocol tree is read recursively and nothing guarantees a stable traversal order across platforms, file systems, bundle layouts or manifest edits, so the winning definition was whichever the traversal reached last — for a zone, a silent change of *which sockets get dosed*. Leaving the name unbound is the only outcome that is identical whatever the read order, and it cannot be consumed by accident: a protocol referencing the name now fails reference resolution exactly as if it had never been defined. Implemented on all three parsers; `scripts/generate-simulator-data.ts`, which reads the directory with `readdirSync`, now fails outright.
>
> **The two mobile runtimes were resolving zone names from a build-time copy, and so could not see a user's own zones.** `SocketZones.generated.{swift,kt}` held `00-zones.npps` inverted into Swift and Kotlin source, and iOS and Android answered every zone question from it. That did not breach the origin rule — it was generated from the file and regenerated with it — but generation happens at **build** time, so the table could only ever contain the **shipped** zones: a `zone` block a user writes in their own file (§8 *User-defined zones*) was absent from it and did not resolve on either platform at all. Both now read the loaded namespace through a new `NPZoneRegistry`, as web already did, and `NPProtocolLibrary` folds the user's own entries in on every mutation, so a user zone and a shipped zone resolve on one path — including the §1.6 collision rule between them. The generated artefact is reduced to the physical lattice and renamed `SocketLattice.generated.{swift,kt}`; socket count and numbering stay generated because they are hardware, not zones. **Verified:** web suite green (285 pass, 4 new namespace tests; the one failure is a pre-existing unrelated `react` resolution error in `SocketPicker.test.ts`), `sync-socket-map.ts --check`, `check-doc-filenames` and `sync-conditions --check` all clean. **Android and iOS are unbuilt here** — `dl.google.com` is blocked by this environment's network policy so the Android Gradle Plugin cannot resolve, and there is no Xcode.
>
> **Rev 14 (2026-08-24) — no runtime may ship a build-time cache of protocol content; three were doing it.** Principal direction, and stricter than Rev 13's origin rule, which it supersedes where the two meet: Rev 13 allowed any representation *derived from* `.npps`, and that permission does not extend to one built **before the app ships**. The build cannot bind the future — nothing stops a `.npps` file changing afterwards, and when one does the cache is read **in place of the edit**. The failure is silent and self-consistent: no error, no mismatch, nothing to notice, and an author left looking at the file they just edited with no way to tell why their change is not showing up anywhere. For a zone it is also a wrong-site targeting path. The new rule is §1.6 *No build-time cache of protocol content*, binding on every runtime; **bundling the `.npps` files themselves is the intended mechanism and is not caching them**, and a generated artefact may still carry hardware facts (`SocketLattice.generated.*`, `socketMap.generated.ts`), which do not come from `.npps` and change only on a re-tool.
>
> **Windows was reading a generated C# transcription of the condition registry.** `NPBundledConditions.cs` was emitted from `00-conditions.npps` by `scripts/sync-conditions.ts`, tolerated because `app/windows` has no NPPS parser. It does not need one: the whole condition grammar is a quoted name plus quoted string fields, so the targeted reader that ran at build time now runs at load time as `NPConditionRegistry`, and the csproj copies `protocols/predefined/` beside the assembly. `sync-conditions.ts` is retired — Rev 10 had already dropped its Swift and Kotlin outputs, and Windows was its last target — along with its CI step. Duplicate condition names bind to neither definition here too, matching §1.6.
>
> **The simulator was the clearest case, and had already failed exactly as predicted.** `simulator/js/protocols.generated.js` and the `ZONES` export of `sockets.generated.js` were the parsed library baked into JS. The committed copy still carried the `side` field ZONE-1 removed on 2026-07-30, so for a month the simulator showed a lattice the repository had stopped describing, and anyone editing a `.npps` file had no way to see their change. It now fetches `manifest.json` and the files at load time and parses them with `simulator/js/vendor/npps-runtime.js` — a bundle of the **real** web parser plus the display transform, built by `scripts/build-simulator-runtime.ts`, which **refuses to emit a bundle containing any definition id from the shipped library**, so the ban is enforced by the build rather than only written down. `generate-simulator-data.ts` is reduced to the socket lattice. **Accepted cost, on principal direction:** `fetch()` is blocked at a `file://` origin, so the documented double-click workflow is gone and the simulator must be served over HTTP with `protocols/predefined/` alongside it; `NP-SIM-001-HOWTO` goes to v2.6. **Verified in a real browser** (Chromium, repo root over HTTP): 65 protocols, 14 zones, `Frontal Left` resolving to the file's own socket list, 4 composites skipped, zero duplicate or unresolved references — and the ES live bindings confirmed going 0 → 14 zones and 0 → 65 protocols for a consumer that imported before the load. The transform moved out of the generator, so it is now covered by the web suite against the shipped files (`simulator-runtime.test.ts`, 5 tests). Web suite 290 pass. **Not verified here:** the simulator's full boot — Three.js comes from a CDN this environment blocks — and Windows, which has no `dotnet` available.
>
> **Rev 15 (2026-09-07) — `clinical_tacs.channel_count` is 1–21, and it is now enforced rather than clamped (OI-TACS-01 closed).** The driver has carried one channel per T2 cap electrode since 2026-08-05 (`NP_HD_DRIVER_CHANNELS` = 21, superseding "16-ch arbitrary waveform"), but the hub wire format did not follow it: `np_mod_clin_tacs_params_t` held `channel_mask_lo` and `channel_mask_hi` and stopped, so channels 16–20 could not be enabled over the wire. §4.12's `1–16` was therefore the *encoder's* limit, not the hardware's. The struct now carries a third byte, `channel_mask_ext` (channels 16–20 in bits 0–4; bits 5–7 reserved and written clear), taking it from 7 to 8 bytes, and `encodeClinicalTacs()` emits all three.
>
> **The second half is the part an author will notice.** Nothing in any runtime validated `channel_count`, so a `.npps` file authoring more channels than the wire could carry was **silently reduced at compile time** — the same shape of failure Rev 14 legislated against for build-time caches: no error, no mismatch, and a clinician left believing a montage ran that never did. All three validators now range-check `channel_count` against `1–21` and report an out-of-range value as a hardware error. The encoder still clamps, but only as a backstop behind that check; it is no longer where the limit lives. §12's two `clinical_tacs` rows and the §4.12 table are corrected from 16 to 21 with them.
>
> **Rev 16 (2026-09-09) — `tdcs` gains `electrode_area_cm2`, the geometry the 40 µC/cm² charge-density ceiling divides by (OI-CHARGE-04).** The grammar had no way to say how big a tDCS pad is, so every runtime supplied its own assumption — 35 cm² on iOS and Android, none at all on the web — while the Class C safety MCU enforced against a 25 cm² default of its own. `electrode_pairs` was the only geometry-adjacent field and it names 10-20 *sites*, which say nothing about pad size. The field is therefore new grammar, not a renamed alias, and **it is not advisory**: it is compiled into the signed session descriptor and the safety MCU derives its charge limit from it, so a protocol declaring an area larger than the pads actually fitted raises the real ceiling on the device. A protocol declaring none is refused rather than defaulted. **It has no short alias and carries its unit in the key** (`electrode_area_cm2: 35`, never `35cm2`): the lexer's unit suffixes are `Hz % mA s m`, and since Rev 6 a digit-leading token that is not a number with a known suffix is a parse error rather than a silent identifier — so a `cm2` literal would fail loudly, but adding `cm2` to the lexer would have been a grammar-wide change for one field. §4.5 and §12 updated; all three runtimes read and write it.
>
> **Rev 17 (2026-09-29) — one wavelength per PBM block, a `start` on every modality block, and a new `wavelength_rules` block (principal direction).** An author states exactly what the protocol is, even a wavelength the helmet does not carry: `wavelength: "810nm"`, one value per `pbm_transcranial` block (§4.1a). Which emitter channel may deliver it is **configuration, not grammar**. A new top-level `wavelength_rules` block gives each channel an acceptance window (§7a). The defaults ship in `00-wavelength-rules.npps`, and a user may loosen or tighten them. A wavelength no window accepts is **refused**: never moved to the nearest channel, and never driven on all channels. That second outcome is what the web compiler did with any value other than `"660_808nm"` until this revision. Each wavelength is independently controlled, so a protocol may hold several PBM blocks. Every modality block gains `start` (§5), and blocks run in parallel or in series by their windows. Parallel PBM blocks sharing a tile are merged when the tile can deliver both exactly, and refused otherwise, because a tile takes one frequency, duty and schedule for all its channels. The three legacy channel names keep their meaning. **Implemented in full on the web runtime and in `npps.peggy` (NP-NPPS-GRAM-001 Rev 5).** **iOS and Android** parse all three forms: they carry the wavelength exactly as written, read and write `start`, and accept a `wavelength_rules` block without applying it. They compile against the shipped default rules only, and rules are edited in the web app for now. Their session wire and the Windows one are placeholder JSON (`OI-AND-WIRE-01`) with no per-block timing, so all three **refuse** a block with `start`, and a wavelength the default rules do not map, rather than flatten or move it. Windows has no NPPS parser, so it applies the same rules to a definition it is given. Both mobile parsers used to replace an unrecognised wavelength with `660_808nm` silently; they no longer do. Android `:core` is verified (303 tests). iOS and Windows are unbuilt here, because this environment has no Xcode and no `dotnet`.
>
> **Rev 18 (2026-10-04) — intensity is absolute, and every wavelength is its own block (principal direction).** Two rules, one change. **(i) A PBM irradiance and an audio level are stated in absolute units, never as a percentage.** `intensity: 80%` on `pbm_transcranial` / `pbm_intranasal` and `volume: 70%` on `audio_entrainment` are refused; the fields are `irradiance: 300mW_cm2` (peak irradiance at the scalp in mW/cm²) and `volume: 72dB` (sound pressure level at the ear in dB SPL), with canonical names `irradiance_mw_cm2` and `volume_db` (§4.1b, §4.7). A percentage is a fraction of a baseline, and the baseline belongs to the emitter, the driver and the tile: when any of them changes, the same "80%" is a different stimulus and nothing in the file says so. An absolute figure keeps its meaning. The conversion to a drive register is the compiler's, and it lives in one table (`app/web/src/lib/pbmDrive.ts`); when the hardware changes, that table changes and no protocol file does. **A request the hardware cannot reach is refused, never clamped** (CLAUDE.md §3). **(ii) The combined channel names `"660_808nm"` and `"660_808_1064nm"` are retired.** They welded two independent emitters into one block, so a protocol could not use one without the other. Each wavelength is a block with its own irradiance (§4.1a); `"1064nm"` was always a single wavelength and is read as one. `pbm_intranasal` gains the same `wavelength` field. **Grammar:** `npps.peggy` Rev 6 adds the `dB` unit suffix and makes these checks itself (NP-NPPS-GRAM-001 Rev 6), so a percentage or a combined name fails in the grammar, not only in a runtime. **Required, not defaulted:** `wavelength` and an irradiance on every PBM block, and a volume on every audio block: a defaulted dose is a stimulus nobody authored. **Limits:** `max_intensity` on the PBM and audio sub-blocks is retired for `max_irradiance_mw_cm2` and `max_volume_db`, and is refused, not skipped (§7). **Shipped library:** every PBM and audio block is rewritten. Irradiances are the ones the defining documents state (`docs/pbm_neuro_protocols.md`), where they state one; the rest are conversions of the old percentage and are marked as such (register rows UC-064 to UC-066). Three protocols are now refused rather than run degraded: Memory Boost and the 1064 nm Alzheimer's protocol (their source irradiance exceeds the 28 mW/cm² the 1064 nm channel delivers) and the pediatric autism protocol (its source wavelength, 850 nm, is outside the default 808 nm window). **Not changed:** TMS `intensity_percent_mt` is a percentage of a measured per-patient motor threshold, which is a stated baseline, and is left alone; `intensity_scale` on a composite layer multiplies the author's own absolute values and is left alone. **Implemented on all four runtimes and in the grammar.** Android `:core` is built and verified (316 tests, including the shared fixtures). The iOS, Android `:app` and Windows changes are **unbuilt**: this environment has no Xcode, no Android SDK and no `dotnet` (`OI-NPPS-ABS-01`). The mobile and Windows session wires are placeholder JSON (`OI-AND-WIRE-01`); they now carry the absolute values (`irradianceMWcm2`, `volumeDb`) and do no register conversion, so the per-channel table in `pbmDrive.ts` is the web compiler's alone.
>
> **Rev 18, second change (2026-10-04) — `frequency: 0` is CW, CW has no duty cycle, and a block that says otherwise does not parse (`OI-SESPWR-03`).** The compiler emitted `freqCode(0)` and `dutyReg(duty)` independently, so a block with `frequency: 0Hz` and `duty_cycle: 25%` meant CW to one reader and a 25 % pulse train to another, a 4× swing in power on a fifth of the library. §4.1 now states the rule for `pbm_transcranial`, `pbm_intranasal` and `pbm_deep_1170nm`: with `frequency: 0`, `duty_cycle` may be omitted or `100%`, and anything else is a parse error. A CW block parses with `duty_cycle_percent` = 100 whether the duty was written or defaulted. **Consequence the author will see:** the hardware's 25 % duty cap (`OI-HEXTILE-31`) then refuses every CW block in the validator, as it already refused Schiffer 2009 and Wang 2023. Six library protocols that wrote `duty_cycle: 25%` beside `frequency: 0Hz` now state CW and are refused, which is what their sources ran; none is silently a pulse train any more.
>
> **Rev 19 (2026-10-07) — `vns_hrv` states what the taVNS studies state (`OI-NPPS-VNS-01`).** The block gains six optional fields, `side`, `pulse_width_us`, `trigger`, `burst_seconds`, `intensity_basis` and `intensity_percent_of_threshold`, and a protocol gains `sessions_per_week` and `course_weeks` (§4.6, §5). They are what the shipped taVNS stroke protocol's own sources vary and the grammar could not say: pulse width (100–500 µs across the studies, and 300 µs in the 30 Hz stroke trial), a movement-triggered 0.5 s burst, which ear, an amplitude set from a sensory threshold, and the course the sessions run over. **All are optional and absent from every block that does not author them,** so no existing file, golden or serializer output changes. **The wire changes by one byte:** `np_mod_vns_hrv_params_t.pulse_width_us` is now 16 bits (the 8-bit field topped out at 255 µs), so the VNS parameter block is 10 bytes (`NP-FW-HUB-001` §4.6, firmware, and the compiler move together and the wire-format gate passes). The safety MCU's per-phase charge declaration already read this field, so an authored width is what it divides by. **Refused, never run as something else:** `trigger: movement_cue` (the hub has no movement-trigger input) and any `intensity_basis` other than `absolute` (the app has no sensory-threshold calibration) parse, round-trip and validate as errors, and the compiler refuses them; running the first continuously or the second at the absolute amplitude would be a stronger stimulus than the one authored. The authored pulse-width range 50–500 µs is **assumed** from what the studies span, not derived (register row `UC-071`). The formal grammar (`npps.peggy`) needs no change: modality and protocol fields are generic `Field`s there, as in Rev 5. **Not done:** iOS, Android and Windows models and editors, and the web editor, do not yet expose the new fields (a file that carries them parses and compiles correctly through the shared core; a model built without them writes none, so nothing is lost, and nothing is shown); those platforms are unbuilt in this environment.
>
> **Rev 20 (2026-10-11) — a protocol states its family and hardware version, and a zone lists its sockets for each hardware version (GitHub #568; `SWR-FM-01`, `SWR-HV-01`, `SWR-HV-05`).** A protocol and a composite gain `family_id` and `hardware_version` (§3). A zone's `sockets:` list becomes one `hardware_version N { sockets: [...] }` block for each hardware version the zone supports (§8). **Nothing else changes:** the 72 shipped protocol and composite files gain these two lines and no dose, frequency, duty, irradiance, wavelength, duration or ordering moves, and every zone's version 1 sockets are the list it had. The hub descriptor of every shipped protocol is byte-identical before and after. **A bare `sockets:` list is still read, as hardware version 1**, so no existing zone file needs rewriting to load; the writer always writes the versioned form, so a file migrates the next time the app saves it (§8). The compiled content hash, the check that refuses a protocol for another hardware version and the library behaviour in `NP-SW-001` §6.3 are not built; the rows stay `Not built` where they say so.
>
> **Rev 21 (2026-10-11) — §14 gives the rules this document already states an ID each (`REQ-NPPS-01` to `REQ-NPPS-13`).** No grammar, field, default, runtime or wire byte changes. Until now the parser, validator, serializer and compiler behaviour described in §§1–9 had no requirement identifier, so no test could name the rule it verified (`scripts/req-trace.ts`). Each row restates a rule already binding in the section it cites, adds what fails without it and where it traces to (CLAUDE.md §18), and names how it is verified. **No new constraint is introduced and none is relaxed.** Rows that were found to rest on a build item that does not exist are marked as such in their verification cell.
>
> **Rev 22 (2026-10-12) — §14 gains `REQ-NPPS-14`, the refusal of a protocol outside a hardware ceiling before it is signed.** It restates what `CLAUDE.md` §3 and `SWR-SS-03` already require and what the validator and the compiler's zone gate already do, and names the one part that is not built (the time-averaged PBM sum, `OI-HEXTILE-30`). No grammar, runtime or wire change.
>
> **Rev 23 (2026-10-12) — §14 gains `REQ-NPPS-15…22`, the rules the parser, serializer, shipped library and app tests already pin.** `-15` is the C ABI contract of the shared core; `-16` the grammar and its canonical spelling; `-17` socket ids and the zone geometry; `-18` the shipped library; `-19` protocol eligibility against the fitted hardware; `-20` condition links; `-21` the safety zones; `-22` a session that cannot run. Each restates behaviour the code has and adds no figure (the `-21` boundaries are the PLACEHOLDERs of `UC-073…077`). No code changed.
>
> **Rev 24 (2026-10-12) — §14 gains `REQ-NPPS-23`: an out-of-range value is refused where it is authored, the error names the range, and no runtime clamps.** The cervical VNS intensity error now states the 2 mA maximum (`VALIDATE_MSG_CERVICAL_VNS_INTENSITYMILLIAMPS` takes the limit as `{1}`, all eleven locales). `np_mod_cvns_build_config` refuses an out-of-range frequency, current, pulse width or side with `NP_HUB_ERR_INVALID_ARG` instead of clamping it, and `np_mod_cvns_control` starts nothing on a refusal. The compiler's own output is unaffected, because it already refuses these values. **Audit of §4 against the validator and compiler (gaps only, none fixed here):** §4.6 states VNS intensity as 0.1–2.0 mA, but the validator holds it to ≤ 40 mA (Rev 68) with no lower bound; §4.1, §4.2 and §4.11 state frequency as 0 or 0.5–100 Hz and the validator checks only ≥ 0 Hz; §4.7 states `binaural_hz` and `isochronic_hz` as 0.5–100 Hz and the validator checks them only against a limits-block maximum; §4.10 states TMS frequency as 1–50 Hz and nothing validates it; §4.12 states clinical tACS frequency as 0.5–100 Hz and nothing validates it; §4.4 BES/tACS lower intensity (0) and §4.6 breathing rate 4.0–7.0 are not validated; §4.5 gives the tDCS ramp as "default 30" while the validator refuses less than 30 s.
>
> **Rev 25 (2026-10-12) — `REQ-NPPS-23` (a) is closed for the gaps Rev 24 listed.** Every range §4 states is now checked when a protocol is edited or compiled, and each error names its range: PBM frequency (0 or 0.5–100 Hz, on all three PBM modalities), binaural beat and isochronic tone (0.5–100 Hz), TMS frequency (1–50 Hz), clinical tACS frequency (0.5–100 Hz), resonance breathing rate (4–7 breaths/min), and a negative BES/tACS intensity (range 0–1 mA). The ten new constants are in `common/npps/constants.json` with no derivation (`UC-082`). The two rows that disagreed with the code are corrected: §4.6 gives the VNS intensity as ≤ 40 mA (Rev 68) with no lower bound, and §4.5 gives the tDCS ramp as 30 s or more. `VALIDATE_MSG_PBM_TRANSCRANIAL_FREQUENCYHZ` ("cannot be negative") is replaced by `VALIDATE_MSG_PBM_FREQUENCYHZ`. A protocol that used a frequency outside these ranges, which the old validator accepted, is now an error.
>
> **Rev 26 (2026-10-13) — `hardware_version` is required, a protocol has an identity hash, and a protocol may carry a used flag (GitHub #569 package 2; `SWR-HV-01`, `SWR-HV-05`, `SWR-WO-03`; hardware version required by principal direction).** A `protocol` or `composite` that states no `hardware_version` is malformed: the core's parser and the PEG grammar (NP-NPPS-GRAM-001 Rev 9) refuse it, with *protocol "P" has no hardware_version — every protocol states the helmet hardware version its sockets are addressed on, e.g. hardware_version: 1*. It is never read as version 1: a socket address names a place only on a given layout, and `SWR-HV-07`'s default is for a helmet that cannot report its version, not for a definition that does not say. The 73 shipped protocols and composites already state `1` (Rev 20) and are unchanged. Zones, conditions, limits and wavelength rules state none and are not affected. **No migration is needed:** no user-defined protocol exists yet, and the shipped ones already state it. **The writer refuses a model that has no `hardware_version`** (a protocol or composite whose `hardwareVersion` is absent, below 1 or not a whole number) instead of writing text the parser would refuse, and for an absent one it says so and suggests the correction: *set hardwareVersion to 1, the only hardware version that exists*. The correction is the caller's to apply; the writer never adds it silently, because a version written for a protocol that was authored for another layout would state a layout it does not have. **Identity hash and used flag.** A protocol and a composite may state `used: true`, the flag that the protocol has run in a session; it is read as `isUsed`, written only when true, carried in export, and is not part of the content hash. The core's `identity` module defines the hash (`neurone_npps_core::identity`, exposed as `content_hash_json`, `npps_content_hash_json` and `nativeContentHash`): SHA-256 over a domain string and the canonical JSON of the hardware version, the timing and each enabled modality with a PBM zone replaced by its sorted, de-duplicated sockets for the protocol's hardware version. The wavelength is the one the protocol requests; the serial, wavelength rules and version, Mode 3 flag, acknowledged cautions, session id, compile time, family id, used flag and every other metadata field are not in it. A protocol that states a hardware version and names a zone with no socket list for it fails to compile and to hash. A protocol that states no hardware version hashes with a null one, which no shipped protocol is. No existing field, dose or default changes.
>
> **Rev 27 (2026-10-13) — an `interval_count` session carries a computed total length (`SWR-SS-01`).** The compiler used to write `session_duration_ms` 0 for an `interval_count` protocol, which the session runner reads as no limit. It now writes the length computed from the schedule (the end of the last block), and refuses a protocol whose blocks have no interval to end on, because a session cannot be infinite. A zero or negative `duration` and a computed length of zero are refused with the range stated. The hub refuses a descriptor whose `session_duration_ms` is 0 (`NP-FW-HUB-001` `REQ-FWHUB-60`). `interval_count: N` is still parsed but not used by the compiler.
>
> **Rev 28 (2026-10-13) — the compiler uses `interval_count`.** In an `interval_count` session each block's interval cycle (`interval_on`, `interval_off`) runs `count` times, unless the block states its own `repeat`, which wins. `repeat: until_end` in such a session means the protocol's count, since there is no duration to run to. `count` must be a whole number of 1 or more; anything else is refused when the protocol is compiled, with the range stated. The session length is still computed from the schedule (Rev 27). No new limit: a count whose commands exceed the command table is refused by the existing command-count error.
>
> **Rev 29 (2026-10-13) — a predefined protocol's version moves once between releases (principal direction; `SWR-PL-05`).** Every predefined protocol is at `1.0` until a release is done. Edits made after a release cause a change of at least a minor step in the version number. That change is locked in only when a release is done. Once the number has changed, further edits before the next release do not change it again. The four shipped files that carried a higher number (`04-memory-boost` `1.1`; `clinical-03-pbm-alzheimers-1064` and `clinical-04-pbm-depression-schiffer` `2.0`; `clinical-05-pbm-anxiety-wang` `2.1`) are reset to `1.0`, since no release has been done. *Release version of a predefined protocol* is rewritten to say so. No dose and no descriptor byte changes.
>
> **Rev 30 (2026-10-13) — `hardware_version` belongs inside a zone block only, never directly inside a protocol or composite (principal direction; `SWR-HV-01`, `SWR-HV-05`).** Rev 26 had made it a parse error for a protocol or composite to omit it. That is reversed, and further: a protocol or composite that states it is now the parse error, with a message pointing to the zone block (`hardware_version N { sockets: [...] }`, §8). The parser (core and grammar, `NP-NPPS-GRAM-001` Rev 10) refuses it, and the writer never writes it. The line is removed from all 81 shipped protocols and composites. A protocol therefore names no layout of its own: the hub compiler is given the target helmet's hardware version when it resolves a named zone, as an input of the compile call and not as authored text, and a call given none does not check a zone's version lists. No dose and no descriptor byte changes.
>
> **Rev 31 (2026-10-13) — the `hardwareVersion` property is removed from the protocol and composite models (principal direction; `SWR-HV-01`, `SWR-HV-05`).** Rev 30 left it on the TypeScript, Kotlin and Swift models as a compile-time input. It is gone from them, from the parsers' mapping and from the editors. The target helmet's hardware version is now a top-level input of the core's compile and content-hash calls (`hardwareVersion`, beside `zonesByVersion`), not a field of the protocol, and it is still part of the compiled content, so the hash is unchanged for the same protocol on the same helmet. A call that gives none does not check a zone's version lists. The namespace check no longer tests a protocol against a version, since a protocol states none; the version check happens at compile. No app passes a version yet, which is `SWR-HV-05`'s open part.
>
> **Rev 32 (2026-10-30) — an unknown key in a modality block is a parse error (principal decision; `REQ-NPPS-24`, `OI-NPPS-VNS-01` (d)).** Until now a key a modality's field table did not carry was accepted and dropped, so a misspelt parameter (`pulse_widht_us: 300`) ran as the default. The block now fails to parse at that line, naming the key and listing the modality's fields. Aliases (`frequency`, `pulse_width`, `burst` and the rest) and the block keys are unaffected, and no shipped protocol carried an unknown key. Nothing else in the grammar changes.
>
> **Rev 33 (2026-10-30) — the threshold-relative intensity fields are retired: intensity is absolute only (principal decision; `OI-NPPS-VNS-01` (b) and (b2)).** `intensity_basis` (`perceptual_threshold`, `pain_threshold`, `titrated`) and `intensity_percent_of_threshold` are removed from the grammar, the validator, the compiler and the serializer, and are now unknown fields. The system has no a-priori mapping from a perceived intensity to a hardware setting, and one person perceives the same absolute intensity differently on different occasions, so a stored threshold would drift. Perceived-intensity programming is out of scope: it cannot run in Mode 3, needs the person's input at every cycle, and breaks the coordinated ramps of parallel modalities. No shipped protocol used the fields. `REQ-NPPS-07` is narrowed to `movement_cue`.
>
> **Rev 34 (2026-11-03) — §6 states what a composite compiles to, and its rules (principal direction, option A of `OI-NPPS-COMP-01`; `SWR-PL-01`).** Until now §6 said only that `merge` runs layers "simultaneously", `sequential` runs them end to end, and `override` replaces "shared modality types", and no compiler turned a composite into helmet bytes. The core now does (`common/npps-core/src/composite.rs`, `compiler::compile_composite`), and §6 records the rules it applies. **Every rule refuses; none reshapes** (`CLAUDE.md` §3). **What changes for an author:** (i) two layers that drive one modality at the same time are refused, except transcranial PBM on sockets they do not share, so a `merge` of two audio layers, or of two PBM layers on one zone, no longer compiles (a relaxation that let shared sockets pass when window, frequency and duty matched was tried and withdrawn the same day, because the weighted-sum ceiling over the merged channels is not checked yet, `OI-HEXTILE-30`, `OI-HEXTILE-31`; the question is with Safety in `OI-NPPS-COMP-01`); (ii) `intensity_scale` is above 0 and at most 1, not 0.0 to 2.0 as this section said (the validator already enforced 0 to 1); (iii) a layer may not run longer than its protocol; (iv) a `sequential` composite ignores `start`. **Two shipped composites are refused by (i)** and stay refused until a decision (`OI-NPPS-COMP-01`): "Full Multi-Modal RCT" (two audio layers at once) and "Calm to Focus" (two layers overlap for two minutes on EEG neurofeedback, audio and PBM). The rules not derived from anything are `UC-120`. No grammar, no field and no shipped file changes.
>
> **Rev 35 (2026-11-09) — §7 audio volume row: the 85 dB SPL ceiling replaces the provisional calibrated range.**
>
> **Rev 36 (2026-11-11) — the compiler refuses a value it used to clamp, wrap or cut (`REQ-NPPS-33`; the principal: no silent clamping anywhere).** The hub stopped clamping on 2026-11-11 (`NP-FW-HUB-001` `REQ-FWHUB-78`); this is the shared core, `common/npps-core`. A PBM duty above 25 % is refused (it was signed as 25 %), so **a continuous-wave block, which is 100 % duty, no longer compiles** until `OI-HEXTILE-31` lifts the 25 % limit: nine shipped protocols, seven of which compiled until now (`OI-NPPS-CLAMP-01`). A tDCS ramp under 30 s is refused (it was lengthened). A TMS frequency, pulse count or inter-train interval, an audio beat or carrier, a visual frequency or EMDR cadence, a PBM frequency, a session time or a device serial that its descriptor field cannot carry is refused (each was capped at the field's largest value, reduced modulo its width, or cut). A value above zero that would be written as 0 is refused (an irradiance or audio level under half a step was raised to the first step). No limit value, range, grammar or wire format changes. §4.1, §4.2, §4.5, §4.7, §4.8, §4.10 and §4.11 say what the descriptor carries.
>
> **Rev 37 (2026-11-13) — §7a.1 added: version of the wavelength rules (ruled, Q1 to Q8, not built).** Identity (a hash of the resolved set), NeurOne-assigned `major.minor` releases with a register, the major/minor line, the 0.1 pm grid, the session-record stamp (UHDR), unknown or missing version (staged), owner configuration travelling with the warranty owner, and what NeurOne never receives. No grammar, descriptor byte or shipped file changes.
>
> **Rev 38 (2026-11-21) — §9 TMS `pulse_count`: the descriptor field is 32 bits, so a pulse count up to 4294967295 compiles and a larger one is refused (`OI-UINT16-01`).**
>
> **Rev 39 (2026-11-13) — a `wavelength_rules` block may state a release `version` (principal rulings 2026-11-13, `OI-WRV-01`, `SWR-HV-03`; GitHub #564).** `version: "1.0"` is optional, a `major.minor` string of two whole numbers of at most 255, and only a `level: global` block may state one: an owner's set that does is a parse error. Until now an unknown key in the block was skipped silently, so a `version` line would have been dropped. The shipped file states `"1.0"`. The grammar (`npps.peggy`) needs no change: the field is a generic `Field`, checked by the core, as the level and the numbers are. No descriptor byte changes, and the protocol content hash is unchanged.
>
> **Rev 40 (2026-11-21) — §4.7: the carrier_hz row states the 1000 Hz bound on the carrier and on the carrier plus the beat or pulse rate, and that the validator, the compiler and the hub refuse it; no grammar or range changes.**
>
> **Rev 41 (2026-11-16) — The `used` field: carried in the full form of an export and not written in the share form (`NP-SW-001` `SWR-WO-07`).**
>
> **Rev 42 (2026-11-20) — the ranges Rev 25 enforced without a source are defaults, not limits (the principal, `UC-082`).** The PBM, binaural beat, isochronic tone, TMS and clinical tACS frequency ranges (0 or 0.5–100, 0.5–100, 0.5–100, 1–50 and 0.5–100 Hz) had no derivation, so the validator no longer refuses a value for being outside them and the editor leaves their upper end open. What still refuses a value is a documented reason: the descriptor's own width (whole Hz for PBM, 32-bit mHz for TMS, clinical tACS and the audio beat), the audio tone bound of `REQ-AUDIO-25` (carrier plus beat at most 1,000 Hz), a TMS period that must fit 65,535 ms, and 0 Hz, which is a division by zero. The resonance breathing range is kept and now cites its source (Steffen et al. 2017: 4.5–7.0 breaths/min); its lower end moves from 4.0 to 4.5 because the source does not support 4.0. The eight constants are removed from `common/npps/constants.json`. The clinical tACS hub floor is 1 mHz (0 Hz refused) instead of 0.5 Hz. A PBM frequency that is not a whole number of hertz is refused at compile, not rounded to the nearest Hz (the descriptor carries one byte), and the editor's PBM frequency step is 1. **Superseded for transcranial PBM on 2026-11-21 (`OI-PBMTILE-01`):** the tile takes the frequency itself, in 32-bit millihertz, so a transcranial frequency need not be whole and its step is 0.5; the whole-hertz rule stays for the intranasal probe and the 1170 nm block.
>
> **Rev 43 (2026-11-21) — §4.1 frequency row, `REQ-NPPS-33`: a transcranial PBM frequency is 32-bit millihertz (0.75 Hz is 750 mHz); the whole-hertz refusal stays for the intranasal probe and the 1170 nm block; the editor step is 0.5.**
>
> **Rev 44 (2026-11-24) — § `audio_entrainment` fields: the `binaural_hz` row now allows 0 Hz (the principal, 2026-11-24, `OI-NPPS-AUDIO-01`); 0 Hz is a steady tone, not an error. The isochronic rate row is unchanged.**
>
> **Rev 45 (2026-11-24) — § `audio_entrainment` fields: the `isochronic_hz` row now states that 0 Hz is refused by the validator and the compiler (the principal, 2026-11-24, `OI-NPPS-AUDIO-01`). The `binaural_hz` row (0 Hz allowed) is unchanged.**
>
> **Rev 46 (2026-11-26) — §1.6, §14: new `REQ-NPPS-34`, the predefined library loads whole or not at all.** "The whole tree loads before resolution" now says what a runtime does when a file does not load: it reports the load as failed, naming each file, offers nothing from that attempt, and starts again on the next attempt; it never reads the file as one that defines nothing, and it parses nothing before its parser is loaded. Found in the web app on 2026-11-25: in about one load in three `00-zones.npps` and `00-conditions.npps` were parsed before the WebAssembly core had loaded, the parse threw, the loader read the throw as an empty file, and the library was offered with every zone and condition unbound. The web loader (`app/web/src/lib/predefinedProtocols.ts`) now awaits the core, refuses a response that is not a success, fails the whole load on any file and caches nothing from it, and the protocol menu says the library did not load and offers to try again; `main.tsx` imports the app only after the core is loaded. Tested in `app/web/src/lib/predefinedProtocols.test.ts`. No grammar, range or limit changes.
>
> **Rev 47 (2026-11-29) — Callout numbers corrected, no content change. Two callouts at the top of the document were both numbered Rev 38, and the Rev 38 row is a third change (TMS `pulse_count`). The `UC-082` defaults callout is Rev 42, matching its row; the `wavelength_rules` `version` callout is Rev 39, matching its row. Each keeps its own date.**
>
> **Rev 48 (2026-11-29) — §14 REQ-NPPS-18: no shipped protocol drives the goggles photically (binocular or mode_f) at a whole-hertz frequency inside the zone the helmet refuses at upload (3 to 60 Hz, REQ-FWHUB-65 and -66). Hardware validation gives the zone as a warning (OI-NPPS-PHOTIC-01), so four predefined protocols and two composites were offered as runnable and refused whole by the helmet; tested in npps-predefined.test.ts. §3 and §12 `conditions`: the conditions under which the app may suggest a protocol, not a claim of effect (the principal, 2026-11-29).**
>
> **Rev 49 (2026-12-01) — §14 REQ-NPPS-14 (g): a binocular or mode_f block whose whole-hertz frequency is inside the photic zone (1 to 60 Hz) is an error with source hardware while the hub ships detector evidence NONE, never a warning; emdr and retinal_pbm are not checked; the message names the range and what to do and no unlock; the compiler does not refuse it, the helmet does at upload (REQ-FWHUB-66). §7 and §12 block_high_risk_range: no effect while the hardware refuses the zone, kept for when a helmet may permit it. Tested in photic_zone.rs.**
>
> **Rev 50 (2026-11-30) — Mode F is Invisible Retinal Light Therapy (IRLT), in the language as well as the text (the user, 2026-11-30).** The visual `mode` value `mode_f` is now `irlt`, and the field `enable_mode_f` is `enable_irlt` (canonical `enableIrlt`). The old spellings are removed, not aliased (the Rev 8 rule): a protocol that still says `mode_f` or `enable_mode_f` no longer parses. The shipped `09-retinal-health` protocol, the fixtures and the goldens use the new tokens; every runtime, the firmware field (`irlt_enable`) and the compile-time gate (`NP_IRLT_REGULATORY_CLEARED`) follow. What the compiler sends for the mode is unchanged.
>
> **Rev 51 (2026-11-30) — Invisible Retinal Light Therapy (IRLT) is refused by the compiler until RISK-03 Q-13 clears it, and a visual block's mode is never guessed (`REQ-NPPS-35`; the principal, 2026-11-30).** §4.8 said `irlt` goes to the helmet as retinal PBM (mode 2) with the NIR flag set; the core sent it as mode 3, which the hub runs as combined photic + EMDR, so `09-retinal-health` ran steady visible red and 808 nm light at 50 % duty with the EMDR alternation, outside the IRLT gate. Mode 2 is no better while the hub compiles IRLT out (`NP_IRLT_REGULATORY_CLEARED` = 0, `NP-FW-HUB-001` `REQ-FWHUB-22`): it is a retinal PBM session at 50 % duty, five times IRLT's 10 %, behind the eye-open check but not the IRLT gate. So `mode: irlt` and `enable_irlt: true` are refused, a missing or unknown mode is refused where it was written as photic, and `09-retinal-health` joins the library's stated refusals. What stays open is `OI-NPPS-IRLT-01`.
>
> **Rev 52 (2026-12-01) — §4.7 audio fields `shape` (required for an isochronic tone) and `shape_hash`; new §7b the `pulse_shape` block (duty, ramp in `ms` or `%` of the period, curve `raised_cosine` or `linear`, no defaults, a shape's identity is the hash of its figures) with the shipped library and the refusal; new `REQ-NPPS-36`. The compiler does not yet write the shape into the descriptor.**
>
> **Rev 53 (2026-12-03) — REQ-NPPS-35 (c): the validator gives an IRLT block as a hardware error, so the protocol menu shows it red; §4.8 records OI-NPPS-IRLT-01 (1) decided (protocols may use any modality; one consent to treatment).**
>
> **Rev 54 (2026-12-03) — §7b and `REQ-NPPS-36` (h): the compiler resolves a named shape (the caller's, then the shipped library), checks its pinned hash and that a millisecond ramp fits, and writes it into the audio command. The descriptor now carries the shape.**
>
> **Rev 55 (2026-12-04) — §4.8: `09-retinal-health` stays in the predefined library while the compiler refuses IRLT; the validator gives it as an error, so the protocol menu shows it red and does not offer it (`REQ-NPPS-35` (c)). `OI-NPPS-IRLT-01` (3) decided (the user, 2026-12-04).**
>
> **Rev 56 (2026-12-04) — §7b, §15: a pulse shape may carry `creator_key` and `signature`, and the core signs, verifies and import-checks them (`REQ-NPPS-37`); the library rules (used, delete check, pick check, draft errors, edit clone) and the waveform preview are core operations (`REQ-NPPS-38`).**
>
> **Rev 57 (2026-12-06) — Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed.
>
> **Rev 58 (2026-12-06) — §15, `REQ-NPPS-38`: the verification column names the Kotlin edit tests (`NPShapeEditTests`) for (c) and (d).**
>
> **Rev 59 (2026-12-06) — §15, `REQ-NPPS-42`: the core's `qrEncode` makes the QR code of a creator's key, and the shared UI draws the modules it is given. `REQ-NPPS-43`: the web app keeps a person's pulse shapes, creator key and trusted keys in memory, asks the core for every rule, and carries them in the sealed backup (never the owner's withdrawn list).**
>
> **Rev 60 (2026-12-06) — §14 REQ-NPPS-18: the zone the helmet refuses at upload is stated as 1 to 60 Hz, not 3 to 60 (the lower edge moved from 3 Hz on 2026-11-29, OI-FWHUB-38). The requirement is unchanged: it names VISUAL_HIGH_RISK_MIN_HZ and _MAX_HZ, which already hold 1 and 60.**
>
> **Rev 61 (2026-12-06) — `electrode_area_cm2` is withdrawn: the tDCS pad area is a hardware design constant, held in the hardware profile of each helmet hardware version and never stated by a protocol (the principal: "all hardware design constants should be grouped together by hardware version — the entire set of constants for a particular hardware version should be referenced by a protocol, not specified in it"; `REQ-NPPS-05` rewritten).** Rev 16 made the area authored because the user was taken to pick the pad (`OI-CHARGE-04`). Two weeks later `NP-FW-MMSOCK-001` P-1 (2026-09-23) put T1 tDCS on the T1 tES pads (`NP-ART-001` A18), a part of the product, and `OI-CHARGE-07` makes a fixed part's area a device property. So one pad had two areas: BES/tACS on it was held to the 25 cm² device constant, tDCS to whatever the protocol declared (35 in every shipped protocol), a tDCS ceiling 1.4× the BES one and the permissive direction `NP-ART-001` §3 warns of (`OI-ART-11`). **The hardware design constants of a version now live together in `hardware/profiles/hw-v<N>.json`**: the tES pad area (`TES_PAD_AREA_CM2`, 25 cm² on version 1, one figure for tDCS and BES because it is one part), the auricular and cervical VNS pad areas, the HD-tDCS electrode area and the PBM and intranasal full-scale irradiances. **A protocol refers to the profile by the hardware version it is compiled for, not by any text:** the compile call is given the target helmet's version (as it already was for zones, Rev 30), the compiler takes the profile's figures and writes the area into the signed descriptor, and the version is stamped in the header, so the descriptor names the profile it was built from and the hub refuses it on a helmet of another version (`SWR-HV-08`). A version with no profile is refused by the compiler, and the validator reports it as one error naming the version, never checking against another version's figures; the apps validate for the connected helmet's version, the one they compile for. A `tdcs` block that states `electrode_area_cm2` is a parse error naming the profile constant, and a definition carrying `electrodeAreaCm2` is refused by the compiler and the validator; the writer never writes it. The line is removed from the fourteen shipped tDCS protocols and the fixture. **No descriptor byte layout changes**; the tDCS area the descriptor carries moves from 35 to 25 cm², which is stricter. Rechecked on the profile pad, no shipped protocol reaches the 150 mC/cm² ceiling; `tDCS — Depression (F3/F4)` (2 mA × 25 min) moves from 85.7 to 120 mC/cm², into the caution band, and `ADHD Focus` from 102.9 to 144. §4.5, §12 and `REQ-NPPS-05` updated.
>
> **Rev 62 (2026-12-06) — §15, `REQ-NPPS-44`: the core's `qrDecode` reads a creator's key code from one camera picture, and a scan only fills the trusted-keys field (64 hexadecimal digits only; nothing is trusted by it).**
>
> **Rev 63 (2026-12-08) — Revision notes: put in ascending order, oldest first, in one block (they ran newest first in several). No note's text changed and no design content changed.**
>
> **Rev 64 (2026-12-08) — one revision note per revision.** The notes Rev 35, 37, 38, 40, 41, 43 to 49, 52 to 60, 62 and 63 are added, each a copy of its history row (number, date and text), because those revisions had a row and no note. The letter note Rev B is relabelled Rev 2 under NP-CONV-001 §4.1, here and in §4.1's "Zones are module sets". Rev 1, the first issue of 2026-05-17, has no note: it has no history row, and a first issue changes nothing a note could mark. No design content changed.
>
> **Rev 65 (2026-12-06) — §14: `REQ-NPPS-34` and `REQ-NPPS-43` lose their only tests with the React app and are marked untested, gaps listed under `OI-UI-KMP-05`; `REQ-NPPS-33` test paths follow the compiler to `common/lib`.**
>
> **Rev 66 (2026-12-08) — an EMDR alternation in the photic zone, counted across the field, is a hardware error (`REQ-NPPS-14` (h); the principal, `NP-FW-HUB-001` `OI-FWHUB-41`).** `emdr_cadence` is one full left-right cycle per period, so the field sees two flashes a cycle. The helmet refuses an EMDR block whose flash rate across the field is from 1 to 60 Hz, a cadence of 0.5 Hz or more (`REQ-FWHUB-65` (b), `-66`), and the validator now says so, with a message in all eleven locales. The shipped `10-ptsd-emdr-support` (1 Hz) is refused and left as authored (the principal). No grammar or wire change.
>
> **Rev 67 (2026-12-07) — Limits block fields, §12, §14 REQ-NPPS-14 (g) and REQ-NPPS-18: the photic zone is stated as 1 to 65 Hz (OI-FWHUB-40). The requirements are unchanged: they name VISUAL_HIGH_RISK_MIN_HZ and _MAX_HZ, which now hold 1 and 65.**
>
> **Rev 68 (2026-12-08) — §15, `REQ-NPPS-44` (f), (g): a camera frame is brought down to at most 640 samples wide before the core reads it, and the Android scanner asks for the camera only when the person taps Scan, keeps no frame and releases the camera when the view leaves.**
>
> **Rev 69 (2026-12-08) — §4.15 and §12: the `vibrotactile_40hz` pad is described as a head-worn pad on the temporal wing, not a mastoid-placement LRA pad (`NP-ACC-PRIORITY-001` `OI-ACC-11`, `OI-ACC-13`).** No field, value or language rule changed.
>
> **Rev 70 (2026-12-08) — notes for Rev 65, 67 and 68.** Each copies its history row (number, date and text); those revisions had a row and no note. No design content changed.
>
> **Rev 71 (2026-12-08) — the clinical tACS channel count is the hardware profile's, and a hardware design constant read as one value is generated only while every profile agrees on it (`REQ-NPPS-45`, `REQ-NPPS-46`; `OI-HWPROF-01` (3)).** `CLINICAL_TACS_MAX_CHANNELS` (21 on version 1, the T2 driver's channels, `NP-HW-TCAP-001` §3) and `CVNS_ELECTRODE_COUNT` (2, the collar's contacts) move into `hardware/profiles/hw-v<N>.json`. The compiler and the validator refuse a `channel_count` outside 1 to the profile figure of the version they compile or check for; the compiler's own copy of 21 is gone. The apps' bounds, the Kotlin pad decoder and the firmware read each as one value, through a `fromProfile` entry in `common/npps/constants.json` that names the constant and states no value: `scripts/sync-constants.ts` and `build.rs` fill it in while every profile agrees, and refuse it once two disagree, because an array size, a wire frame or a slider maximum cannot follow the helmet's version. The hub's `NP_CLIN_TACS_CHANNELS` and the HD-tDCS module's `NP_HD_DRIVER_CHANNELS` are both the generated `NP_CLINICAL_TACS_MAX_CHANNELS`, so the firmware no longer spells 21 twice. The versions with a profile must be those with a socket map (`hardware/np_socket_map_v<N>.json`, which stays in its own file). No figure, wire byte or descriptor changes. §4.12, §15.
>
> **Rev 72 (2026-12-08) — §15, `REQ-NPPS-44` (h): the desktop scanner opens the computer's camera only while the scan view is on screen, reads at most five frames a second as brightness through the core, keeps none, closes the camera when the view leaves and reports a missing or failing camera as unavailable.**
>
> **Rev 73 (2026-12-08) — §15, `REQ-NPPS-44` (i): the iOS scanner asks for the camera when the view appears and never at launch, reports a refusal as such with nothing opened, copies only the brightness plane (at most five frames a second), keeps nothing and stops the camera when the view leaves.** No other requirement changed.
>
> **Rev 74 (2026-12-08) — §4.8, §12 and `REQ-NPPS-35`: the hub's visual modes are named, and the hub refuses the combined mode.** The notes said the hub *runs* `irlt`'s old encoding, mode 3, as combined photic + EMDR; since `NP-FW-HUB-001` Rev 128 (`REQ-FWHUB-78` (m), `OI-FWHUB-46`) it refuses that mode at load and at dispatch. The modes are named by what they do, not by number (`NP-CONV-001` §6.1; the user, 2026-12-08); §4.8's table of the mode byte keeps its numbers, being the encoding's definition. No language, compiler or validator change.
>
> **Rev 75 (2026-12-09) — §4.3, §4.6, §4.14, §7, §12 and `REQ-NPPS-47` (new): the HRV protocol reaches the helmet as the HRV library numbers it, and the enumerated values are named (`OI-CONV-10`).** The compiler wrote `combined_pbm`, `tavns_sync` and `eeg_biofeedback` as numbers the library reads as three other protocols; it now writes the library's own and refuses an unknown name, which it used to write as `standalone`. The fourth protocol is spelled `combined_pbm` here too, as every runtime spells it (§4.6 and §7 said `pbm_combined`). §4.14 says no field chooses the cervical side and the compiler writes the right side, as the unwritten byte always meant (`OI-CVNS-16`); §4.3 says what the compiler writes for the EEG notch, reference and gain (`OI-NPPS-EEG-01`). The language is unchanged.
>
> **Rev 76 (2026-12-09) — §4, §4.3, §4.4, §4.9, §4.10, §4.12, §4.13, §12, `REQ-NPPS-48`, `REQ-NPPS-49` and `REQ-NPPS-50` (all new): the helmet chooses the mains notch, the author chooses the reference (`OI-NPPS-EEG-01`, closed; the principal, 2026-12-09), an enumerated value is run as authored or refused, and the EEG electrode groups follow the 10-20 region letters (the principal, 2026-12-09).** Every `eeg_neurofeedback` and `qeeg_21ch` block now asks the helmet to notch the mains it measures where it is used (`NP_EEG_NOTCH_MAINS`), where the compiler wrote 60 Hz, which is wrong where the mains are 50 Hz. A protocol does not know where it will run, and the helmet runs with no device connected (`CLAUDE.md` §4.6), so neither a protocol field nor an app setting could be right everywhere. The measurement is not built (`NP-FW-HUB-001` `OI-FWHUB-52`), and no driver filters on any notch value yet. `eeg_neurofeedback` gains `reference` (`linked_ear`, the default, or `csd`), because the reference changes the signal fed back; an unknown reference is refused on both blocks, where `qeeg_21ch` wrote one as linked ear. A protocol that names no reference compiles to the bytes it did, apart from the notch. **Enumerated values (§4, `REQ-NPPS-49`).** Every field whose values are words now refuses a word it does not list, when the text is parsed and again in the compiler, and the compiler maps each listed word explicitly. Five catch-alls go: an unknown EEG channel group read all eight electrodes, and an unknown TMS target, TMS protocol, clinical tACS waveform or HD-tDCS montage became `DLPFC_L`, rTMS, a triangle or the 4×1 ring. Three reshapes go with them: BES `triangular` ran as a sine and is refused (§4.4), an absent clinical tACS waveform was a triangle and is now the documented sine (§4.12), and `channels: custom` with no electrodes, or with one the headset lacks, read all eight or dropped it and is refused (§4.3). `rear`, listed for `channels`, matched no electrode group and is refused. The app model (Android, desktop and web) defaulted an unknown value itself and dropped `vns_hrv` `side`, `pulse_width`, `trigger` and `burst`; it now refuses what it cannot hold and carries all four, so a `trigger: movement_cue` reaches the compiler and is refused instead of running continuously. **Electrode groups (§4.3, `REQ-NPPS-50`).** `front` reads Fp1 Fp2 F3 F4, where the compiler read Fp1 Fp2, and `central` reads C3 C4, where it read F3 F4 C3 C4. The compiler, this reference and the first app model had each said something different, and none had a source; the 10-20 system's region letters now decide. `08-adhd-focus` uses `front`, so its feedback also reads F3 and F4.
>
> **Rev 77 (2026-12-11) — §4.14, §7 and `REQ-NPPS-60` to `REQ-NPPS-63` (all new): the compiler refuses, before signing, the cervical VNS blocks the hub refuses at upload, and a session-length limit is compared with the whole session (`OI-NPPS-CLAMP-01` (e), (h); `OI-HLIM-16`).** A cervical frequency below 1 Hz is refused by name, where it compiled and the hub refused it (`REQ-NPPS-60`). A cervical block no longer than the library's ramp-up plus ramp-down (10 s and 5 s, now shared constants held equal to the library's), or longer than 65,535 s, is refused by name, measured as the hub measures it (`REQ-NPPS-61`). `max_session_duration` is compared with the run time of the whole session, where it was compared with one on-interval and never checked a continuous block (`REQ-NPPS-62`). The four per-day and per-week limits fields have a requirement, not built (`REQ-NPPS-63`). The §7 example is retitled as an unsourced syntax illustration; no figure changes. No grammar or wire format changes, and a protocol the compiler signed before signs to the same bytes unless the hub would have refused it.
>
> **Rev 78 (2026-12-11) — §14: `REQ-NPPS-34` and `REQ-NPPS-43` are tested again, on the Compose apps (`OI-UI-KMP-05` (5)), except `REQ-NPPS-43` (c), which the browser app does not meet.** The shipped library now loads whole or fails: the Kotlin loader read a file the core could not parse as one that defines nothing and kept that library for the life of the app, so it now fails the load, names each file and why, offers none of the library, and the protocol menu says so and offers to try again. Two parts of `REQ-NPPS-43` were not met and are fixed: the browser wrote the warranty owner's records to `localStorage` in the clear (b), and the apps validated a protocol without the person's shapes (e). (c) is not met because no sealed backup in the browser carries the protocols, so each reload makes a new creator key; whether the browser's *Save my protocols* file is sealed and carries the shapes and keys is the principal's decision (`OI-UI-KMP-05` (3)). No grammar, range or limit changes.
>
> **Rev 79 (2026-12-11) — §4.4, §4.5, §12 and `REQ-NPPS-65` to `REQ-NPPS-69` (all new): every tES site the helmet has is encoded, and a pair is written as authored (`OI-NPPS-CLAMP-01` (d); the principal, 2026-12-10).** The descriptor could say three montages (F3-F4, P3-P4, Fz-Pz), so the compiler wrote every other `electrode_pairs` montage as F3-F4 with the anode at F3, and the parser put Fp1-Fp2 in place of a pair it could not read: eleven of the fourteen shipped tDCS protocols were delivered somewhere other than where they were written, and clinical-35's F4 anode was delivered reversed. A site is now a label of the hardware profile's `TES_SITES` list (the 19 scalp positions of the 10-20 system, with T3, T4, T5 and T6 accepted as the older names of T7, T8, P7 and P8; the principal's ruling, 2026-12-11, `UC-395`), the descriptor carries each pad's site (`NP-FW-HUB-001` §4.6), and the first site of a pair is the anode. A label no site has, a pair naming one site twice, no pair, or more pairs than the helmet drives (one, `TDCS_DRIVEN_PAIRS`; the principal, 2026-12-11) is refused by name, never moved. Thirteen shipped protocols compile at their own sites; clinical-34 names TP3, a 10-10 position, and is refused until Clinical settles its montage (`OI-NPPS-TES-02`). A `bes_tacs` block names no sites and is written at F3 and F4, as before (`REQ-NPPS-69`, `OI-NPPS-TES-03`).
>
> **Rev 80 (2026-12-12) — §7, `REQ-NPPS-63` and `REQ-NPPS-64` (new): only the clinician and researcher app may let a session go past a limit a limits set states, and only on a T2 helmet (the principal, 2026-12-11; `OI-HLIM-16`).** On a T1 helmet, or from the consumer app, a session past a limit is an error that no acknowledgement clears, because a consumer must be assumed not to know enough of the safety risks to consent to them. This answers whether a per-day or per-week limit should ask for an acknowledgement instead (`REQ-NPPS-63`). Nothing in the code changes: the validator already reports every limit it checks as an error and offers no way past it, the four per-day and per-week fields are still not checked, and neither the tier gate (`OI-UPG-08`) nor a clinician and researcher app exists.
>
> **Rev 81 (2026-12-12) — §4, §4.10 and §12: `intensity` is refused on a `tms` block, and §4.10 states the field the compiler reads and the descriptor carries.** §4.10 mapped `intensity` to `intensity_milliamps`, with values in tesla, and the alias table (`common/npps/fields.json`) listed `tms` under `intensity_milliamps`. A `tms` block has no such field: the compiler reads `intensity_percent_mt` (`encode_tms`) and the hub's command carries `intensity_pct_mt` (`np_mod_tms_params_t`). So the parser put the value where nothing read it, and the block ran at the default 110 % MT, whether the author wrote `intensity: 120` or `intensity: 0.3`. `intensity` is now refused on `tms` at the line it is written, with the block's fields (`REQ-NPPS-24`), and the parser checks every `intensity` that way, so an alias that names a field the block does not have is refused, never dropped. It is refused rather than read as % MT because the row gave it in tesla (the coil's field range, `CLAUDE.md` §3, which no protocol field states) and in % MT in the app, so a value written to it cannot be read without guessing which (`REQ-NPPS-16`). The `intensity` error on a modality with no intensity field (`eeg_neurofeedback`, `pbm_deep_1170nm` and the rest) now names the line `intensity` is written on and lists the block's fields, where it named the block's closing line. §4.10's `pulse_count` row said the frequency travels in 16 bits of mHz (at most 65.535 Hz); it travels in 32 (`OI-UINT16-01`), as the `frequency` row and `np_mod_tms_params_t` say. No shipped protocol writes `intensity` in a `tms` block.
>
> **Rev 83 (2026-12-13) — §4.5 and §12: the 30 s tDCS ramp minimum is no longer called hardware-enforced, and §4.5 names the DC charge ceiling the safety MCU enforces, 150 mC/cm² per session, where it named the retired 40 µC/cm².** The validator, the compiler and the hub enforce the ramp minimum; the safety MCU slope check of `OI-SIMFW-27` Q6 B is not built (`NP-DT-001` `DI-SAFE-07`). No requirement or behaviour changes: the 150 mC/cm² is the ceiling already in force (`OI-CHARGE-05`).
>
> **Rev 84 (2026-12-14) — §4, §4.10, §4.15, §6, §12, the composite scale table, `REQ-NPPS-70` and `REQ-NPPS-71` (new): `intensity` is refused on `vibrotactile_40hz`, a `tms` block that states no protocol is written as `rTMS` throughout, the compiler refuses an `rTMS` block whose pulses do not fit, and a composite may not end a `tms` block early.** (1) This reference always had `vibrotactile_40hz`'s `intensity_g` written directly and `intensity` refused there (§4, §4.15, §12), but the alias table read `intensity:` into `intensity_g`; it is now refused at its line with the block's fields (`REQ-NPPS-24`), and the composite scale table names `intensity_g`. (2) A `tms` block that states no `tms_protocol` runs the default, `rTMS`, and the compiler wrote its protocol byte so, but took its timing from the field itself and wrote theta-burst timing, a 200 ms interval and a 50 Hz burst; every byte now follows the protocol it runs (`REQ-NPPS-49` (c)). A `.npps` block was not affected: the parser writes the default. (3) The compiler refuses an `rTMS` block whose pulses do not fit the time it runs, naming the same figures as the validator, because it is the last place before the descriptor is signed (`REQ-NPPS-70`); in a composite it measures each `tms` block in its own protocol, as the validator does. (4) A composite may not end a `tms` block before the end its own protocol gives it, by a layer's `duration` or by a later layer under `override`. The compiler refuses such a composite and the validator reports it, naming both values, because which of the two is meant cannot be known (`REQ-NPPS-71`, §6; the principal, 2026-12-13, ruling `OI-NPPS-TMS-02`, which this revision raised). Until now the layer's value won without a word. A block of any other modality is cut as before.
>
> **Rev 85 (2026-12-15) — §4.10, §6, §12, `REQ-NPPS-70` and `REQ-NPPS-71`: in a composite the outer length holds, and a difference is a warning, never a refusal.** Rev 84 refused a composite that would end a `tms` block early (`OI-NPPS-TMS-02`), and a layer longer than its protocol had always been refused. The principal ruled on 2026-12-14 (`OI-NPPS-COMP-02`) that precedence for length runs from the outside in: a composite's arrangement holds over its layers, a layer's length over its protocol's, and a protocol's over its blocks, each only over what it contains, because a composite reuses parts and a part reused at another length may be meant. §6 now states the rule once (*Which length holds*): a layer runs its protocol as if it lasted the layer's length, shorter or longer, and under `override` a later layer stops an earlier layer's block of its type. The compiler returns a warning with the descriptor for each layer whose length is not its protocol's and for each block taken over while it would still be running, naming both and saying which holds; the validator reports the same warnings, from the same function (`REQ-NPPS-71`). An `rTMS` block's pulses are measured in the time the composite gives it (`REQ-NPPS-70`), and a protocol that a longer layer runs for longer is validated at the layer's length. The four shipped composites are unchanged: five of their layers are shorter than their protocols, and each now carries a warning. The apps' compile call returns the descriptor alone, so the compiler's warnings do not yet reach an author there (`OI-NPPS-COMP-03`).

> **Rev 86 (2026-12-15) — Links only (`NP-CONV-001` §4.5): the first use of each glossary term links its entry in `docs/GLOSSARY.md`, and each reference the References field lists is a link. No requirement, grammar rule or figure changed.**
>
> **Rev 87 (2026-12-26) — §6 and `REQ-NPPS-71` (e): the app shows the compiler's length warnings once it has sent a composite.** The principal ruled on 2026-12-14, on whether to show them at upload (`OI-NPPS-COMP-03`): "Show at upload too". Until this the apps compiled through `compile_json`, which returns the descriptor alone, so the app counted the validator's warnings in the protocol menu and showed the words of neither. JNI, the C ABI and WebAssembly now return the compiler's warnings from the call that returns the descriptor (`compile_report_json`), and the Session screen shows them until they are dismissed. Nothing waits for them, and no descriptor changes.

> **Rev 88 (2026-12-26) — §14, `REQ-NPPS-19`: a protocol whose sockets are only partly covered is not offered, and the refusal lists each socket that falls short and the modules that would fix it (the principal, 2026-12-21, on `OI-HWFIT-01` question (c)).** The row read "partial coverage is eligible but degraded", which the hub's all-or-nothing socket command (`REQ-FWHUB-32`) and the menu (`SWR-TC-05`) contradicted. The check in `common/lib/protocolEligibility.ts` has not followed yet: it and its tests still offer a partly covered protocol.

> **Rev 89 (2026-12-26) — §14, `REQ-NPPS-70`: clinical-15's session is 20 minutes, so none of the nine shipped TMS protocols is refused.** Rev 82 left the protocol refused and waived by name until Clinical decided between a longer session and fewer pulses. The principal kept the 20-minute session on 2026-12-26 (`OI-NPPS-TMS-01`, closed); Clinical has not answered, and the pulse count stays in the register (`UC-383`). The rule is unchanged.
>
> **Rev 91 (2026-12-30) — §14, `REQ-NPPS-44` (j): the browser reads a creator's key code from its camera, as the other hosts do.** The browser lost it when the React app was deleted (2026-12-06). The desktop and the browser now share one scanner over the camera each has. What is read and trusted is unchanged.

**NeurOne Protocol Script (NPPS)** is the text format used to define, share, and store [NeurOne](GLOSSARY.md#neurone) [session protocols](GLOSSARY.md#session-protocol). Files use the `.npps` extension.

## Contents

1. [Basics](#1-basics)  
   1.6 [Single namespace and file loading](#16-single-namespace-and-file-loading)
2. [Value types](#2-value-types)
3. [Protocol block](#3-protocol-block)
4. [Modalities](#4-modalities)  
   4.1 [PBM Transcranial](#41-pbm-transcranial)  
   4.1a [Wavelength — one per block](#41a-wavelength--one-per-block)  
   4.1b [Absolute intensity](#41b-absolute-intensity)  
   4.2 [PBM Intranasal](#42-pbm-intranasal)  
   4.3 [EEG Neurofeedback](#43-eeg-neurofeedback)  
   4.4 [BES / tACS](#44-bes--tacs)  
   4.5 [tDCS](#45-tdcs)  
   4.6 [VNS + HRV](#46-vns--hrv)  
   4.7 [Audio Entrainment](#47-audio-entrainment)  
   4.8 [Visual Stimulation](#48-visual-stimulation)  
   4.9 [qEEG 21-Channel](#49-qeeg-21-channel)  
   4.10 [TMS](#410-tms)  
   4.11 [Deep PBM 1170nm](#411-deep-pbm-1170-nm)  
   4.12 [Clinical tACS](#412-clinical-tacs)  
   4.13 [HD-tDCS](#413-hd-tdcs)  
   4.14 [Cervical VNS](#414-cervical-vns)  
   4.15 [Vibrotactile 40Hz](#415-vibrotactile-40-hz)  
5. [Intervals](#5-intervals)
6. [Composite block](#6-composite-block)
7. [Limits block](#7-limits-block)  
   7a [Wavelength rules block](#7a-wavelength-rules-block)
8. [Zone block](#8-zone-block)
9. [Condition block](#9-condition-block)
10. [Multi-block files](#10-multi-block-files)
11. [Grammar summary](#11-grammar-summary)
12. [Keyword dictionary](#12-keyword-dictionary)
13. [Predefined protocol coverage (source-doc map)](#13-predefined-protocol-coverage-source-doc-map)
14. [Requirements](#14-requirements)

---

## 1. Basics

### Encoding and extension

NPPS files are UTF-8 text with the `.npps` extension.

### Comments

Lines beginning with `#`, or the portion of a line from `#` onward, are ignored.

```
# This entire line is a comment.
duration: 20m    # inline comment
```

### Whitespace

Indentation and blank lines are insignificant. Newlines act as field separators but are otherwise interchangeable with spaces.

### Case sensitivity

All keywords, field names, and enumerated values are **case-sensitive** and lowercase (e.g. `protocol`, `pbm_transcranial`, `sinusoidal`). String values like names, descriptions, and tags are not interpreted by the parser.

### 1.6 Single namespace and file loading

Every `.npps` file the app loads shares **one flat namespace**. There is exactly one namespace; every concept defined in any loaded file — protocols, composites, zones, conditions, limits — is visible to every other loaded file and may be cross-referenced by name. A zone defined in one file can be referenced from a protocol in another; a condition defined once is referenced by many protocols. This is deliberate: one namespace enforces the simplicity and commonality that avoids confusion. Until a proven need for something more sophisticated arises, NPPS uses this single-namespace model with no per-file scoping, imports, or qualified names.

**Directory model.** All loadable `.npps` files live under **one fixed protocol directory** (`/protocols/predefined/` for the shipped library). That directory may contain subdirectories; the **entire tree is read recursively** and every `.npps` file in it is loaded into the single namespace. The location is fixed until a proven need for flexibility arises.

**Name resolution.** References resolve by exact name string:

- A protocol's `conditions` entries must each match the `name` of a loaded `condition` block.
- A `pbm_transcranial` block's named `zones` entries must each match the `name` of a `zone` block in a loaded `.npps` file. **A `zone` block is the only thing a zone reference can resolve to** — a zone has no other origin (§8), and there is nothing to fall back on.

Because the whole tree loads before resolution, definition order and file boundaries do not matter — a protocol may reference a zone or condition defined in a file loaded later. Unresolved references are reported by the loader (`validateNamespaceReferences`) and, for the shipped library, are covered by an automated test.

**A file that does not load is a failed load, not an empty file (Rev 46, `REQ-NPPS-34`).** "The whole
tree loads" is a precondition of resolution, so a runtime that cannot fetch or parse one file of the library has not
loaded the tree. It reports the load as failed, naming each file, offers nothing from that attempt and starts again on
the next attempt. It never reads the file as one that defines nothing: a definitions file read that way leaves every
zone and condition in it unbound while the protocols that name them are still offered. No file is parsed before the
parser itself is loaded (on the web, the [WebAssembly](GLOSSARY.md#webassembly) core).

**Duplicate zone or condition names are an error (Rev 13).** A name is defined once across the
whole tree. If two loaded files define the same zone name — or the same condition name — that is a
collision, reported as an **error**, and **the colliding name is left undefined in the namespace**:
neither definition wins. Any protocol referencing it then fails reference resolution, exactly as if
the name had never been defined.

This replaces the last-write-wins rule, which was unsound. "Later" is not a property the loader
has: the tree is read recursively and nothing guarantees a stable order across platforms, file
systems, bundle layouts or manifest edits, so last-write-wins meant *the winning definition was
whichever the traversal happened to reach last*. For a zone that is a silent change of which
sockets get dosed. Refusing to bind the name makes the outcome the same everywhere and impossible
to consume by accident, which is the only order-independent answer available.

**No build-time cache of protocol content (Rev 14, binding on every runtime).** A runtime reads
`.npps` files **when it runs**. Nothing may parse the library at build time and ship the parsed
result — no generated table of zones, conditions, protocols or composites, in any language, on any
platform, however faithfully it is regenerated.

This is stricter than §8's origin rule and it supersedes that rule's allowance where the two meet.
§8 permits a derived representation whose origin is `.npps`; **the permission does not extend to
one built before the app ships**, because *derived from* and *current with* are different
properties and only the second is what a reader needs.

The reason is that the build cannot bind the future. Nothing stops a `.npps` file changing after
the build — the shipped library is edited, a zone is retuned, a user adjusts a predefined
definition — and when it does, a build-time cache is read **in place of the edit**. The failure is
worse than being wrong: it is *silent and self-consistent*. There is no error, no mismatch and
nothing to notice; the author sees the file they edited plainly on disk and the app confidently
behaving as though it says something else, with no way to tell why their change is not showing up
anywhere. That is a support call with no available answer, and for a zone it is also a wrong-site
targeting path.

**Bundling the files is not caching them.** Copying `protocols/predefined/` into the app package
is the intended mechanism and is what the table above describes — the artefact shipped is the
`.npps` file itself, and reading it is reading the file. What is prohibited is shipping something
*derived from* the file in place of it.

**A generated artefact may still hold hardware facts.** `SocketLattice.generated.{swift,kt}` and
`socketMap.generated.ts` carry socket count, numbering and lattice geometry. Those are not protocol
content: they do not come from `.npps` and change only on an inner-bowl re-tool, which is a rebuild
in any case.

**Manifest.** The shipped library lists its files in `manifest.json` with four arrays: `zones`, `conditions`, `protocols`, `composites`. Definition files (`zones`, `conditions`) are loaded first so all references resolve.

**How each runtime obtains the directory (Rev 9).** `protocols/predefined/` is the single source
of truth and **no runtime transcribes it**. Each takes the real files at build or load time:

| Runtime | Mechanism |
|---------|-----------|
| Web | Fetches `manifest.json` and each file from `/protocols/predefined/` at runtime. |
| Android | The `bundlePredefinedProtocols` Gradle task copies the directory onto `:core`'s resource path; `NPBundledProtocols` reads it from the classloader. [JVM](GLOSSARY.md#jvm) resources rather than Android assets, because `:core` is deliberately a pure-JVM module (ISC-2…4). |
| iOS | The directory is a folder reference in the Xcode target's Resources build phase; `NPBundledProtocols` reads it from `Bundle.main`. |
| Windows | The csproj copies the directory beside the assembly (`CopyToOutputDirectory`); `NPConditionRegistry` reads `00-conditions.npps` from `AppContext.BaseDirectory` with a targeted `condition`-block reader. Windows has no full NPPS parser. |
| Simulator | Fetches `manifest.json` and each file from `../protocols/predefined/` at load time and parses them with a browser bundle of the web parser. Requires [HTTP](GLOSSARY.md#http) — `fetch()` is blocked at a `file://` origin, so the former double-click workflow is gone (NP-SIM-001-HOWTO §3). |

**Every runtime loads the whole manifest, definitions first.** iOS and Android implement
`zone` and `condition` top-level blocks as of Rev 10 (closing `OI-NPPS-MOBILE-01`), so both read
`00-zones.npps` and `00-conditions.npps` into the same namespace the web parser builds, and both
validate a protocol's zone and condition references against it. Windows has no NPPS parser and
reads `00-conditions.npps` with a targeted `condition`-block reader (`NPConditionRegistry`); the
condition grammar is a quoted name plus quoted string fields, so that covers it. **No runtime
holds a generated transcription of any of it** — see *No build-time cache* below.

---

## 2. Value types

### Strings

Quoted with double quotes. Backslash escapes: `\"`, `\\`, `\n`, `\t`.

```
name: "Gamma Focus"
description: "40Hz entrainment with \"GENUS\" protocol."
```

Unquoted identifiers are also accepted where a string is expected (useful for enum values):

```
channels: all     # same as channels: "all"
waveform: sinusoidal
```

**What may appear unquoted (Rev 6).** A bare identifier is `[A-Za-z_][A-Za-z0-9_]*` — the same
shape a field key takes. **Everything else must be quoted.** Every value is therefore a plain
identifier, a number, a boolean or a quoted string, each of which maps onto a [JSON](GLOSSARY.md#json) scalar:

| Value | Written |
|-------|---------|
| Plain identifier | `waveform: sinusoidal`, `target: DLPFC_L`, `tms_protocol: rTMS` |
| Number, optionally with a unit suffix | `duration: 20m`, `frequency: 40Hz`, `intensity: 80%` |
| Boolean | `closed_loop: true` |
| **Starts with a digit and is not a plain number** | `wavelength: "808nm"`, `tags: ["1064nm"]` |
| **Contains a hyphen** | `tags: ["wind-down", "all-modalities"]` |

Two lexer rules that used to admit the last two rows unquoted were removed, and the shipped
library was migrated. Unquoted, these now fail with a message naming the fix, rather than
mis-lexing:

```
Unquoted value '808nm' — values that start with a digit and are not a plain
number must be quoted, e.g. "808nm"
```

Unit suffixes and `#` comments are unaffected and remain part of the format.

### Numbers

Integer or floating-point. Optionally followed by a **unit suffix** that the lexer attaches to the token:

| Suffix | Meaning | Example |
|--------|---------|---------|
| `Hz`   | Frequency in hertz | `40Hz` |
| `%`    | Percentage (0–100) | `25%` |
| `mA`   | Current in milliamps | `1.5mA` |
| `mW_cm2` | [Irradiance](GLOSSARY.md#irradiance) in mW/cm² | `300mW_cm2` |
| `dB`   | Sound pressure level in [dB](GLOSSARY.md#db) SPL | `72dB` |
| `s`    | Duration in seconds | `30s` |
| `m`    | Duration in minutes | `20m` |

Unit suffixes are cosmetic on most numeric fields; the parser reads the raw number. **Two fields are the exception: `irradiance` and `volume` REQUIRE their unit** (`mW_cm2`, `dB`), and a `%` or a wrong unit on them is an error (§4.1b). The unit is the point: it is what stops a percentage of an unnamed baseline passing as a dose. **Duration fields** (`duration`, `start`, `interval_on`, `interval_off`) use the suffix to convert minutes to seconds automatically.

```
duration: 20m        # stored as 1200 seconds
interval_on: 90s     # stored as 90 seconds
irradiance: 300mW_cm2  # stored as 300 mW/cm²
frequency: 40Hz      # stored as 40
```

Negative numbers are supported: `-5`.

### Booleans

```
closed_loop: true
eeg_adaptive: false
```

### Arrays

Comma-separated values inside `[ ]`. Trailing commas are not required. Newlines inside arrays are allowed.

```
tags: [focus, gamma, 40Hz, cognitive]
electrode_pairs: [["Fp1", "P3"], ["F3", "P4"]]
allowed_bands: [alpha, theta, gamma]
```

Tag arrays accept unquoted identifiers and keywords as elements.

### Reference arrays

A `references` value is an array whose elements are each either a **bare [URL](GLOSSARY.md#url)/path string** or a **`[label, url]` pair**:

```
references: [
    "https://doi.org/10.1000/example",
    ["Cassano 2018 RCT", "https://doi.org/10.1089/photob.2018"],
    ["PBM database §4", "docs/pbm_neuro_protocols.md#4-depression-major-depressive-disorder--grade-b"]
]
```

A bare string is shown as its own link text; a pair shows `label` and links to `url`. Links may be external (`https://…`) or in-repo document paths.

---

## 3. Protocol block

A protocol block defines a single session. The protocol name is declared inline in the block header:

```
protocol "Gamma Focus" {
    ...
}
```

### Metadata fields

| Field | Type | Default | Description |
|-------|------|---------|-------------|
| `id` | string | auto [UUID](GLOSSARY.md#uuid) | Stable UUID. Present in predefined files. When present, marks the protocol as predefined. |
| `description` | string | `""` | Human-readable description. |
| `author` | string | `"NeurOne"` | Creator name. |
| `version` | string | `"1.0"` | The release version, `major.minor`, both whole numbers. How a developer edit changes it is in *Release version of a predefined protocol* below. |
| `family_id` | string | absent | *(Rev 20)* A random 128-bit id written as UUID text (8-4-4-4-12 hex digits), the same for every variant of one authored protocol (`SWR-FM-01`). Authored once and never regenerated: a predefined protocol's id is fixed in its file. **It is not part of the content hash and is never sent to the helmet.** Read as lowercase. Anything else is a parse error. Also accepted on a `composite`. |
| `hardware_version` | — | **not a protocol field** | *(Rev 20; withdrawn Rev 30)* Only a zone states a hardware version, in its `hardware_version N { sockets: [...] }` block (§8). A protocol or composite that has the field is a parse error. The helmet hardware version a named zone resolves against comes from the compile call (`SWR-HV-05`, `SWR-HV-07`), not from the protocol. |
| `used` | bool | `false` | *(Rev 26)* The protocol has run in a session (`SWR-WO-03`). Read as `isUsed`; written only when `true`. Carried in the full form of an export and merged by OR on import; **not written in the share form** (`NP-SW-001` `SWR-WO-07`), which also writes a new `id` and `family_id`; advisory, not a security control, and not part of the content hash. Also accepted on a `composite`. |
| `readonly` | bool | `false` | Prevents editing or deletion in the app. |
| `tags` | string array | `[]` | Freeform category labels. |
| `duration` | duration | `20m` | Fixed session length. |
| `interval_count` | int | — | Alternative to `duration`: session runs for N modality intervals. *(Rev 27, 28)* Each block's interval cycle runs `count` times (a block's own `repeat` wins), a whole number of 1 or more. The compiler writes the session length computed from the resulting schedule as the descriptor's total length; a block with no interval makes the session endless and is an error. |
| `sessions_per_week` | whole number | absent | *(Rev 19)* How many sessions a week the course runs, as the protocol's source states it. Metadata: it never reaches the hub. A value that is not a whole number of 1 or more is a validation error. |
| `course_weeks` | whole number | absent | *(Rev 19)* How many weeks the course runs. Metadata, as `sessions_per_week`. |
| `conditions` | string array | `[]` | Conditions under which the app may suggest this protocol. **Not a claim of effect:** listing a condition says when the protocol is offered, not that it treats, prevents or affects that condition ([the principal](GLOSSARY.md#the-principal), 2026-11-29). Each entry MUST match the `name` of a loaded `condition` block (§9). Used for filtering/search and to surface condition definitions to the user. |
| `references` | reference array | `[]` | Links to documents that define the protocol or show what it is good for (evidence, applicability, expected results). Each entry is either a bare URL/path string or a `[label, url]` pair (§2, Reference arrays). Openable in an external browser. |

**Conditions field.** The `conditions` list uses standard medical condition names, each defined once in a `condition` block that carries a link to an external definition (e.g. Wikipedia / ICD-11). When a user is selecting a condition, the app offers to open that link in an external browser so they understand what the condition is. A condition name that does not resolve to a loaded `condition` block is a reference error (§1.6).

```
protocol "PBM — Depression (DLPFC)" {
    id: "30000004-0000-0000-0000-000000000000"
    tags: [pbm, clinical, depression]
    conditions: ["Major Depressive Disorder"]
    references: [
        ["PBM protocol database §4 (Grade B)", "docs/pbm_neuro_protocols.md#4-depression-major-depressive-disorder--grade-b"],
        ["Cassano 2018 DB RCT", "https://doi.org/10.1089/photob.2018"]
    ]
    duration: 20m
    ...
}
```

### Release version of a predefined protocol

`version` is `major.minor`, and every shipped file carries one. `SWR-PL-05` governs how it changes (all 81 files are at `"1.0"` today, as no release has been done):

- **Every predefined protocol is at `1.0` until a release is done.**
- **Edits to a predefined protocol after a release cause a change of at least a minor step in its version.** `1.0` becomes `1.1`, `1.1` becomes `1.2`.
- **That change is locked in only when a release is done.** Once the number has changed, further edits before the next release do not change it again; the edits made between two releases move it once.
- **A major change also counts as a minor one.** A major step raises the first number and resets the second: `1.4` becomes `2.0`. Many minor changes may also make a release major.
- **NeurOne decides which is which, case by case**, and may add rules. None is written here: `OI-UI-KMP-10` P5 leaves "what a major change is" open, and this section does not close it.
- A version never goes down and is never reused for different content. The content of a superseded release stays retrievable by its hash (`SWR-PL-05`; not built).

The Rev 20 change added `family_id` and `hardware_version` to every file and left `version` alone. Under this rule that is correct: no release has been done, so the version has not moved. Whether adding identity metadata after a release is an edit that forces a minor step is the principal's to rule; it is not decided here. How a release version is shown to a user is open (GitHub #568).


### Modality blocks

Modalities follow the metadata fields, each as a typed block (see §4):

```
protocol "Gamma Focus" {
    id: "10000001-0000-0000-0000-000000000000"
    description: "40Hz multi-modal entrainment."
    author: "NeurOne"
    version: "1.0"
    readonly: true
    tags: [focus, gamma, 40Hz]
    duration: 20m

    pbm_transcranial {
        wavelength: "808nm"
        irradiance: 300mW_cm2
        frequency: 40Hz
        duty_cycle: 25%
        zones: ["All"]
    }

    eeg_neurofeedback {
        band: gamma
        channels: all
        closed_loop: true
    }
}
```

---

## 4. Modalities

Each modality is a typed block. The block keyword is the modality type:

```
pbm_transcranial {
    wavelength: "808nm"
    irradiance: 300mW_cm2
    frequency: 40Hz
    ...
}
```

### Field aliases

The following short names are accepted anywhere and map to the canonical name:

| Short alias | Canonical name |
|-------------|---------------|
| `frequency` | `frequency_hz` |
| `duty_cycle` | `duty_cycle_percent` |
| `closed_loop` | `closed_loop_enabled` |
| `binaural_hz` | `binaural_beats_hz` |
| `isochronic_hz` | `isochronic_tones_hz` |
| `noise` | `noise_type` |
| `irradiance` | `irradiance_mw_cm2` (PBM; unit suffix `mW_cm2` required) |
| `volume` | `volume_db` (audio; unit suffix `dB` required) |
| `breathing_rate` | `resonance_breathing_rate` |
| `ramp` | `ramp_seconds` |
| `emdr_cadence` | `emdr_cadence_hz` |

The `intensity` alias is context-dependent: it maps to `intensity_milliamps` for electrical modalities (`bes_tacs`, `tdcs`, `vns_hrv`, `clinical_tacs`, `hd_tdcs`, `cervical_vns`). **It is refused on the optical modalities** (`pbm_transcranial`, `pbm_intranasal`, `visual_stimulation`): their intensity is `irradiance` (§4.1b), and `visual_stimulation` has no percentage intensity and, so far, no absolute one. **It is refused on `tms`**, at the line it is written and with the block's fields, as any key a block does not have is (`REQ-NPPS-24`): a TMS block's intensity is `intensity_percent_mt`, a percentage of the person's measured motor threshold (§4.10). **It is refused on `pbm_deep_1170nm` and `vibrotactile_40hz`** too, by the same rule (`REQ-NPPS-24`): write `intensity_mw_cm2:` and `intensity_g:` directly.

### Enumerated values are refused, never defaulted *(Rev 76)*

A field whose Values cell lists words takes one of those words, spelled as listed, or the protocol is refused when the text
is parsed, with a message naming the value and the words it may be (`REQ-NPPS-49`). A field the block leaves out takes the
default its row names, and only then. The compiler refuses again any other value that reaches it as JSON from an app's model,
and writes each listed value as the helmet delivers it, or refuses it when the helmet cannot: no value falls through to
another. Until Rev 76 the parser carried an unknown word through and the compiler gave it whatever its last
branch wrote, so `channels: rear` read all eight electrodes, BES `waveform: triangular` ran as a sine, a TMS target the
compiler did not know became `DLPFC_L`, and an unknown TMS protocol, clinical tACS waveform or HD-tDCS montage became [rTMS](GLOSSARY.md#rtms), a
triangle or the 4×1 ring. The Android, desktop and web app model went further and gave an unknown value its own default
before the compiler saw it, and dropped the `vns_hrv` `side`, `pulse_width`, `trigger` and `burst` it had no field for. The
words are listed once, as `values` in `common/npps/fields.json`, which every runtime reads.

---

### 4.1 PBM Transcranial

Photobiomodulation via scalp-facing [LED](GLOSSARY.md#led) zones.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `irradiance` | `irradiance_mw_cm2` | number, `mW_cm2` | **Required.** Peak irradiance at the scalp, for this block's wavelength alone (§4.1b). ≤ 400 (CLAUDE.md §3) |
| `frequency` | `frequency_hz` | number | 0 ([CW](GLOSSARY.md#cw)) or a frequency the descriptor carries (the former 0.5–100 was a default with no source, `UC-082`). **The descriptor carries 32-bit millihertz** (0 = CW, up to 4,294,967.295 Hz), so a value above that, negative, or below one millihertz is refused by the compiler and never rounded or capped (`REQ-NPPS-33`; `OI-PBMTILE-01`, the principal, 2026-11-21). Whether the tile realises it is the tile's to say, and a refusal fails the command at the hub |
| `duty_cycle` | `duty_cycle_percent` | number | 0–100. The 25 % cap is retired (CLAUDE.md §3, Rev 59): duty is the protocol's. **The validator, the compiler and the hub still refuse above 25 %,** until `NP-HW-HEXTILE-001` `OI-HEXTILE-31` replaces them with a pre-signing check (the hub and the compiler clamped until 2026-11-11; they now refuse, `NP-FW-HUB-001` `REQ-FWHUB-78` and `REQ-NPPS-33` (a)). **So a CW block, 100 % duty, parses and is refused by all three.** The register is 0.5 % per step; a duty above 0 and under 0.25 % would be written as 0 and is refused |
| `zones` | `zones` | string array \| `clinician_selected` | A **named-zone-reference array** (§8), or the keyword `clinician_selected` |
| `wavelength` | `wavelength` | string | **Required.** **One wavelength**, e.g. `"810nm"` (§4.1a). The combined names `"660_808nm"` and `"660_808_1064nm"` are retired. **Quoted** (§2) |

**Zones are module sets (Rev 2).** With the module redesign a zone is a **named set of modules** (§8), not a fixed hardware index. The preferred way to target zones is to reference zone definitions by name:

```
pbm_transcranial {
    wavelength: "808nm"
    irradiance: 300mW_cm2
    frequency: 40Hz
    duty_cycle: 25%
    zones: ["Frontal Left", "Frontal Right"]   # named zone references (§8)
}
```

Each string must match the `name` of a `zone` block in a loaded `.npps` file (§8) — the only place a zone is ever defined. The shipped library defines fourteen of them in `00-zones.npps`, among them `Frontal Left/Right`, `Temporal Left/Right`, `Parietal Left/Right` and `Occipital Left/Right`; a zone a user writes in their own file is referenced in exactly the same way and is not a lesser kind of zone.

**Accepted `zones` forms — there are exactly two:**

| Form | Meaning |
|------|---------|
| `zones: ["Frontal Left", …]` | **named zone references** (§8). Each name must resolve to a `zone` block in a loaded `.npps` file — the only source of a zone definition. |
| `zones: clinician_selected` | The target is patient-specific and cannot be predefined — the operator picks the sockets before the protocol runs (NP-CFG-UI-001), as where the evidence targets a lesion rather than an anatomical landmark. |

> **The five-slot selectors are retired and do NOT parse** — `all`, `front`, `rear`, `custom`,
> `custom_zones` and numeric `zones: [0, 1, 2]` are rejected, not accepted and ignored.
> Omitting `zones` defaults to `["All"]`, the whole-helmet zone in `00-zones.npps`.

`frequency: 0` (or `0Hz`) selects continuous-wave (CW) mode. **CW has no [duty cycle](GLOSSARY.md#duty-cycle) (Rev 18, `OI-SESPWR-03`).** With `frequency: 0`, `duty_cycle` may be omitted or written `100%`; any other value is a parse error, and the block is read as 100 % duty either way. This holds for `pbm_transcranial`, `pbm_intranasal` and `pbm_deep_1170nm`. To pulse, give a frequency above 0. **Every runtime enforces it** (2026-10-06): the PEG grammar and the web, iOS and Android parsers refuse the block, and the iOS and Android validators and the web, iOS, Android and Windows hub compilers refuse a CW definition whose duty is not 100 %, because a definition built in an editor never passes a parser (Windows has none). The validators and compilers check all three modalities that carry both fields, and their tests assert it. The shared fixture `error_cw_with_duty` asserts the parse refusal.

### 4.1a Wavelength — one per block

**A `pbm_transcranial` block states one wavelength, exactly as the protocol's source used it**,
whether or not the helmet carries it:

```
pbm_transcranial {
    wavelength: "810nm"      # Schiffer 2009 used 810 nm; the helmet's channel is 808 nm
    irradiance: 250mW_cm2    # Schiffer 2009's stated irradiance
    frequency: 0Hz
    duty_cycle: 100%
    zones: ["Frontal Left"]
}
```

| Form | Meaning |
|------|---------|
| `"<N>nm"`, e.g. `"810nm"`, `"632.8nm"` | One requested wavelength. The wavelength rules (§7a) say which emitter channel delivers it. The block drives **that channel only**, and every other channel on the tile is commanded to zero, which the tile holds as gate-off (`NP-FW-HEXTILE-001` §5.3) |
| `"660_808nm"`, `"660_808_1064nm"` | **Retired (Rev 18).** They named channels, not a source's wavelength, and welded independent emitters into one block. Refused with the blocks that replace them: write `"660nm"` and `"808nm"` as two blocks, each with its own irradiance. |

`"1064nm"` is an ordinary single wavelength: the default rules map it to the 1064 nm channel (CH_C).

**Mapping is configuration, and a failed mapping is a refusal.** A wavelength no rule accepts is
not delivered on the nearest channel. The protocol is shown as unavailable on every helmet, with a
pointer to the rules rather than to modules, and the compiler refuses it. A value that is not a
wavelength (`"red"`, `"810"`) is a validation error.

**Several wavelengths, several blocks.** Each wavelength is independently controlled (CLAUDE.md
§3), so a protocol that runs 660 nm and 810 nm writes two blocks. They may run in parallel or in
series (§5). **Two blocks that share a tile at the same time must match in window, frequency and
duty, and drive different channels.** The compiler then merges them into the one command the tile
accepts. Anything else is refused, because a tile takes one frequency, one duty and one schedule
for all its channels (`NP-FW-HUB-001` §4). Delivering one of the two, or averaging them, would be
a stimulus nobody authored.

**Each block states its own irradiance (§4.1b).** Splitting a source that used 660 and 808 nm
together means two blocks, and the author decides each wavelength's irradiance. A protocol whose
source used one wavelength writes one block; it no longer drives a second channel the source did not.

**Safety terms are not relaxed by mapping.** They are evaluated on the channel actually driven,
and they add across wavelengths on the same tissue (CLAUDE.md §3).

---

### 4.1b Absolute intensity

*(Rev 18.)* **A PBM block states how much light it delivers, in mW/cm², and an audio block how loud
it is, in dB. Neither is ever a percentage.**

```
pbm_transcranial {
    wavelength: "808nm"
    irradiance: 300mW_cm2        # peak irradiance at the scalp, this wavelength alone
    frequency: 40Hz
    duty_cycle: 25%
    zones: ["Vault (excl. Occipital)"]
}
```

| Field | Canonical | Unit | Meaning |
|-------|-----------|------|---------|
| `irradiance` | `irradiance_mw_cm2` | `mW_cm2` | Peak irradiance at the scalp surface during the on-period, for the block's wavelength alone. The time average is this × duty (Chun 2026: 300 mW/cm² at 25 % is 75 mW/cm² average) |
| `volume` | `volume_db` | `dB` | Sound pressure level at the ear in dB SPL (§4.7) |

**Why not a percentage.** A percentage is a fraction of a baseline, and the baseline belongs to the
hardware: the emitter, the driver current limit, the tile's emitter count, the amplifier gain. When
any of them changes, "80 %" is a different stimulus and nothing in the protocol file says so. A
figure in mW/cm² or dB keeps its meaning across hardware revisions, which is what lets a protocol be
checked against a trial or a safety limit directly.

**Rules.**

- **The unit is required on the short names.** `irradiance: 300` and `volume: 72` are errors, as are
  `irradiance: 80%` and `volume: 70%`. The canonical names (`irradiance_mw_cm2: 300`) carry the unit
  in the key and take a bare number.
- **The percentage spellings are refused**, not converted: `intensity` and `intensity_percent` on
  `pbm_transcranial`, `pbm_intranasal` and `visual_stimulation`, and `volume_percent` on
  `audio_entrainment`. Refusing is the point: a converted number would carry the old baseline along.
- **Both fields, and `wavelength`, are required.** A defaulted irradiance or sound level is a
  stimulus nobody authored.
- **Irradiance is per wavelength.** The safety sum (CLAUDE.md §3) adds the blocks on one tile; it is
  not in this field.
- **The compiler converts, and refuses what the hardware cannot do.** `pbmDrive.ts` holds the
  full-scale irradiance of each channel and the audio calibration. A block asking for more than its
  channel delivers (a 250 mW/cm² block on the 1064 nm channel, which delivers 28) is refused, never
  clamped, because a reduced dose is a different stimulus (CLAUDE.md §3). Those table values are
  design targets or placeholders, not measurements (register rows UC-064 to UC-066).

**What is not changed.** TMS `intensity_percent_mt` is a percentage of a **measured per-patient
motor threshold**, a baseline that is stated and does not move with the hardware, so it stays.
`intensity_scale` on a composite layer multiplies the referenced protocol's own absolute values.
`visual_stimulation` has no percentage intensity and no absolute one yet.

**Runtimes (Rev 18).** The grammar and all four runtimes implement this, and the shared fixtures in
`npps/fixtures` assert it on web and Android (the five `error_*` refusals and `absolute_quantities`).
iOS and Windows are written to the same rules and build and test green in CI (`OI-NPPS-ABS-01`, closed 2026-10-06; what it left open is `OI-NPPS-ABS-02`). The mobile and Windows
session wires carry the absolute values as they are: `irradianceMWcm2` and `volumeDb`, an intranasal
`wavelength`, and a scalp dose in J/cm² (irradiance × duty × time) in place of the old 0.4 W
placeholder.

---

### 4.2 PBM Intranasal

Bilateral intranasal probe.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `wavelength` | `wavelength` | string | **Required.** One wavelength; the probe carries the 660 nm and 808 nm channels, so a value mapping to the 1064 nm channel is refused. Two wavelengths, two blocks |
| `irradiance` | `irradiance_mw_cm2` | number, `mW_cm2` | **Required** (§4.1b) |
| `frequency` | `frequency_hz` | number | 0 (CW) or a whole-Hz value the descriptor carries (the former 0.5–100 was a default, `UC-082`) |
| `duty_cycle` | `duty_cycle_percent` | number | 1–25. Above 25 is refused by the validator, the compiler and the hub, never encoded as 25 (`REQ-NPPS-33` (a), `REQ-FWHUB-78` (d)); CW (100 %) is refused with it until `OI-HEXTILE-31` |

```
pbm_intranasal {
    wavelength: "660nm"
    irradiance: 60mW_cm2
    frequency: 40Hz
    duty_cycle: 25%
    interval_on: 15m
    interval_off: 15m
    repeat: 1
}
```

---

### 4.3 EEG Neurofeedback

Closed-loop neurofeedback via the EEG electrode array.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `band` | `band` | string | `delta` `theta` `alpha` `beta` `gamma` `alpha_theta` `gamma_theta` |
| `channels` | `channels` | string | `all` (the default when absent, all eight) `front` (Fp1 Fp2 F3 F4) `central` (C3 C4) `custom` (the electrodes `custom_channels` names; the only way to read P3 and P4 alone). The groups follow the [10-20 system](GLOSSARY.md#10-20-system)'s region letters (`REQ-NPPS-50`). `rear` was listed until Rev 76; no electrode group ever matched it, so it read all eight electrodes, and it is now refused (`REQ-NPPS-49`) |
| `custom_channels` | `custom_channels` | string array | The electrodes `channels: custom` reads, from the headset's eight: `Fp1` `Fp2` `F3` `F4` `C3` `C4` `P3` `P4`, e.g. `["Fp1", "P4"]`. The compiler refuses any other label, and refuses `custom` with none named, where it read all eight |
| `closed_loop` | `closed_loop_enabled` | bool | `true` `false` |
| `reference` | `reference` | string | `linked_ear` (the default when absent) `csd`; any other value is refused by the compiler (`REQ-NPPS-48`) |

```
eeg_neurofeedback {
    band: gamma
    channels: all
    closed_loop: true
}
```

**What the helmet sets, not the protocol** *(Rev 76)*. No field sets the mains notch. The compiler asks the
helmet to notch the mains it measures where it is used (`NP_EEG_NOTCH_MAINS`), for this block and for `qeeg_21ch`: the helmet
measures the line frequency at the session's start and notches 50 Hz or 60 Hz, or neither when neither shows (the principal,
2026-12-09, `OI-NPPS-EEG-01`). A protocol does not know where it will run, and the helmet runs with no device connected
(`CLAUDE.md` §4.6), so a field or an app setting would be wrong after the helmet travels. The measurement is not built
(`NP-FW-HUB-001` `OI-FWHUB-52`); the hub's driver stores the notch and the reference and does not yet configure the converter
from them (`NP-SIM-FW-001` §14). The amplifier gain is 24× (the ADS1299's own code 6) for every block.

**`reference`** *(Rev 76)*. Linked ear (A1 and A2) unless the block says `csd`, current source density, a
spatial filter that changes what the feedback measures, which is why it is the author's. It is not `qeeg_21ch`'s field: `cz`
and `average` are the cap's and are refused here, as `csd` is refused there.

**The electrode groups** *(Rev 76)*. A group reads the electrodes whose 10-20 region letters its name
says, and no others (`REQ-NPPS-50`; the principal, 2026-12-09): `front` the frontopolar and frontal sites (Fp1 Fp2 F3 F4),
`central` the central sites (C3 C4). The letters are the 10-20 system's own (Fp frontopolar, F frontal, C central, P
parietal: H. H. Jasper, "The ten-twenty electrode system of the International Federation", *Electroencephalography and
Clinical Neurophysiology* 10 (1958) 371–375; American Clinical Neurophysiology Society Guideline 2, "Guidelines for
Standard Electrode Position Nomenclature", *J. Clin. Neurophysiol.* 33 (2016) 308–311). Until Rev 76
three definitions disagreed and none had a source: the compiler read Fp1 Fp2 for `front` and F3 F4 C3 C4 for `central`,
this reference said C3 C4 for `central`, and the first app model said Fp1 Fp2 F3 F4 and C3 C4 P3 P4. A protocol written
with `front` before this revision, `08-adhd-focus` among them, now reads F3 and F4 as well; one written with `central`
no longer reads them. The order in which the hub's converter digitises the eight sites is not yet documented
(`NP-FW-HUB-001` `OI-FWHUB-34`); the groups name sites, and the channel mask's bit order is `np_hub_types.h`'s.

---

### 4.4 BES / tACS

Brainwave Entrainment Stimulation (consumer name) / transcranial alternating current stimulation.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | `intensity_milliamps` | number | 0–1 ([T1](GLOSSARY.md#t1)), 0–4 ([T2](GLOSSARY.md#t2) clinical) |
| `frequency` | `frequency_hz` | number | 0.5–40 |
| `waveform` | `waveform` | string | `sinusoidal` (the default when absent) `square` `triangular`. **`triangular` is refused by the compiler:** the hub's BES driver has a sine and a biphasic square only, and a triangle was run as a sine until Rev 76 (`REQ-NPPS-49`) |

```
bes_tacs {
    frequency: 40Hz
    intensity: 0.8mA
    waveform: sinusoidal
    interval_on: 30s
    interval_off: 30s
}
```

**A `bes_tacs` block names no sites, and the compiler writes F3 and F4 (Rev 79, `REQ-NPPS-69`).** The descriptor
carries the two sites of a BES/tACS command as it does tDCS's (`NP-FW-HUB-001` §4.6), and the language has no field to choose
them, so the compiler writes the montage it always wrote, read from the hardware profile's `TES_SITES`. A [charge-balanced](GLOSSARY.md#charge-balanced-biphasic)
waveform has no anode, so the order says nothing. A site field is `OI-NPPS-TES-03`.

---

### 4.5 tDCS

[Cortical Priming Stimulation](GLOSSARY.md#cortical-priming-stimulation) (consumer name) / transcranial direct current stimulation.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | `intensity_milliamps` | number | 0.1–2.0 |
| `electrode_pairs` | `electrode_pairs` | array of `[anode, cathode]` pairs | labels of the helmet's [tES](GLOSSARY.md#tes) sites (`TES_SITES`, below); 1 to 3 pairs in the language, and as many as the helmet drives (one on version 1) |
| `ramp` | `ramp_seconds` | number | 30 or more (default 30). A value under 30 is an error: 30 s is the minimum (`CLAUDE.md` §3, `NP-DT-001` `DI-SAFE-07`). The compiler and the hub refuse it too; neither lengthens it (`REQ-NPPS-33` (a), `REQ-FWHUB-78` (b)). The [safety MCU](GLOSSARY.md#safety-mcu) does not check the ramp: its slope check (`OI-SIMFW-27` Q6 B) is not built. Whole seconds, at most 65535 |

```
tdcs {
    intensity: 1.5mA
    electrode_pairs: [["F3", "Fp2"]]
    ramp: 30s
    interval_on: 20m
    interval_off: 20m
    repeat: 1
}
```

The safety MCU enforces the DC [charge ceiling](GLOSSARY.md#charge-ceiling), 150 mC/cm² per session per electrode against the declared pad area, regardless of script values (`CLAUDE.md` §3, `NP-DT-001` `DI-SAFE-01`); the 40 µC/cm² per phase is the ceiling of the charge-balanced channels and is not tDCS's. The 30 s minimum ramp is enforced by the validator, the compiler and the hub, not by the safety MCU (the `ramp` row above); the `ramp` field sets the ramp the hub commands.

**A `tdcs` block states no electrode area (Rev 61).** The pad is a part of the product (the T1
tES pads, `NP-ART-001` A18, which BES/tACS uses too), so its area is a **hardware design constant**: `TES_PAD_AREA_CM2` in
the hardware profile of each helmet hardware version, `hardware/profiles/hw-v<N>.json` (25 cm² on version 1, [PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated),
`UC-006`). Three things about it are worth stating plainly, because each is a way of getting it wrong:

- **It is the area of ONE electrode, not the montage total.** [Charge density](GLOSSARY.md#charge-density) is a per-electrode
  quantity — the full session current passes through each electrode of a pair — so the value does
  not change when pairs are added. Every runtime divides by this number alone.
- **`electrode_pairs` does not imply it, and neither does the protocol.** Those are 10-20 *sites*; the
  pad clipped to a site is the one the helmet ships with. A protocol refers to the profile only through
  the hardware version it is compiled for: the compile call is given the target helmet's version, the
  compiler takes the area from that version's profile, and the version is stamped in the descriptor
  header (`SWR-HV-08`). A version with no profile is refused, never given another version's area.
- **It is not advisory.** The compiler writes the profile's area into the signed session descriptor
  (`np_mod_tdcs_params_t.electrode_area_mcm2`, floored to milli-cm²) and the Class C safety MCU derives
  its charge limit from it. **`electrode_area_cm2` is not a field:** a block that states it is a parse
  error naming `TES_PAD_AREA_CM2`, a definition carrying `electrodeAreaCm2` is refused by the compiler and
  the validator, and the writer never writes it. From Rev 16 to Rev 61 the area was authored
  here (`OI-CHARGE-04`); it was withdrawn because the same pad was held to two areas, the protocol's for
  tDCS and the device constant for BES.

**`electrode_pairs` names the pads' sites, and the order of a pair is its polarity (Rev 79; `OI-NPPS-CLAMP-01` (d),
the principal, 2026-12-10).** Each pair is `[anode, cathode]`: the current flows from the first site to the second, and the compiler
writes the pair as authored, never reordered, substituted or dropped (`REQ-NPPS-67`). Where a pad can go is also a hardware
design constant: `TES_SITES` in the hardware profile of the helmet's version, a list of sites, each the list of its names.
On version 1 it is the 19 scalp positions of the international 10-20 system (Fp1, Fp2, F7, F3, Fz, F4, F8, T7, C3, Cz, C4, T8,
P7, P3, Pz, P4, P8, O1, O2), and T3, T4, T5 and T6 are accepted as the older names of T7, T8, P7 and P8. A label matches a site
whatever its case. **The list is the principal's ruling** (2026-12-11), and a ruling is not a derivation (`UC-395`): no
document yet says where the T1 pads can be placed (`OI-ART-11`, `OI-MMSOCK-11`), so the set is not derived from the pads. The earlobes (A1, A2)
are not sites, and neither is any position outside the 10-20 set (TP3, FC3, [Oz](GLOSSARY.md#oz)). A site's place in the list is its code in the
signed descriptor (`np_mod_tdcs_params_t` `anode_site`, `cathode_site`), so the list is the wire's as well as the language's.
The compiler and the validator refuse, by name and before signing:

- a label no site of the version has (`REQ-NPPS-65`). It is never placed at another site; clinical-34's TP3 is the shipped case;
- a pair naming one site twice, under one name or two (T7 and T3), which is no current path (`REQ-NPPS-66`);
- a block with no pair, or with more pairs than the version drives (`TDCS_DRIVEN_PAIRS`, one on version 1, the principal's ruling
  of 2026-12-11: the hub has one tDCS channel and a command names one anode and one cathode). How a second or third pair would be delivered is in no
  hardware document (`OI-NPPS-TES-01`), so the language's three are not three on any helmet yet (`REQ-NPPS-68`);
- an item that is not two site names.

Until this revision the descriptor carried a three-pair code (F3-F4, P3-P4, Fz-Pz) and a polarity flag, so every other pair
was written as F3-F4 with the anode at F3, and the parser put Fp1-Fp2 in place of a pair it could not read (`OI-NPPS-CLAMP-01` (d)).

---

### 4.6 VNS + HRV

Auricular vagus nerve stimulation with HRV [biofeedback](GLOSSARY.md#biofeedback).

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | `intensity_milliamps` | number | ≤ 40 (CLAUDE.md §3, Rev 68: a stop-gap derived from the 40 µC/cm² per-phase charge limit, `UC-079`). No lower bound is enforced |
| `frequency` | `frequency_hz` | number | 1–25 |
| `hrv_protocol` | `hrv_protocol` | string | `standalone` (the default when absent) `tavns_sync` `eeg_biofeedback` `combined_pbm`; any other value is refused by the compiler (`REQ-NPPS-47`) |
| `breathing_rate` | `resonance_breathing_rate` | number | 4.5–7.0 (breaths/min): the resonance-frequency range of Steffen et al. 2017, https://pmc.ncbi.nlm.nih.gov/articles/PMC5575449 (was 4.0–7.0, with no source for 4.0) |
| `side` | `side` | string (optional) | `left` (the default when absent) `right` `bilateral` |
| `pulse_width` | `pulse_width_us` | number (optional) | 50–500 µs (Rev 19, assumed range, `UC-071`). Absent means the firmware's 250 µs. Write the number only: `pulse_width_us: 300` |
| `trigger` | `trigger` | string (optional) | `continuous` (the default) `movement_cue`. **`movement_cue` is refused by the validator and the compiler** until the hub has a trigger input |
| `burst` | `burst_seconds` | number (optional) | Seconds of stimulation per trigger, e.g. `burst: 0.5s`. Needs `trigger: movement_cue`; an error with `continuous` |
| ~~`intensity_basis`~~ | | | **RETIRED in place (Rev 33, 2026-10-30).** Was `absolute` (the default) `perceptual_threshold` `pain_threshold` `titrated`, all but `absolute` refused. Intensity is absolute only: the system cannot know in advance how a person will perceive an intensity, and one person's perception differs between occasions. The key is now an unknown field and a parse error (`REQ-NPPS-24`) |
| ~~`intensity_percent_of_threshold`~~ | | | **RETIRED in place (Rev 33).** Was a percent of the threshold named by `intensity_basis`. An unknown field and a parse error |

```
vns_hrv {
    frequency: 25Hz
    intensity: 1.5mA
    hrv_protocol: tavns_sync
    breathing_rate: 6.0
}
```

**~~`titrated`~~ (Rev 19) — RETIRED in place (Rev 33).** It was the band the [taVNS](GLOSSARY.md#tavns) studies state in words, "above the detection threshold and below the pain threshold" (Capone 2017), set per patient. A protocol states an absolute intensity; the studies' own levels (up to 9 mA in Capone) can be authored directly, within the 40 mA stop-gap (Rev 68, `OI-VNSCLIP-09`). A person's own adjustment during a session is a separate matter and is not in this grammar.

**Study parameters (Rev 19).** A paired-VNS stroke study delivers short bursts on a movement cue at a stated pulse width, not a continuous train. The optional fields above let a file say so; a block that omits them means what it always meant.

```
vns_hrv {
    frequency: 30Hz
    intensity: 0.8mA
    side: left
    pulse_width_us: 300
    trigger: movement_cue     # refused until the hub can read a cue (OI-NPPS-VNS-01)
    burst: 0.5s
}
```

Limits that bear on them: the per-phase charge ceiling (40 µC/cm²) divides by the **authored** pulse width, as the safety MCU does, and the 25 Hz ceiling is removed (`OI-VNSCLIP-08`, the principal, 2026-10-29; the 1 Hz floor is removed too, Rev 77, `UC-118`: any positive frequency is accepted) and the 2 mA ceiling is replaced by a 40 mA stop-gap (Rev 68, GitHub #554, #559).

**HRV protocol modes.** *(Rev 75)* The fourth is spelled `combined_pbm`, as every parser, the
compiler and the shipped types spell it; this section and §7 said `pbm_combined`, which no runtime accepts. The compiler
writes each as the HRV library numbers it (`NP-FW-HRV-001` §1, `REQ-NPPS-47`); until this revision it wrote three of the
four as other protocols.


| Value | Description |
|-------|-------------|
| `standalone` | [Resonance breathing](GLOSSARY.md#resonance-breathing) pacer only; coherence score displayed |
| `tavns_sync` | VNS pulses gated to inspiration phase ([PPG](GLOSSARY.md#ppg) R-R based) |
| `eeg_biofeedback` | Dual HRV + EEG biofeedback; pacer rate adapts to alpha/theta |
| `combined_pbm` | HRV coherence training concurrent with PBM ([RCT](GLOSSARY.md#rct) protocol) |

---

### 4.7 Audio Entrainment

Over-ear [planar magnetic](GLOSSARY.md#planar-magnetic-driver) + [bone conduction](GLOSSARY.md#bone-conduction).

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `binaural_hz` | `binaural_beats_hz` | number (optional) | 0 or above: **0 Hz is allowed** and is a steady tone, the same frequency in both ears, not an error (the principal, 2026-11-24, `OI-NPPS-AUDIO-01`). The former 0.5–100 was a default with no source (`UC-082`); the documented bound is carrier plus beat at most 1,000 Hz (`REQ-AUDIO-25`). The descriptor carries up to 4,294,967.295 Hz (32 bits of mHz) and the compiler refuses above it |
| `isochronic_hz` | `isochronic_tones_hz` | number (optional) | Above 0: **0 Hz is refused** by the validator and the compiler, because a pulse rate of zero is no pulse (the principal, 2026-11-24, `OI-NPPS-AUDIO-01`). Same 1,000 Hz tone bound and 32-bit wire as `binaural_hz` |
| `shape` | `shape` | string | **Required when the block has an isochronic tone and no binaural beat; a block without one is refused** (`REQ-NPPS-36` (f), the principal, 2026-12-01). The name of a `pulse_shape` block (§7b) that gates the tone's carrier. Names a shape, never states its figures (`REQ-NPPS-36` (c)) |
| `shape_hash` | `shape_hash` | string (optional) | The content hash of the shape the protocol was written against. A shape edited since then has a different hash and the protocol is refused until it names the shape again (`REQ-NPPS-36` (c), (e)) |
| `noise` | `noise_type` | string (optional) | `pink` `brown` `none` |
| `carrier_hz` | `carrier_hz` | number | Hz of carrier tone for binaural beats. Whole Hz, at most 65535; above it the compiler refuses. For a binaural or isochronic block the carrier, and the carrier plus the beat or pulse rate, are at most 1000 Hz (`REQ-AUDIO-25`): the validator reports it and the compiler and the hub refuse it |
| `volume` | `volume_db` | number, `dB` | **Required.** Sound pressure level at the ear, dB SPL (§4.1b). Absolute, never relative to a component. Ceiling **85 dB SPL**: a protocol above it is refused by the compiler, not reduced (`NP-HW-AUDIO-001` `REQ-AUDIO-19`) |
| `eeg_adaptive` | `eeg_adaptive` | bool | Adjust frequency in real time based on EEG |
| `bone_conduction_pacer` | `bone_conduction_pacer` | bool | Use bone conduction for breathing pacer cue |

Optional fields (`binaural_hz`, `isochronic_hz`, `noise`) may be omitted when not needed. `noise: none` is also accepted and has the same effect as omitting the field.

```
audio_entrainment {
    binaural_hz: 10Hz
    noise: pink
    carrier_hz: 440Hz
    volume: 70dB
    eeg_adaptive: true
    bone_conduction_pacer: false
}
```

```
audio_entrainment {
    isochronic_hz: 40Hz
    binaural_hz: 40Hz
    carrier_hz: 440Hz
    volume: 72.5dB
    eeg_adaptive: true
    bone_conduction_pacer: false
}
```

---

### 4.8 Visual Stimulation

108 [micro-LEDs](GLOSSARY.md#micro-led) per lens (660 + 808–830 nm) with [EMDR](GLOSSARY.md#emdr) and [Invisible Retinal Light Therapy](GLOSSARY.md#irlt) (IRLT) support.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | — | — | **Refused (Rev 18).** There is no percentage intensity and no absolute one yet (§4.1b) |
| `frequency` | `frequency_hz` | number | 0–100 (0 = off / IRLT). Whole Hz on the wire. Above 100 the compiler refuses, where it wrote 100 (`REQ-NPPS-33` (a)) |
| `mode` | `mode` | string | `binocular` `emdr` `retinal_pbm` `irlt`. **`irlt` parses and is refused by the compiler until RISK-03 Q-13 clears IRLT; a missing or unknown mode is refused** (`REQ-NPPS-35`) |
| `emdr_cadence` | `emdr_cadence_hz` | number | L/R alternation rate in Hz: one full left-right cycle per period, so each eye sees one flash a cycle and the field two (`UC-259`). 0.1 Hz steps in one byte, so at most 25.5 Hz; above it the compiler refuses, where it wrote 25.5 (`REQ-NPPS-33` (a)). **0.5 Hz and above is refused by the helmet in `emdr` mode** until the Oz detector is armed, a flash rate of 1 Hz or more across the field (`REQ-NPPS-14` (h)) |
| `enable_irlt` | `enable_irlt` | bool | Enable invisible [NIR](GLOSSARY.md#nir) retinal PBM. **`true` is refused by the compiler until IRLT is cleared** (`REQ-NPPS-35`) |

```
visual_stimulation {
    frequency: 40Hz
    mode: binocular
    emdr_cadence: 1Hz
}
```

```
# EMDR bilateral alternation. 0.4 Hz is the largest cadence the helmet runs until its seizure detector is armed: 0.5 Hz
# and above is two flashes a cycle across the field, 1 Hz or more, and is refused (REQ-NPPS-14 (h)).
visual_stimulation {
    frequency: 0Hz
    mode: emdr
    emdr_cadence: 0.4Hz
}
```

```
# IRLT — invisible NIR retinal PBM, no visible flicker. It parses; the compiler refuses it
# until RISK-03 Q-13 clears IRLT (REQ-NPPS-35)
visual_stimulation {
    frequency: 0
    mode: irlt
    enable_irlt: true
}
```

> **`retinal_pbm` and `irlt` are different sessions, not synonyms.** `retinal_pbm` is a
> deliberate retinal photobiomodulation session — the NIR emitters driven at the retina as the
> point of the session. `irlt` is the passive version: the same emission during
> normal-looking wear, with no visible flicker, so it can run while the user does something
> else. Both are carried by every runtime and by the firmware, which gives `retinal_pbm` its own
> mode value (`np_hub_types.h`, `NP_VISUAL_MODE_RETINAL_PBM`).
>
> In the **session descriptor** — a different vocabulary from NPPS — both map to `retinalPBM`,
> IRLT riding the same path with the NIR flag set. That mapping is explicit on each platform
> rather than being the enum's own name, because reusing one string for both vocabularies is
> what made `mode: retinalPBM` get written into `.npps` files that could not then be parsed.
>
> **The hub descriptor does not carry IRLT (Rev 51, `REQ-NPPS-35`).** The core
> compiles the hub's binary descriptor, and its mode byte is `binocular` 0, `emdr` 1,
> `retinal_pbm` 2 (`NP_VISUAL_MODE_*`, `np_hub_config.h`). It used to send `irlt` as the hub's
> combined photic and EMDR mode, which the hub now refuses (`NP-FW-HUB-001` `REQ-FWHUB-78` (m), `OI-FWHUB-46`), and the mapping above (mode 2 with the flag) would be a retinal PBM
> session at 50 % duty while the hub compiles the flag out. So `irlt` and `enable_irlt: true`
> are refused until RISK-03 Q-13 clears IRLT. The `retinalPBM` session-descriptor name survives
> only as a Kotlin property (`NPVisualStimParams.VisualMode.sessionWireName`) that nothing outside
> its own test reads. `NP-FW-EMMC-002` §F.1 made IRLT a separately consented per-device toggle,
> not session configuration, which a protocol field contradicted (`OI-NPPS-IRLT-01` (1)). **Decided
> 2026-12-03 (the principal):** protocols may use any modality, IRLT included, and IRLT is covered by
> the one consent to treatment until counsel directs otherwise (`NP-SW-001` `SWR-TC-01`); the
> separate consent and the toggle are retired. The validator gives IRLT as a hardware error while the
> compiler refuses it (`REQ-NPPS-35` (c)). `09-retinal-health` stays in the library meanwhile, shown red
> and not offered (`OI-NPPS-IRLT-01` (3), decided by the user, 2026-12-04).
---

### 4.9 qEEG 21-Channel

T2 only. 21-channel wet-gel cap with source localisation.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `montage` | `montage` | string | `standard_1020` `custom` |
| `sloreta_enabled` | `sloreta_enabled` | bool | Enable [sLORETA](GLOSSARY.md#sloreta) source imaging |
| `reference` | `reference` | string | `linked_ear` (the default when absent) `cz` `average`; any other value is refused by the compiler (`REQ-NPPS-48`) |

```
qeeg_21ch {
    montage: standard_1020
    sloreta_enabled: true
    reference: linked_ear
}
```

The mains notch is the helmet's measurement, as for `eeg_neurofeedback` (§4.3).

---

### 4.10 TMS

T2 only. Focal figure-8 coil, rTMS and [TBS](GLOSSARY.md#tbs).

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | — | — | **Refused** (`REQ-NPPS-24`): a TMS block has no `intensity` field. Its intensity is `intensity_percent_mt`, below |
| `tms_protocol` | `tms_protocol` | string | `rTMS` (the default when absent: the compiler writes such a block as `rTMS` in every byte, its interval and burst included) `TBS` `iTBS`; any other value is refused (`REQ-NPPS-49`) |
| `frequency` | `frequency_hz` | number | Above 0 (the former 1–50 was a default with no source, `UC-082`); the descriptor carries up to 4,294,967.295 Hz and an rTMS period must fit 65,535 ms |
| `intensity_percent_mt` | `intensity_percent_mt` | number | % of the person's measured motor threshold, 80–120 typical. The compiler reads this field (`encode_tms`), and the descriptor carries it in one byte (`intensity_pct_mt`, `np_mod_tms_params_t`) as a whole percent: a value is rounded to the nearest whole percent, and one below 0, one that rounds above 255 and one above 0 that rounds to 0 are refused (`REQ-NPPS-33`) |
| `target` | `target` | string | `DLPFC_L` (the default when absent) `DLPFC_R` `VLPFC_L` `ACC` `MPFC` `M1_L` `M1_R`; any other value is refused, where it became `DLPFC_L` (`REQ-NPPS-49`) |
| `pulse_count` | `pulse_count` | int | total pulses per session. A whole number, at most 4294967295 (the 32-bit descriptor field, widened from 65535 by `OI-UINT16-01`); above it, or not whole, the compiler refuses. An `rTMS` block's inter-train interval is written as one period, 1000 / frequency ms, in a 16-bit field, so an `rTMS` frequency under 0.016 Hz gives an interval the field cannot carry and is refused (`REQ-NPPS-33` (a)) |

```
tms {
    tms_protocol: rTMS
    frequency: 10Hz
    intensity_percent_mt: 80
    target: DLPFC_L
    pulse_count: 3000
}
```

**An `rTMS` block's pulses fit the time it runs, or the protocol is refused** (`REQ-NPPS-70`). At a frequency f one
pulse takes one period, 1/f s, so `pulse_count` pulses take `pulse_count` ÷ f seconds however they are grouped into trains:
1,200 pulses at 1 Hz take 20 minutes, and a block that runs for 15 is refused when it is validated and again when it is compiled, never cut short. A block
runs from its start to the session's end, or, with an interval cycle, for the sum of its on-periods, each cut at the
session's end. The example above, 3,000 pulses at 10 Hz, needs 300 s. Theta burst (`TBS`, `iTBS`) is not checked: how
many pulses a burst holds and how bursts and trains are spaced is in no field (`OI-HLIM-18`). In a composite, a block's
pulses are measured in the time the composite gives it, because a layer's length holds over its protocol's (`REQ-NPPS-71`,
§6): a layer that cuts a block short can leave it too little time for its pulses, and the composite is refused for that,
by the validator and the compiler alike.

> **Rev 82 (2026-12-13) — §4.10 and `REQ-NPPS-70` (new): an `rTMS` block whose pulses do not fit the time it runs is refused.** Nothing compared `pulse_count` with the session: `clinical-15-tms-stroke-motor` states 1,200 pulses at 1 Hz, which is 1,200 s of pulses, in a 15-minute (900 s) session. The validator now gives an error, attributed to the hardware, when an enabled `rTMS` block's `pulse_count` is more than its frequency (as the descriptor carries it, whole mHz) times the time the block runs (from its start to the session's end, or its on-periods cut at the session's end, as the compiler places them, `block_run_ms`). The bound is arithmetic, not a chosen figure: N pulses at f Hz take N/f s, and grouping them into trains only adds pauses. Of the nine shipped TMS protocols only clinical-15 is refused. Its source (`docs/neuromod_neuro_protocols.md`, the TMS master table) gives 300–1200 pulses a session at 1 Hz and no session length, so it does not settle whether the session or the pulse count is wrong: the protocol is left as authored, refused and waived by name in the shipped-library test, until Clinical decides (`OI-NPPS-TMS-01`). Theta burst is not checked (`OI-HLIM-18`). The compiler does not refuse such a block yet: the check is the validator's, made before signing.

---

### 4.11 Deep PBM 1170 nm

T2 only. Laser diodes for subcortical depth (35–40 mm).

> **Rev 90 (2026-12-31) — §4.11: a separate applicator delivers 1170 nm, not a socket module.** Decided 2026-12-30 (decision log). The block keeps its name, its fields and its limits, and a T1 unit never enables it (`REQ-UPG-01`). No requirement, grammar rule or figure changed.

| Field | Type | Values |
|-------|------|--------|
| `intensity_mw_cm2` | number | mW/cm², ≤1000 |
| `frequency` | number | 0 (CW) or a whole-Hz value the descriptor carries (the former 0.5–100 Hz was a default, `UC-082`) |
| `duty_cycle` | number | 1–25 %. Above 25 is refused, never encoded as 25 (`REQ-NPPS-33` (a)) |

Note: use `intensity_mw_cm2:` directly (not `intensity:`) since the unit is mW/cm², not percent.

```
pbm_deep_1170nm {
    intensity_mw_cm2: 500
    frequency: 40Hz
    duty_cycle: 25%
}
```

---

### 4.12 Clinical tACS

T2 only. Up to the hardware profile's `CLINICAL_TACS_MAX_CHANNELS` independent channels (21 on version 1),
arbitrary waveform — one per T2 cap electrode (NP-FW-HD-001 §6.4, `NP-HW-TCAP-001` §3). The compiler and the validator
refuse a `channel_count` outside 1 to that figure, for the version they compile or check for (`REQ-NPPS-45`).

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | `intensity_milliamps` | number | ≤4 |
| `frequency` | `frequency_hz` | number | Above 0 (the former 0.5–100 was a default with no source, `UC-082`); the descriptor carries up to 4,294,967.295 Hz |
| `channel_count` | `channel_count` | int | 1–21 |
| `waveform` | `waveform` | string | `sinusoidal` (the default when absent) `square` `triangular`; any other value is refused. Until Rev 76 an absent or unknown waveform was compiled as a triangle (`REQ-NPPS-49`) |

`channel_count` is validated, not clamped: a value outside 1–21 is a hardware-source error in
every runtime. It read 1–16 until Rev 15 — not because the driver was 16-channel but because the
hub wire mask was, and the encoder quietly reduced anything larger (OI-TACS-01).

```
clinical_tacs {
    frequency: 40Hz
    intensity: 1.2mA
    channel_count: 4
    waveform: sinusoidal
}
```

---

### 4.13 HD-tDCS

T2 only. sLORETA-guided high-definition tDCS (4×1 ring montage).

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | `intensity_milliamps` | number | ≤2 per electrode |
| `target` | `target` | string | `DLPFC_L` (the default when absent) `DLPFC_R` `VLPFC_L` `ACC` `MPFC` `M1_L` `M1_R`; any other value is refused, where it became `DLPFC_L` (`REQ-NPPS-49`) |
| `montage` | `montage` | string | `ring_4x1` (the default when absent) `bilateral_4x1` `standard_2_electrode`; any other value is refused, where it became `ring_4x1` (`REQ-NPPS-49`) |

```
hd_tdcs {
    target: DLPFC_L
    montage: ring_4x1
    intensity: 2.0mA
}
```

---

### 4.14 Cervical VNS

T2 accessory. Cervical vagus trunk stimulation via neck gel electrodes.

| Field | Canonical | Type | Values |
|-------|-----------|------|--------|
| `intensity` | `intensity_milliamps` | number | ≤2 |
| `frequency` | `frequency_hz` | number | 1–25 (`CERVICAL_VNS_MIN_HZ` to `_MAX_HZ`, an economic bound: the predicate's equivalence, `NP-REG-CVNS-001` §3.2). Below 1 Hz the validator gives an error and the compiler refuses the protocol by name, never raising it to 1 Hz; the hub refuses it at upload as well (`REQ-NPPS-60`) |

The safety MCU owns the enable [GPIO](GLOSSARY.md#gpio) and applies a cardiac rhythm interlock ([HR](GLOSSARY.md#heart-rate) change > 15 BPM → cutoff < 100 ms). These safety constraints cannot be overridden from NPPS.

```
cervical_vns {
    frequency: 25Hz
    intensity: 1.5mA
}
```

**A cervical block must outlast the library's two ramps** *(Rev 77)*. The cervical library ramps the current
up for 10 s and down for 5 s in every block (`CERVICAL_VNS_RAMP_UP_SECONDS`, `CERVICAL_VNS_RAMP_DOWN_SECONDS` in
`common/npps/constants.json`, held equal to the library's `NP_CVNS_RAMP_UP_S` and `NP_CVNS_RAMP_DOWN_S`; neither has a
derivation, `UC-057`). No field states a ramp. A block's length is its on-interval, or, with no interval, the rest of the
session from its start, in whole seconds rounded up, as the hub measures it. The compiler refuses a block no longer than the
two ramps together (15 s today; computed from the ramps, so it moves with them) and one longer than 65,535 s, the
library's 16-bit length field, before signing; the hub refuses both at upload (`NP-FW-HUB-001` `REQ-FWHUB-78` (k)). Each
refusal names the block and its length; neither is lengthened or cut to fit (`REQ-NPPS-61`).

**No field chooses the side** *(Rev 75)*. The compiler writes the descriptor's side as the right side of
the neck alone (`CVNS_SIDE_RIGHT`), which is what the unwritten byte always meant. Nothing chose it, and which sides a
block may run on is open (`NP-FW-CVNS-001` `OI-CVNS-16`, `UC-269`).

---

### 4.15 Vibrotactile 40 Hz

Provisional. Head-worn vibrotactile pad on the temporal wing (`docs/reference/accessories-roadmap.md`). It no longer sits on the mastoid, which the audio cup's bone-conduction element keeps (`NP-ACC-PRIORITY-001` `OI-ACC-13`), and its actuator is no longer an [LRA](GLOSSARY.md#lra) (`OI-ACC-11`). The fields are unchanged.

| Field | Type | Values |
|-------|------|--------|
| `intensity_g` | number | G (acceleration), 0.6–1.2 |
| `sync_to_audio` | bool | Sync start/stop to audio channel |
| `sync_to_visual` | bool | Sync start/stop to visual channel |

Note: use `intensity_g:` directly; `intensity:` is refused at its line, with the block's fields (`REQ-NPPS-24`).

```
vibrotactile_40hz {
    intensity_g: 0.8
    sync_to_audio: true
    sync_to_visual: true
}
```

---

## 5. Intervals

By default a modality runs **continuously** for the full session. An interval causes it to pulse on and off. Use inline fields inside the modality block:

```
bes_tacs {
    frequency: 20Hz
    intensity: 0.8mA
    waveform: sinusoidal
    interval_on: 30s    # active period
    interval_off: 30s   # rest period
    repeat: until_end   # cycle until session ends
}
```

| Field | Type | Description |
|-------|------|-------------|
| `interval_on` | duration | Active period. `0` = continuous. |
| `interval_off` | duration | Rest period. `0` = continuous. |
| `repeat` | int or `until_end` | Cycle count. Omit or use `until_end` for continuous cycling. |
| `start` | duration | *(Rev 17)* Offset of the block's first on-period from the start of the session. Default `0`. A block that would start at or after the session's end is refused |

Omitting `interval_on` / `interval_off` entirely means run continuously.

**Parallel and series.** Every block's schedule is placed on the session timeline by `start`.
Blocks whose windows overlap run in parallel; a block whose `start` is at or after another's end
runs after it. Two sites treated one after the other, 4 minutes each:

```
pbm_transcranial {
    wavelength: "810nm"
    zones: ["Frontal Left"]
    interval_on: 4m
    interval_off: 0s
    repeat: 1
}
pbm_transcranial {
    wavelength: "810nm"
    zones: ["Frontal Right"]
    start: 4m
    interval_on: 4m
    interval_off: 0s
    repeat: 1
}
```

---

## 6. Composite block

A composite layers multiple named protocols on a shared timeline.

```
composite "Full Multi-Modal RCT" {
    id: "10000100-0000-0000-0000-000000000000"
    description: "Baseline → combined active phase → cool-down."
    author: "NeurOne"
    version: "1.0"
    readonly: true
    tags: [rct, multimodal, research]
    conflict_resolution: merge

    layer "Vascular Baseline" {
        start: 0s
        duration: 5m
        intensity_scale: 0.5
    }

    layer "Gamma Focus" {
        start: 300s
        duration: 20m
        intensity_scale: 1.0
    }

    layer "Alpha Calm" {
        start: 1500s
        duration: 10m
        intensity_scale: 0.6
    }
}
```

### Composite metadata fields

Same as protocol metadata (`id`, `name`, `description`, `author`, `version`, `readonly`, `tags`) plus:

| Field | Type | Values |
|-------|------|--------|
| `conflict_resolution` | string | `merge` `sequential` `override` |

**Conflict resolution modes.** Each mode decides where a layer sits on the composite's clock and what happens where layers overlap.

| Value | Where a layer starts | Where layers overlap |
|-------|----------------------|----------------------|
| `merge` | At its `start`. | Modalities of all active layers run at once. Two layers driving **one modality type** at the same time are refused (see *What is refused*). |
| `sequential` | When the previous layer ends. The layer's own `start` is **not read**. | Layers never overlap. |
| `override` | At its `start`. | Layers are taken in order of `start`, then as authored. Where a later layer overlaps an earlier one, the earlier layer's blocks of **every modality type the later layer has** stop at the later layer's start, and a block that would start at or after it does not run: the later layer holds, with a warning (see *Which length holds*). The earlier layer's other modalities run on. A tie at one `start` goes to the layer written later. |

### Layer block

The referenced protocol name is declared inline in the block header:

```
layer "Protocol Name" {
    start: 300s          # offset into composite timeline
    duration: 20m        # how long this layer runs (omit = full protocol duration)
    intensity_scale: 1.0 # multiplier of the dose of each of the protocol's modalities (above 0, at most 1)
}
```

| Field | Type | Description |
|-------|------|-------------|
| `start` | duration | Start offset in the composite timeline. Default `0`. Not read by a `sequential` composite. |
| `duration` | duration | How long the layer runs. Omit to run the referenced protocol to its natural end. A layer may run shorter or longer than its protocol: the layer's length holds, with a warning (see *Which length holds*). A protocol timed by `interval_count` has no `duration` of its own, so its layer must state one. |
| `end` | duration | Alternative to `duration`; computed as `end - start`. |
| `intensity_scale` | number | Dose multiplier (default `1.0`), above 0 and at most 1. See *What `intensity_scale` multiplies*. |

### Which length holds

**Precedence for length runs from the outside in** (`REQ-NPPS-71`; the principal, 2026-12-14). A composite makes something
new by reusing protocols, and a protocol reused at another length may be meant. So where two lengths differ, the outer one
holds, over everything it contains and over nothing else:

| Level | Holds over | What holding means |
|-------|-----------|--------------------|
| The composite's arrangement: `conflict_resolution` and each layer's `start` | its layers | Under `override`, a later layer's start stops an earlier layer's block of a modality type the later layer has, and a block that would start at or after it does not run. |
| A layer's `duration` (or `end`) | its protocol, and that protocol's blocks | The protocol runs as if it lasted the layer's length. A block still running at the layer's end stops there, and a block that would start after it does not run. A block that runs until its session ends (one with no interval, or a cycle whose `repeat` is omitted or `until_end`) runs on to the layer's end. A protocol is never repeated. |
| A protocol's `duration` | its blocks | As for a protocol on its own (§4): a block runs until the session ends unless its own interval stops it first. |

**A difference is a warning, never an error.** The compiler returns a warning with the descriptor, and the validator reports
the same one, for each of these:

* a layer whose length is not its protocol's own length (the protocol's `duration`, or, for a protocol timed by
  `interval_count`, where its last block ends). A layer that states no `duration` runs its protocol's own length, so it
  raises none;
* a block that a later layer takes over under `override` while the block would still be running.

Each warning names both lengths or times and says which holds, for example: *Layer 1 ('Alpha Calm') runs for 10m, and its
protocol for 20m. The layer's length takes precedence over its protocol's, so the protocol runs as if it lasted 10m: a
block still running at the layer's end stops there, and a block that would start after it does not run.*

**Where they are shown.** The app's protocol menu shows how many warnings the validator has for a composite. Once the app has
sent the composite, the Session screen shows the compiler's in full, until they are dismissed or another protocol is sent.
The app keeps them in memory only, and drops them when it locks or another person's profile is opened. Nothing waits for
them: the composite is sent as written.

**Only the length changes.** An `rTMS` block's pulses must fit the time it runs in the composite (`REQ-NPPS-70`, §4.10),
so a layer that cuts it short can leave it too little time, and the composite is refused for that. A protocol that a
longer layer runs for longer is validated at the layer's length, against the limits and zones a session that long meets;
one that a shorter layer runs is validated as authored, which can only over-state what the layer delivers.

### What a composite compiles to

A composite compiles to **one descriptor**, the same kind a single protocol compiles to. The compiler lays every enabled modality block of every layer on the composite's clock (its own `interval` offset added to the layer's start) and runs it for the time its layer gives it, or until `override` stops it (see *Which length holds*). The composite's length is the end of its last block. Everything that applies to a protocol then applies to the composite as a whole: the zone model's danger and caution gates, the one-tile PBM rule, the command limit and the hardware version stamp. A composite in the caution zone compiles only with each caution acknowledged, as a protocol does.

**Identity.** A composite's identity (`SWR-HV-01`) is the hash of that plan, in the same canonical form as a protocol's, so it is the identity of what the helmet is given and not of how the composite was written. Its name, id, family id, used flag and other metadata are not in it, and a protocol's name is not either: a layer carries its protocol's modalities, so editing the protocol changes the composite's identity and renaming it does not.

### What `intensity_scale` multiplies

The scale multiplies the **dose field** of each block, and the result is held to the same limits as an authored value (a result the hardware cannot deliver is refused, never clamped).

| Modality | Scaled field |
|----------|--------------|
| `pbm_transcranial`, `pbm_intranasal` | `irradiance` |
| `pbm_deep_1170nm` | `intensity_mw_cm2` |
| `bes_tacs`, `tdcs`, `vns_hrv` | `intensity` (`intensity_milliamps`) |
| `vibrotactile_40hz` | `intensity_g` (G) |
| `audio_entrainment` | `volume`, as sound pressure: the level in dB moves by 20 log₁₀(scale) |
| `eeg_neurofeedback`, `qeeg_21ch` | none (acquisition); left as authored |
| any other | no scaling rule: a scale other than `1.0` is refused |

Frequency, duty, timing and electrode choice are never scaled.

### What is refused

A composite is refused, with the reason, when:

* a layer names a protocol that is not in the namespace;
* a layer's `intensity_scale` is not above 0 and at most 1;
* a protocol timed by `interval_count` is given no `duration`;
* two blocks of the **same modality type** from **different layers** overlap in time, unless both are `pbm_transcranial` on sockets that share none. Nothing is summed, taken as a maximum or reduced to fit. An author resolves the overlap by changing a layer's timing, its protocol, or `conflict_resolution`;
* a layer scales a modality that has no scaling rule;
* an `rTMS` block's pulses do not fit the time the composite gives it (`REQ-NPPS-70`);
* no block is left to run, or the composite exceeds the descriptor's command limit.

A length that differs from what it contains is never refused: the outer one holds, with a warning (see *Which length holds*).

**Transcranial PBM from two layers** overlaps only on sockets the two blocks do not share. Any overlap on a shared socket is refused, even when the window, frequency and duty match and the wavelengths differ: that would merge channels from two separately authored layers onto one tile, and the weighted-sum ceiling over the merged channels is not checked yet (see below; a relaxation to the one-tile rule, Rev 35, is withdrawn by Rev 36 until Safety has reviewed it). Blocks inside one protocol are not affected.

**Not yet defined.** Nothing here expresses a ramp or crossfade between layers (no field or descriptor command carries one), so a composite meant to blend two protocols over an overlap cannot be written. The pre-signing check of the PBM weighted sum (`CLAUDE.md` §3) is not built (`OI-HEXTILE-30`, `OI-HEXTILE-31`); until it is, a composite's merged dose rests on the overlap refusal and the per-tile rule above. See `OI-NPPS-COMP-01`.

---

## 7. Limits block

Limits blocks define per-modality safety constraints. They can appear in the same file as protocols or in standalone `.npps` files. Three levels form a hierarchy: **global → helmet → individual** (more specific levels override field-by-field).

**The block below illustrates the syntax and nothing else** *(Rev 77; it was titled "T1 Home Defaults")*. None of
its figures has a source (`UC-172`, retired with this retitling; `OI-HLIM-16`), so none is a default or a limit. No limits
set ships in `protocols/predefined/`, and none should be made from this one. Its cervical VNS session figure, for example,
was never the device's.

```
limits "Syntax illustration, unsourced figures" {
    level: global
    description: "Shows the syntax only. No figure here has a source; not a limits set to ship."

    pbm_transcranial {
        max_irradiance_mw_cm2: 400
        max_frequency: 100
        max_duty_cycle: 25
        max_session_dose: 60.0
        max_daily_dose: 180.0
    }

    eeg_neurofeedback {
        allowed_bands: [delta, theta, alpha, beta, gamma, alpha_theta, gamma_theta]
        require_closed_loop: false
    }

    bes_tacs {
        max_intensity: 1.0
        max_frequency: 40
        min_frequency: 0.5
        max_session_duration: 1800
        max_sessions_per_day: 2
    }

    tdcs {
        max_intensity: 2.0
        max_session_duration: 1200
        max_sessions_per_day: 1
    }

    vns_hrv {
        max_intensity: 2.0
        max_frequency: 25
        max_session_duration: 3600
        allowed_protocols: [standalone, tavns_sync, eeg_biofeedback, combined_pbm]
    }

    audio_entrainment {
        max_volume_db: 80
        max_frequency: 100
        max_binaural_beats: 100
        max_isochronic_tones: 100
    }

    visual_stimulation {
        max_frequency: 100
        min_frequency: 0.5
        allowed_modes: [binocular, emdr, retinal_pbm, irlt]
        block_high_risk_range: false
    }

    tms {
        max_intensity_pct_mt: 120
        max_pulses_per_session: 3000
        max_pulses_per_day: 6000
        max_sessions_per_week: 5
        allowed_protocols: [rTMS, TBS, iTBS]
        allowed_targets: [DLPFC_L, DLPFC_R, VLPFC_L, ACC, MPFC, M1_L, M1_R]
    }

    pbm_deep_1170nm {
        max_intensity: 1000
        max_session_duration: 1800
    }

    clinical_tacs {
        max_intensity: 4.0
        max_session_duration: 1800
    }

    hd_tdcs {
        max_intensity: 2.0
        max_session_duration: 2700
        allowed_montages: [ring_4x1, bilateral_4x1, standard_2_electrode]
    }

    cervical_vns {
        max_intensity: 2.0
        max_session_duration: 1800
    }

    vibrotactile_40hz {
        max_intensity: 1.2
        max_session_duration: 1800
    }
}
```

### Limits block fields

**Top-level:**

| Field | Type | Values |
|-------|------|--------|
| `level` | string | `global` `helmet` `individual` |
| `helmet_id` | string | Device serial (if `level: helmet`) |
| `individual_id` | string | User ID (if `level: individual`) |
| `description` | string | Human-readable label |

**Per-modality sub-blocks** (all fields optional — omitted means unrestricted). *(Rev 18)* `max_intensity` on `pbm_transcranial`, `pbm_intranasal` and `audio_entrainment` is **refused**, not skipped: a ceiling dropped silently is no ceiling. Use `max_irradiance_mw_cm2` and `max_volume_db`.

*(Rev 77)* **`max_session_duration` is compared with the run time of the whole session**: a `duration` protocol's
length, or an `interval_count` protocol's end, as the compiler computes it. A session longer than it is an error for each
block of that modality; exactly at it is inside (`REQ-NPPS-62`). Until this revision it was compared with one on-interval,
so a continuous block was never checked (`OI-HLIM-16` (1)).

**Four fields are parsed and not checked:** `max_sessions_per_day` (`bes_tacs`, `tdcs`), `max_daily_dose`
(`pbm_transcranial`), `max_pulses_per_day` and `max_sessions_per_week` (`tms`). Each counts sessions or dose across
sessions, which needs the person's session history, kept in the app ([UHDR](GLOSSARY.md#uhdr)), and a day boundary, which is not decided
(`OI-HLIM-16` (2); `docs/reference/health-limits.md` §8.1 Q3). An owner who sets one is not protected by it today.
`REQ-NPPS-63` states what each must do; it is not built.

*(Rev 80)* **Only the clinician and researcher app may let a session go past a limit, and only on a T2
helmet** (the principal, 2026-12-11; `REQ-NPPS-64`). A session past any figure of the resolved limits set is an error
attributed to that limit. On a T1 helmet, or from the consumer app, no acknowledgement lets it run, because a consumer
must be assumed not to know enough of the safety risks to consent to them. None of it is built as such: the validator
knows neither the helmet's tier nor which app asks, and no app offers a way past a limit, so a limit the validator
checks holds in every app on every helmet. The tier gate is not in force until `OI-UPG-08`, so every helmet is T1.

| Block | Field | Unit |
|-------|-------|------|
| `pbm_transcranial` | `max_irradiance_mw_cm2` | mW/cm² |
| | `max_frequency` | Hz |
| | `max_duty_cycle` | % |
| | `max_session_dose` | J/cm² |
| | `max_daily_dose` | J/cm² |
| `pbm_intranasal` | `max_irradiance_mw_cm2` | mW/cm² |
| | `max_session_dose` | J/cm² |
| | `max_session_duration` | seconds |
| `eeg_neurofeedback` | `allowed_bands` | array of band names |
| | `require_closed_loop` | bool |
| `bes_tacs` | `max_intensity` | mA |
| | `max_frequency` | Hz |
| | `min_frequency` | Hz |
| | `max_session_duration` | seconds |
| | `max_sessions_per_day` | int |
| `tdcs` | `max_intensity` | mA |
| | `max_session_duration` | seconds |
| | `max_sessions_per_day` | int |
| `vns_hrv` | `max_intensity` | mA |
| | `max_frequency` | Hz |
| | `max_session_duration` | seconds |
| | `allowed_protocols` | array of protocol names |
| `audio_entrainment` | `max_volume_db` | dB SPL |
| | `max_binaural_beats` | Hz |
| | `max_isochronic_tones` | Hz |
| `visual_stimulation` | `max_frequency` | Hz |
| | `min_frequency` | Hz |
| | `allowed_modes` | array of mode names |
| | `block_high_risk_range` | bool: refuses photic driving, and EMDR alternation counted across the field, in the 1–65 Hz [photoparoxysmal](GLOSSARY.md#photoparoxysmal-response) zone for this person. **No effect while the Oz detector is not armed**: the helmet then refuses the zone for everyone, and the validator gives that as a hardware error (`REQ-NPPS-14` (g)). Kept for when a validated detector is armed and the zone is allowed (the principal, 2026-11-30, `OI-NPPS-PHOTIC-01`) |
| `tms` | `max_intensity_pct_mt` | % MT |
| | `max_pulses_per_session` | int |
| | `max_pulses_per_day` | int |
| | `max_sessions_per_week` | int |
| | `allowed_protocols` | array (`rTMS`, `TBS`, `iTBS`) |
| | `allowed_targets` | array of target names |
| `pbm_deep_1170nm` | `max_intensity` | mW/cm² |
| | `max_session_duration` | seconds |
| `clinical_tacs` | `max_intensity` | mA |
| | `max_session_duration` | seconds |
| `hd_tdcs` | `max_intensity` | mA |
| | `max_session_duration` | seconds |
| | `allowed_montages` | array of montage names |
| `cervical_vns` | `max_intensity` | mA |
| | `max_session_duration` | seconds |
| `vibrotactile_40hz` | `max_intensity` | G |
| | `max_session_duration` | seconds |

---

## 7a. Wavelength rules block

*(Rev 17.)* A protocol states a wavelength (§4.1a). The helmet has three emitter channels. A
`wavelength_rules` block says which requested wavelengths each channel may deliver:

```
wavelength_rules "NeurOne default wavelength mapping" {
    level: global
    version: "1.0"
    description: "Channel band from CLAUDE.md §3 widened 10 nm each side."
    channel "led_660"  { nominal_nm: 660   min_nm: 650   max_nm: 680 }
    channel "led_808"  { nominal_nm: 808   min_nm: 798   max_nm: 840 }
    channel "led_1064" { nominal_nm: 1064  min_nm: 1054  max_nm: 1074 }
}
```

| Field | Type | Meaning |
|-------|------|---------|
| `level` | `global` \| `user` | `global` is the shipped defaults (`protocols/predefined/00-wavelength-rules.npps`); `user` is a user's override |
| `version` | string | Optional. The release version `major.minor`, two whole numbers of at most 255 each (they are two bytes of the rules stamp), that NeurOne assigns to a set it ships (§7a.1, `OI-WRV-01`). **Only a `level: global` block states one**: an owner's set (`level: user`) that states one is a parse error, because an edited set is named by its windows and the release it was merged over, never by a release of its own. A value that is not `major.minor`, or not a string, is a parse error. The shipped file states `"1.0"`, which `common/npps/wavelength-rules-register.json` records |
| `description` | string | Optional |
| `channel "<element>" { … }` | block | One per channel: `"led_660"`, `"led_808"` or `"led_1064"`. A channel with no rule accepts nothing |
| `nominal_nm` | number | The channel's nominal emission. Used only to choose between two accepting channels, nearest first |
| `min_nm`, `max_nm` | number | The window, inclusive. A requested wavelength inside it may be delivered on this channel |

**Resolution.** A user rule for a channel replaces the default for that channel only; untouched
channels keep the default. When windows overlap, the channel whose nominal is nearest wins, and a
tie goes to the earlier channel in the order 660, 808, 1064. So the answer never depends on the order
rules are written in. A malformed block is a **parse error**, never a silent default: an unknown
channel, a missing bound, `min_nm` above `max_nm`, a non-positive value, a duplicate channel, or a
level other than `global` or `user`. An unreadable rule could otherwise widen what a channel accepts.

**The shipped defaults are an unvalidated placeholder.** Each window is the channel's band in
CLAUDE.md §3 widened by 10 nm, about half the [FWHM](GLOSSARY.md#fwhm) of a red or NIR LED. Under them 810, 820, 823
and 830 nm deliver on the 808 nm channel; 850, 633 and 640 nm do not; 1060 and 1070 nm deliver on
1064 nm; 1080 nm does not. They are not a safety parameter, and a researcher may loosen or tighten
them. The web app edits, restores and exports them (Helmet configuration → Wavelength rules), and
the eligibility check and the compiler read the same resolved set.

### 7a.1 Version of the rules (RULED 2026-11-13, Q1 to Q8; core, field, descriptor stamp and the hub's session record built; `OI-WRV-01`, GitHub #564)

**All eight questions (Q1 to Q8) are ruled (2026-11-13, the principal, in chat). The shared core's canonical form, hash, stamp, register reader and major/minor floor are built (`common/npps-core/src/wavelength_version.rs`, `common/npps/wavelength-rules-register.json`); nothing else is.** It records the scheme `SWR-HV-03` needs before the shipped rules are first
modified, so the options are written once. **Ruled 2026-11-13 (Q1, the principal, in chat): the version is option D** (release version, origin and the windows themselves; the hash is computed from the windows). Two rows were not put as separate questions and stand as proposed: comparison by content, and the notice on a stored descriptor that is out of date. **Q2 ruled the same day: yes, the identity is the hash of the resolved set, leaving out name, level and description.** **Q3 ruled the same day: yes, NeurOne assigns `major.minor` to each shipped set by the protocol rule, the present defaults are `1.0`, and an append-only register lists each released (version, hash).** **Q4 ruled the same day: yes, the major/minor line of this table is the floor** (major when a delivered wavelength is refused or moves channel, or the mapping algorithm changes; minor otherwise; NeurOne may still call a release major). **Q5 ruled the same day: a grid of 0.1 pm (10⁻⁴ nm).** First put as 0.001 nm; the principal moved it to 0.1 pm because the 32-bit stamp field has room for it and finer detail may be wanted later. The principal's condition is that the grid be finer than any resolution needed or cited in the literature for a relevant modality; the source check found it holds for every figure found, including the finest (a helium-neon vacuum wavelength, to 0.1 pm), but read no primary source (`UC-175`). **Q6 ruled the same day: the staged option.** An upload with no stamp is recorded as "not stated" until every shipped app states one, and is refused after that; the change to refusal is made, and recorded in `SWR-HV-02`, when that holds. **Q7 ruled the same day, corrected the same day by the principal: edited rules travel with the [warranty owner](GLOSSARY.md#warranty-owner)**, because the rules belong to the warranty owner and not to the user (in a clinic, one set defined by the clinic for all its patients; in home use the owner and the user are one person). They are not a per-person setting and a patient's own migration does not carry them. The migration key list today carries them with the user's limits and profiles (`np.wavelength-rules.user` under `limitsProfiles`, `common/npps/migration-keys.json`); moving them to the owner profile's migration is a build item to settle with `OI-UI-KMP-11`, and whether they also travel through a cloud route is not decided here. The stamp's origin `2` is named an *owner set*; the grammar's `level: user` is unchanged, since renaming it is a grammar change. **Q8 ruled the same day, in three parts: (1) the rule definition is owner configuration, neither UHDR nor [SHDR](GLOSSARY.md#shdr), and lives in the owner profile; (2) the stamp in the session record is UHDR, as `SWR-HV-02` already says, because it records how the requested wavelength was applied in that person's session; (3) NeurOne never receives the definition, so it is not in SHDR, a fleet upload or the hub diagnostic log, and any transfer of it is encrypted (`CLAUDE.md` §23).** Derivation and six hand-checkable
vectors in `docs/human-input/oi-ui-kmp-10-wavelength-rules-versioning.md`). Until the stamp reaches the session record, **do not change a shipped window**:
no version exists to record the change under.

| Point | Proposed scheme |
|-------|-----------------|
| Identity | [SHA-256](GLOSSARY.md#sha-256) of the **resolved** set (shipped defaults with the user's per-channel overrides merged in) over a canonical form: domain line `NeurOne.WavelengthRules.1`, then JSON with sorted keys, no whitespace, three channels in the order 660, 808, 1064, each value a whole count of 0.1 pm (10⁻⁴ nm). Name, level and description are left out. Computed by the shared core only (`CLAUDE.md` §22) |
| Release version | `major.minor`, assigned by NeurOne to each set it ships, by the protocol rule above (at `1.0` until a release; once per release; never down, never reused). Stated as a `version` field of the block. An append-only register lists each released (version, hash), and a build check fails when the shipped file is not the last row. The defaults today would be `1.0` |
| Who bumps, and when | NeurOne, in the release that ships the change. A user edit never bumps it: an edited set is a **owner set**, named by its hash and by the release it was merged over. A set whose hash is in the register is that release, whatever its `level` says |
| Major or minor | **Minor:** every wavelength the old set delivered is delivered on the same channel by the new one (it may accept more). **Major:** a wavelength once delivered is now refused or moves channel, or the mapping algorithm changes (the domain line then changes). A change to name or description only is no change. Stated as a floor: NeurOne may still call a release major |
| Compared by | **Content, never by the order of two numbers.** The app tests equality of the 36 window bytes (and computes the hash, since only the app holds the register). The hub compares nothing: it copies the stamp from the descriptor into the session record. Release numbers order releases for a reader and decide nothing at run time |
| Session record | A fixed-length stamp (39 bytes: origin, release major, release minor, 36 bytes of windows) copied by the hub from the signed descriptor into the UHDR fitting frame, with a bump of `NP_FITTING_FORMAT`. It carries the windows, not only a hash, so history stays readable with no store to look up. **The stamp is UHDR** (Q8 part 2). **The definition is owner configuration, never SHDR, a fleet upload or the hub diagnostic log** (Q8 parts 1 and 3) |
| Unknown or missing version | The hub never checks a version against a list: it records what the descriptor states. A descriptor with no stamp is recorded as origin `0` with zero bytes, never an invented version (Q6, ruled: staged. It is recorded as not stated until every shipped app states a stamp, then refused). A reader that meets a release it does not know shows the stated version and the windows and says it is not known; a stamp whose windows do not hash to its stated release is shown as an owner set. A rule value off the 0.1 pm grid, or a set the validator refuses, is never stamped and the compile is refused |
| Used protocols | A protocol's identity excludes the rules (`SWR-HV-01`), so a rules release cannot change a used protocol or its history. A **compiled descriptor** states the set it was compiled under. The app marks a stored descriptor out of date when the rules in force would now map one of its wavelengths differently, and offers a new upload. It never re-uploads silently |

**How the hub records it.** `np_log_backend_session_begin(session_counter)` only opens the UHDR session file. The fitting frame
written after it (`np_session_fitting.h`, `NP_LOG_TAG_UHDR_FITTING`, `NP_FITTING_FORMAT` 2) holds the format, the hardware version,
the 39-byte stamp of the signed descriptor being run, and one byte per socket. The helmet never sees the rules: it receives the
channel the app chose and records the stamp the descriptor states, copied unchanged, as zeros (origin 0) when it states none.

**[Open items](GLOSSARY.md#open-item) for the principal (`OI-WRV-01`):** none; Q1 to Q8 are ruled (2026-11-13). Still to settle with `OI-UI-KMP-11`: moving `np.wavelength-rules.user` to the owner profile's migration. **Builds that remain:** the app notice; the requirement rows `SWR-HV-03` still needs for it; and the other platforms' calls into the core. Built: the `version` field of the block (slice 2), the stamp in the signed descriptor (slice 3, `NP-FW-HUB-001` §4.2, descriptor version 3), the hub's copy of it into the UHDR fitting frame (slice 4), and the check that a released register row is never edited, removed or reordered (slice 5, `scripts/check-wavelength-register.ts`, run on every [pull request](GLOSSARY.md#pull-request) against its base, with a self-test; the core's tests also fail when the shipped file is not the register's last row or names a different release).

**Eligibility.** A protocol is offered only when every block can be delivered by the fitted
modules under the rules in force. When a module swap would fix it, the shortfall names each socket
and the parts that would. When no module can deliver the wavelength, it says so, and it names the
rules, not a part.

---

## 7b. Pulse shape block

*(`OI-AUDIOHW-19`, `REQ-NPPS-36`; the grammar, the core, the shipped library and the refusal are built. The shape does not yet reach the descriptor or the hub.)* A pulse shape says how an isochronic tone's carrier is gated. It is a named component any number of protocols can name, as a protocol names a zone, and it carries no hardware version and no protocol version: its identity is the hash of its figures.

```
pulse_shape "Example shape" {
    duty: 50%
    ramp: 2ms
    curve: raised_cosine
    author: "A. Researcher"
}
```

| Field | Type | Values |
|-------|------|--------|
| `duty` | number, `%` | **Required.** The share of each period the pulse is on: above 0 % and at most 100 %. No default |
| `ramp` | number, `ms` or `%` | **Required.** The rise and the fall time of each edge, in milliseconds or as a percentage of the period (which does not change with the pulse rate); 0 is a hard edge. Each edge takes at most half the on-time: a percentage ramp is checked when the block is read, a millisecond ramp against the protocol's pulse rate by the validator (`REQ-NPPS-36` (e)). No default |
| `curve` | word | **Required.** `raised_cosine` or `linear`: the path an edge follows from 0 to full level. No default, and the choice of both curves has no derivation (`UC-228`) |
| `id`, `description`, `author`, `source` | string (optional) | The sender's own words. They travel with the shape and are not in its hash |
| `creator_key`, `signature` | hex string (optional, together) | The creator's [Ed25519](GLOSSARY.md#ed25519) public key (64 hex digits) and the signature over the shape's content hash (128 hex digits), `REQ-NPPS-37`. A shape that is imported carries both; the shipped library is unsigned |

No figure has a default, because none has a source (`OI-AUDIOHW-18`). A key that is not in this table is refused. A shape is a block of its own, so it can live in the same file as the protocols that name it or in another; a name two files define is undefined, as for a zone. The units `ms` and, on a ramp, `%` are new with this block.

**The shipped library** (`protocols/predefined/00-pulse-shapes.npps`, listed under `pulse_shapes` in the manifest) holds three shapes, named for the modulation waveform they give the carrier:

| Shape | Duty | Ramp | Curve | What it is |
|-------|------|------|-------|-----------|
| `Sine wave` | 100 % | 50 % of the period | `raised_cosine` | Sinusoidal amplitude modulation at full depth: one raised-cosine swell and fade per period |
| `Square wave` | 50 % | 0 ms | `raised_cosine` | Hard on-off gating, on for half of each period, with no ramp |
| `Triangle wave` | 100 % | 50 % of the period | `linear` | Linear amplitude modulation at full depth: a straight rise for half of each period and a straight fall for the other half |

The figures are the author's own reading of each name and have no source (`UC-249`). **The five shipped protocols with an isochronic tone** (`06-flow-state`, `08-adhd-focus`, `14-gamma-theta-coupled`, `15-full-t1-immersive`, `clinical-28-vns-tinnitus`) **name the sine wave and pin its hash.** That choice is the principal's, and it also has no source (`UC-249`). In the two that state a binaural beat as well, the compiler plays the binaural beat and the isochronic tone is not played.

**The refusal is on.** An audio block with an isochronic tone, no binaural beat and no `shape` is an error in the validator and is refused by the compiler (`REQ-NPPS-36` (f)); a protocol that names a shape is never given a default one.

**The descriptor carries the shape** (`np_mod_audio_params_t.shape_*`, `NP-FW-HUB-001` §4.6, `REQ-AUDIO-30`): the compiler resolves the named shape, from the shapes the caller supplies and then the shipped library, checks its pinned hash and that a millisecond ramp fits at the pulse rate, and writes the figures, so the hub keeps no library. **Not yet:** the audio driver does not call the synthesis (no codec is chosen, `OI-AUDIOHW-14`); the apps carry `shape` and `shapeHash` through their models but have no screen to choose or define a shape, so an isochronic tone authored in an editor is refused with "An isochronic tone needs a pulse shape" until one exists; a shape's creator signature (`OI-AUDIOHW-19` (f)) is not part of the grammar.

---

## 8. Zone block

A **zone** is a named set of modules, **defined as an explicit list of socket (major) addresses**. With the hexagonal module redesign (NP-HEX-ZM-001) each helmet socket holds an interchangeable module, and a socket's id is the module's address — the *first half* of the two-level `(socket:element)` scheme. A zone lists the sockets whose modules it selects.

Listing sockets directly is what makes zones flexible: any set of sockets can be a zone, **including non-contiguous ones** (e.g. a scattered montage, or left + right frontal minus the midline). Zones are referenced by name from modality blocks (e.g. `pbm_transcranial`'s `zones` field, §4.1) and are defined once in one namespace, cross-referenceable from any file (§1.6).

> **A `zone` block in a `.npps` file is the only ORIGIN of a zone.** Every zone the toolchain knows
> about — shipped or user-written — exists because some `.npps` file contains a `zone` block
> defining it. There is no firmware zone table, no hardware-derived zone set and no built-in lobe
> group: the firmware lobe/hemisphere assignment, the eight-entry predefined-lobe-group table and
> `NP_GROUP_KIND_LOBE` were retired outright with the module redesign (OI-HUB-C14). Nothing may
> author zone content anywhere else — not from skull geometry, not from a hand-written table, not
> from the hardware. A name that no `.npps` file defines is an unresolved reference (§1.6), never a
> fallback to somewhere else.
>
> **Indirection is fine; a second origin is not.** A zone may reach a consumer through a derived
> representation — an inverted socket→zones index, a lookup built while the app runs — provided
> that representation is *derived from* `.npps`. What is prohibited is a definition whose origin is
> anything else.
>
> **But the derivation must happen at run time.** §1.6's *No build-time cache of protocol content*
> is stricter than this paragraph and wins where they meet: a representation built **before the
> app ships** is banned even though its origin is `.npps`, because it is then read in place of any
> later edit to the file — silently, with nothing to notice. Derive from the file as often as you
> like; never from a copy of what the file said at build time.

```
zone "Frontal Left" {
    id: "40000001-0000-0000-0000-000000000000"
    description: "Frontal lobe, left hemisphere."
    hardware_version 1 {
        sockets: [1, 2, 3, 5, 6, 10, 11]
    }
}
```

**A zone has a socket list for each hardware version it supports (Rev 20, `SWR-HV-05`).** A socket address names a place only on a given layout, so the same zone name resolves to different sockets on different helmets. Each `hardware_version N { ... }` block holds the zone's `sockets:` for version N, a whole number of 1 or more. Only `sockets` goes inside a block; `types` and `exclude_types` stay on the zone and apply to every version. Hardware version 1 is the only version that exists, so every shipped zone has one block. A zone for a second version adds a block and never edits the version 1 one.

- **A bare `sockets:` list is hardware version 1.** It is what every zone file had before Rev 20, and it still loads, so an existing user zone file needs no rewrite. **The migration lives in the writer:** `serialize` always writes the versioned form, so a file reaches it the next time the app saves that zone. Nothing rewrites a user's files in bulk.
- **One form per zone.** A zone that has both a bare `sockets:` list and a `hardware_version` block is a parse error, because it would have two version 1 lists. A version listed twice, a version of 0 or a fraction, a block with no `sockets` and a block holding any other field are also parse errors.
- **What a reader receives.** The parsed zone keeps `sockets` as its hardware version 1 list, which is what every consumer reads today, and adds `socketsByVersion`, the whole map keyed by version. Both come from the one authored place. A writer given both refuses a model whose two version 1 lists differ, rather than choosing one.
- **A protocol for hardware version N that names a zone with no list for N is refused at namespace check** (`referenceErrors`: *Protocol 'P' is for hardware version N, and zone 'Z' has no socket list for it*). (Every protocol states one since Rev 26.) The compile call still takes the caller's zone-to-sockets map, so choosing the list for the protocol's version is the caller's until the compiler takes the version itself (`NP-SW-001` §6.3, not built).

> **Socket ids** are integers matching the firmware socket (major) address (`np_module_map`). In the module-address diagram (NP-HEX-ZM-001) the `S-NN` labels are these ids — `S-11` is socket `11`. The `S-` prefix is display only.
>
> **Range.** Ids are **1-based** and run `1..N`, where N is the socket count derived from skull anatomy and tile size (NP-HEX-ZM-001 §3.1: a 62 cm skull gives a 429 cm² tileable vault, which a 40 mm hexagonal tile fills with **30** sockets — corroborated by both the area quotient and the row-by-row construction). The numbering base and the bound are both enforced, not merely documented — the parser rejects a `sockets:` entry outside the range, naming the offending id and the valid range. Do not hardcode the count: read `NP_SOCKET_COUNT` / `NP_SOCKET_ID_MIN` / `NP_SOCKET_ID_MAX` from `socketMap.generated.ts`, which `scripts/sync-socket-map.ts` emits.
>
> **A zone is a SET.** Repeated ids in a `sockets:` list are collapsed at parse time and the list is returned sorted, so every consumer receives canonical membership. Unions of zones dedup for the same reason: midline sockets are members of BOTH hemisphere zones of their lobe, so a bilateral protocol referencing `Frontal Left` + `Frontal Right` addresses the shared midline socket once, not twice. Use `unionSockets` / `unionZoneSockets` (`common/lib/socketSet.ts`) rather than concatenating.

### Shipped zones

`00-zones.npps` ships with the app and defines **fourteen** zones. They are ordinary `zone` blocks in an ordinary `.npps` file — read-only (each carries an `id`, §8 *Zone block fields*), but not a different kind of zone and **not a different source of zone definitions**. The file is the definition; the loader reads it exactly as it reads a user's file.

Eight of the fourteen are one per lobe × hemisphere — `Frontal Left/Right`, `Temporal Left/Right`, `Parietal Left/Right`, `Occipital Left/Right`. **Their socket lists are authored by a human in the file, like every other zone's.** An earlier revision derived lobe membership a second time in `scripts/sync-socket-map.ts` from four guessed arc constants and diffed the result against the file; that check was circular — on disagreement the file was re-cut from the same constants — so it validated no anatomy, and it was deleted (ZONE-1). Real anatomical validation is gate `REG-1` against the shell [CAD](GLOSSARY.md#cad), a physical activity rather than an arithmetic one.

What `scripts/sync-socket-map.ts` still does is **structural** validation against the socket lattice it owns: every socket a zone names exists, no zone lists a socket twice, no zone is empty, no declared zone is silently unparsed, and each aggregate zone is exactly the union of its named parts. That is a check on the file's contents — it can reject a zone, never author one.

**Center-column (midline) sockets belong to both the Left and Right zone of their lobe** (sockets 1, 3, 11, 16, 21, 30), so a lobe's two hemispheric zones together cover the whole lobe and a bilateral protocol referencing both gets full coverage. Protocols reference these zones by name, exactly as they reference a user-defined one.

### User-defined zones

Users may define their own zones in any `.npps` file in the protocol directory tree — just list the sockets:

```
# an arbitrary, non-contiguous zone
zone "My Montage" {
    description: "Two frontal sockets plus one occipital"
    sockets: [4, 6, 30]
}
```

**Optional element-type filter.** A socket's module carries several element types; a zone may restrict itself to some of them (e.g. only the PBM LEDs, or only the EEG electrodes, within the listed sockets):

| Field | Type | Meaning |
|-------|------|---------|
| `types` | element-type array | restrict to these element types within the listed sockets |
| `exclude_types` | bool | `false` (default): include only `types`; `true`: exclude `types` |

**Element-type names** mirror firmware `np_elem_type_t`: `led_660`, `led_808`, `led_1064`, `led_1170`, `eeg_electrode`, `tes_electrode`, `vns_contact`, `ntc`, `pd_forward`, `pd_back`, `ir_prox`, `hall`, `dual_electrode`.

```
# the listed sockets, but only their PBM LEDs
zone "Crown LEDs" {
    sockets: [11, 16, 21]
    types: [led_660, led_808]
}
```

### Zone block fields

| Field | Type | Notes |
|-------|------|-------|
| `sockets` | int array | **The zone's modules, by socket (major) address, on one hardware version** (Rev 20: inside a `hardware_version N { }` block; a bare list is version 1). The defining field. 1-based, `1..80` on the current lattice; out-of-range, non-integer, hex, exponent and boolean values are all parse errors. Deduplicated and sorted on parse, and canonicalised again on serialize. |
| `hardware_version N { }` | block | *(Rev 20)* The `sockets` list for hardware version N. One block per supported version; at most one per version. |
| `id` | string | Optional stable UUID. Presence marks the zone as shipped and read-only. It does not make the zone a different kind of thing — it is still a `zone` block in a `.npps` file. |
| `description` | string | Human-readable label. |
| `types` | element-type array | Optional element-type filter within the listed sockets. |
| `exclude_types` | bool | Invert the type filter. |

---

## 9. Condition block

A **condition** definition pairs a standard medical condition name with a link to an external definition of that condition (e.g. Wikipedia, ICD-11). Its purpose is to let protocols reference conditions using standard medical terms while giving the user reference material to understand what the condition is. Protocols list conditions in their `conditions` field (§3); when a user selects a condition, the app offers to open the `link` in an external browser.

```
condition "Major Depressive Disorder" {
    id: "41000004-0000-0000-0000-000000000000"
    link: "https://en.wikipedia.org/wiki/Major_depressive_disorder"
    code: "6A70"
}
```

### Condition block fields

| Field | Type | Notes |
|-------|------|-------|
| `link` | string | **Required.** URL to an external definition (opened in an external browser). |
| `id` | string | Optional stable UUID. |
| `code` | string | Optional standard code (ICD-11 MMS / SNOMED / MeSH). |
| `description` | string | Optional short gloss. |

The shipped condition registry lives in `00-conditions.npps`. Every condition named by a predefined protocol is defined there; the mapping is validated automatically.

---

## 10. Multi-block files

A single `.npps` file may contain any number of `protocol`, `composite`, `limits`, `zone`, `condition` and `wavelength_rules` blocks in any order.

```
# combined-sleep.npps

protocol "Alpha Calm" {
    ...
}

protocol "Deep Sleep" {
    ...
}

composite "Sleep Wind-Down" {
    conflict_resolution: sequential
    layer "Alpha Calm" { start: 0s   duration: 10m  intensity_scale: 1.0 }
    layer "Deep Sleep"  { start: 600s                intensity_scale: 1.0 }
}

limits "Sleep Session Limits" {
    level: global
    pbm_transcranial { max_intensity: 60  max_frequency: 4 }
}
```

When parsing, `protocol` and `composite` blocks produce protocol entries; `limits` blocks are extracted separately via `parseNPPSLimits()`; `zone` and `condition` blocks populate the namespace (§1.6); `wavelength_rules` blocks are extracted separately (§7a). Unknown top-level blocks cause a parse error.

---

## 11. Grammar summary

Complete summary of NPPS Rev 2 (source of truth: `npps/grammar/npps.peggy`, NP-NPPS-GRAM-001 Rev 2).

```
# ── Top level ──────────────────────────────────────────────────────────────
file        := entry*
entry       := protocol | composite | limits | zone | condition | wavelength_rules

# ── Protocol ───────────────────────────────────────────────────────────────
protocol    := 'protocol' STRING '{' proto_field* '}'
proto_field := meta_field | typed_modality_block
meta_field  := IDENT ':' value
# recognised protocol meta_field keys:
#   id, description, author, version, readonly, tags,
#   duration, interval_count, conditions, references
#   conditions := 'conditions' ':' STRING_ARRAY    # names → condition blocks
#   references := 'references' ':' REF_ARRAY

typed_modality_block := TYPE_ID '{' modality_param* '}'
modality_param       := IDENT ':' value      # includes interval_on, interval_off, repeat, start (§5)
TYPE_ID              := 'pbm_transcranial' | 'pbm_intranasal' | 'eeg_neurofeedback'
                      | 'bes_tacs' | 'tdcs' | 'vns_hrv' | 'audio_entrainment'
                      | 'visual_stimulation' | 'qeeg_21ch' | 'tms' | 'pbm_deep_1170nm'
                      | 'clinical_tacs' | 'hd_tdcs' | 'cervical_vns' | 'vibrotactile_40hz'
# 'wavelength' values are quoted strings: one wavelength "<N>nm" (§4.1a),
#   (the combined names "660_808nm" and "660_808_1064nm" are retired, Rev 18)
# pbm_transcranial 'zones' value — exactly two forms (§4.1):
#   STRING_ARRAY (named zone refs, each resolving to a `zone` block)
#   | 'clinician_selected'

# ── Composite ──────────────────────────────────────────────────────────────
composite   := 'composite' STRING '{' composite_field* '}'
composite_field := meta_field | layer_block
# composite meta_field keys add: conflict_resolution, conditions, references
layer_block := 'layer' STRING '{' layer_field* '}'
layer_field := 'start' ':' DURATION | 'duration' ':' DURATION
             | 'end' ':' DURATION | 'intensity_scale' ':' NUMBER

# ── Limits ─────────────────────────────────────────────────────────────────
limits      := 'limits' STRING? '{' limits_top_field* '}'
limits_top_field := 'level' ':' LEVEL_ID | 'helmet_id' ':' STRING
                  | 'individual_id' ':' STRING | 'description' ':' STRING
                  | TYPE_ID '{' limits_modality_field* '}'

# ── Zone (named set of modules = a list of socket addresses) ───────────────
zone        := 'zone' STRING '{' zone_field* '}'
zone_field  := 'sockets' ':' INT_ARRAY                        # the zone's modules (defining field)
             | 'id' ':' STRING | 'description' ':' STRING
             | 'types' ':' ELEM_TYPE_ARRAY | 'exclude_types' ':' BOOL
# 'sockets' lists socket (major) addresses, 1-based and within the derived
# lattice range; arbitrary/non-contiguous sets are fine. Duplicates collapse.
ELEM_TYPE   := 'led_660' | 'led_808' | 'led_1064' | 'led_1170'
             | 'eeg_electrode' | 'tes_electrode' | 'vns_contact' | 'ntc'
             | 'pd_forward' | 'pd_back' | 'ir_prox' | 'hall' | 'dual_electrode'

# ── Wavelength rules (§7a) ─────────────────────────────────────────────────
wavelength_rules := 'wavelength_rules' STRING '{' wl_member* '}'
wl_member   := 'level' ':' ('global' | 'user') | 'version' ':' STRING | 'description' ':' STRING
             | 'channel' STRING '{' channel_field* '}'
channel_field := 'nominal_nm' ':' NUMBER | 'min_nm' ':' NUMBER | 'max_nm' ':' NUMBER
# channel STRING is "led_660" | "led_808" | "led_1064"; all three fields required

# ── Condition (name → external definition link) ────────────────────────────
condition   := 'condition' STRING '{' condition_field* '}'
condition_field := 'link' ':' STRING        # required
             | 'id' ':' STRING | 'code' ':' STRING | 'description' ':' STRING

# ── Values ─────────────────────────────────────────────────────────────────
value       := STRING | NUMBER | BOOL | array | IDENT
IDENT       := [A-Za-z_][A-Za-z0-9_]*   # no hyphens, never digit-leading (§2)
array       := '[' (value (',' value)*)? ']'
STRING_ARRAY:= '[' (STRING (',' STRING)*)? ']'          # also accepts bare idents
REF_ARRAY   := '[' (ref (',' ref)*)? ']'
ref         := STRING | '[' STRING ',' STRING ']'        # url | [label, url]
INT_ARRAY   := '[' (INT (',' INT)*)? ']'
DURATION    := NUMBER ('s' | 'm')?   # bare number = seconds
QUANTITY    := NUMBER ('mW_cm2' | 'dB')   # irradiance / sound level; the unit is REQUIRED on the short names (§4.1b)
BOOL        := 'true' | 'false'
LEVEL_ID    := 'global' | 'helmet' | 'individual'
```

**Namespace & resolution (§1.6):** all loaded files share one namespace. `conditions` entries resolve to `condition` block names; `pbm_transcranial` named `zones` entries resolve to `zone` block names — shipped or user-written, both being `zone` blocks in loaded `.npps` files, and there is no other source. The whole protocol directory tree loads before resolution. A zone or condition name defined in more than one file is an error and is left unbound (§1.6).

**Value shape (Rev 6):** the grammar's `CompoundIdent` rule (digit-leading, `660_808nm`) and the
hyphen tail of its bare-identifier rule (`wind-down`) were removed. A bare identifier is
`[A-Za-z_][A-Za-z0-9_]*`; anything else is a quoted string, so every value maps onto a JSON
scalar. `npps/fixtures/error_bare_compound_ident.npps`, `error_bare_hyphenated_ident.npps` and
`error_bare_montage.npps` assert the unquoted forms are rejected.

**Absolute quantities (Rev 18):** in a *protocol's* modality blocks the grammar itself refuses
`intensity` / `intensity_percent` on the optical modalities, `volume_percent` on audio, a combined
`wavelength` name, a `irradiance` or `volume` without its unit or with `%`, and the absence of
`wavelength` and an irradiance on `pbm_transcranial` / `pbm_intranasal` or of a volume on
`audio_entrainment`. In a `limits` block it refuses `max_intensity` on the PBM and audio sub-blocks.
`npps/fixtures/error_percent_intensity.npps`, `error_percent_volume.npps`,
`error_combined_wavelength.npps`, `error_unitless_irradiance.npps` and
`error_missing_irradiance.npps` assert each refusal.

**Forward compatibility:** unknown `meta_field` keys (and unknown fields in limits/zone/condition sub-blocks) are silently skipped. `limits` blocks accept an optional name string for existing files that omit it. The retired five-slot `zones` forms (`all`/`front`/`rear`/`custom` + `custom_zones`, and numeric `zones: [0,1]`) **do not parse** — they are rejected outright (§4.1), not accepted and ignored. They named zones no `.npps` file defines, or bypassed zone definitions altogether, which is why they went rather than being kept as a compatibility path.


---

## 12. Keyword dictionary

Every keyword the language recognises, in one alphabetical list — not just the metadata
fields. This covers **block keywords** (`protocol`, `zone`, the fifteen modality types, …),
**field names** (metadata, modality parameters, interval, layer, limits, zone and condition
fields), **enumerated values** (`sinusoidal`, `irlt`, `until_end`, `DLPFC_L`, the element
types, …), the **boolean literals**, and the **unit suffixes**.

Reading the table:

- **Kind** says what role the keyword plays in the grammar (§11). *Modality field (alias)* and
  *Modality field (canonical)* are listed as separate entries because both spellings are
  accepted in source and the pair is what §4's alias table maps between.
- **Where it appears** names the block or field the keyword is legal in. `A → B` means "field
  `B` inside block `A`".
- Some keywords are **overloaded** and carry one row covering both senses: `all`, `front` and
  `rear` mean one thing under `pbm_transcranial`'s `zones` and another under
  `eeg_neurofeedback`'s `channels`; `duration` is both a protocol metadata field and a layer
  field; `description` and `id` appear in five and four block types respectively.
- Keywords are **case-sensitive** (§1). Most are lowercase; the exceptions are the TMS protocol
  values (`rTMS`, `TBS`, `iTBS`), the target names (`DLPFC_L`, `ACC`, `M1_R`, …) and the unit
  suffixes (`Hz`, `mA`, `mW_cm2`).
- Sort order is case-insensitive, so `%` and digit-leading tokens come first and `iTBS` sorts
  with the `i`s.
- **Quoted entries are written with their quotes** (`"1064nm"`): those values must
  be quoted in source (§2). Sorting ignores the quote mark.
- **`name` is deliberately absent.** A `protocol`, `composite`, `limits`, `zone`, `condition` or
  `layer` name is declared *inline in the block header*, never as a `name:` field — §2's
  `name: "Gamma Focus"` is a generic illustration of string syntax, and §6's "same as protocol
  metadata (`id`, `name`, …)" means the header name, not a field key.
- Anything **not** in this table is not a keyword: names, descriptions, tags and electrode
  labels are opaque strings the parser does not interpret, and unknown field keys are silently
  skipped for forward compatibility (§11).

| Keyword | Kind | Where it appears | Meaning |
|---------|------|------------------|---------|
| `%` | Unit suffix | any number | Percentage (0–100). Cosmetic — the parser reads the bare number. |
| `"1064nm"` | Wavelength value (quoted) | `pbm_transcranial`, `pbm_intranasal` → `wavelength` | A single wavelength that the default rules map to the 1064 nm channel (CH_C, [smart module](GLOSSARY.md#smart-module)). **Must be quoted** (§2) — digit-leading. |
| `"660_808_1064nm"` | Retired value | `wavelength` | *(Rev 18)* Refused. Welded three independent emitters into one block; write `"660nm"`, `"808nm"` and `"1064nm"` as three blocks (§4.1a). |
| `"660_808nm"` | Retired value | `wavelength` | *(Rev 18)* Refused. Welded two independent emitters into one block; write `"660nm"` and `"808nm"` as two blocks (§4.1a). |
| `ACC` | Enum value | `tms` / `hd_tdcs` → `target` | Anterior cingulate cortex. A **deep** target — never focally reachable by a 4×1 ring (NP-FW-HD-001 §2.3). |
| `all` | Enum value | `eeg_neurofeedback` → `channels` | Every electrode in the array. **Not** a `pbm_transcranial` zone selector — that form is retired and rejected (§4.1); the whole-helmet target is the named zone `"All"`. |
| `allowed_bands` | Limits field | `limits` → `eeg_neurofeedback` | Array of the only EEG band names a protocol may select. |
| `allowed_modes` | Limits field | `limits` → `visual_stimulation` | Array of the only visual stimulation modes a protocol may select. |
| `allowed_montages` | Limits field | `limits` → `hd_tdcs` | Array of the only HD-tDCS montages a protocol may select. |
| `allowed_protocols` | Limits field | `limits` → `vns_hrv`, `tms` | Array of the only `hrv_protocol` / `tms_protocol` values a protocol may select. |
| `allowed_targets` | Limits field | `limits` → `tms` | Array of the only coil targets a protocol may select. |
| `alpha` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Alpha band (~8–12 Hz). |
| `alpha_theta` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Combined alpha/theta training band. |
| `audio_entrainment` | Modality block | `protocol`, `limits` | Neural audio [entrainment](GLOSSARY.md#entrainment) — over-ear planar magnetic drivers plus mastoid bone conduction (§4.7). |
| `author` | Metadata field | `protocol`, `composite` | Creator name. Default `"NeurOne"`. |
| `average` | Enum value | `qeeg_21ch` → `reference` | Common average reference across all 21 channels. |
| `band` | Modality field | `eeg_neurofeedback` | EEG band the neurofeedback loop trains on. |
| `bes_tacs` | Modality block | `protocol`, `limits` | Brainwave Entrainment Stimulation / transcranial alternating current stimulation, ≤1 mA on T1 (§4.4). |
| `beta` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Beta band (~13–30 Hz). |
| `bilateral_4x1` | Enum value | `hd_tdcs` → `montage` | Two 4×1 rings, one per hemisphere. |
| `binaural_beats_hz` | Modality field (canonical) | `audio_entrainment` | Canonical name behind `binaural_hz`. |
| `binaural_hz` | Modality field (alias) | `audio_entrainment` | Alias of `binaural_beats_hz` — binaural beat frequency in Hz. Optional. |
| `binocular` | Enum value | `visual_stimulation` → `mode`; `limits` → `allowed_modes` | Both lenses driven in phase (standard photic driving). |
| `block_high_risk_range` | Limits field | `limits` → `visual_stimulation` | Bool. `true` refuses photic driving, and EMDR alternation counted across the field, in the 1–65 Hz photoparoxysmal zone for this person; no effect while the Oz detector is not armed, because the hardware refuses the zone then (§7, `REQ-NPPS-14` (g), (h)). |
| `bone_conduction_pacer` | Modality field | `audio_entrainment` | Bool. Deliver the HRV breathing-pacer cue through the bone conduction element. |
| `breathing_rate` | Modality field (alias) | `vns_hrv` | Alias of `resonance_breathing_rate` — pacer rate in breaths/min, 4.5–7.0. |
| `brown` | Enum value | `audio_entrainment` → `noise` | Brown (red) noise bed. |
| `carrier_hz` | Modality field | `audio_entrainment` | Carrier tone frequency in Hz that the binaural beat is constructed on. |
| `central` | Enum value | `eeg_neurofeedback` → `channels` | The central electrode group, C3 and C4: the sites whose 10-20 letter is C (§4.3, `REQ-NPPS-50`). Until Rev 76 the compiler read F3 and F4 as well. |
| `cervical_vns` | Modality block | `protocol`, `limits` | T2 accessory — cervical vagus trunk stimulation via neck gel electrodes (§4.14). |
| `channel` | Wavelength-rules block | `wavelength_rules` | *(Rev 17)* One emitter channel's acceptance window: `channel "led_808" { … }`. The name is `"led_660"`, `"led_808"` or `"led_1064"` (§7a). |
| `channel_count` | Modality field | `clinical_tacs` | Number of independent tACS channels used, 1–21 — one per T2 cap electrode. Validated in every runtime; out of range is an error, not a clamp (§4.12). |
| `channels` | Modality field | `eeg_neurofeedback` | Which electrode group the neurofeedback loop reads. |
| `clinical_tacs` | Modality block | `protocol`, `limits` | T2 clinical tACS — up to 21 independent arbitrary-waveform channels, ≤4 mA (§4.12). |
| `clinician_selected` | Enum value | `pbm_transcranial` → `zones` | The target is patient-specific and cannot be predefined: the operator picks the sockets before the protocol runs (NP-CFG-UI-001). One of the only two `zones` forms. |
| `closed_loop` | Modality field (alias) | `eeg_neurofeedback` | Alias of `closed_loop_enabled` — run the EEG-adaptive control loop. |
| `closed_loop_enabled` | Modality field (canonical) | `eeg_neurofeedback` | Canonical name behind `closed_loop`. |
| `code` | Condition field | `condition` | Optional standard code for the condition (ICD-11 MMS / SNOMED / MeSH). |
| `combined_pbm` | Enum value | `vns_hrv` → `hrv_protocol` | HRV coherence training run concurrently with PBM (replicates the 2025 multi-modal RCT). |
| `composite` | Top-level block | file | Layers several named protocols on one shared timeline (§6). Name declared inline in the header. |
| `condition` | Top-level block | file | Pairs a standard medical condition name with a link to an external definition (§9). Populates the namespace; referenced by a protocol's `conditions`. |
| `conditions` | Metadata field | `protocol`, `composite` | String array of conditions under which the app may suggest this protocol; not a claim of effect (§3). Each entry MUST resolve to a loaded `condition` block name (§1.6). |
| `conflict_resolution` | Metadata field | `composite` | How overlapping layers combine: `merge`, `sequential` or `override`. |
| `csd` | Enum value | `eeg_neurofeedback` → `reference` | Current source density: a spatial filter on the 8-channel headset. Not a `qeeg_21ch` reference. |
| `custom` | Enum value | `eeg_neurofeedback` → `channels`; `qeeg_21ch` → `montage` | Under `channels`, the electrodes `custom_channels` names, and no others (§4.3). Under `montage`, a non-standard electrode placement, recorded as-is. **Unrelated** to `pbm_transcranial`'s retired `custom` zone selector, which no longer parses (§4.1). |
| `custom_channels` | Modality field | `eeg_neurofeedback` | String array of explicit 10-20 electrode labels, e.g. `["Cz", "Pz"]`. |
| `cz` | Enum value | `qeeg_21ch` → `reference` | Reference all channels to the Cz electrode. |
| `delta` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Delta band (~0.5–4 Hz). |
| `description` | Metadata field | `protocol`, `composite`, `limits`, `zone`, `condition` | Human-readable description or label. Never interpreted by the parser. |
| `DLPFC_L` | Enum value | `tms` / `hd_tdcs` → `target` | Left [dorsolateral prefrontal cortex](GLOSSARY.md#dlpfc). Surface-class target. |
| `DLPFC_R` | Enum value | `tms` / `hd_tdcs` → `target` | Right dorsolateral prefrontal cortex. Surface-class target. |
| `dual_electrode` | Element type | `zone` → `types` | Ag/AgCl contact dual-rated for both EEG recording and stimulation current. |
| `duration` | Metadata / layer field | `protocol`, `composite`, `layer` | Fixed session length (protocol) or clip length (layer). A duration value — `m` suffix converts to seconds. Omit on a layer to run the referenced protocol to its natural end. A layer's holds over its protocol's, longer or shorter, with a warning (§6, `REQ-NPPS-71`). |
| `duty_cycle` | Modality field (alias) | `pbm_transcranial`, `pbm_intranasal`, `pbm_deep_1170nm` | Alias of `duty_cycle_percent` — pulsed duty cycle. `pbm_transcranial`: 0–100 %, the 25 % cap retired but still enforced until `OI-HEXTILE-31` (§4.1); the others 1–25 %. |
| `duty_cycle_percent` | Modality field (canonical) | PBM modalities | Canonical name behind `duty_cycle`. |
| `eeg_adaptive` | Modality field | `audio_entrainment` | Bool. Adjust entrainment frequency in real time from live EEG. |
| `eeg_biofeedback` | Enum value | `vns_hrv` → `hrv_protocol` | Dual HRV + EEG biofeedback; pacer rate adapts to alpha/theta. |
| `eeg_electrode` | Element type | `zone` → `types` | [Semi-dry](GLOSSARY.md#semi-dry-electrode) [hydrogel](GLOSSARY.md#hydrogel) EEG electrode element. |
| `eeg_neurofeedback` | Modality block | `protocol`, `limits` | Closed-loop neurofeedback via the EEG electrode array (§4.3). |
| `electrode_area_cm2` | — | **not a field** | *(Rev 16; withdrawn Rev 61)* The tDCS pad area is the hardware profile's `TES_PAD_AREA_CM2` (`hardware/profiles/hw-v<N>.json`), taken for the hardware version the protocol is compiled for. A block that states it is a parse error (§4.5). |
| `electrode_pairs` | Modality field | `tdcs` | Array of `[anode, cathode]` pairs of the helmet's tES sites (`TES_SITES`: the 19 10-20 scalp positions on version 1, T3–T6 accepted for T7, T8, P7, P8). ≤3 pairs in the language; a helmet drives `TDCS_DRIVEN_PAIRS` (one on version 1), and more is refused. The first site is the anode. Names sites, not pad geometry: the pad area is the hardware profile's (§4.5). |
| `emdr` | Enum value | `visual_stimulation` → `mode`; `limits` → `allowed_modes` | Bilateral left/right alternation. |
| `emdr_cadence` | Modality field (alias) | `visual_stimulation` | Alias of `emdr_cadence_hz` — left/right alternation rate in Hz. |
| `emdr_cadence_hz` | Modality field (canonical) | `visual_stimulation` | Canonical name behind `emdr_cadence`. |
| `enable_irlt` | Modality field | `visual_stimulation` | Bool. Enable IRLT — invisible 808–830 nm retinal PBM with no visible flicker. `true` is refused by the compiler until IRLT is cleared (`REQ-NPPS-35`). |
| `end` | Layer field | `layer` | Alternative to `duration`; the layer's clip length is computed as `end - start`. |
| `exclude_types` | Zone field | `zone` | Bool. `false` (default) includes only the listed `types`; `true` excludes them. |
| `false` | Boolean literal | any bool field | Boolean false. |
| `frequency` | Modality field (alias) | most modalities | Alias of `frequency_hz`. On PBM modalities `0` (or `0Hz`) selects continuous-wave. |
| `frequency_hz` | Modality field (canonical) | most modalities | Canonical name behind `frequency`. |
| `front` | Enum value | `eeg_neurofeedback` → `channels` | The frontal electrode group, Fp1 Fp2 F3 F4: the sites whose 10-20 letters are Fp or F (§4.3, `REQ-NPPS-50`). Until Rev 76 the compiler read Fp1 and Fp2 only. **Not** a `pbm_transcranial` zone selector — retired and rejected (§4.1). |
| `gamma` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Gamma band (~30–100 Hz). |
| `gamma_theta` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Coupled gamma/theta training band. |
| `global` | Enum value | `limits` → `level`; `wavelength_rules` → `level` | Fleet-wide default limits — the base of the global → helmet → individual hierarchy. For `wavelength_rules`, the shipped defaults (§7a). |
| `hall` | Element type | `zone` → `types` | [Hall-effect sensor](GLOSSARY.md#hall-sensor) element (goggle-lift detection). |
| `hd_tdcs` | Modality block | `protocol`, `limits` | T2 sLORETA-guided high-definition tDCS, 4×1 ring montage (§4.13). |
| `helmet` | Enum value | `limits` → `level` | Per-device limits; overrides `global` field by field. Requires `helmet_id`. |
| `helmet_id` | Limits field | `limits` | Device serial the limits block applies to, when `level: helmet`. |
| `hrv_protocol` | Modality field | `vns_hrv` | Which of the four HRV biofeedback modes to run. |
| `Hz` | Unit suffix | any number | Frequency in hertz. Cosmetic — the parser reads the bare number. |
| `id` | Metadata field | `protocol`, `composite`, `zone`, `condition` | Stable UUID. Its **presence marks the entry as predefined** (shipped, read-only). |
| `individual` | Enum value | `limits` → `level` | Per-user limits; the most specific level, overrides `helmet`. Requires `individual_id`. |
| `individual_id` | Limits field | `limits` | User ID the limits block applies to, when `level: individual`. |
| `intensity` | Modality field (alias) | electrical modalities | **Electrical only.** Maps to `intensity_milliamps` (§4, Field aliases). **Refused** on `pbm_transcranial`, `pbm_intranasal` and `visual_stimulation` (Rev 18, §4.1b): use `irradiance`. **Refused** on `tms` (`REQ-NPPS-24`): use `intensity_percent_mt` (§4.10). **Refused** on `pbm_deep_1170nm` and `vibrotactile_40hz` (`REQ-NPPS-24`): use `intensity_mw_cm2` and `intensity_g`. |
| `irradiance` | Modality field (alias) | `pbm_transcranial`, `pbm_intranasal` | Alias of `irradiance_mw_cm2` — peak irradiance at the scalp. The unit suffix `mW_cm2` is **required** (`irradiance: 300mW_cm2`); `%` and a bare number are errors (§4.1b). |
| `irradiance_mw_cm2` | Modality field (canonical) | `pbm_transcranial`, `pbm_intranasal` | Peak irradiance at the scalp for the block's wavelength, mW/cm². Required. A bare number. |
| `intensity_g` | Modality field | `vibrotactile_40hz` | Drive amplitude in G (acceleration), 0.6–1.2. Use directly — `intensity` does not alias to it. |
| `intensity_milliamps` | Modality field (canonical) | electrical modalities | Canonical name `intensity` resolves to for `bes_tacs`, `tdcs`, `vns_hrv`, `clinical_tacs`, `hd_tdcs`, `cervical_vns`. Not a `tms` field (§4.10). |
| `intensity_mw_cm2` | Modality field | `pbm_deep_1170nm` | Irradiance in mW/cm², ≤1000. Use directly — `intensity` does not alias to it. |
| `intensity_percent` | Retired field | optical modalities | *(Rev 18)* Refused. A percentage of an unnamed baseline; replaced by `irradiance_mw_cm2` (§4.1b). |
| `intensity_percent_mt` | Modality field | `tms` | Stimulator output as % of motor threshold, 80–120 typical. |
| `intensity_scale` | Layer field | `layer` | Multiplier applied to every modality intensity in the referenced protocol, 0.0–2.0. Default `1.0`. |
| `interval_count` | Metadata field | `protocol` | Alternative to `duration`: run for N modality intervals instead of a fixed wall time. |
| `interval_off` | Interval field | any modality block | Rest period of the on/off cycle. A duration; `0` means continuous (§5). |
| `interval_on` | Interval field | any modality block | Active period of the on/off cycle. A duration; `0` means continuous (§5). |
| `ir_prox` | Element type | `zone` → `types` | 940 nm [infrared](GLOSSARY.md#ir) proximity sensor element (eye-open detection). |
| `isochronic_hz` | Modality field (alias) | `audio_entrainment` | Alias of `isochronic_tones_hz` — isochronic tone rate in Hz. Optional. |
| `isochronic_tones_hz` | Modality field (canonical) | `audio_entrainment` | Canonical name behind `isochronic_hz`. |
| `iTBS` | Enum value | `tms` → `tms_protocol`; `limits` → `allowed_protocols` | [Intermittent theta-burst stimulation](GLOSSARY.md#itbs). |
| `layer` | Nested block | `composite` | One protocol placed on the composite timeline (§6). The referenced protocol name is declared inline in the header. |
| `led_1064` | Element type | `zone` → `types` | 1064 nm LED element (smart zone module CH_C). |
| `led_1170` | Element type | `zone` → `types` | 1170 nm laser diode element (T2 deep PBM). |
| `led_660` | Element type | `zone` → `types` | 660–670 nm LED element (CH_A). |
| `led_808` | Element type | `zone` → `types` | 808–830 nm LED element (CH_B). |
| `level` | Limits field; wavelength-rules field | `limits`; `wavelength_rules` | Which tier of the limits hierarchy this block sits in: `global`, `helmet` or `individual`. For `wavelength_rules`: `global` (shipped) or `user` (§7a). |
| `limits` | Top-level block | file | Per-modality safety constraints (§7). Extracted separately by `parseNPPSLimits()`; the name string is optional. |
| `link` | Condition field | `condition` | **Required.** URL to an external definition of the condition, opened in an external browser. |
| `linked_ear` | Enum value | `eeg_neurofeedback`, `qeeg_21ch` → `reference` | Linked-ear (A1/A2) normative reference — the A1/A2 contacts sit on the VNS clips. |
| `m` | Unit suffix | any number | Minutes. On duration fields the value is converted to seconds automatically (`20m` → 1200). |
| `M1_L` | Enum value | `tms` / `hd_tdcs` → `target` | Left primary motor cortex. Surface-class target. |
| `M1_R` | Enum value | `tms` / `hd_tdcs` → `target` | Right primary motor cortex. Surface-class target. |
| `mA` | Unit suffix | any number | Current in milliamps. Cosmetic — the parser reads the bare number. |
| `max_binaural_beats` | Limits field | `limits` → `audio_entrainment` | Ceiling on `binaural_hz`, in Hz. |
| `max_daily_dose` | Limits field | `limits` → `pbm_transcranial` | Ceiling on cumulative PBM dose per day, in J/cm². |
| `max_duty_cycle` | Limits field | `limits` → `pbm_transcranial` | Ceiling on `duty_cycle`, in %. |
| `max_frequency` | Limits field | `limits` → several modality sub-blocks | Ceiling on `frequency`, in Hz. |
| `max_intensity` | Limits field | `limits` → most modality sub-blocks | Ceiling on that modality's intensity, in the modality's own unit (mA, mW/cm² or G). **Refused on `pbm_transcranial`, `pbm_intranasal` and `audio_entrainment`** (Rev 18): use `max_irradiance_mw_cm2` and `max_volume_db`. |
| `max_intensity_pct_mt` | Limits field | `limits` → `tms` | Ceiling on `intensity_percent_mt`, in % MT. |
| `max_irradiance_mw_cm2` | Limits field | `limits` → `pbm_transcranial`, `pbm_intranasal` | *(Rev 18)* Ceiling on `irradiance`, in mW/cm². |
| `max_isochronic_tones` | Limits field | `limits` → `audio_entrainment` | Ceiling on `isochronic_hz`, in Hz. |
| `max_nm` | Wavelength-rules field | `wavelength_rules` → `channel` | *(Rev 17)* Upper end of the channel's window, nm, inclusive (§7a). |
| `max_pulses_per_day` | Limits field | `limits` → `tms` | Ceiling on total TMS pulses per day. |
| `max_pulses_per_session` | Limits field | `limits` → `tms` | Ceiling on `pulse_count` for one session. |
| `max_session_dose` | Limits field | `limits` → `pbm_transcranial`, `pbm_intranasal` | Ceiling on PBM dose for one session, in J/cm². |
| `max_session_duration` | Limits field | `limits` → most modality sub-blocks | Ceiling on session length for that modality, in seconds. |
| `max_sessions_per_day` | Limits field | `limits` → `bes_tacs`, `tdcs` | Ceiling on session count per day. |
| `max_sessions_per_week` | Limits field | `limits` → `tms` | Ceiling on session count per week. |
| `max_volume_db` | Limits field | `limits` → `audio_entrainment` | *(Rev 18)* Ceiling on `volume`, in dB SPL. |
| `merge` | Enum value | `composite` → `conflict_resolution` | Modalities from all active layers run simultaneously. |
| `min_frequency` | Limits field | `limits` → `bes_tacs`, `visual_stimulation` | Floor on `frequency`, in Hz. |
| `min_nm` | Wavelength-rules field | `wavelength_rules` → `channel` | *(Rev 17)* Lower end of the channel's window, nm, inclusive (§7a). |
| `mode` | Modality field | `visual_stimulation` | Visual delivery mode: `binocular`, `emdr`, `retinal_pbm` or `irlt` (§4.8; `irlt` is refused by the compiler until IRLT is cleared, `REQ-NPPS-35`). |
| `irlt` | Enum value | `visual_stimulation` → `mode`; `limits` → `allowed_modes` | Invisible NIR retinal PBM during normal-looking wear — no visible flicker. Distinct from the `enable_irlt` field that switches it on, and from `retinal_pbm`, which is the deliberate retinal session rather than the passive one. |
| `montage` | Modality field | `qeeg_21ch`, `hd_tdcs` | Electrode montage. `standard_1020` / `custom` on `qeeg_21ch`; `ring_4x1` / `bilateral_4x1` / `standard_2_electrode` on `hd_tdcs`. |
| `MPFC` | Enum value | `tms` / `hd_tdcs` → `target` | Medial prefrontal cortex. |
| `mW_cm2` | Unit suffix | `irradiance` | Irradiance in mW/cm². **Required** on `irradiance` (§4.1b); cosmetic elsewhere. |
| `dB` | Unit suffix | `volume` | Sound pressure level in dB SPL. **Required** on `volume` (§4.1b). |
| `noise` | Modality field (alias) | `audio_entrainment` | Alias of `noise_type` — background noise bed. Optional; `none` is equivalent to omitting it. |
| `noise_type` | Modality field (canonical) | `audio_entrainment` | Canonical name behind `noise`. |
| `nominal_nm` | Wavelength-rules field | `wavelength_rules` → `channel` | *(Rev 17)* The channel's nominal emission, nm. Only breaks a tie between two accepting channels (§7a). |
| `none` | Enum value | `audio_entrainment` → `noise` | No noise bed. Same effect as omitting the field: the app's model holds both as no noise, never as pink. |
| `ntc` | Element type | `zone` → `types` | [NTC](GLOSSARY.md#ntc) thermistor element (per-zone 42 °C thermal interlock). |
| `override` | Enum value | `composite` → `conflict_resolution` | Later (higher-`start`) layers replace earlier ones for shared modality types. |
| `pbm_deep_1170nm` | Modality block | `protocol`, `limits` | T2 only — 1170 nm laser diodes for 35–40 mm subcortical depth (§4.11). |
| `pbm_intranasal` | Modality block | `protocol`, `limits` | Bilateral intranasal [Y-probe](GLOSSARY.md#y-probe) PBM (§4.2). |
| `pbm_transcranial` | Modality block | `protocol`, `limits` | Scalp-facing transcranial PBM across the module lattice (§4.1). |
| `pd_back` | Element type | `zone` → `types` | Scalp-facing [photodiode](GLOSSARY.md#photodiode) (PD2) — measures backscattered tissue power. |
| `pd_forward` | Element type | `zone` → `types` | Window-side photodiode (PD1) — measures forward emission for dose metering. |
| `pink` | Enum value | `audio_entrainment` → `noise` | Pink noise bed. |
| `protocol` | Top-level block | file | Defines a single session (§3). The protocol name is declared inline in the header. |
| `pulse_count` | Modality field | `tms` | Total pulses delivered in the session. |
| `qeeg_21ch` | Modality block | `protocol`, `limits` | T2 only — 21-channel wet-gel qEEG cap with source localisation (§4.9). |
| `ramp` | Modality field (alias) | `tdcs` | Alias of `ramp_seconds` — current ramp up/down time. Default 30 s, and never less (§4.5). |
| `ramp_seconds` | Modality field (canonical) | `tdcs` | Canonical name behind `ramp`. |
| `readonly` | Metadata field | `protocol`, `composite` | Bool. Prevents editing or deletion of the entry in the app. |
| `rear` | Retired enum value | — | **Refused** (Rev 76, `REQ-NPPS-49`). Was listed for `eeg_neurofeedback` → `channels`, but the 8-channel headset has no posterior group and it read all eight electrodes. Nor is it a `pbm_transcranial` zone selector — retired and rejected (§4.1). |
| `reference` | Modality field | `eeg_neurofeedback`, `qeeg_21ch` | EEG reference scheme: `linked_ear` or `csd` on the 8-channel headset; `linked_ear`, `cz` or `average` on the 21-channel cap. |
| `references` | Metadata field | `protocol`, `composite` | Reference array — evidence and applicability links. Each entry is a bare URL/path string or a `[label, url]` pair (§2). |
| `repeat` | Interval field | any modality block | Interval cycle count — an integer, or `until_end` to cycle for the whole session (§5). |
| `require_closed_loop` | Limits field | `limits` → `eeg_neurofeedback` | Bool. `true` forces `closed_loop` on for any protocol under these limits. |
| `resonance_breathing_rate` | Modality field (canonical) | `vns_hrv` | Canonical name behind `breathing_rate`. |
| `retinal_pbm` | Enum value | `visual_stimulation` → `mode`; `limits` → `allowed_modes` | A deliberate retinal photobiomodulation session — the 808–830 nm emitters driven at the retina as the point of the session, rather than the passive background exposure `irlt` provides during ordinary wear. Carried by all four runtimes and the firmware (`NP_VISUAL_MODE_RETINAL_PBM`); §4.8 omitted it until Rev 11. |
| `ring_4x1` | Enum value | `hd_tdcs` → `montage`; `limits` → `allowed_montages` | Centre anode plus four return cathodes — the most focal montage (~1.5 cm FWHM at 10 mm depth). |
| `rTMS` | Enum value | `tms` → `tms_protocol`; `limits` → `allowed_protocols` | Conventional repetitive TMS. |
| `s` | Unit suffix | any number | Seconds. Also the implicit unit of a bare number in a duration field. |
| `sequential` | Enum value | `composite` → `conflict_resolution` | Layers run end-to-end; layer N starts when layer N-1 finishes. |
| `sinusoidal` | Enum value | `bes_tacs` / `clinical_tacs` → `waveform` | Sine wave stimulation. |
| `sloreta_enabled` | Modality field | `qeeg_21ch` | Bool. Compute the sLORETA cortical source map (also drives HD-tDCS targeting). |
| `sockets` | Zone field | `zone` | **The defining field of a zone** — an int array of socket (major) addresses. 1-based, within the derived lattice range; non-contiguous sets are fine; duplicates collapse and the list is sorted on parse (§8). |
| `square` | Enum value | `bes_tacs` / `clinical_tacs` → `waveform` | Square wave stimulation. |
| `standalone` | Enum value | `vns_hrv` → `hrv_protocol` | Resonance breathing pacer only; coherence score displayed, no stimulation gating. |
| `standard_1020` | Enum value | `qeeg_21ch` → `montage` | The international 10-20 electrode placement. The value both parsers accept; earlier revisions of §4.9 documented it as `10-20`, which no implementation ever mapped. |
| `standard_2_electrode` | Enum value | `hd_tdcs` → `montage`; `limits` → `allowed_montages` | Conventional two-electrode montage — the T1-compatible fallback. |
| `start` | Layer field; interval field | `layer`; any modality block | Offset into the composite timeline at which the layer begins. In a modality block *(Rev 17)*, offset of the block's first on-period from the session start, which puts blocks in parallel or in series (§5). A duration; default `0`. |
| `sync_to_audio` | Modality field | `vibrotactile_40hz` | Bool. Start/stop the pad in lockstep with the audio channel. |
| `sync_to_visual` | Modality field | `vibrotactile_40hz` | Bool. Start/stop the pad in lockstep with the visual channel. |
| `tags` | Metadata field | `protocol`, `composite` | Freeform string array of category labels. Accepts unquoted identifiers. |
| `target` | Modality field | `tms`, `hd_tdcs` | Anatomical target from the fixed device target set. Deep-class targets must never be presented as focal stimulation. |
| `tavns_sync` | Enum value | `vns_hrv` → `hrv_protocol` | VNS pulses gated to the inspiration phase, detected from PPG [R-R intervals](GLOSSARY.md#r-r-interval). |
| `TBS` | Enum value | `tms` → `tms_protocol`; `limits` → `allowed_protocols` | Continuous theta-burst stimulation. |
| `tdcs` | Modality block | `protocol`, `limits` | Cortical Priming Stimulation / transcranial direct current stimulation, 0.1–2.0 mA (§4.5). |
| `tes_electrode` | Element type | `zone` → `types` | Transcranial electrical stimulation electrode element (tDCS / tACS). |
| `theta` | Enum value | `eeg_neurofeedback` → `band`; `limits` → `allowed_bands` | Theta band (~4–8 Hz). |
| `tms` | Modality block | `protocol`, `limits` | T2 only — focal figure-8 coil, rTMS and TBS (§4.10). |
| `tms_protocol` | Modality field | `tms` | Pulse pattern: `rTMS`, `TBS` or `iTBS`. |
| `triangular` | Enum value | `bes_tacs` / `clinical_tacs` → `waveform` | Triangular wave stimulation. Delivered on `clinical_tacs`; refused on `bes_tacs`, whose driver has no triangle (§4.4). |
| `true` | Boolean literal | any bool field | Boolean true. |
| `types` | Zone field | `zone` | Optional element-type array restricting the zone to certain element types within the listed sockets. Mirrors firmware `np_elem_type_t`. |
| `until_end` | Enum value | any modality block → `repeat` | Cycle the interval for the remainder of the session. |
| `user` | Enum value | `wavelength_rules` → `level` | *(Rev 17)* A user's override of the shipped wavelength rules (§7a). |
| `version` | Metadata field | `protocol`, `composite`; `wavelength_rules` | Semantic version string. Increment when protocol content changes. Default `"1.0"`. For `wavelength_rules` it is the rules' release version, stated by a `level: global` block only (§7a, §7a.1). |
| `vibrotactile_40hz` | Modality block | `protocol`, `limits` | Provisional — head-worn vibrotactile pad on the temporal wing (§4.15). |
| `visual_stimulation` | Modality block | `protocol`, `limits` | 108 micro-LEDs per lens with EMDR and IRLT support (§4.8). |
| `VLPFC_L` | Enum value | `tms` / `hd_tdcs` → `target` | Left ventrolateral prefrontal cortex. |
| `vns_contact` | Element type | `zone` → `types` | Auricular VNS clip contact element. |
| `vns_hrv` | Modality block | `protocol`, `limits` | Auricular vagus nerve stimulation with HRV biofeedback (§4.6). |
| `volume` | Modality field (alias) | `audio_entrainment` | Alias of `volume_db`. The unit suffix `dB` is **required** (`volume: 72dB`); `%` and a bare number are errors (§4.1b). |
| `volume_db` | Modality field (canonical) | `audio_entrainment` | Sound pressure level at the ear, dB SPL. Required. A bare number. |
| `volume_percent` | Retired field | `audio_entrainment` | *(Rev 18)* Refused. Replaced by `volume_db`. |
| `waveform` | Modality field | `bes_tacs`, `clinical_tacs` | Stimulation waveform: `sinusoidal`, `square` or `triangular`. |
| `wavelength` | Modality field | `pbm_transcranial`, `pbm_intranasal` | **Required.** One requested wavelength (`"810nm"`), mapped to a channel by the wavelength rules (§4.1a). |
| `wavelength_rules` | Top-level block | file | *(Rev 17)* Which requested wavelengths each emitter channel may deliver (§7a). Shipped defaults in `00-wavelength-rules.npps`; user-editable. |
| `zone` | Top-level block | file | Defines a named set of modules by socket address (§8). **The only way a zone is defined** — nothing outside a `.npps` file supplies one. Populates the namespace; referenced by name from `pbm_transcranial`'s `zones`. A name defined twice across the tree is an error and binds to neither definition (§1.6). |
| `zones` | Modality field | `pbm_transcranial` | Which modules to drive. Exactly two forms: a named-zone-reference string array (§8), or the keyword `clinician_selected`. Omitted, it defaults to `["All"]`. The five-slot selectors are retired and rejected (§4.1). |

## 13. Predefined protocol coverage (source-doc map)

The predefined library includes a protocol for **every uniquely-identified, device-expressible** protocol in `docs/pbm_neuro_protocols.md` and `docs/neuromod_neuro_protocols.md`. "Device-expressible" means the protocol maps onto a NeurOne modality block (a scalp/transcranial, intranasal, auricular-taVNS, T2-cervical-tcVNS, T2-focal-TMS, tES, or tACS channel). Protocols the hardware cannot deliver are **excluded and listed below with the reason**, so coverage is auditable rather than silently partial.

Clinical presets are `clinical-NN-*.npps` (ids in the `30000xxx` band), each carrying `conditions` and `references`. The `npps-predefined` test asserts the full set parses and every zone/condition reference resolves.

### Included (device-expressible)

- **PBM** (`docs/pbm_neuro_protocols.md`): Alzheimer's/dementia (40 Hz), [MCI](GLOSSARY.md#mci), cognitive enhancement (1064 nm), depression (DLPFC), anxiety, [TBI](GLOSSARY.md#tbi) (chronic) + intranasal, autism (pediatric 40 Hz), Parkinson's (transcranial channel only), stroke (chronic rehab).
- **TMS** (T2 focal figure-8): depression (10 Hz + accelerated iTBS), neuropathic/chronic pain, migraine prophylaxis, [PTSD](GLOSSARY.md#ptsd), stroke motor, Parkinson's motor, fibromyalgia, addiction (DLPFC).
- **VNS** (auricular taVNS + T2 cervical tcVNS): epilepsy, depression, stroke rehab (paired), anxiety, insomnia, PTSD (paired), autonomic/HRV, migraine/cluster (tcVNS), migraine prophylaxis (taVNS 1 Hz), tinnitus (taVNS + tones).
- **tDCS / HD-tDCS**: working-memory/cognition, depression, chronic pain/fibromyalgia, stroke rehab, aphasia, schizophrenia, addiction, epilepsy (cathodal), [ADHD](GLOSSARY.md#adhd), MS fatigue, Alzheimer's, Parkinson's.
- **tACS** (`bes_tacs` T1 / `clinical_tacs` T2): working memory (theta), fluid intelligence (gamma), Alzheimer's (gamma), Parkinson's tremor (phase-locked), depression (alpha), sleep/memory (slow-osc), schizophrenia, ADHD, chronic pain/fibromyalgia, WM restoration (HD).

### Excluded (not device functions) — with reason

| Source-doc protocol | Reason excluded |
|---------------------|-----------------|
| PBM Bell's palsy / facial nerve | Peripheral facial-nerve point application — not a scalp/transcranial helmet site. |
| PBM carpal tunnel | Peripheral wrist/limb site. |
| PBM diabetic peripheral neuropathy | Peripheral feet/limb site (+ documented null for 890 nm LED pads). |
| PBM spinal cord injury | Spinal / transcutaneous / implanted-fiber site. |
| PBM multiple sclerosis (strength) | Peripheral muscle site, not CNS. |
| PBM stroke — acute (<24 h) | Documented null in 3 large RCTs; contraindicated as monotherapy. |
| PBM epilepsy | Grade D projection, no human trials; visual-flicker contraindication — not offered as a preset (safety-gated). |
| PBM Parkinson's neck (vagus) + abdomen (gut) light | Off-scalp peripheral sites; the transcranial channel *is* included. |
| TMS deep-coil indications: depression-deep (H1), [OCD](GLOSSARY.md#ocd) (H7), smoking cessation (H4) | Deep H-coils are not the device's focal figure-8 coil. |
| TMS migraine — acute (handheld [sTMS](GLOSSARY.md#stms), occipital) | Handheld single-pulse device; occipital not a coil target. |
| TMS aphasia (right IFG), schizophrenia (temporoparietal), tinnitus (auditory cortex), Alzheimer's multisite (language/parietal) | Coil targets outside the device target set (`DLPFC_L/R`, `VLPFC_L`, `ACC`, `MPFC`, `M1_L/R`). |
| VNS implanted cervical; VBLOC abdominal block | Surgical implants — [510(k)](GLOSSARY.md#510k) predicate/reference only, not device functions. |
| VNS cardiac/inflammatory/metabolic taVNS rows (AFib, heart failure, POTS, RA, IBD, obesity, glucose, GI) | taVNS-expressible in principle but out of the neuro/wellness scope and gated by medical-device claims; documented, not shipped as presets. |
| tDCS dysphagia (pharyngeal M1), disorders-of-consciousness | Niche placements / inpatient clinical use; documented, not shipped as presets. |
| tACS essential tremor (cerebellar phase-locked) | Cerebellar placement; documented, not shipped as a preset. |

*Reference material and parameters for excluded protocols remain in the two source docs; exclusion is about what ships as a runnable preset, not about the evidence.*

### Irradiance and level in the shipped library (Rev 18)

Each PBM block carries the irradiance its defining document states, where one does. Sourced
(`docs/pbm_neuro_protocols.md`): Chun 2026 **300**, Papi 2022 **285**, Cassano 2018 **36**, Schiffer 2009
**250**, Maiello 2019 **30**, Wang 2023 **310**, Naeser 2011/2014 **22**, Yao 2022 (1064 nm) **250** and
§9 stroke **20** mW/cm². The 1064 nm Alzheimer's protocol states the low end of §1's band, **100**,
because its trial states none. **Not sourced, and marked so in the file** (register rows UC-064 to
UC-066): the ten wellness presets, Woźniak-Mitał (power only), Parkinson's, autism (power only), every
intranasal block, and every audio level. No defining document states a sound level for any protocol.
Where a trial used one wavelength the protocol has one block; where the document's protocol line gives
two (Parkinson's: 810 + 660 nm) it has two.

---

## 14. Requirements

*(Rev 21.)* Each row states a rule that is already binding in the section it cites; the ID only makes
it citable. A test names the row it verifies with `@verifies REQ-NPPS-NN` (`scripts/req-trace.ts`).
Where a row lists (a), (b), (c), a test claims a part with `@verifies REQ-NPPS-NN#b`.

| ID | Requirement | What fails if it is not met | Traced to | Verification |
|---|---|---|---|---|
| **`REQ-NPPS-01`** | **Intensity is absolute, and absolute is required.** (a) `irradiance` and `volume` require their unit (`mW_cm2`, `dB`); a bare number, a `%` or a wrong unit is an error. (b) The percentage spellings (`intensity` and `intensity_percent` on the optical modalities, `volume_percent` on `audio_entrainment`) are refused, never converted. (c) `irradiance`, `volume` and `wavelength` are required and never defaulted | A percentage is a fraction of a baseline that belongs to the emitter, driver and tile, so the same "80 %" becomes a different stimulus when any of them changes and nothing in the file says so. A defaulted figure is a stimulus nobody authored | §4.1b, §4.7, Rev 18 (principal direction); CLAUDE.md §3 | Test, in each runtime that parses `.npps` |
| **`REQ-NPPS-02`** | **`frequency: 0` is CW and CW has no duty cycle.** On `pbm_transcranial`, `pbm_intranasal` and `pbm_deep_1170nm`, `duty_cycle` is omitted or `100%` when `frequency` is `0`, and anything else is a parse error. A CW block parses with `duty_cycle_percent` 100 whether the duty was written or defaulted | One reader treats `frequency: 0Hz` with `duty_cycle: 25%` as CW and another as a 25 % pulse train, a 4× swing in power | §4.1, Rev 18 second change, `OI-SESPWR-03` | Test |
| **`REQ-NPPS-03`** | **One wavelength per PBM block, and none is moved.** (a) A `pbm_transcranial` block states exactly one wavelength. (b) A wavelength no `wavelength_rules` window accepts is refused, never moved to the nearest channel and never driven on all channels. (c) Two blocks that share a tile at the same time must match in window, frequency and duty and drive different channels; anything else is refused | A tile takes one frequency, one duty and one schedule for all its channels, so delivering one block, averaging two, or driving every channel is a stimulus nobody authored. The web compiler drove all channels for any value other than `"660_808nm"` until Rev 17 | §4.1a, §7a, Rev 17, `NP-FW-HUB-001` §4 | Test |
| **`REQ-NPPS-04`** | **The compiler refuses what the hardware cannot deliver and never clamps.** A PBM block asking for more irradiance than its channel delivers (a 250 mW/cm² block on the 1064 nm channel, which delivers 28) is refused | A reduced dose is a different stimulus from the one authored | §4.1b, CLAUDE.md §3 ("a PBM ceiling refuses a protocol; it never reshapes one") | Test. The channel table values are design targets, not measurements (UC-064 to UC-066), so this row verifies the refusal, not the figures |
| **`REQ-NPPS-05`** | **A `tdcs` block states no electrode area: the pad area is the hardware profile's, and a block or definition that states one is refused.** The compiler takes `TES_PAD_AREA_CM2` from the profile of the hardware version it compiles for (`hardware/profiles/hw-v<N>.json`) and writes it into the descriptor; the validator and the zone model divide by the same figure, for the version they are given (the connected helmet's, as for the compile); a version with no profile is refused by the compiler and is one validation error naming it, never given another version's area | The area is compiled into the signed descriptor and the safety MCU derives its charge limit from it. A protocol that states it can state a pad the helmet does not have: from Rev 16 every shipped protocol declared 35 cm² while the same pads were held to 25 cm² for BES, a tDCS ceiling 1.4× the device's own figure, in the permissive direction. A figure that changes only with the hardware belongs to the hardware version, not to each protocol | §4.5, Rev 16, Rev 61, `OI-CHARGE-04`, `OI-CHARGE-07`, `OI-ART-11`; `NP-FW-MMSOCK-001` P-1; CLAUDE.md §3 (charge ceilings) | Test |
| **`REQ-NPPS-06`** | **`clinical_tacs.channel_count` is 1–21, validated and never clamped.** A value outside 1–21 is an error in every runtime | The encoder quietly reduced anything larger, so a file authoring more channels than the wire carried ran fewer than it said | §4.12, Rev 15, `OI-TACS-01` | Test |
| **`REQ-NPPS-07`** | **A `vns_hrv` setting the hardware cannot honour is refused, never run as something else.** `trigger: movement_cue` parses, round-trips and validates as an error, and the compiler refuses it. (The threshold-relative `intensity_basis` that this row also named is retired in place, Rev 33.) | The hub has no movement-trigger input, so running it would deliver a continuous train in place of what the file says | §4.6, Rev 19, `OI-NPPS-VNS-01` | Test |
| **`REQ-NPPS-08`** | **A zone has one origin and resolves exactly.** (a) The only definition of a zone is a `zone` block in a `.npps` file. (b) A zone defined twice in the loaded namespace is an error, not last-write-wins. (c) A `zones` or `conditions` reference that resolves to no block is refused. (d) A protocol for hardware version N that names a zone with no socket list for N is refused at namespace check | A zone is a wrong-site targeting path: a silent last-write-wins or a stale list stimulates the wrong sockets | §1.6, §8, Rev 13, Rev 20 | Test |
| **`REQ-NPPS-09`** | **A block cannot start at or after the end of its session.** A `start` that places the first on-period at or after the session's end is refused | The block would never run and the protocol would report a stimulus it does not deliver | §5, Rev 17 | Test |
| **`REQ-NPPS-10`** | **The lexer refuses what it does not understand.** (a) A bare value is a plain identifier, a number or a boolean, and anything else is a quoted string. (b) An unrecognised character is an error and is never discarded. (c) An unrecognised token in a list is an error and is never skipped | `wind-down` became the two identifiers `wind` and `down`, and the `40Hz` in a tag list was dropped, so a file meant something other than what it said, silently | §1, §2, Rev 6, Rev 12 | Test, in each runtime that has its own lexer |
| **`REQ-NPPS-11`** | **Serialize then parse is the identity.** Text written by the serializer parses on every runtime to the protocol that was serialized, and the serializer writes canonical spellings only | `retinal_pbm` and `irlt` serialized to text no parser accepted and silently reset to the default on a round trip. A file written on one platform lost nine fields on another | §12, Rev 5, Rev 7, Rev 11 | Test |
| **`REQ-NPPS-12`** | **Every runtime reads `.npps` the same way.** Each runtime that parses, validates, resolves or serializes `.npps` produces the shared golden output (`app/NeurOneShared/TestData/npps-*-golden.json`) for the same input | A divergence is invisible to the author: the same file runs as different stimuli on different platforms (Rev 5 found nine, Rev 8 found a third runtime outside every audit) | Rev 5, Rev 8, `OI-NPPS-CORE-01`; CLAUDE.md §20 | Test, in each runtime |
| **`REQ-NPPS-13`** | **No runtime ships a build-time cache of protocol content.** Bundling the `.npps` files themselves is permitted; a generated transcription of protocol, zone or condition content is not | The build cannot bind the future: when a `.npps` file changes, the cache is read in place of the edit, with no error and no mismatch. For a zone it is a wrong-site path | §1.6, Rev 14 (principal direction) | Inspection: no generated file under `app/`, `common/` or `simulator/` carries parsed protocol, zone or condition content |
| **`REQ-NPPS-14`** | **A protocol outside a hardware ceiling is refused before it is signed, and is never reshaped to fit.** (a) A `tdcs` block whose DC charge density per electrode, on the declared electrode area, is at or above 150 mC/cm² per session is an error. (b) A charge-balanced block (`bes_tacs`, `vns_hrv`, `cervical_vns`, `clinical_tacs`) whose charge density per phase, on its pulse width and the declared electrode area, is at or above 40 µC/cm² is an error. (c) A PBM block whose peak irradiance is above 400 mW/cm² is an error. (d) The compiler does not sign a protocol the validator puts outside a ceiling, whatever the author acknowledges, and no limit is rounded or clamped to fit. (e) An `hd_tdcs` block whose DC charge density per electrode is at or above 150 mC/cm² per session is an error. (f) A PBM block set whose time-averaged weighted sum over the channels of one tile exceeds 1 is refused. (g) *(added in Rev 50, the principal, 2026-11-30, `OI-NPPS-PHOTIC-01`)* A `visual_stimulation` block in a photic mode (`binocular` or `irlt`) whose frequency, rounded to whole hertz as the compiler encodes it, is from `VISUAL_HIGH_RISK_MIN_HZ` to `_MAX_HZ` inclusive (1 to 65 Hz since 2026-12-07, `NP-FW-HUB-001` `OI-FWHUB-37`, `OI-FWHUB-38`, `OI-FWHUB-40`) is an error with source `hardware` while the Oz photoparoxysmal detector is not armed, never a warning; its message names the range, says the helmet refuses it and what the author can do, and names no unlock. `emdr` and `retinal_pbm` are not checked against it, as the hub does not drive them at that frequency. The clinician limit `block_high_risk_range` adds nothing while the hardware refuses the zone. (h) *(added in Rev 66, the principal, 2026-12-08, `NP-FW-HUB-001` `OI-FWHUB-41`)* A `visual_stimulation` block in `emdr` mode whose alternation's flash rate across the field, two flashes per left-right cycle computed from the cadence as the compiler encodes it (tenths of a hertz, rounded), is from `VISUAL_HIGH_RISK_MIN_HZ` to `_MAX_HZ` inclusive (a cadence of 0.5 Hz or more) is an error with source `hardware` on `emdr_cadence_hz` while the detector is not armed; its message gives the cadence, the flash rate across the field, the range and the cadence to stay under, and names no unlock. `block_high_risk_range` is its per-person refusal once a helmet may permit the zone, as for (g). The compiler does not refuse (g) or (h): the helmet does, at upload (`NP-FW-HUB-001` `REQ-FWHUB-66`), with a cause each app words for the person (`photic_zone`, `SWR-UP-02`), so (d) is met for (g) and (h) by the helmet. **Not built:** (e) and (f). The validator's DC check reads `tdcs` blocks only, so an `hd_tdcs` protocol over the ceiling reaches the safety MCU, which still enforces it; the PBM sum and its constants are `OI-HEXTILE-30` and `OI-HEXTILE-31` | A protocol the app lets through is one the safety MCU cuts mid-session when it reaches the same ceiling, or one the [MCU](GLOSSARY.md#mcu) never sees as over because the app and the MCU divided by different areas (the iOS and Android validators once divided charge by a sum of areas the MCU does not use). A limit that is clamped to fit delivers a different stimulus from the one authored. (g): a protocol inside the photic zone was a warning an author could save and an app offered as runnable, and the helmet then refused all of it at upload; four predefined protocols and two composites were in that state until 2026-11-26 (`OI-NPPS-LIMITS-01`). (h): an EMDR protocol the helmet refuses would show green until its upload failed | `CLAUDE.md` §3 ("a PBM ceiling refuses a protocol; it never reshapes one"; "a protocol outside a ceiling is rejected before it is signed") and its two charge ceilings; `DI-SAFE-01`, `DI-SAFE-01a`; `SWR-SS-03`; `docs/reference/safety-zones.md`; `OI-CHARGE-04`, `OI-CHARGE-05`; (g), (h): `NP-FW-HUB-001` `REQ-FWHUB-65` (a), (b), `REQ-FWHUB-66` (the hub's rule, which (g) and (h) restate for the author) | Test, in each runtime that validates or compiles; (g), (h): `common/npps-core/tests/photic_zone.rs`. The caution boundaries and the non-hardware danger boundaries of the zone model are placeholders (`UC-073` to `UC-077`) and are not restated here |
| **`REQ-NPPS-15`** | **The C [ABI](GLOSSARY.md#abi) of the shared core refuses bad arguments and owns its buffers.** A null or malformed argument returns a refusal status and never crashes; a buffer the library allocates is zeroed, writable and taken back by the library's own free; a refusal carries its message in the output buffer; `validate` returns keys, not text | The iOS and Windows hosts link this ABI: a crash on a bad argument takes the app down, a foreign free corrupts the heap, and a message read from the wrong place is shown to the author as garbage | `CLAUDE.md` §20 (`common/npps-ffi`); `OI-NPPS-CORE-01` | Test, `common/npps-ffi/tests/ffi.rs` |
| **`REQ-NPPS-16`** | **The parser reads each modality's documented fields, and the serializer writes the canonical spelling.** Every field, alias and unit suffix of §4 parses into the typed model (a bare value is not guessed at); the serializer writes unit-bearing values, omits a default, never writes an old-format key (`name:`, `modalities [`, `timing {`, `layers [`), and what it writes parses back to the same model. A model it cannot write is refused with the parser's message | An authored value is read as something other than what was written, or the writer emits a spelling a runtime no longer reads | §4; `REQ-NPPS-10`, `REQ-NPPS-11`, `REQ-NPPS-12` | Test, in each runtime |
| **`REQ-NPPS-17`** | **A socket id is a whole number from the numbering base to the last socket, and a zone names only sockets that exist.** An id outside the range, a negative, fractional or merely numeric-looking value is refused with the offending token quoted and the valid range named; a list is de-duplicated and sorted; aggregate zones are exact unions of the zones they name; the lattice tessellates, numbers contiguously from the base and stays inside the firmware address ceiling | A zone addresses a socket the helmet does not have, or the same socket twice, and the compiled command reaches the wrong emitter | §4.13; `REQ-NPPS-08`; `REQ-FWHUB-31` | Test, `common/lib/socketSet.test.ts` and the zone tests |
| **`REQ-NPPS-18`** | **Every shipped protocol, zone and condition parses, resolves and validates.** The manifest files exist; no zone or condition name collides; every zone carries a non-empty socket set; every reference resolves; every protocol passes hardware validation; no protocol drives the goggles photically (`binocular` or `irlt`) at a whole-hertz frequency inside the zone the helmet refuses at upload (`VISUAL_HIGH_RISK_MIN_HZ` to `_MAX_HZ`, 1 to 65 Hz; the lower edge moved from 3 Hz on 2026-11-29, `OI-FWHUB-38`, and the upper edge from 60 Hz on 2026-12-07, `OI-FWHUB-40`) *(added in Rev 48, the principal, 2026-11-26)*; each clinical protocol carries a condition and a reference | A shipped protocol that fails validation is offered to a user, or a reference points at nothing. A shipped protocol inside the photic zone is offered as runnable and the helmet refuses all of it when it is sent, every modality included: four predefined protocols and the two composites that layer them were in that state until 2026-11-26, because the validator gives the zone as a warning (`OI-NPPS-PHOTIC-01`) and hardware validation alone did not see it | §1.6; `REQ-NPPS-13`; the zone: `NP-FW-HUB-001` `REQ-FWHUB-65`, `REQ-FWHUB-66` | Test, `npps-predefined.test.ts` |
| **`REQ-NPPS-19`** | **A protocol is offered only for the hardware that is fitted.** Eligibility is judged per socket, and only full coverage is eligible: with partial or no coverage the protocol is not offered, and the refusal lists each socket that falls short and names the modules that would fix it (the principal, 2026-12-21); a wavelength the rules do not support names no part; accessory-delivered modalities are not judged by socket fit; HD-tDCS requires the dual-rated electrode; a clinician-selected protocol is blocked until sockets are chosen | A protocol is offered, or compiled, for a helmet that cannot deliver it | `SWR-HV-04`; `REQ-NPPS-03`; `REQ-NPPS-04`; `REQ-FWHUB-32` | Test, `protocolEligibility*.test.ts` |
| **`REQ-NPPS-20`** | **A condition link opens only if it passes the shared link policy.** The link is `https` on a public host; a blocked verdict never returns a URL; an unknown condition is listed, not dropped; every blocking reason has a message | A protocol's reference link opens a non-public or non-secure host | The shared vectors `npps/fixtures/condition_links.json`; no external derivation — an `https`-and-public-host rule is a design choice | Test, `conditionLink.test.ts` |
| **`REQ-NPPS-21`** | **A protocol's zone is its worst block's worst axis, and only a safe protocol runs without a word.** A caution runs only against an acknowledgement of that exact dose and a danger never runs; frequency and duty enter through the current densities; a block that drives no electrode, or lacks a parameter, has no axes | A protocol in the caution or danger range compiles silently | `docs/reference/safety-zones.md`; `UC-073…077`; `REQ-NPPS-14` | Test, `common/npps-core/tests/zones.rs` and `zoneCautions.test.ts` |
| **`REQ-NPPS-22`** | **A session that cannot run is an error, not a warning.** A zero or negative duration, an `interval_count` protocol whose computed length is zero or has a block that never stops (Rev 27), and a protocol with no modality, are errors in every runtime, and a pulsed block is not reported as a CW duty error | A session of no length, or of nothing, is signed and uploaded | §4; `REQ-NPPS-02`, `REQ-NPPS-12` | Test, in each runtime |
| **`REQ-NPPS-23`** | **An out-of-range value is refused where it is authored, the error names the valid range, and no runtime reshapes it.** (a) Every authorable range in §4 that has a documented reason is checked when the protocol is edited or compiled, and a value outside it is an error; a range with no documented reason is a default, not a limit (the principal, 2026-11-20, `UC-082`). (b) The error states the range or maximum it was held to, not only the value entered. (c) A driver that receives a value outside the range its library accepts (`np_mod_cvns_build_config`, for a descriptor that did not come from the compiler) refuses the command and starts nothing; it does not clamp, round into range or substitute a default for a value that was given. The one default is an absent field (`pulse_width_us` 0 selects 250 µs) | A clamped value is a stimulus nobody authored: 5 mA requested on cervical VNS ran as 2 mA with no word, and an error that said only "exceeds hardware maximum" left the author to find the maximum. The hub clamped frequency, current, pulse width and side until Rev 24 | §4.14; CLAUDE.md §3 ("a PBM ceiling refuses a protocol; it never reshapes one"); `REQ-NPPS-04`, `REQ-NPPS-06`; `REQ-FWHUB-59` | Test: `common/npps-core/tests/validate_union.rs` (b, cervical VNS) and `firmware/hub_control/tests/np_mod_cvns_tests.c` (c). Parts (a) and (b) are tested for every range §4 states, in `common/npps-core/tests/validate_union.rs` |
| **`REQ-NPPS-24`** | **A field a modality block does not have is an error, and the error names it.** A key in a modality block that is neither one of the modality's fields (or an alias of one) nor a block key (`interval_on`, `interval_off`, `start`, `repeat`, `enabled`) is a parse error at the line it is written, and the message lists the modality's fields | `build_params` reads only the field table, so a misspelt key such as `pulse_widht_us: 300` was accepted and ignored, and the study parameter ran as the default: a different stimulus from the one authored, with no sign in the file or the app | §4, `OI-NPPS-VNS-01` (d), principal decision 2026-10-30 | Test |
| **`REQ-NPPS-33`** | **The compiler refuses a value its descriptor field cannot carry as authored. It never clamps, wraps, cuts or raises one.** (a) A value over a limit the compiler holds, or outside the range of its descriptor field, is refused and never written as the limit or as the field's largest value: a PBM duty above 25 % on `pbm_transcranial`, `pbm_intranasal` and `pbm_deep_1170nm` (so continuous wave, 100 %, is refused while that limit stands, `OI-HEXTILE-31`); a `tdcs` ramp under 30 s or missing; a `tms` or clinical tACS frequency or an audio beat above 4,294,967.295 Hz (32 bits of mHz), a TMS pulse count above 4294967295 or not whole, or an `rTMS` frequency whose period is above 65535 ms; an audio carrier above 65535 Hz; a visual frequency above 100 Hz or EMDR cadence above 25.5 Hz. A parameter one of these fields needs and the block does not state is refused, not written as the field's largest value. (b) A value is never reduced modulo the width of its field or written with its sign dropped: an intranasal or 1170 nm PBM frequency above 255 Hz or any PBM frequency below 0, a negative duty, a session length above 2^32 − 1 ms, a negative start or duration. (c) A value above zero that would be written as 0 is refused, never raised to the first step and never written as 0: a PBM irradiance or audio level under half a register step, an intranasal or 1170 nm PBM frequency that is not a whole number of hertz (0.4 Hz would have been continuous wave, 0.75 Hz would have run as 1 Hz; refused, not rounded, 2026-11-20; the transcranial tile takes millihertz since 2026-11-21, so a transcranial frequency under 1 mHz is the refusal there), a duty under 0.25 %, a current under half a microamp, a time under 1 ms, an electrode area under 0.001 cm². Rounding to the nearest step above that is the resolution of the field and is not a refusal. (d) A device serial longer than the 32-byte field is refused, not cut; a shorter one is zero-filled. (e) Every value the hub's load-time check refuses (`NP-FW-HUB-001` `REQ-FWHUB-78` (g): BES/tACS above 1 mA, tDCS above 2 mA or a ramp under 30 s, auricular VNS above 40 mA, PBM and intranasal duty above `0x32`) is refused by the compiler first, at the same limit, so no descriptor the core signs is refused by the hub for a limit. Each refusal names the field, the value and the range | A clamped or wrapped value is a stimulus nobody authored, signed as if it were: a continuous-wave block was signed with a 25 % duty register, a 300 Hz PBM frequency as 44 Hz, a 20 s tDCS ramp as 30 s, a block with no TMS frequency as 65.535 Hz, a negative start offset as a start 49 days into the session, and a serial of 33 bytes as a different device's. Since the hub refuses instead of clamping (`REQ-FWHUB-78`), a value the core passed on would also be refused only after signing, at upload | CLAUDE.md §3 ("a PBM ceiling refuses a protocol; it never reshapes one"), stated as general by the principal on 2026-11-11 (`docs/status/completed-decisions.md`); `REQ-NPPS-04`, `REQ-NPPS-23` (c); `NP-FW-HUB-001` `REQ-FWHUB-78`; the field widths of `NP-FW-HUB-001` §4.6 (`np_hub_types.h`) | Test: `common/npps-core/tests/no_silent_clamp.rs` (every part; (e) reads the hub's constants from its headers); `common/lib/hubCompilerWavelength.test.ts` (a) and `common/lib/hubCompiler.test.ts` (d) |
| **`REQ-NPPS-34`** | **The predefined library loads whole or not at all.** (a) No `.npps` file is parsed before the parser is loaded (on the web, the WebAssembly core); a parse attempted earlier is a load failure, never an empty file. (b) A file the manifest lists that cannot be fetched (a network error, or a response that is not a success) or cannot be parsed fails the whole load, and the failure names each such file and why. (c) A failed load caches and offers nothing from that attempt: no predefined protocol, zone, condition or shipped wavelength default; the person is told the library did not load. (d) A later attempt starts again from the manifest, and a request made while a load is in progress joins that load rather than starting a second one | A definitions file read as empty leaves every zone and condition in it unbound while the protocols that name them are still offered, so a protocol whose zone resolves to no socket set is listed as if it were whole. Seen in the web app on 2026-11-25 in about one load in three: the protocol library began loading at import, before the WebAssembly core had loaded, `00-zones.npps` and `00-conditions.npps` arrived first, their parse threw, and the throw was read as an empty file | §1.6 (the whole tree loads before resolution; unresolved references are reported); `REQ-NPPS-08` (c); `REQ-NPPS-18` | Test, Kotlin: `common/core/src/jvmTest/kotlin/life/neurone/core/protocol/NPBundledProtocolsLoadTests.kt` (a) to (d), on `NPBundledProtocols`, the loader every Compose app uses, and `app/NeurOneUI/shared/src/desktopTest/kotlin/life/neurone/shared/ShippedLibraryMenuTest.kt` (c), (d), the protocol menu's message and its *Try again* (`OI-UI-KMP-05` (5)). The React app's test, `app/web/src/lib/predefinedProtocols.test.ts`, was deleted with it on 2026-12-06. Until 2026-12-11 the Kotlin loader read a file the core could not parse as one that defines nothing and kept that library for the life of the app, a file missing from the bundle threw to whatever asked first, and the menu said nothing; now the load fails whole, names each file and why, and offers none of the library, and the menu says so until the person tries again. The browser loads the WebAssembly core before it builds the app (`Main.kt`), and the Compose apps take the shipped wavelength default from a compiled-in copy (`NPWavelengthRules`), never from a load. The simulator's loader (`simulator/src/npps-runtime.ts`) stops on a file that is missing and is not tested against this row |
| **`REQ-NPPS-35`** | **The compiler refuses a visual block it cannot deliver as authored.** (a) A block that asks for Invisible Retinal Light Therapy (IRLT), `mode: irlt` or `enable_irlt: true`, is refused while RISK-03 Q-13 has not cleared IRLT, and no other mode is sent in its place; the descriptor's IRLT byte is 0. (b) A missing mode, or one that is not `binocular`, `emdr` or `retinal_pbm`, is refused, not written as `binocular` (photic driving). Each refusal names the mode. (c) The validator gives a block of (a) as a hardware error (`VALIDATE_MSG_VISUAL_STIMULATION_IRLT`), so a protocol using IRLT shows red in the protocol menu before any upload (`NP-SW-001` `SWR-TC-05` (a)) | (a) The hub compiles IRLT out while `NP_IRLT_REGULATORY_CLEARED` is 0, so a IRLT block reaches the retina only as some other stimulus: `irlt` went out as the hub's combined photic and EMDR mode, which ran as steady 660 and 808 nm at 50 % duty with the alternation and which the hub now refuses (`NP-FW-HUB-001` `REQ-FWHUB-78` (m)), and §4.8's mapping, retinal PBM with the flag, is a retinal PBM session at 50 % duty, five times IRLT's 10 %, outside the IRLT gate (`NP-FW-EMMC-002` §F.1). (c) Without it the menu showed a protocol the compiler refuses as runnable until its upload failed. (b) An unknown mode became photic driving, the one mode under the photoparoxysmal refusal (`NP-FW-HUB-001` `REQ-FWHUB-65`) | `NP-FW-EMMC-002` §F.1 item 6 (IRLT is not enabled before the RISK-03 Q-13 opinion) and `DI-SAFE-11` (`NP-DT-001`); `NP-FW-HUB-001` `REQ-FWHUB-22` and `np_hub_types.h` (the mode byte); `REQ-NPPS-33` (refused, never reshaped); CLAUDE.md §3 (a ceiling refuses a protocol and never reshapes one); the principal, 2026-11-30 | `common/npps-core/tests/no_silent_clamp.rs`; `common/npps-core/tests/photic_zone.rs` (c); the library's stated refusals (`hubCompilerWavelength.test.ts`, `npps-predefined.test.ts`) |
| **`REQ-NPPS-36`** | **A pulse shape is a named, hashed component a protocol names, and every figure of it is stated.** (a) A top-level `pulse_shape "name" { duty: 50%  ramp: 2ms  curve: raised_cosine }` block parses; the duty (above 0 % and at most 100 %), the ramp (0 ms for a hard edge, or more) and the curve (one the grammar names) have no defaults and each is refused, by name, when it is missing or out of range; a key that is not one of the block's fields is refused; `id`, `description`, `author` and `source` are optional and are the sender's words. (b) A shape's identity is the SHA-256 of its three figures, in fixed units, so the name, author and source are not in it and an edited shape is a different shape. (c) A protocol names a shape by `shape` and pins it by `shape_hash`; the namespace reports a name no file defines, and a hash that is not the shape's own, and leaves a name two files define undefined, as it does for a zone. (d) A shape is written back as it was read, and one that cannot be rendered is not written. (e) The validator, given the shapes, refuses a protocol that names a shape that is missing, edited since it was named, or whose edge ramp is longer than half its on-time at the protocol's pulse rate; it never shortens a ramp. (f) An audio block with an isochronic tone, no binaural beat and no `shape` is refused by the validator and the compiler, and is never given a default shape. (g) The shipped library holds a sine, a square and a triangle wave shape, and each shipped protocol with an isochronic tone names the sine wave by the hash it has. (h) The compiler resolves the shape an isochronic block names, from the shapes the caller supplies and then the shipped library, and writes its duty, curve and ramp into the audio command (`REQ-AUDIO-30`); it refuses a shape defined nowhere, one edited since the protocol pinned its hash, and a millisecond ramp longer than half the on-time at the protocol's rate. | A missing figure would be filled by a default with no source (`OI-AUDIOHW-18`); a shape edited under a protocol that names it would change what a signed protocol plays; a ramp longer than half the on-time never reaches full level, so the pulse is not the one authored | The principal, 2026-11-29 and 2026-11-30 (`OI-AUDIOHW-19`, decisions (a) to (o)); `REQ-NPPS-24` (a field the block does not have is an error); `REQ-AUDIO-29` (the synthesis refuses a ramp over half the on-time); `CLAUDE.md` §18 (no figure without a source) | Test, [Rust](GLOSSARY.md#rust): `common/npps-core/tests/pulse_shape.rs` (a) to (h) and `common/npps-core/src/pulse_shape.rs`. The apps carry the two fields through their models and have no screen for a shape yet |
| **`REQ-NPPS-37`** | **A shape is signed by its creator, and the receiver's trust in the creator's key is the receiver's own.** (a) A creator signs a shape with an Ed25519 key: the signature covers the shape's content hash (so the name, author and source are not signed and a forwarded shape keeps its signature), and any change to the duty, ramp or curve breaks it; (b) a shape that is unsigned, whose signature does not check, or that cannot be rendered is refused on import, and a key without a signature is a broken shape, not an unsigned one; (c) a shape signed by a key on the receiver's list shows that colleague's name and one signed by any other key is accepted and shown "unverified" with the key's fingerprint (eight groups of four hex digits), and a shape that claims a listed colleague's name under another key is flagged; trust never blocks use, because the ceilings are checked at signing whatever the shape's origin; (d) the key and the signature are the `creator_key` and `signature` fields of the `pulse_shape` block, 64 and 128 hexadecimal digits, and survive writing and reading; (e) signing, checking and fingerprints are operations of the one entry every platform reaches (`shapePublicKey`, `shapeSign`, `shapeImportCheck`, `shapeFingerprint`) | A shape that could be altered in transit with no way to tell would change what a signed protocol plays; a receiver told nothing about who made a shape could not judge it; a check done once per platform could disagree (`CLAUDE.md` §22) | The principal, 2026-11-29 and 2026-11-30 (`OI-AUDIOHW-19` (f), (p) to (r)); `REQ-NPPS-36`; `CLAUDE.md` §22 (cryptographic work is written once, in `common/npps-core`) and §3 (ceilings are checked at signing) | Test, Rust: `common/npps-core/src/shape_trust.rs` (a) to (c) and `common/npps-core/tests/pulse_shape.rs` (d), (e). The apps do not yet call these operations |
| **`REQ-NPPS-38`** | **The library's rules for a shape are decided once, in the core, and a shape can be previewed.** (a) A shape named (by name and the hash the protocol pinned) by a used protocol counts as used, the flag is derived and never stored, and a used shape cannot be deleted: the answer offers to inactivate it; (b) an inactive shape, and one the warranty owner does not offer on the helmet, cannot be named by a protocol being defined, a missing one cannot either, and an inactive shape can be re-enabled; (c) only a draft is flagged erroneous when its shape is missing, inactive, not offered or edited since it pinned it, never silently re-pointed, and a stored used protocol that names an inactive shape keeps working; (d) editing a shape clones it: the clone has the edited figures, a name no other shape has, no creator key and no signature, and the original is untouched; an edit that changes no figure clones nothing; (e) the rules and the preview (`shapeUsed`, `shapeDeleteCheck`, `shapePickCheck`, `shapeDraftErrors`, `shapeEditClone`, `shapePreview`) are operations of the one library entry every platform reaches; the preview is `points` samples of the envelope over one period, the curve the hub's synthesis renders | A shape deleted from under a protocol that pinned it would leave it naming nothing; an edited shape that overwrote the original would change what a signed protocol plays; a preview drawn by each app could differ from the sound (`CLAUDE.md` §22) | The principal, 2026-11-29 and 2026-11-30 (`OI-AUDIOHW-19` (i), (k) to (o)); `REQ-NPPS-36`; `REQ-AUDIO-30` (the envelope the preview mirrors); `library.rs` (the same rules for a protocol) | Test, Rust: `common/npps-core/src/shape_library.rs` (a) to (d), `common/npps-core/src/pulse_shape.rs` (the preview's waveforms) and `common/npps-core/tests/pulse_shape.rs` (e); Kotlin: `common/core/src/jvmTest/kotlin/life/neurone/core/protocol/NPShapeEditTests.kt` (c), (d) |
| **`REQ-NPPS-39`** | **The creator's key and the keys a person trusts are the person's own, kept in the person's own store.** (a) The creator's Ed25519 seed is 32 random bytes made on first use, kept only in the person's own store (sealed with it, moved with it, destroyed by its clear and by an erase), handed to the core as a secret beside the request and never inside it, and never shown: a screen is given the public key and its fingerprint; (b) a person's trusted keys are public keys added by an explicit act with a name, a value that is not a 32-byte key in hex or a blank name is refused with nothing saved, and removing a key changes no shape already imported; (c) signing and the import check are made against that seed and that list through the core's operations (`REQ-NPPS-37` (e)), so the same shape gets the same answer on every platform | A seed held by NeurOne or by the warranty owner would let another party sign as the person; a seed placed in a request would reach logs and traces; a trusted list that could be filled silently would make "trusted" mean nothing; a list kept per platform could answer differently (`CLAUDE.md` §5.1, §22) | `REQ-NPPS-37`; `REQ-SHDR-10` (the owner's data is never a user's, and a user's move carries the user's); `SWR-MG-32` (a key is never text in a request); the principal, 2026-11-30 (`OI-AUDIOHW-19` (p) to (r)) | Test, Kotlin: `common/core/src/jvmTest/kotlin/life/neurone/core/protocol/NPShapeTrustTests.kt`. The platform keystore is not used: the seed lives in the person's sealed store, which a platform keystore already protects where the host has one |
| **`REQ-NPPS-40`** | **The warranty owner's offering covers pulse shapes, and a shape not offered acts as inactive on that helmet.** (a) The owner chooses, per helmet, which shapes are not offered, by name; the choice is kept in the owner's record for that helmet and in no key of the person's, so it never moves in a user's migration or backup, and a record that withdraws no shape is written exactly as before; (b) a shape the owner does not offer, or the person has inactivated, or that does not exist, cannot be named by a protocol being defined, and the library says which of the three; (c) a draft protocol whose shape is then missing, inactive or not offered is flagged and is never re-pointed, a protocol already used keeps working, and an inactive shape can be re-enabled; (d) a shape named by a used protocol cannot be deleted and is inactivated instead | A clinic that cannot restrict the shapes on its own helmet cannot control what its helmet plays; an owner's choice written into a person's keys would travel with the person (`REQ-SHDR-10`); a shape removed from under a used protocol would leave it naming nothing | `REQ-NPPS-38` (i), (m) to (o) (the core's rules); `REQ-SHDR-10`; `SWR-WO-01` (the same offering for protocols); the principal, 2026-11-30 (`OI-AUDIOHW-19` (i)) | Test, Kotlin: `common/core/src/jvmTest/kotlin/life/neurone/core/analytics/WarrantyOwnerShapesTests.kt` |
| **`REQ-NPPS-41`** | **A person shares a shape as a signed `.npps` pulse shape block and imports one only after seeing who made it.** (a) Sharing writes the shape as a `pulse_shape` block with no id; a shape the person made is signed with the person's own key at that moment, and one imported keeps its creator's key and signature, so a forwarded shape still names its creator; (b) importing is two steps: the file is checked and every shape in it is shown with its trust label (a trusted creator's name, or "unverified" with the key's fingerprint), a changed-key warning where it applies, and its waveform, and nothing is saved until the person accepts that shape; (c) a shape that is unsigned, whose signature does not check, or that cannot be rendered is refused with the reason said, and a name the person already has is refused, never overwritten; (d) the screen is written once, in the shared [UI](GLOSSARY.md#ui), and shows the person's own creator key and fingerprint, the keys the person trusts, a field to add one (showing its fingerprint before it is trusted) and a way to stop trusting it | A shape accepted without its creator shown, or altered in transit, would change what a protocol plays unseen; a key trusted without a fingerprint to compare could be someone else's; a shape overwritten by name would change protocols that name it (`CLAUDE.md` §20) | `REQ-NPPS-37` (b), (c); `REQ-NPPS-39`; the principal, 2026-11-29 and 2026-11-30 (`OI-AUDIOHW-19` (f), (p) to (r)) | Test, Kotlin: `common/core/src/jvmTest/kotlin/life/neurone/core/protocol/NPShapeSharingTests.kt` (a) to (c); (d) is the screen, `PulseShapesScreen.kt`, covered by CI's compile and no UI test yet |
| **`REQ-NPPS-42`** | **A creator's key is shown as a [QR code](GLOSSARY.md#qr-code), made once in the core.** (a) The core's `qrEncode` turns a text into a square QR code at error-correction level Medium and answers its modules, the same modules for the same text on every platform; (b) an empty text, and one too long for a code, are refused and no clipped code is made; (c) a screen draws the modules it is given and encodes nothing itself, dark on white with a four-module quiet zone whatever the theme; (d) the code of a creator's key carries the key's 64 hexadecimal digits and nothing else (no name, no seed, no address), which is what the trusted-keys field takes, so a scan cannot start anything and the fingerprint is still compared | Typing 64 digits is how a wrong key gets trusted; a code made once per platform could differ between two screens; a code with an address in it would turn a scan into an action | `REQ-NPPS-37`, `REQ-NPPS-39` (the key is public and may be shown, the seed never); `CLAUDE.md` §20 (one home for what is common); [ISO/IEC 18004](GLOSSARY.md#isoiec-18004) (the symbology, implemented by the `qrcodegen` crate, `np_soup_rust_001.md` §2) | Test, Rust: `common/npps-core/src/qr.rs` (a) to (c); Kotlin: `common/core/src/jvmTest/kotlin/life/neurone/core/protocol/NPQrCodeTests.kt` (b) to (d). Reading a code is `REQ-NPPS-44` |
| **`REQ-NPPS-43`** | **The apps' shape library asks the core for every rule; the browser app keeps a person's pulse shapes, creator key and trusted keys in memory and carries them in the sealed backup.** (Written for the React web app, `app/web`, deleted on 2026-12-06 (`OI-UI-KMP-05`); its successor is the Compose apps' shape library, `NPProtocolLibrary` and `NPShapeTrust`, shown by `PulseShapesScreen` and `PulseShapePicker`.) (a) The shape library gets every rule, signature, check and QR code from the core's entries (`REQ-NPPS-37`, `REQ-NPPS-38`, `REQ-NPPS-42`), so a shape one library shares is accepted by another, shown with its creator's name once that creator is trusted, and refused when altered; (b) nothing is written to the browser: the shapes, the inactive list, the owner's withdrawn list, the creator's seed and the trusted keys are the page's memory (`REQ-SW03-18` (b)); (c) the sealed protocol backup carries the person's shapes, inactive list, creator seed and trusted keys in its `protocols` item, a backup of only those is made, and opening it puts back the same creator key; (d) the warranty owner's withdrawn list is never in the backup and is not read from one (`REQ-SHDR-10`); (e) a protocol is validated against the shapes the person has, so one naming a shape defined nowhere is an error and one naming the person's own shape is not | A creator key that changed with every reload would show as a changed key to every colleague who trusted it; a seed written to the browser is readable by any script on the page; an owner's list in a person's backup would travel with the person; a protocol checked without the person's shapes would refuse every protocol that names one | `REQ-NPPS-37` to `REQ-NPPS-42`; `REQ-SW03-18` (the web keeps nothing in the browser, and seals what it saves); `REQ-SHDR-10`; `CLAUDE.md` §22 (the apps call the core and decide nothing) | Test, Kotlin, on the Compose screens (`OI-UI-KMP-05` (5)): `app/NeurOneUI/shared/src/desktopTest/kotlin/life/neurone/shared/PulseShapesScreenTest.kt` (a), and (b) on the store the browser page uses (`MemoryOnlyKeysKeyValueStore` over the browser's own), whose list of keys `common/core/src/jvmTest/kotlin/life/neurone/core/common/MemoryOnlyKeysKeyValueStoreTests.kt` checks (b); `PulseShapeBackupTest.kt` (d), through the backup and restore screens' models; `PulseShapePickerTest.kt` (e). The React app's `app/web/src/lib/shapeLibrary.test.ts` was deleted with it on 2026-12-06. **(c) is not met by the Compose browser app and has no test.** The browser's places are a file and a cloud account, neither of which a migration may use (`SWR-MG-10`), so its sealed backup is the health-data one, which leaves the protocols out, and its *Save my protocols* file is plain `.npps` text that holds the shapes but not the seed, the trusted keys or the inactive list: each reload makes a new creator key. Whether that file is sealed and carries them is the principal's decision (`OI-UI-KMP-05` (3)). On a host whose place a migration may use, the migration backup carries them and puts back the same creator key (`PulseShapeBackupTest`). Until 2026-12-11 two parts were not met: from 2026-12-02 (#1196) the browser wrote the warranty owner's records, the withdrawn shapes among them, to `localStorage` in the clear (b), and the apps validated a protocol without the shapes, so one naming a shape defined nowhere passed (e) |
| **`REQ-NPPS-44`** | **A creator's key code is read from a camera picture in the core, and a scan only fills the key field.** (a) The core's `qrDecode` takes one picture as brightness bytes and answers the text of the first QR code in it, and the code the core makes with `qrEncode` reads back as the same text; (b) a picture with no code answers `found: false`, and one that is empty, of the wrong length or over 2,000,000 pixels is refused; (c) the operation takes `width`, `height` and `luma` (hex) and answers `{found, text}`; (d) a screen accepts a scanned text only if it is 64 hexadecimal digits, puts it in the trusted-keys field, and trusts nothing: the fingerprint is shown and the person still names and adds the key; (e) a screen stops the camera when it closes or a key is found; (f) a camera's brightness plane is brought down to at most 640 samples wide, keeping every n-th sample of every n-th row, before it is read, so a frame never exceeds the core's 2,000,000 pixels, and a plane that does not hold what its sizes say is refused; (g) the Android scanner asks for the camera when the person taps Scan and never at launch, reports a refusal as such with nothing opened, copies only the brightness plane (at most five frames a second), keeps nothing, and releases the camera when the view leaves; (h) the desktop scanner opens the computer's camera only while the scan view is on screen, reads at most five frames a second as brightness through the core and keeps none, closes the camera when the view leaves, and reports a missing or failing camera as unavailable; (i) the iOS scanner asks for the camera when the view appears and never at launch, reports a refusal (or a camera switched off in Settings) as such with nothing opened, copies only the brightness plane of a frame (at most five a second), keeps nothing, and stops the camera when the view leaves; (j) the browser scanner opens the camera only while the scan view is on screen, reports the person's refusal as such, reads at most five frames a second as brightness through the core and keeps none, stops the camera when the view leaves, one that the browser hands over after that included, and reports a missing or failing camera, or a page with no secure origin, as unavailable | A key read wrongly and trusted silently would let a forged shape show a colleague's name; a reader written once per platform could accept what another refuses; an unbounded picture could exhaust memory | `REQ-NPPS-42` (d), `REQ-NPPS-37`; `CLAUDE.md` §22 (reading is done once, in the core); ISO/IEC 18004 (the symbology, read by the `rqrr` crate, `np_soup_rust_001.md` §2) | Test, Rust: `common/npps-core/src/qr.rs` (a) to (c); Kotlin: `NPQrCodeTests.kt` (a), (b); Kotlin: `NPQrCodeTests.kt` (a), (b), (d) (`isKeyText`), (f). The web test and camera view were deleted 2026-12-07 with the React app (`OI-UI-KMP-05`). (e) and (g) are in `AndroidQrScanner.kt` and `PulseShapesScreen.kt`, covered by compilation (CI) only and not run on a device. (h) and (j) are one scanner in shared code, `PictureQrScanner.kt`, tested over a camera that is not there in `PictureQrScannerTest.kt` (brightness conversion in `NPQrCodeTests.kt`). The computer's camera, `DesktopCamera.kt`, is covered by compilation (CI) only and not run on a device. The browser's, `WebCamera.kt`, was run by hand on 2026-12-30 in Chromium with a simulated camera, on this screen alone: a code filled the key field and nothing was trusted; a refusal and a camera that went away were each reported; and the camera was stopped after a read, a stop and a permission given late. It has not been run with a real camera or in another browser. (i) is in `IosQrScanner.kt`, covered by compilation (CI) only and not run on a device or the simulator |
| **`REQ-NPPS-45`** | **A clinical tACS `channel_count` is refused outside 1 to the hardware profile's `CLINICAL_TACS_MAX_CHANNELS`, for the version compiled or checked for.** The compiler and the validator take the figure from the profile of the target helmet's hardware version (`hardware/profiles/hw-v<N>.json`), never from a copy of their own, and no profile may give more channels than the hub wire's 24-bit mask carries | The channel count is the driver's, a part of the helmet: a mask compiled for more channels than the target version's driver has addresses channels it does not have, and one compiled from a copy of the figure is right only for the version the copy was taken from. The mask is three bytes (`np_mod_clin_tacs_params_t`), so a larger count would lose its top channels on the wire | §4.12, Rev 15, `OI-TACS-01`, `OI-HWPROF-01` (3); `NP-HW-TCAP-001` §3; `SWR-HV-08` | Test |
| **`REQ-NPPS-46`** | **A hardware design constant lives in the hardware profiles, and a target that reads it as one value gets it only while every profile agrees.** (a) A profile constant that `common/npps/constants.json` also names does so with `"fromProfile": true` and no value; `scripts/sync-constants.ts` and `build.rs` fill the value in from the profiles and refuse to generate once two profiles give it different values, or when the entry states a value, names a constant no profile defines, or a profile constant has a value of its own there; (b) the hardware versions with a profile are exactly those with a socket map (`hardware/np_socket_map_v<N>.json`) | (a) An array size, a wire frame, a control's maximum and a decoder's mask width cannot ask which version they serve: a second version with a different figure would be given the first version's silently, and a copy kept beside the profile is a second home for one figure (the principal, `OI-HWPROF-01`: "the entire set of constants for a particular hardware version"). (b) A helmet runs only with both (`np_layout_admit`, `np_chan_decl_admit`), so a version with one and not the other can be compiled for and never loaded, or the reverse | Rev 61, `OI-HWPROF-01` (3); `SWR-HV-08`; the principal, 2026-11-02 (one socket map per version) | Analysis (CI gate: `bun scripts/sync-constants.ts --self-test`) |
| **`REQ-NPPS-47`** | **The compiler writes each enumerated parameter value as the helmet reads it, and refuses a `vns_hrv` protocol it cannot name.** (a) `hrv_protocol` is written as the HRV library's `np_hrv_protocol_t`, which the hub hands to the library unchanged: `standalone` as `NP_HRV_PROTO_STANDALONE`, `tavns_sync` as `NP_HRV_PROTO_TAVNS_SYNC`, `eeg_biofeedback` as `NP_HRV_PROTO_EEG_DUAL` and `combined_pbm` as `NP_HRV_PROTO_PBM`; an absent value is `standalone`, the field's default. (b) Any other `hrv_protocol` is refused, with a message that names it, and is never written as `standalone`. (c) Every value the compiler writes into an enumerated parameter field is a named constant equal to the firmware's constant of the same name (`np_hub_config.h`, or `np_hrv_types.h` for the HRV protocols), checked mechanically on both sides | (a) Until Rev 75 the compiler wrote `combined_pbm` as 1, `tavns_sync` as 2 and `eeg_biofeedback` as 3, which the library runs as taVNS sync, EEG dual and PBM, so three of the four protocols reached the library as another one; each side was internally consistent and nothing compared them (`OI-CONV-10`). (b) An unknown name written as `standalone` is a protocol nobody authored, as the visual mode was (`REQ-NPPS-35` (b)). (c) A number agreed by inspection drifts silently; the side byte alone has three encodings on three modules | `NP-CONV-001` §6.1 and §8 (agreement by mechanical diff); `NP-FW-HUB-001` `REQ-FWHUB-08`; `NP-FW-HRV-001` §1; `CLAUDE.md` §3 (a stimulus is delivered as authored or refused) | Test: `common/npps-core/tests/enumerated_values.rs` ((a), (b)); analysis (CI gate: `bun scripts/check-hub-wire-format.ts`, section F, with `--self-test`) ((c)) |
| **`REQ-NPPS-48`** | **The helmet chooses the EEG mains notch, and the protocol's author chooses the reference.** (a) Every `eeg_neurofeedback` and `qeeg_21ch` block is compiled with the notch `NP_EEG_NOTCH_MAINS`, which asks the helmet to notch the mains it measures where it is used; no field sets the notch, and the compiler writes no fixed frequency. (b) `eeg_neurofeedback` `reference` is written as `NP_EEG_REF_LINKED_EAR` (`linked_ear`, and when absent) or `NP_EEG_REF_CSD` (`csd`); `qeeg_21ch` `reference` as `NP_QEEG_REF_LINKED_EAR` (`linked_ear`, and when absent), `NP_QEEG_REF_CZ` (`cz`) or `NP_QEEG_REF_AVERAGE` (`average`). (c) Any other reference is refused, with a message that names it, and is never written as linked ear | (a) Until Rev 76 the compiler wrote 60 Hz for every block, which leaves the 50 Hz line in the signal in the EU/EEA and the UK (`UC-270`); a fixed value in a protocol, or a setting in the app, is wrong once the helmet runs Autonomous somewhere else (`CLAUDE.md` §4.6). (b) The reference changes the signal fed back, so a block that cannot state it gets one nobody chose. (c) An unknown name written as linked ear is a protocol nobody authored, as the HRV protocol was (`REQ-NPPS-47` (b)) | The principal, 2026-12-09 (`OI-NPPS-EEG-01`); `CLAUDE.md` §1 (the EU/EEA and UK markets), §3 (a stimulus or measurement is delivered as authored or refused) and §4.6; `NP-FW-HUB-001` `OI-FWHUB-52` (the measurement) | Test: `common/npps-core/tests/eeg_notch_reference.rs` ((a), (b), (c)) |
| **`REQ-NPPS-49`** | **An enumerated field is run as authored or refused, never given a default.** (a) A field whose values are words (the `values` of `common/npps/fields.json`) takes one of those words or is refused when the text is parsed, with a message naming the value and the words it may be; a field left out takes its row's default. (b) The compiler refuses any other value that reaches it as JSON, with the same message. (c) The compiler writes each listed word as the helmet delivers it, or refuses it when the helmet cannot (BES `triangular`; `channels: custom` naming no headset electrode, or one the headset lacks); no word falls through to another. (d) An app's protocol model holds every word the core accepts, refuses one it has no value for, gives a default only to an absent field, and carries every field the protocol sets | A word nobody listed, given whatever the last branch wrote, runs a protocol nobody authored: until Rev 76 `channels: rear` read all eight electrodes, a TMS target the compiler did not know became `DLPFC_L`, and BES `triangular` ran as a sine. (d) A model that defaults or drops a field changes the protocol before the compiler can refuse it: the app model dropped `trigger: movement_cue`, which the hub cannot deliver, and the protocol ran continuously | The principal, 2026-12-09 ("the core refuses all"); `CLAUDE.md` §3 (a protocol outside what can be delivered is refused, never reshaped); `REQ-NPPS-47` (b) and `REQ-NPPS-48` (c), the same rule for one field each | Test: `common/npps-core/tests/enumerated_fields.rs` ((a), (b), (c)); `common/core/src/jvmTest/kotlin/life/neurone/core/protocol/NPPSEnumeratedFieldTests.kt` ((d)) |
| **`REQ-NPPS-50`** | **An 8-channel EEG electrode group reads the sites its name says, by the 10-20 region letters, and no others.** (a) `front` reads the frontopolar and frontal sites, Fp1 Fp2 F3 F4. (b) `central` reads the central sites, C3 C4. (c) No site is in both groups, and `all` reads all eight; P3 and P4 are read only by `all` or by `custom` naming them | A group that reads sites its name does not say feeds back a signal the author did not choose: until Rev 76 `central` read the frontal F3 and F4, and `front` left them out. Three definitions (the compiler, this reference, the first app model) disagreed, so the same protocol meant different electrodes depending on which one a reader trusted | The principal, 2026-12-09; the 10-20 region letters: H. H. Jasper, *Electroencephalogr. Clin. Neurophysiol.* 10 (1958) 371–375, and ACNS Guideline 2, *J. Clin. Neurophysiol.* 33 (2016) 308–311; `CLAUDE.md` §3 (a protocol is delivered as authored) | Test: `common/npps-core/tests/eeg_channel_groups.rs` ((a), (b), (c)) |
| **`REQ-NPPS-60`** | **The compiler refuses a cervical VNS frequency below the 1 Hz floor, by name.** A `cervical_vns` block whose `frequency_hz` is below `CERVICAL_VNS_MIN_HZ` is refused before signing, with a message naming the block, the field, the value and the minimum; it is never raised to the floor. The validator's error for the same value (§4.14) is not relied on | A definition built in an editor never passes the validator, so a frequency below 1 Hz compiled (the encoder took 0 to 25 Hz), was signed, and was refused by the hub at upload (`np_cmd_limits_check`, `NP_CVNS_FREQ_HZ_MIN`; reason 40, `outside_limit`): the author learned of it only at the helmet | §4.14; `CERVICAL_VNS_MIN_HZ` (`common/npps/constants.json`; an economic bound, `NP-REG-CVNS-001` §3.2) and `NP_CVNS_FREQ_HZ_MIN` (`np_cvns_config.h`); `NP-FW-HUB-001` `REQ-FWHUB-78`; `REQ-NPPS-33` (refused, never reshaped); `OI-NPPS-CLAMP-01` (e) | Test: `common/npps-core/tests/cervical_vns_refusals.rs` |
| **`REQ-NPPS-61`** | **The compiler refuses, by name and before signing, a cervical VNS block the cervical library cannot represent.** A block's length is measured as the hub measures it at upload: each drive command's own duration, or, when it has none, the rest of the session from its start, in whole seconds rounded up. (a) A block no longer than the library's ramp-up plus ramp-down is refused; the bound is computed from the two ramps (`cervical_vns_ramps_s`), never written beside them. (b) A block longer than 65,535 s, the library's 16-bit length field, is refused. (c) The compiler's ramps, `CERVICAL_VNS_RAMP_UP_SECONDS` and `CERVICAL_VNS_RAMP_DOWN_SECONDS`, are the library's `NP_CVNS_RAMP_UP_S` and `NP_CVNS_RAMP_DOWN_S`, held equal by a gate. Each refusal names the block, its length and the bound; nothing is lengthened or cut to fit | The core signed a descriptor the hub then refused at upload with `NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT` (reason 41) or `NP_HUB_ERR_CVNS_BLOCK_TOO_LONG` (reason 42): a block of 15 s or less holds no time at the authored level once the library's 10 s ramp-up and 5 s ramp-down have run, and a longer block than 65,535 s cannot be written in the library's length field. The core named the hub's refusal only after the fact (`helmet_cause`) | §4.14; `NP-FW-HUB-001` `REQ-FWHUB-78` (k) (the principal, 2026-11-11: structural checks, not limits); `np_cmd_limits.h` (`np_cvns_block_status`, `np_cmd_authored_ms`); `np_cvns_types.h` (`duration_s`); `CLAUDE.md` §18 (a derived bound is computed from its foundational value); `OI-NPPS-CLAMP-01` (h) | Test: `common/npps-core/tests/cervical_vns_refusals.rs` ((a), (b), (c)); (c) is also gated by `scripts/check-hub-wire-format.ts` (check E) |
| **`REQ-NPPS-62`** | **A `max_session_duration` limit is compared with the run time of the whole session.** The run time is the length the descriptor will carry: a `duration` protocol's stated length, or the end of an `interval_count` protocol's last command, computed from the same windows the compiler builds its commands from. A session longer than the limit is an error for each enabled block of the modality the limit names, attributed to the level the limit came from; exactly at the limit is inside. A session with no finite length is not checked here, because the compiler refuses it | The limit was compared with one on-interval, so a continuous block was never checked and a block of short bursts passed in a session of any length: an owner who set a session-length limit was not protected by it (`OI-HLIM-16`) | §7 (`max_session_duration`, seconds, per modality); `docs/reference/health-limits.md` §2 finding 3 | Test: `common/npps-core/tests/validate_union.rs` |
| **`REQ-NPPS-63`** | **A per-day or per-week field of a limits set is checked against the person's session history.** `max_sessions_per_day` (`bes_tacs`, `tdcs`), `max_daily_dose` (`pbm_transcranial`), `max_pulses_per_day` and `max_sessions_per_week` (`tms`) are counted in the app from the person's session history (UHDR, `CLAUDE.md` §5.1), and a session that would take the count or total past a figure the resolved limits set states is an error attributed to that limit, as for every other limits field, and on a T1 helmet or from the consumer app no acknowledgement lets it run (`REQ-NPPS-64`). **Not built:** the day and week boundaries are not decided, and the validator parses the four fields and compares them with nothing | An owner who sets one of the four is not protected by it, and nothing says so: a second tDCS session in a day runs under a limits set that allows one a day | §7 (the four fields and their units; Rev 18: a ceiling dropped silently is no ceiling); `docs/reference/health-limits.md` §2 finding 3 and §8.1 Q3 (the principal, 2026-11-13: a per-day total is kept in the app from session history; it would be UHDR and would not hold in [Autonomous operation](GLOSSARY.md#autonomous)); `OI-HLIM-16`; `REQ-NPPS-64` (the principal, 2026-12-11: who may let a session go past one) | Untested: not built. The day and week boundaries are `OI-HLIM-16`'s open part |
| **`REQ-NPPS-64`** | **Only the clinician and researcher app may let a session go past a limit a limits set states, and only on a T2 helmet.** A session past any figure of the resolved limits set is an error attributed to that limit (§7). (a) On a T1 helmet, whichever app signs the protocol, no acknowledgement lets it run. (b) The consumer app offers no way past a limit, on any helmet. (c) The clinician and researcher app may let a session go past one on a T2 helmet; how it does, and who acknowledges, is not decided. **Not built as such:** the validator is told neither the helmet's tier nor which app asks, and no app offers a way past a limit, so every limit the validator checks holds in every app on every helmet (the four fields of `REQ-NPPS-63` are not checked at all). No clinician and researcher app exists, and the tier gate is not in force until `OI-UPG-08`, so every helmet is T1 | A consumer runs a session past a limit an owner set, though a consumer must be assumed not to know enough of the safety risks to consent to the risk it carries (the principal, 2026-12-11) | The principal, 2026-12-11 (`OI-HLIM-16`: answers whether a limit should ask for an acknowledgement instead of refusing); §7 (Rev 18: a ceiling dropped silently is no ceiling); `NP-REG-UPG-001` §7 (`REQ-UPG-01`: a T1 unit unlocks no T2 feature; `REQ-UPG-02`: the tier is written once, at manufacture) | Untested: (a) and (b) hold only because nothing offers a way past a limit, not because anything checks the tier or the app; (c) is not built |
| **`REQ-NPPS-65`** | **A tES site label is one of the helmet's sites, or the protocol is refused by name.** A `tdcs` `electrode_pairs` label must name a site of the `TES_SITES` list of the hardware profile for the version compiled for, matched by any of the site's names whatever its case. A label no site has is refused by the compiler and the validator, before signing, with a message naming the pair, the label and the sites there are; it is never mapped to another site | The descriptor could carry three montages, so a pair at any other site was written as F3-F4 and signed: a person was stimulated at sites the protocol did not name, with nothing on any screen to say so (eleven of the fourteen shipped tDCS protocols) | §4.5; `TES_SITES` (`hardware/profiles/hw-v1.json`; the principal, 2026-12-11; `UC-395`); `NP-FW-HUB-001` `REQ-FWHUB-133`, `REQ-FWHUB-135`; `REQ-NPPS-33` (refused, never reshaped); CLAUDE.md §3; `OI-NPPS-CLAMP-01` (d), the principal, 2026-12-10 | Test: `common/npps-core/tests/tdcs_sites.rs` |
| **`REQ-NPPS-66`** | **A pair that names one site twice is refused.** A `tdcs` pair whose anode and cathode are one site, under one name or under two names of the site (T7 and T3), is refused by the compiler and the validator, before signing, by name | An anode and a cathode at one site are no current path: the hub would enable the channel for a stimulus no electrode path can carry, and the cross-check would read the open circuit as a fault nobody wrote | §4.5; `NP-FW-HUB-001` `REQ-FWHUB-136` (the hub refuses the same command); `TES_SITES` (one site, two names) | Test: `common/npps-core/tests/tdcs_sites.rs` |
| **`REQ-NPPS-67`** | **The compiler writes a pair as authored.** The first site of a `tdcs` pair is the anode and the second the cathode, written into the descriptor's `anode_site` and `cathode_site` as their codes in `TES_SITES`. The compiler never substitutes a site, reverses a pair or drops one, and the parser keeps each pair as written, without putting a default in place of a pair it cannot read | The order of a pair is the direction of the current. A montage whose anode was the second site of one of the old three pairs (clinical-35's F4 to F3) was delivered with the current reversed, and the parser put Fp1-Fp2 in place of a pair it could not read | §4.5; `NP-FW-HUB-001` `REQ-FWHUB-133`; `REQ-NPPS-33`; `OI-NPPS-CLAMP-01` (d) | Test: `common/npps-core/tests/tdcs_sites.rs` (each shipped protocol's pair), `common/npps-core/tests/refusals.rs` |
| **`REQ-NPPS-68`** | **A `tdcs` block names at least one pair and no more than the helmet drives.** A block with no pair, or with more pairs than `TDCS_DRIVEN_PAIRS` of the version compiled for (one on version 1), is refused by the compiler and the validator, before signing, by name. The language limit of three (`TDCS_MAX_ELECTRODE_PAIRS`) stands, and a block over it is refused as before | A block with no pair has no anode and no cathode to drive. A second or third pair was dropped without a word: the hub has one tDCS channel and a command names one anode and one cathode, and how further pairs would be delivered is in no hardware document | §4.5; `TDCS_DRIVEN_PAIRS` (`hardware/profiles/hw-v1.json`; the principal, 2026-12-11); `OI-NPPS-TES-01`; CLAUDE.md §3 (≤3 electrode pairs) | Test: `common/npps-core/tests/tdcs_sites.rs` |
| **`REQ-NPPS-69`** | **A `bes_tacs` block is written at F3 and F4, from the hardware profile.** The compiler writes the BES/tACS command's two sites as the codes of F3 and F4 in the version's `TES_SITES`, and refuses to compile for a version whose list lacks either | The language has no field to choose BES sites, and F3-F4 is the montage the compiler always wrote; a version without them would otherwise be handed a code it does not have, which its hub refuses at upload | §4.4; `NP-FW-HUB-001` `REQ-FWHUB-133`, `REQ-FWHUB-135`; `OI-NPPS-TES-03` (a site field), `UC-396` | Test: `common/npps-core/tests/tdcs_sites.rs` |
| **`REQ-NPPS-70`** | **An `rTMS` block whose pulses do not fit the time it runs is refused.** The validator gives an error, attributed to the hardware and naming the most pulses that fit, when an enabled `tms` block whose `tms_protocol` is `rTMS` (the default) states a `pulse_count` greater than its frequency, as the descriptor carries it (whole mHz), times the time the block runs: from its start to the session's end, or, with an interval cycle, the sum of its on-periods, each cut at the session's end, as the compiler places them. Exactly at the bound is inside it. A theta-burst block (`TBS`, `iTBS`) is not checked: how many pulses a burst holds and how bursts and trains are spaced is in no field (`OI-HLIM-18`). The compiler refuses such a block too, naming the same figures, because it is the last place before the descriptor is signed. In a composite each block is measured in the time the composite gives it, because a layer's length holds over its protocol's (`REQ-NPPS-71`), by both | A protocol whose pulses do not fit is offered as runnable and signed as authored, and cannot be delivered as authored: `clinical-15-tms-stroke-motor` stated 1,200 pulses at 1 Hz, which is 1,200 s of pulses, in a 900 s session, and nothing compared them | Arithmetic: at f Hz one pulse takes one period, 1/f s, so N pulses take N/f s, and grouping them into trains only adds pauses; `CLAUDE.md` §3 (a protocol outside what can be delivered is refused, never reshaped); `REQ-NPPS-22`; clinical-15: `OI-NPPS-TMS-01` | Test: `common/npps-core/tests/tms_pulses_fit.rs` (the validator and the compiler, which refuse none of the nine shipped TMS protocols); `common/npps-core/tests/tms_composite_cut.rs` (a composite) |
| **`REQ-NPPS-71`** | **In a composite the outer length holds, and a difference is a warning, never a refusal.** Precedence for length runs from the outside in: a composite's arrangement holds over its layers, a layer's length over its protocol's, and a protocol's over its blocks, each only over what it contains (§6, *Which length holds*). (a) A layer runs its protocol as if the protocol lasted the layer's length, its `duration` or, when it states none, the protocol's own: a block still running at the layer's end stops there, a block that would start after it does not run, and a block that runs until its session ends runs on to the layer's end. A protocol is never repeated. (b) Under `override`, a later layer stops an earlier layer's block of a modality type the later layer has at the later layer's start, and the block does not run when it would start at or after it. (c) The compiler returns a warning with the descriptor for each layer whose length is not its protocol's own (the protocol's `duration`, or, timed by `interval_count`, where its last block ends), and for each block a later layer takes over while the block would still be running. Each names both lengths or times and says which holds. The validator reports the same warnings, attributed to the hardware, from the same function, so the two cannot disagree. Equal lengths raise none. (d) Only the length changes: an `rTMS` block's pulses are measured in the time the composite gives it (`REQ-NPPS-70`), so a layer that cuts it short can leave too little time for them, and the composite is refused for that; and the validator checks a protocol that a longer layer runs for longer at the layer's length, against the limits and zones a session that long meets. (e) Once the app has sent a protocol it shows the compiler's warnings for it, in words, until the person dismisses them or sends another. They are that person's: it keeps them in memory only, and drops them when another profile is opened (`REQ-SW03-47`) or the [presence gate](GLOSSARY.md#presence-gate) locks (`REQ-PRES-01` (d)). It holds nothing back for them. Each binding ([JNI](GLOSSARY.md#jni), the C ABI, WebAssembly) returns the warnings from the call that returns the descriptor (`compile_report_json`), so an app that compiles a protocol to send it has them | Without (a) and (b) the length a block runs would be undefined wherever a composite reuses a protocol at another length. Without (c) a composite signs a block shorter or longer than its protocol states, or none of it, with more or less of its dose, and the author is not told: until 2026-12-13 a block was cut without a word. Refusing the difference instead, as the rulings of 2026-12-13 and of option A did, made a protocol reusable only at its own length. Without (d) an `rTMS` block cut short would be signed with pulses it cannot deliver, and a protocol run longer would be checked against limits for a session shorter than the one it runs. Without (e) the person who sends a composite is never told in words that a protocol in it runs shorter or longer than it states: the menu shows only a count | The principal, 2026-12-14, ruling `OI-NPPS-COMP-02`: "If a composite layer specifies a time that does not match the length of one or more of its components, it should generate a warning, not an error"; "the outermost composition layer has the highest precedence for length, with each layer taking precedence only over its (transitive closure of) contents"; "the .npps compiler should always generate a warning to remind the protocol writer that there is a length mismatch and what is taking precedence". It reverses the same day's "Accept option A for OI-NPPS-COMP-02" and the refusal ruled for `tms` on 2026-12-13 (`OI-NPPS-TMS-02`); `REQ-NPPS-70`. (e): the principal, 2026-12-14, on `OI-NPPS-COMP-03`: "Show at upload too" | Tests: `common/npps-core/tests/composite_length.rs` (every modality) and `common/npps-core/tests/tms_composite_cut.rs` (`tms`), each of the validator and the compiler. (e): `composite_length.rs` (the call), `common/npps-ffi/tests/ffi.rs` (the C ABI), `NppsBackendParityTests.kt` (JNI, WebAssembly, iOS), `HubDescriptorCompilerTests.kt` (the words), `UploadWarningsTest.kt` (the upload and the Session screen), `PresenceUnlockWiringTest.kt` (the lock) and `PerProfileWiringTest.kt` (a restore) |

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 34 | 2026-11-03 | NeurOne Software Engineering | **§6: what a composite compiles to, and its rules (principal direction, option A of `OI-NPPS-COMP-01`).** Layers are laid on one timeline and compiled to one descriptor; two layers driving one modality at once are refused except transcranial PBM on sockets they do not share; a layer may not outrun its protocol; `intensity_scale` is above 0 and at most 1. Two shipped composites are refused by the overlap rule until a decision. |
| 35 | 2026-11-09 | NeurOne Software Engineering | **§7 audio volume row: the 85 dB SPL ceiling replaces the provisional calibrated range.** |
| 36 | 2026-11-11 | NeurOne Firmware Engineering, NeurOne Software Engineering | **§4.1 duty_cycle row: the validator and the hub refuse above 25 % and the compiler clamps at 25 %, until OI-HEXTILE-31 (the hub clamped until 2026-11-11). No grammar, range or requirement changes. Shared core (#843): §14: new REQ-NPPS-33, the compiler refuses a value its descriptor field cannot carry as authored and never clamps, wraps, cuts or raises one, and refuses first everything the hub's load-time check refuses (REQ-FWHUB-78). §4.1, §4.2, §4.5, §4.7, §4.8, §4.10, §4.11: the rows for duty, frequency, ramp, beat, carrier, EMDR cadence and pulse count say what the descriptor carries and that the compiler refuses outside it. A CW block parses and is refused for its 100 % duty until OI-HEXTILE-31. New OI-NPPS-CLAMP-01 (in the open-items log) lists what is left: nine CW protocols, rounding to a step, an audio beat above 65.535 Hz, unknown strings encoded as a default. No grammar, range or limit value changes.** |
| 37 | 2026-11-13 | NeurOne Software Engineering | **§7a.1 added: version of the wavelength rules (ruled, Q1 to Q8, not built).** Identity (a hash of the resolved set), NeurOne-assigned `major.minor` releases with a register, the major/minor line, the 0.1 pm grid, the session-record stamp (UHDR), unknown or missing version (staged), owner configuration travelling with the warranty owner, and what NeurOne never receives. No grammar, descriptor byte or shipped file changes. |
| 38 | 2026-11-21 | NeurOne Software Engineering | **§9 TMS `pulse_count`: the descriptor field is 32 bits, so a pulse count up to 4294967295 compiles and a larger one is refused (`OI-UINT16-01`).** |
| 39 | 2026-11-21 | NeurOne Software Engineering | **§7a, §7a.1 and §11: the `version` field of the `wavelength_rules` block, and the build status.** The field is optional, `major.minor`, and only a `level: global` block states one; the shipped file states `"1.0"`. A malformed version, or one on an owner's set, is a parse error. The canonical form on a 0.1 pm grid, the hash, the 39-byte stamp, the register reader and the major/minor floor are in `common/npps-core`; the register is `common/npps/wavelength-rules-register.json`; the compiler writes the stamp into the descriptor; a gate holds the register append-only. |
| 40 | 2026-11-21 | NeurOne Software Engineering | **§4.7: the carrier_hz row states the 1000 Hz bound on the carrier and on the carrier plus the beat or pulse rate, and that the validator, the compiler and the hub refuse it; no grammar or range changes.** |
| 41 | 2026-11-16 | NeurOne Software Engineering | **The `used` field: carried in the full form of an export and not written in the share form (`NP-SW-001` `SWR-WO-07`).** |
| 42 | 2026-11-21 | NeurOne Firmware Engineering | **§4.1, §4.2, §4.6, §4.7, §4.10, §4.11, §4.12, §14 `REQ-NPPS-23`, `REQ-NPPS-33`: the PBM, audio-beat, TMS and clinical tACS frequency ranges `UC-082` listed are defaults and no longer enforced (the principal, 2026-11-20); the breathing range is 4.5–7.0 breaths/min with its source; the descriptor widths and the audio tone bound are what still refuse a value; a PBM frequency that is not whole hertz is refused, not rounded (`OI-NPPS-CLAMP-01` (b)).** |
| 43 | 2026-11-21 | NeurOne Firmware Engineering | **§4.1 frequency row, `REQ-NPPS-33`: a transcranial PBM frequency is 32-bit millihertz (0.75 Hz is 750 mHz); the whole-hertz refusal stays for the intranasal probe and the 1170 nm block; the editor step is 0.5.** |
| 44 | 2026-11-24 | NeurOne Software Engineering | **§ `audio_entrainment` fields: the `binaural_hz` row now allows 0 Hz (the principal, 2026-11-24, `OI-NPPS-AUDIO-01`); 0 Hz is a steady tone, not an error. The isochronic rate row is unchanged.** |
| 45 | 2026-11-24 | NeurOne Software Engineering | **§ `audio_entrainment` fields: the `isochronic_hz` row now states that 0 Hz is refused by the validator and the compiler (the principal, 2026-11-24, `OI-NPPS-AUDIO-01`). The `binaural_hz` row (0 Hz allowed) is unchanged.** |
| 46 | 2026-11-26 | NeurOne Software Engineering | **§1.6, §14: new `REQ-NPPS-34`, the predefined library loads whole or not at all.** "The whole tree loads before resolution" now says what a runtime does when a file does not load: it reports the load as failed, naming each file, offers nothing from that attempt, and starts again on the next attempt; it never reads the file as one that defines nothing, and it parses nothing before its parser is loaded. Found in the web app on 2026-11-25: in about one load in three `00-zones.npps` and `00-conditions.npps` were parsed before the WebAssembly core had loaded, the parse threw, the loader read the throw as an empty file, and the library was offered with every zone and condition unbound. The web loader (`app/web/src/lib/predefinedProtocols.ts`) now awaits the core, refuses a response that is not a success, fails the whole load on any file and caches nothing from it, and the protocol menu says the library did not load and offers to try again; `main.tsx` imports the app only after the core is loaded. Tested in `app/web/src/lib/predefinedProtocols.test.ts`. No grammar, range or limit changes. |
| 47 | 2026-11-29 | NeurOne Software Engineering | **Callout numbers corrected, no content change. Two callouts at the top of the document were both numbered Rev 38, and the Rev 38 row is a third change (TMS `pulse_count`). The `UC-082` defaults callout is Rev 42, matching its row; the `wavelength_rules` `version` callout is Rev 39, matching its row. Each keeps its own date.** |
| 48 | 2026-11-29 | NeurOne Software Engineering | **§14 REQ-NPPS-18: no shipped protocol drives the goggles photically (binocular or mode_f) at a whole-hertz frequency inside the zone the helmet refuses at upload (3 to 60 Hz, REQ-FWHUB-65 and -66). Hardware validation gives the zone as a warning (OI-NPPS-PHOTIC-01), so four predefined protocols and two composites were offered as runnable and refused whole by the helmet; tested in npps-predefined.test.ts. §3 and §12 `conditions`: the conditions under which the app may suggest a protocol, not a claim of effect (the principal, 2026-11-29).** |
| 49 | 2026-12-01 | NeurOne Software Engineering | **§14 REQ-NPPS-14 (g): a binocular or mode_f block whose whole-hertz frequency is inside the photic zone (1 to 60 Hz) is an error with source hardware while the hub ships detector evidence NONE, never a warning; emdr and retinal_pbm are not checked; the message names the range and what to do and no unlock; the compiler does not refuse it, the helmet does at upload (REQ-FWHUB-66). §7 and §12 block_high_risk_range: no effect while the hardware refuses the zone, kept for when a helmet may permit it. Tested in photic_zone.rs.** |
| 50 | 2026-12-01 | NeurOne Systems Engineering | **"Mode F" is renamed Invisible Retinal Light Therapy (IRLT) in the text; its identifiers and NPPS tokens follow (`mode_f` → `irlt`, `enable_mode_f` → `enable_irlt`, `NP_MODE_F_*` → `NP_IRLT_*`) (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 51 | 2026-12-02 | NeurOne Software Engineering | **§4.8, §14 (REQ-NPPS-35) and the glossary: `mode: irlt` and `enable_irlt: true` parse and are refused by the compiler until RISK-03 Q-13 clears IRLT; a missing or unknown visual mode is refused, not written as photic. The core used to send `irlt` as hub mode 3 (combined photic + EMDR), so `09-retinal-health` ran steady 660 and 808 nm at 50 % duty with the alternation outside the IRLT gate; §4.8's mapping, mode 2 with the flag, would be retinal PBM at 50 % duty while the hub compiles IRLT out. `09-retinal-health` is a stated refusal; OI-NPPS-IRLT-01 raised.** |
| 52 | 2026-12-01 | NeurOne Software Engineering | **§4.7 audio fields `shape` (required for an isochronic tone) and `shape_hash`; new §7b the `pulse_shape` block (duty, ramp in `ms` or `%` of the period, curve `raised_cosine` or `linear`, no defaults, a shape's identity is the hash of its figures) with the shipped library and the refusal; new `REQ-NPPS-36`. The compiler does not yet write the shape into the descriptor.** |
| 53 | 2026-12-03 | NeurOne Software Engineering | **REQ-NPPS-35 (c): the validator gives an IRLT block as a hardware error, so the protocol menu shows it red; §4.8 records OI-NPPS-IRLT-01 (1) decided (protocols may use any modality; one consent to treatment).** |
| 54 | 2026-12-03 | NeurOne Software Engineering | **§7b and `REQ-NPPS-36` (h): the compiler resolves a named shape (the caller's, then the shipped library), checks its pinned hash and that a millisecond ramp fits, and writes it into the audio command. The descriptor now carries the shape.** |
| 55 | 2026-12-04 | NeurOne Software Engineering | **§4.8: `09-retinal-health` stays in the predefined library while the compiler refuses IRLT; the validator gives it as an error, so the protocol menu shows it red and does not offer it (`REQ-NPPS-35` (c)). `OI-NPPS-IRLT-01` (3) decided (the user, 2026-12-04).** |
| 56 | 2026-12-04 | NeurOne Software Engineering | **§7b, §15: a pulse shape may carry `creator_key` and `signature`, and the core signs, verifies and import-checks them (`REQ-NPPS-37`); the library rules (used, delete check, pick check, draft errors, edit clone) and the waveform preview are core operations (`REQ-NPPS-38`).** |
| 57 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 58 | 2026-12-06 | NeurOne Software Engineering | **§15, `REQ-NPPS-38`: the verification column names the Kotlin edit tests (`NPShapeEditTests`) for (c) and (d).** |
| 59 | 2026-12-06 | NeurOne Software Engineering | **§15, `REQ-NPPS-42`: the core's `qrEncode` makes the QR code of a creator's key, and the shared UI draws the modules it is given. `REQ-NPPS-43`: the web app keeps a person's pulse shapes, creator key and trusted keys in memory, asks the core for every rule, and carries them in the sealed backup (never the owner's withdrawn list).** |
| 60 | 2026-12-06 | NeurOne Software Engineering | **§14 REQ-NPPS-18: the zone the helmet refuses at upload is stated as 1 to 60 Hz, not 3 to 60 (the lower edge moved from 3 Hz on 2026-11-29, OI-FWHUB-38). The requirement is unchanged: it names VISUAL_HIGH_RISK_MIN_HZ and _MAX_HZ, which already hold 1 and 60.** |
| 61 | 2026-12-06 | NeurOne Software Engineering | **§4.5, §12, REQ-NPPS-05: electrode_area_cm2 is withdrawn. The tDCS pad area is TES_PAD_AREA_CM2 in the hardware profile of the version the protocol is compiled for (25 cm² on version 1, the same figure BES/tACS is held to on the same A18 pad); a block that states it is a parse error, a definition that carries it is refused by the compiler and the validator, and a version with no profile is refused by the compiler and reported by the validator as one error naming the version. The Compose app validates for the connected helmet's version. The descriptor layout is unchanged; the area it carries moves from the 35 cm² the shipped protocols declared to 25 cm².** |
| 62 | 2026-12-06 | NeurOne Software Engineering | **§15, `REQ-NPPS-44`: the core's `qrDecode` reads a creator's key code from one camera picture, and a scan only fills the trusted-keys field (64 hexadecimal digits only; nothing is trusted by it).** |
| 63 | 2026-12-08 | NeurOne Software Engineering | **Revision notes: put in ascending order, oldest first, in one block (they ran newest first in several). No note's text changed and no design content changed.** |
| 64 | 2026-12-08 | NeurOne Software Engineering | **Revision notes: one per revision. Notes added for Rev 35, 37, 38, 40, 41, 43 to 49, 52 to 60, 62 and 63, each copying its history row's number, date and text; the letter note Rev B relabelled Rev 2 (NP-CONV-001 §4.1), as is the §4.1 mention "Zones are module sets (Rev B)". Rev 1 (first issue, 2026-05-17) has no row and gets no note. No design content changed.** |
| 65 | 2026-12-06 | NeurOne Software Engineering | **§14: `REQ-NPPS-34` and `REQ-NPPS-43` lose their only tests with the React app and are marked untested, gaps listed under `OI-UI-KMP-05`; `REQ-NPPS-33` test paths follow the compiler to `common/lib`.** |
| 66 | 2026-12-08 | NeurOne Software Engineering | **REQ-NPPS-14 (h): an emdr block whose alternation's flash rate across the field is in the photic zone (cadence 0.5 Hz or more) is a hardware error, with a message in all eleven locales; emdr_cadence is one full left-right cycle per period; the EMDR example runs at 0.4 Hz; block_high_risk_range covers the alternation once a helmet may permit the zone (the principal, NP-FW-HUB-001 OI-FWHUB-41). No grammar or wire change.** |
| 67 | 2026-12-07 | NeurOne Software Engineering | **Limits block fields, §12, §14 REQ-NPPS-14 (g) and REQ-NPPS-18: the photic zone is stated as 1 to 65 Hz (OI-FWHUB-40). The requirements are unchanged: they name VISUAL_HIGH_RISK_MIN_HZ and _MAX_HZ, which now hold 1 and 65.** |
| 68 | 2026-12-08 | NeurOne Software Engineering | **§15, `REQ-NPPS-44` (f), (g): a camera frame is brought down to at most 640 samples wide before the core reads it, and the Android scanner asks for the camera only when the person taps Scan, keeps no frame and releases the camera when the view leaves.** |
| 69 | 2026-12-08 | NeurOne Systems Engineering | **§4.15 and §12: the vibrotactile_40hz pad is described as a head-worn pad on the temporal wing, not a mastoid-placement LRA pad (OI-ACC-11, OI-ACC-13). No field, value or language rule changed.** |
| 70 | 2026-12-08 | NeurOne Software Engineering | **Revision notes added for Rev 65, 67 and 68, each copying its history row's number, date and text (they had a row and no note). No design content changed.** |
| 71 | 2026-12-08 | NeurOne Software Engineering | **§4.12, §15, REQ-NPPS-45, REQ-NPPS-46: the clinical tACS channel count is the hardware profile's CLINICAL_TACS_MAX_CHANNELS, refused per version by the compiler and the validator; CVNS_ELECTRODE_COUNT is a profile constant too; constants.json names a profile constant with fromProfile and no value, filled in by the generators only while every profile agrees; the versions with a profile must be those with a socket map. No figure, wire byte or descriptor changes.** |
| 72 | 2026-12-08 | NeurOne Software Engineering | **§15, `REQ-NPPS-44` (h): the desktop scanner opens the computer's camera only while the scan view is on screen, reads at most five frames a second as brightness through the core, keeps none, closes the camera when the view leaves and reports a missing or failing camera as unavailable.** |
| 73 | 2026-12-08 | NeurOne Software Engineering | **§15, `REQ-NPPS-44` (i): the iOS scanner asks for the camera when the view appears and never at launch, reports a refusal as such with nothing opened, copies only the brightness plane (at most five frames a second), keeps nothing and stops the camera when the view leaves.** |
| 74 | 2026-12-08 | NeurOne Software Engineering | **§4.8, §12, REQ-NPPS-35: the hub's visual modes are named, not numbered, and the notes say the hub refuses the combined photic and EMDR mode (NP-FW-HUB-001 REQ-FWHUB-78 (m), OI-FWHUB-46) rather than that it runs it. No language, compiler or validator change.** |
| 75 | 2026-12-09 | NeurOne Software Engineering | **§4.3, §4.6, §4.14, §7, §12, REQ-NPPS-47 (new): the compiler writes hrv_protocol as the HRV library's np_hrv_protocol_t and refuses an unknown value, which it used to write as standalone; until this revision combined_pbm, tavns_sync and eeg_biofeedback reached the library as taVNS sync, EEG dual and PBM. The fourth protocol is spelled combined_pbm, as every runtime spells it (§4.6, §7 and §12 said pbm_combined). §4.14 says no field chooses the cervical side and the compiler writes the right side (OI-CVNS-16); §4.3 says what the compiler writes for the EEG notch, reference and gain (OI-NPPS-EEG-01). The language is unchanged.** |
| 76 | 2026-12-09 | NeurOne Software Engineering | **§4, §4.3, §4.4, §4.9, §4.10, §4.12, §4.13, §12, REQ-NPPS-48, REQ-NPPS-49 and REQ-NPPS-50 (all new): every eeg_neurofeedback and qeeg_21ch block asks the helmet for the mains it measures (NP_EEG_NOTCH_MAINS), where the compiler wrote 60 Hz (OI-NPPS-EEG-01, closed; the principal, 2026-12-09). eeg_neurofeedback gains reference: linked_ear (the default) or csd. An unknown reference is refused on both blocks; qeeg_21ch wrote one as linked ear. A protocol that names no reference compiles as before, apart from the notch byte. Every enumerated field refuses a word it does not list, at parse and in the compiler, and is defaulted only when absent (REQ-NPPS-49; the principal, 2026-12-09). Five compiler catch-alls removed (EEG channels to all eight, TMS target to DLPFC_L, TMS protocol to rTMS, clinical tACS waveform to triangle, HD-tDCS montage to 4x1 ring); BES triangular, which ran as a sine, is refused; an absent clinical tACS waveform is the documented sine, not a triangle; channels: custom naming no headset electrode is refused; rear, which matched no electrode group, is refused. The EEG channels: groups follow the 10-20 region letters (REQ-NPPS-50; the principal, 2026-12-09): front is Fp1 Fp2 F3 F4 (was Fp1 Fp2 in the compiler) and central is C3 C4 (was F3 F4 C3 C4); the compiler, this reference and the first app model had disagreed, and none had a source. 08-adhd-focus, which uses front, now also reads F3 and F4.** |
| 77 | 2026-12-11 | NeurOne Software Engineering | **§4.14, §7, REQ-NPPS-60, REQ-NPPS-61, REQ-NPPS-62 and REQ-NPPS-63 (all new): a cervical VNS frequency below 1 Hz is refused by the compiler by name (OI-NPPS-CLAMP-01 (e)); a cervical block no longer than the library's ramp-up plus ramp-down (10 s and 5 s, CERVICAL_VNS_RAMP_UP_SECONDS and _DOWN_SECONDS, held equal to NP_CVNS_RAMP_UP_S and NP_CVNS_RAMP_DOWN_S) or longer than 65,535 s is refused by name before signing, measured as the hub measures it (OI-NPPS-CLAMP-01 (h), REQ-FWHUB-78 (k)); max_session_duration is compared with the run time of the whole session, where it was compared with one on-interval (OI-HLIM-16 (1)); max_sessions_per_day, max_daily_dose, max_pulses_per_day and max_sessions_per_week have a requirement row, not built (OI-HLIM-16 (3)); the §7 example, titled T1 Home Defaults, is retitled as an unsourced syntax illustration with no figure changed (OI-HLIM-16 (4), UC-172 retired). No grammar or wire format changes.** |
| 78 | 2026-12-11 | NeurOne Software Engineering | **§14: `REQ-NPPS-34` and `REQ-NPPS-43` are tested again, on the Compose apps (`OI-UI-KMP-05` (5)), except `REQ-NPPS-43` (c), which the browser app does not meet.** The shipped library now loads whole or fails: the Kotlin loader read a file the core could not parse as one that defines nothing and kept that library for the life of the app, so it now fails the load, names each file and why, offers none of the library, and the protocol menu says so and offers to try again. Two parts of `REQ-NPPS-43` were not met and are fixed: the browser wrote the warranty owner's records to `localStorage` in the clear (b), and the apps validated a protocol without the person's shapes (e). (c) is not met because no sealed backup in the browser carries the protocols, so each reload makes a new creator key; whether the browser's *Save my protocols* file is sealed and carries the shapes and keys is the principal's decision (`OI-UI-KMP-05` (3)). No grammar, range or limit changes. |
| 79 | 2026-12-11 | NeurOne Software Engineering | **§4.4, §4.5, §12, REQ-NPPS-65 to REQ-NPPS-69 (new): a tdcs pair is two labels of the helmet's tES sites (the 19 10-20 scalp positions, T3 to T6 accepted as older names; the principal, 2026-12-11), the first the anode, written as authored. A label no site has, one site twice, no pair, or more pairs than the helmet drives (one; the principal, 2026-12-11) is refused by name; a bes_tacs block is written at F3 and F4.** |
| 80 | 2026-12-12 | NeurOne Software Engineering | **§7, §14: only the clinician and researcher app may let a session go past a limit, and only on a T2 helmet; REQ-NPPS-63 amended, REQ-NPPS-64 new (the principal, 2026-12-11; OI-HLIM-16).** |
| 81 | 2026-12-12 | NeurOne Software Engineering | **§4, §4.10, §12: `intensity` is refused on a tms block, at the line written and with the block's fields (REQ-NPPS-24), where it was mapped to intensity_milliamps, a field tms does not have, so the value was dropped and the block ran at the default 110 % MT. §4.10 gives intensity_percent_mt as the compiler reads it and the descriptor carries it, and its pulse_count row no longer says the frequency travels in 16 bits (it travels in 32, OI-UINT16-01).** |
| 82 | 2026-12-13 | NeurOne Software Engineering | **§4.10, §14: REQ-NPPS-70 (new): the validator refuses an rTMS block whose pulse_count is more than its frequency times the time it runs (N pulses at f Hz take N/f s); theta burst is not checked (OI-HLIM-18). clinical-15 is refused; OI-NPPS-TMS-01 raised for Clinical.** |
| 83 | 2026-12-13 | NeurOne Software Engineering | **§4.5 and §12: the tDCS ramp_seconds row, the note under the tdcs example and the ramp keyword no longer call the 30 s minimum hardware-enforced; the validator, the compiler and the hub enforce it, and the safety MCU slope check of OI-SIMFW-27 Q6 B is not built (NP-DT-001 DI-SAFE-07). §4.5 names the DC ceiling the safety MCU enforces, 150 mC/cm² per session per electrode, where it named the retired 40 µC/cm² (OI-CHARGE-05).** |
| 84 | 2026-12-14 | NeurOne Software Engineering | **§4, §4.10, §4.15, §6, §12, the composite scale table, §14 REQ-NPPS-70 and REQ-NPPS-71 (new): intensity refused on vibrotactile_40hz (REQ-NPPS-24); an absent tms_protocol is rTMS in every byte (REQ-NPPS-49 (c)); the compiler refuses an rTMS block whose pulses do not fit, as the validator does (REQ-NPPS-70); a composite that would end a TMS block early is refused, naming both values (REQ-NPPS-71; the principal, 2026-12-13, closing OI-NPPS-TMS-02); OI-NPPS-COMP-02 raised.** |
| 85 | 2026-12-15 | NeurOne Software Engineering | **§4.10, §6, §12, §14 REQ-NPPS-70 and REQ-NPPS-71: §6 states which length holds (precedence runs from the outside in, each level over its contents only); a layer runs its protocol as if it lasted the layer's length, shorter or longer, and a later layer under override stops an earlier block of its type; each difference is a warning naming both and which holds, from the compiler and the validator alike (REQ-NPPS-71; the principal, 2026-12-14, closing OI-NPPS-COMP-02); a layer longer than its protocol is no longer refused; an rTMS block's pulses are measured in the time the composite gives it (REQ-NPPS-70).** |
| 86 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 87 | 2026-12-26 | NeurOne Software Engineering | **§6, §14 REQ-NPPS-71 (e): once the app has sent a protocol, the Session screen shows the compiler's warnings for it, until they are dismissed or another protocol is sent, and nothing waits for them; JNI, the C ABI and WebAssembly return the warnings from the call that returns the descriptor (the principal, 2026-12-14, closing OI-NPPS-COMP-03). No descriptor changes.** |
| 88 | 2026-12-26 | NeurOne Software Engineering | **§14, `REQ-NPPS-19`: a protocol whose sockets are only partly covered is not offered, and the refusal lists each socket that falls short and the modules that would fix it (the principal, 2026-12-21, on `OI-HWFIT-01` question (c)).** It read "partial coverage is eligible but degraded", which the hub's all-or-nothing socket command (`REQ-FWHUB-32`) and the menu (`SWR-TC-05`) contradicted. `REQ-FWHUB-32` is added to the row's sources. |
| 89 | 2026-12-26 | NeurOne Software Engineering | **§14, `REQ-NPPS-70`: clinical-15's session is 20 minutes, so none of the nine shipped TMS protocols is refused (the principal, 2026-12-26; `OI-NPPS-TMS-01`, closed).** The row said the protocol was refused and waived by name until Clinical decided between a longer session and fewer pulses. Clinical has not answered, and `UC-383` stays open for the pulse count. The rule is unchanged. |
| 90 | 2026-12-31 | NeurOne Software Engineering | **§4.11: a separate applicator delivers 1170 nm, not a socket module. The block keeps its name, fields and limits, and a T1 unit never enables it (`REQ-UPG-01`). No requirement, grammar rule or figure changed.** |
| 91 | 2026-12-30 | NeurOne Software Engineering | **§14, `REQ-NPPS-44`: new part (j), the browser's camera; (h) and (j) are one scanner in shared code, and the brightness, size and pace rules every host reads by are in the core.** |
