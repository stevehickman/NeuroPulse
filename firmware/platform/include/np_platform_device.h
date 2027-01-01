/*
 * NeurOne SW-02 Platform Layer — the device header, checked
 * Document: NP-SW-CI-001 §4.16
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Include this, not "stm32n6xx.h", in first-party code that touches a register.
 *
 * ST's header picks each peripheral's address from the state a file is compiled
 * for: RCC means RCC_S in a Secure file and RCC_NS in any other.  A file built
 * without -mcmse therefore compiles cleanly against the Non-secure addresses,
 * while this image runs in the Secure state.  This header refuses it.
 */

#ifndef NP_PLATFORM_DEVICE_H
#define NP_PLATFORM_DEVICE_H

#include "stm32n6xx.h"

#if !defined(STM32N657xx)
#error "SW-02 runs on the STM32N657: compile with STM32N657xx defined"
#endif

#if !defined(CPU_IN_SECURE_STATE)
#error "compile with NP_MAIN_CPU_FLAGS (firmware/cmake/arm-none-eabi.cmake): without -mcmse every peripheral address in this file would be the Non-secure one"
#endif

#endif /* NP_PLATFORM_DEVICE_H */
