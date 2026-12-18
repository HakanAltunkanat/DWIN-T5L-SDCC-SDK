#include "dwin_storage.h"
#include "dwin_peripherals.h"
#include "dgus_vp.h"
/**
 * @brief Transfer the aligned two-word Flash pair containing vp using mode 0x5A (load) or 0xA5 (save). Return the Flash status.
 */
static uint8_t pair_transfer(uint8_t mode,uint16_t vp){return dwin_flash_transfer(mode,vp&0xFFFEu,vp&0xFFFEu,2);}
/**
 * @brief Load stored VP values when the marker matches, otherwise save defaults and commit the marker last. Caller owns s and its buffers. Return zero or a validation/transfer error.
 */
uint8_t dwin_storage_init(dwin_storage_t *s) __reentrant
{
    uint8_t i,r;uint16_t value;
    if(!s || !s->addresses || !s->defaults || !s->shadow || !s->count || (s->marker_vp&1u))return DWIN_E_ARGUMENT;
    s->ready=0;
    for(i=0;i<s->count;i++)if((s->addresses[i]&0xFFFEu)==s->marker_vp)return DWIN_E_ARGUMENT;
    r=pair_transfer(0x5A,s->marker_vp);if(r)return r;
    r=dgus_read_vp16(s->marker_vp,&value);if(r)return r;
    if(value==s->marker){
        for(i=0;i<s->count;i++){
            r=pair_transfer(0x5A,s->addresses[i]);if(r)return r;
            r=dgus_read_vp16(s->addresses[i],&s->shadow[i]);if(r)return r;
        }
    }else{
        /* Populate all live values first: adjacent words share one flash pair. */
        for(i=0;i<s->count;i++){r=dgus_write_vp16(s->addresses[i],s->defaults[i]);if(r)return r;}
        for(i=0;i<s->count;i++){r=pair_transfer(0xA5,s->addresses[i]);if(r)return r;s->shadow[i]=s->defaults[i];}
        /* Commit initialization marker after defaults, unlike the sample. */
        r=dgus_write_vp16(s->marker_vp,s->marker);if(r)return r;
        r=pair_transfer(0xA5,s->marker_vp);if(r)return r;
    }
    s->ready=1;return 0;
}
/**
 * @brief Save tracked VP values that differ from their shadow values, updating each shadow after success. Return zero, disabled status, or a VP/Flash error.
 */
uint8_t dwin_storage_poll(dwin_storage_t *s) __reentrant
{
    uint8_t i,r;uint16_t value;
    if(!s || !s->ready)return DWIN_E_DISABLED;
    for(i=0;i<s->count;i++){
        r=dgus_read_vp16(s->addresses[i],&value);if(r)return r;
        if(value!=s->shadow[i]){r=pair_transfer(0xA5,s->addresses[i]);if(r)return r;s->shadow[i]=value;}
    }
    return 0;
}

