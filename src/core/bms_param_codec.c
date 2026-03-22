#include "bms_param_codec.h"

#include <string.h>

enum
{
    BMS_PROTECT_IDX_CELL_OV_TH = 0,
    BMS_PROTECT_IDX_CELL_OV_REL,
    BMS_PROTECT_IDX_CELL_UV_TH,
    BMS_PROTECT_IDX_CELL_UV_REL,
    BMS_PROTECT_IDX_CHG_OT_TH,
    BMS_PROTECT_IDX_CHG_OT_REL,
    BMS_PROTECT_IDX_CHG_UT_TH,
    BMS_PROTECT_IDX_CHG_UT_REL,
    BMS_PROTECT_IDX_DSG_OT_TH,
    BMS_PROTECT_IDX_DSG_OT_REL,
    BMS_PROTECT_IDX_DSG_UT_TH,
    BMS_PROTECT_IDX_DSG_UT_REL
};

enum
{
    BMS_OTHER_IDX_BAL_START = 0,
    BMS_OTHER_IDX_BAL_DELTA,
    BMS_OTHER_IDX_BAL_RELEASE,
    BMS_OTHER_IDX_SLEEP_DELAY,
    BMS_OTHER_IDX_IDLE_DELAY,
    BMS_OTHER_IDX_CAP_NOM_L,
    BMS_OTHER_IDX_CAP_NOM_H,
    BMS_OTHER_IDX_CAP_DESIGN_L,
    BMS_OTHER_IDX_CAP_DESIGN_H,
    BMS_OTHER_IDX_CAP_FLOOR_L,
    BMS_OTHER_IDX_CAP_FLOOR_H,
    BMS_OTHER_IDX_CUR_DEADBAND,
    BMS_OTHER_IDX_SLEEP_POLL_MS,
    BMS_OTHER_IDX_SLEEP_WAKE_WINDOW_MS
};

static void BmsParam_SetU32Words(uint16_t *page_words, uint16_t index_l, uint32_t value)
{
    page_words[index_l] = (uint16_t)(value & 0xFFFFU);
    page_words[index_l + 1U] = (uint16_t)((value >> 16) & 0xFFFFU);
}

static uint32_t BmsParam_GetU32Words(const uint16_t *page_words, uint16_t index_l)
{
    return (uint32_t)page_words[index_l] | ((uint32_t)page_words[index_l + 1U] << 16);
}

static bool BmsParam_ValidateOther(const uint16_t *page_words)
{
    const uint16_t sleep_poll_ms = page_words[BMS_OTHER_IDX_SLEEP_POLL_MS];
    const uint16_t sleep_wake_window_ms = page_words[BMS_OTHER_IDX_SLEEP_WAKE_WINDOW_MS];

    if ((sleep_poll_ms != 0U) && (sleep_poll_ms < 500U))
    {
        return false;
    }

    if (sleep_poll_ms > 60000U)
    {
        return false;
    }

    if (sleep_wake_window_ms > 10000U)
    {
        return false;
    }

    if ((sleep_poll_ms != 0U) &&
        (sleep_wake_window_ms != 0U) &&
        (sleep_wake_window_ms >= sleep_poll_ms))
    {
        return false;
    }

    return true;
}

void BmsParam_EncodeProtect(const BmsConfig *cfg, uint16_t *page_words, uint16_t word_count)
{
    if ((cfg == 0) || (page_words == 0) || (word_count < BMS_PARAM_PROTECT_WORDS))
    {
        return;
    }

    memset(page_words, 0, word_count * sizeof(uint16_t));

    page_words[BMS_PROTECT_IDX_CELL_OV_TH] = cfg->cell_ov_th_mv;
    page_words[BMS_PROTECT_IDX_CELL_OV_REL] = cfg->cell_ov_rel_mv;
    page_words[BMS_PROTECT_IDX_CELL_UV_TH] = cfg->cell_uv_th_mv;
    page_words[BMS_PROTECT_IDX_CELL_UV_REL] = cfg->cell_uv_rel_mv;
    page_words[BMS_PROTECT_IDX_CHG_OT_TH] = (uint16_t)cfg->chg_ot_th_dC;
    page_words[BMS_PROTECT_IDX_CHG_OT_REL] = (uint16_t)cfg->chg_ot_rel_dC;
    page_words[BMS_PROTECT_IDX_CHG_UT_TH] = (uint16_t)cfg->chg_ut_th_dC;
    page_words[BMS_PROTECT_IDX_CHG_UT_REL] = (uint16_t)cfg->chg_ut_rel_dC;
    page_words[BMS_PROTECT_IDX_DSG_OT_TH] = (uint16_t)cfg->dsg_ot_th_dC;
    page_words[BMS_PROTECT_IDX_DSG_OT_REL] = (uint16_t)cfg->dsg_ot_rel_dC;
    page_words[BMS_PROTECT_IDX_DSG_UT_TH] = (uint16_t)cfg->dsg_ut_th_dC;
    page_words[BMS_PROTECT_IDX_DSG_UT_REL] = (uint16_t)cfg->dsg_ut_rel_dC;
}

