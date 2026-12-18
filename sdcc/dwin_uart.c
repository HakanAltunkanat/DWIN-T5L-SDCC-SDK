#include "dwin_uart.h"
#include "t5l_uart2.h"
#include "t5l_regs.h"
#define RX_MASK 1023u
#define TX_MASK 511u
static uint8_t enabled_mask;
static volatile __xdata uint8_t rx3[1024],tx3[512];
static volatile __xdata uint16_t rh3,rt3,th3,tt3;
static volatile __xdata uint8_t busy3,over3,event3;
static uint8_t de3;
/**
 * @brief Queue a complete packet in the UART3 TX ring and kick transmission if idle. Return zero or an argument/range/full status; main-loop only.
 */
static uint8_t queue3(const uint8_t *data,uint16_t length)
{
    uint16_t head,available,i;__bit saved=EA;
    if(!length)return 0;if(!data)return DWIN_E_ARGUMENT;
    if(length>TX_MASK)return DWIN_E_RANGE;
    EA=0;head=th3;available=(tt3-head-1u)&TX_MASK;EA=saved;
    if(length>available)return DWIN_UART_FULL;
    for(i=0;i<length;i++){tx3[head]=data[i];head=(head+1u)&TX_MASK;}
    EA=0;th3=head;if(!busy3){busy3=1;SCON1|=2;}EA=saved;return 0;
}
/**
 * @brief Remove one byte from the UART3 RX ring into value. Return one when available or zero for an empty buffer/null pointer; preserve interrupt state.
 */
static uint8_t read3(uint8_t *value)
{
    uint16_t tail;uint8_t v;__bit saved=EA;if(!value)return 0;
    EA=0;tail=rt3;if(tail==rh3){EA=saved;return 0;}
    v=rx3[tail];rt3=(tail+1u)&RX_MASK;EA=saved;*value=v;return 1;
}
/**
 * @brief Take and clear UART3 RX overflow, discarding buffered bytes if set. Return the previous flag while preserving interrupt state.
 */
static uint8_t overflow3(void)
{
    uint8_t v;__bit saved=EA;EA=0;v=over3;over3=0;
    if(v)rt3=rh3;EA=saved;return v;
}
static volatile __xdata uint8_t rx4[1024],tx4[512];
static volatile __xdata uint16_t rh4,rt4,th4,tt4;
static volatile __xdata uint8_t busy4,over4,event4;
static uint8_t de4;
/**
 * @brief Queue a complete packet in the UART4 TX ring and kick transmission if idle. Return zero or an argument/range/full status; main-loop only.
 */
static uint8_t queue4(const uint8_t *data,uint16_t length)
{
    uint16_t head,available,i;__bit saved=EA;
    if(!length)return 0;if(!data)return DWIN_E_ARGUMENT;
    if(length>TX_MASK)return DWIN_E_RANGE;
    EA=0;head=th4;available=(tt4-head-1u)&TX_MASK;EA=saved;
    if(length>available)return DWIN_UART_FULL;
    for(i=0;i<length;i++){tx4[head]=data[i];head=(head+1u)&TX_MASK;}
    EA=0;th4=head;if(!busy4){busy4=1;if(de4)TR4=1;SCON2T|=1;}EA=saved;return 0;
}
/**
 * @brief Remove one byte from the UART4 RX ring into value. Return one when available or zero for an empty buffer/null pointer; preserve interrupt state.
 */
static uint8_t read4(uint8_t *value)
{
    uint16_t tail;uint8_t v;__bit saved=EA;if(!value)return 0;
    EA=0;tail=rt4;if(tail==rh4){EA=saved;return 0;}
    v=rx4[tail];rt4=(tail+1u)&RX_MASK;EA=saved;*value=v;return 1;
}
/**
 * @brief Take and clear UART4 RX overflow, discarding buffered bytes if set. Return the previous flag while preserving interrupt state.
 */
static uint8_t overflow4(void)
{
    uint8_t v;__bit saved=EA;EA=0;v=over4;over4=0;
    if(v)rt4=rh4;EA=saved;return v;
}
static volatile __xdata uint8_t rx5[1024],tx5[512];
static volatile __xdata uint16_t rh5,rt5,th5,tt5;
static volatile __xdata uint8_t busy5,over5,event5;
static uint8_t de5;
/**
 * @brief Queue a complete packet in the UART5 TX ring and kick transmission if idle. Return zero or an argument/range/full status; main-loop only.
 */
