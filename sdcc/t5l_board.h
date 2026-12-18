#ifndef DWIN_T5L_BOARD_H
#define DWIN_T5L_BOARD_H
/* Keil INIT_CPU + PORT_Init settings, without starting timers/UART/interrupts. */
/**
 * @brief Apply the board's interrupt, port latch, timer-mode, pin-multiplexing and output-mode defaults. Call before SDK services; UARTs are initialized separately.
 */
void t5l_board_init(void);
#endif

