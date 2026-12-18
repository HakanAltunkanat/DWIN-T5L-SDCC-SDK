#include "dwin_peripherals.h"
#include "dgus_vp.h"
#include "t5l_regs.h"
#include "t5l_timer2.h"
static uint16_t pwm_period[2]={0x2042,0x2042};
static uint16_t remaining[DWIN_TIMER_COUNT],last_timer_tick;
static uint8_t timer_enabled[DWIN_TIMER_COUNT];
static uint16_t reload0,reload1;
static volatile __xdata uint16_t ticks0,ticks1;

/**
 * @brief Poll vp until all mask bits clear, an access fails, or budget iterations expire. Return zero or an access/timeout error.
 */
uint8_t dwin_wait_vp_clear(uint16_t vp,uint16_t mask,uint16_t budget)
{
    uint16_t value;uint8_t r;
    while(budget--){r=dgus_read_vp16(vp,&value);if(r)return r;if(!(value&mask))return 0;}
    return DWIN_E_TIMEOUT;
}
/**
 * @brief Request the GUI page number and wait for the command marker to clear. Return zero or a VP/timeout error.
 */
uint8_t dwin_page_change(uint16_t page)
{
    uint8_t r=dgus_write_vp16(0x85,page);if(r)return r;
    r=dgus_write_vp16(0x84,0x5A01);if(r)return r;
    return dwin_wait_vp_clear(0x84,0xFF00,10000);
}
/**
 * @brief Enable or disable the touch control identified by page, type and id. Return zero or a VP/timeout error.
 */
uint8_t dwin_touch_switch(uint16_t page,uint8_t type,uint8_t id,uint8_t enabled)
{
    uint8_t data[8],r;
    data[0]=0x5A;data[1]=0xA5;data[2]=page>>8;data[3]=(uint8_t)page;
    data[4]=id;data[5]=type;data[6]=0;data[7]=enabled?1:0;
    r=dgus_write_vp_bytes(0xB0,data,8);if(r)return r;
    return dwin_wait_vp_clear(0xB0,0xFF00,10000);
}
/**
 * @brief Read channel 0..7 from the GUI ADC VP into value. Return zero or an argument/VP error; does not trigger a conversion.
 */
uint8_t dwin_adc_read(uint8_t channel,uint16_t *value)
{
    if(channel>=8 || !value)return DWIN_E_ARGUMENT;
    return dgus_read_vp16(0x32u+channel,value);
}
/**
 * @brief Initialize PWM channel 0 or 1 with a nonzero period and cache it for duty calculations. Return a status; period uses hardware units.
 */
uint8_t dwin_pwm_init(uint8_t channel,uint16_t period)
{
    uint8_t r;if(channel>1 || !period)return DWIN_E_ARGUMENT;
    r=dgus_write_vp16(0x87u+2u*channel,period);if(r)return r;
    r=dgus_write_vp16(0x86u+2u*channel,0x5A01);
    if(!r)pwm_period[channel]=period;return r;
}
/**
 * @brief Set channel 0 or 1 duty to percent (0..100), using its cached period. Return zero or an argument/VP error.
 */
uint8_t dwin_pwm_set(uint8_t channel,uint8_t percent)
{
    if(channel>1 || percent>100)return DWIN_E_ARGUMENT;
    return dgus_write_vp16(0x92u+channel,(uint32_t)percent*pwm_period[channel]/100u);
}
/**
 * @brief Return nonzero for supported port/pin indices: P0..P2 pins 0..7 and P3 pins 0..3.
 */
static uint8_t valid_pin(uint8_t port,uint8_t pin){return port<4 && pin<(port==3?4:8);}
/**
 * @brief Configure a supported GPIO pin as output for nonzero output, or input for zero. Return zero or DWIN_E_ARGUMENT; pin multiplexing is caller-owned.
 */
