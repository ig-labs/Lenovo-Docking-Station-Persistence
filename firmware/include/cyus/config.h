#ifndef CYUS_CONFIG_H
#define CYUS_CONFIG_H
#include <stdbool.h>
#include <stdint.h>
#define CYUS_CONFIG_ADDRESS 0x1800u
#define CYUS_CONFIG_SIZE 0x200u
struct cyus_config {
    uint32_t entry, image_address, image_words, image_checksum, metadata;
};
bool cyus_config_parse(const uint8_t record[CYUS_CONFIG_SIZE],
                       struct cyus_config *result);
uint32_t cyus_sum_words(const uint8_t *bytes, uint32_t words);
#endif
