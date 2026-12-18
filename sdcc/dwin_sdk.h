#ifndef DWIN_SDK_H
#define DWIN_SDK_H

/* Public entry point for the current T5L / SDCC board profile.
 * Functions run in the main loop; the SDK owns Timer0/1/2 and UART2..5
 * interrupt vectors. Each optional source is enabled explicitly. */
#include "t5l_board.h"
#include "t5l_timer2.h"
#include "t5l_uart2.h"
#include "dgus_vp.h"
#include "dgus_protocol.h"
#include "rtc_rx8130.h"
#include "rtc_sd2058.h"
#include "dwin_peripherals.h"
#include "dwin_uart.h"
#include "dgus_multi.h"
#include "dwin_storage.h"
#include "dwin_led.h"

#include "dwin_version.h"
#define DWIN_SERVICE_UART2 0x01u
#define DWIN_SERVICE_DGUS  0x02u
#define DWIN_SERVICE_RTC   0x04u
#define DWIN_SERVICE_SD2058 0x08u

/* First call t5l_board_init(), once, at application startup.
 * Timer2 always provides the tick. DGUS implies UART2.
 * RTC is opt-in and may initialize an invalid clock as documented. */
/**
 * @brief Start requested SDK services after board initialization. Always start Timer2/software timers; DGUS implies UART2. Conflicting RTC selections set rtc_status to an argument error.
 */
void dwin_services_init(uint8_t services);
/**
 * @brief Advance software timers, enabled DGUS engines and the selected RTC service. Call repeatedly from the main loop; do not call from an ISR.
 */
void dwin_poll(void);

/* Basic VP API is dgus_read_vp16 / dgus_write_vp16 /
 * dgus_write_vp_bytes. Their status codes are declared in dgus_vp.h.
 * Raw uart2_read_byte/uart2_queue must not be mixed with DGUS on UART2.
 * No flash persistence, page changes or application VP writes are
 * automatically enabled by this entry point. */
#endif

