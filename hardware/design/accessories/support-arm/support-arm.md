# Support arm: concept, parts and cost

**Status:** Concept, 2026-12-26; figures rerun 2026-12-29. Not a controlled document. **Nothing is to be built until there is demand** (the principal, 2026-12-26).

**Basis:** One-shell layout in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8, with 16 mm modules; hang point in [structure.json](../../structure/structure.json).

**Mass used: 2.15 kg with goggles and ear cups, 1.96 kg without.** The parts list of [structure.md](../../structure/structure.md) §8 gives 2.10 kg. [lighter-2.md](../../lighter-2/lighter-2.md) §2 found 59 g of small parts missing from it and 6 g listed twice. Mass and balance point come from [neck.json](../../module-shape/neck.json). The first version of this page used 2.34 kg, option R of [weight-report.md](../../checks/weight/weight-report.md).

**The conclusions have not changed.** The setting falls from 1.4 to 1.3 kg. One margin is thinner: what is left on the neck now balances 20 mm in front of the ear canals, the edge of the band in §6.

**Files:** [support-arm.ts](support-arm.ts) makes [support-arm.json](support-arm.json) and [support-arm.svg](support-arm.svg) from [bom.csv](bom.csv). `bun hardware/design/accessories/support-arm/support-arm.ts --check` repeats every figure and design check.

**Marks:** **(assumed)** has no source, and needs a row in the register of unjustified choices before a controlled document uses it. Everything else is calculated from the figures beside it. Nothing is measured.

![Side view, top view and coupler](support-arm.svg)

## 1. Results

| Question | Answer |
|---|---|
| Chosen concept | A pole clamped to the desk, with a counterweight sliding inside it. A cord runs over a swinging arm to the top of the helmet |
| Load on the neck | 0.85 kg, down from 2.15 kg, sitting still and upright |
| Cost of parts and assembly | **$176 to $391 at 100 units; $75 to $159 at 1,000**, plus $19,500 to $48,000 of tooling for 1,000 units. These are estimates, not quotes, and they leave out the items in §4 |
| How firm is the cost? | Weak. Four of 20 lines have any price behind them, seen only in search results |
| Mass | 4.4 kg with all weights, about 5.2 kg in its carton |
| What the helmet must reserve now | One hang point, already in the frame session's design. It is designed for the 168 N this arm needs (§6) |

## 2. Concepts compared

| | Gas-spring monitor arm | Floor stand | **Counterweight pole on the desk** | Chair-back mount | Ring under the rim, on the shoulders |
|---|---|---|---|---|---|
| Carries 1.2 to 1.8 kg | Few do. Listed minimum loads were 3.2 kg (Ergotron LX), 2 kg (three makes) and 1 kg (MSI) | Yes | Yes, in 0.1 kg steps | Yes | Yes |
| Even support | Changes with angle; stiff joints | As the pole | Constant, less about 8 % pulley friction (assumed) | As the pole | Uneven; lost when the head tilts |
| Head movement | Stiff to turn; the arm's own mass follows the head | Free | Free | Free; follows the chair | Turning and nodding are limited |
| User stands up | Lift runs out after 330 to 420 mm, with the arm over the head | Clear | Clear under 2.0 m | Pole must reach 1.1 m above the seat back | No issue |
| Stability | Good on a sound desk | Needs a 24 kg base of 350 mm radius | Good on a desk of 25 kg or more | Can tip a light chair; chairs differ too much | Good |
| Folds away | Folds flat to the desk | Poor | Two 635 mm pieces | Poor | Yes |
| Leaves the shell clear for cooling | Yes | Yes | Yes | Yes | No: closes the rim and the ear notch |
| Non-magnetic near the helmet | Steel joints about 0.2 m away | Yes | Yes: nearest metal is aluminium, over 0.5 m away | Yes | Possible |
| If it breaks | A released spring arm jumps up | Weight drops inside the pole | Weight drops inside the pole | As the pole | No change |
| Relative cost | **Lowest.** Complete arm listed at $49.99, plus the coupler | Highest | Middle | High | Low |

