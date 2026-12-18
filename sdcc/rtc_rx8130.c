#include "rtc_rx8130.h"
#include "t5l_timer2.h"
#include "dgus_vp.h"
#include "rtc_sd2058.h"
#include "dwin_config.h"

static uint16_t last_poll;
static uint8_t resume_pending;
static uint8_t startup_pending,default_pending;
static uint8_t rtc_type=1;
/**
 * @brief Check RX8130 validity, install the default calendar when VLF is set, and restart a stopped clock. Keep initialization pending until successful.
 */
static uint8_t startup_clock(void);
volatile uint8_t rtc_status=0xFF;
/**
 * @brief Update rtc_status and, when diagnostics are enabled, publish the status to VP 0x1100.
 */
static void report_status(uint8_t result)
{
    rtc_status=result;
#if RTC_DIAGNOSTICS_ENABLED
    if(dgus_write_vp16(0x1100,result)!=DGUS_VP_OK)rtc_status=RTC_VP_ERROR;
#endif
}
/**
 * @brief Mask and decode one BCD field into value, rejecting invalid digits and values above maximum. Return RTC_OK or RTC_DATA_INVALID.
 */
static uint8_t bcd(uint8_t raw,uint8_t mask,uint8_t maximum,uint8_t *value)
{
    raw&=mask;
    if((raw&15u)>9u || (raw>>4)>9u)return RTC_DATA_INVALID;
    *value=(raw>>4)*10u+(raw&15u);
    return *value<=maximum ? RTC_OK : RTC_DATA_INVALID;
}
/**
 * @brief Validate seven RTC register bytes, decode calendar fields and compute weekday for 2000..2099. Return RTC_OK or RTC_DATA_INVALID; pointers must be valid.
 */
uint8_t rtc_decode(const uint8_t *raw,rtc_time_t *time)
{
    static const __code uint8_t days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    uint16_t y;
    uint8_t m,limit;
    if(bcd(raw[0],0x7F,59,&time->second) || bcd(raw[1],0x7F,59,&time->minute) ||
       bcd(raw[2],0x3F,23,&time->hour) || bcd(raw[4],0x3F,31,&time->day) ||
       bcd(raw[5],0x1F,12,&time->month) || bcd(raw[6],0xFF,99,&time->year))
        return RTC_DATA_INVALID;
    if(!time->month || !time->day)return RTC_DATA_INVALID;
    limit=days[time->month-1u];
    if(time->month==2u && time->year%4u==0)limit++;
    if(time->day>limit)return RTC_DATA_INVALID;
    /* Same Gregorian branch as Keil RTC_Get_Week, for years 2000..2099. */
    y=2000u+time->year;m=time->month;
    if(m<=2){m+=12;y--;}
    time->weekday=(time->day+1u+2u*m+3u*(m+1u)/5u+y+y/4u-y/100u+y/400u)%7u;
    return RTC_OK;
}
/**
 * @brief Initialize the selected RTC driver and retry state. Publish the startup result through rtc_status; later polls retry failures.
 */
void rtc_init(void)
{
    rtc_i2c_init();
    last_poll=timer2_get_ms();
    rtc_status=0xFF;
    resume_pending=0;
    startup_pending=1;
    default_pending=0;
    if(rtc_type==2){rtc_status=sd2058_init();startup_pending=rtc_status!=0;}
    else rtc_status=startup_clock();
}
/**
 * @brief Restart the RX8130 after a calendar write and verify that STOP cleared. Return an I2C/time status; keep retry state on failure.
 */
static uint8_t resume_clock(void)
{
    uint8_t resume[2]={0,0x10},control,result;
    result=rtc_i2c_write(0x1E,resume,2);
    if(result!=RTC_OK)return result;
    result=rtc_i2c_read(0x1E,&control,1);
    if(result!=RTC_OK)return result;
    if(control&0x40u)return RTC_TIME_INVALID;
    resume_pending=0;
    return RTC_OK;
}
/* Shared Keil Init_Rtc / RTC_Set_Time register sequence. */
/**
 * @brief Write seven RX8130 calendar bytes with the required control sequence and attempt to restart the clock even after failure. Return the first relevant error.
 */
