#ifndef BMS_PROTOCOL_IF_H
#define BMS_PROTOCOL_IF_H

#include "bms_types.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    const char *name;
    bool (*detect)(const uint8_t *frame, uint16_t frame_len);
    bool (*handle)(BmsContext *ctx,
                   BmsConfig *cfg,
                   const uint8_t *frame,
                   uint16_t frame_len,
                   uint8_t *response,
                   uint16_t response_capacity,
                   uint16_t *response_len);
} BmsProtocolDriver;

#endif
