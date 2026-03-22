#include "bms_protocol_registry.h"
#include "bms_protocol_customer_frame.h"
#include "bms_protocol_sci_frame.h"

#define BMS_PROTOCOL_REGISTRY_MAX_DRIVERS 4U

static const BmsProtocolDriver *g_protocol_drivers[BMS_PROTOCOL_REGISTRY_MAX_DRIVERS];
static uint8_t g_protocol_driver_count;

void BmsProtocolRegistry_Init(void)
{
    uint8_t i;

    g_protocol_driver_count = 0U;
    for (i = 0U; i < BMS_PROTOCOL_REGISTRY_MAX_DRIVERS; ++i)
    {
        g_protocol_drivers[i] = 0;
    }
}

bool BmsProtocolRegistry_Register(const BmsProtocolDriver *driver)
{
    if ((driver == 0) || (g_protocol_driver_count >= BMS_PROTOCOL_REGISTRY_MAX_DRIVERS))
    {
        return false;
    }

    g_protocol_drivers[g_protocol_driver_count] = driver;
    g_protocol_driver_count++;
    return true;
}

void BmsProtocolRegistry_RegisterBuiltin(void)
{
    (void)BmsProtocolRegistry_Register(BmsProtocolCustomerFrame_GetDriver());
    (void)BmsProtocolRegistry_Register(BmsProtocolSciFrame_GetDriver());
}

bool BmsProtocolRegistry_IsPossibleFrameHead(uint8_t first_byte)
{
    return (first_byte == BMS_SCI_FRAME_SLAVE_ADDR) ||
           (first_byte == BMS_SCI_FRAME_BROADCAST_ADDR) ||
           (first_byte == BMS_CUSTOM_FRAME_SOF);
}

uint16_t BmsProtocolRegistry_GetExpectedLength(const uint8_t *frame, uint16_t frame_len)
{
    uint16_t expected_len;

    expected_len = BmsProtocolCustomerFrame_GetExpectedLength(frame, frame_len);
    if (expected_len != 0U)
    {
        return expected_len;
    }

    return BmsProtocolSciFrame_GetExpectedLength(frame, frame_len);
}

bool BmsProtocolRegistry_Dispatch(BmsContext *ctx,
                                  BmsConfig *cfg,
                                  const uint8_t *frame,
                                  uint16_t frame_len,
                                  uint8_t *response,
                                  uint16_t response_capacity,
                                  uint16_t *response_len)
{
    uint8_t i;

    if ((frame == 0) || (response == 0) || (response_len == 0))
    {
        return false;
    }

    for (i = 0U; i < g_protocol_driver_count; ++i)
    {
        const BmsProtocolDriver *driver = g_protocol_drivers[i];

        if ((driver != 0) && (driver->detect != 0) && driver->detect(frame, frame_len))
        {
            if (driver->handle == 0)
            {
                return false;
            }

            return driver->handle(ctx, cfg, frame, frame_len, response, response_capacity, response_len);
        }
    }

    return false;
}
