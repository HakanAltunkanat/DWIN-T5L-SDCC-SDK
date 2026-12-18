#include "dwin_uart.h"
#include "t5l_uart2.h"
#define DGUS_CRC_ENABLED DWIN_UART3_CRC
#define DGUS_WRITE_ACK_ENABLED DWIN_UART3_ACK
#define DGUS_TOUCH_UPLOAD_ENABLED 0
#define dgus_protocol_init dgus3_init
#define dgus_protocol_poll dgus3_poll
#define dgus_crc_errors dgus3_crc_errors
#define dgus_frame_errors dgus3_frame_errors
#define dgus_vp_errors dgus3_vp_errors
#define dgus_rx_overflows dgus3_rx_overflows
#define uart2_read_byte(v) dwin_uart_read(3,v)
#define uart2_queue(d,n) dwin_uart_queue(3,d,n)
#define uart2_take_rx_overflow() dwin_uart_overflow(3)
#include "dgus_protocol_impl.inc"


