# Who must be paid, and why

**Status:** Working draft, 2026-12-26, purchases updated 2026-12-30. The 45 mm redesign changes no hours: Claude redraws the parts, and the checks are the same. Nothing has been ordered, hired or sent. Not a controlled document.

**Scope:** People and other outside costs for the demonstrator and two complete T1 (Home) helmets, added to the purchases in [BUDGET.md](BUDGET.md). The funding rounds are there, in section 1.

**This is prototype money only.** It says nothing about product cost or retail price. Those are in `NP-COST-001`, and nothing here changes them.

**Files:** [outside-costs.csv](outside-costs.csv) holds every line, with hours and rates apart. The script reads the purchases straight from `budget.csv`, so the two cannot drift apart. Change a line, then run `bun hardware/purchasing/outside-costs.ts`. `--check` fails if a table is out of date, or if a safety, legal or study hour differs between the two options.

## 1. Two ways to staff it

<!-- total:optionstages -->
| Stage | Claude does the most: low / likely / high | 80 % figure | Professionals check everything: low / likely / high | 80 % figure |
| --- | --- | --- | --- | --- |
| 1. Early tests | $15,000 / $47,000 / $165,000 | $78,000 | $16,000 / $52,000 / $182,000 | $85,000 |
| 2. Demonstrator, EEG only | $18,000 / $57,000 / $202,000 | $89,000 | $25,000 / $83,000 / $294,000 | $128,000 |
| 3A-3B. Helmet 1, on the bench | $48,000 / $167,000 / $678,000 | $277,000 | $72,000 / $268,000 / $1,040,000 | $430,000 |
| 3C. Helmet 1, built | $36,000 / $126,000 / $492,000 | $206,000 | $53,000 / $205,000 / $800,000 | $329,000 |
| 4. Helmet 2 | $13,000 / $38,000 / $135,000 | $62,000 | $15,000 / $47,000 / $169,000 | $74,000 |
| 5. Testing | $29,000 / $103,000 / $415,000 | $172,000 | $34,000 / $121,000 / $481,000 | $199,000 |
| **Total** | **$160,000 / $540,000 / $2,088,000** | **$870,000** | **$215,000 / $775,000 / $2,966,000** | **$1,230,000** |
<!-- /total -->

- **Claude does the most (recommended).** Claude drafts everything. You pay for checks at the points where a mistake is dangerous or expensive, and for work that needs hands or a signature.
- **Professionals check everything.** Engineers go through every sheet, layout and program, and do the final layouts. It costs more, and should waste fewer boards.
- **Safety is the same in both.** Every safety review, cut-off test, legal and study hour is equal.
- **Use the 80 % figure in public.** The sum of the likely figures is too low nine times in ten ([BUDGET.md](BUDGET.md) section 4).

**What the money buys, recommended option**

<!-- total:parts -->
| Part of the cost | Low | Likely | High | Share of likely |
| --- | --- | --- | --- | --- |
| Purchases, with duty and sales tax | $65,000 | $148,000 | $360,000 | 27 % |
| People, paid by the hour | $68,000 | $269,000 | $1,045,000 | 50 % |
| Other: insurance, ethics board, patent, standards, workspace, tax | $15,000 | $47,000 | $159,000 | 9 % |
| Contingency | $12,000 | $76,000 | $523,000 | 14 % |
| **Total** | $160,000 | $540,000 | $2,088,000 | 100 % |
<!-- /total -->

<!-- total:detail -->
| Step | Purchases | People | Other | Contingency | **Likely** | 80 % figure | Likely, all steps so far |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1A. Advice first | $0 | $13,200 | $12,500 | $3,900 | **$29,600** | $46,000 | $29,600 |
| 1B. Weight test | $300 | $800 | $0 | $100 | **$1,200** | $5,000 | $30,800 |
| 1C. LED lab result | $4,400 | $1,800 | $0 | $600 | **$6,700** | $12,000 | $37,500 |
| 1D. Three-socket test piece | $5,700 | $1,500 | $1,500 | $900 | **$9,600** | $19,000 | $47,100 |
| 2. EEG demonstrator | $12,500 | $35,100 | $2,100 | $7,500 | **$57,200** | $89,000 | $104,200 |
| 3A. Lit tiles on the bench | $20,300 | $36,300 | $4,400 | $9,100 | **$70,000** | $114,000 | $174,300 |
| 3B. Main boards on the bench | $13,000 | $64,400 | $3,700 | $16,200 | **$97,400** | $164,000 | $271,700 |
| 3C. Helmet 1 built | $52,700 | $51,300 | $1,400 | $21,100 | **$126,400** | $206,000 | $398,100 |
| 4. Helmet 2 built | $23,600 | $10,900 | $300 | $3,500 | **$38,300** | $62,000 | $436,400 |
| 5. Both helmets tested | $15,300 | $54,000 | $20,800 | $13,500 | **$103,500** | $172,000 | $539,900 |
| **Total** | **$147,700** | **$269,200** | **$46,700** | **$76,300** | **$539,900** | **$870,000** | **$539,900** |
<!-- /total -->