static uint8_t queue5(const uint8_t *data,uint16_t length)
{
    uint16_t head,available,i;__bit saved=EA;
    if(!length)return 0;if(!data)return DWIN_E_ARGUMENT;
    if(length>TX_MASK)return DWIN_E_RANGE;
    EA=0;head=th5;available=(tt5-head-1u)&TX_MASK;EA=saved;
    if(length>available)return DWIN_UART_FULL;
    for(i=0;i<length;i++){tx5[head]=data[i];head=(head+1u)&TX_MASK;}
    EA=0;th5=head;if(!busy5){busy5=1;if(de5)TR5=1;SCON3T|=1;}EA=saved;return 0;
}
/**
 * @brief Remove one byte from the UART5 RX ring into value. Return one when available or zero for an empty buffer/null pointer; preserve interrupt state.
 */
static uint8_t read5(uint8_t *value)
{
    uint16_t tail;uint8_t v;__bit saved=EA;if(!value)return 0;
    EA=0;tail=rt5;if(tail==rh5){EA=saved;return 0;}
    v=rx5[tail];rt5=(tail+1u)&RX_MASK;EA=saved;*value=v;return 1;
}
/**
 * @brief Take and clear UART5 RX overflow, discarding buffered bytes if set. Return the previous flag while preserving interrupt state.
 */
static uint8_t overflow5(void)
{
    uint8_t v;__bit saved=EA;EA=0;v=over5;over5=0;
    if(v)rt5=rh5;EA=saved;return v;
}
/**
 * @brief Configure port 2..5 at baud in 8N1 mode, clear its buffers and enable its interrupts. Preserve global interrupt state. Return zero or argument/range error.
 */
uint8_t dwin_uart_init(uint8_t port,uint32_t baud)
{
    uint32_t q;uint16_t divisor;__bit saved;
    if(port<2 || port>5 || !baud)return DWIN_E_ARGUMENT;
    q=DWIN_CPU_HZ/(port==2?64UL:port==3?32UL:8UL)/baud;
    if(!q || q>(port<=3?1024UL:65535UL))return DWIN_E_RANGE;
    divisor=port<=3 ? (uint16_t)(1024UL-q):(uint16_t)q;
    saved=EA;EA=0;
    switch(port){
    case 2:uart2_init();SREL0H=divisor>>8;SREL0L=divisor;break;
    case 3:
        IEN2&=0xFE;rh3=rt3=th3=tt3=0;busy3=over3=event3=0;
        SREL1H=divisor>>8;SREL1L=divisor;MUX_SEL|=0x20;
        P0MDOUT=(P0MDOUT&0x7F)|0x40;SCON1=0x90;IEN2|=1;break;
    case 4:
        ES2R=0;ES2T=0;rh4=rt4=th4=tt4=0;busy4=over4=event4=0;de4=1;
        P0MDOUT|=1;TR4=0;SCON2T=SCON2R=0x80;
        BODE2_DIV_H=divisor>>8;BODE2_DIV_L=divisor;ES2R=1;ES2T=1;break;
    case 5:
        ES3R=0;ES3T=0;rh5=rt5=th5=tt5=0;busy5=over5=event5=0;de5=1;
        P0MDOUT|=2;TR5=0;SCON3T=SCON3R=0x80;
        BODE3_DIV_H=divisor>>8;BODE3_DIV_L=divisor;ES3R=1;ES3T=1;break;
    }
    enabled_mask|=1u<<(port-2);EA=saved;return 0;
}
/**
 * @brief Queue an entire packet on an initialized port 2..5 or leave its buffer unchanged. Return the channel queue status; data must remain valid during the call. Main-loop only.
 */
uint8_t dwin_uart_queue(uint8_t port,const uint8_t *data,uint16_t length)
{
    if(port<2 || port>5)return DWIN_E_ARGUMENT;
    if(!(enabled_mask&(1u<<(port-2))))return DWIN_E_DISABLED;
    switch(port){case 2:return uart2_queue(data,length);case 3:return queue3(data,length);case 4:return queue4(data,length);default:return queue5(data,length);}
}
/**
 * @brief Copy one buffered byte into value. Return one when read, or zero for empty, disabled or invalid port/pointer. Main-loop only.
 */
