/*
 * NeurOne Bootloader — Main Boot Flow
 * Document: NP-FW-EMMC-001 Rev 1 §8, §11
 *
 * Boot sequence (B-0 added by NP-SW-CI-001 §4.10; B-1 through B-9 from spec):
 *
 *  B-0  Bootloader_Reset establishes the FlexRAM partition (ITCM 0 / DTCM
 *       512 KiB / FlexRAM OCRAM 0) before anything else runs, so the DTCM the
 *       application is linked for exists by the time it is jumped to.
 *       NP-SW-CI-001 §4.10.
 *
 *  B-1  Power-on reset → ROM loads bootloader from eMMC boot partition 1
 *       (or BP2 if BP1 fails) into OCRAM2 at 0x20200000.  Bootloader_Reset
 *       handler is called.
 *
 *  B-2  Read SNVS_LPGPR0 for OTA pending status.  With an OTA trial pending
 *       the candidate's bank is the register's; with none, the bank is the
 *       last confirmed one, from the commit markers in the banks
 *       (np_ota_boot_select_bank; OI-NVRAM-32), because the register does not
 *       survive a power removal.
 *
 *  B-3  If OTA_PENDING is set: run np_ota_handle_boot_verification() which
 *       checks the attempt counter, verifies the candidate bank's Ed25519
 *       signature, and performs automatic rollback at NP_BOOT_MAX_ATTEMPTS.
 *
 *       If OTA_PENDING is NOT set: verify the selected bank's signature.
 *
 *  B-4  If verification passes → copy the image to OCRAM staging → hash the
 *       staged copy and re-verify its header (OI-SWCI-15) → invalidate the
 *       I-cache → jump to firmware.
 *
 *  B-5  If the primary bank fails → try the other bank.
 *
 *  B-6  If both banks fail → enter USB-C DFU recovery.
 *
 *  B-7  [OTA download — application side, not in this file]
 *
 *  B-8  [Post-OTA: next boot → B-3 handles the new candidate]
 *
 *  B-9  [After NP_BOOT_MAX_ATTEMPTS failures: rollback handled in B-3]
 *
 * Safety constraints:
 *  - No heap allocation. All buffers are static or stack-allocated.
 *  - Stack is placed in OCRAM2 above the bootloader image — OCRAM2 is the
 *    dedicated 512 KiB array, not FlexRAM, so B-0 cannot move it.
 *  - The Scratch partition is zeroed on every boot to prevent stale data.
 *  - The bootloader never trusts data from the firmware banks without
 *    Ed25519 + SHA-256 verification.
 *  - No firmware from a bank is executed if its signature does not verify.
 */

#include "np_config.h"
#include "np_types.h"
#include "np_app_image.h"
#include "np_flexram.h"
#include "np_emmc.h"
#include "np_boot_selector.h"
#include "np_warm_word.h"
#include "np_signature.h"
#include "np_ota.h"
#include "np_dfu.h"
#include <string.h>

/* ── i.MX RT1062 Image Vector Table (IVT) ────────────────────────────────── */
/* The ROM boot loader reads the IVT at offset 0x000 of the eMMC boot         */
/* partition to locate the bootloader entry point and load address.           */
/* The IVT must be the first structure in the binary image.                  */

typedef struct __attribute__((packed)) {
    uint8_t  tag;           /* 0xD1 for boot image                            */
    uint16_t length;        /* length of IVT header (LE) — always 0x0020     */
    uint8_t  version;       /* 0x40 = i.MX7/8 series boot image              */
    uint32_t entry;         /* absolute address of bootloader entry point    */
    uint32_t _reserved1;
    uint32_t dcd;           /* device configuration data address (0 = none)  */
    uint32_t boot_data;     /* boot data structure address                   */
    uint32_t self;          /* absolute IVT address (= NP_FW_LOAD_ADDR)     */
    uint32_t csf;           /* command sequence file (0 = HAB disabled)     */
    uint32_t _reserved2;
} np_ivt_t;

