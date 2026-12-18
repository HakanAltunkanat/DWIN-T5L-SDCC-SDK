#include "dgus_protocol.h"
extern uint8_t dgus_touch_paused;
extern uint8_t dgus_touch_release_count;
#include "dgus_vp.h"
#include "t5l_uart2.h"
#include "t5l_timer2.h"

#define CRC_BYTES (DGUS_CRC_ENABLED ? 2u : 0u)
#define MAX_READ_WORDS ((255u - 4u - CRC_BYTES) / 2u)
static __xdata uint8_t rx[258];
static __xdata uint8_t tx[258];
static uint16_t position, expected, tx_length;
static uint16_t last_byte_ms, last_touch_ms;
static uint8_t pending_tx, pending_touch, clear_touch;
volatile uint16_t dgus_crc_errors = 0;
volatile uint16_t dgus_frame_errors = 0;
volatile uint16_t dgus_vp_errors = 0;
volatile uint16_t dgus_rx_overflows = 0;

/**
 * @brief Add the DGUS header and optional CRC to payload_length bytes in the reply buffer, then mark the frame pending transmission.
 */
static void finish_reply(uint16_t payload_length)
{
    uint16_t crc = 0;
    tx[0] = 0x5A;
    tx[1] = 0xA5;
    tx[2] = (uint8_t)(payload_length + CRC_BYTES);
#if DGUS_CRC_ENABLED
    crc = dgus_crc16(tx + 3, payload_length);
    tx[3 + payload_length] = (uint8_t)crc;
    tx[4 + payload_length] = (uint8_t)(crc >> 8);
#else
    (void)crc;
#endif
    tx_length = payload_length + CRC_BYTES + 3u;
    pending_tx = 1;
}

/**
 * @brief Read words consecutive 16-bit VPs starting at vp and prepare a 0x83 reply. Return one on success or zero on VP access failure.
 */
static uint8_t make_read_reply(uint16_t vp, uint8_t words)
{
    uint16_t word;
    uint16_t i;
    tx[3] = 0x83;
    tx[4] = (uint8_t)(vp >> 8);
    tx[5] = (uint8_t)vp;
    tx[6] = words;
    for (i = 0; i < words; i++)
    {
        if (dgus_read_vp16(vp + i, &word) != DGUS_VP_OK)
        {
            dgus_vp_errors++;
            return 0;
        }
        tx[7 + 2*i] = (uint8_t)(word >> 8);
        tx[8 + 2*i] = (uint8_t)word;
    }
    finish_reply(4u + 2u*words);
    return 1;
}

/**
 * @brief Validate the complete received frame and execute its 0x82 write or 0x83 read request. Record protocol, CRC and VP errors in counters.
 */
static void handle_frame(void)
{
    uint16_t crc = 0;
    uint16_t vp, bytes;
    uint8_t words;
#if DGUS_CRC_ENABLED
    crc = (uint16_t)rx[expected-2] | ((uint16_t)rx[expected-1] << 8);
    if (dgus_crc16(rx+3, rx[2]-2u) != crc)
    {
        dgus_crc_errors++;
        return;
    }
#else
    (void)crc;
#endif
    vp = ((uint16_t)rx[4] << 8) | rx[5];
    if (rx[3] == 0x82)
    {
        bytes = rx[2] - 3u - CRC_BYTES;
        if (bytes == 0 || (uint32_t)vp + (bytes+1u)/2u > 0x10000UL)
        {
            dgus_frame_errors++;
            return;
        }
#if !DGUS_CRC_ENABLED
        /* Same no-CRC upgrade-command quirk as the supplied Keil source. */
        if (vp == 0x0006u && bytes >= 2u)
            rx[7] = 0xA5;
#endif
        if (dgus_write_vp_bytes(vp, rx+6, bytes) != DGUS_VP_OK)
        {
            dgus_vp_errors++;
            return;
        }
#if DGUS_WRITE_ACK_ENABLED
        tx[3] = 0x82;
        tx[4] = 0x4F;
        tx[5] = 0x4B;
        finish_reply(3);
#endif
    }
    else if (rx[3] == 0x83)
    {
        if (rx[2] != 4u + CRC_BYTES)
        {
            dgus_frame_errors++;
            return;
        }
        words = rx[6];
        if (!words || words > MAX_READ_WORDS || (uint32_t)vp+words > 0x10000UL)
        {
            dgus_frame_errors++;
            return;
        }
        make_read_reply(vp, words);
    }
    else
        dgus_frame_errors++;
}

