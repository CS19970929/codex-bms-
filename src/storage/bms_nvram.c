#include "bms_nvram.h"

#include <string.h>

#define BMS_NVRAM_MAGIC   0x424D5331UL
#define BMS_NVRAM_VERSION 0x0001U

static BmsNvramImage g_bms_nvram_image;
static bool g_bms_nvram_valid;

static uint32_t BmsNvram_CalcCrc32(const uint8_t *data, uint32_t length)
{
    uint32_t crc = 0xFFFFFFFFUL;
    uint32_t i;
    uint32_t j;

    for (i = 0U; i < length; ++i)
    {
        crc ^= data[i];
        for (j = 0U; j < 8U; ++j)
        {
            const uint32_t mask = (uint32_t)(-(int32_t)(crc & 1U));
            crc = (crc >> 1U) ^ (0xEDB88320UL & mask);
        }
    }

    return ~crc;
}

static void BmsNvram_BuildImage(BmsNvramImage *image, const BmsConfig *cfg, const BmsEstimator *estimator)
{
    if ((image == 0) || (cfg == 0) || (estimator == 0))
    {
        return;
    }

    memset(image, 0, sizeof(*image));
    image->magic = BMS_NVRAM_MAGIC;
    image->version = BMS_NVRAM_VERSION;
    image->config = *cfg;
    image->estimator = *estimator;
    image->crc32 = BmsNvram_CalcCrc32((const uint8_t *)image, (uint32_t)sizeof(*image) - sizeof(image->crc32));
}

bool BmsNvram_Load(BmsConfig *cfg, BmsEstimator *estimator)
{
    const uint32_t expected_crc =
        BmsNvram_CalcCrc32((const uint8_t *)&g_bms_nvram_image,
                           (uint32_t)sizeof(g_bms_nvram_image) - sizeof(g_bms_nvram_image.crc32));

    if ((!g_bms_nvram_valid) || (cfg == 0) || (estimator == 0))
    {
        return false;
    }

    if ((g_bms_nvram_image.magic != BMS_NVRAM_MAGIC) ||
        (g_bms_nvram_image.version != BMS_NVRAM_VERSION) ||
        (g_bms_nvram_image.crc32 != expected_crc))
    {
        return false;
    }

    *cfg = g_bms_nvram_image.config;
    *estimator = g_bms_nvram_image.estimator;
    return true;
}

bool BmsNvram_Save(const BmsConfig *cfg, const BmsEstimator *estimator)
{
    if ((cfg == 0) || (estimator == 0))
    {
        return false;
    }

    BmsNvram_BuildImage(&g_bms_nvram_image, cfg, estimator);
    g_bms_nvram_valid = true;
    return true;
}