## 2. Who does what

**(a) Claude does it; nobody is paid**

<!-- total:claude -->
| Step | Work | Note |
| --- | --- | --- |
| 1A | Questions and background papers for counsel; plain-language summaries of the answers | Never a substitute for the advice |
| 1B | Weight-test plan, trial shell file with its notch, record sheets, analysis | - |
| 1C | Coupon board drawing, lab request, analysis of the lab's figures | - |
| 1D | Test-piece models and drawings, corrected order, tolerance sums, test forms | - |
| 2 | EEG board schematic and layout, net and case models, firmware, app screens, noise calculations | - |
| 3A | Tile, controller and test-fixture schematics and layouts, simulations, heat sums, bench instructions | - |
| 3B | Head, off-head, node and accessory schematics and first layouts, firmware port, fault tables, test scripts | - |
| 3C | Models and drawings of the shell, frame, goggles, cups, probe, clip and net; second-spin corrections; assembly steps | - |
| 4 | Corrected files from helmet 1; build and check lists | - |
| 5 | Test procedures, data analysis, draft safety file, draft study plan and consent form, draft reports | - |
| 5 | All buying lists, quote comparisons, project records and budget updates, in every stage | - |
<!-- /total -->

**(b) Claude drafts and a qualified person checks; (c) only a person can do it**

- **The last column is the reason for each line.** If you do not believe it, question the line.
- **The safety reviewer can be neither Claude nor anyone who designed the part.** You cannot check your own blind spots, and neither can Claude.

