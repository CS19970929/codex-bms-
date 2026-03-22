#ifndef BMS_PROTOCOL_SCI_FRAME_H
#define BMS_PROTOCOL_SCI_FRAME_H

#include "bms_protocol_if.h"

#include <stdint.h>

enum
{
    BMS_SCI_FRAME_BROADCAST_ADDR = 0x00,
    BMS_SCI_FRAME_SLAVE_ADDR = 0x01,
    BMS_SCI_FRAME_CMD_READ = 0x03,
    BMS_SCI_FRAME_CMD_WRITE_SINGLE = 0x06,
    BMS_SCI_FRAME_CMD_WRITE_MULTI = 0x10,
    BMS_SCI_FRAME_ERROR_ADDR_INVALID = 0x01,
    BMS_SCI_FRAME_ERROR_CRC = 0x02,
    BMS_SCI_FRAME_ERROR_DATA_INVALID = 0x03,
    BMS_SCI_FRAME_ERROR_CMD_INVALID = 0x04,
    BMS_SCI_FRAME_ERROR_NO_PERMISSION = 0x07,
    BMS_SCI_FRAME_ERROR_NULL = 0x08
};

const BmsProtocolDriver *BmsProtocolSciFrame_GetDriver(void);
uint16_t BmsProtocolSciFrame_GetExpectedLength(const uint8_t *frame, uint16_t frame_len);

#endif
