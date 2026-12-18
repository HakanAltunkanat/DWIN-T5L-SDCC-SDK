#include "t5l_board.h"
#include "t5l_regs.h"

/**
 * @brief Apply the board's interrupt, port latch, timer-mode, pin-multiplexing and output-mode defaults. Call before SDK services; UARTs are initialized separately.
 */
void t5l_board_init(void)
{
    /* Match the working Keil project's INIT_CPU. */
    IEN0 = 0x00;
    IEN1 = 0x00;
    IEN2 = 0x00;
    IP0 = 0x00;
    IP1 = 0x00;
    P0 = 0x00;
    P1 = 0x00;
    P2 = 0x00;
    P3 = 0x00;
    TMOD = 0x11;
    TCON = 0x05;

    /* Match PORT_Init. UART initialization is intentionally not called. */
    MUX_SEL = 0x00;
    PORTDRV = 0x01;
    P0MDOUT = 0x73;
    P1MDOUT = 0x00;
    P2MDOUT = 0x00;
    P3MDOUT = 0x0D;
}

