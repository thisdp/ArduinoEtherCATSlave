/*
 * ssc_bsp.h - the platform hooks the Beckhoff SSC expects (Arduino / ESP32).
 *
 * The original EL9800 port surface is not needed here: the ESC is polled from
 * loop() and the HAL serialises SPI access, so the interrupt masking macros
 * are no-ops.  The only real platform service is the microsecond timer.
 *
 * Included by ecatappl.c and ecatslv.c.
 */
#ifndef INC_SSC_BSP_H_
#define INC_SSC_BSP_H_

#include <stdint.h>

/* Called around critical sections by ecatappl.c / ecatslv.c. */
#define ENABLE_ESC_INT()   ((void)0)
#define DISABLE_ESC_INT()  ((void)0)

/* Free running microsecond counter, implemented in EthercatSlave.cpp. */
uint32_t HW_GetTimer(void);

#endif /* INC_SSC_BSP_H_ */