A bought spring tool balancer at the arm's tip was also considered: listed at about $19 to $38 for 1 to 2 kg. It is cheaper than the counterweight, but its pull rises as the cord comes out. When released it can throw the cord end upward: up to 2.7 J is stored over the parked travel, against 0.06 J in the cord end with the counterweight.

**The bought monitor arm is cheaper, and I still advise against it.** It sits over the user's head when they stand, it holds the helmet after its lift runs out, and only one model was seen that goes down to 1 kg. Reconsider it if cost decides, and try one before rejecting it for good.

## 3. The design

### Geometry

| Item | Value | Why |
|---|---|---|
| Arm height above the floor | 2,000 mm | Clears a tall man standing in the helmet (hang point at 1,917) by 23 mm beyond the coupler |
| Pole above a 730 mm desk | 1,270 mm, in two 635 mm lengths | Follows from the row above |
| Arm | 650 mm, free to turn | Pole stands 611 mm to one side of the user, not in front |
| Seated hang-point height served | 1,180 to 1,494 mm | Small woman slumped, to tall man on a high seat |
| Counterweight travel; length of weights in zinc | 464 mm; 443 mm | Both fit in the pole with 273 mm spare |
| Cord | 2 mm UHMWPE, about 1.5 m working length plus ends | Strong, non-magnetic and insulating |
| Desk edge | 10 to 60 mm thick, at least 1,250 mm wide | (assumed) |

Sitting heights of 803 to 977 mm come from a search extract of a university summary table marked as a draft, and which column was which sex was inferred. The seat height, slump and standing height are assumed. **Check them before fixing the pole length.**

**Do not use it on a raised standing desk.** The pole rises with the desk and can reach the ceiling. People over about 1.9 m must unclip before standing.

### Support and adjustment

The carrier weighs 1.2 kg and takes up to six 100 g weights. The setting is the helmet's mass × 0.6, to the nearest 100 g.

| Case | Helmet | Weights | Upward pull | Left on the neck |
|---|---|---|---|---|
| **With goggles and ear cups** | 2.15 kg | 1.3 kg | 12.8 N | **0.85 kg** |
| Goggles and cups taken off, weights not changed | 1.96 kg | 1.3 kg | 12.8 N | 0.66 kg |
| The same, weights changed | 1.96 kg | 1.2 kg | 11.8 N | 0.76 kg |
| Lightest estimate, lowest setting | 1.69 kg | 1.2 kg | 11.8 N | 0.49 kg |
| Bottom of the load range | 2.0 kg | 1.2 kg | 11.8 N | 0.80 kg |
| Top of the load range | 3.0 kg | 1.8 kg | 17.7 N | 1.20 kg |

No setting can lift the lightest expected helmet off the head.

### Force on the neck as the head moves

Figures are for 2.15 kg with 1.3 kg of weights.

| Movement | Without the arm | With the arm |
|---|---|---|
| Upright and still | 21.1 N | 8.3 N |
| Slow up or down, with pulley friction | 21.1 N | 7.3 to 9.4 N |
| Turning effect about the ear canals, upright | 0.23 N·m backward | 0.16 N·m forward |
| The same, nose 30° down | 0.64 N·m forward | 0.10 N·m backward |
| The same, nose 20° up | 0.80 N·m backward | 0.32 N·m forward |
| Head 100 mm sideways, arm not following | None | 1.6 to 2.5 N sideways |
| Head 200 mm sideways, arm not following | None | 3.1 to 5.0 N sideways |
| Extra force for a quick 1 m/s² bob | 2.2 N | 3.5 N |

- **The arm helps a still head most.** The head must move the counterweight as well, so quick movement feels heavier than without the arm.
- **The arm follows sideways movement across its length, not along it.** Along it, the cord just leans.

### Quick-connect, release, standing up and falling

1. Put the helmet on, then clip the coupler to the stud. To take it off, unclip first.
2. **The coupler opens at 35 N, within 28 to 42 N, in any direction** (assumed). It is also squeezed open with one hand. The lower limit stays above the heaviest setting with friction, 19 N.
3. **Standing up:** the support carries on for 150 mm, then a stop on the cord ends it. The cord goes slack and the whole helmet weight returns to the neck. Nothing pulls down.
4. **Falling or walking away:** the cord runs out to its end, then the coupler opens. Until it does, the fit parts may be pulled up by 21 N, or 25 N with the lightest helmet.
5. After release the cord end rises at most 210 mm, at no more than 2 m/s.

