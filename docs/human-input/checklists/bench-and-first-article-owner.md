# Checklist: the bench and first-article test owner

**Who:** whoever owns bench and first-article test. Not yet named.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (3)

- [ ] **`OI-SIMFW-10`**, the bench apparatus: [oi-simfw-10-bench-apparatus.md](../oi-simfw-10-bench-apparatus.md). *DRAFT, ready to send.*
  - **Asked of you:** does a rig exist, is its hub the real RT1062, which [FAI](../../GLOSSARY.md#fai) items would be scripted, and is scripted-run evidence acceptable (`REQ-SIMFW-10`)?
- [ ] **`OI-SIMFW-24`**, the thermal divider on the bench: [oi-simfw-24-thermal-divider-bench.md](../oi-simfw-24-thermal-divider-bench.md). *DRAFT, not sent.*
  - **Asked of you (lead):** with EE and the [safety MCU](../../GLOSSARY.md#safety-mcu) owner, measure the [NTC](../../GLOSSARY.md#ntc) sense circuit and its counts at the re-arm and cutoff temperatures, open and shorted. The table was regenerated from the stated circuit on 2026-11-29 (it now cuts above a true 61.0 °C and re-arms at 55.0 °C); the bench settles whether the circuit as built is the stated one (§2 item 1). If it is, your counts at 55 and 62 °C become the table's acceptance check; if not, the table is regenerated from the measured circuit.
- [ ] **`OI-SIMFW-04`** (a), the twin's clock domains: [oi-simfw-04-clock-domains.md](../oi-simfw-04-clock-domains.md). *DRAFT, not sent.*
  - **Asked of you:** Q4, how wall time relates to virtual time for a bench run, and Q5, what a timing result may be evidence for.
  - **Lead:** [the principal](../../GLOSSARY.md#the-principal).

## Partly answered: what is left for you (1)

- [ ] **`OI-SIMFW-05`** (a), the twin's temporary file: [oi-simfw-05-temporary-file.md](../oi-simfw-05-temporary-file.md). *Q1 and Q2 answered 2026-11-11.*
  - **Left for you:** the open parts of Q3 (how the saved files' directory is picked and verified) and Q5 (what a saved file may be evidence for).
  - **Lead:** the principal.
