/* Transactions follow Read_Dgus / Write_Dgus in the working Keil sys.c.
 * Added: bounded waits, explicit ADR_INC=0 and interrupt-state preservation.
 * Main-loop use only; these routines are not reentrant. */
#include "dgus_vp.h"
#include "t5l_regs.h"
#include "dwin_config.h"

/**
 * @brief Select the hardware 32-bit RAM pair containing the 16-bit word-addressed vp and disable address auto-increment.
 */
static void select_vp(uint16_t vp)
{
    uint16_t address = vp >> 1;
    ADR_H = 0x00;
    ADR_M = (uint8_t)(address >> 8);
    ADR_L = (uint8_t)address;
    ADR_INC = 0x00;
}

/**
 * @brief Wait for APP_ACK with a bounded iteration budget. Return DGUS_VP_OK or DGUS_VP_ACK_TIMEOUT; the budget is not milliseconds.
 */
static uint8_t wait_ack(void)
{
    uint16_t remaining = 0xFFFFu;
    while (!APP_ACK)
    {
        if (--remaining == 0)
            return DGUS_VP_ACK_TIMEOUT;
    }
    return DGUS_VP_OK;
}

/**
 * @brief Start an APP_EN RAM transaction and wait with a bounded iteration budget. Return success or DGUS_VP_TRANSFER_TIMEOUT.
 */
static uint8_t transfer(void)
{
    uint16_t remaining = 0xFFFFu;
    APP_EN = 1;
    while (APP_EN)
    {
        if (--remaining == 0)
            return DGUS_VP_TRANSFER_TIMEOUT;
    }
    return DGUS_VP_OK;
}

/**
 * @brief Write one 16-bit VP word while preserving its neighboring word and the previous interrupt state. Return a DGUS VP status. Main-loop only.
 */
uint8_t dgus_write_vp16(uint16_t vp, uint16_t value)
{
    uint8_t result;
    __bit saved_ea;
    saved_ea = EA;
    EA = 0;

    /* Read the full 32-bit pair first, as in Keil Write_Dgus. */
    select_vp(vp);
    RAMMODE = 0xAF;
    result = wait_ack();
    if (result != DGUS_VP_OK)
        goto release;
    result = transfer();
    if (result != DGUS_VP_OK)
        goto release;
    RAMMODE = 0x00;

    /* Re-select the pair; the other DATA word retains the neighbor value. */
    select_vp(vp);
    RAMMODE = 0x8F;
    result = wait_ack();
    if (result != DGUS_VP_OK)
        goto release;
    if (vp & 1u)
    {
        DATA1 = (uint8_t)(value >> 8);
        DATA0 = (uint8_t)value;
    }
    else
    {
        DATA3 = (uint8_t)(value >> 8);
        DATA2 = (uint8_t)value;
    }
    result = transfer();

release:
    RAMMODE = 0x00;
    EA = saved_ea;
    return result;
}

/**
 * @brief Read one 16-bit VP word into a valid value pointer, preserving interrupt state. Return a DGUS VP status. Main-loop only.
 */
uint8_t dgus_read_vp16(uint16_t vp, uint16_t *value)
{
    uint8_t result;
    __bit saved_ea;
    saved_ea = EA;
    EA = 0;
    select_vp(vp);
    RAMMODE = 0xAF;
    result = wait_ack();
    if (result != DGUS_VP_OK)
        goto release;
    result = transfer();
    if (result != DGUS_VP_OK)
        goto release;
    if (vp & 1u)
        *value = ((uint16_t)DATA1 << 8) | DATA0;
    else
        *value = ((uint16_t)DATA3 << 8) | DATA2;

release:
    RAMMODE = 0x00;
    EA = saved_ea;
    return result;
}

/* Native byte-block path from the working Keil Write_Dgusii_Vp_byChar.
 * No read-modify-write: byte enables preserve unselected neighbor bytes.
 * UART/Timer2 ISRs never touch these registers, so RX can remain active. */
/**
 * @brief Write length bytes from data starting at word-addressed vp. Preserve unselected neighboring bytes; return zero or an argument/range/transfer error.
 */
uint8_t dgus_write_vp_bytes(uint16_t vp, const uint8_t *data, uint16_t length)
{
    uint8_t result;
    if (!length)
        return DGUS_VP_OK;
    if (!data)return DWIN_E_ARGUMENT;
    if ((uint32_t)vp+((uint32_t)length+1u)/2u>0x10000UL)return DWIN_E_RANGE;
    select_vp(vp);
    ADR_INC = 0x01;
    RAMMODE = 0x8F;
    result = wait_ack();
    if (result != DGUS_VP_OK)
        goto release;

    if (vp & 1u)
    {
        if (length == 1)
        {
            RAMMODE = 0x82;
            DATA1 = *data++;
            length--;
        }
        else
        {
            RAMMODE = 0x83;
            DATA1 = *data++;
            DATA0 = *data++;
            length -= 2;
        }
        result = transfer();
        if (result != DGUS_VP_OK)
            goto release;
    }

    RAMMODE = 0x8F;
    while (length >= 4)
    {
        DATA3 = *data++;
        DATA2 = *data++;
        DATA1 = *data++;
        DATA0 = *data++;
        result = transfer();
        if (result != DGUS_VP_OK)
            goto release;
        length -= 4;
    }
    if (length)
    {
        if (length == 3)
        {
            RAMMODE = 0x8E;
            DATA3 = *data++;
            DATA2 = *data++;
            DATA1 = *data;
        }
        else if (length == 2)
        {
            RAMMODE = 0x8C;
            DATA3 = *data++;
            DATA2 = *data;
        }
        else
        {
            RAMMODE = 0x88;
            DATA3 = *data;
        }
        result = transfer();
    }
release:
    RAMMODE = 0;
    return result;
}

/**
 * @brief Read length bytes from word-addressed vp into data in high-byte-first order. Return zero or an argument/range/transfer error.
 */
uint8_t dgus_read_vp_bytes(uint16_t vp,uint8_t *data,uint16_t length)
{
    uint8_t result,odd=(uint8_t)(vp&1u);
    if(!length)return DGUS_VP_OK;
    if(!data)return DWIN_E_ARGUMENT;
    if((uint32_t)vp+((uint32_t)length+1u)/2u>0x10000UL)return DWIN_E_RANGE;
    select_vp(vp);ADR_INC=1;RAMMODE=0xAF;
    result=wait_ack();if(result!=DGUS_VP_OK)goto read_done;
    while(length)
    {
        result=transfer();if(result!=DGUS_VP_OK)goto read_done;
        if(!odd){*data++=DATA3;length--;if(length){*data++=DATA2;length--;}}
        if(length){*data++=DATA1;length--;if(length){*data++=DATA0;length--;}}
        odd=0;
    }
read_done:
    RAMMODE=0;
    return result;
}
/**
 * @brief Read words 16-bit VP words into a byte buffer in high-byte-first order. Reject counts above 32767; return the VP transfer status.
 */
uint8_t dgus_read_vp_words(uint16_t vp,uint8_t *data,uint16_t words)
{
    if(words>32767u)return DWIN_E_RANGE;
    return dgus_read_vp_bytes(vp,data,words*2u);
}
/**
 * @brief Write words 16-bit VP words from a high-byte-first byte buffer. Reject counts above 32767; return the VP transfer status.
 */
uint8_t dgus_write_vp_words(uint16_t vp,const uint8_t *data,uint16_t words)
{
    if(words>32767u)return DWIN_E_RANGE;
    return dgus_write_vp_bytes(vp,data,words*2u);
}

