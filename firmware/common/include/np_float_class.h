/*
 * NeurOne Firmware — a finite-float test that -ffast-math cannot remove
 * Document: NP-FW-HUB-001 REQ-FWHUB-41; NP-SIM-FW-001 OI-SIMFW-31
 *
 * SW-02 (i.MX RT1062 main processor), IEC 62304 Class B: the hub control
 * program and the module libraries linked into it (pbm, hrv_biofeedback).  The
 * safety MCU (SW-01) uses no floating point and does not include this file.
 *
 * The main processor's code is built with -ffast-math, which implies
 * -ffinite-math-only: the compiler may assume that no float is NaN or
 * infinite.  It then folds isfinite() and isnan() to constants and may rewrite
 * a comparison so that its outcome for NaN is whatever condition code it
 * chose: `!(x > 0)` and `x >= lo && x <= hi` refuse NaN only under IEEE
 * comparison rules, which -ffinite-math-only suspends.  A test on the float's
 * bits is not safe either.  Apple clang -O2 -ffast-math reduces
 *     memcpy(&bits, &v, 4); return (bits & 0x7F800000) != 0x7F800000;
 * to `return 1`, because the bits came from a float it has assumed finite.
 * arm-none-eabi-gcc 13.2.1 keeps that test, but that is one compiler's
 * behaviour, not a guarantee.
 *
 * The volatile copy cuts the link.  The compiler must read the bits back and
 * cannot know what it reads, so the exponent test is always performed,
 * whatever the flags.  An all-ones exponent field is NaN or infinity: NaN in
 * any form (quiet, signalling, either sign) and both infinities are not
 * finite; zero of either sign, a denormal and the largest float are.
 *
 * A range check that must refuse NaN calls this first.
 * np_stim_xcheck_nonfinite_tests (firmware/hub_control/tests) runs this test
 * under the device's floating-point flags and fails if a compiler folds it.
 */

#ifndef NP_FLOAT_CLASS_H
#define NP_FLOAT_CLASS_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static inline bool np_float_is_finite(float v)
{
    uint32_t bits;
    (void)memcpy(&bits, &v, sizeof bits);
    volatile uint32_t opaque = bits;    /* not foldable: see above */
    return (opaque & 0x7F800000UL) != 0x7F800000UL;
}

#endif /* NP_FLOAT_CLASS_H */
