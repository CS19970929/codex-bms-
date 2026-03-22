#include "bms_protocol_sci_frame.h"
#include "bms_protocol_sci.h"
#include "bms_protocol_sci_map.h"

#include <string.h>

enum
{
    BMS_SCI_FRAME_FIXED_REQ_LEN = 8U,
    BMS_SCI_FRAME_MAX_REG_COUNT = 64U
};

static uint16_t BmsProtocolSciFrame_Crc16Rtu(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint16_t crc = 0xFFFFU;
    uint8_t bit;

    for (i = 0U; i < len; ++i)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; ++bit)
        {
            if ((crc & 0x0001U) != 0U)
            {
                crc >>= 1U;
                crc ^= 0xA001U;
            }
            else
            {
                crc >>= 1U;
            }
        }
    }

    return crc;
}

uint16_t BmsProtocolSciFrame_GetExpectedLength(const uint8_t *frame, uint16_t frame_len)
{
    uint16_t reg_count;
    uint16_t byte_count;

    if ((frame == 0) || (frame_len < 2U))
    {
        return 0U;
    }

    if ((frame[0] != BMS_SCI_FRAME_SLAVE_ADDR) && (frame[0] != BMS_SCI_FRAME_BROADCAST_ADDR))
    {
        return 0U;
    }

    if ((frame[1] == BMS_SCI_FRAME_CMD_READ) || (frame[1] == BMS_SCI_FRAME_CMD_WRITE_SINGLE))
    {
        return BMS_SCI_FRAME_FIXED_REQ_LEN;
    }

    if (frame[1] == BMS_SCI_FRAME_CMD_WRITE_MULTI)
    {
        if (frame_len < 7U)
        {
            return 0U;
        }

        reg_count = (uint16_t)(((uint16_t)frame[4] << 8) | frame[5]);
        byte_count = frame[6];
        if ((reg_count == 0U) || (reg_count > BMS_SCI_FRAME_MAX_REG_COUNT) || (byte_count != (uint16_t)(reg_count * 2U)))
        {
            return 0U;
        }

        return (uint16_t)(9U + byte_count);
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

    return (((uint16_t)frame[expected_len - 1U] << 8) | frame[expected_len - 2U]) ==
           BmsProtocolSciFrame_Crc16Rtu(frame, (uint16_t)(expected_len - 2U));
}

static bool BmsProtocolSciFrame_BuildException(uint8_t slave_addr,
                                               uint8_t function,
                                               uint8_t error_code,
                                               uint8_t *response,
                                               uint16_t response_capacity,
                                               uint16_t *response_len)
{
    uint16_t crc;

    if ((response == 0) || (response_len == 0) || (response_capacity < 5U))
    {
        return false;
    }

    response[0] = slave_addr;
    response[1] = (uint8_t)(function | 0x80U);
    response[2] = error_code;
    crc = BmsProtocolSciFrame_Crc16Rtu(response, 3U);
    response[3] = (uint8_t)(crc & 0x00FFU);
    response[4] = (uint8_t)(crc >> 8);
    *response_len = 5U;
    return true;
}

static uint8_t BmsProtocolSciFrame_ClassifyReadError(uint16_t start_addr, uint16_t reg_count)
{
    if (!BmsProtocolSci_IsReadableRange(start_addr, reg_count))
    {
        return BMS_SCI_FRAME_ERROR_ADDR_INVALID;
    }

    if (BmsProtocolSci_GetAccess(start_addr) == BMS_SCI_ACCESS_NONE)
    {
        return BMS_SCI_FRAME_ERROR_ADDR_INVALID;
    }

    return BMS_SCI_FRAME_ERROR_NULL;
}

static uint8_t BmsProtocolSciFrame_ClassifyWriteError(uint16_t start_addr, uint16_t reg_count)
{
    const BmsSciAccess access = BmsProtocolSci_GetAccess(start_addr);

    if (!BmsProtocolSci_IsWritableRange(start_addr, reg_count))
    {
        return (access == BMS_SCI_ACCESS_RO) ? BMS_SCI_FRAME_ERROR_NO_PERMISSION : BMS_SCI_FRAME_ERROR_ADDR_INVALID;
    }

    if (access != BMS_SCI_ACCESS_RW)
    {
        return BMS_SCI_FRAME_ERROR_NO_PERMISSION;
    }

    return BMS_SCI_FRAME_ERROR_NULL;
}

static bool BmsProtocolSciFrame_IsMultiWritePageConsistent(uint16_t start_addr, uint16_t reg_count)
{
    uint16_t last_addr;

    if (reg_count == 0U)
    {
        return false;
    }

    last_addr = (uint16_t)(start_addr + reg_count - 1U);

    if (BmsSciMap_IsProtectPage(start_addr))
    {
        return BmsSciMap_IsProtectPage(last_addr);
    }

    if (BmsSciMap_IsOtherPage(start_addr))
    {
        return BmsSciMap_IsOtherPage(last_addr);
    }

    return false;
}

static bool BmsProtocolSciFrame_BuildReadResponse(uint8_t slave_addr,
                                                  uint16_t reg_count,
                                                  const uint16_t *payload,
                                                  uint8_t *response,
                                                  uint16_t response_capacity,
                                                  uint16_t *response_len)
{
    uint16_t i;
    uint16_t length = (uint16_t)(5U + (reg_count * 2U));
    uint16_t crc;

    if ((payload == 0) || (response == 0) || (response_len == 0) || (length > response_capacity))
    {
        return false;
    }

    response[0] = slave_addr;
    response[1] = BMS_SCI_FRAME_CMD_READ;
    response[2] = (uint8_t)(reg_count * 2U);
    for (i = 0U; i < reg_count; ++i)
    {
        response[3U + (i * 2U)] = (uint8_t)(payload[i] >> 8);
        response[4U + (i * 2U)] = (uint8_t)(payload[i] & 0xFFU);
    }

    crc = BmsProtocolSciFrame_Crc16Rtu(response, (uint16_t)(length - 2U));
    response[length - 2U] = (uint8_t)(crc & 0x00FFU);
    response[length - 1U] = (uint8_t)(crc >> 8);
    *response_len = length;
    return true;
}

static bool BmsProtocolSciFrame_BuildWriteAck(const uint8_t *request,
                                              uint16_t ack_len,
                                              uint8_t *response,
                                              uint16_t response_capacity,
                                              uint16_t *response_len)
{
    if ((request == 0) || (response == 0) || (response_len == 0) || (ack_len > response_capacity))
    {
        return false;
    }

    memcpy(response, request, ack_len);
    *response_len = ack_len;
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
    uint16_t crc;
    uint16_t i;
    bool is_broadcast;

    if ((ctx == 0) || (cfg == 0) || !BmsProtocolSciFrame_Detect(frame, frame_len))
    {
        return false;
    }

    ctx->comm_active = true;
    is_broadcast = (frame[0] == BMS_SCI_FRAME_BROADCAST_ADDR);
    start_addr = (uint16_t)(((uint16_t)frame[2] << 8) | frame[3]);
    memset(regs, 0, sizeof(regs));

    if (frame[1] == BMS_SCI_FRAME_CMD_READ)
    {
        BmsSciReadRequest req;
        reg_count = (uint16_t)(((uint16_t)frame[4] << 8) | frame[5]);
        if ((reg_count == 0U) || (reg_count > BMS_SCI_FRAME_MAX_REG_COUNT))
        {
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_READ,
                                                      BMS_SCI_FRAME_ERROR_DATA_INVALID,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        req.start_addr = start_addr;
        req.reg_count = reg_count;
        req.buffer = regs;

        if (!BmsProtocolSci_ReadWithConfig(ctx, cfg, &req))
        {
            const uint8_t error = BmsProtocolSciFrame_ClassifyReadError(start_addr, reg_count);
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_READ,
                                                      error,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        return BmsProtocolSciFrame_BuildReadResponse(BMS_SCI_FRAME_SLAVE_ADDR,
                                                     reg_count,
                                                     regs,
                                                     response,
                                                     response_capacity,
                                                     response_len);
    }

    if (frame[1] == BMS_SCI_FRAME_CMD_WRITE_SINGLE)
    {
        BmsSciWriteRequest req;
        reg_count = 1U;
        regs[0] = (uint16_t)(((uint16_t)frame[4] << 8) | frame[5]);

        req.start_addr = start_addr;
        req.reg_count = reg_count;
        req.buffer = regs;

        if (!BmsProtocolSci_Write(ctx, cfg, &req))
        {
            const uint8_t error = BmsProtocolSciFrame_ClassifyWriteError(start_addr, reg_count);
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_WRITE_SINGLE,
                                                      error,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        if (is_broadcast)
        {
            *response_len = 0U;
            return true;
        }

        crc = BmsProtocolSciFrame_Crc16Rtu(frame, 6U);
        regs[0] = crc;
        return BmsProtocolSciFrame_BuildWriteAck(frame, 8U, response, response_capacity, response_len);
    }

    if (frame[1] == BMS_SCI_FRAME_CMD_WRITE_MULTI)
    {
        BmsSciWriteRequest req;
        const uint16_t byte_count = frame[6];
        reg_count = (uint16_t)(((uint16_t)frame[4] << 8) | frame[5]);
        if ((reg_count == 0U) || (reg_count > BMS_SCI_FRAME_MAX_REG_COUNT))
        {
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_WRITE_MULTI,
                                                      BMS_SCI_FRAME_ERROR_DATA_INVALID,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        if (byte_count != (uint16_t)(reg_count * 2U))
        {
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_WRITE_MULTI,
                                                      BMS_SCI_FRAME_ERROR_DATA_INVALID,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        if (BmsProtocolSci_IsControlCommand(start_addr))
        {
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_WRITE_MULTI,
                                                      BMS_SCI_FRAME_ERROR_CMD_INVALID,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        if (!BmsProtocolSciFrame_IsMultiWritePageConsistent(start_addr, reg_count))
        {
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_WRITE_MULTI,
                                                      BMS_SCI_FRAME_ERROR_ADDR_INVALID,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        for (i = 0U; i < reg_count; ++i)
        {
            regs[i] = (uint16_t)(((uint16_t)frame[7U + (i * 2U)] << 8) | frame[8U + (i * 2U)]);
        }

        req.start_addr = start_addr;
        req.reg_count = reg_count;
        req.buffer = regs;

        if (!BmsProtocolSci_Write(ctx, cfg, &req))
        {
            const uint8_t error = BmsProtocolSciFrame_ClassifyWriteError(start_addr, reg_count);
            return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                                      BMS_SCI_FRAME_CMD_WRITE_MULTI,
                                                      error,
                                                      response,
                                                      response_capacity,
                                                      response_len);
        }

        if (is_broadcast)
        {
            *response_len = 0U;
            return true;
        }

        return BmsProtocolSciFrame_BuildWriteAck(frame, 6U, response, response_capacity, response_len);
    }

    return BmsProtocolSciFrame_BuildException(BMS_SCI_FRAME_SLAVE_ADDR,
                                              frame[1],
                                              BMS_SCI_FRAME_ERROR_CMD_INVALID,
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