**No source was found for a safe pull on the neck. Safety must set the 35 N.** The same gap exists for the helmet's cable in [split-architecture.md](../../interfaces/split-architecture.md) §4.4.

A magnetic coupler is not allowed: a magnet would sit on the mu-metal and near the fluxgates. Bought lanyard clips scatter too widely, 3 to 11 lbf in one listing.

### Tip-over, clamp and strength

| Check | Result |
|---|---|
| Turning effect on the clamp, in use | 12.5 N·m; about 125 N at the jaws |
| Sideways pull at the coupler's upper limit, 42 N at full height | 53 N·m; about 533 N at the jaws |
| Does a 25 kg desk stay down at that pull? | Yes, by 1.3 times, if its weight acts 300 mm behind its front feet (assumed) |
| Lightest desk that holds | 19 kg on that assumption. Say 25 kg, and exclude glass, folding and wheeled desks |
| Sideways push at the pole's top that tips a 25 kg desk | About 56 N. **Someone leaning on the pole can do this** |
| Load test | 118 N at the arm's tip, four times a 3.0 kg helmet hanging freely |
| Stress at the load test | 125 MPa in the arm, 47 MPa in the pole; 6061-T6 yields at about 240 MPa (general knowledge) |
| Pole bend at 42 N | 15 mm at the top |

**The test standard was not opened.** The pull of 42 N comes from this design's coupler, and the factor of four is my choice. IEC 60601-1 covers instability in clause 9.4 and support systems in 9.8, by its contents list. Its test angles, forces and safety factors must be read before any build.

### Failures and pinch points

| Event | What happens |
|---|---|
| Cord or splice breaks | The weight drops inside the closed pole onto a buffer, up to about 12 J. The neck takes the full helmet, a step of 12.8 N. Nothing falls on the head but the cord |
| A spring fails | There is no spring |
| Coupler opens too easily | The same 12.8 N step |
| Coupler does not open | The neck is pulled. This is the worst case, and it is why each unit's release force is tested |
| Helmet dropped while clipped | It falls at about 4 m/s² until the cord ends, then the coupler opens and it falls freely. **The arm does not catch the helmet**, and must not be used to store it |
| Fingers | Pulleys are enclosed. The pole joint is closed by screws, not a sliding catch. Weights are changed at the pole's top with the cord parked |
| Pole collar slips | A second collar stops the arm from coming down onto the head |

### Cable, cooling and electrical

- **The helmet's cable stays on its clothing clip**, as [split-architecture.md](../../interfaces/split-architecture.md) §4.4 has it. It never goes on the support cord, so the arm cannot pull it or be held by it. The off-head unit's own charger cable may be tied to the pole.
- **The coupler covers about 5 cm² of the shell**, under 1 % of it, so cooling is unaffected.
- **The cord and coupler insulate.** The shell is bonded to an EEG electrode drive, and a metal link would connect it to the desk.
- **The arm has no electrical parts.** The only steel is the clamp screw, over 0.6 m from the helmet. Moving weights are brass or zinc. The effect on the fluxgates must still be measured.

## 4. Parts and cost

[bom.csv](bom.csv) lists 20 lines with quantity, material, mass, cost and evidence for each.

| US dollars, per unit | Low | High |
|---|---|---|
| 100 units, no moulds | 176 | 391 |
| 1,000 units, moulded parts | 75 | 159 |
| Tooling for 1,000 units, in total | 19,500 | 48,000 |
| 1,000 units with that tooling spread over them | 95 | 207 |

For 100 units only the test fixture is needed: $1,500 to $4,000 in total.

**How to read these figures**, in the way `NP-COST-001` states its own:

