/*
 * What the EEG kit's program (firmware/eeg_kit) needs from ST's Bluetooth LE library, and nothing more. The other side of it, a C file
 * over that library, IS NOT WRITTEN, and the library is not in this repository.
 *
 * NEVER RUN ON A CHIP. Nobody wears the kit before the human safety review. Resistors, not this program, protect the wearer.
 *
 * THE LICENCE. ST gives the LE host and the link layer only as compiled libraries, in STM32CubeWBA and stm32-mw-wpan, under its
 * SLA0044 (Rev 6 read, October 2025): use on ST's own processors only, no open-source terms may be put on it, and downloading it
 * accepts it. That is not a permissive licence, so a person has to accept it before anyone downloads or commits it (OI-FWHUB-74).
 *
 * HOW IT JOINS. Build this crate with `--features st-radio`. Rust calls these functions from its one loop, never from an interrupt.
 * The C file:
 *   - calls ST's start-up for the LE host as a peripheral, with one connection, and runs its background work in np_kit_radio_run();
 *   - offers one GATT service with the two characteristics of common/npps/constants.json, EEG_KIT_WRITE_ID and
 *     EEG_KIT_NOTIFY_ID: one whole message for each write, one for each notification;
 *   - forwards the two interrupts below to the library, and gives the radio the highest priority;
 *   - asks for the largest ATT_MTU, which is 517; a link of less than 74 bytes a message is refused by the program;
 *   - prints and stores nothing. The library's trace output stays off: a message in a log is still the wearer's (CLAUDE.md §5.1).
 * It never sees anything readable. Every message is sealed, or a step of the pairing or of the session start, before it gets here, and
 * Bluetooth's own encryption is not relied on.
 */
#ifndef NP_KIT_RADIO_H
#define NP_KIT_RADIO_H

#include <stdint.h>

/* Start the radio and be findable. 0: done. Anything else: no radio, and the kit shows a fault. */
int32_t np_kit_radio_start(void);

/* The library's background work. Called on every pass, many times in a millisecond; must return at once. */
void np_kit_radio_run(void);

/* The longest message that would be taken now; 0 when the queue is full or nobody is connected. */
uint16_t np_kit_radio_room(void);

/* The longest message the link carries (ATT_MTU less 3); 0 when nobody is connected. */
uint16_t np_kit_radio_limit(void);

/* Queue one notification. The bytes are copied before this returns. 0: taken. */
int32_t np_kit_radio_send(const uint8_t *message, uint16_t length);

/* The next event, oldest first. A write is copied into `buffer`; one longer than `capacity` is dropped whole. */
#define NP_KIT_RADIO_NOTHING 0
#define NP_KIT_RADIO_UP      1
#define NP_KIT_RADIO_DOWN    2
#define NP_KIT_RADIO_MESSAGE 3
int32_t np_kit_radio_next(uint8_t *buffer, uint16_t capacity, uint16_t *length);

/* Interrupts the program's table hands over: the 2.4 GHz radio's (66), and the unused HASH line (61), for the library's lower-priority
 * work. Check the second against the library's own configuration file. */
void np_kit_radio_irq(void);
void np_kit_radio_low_irq(void);

#endif /* NP_KIT_RADIO_H */
