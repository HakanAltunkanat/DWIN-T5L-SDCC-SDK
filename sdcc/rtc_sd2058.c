#include "rtc_sd2058.h"
#include "dgus_vp.h"
#include "dwin_config.h"
/**
 * @brief Encode decimal n as a packed BCD byte. Caller must validate its range first.
 */
static uint8_t bcd_value(uint8_t n){return (n/10u)*16u+n%10u;}
/**
 * @brief Write value to one SD2058 control register reg and return the I2C status.
 */
static uint8_t control_write(uint8_t reg,uint8_t value){return rtc_i2c_write(reg,&value,1);}
/* The SD2058 branch in the supplied source does NOT write a default date:
 * that block is commented out. Preserve this behavior. */
/**
 * @brief Handle the SD2058 startup control state and restore write protection after unlock attempts. Preserve the existing date; return an I2C status.
 */
uint8_t sd2058_init(void)
{
    uint8_t state[2],a,b,r;
    r=rtc_i2c_read(0x0F,state,2);if(r)return r;
    a=state[0];b=state[1];if(!(a&1u))return 0;
    if(a&0x84){a&=~0x84;r=control_write(0x0F,a);if(r)return r;}
    a&=~1u;
    if(b&0x80){b&=0x7F;r=control_write(0x10,b);if(r)return r;}
    r=control_write(0x10,b|0x80);
    if(!r)r=control_write(0x0F,a|0x84);
    /* Always try to restore write protection after an unlock attempt. */
    {uint8_t cleanup=control_write(0x10,b);if(!r)r=cleanup;}
    {uint8_t cleanup=control_write(0x0F,a);if(!r)r=cleanup;}
    return r;
}
/**
 * @brief Read the SD2058 calendar into time and require 24-hour mode. Return an argument, I2C or calendar-data status.
 */
uint8_t sd2058_read(rtc_time_t *time)
{
    uint8_t raw[7],r;if(!time)return DWIN_E_ARGUMENT;
    r=rtc_i2c_read(0,raw,7);if(r)return r;
    /* Keil config sets bit7 for 24-hour mode. 12-hour mode is not silently
     * interpreted as 24-hour time. */
    if(!(raw[2]&0x80))return RTC_DATA_INVALID;
    raw[2]&=0x7F;return rtc_decode(raw,time);
}
/**
 * @brief Validate and write the SD2058 calendar, then attempt to restore write protection on success or failure. Return the first write/cleanup error or validation status.
 */
uint8_t sd2058_set(const rtc_time_t *time) __reentrant
{
    uint8_t raw[7],state[2],a,b,r,cleanup;rtc_time_t decoded;
    if(!time || time->year>99 || time->month>12 || time->day>31 || time->hour>23 || time->minute>59 || time->second>59)return RTC_DATA_INVALID;
    raw[0]=bcd_value(time->second);raw[1]=bcd_value(time->minute);raw[2]=bcd_value(time->hour);
    raw[3]=0;raw[4]=bcd_value(time->day);raw[5]=bcd_value(time->month);raw[6]=bcd_value(time->year);
    r=rtc_decode(raw,&decoded);if(r)return r;raw[3]=decoded.weekday;raw[2]|=0x80;
    r=rtc_i2c_read(0x0F,state,2);if(r)return r;a=state[0];b=state[1];
    r=control_write(0x10,b|0x80);if(r)goto lock;
    r=control_write(0x0F,a|0x84);if(!r)r=rtc_i2c_write(0,raw,7);
lock:
    cleanup=control_write(0x10,b&0x7F);if(!r)r=cleanup;
    cleanup=control_write(0x0F,a&~0x84);if(!r)r=cleanup;
    return r;
}
/**
 * @brief Process a GUI time-setting request and refresh the display from SD2058. Clear the trigger only after a successful set; return an RTC/VP/I2C status.
 */
uint8_t sd2058_poll(void)
{
    uint16_t trigger,word;uint8_t r,set_result=0,data[8];rtc_time_t t;
    r=dgus_read_vp16(0x9C,&trigger);if(r)set_result=RTC_VP_ERROR;
    else if(trigger==0x5AA5){
        r=dgus_read_vp16(0x9D,&word);if(r)return RTC_VP_ERROR;t.year=word>>8;t.month=(uint8_t)word;
        r=dgus_read_vp16(0x9E,&word);if(r)return RTC_VP_ERROR;t.day=word>>8;t.hour=(uint8_t)word;
        r=dgus_read_vp16(0x9F,&word);if(r)return RTC_VP_ERROR;t.minute=word>>8;t.second=(uint8_t)word;
        set_result=sd2058_set(&t);
        if(!set_result && dgus_write_vp16(0x9C,0))set_result=RTC_VP_ERROR;
    }
    r=sd2058_read(&t);if(r)return r;
    data[0]=t.year;data[1]=t.month;data[2]=t.day;data[3]=t.weekday;
    data[4]=t.hour;data[5]=t.minute;data[6]=t.second;data[7]=0;
    if(dgus_write_vp_bytes(0x10,data,8))return RTC_VP_ERROR;
    return set_result;
}

