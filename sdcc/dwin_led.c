#include "dwin_led.h"
#include "dwin_config.h"
#include "t5l_regs.h"
__sbit __at(0xA6) RED_LED_PIN;
__sbit __at(0xA7) GREEN_LED_PIN;
/* Single-bit port writes preserve the other LED and all other P2 pins. */
/**
 * @brief Configure P2.6 as the active-high red LED output and leave it off without changing other port bits.
 */
void dwin_red_led_init(void){RED_LED_PIN=0;P2MDOUT|=0x40;}
/**
 * @brief Set the red LED off for zero or on for any nonzero on value. Initialize its pin first.
 */
void dwin_red_led_set(uint8_t on){if(on)RED_LED_PIN=1;else RED_LED_PIN=0;}
/**
 * @brief Configure P2.7 as the active-high green LED output and leave it off without changing other port bits.
 */
void dwin_green_led_init(void){GREEN_LED_PIN=0;P2MDOUT|=0x80;}
/**
 * @brief Set the green LED off for zero or on for any nonzero on value. Initialize its pin first.
 */
void dwin_green_led_set(uint8_t on){if(on)GREEN_LED_PIN=1;else GREEN_LED_PIN=0;}

__sbit __at(0x84) LED_IO;
/**
 * @brief Execute count NOP-loop iterations for waveform timing. Counts are not calibrated time units.
 */
static void pulse_delay(uint8_t count){while(count--){__asm nop __endasm;}}
/**
 * @brief Emit length bytes MSB-first on P0.4 using supplied high/low loop counts. Mask interrupts during output; return zero or argument/busy error. Not a calibrated WS2812 driver.
 */
uint8_t dwin_led_stream(const uint8_t *bytes,uint16_t length,uint8_t zero_high,uint8_t one_high,uint8_t low)
{
    uint8_t bit,value;__bit saved;
    if(!bytes && length)return DWIN_E_ARGUMENT;
    if(MUX_SEL&0x40)return DWIN_E_BUSY;
    if(!length)return 0;
    saved=EA;EA=0;P0MDOUT|=0x10;
    while(length--){value=*bytes++;for(bit=0;bit<8;bit++){
        LED_IO=1;pulse_delay((value&0x80)?one_high:zero_high);
        LED_IO=0;pulse_delay(low);value<<=1;
    }}
    LED_IO=0;EA=saved;return 0;
}

