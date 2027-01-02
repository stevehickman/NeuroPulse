# Checklist: Hardware engineering

**Who:** the owner of the module designs (the tile types, their part numbers and what each one carries) and of the cervical
[VNS](../../GLOSSARY.md#vns) drive. No name is assigned in any file. What a request asks of the EE lead is on
[electrical-engineering.md](electrical-engineering.md).

**Made 2026-12-26**, after the snapshot of 2026-12-06 and its refresh of 2026-12-11, from the recipients each request names.
Not a [controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (2)

- [ ] **`OI-CVNS-16`**, which side of the neck a [cervical VNS](../../GLOSSARY.md#tcvns) block stimulates: [oi-cvns-16-cervical-side.md](../oi-cvns-16-cervical-side.md). *DRAFT, not sent; recommends Q2 A and Q3 A (GitHub #1599).* Added 2026-12-26, after the snapshot.
  - **Asked of you (the drive, with Firmware):** Q2 and what follows Q1: if a side is forbidden, what refuses it below the hub. The drive is one current source with a side selector or two independent sources, which is not decided (`OI-CVNSHW-02`); with a selector, a fault can send current to the forbidden side while the enable is correctly on.
  - **Lead:** Clinical, with Regulatory.
- [ ] **`OI-HWFIT-01`**, two-stage protocol vetting: [oi-hwfit-01-two-stage-vetting.md](../oi-hwfit-01-two-stage-vetting.md). *DRAFT, not sent; recommends option A.* Added 2026-12-10, after the snapshot. Moved here 2026-12-26 from the Electrical engineering list.
  - **Asked of you:** (a)(iii), one mapping from the wire's four tile types to part numbers and element sets, and confirm that a tile type always means one element set (option A assumes it); (e), which modules count as available (fitted now, recommended).
  - **Lead:** Software Engineering, with Safety on (f).

## Partly answered: what is left for you (1)

- [ ] **`OI-SVC-03`**, replacing the helmet's storage chip: [oi-svc-03-storage-chip-replacement.md](../oi-svc-03-storage-chip-replacement.md). *PARTLY ANSWERED 2026-12-20 by [the principal](../../GLOSSARY.md#the-principal): Q1 to Q3, as recommended; Q4 DRAFT, not sent (GitHub #1326).* Added 2027-01-01: it was on no list.
  - **Left for you:** Q4, whether the [eMMC](../../GLOSSARY.md#emmc) is soldered or socketed, and what is opened to reach it. It no longer decides whether a repair shop swaps the chip (Q1: the Depot only), only whether a shop ever could.
