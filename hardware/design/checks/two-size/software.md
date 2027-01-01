# Two helmet sizes: how the system knows the size, and what changes

2026-12-25. Notes, not a controlled document. Repository at commit `3c302b7dc`. It adds no requirement and no open item.

How to read the evidence marks: **[code]** I read it in code. **[doc]** I read it only in a document. **[ran]** I ran the shared core on a scratch copy
with a made-up second layout of 92 sockets (section 8). **[inferred]** is my conclusion from those.

"Layout number" below means what the repository calls the helmet hardware version: the number, 1 to 15, that says which socket layout a helmet has.

## 1. The answers in plain words

1. **"The hub must detect the helmet size to know which layout to use."** The need is right, and most of the mechanism exists. The hub is *told* its layout by a
   signed record, uses that layout's socket table, and refuses a protocol compiled for another one. **It does not sense anything.** The record sits on the hub board, and
   nothing in the shell says which size the shell is. A hub fitted to the wrong-size shell would run and light the wrong places. That is the real gap.
2. **".npps must state a helmet size."** Already met for named zones: each zone holds one socket list per layout number, and the protocol names only the zone. You ruled on 2026-10-13 that
   a protocol must not state it, and that still works for two sizes. **Four gaps remain:** sockets picked by a clinician carry no layout; the apps save a user's zone for layout 1
   only; a protocol cannot say "for the large size only"; and a dose that differs by size cannot be tied to its size.
3. **How to carry size:** keep one layout number as the only thing any program compares. Give each size its own number at each design revision, and write the size as a label in that number's
   profile file. Do not add a second size field that is compared separately.
4. **The apps are not ready.** They would compile layout 1's sockets and stamp them with the helmet's number. The core accepts that **[ran]**, and the hub has no way to see it. An app-side check hides this today.
5. **Size hints at a person's head.** By your own rule it stays out of the reports NeurOne receives until you rule on it. Leaving out a size field is not enough, because socket numbers above
   the small size's count give it away.

## 2. Question 1: how size should be carried

### 2.1 What exists

- The number is the upper half of one byte in a signed record in the safety processor's one-time memory: 1 to 15 (`NP-REG-UPG-001` §7.8 **[doc]**; `np_tier_identity.c:128` **[code]**).
- It selects the socket table and the hardware profile: `hardware/np_socket_map_v<N>.json`, `hardware/profiles/hw-v<N>.json` **[code]**.
- It must go up at each significant design change, including socket layout, heat and power (§7.8, "The increment rule" **[doc]**).
- No record has ever been written, and two bytes beside it are reserved and zero, so the format can still change at no field cost (§7.8, §7.9; `tier_record.rs` **[code]**).

### 2.2 The three options

| Option | For | Against |
|---|---|---|
| (a) Each size is a hardware version, nothing else | Nothing in the grammar, descriptor or hub changes | The number says nothing about size, so screens and staff cannot tell sizes apart. 15 values give about 7 revisions of two sizes |
| (b) A size field beside the version, both compared | Reads naturally | Two values to keep in step in the record, zones, descriptor, hub, apps and hash. Every comparison can be half done. Descriptor and zone grammar change |
| **(c) One layout number is compared; each number's profile says which size and revision it is** | As (a), and the size is readable. One comparison everywhere | The profile needs two new entries, and someone must keep the list of numbers |

**I recommend (c), with the number widened to a whole byte while no record exists.** The descriptor and the safety processor's report already use a whole byte
(`np_hub_types.h:265`, `np_spi_wire_types.h`, `np_safety_tier_report_t` **[code]**). Only the one-time record holds a half byte.

### 2.3 The change in each place

| Place | Change under (c) |
|---|---|
| One-time record | Version moves to one reserved byte; tier keeps its own. New record version and signing string. Firmware checker and `tier_record.rs` change together |
| Limit of 15 | `tier_record.rs:36`, `compiler.rs:153`, `np_safety_spi.c:227`, `np_protocol.c` (header check), `sync-socket-map.ts:1318`, `simulator/server/fw-bridge.js`, and `UC-080` |
| Profile file | Two label entries: size and revision. Read by screens and the factory step, never by an admission check |
| Socket map | One more file per size. One more line in `LAYOUT_FILES` (`library.rs:28`) |
| `.npps`, descriptor, hub admission | None |

