#ifndef DWIN_DGUS_VP_H
#define DWIN_DGUS_VP_H

#include <stdint.h>

#define DGUS_VP_OK              0u
#define DGUS_VP_ACK_TIMEOUT     1u
#define DGUS_VP_TRANSFER_TIMEOUT 2u
#define DGUS_VP_READBACK_MISMATCH 3u

/* Main-loop use only. Not reentrant. Returns one of the status codes above. */
/**
 * @brief Write one 16-bit VP word while preserving its neighboring word and the previous interrupt state. Return a DGUS VP status. Main-loop only.
 */
uint8_t dgus_write_vp16(uint16_t vp, uint16_t value);
/**
 * @brief Read one 16-bit VP word into a valid value pointer, preserving interrupt state. Return a DGUS VP status. Main-loop only.
 */
uint8_t dgus_read_vp16(uint16_t vp, uint16_t *value);
/* Keil Write_Dgusii_Vp_byChar equivalent. Main only: active ISRs must not
 * access the DGUS interface. Interrupts stay enabled during block transfer. */
/**
 * @brief Write length bytes from data starting at word-addressed vp. Preserve unselected neighboring bytes; return zero or an argument/range/transfer error.
 */
uint8_t dgus_write_vp_bytes(uint16_t vp, const uint8_t *data, uint16_t length);
/* Byte count, network byte order. Odd byte reads return the high byte of
 * the last word. Address bounds are checked before hardware access. */
/**
 * @brief Read length bytes from word-addressed vp into data in high-byte-first order. Return zero or an argument/range/transfer error.
 */
uint8_t dgus_read_vp_bytes(uint16_t vp, uint8_t *data, uint16_t length);
/* Keil Read/Write_Dgusii_Vp length is WORDS; buffer is 2*words bytes. */
/**
 * @brief Read words 16-bit VP words into a byte buffer in high-byte-first order. Reject counts above 32767; return the VP transfer status.
 */
uint8_t dgus_read_vp_words(uint16_t vp,uint8_t *data,uint16_t words);
/**
 * @brief Write words 16-bit VP words from a high-byte-first byte buffer. Reject counts above 32767; return the VP transfer status.
 */
uint8_t dgus_write_vp_words(uint16_t vp,const uint8_t *data,uint16_t words);

#endif

