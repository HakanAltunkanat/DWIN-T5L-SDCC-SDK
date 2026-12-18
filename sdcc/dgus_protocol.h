#ifndef DWIN_DGUS_PROTOCOL_H
#define DWIN_DGUS_PROTOCOL_H
#include <stdint.h>
/* Defaults match Keil Parameter_Config.h UART2 settings. */
#ifndef DGUS_CRC_ENABLED
#define DGUS_CRC_ENABLED 1
#endif
#ifndef DGUS_WRITE_ACK_ENABLED
#define DGUS_WRITE_ACK_ENABLED 1
#endif
#ifndef DGUS_TOUCH_UPLOAD_ENABLED
#define DGUS_TOUCH_UPLOAD_ENABLED 1
#endif
#define DGUS_FRAME_TIMEOUT_MS 100u
/**
 * @brief Reset this channel's parser, pending reply state, timestamps and diagnostic counters. Does not initialize the UART hardware.
 */
void dgus_protocol_init(void);
/**
 * @brief Consume received bytes, recover from frame timeouts/overflow, dispatch one complete frame and retry pending replies. Main-loop only.
 */
void dgus_protocol_poll(void);
/**
 * @brief Calculate CRC-16 with initial value 0xFFFF and polynomial 0xA001 over length bytes of data. Return the CRC; transmit its low byte first.
 */
uint16_t dgus_crc16(const uint8_t *data, uint16_t length);
#endif

