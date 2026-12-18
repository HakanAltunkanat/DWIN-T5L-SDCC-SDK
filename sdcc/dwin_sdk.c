#include "dwin_sdk.h"

static uint8_t active_services;

/**
 * @brief Start requested SDK services after board initialization. Always start Timer2/software timers; DGUS implies UART2. Conflicting RTC selections set rtc_status to an argument error.
 */
void dwin_services_init(uint8_t services)
{
    active_services=services & (DWIN_SERVICE_UART2|DWIN_SERVICE_DGUS|DWIN_SERVICE_RTC|DWIN_SERVICE_SD2058);
    if(active_services&DWIN_SERVICE_DGUS)active_services|=DWIN_SERVICE_UART2;
    if(active_services&DWIN_SERVICE_UART2)dwin_uart_init(2,115200UL);
    timer2_init();
    dwin_timers_init();dwin_dgus_reset();
    if(active_services&DWIN_SERVICE_DGUS)dwin_dgus_enable(2,1);
    if((active_services&(DWIN_SERVICE_RTC|DWIN_SERVICE_SD2058))==(DWIN_SERVICE_RTC|DWIN_SERVICE_SD2058)){
        active_services&=~(DWIN_SERVICE_RTC|DWIN_SERVICE_SD2058);rtc_status=DWIN_E_ARGUMENT;
    }else if(active_services&(DWIN_SERVICE_RTC|DWIN_SERVICE_SD2058)){
        dwin_rtc_select((active_services&DWIN_SERVICE_SD2058)?2:1);rtc_init();
    }
}

/**
 * @brief Advance software timers, enabled DGUS engines and the selected RTC service. Call repeatedly from the main loop; do not call from an ISR.
 */
void dwin_poll(void)
{
    dwin_timers_poll();
    dwin_dgus_poll();
    if(active_services&(DWIN_SERVICE_RTC|DWIN_SERVICE_SD2058))rtc_poll();
}

