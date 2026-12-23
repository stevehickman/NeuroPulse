/*
 * NeurOne Firmware-in-the-Loop Simulator — the safety MCU in the loop (NP-SIM-FW-001 §22, OI-SIMFW-09, REQ-SIMFW-14)
 * HOST ONLY; see np_sim_bus.h.
 *
 * The safety MCU's own sources (the .c files under firmware/safety_mcu/src, SW-01 Class C), unmodified, run as the device runs them: np_safety_main.c's
 * main() is the polling loop, on a thread of its own, with the np_hal_* seams of np_safety_hal.h defined here.  The hub's own
 * np_safety_spi.c talks to it through np_safety_hal_spi_transfer, defined here, which is a frame into the MCU's per-type buffers
 * and the staged reply back.  Nothing else of the MCU is a model: the interlocks, the signature check, the charge monitor, the
 * cardiac detector and the GPIO manager are the device's code.
 *
 * Time.  The MCU's loop and the hub side never run at once.  The loop is paced at one iteration per virtual millisecond (the
 * device's loop period is unmeasured, OI-SWCI-49; this is a choice, listed in unjustified-choices.md), by the one place a loop
 * iteration ends: np_hal_iwdg_refresh() blocks until the harness grants the next iteration.  np_sim_advance_ms() grants one per
 * millisecond through the bus's tick hook.  A run is therefore repeatable.
 *
 * One safety MCU per process.  The MCU's modules keep their state in file-scope statics, which a power cycle clears on the device
 * and a thread restart would not.  A scenario that needs a clean MCU, or a power-on reset with its flash and OTP kept, starts a
 * process (np_sim_safety_tests.c forks).  The flash and the OTP live in memory shared with forked children (np_sim_safety_silicon).
 */
#ifndef NP_SIM_SAFETY_H
#define NP_SIM_SAFETY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NP_SIM_SAFETY_LOOP_MS   1U      /* one iteration of the MCU's polling loop per virtual millisecond */
#define NP_SIM_SAFETY_LINES     10U     /* the ten stimulation enable lines */
#define NP_SIM_SAFETY_NTC       6U
#define NP_SIM_SAFETY_IMP       4U

/* The flash and OTP of the part.  Allocated in memory shared with child processes, so a power-cycled MCU (a new process) finds
 * what the last one left.  Idempotent.  Erased on creation: OTP all 0xFF, flash all 0xFF. */
void np_sim_safety_silicon(void);
/* A new part: OTP, UID, flash and the kept fault latch all erased.  A scenario that follows one that shared its silicon with its children
 * calls this first, or it boots on what the earlier scenario left (a cardiac cutoff in flash, a tier record in the OTP). */
void np_sim_safety_silicon_erase(void);

/* A warm reset and a power-on reset.  The independent watchdog's reset is a warm reset: the part keeps the fault latch (np_fault_latch.c)
 * and clears the rest, so the model keeps what the firmware's own report says the latch held, and the next MCU attached over the same
 * silicon starts from it.  np_sim_safety_power_on_reset() is power loss: the latch is forgotten.  The MCU itself never restarts in the
 * process that was reset (a reset MCU is held in reset); the next MCU is a new process, as a power cycle is. */
void np_sim_safety_power_on_reset(void);

/* Programming the OTP the way manufacture does (REQ-UPG-02: no field route writes it).  The root key is derived from `seed` by
 * Monocypher.  It no longer verifies protocols (OI-FWHUB-49): np_session_sig.c verifies with the MCU's enrolled protocol keys, and
 * the root stays programmable only because the OTP driver still reads it.  A TEST key, never a production one (REQ-SIMFW-08). */
void np_sim_safety_otp_program_root(const uint8_t seed[32], bool write_crc);
void np_sim_safety_otp_corrupt_root_bit(void);
void np_sim_safety_otp_program_tier(uint8_t tier, uint8_t hw_version);      /* signed by the test tier authority, bound to the UID */
void np_sim_safety_set_uid(const uint8_t uid[12]);

/* The MCU starts: the clock, GPIO, SPI, ADC and timer init, the module inits, the iwdg start, and one polling iteration.  false if
 * already attached. */
bool np_sim_safety_attach(void);
bool np_sim_safety_attached(void);

/* The paired app's own protocol-signing key (OI-FWHUB-48: each paired app signs with its own key), derived from `seed` by
 * Monocypher.  A TEST key (REQ-SIMFW-08).  np_sim_safety_sign_session signs a session hash with it (the app's part of the
 * protocol), false before a signer is set; np_sim_safety_signer_pubkey gives its public key, all zero before one is set. */
void np_sim_safety_set_signer(const uint8_t seed[32]);
bool np_sim_safety_signer_pubkey(uint8_t pk[32]);
bool np_sim_safety_sign_session(const uint8_t hash[32], uint8_t sig[64]);

