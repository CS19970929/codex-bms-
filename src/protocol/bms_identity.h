#ifndef BMS_IDENTITY_H
#define BMS_IDENTITY_H

#include <stdint.h>

typedef struct
{
    uint16_t serial_num_words[8];
    uint16_t hardware_ver_words[8];
    uint16_t software_ver_words[8];
} BmsIdentity;

void BmsIdentity_GetDefault(BmsIdentity *identity);

#endif