- **They are concept estimates, not quotations, and not a sum anyone has agreed to.** The high column is not an upper limit.
- **They leave out costs that nobody has worked out:** freight and duty, scrap, warranty, compliance testing, engineering time, translation of the instructions, and the helmet's own hang-point parts. The total cost is therefore very likely higher.
- **No multiplier from parts cost to full cost is applied.** `NP-COST-001` §2 A-3 finds no single rule, and none exists for an accessory.
- **No price or margin is given or implied**, and `NP-COST-001` is not changed. `OI-COST-10` still governs any price.

| Evidence | Lines | Share of the high figure at 100 |
|---|---|---|
| Page opened and read | None | 0 % |
| A related price seen in a search result, 2026-12-26, then judged | 1, 2, 9, 11 | 28 % |
| Judgement alone | 16 lines | 72 % |

The network refused every supplier page tried, so no supplier part is chosen. **Three quotes would firm this up most:** the clamp, the counterweight and the coupler.

## 5. Hazards, compliance and cleaning

### For Safety

| # | Hazard | Control proposed |
|---|---|---|
| 1 | The arm pulls the neck when the user stands, faints, falls or has a seizure | Coupler opens at 35 N in any direction; stop on the cord; every unit tested |
| 2 | Cord round the neck, above all a child's; slack cord near the neck when standing | Coupler; cord parked high; not for use or storage near children. **Needs its own assessment** |
| 3 | Desk or pole tips | Desk limits; coupler limits the cord's pull. Leaning on the pole is not controlled |
| 4 | Arm or pole falls on the head | Second collar; load test |
| 5 | Sudden return of the full weight | 12.8 N step, within what the unsupported helmet does all the time |
| 6 | Longer wear, because the helmet feels light | Session limits do not change |
| 7 | Wrong weights, so the fit loosens and electrodes or tiles lift | Pull never exceeds the lightest helmet; table of settings |
| 8 | Arm shakes the helmet and disturbs the EEG | Test |
| 9 | Users treat it as needed for a helmet that is too heavy | The 2.0 kg ceiling without support stays; the arm does not excuse a heavier helmet |
| 10 | The user is tied to a desk in an emergency | One-hand release |

I found no risk row or open item for helmet weight or for this accessory. None is raised here.

### To check before any build

| Topic | State |
|---|---|
| IEC 60601-1 clauses 9.4 and 9.8, and whether they apply to a wellness accessory | Not opened |
| Whether the arm is an accessory to the T2 medical device, or a separate general product | Not checked; Regulatory |
| Cord-strangulation rules, such as those for window blinds | Not checked; whether they apply is unknown |
| Furniture and monitor-mount strength and stability standards | Not checked |
| General product safety in the EU, UK and Canada; chemical limits; packaging rules | Not checked |
| Whether "seated and supported" becomes an instruction for use | Open question in the weight report §4 |

**Cleaning:** wipe the coupler, stud and arm with the agent the helmet uses, which no document has set yet. Acetal, anodised aluminium and UHMWPE must be tried against it. Replace a frayed cord. In a clinic, the coupler and lower cord are cleaned between people.

### Tests that would validate it

| # | Test | Passes if |
|---|---|---|
| 1 | Weighted trial shell on 6 to 10 seated volunteers for 30 minutes, with and without support. Agree consent and a stopping rule first | Neck ratings are better with support. **Do this before any design work** |
| 2 | Coupler opened 50 times on each of ten parts, straight and at 45° and 90°, new, worn and cleaned | Always 28 to 42 N |
| 3 | Pull in use, seated range, up and down | Within 10 % of the setting |
| 4 | Fall and stand-up with a dummy head and a force gauge | Never above the limit that Safety sets |
| 5 | Load test, 118 N; tip-over on the lightest allowed desk | No slip, damage or tipping |
| 6 | Cord cut at the heaviest setting | Weight stays in the pole |
| 7 | EEG and fluxgates with the arm on, off and swinging | No difference beyond noise |
| 8 | Life test of cord, pulleys and coupler | Number of cycles to be set |

## 6. What must be decided now, and what can wait

**Only the hang point must be kept.** The frame session already has one.

