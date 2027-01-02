/*
 * Between the kit's program (Rust, firmware/eeg_kit/src) and its radio side (C, firmware/eeg_kit/radio), which is written over ST's
 * Bluetooth LE libraries.
 *
 * NEVER RUN ON A CHIP. Nobody wears the kit before the human safety review. Resistors, not this program, protect the wearer.
 *
 * THE LICENCE. ST gives the LE host and the link layer only as compiled libraries, under its SLA0044 (Rev 6, October 2025): use on ST's
 * own processors only, and no open-source terms may be put on it. The principal accepted it on 2026-12-28 for this demonstrator kit and
 * nothing else (OI-FWHUB-74). No file of ST's is in this repository, and none may be put there: `build.rs` takes a copy from a folder.
 *
 * NOTHING READABLE COMES THIS WAY. Every message is sealed, or is a step of the pairing or of the session start, before the radio side
 * gets it (src/link.rs). Bluetooth's own pairing and encryption are refused and never relied on. The radio side prints and stores nothing.
 */
#ifndef NP_KIT_RADIO_H
#define NP_KIT_RADIO_H

#include <stdint.h>

/* ---- What the program calls, from its one loop and never from an interrupt ---- */

/* Start the radio, silent. Called once. 0: done. Anything else: no radio, and the kit shows a fault. */
int32_t np_kit_radio_start(void);

/* 1: be findable whenever nobody is connected. 0: be silent; an open connection stays. */
void np_kit_radio_visible(uint8_t wanted);

/* The library's background work. Called on every pass, many times in a millisecond. */
void np_kit_radio_run(void);

/* The longest message that will be taken now; 0 when one is still waiting, nobody is connected, or nobody listens. */
uint16_t np_kit_radio_room(void);

/* The longest message the link carries (ATT_MTU less 3); 0 when nobody is connected. */
uint16_t np_kit_radio_limit(void);

/* Send one notification. The bytes are copied before this returns. 0: taken. */
int32_t np_kit_radio_send(const uint8_t *message, uint16_t length);

/* The next event, oldest first. A write is copied into `buffer`; one longer than `capacity` is dropped whole. */
#define NP_KIT_RADIO_NOTHING 0
#define NP_KIT_RADIO_UP      1
#define NP_KIT_RADIO_DOWN    2
#define NP_KIT_RADIO_MESSAGE 3
int32_t np_kit_radio_next(uint8_t *buffer, uint16_t capacity, uint16_t *length);

/* Ask the link layer for `micros` without radio work, and wait for them, half a second at most. 0: they begin now, and
 * np_kit_radio_quiet_end() must be called before they are over. A change of the flash stops the processor, so none is made without. */
int32_t np_kit_radio_quiet(uint32_t micros);
void np_kit_radio_quiet_end(void);

/* ---- Interrupts the program's table hands over ---- */

/* The 2.4 GHz radio's (66), and the unused HASH line (61), which the link layer raises itself for its slower work. */
void np_kit_radio_irq(void);
void np_kit_radio_low_irq(void);

/* ---- What the radio side calls in the program (src/wba55.rs); the first is also called from an interrupt ---- */

/* Bytes from the chip's own random source. A source that fails starts the kit again. */
void np_kit_random(uint8_t *out, uint32_t length);
/* One block of AES-128, first byte first (FIPS 197). For the library's changing address only. */
void np_kit_aes128(const uint8_t key[16], const uint8_t in[16], uint8_t out[16]);
uint32_t np_kit_millis(void);
/* The library says it is broken. Starts the kit again; does not return. */
void np_kit_restart(void);

#endif /* NP_KIT_RADIO_H */