/**
 * @brief Clear GUI touch metadata before its marker. Leave cleanup pending on VP failure so the next poll can retry.
 */
static void release_touch(void)
{
    /* Release marker last so the GUI cannot publish over half-cleared metadata. */
    if (dgus_write_vp16(0x0F01, 0) == DGUS_VP_OK &&
        dgus_write_vp16(0x0F00, 0) == DGUS_VP_OK)
    {
        clear_touch = 0;
        dgus_touch_release_count++;
    }
    else
        dgus_vp_errors++;
}

/**
 * @brief Try to queue the pending reply and finish touch cleanup. Return one when complete, or zero when a later poll must retry.
 */
static uint8_t flush_reply(void)
{
    if (pending_tx)
    {
        if (uart2_queue(tx,tx_length) != UART2_OK)
            return 0;
        pending_tx = 0;
        if (pending_touch)
        {
            pending_touch = 0;
            clear_touch = 1;
        }
    }
    if (clear_touch)
    {
        release_touch();
        if (clear_touch)
            return 0;
    }
    return 1;
}

/**
 * @brief Inspect the GUI touch mailbox and prepare an upload when enabled. Reject invalid ranges and request mailbox cleanup.
 */
static void poll_touch(void)
{
#if DGUS_TOUCH_UPLOAD_ENABLED
    uint16_t marker, metadata, vp;
    uint8_t words;
    if (dgus_touch_paused)return;
    if (dgus_read_vp16(0x0F00, &marker) != DGUS_VP_OK)
        return;
    if ((uint8_t)(marker >> 8) != 0x5A)
        return;
    if (dgus_read_vp16(0x0F01, &metadata) != DGUS_VP_OK)
        return;
    vp = ((marker & 0xFFu) << 8) | (metadata >> 8);
    words = (uint8_t)metadata;
    if (!words || words > MAX_READ_WORDS || (uint32_t)vp+words > 0x10000UL)
    {
        dgus_frame_errors++;
        clear_touch = 1;
        return;
    }
    if (make_read_reply(vp,words))
        pending_touch = 1;
#endif
}

/**
 * @brief Reset this channel's parser, pending reply state, timestamps and diagnostic counters. Does not initialize the UART hardware.
 */
void dgus_protocol_init(void)
{
    position = expected = tx_length = 0;
    last_byte_ms = last_touch_ms = timer2_get_ms();
    pending_tx = pending_touch = clear_touch = 0;
    dgus_crc_errors = dgus_frame_errors = dgus_vp_errors = dgus_rx_overflows = 0;
}

/**
 * @brief Consume received bytes, recover from frame timeouts/overflow, dispatch one complete frame and retry pending replies. Main-loop only.
 */
void dgus_protocol_poll(void)
{
    uint8_t byte;
    uint16_t now = timer2_get_ms();
    if (uart2_take_rx_overflow())
    {
        position = expected = 0;
        dgus_rx_overflows++;
    }
    if (position && (uint16_t)(now-last_byte_ms) >= DGUS_FRAME_TIMEOUT_MS)
    {
        position = expected = 0;
        dgus_frame_errors++;
    }
    if (!flush_reply())
        return;
    while (uart2_read_byte(&byte))
    {
        last_byte_ms = now;
        if (position == 0)
        {
            if (byte == 0x5A)
                rx[position++] = byte;
        }
        else if (position == 1)
        {
            if (byte == 0xA5)
                rx[position++] = byte;
            else
                position = byte == 0x5A ? 1u : 0u;
        }
        else if (position == 2)
        {
            if (byte < 3u + CRC_BYTES)
            {
                position = 0;
                dgus_frame_errors++;
            }
            else
            {
                rx[position++] = byte;
                expected = (uint16_t)byte + 3u;
            }
        }
        else
        {
            rx[position++] = byte;
            if (position == expected)
            {
                handle_frame();
                position = 0;
                flush_reply();
                return;
            }
        }
    }
    if ((uint16_t)(now-last_touch_ms) >= 1u)
    {
        last_touch_ms = now;
        poll_touch();
        flush_reply();
    }
}



