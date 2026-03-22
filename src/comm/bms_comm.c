#include "bms_comm.h"
#include "bms_board.h"
#include "bms_protocol_registry.h"
#include "bms_protocol_sci_frame.h"

#include <string.h>

enum
{
    BMS_COMM_RX_BUFFER_SIZE = 256U,
    BMS_COMM_TX_BUFFER_SIZE = 192U
};

static BmsContext *g_comm_ctx;
static BmsConfig *g_comm_cfg;
static uint8_t g_comm_rx_buffer[BMS_COMM_RX_BUFFER_SIZE];
static uint16_t g_comm_rx_length;
static uint8_t g_comm_tx_buffer[BMS_COMM_TX_BUFFER_SIZE];

static void BmsComm_DropBytes(uint16_t drop_count)
{
    if (drop_count >= g_comm_rx_length)
    {
        g_comm_rx_length = 0U;
        return;
    }

    memmove(g_comm_rx_buffer, &g_comm_rx_buffer[drop_count], (size_t)(g_comm_rx_length - drop_count));
    g_comm_rx_length = (uint16_t)(g_comm_rx_length - drop_count);
}

static void BmsComm_AlignFrameHead(void)
{
    uint16_t i;

    for (i = 0U; i < g_comm_rx_length; ++i)
    {
        if (g_comm_rx_buffer[i] == BMS_SCI_FRAME_SOF)
        {
            break;
        }
    }

    if (i != 0U)
    {
        BmsComm_DropBytes(i);
    }
}

static bool BmsComm_ProcessFrame(void)
{
    uint16_t expected_len;
    uint16_t response_len = 0U;

    if (g_comm_rx_length == 0U)
    {
        return false;
    }

    BmsComm_AlignFrameHead();
    expected_len = BmsProtocolSciFrame_GetExpectedLength(g_comm_rx_buffer, g_comm_rx_length);

    if (expected_len == 0U)
    {
        BmsComm_DropBytes(1U);
        return g_comm_rx_length != 0U;
    }

    if (g_comm_rx_length < expected_len)
    {
        return false;
    }

    if (BmsProtocolRegistry_Dispatch(g_comm_ctx,
                                     g_comm_cfg,
                                     g_comm_rx_buffer,
                                     expected_len,
                                     g_comm_tx_buffer,
                                     BMS_COMM_TX_BUFFER_SIZE,
                                     &response_len))
    {
        (void)BmsBoard_CommWrite(g_comm_tx_buffer, response_len);
    }

    BmsComm_DropBytes(expected_len);
    return g_comm_rx_length != 0U;
}

void BmsComm_Init(BmsContext *ctx, BmsConfig *cfg)
{
    g_comm_ctx = ctx;
    g_comm_cfg = cfg;
    g_comm_rx_length = 0U;
    memset(g_comm_rx_buffer, 0, sizeof(g_comm_rx_buffer));
    memset(g_comm_tx_buffer, 0, sizeof(g_comm_tx_buffer));
    BmsProtocolRegistry_Init();
    BmsProtocolRegistry_RegisterBuiltin();
}

void BmsComm_Poll(void)
{
    uint8_t byte;

    while (BmsBoard_CommReadByte(&byte))
    {
        if (g_comm_rx_length < BMS_COMM_RX_BUFFER_SIZE)
        {
            g_comm_rx_buffer[g_comm_rx_length] = byte;
            g_comm_rx_length++;
        }
        else
        {
            BmsComm_DropBytes(1U);
            g_comm_rx_buffer[g_comm_rx_length - 1U] = byte;
        }
    }

    while (BmsComm_ProcessFrame())
    {
    }
}
