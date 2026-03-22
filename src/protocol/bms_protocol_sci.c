#include "bms_protocol_sci.h"

/*
 * This file is intentionally minimal.
 * The future implementation must preserve the original Sci_Upper address map.
 * The protocol layer should only map addresses <-> BmsContext/BmsConfig.
 */

bool BmsProtocolSci_Read(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    (void)ctx;
    (void)req;
    return false;
}

bool BmsProtocolSci_Write(BmsContext *ctx, BmsConfig *cfg, const BmsSciWriteRequest *req)
{
    (void)ctx;
    (void)cfg;
    (void)req;
    return false;
}
