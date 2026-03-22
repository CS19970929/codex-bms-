#include "bms_protocol_customer_frame.h"

static uint8_t BmsProtocolCustomerFrame_Checksum(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint8_t sum = 0U;

    for (i = 0U; i < len; ++i)
    {
        sum ^= data[i];
    }

    return sum;
}

uint16_t BmsProtocolCustomerFrame_GetExpectedLength(const uint8_t *frame, uint16_t frame_len)
{
    if ((frame == 0) || (frame_len < 3U) || (frame[0] != BMS_CUSTOM_FRAME_SOF))
    {
        return 0U;
    }

    return (uint16_t)(4U + frame[2]);
}

static bool BmsProtocolCustomerFrame_Detect(const uint8_t *frame, uint16_t frame_len)
{
    uint16_t expected_len;

    expected_len = BmsProtocolCustomerFrame_GetExpectedLength(frame, frame_len);
    if ((expected_len == 0U) || (frame_len != expected_len))
    {
        return false;
    }

    return frame[expected_len - 1U] == BmsProtocolCustomerFrame_Checksum(frame, (uint16_t)(expected_len - 1U));
}

static bool BmsProtocolCustomerFrame_Handle(BmsContext *ctx,
                                            BmsConfig *cfg,
                                            const uint8_t *frame,
                                            uint16_t frame_len,
                                            uint8_t *response,
                                            uint16_t response_capacity,
                                            uint16_t *response_len)
{
    uint8_t payload_len = 0U;

    (void)cfg;

    if ((ctx == 0) || (frame == 0) || (response == 0) || (response_len == 0) || !BmsProtocolCustomerFrame_Detect(frame, frame_len))
    {
        return false;
    }

    ctx->comm_active = true;

    response[0] = BMS_CUSTOM_FRAME_SOF;
    response[1] = frame[1];
    response[2] = 0U;

    if (frame[1] == BMS_CUSTOM_FRAME_CMD_HELLO)
    {
        if (response_capacity < 8U)
        {
            return false;
        }

        response[3] = BMS_CUSTOM_FRAME_STATUS_OK;
        response[4] = 'B';
        response[5] = 'M';
        response[6] = 'S';
        payload_len = 4U;
        response[2] = payload_len;
        response[7] = BmsProtocolCustomerFrame_Checksum(response, 7U);
        *response_len = 8U;
        return true;
    }

    if (frame[1] == BMS_CUSTOM_FRAME_CMD_STATUS)
    {
        if (response_capacity < 11U)
        {
            return false;
        }

        response[3] = BMS_CUSTOM_FRAME_STATUS_OK;
        response[4] = (uint8_t)ctx->run_state;
        response[5] = (uint8_t)ctx->power_state;
        response[6] = (uint8_t)(ctx->estimator.soc_permille / 10U);
        response[7] = (uint8_t)(ctx->fault_level);
        response[8] = (uint8_t)(ctx->sample.cell_count);
        response[9] = (uint8_t)(ctx->sample.temp_count);
        payload_len = 7U;
        response[2] = payload_len;
        response[10] = BmsProtocolCustomerFrame_Checksum(response, 10U);
        *response_len = 11U;
        return true;
    }

    if (response_capacity < 5U)
    {
        return false;
    }

    response[3] = BMS_CUSTOM_FRAME_STATUS_ERROR;
    response[2] = 1U;
    response[4] = BmsProtocolCustomerFrame_Checksum(response, 4U);
    *response_len = 5U;
    return true;
}

const BmsProtocolDriver *BmsProtocolCustomerFrame_GetDriver(void)
{
    static const BmsProtocolDriver driver =
    {
        "CUSTOM_DEMO",
        BmsProtocolCustomerFrame_Detect,
        BmsProtocolCustomerFrame_Handle
    };

    return &driver;
}
