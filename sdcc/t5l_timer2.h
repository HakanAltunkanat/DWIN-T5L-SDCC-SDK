#ifndef DWIN_T5L_TIMER2_H
#define DWIN_T5L_TIMER2_H
#include <stdint.h>

/* Startup use: configures Timer2 and enables its interrupt and global EA. */
/**
 * @brief Reset the millisecond counter, configure and start Timer2, and enable its interrupt and global interrupts.
 */
void timer2_init(void);
/* Atomic snapshot; wraps from 65535 to 0. */
/**
 * @brief Return an atomic snapshot of the 16-bit millisecond counter while restoring the caller's global interrupt state. Wraps every 65536 ms.
 */
uint16_t timer2_get_ms(void);

#endif

