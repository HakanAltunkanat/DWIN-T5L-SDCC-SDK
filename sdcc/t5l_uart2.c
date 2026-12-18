#include "t5l_uart2.h"
#include "t5l_regs.h"
volatile __data uint8_t uart2_rx_activity;
#define RX_MASK 1023u
#define TX_MASK 511u
volatile __xdata uint8_t uart2_rx_buffer[1024];
volatile __xdata uint8_t uart2_tx_buffer[512];
volatile __data uint16_t uart2_rx_head = 0;
volatile __data uint16_t uart2_rx_tail = 0;
volatile __data uint16_t uart2_tx_head = 0;
volatile __data uint16_t uart2_tx_tail = 0;
volatile __data uint8_t uart2_rx_overflow = 0;
volatile __data uint8_t uart2_tx_busy = 0;

/**
 * @brief Reset UART2 buffers and configure the board's 115200-baud 8N1 mode. Enable UART2 interrupts without changing global interrupt enable.
 */
void uart2_init(void)
{
    ES0 = 0;
    uart2_rx_head = uart2_rx_tail = 0;
    uart2_tx_head = uart2_tx_tail = 0;
    uart2_rx_overflow = uart2_tx_busy = 0;
    uart2_rx_activity=0;
    MUX_SEL |= 0x40;
    P0MDOUT &= 0xCF;
    P0MDOUT |= 0x10;
    PCON &= 0x7F;
    ADCON = 0x80;
    SCON0 = 0x50;
    SREL0H = 0x03;
    SREL0L = 0xE4;
    ES0 = 1;
}

/**
 * @brief Queue length bytes atomically as a packet in the UART2 TX ring. Require a valid data buffer and length 1..511; return UART2_OK, UART2_FULL or UART2_BAD_LENGTH.
 */
uint8_t uart2_queue(const uint8_t *data, uint16_t length)
{
    uint16_t head, available, i;
    __bit saved_ea;
    if (length == 0 || length > TX_MASK)
        return UART2_BAD_LENGTH;
    saved_ea = EA;
    EA = 0;
    head = uart2_tx_head;
    available = (uart2_tx_tail - head - 1u) & TX_MASK;
    EA = saved_ea;
    if (length > available)
        return UART2_FULL;
    /* Single producer: unpublished bytes cannot be read by ISR yet.
     * Interrupts stay enabled while a whole packet is copied. */
    for (i = 0; i < length; i++)
    {
        uart2_tx_buffer[head] = data[i];
        head = (head + 1u) & TX_MASK;
    }
    EA = 0;
    uart2_tx_head = head;
    if (!uart2_tx_busy)
    {
        uart2_tx_busy = 1;
        TI0 = 1;
    }
    EA = saved_ea;
    return UART2_OK;
}

/**
 * @brief Remove one UART2 RX byte into a valid value pointer. Return one if available or zero if empty; preserve global interrupt state.
 */
uint8_t uart2_read_byte(uint8_t *value)
{
    uint16_t tail;
    uint8_t byte;
    __bit saved_ea = EA;
    EA = 0;
    tail = uart2_rx_tail;
    if (tail == uart2_rx_head)
    {
        EA = saved_ea;
        return 0;
    }
    byte = uart2_rx_buffer[tail];
    uart2_rx_tail = (tail + 1u) & RX_MASK;
    EA = saved_ea;
    *value = byte;
    return 1;
}

/**
 * @brief Take and clear UART2 overflow. Discard buffered RX data when overflow occurred; return the previous overflow flag.
 */
uint8_t uart2_take_rx_overflow(void)
{
    uint8_t overflow;
    __bit saved_ea = EA;
    EA = 0;
    overflow = uart2_rx_overflow;
    if (overflow)
    {
        uart2_rx_tail = uart2_rx_head;
        uart2_rx_overflow = 0;
    }
    EA = saved_ea;
    return overflow;
}

/**
 * @brief Handle UART2 receive/transmit flags, buffer RX bytes, mark overflow and drain queued TX bytes. Hardware interrupt handler; do not call directly.
 */
void uart2_isr(void) __interrupt(4)
{
    uint16_t next;
    uint8_t value;
    if (RI0)
    {
        RI0 = 0;
        uart2_rx_activity=1;
        value = SBUF0;
        next = (uart2_rx_head + 1u) & RX_MASK;
        if (next == uart2_rx_tail)
            uart2_rx_overflow = 1;
        else
        {
            uart2_rx_buffer[uart2_rx_head] = value;
            uart2_rx_head = next;
        }
    }
    if (TI0)
    {
        TI0 = 0;
        if (uart2_tx_tail != uart2_tx_head)
        {
            SBUF0 = uart2_tx_buffer[uart2_tx_tail];
            uart2_tx_tail = (uart2_tx_tail + 1u) & TX_MASK;
        }
        else
            uart2_tx_busy = 0;
    }
}

