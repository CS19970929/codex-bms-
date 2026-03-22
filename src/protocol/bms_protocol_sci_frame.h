#ifndef BMS_PROTOCOL_SCI_FRAME_H
#define BMS_PROTOCOL_SCI_FRAME_H

#include "bms_protocol_if.h"

#include <stdint.h>

enum
{
    BMS_SCI_FRAME_SOF = 0xA5,
    BMS_SCI_FRAME_CMD_READ = 0x01,
    BMS_SCI_FRAME_CMD_WRITE = 0x02,
    BMS_SCI_FRAME_STATUS_OK = 0x00,
    BMS_SCI_FRAME_STATUS_ERROR = 0x01,
    BMS_SCI_FRAME_STATUS_UNSUPPORTED = 0x02
};

const BmsProtocolDriver *BmsProtocolSciFrame_GetDriver(void);
uint16_t BmsProtocolSciFrame_GetExpectedLength(const uint8_t *frame, uint16_t frame_len);

#endif