<!-- total:tasks -->
| Line | Class | Work | Who | Hours, Claude does the most: low / likely / high | Hours, professionals check everything | What fails without it |
| --- | --- | --- | --- | --- | --- | --- |
| 1A-1 | c | Opinion on the FDA status of each modality and of an EEG kit; what may be shown, claimed, surveyed or sold. *Same in both columns* | Lawyer or former FDA reviewer, device and advertising rules | 10 / 24 / 50 | 10 / 24 / 50 | A campaign, survey or wear test could itself break federal rules |
| 1B-1 | c | Consent, stopping rule, and whether ethics review is needed | Study and regulatory adviser | 2 / 4 / 10 | 2 / 4 / 10 | The test spreads to other people without the review it needs |
| 1B-2 | b | Look over the weight-test plan and shell. *Low risk: no power, no skin contact beyond foam* | Mechanical engineer, CAD | 0 / 0 / 2 | 2 / 4 / 8 | A cracked or badly balanced shell |
| 1C-1 | b | Check the coupon board and agree the test with the lab | Optical engineer | 4 / 10 / 24 | 8 / 16 / 32 | The $3,000 lab visit measures the wrong thing |
| 1C-2 | b | Copper and heat path of the coupon | Electrical engineer | 0 / 2 / 4 | 2 / 4 / 10 | LED temperature is wrong by an unknown amount |
| 1D-1 | b | Check the drawings can be made, before ordering | Mechanical engineer, CAD | 8 / 16 / 40 | 16 / 40 / 100 | Parts that do not fit, and a second order |
| 1D-2 | c | Help with force and heat tests | Bench technician | 0 / 0 / 16 | 0 / 8 / 30 | Wrong readings on the test that chooses the structure |
| 2-1 | b | EEG circuit, shield and grounding check, and reading the noise result | Analogue, EEG and radio-noise specialist | 20 / 44 / 90 | 36 / 80 / 160 | A trace that looks like brain signal but is mains noise or movement |
| 2-2 | b | Schematic and layout check before each of three spins | Electrical engineer | 8 / 20 / 48 | 20 / 50 / 120 | A wasted spin, about $1,000 and five weeks each time |
| 2-3 | b | Final layout by a specialist. *Left to Claude and the EEG specialist in the first column* | Board layout engineer | 0 / 0 / 0 | 16 / 36 / 80 | Extra noise from the layout |
| 2-4 | b | Help when firmware is stuck on real hardware | Embedded firmware engineer | 8 / 24 / 60 | 24 / 70 / 160 | Claude cannot hold a probe; a timing fault can stop work for weeks |
| 2-5 | c | Fine soldering, rework and fault finding | Bench technician | 12 / 36 / 90 | 20 / 60 / 140 | A dead board, or a good design thought bad |
| 2-6 | c | Safety check before anyone wears the electrodes: power source, leakage, single faults. *Same in both columns* | Independent safety reviewer | 10 / 20 / 44 | 10 / 20 / 44 | Electric shock through wet electrodes |
| 2-7 | c | Rules for recording and showing a person's brain signal | Study and regulatory adviser | 2 / 6 / 16 | 2 / 6 / 16 | Unlawful study, or private data shown |
| 2-8 | c | Outside review of our encryption before any person's brain signals are sent. *Same in both columns. The principal's condition of 2026-12-28 (`OI-SIMFW-84`). About 2,000 lines. Published reviews of this kind run one to three weeks* | Outside security reviewer (encryption) | 24 / 56 / 120 | 24 / 56 / 120 | Private brain signals open to others, through a flaw nobody outside has looked for |
| 3A-1 | c | Rule on the safety circuits before they are drawn as final. *Same in both columns* | Independent safety reviewer | 16 / 32 / 80 | 16 / 32 / 80 | Six serious faults found on paper (N1 to N6) go into copper |
| 3A-2 | c | Review the tile and controller as drawn; witness the light, heat and lift-off cut-offs. *Same in both columns* | Independent safety reviewer | 12 / 28 / 64 | 12 / 28 / 64 | A tile that burns, or stays lit when lifted |
| 3A-3 | b | Tile, controller and power schematics and layouts | Electrical engineer | 16 / 36 / 90 | 40 / 96 / 220 | 24 V faults, heat, wasted rigid-flex lots |
| 3A-4 | b | Rigid-flex and LED board layout | Board layout engineer | 8 / 20 / 50 | 36 / 80 / 170 | Boards that crack or cannot be made |
| 3A-5 | b | Light board, window and light measurement | Optical engineer | 8 / 20 / 48 | 16 / 34 / 80 | A wrong dose figure, on which the skin and eye limits rest |
| 3A-6 | b | Converter noise result, read with the EEG board running | Analogue, EEG and radio-noise specialist | 8 / 16 / 40 | 14 / 30 / 70 | A head board built round a converter that spoils the EEG |
| 3A-7 | b | Tile and controller code on real hardware | Embedded firmware engineer | 10 / 28 / 70 | 36 / 90 / 220 | Cut-offs that work in simulation only |
| 3A-8 | c | Fine soldering, fixtures, fault finding | Bench technician | 20 / 50 / 120 | 36 / 90 / 200 | Bad joints on parts that carry amps |
| 3A-9 | b | Heat fallback: fan path, front cover, larger caps. *Not needed after a clear go* | Mechanical engineer, CAD | 0 / 12 / 60 | 0 / 24 / 90 | A fan that does not reach the hot tiles, or a helmet that burns |
| 3A-10 | b | Heat fallback: check of fan noise in the EEG. *Not needed after a clear go* | Analogue, EEG and radio-noise specialist | 0 / 4 / 20 | 0 / 8 / 30 | The fan spoils the EEG |
| 3A-11 | c | Heat fallback: what happens when a fan stops. *Same in both columns* | Independent safety reviewer | 0 / 6 / 20 | 0 / 6 / 20 | A stopped fan overheats the skin |
| 3B-1 | c | Independent review of the drawn safety circuits and safety code, fault by fault. *Before any main board is ordered. Same in both columns* | Independent safety reviewer | 24 / 56 / 140 | 24 / 56 / 140 | A hidden fault that leaves stimulation on |
| 3B-2 | c | Witness every safety cut-off test. *Same in both columns* | Independent safety reviewer | 10 / 24 / 60 | 10 / 24 / 60 | Nobody but the makers says that it is safe |
| 3B-3 | b | Check eight schematics; help bring the boards up | Electrical engineer | 40 / 96 / 230 | 70 / 180 / 420 | Boards that never start, with no one able to say why |
| 3B-4 | b | Check and correct the head, off-head, node and accessory layouts | Board layout engineer | 24 / 60 / 140 | 80 / 180 / 380 | 264-ball processor and isolation gaps: the hardest layout, never built from here |
| 3B-5 | b | EEG, shield and ground on the main boards | Analogue, EEG and radio-noise specialist | 10 / 24 / 60 | 16 / 40 / 100 | EEG that works on the bench and not beside the processor |
| 3B-6 | b | Main and safety processor code on real boards | Embedded firmware engineer | 40 / 110 / 270 | 90 / 240 / 560 | No running system. The firmware is not yet ported (OI-FWHUB-55) |
| 3B-7 | b | Board outlines against the housings | Mechanical engineer, CAD | 4 / 8 / 20 | 16 / 40 / 90 | Boards that do not fit |
| 3B-8 | c | Fine soldering, X-ray follow-up, test set-ups, bench rows | Bench technician | 40 / 110 / 250 | 50 / 130 / 280 | Bad joints under a processor cannot be seen or fixed at home |
| 3C-1 | b | Shell, frame, goggles, cups, probe, clip: check that a shop can make them | Mechanical engineer, CAD | 30 / 76 / 190 | 80 / 200 / 480 | The $4,500 mould is made wrong. Goggles and fit parts have no design today |
| 3C-2 | b | Third-spin corrections, wiring and fault finding | Electrical engineer | 20 / 56 / 140 | 50 / 130 / 320 | Faults that show only when all parts run together |
| 3C-3 | b | Six more controller outlines and the final head board | Board layout engineer | 16 / 44 / 110 | 70 / 180 / 400 | Ten rigid-flex lots wasted at once |
| 3C-4 | b | All modes working together, off-head link | Embedded firmware engineer | 20 / 60 / 160 | 70 / 200 / 500 | Modes that work alone but not together |
| 3C-5 | b | EEG noise inside the real shield | Analogue, EEG and radio-noise specialist | 8 / 24 / 64 | 10 / 30 / 80 | The main claim of the product stays unproven |
| 3C-6 | b | Goggle and nasal light design | Optical engineer | 8 / 20 / 48 | 8 / 24 / 60 | Too much light into the eye |
| 3C-7 | c | Review of every change since stage 3B. *Same in both columns* | Independent safety reviewer | 16 / 40 / 100 | 16 / 40 / 100 | A late change undoes a checked cut-off |
| 3C-8 | c | Wiring and skilled assembly | Bench technician | 40 / 100 / 240 | 60 / 160 / 360 | Damage to the only helmet |
| 3C-9 | b | Heat fallback: build the chosen cooling into helmet 1. *Not needed after a clear go* | Mechanical engineer, CAD | 0 / 12 / 50 | 0 / 20 / 80 | Cooling that works on the bench and not on a head |
| 4-1 | c | Wiring and skilled assembly | Bench technician | 24 / 64 / 150 | 40 / 100 / 230 | A second helmet that differs from the first |
| 4-2 | b | Faults and small corrections | Electrical engineer | 4 / 12 / 32 | 10 / 28 / 70 | A fault repeated |
| 4-3 | b | Loading and setting up the code | Embedded firmware engineer | 2 / 8 / 24 | 6 / 20 / 50 | Two helmets that behave differently |
| 4-4 | b | Changes to made parts | Mechanical engineer, CAD | 2 / 8 / 24 | 8 / 24 / 60 | Misfits copied to the second helmet |
| 4-5 | c | Check that helmet 2 is the reviewed design; its cut-off tests. *Same in both columns* | Independent safety reviewer | 6 / 16 / 40 | 6 / 16 / 40 | An unchecked unit is treated as safe |
| 5-1 | c | Safety file, final tests, and agreement before anyone wears it powered. *Same in both columns. Both helmets* | Independent safety reviewer | 30 / 70 / 180 | 30 / 70 / 180 | Harm to a wearer |
| 5-2 | b | Noise and shielding tests | Analogue, EEG and radio-noise specialist | 14 / 36 / 90 | 20 / 50 / 120 | Lab days spent without a usable result |
| 5-3 | b | Lab days and electrical faults | Electrical engineer | 12 / 34 / 90 | 18 / 46 / 120 | Lab days lost to faults |
| 5-4 | b | Fixes found in test | Embedded firmware engineer | 16 / 50 / 140 | 30 / 80 / 200 | Known faults left in |
| 5-5 | b | Fixes to parts | Mechanical engineer, CAD | 4 / 10 / 30 | 8 / 20 / 60 | Known faults left in |
| 5-6 | b | Eye-safety test support | Optical engineer | 6 / 14 / 30 | 6 / 14 / 30 | The wrong setting is measured, and it is not the worst case |
| 5-7 | c | Remaining bench rows and faults put in on purpose, both helmets | Bench technician | 50 / 130 / 300 | 90 / 220 / 500 | No measured result behind any claim |
| 5-8 | c | Study plan, ethics application, consent and records. *Same in both columns* | Study and regulatory adviser | 20 / 50 / 120 | 20 / 50 / 120 | An unlawful wear study |
<!-- /total -->

