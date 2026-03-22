#include "bms_nvram.h"

#include <string.h>

#define BMS_NVRAM_MAGIC   0x424D5331UL
#define BMS_NVRAM_VERSION 0x0001U
#define BMS_NVRAM_SLOT_COUNT 2U
#define BMS_NVRAM_DEFER_SAVE_DELAY_MS 5000U

static BmsNvramImage g_bms_nvram_slots[BMS_NVRAM_SLOT_COUNT];
static bool g_bms_nvram_valid[BMS_NVRAM_SLOT_COUNT];
static uint32_t g_bms_nvram_sequence;
static const BmsNvramBackend *g_bms_nvram_backend;
static bool g_bms_nvram_save_pending;
static uint32_t g_bms_nvram_defer_ms;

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
    image->sequence = ++g_bms_nvram_sequence;
    image->version = BMS_NVRAM_VERSION;
    image->config = *cfg;
    image->estimator = *estimator;
    image->crc32 = BmsNvram_CalcCrc32((const uint8_t *)image, (uint32_t)sizeof(*image) - sizeof(image->crc32));
}

static bool BmsNvram_DefaultReadSlot(uint8_t slot, BmsNvramImage *image)
{
    if ((slot >= BMS_NVRAM_SLOT_COUNT) || (image == 0) || (!g_bms_nvram_valid[slot]))
    {
        return false;
    }

    *image = g_bms_nvram_slots[slot];
    return true;
}

static bool BmsNvram_DefaultWriteSlot(uint8_t slot, const BmsNvramImage *image)
{
    if ((slot >= BMS_NVRAM_SLOT_COUNT) || (image == 0))
    {
        return false;
    }

    g_bms_nvram_slots[slot] = *image;
    g_bms_nvram_valid[slot] = true;
    return true;
}

void BmsNvram_SetBackend(const BmsNvramBackend *backend)
{
    g_bms_nvram_backend = backend;
}

void BmsNvram_InitRuntime(void)
{
    g_bms_nvram_save_pending = false;
    g_bms_nvram_defer_ms = 0U;
}

bool BmsNvram_Load(BmsConfig *cfg, BmsEstimator *estimator)
{
    uint8_t slot;
    bool found = false;
    BmsNvramImage selected;

    if ((cfg == 0) || (estimator == 0))
    {
        return false;
    }

    for (slot = 0U; slot < BMS_NVRAM_SLOT_COUNT; ++slot)
    {
        BmsNvramImage image;
        const bool ok = (g_bms_nvram_backend != 0) ? g_bms_nvram_backend->read_slot(slot, &image)
                                                   : BmsNvram_DefaultReadSlot(slot, &image);
        if (!ok)
        {
            continue;
        }

        if ((image.magic != BMS_NVRAM_MAGIC) ||
            (image.version != BMS_NVRAM_VERSION) ||
            (image.crc32 != BmsNvram_CalcCrc32((const uint8_t *)&image, (uint32_t)sizeof(image) - sizeof(image.crc32))))
        {
            continue;
        }

        if ((!found) || (image.sequence > selected.sequence))
        {
            selected = image;
            found = true;
        }
    }

    if (!found)
    {
        return false;
    }

    g_bms_nvram_sequence = selected.sequence;
    *cfg = selected.config;
    *estimator = selected.estimator;
    return true;
}

bool BmsNvram_Save(const BmsConfig *cfg, const BmsEstimator *estimator)
{
    BmsNvramImage image;
    uint8_t slot;

    if ((cfg == 0) || (estimator == 0))
    {
        return false;
    }

    BmsNvram_BuildImage(&image, cfg, estimator);
    slot = (uint8_t)(image.sequence % BMS_NVRAM_SLOT_COUNT);

    if ((g_bms_nvram_backend != 0) ? g_bms_nvram_backend->write_slot(slot, &image)
                                   : BmsNvram_DefaultWriteSlot(slot, &image))
    {
        g_bms_nvram_save_pending = false;
        g_bms_nvram_defer_ms = 0U;
        return true;
    }

    return false;
}

void BmsNvram_RequestDeferredSave(void)
{
    g_bms_nvram_save_pending = true;
    g_bms_nvram_defer_ms = BMS_NVRAM_DEFER_SAVE_DELAY_MS;
}

bool BmsNvram_ServiceDeferred(const BmsConfig *cfg, const BmsEstimator *estimator, uint32_t elapsed_ms)
{
    if (!g_bms_nvram_save_pending)
    {
        return false;
    }

    if (elapsed_ms >= g_bms_nvram_defer_ms)
    {
        g_bms_nvram_defer_ms = 0U;
        return BmsNvram_Save(cfg, estimator);
    }

    g_bms_nvram_defer_ms -= elapsed_ms;
    return false;
}
