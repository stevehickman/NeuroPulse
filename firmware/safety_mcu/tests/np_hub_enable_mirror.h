/*
 * NeurOne — hub-side enable-word mirror (test support only)
 * See np_hub_enable_mirror.c for why this indirection exists.
 */

#ifndef NP_HUB_ENABLE_MIRROR_H
#define NP_HUB_ENABLE_MIRROR_H

#include <stdint.h>

/* The smallest and largest fixed-part electrode area of every hardware profile, milli-cm². */
void np_hub_fixed_area_range(uint16_t *min_out, uint16_t *max_out);
extern const uint16_t               NP_HUB_EN_AUDIO;

#endif /* NP_HUB_ENABLE_MIRROR_H */
