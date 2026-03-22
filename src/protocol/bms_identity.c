#include "bms_identity.h"

#include <string.h>

static void BmsIdentity_CopyAsciiToWords(uint16_t *dst_words, uint16_t word_count, const char *text)
{
    uint16_t i;
    uint16_t char_index = 0U;

    for (i = 0U; i < word_count; ++i)
    {
        uint16_t word = 0U;
        const uint8_t c0 = (uint8_t)text[char_index];
        const uint8_t c1 = (uint8_t)text[char_index + 1U];

        word = (uint16_t)((uint16_t)c0 << 8);
        word |= (uint16_t)c1;
        dst_words[i] = word;

        if (c0 != 0U)
        {
            char_index++;
        }
        if (c1 != 0U)
        {
            char_index++;
        }
    }
}

void BmsIdentity_GetDefault(BmsIdentity *identity)
{
    if (identity == 0)
    {
        return;
    }

    memset(identity, 0, sizeof(*identity));
    BmsIdentity_CopyAsciiToWords(identity->serial_num_words, 8U, "BMS-TPL-0001");
    BmsIdentity_CopyAsciiToWords(identity->hardware_ver_words, 8U, "HW-STM32F0");
    BmsIdentity_CopyAsciiToWords(identity->software_ver_words, 8U, "SW-0.1.0");
}
