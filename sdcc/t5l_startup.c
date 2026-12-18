/*
 * Early hardware setup for the SDCC mcs51 runtime.
 * Reference: supplied STARTUP_M5.A51 and ASIC guide section 3.1.
 * This is the hardware hook, not a complete DWIN boot image.
 */
#include "t5l_regs.h"

/*
 * SDCC calls this function before initializing C global/static variables.
 * Do not use initialized globals or call application functions here.
 */
/**
 * @brief Configure T5L memory pages and essential hardware before C globals are initialized. Return zero so SDCC continues normal runtime initialization; do not access initialized globals here.
 */
unsigned char __sdcc_external_startup(void)
{
    /* Keep interrupts disabled while runtime and application are prepared. */
    IEN0 = 0x00;
    IEN1 = 0x00;
    IEN2 = 0x00;
    IEN3 = 0x00;

    /* Match the supplied Keil startup's memory configuration. */
    PAGESEL   = 0x01;
    D_PAGESEL = 0x02;
    CKCON     = 0x00;
    DPC       = DWIN_DPC_FIXED;

    /* Configure Timer2 without starting it or enabling its interrupt. */
    T2CON = 0x70;

    /* Match sample: UART2/3 pin functions enabled, watchdog disabled. */
    MUX_SEL = 0x60;

    /* Release the DGUS memory interface. */
    RAMMODE = 0x00;

    /* Zero tells SDCC to continue normal C variable initialization. */
    return 0;
}