### 2.4 The two worries in the brief

- **Running out of numbers:** real at 15, gone at 255. `UC-080` already says to widen before the first record is written **[doc]**.
- **"Latest first" being wrong if a number is a size:** it is not wrong. `variant_for` first keeps only variants for this helmet's number, then sorts by the *protocol's* release, not by the
  layout number (`library.rs:169-178` **[code]**, **[ran]** case K). A large helmet is never offered a small one's variant as "newer".

### 2.5 What else depends on size

| Item | Today | Needed |
|---|---|---|
| Emitter strength, pads, electrode sites | Per layout number in the profile **[code]** | A second profile |
| Power and heat budget | **One set for all helmets** (`np_pbm_model.json`, generated into the hub) **[code]** | One set per layout number, or a stated reason why one covers both |
| Tile calibration | Stored with the tile's own ID **[code]** | Nothing. Tiles can move between sizes |
| Coils for the magnetic field cancellation | I found no coil constants in the firmware | If coil size changes, its constants join the profile |
| EEG and electrode positions | Named by 10-20 site, per profile **[code]** | A check that each size really puts them there |

## 3. Question 2: must a protocol state a size?

**No for named zones. The assumption is already met there.** `NP-NPPS-REF-001` Rev 30 (line 103), §8 (line 1783 on) and the parser (`blocks.rs`, protocol field `hardware_version` is an error) agree **[doc] [code]**.

### 3.1 Already possible, with today's grammar

```
zone "Frontal Left" {
    hardware_version 1 { sockets: [1, 2, 4, 5, 6, 10, 11] }      # small, first revision
    hardware_version 2 { sockets: [1, 2, 3, 5, 6, 7, 12, 13] }   # large, first revision
}

protocol "Morning focus" {
    ...
    pbm_transcranial { zones: ["Frontal Left"] ... }             # says nothing about size
}
```

The numbers in list 2 are made up. On a two-layout test the same protocol gave sockets 1, 2, 3 on helmet 1 and 10, 11 on helmet 2, and was refused when the zone had no list for helmet 2 **[ran]** (B0, B, C).
Adding a size means one more list in each of the 15 shipped zones. No shipped protocol is edited, because none names a layout.

**One line fails today:** a socket number above 80 is a parse error even in the second list, because the limit is read from layout 1 only (`build.rs:182` **[code]**, **[ran]** E, F).

### 3.2 What is really missing

| Gap | Evidence | Preferred fix |
|---|---|---|
| **Clinician-picked sockets carry no layout.** The same numbers are accepted on either size | **[ran]** D and H: [5, 6] compiles for helmet 2 and is "supported" on both. One shipped protocol uses this (`clinical-09-pbm-stroke-rehab.npps`), and no screen passes the choice yet **[code]** | Store the layout number with the choice. Refuse it on any other layout, and ask the clinician to pick again |
| **User zones are saved for layout 1 only** | `NPPSParser.kt:278`, `NppsCoreMapping.kt:241` read and write one list **[code]**. A layout 2 list is dropped on load and lost on save **[inferred]** | The app model holds the whole map of lists |
| **"Only for this size" cannot be said directly** | It can be said by naming a zone that has only that size's list. A protocol with no zones runs on both | Enough for now. Use one-size zones |
| **A dose that differs by size cannot be tied to its size** | "Supported" depends only on zones and chosen sockets (`library.rs:182` **[code]**). Two variants with different doses, both naming "Frontal Left", are both offered on both sizes **[inferred]** | See 3.3 |

### 3.3 If dose must differ by size

First ask whether it does. Dose is set per tile and per unit area, so the same protocol gives the same commanded dose on either size **[inferred]**. The power study decides whether a larger zone needs more tile groups and so more time.
If it does differ:

- **With today's grammar:** give each variant its own zone, one with only a layout 1 list and one with only a layout 2 list. It works, but zone names multiply.
- **With changed grammar:** an optional field on the protocol, for example `only_for: [2]`. Absent means "wherever its zones exist". **This partly reverses your 2026-10-13 ruling**, so it needs your decision. I would not add it until a dose is shown to differ.

## 4. Question 3: how the hub can know, and what must happen when it is wrong

### 4.1 Candidates

