# Market Sizing — use cases, primary TAM and a speculative secondary TAM

**Status:** Reference analysis. Not a controlled document: no serial, no revision letter, and not in the DHF index (`docs/np_dhf_001.md`).

**First written:** 2026-12-04

**Scope:** United States only

**Owner of the figures:** the external sources listed at the end

> **Read this first.**
>
> 1. **This file sets no price.** Every pool below is stated **per $1,000 of device price**, so it can be read at
>    any price without one being published here. Retail is unlocked and no new price is set (`CLAUDE.md` §2.1,
>    `OI-COST-10`). To read a pool at a price, multiply by that price in thousands of dollars.
> 2. **A use case here is not a claim.** NeurOne Home is a general-wellness product, so its use cases are sleep,
>    stress and focus. Pain, depression, migraine, ADHD and cognitive impairment are clinical uses: they need
>    NeurOne Pro, FDA clearance and trial evidence (`docs/reference/regulatory-strategy.md`). Nothing in this
>    file may be quoted as evidence that NeurOne treats any of them.
> 3. **The combined protocol carries performance claims only.** No compound efficacy claim is substantiated
>    (`docs/np_bib_1064_001.md`, "NeurOne position"; `docs/reference/clinical.md`, "Critical gap"). That rule
>    names investor materials, and it binds every use of these figures.
> 4. **The secondary TAM is speculative.** It exists only if closed-loop stimulation proves restorative, and
>    nothing shows that today. It must always be presented as a condition, never as a claim.

---

## 1. Use cases

Each count is the survey's share of US adults multiplied by **267 million** (US resident population 18 and over,
Census Vintage 2024: 340.1 million total less 73.1 million under 18). Where a source gives a head count, the
head count is used.

