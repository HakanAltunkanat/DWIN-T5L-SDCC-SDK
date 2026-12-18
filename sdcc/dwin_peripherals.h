#ifndef DWIN_PERIPHERALS_H
#define DWIN_PERIPHERALS_H
#include <stdint.h>
#include "dwin_config.h"
#define DWIN_TIMER_COUNT 8u
/* All APIs main-loop only. Timeouts are bounded polling budgets, not ms. */
/**
 * @brief Poll vp until all mask bits clear, an access fails, or budget iterations expire. Return zero or an access/timeout error.
 */
uint8_t dwin_wait_vp_clear(uint16_t vp,uint16_t mask,uint16_t budget);
/**
 * @brief Request the GUI page number and wait for the command marker to clear. Return zero or a VP/timeout error.
 */
uint8_t dwin_page_change(uint16_t page);
/**
 * @brief Enable or disable the touch control identified by page, type and id. Return zero or a VP/timeout error.
 */
uint8_t dwin_touch_switch(uint16_t page,uint8_t type,uint8_t id,uint8_t enabled);
/**
 * @brief Read channel 0..7 from the GUI ADC VP into value. Return zero or an argument/VP error; does not trigger a conversion.
 */
uint8_t dwin_adc_read(uint8_t channel,uint16_t *value);
/**
 * @brief Initialize PWM channel 0 or 1 with a nonzero period and cache it for duty calculations. Return a status; period uses hardware units.
 */
uint8_t dwin_pwm_init(uint8_t channel,uint16_t period);
/**
 * @brief Set channel 0 or 1 duty to percent (0..100), using its cached period. Return zero or an argument/VP error.
 */
uint8_t dwin_pwm_set(uint8_t channel,uint8_t percent);
/**
 * @brief Configure a supported GPIO pin as output for nonzero output, or input for zero. Return zero or DWIN_E_ARGUMENT; pin multiplexing is caller-owned.
 */
uint8_t dwin_gpio_mode(uint8_t port,uint8_t pin,uint8_t output);
/**
 * @brief Read a supported GPIO pin into value as zero or one. Return zero or DWIN_E_ARGUMENT.
 */
uint8_t dwin_gpio_read(uint8_t port,uint8_t pin,uint8_t *value);
/**
 * @brief Drive a supported GPIO pin low for zero value or high otherwise. Return zero or DWIN_E_ARGUMENT; configure output mode first.
 */
uint8_t dwin_gpio_write(uint8_t port,uint8_t pin,uint8_t value);
/**
 * @brief Enable or disable the hardware watchdog using the enabled flag. Does not schedule watchdog feeding.
 */
void dwin_watchdog_enable(uint8_t enabled);
/**
 * @brief Issue the hardware watchdog feed request. Call often enough for the configured watchdog period.
 */
void dwin_watchdog_feed(void);
/* Timers expire once, like Keil get_time_out_flag. Poll SDK regularly;
 * missed intervals longer than 65535 ms cannot be reconstructed. */
/**
 * @brief Start or replace software timer id (0..7) with duration ms. Return zero or an argument error; zero duration expires at the next check.
 */
uint8_t dwin_timer_start(uint8_t id,uint16_t ms);
/**
 * @brief Disable software timer id (0..7). Return zero or an argument error.
 */
uint8_t dwin_timer_stop(uint8_t id);
/**
 * @brief Return one once when the selected software timer expires, then disable it. Return zero for invalid, stopped or pending timers.
 */
uint8_t dwin_timer_expired(uint8_t id);
/**
 * @brief Subtract elapsed Timer2 milliseconds from enabled software timers. Poll regularly; a full 16-bit tick wrap cannot be reconstructed.
 */
void dwin_timers_poll(void);
/**
 * @brief Disable all software timers and synchronize their time base with Timer2. Does not start hardware timers.
 */
void dwin_timers_init(void);
/**
 * @brief Block for ms using Timer2 ticks without polling SDK services. Return zero, or DWIN_E_DISABLED if Timer2/global interrupts are disabled.
 */
uint8_t dwin_delay_ms(uint16_t ms);
/* Approximate software delay, as Keil delay_us. Not calibrated for pulses. */
/**
 * @brief Execute an approximate software delay requested in us. Timing depends on clock and generated code; not calibrated for precise waveforms.
 */
void dwin_delay_us(uint16_t us);
/**
 * @brief Configure and start Timer0 or Timer1 for period_us and reset its tick counter. Return zero or an argument/range error; preserve global interrupt state.
 */
uint8_t dwin_timer_hw_init(uint8_t timer,uint16_t period_us);
/**
 * @brief Stop Timer0 or Timer1 and disable its interrupt. Return zero or DWIN_E_ARGUMENT.
 */
uint8_t dwin_timer_hw_stop(uint8_t timer);
/**
 * @brief Atomically snapshot the selected hardware tick counter. Timer zero selects Timer0; all other values select Timer1. Counter wraps at 65536.
 */
uint16_t dwin_timer_hw_ticks(uint8_t timer);
/* Flash address and count are WORDS. On-chip command requires even VP,
 * even flash word address, even word count (minimum 2). Never auto-called. */
/**
 * @brief Transfer words between aligned vp and flash_word: mode 0x5A loads Flash, 0xA5 saves Flash. Addresses/count are words and must be even; return a transfer/range/argument/timeout status.
 */
uint8_t dwin_flash_transfer(uint8_t mode,uint16_t vp,uint32_t flash_word,uint16_t words);
/**
 * @brief Transfer words between vp and NOR library word address lib_word. Nonzero write saves to NOR; zero loads into VP. Return a range/VP/timeout status.
 */
uint8_t dwin_nor_transfer(uint8_t write,uint16_t lib_word,uint16_t vp,uint16_t words);
/* MDU arrays are 8-byte MSB-first signed integers, as Keil hdMAC/hdDIV. */
/**
 * @brief Run the hardware MAC on three 8-byte MSB-first signed operands and replace c with the result. Return zero or an argument/timeout error. Main-loop only.
 */
uint8_t dwin_mdu_mac64(const uint8_t *a,const uint8_t *b,uint8_t *c);
/**
 * @brief Run hardware division using 8-byte MSB-first operand buffers and replace a/b with hardware results. Reject zero in a; return zero or an argument/divide-by-zero/timeout error.
 */
uint8_t dwin_mdu_div64(uint8_t *a,uint8_t *b,const uint8_t *c);
/**
 * @brief Compare words VP words at a and b; set equal to one only if all match. Return zero even for inequality, or an argument/range/VP error.
 */
uint8_t dwin_vp_compare(uint16_t a,uint16_t b,uint16_t words,uint8_t *equal);
#endif

