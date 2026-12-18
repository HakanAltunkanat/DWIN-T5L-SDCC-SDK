#include "dwin_legacy.h"
#include "t5l_regs.h"
uint8_t dwin_legacy_error;
/**
 * @brief Initialize one UART with baud, enable its DGUS engine and enable global interrupts on success. Return the first error.
 */
uint8_t dwin_legacy_uart_init(uint8_t port,uint32_t baud){uint8_t r=dwin_uart_init(port,baud);if(r)return r;r=dwin_dgus_enable(port,1);if(!r)EA=1;return r;}
/**
 * @brief Reset DGUS state and initialize UART2, UART4 and UART5 at 115200 baud through the legacy adapter. Return the first error.
 */
uint8_t uart_init(void){uint8_t r;dwin_dgus_reset();r=dwin_legacy_uart_init(2,115200UL);if(r)return r;r=dwin_legacy_uart_init(4,115200UL);if(r)return r;return dwin_legacy_uart_init(5,115200UL);}
/**
 * @brief Legacy PWM wrapper accepting percent first and channel id second. Return an argument error above 100 percent or the PWM status.
 */
uint8_t pwm_set(uint16_t percent,uint8_t id){if(percent>100)return DWIN_E_ARGUMENT;return dwin_pwm_set(id,(uint8_t)percent);}
/**
 * @brief Read a VP using the legacy scalar interface. Return zero on failure and save the status in dwin_legacy_error.
 */
uint16_t dwin_legacy_read(uint16_t vp){uint16_t value=0;dwin_legacy_error=dgus_read_vp16(vp,&value);return value;}
/**
 * @brief Read a GPIO pin and return its shifted bit mask, not a normalized boolean. Return zero on failure; update dwin_legacy_error.
 */
uint8_t dwin_legacy_pin(uint8_t port,uint8_t pin){uint8_t value=0;dwin_legacy_error=dwin_gpio_read(port,pin,&value);return dwin_legacy_error?0:value<<pin;}
/**
 * @brief Read ADC channel 0..7 through the legacy interface. Return zero on failure and save the status in dwin_legacy_error.
 */
uint16_t get_ad_value(uint16_t channel){uint16_t value=0;if(channel>7){dwin_legacy_error=DWIN_E_ARGUMENT;return 0;}dwin_legacy_error=dwin_adc_read((uint8_t)channel,&value);return value;}
/**
 * @brief Load words from the NOR library word address lib into vp. Return the underlying NOR transfer status.
 */
uint8_t Norflash_Read(uint16_t lib,uint16_t vp,uint16_t words){return dwin_nor_transfer(0,lib,vp,words);}
/**
 * @brief Store words from vp at NOR library word address lib. Return the underlying NOR transfer status.
 */
uint8_t Norflash_Write(uint16_t lib,uint16_t vp,uint16_t words){return dwin_nor_transfer(1,lib,vp,words);}
/**
 * @brief Queue value as one byte on the selected UART port. Return the UART queue status; transmission completes asynchronously.
 */
uint8_t uart_send_byte(uint8_t port,uint8_t value){return dwin_uart_queue(port,&value,1);}
/**
 * @brief Legacy wrapper: queue one byte on UART2 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart2_Tx_write2buff(uint8_t value){return uart_send_byte(2,value);}
/**
 * @brief Legacy wrapper: queue one byte on UART3 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart3_Tx_write3buff(uint8_t value){return uart_send_byte(3,value);}
/**
 * @brief Legacy wrapper: queue one byte on UART4 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart4_Tx_write4buff(uint8_t value){return uart_send_byte(4,value);}
/**
 * @brief Legacy wrapper: queue one byte on UART5 and return its queue status. Does not wait for physical transmission.
 */
uint8_t Uart5_Tx_write5buff(uint8_t value){return uart_send_byte(5,value);}

