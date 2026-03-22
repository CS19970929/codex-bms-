#ifndef BMS_NVRAM_H
#define BMS_NVRAM_H

#include "bms_types.h"

typedef struct
{
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    BmsConfig config;
    BmsEstimator estimator;
    uint32_t crc32;
} BmsNvramImage;

bool BmsNvram_Load(BmsConfig *cfg, BmsEstimator *estimator);
bool BmsNvram_Save(const BmsConfig *cfg, const BmsEstimator *estimator);

#endif