| Use case | US adults | Measure and source | Product that could address it |
|---|---|---|---|
| Chronic pain | ~64.9M | 24.3% of adults had chronic pain in 2023; 8.5% (~22.7M) high-impact (CDC NCHS Data Brief 518) | Pro (clinical) |
| Depression | ~57.1M | 21.4% had symptoms of depression in 2022 (CDC NCHS); 21.0M had a major depressive episode in 2021 (NIMH) | Pro (clinical) |
| Anxiety and stress | ~48.6M | 18.2% had symptoms of anxiety in 2022 (CDC NCHS) | Home (stress, wellness) · Pro (anxiety) |
| Migraine | ~39M people | 11.7–14.7% prevalence (Headache, 2024 systematic review); ~39M is a secondary-source head count that includes children | Pro (clinical) |
| Sleep | ~38.7M | 14.5% had trouble falling asleep most days or every day in 2020 (CDC NCHS Data Brief 436). 12% report a chronic-insomnia diagnosis in a 2024 poll (AASM) | Home (sleep, wellness) |
| Focus and [ADHD](../GLOSSARY.md#adhd) | 15.5M | Adults with a current ADHD diagnosis, 2023 (CDC MMWR, October 2024) | Home (focus, wellness) · Pro (ADHD) |
| Mild cognitive impairment | 5–7M | [MCI](../GLOSSARY.md#mci) due to Alzheimer's disease, aged 65 and over (JPAD, 2024) | Pro, research |

**The groups overlap heavily** (pain, depression, anxiety and poor sleep co-occur), so the rows are not additive.
Two further Home markets are real and **not sized**: cognitive fitness and meditation buyers, and people who
want better sleep or focus without meeting any of the thresholds above.

## 2. Primary TAM: device sales

**Method.** Pool = people in a use case × device price, one unit per person (assumption **A-1**, below). Because
the groups overlap, the total is not the sum of the pools. **The floor is the largest single pool.**

| Use case | US pool per $1,000 of device price |
|---|---|
| Chronic pain | $64.9B |
| Depression | $57.1B |
| Anxiety and stress | $48.6B |
| Migraine | ~$39B |
| Sleep | $38.7B |
| Focus and ADHD | $15.5B |
| Mild cognitive impairment | $5–7B |

**Result.**

- **All use cases:** at least **$64.9B per $1,000 of device price** in the US (the chronic-pain pool). The true union
  is larger, by an amount the sources cannot settle.
- **Wellness use cases only** (what Home can address with no clearance): at least **$48.6B per $1,000 of device
  price** (the anxiety-and-stress pool, which is larger than sleep).

**Cross-check: what the world spends today** (2025 market-research estimates; firms define these markets
differently, so each is a range):

| Market, global | 2025 estimate |
|---|---|
| Neuromodulation devices (mostly implantable; pain is the largest application) | $6.4–7.1B |
| Sleep tech devices (mostly wearables) | $25.6–30.6B |
| [Transcranial magnetic stimulation](../GLOSSARY.md#tms) | ~$1.4B (broad scope); $0.23–0.33B (devices only) |
| [Neurofeedback](../GLOSSARY.md#neurofeedback) | $1.33B (2024) |
| Consumer [EEG](../GLOSSARY.md#eeg) headbands | $0.23–1.2B |
| [Photobiomodulation](../GLOSSARY.md#pbm) / photobiostimulation devices | $0.7–1.2B |

Today's spend is a small fraction of the pools above. That gap is what the primary [TAM](../GLOSSARY.md#tam) measures: the people
exist, and no single product reaches the range of their use cases.

**Limits of this section.**

- US only. EU-27 (~450M people) and the UK are not sized.
- Clinical revenue per patient will differ from a home-device price: one Pro unit in a clinic treats many patients.
- Prevalence definitions differ by source (symptoms in the last two weeks, a diagnosis, a past-year episode).
- The ~39M migraine head count rests on secondary sources. The 12% insomnia figure is a self-report poll.
- The market-research estimates in the cross-check vary by up to 5× between firms and were not checked against
  their methods.
- **No SAM or SOM is sized.** Both need a go-to-market model, which the repository does not have.

## 3. Secondary potential TAM (speculative): if the loop can help heal the brain

**The condition.** This TAM exists only if closed-loop, multi-modal stimulation proves **restorative**: that it
changes the course of a brain disorder rather than modulating symptoms during a session. **Nothing shows that
today.** If evidence came, the market would be measured against the cost of brain disease, not the price of a
device.

**The burden it would be measured against.**

| Measure | Figure | Source |
|---|---|---|
| Direct healthcare spending on brain disorders, worldwide | ~$1.7T a year (2019) | Lancet Public Health (2025), IHME |
| Share of the global disease burden from brain disorders | almost 20% (2021) | Global Burden of Disease, via IHME |
| US dementia care costs | $384B (2025), rising to nearly $1T by 2050 | Alzheimer's Association, 2025 Facts and Figures |
| Total economic cost of brain disorders, lost productivity included | ~$5T a year | World Economic Forum, citing McKinsey (not peer reviewed) |

**The arithmetic.** Value = the share of direct spending a restorative therapy displaces × $1.7T. Revenue = that
value × a capture share (assumption **A-2**, 20% here, for illustration only).

| Share of direct spending displaced | Value created per year | Revenue at 20% capture |
|---|---|---|
| 1% | $17B | $3.4B |
| 5% | $85B | $17B |
| 10% | $170B | $34B |

**Why this is speculative, stated wherever it is used.**

- The pivotal trial of 40 Hz light and sound in Alzheimer's disease (Cognito's HOPE) missed its primary endpoint
  (`docs/reference/clinical.md`).
- No randomised trial of a combined multi-modal protocol exists anywhere (`docs/reference/clinical.md`).
- Reaching this market would take [NeurOne Pro](../GLOSSARY.md#t2), clinical trials and clearance. **Home never makes this claim**, and the
  [FTC](../GLOSSARY.md#ftc) enforces against unsubstantiated health claims (`docs/reference/regulatory-strategy.md`).
- The displacement shares and the capture share are illustrations, not estimates.

## 4. Assumptions

Both have rows in `docs/status/unjustified-choices.md` (`CLAUDE.md` §19).

| ID | Assumption | Effect | Register row |
|---|---|---|---|
| **A-1** | One device per person in a use case | Sets every primary-TAM pool. Shared or clinic-owned devices lower it; replacement cycles raise it | UC-253 |
| **A-2** | 20% of created value captured as revenue in the secondary TAM | Scales the revenue column linearly | UC-254 |

## 5. Sources

**Use cases**
- [CDC NCHS Data Brief 518: Chronic Pain and High-impact Chronic Pain in U.S. Adults, 2023](https://www.cdc.gov/nchs/products/databriefs/db518.htm)
- [Symptoms of Anxiety and Depression Among Adults: United States, 2019 and 2022 (CDC NCHS)](https://pubmed.ncbi.nlm.nih.gov/39591466/)
- [NIMH: Major Depression](https://www.nimh.nih.gov/health/statistics/major-depression)
- [CDC MMWR 73(40): ADHD diagnosis and treatment in adults, 2023](https://www.cdc.gov/mmwr/volumes/73/wr/mm7340a1.htm)
- [CDC NCHS Data Brief 436: Sleep Difficulties in Adults, 2020](https://www.cdc.gov/nchs/products/databriefs/db436.htm)
- [AASM: 12% of Americans report a chronic insomnia diagnosis (2024 survey)](https://aasm.org/survey-shows-12-of-americans-have-been-diagnosed-with-chronic-insomnia/)
- [Prevalence and burden of migraine in the United States: a systematic review (Headache, 2024)](https://pubmed.ncbi.nlm.nih.gov/38700185/)
- [MCI due to Alzheimer's disease, US prevalence (JPAD, 2024)](https://link.springer.com/article/10.14283/jpad.2024.114)
- [US Census Bureau, Vintage 2024 population estimates by age](https://census.gov/newsroom/press-releases/2025/population-estimates-age-sex.html)

**Today's spend**
- [Fortune Business Insights: neurostimulation devices](https://www.fortunebusinessinsights.com/industry-reports/neurostimulation-devices-market-100561)
- [Mordor Intelligence: neuromodulation](https://www.mordorintelligence.com/industry-reports/neuromodulation-market)
- [MarketsandMarkets: neuromodulation](https://www.marketsandmarkets.com/Market-Reports/geography/neurostimulation-devices-market/us)
- [Global Market Insights: sleep tech devices](https://www.gminsights.com/industry-analysis/sleep-tech-devices-market)
- [Mordor Intelligence: transcranial magnetic stimulators](https://www.mordorintelligence.com/industry-reports/transcranial-magnetic-stimulator-market)
- [Fortune Business Insights: TMS devices](https://www.fortunebusinessinsights.com/transcranial-magnetic-stimulation-devices-market-119767)
- [Spherical Insights: neurofeedback](https://www.sphericalinsights.com/our-insights/neurofeedback-market)
- [Fact.MR: consumer EEG headbands](https://www.factmr.com/report/consumer-eeg-headbands-market)
- [MarketIntelo: EEG headbands](https://marketintelo.com/report/eeg-headband-market)
- [Trendx: photobiomodulation](https://trendxinsights.com/syndicated-market-research-reports/photobiomodulation-market/)
- [MarkWide Research: photobiostimulation devices](https://markwideresearch.com/global-photobiostimulation-devices-market)

**Disease burden**
- [IHME: direct health spending on brain disorders](https://www.healthdata.org/node/12420)
- [Alzheimer's Association: 2025 Alzheimer's Disease Facts and Figures, executive summary](https://www.alz.org/getmedia/c05f7ba4-9aea-4cb0-8898-5e8bff3f0930/executive-summary-2025-alzheimers-disease-facts-and-figures.pdf)
- [World Economic Forum: Brain gain, how improving brain health benefits the economy (2024)](https://www.weforum.org/stories/2024/09/brain-gain-how-improving-brain-health-benefits-the-economy/)

Every figure was read from the search summaries of these pages on 2026-12-04. None was checked against the full
publication, so each one is to be verified at its source before it is relied on externally.