typedef struct __attribute__((packed)) {
    uint32_t start;         /* absolute load address (NP_FW_LOAD_ADDR)      */
    uint32_t size;          /* total image size in bytes                     */
    uint32_t plugin;        /* 0 = normal boot image                         */
    uint32_t _reserved;
} np_boot_data_t;

/* The IVT and boot data are placed in a dedicated section at the start of   */
/* the binary, before any code.  The linker script positions them at         */
/* NP_FW_LOAD_ADDR (0x20200000).                                             */

extern uint32_t  _bootloader_end;   /* provided by linker script             */
extern void      Bootloader_Reset(void);
extern void      SysTick_Handler(void);  /* defined in np_dfu.c (DFU timeout tick) */

/* IVT at base of OCRAM load address */
__attribute__((section(".np_ivt"), used))
static const np_ivt_t BOOT_IVT = {
    .tag        = 0xD1U,
    .length     = 0x0020U,
    .version    = 0x40U,
    .entry      = NP_FW_LOAD_ADDR + sizeof(np_ivt_t) + sizeof(np_boot_data_t),
    ._reserved1 = 0U,
    .dcd        = 0U,
    .boot_data  = NP_FW_LOAD_ADDR + sizeof(np_ivt_t),
    .self       = NP_FW_LOAD_ADDR,
    .csf        = 0U,
    ._reserved2 = 0U,
};

__attribute__((section(".np_boot_data"), used))
static const np_boot_data_t BOOT_DATA = {
    .start    = NP_FW_LOAD_ADDR,
    .size     = 48U * 1024U,    /* bootloader image ≤ 48 KiB               */
    .plugin   = 0U,
    ._reserved = 0U,
};

/* ── Vector table stub ────────────────────────────────────────────────────── */
/* The bootloader needs a minimal vector table for the exceptions it handles. */
/* The Reset_Handler is the bootloader entry point (called by ROM).           */

extern uint32_t _stack_top;   /* provided by linker script: end of OCRAM stack */

__attribute__((section(".np_vectors"), used))
static const uint32_t VECTORS[] = {
    (uint32_t)&_stack_top,           /* 0: Initial stack pointer              */
    (uint32_t)Bootloader_Reset,      /* 1: Reset handler                      */
    0U,                               /* 2: NMI (not used in bootloader)       */
    (uint32_t)Bootloader_Reset,      /* 3: HardFault → re-enter bootloader    */
    0U, 0U, 0U,                       /* 4–6: reserved                         */
    0U,                               /* 7: reserved                           */
    0U, 0U, 0U,                       /* 8–10: reserved                        */
    0U,                               /* 11: SVCall                            */
    0U, 0U,                           /* 12–13: reserved                       */
    0U,                               /* 14: PendSV                            */
    (uint32_t)SysTick_Handler,        /* 15: SysTick (DFU timeout)             */
    /* External interrupts */
    [113 + 16] = (uint32_t)np_dfu_usb_isr,  /* USB1 IRQ (vector 129)         */
};

/* ── Hardware fault handler (redirects to bootloader reset) ──────────────── */
/* If the bootloader itself faults, the HardFault vector re-enters the        */
/* Bootloader_Reset handler.  This prevents a hard fault from hanging the    */
/* device in an unrecoverable state.                                         */

/* ── Scratch partition zero ──────────────────────────────────────────────── */
/* Zero the scratch partition at every boot to prevent stale OTA data from   */
/* being used across power cycles.                                           */
static void zero_scratch_partition(void)
{
    /* Erase via eMMC TRIM/erase command — faster than sector-by-sector zero. */
    /* Errors are ignored: if scratch erase fails, OTA verify will reject     */
    /* any stale image via hash check.                                        */
    np_emmc_erase(NP_SCRATCH_LBA_START, NP_SCRATCH_SIZE_LBA);
}

