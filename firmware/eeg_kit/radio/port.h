/* Between the kit's Bluetooth service (radio.c) and what ST's link layer needs of the chip (port.c). The tests have their own port. */
#ifndef NP_KIT_PORT_H
#define NP_KIT_PORT_H

#include <stdint.h>

/* The radio's clocks. 0: done. */
int32_t np_port_start(void);
/* The link layer's background work, if it has asked for any. */
void np_port_run(void);

#endif /* NP_KIT_PORT_H */
