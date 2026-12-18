#ifndef DWIN_LEGACY_ADAPTER_H
#define DWIN_LEGACY_ADAPTER_H
/* Optional source-level adapter, not binary/ABI compatibility with Keil.
 * Prefer checked SDK APIs in new code. Legacy read calls return zero on
 * failure and record dwin_legacy_error. Never use these APIs in ISRs. */
#include "dwin_sdk.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;
typedef int8_t s8;typedef int16_t s16;typedef int32_t s32;
extern uint8_t dwin_legacy_error;
/**
 * @brief Read a VP using the legacy scalar interface. Return zero on failure and save the status in dwin_legacy_error.
 */
uint16_t dwin_legacy_read(uint16_t vp);
/**
 * @brief Read a GPIO pin and return its shifted bit mask, not a normalized boolean. Return zero on failure; update dwin_legacy_error.
 */
uint8_t dwin_legacy_pin(uint8_t port,uint8_t pin);
#define Write_Dgus dgus_write_vp16
#define Read_Dgus dwin_legacy_read
#define Read_Dgusii_Vp dgus_read_vp_words
#define Write_Dgusii_Vp dgus_write_vp_words
#define Write_Dgusii_Vp_byChar dgus_write_vp_bytes
#define T5L_Flash dwin_flash_transfer
#define page_change dwin_page_change
#define TouchSwitch dwin_touch_switch
#define start_timer dwin_timer_start
#define stop_timer dwin_timer_stop
#define get_time_out_flag dwin_timer_expired
#define delay_ms dwin_delay_ms
#define delay_us dwin_delay_us
#define T0_Init() dwin_timer_hw_init(0,1000)
#define T1_Init() dwin_timer_hw_init(1,1000)
#define T2_Init timer2_init
#define SetPinOut(port,pin) dwin_gpio_mode(port,pin,1)
#define SetPinIn(port,pin) dwin_gpio_mode(port,pin,0)
#define GetPinIn dwin_legacy_pin
#define pwm_init(id) dwin_pwm_init(id,0x2042)
/**
 * @brief Legacy PWM wrapper accepting percent first and channel id second. Return an argument error above 100 percent or the PWM status.
 */
uint8_t pwm_set(uint16_t percent,uint8_t id);
#define WDT_ON() dwin_watchdog_enable(1)
#define WDT_OFF() dwin_watchdog_enable(0)
#define WDT_RST dwin_watchdog_feed
#define Uart2_Init(baud) dwin_legacy_uart_init(2,baud)
#define Uart3_Init(baud) dwin_legacy_uart_init(3,baud)
#define Uart4_Init(baud) dwin_legacy_uart_init(4,baud)
#define Uart5_Init(baud) dwin_legacy_uart_init(5,baud)
/**
 * @brief Initialize one UART with baud, enable its DGUS engine and enable global interrupts on success. Return the first error.
 */
uint8_t dwin_legacy_uart_init(uint8_t port,uint32_t baud);
/**
 * @brief Reset DGUS state and initialize UART2, UART4 and UART5 at 115200 baud through the legacy adapter. Return the first error.
 */
uint8_t uart_init(void);
#define uart_send_str dwin_uart_queue
#define Uart_Handle_all dwin_dgus_poll
#define Read_0xF00 dwin_dgus_poll
#define Clock rtc_poll
#define Init_Rtc rtc_init
#define Read_Time dwin_rtc_sync_display
#define RTC_Set_Time dwin_rtc_apply_request
#define crc16table dgus_crc16
#define hdMAC dwin_mdu_mac64
#define hdDIV dwin_mdu_div64
/**
 * @brief Read ADC channel 0..7 through the legacy interface. Return zero on failure and save the status in dwin_legacy_error.
 */
uint16_t get_ad_value(uint16_t channel);
/**
 * @brief Load words from the NOR library word address lib into vp. Return the underlying NOR transfer status.
 */
uint8_t Norflash_Read(uint16_t lib,uint16_t vp,uint16_t words);
/**
 * @brief Store words from vp at NOR library word address lib. Return the underlying NOR transfer status.
 */
uint8_t Norflash_Write(uint16_t lib,uint16_t vp,uint16_t words);
/**
 * @brief Queue value as one byte on the selected UART port. Return the UART queue status; transmission completes asynchronously.
 */
uint8_t uart_send_byte(uint8_t port,uint8_t value);
/**
 * @brief Legacy wrapper: queue one byte on UART2 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart2_Tx_write2buff(uint8_t value);
/**
 * @brief Legacy wrapper: queue one byte on UART3 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart3_Tx_write3buff(uint8_t value);
/**
 * @brief Legacy wrapper: queue one byte on UART4 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart4_Tx_write4buff(uint8_t value);
/**
 * @brief Legacy wrapper: queue one byte on UART5 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart5_Tx_write5buff(uint8_t value);
#endif

