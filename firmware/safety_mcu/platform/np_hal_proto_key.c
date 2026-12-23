/*
 * NeurOne Safety MCU — SW-01 Platform Layer: protocol-key action input
 * Target: STM32G071 (Cortex-M0+, 64 MHz), bare metal
 * Document: NP-FW-HUB-001 §7.3; the principal's ruling of 2026-12-09
 *           (OI-FWHUB-48); built under OI-FWHUB-49
 *
 * Implements np_hal_proto_key_action(), declared in np_safety_hal.h: whether the
 * physical action at the helmet that opens the protocol-key enrolment window is
 * being made.  The ruling requires the safety MCU to sense it on its own input,
 * never on the hub's report, so a misbehaving hub cannot open the window.
 *
 * ── NO PIN IS NAMED, SO THIS RETURNS false ──────────────────────────────────
 * Which control the action is (a button, a long press of an existing one, a
 * contact) and which STM32G071 pin it reaches are not decided: the pin map in
 * np_hal_pin.c has no such line, and choosing one is EE work, not firmware.
 * Until a line is named this returns false always, so the window never opens on
 * a device and no protocol key can be enrolled.  That fails closed: with no key
 * enrolled every session faults NP_FAULT_SLOT_UNPROV and nothing is granted.
 * The simulator's HAL (platform_sim/src/np_sim_safety_hal.c) drives the action
 * from its test harness, which is how the rest of np_proto_keys.c is exercised.
 *
 * When a pin is named: configure it in np_hal_gpio_init() as an input with the
 * pull that makes "not pressed" read inactive, read it here, and debounce it here.
 * The debounce is required, not tidiness: np_proto_keys.c opens a window on every
 * rising edge it sees, so a contact that bounces after a key was accepted would
 * open a second window, and "one key per action" would no longer hold.
 *
 * IEC 62304 Class C — MISRA C:2012.  C11, no GNU extensions.
 */

#include "np_hal_internal.h"

bool np_hal_proto_key_action(void)
{
    return false;
}
