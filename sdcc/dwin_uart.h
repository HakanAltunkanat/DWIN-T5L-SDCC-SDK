#ifndef DWIN_UART_H
#define DWIN_UART_H
#include <stdint.h>
#include "dwin_config.h"
#define DWIN_UART_OK 0u
#define DWIN_UART_FULL 1u
/* Port numbers are 2..5. 8N1. Main only; whole packet or no packet.
 * Init is opt-in, no other channel is enabled. UART4/5 use P0.0/P0.1
 * for RS485 direction as in Keil; user selects whether to drive DE. */
/**
 * @brief Configure port 2..5 at baud in 8N1 mode, clear its buffers and enable its interrupts. Preserve global interrupt state. Return zero or argument/range error.
 */
uint8_t dwin_uart_init(uint8_t port,uint32_t baud);
/**
 * @brief Queue an entire packet on an initialized port 2..5 or leave its buffer unchanged. Return the channel queue status; data must remain valid during the call. Main-loop only.
 */
uint8_t dwin_uart_queue(uint8_t port,const uint8_t *data,uint16_t length);
/**
 * @brief Copy one buffered byte into value. Return one when read, or zero for empty, disabled or invalid port/pointer. Main-loop only.
 */
uint8_t dwin_uart_read(uint8_t port,uint8_t *value);
/**
 * @brief Take and clear the selected UART overflow flag, discarding its buffered RX bytes after overflow. Return nonzero if overflow occurred; invalid ports return zero.
 */
uint8_t dwin_uart_overflow(uint8_t port);
/**
 * @brief Enable or disable automatic direction control on UART4 or UART5. Return zero or argument/busy error; does not immediately change the direction pin.
 */
uint8_t dwin_uart_rs485(uint8_t port,uint8_t enabled);
/**
 * @brief Atomically take and clear the selected UART receive-activity flag, including activity during overflow. Return zero for no event or invalid port.
 */
uint8_t dwin_uart_rx_event(uint8_t port); /* coalesced activity, even if RX full */
#endif