| Item | Reserve |
|---|---|
| Place | On the midline, 31 mm behind the ear canals and 170 mm above them, as [structure.json](../../structure/structure.json) has it. What is left on the neck acts 20 mm in front of the ear canals, **at the edge of the 20 mm band I chose.** With the older balance point in structure.json, 13 mm behind and not 11, it is 14 to 15 mm. A setting of 1.2 kg gives the same relief within 0.1 kg and more room |
| Load | **168 N, straight up and up to 45° off.** That is four times the coupler's 42 N. [structure.md](../../structure/structure.md) now designs for it, 45° included, with a solid carbon patch of 21 mm radius round the insert. Foam alone fails |
| Form | M4 thread, bonded insert with a 24 mm flange in the outer shell, titanium, no hole through the mu-metal |
| Clear space outside | 24 mm across and 60 mm high |
| When there is no arm | A flush plug, about 1 g |
| Cost of keeping it | About 3 g of insert |

If the insert does not earn its 3 g, keep only the solid patch in the shell and a drilling mark. The insert could then be fitted at a depot.

**Everything else can wait:** pole, weights, coupler, clamp, supplier, compliance route, price and name.

### What would trigger building it

| Signal | Suggested level (assumed) |
|---|---|
| Measured helmet mass with everything on | Above the 2.0 kg ceiling after the lighter parts are done |
| The two-bowl fallback is chosen, about 2.85 kg | At once: the weight report says every session would then need support |
| Trial wearers who stop early or report neck strain | More than 1 in 10 |
| Requests from owners or clinics | 25 firm requests, or one clinic order of 10 |
| T2 adds mass, such as a TMS coil on the head | Repeat this study first; the load range ends at 3.0 kg |

Test 1 comes first in every case. Building 10 trial units would come next, not tooling.

## 7. Sources

All were seen only as search results on 2026-12-26. Penn Tool, Tameson and a university copy of parts of IEC 60601-1 refused to open.

| Used for | Source |
|---|---|
| Monitor-arm loads and lift | [Ergotron LX drawing](https://media.ergotron.com/reserved/resources/dim-lxwt-orig.pdf); [MSI MAG MT101G](https://us.msi.com/Monitor-Accessory/MAG-MT101G); [Waveshare](https://www.waveshare.com/product/monitor-arm.htm); [BenQ](https://www.benq.eu/en-eu/desk-tech/monitorarm/bsh01.html); [Filex](https://issuu.com/studioline/docs/filex_galaxy_modular_system/s/20066267) |
| Monitor-arm price, $49.99 | [Best Buy](https://www.bestbuy.com/product/msi-mag-mt101g-single-monitor-arm-adjustable-desk-mount-vesa-compatible-17-32in-22-lbs-capacity-clamp-grommet-matte-black/J3P7TXHVL4) |
| Tall pole with clamp, $49.99 | [Mount-It MI-5751, Staples](https://www.staples.com/mount-it-full-motion-single-monitor-desk-mount-with-extra-tall-39-4-pole-up-to-35-monitors-black-mi-5751/product_24799093) |
| Tool balancers | [Mijin TW-2R, $37.95](https://www.penntoolco.com/mijin-system-tigon-retractor-spring-balancer-tb013-1-2-kg-capacity-1-5-m-stroke-tw-2r/); [Tameson](https://tameson.com/products/spring-balancer-1-2-kg-1p5-m-cable); $19.09 at Walmart |
| Aluminium tube; brass bar | [Zoro](https://www.zoro.com/allstar-performance-1500-x-0083-in-round-aluminum-tubing-natural-4-ft-all22085-4/i/G009079813/); [Speedy Metals](https://speedymetals.com/p-2135-1-18-rd-ca-360-brass.aspx) |
| Cord strength and price | [Flints](https://www.flints.co.uk/product/pg_dyneema%20d%20pro/ROP150502) |
| Lanyard release forces | [ID-enhancements](https://www.id-enhancements.com/red-3-8-breakaway-lanyard-with-nps-swivel-clip-2137-5006-100-lanyards/) |
| Sitting height | [NCSU summary tables](https://ergocenter.ncsu.edu/wp-content/uploads/sites/358/2026/02/01-Anthropometry-Summary-Tables.pdf) |
