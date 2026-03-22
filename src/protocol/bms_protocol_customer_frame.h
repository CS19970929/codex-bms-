#ifndef BMS_PROTOCOL_CUSTOMER_FRAME_H
#define BMS_PROTOCOL_CUSTOMER_FRAME_H

#include "bms_protocol_if.h"

#include <stdint.h>

enum
{
    BMS_CUSTOM_FRAME_SOF = 0x55,
    BMS_CUSTOM_FRAME_CMD_HELLO = 0x10,
    BMS_CUSTOM_FRAME_CMD_STATUS = 0x11,
    BMS_CUSTOM_FRAME_STATUS_OK = 0x00,
    BMS_CUSTOM_FRAME_STATUS_ERROR = 0x01
};

const BmsProtocolDriver *BmsProtocolCustomerFrame_GetDriver(void);
uint16_t BmsProtocolCustomerFrame_GetExpectedLength(const uint8_t *frame, uint16_t frame_len);

#endif
