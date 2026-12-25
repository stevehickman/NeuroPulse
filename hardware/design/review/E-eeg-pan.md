# E: EEG electrodes, ADS1299 front end, posterior aggregation node (PAN)

WORKING DRAFT, raw notes in reading order. Source commit `b24d0dc0c`.

## RAW 1: NP-HW-EEGNET-001 (Rev 13, 2026-12-15, DRAFT), lines 1-815

- Status: specifies an off-lattice electrode net; demoted from recommendation to fallback (Rev 2 note). Net vs T1-B is the principal's decision, `OI-EEGNET-01`.
- §0, P-1/P-6 (principal, 2026-09-23): T1-B has two electrodes, `ELEC` (record + tES) and `ELEC_REC` (record only), one shared shield. Was one dual-rated Ag/AgCl contact (NP-FW-MMSOCK-001 §3.4).
- §0: from the tile, tACS only, from `ELEC`, where pod area fits 40 uC/cm2 per phase (>= ~8-10 Hz at 1 mA). T1 tDCS on pads outside the lattice (NP-FW-MMSOCK-001 §3.6.2).
- §0: 20th socket contact for `ELEC_REC`, both tiers (`REQ-UPG-03`); permanent once tooled (`OI-SHELL2-09(i)`). Open: pad position (HT-DRC-22), clamp force at 20 contacts (`OI-EEGNET-20`, `OI-SHELL2-03(b)`).
- §1.7.2-1.7.3: spring pins on socket, flat pads on module; 0.3-0.5 N each; 2.00 mm pitch; two staggered rows; longest row 10 pads = 18 mm in 20.0 mm; lateral +-0.4 mm; <=50 mOhm; >=500 cycles. Plate load 34.2-57.0 N (19) / 36.0-60.0 N (20) per 6-tile plate, contact force only. Make order proposal: AGND+shield, power, electrode last. Pogo noise not covered by <=50 mOhm (`OI-HEXTILE-11`). Array rotation tolerance ~2.5 deg today.
- §0 Rev 8: A1/A2 references ride 2 spare conductors in the auricular VNS clip 6-pin cable.
- §1.1: pods travel +-12 mm; heads 520-620 mm, mean radius 82.8-98.7 (15.9 mm delta): radial margin ~ -4 mm at smallest head, unresolved.
- §1.4: pod diameter not specified (`OI-HEXTILE-05`); candidates 11.4 / 19.0 / 26.6 / 34.2 mm with offset 14.5 / 10.7 / 6.9 / 3.1 mm and 84 / 72 / 54 / 30 emitters. §1.7.1 says ~44 for the third.
- §1.7.1, 1.9.1: four 11.4 mm pods at r 14.51 mm, not adopted. §1.8.3 T1-E tile proposal (`OI-EEGNET-21`).
- §1.1-1.5: tolerance +-10 mm is a design-target (§3.4). Size ~1.6 mm, size+shape ~3.4 mm, seating ~0.9 mm per 1 mm head displacement; no concentricity requirement (`OI-EEGNET-14`). Oz: socket 74 at 86.2 % of arc vs ~94 %, ~18 mm anterior. Fp1/Fp2 cannot each have a socket with centre electrodes. T2 tolerance unestablished (`OI-EEGNET-15`).
- §1.7.5: N4 muxes any socket `ELEC` onto 8 (T1) / 21 (T2) channels; 16-ch = 2x ADS1299 (`OI-EEGNET-19`). Up to 12 inputs per cluster (P-6; NP-DRV-SHELL-002 §3.5).
- §1.6: Oz gate needs contact impedance at a physical site (`OI-EEGNET-06`). §1.5: electrodes on L1 behind DRL guard plane; `SH2-DRC-16`.

## RAW 2: hardware/bench/ads1299 (bench tool, not yet run on hardware)

- For NP-EMC-SMPS-001 §4 converter noise test. ADS1299 facts from TI SBAS499C: CLK 1.5-2.25 MHz (bench 2.048); 500 SPS CONFIG1 0x95; -3 dB 131 Hz; gain 24 (CHnSET 0x60); 4.5 V internal ref; bias amp OFF on bench (CONFIG3 0xE0); SPI mode 1, 2 MHz, 27-byte frame; 3.3 V digital; 0.20 uVrms shorted typ (Table 4); reference settles ~150 ms. Signals SCLK DIN DOUT CS DRDY RESET START GND CLK.
- PURCHASE-LIST: on hold until after Christmas 2026; §D EEG test board waits for the EEG chip decision (`OI-EEGNET-29`).

## RAW 3 (NP-HW-EEGNET-001 lines 816–1005, §1.9.4–§1.10.6)
- §1.9.4: fNIRS on diagonal pods is a candidate, not a recommendation; would be a third photodiode (D-2 co-locates PD1/PD2); needs conductors that do not exist (`OI-EEGNET-20`, `OI-HEXTILE-20`); `OI-EEGNET-22` = can whole-vault mode be shared.
- §1.9.5: "Space is not the scarce resource on a four-pod tile; socket contacts are"; ~977 mm² and 62 emitter sites remain; still says "19 closed contacts" (vs 20 in §0/§1.7.2); to be closed at socket tooling (`OI-SHELL2-09(i)`), "should be counted once, together".
- §1.10.1: per-site placement files make T1-B "one part per electrode site"; `R-2` (any type in any socket) already broken by §1.4 (Oz ~18 mm posterior in socket 74; Fp1/Fp2 ±18 mm).
- §1.10.2: A manufactured variants (7–8 tile types, exceeds NP-HFE-002 §7.3 encoding of 6; continuous registration within ±14.5 mm) vs B universal tile with selected pods (4–5 types, R-2 intact, discrete registration, 1–2 contacts for any N). B better on every axis except registration.
- §1.10.3: on-tile selector static per build, I2C latch on driver MCU (D-3); switch Ron and leakage sit in the µV path (`SH2-DRC-16`); `SH2-DRC-27` = electrode mux leakage and Ron mismatch vs CMRR. Wiring every pod out rejected.
- §1.10.4–5: worst-case covering radius (scripts/pod-pattern-coverage.ts): centre only (today) 20.0 mm (83/90 emitters); ring4 12.7; centre+ring3 17.3; ring5 12.5; centre+ring4 12.6; ring6 11.6; centre+ring5 11.9; ring8 10.4; centre+ring7 (8 pods) 9.4 mm, 34/90 emitters, the only one under ±10 mm and only for covering error alone; "On an RSS basis nothing in the table survives the full budget." Interim ellipsoid geometry, `[estimate]`, pending REG-1/ACT-1. Montage-specific fit: `OI-EEGNET-27`.
- §1.10.6: T1 = nine sites, T2 = twenty-one.
