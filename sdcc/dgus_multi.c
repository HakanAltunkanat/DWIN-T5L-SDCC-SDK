#include "dgus_multi.h"
#include "dgus_protocol.h"
#include "dgus_vp.h"
#include "dwin_uart.h"
#include "t5l_timer2.h"
extern uint8_t dgus_touch_paused;
extern uint8_t dgus_touch_release_count;
/**
 * @brief Reset the UART3 instance of the shared DGUS parser. Initialize the UART hardware separately.
 */
void dgus3_init(void);
/**
 * @brief Poll the UART3 instance of the shared DGUS parser from the main loop.
 */
void dgus3_poll(void);
/**
 * @brief Reset the UART4 instance of the shared DGUS parser. Initialize the UART hardware separately.
 */
void dgus4_init(void);
/**
 * @brief Poll the UART4 instance of the shared DGUS parser from the main loop.
 */
void dgus4_poll(void);
/**
 * @brief Reset the UART5 instance of the shared DGUS parser. Initialize the UART hardware separately.
 */
void dgus5_init(void);
/**
 * @brief Poll the UART5 instance of the shared DGUS parser from the main loop.
 */
void dgus5_poll(void);
static uint8_t active,touch_active,sent,touch_clear;
static uint16_t last_touch,frame_length;
static uint8_t frame[258];
static const __code uint8_t extra_crc[3]={DWIN_UART3_CRC,DWIN_UART4_CRC,DWIN_UART5_CRC};
/**
 * @brief Clear active DGUS channel and touch-upload state and reset the shared touch polling timestamp.
 */
void dwin_dgus_reset(void){active=touch_active=sent=touch_clear=0;dgus_touch_paused=0;last_touch=timer2_get_ms();}
/**
 * @brief Enable or disable DGUS parsing on port 2..5. Return zero on success, or an argument/busy error; initialize the UART separately.
 */
uint8_t dwin_dgus_enable(uint8_t port,uint8_t enabled)
{
    uint8_t mask;if(port<2 || port>5)return DWIN_E_ARGUMENT;
    if(touch_active || touch_clear)return DWIN_E_BUSY;
    mask=1u<<(port-2);
    if(enabled){switch(port){case 2:dgus_protocol_init();break;case 3:dgus3_init();break;case 4:dgus4_init();break;case 5:dgus5_init();break;}active|=mask;}
    else active&=~mask;
    return 0;
}
/**
 * @brief Snapshot a GUI touch event and queue it on enabled extra UART channels. Preserve the event while transmit buffers are full.
 */
static void touch_fanout(void)
{
    uint16_t marker,metadata,vp,value,i,crc,now=timer2_get_ms();
    uint8_t port,words,limit=125,extra=active&((DWIN_UART3_UPLOAD?2u:0u)|(DWIN_UART4_UPLOAD?4u:0u)|(DWIN_UART5_UPLOAD?8u:0u));
    /* Only the UART2 engine clears F00 when it is enabled. Hold it until
     * all extra channels have queued the same event snapshot. */
    if(!extra){
        dgus_touch_paused=0;
        if(active && (!(active&1u) || !DGUS_TOUCH_UPLOAD_ENABLED)){
            if(!dgus_read_vp16(0xF00,&marker) && (marker>>8)==0x5A){
                if(!dgus_write_vp16(0xF01,0))dgus_write_vp16(0xF00,0);
            }
        }
        return;
    }
    if(touch_clear){
        if(!dgus_write_vp16(0xF01,0) && !dgus_write_vp16(0xF00,0)){touch_clear=0;touch_active=0;sent=0;}
        return;
    }
    if(!touch_active){
        if((uint16_t)(now-last_touch)<1)return;last_touch=now;
        if(dgus_read_vp16(0xF00,&marker) || (marker>>8)!=0x5A)return;
        dgus_touch_paused=1;
        if(dgus_read_vp16(0xF01,&metadata))return;
        words=(uint8_t)metadata;vp=((marker&255u)<<8)|(metadata>>8);
        if((active&1u) && DGUS_CRC_ENABLED)limit=124;
        for(port=3;port<=5;port++)if((extra&(1u<<(port-2))) && extra_crc[port-3])limit=124;
        if(!words || words>limit || (uint32_t)vp+words>0x10000UL){
            /* UART2 owns its invalid event handling if selected. */
            if(!(active&1u))touch_clear=1;dgus_touch_paused=0;return;
        }
        frame[0]=0x5A;frame[1]=0xA5;frame[2]=4u+2u*words;frame[3]=0x83;
        frame[4]=vp>>8;frame[5]=(uint8_t)vp;frame[6]=words;
        for(i=0;i<words;i++){if(dgus_read_vp16(vp+i,&value))return;frame[7+2*i]=value>>8;frame[8+2*i]=(uint8_t)value;}
        frame_length=7u+2u*words;touch_active=1;sent=0;
    }
    for(port=3;port<=5;port++)if((extra&(1u<<(port-2))) && !(sent&(1u<<(port-2)))){
        frame[2]=frame_length-3u;
        if(extra_crc[port-3]){
            crc=dgus_crc16(frame+3,frame_length-3u);frame[frame_length]=(uint8_t)crc;frame[frame_length+1u]=crc>>8;frame[2]+=2;
        }
        if(dwin_uart_queue(port,frame,frame_length+(extra_crc[port-3]?2u:0u))==0)sent|=1u<<(port-2);
    }
    dgus_touch_paused=(sent&extra)!=extra;
    if(!dgus_touch_paused){
        if(!(active&1u) || !DGUS_TOUCH_UPLOAD_ENABLED)touch_clear=1;
        else if(!dgus_read_vp16(0xF00,&marker) && (marker>>8)!=0x5A){touch_active=0;sent=0;}
    }
}
/**
 * @brief Poll enabled DGUS channels and coordinate touch-event delivery and release. Call regularly from the main loop.
 */
void dwin_dgus_poll(void)
{
    uint8_t previous;
    if(active&2u)dgus3_poll();if(active&4u)dgus4_poll();if(active&8u)dgus5_poll();
    touch_fanout();
    previous=dgus_touch_release_count;
    if(active&1u)dgus_protocol_poll();
    if(previous!=dgus_touch_release_count){touch_active=0;sent=0;}
}

