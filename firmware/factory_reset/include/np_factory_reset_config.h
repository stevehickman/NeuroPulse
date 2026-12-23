/* Document: NP-FW-EMMC-002 Rev 1 §B */
/*
 * NeurOne Device Factory Reset — Hardware Configuration
 *
 * The factory-reset-in-progress flag lives in a word that survives a WARM reset
 * (watchdog or software) and nothing more: the headset has no battery or VBAT
 * rail, so a power removal clears it (NP-FW-NVRAM-001 §3.4, D-4).  It lets the
 * next boot see a reset interrupted during R-5..R-10 and run it again.  A reset
 * interrupted by POWER LOSS is detected instead by the durable marker in Config
 * and np_factory_reset_boot_check() (NP-FW-NVRAM-001 §3.4.1 option A,
 * OI-NVRAM-05).
 *
 * On the i.MX RT1062 the word was SNVS_LPGPR1.  Which STM32N657 register holds it
 * is the driver's to choose, so it is a platform seam, and the seam traps until
 * then (NP-SW-CI-001 §4.16).  It cannot be ordinary RAM: AXISRAM1, AXISRAM2 and
 * AHBSRAM2 are erased by hardware on a system reset (RM0486 p. 291).
 */

#ifndef NP_FACTORY_RESET_CONFIG_H
#define NP_FACTORY_RESET_CONFIG_H

#include <stdint.h>
#include "../../common/include/np_shared_constants.h"

/* ── The warm-reset flag word ────────────────────────────────────────────── */

#ifdef NPTEST_HOST
/* Host test build: a RAM word the test harness defines, so
 * np_factory_reset_is_in_progress() and the flag helpers run on the host.  Its
 * name is the RT1062 register's. */
extern volatile uint32_t np_fr_host_snvs_lpgpr1;
#define NP_FR_WARM_RESET_FLAGS      (np_fr_host_snvs_lpgpr1)
#else
/* The platform layer's address of the word.  Never NULL. */
extern volatile uint32_t *np_fr_hal_warm_reset_flags(void);
#define NP_FR_WARM_RESET_FLAGS      (*np_fr_hal_warm_reset_flags())
#endif

/* Bit layout:                                                                 */
/*   [0]     RESET_IN_PROGRESS  set at R-3, cleared at R-11                    */
/*   [31:1]  reserved                                                          */
#define NP_FR_RESET_IN_PROGRESS     (1UL << 0U)

/* ── TRNG output sizes ───────────────────────────────────────────────────── */
/* New TRNG salt and warranty token are both 32 bytes (256-bit).              */
/* Salt feeds UHDR key derivation; token is the opaque SHDR device linkage.   */
#define NP_FR_TRNG_SALT_LEN         32U
#define NP_FR_WARRANTY_TOKEN_LEN    32U

/* ── Retry limits ────────────────────────────────────────────────────────── */
/* HAL operations (SANITIZE, zero, TRNG, config write) are retried a bounded  */
/* number of times before the reset aborts with an error status.  A bounded   */
/* retry guards against transient eMMC/TRNG hardware errors without ever       */
/* looping forever (an unbounded retry on a hard fault would brick the boot). */
#define NP_FR_HAL_MAX_RETRIES       3U

#endif /* NP_FACTORY_RESET_CONFIG_H */
