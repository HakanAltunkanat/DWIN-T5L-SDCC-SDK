#ifndef DWIN_STORAGE_H
#define DWIN_STORAGE_H
#include <stdint.h>
#include "dwin_config.h"
/* Caller owns addresses/defaults/shadow buffers for the object's lifetime.
 * This is opt-in; no default application VP is reserved by the SDK. */
typedef struct {
    const uint16_t *addresses;
    const uint16_t *defaults;
    uint16_t *shadow;
    uint16_t marker_vp,marker;
    uint8_t count,ready;
} dwin_storage_t;
/**
 * @brief Load stored VP values when the marker matches, otherwise save defaults and commit the marker last. Caller owns s and its buffers. Return zero or a validation/transfer error.
 */
uint8_t dwin_storage_init(dwin_storage_t *storage) __reentrant;
/**
 * @brief Save tracked VP values that differ from their shadow values, updating each shadow after success. Return zero, disabled status, or a VP/Flash error.
 */
uint8_t dwin_storage_poll(dwin_storage_t *storage) __reentrant;
#endif

