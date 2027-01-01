/*
 * NeurOne SW-02 Platform Layer — how the board connects the eMMC
 * Document: NP-SW-CI-001 §4.20; NP-SW-001 REQ-SW02-29 (a)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The one place that says which SDMMC controller the eMMC is on, on which pins,
 * and which supply feeds those pins.  The boot ROM must be fused for the same
 * controller, or it and this firmware look for the card in different places.
 *
 * NOT CHOSEN (OI-FWHUB-62).  Until Electrical decides, np_emmc_init() fails before
 * it touches a register, so nothing is driven onto a pin that may carry something
 * else.
 */

#ifndef NP_BOARD_EMMC_H
#define NP_BOARD_EMMC_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NP_EMMC_CTRL_NOT_CHOSEN = 0,
    NP_EMMC_CTRL_SDMMC1,
    NP_EMMC_CTRL_SDMMC2,
} np_emmc_ctrl_t;

/* The supply of the pins.  The part keeps the pins on VDDIO2 to VDDIO5 isolated
 * until software declares that supply valid. */
typedef enum {
    NP_EMMC_IO_NOT_CHOSEN = 0,
    NP_EMMC_IO_VDD,             /* the main I/O supply: nothing to declare */
    NP_EMMC_IO_VDDIO2,
    NP_EMMC_IO_VDDIO3,
    NP_EMMC_IO_VDDIO4,
    NP_EMMC_IO_VDDIO5,
} np_emmc_io_supply_t;

/* One pin.  A zero port is "not chosen". */
typedef struct {
    char    port;               /* 'A' to 'H', 'N' to 'Q' */
    uint8_t pin;                /* 0 to 15 */
    uint8_t af;                 /* alternate function, 0 to 15 */
    uint8_t pull;               /* GPIO PUPDR code: 0 none, 1 up */
    uint8_t speed;              /* GPIO OSPEEDR code, 0 to 3 */
} np_board_pin_t;

enum { NP_EMMC_PIN_CK = 0, NP_EMMC_PIN_CMD, NP_EMMC_PIN_D0, NP_EMMC_PIN_COUNT = NP_EMMC_PIN_D0 + 8 };

typedef struct {
    np_emmc_ctrl_t      controller;
    np_emmc_io_supply_t io_supply;
    /* The board guarantees that io_supply is up, at 3.3 V, before the part leaves reset,
     * and stays up: the boot ROM reads the card before any of this code runs.  The part
     * cannot check it (ST ES0620 Rev 5, §2.2.29).  Not needed for VDD, which the part
     * itself runs from. */
    bool                io_supply_up_first;
    uint8_t             width;                      /* data lines wired: 1, 4 or 8 */
    np_board_pin_t      pins[NP_EMMC_PIN_COUNT];    /* CK, CMD, D0 to D7 */
} np_board_emmc_t;

#define NP_BOARD_EMMC_INIT  { NP_EMMC_CTRL_NOT_CHOSEN, NP_EMMC_IO_NOT_CHOSEN, false, 0U, { { 0, 0U, 0U, 0U, 0U } } }

/* The port's index, which is also its bit in RCC_AHB4ENR; -1 for no such port. */
static inline int np_board_port_index(char port)
{
    return ((port >= 'A' && port <= 'H') || (port >= 'N' && port <= 'Q')) ? (port - 'A') : -1;
}

/* The supply a pin is on, from the datasheet's pin table (DS14791 Rev 12, Table 18 and its
 * notes on p. 112; the figure on p. 137 agrees).  RM0486 p. 395 also puts PH3 to PH8 on
 * VDDIO4, and ST's driver code PB8, PB9 and PD2; the pin table puts all of them on VDD.
 * PC13 to PC15, PH0 and PH1 are on neither VDD nor a VDDIO supply: "not chosen", so
 * refused. */
static inline np_emmc_io_supply_t np_board_pin_supply(char port, uint8_t pin)
{
    switch (port) {
    case 'C': return (pin == 1U || (pin >= 6U && pin <= 12U)) ? NP_EMMC_IO_VDDIO4
                   : (pin <= 5U) ? NP_EMMC_IO_VDDIO5 : NP_EMMC_IO_NOT_CHOSEN;
    case 'E': return (pin == 4U) ? NP_EMMC_IO_VDDIO5 : NP_EMMC_IO_VDD;
    case 'H': return (pin <= 1U) ? NP_EMMC_IO_NOT_CHOSEN
                   : (pin == 2U || pin == 9U) ? NP_EMMC_IO_VDDIO4 : NP_EMMC_IO_VDD;
    case 'N': return (pin <= 12U) ? NP_EMMC_IO_VDDIO3 : NP_EMMC_IO_VDD;
    case 'O': return (pin <= 5U) ? NP_EMMC_IO_VDDIO2 : NP_EMMC_IO_VDD;
    case 'P': return NP_EMMC_IO_VDDIO2;
    default:  return NP_EMMC_IO_VDD;
    }
}

/* True only when everything the driver needs is declared and consistent. */
static inline bool np_board_emmc_ok(const np_board_emmc_t *b)
{
    if ((b->controller != NP_EMMC_CTRL_SDMMC1 && b->controller != NP_EMMC_CTRL_SDMMC2) ||
        (b->io_supply != NP_EMMC_IO_VDD && !b->io_supply_up_first) ||
        b->io_supply < NP_EMMC_IO_VDD || b->io_supply > NP_EMMC_IO_VDDIO5 ||
        (b->width != 1U && b->width != 4U && b->width != 8U)) {
        return false;
    }
    for (unsigned i = 0U; i < (unsigned)NP_EMMC_PIN_D0 + b->width; i++) {
        const np_board_pin_t *p = &b->pins[i];
        if (np_board_port_index(p->port) < 0 || p->pin > 15U || p->af > 15U ||
            p->pull > 1U || p->speed > 3U ||
            np_board_pin_supply(p->port, p->pin) != b->io_supply) {
            return false;
        }
        for (unsigned j = 0U; j < i; j++) {
            if (b->pins[j].port == p->port && b->pins[j].pin == p->pin) {
                return false;               /* one pin given two signals */
            }
        }
    }
    return true;
}

#endif /* NP_BOARD_EMMC_H */
