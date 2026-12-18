#include "t5l_timer2.h"
#include "t5l_regs.h"

/* Internal RAM: ISR does not access XDATA or call any shared functions. */
volatile __data uint16_t timer2_ms = 0;

/**
 * @brief Reset the millisecond counter, configure and start Timer2, and enable its interrupt and global interrupts.
 */
void timer2_init(void)
{
    EA = 0;
    ET2 = 0;
    TR2 = 0;
    timer2_ms = 0;

    /* Same configuration and first interval as Keil sys.c T2_Init. */
    T2CON = 0x70;
    TH2 = 0x00;
    TL2 = 0x00;
    TRL2H = 0xBC;
    TRL2L = 0xCD;

    /* Clear any pending flag before enabling the new interrupt. */
    TF2 = 0;
    ET2 = 1;
    TR2 = 1;
    EA = 1;
}

/**
 * @brief Return an atomic snapshot of the 16-bit millisecond counter while restoring the caller's global interrupt state. Wraps every 65536 ms.
 */
uint16_t timer2_get_ms(void)
{
    uint16_t snapshot;
    __bit saved_ea;

    saved_ea = EA;
    EA = 0;
    snapshot = timer2_ms;
    EA = saved_ea;
    return snapshot;
}

/* Keil: interrupt 5. The fixed vector at 0x002B LJMPs here.
 * No declaration in main's header: avoid generating a second relocated IVT.
 * SDCC generates register save/restore and RETI, not a normal RET. */
/**
 * @brief Clear Timer2 overflow and increment the millisecond counter. Entered through the fixed hardware vector; do not call directly.
 */
void timer2_isr(void) __interrupt(5)
{
    TF2 = 0;
    timer2_ms++;
}

