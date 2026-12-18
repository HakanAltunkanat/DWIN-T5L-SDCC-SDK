#ifndef DWIN_RTC_SD2058_H
#define DWIN_RTC_SD2058_H
#include "rtc_rx8130.h"
/**
 * @brief Handle the SD2058 startup control state and restore write protection after unlock attempts. Preserve the existing date; return an I2C status.
 */
uint8_t sd2058_init(void);
/**
 * @brief Read the SD2058 calendar into time and require 24-hour mode. Return an argument, I2C or calendar-data status.
 */
uint8_t sd2058_read(rtc_time_t *time);
/**
 * @brief Validate and write the SD2058 calendar, then attempt to restore write protection on success or failure. Return the first write/cleanup error or validation status.
 */
uint8_t sd2058_set(const rtc_time_t *time) __reentrant;
/**
 * @brief Process a GUI time-setting request and refresh the display from SD2058. Clear the trigger only after a successful set; return an RTC/VP/I2C status.
 */
uint8_t sd2058_poll(void);
/* Call before rtc_init. 1=RX8130, 2=SD2058. No automatic device probing:
 * both RTCs share the same I2C address. Wrong selection can corrupt data. */
/**
 * @brief Select RTC type 1 (RX8130) or 2 (SD2058). Return zero or DWIN_E_ARGUMENT; select before rtc_init.
 */
uint8_t dwin_rtc_select(uint8_t type);
/**
 * @brief Read and validate the selected RTC into time. Return an argument, RTC data/time or I2C status.
 */
uint8_t dwin_rtc_read(rtc_time_t *time);
/**
 * @brief Validate time and write the selected RTC calendar. Year is 0..99 for 2000..2099; return the selected driver status.
 */
uint8_t dwin_rtc_set(const rtc_time_t *time);
/**
 * @brief Read the selected RTC and publish its packed calendar at VP 0x0010. Return RTC_OK or an RTC/VP error.
 */
uint8_t dwin_rtc_sync_display(void);
/**
 * @brief Process the selected RTC's GUI request. Return the driver status; the SD2058 path also refreshes display time.
 */
uint8_t dwin_rtc_apply_request(void);
#endif

