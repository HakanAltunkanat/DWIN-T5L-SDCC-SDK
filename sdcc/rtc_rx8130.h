#ifndef DWIN_RTC_RX8130_H
#define DWIN_RTC_RX8130_H
#include <stdint.h>
#define RTC_OK 0u
#define RTC_I2C_NACK 1u
#define RTC_TIME_INVALID 2u
#define RTC_DATA_INVALID 3u
#define RTC_VP_ERROR 4u
#define RTC_BUS_STUCK 5u
#ifndef RTC_DIAGNOSTICS_ENABLED
#define RTC_DIAGNOSTICS_ENABLED 0
#endif
extern volatile uint8_t rtc_status;

typedef struct {
    uint8_t year, month, day, weekday, hour, minute, second;
} rtc_time_t;
/**
 * @brief Configure the board RTC clock/data pins and release the bus. Uses the configured board wiring.
 */
void rtc_i2c_init(void);
/**
 * @brief Read length consecutive RTC register bytes starting at reg into data. Return RTC_OK or an I2C error; zero length is a no-op.
 */
uint8_t rtc_i2c_read(uint8_t reg, uint8_t *data, uint8_t length);
/**
 * @brief Write length bytes from data to consecutive RTC registers beginning at reg. Return RTC_OK or an I2C error; zero length is a no-op.
 */
uint8_t rtc_i2c_write(uint8_t reg, const uint8_t *data, uint8_t length);
/**
 * @brief Validate seven RTC register bytes, decode calendar fields and compute weekday for 2000..2099. Return RTC_OK or RTC_DATA_INVALID; pointers must be valid.
 */
uint8_t rtc_decode(const uint8_t *raw, rtc_time_t *time);
/**
 * @brief Initialize the selected RTC driver and retry state. Publish the startup result through rtc_status; later polls retry failures.
 */
void rtc_init(void);
/**
 * @brief Every 500 ms, retry RTC startup/restart, process GUI time requests and refresh display time. Record the resulting status in rtc_status.
 */
void rtc_poll(void);
#endif

