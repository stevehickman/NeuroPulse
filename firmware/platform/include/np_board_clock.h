/*
 * NeurOne SW-02 Platform Layer — the board's crystal
 * Document: NP-SW-CI-001 §4.17
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * One constant.  The clock setup derives its PLL multiplier from it
 * (np_clock_n657.h), and firmware/application/CMakeLists.txt includes this file
 * into ST's system_stm32n6xx_s.c, so SystemCoreClockUpdate() computes with the
 * same figure.  A different crystal is a change here and nowhere else.
 *
 * NO REGISTER CAN CONTRADICT IT.  The part has no way to know its crystal's
 * frequency, so if the board carries another one, every clock is off by the ratio
 * and the read-back in main() still passes.  It must be measured on the bench.
 */

#ifndef NP_BOARD_CLOCK_H
#define NP_BOARD_CLOCK_H

/* PROVISIONAL (UC-430): Electrical has not chosen the crystal.  48 MHz is the top
 * of ST's 16 to 48 MHz range (DS14791 Rev 12, p. 162), and half of it is one of
 * the USB PHY's reference frequencies, 24 MHz (RM0486 Rev 5, p. 459). */
#define NP_BOARD_HSE_HZ  48000000UL

/* PROVISIONAL (UC-454): how long the crystal is left to settle after its ready flag.
 * The flag only says that the first cycles were seen, not that the clock is stable
 * (ST ES0620 Rev 5 §2.2.24, p. 12).  10 ms is five times ST's typical start-up
 * time, 2 ms (DS14791 Table 50, p. 163), which has no maximum.  The chosen crystal's
 * own start-up time, over temperature, replaces it (OI-FWHUB-58 (b)). */
#define NP_BOARD_HSE_SETTLE_US  10000UL

/* The name ST's system file reads. */
#define HSE_VALUE        NP_BOARD_HSE_HZ

#endif /* NP_BOARD_CLOCK_H */
