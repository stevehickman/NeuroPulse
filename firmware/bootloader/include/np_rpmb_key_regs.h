/*
 * NeurOne Bootloader — the registers np_rpmb_key_saes.c uses, by name
 *
 * So that a host test can stand in for them.  The device build maps each name to
 * ST's register of the same name.
 */
#ifndef NP_RPMB_KEY_REGS_H
#define NP_RPMB_KEY_REGS_H

#include <stdint.h>

typedef enum {
    /* RCC */
    NP_KEY_REG_AHB3ENSR, NP_KEY_REG_AHB3ENR, NP_KEY_REG_APB4ENSR2, NP_KEY_REG_APB4ENR2,
    NP_KEY_REG_AHB3RSTSR, NP_KEY_REG_AHB3RSTCR, NP_KEY_REG_AHB3RSTR,
    /* SAES */
    NP_KEY_REG_CR, NP_KEY_REG_SR, NP_KEY_REG_DINR, NP_KEY_REG_DOUTR,
    NP_KEY_REG_KEYR0, NP_KEY_REG_KEYR1, NP_KEY_REG_KEYR2, NP_KEY_REG_KEYR3,
    NP_KEY_REG_ISR, NP_KEY_REG_ICR,
    /* BSEC */
    NP_KEY_REG_BSEC_SR, NP_KEY_REG_LOCKR, NP_KEY_REG_HDPLSR, NP_KEY_REG_HDPLCR,
    NP_KEY_REG_NEXTLR, NP_KEY_REG_EPOCHSELR,
} np_key_reg_t;

#ifdef NP_RPMB_KEY_HOST_TEST
uint32_t np_host_key_rd(np_key_reg_t reg);
void     np_host_key_wr(np_key_reg_t reg, uint32_t value);
#endif

#endif /* NP_RPMB_KEY_REGS_H */