static uint8_t write_calendar(const uint8_t *raw)
{
    uint8_t config[4]={0x48,0,0x40,0x10},zero=0,result,release_result;
    result=rtc_i2c_write(0x30,&zero,1);
    if(result!=RTC_OK)return result;
    resume_pending=1;
    result=rtc_i2c_write(0x1C,config,4);
    if(result==RTC_OK)result=rtc_i2c_write(0x10,raw,7);
    release_result=resume_clock();
    return result!=RTC_OK ? result : release_result;
}
/**
 * @brief Select RTC type 1 (RX8130) or 2 (SD2058). Return zero or DWIN_E_ARGUMENT; select before rtc_init.
 */
uint8_t dwin_rtc_select(uint8_t type){if(type!=1 && type!=2)return DWIN_E_ARGUMENT;rtc_type=type;return 0;}
/**
 * @brief Read and validate the selected RTC into time. Return an argument, RTC data/time or I2C status.
 */
uint8_t dwin_rtc_read(rtc_time_t *time)
{
    uint8_t raw[7],flags,r;if(!time)return DWIN_E_ARGUMENT;
    if(rtc_type==2)return sd2058_read(time);
    r=rtc_i2c_read(0x1D,&flags,1);if(r)return r;if(flags&2u)return RTC_TIME_INVALID;
    r=rtc_i2c_read(0x10,raw,7);return r?r:rtc_decode(raw,time);
}
/**
 * @brief Validate time and write the selected RTC calendar. Year is 0..99 for 2000..2099; return the selected driver status.
 */
uint8_t dwin_rtc_set(const rtc_time_t *time)
{
    uint8_t raw[7],v[6],i,j;rtc_time_t decoded;
    if(!time)return DWIN_E_ARGUMENT;
    if(rtc_type==2)return sd2058_set(time);
    if(time->year>99 || time->month>12 || time->day>31 || time->hour>23 || time->minute>59 || time->second>59)return RTC_DATA_INVALID;
    v[0]=time->year;v[1]=time->month;v[2]=time->day;v[3]=time->hour;v[4]=time->minute;v[5]=time->second;
    for(i=0;i<6;i++){j=6u-i;if(i>=3)j--;raw[j]=(v[i]/10u)*16u+v[i]%10u;}raw[3]=0;
    if(rtc_decode(raw,&decoded))return RTC_DATA_INVALID;
    return write_calendar(raw);
}
/**
 * @brief Check RX8130 validity, install the default calendar when VLF is set, and restart a stopped clock. Keep initialization pending until successful.
 */
static uint8_t startup_clock(void)
{
    uint8_t state[2],result;
    uint8_t initial[7]={0,0,0,1,1,1,0x17};
    /* Init_Rtc reads Flag and Control0 as one continuous transaction. */
    result=rtc_i2c_read(0x1D,state,2);
    if(result!=RTC_OK)return result;
    if(state[0]&0x02u)default_pending=1;
    if(default_pending)
    {
        result=write_calendar(initial);
        if(result!=RTC_OK)return result;
        /* Keep the full initialization pending if VLF did not clear.
         * A partial write may already have cleared VLF: retain our latch. */
        result=rtc_i2c_read(0x1D,state,2);
        if(result!=RTC_OK)return result;
        if(state[0]&0x02u)return RTC_TIME_INVALID;
        default_pending=0;
    }
    else if((state[1]&0x40u) || resume_pending)
    {
        resume_pending=1;
        result=resume_clock();
        if(result!=RTC_OK)return result;
    }
    startup_pending=0;
    return RTC_OK;
}
/* Keil RTC_Set_Time: 009D=year/month, 009E=day/hour, 009F=minute/second.
 * Values in VP bytes are binary decimal values, not BCD. */
/**
 * @brief Process an RX8130 set-time request at VP 0x009C..0x009F. Validate fields, consume the request and write the calendar; return an RTC/VP/I2C status.
 */