| Method | Verdict |
|---|---|
| **Signed record on the hub board** | **Source of truth.** Built in code; no signing key, fixture or factory step exists (`OI-UPG-08`) |
| **An ID on the shell side** (straps on the shell's cluster boards or harness) | **Cross-check. Preferred, and not designed.** Use a code in which open, shorted or missing never reads as a valid size |
| **Number and addresses of cluster boards at start-up** | Weak second check. Useful only if the sizes differ in count, and a dead board looks like a different size |
| **Which sockets hold a tile** | Do not use. An empty socket is normal |
| **Board revision** | Cannot tell size if both sizes share one hub board |

### 4.2 Can a hub meet the wrong shell? Yes

- The hub board deliberately holds no socket count, and one board serves any shell (`NP-HW-HUB-001` §4.3, lines 431-450 **[doc]**). It has 20 cluster positions; the present shell uses 18. A larger size must fit in 20 or the board changes.
- The factory step compares the record with the **board's** revision (`NP-REG-UPG-001` §7.9 step 3 **[doc]**). With a shared board that check passes for either size **[inferred]**.
- Service can replace or move hubs (`service-network.md:10-36` **[doc]**), and nothing repeats the check there.
- Once paired wrongly, every check agrees: record, layout table, protocol. The hub would light valid addresses in the wrong places **[inferred]**. Per-tile limits (intensity, temperature) still hold, so the harm is the wrong site, not a stronger dose.

**Fix, in order of strength:** (1) shell ID read at every start-up and compared with the size of the hub's layout; disagreement or no answer refuses every session. (2) The factory signs only after reading the shell ID.
(3) Any hub swap repeats the comparison before release. (4) Different harness connectors per size, if the shell design allows, so the wrong pairing cannot be plugged in.

### 4.3 Wrong or unreadable identity

| Case | Today | With two sizes |
|---|---|---|
| Record missing or not verified | Reads as layout 1 and runs (`np_tier_identity.c:96` **[code]**) | Must refuse. The firmware **will not build** with a second layout while that default exists (`sync-socket-map.ts:1376` **[code]**) |
| Safety processor reports "0 = unknown" | The hub throws away the whole report, tier included (`np_safety_spi.c:227` **[code]**), and stays "not verified yet". The app would say to wait and try again, forever **[inferred]** | A separate "identity not valid" report and message |
| Protocol for another layout | Refused by app and hub (`np_session_runner.c:989` **[code]**) | Same |
| Shell and hub disagree | Not detected | Refuse |

**Who enforces it:** today only the hub's main processor does. The safety processor reads the number but never acts on it, so an identity failure does not hold back any T1 enable line **[code]**. I recommend that the safety processor
withhold every enable line when the identity does not verify. That adds protection and removes none. It cannot itself see the shell ID unless a line is routed to it, and its pin map is already in conflict (`OI-SWCI-58` **[doc]**).

**Order matters.** Every unit reads "not verified" until the signing step exists. Removing the default before then stops every unit, including bench units. So the factory signing step must come before the second size.

## 5. Question 4: every place that changes

Status is for **two layouts**: "Built" means it already handles a second one, given its data. "Partly" means it exists and needs changing. "Not built" means nothing does it.

<!-- places: begin -->

| # | Place | File or section | What changes | Status |
|---:|---|---|---|---|
| 1 | Zone lists per layout | `blocks.rs:411-530` | Nothing | Built |
| 2 | Protocol names no layout | `NP-NPPS-REF-001` Rev 30 | Nothing | Built |
| 3 | Refusal of a zone with no list | `api.rs:77-107` (`zonesByVersion`) | Nothing | Built |
| 4 | Layout number stamped and signed | `compiler.rs:557` | Nothing (limit if widened) | Built |
| 5 | Hub refuses another layout | `np_session_runner.c:989` | Nothing | Built |
| 6 | Hub socket table and binding | `np_layout_bind.c`, `np_socket_layouts.generated.c` | Second table, generated | Built |
| 7 | Hub refuses an address the helmet lacks | `np_session_runner.c:1034` | Nothing | Built |
| 8 | Hardware profile per layout | `hardware/profiles/`, `sync-constants.ts` | Second file | Built |
| 9 | Session record of layout and tiles | `np_session_fitting.c` | Nothing | Built |
| 10 | App reads the number from the helmet | `NeurOneGattManager.kt:766` | Nothing (default: row 15) | Built |
| 11 | Offering the right variant | `library.rs:169` | Nothing | Built |
| 12 | Tile calibration when tiles move | `np_module_map.c`, `NP-HW-HUB-001` §9.5 | Nothing | Built |
| 13 | Dose total per wavelength | `Map2DoseTotals.kt` | Nothing; it adds across helmets | Built |
| 14 | Signed identity record | `np_tier_identity.c`, `tier_record.rs` | Widen; no key exists | Partly |
| 15 | "Layout 1 if unknown" default | `np_spi_wire_types.h:742`; `NeurOneGattManager.kt:1136`; `NPProtocolValidator.kt:165` | Remove. The build checks firmware only, not the apps | Partly |
| 16 | Core accepts a flat zone list with any number | `api.rs:77-107` | Refuse it | Partly |
| 17 | Socket number limit | `build.rs:182`; `blocks.rs`; `compiler.rs`; `serialize.rs` | Limit per layout | Partly |
| 18 | Core's layout list | `library.rs:28` | One more line | Partly |
| 19 | App zone model | `NPProtocolModels.kt:723`; `NPPSParser.kt:278`; `NppsCoreMapping.kt:241` | Hold all lists | Partly |
| 20 | App's "supported layouts" and hash | `NPProtocolFamilies.kt:128,138,263,284` | Fixed at 1; use the real number | Partly |
| 21 | App compile for upload | `HubDescriptorCompiler.kt:124-174` | Pass lists by layout | Partly |
| 22 | TypeScript compile (tests, simulator) | `hubCompiler.ts:143-147` | Same | Partly |
| 23 | Clinician-picked sockets | `ProtocolUploader.kt:92`; `library.rs:182` | Store the layout with the choice | Partly |
| 24 | User zone save | `NPProtocolLibrary.kt:687` | Save for the chosen layout; keep the others | Partly |
| 25 | Zone editor and helmet picture | `ZoneEditorScreen.kt:186`; `HelmetView.kt:101`; `HelmetState.kt` | Draw the right size; say which | Partly |
| 26 | Comparison of two layouts | `library.rs:211` | Compare positions, not numbers | Partly |
| 27 | Mismatch dialog | `ProtocolLibraryDialogs.kt:114` | Name the sizes; draw both | Partly |
| 28 | Adding a variant to a family | `NPProtocolFamilies.kt:166`; `SWR-FM-06` | Check per release, not per family | Partly |
| 29 | Sharing a protocol | `SWR-WO-07` | Send all lists; warn if none fits the receiver | Partly |
| 30 | Saved tile map on the hub | `np_module_map.c:706` | Store the layout number, not only the count | Partly |
| 31 | Power and heat model | `np_pbm_model.json`; `np_pbm_power_gov.c` | Per layout | Partly |
| 32 | Shipped zones | `protocols/predefined/00-zones.npps` | Second list in 15 zones, authored and checked against anatomy | Partly |
| 33 | Lattice generator | `sync-socket-map.ts` | Builds and checks only layout 1 | Partly |
| 34 | Power, heat, cavity and pod checks | `check-pbm-power.ts:38`; `check-thermal-*.ts`; `check-cavity-q.ts`; `pod-pattern-coverage.ts` | Run for each size | Partly |
| 35 | Simulator | `safety.js:233`; `hub.js:35`; `fw-bridge.js`; `generate-simulator-data.ts:50` | A size choice; a second picture | Partly |
| 36 | Tests and stored expected results | `gen-npps-parse-golden.ts:94` | A real second-layout set | Partly |
| 37 | Screen text | `locales/*.json` | Size words in every language | Partly |
| 38 | Fleet report | `shdr_fleet_schema.sql:278,422` | Section 6 | Partly |
| 39 | Warranty registration | `warranty_registration_schema.sql:118` | Section 6 | Partly |
| 40 | Person's session history | `SessionHistoryStore.kt:60` | Holds only the protocol's name; add family and layout | Partly |
| 41 | One-size fit statements | `CLAUDE.md` §4.4; `np_dt_001.md:421`; others | Rewrite if two sizes are adopted | Partly |
| 42 | Shell-side size ID | none | Design it | Not built |
| 43 | Start-up check of shell against hub | none | Design it | Not built |
| 44 | Rule for an identity that does not verify | `NP-REG-UPG-001` §7.8 item 5 | Decide it | Not built |
| 45 | Safety processor acting on identity | none for T1 lines | Decide it | Not built |
| 46 | Socket-to-cluster table | `OI-HUB-C13`, blocked | One per size | Not built |
| 47 | Factory write-and-check step | `NP-REG-UPG-001` §7.9 | Check the shell, not only the board | Not built |
| 48 | Service hub-swap check | none | Add it | Not built |
| 49 | Making a variant for another size | `SWR-FM-07`; `library.rs:582` answers "not supported" | Build it | Not built |
| 50 | Recall check in the app | `REQ-WARR-10` | Match by size on the device | Not built |

<!-- places: end -->

**Count: 13 built, 28 partly built, 9 not built. 50 in all.** The count depends on how I split the work; the shape does not. The hub side is nearly ready, and the apps, checks and factory side are not.

New shared rules go in `common/npps-core`, where these rules already live, and the apps call them (`.claude/rules/20-shared-files.md`, `22-rust-first.md`).

## 6. Question 5: data and privacy

**Test:** does it say something about the person? (`CLAUDE.md` §5.1.) A size is a bought part, like a shoe size. But it is chosen to fit a head, and many helmets have one wearer. I cannot show that it says nothing
about a body, so by rule 1 it is UHDR until you rule otherwise. The warranty owner may not be the wearer, which weakens the link but does not remove it.

| Where | Today | Finding |
|---|---|---|
| Session file on the helmet | Holds the layout number; ruled UHDR (`data-architecture-detail.md:66` **[doc]**) | Correct for size too |
| Fleet report, model name and board revision | `device_model`, `hw_revision` (`shdr_fleet_schema.sql:278` **[code]**) | Must not contain the size, unless ruled |
| **Fleet report, one row per socket** | `socket_number` 1 to 128 (line 422 **[code]**) | **Leaks size with no size field.** A row for socket 85, or the number of rows, shows the large size. §5.1 rule 2 bars that pattern if size is UHDR |
| Warranty registration | `device_model` is required (`warranty_registration_schema.sql:118` **[code]**). One brief assumes it comes from the layout number (`oi-priv-104…md:57` **[doc]**) | Here size sits beside a name and address. It also gives the fleet and the registry one more value in common |
| Research extracts | I found no hardware or fitting element in `NP-FW-ANON-001` **[doc]** | Keep it that way. A rare size makes a small group smaller |
| Sales and spare parts | Not studied | NeurOne will know which size it shipped, whatever the reports say **[inferred]** |

**Code comment to correct if you rule for UHDR:** `np_spi_wire_types.h` calls the number "SHDR-safe" because it has "no user biology". That was written when one size existed.

**Options:** (A) rule that size is a fact about a purchased part and may be in SHDR. Simple for spares and fault prediction, but it lets NeurOne hold a body hint. (B) Keep it out: neutral model names, no layout number, socket rows
in a shape that is the same for both sizes, and recalls matched by the app on the device. **I prefer B until counsel answers.** Its cost is that failures cannot be compared by size, which matters because heat and strain will differ.

**For counsel:** whether a size linked to a registered owner is personal or health data in each launch market.

## 7. Question 6: a clinic with both sizes

- **Choosing the protocol:** works in design. The clinician picks a protocol by name, and the app compiles it for the helmet it is linked to or refuses. The number is read at each link and reset on disconnect **[code]**.
- **History across sizes:** the helmet's own file holds enough: layout number, tile per socket, dose per socket. **The app's history record does not.** It holds the protocol's name only (`SessionHistoryStore.kt:60` **[code]**).
- **Comparing dose by place:** socket 12 on one size is not socket 12 on the other. Compare by zone name, using each session's own layout. Nothing does this yet **[inferred]**.
- **The same protocol gets a different fingerprint on each size,** even one that uses no sockets at all, such as nerve stimulation only (**[ran]** case I). So "same protocol" must be judged by family, not by fingerprint.
- **Sharing breaks the family link:** a shared copy gets a new family ID on purpose (`SWR-WO-07` **[doc]**), so two clinics' copies do not join up. That protects privacy; I would keep it.
- **Wrong helmet for the head:** nothing notices a small head in a large helmet. Fit and contact checks have to catch that, not software identity.

## 8. What I ran

Scratch copy only; nothing in the repository changed. I gave the core an invented 92-socket layout 2, with every shared socket moved 15 mm. I did not run the existing test suite against it.

| Case | Result |
|---|---|
| A. Flat zone list [1, 2, 3], helmet 2 (what the apps send) | **Accepted. Stamped 2, with layout 1's sockets 1, 2, 3** |
| B0, B. Lists by layout, helmet 1 and helmet 2 | Correct: 1, 2, 3 and 10, 11 |
| C. No list for helmet 2 | Refused, with a clear message |
| D. Clinician's sockets 5, 6, helmet 2 | **Accepted, no question asked** |
| E, F. Socket 85 on the 92-socket layout | Refused as "valid ids are 1-80" |
| G. Compare layouts 1 and 2 | **"80 shared", though every one had moved 15 mm** |
| H. Supported layouts, clinician's sockets | Both |
| I. Protocol with no sockets | Different fingerprint on each layout |
| J. Make a variant for the other layout | "Not supported" |
| K. Offer variants on helmet 2 | Only layout 2's, newest release first |

## 9. Problems, with solutions in order of preference

| # | Problem | Solutions (first is preferred) |
|---:|---|---|
| 1 | **Apps compile layout 1's sockets under the helmet's own number** (rows 16, 19-23). Safe today only because the app's gate says zoned protocols support layout 1 alone, and no second layout exists. Fixing the gate alone would open the hole | Core refuses a flat list whenever a helmet number is given, and apps pass lists by layout, **in one change, before the gate is touched**. Or: keep the flat form, legal for layout 1 only |
| 2 | **Hub on the wrong-size shell is not noticed** | Shell ID checked at every start-up, at the factory and at service. Or: different connectors per size. Or: factory check alone, which misses service |
| 3 | **Clinician's sockets carry no layout** | Store it and refuse elsewhere. Or: map by position and ask the clinician to confirm |
| 4 | **User zones lose their second list** | Whole map in the app model, before any second layout ships |
| 5 | **Size leaks into fleet and warranty records** | Option B in section 6. Or: your ruling that it may be there |
| 6 | **Unverified identity after the default goes** | Safety processor withholds all lines and reports a distinct reason. Or: hub alone refuses |
| 7 | **No signing step exists, and two sizes depend on it** | Finish it first. There is no safe substitute |
| 8 | Only 15 numbers | Widen now. Or: keep 15 and accept about 7 revisions of each size |
| 9 | Layout comparison looks only at numbers, so it calls moved sockets "shared" | Compare positions with a stated tolerance. Or: do not number sockets alike across sizes. That uses up the 128 addresses: two sizes of 80 or more cannot both fit |
| 10 | One power and heat model for all | Per layout number. Or: the stricter of the two for both, with its basis written down |
| 11 | The hub's saved tile map checks only the socket count | Store the layout number; a mismatch discards the map and reads the tiles again |
| 12 | Dose that differs by size cannot be tied to size | One-size zones. Or: an optional protocol field (your ruling) |
| 13 | Every geometry check reads layout 1 | Loop over all layouts, and fail if a layout has no check |
| 14 | No tool makes a variant for the other size | For named zones none is needed. For the rest, build `SWR-FM-07`, with a person approving |

## 10. Decisions only the principal can make

1. One layout number with a size label (recommended), or a separate size field. And whether to widen the number now.
2. May NeurOne hold helmet size, in fleet reports and in the warranty register? With counsel.
3. Should the safety processor withhold every enable line when the identity does not verify, or when shell and hub disagree?
4. Does a protocol stay silent about size, as you ruled on 2026-10-13, even if a dose is shown to differ by size?
5. What happens to a unit whose record names the wrong size: scrap, or a hub moved to a matching shell? Who may swap hubs?
6. Does the one-size statement in `CLAUDE.md` §4.4 give way to two?

## 11. What I could not establish

- Whether the two sizes would share one hub board, or need more than its 20 cluster positions. Both change section 4.
- Whether any dose must differ by size. That is the power study's question.
- Whether a shell ID line can reach the safety processor. Its pins are unsettled and no cluster board design or firmware exists.
- Real socket counts and positions for either size. My second layout was invented, so my runs show behaviour, not placement.
- What the apps do on screen with a second layout. I read their code and did not run them.
- Whether research rules bar a hardware field by name. I found none, but searched by keyword.
