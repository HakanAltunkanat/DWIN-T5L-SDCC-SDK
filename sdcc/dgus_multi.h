#ifndef DWIN_DGUS_MULTI_H
#define DWIN_DGUS_MULTI_H
#include <stdint.h>
/* First initialize a UART, then opt in its DGUS parser. UART2 defaults to
 * CRC/ACK/upload=1/1/1; UART3=0/0/1; UART4/5=0/1/1, as Keil. */
/**
 * @brief Enable or disable DGUS parsing on port 2..5. Return zero on success, or an argument/busy error; initialize the UART separately.
 */
uint8_t dwin_dgus_enable(uint8_t port,uint8_t enabled);
/**
 * @brief Clear active DGUS channel and touch-upload state and reset the shared touch polling timestamp.
 */
void dwin_dgus_reset(void); /* no channel enabled afterwards */
/**
 * @brief Poll enabled DGUS channels and coordinate touch-event delivery and release. Call regularly from the main loop.
 */
void dwin_dgus_poll(void);
#endif