/* The physical action at the helmet that opens the MCU's protocol-key enrolment window (OI-FWHUB-49): held while `pressed`.  The
 * MCU opens the window on the rising edge it sees in its own loop, so a press must last at least one iteration. */
void np_sim_safety_proto_key_action(bool pressed);

/* The MCU's key report, read from the reply it staged last (np_safety_key_report_t, window bytes 42..47).  false if the report's
 * magic or checksum is wrong. */
typedef struct {
    bool    window_open;
    bool    trusted;
    uint8_t count;
    uint8_t last_result;        /* NP_SAFETY_KEY_RESULT_* */
} np_sim_safety_key_report_t;
bool np_sim_safety_key_report(np_sim_safety_key_report_t *out);

/* Before attach only: enrol the signer's key into the part's key pages with the MCU's own np_proto_keys.c, through its window, as
 * an earlier pairing at the helmet would have left them (the compatibility name safety_root uses this).  false if attached, if no
 * signer is set, or if the MCU's module refused the key. */
bool np_sim_safety_preenrol_signer(void);

/* An upset in the MCU's SRAM copy of its key list: one bit flipped, so the next lookup's CRC re-check fails (FMEA-M07-02). */
void np_sim_safety_key_list_upset(void);

/* Scenario-side inputs of the part's analogue and digital world.  Nothing here has a default that reads as a measurement: an
 * unset NTC reads as a count of 4095 (a cold, open sensor), an unset impedance channel as the HAL's open-circuit value. */
void np_sim_safety_set_adc(uint8_t channel, uint16_t counts);
void np_sim_safety_set_impedance_ohm(uint8_t channel, uint32_t ohm);        /* 0..3: VNS_HRV, tDCS, BES_TACS, CVNS */
void np_sim_safety_set_cvns_electrode_ohm(uint8_t electrode, uint32_t ohm);
void np_sim_safety_rpeak(void);                                             /* an R-peak edge now */

/* Faults the part can have. */
typedef enum {
    NP_SIM_SAFETY_FAULT_NV_ERASE = 0,       /* the next n page erases fail */
    NP_SIM_SAFETY_FAULT_NV_PROGRAM,         /* n double-word programs fail, after the first `arg` have succeeded: power lost part-way through a write */
    NP_SIM_SAFETY_FAULT_SPI_TIMEOUT,        /* the next n hub transfers time out */
    NP_SIM_SAFETY_FAULT_SPI_FLIP,           /* the next n heartbeat transfers arrive with byte `arg` XOR 0xFF */
    NP_SIM_SAFETY_FAULT_STALL,              /* the polling loop hangs (the independent watchdog's case) */
    NP_SIM_SAFETY_FAULT_SYSTICK_FREEZE,     /* SysTick stops; TIM2 keeps running (OI-FMEA-12 (b)) */
    NP_SIM_SAFETY_FAULT_CMD_FLIP            /* the next n command frames (the 134-byte session signature) arrive with byte `arg` XOR 0xFF */
} np_sim_safety_fault_t;
void np_sim_safety_inject(np_sim_safety_fault_t what, uint32_t n, uint32_t arg);

/* What the part is doing, for scenarios and the inspector. */
typedef struct {
    bool     attached;
    bool     held_in_reset;         /* the independent watchdog expired: the MCU is in reset, every enable line disabled */
    uint32_t iwdg_resets;
    uint32_t iterations;
    uint32_t spi_overruns;
    uint32_t spi_discarded;
    uint32_t heartbeat_frames;      /* heartbeat transfers the hub clocked into the MCU: how often the hub beat, on whichever clock it keeps */
    uint16_t lines_enabled_mask;    /* bit n set: the line is LOW (stimulation enabled); n indexes np_sim_safety_line_name */
    uint16_t last_reply_granted;
    uint8_t  last_reply_status;
    uint8_t  last_reply_fault_slot;
    uint32_t nv_programs;           /* double-word programs that landed in this process: how full the log's live page is */
    uint8_t  latch_status;          /* the MCU's raw fault latch (np_fault_latch.c): a test's view of the part, not the SHDR report */
    uint8_t  latch_slot;
    uint32_t latch_count;           /* the raw transition count, 32-bit like the firmware's (OI-UINT16-01) */
} np_sim_safety_info_t;
void        np_sim_safety_info(np_sim_safety_info_t *out);
const char *np_sim_safety_line_name(uint8_t line);
bool        np_sim_safety_line_enabled(uint8_t line);

/* The label every module's result carries for the safety MCU: "in_loop" once attached, "not_in_loop" otherwise (REQ-SIMFW-07). */
const char *np_sim_safety_label(void);

#ifdef __cplusplus
}
#endif
#endif
