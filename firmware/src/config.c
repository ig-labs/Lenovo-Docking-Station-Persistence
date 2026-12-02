#include "cyus/config.h"

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
           (uint32_t)p[3] << 24;
}

uint32_t cyus_sum_words(const uint8_t *bytes, uint32_t words)
{
    uint32_t sum = 0;
    while (words--) { sum += le32(bytes); bytes += 4; }
    return sum;
}

bool cyus_config_parse(const uint8_t record[CYUS_CONFIG_SIZE],
                       struct cyus_config *result)
{
    if (le32(record) != 0x53555943u || le32(record + 4) != 0x100u)
        return false;
    if (cyus_sum_words(record + 12, 0x7du) != le32(record + 8))
        return false;
    result->entry = le32(record + 12);
    result->image_address = le32(record + 16);
    result->image_words = le32(record + 20);
    result->image_checksum = le32(record + 24);
    result->metadata = le32(record + 28);
    if (!(result->entry & 1u) || result->image_address < 0x1800u ||
        result->image_address > 0x8000u ||
        result->image_words > (0x8000u - result->image_address) / 4u)
        return false;
    return true;
}