void BmsParam_EncodeOther(const BmsConfig *cfg, uint16_t *page_words, uint16_t word_count)
{
    if ((cfg == 0) || (page_words == 0) || (word_count < BMS_PARAM_OTHER_WORDS))
    {
        return;
    }

    memset(page_words, 0, word_count * sizeof(uint16_t));

    page_words[BMS_OTHER_IDX_BAL_START] = cfg->balance_start_mv;
    page_words[BMS_OTHER_IDX_BAL_DELTA] = cfg->balance_delta_mv;
    page_words[BMS_OTHER_IDX_BAL_RELEASE] = cfg->balance_release_mv;
    page_words[BMS_OTHER_IDX_SLEEP_DELAY] = cfg->sleep_entry_delay_s;
    page_words[BMS_OTHER_IDX_IDLE_DELAY] = cfg->idle_entry_delay_s;
    BmsParam_SetU32Words(page_words, BMS_OTHER_IDX_CAP_NOM_L, cfg->nominal_capacity_mah);
    BmsParam_SetU32Words(page_words, BMS_OTHER_IDX_CAP_DESIGN_L, cfg->design_capacity_mah);
    BmsParam_SetU32Words(page_words, BMS_OTHER_IDX_CAP_FLOOR_L, cfg->soh_learn_floor_mah);
    page_words[BMS_OTHER_IDX_CUR_DEADBAND] = cfg->current_deadband_ma;
    page_words[BMS_OTHER_IDX_SLEEP_POLL_MS] = cfg->sleep_poll_interval_ms;
    page_words[BMS_OTHER_IDX_SLEEP_WAKE_WINDOW_MS] = cfg->sleep_wake_window_ms;
}

bool BmsParam_DecodeProtect(BmsConfig *cfg, uint16_t start_offset, const uint16_t *values, uint16_t word_count)
{
    uint16_t i;

    if ((cfg == 0) || (values == 0))
    {
        return false;
    }

    for (i = 0U; i < word_count; ++i)
    {
        switch ((uint16_t)(start_offset + i))
        {
        case BMS_PROTECT_IDX_CELL_OV_TH: cfg->cell_ov_th_mv = values[i]; break;
        case BMS_PROTECT_IDX_CELL_OV_REL: cfg->cell_ov_rel_mv = values[i]; break;
        case BMS_PROTECT_IDX_CELL_UV_TH: cfg->cell_uv_th_mv = values[i]; break;
        case BMS_PROTECT_IDX_CELL_UV_REL: cfg->cell_uv_rel_mv = values[i]; break;
        case BMS_PROTECT_IDX_CHG_OT_TH: cfg->chg_ot_th_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_CHG_OT_REL: cfg->chg_ot_rel_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_CHG_UT_TH: cfg->chg_ut_th_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_CHG_UT_REL: cfg->chg_ut_rel_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_DSG_OT_TH: cfg->dsg_ot_th_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_DSG_OT_REL: cfg->dsg_ot_rel_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_DSG_UT_TH: cfg->dsg_ut_th_dC = (int16_t)values[i]; break;
        case BMS_PROTECT_IDX_DSG_UT_REL: cfg->dsg_ut_rel_dC = (int16_t)values[i]; break;
        default: break;
        }
    }

    return true;
}

bool BmsParam_DecodeOther(BmsConfig *cfg, uint16_t start_offset, const uint16_t *values, uint16_t word_count)
{
    uint16_t page[BMS_PARAM_OTHER_WORDS];
    uint16_t i;

    if ((cfg == 0) || (values == 0))
    {
        return false;
    }

    BmsParam_EncodeOther(cfg, page, BMS_PARAM_OTHER_WORDS);

    for (i = 0U; i < word_count; ++i)
    {
        if ((uint16_t)(start_offset + i) < BMS_PARAM_OTHER_WORDS)
        {
            page[start_offset + i] = values[i];
        }
    }

    if (!BmsParam_ValidateOther(page))
    {
        return false;
    }

    cfg->balance_start_mv = page[BMS_OTHER_IDX_BAL_START];
    cfg->balance_delta_mv = page[BMS_OTHER_IDX_BAL_DELTA];
    cfg->balance_release_mv = page[BMS_OTHER_IDX_BAL_RELEASE];
    cfg->sleep_entry_delay_s = page[BMS_OTHER_IDX_SLEEP_DELAY];
    cfg->idle_entry_delay_s = page[BMS_OTHER_IDX_IDLE_DELAY];
    cfg->nominal_capacity_mah = BmsParam_GetU32Words(page, BMS_OTHER_IDX_CAP_NOM_L);
    cfg->design_capacity_mah = BmsParam_GetU32Words(page, BMS_OTHER_IDX_CAP_DESIGN_L);
    cfg->soh_learn_floor_mah = BmsParam_GetU32Words(page, BMS_OTHER_IDX_CAP_FLOOR_L);
    cfg->current_deadband_ma = page[BMS_OTHER_IDX_CUR_DEADBAND];
    cfg->sleep_poll_interval_ms = page[BMS_OTHER_IDX_SLEEP_POLL_MS];
    cfg->sleep_wake_window_ms = page[BMS_OTHER_IDX_SLEEP_WAKE_WINDOW_MS];

    return true;
}
