/* RX8130 bus driver. Pin/address selection follows Keil i2c.c. */
#include "rtc_rx8130.h"
#include "t5l_regs.h"

/**
 * @brief Insert a software timing delay between RTC I2C signal transitions. Timing is clock/compiler dependent.
 */
static void delay_bus(void)
{
    uint8_t i;
    for(i=0;i<100;i++)
    {
        __asm
            nop
            nop
        __endasm;
    }
}
/**
 * @brief Release the RTC SDA line by selecting input mode, allowing the external pull-up to drive it high.
 */
static void sda_release(void) { P3MDOUT &= 0xF7; RTC_SDA=1; }
/**
 * @brief Drive the RTC SDA line low using output mode for open-drain-style signaling.
 */
static void sda_low(void) { RTC_SDA=0; P3MDOUT |= 0x08; }
/**
 * @brief Generate an RTC I2C START condition if SDA is available. Return RTC_OK or a bus error.
 */
static uint8_t start(void)
{
    sda_release();RTC_SCL=1;delay_bus();
    if(!RTC_SDA) return RTC_BUS_STUCK;
    sda_low();delay_bus();RTC_SCL=0;delay_bus();
    return RTC_OK;
}
/**
 * @brief Generate an RTC I2C STOP condition and release SDA.
 */
static void stop(void)
{
    RTC_SCL=0;sda_low();delay_bus();RTC_SCL=1;delay_bus();
    sda_release();delay_bus();
}
/**
 * @brief Send one RTC I2C byte MSB-first and sample the acknowledgement. Return RTC_OK or RTC_I2C_NACK.
 */
static uint8_t write_byte(uint8_t value)
{
    uint8_t i,ack;
    for(i=0;i<8;i++)
    {
        if(value&0x80)sda_release();else sda_low();
        value<<=1;delay_bus();RTC_SCL=1;delay_bus();
        RTC_SCL=0;delay_bus();
    }
    sda_release();delay_bus();RTC_SCL=1;delay_bus();
    ack=!RTC_SDA;
    RTC_SCL=0;delay_bus();
    return ack ? RTC_OK : RTC_I2C_NACK;
}
/**
 * @brief Receive one RTC I2C byte; send NACK when last is nonzero, otherwise ACK. Return the byte and release SDA.
 */
static uint8_t read_byte(uint8_t last)
{
    uint8_t i,value=0;
    sda_release();
    for(i=0;i<8;i++)
    {
        delay_bus();RTC_SCL=1;delay_bus();
        value=(value<<1)|(RTC_SDA ? 1u : 0u);
        RTC_SCL=0;delay_bus();
    }
    if(last)sda_release();else sda_low();
    delay_bus();RTC_SCL=1;delay_bus();RTC_SCL=0;delay_bus();
    sda_release();
    return value;
}
/**
 * @brief Configure the board RTC clock/data pins and release the bus. Uses the configured board wiring.
 */
void rtc_i2c_init(void)
{
    RTC_SCL=1;P3MDOUT|=0x04;sda_release();
}
/**
 * @brief Write length bytes from data to consecutive RTC registers beginning at reg. Return RTC_OK or an I2C error; zero length is a no-op.
 */
uint8_t rtc_i2c_write(uint8_t reg,const uint8_t *data,uint8_t length)
{
    uint8_t i,result;
    if(!length)return RTC_OK;
    result=start();
    if(result!=RTC_OK)return result;
    result=write_byte(0x64);
    if(result==RTC_OK)result=write_byte(reg);
    for(i=0;i<length && result==RTC_OK;i++)result=write_byte(data[i]);
    stop();
    return result;
}
/**
 * @brief Read length consecutive RTC register bytes starting at reg into data. Return RTC_OK or an I2C error; zero length is a no-op.
 */
uint8_t rtc_i2c_read(uint8_t reg,uint8_t *data,uint8_t length)
{
    uint8_t i,result;
    if(!length)return RTC_OK;
    result=start();
    if(result!=RTC_OK)return result;
    result=write_byte(0x64);
    if(result!=RTC_OK)goto done;
    result=write_byte(reg);
    if(result!=RTC_OK)goto done;
    stop();
    result=start();
    if(result!=RTC_OK)goto done;
    result=write_byte(0x65);
    if(result!=RTC_OK)goto done;
    for(i=0;i<length;i++)data[i]=read_byte(i==length-1u);
    result=RTC_OK;
done:
    stop();
    return result;
}