static uint8_t set_request(void)
{
    uint16_t trigger,word;
    uint8_t i,j,values[6],raw[7];
    rtc_time_t decoded;
    if(dgus_read_vp16(0x009C,&trigger)!=DGUS_VP_OK)return RTC_VP_ERROR;
    if(trigger!=0x5AA5)return RTC_OK;
    for(i=0;i<3;i++)
    {
        if(dgus_read_vp16(0x009D+i,&word)!=DGUS_VP_OK)return RTC_VP_ERROR;
        values[2*i]=word>>8;values[2*i+1]=(uint8_t)word;
    }
    for(i=0;i<6;i++)
        if(values[i]>99u)return RTC_DATA_INVALID;
    /* Reverse calendar fields into native RTC order; Keil writes week=0. */
    for(i=0;i<6;i++)
    {
        j=6u-i;if(i>=3u)j--;
        raw[j]=(values[i]/10u)*16u+values[i]%10u;
    }
    raw[3]=0;
    if(rtc_decode(raw,&decoded)!=RTC_OK)return RTC_DATA_INVALID;
    /* Reject out-of-range values before rtc_decode can mask reserved bits. */
    if(values[1]>12u || values[2]>31u || values[3]>23u ||
       values[4]>59u || values[5]>59u)return RTC_DATA_INVALID;
    if(dgus_write_vp16(0x009C,0)!=DGUS_VP_OK)return RTC_VP_ERROR;
    return write_calendar(raw);
}
/**
 * @brief Read the selected RTC and publish its packed calendar at VP 0x0010. Return RTC_OK or an RTC/VP error.
 */
uint8_t dwin_rtc_sync_display(void)
{
    rtc_time_t time;uint8_t data[8],r=dwin_rtc_read(&time);if(r)return r;
    data[0]=time.year;data[1]=time.month;data[2]=time.day;data[3]=time.weekday;
    data[4]=time.hour;data[5]=time.minute;data[6]=time.second;data[7]=0;
    return dgus_write_vp_bytes(0x10,data,8)?RTC_VP_ERROR:RTC_OK;
}
/**
 * @brief Process the selected RTC's GUI request. Return the driver status; the SD2058 path also refreshes display time.
 */
uint8_t dwin_rtc_apply_request(void){return rtc_type==2?sd2058_poll():set_request();}
/**
 * @brief Every 500 ms, retry RTC startup/restart, process GUI time requests and refresh display time. Record the resulting status in rtc_status.
 */
void rtc_poll(void)
{
    uint16_t now=timer2_get_ms();
    uint8_t flags,raw[7],packed[8],result,set_result;
#if RTC_DIAGNOSTICS_ENABLED
    uint8_t debug[6];
#endif
    rtc_time_t time;
    if((uint16_t)(now-last_poll)<500u)return;
    last_poll=now;
    if(rtc_type==2){
        if(startup_pending){result=sd2058_init();if(result){report_status(result);return;}startup_pending=0;}
        report_status(sd2058_poll());return;
    }
    if(startup_pending)
    {
        result=startup_clock();
        if(result!=RTC_OK)
        {
            report_status(result);
            return;
        }
    }
    /* A rejected request must not suspend the normal clock display.
     * Retry a failed restart on later polls, without rewriting the date. */
    set_result=resume_pending ? resume_clock() : set_request();
    result=rtc_i2c_read(0x1D,&flags,1);
    if(result==RTC_OK)
    {
        if(flags&0x02u)result=RTC_TIME_INVALID;
        else
        {
            result=rtc_i2c_read(0x10,raw,7);
            if(result==RTC_OK)result=rtc_decode(raw,&time);
        }
    }
    if(result==RTC_OK)
    {
        packed[0]=time.year;packed[1]=time.month;
        packed[2]=time.day;packed[3]=time.weekday;
        packed[4]=time.hour;packed[5]=time.minute;
        packed[6]=time.second;packed[7]=0;
        if(dgus_write_vp_bytes(0x0010,packed,8)!=DGUS_VP_OK)
            result=RTC_VP_ERROR;
#if RTC_DIAGNOSTICS_ENABLED
        debug[0]=0;debug[1]=time.hour;
        debug[2]=0;debug[3]=time.minute;
        debug[4]=0;debug[5]=time.second;
        if(dgus_write_vp_bytes(0x1101,debug,6)!=DGUS_VP_OK)
            result=RTC_VP_ERROR;
#endif
    }
    if(result==RTC_OK && set_result!=RTC_OK)result=set_result;
    report_status(result);
}

