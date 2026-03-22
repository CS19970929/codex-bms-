#ifndef BMS_PROTOCOL_SCI_H
#define BMS_PROTOCOL_SCI_H

#include "bms_types.h"

typedef struct
{
    uint16_t start_addr;
    uint16_t reg_count;
    uint16_t *buffer;
} BmsSciReadRequest;

typedef struct
{
    uint16_t start_addr;
    uint16_t reg_count;
    const uint16_t *buffer;
} BmsSciWriteRequest;

typedef enum
{
    BMS_SCI_ACCESS_NONE = 0,
    BMS_SCI_ACCESS_RO,
    BMS_SCI_ACCESS_RW
} BmsSciAccess;

bool BmsProtocolSci_Read(const BmsContext *ctx, const BmsSciReadRequest *req);
bool BmsProtocolSci_ReadWithConfig(const BmsContext *ctx, const BmsConfig *cfg, const BmsSciReadRequest *req);
bool BmsProtocolSci_Write(BmsContext *ctx, BmsConfig *cfg, const BmsSciWriteRequest *req);
BmsSciAccess BmsProtocolSci_GetAccess(uint16_t start_addr);
bool BmsProtocolSci_IsControlCommand(uint16_t addr);
bool BmsProtocolSci_IsReadableRange(uint16_t start_addr, uint16_t reg_count);
bool BmsProtocolSci_IsWritableRange(uint16_t start_addr, uint16_t reg_count);

#endif