uint8_t dwin_gpio_mode(uint8_t port,uint8_t pin,uint8_t output)
{
    uint8_t mask;if(!valid_pin(port,pin))return DWIN_E_ARGUMENT;mask=1u<<pin;
    switch(port){
    case 0:if(output)P0MDOUT|=mask;else P0MDOUT&=~mask;break;
    case 1:if(output)P1MDOUT|=mask;else P1MDOUT&=~mask;break;
    case 2:if(output)P2MDOUT|=mask;else P2MDOUT&=~mask;break;
    case 3:if(output)P3MDOUT|=mask;else P3MDOUT&=~mask;break;}
    return 0;
}
/**
 * @brief Read a supported GPIO pin into value as zero or one. Return zero or DWIN_E_ARGUMENT.
 */
uint8_t dwin_gpio_read(uint8_t port,uint8_t pin,uint8_t *value)
{
    uint8_t v;if(!value || !valid_pin(port,pin))return DWIN_E_ARGUMENT;
    switch(port){case 0:v=P0;break;case 1:v=P1;break;case 2:v=P2;break;default:v=P3;break;}
    *value=(v>>pin)&1u;return 0;
}
/**
 * @brief Drive a supported GPIO pin low for zero value or high otherwise. Return zero or DWIN_E_ARGUMENT; configure output mode first.
 */
uint8_t dwin_gpio_write(uint8_t port,uint8_t pin,uint8_t value)
{
    uint8_t mask;if(!valid_pin(port,pin))return DWIN_E_ARGUMENT;mask=1u<<pin;
    switch(port){
    case 0:if(value)P0|=mask;else P0&=~mask;break;
    case 1:if(value)P1|=mask;else P1&=~mask;break;
    case 2:if(value)P2|=mask;else P2&=~mask;break;
    case 3:if(value)P3|=mask;else P3&=~mask;break;}
    return 0;
}
/**
 * @brief Enable or disable the hardware watchdog using the enabled flag. Does not schedule watchdog feeding.
 */
void dwin_watchdog_enable(uint8_t enabled){if(enabled)MUX_SEL|=2;else MUX_SEL&=0xFD;}
/**
 * @brief Issue the hardware watchdog feed request. Call often enough for the configured watchdog period.
 */
void dwin_watchdog_feed(void){MUX_SEL|=1;}
/**
 * @brief Disable all software timers and synchronize their time base with Timer2. Does not start hardware timers.
 */
void dwin_timers_init(void){uint8_t i;for(i=0;i<DWIN_TIMER_COUNT;i++){timer_enabled[i]=0;remaining[i]=0;}last_timer_tick=timer2_get_ms();}
/**
 * @brief Subtract elapsed Timer2 milliseconds from enabled software timers. Poll regularly; a full 16-bit tick wrap cannot be reconstructed.
 */
void dwin_timers_poll(void)
{
    uint8_t i;uint16_t now=timer2_get_ms(),elapsed=now-last_timer_tick;last_timer_tick=now;
    for(i=0;i<DWIN_TIMER_COUNT;i++)if(timer_enabled[i])remaining[i]=elapsed>=remaining[i]?0:remaining[i]-elapsed;
}
/**
 * @brief Start or replace software timer id (0..7) with duration ms. Return zero or an argument error; zero duration expires at the next check.
 */
uint8_t dwin_timer_start(uint8_t id,uint16_t ms){if(id>=DWIN_TIMER_COUNT)return DWIN_E_ARGUMENT;dwin_timers_poll();remaining[id]=ms;timer_enabled[id]=1;return 0;}
/**
 * @brief Disable software timer id (0..7). Return zero or an argument error.
 */
uint8_t dwin_timer_stop(uint8_t id){if(id>=DWIN_TIMER_COUNT)return DWIN_E_ARGUMENT;timer_enabled[id]=0;return 0;}
/**
 * @brief Return one once when the selected software timer expires, then disable it. Return zero for invalid, stopped or pending timers.
 */