/* ── Read and verify a firmware bank ──────────────────────────────────────── */
/* Returns NP_OK if the bank's Ed25519 signature and header CRC are valid.    */
/* The image SHA-256 is NOT computed here: this is the cheap early check that */
/* decides whether a bank is worth copying.  The image itself is hashed after */
/* the copy, in load_and_jump(), over the bytes that will execute — the only */
/* place the hash means what the boot record says (OI-SWCI-15).              */
/* (This comment used to say the Ed25519 signature was "sufficient to        */
/* authenticate the image without re-hashing 128 MiB at boot".  It was not:  */
/* the signature covers a hash, and nothing compared that hash with the      */
/* bytes executed.  What is hashed is image_size bytes, at most the 440 KiB  */
/* staging area, not the 128 MiB bank.)                                      */
static np_status_t verify_bank_header(np_bank_t bank)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_image_header_t hdr;

    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) return ret;

    ret = np_emmc_read(np_emmc_bank_lba(bank), sector_buf, 1U);
    if (ret != NP_OK) return ret;

    memcpy(&hdr, sector_buf, sizeof(hdr));

    if (hdr.magic != NP_IMAGE_MAGIC) return NP_ERR_BAD_MAGIC;

    /* np_signature_verify with NULL image_data: verifies header CRC +        */
    /* Ed25519 signature only (no SHA-256 image recomputation).               */
    return np_signature_verify(&hdr, NULL);
}

/* ── Jump to application firmware ─────────────────────────────────────────── */
/* Load the firmware entry point from the bank's vector table and jump.      */
/* The firmware image starts at offset NP_IMAGE_HEADER_SIZE in the bank.    */
/* Its first word (offset 0) is the initial stack pointer.                   */
/* Its second word (offset 4) is the reset handler address.                  */
/*                                                                            */
/* We read the firmware into OCRAM above the bootloader, then relocate the   */
/* vector table and jump.                                                     */

/* The staging area's base address and size are owned by the linker script and  */
/* read through np_app_image.h.  They used to be recomputed here —              */
/* NP_APP_LOAD_ADDR as NP_FW_LOAD_ADDR + 64 KiB, and the size as NP_OCRAM_SIZE  */
/* minus that offset — which is Defect C: the size arithmetic omitted the 8 KiB */
/* stack, so this function accepted a 448 KiB image and copied 8 KiB of it over */
/* the stack it was running on.  Neither value is computed in C any more.       */
/* NP-SW-CI-001 §4.3.                                                           */

/* Zero the bootloader's stack below the current stack pointer: every byte of
 * it is dead, and the RPMB MAC (and the key copies np_rollback_store_wipe()
 * does not own) ran there.  noinline, so this function's own frame is below
 * the caller's live frame and above everything it zeroes.  Device only; the
 * key buffers the host tests can see are wiped by np_rollback_store_wipe(). */
extern uint32_t _stack_base;   /* provided by linker script */
__attribute__((noinline))
static void wipe_dead_stack(void)
{
    uint32_t sp;
    __asm volatile("mov %0, sp" : "=r"(sp));
    volatile uint32_t *p = (volatile uint32_t *)(uintptr_t)&_stack_base;
    while ((uintptr_t)p + sizeof(uint32_t) <= (uintptr_t)sp) {
        *p++ = 0U;
    }
}

