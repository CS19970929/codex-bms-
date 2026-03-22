#include "bms_protocol_sci_frame.h"
#include "bms_protocol_sci.h"

#include <string.h>

enum
{
    BMS_SCI_FRAME_MIN_LEN = 6U,
    BMS_SCI_FRAME_MAX_REG_COUNT = 64U
};

static uint8_t BmsProtocolSciFrame_Checksum(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint8_t sum = 0U;

    for (i = 1U; i < len; ++i)
    {
        sum = (uint8_t)(sum + data[i]);
    }

    return sum;
}

uint16_t BmsProtocolSciFrame_GetExpectedLength(const uint8_t *frame, uint16_t frame_len)
{
    uint16_t reg_count;

    if ((frame == 0) || (frame_len < 5U) || (frame[0] != BMS_SCI_FRAME_SOF))
    {
        return 0U;
    }

    reg_count = frame[4];
    if (reg_count > BMS_SCI_FRAME_MAX_REG_COUNT)
    {
        return 0U;
    }

    if (frame[1] == BMS_SCI_FRAME_CMD_READ)
    {
        return BMS_SCI_FRAME_MIN_LEN;
    }

    if (frame[1] == BMS_SCI_FRAME_CMD_WRITE)
    {
        return (uint16_t)(BMS_SCI_FRAME_MIN_LEN + (reg_count * 2U));
    }

    return 0U;
}

static bool BmsProtocolSciFrame_Detect(const uint8_t *frame, uint16_t frame_len)
{
    uint16_t expected_len;

    expected_len = BmsProtocolSciFrame_GetExpectedLength(frame, frame_len);
    if ((expected_len == 0U) || (frame_len != expected_len))
    {
        return false;
    }

    return frame[expected_len - 1U] == BmsProtocolSciFrame_Checksum(frame, (uint16_t)(expected_len - 1U));
}

static bool BmsProtocolSciFrame_BuildResponse(uint8_t status,
                                              uint16_t start_addr,
                                              const uint16_t *payload,
                                              uint16_t reg_count,
                                              uint8_t *response,
                                              uint16_t response_capacity,
                                              uint16_t *response_len)
{
    uint16_t i;
    uint16_t length = (uint16_t)(6U + (reg_count * 2U));

    if ((response == 0) || (response_len == 0) || (length > response_capacity))
    {
        return false;
    }

    response[0] = BMS_SCI_FRAME_SOF;
    response[1] = status;
    response[2] = (uint8_t)(start_addr >> 8);
    response[3] = (uint8_t)(start_addr & 0xFFU);
    response[4] = (uint8_t)reg_count;

    for (i = 0U; i < reg_count; ++i)
    {
        response[5U + (i * 2U)] = (uint8_t)(payload[i] >> 8);
        response[6U + (i * 2U)] = (uint8_t)(payload[i] & 0xFFU);
    }

    response[length - 1U] = BmsProtocolSciFrame_Checksum(response, (uint16_t)(length - 1U));
    *response_len = length;
    return true;
}

static bool BmsProtocolSciFrame_Handle(BmsContext *ctx,
                                       BmsConfig *cfg,
                                       const uint8_t *frame,
                                       uint16_t frame_len,
                                       uint8_t *response,
                                       uint16_t response_capacity,
                                       uint16_t *response_len)
{
    uint16_t start_addr;
    uint16_t reg_count;
    uint16_t regs[BMS_SCI_FRAME_MAX_REG_COUNT];
    uint16_t i;

    if ((ctx == 0) || (cfg == 0) || !BmsProtocolSciFrame_Detect(frame, frame_len))
    {
        return false;
    }

    ctx->comm_active = true;
    start_addr = (uint16_t)(((uint16_t)frame[2] << 8) | frame[3]);
    reg_count = frame[4];
    memset(regs, 0, sizeof(regs));

    if (frame[1] == BMS_SCI_FRAME_CMD_READ)
    {
        BmsSciReadRequest req;

        req.start_addr = start_addr;
        req.reg_count = reg_count;
        req.buffer = regs;

        if (!BmsProtocolSci_ReadWithConfig(ctx, cfg, &req))
        {
            return BmsProtocolSciFrame_BuildResponse(BMS_SCI_FRAME_STATUS_ERROR,
                                                     start_addr,
                                                     regs,
                                                     0U,
                                                     response,
                                                     response_capacity,
                                                     response_len);
        }

        return BmsProtocolSciFrame_BuildResponse(BMS_SCI_FRAME_STATUS_OK,
                                                 start_addr,
                                                 regs,
                                                 reg_count,
                                                 response,
                                                 response_capacity,
                                                 response_len);
    }

    if (frame[1] == BMS_SCI_FRAME_CMD_WRITE)
    {
        BmsSciWriteRequest req;
        for (i = 0U; i < reg_count; ++i)
        {
            regs[i] = (uint16_t)(((uint16_t)frame[5U + (i * 2U)] << 8) | frame[6U + (i * 2U)]);
        }

        req.start_addr = start_addr;
        req.reg_count = reg_count;
        req.buffer = regs;

        if (!BmsProtocolSci_Write(ctx, cfg, &req))
        {
            return BmsProtocolSciFrame_BuildResponse(BMS_SCI_FRAME_STATUS_ERROR,
                                                     start_addr,
                                                     regs,
                                                     0U,
                                                     response,
                                                     response_capacity,
                                                     response_len);
        }

        return BmsProtocolSciFrame_BuildResponse(BMS_SCI_FRAME_STATUS_OK,
                                                 start_addr,
                                                 regs,
                                                 0U,
                                                 response,
                                                 response_capacity,
                                                 response_len);
    }

    return BmsProtocolSciFrame_BuildResponse(BMS_SCI_FRAME_STATUS_UNSUPPORTED,
                                             start_addr,
                                             regs,
                                             0U,
                                             response,
                                             response_capacity,
                                             response_len);
}

const BmsProtocolDriver *BmsProtocolSciFrame_GetDriver(void)
{
    static const BmsProtocolDriver driver =
    {
        "SCI",
        BmsProtocolSciFrame_Detect,
        BmsProtocolSciFrame_Handle
    };

    return &driver;
}
