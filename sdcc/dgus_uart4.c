#include "dwin_uart.h"
#include "t5l_uart2.h"
#define DGUS_CRC_ENABLED DWIN_UART4_CRC
#define DGUS_WRITE_ACK_ENABLED DWIN_UART4_ACK
#define DGUS_TOUCH_UPLOAD_ENABLED 0
#define dgus_protocol_init dgus4_init
#define dgus_protocol_poll dgus4_poll
#define dgus_crc_errors dgus4_crc_errors
#define dgus_frame_errors dgus4_frame_errors
#define dgus_vp_errors dgus4_vp_errors
#define dgus_rx_overflows dgus4_rx_overflows
#define uart2_read_byte(v) dwin_uart_read(4,v)
#define uart2_queue(d,n) dwin_uart_queue(4,d,n)
#define uart2_take_rx_overflow() dwin_uart_overflow(4)
#include "dgus_protocol_impl.inc"