static np_status_t load_and_jump(np_bank_t bank)
{
    static uint8_t hdr_buf[NP_EMMC_SECTOR_SIZE];
    np_image_header_t hdr;

    np_status_t ret = np_emmc_read(np_emmc_bank_lba(bank), hdr_buf, 1U);
    if (ret != NP_OK) return ret;
    memcpy(&hdr, hdr_buf, sizeof(hdr));

    /* Validate header one more time before loading */
    if (hdr.magic != NP_IMAGE_MAGIC) return NP_ERR_BAD_MAGIC;

    /* Bank capacity — the image must fit the partition it was read from. */
    if (hdr.image_size > NP_FW_MAX_SIZE) return NP_ERR_IMAGE_TOO_LARGE;

    /* Staging capacity — rejects an empty image and anything that would run
     * past the end of the reservation.  The limit comes from the linker. */
    uint8_t *app_dest = np_app_staging_base();
    ret = np_app_image_size_check(hdr.image_size, np_app_max_image_size());
    if (ret != NP_OK) return ret;

    /* Read firmware sectors from the bank into OCRAM                        */
    /* Firmware starts at bank LBA + 1 (first sector after header).          */
    uint32_t app_sectors = (hdr.image_size + NP_EMMC_SECTOR_SIZE - 1U) / NP_EMMC_SECTOR_SIZE;

    /* Load firmware into OCRAM */
    ret = np_emmc_read(np_emmc_bank_lba(bank) + 1U, app_dest, app_sectors);
    if (ret != NP_OK) return ret;

    /* OI-SWCI-15: verify what will EXECUTE, not what was in the bank.
     * verify_bank_header() authenticated the bank's header only; this hashes
     * the staged copy and re-authenticates the header this function read.  On
     * failure the caller falls through to the other bank or DFU exactly as for
     * a bank whose header failed. */
    ret = np_app_image_verify_staged(&hdr, app_dest, np_app_max_image_size());
    if (ret != NP_OK) return ret;

    /* OI-PRIV-32, REQ-SW02-15 (c)-(f): the bootloader alone raises the floor.
     * `hdr` is now re-authenticated over the bytes that will execute, so its
     * signed version is the one the floor may rise to, if the application
     * confirmed this bank and image before the reset.  The same call writes
     * the advisory floor into the hand-over block and wipes the RPMB key
     * state.  Its result does not stop the boot: a failed raise leaves the
     * floor where it was and is retried at the next boot (np_ota_boot.c). */
    (void)np_ota_boot_handover(bank, &hdr);

    /* OI-NVRAM-32, REQ-SW02-24 (d): the application reads the running bank
     * from SNVS_LPGPR0 (np_ota_confirm_boot names it; OTA writes the OTHER
     * one).  After a power removal or a fallback the register does not hold
     * the bank being booted, and the application would confirm the wrong bank
     * or overwrite the running one.  OTA_PENDING and the counter are kept. */
    np_boot_selector_set_bank(bank);

    /* ...and the MAC's working state on the bootloader's own stack.  The
     * application never addresses OCRAM2 outside its staging area, but it
     * can, so nothing derived from the RPMB key is left there for it. */
    wipe_dead_stack();

    /* OI-SWCI-15, cache half.  The I-cache is on (SystemInit and possibly the
     * boot ROM enable it) and nothing establishes what it holds for the staging
     * range, so invalidate it before any instruction there is fetched:
     * ICIALLU (0xE000EF50), then DSB/ISB below before the jump.  No D-cache
     * clean is needed while the D-cache stays OFF (NP-SW-CI-001 §4.14, which
     * np_app_cache_assert_state() enforces in the application); enabling it
     * anywhere upstream of this line makes a clean of the staging range
     * mandatory here. */
    *((volatile uint32_t *)0xE000EF50UL) = 0U;

    /* Relocate vector table to application's vectors */
    /* SCB_VTOR = 0xE000ED08 */
    *((volatile uint32_t *)0xE000ED08UL) = (uint32_t)(uintptr_t)app_dest;

    /* Data synchronization barrier before jump */
    __asm volatile("dsb" ::: "memory");
    __asm volatile("isb" ::: "memory");

    /* Extract application stack pointer and reset handler from its vectors */
    const uint32_t *app_vectors  = (const uint32_t *)(const void *)app_dest;
    uint32_t        app_sp       = app_vectors[0];
    uint32_t        app_entry    = app_vectors[1];

    /* Disable all interrupts before jump */
    __asm volatile("cpsid i" ::: "memory");

    /* Set application stack pointer and jump */
    __asm volatile(
        "mov  sp, %0    \n"
        "bx   %1        \n"
        :
        : "r"(app_sp), "r"(app_entry)
        :
    );

    /* Should never reach here */
    return NP_ERR_GENERIC;
}

/* ── Bootloader main entry point ──────────────────────────────────────────── */