uint8_t dwin_timer_expired(uint8_t id){if(id>=DWIN_TIMER_COUNT)return 0;dwin_timers_poll();if(timer_enabled[id] && !remaining[id]){timer_enabled[id]=0;return 1;}return 0;}
/**
 * @brief Block for ms using Timer2 ticks without polling SDK services. Return zero, or DWIN_E_DISABLED if Timer2/global interrupts are disabled.
 */
uint8_t dwin_delay_ms(uint16_t ms)
{
    uint16_t previous,now,elapsed;
    if(!EA || !ET2 || !TR2)return DWIN_E_DISABLED;
    previous=timer2_get_ms();
    while(ms){now=timer2_get_ms();elapsed=now-previous;if(elapsed){ms=elapsed>=ms?0:ms-elapsed;previous=now;}}
    return 0;
}
/**
 * @brief Execute an approximate software delay requested in us. Timing depends on clock and generated code; not calibrated for precise waveforms.
 */
void dwin_delay_us(uint16_t us)
{
    uint8_t i;while(us--){for(i=0;i<25;i++){__asm nop __endasm;}}
}
/**
 * @brief Configure and start Timer0 or Timer1 for period_us and reset its tick counter. Return zero or an argument/range error; preserve global interrupt state.
 */
uint8_t dwin_timer_hw_init(uint8_t timer,uint16_t period_us)
{
    uint32_t counts;uint16_t reload;__bit saved;
    if(timer>1 || !period_us)return DWIN_E_ARGUMENT;
    counts=(DWIN_CPU_HZ/12000UL)*(uint32_t)period_us/1000UL;
    if(!counts || counts>65535UL)return DWIN_E_RANGE;
    reload=(uint16_t)(65536UL-counts);saved=EA;EA=0;
    if(!timer){TR0=0;ET0=0;TMOD=(TMOD&0xF0)|1;reload0=reload;ticks0=0;TH0=reload>>8;TL0=reload;TF0=0;ET0=1;TR0=1;}
    else {TR1=0;ET1=0;TMOD=(TMOD&0x0F)|0x10;reload1=reload;ticks1=0;TH1=reload>>8;TL1=reload;TF1=0;ET1=1;TR1=1;}
    EA=saved;return 0;
}
/**
 * @brief Stop Timer0 or Timer1 and disable its interrupt. Return zero or DWIN_E_ARGUMENT.
 */
uint8_t dwin_timer_hw_stop(uint8_t timer){if(timer>1)return DWIN_E_ARGUMENT;if(!timer){TR0=0;ET0=0;}else{TR1=0;ET1=0;}return 0;}
/**
 * @brief Atomically snapshot the selected hardware tick counter. Timer zero selects Timer0; all other values select Timer1. Counter wraps at 65536.
 */
uint16_t dwin_timer_hw_ticks(uint8_t timer){uint16_t n;__bit saved=EA;EA=0;n=timer==0?ticks0:ticks1;EA=saved;return n;}
/**
 * @brief Reload Timer0, clear its overflow flag and increment the wrapping tick counter. Hardware interrupt handler; do not call directly.
 */
void timer0_isr(void) __interrupt(1){TH0=reload0>>8;TL0=reload0;TF0=0;ticks0++;}
/**
 * @brief Reload Timer1, clear its overflow flag and increment the wrapping tick counter. Hardware interrupt handler; do not call directly.
 */
void timer1_isr(void) __interrupt(3){TH1=reload1>>8;TL1=reload1;TF1=0;ticks1++;}
/**
 * @brief Transfer words between aligned vp and flash_word: mode 0x5A loads Flash, 0xA5 saves Flash. Addresses/count are words and must be even; return a transfer/range/argument/timeout status.
 */
