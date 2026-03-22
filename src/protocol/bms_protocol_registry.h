#ifndef BMS_PROTOCOL_REGISTRY_H
#define BMS_PROTOCOL_REGISTRY_H

#include "bms_protocol_if.h"

#include <stdbool.h>
#include <stdint.h>

void BmsProtocolRegistry_Init(void);
bool BmsProtocolRegistry_Register(const BmsProtocolDriver *driver);
void BmsProtocolRegistry_RegisterBuiltin(void);
bool BmsProtocolRegistry_IsPossibleFrameHead(uint8_t first_byte);
uint16_t BmsProtocolRegistry_GetExpectedLength(const uint8_t *frame, uint16_t frame_len);
bool BmsProtocolRegistry_Dispatch(BmsContext *ctx,
                                  BmsConfig *cfg,
                                  const uint8_t *frame,
                                  uint16_t frame_len,
                                  uint8_t *response,
                                  uint16_t response_capacity,
                                  uint16_t *response_len);

#endif