/* Called by ROM after loading the bootloader image into OCRAM.               */
__attribute__((noreturn))
void Bootloader_Reset(void)
{
    /* B-0: Establish the FlexRAM partition ───────────────────────────────── */
    /* FIRST, so that "no code runs before the memory map is established" is a
     * property anyone can check by looking at the top of this function rather
     * than an argument about every statement that precedes the call.  The
     * application is linked for a 512 KiB DTCM (app_imxrt1062.ld) and its
     * Reset_Handler sets MSP from a DTCM address before its first C statement,
     * so the split has to be in force well before load_and_jump().
     *
     * Nothing of the bootloader's is in a bank this reassigns:
     * bootloader_imxrt1062.ld declares exactly one memory region, and it is
     * OCRAM2, which is not FlexRAM.  See np_flexram.h.
     *
     * Ahead of the watchdog disable below, deliberately.  Three register
     * writes cannot outrun a watchdog that the ROM has just been running
     * itself, and if they somehow hang, a live watchdog resets the device
     * instead of leaving it dark — the better of the two failures.
     * NP-SW-CI-001 §4.10, closes OI-SWCI-39. */
    np_flexram_apply_partition();

    /* B-1: Basic hardware setup ─────────────────────────────────────────── */
    /* Disable watchdog timer (WDOG1, WDOG2) inherited from ROM if running.  */
    /* WDOG1_WCR = 0x400B8000 — disable by setting WDE=0 before any long ops */
    volatile uint16_t *WDOG1_WCR = (volatile uint16_t *)0x400B8000UL;
    volatile uint16_t *WDOG2_WCR = (volatile uint16_t *)0x400D0000UL;
    *WDOG1_WCR &= (uint16_t)~(1U << 2U);  /* WDE = 0 (disable)             */
    *WDOG2_WCR &= (uint16_t)~(1U << 2U);

    /* Relocate bootloader's own vector table (ROM may have set a different one) */
    *((volatile uint32_t *)0xE000ED08UL) = (uint32_t)(uintptr_t)VECTORS;
    __asm volatile("dsb" ::: "memory");
    __asm volatile("isb" ::: "memory");

    /* Enable FPU access (CP10/CP11 full access) for SHA-256 performance */
    *((volatile uint32_t *)0xE000ED88UL) |= (0xFU << 20U);

    /* B-1: Initialize eMMC ──────────────────────────────────────────────── */
    np_status_t ret = np_emmc_init();
    if (ret != NP_OK) {
        /* eMMC init failure — enter DFU (cannot read either bank) */
        goto enter_dfu;
    }

    /* B-1: Zero the Scratch partition (power-loss safety) ──────────────── */
    zero_scratch_partition();

    /* No anonymisation recovery step.  The SNVS_LPGPR2 in-progress check of */
    /* NP-FW-EMMC-002 §D.6 went with firmware/anon/, the only code that set   */
    /* the flag (NP-FW-ANON-001 OI-ANON-07): research anonymisation runs in   */
    /* the app.  B-1 above still erases Scratch on every boot (EMMC-SCR-01),  */
    /* for OTA staging.                                                       */

    /* Check for interrupted factory reset — re-run SANITIZE before completing boot */
    if (np_warm_word_read(NP_WARM_WORD_FACTORY_RESET) & NP_SNVS_RESET_IN_PROGRESS) {
        /* A WARM reset (watchdog, software) interrupted factory reset R-4..R-9.
         * A POWER LOSS in the same window clears LPGPR1 and does not reach
         * this branch; the application's np_factory_reset_boot_check() finds
         * it instead, from the durable marker in Config (NP-FW-NVRAM-001
         * §3.4.1 option A, OI-NVRAM-05).
         * Re-sanitize all data partitions: ERASE each of the three, which
         * unmaps it, then eMMC SANITIZE, which purges every unmapped block,
         * including the stale copies wear levelling kept (NP-FW-EMMC-002
         * §B.3 R-5..R-7a; OI-PRIV-27, NP-PRIV-ANALYSIS-004 H7: until then this
         * step was the three erases alone, which is not a purge).  This
         * leaves Config with no filesystem, which
         * np_factory_reset_boot_check() reads as a reset still running, so the
         * application completes R-5..R-10 (new salt, new warranty token)
         * before it mounts UHDR or SHDR. */
        np_status_t wipe = np_emmc_switch_partition(NP_EMMC_USER_AREA);
        if (wipe == NP_OK) wipe = np_emmc_erase(NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA);
        if (wipe == NP_OK) wipe = np_emmc_erase(NP_SHDR_LBA_START, NP_SHDR_SIZE_LBA);
        if (wipe == NP_OK) wipe = np_emmc_erase(NP_CONFIG_LBA_START, NP_CONFIG_SIZE_LBA);
        if (wipe == NP_OK) wipe = np_emmc_sanitize();

        /* Only clear the in-progress flag if every wipe step succeeded.  If any
         * step failed, leave the flag SET so the next boot retries — the device
         * must never come up with user data half-erased after an interrupted
         * factory reset. */
        if (wipe == NP_OK) {
            /* Bit 0 is the word's only field ([31:1] reserved, zero). */
            (void)np_warm_word_write(NP_WARM_WORD_FACTORY_RESET, 0U);
        }
        /* Fall through — boot from active bank; app will detect factory state */
    }

    /* B-2: Read boot bank and OTA status from SNVS_LPGPR0 ──────────────── */
    {
        bool dfu_forced = np_boot_selector_dfu_forced();
        if (dfu_forced) {
            goto enter_dfu;
        }

        bool     ota_pending = np_boot_selector_ota_pending();
        np_bank_t boot_bank;

        if (ota_pending) {
            /* B-3: OTA candidate boot verification (steps 8–9 from spec) ─ */
            ret = np_ota_handle_boot_verification(&boot_bank);

            /* An attempt the boot word did not count runs no trial: boot_bank */
            /* is the normal boot's choice, from the eMMC, and the candidate   */
            /* is not tried as a fallback (REQ-SW02-27 (c)).                   */
            if (ret == NP_ERR_MAX_ATTEMPTS || ret == NP_ERR_TRIAL_UNCOUNTED) {
                /* Rolled back to stable bank — boot it */
                ret = verify_bank_header(boot_bank);
                if (ret == NP_OK) {
                    ret = load_and_jump(boot_bank);
                }
                /* If rollback bank also fails, fall through to DFU */
                goto enter_dfu;
            }

            if (ret != NP_OK) {
                /* Verification failure already handled rollback in np_ota_  */
                /* handle_boot_verification(); try the stable bank.          */
                np_bank_t stable = np_boot_selector_get_bank();
                ret = verify_bank_header(stable);
                if (ret == NP_OK) {
                    ret = load_and_jump(stable);
                }
                goto enter_dfu;
            }

            /* B-4: OTA bank verified — boot it */
            ret = load_and_jump(boot_bank);
            /* load_and_jump should not return; if it does, fall through */
            goto enter_dfu;
        }

        /* B-2: No OTA pending — normal boot ─────────────────────────────── */
        /* The bank is the last confirmed one, read from the banks' commit     */
        /* markers in the eMMC, not SNVS_LPGPR0, which a power removal resets */
        /* to bank A (OI-NVRAM-32, REQ-SW02-24).                              */
        boot_bank = np_ota_boot_select_bank();

        /* B-3: Verify selected bank signature */
        ret = verify_bank_header(boot_bank);
        if (ret == NP_OK) {
            /* B-4: Jump to firmware */
            ret = load_and_jump(boot_bank);
            /* Should not return */
        }

        /* B-5: Primary bank failed — try the other bank */
        np_bank_t fallback = np_boot_selector_other_bank(boot_bank);
        ret = verify_bank_header(fallback);
        if (ret == NP_OK) {
            ret = load_and_jump(fallback);
            /* Should not return */
        }

        /* B-6: Both banks failed → DFU */
    }

enter_dfu:
    /* B-6: USB-C DFU recovery mode ─────────────────────────────────────── */
    /* np_dfu_enter() either never returns (successful flash + reset)        */
    /* or returns NP_ERR_TIMEOUT if no host connected within 5 minutes.     */
    np_dfu_enter();

    /* If DFU times out (no USB host connected), halt.                       */
    /* The device is effectively bricked at this point and needs factory     */
    /* service.  The status LED will be red-blink (set by safety MCU         */
    /* when heartbeat from main processor stops).                            */
    while (1) {
        __asm volatile("wfi");
    }
    __builtin_unreachable();
}