## 3. Hours

<!-- total:hours -->
| Who | 1 | 2 | 3A-3B | 3C | 4 | 5 | Likely hours | Low to high | Likely cost | Hours if professionals check everything |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Lawyer or former FDA reviewer, device and advertising rules | 24 | 0 | 0 | 0 | 0 | 0 | 24 | 10 to 50 | $13,200 | 24 |
| Electrical engineer | 2 | 20 | 132 | 56 | 12 | 34 | 256 | 100 to 634 | $33,300 | 534 |
| Board layout engineer | 0 | 0 | 80 | 44 | 0 | 0 | 124 | 48 to 300 | $14,900 | 476 |
| Analogue, EEG and radio-noise specialist | 0 | 44 | 44 | 24 | 0 | 36 | 148 | 60 to 364 | $24,400 | 238 |
| Embedded firmware engineer | 0 | 24 | 138 | 60 | 8 | 50 | 280 | 96 to 724 | $39,200 | 700 |
| Mechanical engineer, CAD | 16 | 0 | 20 | 88 | 8 | 10 | 142 | 48 to 416 | $13,500 | 372 |
| Optical engineer | 10 | 0 | 20 | 20 | 0 | 14 | 64 | 26 to 150 | $9,600 | 88 |
| Independent safety reviewer | 0 | 20 | 146 | 40 | 16 | 70 | 292 | 124 to 728 | $65,700 | 292 |
| Outside security reviewer (encryption) | 0 | 56 | 0 | 0 | 0 | 0 | 56 | 24 to 120 | $14,000 | 56 |
| Bench technician | 0 | 36 | 160 | 100 | 64 | 130 | 490 | 186 to 1,166 | $29,400 | 768 |
| Study and regulatory adviser | 4 | 6 | 0 | 0 | 0 | 50 | 60 | 24 to 146 | $12,000 | 60 |
| **All paid hours** | **56** | **206** | **740** | **432** | **108** | **394** | **1,936** | **746 to 4,798** | **$269,200** | **3,608** |
<!-- /total -->

