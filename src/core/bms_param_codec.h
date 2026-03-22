#ifndef BMS_PARAM_CODEC_H
#define BMS_PARAM_CODEC_H

#include "bms_types.h"

#include <stdbool.h>
#include <stdint.h>

#define BMS_PARAM_PROTECT_WORDS 32U
#define BMS_PARAM_OTHER_WORDS   32U

void BmsParam_EncodeProtect(const BmsConfig *cfg, uint16_t *page_words, uint16_t word_count);
void BmsParam_EncodeOther(const BmsConfig *cfg, uint16_t *page_words, uint16_t word_count);
bool BmsParam_DecodeProtect(BmsConfig *cfg, uint16_t start_offset, const uint16_t *values, uint16_t word_count);
bool BmsParam_DecodeOther(BmsConfig *cfg, uint16_t start_offset, const uint16_t *values, uint16_t word_count);

#endif
