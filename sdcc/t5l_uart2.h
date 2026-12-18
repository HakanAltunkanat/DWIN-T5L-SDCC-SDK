#ifndef DWIN_T5L_UART2_H
#define DWIN_T5L_UART2_H
#include <stdint.h>
#define UART2_OK 0u
#define UART2_FULL 1u
#define UART2_BAD_LENGTH 2u
/**
 * @brief Reset UART2 buffers and configure the board's 115200-baud 8N1 mode. Enable UART2 interrupts without changing global interrupt enable.
 */
void uart2_init(void);
extern volatile __data uint8_t uart2_rx_activity;
/* Main only. Entire packet copied or none; never waits for hardware TX. */
/**
 * @brief Queue length bytes atomically as a packet in the UART2 TX ring. Require a valid data buffer and length 1..511; return UART2_OK, UART2_FULL or UART2_BAD_LENGTH.
 */
uint8_t uart2_queue(const uint8_t *data, uint16_t length);
/**
 * @brief Remove one UART2 RX byte into a valid value pointer. Return one if available or zero if empty; preserve global interrupt state.
 */
uint8_t uart2_read_byte(uint8_t *value);
/**
 * @brief Take and clear UART2 overflow. Discard buffered RX data when overflow occurred; return the previous overflow flag.
 */
uint8_t uart2_take_rx_overflow(void);
#endif

