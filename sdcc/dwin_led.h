#ifndef DWIN_LED_H
#define DWIN_LED_H
#include <stdint.h>
/* Board LED mapping from the new Keil reference (Dwin_T5L1H.h).
 * Active HIGH: init configures output and leaves that LED OFF.
 * set(0)=OFF, set(nonzero)=ON. Each call affects only its own pin.
 * Call after t5l_board_init; no automatic SDK initialization. */
#define DWIN_RED_LED_PORT 2u
#define DWIN_RED_LED_PIN  6u
#define DWIN_GREEN_LED_PORT 2u
#define DWIN_GREEN_LED_PIN  7u
/**
 * @brief Configure P2.6 as the active-high red LED output and leave it off without changing other port bits.
 */
void dwin_red_led_init(void);
/**
 * @brief Set the red LED off for zero or on for any nonzero on value. Initialize its pin first.
 */
void dwin_red_led_set(uint8_t on);
/**
 * @brief Configure P2.7 as the active-high green LED output and leave it off without changing other port bits.
 */
void dwin_green_led_init(void);
/**
 * @brief Set the green LED off for zero or on for any nonzero on value. Initialize its pin first.
 */
void dwin_green_led_set(uint8_t on);

/* Optional P0.4 waveform primitive. Counts are NOP loop counts, NOT ns.
 * Board/oscilloscope calibration is required before calling this a WS2812
 * driver. Returns BUSY if UART2 owns P0.4; no automatic pin remapping. */
/**
 * @brief Emit length bytes MSB-first on P0.4 using supplied high/low loop counts. Mask interrupts during output; return zero or argument/busy error. Not a calibrated WS2812 driver.
 */
uint8_t dwin_led_stream(const uint8_t *bytes,uint16_t length,uint8_t zero_high,uint8_t one_high,uint8_t low);
#endif

