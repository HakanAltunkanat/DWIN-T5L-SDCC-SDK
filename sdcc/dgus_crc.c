#include "dgus_protocol.h"

/* Equivalent to the supplied Keil crc16table: init FFFF, polynomial A001.
 * CRC covers command + address + payload; low CRC byte goes on wire first. */
/**
 * @brief Calculate CRC-16 with initial value 0xFFFF and polynomial 0xA001 over length bytes of data. Return the CRC; transmit its low byte first.
 */
uint16_t dgus_crc16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFFu;
    uint8_t bit;
    while (length--)
    {
        crc ^= *data++;
        for (bit = 0; bit < 8; bit++)
        {
            if (crc & 1u)
                crc = (crc >> 1) ^ 0xA001u;
            else
                crc >>= 1;
        }
    }
    return crc;
}

