/*
 * NeurOne SW-02 Platform Layer — the STM32N657 registers the eMMC driver uses
 * Document: NP-SW-CI-001 §4.20
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Restated here so that the host tests can run the driver without ST's header.
 * np_emmc_sdmmc.c compares every value with that header when it is built for the
 * device, so a wrong one does not compile.  Secure addresses.
 */

#ifndef NP_SDMMC_N657_H
#define NP_SDMMC_N657_H

#define NP_N6_RCC            0x56028000UL
#define NP_N6_PWR            0x56024800UL
#define NP_N6_GPIOA          0x56020000UL
#define NP_N6_GPIO_STRIDE    0x400UL
#define NP_N6_SDMMC1         0x58027000UL
#define NP_N6_SDMMC2         0x58026800UL

/* RCC (the clock tree's own registers are in np_clock_n657.h) */
#define NP_RCC_CCIPR8        0x0160U
#define NP_RCC_AHB4ENR       0x025CU
#define NP_RCC_AHB5ENR       0x0260U
#define NP_RCC_AHB5RSTR      0x0220U
#define NP_RCC_AHB5RSTSR     0x0A20U    /* write 1 to assert a reset  */
#define NP_RCC_AHB4ENSR      0x0A5CU    /* write 1 to enable a clock  */
#define NP_RCC_AHB5ENSR      0x0A60U
#define NP_RCC_AHB5RSTCR     0x1220U    /* write 1 to release a reset */
#define NP_RCC_SDMMC2_BIT    (1UL << 7) /* the same bit in ENR and RSTR */
#define NP_RCC_SDMMC1_BIT    (1UL << 8)
#define NP_RCC_SDMMC1SEL     (3UL << 0) /* 0: the AHB clock, RM0486 p. 540 */
#define NP_RCC_SDMMC2SEL     (3UL << 4)

/* PWR: "software declares this I/O supply valid" (SV), RM0486 pp. 367-368 and
 * 395-399.  The monitor and ready bits beside them are not used: on this part they do not work (ST ES0620
 * Rev 5, §2.2.29, p. 14). */
#define NP_RCC_PWR_BIT       (1UL << 18)    /* AHB4ENR */
#define NP_PWR_SVMCR1        0x0034U
#define NP_PWR_SVMCR2        0x0038U
#define NP_PWR_SVMCR3        0x003CU
#define NP_PWR_VDDIO4SV      (1UL << 8)     /* SVMCR1 */
#define NP_PWR_VDDIO5SV      (1UL << 8)     /* SVMCR2 */
#define NP_PWR_VDDIO2SV      (1UL << 8)     /* SVMCR3 */
#define NP_PWR_VDDIO3SV      (1UL << 9)     /* SVMCR3 */
/* The 1.8 V range.  NEVER SET IT: with 3.3 V on the pins it damages the part (pp. 395,
 * 397). */
#define NP_PWR_VDDIO4VRSEL   (1UL << 24)
#define NP_PWR_VDDIO5VRSEL   (1UL << 24)
#define NP_PWR_VDDIO2VRSEL   (1UL << 25)
#define NP_PWR_VDDIO3VRSEL   (1UL << 26)
#define NP_PWR_VDDIOVRSEL    (1UL << 24)    /* SVMCR3: the pins on VDD */

/* SYSCFG: the output compensation of each supply's pins.  The reset value and the
 * automatic mode can put a clock's duty cycle out of specification, and ST gives this
 * fixed code instead (ES0620 Rev 5, §2.2.20, p. 11). */
#define NP_N6_SYSCFG         0x56008000UL
#define NP_RCC_APB4ENR2      0x0278U
#define NP_RCC_APB4ENSR2     0x0A78U
#define NP_RCC_SYSCFG_BIT    (1UL << 0)
#define NP_SYSCFG_VDDIO4CCCR 0x44U
#define NP_SYSCFG_VDDIO5CCCR 0x4CU
#define NP_SYSCFG_VDDIO2CCCR 0x54U
#define NP_SYSCFG_VDDIO3CCCR 0x5CU
#define NP_SYSCFG_VDDCCCR    0x64U
#define NP_SYSCFG_CCCR_FIXED 0x287UL

/* GPIO */
#define NP_GPIO_MODER        0x00U
#define NP_GPIO_OTYPER       0x04U
#define NP_GPIO_OSPEEDR      0x08U
#define NP_GPIO_PUPDR        0x0CU
#define NP_GPIO_AFR0         0x20U
#define NP_GPIO_MODE_AF      2UL

/* SDMMC */
#define NP_SDMMC_POWER       0x00U
#define NP_SDMMC_CLKCR       0x04U
#define NP_SDMMC_ARG         0x08U
#define NP_SDMMC_CMD         0x0CU
#define NP_SDMMC_RESPCMD     0x10U
#define NP_SDMMC_RESP1       0x14U
#define NP_SDMMC_DTIMER      0x24U
#define NP_SDMMC_DLEN        0x28U
#define NP_SDMMC_DCTRL       0x2CU
#define NP_SDMMC_STA         0x34U
#define NP_SDMMC_ICR         0x38U
#define NP_SDMMC_MASK        0x3CU
#define NP_SDMMC_IDMACTRL    0x50U
#define NP_SDMMC_FIFO        0x80U

#define NP_SDMMC_PWR_ON      3UL
#define NP_SDMMC_WIDBUS_4    (1UL << 14)
#define NP_SDMMC_WIDBUS_8    (2UL << 14)
#define NP_SDMMC_HWFC_EN     (1UL << 17)

#define NP_SDMMC_CMDTRANS    (1UL << 6)
#define NP_SDMMC_RSP_NONE    (0UL << 8)
#define NP_SDMMC_RSP_SHORT   (1UL << 8)
#define NP_SDMMC_RSP_NOCRC   (2UL << 8)
#define NP_SDMMC_RSP_LONG    (3UL << 8)
#define NP_SDMMC_CPSMEN      (1UL << 12)

#define NP_SDMMC_DTDIR_READ  (1UL << 1)
#define NP_SDMMC_BLOCK_512   (9UL << 4) /* 2^9 bytes */
#define NP_SDMMC_DLEN_MAX    0x01FFFFFFUL

#define NP_SDMMC_CCRCFAIL    (1UL << 0)
#define NP_SDMMC_DCRCFAIL    (1UL << 1)
#define NP_SDMMC_CTIMEOUT    (1UL << 2)
#define NP_SDMMC_DTIMEOUT    (1UL << 3)
#define NP_SDMMC_TXUNDERR    (1UL << 4)
#define NP_SDMMC_RXOVERR     (1UL << 5)
#define NP_SDMMC_CMDREND     (1UL << 6)
#define NP_SDMMC_CMDSENT     (1UL << 7)
#define NP_SDMMC_DATAEND     (1UL << 8)
#define NP_SDMMC_DABORT      (1UL << 11)
#define NP_SDMMC_DPSMACT     (1UL << 12)
#define NP_SDMMC_CPSMACT     (1UL << 13)
#define NP_SDMMC_TXFIFOF     (1UL << 16)
#define NP_SDMMC_RXFIFOE     (1UL << 19)
#define NP_SDMMC_IDMATE      (1UL << 27)
#define NP_SDMMC_ICR_ALL     0x1FE00FFFUL
#define NP_SDMMC_DATA_ERRORS (NP_SDMMC_DCRCFAIL | NP_SDMMC_DTIMEOUT | NP_SDMMC_TXUNDERR | \
                              NP_SDMMC_RXOVERR | NP_SDMMC_DABORT | NP_SDMMC_IDMATE)

#endif /* NP_SDMMC_N657_H */