- **Every number of hours is judgement.** No engineer has seen the work or quoted.
- **One outside check:** in a [study of 35 device proposals](https://www.mddionline.com/contract-manufacturing/hours-budgets-paperwork-what-35-device-proposals-and-70-founder-calls-show), eight proposals to go from concept to a few working prototypes took 1,000 to 2,500 hours. About half of all the budgets were too small, some by 3 to 10 times.
- **The recommended option sits inside that range only because Claude drafts.** Nobody has tested that saving. The first two small boards, in round 1, will.

**Your own hours, not in any total**

<!-- total:yours -->
| Line | Step | Your work | Hours: low / likely / high | Skill or training assumed | Price if someone else does it, likely |
| --- | --- | --- | --- | --- | --- |
| Y1 | 1A | Choose advisers, answer their questions, decide what T1 is | 10 / 20 / 40 | None. Nobody can do this for you | Only you |
| Y2 | 1B | Buy parts, run the weight test on yourself, with a second adult beside you | 10 / 20 / 40 | None | $1,200 |
| Y3 | 1C | Orders and lab contact | 10 / 25 / 50 | None | $1,500 |
| Y4 | 1D | Assemble and measure the test piece | 40 / 90 / 180 | Caliper, force gauge, patience. A day of practice | $5,400 |
| Y5 | 2 | Course and practice: soldering, oscilloscope, static care, battery safety | 20 / 40 / 80 | Beginner to basic. The class is line C107 | Only you |
| Y6 | 2 | Buying and decisions | 20 / 40 / 80 | None | Only you |
| Y7 | 2 | Build, wire and run the EEG demonstrator, with written steps from Claude | 50 / 120 / 260 | Basic soldering, a computer command line, careful notes | $7,200 |
| Y8 | 3A | Tile bench tests in the closed box; laser safety glasses on | 40 / 110 / 240 | Basic soldering; training on invisible light | $6,600 |
| Y9 | 3A | Buying and decisions | 15 / 30 / 60 | None | Only you |
| Y10 | 3B | Simple bench rows and records | 60 / 150 / 320 | Oscilloscope; safe work at 24 V | $9,000 |
| Y11 | 3B | Buying, decisions, hiring | 20 / 40 / 90 | None | Only you |
| Y12 | 3C | Mechanical assembly and fitting | 80 / 200 / 420 | Small mechanical assembly; gluing composites with extraction | $12,000 |
| Y13 | 3C | Buying and decisions | 25 / 50 / 100 | None | Only you |
| Y14 | 4 | Mechanical assembly of the second helmet | 50 / 120 / 260 | As helmet 1 | $7,200 |
| Y15 | 4 | Buying and decisions | 10 / 20 / 40 | None | Only you |
| Y16 | 5 | Simple bench rows on two helmets | 80 / 200 / 420 | As stage 3B | $12,000 |
| Y17 | 5 | Volunteers, visits, records | 30 / 60 / 120 | Rules set by the ethics board | Only you |
| **Total** |  |  | **570 / 1,335 / 2,800** |  | **$62,100** |
<!-- /total -->

<!-- total:yourstages -->
|  | 1. Early tests | 2. Demonstrator, EEG only | 3A-3B. Helmet 1, on the bench | 3C. Helmet 1, built | 4. Helmet 2 | 5. Testing | Total |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Your hours, likely | 155 | 200 | 330 | 250 | 140 | 260 | 1,335 |
<!-- /total -->

- **That is most of a working year,** spread over about two and a half years. It takes the place of paid technicians.
- **If you cannot do the hands-on part,** the last column prices it. It then becomes part of the total (section 6).

## 4. Hourly rates

<!-- total:rates -->
| Who | Low | Likely | High | Basis |
| --- | --- | --- | --- | --- |
| Lawyer or former FDA reviewer, device and advertising rules | $375 | $550 | $850 | Search extract. Former FDA reviewers at $375 to $450; one New York firm at $450 to $850 |
| Electrical engineer | $75 | $130 | $200 | Search extract. Freelancers at $60 to $125 and $60 to $92, firms at $90 to $145 and $150 to $199. Likely is set high on purpose |
| Board layout engineer | $90 | $120 | $150 | Search extract. A US layout firm gives $90 to $150 for domestic layout |
| Analogue, EEG and radio-noise specialist | $100 | $165 | $250 | Search extract. Analogue chip designers at $70 to $250, one radio-noise engineer at $150, a 2019 survey of US consultants with a middle of $160 |
| Embedded firmware engineer | $90 | $140 | $200 | Search extract. US contractors at $90 to $130 and $100 to $180; board bring-up and safety-critical work to $170 or more; a 2020 survey averaged $104 |
| Mechanical engineer, CAD | $65 | $95 | $150 | Search extract. A 2026 guide gives $65 to $120, another up to $125. High is judged |
| Optical engineer | $75 | $150 | $200 | Search extract. Listings at $75, $90, $150 to $199 and $200 |
| Independent safety reviewer | $150 | $225 | $400 | Search extract. A 2026 guide gives $150 to $450 for device consultants, a 2020 survey $75 to $300, one IEC 60601 expert $160 |
| Outside security reviewer (encryption) | $150 | $250 | $400 | Search extract. No price for this kind of review was found. Senior security specialists at $150 to $300 an hour; freelance cryptographers averaged $79 in 2022; smart-contract audits at $300 to $600. Ask for quotes |
| Bench technician | $35 | $60 | $90 | Search extract. Seattle-area contract postings pay $28 to $55 an hour; one paid directly, or through an agency, costs more |
| Study and regulatory adviser | $150 | $200 | $400 | Search extract. Same guide as the safety reviewer |
<!-- /total -->

**Where the rates come from** (search extracts, 2026-12-26; no page could be opened)

| Who | Links |
|---|---|
| Lawyer, regulatory, safety | [Consultants by region](https://meddeviceguide.com/blog/medical-device-regulatory-consulting-hourly-rates-region-guide), [a New York device law firm](https://www.daeryunlaw.com/us/insights/biotech-fda-licensing-in-manhattan), [2020 survey](https://www.qualio.com/blog/medical-device-consultant-rates), [one IEC 60601 expert](https://www.kolabtree.com/find-an-expert/ali-h.55116) |
| Electrical, layout | [Freelancers](https://www.upwork.com/hire/pcb-designers/us/), [firms](https://www.cadcrowd.com/blog/how-much-does-it-cost-to-outsource-pcb-design-services-electronics-engineering-complete-prices-for-companies/), [layout firm](https://www.optimumdesign.com/blogs-and-articles/pcb-layout-price) |
| EEG and radio noise | [Analogue designers](https://anysilicon.com/hire-analog-mixed-signal-ic-designers/), [2019 consultants' survey](https://gen3eng.com/images/2019%20FeeSurvey.pdf) |
| Firmware | [2026 cost guide](https://www.rapidcircuitry.com/resources/embedded-firmware-development-cost-guide), [contractors](https://overturepartners.com/hire-embedded-software-engineers), [2020 survey](https://www.ganssle.com/salsurv2020.html) |
| Mechanical | [Guide](https://www.cadcrowd.com/blog/?p=50394), [another](https://fiverr.com/resources/guides/costs/mechanical-engineering-specialist) |
| Optical | [Firm](https://clutch.co/profile/optics-hire), [listing](https://www.elance.com/freelancers/~017d4beb24cdc5f8f9) |
| Technician | [Pay data](https://payscale.com/research/US/Job=Electronics_Technician/Hourly_Rate/cd13de20/Seattle-WA) |

## 5. Other costs

<!-- total:other -->
| Line | Step | Item | Low | Likely | High | Basis |
| --- | --- | --- | --- | --- | --- | --- |
| C105 | 1A | Patent advice and one provisional patent application | $2,000 | $4,500 | $10,000 | Search extract. Guides give $2,000 to $6,000 for a provisional; the advice on what is already public is judged. The one-year United States period may end about 2027-05-05 |
| C101 | 1A | Company set-up, confidentiality and contractor agreements | $300 | $2,500 | $8,000 | Judgement. Contractor papers must pass ownership of the work to you |
| C106 | 1A | Accountant, first year | $500 | $1,500 | $4,000 | Judgement. How to receive money, sales tax, and tax on it |
| C102 | 1A | Liability insurance, first year | $1,690 | $4,000 | $10,000 | Comparable. Low is The Hartford's figure for a general policy. One guide starts device makers at about $2,300. Neither covers a study |
| C103 | 1B | Ethics review of the weight test | $0 | $0 | $3,500 | Search extract. Only if the adviser says it is needed |
| C104 | 1B | Thanks to weight-test volunteers, only after an ethics answer | $0 | $0 | $500 | Judgement |
| C301 | 1D | Workspace: bench, storage, extraction, locked cupboard, fire safety | $300 | $1,500 | $12,000 | Judgement. Low and likely are a room at home. High is a small rented unit |
| C107 | 2 | Class in soldering and measurement | $0 | $300 | $1,000 | Judgement. For you |
| C401 | 2 | Standards documents | $250 | $1,200 | $5,000 | Search extract. See the table below |
| C501 | 2 | Sending boards between people; travel | $100 | $300 | $1,200 | Judgement |
| C502 | 3A | Liability insurance, second year | $1,690 | $4,000 | $10,000 | Comparable. As the first year |
| C402 | 3B | Paid design software | $0 | $300 | $6,000 | Judgement. The plan uses free tools. High is one year of paid board or mechanical software |
| C503 | 3B | Sending boards between people; travel | $100 | $500 | $2,000 | Judgement |
| C603 | 3B | Accountant, second year | $500 | $1,500 | $4,000 | Judgement |
| C601 | 3C | Sending parts between people; travel | $100 | $600 | $2,500 | Judgement |
| C604 | 4 | Sending parts between people; travel | $50 | $200 | $800 | Judgement |
| C602 | 5 | Liability insurance, third year | $1,690 | $4,000 | $10,000 | Comparable. As the first year |
| C605 | 5 | Accountant, third year | $500 | $1,500 | $4,000 | Judgement |
| C701 | 5 | Ethics board: first review, changes, close-out | $3,100 | $4,500 | $8,000 | Search extract. $3,100 at one commercial board and $3,500 at two universities for a first review; close-out $500 at one. The rest is judged |
| C702 | 5 | Insurance for a small wear study | $2,000 | $6,000 | $20,000 | Judgement. No premium found, after a second search. Often paid in full at the start |
| C703 | 5 | Payments to 10 volunteers for two visits | $500 | $1,000 | $3,000 | Judgement |
| C704 | 5 | Doctor who oversees the study | $0 | $2,500 | $8,000 | Judgement |
| C705 | 5 | Travel to labs; sending units | $100 | $600 | $2,500 | Judgement |
| T1 | All | Washington sales tax on custom firmware | $0 | $3,680 | $13,610 | Search extract. Custom software became taxable on 2025-10-01. Whether device firmware counts, ask an accountant |
| T2 | All | The same on hired bench staff | $0 | $0 | $9,860 | Search extract. Temporary staffing is also taxable since then, if an agency supplies the person |
| **Total** |  |  | **$15,460** | **$46,680** | **$159,480** |  |
<!-- /total -->

**Claude's use is an open figure, and is not in the total.** The plan takes it as your existing subscription. I do not know what you pay. Third-party pages give about $20 to $200 a month for single plans, which I could not confirm; check [the price page](https://claude.com/pricing). Heavy work on several boards at once may need the largest plan.

**Basis and links** (search extracts). A star marks a figure whose search summary did not name its page; the link is the most likely one.

| Line | What was seen |
|---|---|
| Ethics board | One commercial board's [2025 schedule](https://research.rutgers.edu/system/files/2025-04/advarra-standard-irb-fee-schedule.pdf): $3,100 for a single-site first review with investigator |
| Need for ethics review | Even a low-risk device study needs an ethics board's approval and written consent ([summary](https://ssri.psu.edu/clinicalresearchguidebook/abbreviated-ide)). Whether a weight test counts is for the adviser |
| Liability insurance | [$1,687 a year](https://www.thehartford.com/business-insurance/clinical-trial-insurance) for a general policy; [from $2,298](https://meddeviceguide.com/blog/medical-device-product-liability-insurance-guide)* for small device makers. Studies need [separate cover](https://www.mddionline.com/business/avoiding-gaps-in-clinical-trials-liability-insurance) |
| Study insurance | No premium found. One guide says it is usually [paid in full at the start](https://johner-institute.com/index.php?id=255) |
| Provisional patent | [Lawyer's fee $2,000 to $5,000](https://ipboutiquelaw.com/cost-provisional-patent-application-2026-guide-dc-usa/)*, up to [$15,000](https://upcounsel.com/provisional-patent-cost)* |
| Sales tax on services | Custom software and temporary staffing are taxed in Washington since 2025-10-01 ([state page](https://dor.wa.gov/NewRetailServices)). No source seen says engineering services are. **Ask an accountant** |
| Workspace | Judgement. A county makerspace at $45 a month is in [BUDGET.md](BUDGET.md) section 5 |

**Standards.** Check with the safety reviewer which editions apply before buying. European editions from the Estonian standards body cost far less.

| Standard | About | Price seen |
|---|---|---|
| IEC 60601-1 with both amendments | Electrical safety of medical equipment | [1,960 Swiss francs](https://webstore.iec.ch/en/publication/67497), or [65.88 euros](https://evs.ee/en/evs-en-60601-1-2006-a1-a12-a2-2021-consolidated) as the European edition |
| IEC 62471 | Eye and skin safety of lamps and LEDs | [27.28 euros](https://www.evs.ee/en/evs-en-62471-2008) as the European edition |
| ISO 14971 | Risk management | [$285](https://www.intertekinform.com/en-us/standards/ansi-aami-iso-14971-2019-293_saig_aami_aami_2792028/) or [196 Swiss francs](https://www.iso.org/standard/72704.html) |
| IEC 60601-1-2, 60601-2-10, 60601-2-57, IEC 62304, IEC 62366-1 | Radio noise, nerve stimulators, light therapy, software, usability | No price looked up |

**Newer sources:** provisional patent at [$2,000 to $6,000](https://ocpatentlawyer.com/how-much-do-provisional-patent-applications-cost); first ethics review at [$3,500](https://irb.stanford.edu/for-researchers/for-medical-researchers/industry-fees-irb-review) at two universities ([the other](https://research.umn.edu/units/irb/about-us/irb-review-fees)); [state business tax](https://taxcloud.com/sales-tax-radar/washington-bo-tax-rate-increase-2027/) of 0.5 % from 2027.

**Not counted:** your living costs, loan interest, income tax, and a change to two bowls. A wide patent search for other people's patents is a later cost (section 7).

## 6. What moves the total most

<!-- total:levers -->
| If this happens | Change to the likely total | New likely total |
| --- | --- | --- |
| Every paid task takes its high hours | +$466,000 | $1,006,000 |
| Professionals must check everything | +$235,000 | $775,000 |
| Every hourly rate is at its high figure | +$183,000 | $723,000 |
| Every purchase is at its high price | +$248,000 | $787,000 |
| You can do none of the hands-on work, and a technician does it | +$72,000 | $612,000 |
| Every paid task takes its low hours | −$194,000 | $346,000 |
<!-- /total -->

**Three assumptions carry the plan**

1. **How many paid hours it takes.** It moves the total more than anything else.
2. **That Claude's drafts are good enough to check, not redo.** If engineers must start again, use the right-hand option.
3. **That you can do the hands-on work,** with practice.

**Ways to lower it safely**

- Hire one step at a time, with a cap on hours. Never sign for the whole project.
- Fix a price for the first small job, and use it to judge both the engineer and the drafts.
- Ask the electrical engineer to bring boards up in their own lab.
- **Never cut the safety review or a cut-off test.** The safety reviewer is the largest single line for that reason.

## 7. After the prototype

**None of this is in any total.** A size is given only where a source has one. A star marks a figure whose search summary did not name its page.

| Later cost | Size, where a source exists |
|---|---|
| Engineering from prototype to production | The study above: adds from a third to as many hours again |
| Electrical safety testing to IEC 60601-1 | $14,076 to $28,152, from [one lab's blog](https://www.jjrlab.com/news/Electrical-Safety-Test-IEC-60601.html) |
| Radio-noise testing to IEC 60601-1-2 | $9,384 to $18,768, same source |
| Radio approval (FCC) | From about [$1,900](https://markready.pages.dev/guides/fcc-certification-cost)* with an approved radio module; $10,000 to $20,000 for a custom radio |
| Full eye-safety report to IEC 62471 | No price found; by quote |
| Skin-contact material tests | No figure looked up |
| Moulds | See [BUDGET.md](BUDGET.md) section 9. Several are needed |
| Quality system and technical file | No figure |
| Approvals in the EU, UK and Canada | No figure; the route is open (`OI-REGSTRAT-02`) |
| FDA registration | [$8,465 a year](https://www.federalregister.gov/documents/2026/07/30/2026-15335/medical-device-user-fee-rates-for-fiscal-year-2027) for 2027. Whether T1 needs it is a regulatory question |
| FDA 510(k) fee, for Pro only | [$28,653, or $7,163](https://www.lexisnexis.com/community/life-sciences/b/blog/posts/mdufa-fy2027-medical-device-fees) for a small business, 2027 |
| Clinical studies, for Pro | [$300,000 to $1.5 million](https://meddeviceguide.com/blog/medical-device-clinical-trial-cost-budget-breakdown-2026-guide) for an early feasibility study |
| Full patents | [$10,000 to $20,000 or more](https://www.upcounsel.com/patent-lawyer-cost)* each |
| First production run, stock, packaging, sales insurance | Not covered here |

## 8. How firm this is

- **Purchases:** see [BUDGET.md](BUDGET.md) section 10. No quote yet.
- **People:** every rate now has a source; no hours do. **Two engineers' estimates would improve this more than every parts quote together.**
- **Other costs:** ethics, patent and standards have sources. Study insurance, workspace and accountant are judgement.
- **All web figures are search extracts.** Check each before relying on it.