uint8_t dwin_uart_read(uint8_t port,uint8_t *value)
{
    if(port<2 || port>5 || !value)return 0;
    if(!(enabled_mask&(1u<<(port-2))))return 0;
    switch(port){case 2:return uart2_read_byte(value);case 3:return read3(value);case 4:return read4(value);default:return read5(value);}
}
/**
 * @brief Take and clear the selected UART overflow flag, discarding its buffered RX bytes after overflow. Return nonzero if overflow occurred; invalid ports return zero.
 */
uint8_t dwin_uart_overflow(uint8_t port)
{
    switch(port){case 2:return uart2_take_rx_overflow();case 3:return overflow3();case 4:return overflow4();case 5:return overflow5();default:return 0;}
}
/**
 * @brief Enable or disable automatic direction control on UART4 or UART5. Return zero or argument/busy error; does not immediately change the direction pin.
 */
uint8_t dwin_uart_rs485(uint8_t port,uint8_t enabled)
{
    if(port==4){if(busy4)return DWIN_E_BUSY;de4=enabled!=0;}
    else if(port==5){if(busy5)return DWIN_E_BUSY;de5=enabled!=0;}
    else return DWIN_E_ARGUMENT;
    return 0;
}
/**
 * @brief Atomically take and clear the selected UART receive-activity flag, including activity during overflow. Return zero for no event or invalid port.
 */
uint8_t dwin_uart_rx_event(uint8_t port)
{
    uint8_t v=0;__bit saved=EA;EA=0;
    switch(port){case 2:v=uart2_rx_activity;uart2_rx_activity=0;break;case 3:v=event3;event3=0;break;case 4:v=event4;event4=0;break;case 5:v=event5;event5=0;break;}
    EA=saved;return v;
}
/**
 * @brief Clear the UART4 receive flag and buffer the received byte or latch overflow. Hardware interrupt handler; do not call directly.
 */
void uart4_rx_isr(void) __interrupt(11)
{
    uint16_t next;uint8_t v;
    SCON2R&=0xFE;
    v=SBUF2_RX;event4=1;next=(rh4+1u)&RX_MASK;
    if(next==rt4)over4=1;else{rx4[rh4]=v;rh4=next;}
}
/**
 * @brief Clear the UART4 transmit flag and send the next queued byte, or release RS485 direction when the queue is empty. Hardware interrupt handler.
 */
void uart4_tx_isr(void) __interrupt(10)
{
    SCON2T&=0xFE;
    if(tt4!=th4){SBUF2_TX=tx4[tt4];tt4=(tt4+1u)&TX_MASK;}
    else{if(de4)TR4=0;busy4=0;}
}
/**
 * @brief Clear the UART5 receive flag and buffer the received byte or latch overflow. Hardware interrupt handler; do not call directly.
 */
void uart5_rx_isr(void) __interrupt(13)
{
    uint16_t next;uint8_t v;
    SCON3R&=0xFE;
    v=SBUF3_RX;event5=1;next=(rh5+1u)&RX_MASK;
    if(next==rt5)over5=1;else{rx5[rh5]=v;rh5=next;}
}
/**
 * @brief Clear the UART5 transmit flag and send the next queued byte, or release RS485 direction when the queue is empty. Hardware interrupt handler.
 */
void uart5_tx_isr(void) __interrupt(12)
{
    SCON3T&=0xFE;
    if(tt5!=th5){SBUF3_TX=tx5[tt5];tt5=(tt5+1u)&TX_MASK;}
    else{if(de5)TR5=0;busy5=0;}
}
/**
 * @brief Service UART3 RX/TX flags, buffer received bytes, latch overflow and drain its TX queue. Hardware interrupt handler; do not call directly.
 */
void uart3_isr(void) __interrupt(16)
{
    uint16_t next;uint8_t v;
    if(SCON1&1){SCON1&=0xFE;v=SBUF1;event3=1;next=(rh3+1u)&RX_MASK;
        if(next==rt3)over3=1;else{rx3[rh3]=v;rh3=next;}}
    if(SCON1&2){SCON1&=0xFD;
        if(tt3!=th3){SBUF1=tx3[tt3];tt3=(tt3+1u)&TX_MASK;}else busy3=0;}
}


