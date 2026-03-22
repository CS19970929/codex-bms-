#ifndef BMS_NVRAM_H
#define BMS_NVRAM_H

#include "bms_types.h"

typedef struct
{
    uint32_t magic;
    uint32_t sequence;
    uint16_t version;
    uint16_t reserved;
    BmsConfig config;
    BmsEstimator estimator;
    uint32_t crc32;
} BmsNvramImage;

typedef struct
{
    bool (*read_slot)(uint8_t slot, BmsNvramImage *image);
    bool (*write_slot)(uint8_t slot, const BmsNvramImage *image);
} BmsNvramBackend;

void BmsNvram_SetBackend(const BmsNvramBackend *backend);
void BmsNvram_InitRuntime(void);
bool BmsNvram_Load(BmsConfig *cfg, BmsEstimator *estimator);
bool BmsNvram_Save(const BmsConfig *cfg, const BmsEstimator *estimator);
void BmsNvram_RequestDeferredSave(void);
bool BmsNvram_ServiceDeferred(const BmsConfig *cfg, const BmsEstimator *estimator, uint32_t elapsed_ms);

#endif