uint8_t dwin_flash_transfer(uint8_t mode,uint16_t vp,uint32_t flash_word,uint16_t words)
{
    uint8_t data[8],r;
    if((mode!=0x5A && mode!=0xA5) || !words || (vp&1u) || (flash_word&1u) || (words&1u))return DWIN_E_ARGUMENT;
    if((uint32_t)vp+words>0x10000UL || flash_word>=0x40000UL || words>0x40000UL-flash_word)return DWIN_E_RANGE;
    data[0]=mode;data[1]=flash_word>>16;data[2]=flash_word>>8;data[3]=(uint8_t)flash_word;
    data[4]=vp>>8;data[5]=(uint8_t)vp;data[6]=words>>8;data[7]=(uint8_t)words;
    r=dgus_write_vp_bytes(8,data,8);if(r)return r;
    return dwin_wait_vp_clear(8,0xFF00,30000);
}
/**
 * @brief Transfer words between vp and NOR library word address lib_word. Nonzero write saves to NOR; zero loads into VP. Return a range/VP/timeout status.
 */
uint8_t dwin_nor_transfer(uint8_t write,uint16_t lib_word,uint16_t vp,uint16_t words)
{
    uint8_t r;if(!words || (uint32_t)vp+words>0x10000UL || (uint32_t)lib_word+words>0x10000UL)return DWIN_E_RANGE;
    r=dgus_write_vp16(0xB,words);if(r)return r;r=dgus_write_vp16(0xA,vp);if(r)return r;
    r=dgus_write_vp16(9,lib_word);if(r)return r;r=dgus_write_vp16(8,write?0xA500:0x5A00);if(r)return r;
    return dwin_wait_vp_clear(8,0xFF00,30000);
}
/**
 * @brief Run the hardware MAC on three 8-byte MSB-first signed operands and replace c with the result. Return zero or an argument/timeout error. Main-loop only.
 */
uint8_t dwin_mdu_mac64(const uint8_t *a,const uint8_t *b,uint8_t *c)
{
    uint8_t i;uint16_t budget=65535;if(!a||!b||!c)return DWIN_E_ARGUMENT;
    EXADR=0;for(i=0;i<8;i++)EXDATA=a[i];for(i=0;i<8;i++)EXDATA=b[i];for(i=0;i<8;i++)EXDATA=c[i];
    MAC_MODE=0xD8;while(MAC_MODE&0x80)if(!--budget)return DWIN_E_TIMEOUT;
    EXADR=0x10;for(i=0;i<8;i++)c[i]=EXDATA;return 0;
}
/**
 * @brief Run hardware division using 8-byte MSB-first operand buffers and replace a/b with hardware results. Reject zero in a; return zero or an argument/divide-by-zero/timeout error.
 */
uint8_t dwin_mdu_div64(uint8_t *a,uint8_t *b,const uint8_t *c)
{
    uint8_t i,nonzero=0;uint16_t budget=65535;if(!a||!b||!c)return DWIN_E_ARGUMENT;
    for(i=0;i<8;i++)nonzero|=a[i];if(!nonzero)return DWIN_E_DIV_ZERO;
    EXADR=0;for(i=0;i<8;i++)EXDATA=a[i];for(i=0;i<8;i++)EXDATA=b[i];for(i=0;i<8;i++)EXDATA=c[i];
    DIV_MODE=0x88;while(DIV_MODE&0x80)if(!--budget)return DWIN_E_TIMEOUT;
    EXADR=0;for(i=0;i<8;i++)a[i]=EXDATA;for(i=0;i<8;i++)b[i]=EXDATA;return 0;
}
/**
 * @brief Compare words VP words at a and b; set equal to one only if all match. Return zero even for inequality, or an argument/range/VP error.
 */
uint8_t dwin_vp_compare(uint16_t a,uint16_t b,uint16_t words,uint8_t *equal)
{
    uint16_t i,x,y;uint8_t r;if(!equal)return DWIN_E_ARGUMENT;
    if((uint32_t)a+words>0x10000UL || (uint32_t)b+words>0x10000UL)return DWIN_E_RANGE;
    *equal=0;for(i=0;i<words;i++){r=dgus_read_vp16(a+i,&x);if(r)return r;r=dgus_read_vp16(b+i,&y);if(r)return r;if(x!=y)return 0;}*equal=1;return 0;
}


